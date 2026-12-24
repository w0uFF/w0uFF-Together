using System;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Windows.Forms;

internal static class SteamProfileLauncher
{
    // Quote each argv element using the Windows CRT command-line rules.
    internal static string Quote(string value)
    {
        if(value==null) value="";
        var b=new StringBuilder(); b.Append('"'); int slash=0;
        foreach(char ch in value)
        {
            if(ch=='\\'){slash++;continue;}
            if(ch=='"'){b.Append('\\',slash*2+1);b.Append('"');slash=0;continue;}
            b.Append('\\',slash);slash=0;b.Append(ch);
        }
        b.Append('\\',slash*2);b.Append('"');return b.ToString();
    }
    static string Join(string[] args,int start)
    {
        var b=new StringBuilder();
        for(int i=start;i<args.Length;i++){if(b.Length>0)b.Append(' ');b.Append(Quote(args[i]));}
        return b.ToString();
    }
    static int Run(string filename,string args,string directory)
    {
        var si=new ProcessStartInfo(filename,args){UseShellExecute=false,WorkingDirectory=directory,CreateNoWindow=String.Equals(Path.GetFileName(filename),"powershell.exe",StringComparison.OrdinalIgnoreCase)};
        using(var p=Process.Start(si)){if(p==null)throw new IOException("Unable to start process.");p.WaitForExit();return p.ExitCode;}
    }
    [STAThread]
    public static int Main(string[] args)
    {
        try {
            var dir=Path.GetDirectoryName(typeof(SteamProfileLauncher).Assembly.Location);
            var win64=Directory.GetParent(Directory.GetParent(dir).FullName).FullName;
            var root=Directory.GetParent(Directory.GetParent(Directory.GetParent(win64).FullName).FullName).FullName;
            if(args.Length<1)throw new ArgumentException("Steam did not supply the game command. Restore the original Steam launch options if necessary.");
            var exe=Path.GetFullPath(args[0]);
            var rootExe=Path.Combine(root,"ChainedTogether.exe");
            var shipping=Path.Combine(win64,"ChainedTogether-Win64-Shipping.exe");
            if(!String.Equals(exe,rootExe,StringComparison.OrdinalIgnoreCase)&&!String.Equals(exe,shipping,StringComparison.OrdinalIgnoreCase))
                throw new ArgumentException("Unexpected Steam executable; the game has not been started.");
            if(!File.Exists(exe))throw new FileNotFoundException("Game executable not found.",exe);
            var power=Path.Combine(Environment.SystemDirectory,"WindowsPowerShell","v1.0","powershell.exe");
            var script=Path.Combine(dir,"Start-Wouff-Profile.ps1");
            var result=Run(power,"-NoLogo -NoProfile -File "+Quote(script)+" -GameRoot "+Quote(root)+" -PrepareLaunch",dir);
            if(result==3)return 0; // user cancelled chooser
            if(result!=0){MessageBox.Show("The profile could not be applied. Your game was not started.","w0uFF Together",MessageBoxButtons.OK,MessageBoxIcon.Error);return result;}
            return Run(exe,Join(args,1),Path.GetDirectoryName(exe));
        }catch(Exception e){MessageBox.Show(e.Message,"w0uFF Together",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}
    }
}
