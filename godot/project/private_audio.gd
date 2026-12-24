extends RefCounted
## Optional private owner-supplied WAV effects. No audio is bundled in a public
## source archive. Exact known pack hash prevents arbitrary archive extraction.
const DIRECTORY := "user://private_audio"
const PACK_SHA := "f10e915f7e19a89c62eca2a63fc4a0fac20e4f8495706c2ef41d686b7cf07f08"
const PACK_SIZE := 47786536
const JUMPS := ["Jump01.wav","Jump02.wav","Jump03.wav"]
const FOOTSTEPS := ["BareFootStep01.wav","brfoot03.wav","brfoot04.wav","brfoot05.wav"]
const HASHES := {
	"Jump01.wav":"d36ac5047aa05afc55b8ea9af288419fbd8acbb256012cde2dc6d9eb5244b265",
	"Jump02.wav":"114be285b0412db584ae7094a681b401c08ad73107dac7751eb6d9fd78da29b1",
	"Jump03.wav":"62d52e241d8d9c360a678146effbaaef00dbddedde73f984113cd4476b5908c7",
	"BareFootStep01.wav":"9d024223335b8c423100f1ba4d06c1ed0a84ec7a8766fd0f0f0c00a37f111921",
	"brfoot03.wav":"a7fe7b6c68bdbf01604cb26547958179dd2c489fca9597631e926fefe3a07576",
	"brfoot04.wav":"c9ba4d57b9a343ee98024255cc1f83b59dd6e98c963f447a8af2d6fa76ac1caf",
	"brfoot05.wav":"28bd2b60ba2952065721d5b30e7b988bc9a2edd3af09fd1eecca06f1b509324a"
}

static func sha(bytes: PackedByteArray) -> String:
	var context:=HashingContext.new()
	context.start(HashingContext.HASH_SHA256)
	context.update(bytes)
	return context.finish().hex_encode()

static func load_clip(name: String) -> AudioStreamWAV:
	if not HASHES.has(name):return null
	var file:=FileAccess.open(DIRECTORY.path_join(name),FileAccess.READ)
	if not file or file.get_length()>200000:return null
	var bytes:=file.get_buffer(file.get_length());file.close()
	if sha(bytes)!=HASHES[name]:return null
	return AudioStreamWAV.load_from_buffer(bytes)

static func load_clips(names: Array) -> Array[AudioStreamWAV]:
	var result: Array[AudioStreamWAV]=[]
	for name in names:
		var clip:=load_clip(name)
		if clip:result.append(clip)
	return result

static func import_pack(path: String) -> String:
	var input:=FileAccess.open(path,FileAccess.READ)
	if not input or input.get_length()!=PACK_SIZE:return "Not the supplied Audio.zip."
	input.close()
	if FileAccess.get_sha256(path)!=PACK_SHA:return "Archive checksum does not match the supplied private pack."
	var archive:=ZIPReader.new()
	if archive.open(path)!=OK:return "Cannot read archive."
	var selected: Dictionary={}
	for name in HASHES:
		var entry: String="Audio/"+name
		if not archive.file_exists(entry):archive.close();return "Missing verified effect."
		var bytes:=archive.read_file(entry)
		if bytes.size()>200000 or sha(bytes)!=HASHES[name] or not AudioStreamWAV.load_from_buffer(bytes):
			archive.close();return "Invalid effect; no files imported."
		selected[name]=bytes
	archive.close()
	if DirAccess.make_dir_recursive_absolute(DIRECTORY)!=OK:return "Cannot create local audio directory."
	for name in selected:
		var target:=DIRECTORY.path_join(name)
		if FileAccess.file_exists(target) and FileAccess.get_sha256(target)!=HASHES[name]:
			return "Existing different private audio file; nothing overwritten."
	for name in selected:
		var target:=DIRECTORY.path_join(name)
		if FileAccess.file_exists(target):continue
		var stage:=target+".tmp."+str(Time.get_ticks_usec())
		if FileAccess.file_exists(stage):return "Local staging collision; retry."
		var out:=FileAccess.open(stage,FileAccess.WRITE)
		if not out:return "Could not stage local effect."
		out.store_buffer(selected[name]);out.close()
		if FileAccess.get_sha256(stage)!=HASHES[name] or FileAccess.file_exists(target):
			DirAccess.remove_absolute(stage);return "Staging verification failed."
		if DirAccess.rename_absolute(stage,target)!=OK:
			DirAccess.remove_absolute(stage);return "Could not store local effect."
	return "7 private WAV effects verified. Movement Lab uses them locally."
