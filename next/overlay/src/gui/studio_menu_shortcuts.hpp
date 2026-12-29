#pragma once
#include <imgui.h>
#include <array>
#include <string>
#include <algorithm>
#include "features/studio_interface.hpp"
#include "gui/studio_controls.hpp"
namespace wouff {
enum class studio_menu_shortcut_action { none, primary, secondary, cancel, restore, toggle_startup };
struct studio_menu_shortcut_view {
    std::string primary,secondary;
    unsigned capture=0;
    bool show_startup=false,startup=false,secondary_conflict=false;
};
struct studio_shortcut_rect {ImVec2 min{},max{};};
struct studio_menu_shortcut_geometry {std::array<studio_shortcut_rect,4> controls{};std::array<unsigned,4> rows{};};
// Compact neutral controls use the exact Settings toggle's neutral palette.
// Keep keycaps at a measured natural width, not a fraction of the card.
inline bool studio_shortcut_keycap(const char* label,float width,bool active,bool warning=false){
    studio_push_control_colors(false,active);
    if(active||warning)ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(.96f,.75f,.39f,1.f));
    const bool clicked=ImGui::Button(label,{std::max(1.f,width),std::max(28.f,ImGui::GetFrameHeight())});
    if(active||warning)ImGui::PopStyleColor();
    ImGui::PopStyleColor(3);
    return clicked;
}
inline studio_menu_shortcut_action draw_studio_menu_shortcuts(const studio_menu_shortcut_view& v,
    studio_menu_shortcut_geometry* geometry=nullptr){
    using A=studio_menu_shortcut_action;
    A action=A::none;
    const auto& style=ImGui::GetStyle();
    const float available=std::max(1.f,ImGui::GetContentRegionAvail().x);
    const float left=ImGui::GetCursorPosX();
    const float gap=std::max(12.f,style.ItemSpacing.x);
    const float inner=std::max(6.f,style.ItemInnerSpacing.x);
    const auto text_width=[](const char* text){return ImGui::CalcTextSize(text,nullptr,true).x;};
    const auto natural_button=[&](const char* text){return text_width(text)+2.f*style.FramePadding.x+2.f;};
    const float key_width=std::max({66.f,natural_button(v.primary.c_str()),natural_button(v.secondary.c_str()),natural_button("Press key...")});
    const float reset_width=std::max(natural_button("Restore defaults"),natural_button("Cancel"));
    const float startup_width=std::max(183.f,text_width("Open menu at startup")+12.f+66.f+2.f);
    const float primary_inline=text_width("Primary")+inner+key_width,secondary_inline=text_width("Secondary")+inner+key_width;
    const float primary_stack=std::max(text_width("Primary"),key_width),secondary_stack=std::max(text_width("Secondary"),key_width);
    // Keep the key pair together on narrow cards by placing their labels
    // above their chips, rather than reverting to two full-width buttons.
    const bool labels_above=!studio_item_fits(primary_inline,available,secondary_inline,gap)&&
        studio_item_fits(primary_stack,available,secondary_stack,gap);
    const std::array<float,4> natural={labels_above?primary_stack:primary_inline,
        labels_above?secondary_stack:secondary_inline,reset_width,startup_width};
    const auto items=make_studio_compact_row(available,natural,gap);
    ImGui::PushID("menu_shortcut_controls");
    const auto begin=[&](unsigned index){
        if(index&&items[index].row==items[index-1].row)ImGui::SameLine(0.f,0.f);
        ImGui::SetCursorPosX(left+items[index].x);ImGui::BeginGroup();
        if(geometry)geometry->rows[index]=static_cast<unsigned>(items[index].row);
    };
    const auto end=[&](unsigned index){
        ImGui::EndGroup();
        if(geometry&&index==3)geometry->controls[index]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    };
    const auto keycap=[&](unsigned index,const char* label,const std::string& value,A edit){
        begin(index);
        const bool inline_label=!labels_above&&studio_item_fits(text_width(label),items[index].width,key_width,inner);
        if(inline_label)ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        if(inline_label)ImGui::SameLine(0.f,inner);
        const auto width=std::min(key_width,items[index].width);
        const std::string chip=(v.capture==index+1?"Press key...":value)+std::string(index==0?"###primary_key":"###secondary_key");
        if(studio_shortcut_keycap(chip.c_str(),width,v.capture==index+1,index==1&&v.secondary_conflict))action=edit;
        if(geometry)geometry->controls[index]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
        if(ImGui::IsItemHovered())ImGui::SetTooltip("%s shortcut. Click to change; Escape cancels.",label);
        end(index);
    };
    keycap(0,"Primary",v.primary,A::primary);
    keycap(1,"Secondary",v.secondary,A::secondary);
    begin(2);
    if(studio_shortcut_keycap(v.capture?"Cancel###restore":"Restore defaults###restore",items[2].width,false))action=v.capture?A::cancel:A::restore;
    if(geometry)geometry->controls[2]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",v.capture?"Keep the previous shortcut.":"Restore Insert and F1.");
    end(2);
    if(v.show_startup){
        begin(3);
        if(studio_toggle("Open menu at startup",v.startup,items[3].width))action=A::toggle_startup;
        end(3);
    }
    ImGui::PopID();
    return action;
}
} // namespace wouff
