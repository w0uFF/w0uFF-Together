using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
namespace WouffInstaller {
    // A small text KeyValues parser. Edits splice exactly one value or missing
    // subtree, preserving every unrelated byte, comment and ordering.
    public sealed class VdfNode {
        public string Key, Value;
        public int Start, End, Close, ValueStart, ValueEnd;
        public List<VdfNode> Children;
        public bool IsObject { get { return Children!=null; } }
        public VdfNode Find(string key) {
            if(Children==null)return null;VdfNode found=null;
            foreach(var n in Children) if(String.Equals(n.Key,key,StringComparison.OrdinalIgnoreCase)){
                if(found!=null)throw new FormatException("Duplicate VDF key: "+key);found=n;
            }
            return found;
        }
    }
    public sealed class SteamVdf {
        readonly string source;int pos;
        public VdfNode Root { get; private set; }
        SteamVdf(string text){source=text;Root=new VdfNode{Children=ReadObject(false,0),Close=text.Length};}
        public static SteamVdf Parse(string text){if(text==null||text.Length>32*1024*1024)throw new FormatException("Invalid VDF size.");return new SteamVdf(text);}
        void Skip(){
            while(pos<source.Length){
                if(Char.IsWhiteSpace(source[pos])||source[pos]=='\uFEFF'){pos++;continue;}
                if(source[pos]=='/'&&pos+1<source.Length&&source[pos+1]=='/'){
                    while(pos<source.Length&&source[pos]!='\r'&&source[pos]!='\n')pos++;continue;
                }
                break;
            }
        }
        string ReadWord(out int start,out int end){
            Skip();start=pos;if(pos>=source.Length)throw new FormatException("Unexpected end of VDF.");
            var b=new StringBuilder();char ch=source[pos++];
            if(ch=='"'){
                while(pos<source.Length){
                    ch=source[pos++];
                    if(ch=='"'){end=pos;return b.ToString();}
                    if(ch=='\\'&&pos<source.Length&&(source[pos]=='\\'||source[pos]=='"'))ch=source[pos++];
                    b.Append(ch);
                }
                throw new FormatException("Unterminated quoted VDF string.");
            }
            if(ch=='{'||ch=='}')throw new FormatException("Expected a VDF string.");
            b.Append(ch);
            while(pos<source.Length&&!Char.IsWhiteSpace(source[pos])&&source[pos]!='{'&&source[pos]!='}'){
                if(source[pos]=='/'&&pos+1<source.Length&&source[pos+1]=='/')break;
                b.Append(source[pos++]);
            }
            end=pos;return b.ToString();
        }
        List<VdfNode> ReadObject(bool nested,int depth){
            if(depth>64)throw new FormatException("VDF nesting limit exceeded.");
            var list=new List<VdfNode>();
            while(true){
                Skip();
                if(pos>=source.Length){if(nested)throw new FormatException("Missing VDF closing brace.");return list;}
                if(source[pos]=='}'){if(!nested)throw new FormatException("Unexpected VDF brace.");return list;}
                int start,end;string key=ReadWord(out start,out end);Skip();
                var n=new VdfNode{Key=key,Start=start};
                if(pos<source.Length&&source[pos]=='{'){
                    pos++;n.Children=ReadObject(true,depth+1);n.Close=pos++;n.End=pos;
                }else{int vs,ve;n.Value=ReadWord(out vs,out ve);n.ValueStart=vs;n.ValueEnd=ve;n.End=pos;}
                list.Add(n);
            }
        }
        static readonly string[] AppPath={"UserLocalConfigStore","Software","Valve","Steam","apps","2567870"};
        VdfNode App(out int missing){
            var n=Root;missing=0;
            for(;missing<AppPath.Length;missing++){
                var child=n.Find(AppPath[missing]);if(child==null)return n;
                if(!child.IsObject)throw new FormatException("VDF path is not a block: "+AppPath[missing]);
                n=child;
            }
            return n;
        }
        public string ReadLaunchOptions(){
            int missing;var n=App(out missing);if(missing<AppPath.Length)return null;
            var value=n.Find("LaunchOptions");if(value==null)return null;
            if(value.IsObject)throw new FormatException("LaunchOptions must be a value.");return value.Value;
        }
        static string Quote(string s){
            if(s==null||s.IndexOfAny(new[]{'\r','\n','\0'})>=0)throw new FormatException("Invalid VDF launch options.");
            return "\""+s.Replace("\\","\\\\").Replace("\"","\\\"")+"\"";
        }
        public string SetLaunchOptions(string value){
            int missing;var app=App(out missing);
            if(missing==0)throw new FormatException("Not a Steam localconfig.vdf.");
            if(missing==AppPath.Length){
                var old=app.Find("LaunchOptions");
                if(old!=null){
                    if(old.IsObject)throw new FormatException("LaunchOptions must be a value.");
                    if(value==null)return source.Remove(old.Start,old.End-old.Start);
                    return source.Substring(0,old.ValueStart)+Quote(value)+source.Substring(old.ValueEnd);
                }
            }
            if(value==null)return source;
            string nl=source.Contains("\r\n")?"\r\n":"\n";
            var b=new StringBuilder();b.Append(nl);int indent=missing;
            for(int i=missing;i<AppPath.Length;i++){b.Append(new string('\t',indent)).Append(Quote(AppPath[i])).Append(nl).Append(new string('\t',indent)).Append('{').Append(nl);indent++;}
            b.Append(new string('\t',indent)).Append("\"LaunchOptions\"\t\t").Append(Quote(value)).Append(nl);
            for(int i=AppPath.Length-1;i>=missing;i--){indent--;b.Append(new string('\t',indent)).Append('}').Append(nl);}
            b.Append(new string('\t',Math.Max(0,missing-1)));
            return source.Insert(app.Close,b.ToString());
        }
    }
    public static class LaunchCommand {
        public static string Compose(string launcher,string old){
            if(String.IsNullOrWhiteSpace(launcher)||launcher.IndexOfAny(new[]{'"','\r','\n','\0'})>=0)throw new ArgumentException("Invalid launcher path.");
            string prefix="\""+launcher+"\" %command%";
            old=(old??"").Trim();
            if(old.StartsWith(prefix,StringComparison.OrdinalIgnoreCase)){
                if(old.Length==prefix.Length||Char.IsWhiteSpace(old[prefix.Length]))return old;
                throw new InvalidOperationException("Existing launcher command is not recognized.");
            }
            if(old.IndexOf("%command%",StringComparison.OrdinalIgnoreCase)>=0)
                throw new InvalidOperationException("Another Steam command wrapper is configured. The installer will not overwrite it.");
            if(System.Text.RegularExpressions.Regex.IsMatch(old,@"(?i)(?:^|\s)-(?:dx11|d3d11)(?:\s|$)"))
                throw new InvalidOperationException("Current Steam options explicitly select DirectX 11. Wouff Together requires DirectX 12.");
            bool dx12=System.Text.RegularExpressions.Regex.IsMatch(old,@"(?i)(?:^|\s)-(?:dx12|d3d12)(?:\s|$)");
            return prefix+(dx12?"":" -dx12")+(old.Length==0?"":" "+old);
        }
    }
}
