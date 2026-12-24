using System;
using WouffInstaller;
internal class VdfTests {
 static void Check(bool c,string name){if(!c)throw new Exception(name);}
 static void Reject(Action a,string name){try{a();}catch(FormatException){return;}catch(InvalidOperationException){return;}throw new Exception(name);}
 static int Main(){
  var prefix="\"UserLocalConfigStore\"\r\n{\r\n\"Software\" { \"Valve\" { \"Steam\" { \"apps\" { ";
  var suffix=" \"1234\" { \"LaunchOptions\" \"-other\" } } } } }\r\n}";
  var original=prefix+"\"2567870\" { // keep comment\r\n\"LaunchOptions\" \"-novid\" \"LastPlayed\" \"123\" }"+suffix;
  var path=@"C:\Program Files (x86)\Steam\steamapps\common\ChainedTogether\ChainedTogether\Binaries\Win64\WouffProfileLauncher\v3\WouffSteamLauncher.exe";
  var cmd=LaunchCommand.Compose(path,SteamVdf.Parse(original).ReadLaunchOptions());
  Check(cmd.EndsWith(" %command% -dx12 -novid"),"preserve options");
  var updated=SteamVdf.Parse(original).SetLaunchOptions(cmd);
  Check(SteamVdf.Parse(updated).ReadLaunchOptions()==cmd,"roundtrip command");
  Check(updated.Contains("// keep comment")&&updated.Contains("\"LastPlayed\" \"123\"")&&updated.EndsWith(suffix),"unrelated bytes preserved");
  Check(SteamVdf.Parse(updated).SetLaunchOptions("-novid")==original,"exact restore");
  Check(LaunchCommand.Compose(path,cmd)==cmd,"idempotence");
  Check(!LaunchCommand.Compose(path,"-dx12 -foo").Contains("-dx12 -dx12"),"duplicate DX12");
  Reject(()=>LaunchCommand.Compose(path,"Other.exe %command% -x"),"foreign wrapper");
  Reject(()=>LaunchCommand.Compose(path,"-dx11"),"conflicting API");
  var empty=prefix+suffix;var added=SteamVdf.Parse(empty).SetLaunchOptions(cmd);
  Check(SteamVdf.Parse(added).ReadLaunchOptions()==cmd&&added.Contains("\"1234\""),"missing game node");
  var nested="\"UserLocalConfigStore\" { \"other\" \"keep\" }";
  Check(SteamVdf.Parse(SteamVdf.Parse(nested).SetLaunchOptions(cmd)).ReadLaunchOptions()==cmd,"missing subtree");
  Check(SteamVdf.Parse(SteamVdf.Parse(added).SetLaunchOptions(null)).ReadLaunchOptions()==null,"remove when absent before");
  Reject(()=>SteamVdf.Parse("\"Unrelated\" {}").SetLaunchOptions(cmd),"wrong document");
  Reject(()=>SteamVdf.Parse(prefix+"\"2567870\" { \"LaunchOptions\" \"A\" \"launchoptions\" \"B\" }"+suffix).ReadLaunchOptions(),"duplicate target");
  Reject(()=>SteamVdf.Parse("\"UserLocalConfigStore\" {"),"malformed");
  Console.WriteLine("Steam VDF fixture: 14 checks passed");return 0;
 }
}
