using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.IO;
using System.Collections.Generic;
using System.Globalization;
using System.Net;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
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
    // Global startup preference, independent of DLL/PAK selection.
    // Missing preference uses the requested default ON. Invalid or unsafe data
    // fails closed and never prevents the game from launching normally.
    static bool ReadSkipIntro(string win64){
        var path=Path.Combine(win64,"WouffSkipIntro.txt");
        try {
            var attrs=File.GetAttributes(path);
            if((attrs&(FileAttributes.Directory|FileAttributes.ReparsePoint))!=0)return false;
            using(var f=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
                return f.Length==1&&f.ReadByte()==(int)'1'&&f.ReadByte()==-1;
            }
        }catch(FileNotFoundException){return true;}catch{return false;}
    }

    static bool GameRunning(){
        foreach(var name in new[]{"ChainedTogether","ChainedTogether-Win64-Shipping"}){
            var ps=Process.GetProcessesByName(name);
            try{if(ps.Length!=0)return true;}finally{foreach(var p in ps)p.Dispose();}
        }
        return false;
    }
    static void RequireGameClosed(){if(GameRunning())throw new IOException("Close Chained Together before restoring or moving intro videos.");}
    sealed class IntroSession : IDisposable {
        internal static readonly string[] Names={"Lab42_ident_Palette_B.mp4","SM_Ident_4K_2024_update.mp4"};
        const string StateName="WouffIntroVideoSession-v1";
        readonly string content, movies, state, journal;
        readonly System.Threading.Mutex mutex=new System.Threading.Mutex(false,@"Local\WouffIntroVideoProbe2567870");
        bool locked;
        internal IntroSession(string root){
            content=Path.GetFullPath(Path.Combine(root,"ChainedTogether","Content"));
            movies=Path.Combine(content,"Movies");state=Path.Combine(content,StateName);journal=Path.Combine(state,"state.txt");
            try{try{locked=mutex.WaitOne(0);}catch(System.Threading.AbandonedMutexException){locked=true;}
                if(!locked)throw new IOException("Another Wouff Together launch or intro recovery is active.");
            }catch{mutex.Dispose();throw;}
        }
        static FileAttributes? Attr(string p){
            try{return File.GetAttributes(p);}catch(FileNotFoundException){return null;}catch(DirectoryNotFoundException){return null;}
        }
        static bool Regular(string p){var a=Attr(p);return a.HasValue&&(a.Value&(FileAttributes.Directory|FileAttributes.ReparsePoint))==0;}
        static void PlainDirectory(string path){
            for(var d=new DirectoryInfo(path);d!=null;d=d.Parent){
                var a=Attr(d.FullName);if(!a.HasValue||(a.Value&(FileAttributes.Directory|FileAttributes.ReparsePoint))!=FileAttributes.Directory)
                    throw new IOException("Unsafe or missing intro video folder.");
            }
        }
        string Src(int i){return Path.Combine(movies,Names[i]);}
        string Saved(int i){return Path.Combine(state,Names[i]);}
        static string CheckedHash(string p){
            if(!Regular(p))throw new IOException("Expected a regular intro video: "+Path.GetFileName(p));
            return Hash(p);
        }
        internal void Recover(){
            RequireGameClosed();
            if(!Attr(state).HasValue){if(Attr(Path.Combine(content,"WouffIntroVideoProbe-v1")).HasValue)throw new IOException("Previous standalone intro test needs recovery. Run its BAT before launching.");return;}
            PlainDirectory(state);PlainDirectory(movies);
            if(!Attr(journal).HasValue){
                // No movie can move until its complete journal is committed.
                var entries=Directory.GetFileSystemEntries(state);
                var pending=Path.Combine(state,"pending.txt");
                if(entries.Length==0){Directory.Delete(state);return;}
                if(entries.Length==1&&Regular(pending)&&Regular(Src(0))&&Regular(Src(1))){File.Delete(pending);Directory.Delete(state);return;}
                throw new IOException("Incomplete intro recovery journal. Original files retained: "+state);
            }
            if(!Regular(journal)||new FileInfo(journal).Length>1024)throw new IOException("Invalid intro recovery journal. Original files retained: "+state);
            var lines=File.ReadAllLines(journal);
            if(lines.Length!=3||lines[0]!="WOUFF_INTRO_VIDEO_SESSION_V1"||!IsHash(lines[1])||!IsHash(lines[2]))
                throw new IOException("Invalid intro recovery journal. Original files retained: "+state);
            var errors=new List<string>();
            for(int i=0;i<2;i++){
                try{
                    RequireGameClosed();
                    if(Attr(Saved(i)).HasValue){
                        if(CheckedHash(Saved(i))!=lines[i+1])throw new IOException("Backup hash changed.");
                        if(Attr(Src(i)).HasValue)throw new IOException("Steam or another app supplied a file; existing file NOT overwritten.");
                        File.Move(Saved(i),Src(i));
                    }
                    if(CheckedHash(Src(i))!=lines[i+1])throw new IOException("Original hash mismatch.");
                }catch(Exception e){errors.Add(Names[i]+": "+e.Message);}
            }
            if(errors.Count!=0)throw new IOException("Intro recovery needs attention. Originals retained in "+state+"\n"+String.Join("\n",errors.ToArray()));
            if(Directory.GetFileSystemEntries(state).Length!=1)throw new IOException("Unexpected recovery files retained in "+state);
            File.Delete(journal);Directory.Delete(state);
        }
        internal void Prepare(bool interruptFixture){
            RequireGameClosed();PlainDirectory(movies);
            if(Attr(state).HasValue)throw new IOException("Previous intro recovery must finish first.");
            if(Attr(Path.Combine(content,"WouffIntroVideoProbe-v1")).HasValue)
                throw new IOException("Previous standalone intro test backup exists. Run its recovery before using Skip game intro.");
            var hashes=new[]{CheckedHash(Src(0)),CheckedHash(Src(1))};
            Directory.CreateDirectory(state);PlainDirectory(state);
            // Commit the durable journal before a single original video moves.
            var stage=Path.Combine(state,"pending.txt");
            using(var f=new FileStream(stage,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                var bytes=Encoding.ASCII.GetBytes("WOUFF_INTRO_VIDEO_SESSION_V1\n"+hashes[0]+"\n"+hashes[1]+"\n");
                f.Write(bytes,0,bytes.Length);f.Flush(true);
            }
            File.Move(stage,journal);
            for(int i=0;i<2;i++){
                RequireGameClosed();
                if(CheckedHash(Src(i))!=hashes[i]||Attr(Saved(i)).HasValue)throw new IOException("Intro video changed before move.");
                File.Move(Src(i),Saved(i));
                if(Attr(Src(i)).HasValue||CheckedHash(Saved(i))!=hashes[i])throw new IOException("Intro video changed during move.");
                if(interruptFixture)throw new IOException("Fixture interruption.");
            }
        }
        internal bool Exists {get{return Attr(state).HasValue;}}
        public void Dispose(){if(locked)mutex.ReleaseMutex();mutex.Dispose();}
    }
    static bool IntroEnabled(string win64){
        // Profile preparation has already applied the deliberate DLL On/Off choice.
        // PAK-only/vanilla launches must not alter any videos.
        return File.Exists(Path.Combine(win64,"d3d12.dll"))&&ReadSkipIntro(win64);
    }
    static bool IntroSupported(string root){
        if(ReadBuild(root)!="27499314")return false;
        try{
            var steamApps=Directory.GetParent(Directory.GetParent(root).FullName).FullName;
            var text=File.ReadAllText(Path.Combine(steamApps,"appmanifest_2567870.acf"));
            return Regex.IsMatch(text,"(?im)^[ \\t]*\"StateFlags\"[ \\t]+\"4\"[ \\t]*\\r?$");
        }catch{return false;}
    }
    static int RunPrepared(string root,string win64,string exe,string command,IntroSession intro){
        intro.Recover();
        bool moved=false;
        if(IntroEnabled(win64)){
            if(!IntroSupported(root)){
                MessageBox.Show("Skip game intro is unavailable for this Steam build. Launching with the original intro.","Wouff Together",MessageBoxButtons.OK,MessageBoxIcon.Information);
            }else{
                try{intro.Prepare(false);moved=true;}
                catch(Exception e){
                    // Recover all successfully moved files before falling back.
                    intro.Recover();
                    MessageBox.Show("Skip game intro could not be applied. Launching normally.\n"+e.Message,"Wouff Together",MessageBoxButtons.OK,MessageBoxIcon.Warning);
                }
            }
        }
        try{
            var si=new ProcessStartInfo(exe,command){UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(exe)};
            using(var p=Process.Start(si)){
                if(p==null)throw new IOException("Unable to start game.");
                // Wait for the real shipping process, not merely the bootstrapper.
                // The bootstrap may exit as soon as the shipping process is spawned.
                p.WaitForExit();int code=p.ExitCode;
                while(GameRunning())System.Threading.Thread.Sleep(250);
                return code;
            }
        }finally{
            if(moved&&intro.Exists)intro.Recover();
        }
    }
    internal static int TestIntroVideos(){
        string root=Path.Combine(Path.GetTempPath(),"wouff-intro-"+Guid.NewGuid().ToString("N"));
        string content=Path.Combine(root,"ChainedTogether","Content"),movies=Path.Combine(content,"Movies");
        Directory.CreateDirectory(movies);
        string a=Path.Combine(movies,IntroSession.Names[0]),b=Path.Combine(movies,IntroSession.Names[1]),other=Path.Combine(movies,"Other.mp4");
        try{
            File.WriteAllText(a,"A");File.WriteAllText(b,"B");File.WriteAllText(other,"other");
            using(var intro=new IntroSession(root)){
                intro.Prepare(false);
                if(File.Exists(a)||File.Exists(b)||File.ReadAllText(other)!="other")return 31;
                intro.Recover();
                if(File.ReadAllText(a)!="A"||File.ReadAllText(b)!="B"||intro.Exists)return 32;
                try{intro.Prepare(true);return 33;}catch(IOException){}
            }
            using(var intro=new IntroSession(root)){
                if(File.Exists(a)||!File.Exists(b))return 34;
                intro.Recover();
                if(File.ReadAllText(a)!="A"||File.ReadAllText(b)!="B")return 35;
                intro.Prepare(false);File.WriteAllText(a,"update");
                try{intro.Recover();return 36;}catch(IOException){}
                if(File.ReadAllText(a)!="update"||File.ReadAllText(b)!="B"||!intro.Exists)return 37;
                File.Delete(a);intro.Recover();
                if(File.ReadAllText(a)!="A"||intro.Exists)return 38;
            }
            return 0;
        }finally{Directory.Delete(root,true);}
    }

    static int Run(string filename,string args,string directory)
    {
        var si=new ProcessStartInfo(filename,args){UseShellExecute=false,WorkingDirectory=directory,CreateNoWindow=String.Equals(Path.GetFileName(filename),"powershell.exe",StringComparison.OrdinalIgnoreCase)};
        using(var p=Process.Start(si)){if(p==null)throw new IOException("Unable to start process.");p.WaitForExit();return p.ExitCode;}
    }
    // Fixed repository, fixed asset names and explicit Steam build IDs.
    // Unknown versions, offline checks and incompatible patches never force an update.
    internal sealed class Release {
        internal string Version, Build, DllHash, SetupHash, PublicVersion, Summary;
        internal long Length;
        internal int Major, Minor;
        internal string DisplayVersion {
            get {
                if(!String.IsNullOrEmpty(PublicVersion))return PublicVersion;
                if(Version=="DEV-36-58")return "0.9.0-beta.1";
                return "Beta "+Major.ToString(CultureInfo.InvariantCulture)+"-"+Minor.ToString(CultureInfo.InvariantCulture);
            }
        }
        internal string AssetUrl {
            get { return "https://github.com/w0uFF/w0uFF-Together/releases/download/"+Version.ToLowerInvariant()+"/WouffTogether-Setup-"+Version+".exe"; }
        }
    }
    const string ManifestUrl="https://raw.githubusercontent.com/w0uFF/w0uFF-Together/release/public/downloads/updates-v1.tsv";
    const string DevManifestUrl="https://raw.githubusercontent.com/w0uFF/w0uFF-Together/release/dev/downloads/updates-v1.tsv";
    static string ReadChannel(string win64){
        try {
            var path=Path.Combine(win64,"WouffProfileLauncher","v3","UpdateChannel.txt");
            var fi=new FileInfo(path);
            if(fi.Exists&&fi.Length<=16&&(fi.Attributes&FileAttributes.ReparsePoint)==0&&File.ReadAllText(path).Trim()=="Dev")return "Dev";
        }catch{}
        return "Public";
    }
    static string ChannelManifest(string channel){return channel=="Dev"?DevManifestUrl:ManifestUrl;}
    static Release Identify(List<Release> records,string hash){foreach(var r in records)if(r.DllHash==hash)return r;return null;}

    static bool IsHash(string value){return Regex.IsMatch(value??"","^[0-9a-f]{64}$",RegexOptions.CultureInvariant);}
    static List<Release> ParseManifest(string text){
        var items=new List<Release>();
        if(String.IsNullOrEmpty(text)||text.Length>65536)return items;
        var lines=text.Replace("\r\n","\n").Split('\n');
        if(lines.Length==0||lines[0]!="WOUFF_UPDATES_V1"||lines.Length>257)return items;
        // Old launchers ignore comment lines; keep the V1 five-field update
        // records, ordering, asset URLs and hash validation unchanged.
        var publicVersions=new Dictionary<string,string>(StringComparer.Ordinal);
        var summaries=new Dictionary<string,string>(StringComparer.Ordinal);
        foreach(var line in lines){
            if(line.StartsWith("# WOUFF_UPDATE_SUMMARY\t",StringComparison.Ordinal)){
                // Optional, display-only metadata. An old launcher ignores the
                // comment; malformed notes must not block a verified update.
                var note=line.Split('\t');
                if(note.Length==3&&Regex.IsMatch(note[1],@"^DEV-[0-9]{1,6}-[0-9]{1,6}$",RegexOptions.CultureInvariant)&&
                    !summaries.ContainsKey(note[1])){
                    string summary=FormatSummary(note[2]);
                    if(summary!=null)summaries.Add(note[1],summary);
                }
                continue;
            }
            if(!line.StartsWith("# WOUFF_PUBLIC_VERSION\t",StringComparison.Ordinal))continue;
            var fields=line.Split('\t');
            if(fields.Length!=3||!Regex.IsMatch(fields[1],@"^DEV-[0-9]{1,6}-[0-9]{1,6}$",RegexOptions.CultureInvariant)||
                !Regex.IsMatch(fields[2],@"^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})(-beta\.[1-9][0-9]{0,5})?$",RegexOptions.CultureInvariant)||
                publicVersions.ContainsKey(fields[1]))
                throw new FormatException("Invalid public version label.");
            publicVersions.Add(fields[1],fields[2]);
        }
        foreach(var line in lines){
            if(line=="WOUFF_UPDATES_V1"||line.Length==0||line.StartsWith("#",StringComparison.Ordinal))continue;
            var fields=line.Split('\t');
            if(fields.Length!=5)throw new FormatException("Invalid update entry.");
            var version=Regex.Match(fields[0],@"^DEV-([0-9]{1,6})-([0-9]{1,6})$",RegexOptions.CultureInvariant);
            long length;
            if(!version.Success||!Regex.IsMatch(fields[1],@"^[1-9][0-9]{0,11}$")||!IsHash(fields[2])||!IsHash(fields[3])||
                !Int64.TryParse(fields[4],NumberStyles.None,CultureInfo.InvariantCulture,out length)||length<=0||length>64*1024*1024)
                throw new FormatException("Invalid update metadata.");
            var entry=new Release{Version=fields[0],Build=fields[1],DllHash=fields[2],SetupHash=fields[3],Length=length,
                Major=Int32.Parse(version.Groups[1].Value,CultureInfo.InvariantCulture),Minor=Int32.Parse(version.Groups[2].Value,CultureInfo.InvariantCulture)};
            string publicVersion;if(publicVersions.TryGetValue(entry.Version,out publicVersion))entry.PublicVersion=publicVersion;
            string summary;if(summaries.TryGetValue(entry.Version,out summary))entry.Summary=summary;
            foreach(var old in items){
                if(old.Version==entry.Version&&(old.DllHash!=entry.DllHash||old.SetupHash!=entry.SetupHash||old.Length!=entry.Length))
                    throw new FormatException("Conflicting release hashes.");
                if(old.Version==entry.Version&&old.Build==entry.Build)throw new FormatException("Duplicate release entry.");
                if(old.DllHash==entry.DllHash&&old.Version!=entry.Version)throw new FormatException("Ambiguous installed version.");
            }
            items.Add(entry);
        }
        return items;
    }
    static string FormatSummary(string value){
        if(String.IsNullOrEmpty(value)||value.Length>640)return null;
        foreach(char ch in value)if(Char.IsControl(ch))return null;
        var bullets=value.Split(new[]{" | "},StringSplitOptions.None);
        if(bullets.Length<1||bullets.Length>4)return null;
        var b=new StringBuilder();
        foreach(string raw in bullets){
            string bullet=raw.Trim();if(bullet.Length==0||bullet.Length>150)return null;
            if(b.Length>0)b.Append(Environment.NewLine);
            b.Append("\u2022 ");b.Append(bullet);
        }
        return b.ToString();
    }
    static string DisplaySummary(Release release){
        return String.IsNullOrEmpty(release.Summary)?"No summary is available for this release.":release.Summary;
    }
    static bool Newer(Release candidate,Release current){
        return candidate.Major>current.Major||(candidate.Major==current.Major&&candidate.Minor>current.Minor);
    }
    static Release SelectUpdate(List<Release> releases,string installedHash,string build){
        if(!IsHash(installedHash)||String.IsNullOrEmpty(build))return null;
        return SelectForInstalled(releases,Identify(releases,installedHash),build);
    }
    static Release SelectForInstalled(List<Release> releases,Release installed,string build){
        if(installed==null||String.IsNullOrEmpty(build))return null; // never guess or downgrade an unknown build
        Release best=null;
        foreach(var r in releases)if(r.Build==build&&Newer(r,installed)&&(best==null||Newer(r,best)))best=r;
        return best;
    }
    static string ReadBuild(string root){
        try {
            var steamApps=Directory.GetParent(Directory.GetParent(root).FullName).FullName;
            var manifest=Path.Combine(steamApps,"appmanifest_2567870.acf");
            var fi=new FileInfo(manifest);
            if(!fi.Exists||fi.Length>1024*1024||(fi.Attributes&FileAttributes.ReparsePoint)!=0)return null;
            var text=File.ReadAllText(manifest);
            var app=Regex.Matches(text,"(?im)^\\s*\"appid\"\\s+\"2567870\"\\s*$");
            var builds=Regex.Matches(text,"(?im)^\\s*\"buildid\"\\s+\"([1-9][0-9]{0,11})\"\\s*$");
            var dirs=Regex.Matches(text,"(?im)^\\s*\"installdir\"\\s+\"([^\"]+)\"\\s*$");
            if(app.Count!=1||builds.Count!=1||dirs.Count!=1||!String.Equals(Path.GetFileName(root),dirs[0].Groups[1].Value,StringComparison.OrdinalIgnoreCase))return null;
            return builds[0].Groups[1].Value;
        }catch{return null;}
    }
    static string Hash(string path){
        using(var sha=SHA256.Create())using(var stream=File.OpenRead(path))return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-","").ToLowerInvariant();
    }
    static string InstalledHash(string win64){
        try {
            var marker=Path.Combine(win64,"WouffInstalledDll.sha256");
            var fi=new FileInfo(marker);if(!fi.Exists||fi.Length>256||(fi.Attributes&FileAttributes.ReparsePoint)!=0)return null;
            var expected=File.ReadAllText(marker).Trim().ToLowerInvariant();if(!IsHash(expected))return null;
            var active=Path.Combine(win64,"d3d12.dll");var disabled=Path.Combine(win64,"WouffDisabledD3D12.bin");
            foreach(var p in new[]{active,disabled}){
                var info=new FileInfo(p);if(info.Exists&&info.Length<=32*1024*1024&&(info.Attributes&FileAttributes.ReparsePoint)==0&&Hash(p)==expected)return expected;
            }
        }catch{}
        return null;
    }
    static bool AllowedUri(Uri uri,bool manifest){
        if(uri.Scheme!=Uri.UriSchemeHttps||!uri.IsDefaultPort||!String.IsNullOrEmpty(uri.UserInfo))return false;
        if(manifest)return (String.Equals(uri.GetLeftPart(UriPartial.Path),ManifestUrl,StringComparison.Ordinal)||String.Equals(uri.GetLeftPart(UriPartial.Path),DevManifestUrl,StringComparison.Ordinal))&&
            Regex.IsMatch(uri.Query,@"^\?check=[0-9]{1,20}$",RegexOptions.CultureInvariant)&&String.IsNullOrEmpty(uri.Fragment);
        return uri.Host=="github.com"||uri.Host=="release-assets.githubusercontent.com"||uri.Host=="objects.githubusercontent.com";
    }
    static byte[] Download(string url,int limit,int totalMs,bool manifest){
        var timer=Stopwatch.StartNew();
        var uri=new Uri(url);
        for(int redirect=0;redirect<5;redirect++){
            if(!AllowedUri(uri,manifest)||timer.ElapsedMilliseconds>=totalMs)throw new IOException("Unexpected update URL.");
            var request=(HttpWebRequest)WebRequest.Create(uri);
            request.UserAgent="WouffTogether-Launcher";
            request.AllowAutoRedirect=false;request.Timeout=Math.Min(5000,Math.Max(1,totalMs-(int)timer.ElapsedMilliseconds));
            request.ReadWriteTimeout=Math.Min(5000,totalMs);request.CachePolicy=new System.Net.Cache.RequestCachePolicy(System.Net.Cache.RequestCacheLevel.NoCacheNoStore);
            using(var response=(HttpWebResponse)request.GetResponse()){
                int code=(int)response.StatusCode;
                if(code>=300&&code<400){if(manifest||String.IsNullOrEmpty(response.Headers["Location"]))throw new IOException("Unexpected manifest redirect.");uri=new Uri(uri,response.Headers["Location"]);continue;}
                if(code!=200||response.ContentLength>limit)throw new IOException("Update response exceeds limits.");
                using(var stream=response.GetResponseStream())using(var memory=new MemoryStream()){
                    var buffer=new byte[32768];int n;
                    while((n=stream.Read(buffer,0,buffer.Length))>0){
                        if(memory.Length+n>limit||timer.ElapsedMilliseconds>=totalMs)throw new IOException("Update download exceeded limits.");
                        memory.Write(buffer,0,n);
                    }
                    return memory.ToArray();
                }
            }
        }
        throw new IOException("Too many update redirects.");
    }
    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    static extern bool SetForegroundWindow(IntPtr handle);
    static bool AskUpdate(Release release,string channel){
        using(var form=new Form{Text="Wouff Together Update",Width=510,Height=330,StartPosition=FormStartPosition.CenterScreen,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false}){
            var text=new Label{Text=channel+" channel: "+release.DisplayVersion+" is available for your installed game build ("+release.Build+")."};
            text.SetBounds(18,16,455,40);
            var heading=new Label{Text="What's new in "+release.DisplayVersion};heading.SetBounds(18,60,455,23);
            var notes=new TextBox{Text=DisplaySummary(release),Multiline=true,ReadOnly=true,WordWrap=true,ScrollBars=ScrollBars.Vertical,TabStop=false};
            notes.SetBounds(18,88,455,125);
            var question=new Label{Text="Update now, or keep your current version?"};question.SetBounds(18,222,455,23);
            var yes=new Button{Text="Update",DialogResult=DialogResult.Yes};yes.SetBounds(358,252,115,31);
            var no=new Button{Text="Later",DialogResult=DialogResult.No};no.SetBounds(236,252,114,31);
            form.Controls.Add(text);form.Controls.Add(heading);form.Controls.Add(notes);form.Controls.Add(question);form.Controls.Add(yes);form.Controls.Add(no);form.CancelButton=no;form.AcceptButton=no;
            // Make the newly opened prompt visible even when the Steam window
            // has focus. Release TopMost shortly after display.
            using(var frontTimer=new System.Windows.Forms.Timer{Interval=1200}){
                form.TopMost=true;
                frontTimer.Tick+=(sender,args)=>{frontTimer.Stop();form.TopMost=false;};
                form.Shown+=(sender,args)=>{try{form.BringToFront();form.Activate();SetForegroundWindow(form.Handle);}finally{frontTimer.Start();}};
                return form.ShowDialog()==DialogResult.Yes;
            }
        }
    }
    static string NoUpdateStatus(Release installed,string build){
        return installed.DisplayVersion+(installed.Build==build?" | Up to date":" | No update for this game patch");
    }
    static bool MaybeUpdate(string root,string win64,bool manual,out string status){
        var build=ReadBuild(root);var installed=InstalledHash(win64);
        status="Update check: unknown installation.";
        if(build==null){status="Could not read the installed Steam game build. Update check skipped.";return false;}
        if(installed==null){status="Steam build "+build+" | Mod version could not be verified. Run the full installer.";return false;}
        string channel=ReadChannel(win64);bool identifiedFromDev=false;
        Release release;Release installedRelease=null;
        try {
            ServicePointManager.SecurityProtocol|=SecurityProtocolType.Tls12;
            var manifest=Download(ChannelManifest(channel)+"?check="+DateTime.UtcNow.Ticks.ToString(CultureInfo.InvariantCulture),65536,manual?12000:6000,true);
            var records=ParseManifest(new UTF8Encoding(false,true).GetString(manifest));
            installedRelease=Identify(records,installed);
            // Public never selects a Dev candidate. Consult Dev solely to
            // identify a known installed test binary when switching channels.
            if(installedRelease==null&&channel=="Public"){
                try {
                    var history=Download(DevManifestUrl+"?check="+DateTime.UtcNow.Ticks.ToString(CultureInfo.InvariantCulture),65536,manual?12000:6000,true);
                    installedRelease=Identify(ParseManifest(new UTF8Encoding(false,true).GetString(history)),installed);
                    identifiedFromDev=installedRelease!=null;
                }catch{}
            }
            if(installedRelease==null){status=channel+" | Unlisted mod version. No automatic update offered.";return false;}
            release=SelectForInstalled(records,installedRelease,build);
        }catch{status="Could not check for updates (network or manifest error). Play is still available.";return false;}
        if(release==null){
            status=channel+" | "+(identifiedFromDev?installedRelease.DisplayVersion+" Dev installed; no newer Public release (no downgrade).":NoUpdateStatus(installedRelease,build));return false;
        }
        status=channel+" | "+installedRelease.DisplayVersion+" | "+release.DisplayVersion+" available";
        if(!AskUpdate(release,channel))return false;
        string path=null;
        try {
            var bytes=Download(release.AssetUrl,(int)release.Length,60000,false);
            if(bytes.LongLength!=release.Length)throw new IOException("Update length mismatch.");
            path=Path.Combine(Path.GetTempPath(),"WouffSetup-"+Guid.NewGuid().ToString("N")+".exe");
            using(var output=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None))output.Write(bytes,0,bytes.Length);
            if(Hash(path)!=release.SetupHash)throw new IOException("Update checksum mismatch.");
            var args="--launcher-update "+Quote(root)+" "+Process.GetCurrentProcess().Id.ToString(CultureInfo.InvariantCulture);
            using(var updater=Process.Start(new ProcessStartInfo(path,args){UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(path)})){
                if(updater==null)throw new IOException("Unable to start verified update.");
            }
            return true; // exit the old wrapper before replacing its executable
        }catch(Exception e){
            if(path!=null)try{File.Delete(path);}catch{}
            status="Update failed verification or download. Current version kept.";
            MessageBox.Show("The update could not be downloaded or verified. Keeping the current version.\n"+e.Message,"Wouff Together",MessageBoxButtons.OK,MessageBoxIcon.Warning);
            return false;
        }
    }
    internal static int TestUpdates(){
        var a=new string('a',64);var b=new string('b',64);var c=new string('c',64);
        var h=new string('d',64);
        var input="WOUFF_UPDATES_V1\nDEV-36-37\t100\t"+a+"\t"+h+"\t42\nDEV-36-38\t100\t"+b+"\t"+h+"\t43\nDEV-36-39\t200\t"+c+"\t"+h+"\t44";
        var records=ParseManifest(input);
        if(SelectUpdate(records,a,"100").Version!="DEV-36-38")return 1;
        if(SelectUpdate(records,b,"100")!=null||SelectUpdate(records,c,"100")!=null||SelectUpdate(records,h,"100")!=null)return 2;
        if(SelectUpdate(records,a,"200").Version!="DEV-36-39"||SelectUpdate(records,a,"999")!=null)return 3;
        try{ParseManifest(input+"\nDEV-36-38\t100\t"+b+"\t"+h+"\t43");return 4;}catch(FormatException){}
        try{ParseManifest("WOUFF_UPDATES_V1\nDEV-36-99\t100\t"+a+"\t"+h+"\t999999999");return 5;}catch(FormatException){}
        if(NoUpdateStatus(records[0],"100")!="Beta 36-37 | Up to date"||NoUpdateStatus(records[0],"999")=="Beta 36-37 | Up to date")return 7;
        var semver=input+"\n# WOUFF_PUBLIC_VERSION\tDEV-36-58\t0.9.0-beta.1\nDEV-36-58\t100\t"+h+"\t"+a+"\t45";
        var semRecords=ParseManifest(semver);
        var semUpdate=SelectUpdate(semRecords,a,"100");
        if(semUpdate==null||semUpdate.Version!="DEV-36-58"||semUpdate.DisplayVersion!="0.9.0-beta.1"||
            semUpdate.AssetUrl!="https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-58/WouffTogether-Setup-DEV-36-58.exe"||
            NoUpdateStatus(semUpdate,"100")!="0.9.0-beta.1 | Up to date")return 8;
        try{ParseManifest(semver+"\n# WOUFF_PUBLIC_VERSION\tDEV-36-58\t0.9.0-beta.2");return 9;}catch(FormatException){}
        try{ParseManifest(semver+"\n# WOUFF_PUBLIC_VERSION\tDEV-36-59\tinvalid");return 10;}catch(FormatException){}
        var notesManifest=semver+"\n# WOUFF_UPDATE_SUMMARY\tDEV-36-58\tRestart Race | Clearer loading status";
        var withNotes=SelectUpdate(ParseManifest(notesManifest),a,"100");
        if(withNotes==null||DisplaySummary(withNotes)!="\u2022 Restart Race"+Environment.NewLine+"\u2022 Clearer loading status")return 11;
        if(DisplaySummary(semUpdate)!="No summary is available for this release.")return 12;
        if(SelectUpdate(ParseManifest(semver+"\n# WOUFF_UPDATE_SUMMARY\tDEV-36-58\tbad\tfield"),a,"100").Version!="DEV-36-58")return 13;
        if(SelectUpdate(ParseManifest(semver+"\n# WOUFF_UPDATE_SUMMARY\tDEV-36-58\t"+new string('x',151)),a,"100").Summary!=null)return 14;
        if(SelectUpdate(ParseManifest(notesManifest+"\n# WOUFF_UPDATE_SUMMARY\tDEV-36-58\tduplicate"),a,"100").Summary!=withNotes.Summary)return 15;
        if(FormatSummary("a | b | c | d | e")!=null||FormatSummary("a | ")!=null||FormatSummary("a\u0001b")!=null)return 16;
        if(!AllowedUri(new Uri(ManifestUrl+"?check=12345"),true)||
           AllowedUri(new Uri(ManifestUrl+"?invalid=12345"),true)||
           AllowedUri(new Uri("https://example.com/updates-v1.tsv?check=1"),true))return 6;
        if(ChannelManifest("Public")!=ManifestUrl||ChannelManifest("Dev")!=DevManifestUrl||ChannelManifest("invalid")!=ManifestUrl)return 17;
        if(!AllowedUri(new Uri(DevManifestUrl+"?check=1"),true)||AllowedUri(new Uri(DevManifestUrl+"?check=1#bad"),true))return 18;
        // Switching an installed Dev to older Public must not downgrade.
        if(SelectForInstalled(records,semUpdate,"100")!=null)return 19;
        // A newer approved public release can update a recognized Dev binary.
        if(SelectForInstalled(semRecords,records[1],"100")!=semUpdate)return 20;
        return TestIntroVideos();
    }
    // Check button re-enters the wrapper without applying or saving the current
    // profile. Pass the transient choices back to the next chooser only.
    static int RunChooser(string power,string script,string root,string dir,string status,ref string draft){
        var win64=Directory.GetParent(Directory.GetParent(dir).FullName).FullName;
        var args="-NoLogo -NoProfile -File "+Quote(script)+" -GameRoot "+Quote(root)+" -PrepareLaunch -UpdateStatus "+Quote(status)+" -UpdateChannel "+Quote(ReadChannel(win64));
        if(Regex.IsMatch(draft??"",@"^[01] [012] 0 [01](?: [01])?$"))args+=" -DraftChoice "+Quote(draft);
        var si=new ProcessStartInfo(power,args){UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=dir,RedirectStandardOutput=true};
        using(var p=Process.Start(si)){
            if(p==null)throw new IOException("Unable to start launcher.");
            var output=p.StandardOutput.ReadToEnd();p.WaitForExit();
            if(p.ExitCode==4){
                var match=Regex.Match(output,@"(?m)^WOUFF_UPDATE_DRAFT ([01] [012] 0 [01](?: [01])?)\s*$");
                draft=match.Success?match.Groups[1].Value:"";
            }
            return p.ExitCode;
        }
    }
    [STAThread]
    public static int Main(string[] args)
    {
        if(args.Length==1&&args[0]=="--test-update-protocol")return TestUpdates();
        if(args.Length==1&&args[0]=="--test-intro-video")return TestIntroVideos();
        if(args.Length==2&&args[0]=="--recover-intro"){try{using(var intro=new IntroSession(Path.GetFullPath(args[1])))intro.Recover();return 0;}catch(Exception e){MessageBox.Show(e.Message,"Wouff Together",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}}
        try {
            var dir=Path.GetDirectoryName(typeof(SteamProfileLauncher).Assembly.Location);
            var win64=Directory.GetParent(Directory.GetParent(dir).FullName).FullName;
            var root=Directory.GetParent(Directory.GetParent(Directory.GetParent(win64).FullName).FullName).FullName;
            bool prepared=args.Length>0&&args[0]=="--launch-prepared";
            bool configured=args.Length>0&&args[0]=="--launch-configured";
            int start=(prepared||configured)?1:0;
            if(args.Length<=start)throw new ArgumentException("Steam did not supply the game command. Restore the original Steam launch options if necessary.");
            var exe=Path.GetFullPath(args[start]);
            var rootExe=Path.Combine(root,"ChainedTogether.exe");
            var shipping=Path.Combine(win64,"ChainedTogether-Win64-Shipping.exe");
            if(!String.Equals(exe,rootExe,StringComparison.OrdinalIgnoreCase)&&!String.Equals(exe,shipping,StringComparison.OrdinalIgnoreCase))
                throw new ArgumentException("Unexpected Steam executable; the game has not been started.");
            if(!File.Exists(exe))throw new FileNotFoundException("Game executable not found.",exe);
            using(var intro=new IntroSession(root)){
            intro.Recover();
            if(prepared)return RunPrepared(root,win64,exe,Join(args,start+1),intro);
            if(configured){
                var ps=Path.Combine(Environment.SystemDirectory,"WindowsPowerShell","v1.0","powershell.exe");
                var file=Path.Combine(dir,"Start-Wouff-Profile.ps1");
                var cli="-NoLogo -NoProfile -File "+Quote(file)+" -GameRoot "+Quote(root)+" -PrepareLaunch -UseJson";
                using(var p=Process.Start(new ProcessStartInfo(ps,cli){UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=dir})){
                    if(p==null)throw new IOException("Unable to prepare launch from JSON.");
                    p.WaitForExit();if(p.ExitCode!=0)return p.ExitCode;
                }
                return RunPrepared(root,win64,exe,Join(args,start+1),intro);
            }
            string status;if(MaybeUpdate(root,win64,false,out status))return 0;
            var power=Path.Combine(Environment.SystemDirectory,"WindowsPowerShell","v1.0","powershell.exe");
            var script=Path.Combine(dir,"Start-Wouff-Profile.ps1");
            string draft="";int result;
            while(true){
                result=RunChooser(power,script,root,dir,status,ref draft);
                if(result!=4)break;
                if(MaybeUpdate(root,win64,true,out status))return 0;
            }
            if(result==3)return 0; // user cancelled chooser
            if(result!=0){MessageBox.Show("The profile could not be applied. Your game was not started.","w0uFF Together",MessageBoxButtons.OK,MessageBoxIcon.Error);return result;}
            return RunPrepared(root,win64,exe,Join(args,start+1),intro);
            }
        }catch(Exception e){MessageBox.Show(e.Message,"w0uFF Together",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}
    }
}
