using UAssetAPI;
using UAssetAPI.UnrealTypes;
using UAssetAPI.Unversioned;

// User-owned, privately staged UE5.3 packages only. Never write into a game
// archive or overwrite an existing output file. Roundtrip is a binary check,
// not proof that a complex mesh or collision structure was semantically decoded.
if (args.Length != 4 || args[0] != "--single")
{
    Console.Error.WriteLine("Usage: UeAssetDecode --single <asset.uasset> <mapping.usmap> <new-output.json>");
    return 2;
}

string? scratch = null;
try
{
    var assetPath=Path.GetFullPath(args[1]);
    var mappingPath=Path.GetFullPath(args[2]);
    var outputPath=Path.GetFullPath(args[3]);
    var parent=Path.GetDirectoryName(outputPath)!;
    if (!File.Exists(assetPath) || !File.Exists(mappingPath) || !Directory.Exists(parent) ||
        !assetPath.EndsWith(".uasset",StringComparison.OrdinalIgnoreCase) ||
        !outputPath.EndsWith(".json",StringComparison.OrdinalIgnoreCase) ||
        File.Exists(outputPath) || Directory.Exists(outputPath))
        throw new InvalidOperationException("Expected a local uasset, local mapping and fresh JSON output path.");

    var asset=new UAsset(assetPath,EngineVersion.VER_UE5_3,new Usmap(mappingPath));
    bool equal=asset.VerifyBinaryEquality();
    var json=asset.SerializeJson(true);
    scratch=Path.Combine(parent,".decode-"+Guid.NewGuid().ToString("N")+".tmp");
    using (var stream=new FileStream(scratch,FileMode.CreateNew,FileAccess.Write,FileShare.None))
    using (var writer=new StreamWriter(stream,new System.Text.UTF8Encoding(false)))
        writer.Write(json);
    File.Move(scratch,outputPath,overwrite:false);
    scratch=null;
    Console.WriteLine($"SINGLE_ASSET_DECODE roundtrip={equal} exports={asset.Exports.Count}");
    return equal ? 0 : 3;
}
catch (Exception e)
{
    Console.Error.WriteLine("SINGLE_ASSET_DECODE FAILED: "+e.GetType().Name+" "+e.Message);
    return 2;
}
finally
{
    if(scratch!=null && File.Exists(scratch))File.Delete(scratch);
}
