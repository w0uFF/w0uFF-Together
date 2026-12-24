extends AcceptDialog
## Explicit, bounded selection of compatible local pose archives.
signal race_requested(names: PackedStringArray,model: String)
const GhostArchive=preload("res://ghost_archive.gd")
var model_choice: OptionButton
var rows: ItemList
var summary: Label
var previews: Array[Dictionary]=[]
var archive_directory:=GhostArchive.DIRECTORY

func _ready() -> void:
	title="Race saved ghosts"
	min_size=Vector2i(610,420)
	ok_button_text="Race selected"
	dialog_hide_on_ok=false
	get_ok_button().disabled=true
	add_cancel_button("Cancel")
	var content:=VBoxContainer.new()
	content.custom_minimum_size=Vector2(580,360)
	add_child(content)
	var label:=Label.new();label.text="Choose 1–10 local runs in the same movement model.";content.add_child(label)
	model_choice=OptionButton.new()
	for model in GhostArchive.MODELS:model_choice.add_item(model.capitalize())
	content.add_child(model_choice)
	rows=ItemList.new();rows.select_mode=ItemList.SELECT_MULTI;rows.custom_minimum_size.y=240;rows.size_flags_vertical=Control.SIZE_EXPAND_FILL;content.add_child(rows)
	summary=Label.new();summary.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART;content.add_child(summary)
	model_choice.item_selected.connect(func(_index):refresh())
	rows.multi_selected.connect(func(_index,_selected):update_selection())
	confirmed.connect(dispatch)

func open_library(directory: String=GhostArchive.DIRECTORY) -> void:
	archive_directory=directory;refresh();popup_centered()

func current_model() -> String:
	return GhostArchive.MODELS[model_choice.selected]

func refresh() -> void:
	rows.clear()
	previews=GhostArchive.list_previews(archive_directory,current_model())
	for p in previews:rows.add_item(GhostArchive.label_for_preview(p))
	update_selection()

func selected_names() -> PackedStringArray:
	var names:=PackedStringArray()
	for i in rows.get_selected_items():
		if i<0 or i>=previews.size():return PackedStringArray()
		names.append(str(previews[i].name))
	return names

func update_selection() -> void:
	var count:=selected_names().size()
	get_ok_button().disabled=count<1 or count>GhostArchive.MAX_GHOSTS
	if previews.is_empty():summary.text="No compatible saved ghosts. Record a run with F5 in Movement Lab."
	elif count>GhostArchive.MAX_GHOSTS:summary.text="Select at most 10 ghosts."
	else:summary.text="%d selected · %d recent compatible archives · Ctrl/Shift to select more." % [count,previews.size()]

func dispatch() -> void:
	var names:=selected_names()
	var validated:=GhostArchive.load_selected(archive_directory,names,current_model())
	if validated.size()!=names.size() or validated.is_empty():
		refresh();summary.text="The selected archives changed or could not be validated.";return
	hide();race_requested.emit(names,current_model())
