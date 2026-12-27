#pragma once
#include <algorithm>
#include <cstddef>
#include <span>
namespace wouff {
struct dashboard_back_geometry{float width,height;};
inline constexpr dashboard_back_geometry dashboard_back_slot(float available,float requested_width,float frame_height) noexcept{
    return {std::clamp(requested_width,1.f,std::max(1.f,available)),std::max(1.f,frame_height)};
}
struct dashboard_master_header_geometry{float button_x,button_y,button_width,height;bool inline_button;};
inline constexpr dashboard_master_header_geometry dashboard_master_header(float width,float title_width,float title_height,float max_button_width,float button_height,float gap_x,float gap_y) noexcept{
    width=std::max(1.f,width);const float button=std::clamp(max_button_width,1.f,width);
    const bool inline_button=width>=title_width+gap_x+button;
    return {inline_button?width-button:0.f,inline_button?0.f:title_height+gap_y,button,
        inline_button?std::max(title_height,button_height):title_height+gap_y+button_height,inline_button};
}
struct dashboard_summary_geometry{float status_width,status_y,context_y,details_x,details_y,details_width,height;bool inline_details;};
inline constexpr dashboard_summary_geometry dashboard_summary(float width,float line_height,float button_height,float requested_details_width,float gap_x,float gap_y) noexcept{
    width=std::max(1.f,width);line_height=std::max(1.f,line_height);button_height=std::max(line_height,button_height);
    const float button=std::clamp(requested_details_width,1.f,width);
    const bool inline_details=width>=140.f+gap_x+button;
    const float first=inline_details?button_height:line_height;
    const float context=first+gap_y;
    return {inline_details?width-button-gap_x:width,(first-line_height)*.5f,context,
        inline_details?width-button:0.f,inline_details?0.f:context+line_height+gap_y,button,
        inline_details?context+line_height:context+line_height+gap_y+button_height,inline_details};
}
inline constexpr std::size_t dashboard_fit_text(std::span<const float> measured,float width) noexcept{
    for(std::size_t i=0;i<measured.size();++i)if(measured[i]<=width)return i;
    return measured.empty()?0:measured.size()-1;
}
inline constexpr float dashboard_profile_status_height(float line_height) noexcept{return std::max(1.f,line_height);}
}
