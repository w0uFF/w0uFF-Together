using System;
using System.IO;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using Microsoft.Win32;

internal static class Installer {
    const string CurrentHash="4fc1bcfe0002e0baa60423197c1802b4299f92c5ba9a2196caaa8f86e4944de5";
    const string Build="27499314";
    const string MarkerName="WouffControllerTest.enabled";
    static string Hash(string path) {
        using(var stream=File.OpenRead(path))using(var sha=SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-","").ToLowerInvariant();
    }
    static bool Regular(string path) {
        try { return (File.GetAttributes(path)&(FileAttributes.Directory|FileAttributes.ReparsePoint))==0; }
        catch(FileNotFoundException){return false;}catch(DirectoryNotFoundException){return false;}
    }
    static bool Exists(string path) {
        try{File.GetAttributes(path);return true;}catch(FileNotFoundException){return false;}catch(DirectoryNotFoundException){return false;}
    }
    static bool ValidBuild(string text,bool requireBuild=true) {
        return Regex.IsMatch(text,@"(?im)^\s*""appid""\s+""2567870""\s*$")&&
            Regex.IsMatch(text,requireBuild?@"(?im)^\s*""buildid""\s+""27499314""\s*$":@"(?im)^\s*""buildid""\s+""[0-9]+""\s*$");
    }
    static string InstallDir(string text) {
        var match=Regex.Match(text,@"(?im)^\s*""installdir""\s+""([^""\r\n]+)""\s*$");
        if(!match.Success)return null;
        var name=match.Groups[1].Value;
        return name=="."||name==".."||name.IndexOfAny(new[]{'\\','/',':'})>=0?null:name;
    }
    static string Verify(string root,bool requireBuild=true) {
        try{
            root=Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar);
            var common=Directory.GetParent(root);if(common==null||!common.Name.Equals("common",StringComparison.OrdinalIgnoreCase))return null;
            var apps=common.Parent;if(apps==null||!apps.Name.Equals("steamapps",StringComparison.OrdinalIgnoreCase))return null;
            var manifest=Path.Combine(apps.FullName,"appmanifest_2567870.acf");
            if(!Regular(manifest))return null;
            var text=File.ReadAllText(manifest);
            if(!ValidBuild(text,requireBuild)||!String.Equals(InstallDir(text),Path.GetFileName(root),StringComparison.OrdinalIgnoreCase))return null;
            if(!Regular(Path.Combine(root,"ChainedTogether","Binaries","Win64","ChainedTogether-Win64-Shipping.exe")))return null;
            if(!Regular(Path.Combine(root,"ChainedTogether","Content","Paks","ChainedTogether-Windows.pak")))return null;
            return root;
        }catch{return null;}
    }
    static IEnumerable<string> RegistryRoots(){
        var values=new List<string>();
        foreach(var hive in new[]{RegistryHive.CurrentUser,RegistryHive.LocalMachine})
        foreach(var view in new[]{RegistryView.Registry32,RegistryView.Registry64}){
            try{
                using(var root=RegistryKey.OpenBaseKey(hive,view))
                using(var key=root.OpenSubKey(@"Software\Valve\Steam")){
                    if(key!=null)foreach(var name in new[]{"SteamPath","InstallPath"}){
                        var value=key.GetValue(name) as string;if(!String.IsNullOrWhiteSpace(value))values.Add(value);
                    }
                }
            }catch{}
        }
        foreach(var folder in new[]{Environment.SpecialFolder.ProgramFilesX86,Environment.SpecialFolder.ProgramFiles}){
            var dir=Environment.GetFolderPath(folder);if(!String.IsNullOrWhiteSpace(dir))values.Add(Path.Combine(dir,"Steam"));
        }
        return values;
    }
    static List<string> Discover(IEnumerable<string> roots,bool requireBuild=true){
        var libraries=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var root in roots){
            try{
                if(String.IsNullOrWhiteSpace(root))continue;
                libraries.Add(Path.GetFullPath(root));
                var vdf=Path.Combine(root,"steamapps","libraryfolders.vdf");if(!Regular(vdf))continue;
                var text=File.ReadAllText(vdf);
                foreach(Match m in Regex.Matches(text,@"(?im)^\s*""(?:path|\d+)""\s+""((?:\\.|[^""])*)""\s*$")){
                    var path=m.Groups[1].Value.Replace(@"\\",@"\");
                    if(Path.IsPathRooted(path))libraries.Add(Path.GetFullPath(path));
                }
            }catch{}
        }
        var result=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var lib in libraries){
            try{
                var acf=Path.Combine(lib,"steamapps","appmanifest_2567870.acf");if(!Regular(acf))continue;
                var name=InstallDir(File.ReadAllText(acf));if(name==null)continue;
                var verified=Verify(Path.Combine(lib,"steamapps","common",name),requireBuild);
                if(verified!=null)result.Add(verified);
            }catch{}
        }
        return result.OrderBy(x=>x,StringComparer.OrdinalIgnoreCase).ToList();
    }
    static string Choose(bool requireBuild){
        var games=Discover(RegistryRoots(),requireBuild);
        if(games.Count==1){Console.WriteLine("Found Chained Together: "+games[0]);return games[0];}
        if(games.Count>1){
            Console.WriteLine("Multiple verified game installations:");
            for(int i=0;i<games.Count;i++)Console.WriteLine("[{0}] {1}",i+1,games[i]);
            Console.Write("Enter installation number (Enter to cancel): ");int n;
            if(!Int32.TryParse(Console.ReadLine(),out n)||n<1||n>games.Count)return null;
            return games[n-1];
        }
        Console.WriteLine("No verified installation found automatically. Select the game folder.");
        using(var picker=new FolderBrowserDialog()){
            picker.Description="Chained Together game folder (Steam > Installed Files > Browse)";
            picker.ShowNewFolderButton=false;
            if(picker.ShowDialog()!=DialogResult.OK)return null;
            string selected=Verify(picker.SelectedPath,requireBuild);
            if(selected==null)throw new IOException("Selected folder is not a verified Chained Together Steam installation.");
            return selected;
        }
    }
    static bool GameRunning(){
        foreach(var name in new[]{"ChainedTogether","ChainedTogether-Win64-Shipping"}){
            var p=Process.GetProcessesByName(name);try{if(p.Length!=0)return true;}finally{foreach(var q in p)q.Dispose();}
        }
        return false;
    }
    static void CheckClosed(){if(GameRunning())throw new IOException("Close Chained Together first.");}
    static bool KnownTest(string path){
        if(!Regular(path))return false;
        string digest=Hash(path);return digest==CurrentHash;
    }
    static bool MarkerMatches(string path){
        return Regular(path)&&File.ReadAllBytes(path).SequenceEqual(Encoding.ASCII.GetBytes(Build+"|"+CurrentHash));
    }
    static void RemoveVerifiedTest(string dll){
        if(!Exists(dll))return;
        if(!KnownTest(dll))throw new IOException("Active d3d12.dll is not this Controller test. Nothing changed.");
        var isolated=dll+".wouff-controller-removal-"+Guid.NewGuid().ToString("N")+".tmp";
        File.Move(dll,isolated);
        try{
            if(!KnownTest(isolated))throw new IOException("DLL changed during removal. It was preserved.");
            File.Delete(isolated);
        }catch{
            if(!Exists(dll))File.Move(isolated,dll);
            else throw new IOException("DLL changed during removal. Preserved at "+isolated);
            throw;
        }
    }
    static void Stage(string root,string source,bool uninstall){
        CheckClosed();
        var verified=Verify(root, !uninstall);
        if(verified==null)throw new IOException("Steam installation changed or is not supported. Nothing changed.");
        var win=Path.Combine(verified,"ChainedTogether","Binaries","Win64");
        var paks=Path.Combine(verified,"ChainedTogether","Content","Paks");
        string dll=Path.Combine(win,"d3d12.dll"), marker=Path.Combine(win,MarkerName),
            disabled=Path.Combine(win,"WouffDisabledD3D12.bin"),locker=Path.Combine(win,"WouffLocalCoopTest.enabled");
        if(Exists(locker))throw new IOException("Uninstall the Local Co-op / Locker test first. Nothing changed.");
        var disabledHash=Regular(disabled)?Hash(disabled):null;
        if(uninstall){
            if(Exists(dll)&&!KnownTest(dll))throw new IOException("Active d3d12.dll is not this Controller test. Nothing changed.");
            if(Exists(marker)&&!MarkerMatches(marker))throw new IOException("Unexpected Controller test marker. Nothing changed.");
            CheckClosed();
            RemoveVerifiedTest(dll);
            if(Exists(marker)&&MarkerMatches(marker))File.Delete(marker);
            if(disabledHash!=null&&(!Regular(disabled)||Hash(disabled)!=disabledHash))throw new IOException("Official disabled DLL changed unexpectedly.");
            Console.WriteLine("Controller test removed. Restore your saved Steam launch options and normal Wouff Together launcher profile.");
            return;
        }
        if(Exists(dll))throw new IOException("An active d3d12.dll exists. Uninstall any standalone test or choose Vanilla in the Wouff Together launcher, then close the game. Nothing overwritten.");
        if(Exists(marker))throw new IOException("A Controller test marker exists. Run Uninstall-Controller-Test.exe first.");
        if(Directory.GetFiles(paks,"*.pak").Any(p=>!Path.GetFileName(p).Equals("ChainedTogether-Windows.pak",StringComparison.OrdinalIgnoreCase)))
            throw new IOException("Other PAKs are active. Choose Vanilla in the launcher and keep the original ChainedTogether-Windows.pak. Nothing changed.");
        if(!Regular(source)||Hash(source)!=CurrentHash)throw new IOException("Controller test DLL hash mismatch.");
        var staged=dll+".wouff-controller-staging-"+Guid.NewGuid().ToString("N")+".tmp";
        var stagedMarker=marker+"."+Guid.NewGuid().ToString("N")+".tmp";
        bool copied=false,markerTemp=false,created=false,moved=false;
        try{
            CheckClosed();
            using(var input=File.OpenRead(source))
            using(var output=new FileStream(staged,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                copied=true;input.CopyTo(output);output.Flush(true);
            }
            if(Hash(staged)!=CurrentHash)throw new IOException("Copied Controller DLL hash mismatch.");
            if(disabledHash!=null&&(!Regular(disabled)||Hash(disabled)!=disabledHash))throw new IOException("Official disabled DLL changed unexpectedly.");
            CheckClosed();
            using(var f=new FileStream(stagedMarker,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                markerTemp=true;var bytes=Encoding.ASCII.GetBytes(Build+"|"+CurrentHash);f.Write(bytes,0,bytes.Length);f.Flush(true);
            }
            if(!MarkerMatches(stagedMarker))throw new IOException("Controller test marker verification failed.");
            CheckClosed();File.Move(stagedMarker,marker);created=true;
            CheckClosed();File.Move(staged,dll);moved=true;
        }catch{
            if(!moved&&created&&MarkerMatches(marker))File.Delete(marker);
            if(copied&&Regular(staged))File.Delete(staged);
            if(markerTemp&&Regular(stagedMarker))File.Delete(stagedMarker);
            throw;
        }
        Console.WriteLine("Controller test installed. Original DLL, PAKs, profiles and settings were not overwritten.");
        Console.WriteLine("Use direct Steam launch: temporarily back up and clear Steam launch options only if the Wouff launcher redirects startup.");
    }
    static void Assert(bool ok,string message){if(!ok)throw new Exception(message);}
    static string FixtureInstall(string root,string build,bool pak){
        var apps=Path.Combine(root,"steamapps");
        var game=Path.Combine(apps,"common","ChainedTogether");
        var win=Path.Combine(game,"ChainedTogether","Binaries","Win64");
        var paks=Path.Combine(game,"ChainedTogether","Content","Paks");
        Directory.CreateDirectory(win);Directory.CreateDirectory(paks);
        File.WriteAllText(Path.Combine(win,"ChainedTogether-Win64-Shipping.exe"),"fixture");
        if(pak)File.WriteAllText(Path.Combine(paks,"ChainedTogether-Windows.pak"),"fixture");
        File.WriteAllText(Path.Combine(apps,"appmanifest_2567870.acf"),"\"AppState\"\n{\n\"appid\" \"2567870\"\n\"installdir\" \"ChainedTogether\"\n\"buildid\" \""+build+"\"\n}\n");
        return game;
    }
    static int Test(){
        string temp=Path.Combine(Path.GetTempPath(),"wouff-controller-fixture-"+Guid.NewGuid().ToString("N"));
        try {
            string a=Path.Combine(temp,"Steam"),b=Path.Combine(temp,"Other");
            var first=FixtureInstall(a,Build,true);var second=FixtureInstall(b,Build,true);
            Assert(Discover(new[]{a,a}).Count==1,"Duplicate roots");
            File.WriteAllText(Path.Combine(a,"steamapps","libraryfolders.vdf"),"\"libraryfolders\"\n{\n\"0\"\n{\n\"path\" \""+b.Replace("\\","\\\\")+"\"\n}\n}\n");
            Assert(Discover(new[]{a}).Count==2,"Second library not found");
            FixtureInstall(b,"999",true);Assert(Discover(new[]{a}).Count==1,"Wrong build accepted");
            var win=Path.Combine(first,"ChainedTogether","Binaries","Win64");
            var dll=Path.Combine(win,"d3d12.dll");var marker=Path.Combine(win,MarkerName);
            File.WriteAllText(dll,"unknown official DLL");File.WriteAllText(marker,Build+"|"+CurrentHash);
            bool refused=false;try{Stage(first,null,true);}catch(IOException){refused=true;}
            Assert(refused&&File.ReadAllText(dll)=="unknown official DLL"&&File.Exists(marker),"Unknown DLL touched");
            File.Delete(dll);File.Delete(marker);
            var source=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"WouffControllerTest.dll");
            if(Regular(source)&&Hash(source)==CurrentHash){
                var disabled=Path.Combine(win,"WouffDisabledD3D12.bin");
                File.WriteAllText(disabled,"official backup sentinel");var orig=Hash(disabled);
                var settings=Path.Combine(win,"wouff-settings-fixture.toml");var profiles=Path.Combine(win,"wouff-profile-fixture.json");
                File.WriteAllText(settings,"existing settings");File.WriteAllText(profiles,"existing profiles");
                var settingsHash=Hash(settings);var profilesHash=Hash(profiles);
                var locker=Path.Combine(win,"WouffLocalCoopTest.enabled");
                File.WriteAllText(locker,Build);bool lockerRefused=false;
                try{Stage(first,source,false);}catch(IOException){lockerRefused=true;}
                Assert(lockerRefused&&!File.Exists(dll)&&File.Exists(locker)&&Hash(disabled)==orig,"Locker test overwritten");
                File.Delete(locker);
                File.WriteAllText(dll,"official active");bool installRefused=false;
                try{Stage(first,source,false);}catch(IOException){installRefused=true;}
                Assert(installRefused&&File.ReadAllText(dll)=="official active"&&!File.Exists(marker),"Official active DLL overwritten");
                File.Delete(dll);
                var otherPak=Path.Combine(first,"ChainedTogether","Content","Paks","foreign.pak");
                File.WriteAllText(otherPak,"other");bool pakRefused=false;
                try{Stage(first,source,false);}catch(IOException){pakRefused=true;}
                Assert(pakRefused&&File.Exists(otherPak)&&!File.Exists(dll)&&!File.Exists(marker),"Other PAK changed");
                File.Delete(otherPak);
                File.WriteAllText(marker,Build+"|"+CurrentHash);Stage(first,null,true);
                Assert(!File.Exists(marker)&&!File.Exists(dll),"Partial marker not restored");
                Stage(first,source,false);Assert(KnownTest(dll)&&MarkerMatches(marker)&&Hash(disabled)==orig,"Stage incorrect");
                FixtureInstall(a,"999",true);
                Stage(first,null,true);Assert(!File.Exists(dll)&&!File.Exists(marker)&&Hash(disabled)==orig,"Rollback incorrect after game build change");
                FixtureInstall(a,Build,true);
                Assert(Hash(settings)==settingsHash&&Hash(profiles)==profilesHash,"Existing settings or profiles changed");
                Assert(!Directory.GetFiles(win,"*.wouff-controller-*.tmp").Any(),"Installer left staging files");
            }else throw new Exception("Exact verified test DLL required for fixture");
            File.Delete(Path.Combine(first,"ChainedTogether","Content","Paks","ChainedTogether-Windows.pak"));
            Assert(Discover(new[]{a}).Count==0,"Missing native PAK accepted");
            Console.WriteLine("CONTROLLER_INSTALLER_FIXTURE_PASS");
            return 0;
        }finally{if(Directory.Exists(temp))Directory.Delete(temp,true);}
    }
    [STAThread] static int Main(string[] args){
        if(args.Length==1&&args[0]=="--self-test")return Test();
        int result=0;
        try{
            CheckClosed();
#if UNINSTALL
            string root=Choose(false);
#else
            string root=Choose(true);
#endif
            if(root==null)Console.WriteLine("Cancelled. Nothing changed.");
            else{
#if UNINSTALL
                Stage(root,null,true);
#else
                Stage(root,Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"WouffControllerTest.dll"),false);
#endif
            }
        }catch(Exception e){Console.WriteLine(e.Message);result=1;}
        Console.WriteLine("Press Enter to close.");Console.ReadLine();return result;
    }
}
