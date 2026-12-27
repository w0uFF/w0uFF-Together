// Local developer utility for Chained Together only. No privileges or bypasses.
using System;
using System.IO;
using System.Diagnostics;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;
public static class ChainedTogetherDumperLoader {
    [DllImport("kernel32.dll", SetLastError=true)] static extern IntPtr OpenProcess(uint access, bool inherit, int id);
    [DllImport("kernel32.dll", SetLastError=true)] static extern bool CloseHandle(IntPtr h);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)] static extern bool QueryFullProcessImageName(IntPtr process,uint flags,StringBuilder name,ref int length);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)] static extern IntPtr GetModuleHandle(string name);
    [DllImport("kernel32.dll", CharSet=CharSet.Ansi, ExactSpelling=true, SetLastError=true)] static extern IntPtr GetProcAddress(IntPtr m, string name);
    [DllImport("kernel32.dll", SetLastError=true)] static extern IntPtr VirtualAllocEx(IntPtr h, IntPtr addr, UIntPtr size, uint type, uint protect);
    [DllImport("kernel32.dll", SetLastError=true)] static extern bool VirtualFreeEx(IntPtr h, IntPtr addr, UIntPtr size, uint type);
    [DllImport("kernel32.dll", SetLastError=true)] static extern bool WriteProcessMemory(IntPtr h, IntPtr addr, byte[] data, UIntPtr size, out UIntPtr written);
    [DllImport("kernel32.dll", SetLastError=true)] static extern IntPtr CreateRemoteThread(IntPtr h, IntPtr attr, UIntPtr stack, IntPtr routine, IntPtr arg, uint flags, out uint tid);
    [DllImport("kernel32.dll", SetLastError=true)] static extern uint WaitForSingleObject(IntPtr h, uint timeout);
    static Exception Error(string stage) { return new Win32Exception(Marshal.GetLastWin32Error(),stage); }
    static bool SamePath(string a,string b) {
        return String.Equals(Path.GetFullPath(a),Path.GetFullPath(b),StringComparison.OrdinalIgnoreCase);
    }
    public static void Load(int pid,string expectedExe,string localDumper) {
        if (!Environment.Is64BitProcess || !Environment.Is64BitOperatingSystem)
            throw new InvalidOperationException("Run the 64-bit developer tool.");
        if (!String.Equals(Path.GetFileName(expectedExe),"ChainedTogether-Win64-Shipping.exe",StringComparison.OrdinalIgnoreCase) ||
            !String.Equals(Path.GetFileName(localDumper),"Dumper-7.dll",StringComparison.OrdinalIgnoreCase) ||
            !File.Exists(localDumper)) throw new InvalidOperationException("Unexpected game or dumper path.");
        using (var game=Process.GetProcessById(pid))
        using (var self=Process.GetCurrentProcess()) {
            if (game.HasExited || !SamePath(game.MainModule.FileName,expectedExe))
                throw new InvalidOperationException("Process does not match the detected Steam game.");
            IntPtr localLoad=GetProcAddress(GetModuleHandle("kernel32.dll"),"LoadLibraryW");
            if (localLoad==IntPtr.Zero) throw Error("Resolve LoadLibraryW");
            ProcessModule containing=null;
            foreach (ProcessModule m in self.Modules) {
                long address=localLoad.ToInt64(), start=m.BaseAddress.ToInt64();
                if (address>=start && address-start<m.ModuleMemorySize) { containing=m;break; }
            }
            if (containing==null) throw new InvalidOperationException("Cannot identify LoadLibraryW module.");
            long offset=localLoad.ToInt64()-containing.BaseAddress.ToInt64();
            IntPtr remoteLoad=IntPtr.Zero;
            foreach (ProcessModule m in game.Modules) {
                string name=m.ModuleName.ToLowerInvariant();
                if (name.Contains("easyanticheat") || name.Contains("battleye") || name.Contains("beservice"))
                    throw new InvalidOperationException("Protected game session; no loader operation performed.");
                if (name=="dumper-7.dll") throw new InvalidOperationException("Dumper is already loaded.");
                if (name=="d3d12.dll" && !SamePath(m.FileName,Path.Combine(Environment.SystemDirectory,"d3d12.dll")))
                    throw new InvalidOperationException("Launch Vanilla first; another D3D12 proxy is loaded.");
                if (SamePath(m.FileName,containing.FileName) && offset<m.ModuleMemorySize)
                    remoteLoad=new IntPtr(m.BaseAddress.ToInt64()+offset);
            }
            if (remoteLoad==IntPtr.Zero) throw new InvalidOperationException("Target system module not verified.");
            IntPtr h=OpenProcess(0x0002|0x0400|0x0008|0x0020|0x0010,false,pid);
            if (h==IntPtr.Zero) throw Error("Open Chained Together");
            IntPtr remote=IntPtr.Zero,thread=IntPtr.Zero;bool safeToFree=true;
            try {
                var openedImage=new StringBuilder(32768);int imageLength=openedImage.Capacity;
                if(game.HasExited||!QueryFullProcessImageName(h,0,openedImage,ref imageLength)||
                    !SamePath(openedImage.ToString(),expectedExe)||!SamePath(game.MainModule.FileName,expectedExe))
                    throw new InvalidOperationException("Opened process no longer matches the Steam game.");
                byte[] path=Encoding.Unicode.GetBytes(Path.GetFullPath(localDumper)+"\0");
                UIntPtr bytes=new UIntPtr((uint)path.Length),written;
                remote=VirtualAllocEx(h,IntPtr.Zero,bytes,0x3000,0x04);
                if (remote==IntPtr.Zero) throw Error("Allocate local-dumper path");
                if (!WriteProcessMemory(h,remote,path,bytes,out written) || written!=bytes)
                    throw Error("Write local-dumper path");
                uint threadId;
                thread=CreateRemoteThread(h,IntPtr.Zero,UIntPtr.Zero,remoteLoad,remote,0,out threadId);
                if (thread==IntPtr.Zero) throw Error("Load dedicated Dumper-7");
                safeToFree=false;
                if (WaitForSingleObject(thread,30000)!=0)
                    throw new TimeoutException("Dumper load not confirmed. Close the game before retrying.");
                safeToFree=true;
            } finally {
                if (remote!=IntPtr.Zero && safeToFree) VirtualFreeEx(h,remote,UIntPtr.Zero,0x8000);
                if (thread!=IntPtr.Zero) CloseHandle(thread);
                CloseHandle(h);
            }
        }
    }
}
