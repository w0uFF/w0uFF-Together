using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Drawing;
using Microsoft.Win32;

namespace WouffInstaller {
    internal static class Payload {
        static readonly byte[] Magic=Encoding.ASCII.GetBytes("WOUFFV4!");
        static readonly string[] Files={"Install-Wouff-Together.ps1","Start-Wouff-Profile.ps1","Apply-Wouff-Profile.ps1",
          "Start-Wouff-Profile.bat","SteamProfileLauncher.cs","d3d12.dll","DLLSHA256.txt",
          "PakProfiles/ChainedTogether-Race-1to4-GPT_P.pak",
          "PakProfiles/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak","PakProfiles/JnkProd-BHop_P.pak"};
        static byte[] ReadExactly(Stream stream,int n) {
            var bytes=new byte[n];int got=0;while(got<n){int read=stream.Read(bytes,got,n-got);if(read==0)throw new EndOfStreamException();got+=read;}return bytes;
        }
        public static string Digest(string path) {
            using(var h=SHA256.Create())using(var f=File.OpenRead(path))return BitConverter.ToString(h.ComputeHash(f)).Replace("-","").ToLowerInvariant();
        }
        internal static void Extract(string executable,string target) {
            byte[] data;
            using(var f=File.OpenRead(executable)){
                if(f.Length<48)throw new InvalidDataException("This setup file is incomplete.");
                f.Position=f.Length-48;var expected=ReadExactly(f,32);long n=BitConverter.ToInt64(ReadExactly(f,8),0);
                if(!ReadExactly(f,8).SequenceEqual(Magic)||n<=0||n>128*1024*1024||n>f.Length-48)throw new InvalidDataException("This setup file has no valid installer payload.");
                f.Position=f.Length-48-n;data=ReadExactly(f,(int)n);
                using(var hash=SHA256.Create())if(!hash.ComputeHash(data).SequenceEqual(expected))throw new InvalidDataException("Installer payload checksum mismatch.");
            }
            var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            using(var zip=new ZipArchive(new MemoryStream(data),ZipArchiveMode.Read,false)){
                long total=0;
                foreach(var e in zip.Entries){
                    if(!Files.Contains(e.FullName,StringComparer.Ordinal)||!seen.Add(e.FullName)||e.Length<=0)throw new InvalidDataException("Unexpected installer payload entry.");
                    total+=e.Length;if(total>128*1024*1024)throw new InvalidDataException("Installer payload is too large.");
                    var path=Path.Combine(target,e.FullName.Replace('/',Path.DirectorySeparatorChar));
                    Directory.CreateDirectory(Path.GetDirectoryName(path));
                    using(var input=e.Open())using(var output=new FileStream(path,FileMode.CreateNew,FileAccess.Write))input.CopyTo(output);
                }
            }
            if(seen.Count!=Files.Length)throw new InvalidDataException("Installer payload files are missing.");
            string expectedDll=File.ReadAllText(Path.Combine(target,"DLLSHA256.txt")).Trim();
            if(expectedDll.Length!=64||!String.Equals(expectedDll,Digest(Path.Combine(target,"d3d12.dll")),StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("DLL checksum mismatch.");
        }
    }
    internal sealed class ConfigFile {
        public readonly string PathName,Text;
        readonly byte[] original;
        readonly bool bom;
        ConfigFile(string path,byte[] bytes){
            PathName=path;original=bytes;bom=bytes.Length>=3&&bytes[0]==0xef&&bytes[1]==0xbb&&bytes[2]==0xbf;
            Text=new UTF8Encoding(false,true).GetString(bytes,bom?3:0,bytes.Length-(bom?3:0));
        }
        public static ConfigFile Read(string path){
            var info=new FileInfo(path);
            if(!info.Exists||info.Length>32*1024*1024||(info.Attributes&FileAttributes.ReparsePoint)!=0)throw new IOException("Steam localconfig.vdf is missing or unsafe.");
            return new ConfigFile(path,File.ReadAllBytes(path));
        }
        public void ReplaceText(string updated){
            if(!File.ReadAllBytes(PathName).SequenceEqual(original))throw new IOException("Steam settings changed during setup. Close Steam and retry.");
            if(updated==Text)return;
            var backup=PathName+".wouff-"+Guid.NewGuid().ToString("N")+".bak";
            var stage=PathName+".wouff-"+Guid.NewGuid().ToString("N")+".tmp";
            try{
                File.WriteAllText(stage,updated,new UTF8Encoding(bom,true));
                if(Read(stage).Text!=updated)throw new IOException("Steam settings staging verification failed.");
                File.Replace(stage,PathName,backup);
                if(Read(PathName).Text!=updated)throw new IOException("Steam settings verification failed. Original backed up at "+backup);
            }finally{if(File.Exists(stage))File.Delete(stage);}
        }
    }
    internal sealed class SteamAccount {
        public string Id,Name,Config;
        public bool Recent;
        public override string ToString(){return Name+" ("+Id+")";}
    }
    internal static class SteamInstall {
        static string ReadReg(RegistryKey parent,string path,string key) {
            try{using(var r=parent.OpenSubKey(path)){return r==null?"":Convert.ToString(r.GetValue(key,""));}}catch{return "";}
        }
        public static string Root(){
            var candidates=new[]{ReadReg(Registry.CurrentUser,@"Software\Valve\Steam","SteamPath"),
                ReadReg(Registry.LocalMachine,@"SOFTWARE\WOW6432Node\Valve\Steam","InstallPath"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),"Steam")};
            return candidates.Where(x=>!String.IsNullOrWhiteSpace(x)).Select(x=>Path.GetFullPath(x)).FirstOrDefault(x=>File.Exists(Path.Combine(x,"steam.exe")));
        }
        public static bool IsGame(string root) {
            try{return !String.IsNullOrEmpty(root)&&File.Exists(Path.Combine(root,@"ChainedTogether\Binaries\Win64\ChainedTogether-Win64-Shipping.exe"))&&Directory.Exists(Path.Combine(root,@"ChainedTogether\Content\Paks"));}catch{return false;}
        }
        public static string FindGame(string steam){
            if(String.IsNullOrEmpty(steam))return "";
            var libs=new List<string>{steam};
            try{
                var doc=SteamVdf.Parse(File.ReadAllText(Path.Combine(steam,@"steamapps\libraryfolders.vdf")));
                var root=doc.Root.Find("libraryfolders");
                if(root!=null&&root.IsObject)foreach(var entry in root.Children){
                    if(entry.IsObject){var p=entry.Find("path");if(p!=null&&!p.IsObject)libs.Add(p.Value);}
                    else {uint id;if(UInt32.TryParse(entry.Key,out id))libs.Add(entry.Value);}
                }
            }catch{}
            foreach(string lib in libs.Distinct(StringComparer.OrdinalIgnoreCase)){
                try{
                    string dir="ChainedTogether";var manifest=Path.Combine(lib,@"steamapps\appmanifest_2567870.acf");
                    if(File.Exists(manifest)){
                        var state=SteamVdf.Parse(File.ReadAllText(manifest)).Root.Find("AppState");
                        var name=state==null?null:state.Find("installdir");
                        if(name!=null&&!name.IsObject&&!String.IsNullOrWhiteSpace(name.Value)&&Path.GetFileName(name.Value)==name.Value)dir=name.Value;
                    }
                    var result=Path.Combine(lib,@"steamapps\common",dir);if(IsGame(result))return result;
                }catch{}
            }
            return "";
        }
        public static List<SteamAccount> Accounts(string steam){
            var result=new List<SteamAccount>();var data=Path.Combine(steam,"userdata");
            if(!Directory.Exists(data))return result;
            foreach(var dir in Directory.GetDirectories(data)){
                uint id;if(!UInt32.TryParse(Path.GetFileName(dir),out id)||id==0)continue;
                var config=Path.Combine(dir,@"config\localconfig.vdf");
                if(File.Exists(config))result.Add(new SteamAccount{Id=id.ToString(),Name="Steam account",Config=config});
            }
            try{
                var users=SteamVdf.Parse(File.ReadAllText(Path.Combine(steam,@"config\loginusers.vdf"))).Root.Find("users");
                if(users!=null&&users.IsObject)foreach(var node in users.Children){
                    ulong sid;if(!node.IsObject||!UInt64.TryParse(node.Key,out sid)||sid<76561197960265728UL)continue;
                    var match=result.FirstOrDefault(x=>x.Id==(sid-76561197960265728UL).ToString());if(match==null)continue;
                    var name=node.Find("PersonaName");if(name!=null&&!name.IsObject)match.Name=name.Value;
                    var recent=node.Find("MostRecent");match.Recent=recent!=null&&recent.Value=="1";
                }
            }catch{}
            return result;
        }
        // A previous verified installation is useful when Steam is closed
        // or its ActiveUser registry value no longer identifies one account.
        // Never choose an account from a foreign registration record.
        internal static SteamAccount PreviouslyRegistered(string game,List<SteamAccount> accounts){
            var launcher=Path.Combine(game,@"ChainedTogether\Binaries\Win64\WouffProfileLauncher\v3");
            var matched=new List<SteamAccount>();
            foreach(var account in accounts){
                try{
                    uint id;if(!UInt32.TryParse(account.Id,out id)||id==0)continue;
                    var record=Path.Combine(launcher,"SteamRegistration-"+account.Id+".bin");
                    var info=new FileInfo(record);
                    if(!info.Exists||info.Length>16384||(info.Attributes&FileAttributes.ReparsePoint)!=0)continue;
                    using(var file=File.OpenRead(record))using(var reader=new BinaryReader(file)){
                        if(reader.ReadString()!="WOUFF_STEAM_V1")continue;
                        var path=reader.ReadString();
                        if(String.Equals(Path.GetFullPath(path),Path.GetFullPath(account.Config),StringComparison.OrdinalIgnoreCase))matched.Add(account);
                    }
                }catch{}
            }
            return matched.Count==1?matched[0]:null;
        }
        internal static int TestAccountSelection(){
            var root=Path.Combine(Path.GetTempPath(),"WouffSteamAccountTest-"+Guid.NewGuid().ToString("N"));
            var folder=Path.Combine(root,@"ChainedTogether\Binaries\Win64\WouffProfileLauncher\v3");
            Directory.CreateDirectory(folder);
            try{
                var a=new SteamAccount{Id="1",Config=Path.Combine(root,"account1.vdf")};
                var b=new SteamAccount{Id="2",Config=Path.Combine(root,"account2.vdf")};
                var accounts=new List<SteamAccount>{a,b};
                if(PreviouslyRegistered(root,accounts)!=null)return 1;
                using(var writer=new BinaryWriter(File.Create(Path.Combine(folder,"SteamRegistration-1.bin")))){
                    writer.Write("WOUFF_STEAM_V1");writer.Write(a.Config);
                }
                if(PreviouslyRegistered(root,accounts)!=a)return 2;
                using(var writer=new BinaryWriter(File.Create(Path.Combine(folder,"SteamRegistration-2.bin")))){
                    writer.Write("WOUFF_STEAM_V1");writer.Write(b.Config);
                }
                if(PreviouslyRegistered(root,accounts)!=null)return 3;
                using(var writer=new BinaryWriter(File.Create(Path.Combine(folder,"SteamRegistration-2.bin")))){
                    writer.Write("WOUFF_STEAM_V1");writer.Write(a.Config);
                }
                if(PreviouslyRegistered(root,accounts)!=a)return 4;
                return 0;
            }finally{Directory.Delete(root,true);}
        }
        public static string ActiveUser(){
            try{using(var key=Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam\ActiveProcess")){
                if(key!=null){var value=key.GetValue("ActiveUser",0);if(value is int)return unchecked((uint)(int)value).ToString();}
            }}catch{}return "";
        }
        public static bool Running(string name){var all=Process.GetProcessesByName(name);try{return all.Length!=0;}finally{foreach(var p in all)p.Dispose();}}
        public static bool GameRunning(){return Running("ChainedTogether")||Running("ChainedTogether-Win64-Shipping");}
        public static void CloseSteam(string steam) {
            if(!Running("steam"))return;
            using(var p=Process.Start(new ProcessStartInfo(Path.Combine(steam,"steam.exe"),"-shutdown"){UseShellExecute=false})){}
            var sw=Stopwatch.StartNew();while(Running("steam")&&sw.ElapsedMilliseconds<30000)Thread.Sleep(250);
            if(Running("steam"))throw new IOException("Steam is still open. Quit it completely and retry.");
        }
        static string QuoteArg(string value){
            var b=new StringBuilder();b.Append('"');int slash=0;
            foreach(char ch in value){if(ch=='\\'){slash++;continue;}if(ch=='"'){b.Append('\\',slash*2+1).Append('"');slash=0;continue;}b.Append('\\',slash).Append(ch);slash=0;}
            b.Append('\\',slash*2).Append('"');return b.ToString();
        }
        // A launcher-approved update must not shut Steam down or edit unrelated
        // launch options. The existing wrapper exits before its file is replaced.
        public static void UpdateFromLauncher(string game,int parentId){
            if(!IsGame(game)||GameRunning())throw new IOException("Close Chained Together before installing the update.");
            var expected=Path.Combine(game,@"ChainedTogether\Binaries\Win64\WouffProfileLauncher\v3\WouffSteamLauncher.exe");
            if(parentId<=0)throw new IOException("Invalid launcher update request.");
            try{
                using(var old=Process.GetProcessById(parentId)){
                    // A reused PID is never terminated or waited on as a launcher.
                    if(!old.HasExited){
                        string executable;
                        try{executable=old.MainModule.FileName;}
                        catch(InvalidOperationException){if(!old.HasExited)throw;executable=expected;}
                        if(!String.Equals(executable,expected,StringComparison.OrdinalIgnoreCase))
                            throw new IOException("Unexpected launcher process.");
                        if(!old.WaitForExit(20000))throw new IOException("Previous launcher is still open. Retry the update.");
                    }
                }
            }catch(ArgumentException){} // the intended wrapper already exited
            if(GameRunning())throw new IOException("Game started during the update. Close it and retry.");
            var temp=Path.Combine(Path.GetTempPath(),"WouffUpdate-"+Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(temp);
            try{
                Payload.Extract(typeof(SetupForm).Assembly.Location,temp);
                string sha=File.ReadAllText(Path.Combine(temp,"DLLSHA256.txt")).Trim();
                string power=Path.Combine(Environment.SystemDirectory,@"WindowsPowerShell\v1.0\powershell.exe");
                string args="-NoLogo -NoProfile -File "+QuoteArg(Path.Combine(temp,"Install-Wouff-Together.ps1"))+
                    " -GameRoot "+QuoteArg(game)+" -CandidateDll "+QuoteArg(Path.Combine(temp,"d3d12.dll"))+" -ExpectedDllSha256 "+QuoteArg(sha)+" -AllowRecoveryPrompt";
                var info=new ProcessStartInfo(power,args){UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true,WorkingDirectory=temp};
                using(var child=Process.Start(info)){
                    var output=child.StandardOutput.ReadToEndAsync();var error=child.StandardError.ReadToEndAsync();
                    child.WaitForExit();Task.WaitAll(output,error);
                    if(output.Result.Contains("WOUFF_REPAIR_DECLINED"))throw new IOException("Launcher repair cancelled. Existing files were kept.");
                    if(child.ExitCode!=0||!output.Result.Contains("WOUFF_INSTALL_FILES_OK"))throw new IOException(InstallerFailure("Mod update",error.Result,output.Result));
                }
            }finally{try{Directory.Delete(temp,true);}catch{}}
            // Re-enter Steam's installed launch wrapper. It opens the chooser
            // again and does not start the game until Play is confirmed.
            Process.Start(new ProcessStartInfo("steam://run/2567870"){UseShellExecute=true});
        }
        static string InstallerFailure(string operation,string error,string output){
            // A subprocess may include PowerShell's call stack. The first
            // actual error line is sufficient for the user-facing dialog.
            foreach(var raw in error.Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries)){
                var line=raw.Trim();if(line.Length==0)continue;
                int prefix=line.IndexOf(".ps1 :",StringComparison.OrdinalIgnoreCase);
                if(prefix>=0)line=line.Substring(prefix+6).Trim();
                if(line.Length!=0)return operation+" failed: "+line;
            }
            return operation+" could not complete. Retry the installer.";
        }
        public static void Install(string game,string steam,SteamAccount account,Action<string> progress){
            if(GameRunning())throw new IOException("Close Chained Together before installing.");
            CloseSteam(steam);
            var config=ConfigFile.Read(account.Config);var doc=SteamVdf.Parse(config.Text);
            var old=doc.ReadLaunchOptions();
            string win64=Path.Combine(game,@"ChainedTogether\Binaries\Win64");
            string launcher=Path.Combine(win64,@"WouffProfileLauncher\v3\WouffSteamLauncher.exe");
            string options=LaunchCommand.Compose(launcher,old);
            var newText=doc.SetLaunchOptions(options);
            if(SteamVdf.Parse(newText).ReadLaunchOptions()!=options)throw new IOException("Steam launch option verification failed.");
            string temp=Path.Combine(Path.GetTempPath(),"WouffSetup-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(temp);
            try{
                progress("Checking installer files...");
                Payload.Extract(typeof(SetupForm).Assembly.Location,temp);
                string sha=File.ReadAllText(Path.Combine(temp,"DLLSHA256.txt")).Trim();
                string power=Path.Combine(Environment.SystemDirectory,@"WindowsPowerShell\v1.0\powershell.exe");
                string args="-NoLogo -NoProfile -File "+QuoteArg(Path.Combine(temp,"Install-Wouff-Together.ps1"))+
                    " -GameRoot "+QuoteArg(game)+" -CandidateDll "+QuoteArg(Path.Combine(temp,"d3d12.dll"))+" -ExpectedDllSha256 "+QuoteArg(sha)+" -AllowRecoveryPrompt";
                progress("Installing mod and launcher...");
                var info=new ProcessStartInfo(power,args){UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true,WorkingDirectory=temp};
                using(var p=Process.Start(info)){
                    var output=p.StandardOutput.ReadToEndAsync();var error=p.StandardError.ReadToEndAsync();p.WaitForExit();Task.WaitAll(output,error);
                    if(output.Result.Contains("WOUFF_REPAIR_DECLINED"))throw new IOException("Launcher repair cancelled. Existing files were kept.");
                    if(p.ExitCode!=0||!output.Result.Contains("WOUFF_INSTALL_FILES_OK"))throw new IOException(InstallerFailure("Mod installation",error.Result,output.Result));
                }
                if(Running("steam"))throw new IOException("Mod files installed, but Steam reopened. Close Steam and click Install again to finish registration.");
                progress("Registering Steam launch option...");
                // Save the original on first registration. Never restore an entire
                // localconfig file on uninstall: it contains unrelated preferences.
                var record=Path.Combine(Path.GetDirectoryName(launcher),"SteamRegistration-"+account.Id+".bin");
                if(!File.Exists(record)){
                    using(var f=new FileStream(record,FileMode.CreateNew,FileAccess.Write))using(var b=new BinaryWriter(f)){
                        b.Write("WOUFF_STEAM_V1");b.Write(account.Config);b.Write(old!=null);if(old!=null)b.Write(old);b.Write(options);
                    }
                }
                config.ReplaceText(newText);
                if(SteamVdf.Parse(ConfigFile.Read(account.Config).Text).ReadLaunchOptions()!=options)throw new IOException("Steam did not retain the launcher option.");
                progress("Installed. Open Steam and click Play.");
            }finally{try{Directory.Delete(temp,true);}catch{}}
        }
    }
    internal sealed class SetupForm:Form {
        readonly TextBox game=new TextBox();
        readonly Button browse=new Button(),install=new Button();
        readonly Label status=new Label();
        readonly string steam;
        public SetupForm(){
            Text="Wouff Together Launcher";FormBorderStyle=FormBorderStyle.FixedDialog;MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;
            ClientSize=new Size(650,270);BackColor=Color.FromArgb(22,25,36);ForeColor=Color.White;Font=new Font("Segoe UI",10);
            var heading=new Label{Text="WOUFF TOGETHER",Font=new Font("Segoe UI",22,FontStyle.Bold),ForeColor=Color.FromArgb(216,201,255)};heading.SetBounds(24,16,600,45);Controls.Add(heading);
            var hint=new Label{Text="Install once. Launch Chained Together normally from Steam."};hint.SetBounds(25,65,600,28);Controls.Add(hint);
            steam=SteamInstall.Root();game.Text=SteamInstall.FindGame(steam);game.SetBounds(25,108,500,30);Controls.Add(game);
            browse.Text="Browse...";browse.SetBounds(532,106,94,29);Controls.Add(browse);browse.Click+=(s,e)=>{using(var dlg=new FolderBrowserDialog()){dlg.Description="Choose Chained Together game folder";if(dlg.ShowDialog(this)==DialogResult.OK)game.Text=dlg.SelectedPath;}};
            install.Text="Install / Update";install.SetBounds(436,211,190,42);install.BackColor=Color.FromArgb(100,77,180);install.ForeColor=Color.White;Controls.Add(install);
            status.SetBounds(25,152,600,56);status.Text=SteamInstall.IsGame(game.Text)?"Game found.":"Select the game folder if it was not detected.";Controls.Add(status);
            install.Click+=InstallClick;
            FormClosing+=(sender,e)=>{if(!install.Enabled)e.Cancel=true;};
        }
        SteamAccount ChooseAccount(){
            var accounts=SteamInstall.Accounts(steam);if(accounts.Count==0)throw new IOException("No Steam account configuration found. Sign into Steam once and open the game library.");
            var active=accounts.FirstOrDefault(x=>x.Id==SteamInstall.ActiveUser());if(active!=null)return active;
            var registered=SteamInstall.PreviouslyRegistered(Path.GetFullPath(game.Text),accounts);if(registered!=null)return registered;
            var recent=accounts.Where(x=>x.Recent).ToList();if(recent.Count==1)return recent[0];if(accounts.Count==1)return accounts[0];
            using(var dialog=new Form{Text="Choose Steam account",Width=420,Height=165,StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog}){
                var choice=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList};choice.SetBounds(15,15,370,28);
                foreach(var a in accounts)choice.Items.Add(a);choice.SelectedIndex=0;
                var ok=new Button{Text="Use this account",DialogResult=DialogResult.OK};ok.SetBounds(230,60,155,32);
                var cancel=new Button{Text="Cancel",DialogResult=DialogResult.Cancel};cancel.SetBounds(130,60,90,32);
                dialog.Controls.Add(choice);dialog.Controls.Add(ok);dialog.Controls.Add(cancel);
                dialog.AcceptButton=ok;dialog.CancelButton=cancel;return dialog.ShowDialog(this)==DialogResult.OK?(SteamAccount)choice.SelectedItem:null;
            }
        }
        async void InstallClick(object sender,EventArgs e){
            try{
                if(String.IsNullOrEmpty(steam))throw new IOException("Steam installation not found.");
                var root=Path.GetFullPath(game.Text);if(!SteamInstall.IsGame(root))throw new IOException("Choose the Chained Together game folder.");
                if(SteamInstall.GameRunning())throw new IOException("Close Chained Together completely before installing.");
                var account=ChooseAccount();if(account==null)return;
                bool wasOpen=SteamInstall.Running("steam");
                if(wasOpen&&MessageBox.Show(this,"Steam must briefly close to update your launch option. Close Steam now? Save or quit any other running Steam games first.","Wouff Together",MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return;
                install.Enabled=browse.Enabled=game.Enabled=false;
                await Task.Run(()=>SteamInstall.Install(root,steam,account,step=>BeginInvoke((Action)(()=>status.Text=step))));
                status.Text="Installation verified. Open Steam and click Play.";
                if(wasOpen)Process.Start(Path.Combine(steam,"steam.exe"));
                MessageBox.Show(this,"Wouff Together is installed. Click Play in Steam. No manual launch options are needed.","Wouff Together",MessageBoxButtons.OK,MessageBoxIcon.Information);
            }catch(Exception ex){status.Text="Installation not completed. "+ex.Message;MessageBox.Show(this,ex.Message,"Wouff Together",MessageBoxButtons.OK,MessageBoxIcon.Error);}
            finally{install.Enabled=browse.Enabled=game.Enabled=true;}
        }
        [STAThread] public static int Main(string[] args){
            if(args.Length==1&&args[0]=="--test-account-selection")return SteamInstall.TestAccountSelection();
            if(args.Length==2&&args[0]=="--test-payload"){try{var temp=Path.Combine(Path.GetTempPath(),"WouffPayloadTest-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(temp);try{Payload.Extract(args[1],temp);return 0;}finally{Directory.Delete(temp,true);}}catch{return 1;}}
            Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
            if(args.Length==3&&args[0]=="--launcher-update"){
                try{
                    int parent;if(!Int32.TryParse(args[2],out parent))throw new IOException("Invalid launcher update process.");
                    SteamInstall.UpdateFromLauncher(Path.GetFullPath(args[1]),parent);return 0;
                }catch(Exception ex){MessageBox.Show("Update not completed. "+ex.Message,"Wouff Together",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}
            }
            Application.Run(new SetupForm());return 0;
        }
    }
}
