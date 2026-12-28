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
    const string CurrentHash="ddf617836345b579719c8e42ee5bba09c9126a99b63f67ef7edb51901c267f01";
    const string PriorHash6="0b6a166ace424affb50db4d540adc336d6194a93852dde5f31b3e4975828070c";
    const string PriorHash5="db657d728f2c407d50108d8b9bd979118dd6b6a4909e2b2d1c449f2961c5db80";
    const string PriorHash4="1fd46151a8fdfd0e53f850d2b8739e0912ae66f348bd3a1c3c1513f15cfa4c2d";
    const string PriorHash3="af682bba5ad0bebf262ac3d8f7f975b0402cfa2497bc309878d81372f16669a7";
    const string PriorHash2="8d5b844ee1cefade305863fa801fc085c169a27b5ede927b6ccb8e8319b33485";
    const string PriorHash="52e9d73772329ad12c07a2cb045317628d42eaa4f09a43421e4be5762b18c5ea";
    const string Build="27499314";
    const string MarkerName="WouffLocalCoopTest.enabled";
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
    static bool ValidBuild(string text) {
        return Regex.IsMatch(text,@"(?im)^\s*""appid""\s+""2567870""\s*$")&&
            Regex.IsMatch(text,@"(?im)^\s*""buildid""\s+""27499314""\s*$");
    }
    static string InstallDir(string text) {
        var match=Regex.Match(text,@"(?im)^\s*""installdir""\s+""([^""\r\n]+)""\s*$");
        if(!match.Success)return null;
        var name=match.Groups[1].Value;
        return name=="."||name==".."||name.IndexOfAny(new[]{'\\','/',':'})>=0?null:name;
    }
    static string Verify(string root) {
        try{
            root=Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar);
            var common=Directory.GetParent(root);if(common==null||!common.Name.Equals("common",StringComparison.OrdinalIgnoreCase))return null;
            var apps=common.Parent;if(apps==null||!apps.Name.Equals("steamapps",StringComparison.OrdinalIgnoreCase))return null;
            var manifest=Path.Combine(apps.FullName,"appmanifest_2567870.acf");
            if(!Regular(manifest))return null;
            var text=File.ReadAllText(manifest);
            if(!ValidBuild(text)||!String.Equals(InstallDir(text),Path.GetFileName(root),StringComparison.OrdinalIgnoreCase))return null;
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
    static List<string> Discover(IEnumerable<string> roots){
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
                var verified=Verify(Path.Combine(lib,"steamapps","common",name));
                if(verified!=null)result.Add(verified);
            }catch{}
        }
        return result.OrderBy(x=>x,StringComparer.OrdinalIgnoreCase).ToList();
    }
    static string Choose(){
        var games=Discover(RegistryRoots());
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
            string selected=Verify(picker.SelectedPath);
            if(selected==null)throw new IOException("Selected folder is not verified Steam build "+Build+" with the original game PAK.");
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
        string digest=Hash(path);return digest==CurrentHash||digest==PriorHash||digest==PriorHash2||digest==PriorHash3||digest==PriorHash4||digest==PriorHash5||digest==PriorHash6;
    }
    static bool MarkerMatches(string path){
        return Regular(path)&&File.ReadAllBytes(path).SequenceEqual(Encoding.ASCII.GetBytes(Build));
    }
    static void Stage(string root,string source,bool uninstall){
        CheckClosed();
        var verified=Verify(root);if(verified==null)throw new IOException("Steam installation changed or is not supported. Nothing changed.");
        var win=Path.Combine(verified,"ChainedTogether","Binaries","Win64");
        var paks=Path.Combine(verified,"ChainedTogether","Content","Paks");
        string dll=Path.Combine(win,"d3d12.dll"), marker=Path.Combine(win,MarkerName), disabled=Path.Combine(win,"WouffDisabledD3D12.bin");
        var disabledHash=Regular(disabled)?Hash(disabled):null;
        if(uninstall){
            // Validate both files before removing either. Only exact known test hashes.
            if(Exists(dll)&&!KnownTest(dll))throw new IOException("Active d3d12.dll is not a known Local Co-op test. Nothing changed.");
            if(Exists(marker)&&!MarkerMatches(marker))throw new IOException("Unexpected marker contents. Nothing changed.");
            CheckClosed();
            if(Exists(dll))File.Delete(dll);if(Exists(marker))File.Delete(marker);
            if(disabledHash!=null&&(!Regular(disabled)||Hash(disabled)!=disabledHash))throw new IOException("Official disabled DLL changed unexpectedly.");
            Console.WriteLine("Test removed. Restore your saved Steam launch options and enable normal mods in Wouff Together.");
            return;
        }
        if(Exists(dll))throw new IOException("Active d3d12.dll exists. Select Vanilla in the Wouff launcher and close the game. It will not be overwritten.");
        if(Exists(marker))throw new IOException("A Local Co-op test marker exists. Run Uninstall first.");
        if(Directory.GetFiles(paks,"*.pak").Any(p=>!Path.GetFileName(p).Equals("ChainedTogether-Windows.pak",StringComparison.OrdinalIgnoreCase)))
            throw new IOException("Other PAKs are active. Disable normal mods and remove only previous Local Co-op test PAKs. Keep ChainedTogether-Windows.pak.");
        if(!Regular(source)||Hash(source)!=CurrentHash)throw new IOException("Test DLL hash mismatch.");
        bool copied=false,created=false;
        try{
            CheckClosed();File.Copy(source,dll,false);copied=true;
            if(Hash(dll)!=CurrentHash)throw new IOException("Copied DLL hash mismatch.");
            CheckClosed();
            using(var f=new FileStream(marker,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                created=true;var bytes=Encoding.ASCII.GetBytes(Build);f.Write(bytes,0,bytes.Length);f.Flush(true);
            }
            if(disabledHash!=null&&(!Regular(disabled)||Hash(disabled)!=disabledHash))throw new IOException("Official disabled DLL changed unexpectedly.");
        }catch{
            if(copied&&Regular(dll)&&Hash(dll)==CurrentHash)File.Delete(dll);
            if(created&&MarkerMatches(marker))File.Delete(marker);
            throw;
        }
        Console.WriteLine("Isolated test installed. No original DLL or game PAK touched.");
        Console.WriteLine("Back up and temporarily clear Steam launch options, then start the game.");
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
        string temp=Path.Combine(Path.GetTempPath(),"wouff-local-coop-fixture-"+Guid.NewGuid().ToString("N"));
        try {
            string a=Path.Combine(temp,"Steam"),b=Path.Combine(temp,"Other");
            var first=FixtureInstall(a,Build,true);var second=FixtureInstall(b,Build,true);
            Assert(Discover(new[]{a,a}).Count==1,"Duplicate roots");
            File.WriteAllText(Path.Combine(a,"steamapps","libraryfolders.vdf"),"\"libraryfolders\"\n{\n\"0\"\n{\n\"path\" \""+b.Replace("\\","\\\\")+"\"\n}\n}\n");
            Assert(Discover(new[]{a}).Count==2,"Second library not found");
            FixtureInstall(b,"999",true);Assert(Discover(new[]{a}).Count==1,"Wrong build accepted");
            var win=Path.Combine(first,"ChainedTogether","Binaries","Win64");
            var dll=Path.Combine(win,"d3d12.dll");var marker=Path.Combine(win,MarkerName);
            File.WriteAllText(dll,"unknown official DLL");File.WriteAllText(marker,Build);
            bool refused=false;try{Stage(first,null,true);}catch(IOException){refused=true;}
            Assert(refused&&File.ReadAllText(dll)=="unknown official DLL"&&File.Exists(marker),"Unknown DLL touched");
            File.Delete(dll);File.Delete(marker);
            var source=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"WouffLocalCoopTest.dll");
            if(Regular(source)&&Hash(source)==CurrentHash){
                var disabled=Path.Combine(win,"WouffDisabledD3D12.bin");
                File.WriteAllText(disabled,"official backup sentinel");var orig=Hash(disabled);
                Stage(first,source,false);Assert(KnownTest(dll)&&MarkerMatches(marker)&&Hash(disabled)==orig,"Stage incorrect");
                Stage(first,null,true);Assert(!File.Exists(dll)&&!File.Exists(marker)&&Hash(disabled)==orig,"Rollback incorrect");
            }else throw new Exception("Exact verified test DLL required for fixture");
            File.Delete(Path.Combine(first,"ChainedTogether","Content","Paks","ChainedTogether-Windows.pak"));
            Assert(Discover(new[]{a}).Count==0,"Missing native PAK accepted");
            Console.WriteLine("NATIVE_INSTALLER_FIXTURE_PASS");
            return 0;
        }finally{if(Directory.Exists(temp))Directory.Delete(temp,true);}
    }
    [STAThread] static int Main(string[] args){
        if(args.Length==1&&args[0]=="--self-test")return Test();
        int result=0;
        try{
            CheckClosed();string root=Choose();if(root==null)Console.WriteLine("Cancelled. Nothing changed.");
            else{
#if UNINSTALL
                Stage(root,null,true);
#else
                Stage(root,Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"WouffLocalCoopTest.dll"),false);
#endif
            }
        }catch(Exception e){Console.WriteLine(e.Message);result=1;}
        Console.WriteLine("Press Enter to close.");Console.ReadLine();return result;
    }
}
