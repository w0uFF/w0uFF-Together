#pragma once
#include <imgui.h>
#include "features/studio_interface.hpp"

namespace wouff {
    struct studio_card_visual {ImVec2 min{},max{};ImU32 accent=0;bool valid=false;};
    template<class Body>
    inline studio_card_visual studio_card(const char* id,const char* title,ImVec4 accent,float width,Body body){
        studio_card_visual result;
        ImGui::PushID(id);
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{15.f,12.f});
        ImGui::PushStyleColor(ImGuiCol_TableBorderStrong,ImVec4(.24f,.26f,.34f,1.f));
        constexpr ImGuiTableFlags flags=ImGuiTableFlags_BordersOuter|ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings;
        if(ImGui::BeginTable("##card",1,flags,{std::max(1.f,width),0.f})){
            ImGui::TableSetupColumn("##content",ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableNextRow();
            if(ImGui::TableSetColumnIndex(0)){
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg,ImGui::GetColorU32(ImVec4(.098f,.110f,.155f,1.f)));
                ImGui::PushStyleColor(ImGuiCol_Text,accent);ImGui::TextWrapped("%s",title);ImGui::PopStyleColor();
                ImGui::Spacing();ImGui::Separator();ImGui::Spacing();
                body();
            }
            ImGui::EndTable();
            const auto p=ImGui::GetItemRectMin(),end=ImGui::GetItemRectMax();
            if(end.y>p.y+6.f)ImGui::GetWindowDrawList()->AddRectFilled({p.x+1.f,p.y+3.f},{p.x+5.f,end.y-3.f},ImGui::GetColorU32(accent),2.f);
            result={p,end,ImGui::GetColorU32(accent),end.y>p.y+6.f&&end.x>p.x+6.f};
        }
        ImGui::PopStyleColor();ImGui::PopStyleVar();ImGui::PopID();return result;
    }

// The Studio state button palette is also the neutral keycap palette.
inline void studio_push_control_colors(bool value,bool awaiting=false){
    ImGui::PushStyleColor(ImGuiCol_Button,value?ImVec4(.18f,.39f,.31f,1.f):
        awaiting?ImVec4(.34f,.35f,.43f,1.f):ImVec4(.24f,.25f,.31f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,value?ImVec4(.24f,.49f,.39f,1.f):ImVec4(.34f,.35f,.43f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,value?ImVec4(.14f,.32f,.25f,1.f):ImVec4(.19f,.20f,.26f,1.f));
}

// Existing compact Settings/HUD state control, shared with the real
// shortcut-card fixture. This is the unchanged Studio toggle renderer.
inline bool studio_toggle(const char* label,bool value,float max_width=0.f){
        ImGui::PushID(label);
        const float height=std::max(28.f,ImGui::GetFrameHeight());
        const float left=ImGui::GetCursorPosX();
        const float available=std::max(1.f,ImGui::GetContentRegionAvail().x);
        const float region=max_width>0.f?std::min(available,max_width):available;
        auto row=wouff::make_studio_toggle_row(region);
        if(max_width>0.f&&region<max_width){row.inline_label=false;row.label_width=region;row.button_offset=0.f;}
        if(row.inline_label){
            ImGui::AlignTextToFramePadding();
            ImGui::PushTextWrapPos(left+row.label_width);
            ImGui::TextUnformatted(label);
            ImGui::PopTextWrapPos();
            ImGui::SameLine(0.f,0.f);
        }else ImGui::TextWrapped("%s",label);
        // Set the absolute local position after SameLine so nested table
        // offsets cannot shift the button. Every card uses the same inset.
        ImGui::SetCursorPosX(left+row.button_offset);
        studio_push_control_colors(value);
        const bool clicked=ImGui::Button(value?"ON###state":"OFF###state",
            {row.button_width,height});
        ImGui::PopStyleColor(3);ImGui::PopID();
        return clicked;
    }

} // namespace wouff
