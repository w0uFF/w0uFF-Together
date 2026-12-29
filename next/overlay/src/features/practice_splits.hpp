#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <locale>
#include <mutex>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
namespace wouff {
inline constexpr std::size_t split_max_segments=64;
inline constexpr int64_t split_max_ms=24ll*60*60*1000;
enum class split_gate { manual=0, altitude=1, sphere=2, sphere_above=3, corporate_checkpoint=4, native_finish=5 };
enum class split_state { idle, armed, running, complete, cancelled };
struct split_point {double x{},y{},z{};};
struct practice_segment {
    std::string name;
    split_gate gate=split_gate::manual;
    split_point target{};
    double radius=500.;
    int64_t pb_ms=-1,best_ms=-1;
    int64_t rta_pb_ms=-1,rta_best_ms=-1;
};
struct split_plan {
    std::string map;std::vector<practice_segment> segments;unsigned attempts=0;
    bool local_comparisons_only=false; // explicit reset: never resurrect linked source times
    unsigned rta_attempts=0;
};
inline split_plan migrate_rta_route_to_igt(split_plan plan){
    plan.rta_attempts=plan.attempts;
    plan.attempts=0;plan.local_comparisons_only=false;
    for(auto& segment:plan.segments){
        segment.rta_pb_ms=segment.pb_ms;segment.rta_best_ms=segment.best_ms;
        segment.pb_ms=-1;segment.best_ms=-1;
    }
    return plan;
}
struct split_context {
    int world=-1,pawn=-1,mode=-1,observed_igt_s=-1;
    std::string map;
    bool allowed=false;
    split_point position{};
    bool end_passed=false,end_launched=false;
};
struct split_view {
    split_state state=split_state::idle;
    split_plan plan;
    std::vector<int64_t> current;
    int64_t elapsed_ms=0;
    int observed_igt_s=-1;
    uint64_t revision=0,completion_revision=0;
    std::vector<int64_t> comparison_pb,comparison_best; // frozen at attempt start
    std::vector<int64_t> rta_current,rta_comparison_pb,rta_comparison_best;
    std::optional<int64_t> rta_elapsed_ms;
    bool compare_rta=false;
};
inline bool valid_split_map(std::string_view s){
    return !s.empty()&&s.size()<=96&&std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||c=='-';});
}
inline bool valid_split_name(std::string_view s){
    if(s.empty()||s.size()>96)return false;
    for(size_t i=0;i<s.size();){
        const unsigned char lead=static_cast<unsigned char>(s[i++]);
        unsigned scalar=lead,count=0,minimum=0;
        if(lead<0x80){if(lead<32||lead==127)return false;continue;}
        if(lead>=0xc2&&lead<=0xdf){scalar=lead&31;count=1;minimum=0x80;}
        else if(lead>=0xe0&&lead<=0xef){scalar=lead&15;count=2;minimum=0x800;}
        else if(lead>=0xf0&&lead<=0xf4){scalar=lead&7;count=3;minimum=0x10000;}
        else return false;
        if(i+count>s.size())return false;
        while(count--){const unsigned char byte=static_cast<unsigned char>(s[i++]);if((byte&0xc0)!=0x80)return false;scalar=(scalar<<6)|(byte&63);}
        if(scalar<minimum||scalar>0x10ffff||(scalar>=0xd800&&scalar<=0xdfff)||(scalar&0xffff)==0xfffe||(scalar&0xffff)==0xffff)return false;
    }
    return true;
}
inline bool valid_split_point(const split_point& p){
    return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&std::abs(p.x)<=1e8&&std::abs(p.y)<=1e8&&std::abs(p.z)<=1e8;
}
inline bool valid_segment(const practice_segment& s){
    const int kind=static_cast<int>(s.gate);
    return kind>=0&&kind<=5&&valid_split_name(s.name)&&valid_split_point(s.target)&&std::isfinite(s.radius)&&s.radius>=25&&s.radius<=10000&&
        s.pb_ms>=-1&&s.pb_ms<=split_max_ms&&s.best_ms>=-1&&s.best_ms<=split_max_ms&&
        s.rta_pb_ms>=-1&&s.rta_pb_ms<=split_max_ms&&s.rta_best_ms>=-1&&s.rta_best_ms<=split_max_ms;
}
inline bool valid_split_plan(const split_plan& p){
    if(!valid_split_map(p.map)||p.segments.empty()||p.segments.size()>split_max_segments||(p.attempts>10000000||p.rta_attempts>10000000))return false;
    bool have_pb=p.segments.front().pb_ms>=0;
    int64_t last=0,last_rta=0;
    for(const auto& s:p.segments){
        if(!valid_segment(s)||(s.pb_ms>=0)!=have_pb||((s.gate==split_gate::corporate_checkpoint||s.gate==split_gate::native_finish)&&p.map!="L_ReturnToHell_P"))return false;
        if(have_pb){if(s.pb_ms<last)return false;last=s.pb_ms;}
        if(s.rta_pb_ms>=0){if(s.rta_pb_ms<last_rta)return false;last_rta=s.rta_pb_ms;}
    }
    return true;
}
// Compare complete PBs before partial best-segment histories. Never combine clocks.
inline bool has_igt_comparisons(const split_plan& p){
    return std::any_of(p.segments.begin(),p.segments.end(),[](const auto& s){return s.pb_ms>=0||s.best_ms>=0;});
}
inline bool has_rta_comparisons(const split_plan& p){
    return std::any_of(p.segments.begin(),p.segments.end(),[](const auto& s){return s.rta_pb_ms>=0||s.rta_best_ms>=0;});
}
inline bool prefer_rta(const split_plan& p){
    if(p.segments.empty()||p.segments.back().pb_ms>=0)return false;
    return p.segments.back().rta_pb_ms>=0||(!has_igt_comparisons(p)&&has_rta_comparisons(p));
}
inline split_view split_comparison_view(split_view v){
    if(!v.compare_rta)return v;
    for(auto& segment:v.plan.segments){
        segment.pb_ms=segment.rta_pb_ms;segment.best_ms=segment.rta_best_ms;
    }
    v.plan.attempts=v.plan.rta_attempts;
    v.current=v.rta_current;v.comparison_pb=v.rta_comparison_pb;v.comparison_best=v.rta_comparison_best;
    v.elapsed_ms=v.rta_elapsed_ms.value_or(0);
    if(!v.rta_elapsed_ms&&(v.state==split_state::running||v.state==split_state::complete))v.state=split_state::cancelled;
    return v;
}
inline std::string classic_split_key(std::string text){
    for(char& c:text)if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');
    if(text.starts_with("the "))text.erase(0,4);
    // Allow only the conventional parenthesized numeric metres suffix.
    const auto suffix=text.rfind(" (");
    if(suffix!=std::string::npos&&text.ends_with("m)")){
        const auto numeric=std::string_view(text).substr(suffix+2,text.size()-suffix-4);
        if(!numeric.empty()&&std::all_of(numeric.begin(),numeric.end(),[](char c){return c>='0'&&c<='9';}))
            text.resize(suffix);
    }
    return text;
}
// Only recognized Corporate route labels are shortened; custom routes stay intact.
inline std::string corporate_split_name(std::string_view name){
    static constexpr std::pair<std::string_view,std::string_view> aliases[]={
        {"The Career Path (143m)","Career path"},
        {"Dumping Grounds (579m)","Dumping grounds"},
        {"Rush Hour (756m)","Rush hour"},
        {"Chains of Torment (945m)","Chains of torment"},
        {"Career Steps (1213m)","Career steps"},
        {"The Lower City (1448m)","Lower city"},
        {"The Concrete Jungle (1710m)","Concrete jungle"},
        {"On Top of the World (1908m)","World summit"},
        {"One with Nature (2034m)","One with nature"},
        {"The Container Yard (2321m)","Container yard"},
        {"The Path to Retirement (2550m)","Retirement path"},
        {"Finish","Lightbringer"},
    };
    const auto key=classic_split_key(std::string(name));
    for(const auto& [old_name,short_name]:aliases)
        if(key==classic_split_key(std::string(old_name))||key==classic_split_key(std::string(short_name)))return std::string(short_name);
    return std::string(name);
}
inline void normalize_corporate_split_names(split_plan& plan){
    if(plan.map!="L_ReturnToHell_P")return;
    for(auto& segment:plan.segments)segment.name=corporate_split_name(segment.name);
}
// A linked LiveSplit source is read-only. Reconcile only the very same
// ordered route; keep local gates and one coherent cumulative PB run.
inline bool merge_linked_split_comparisons(split_plan& imported,const split_plan& local){
    if(!valid_split_plan(imported)||!valid_split_plan(local)||imported.map!=local.map||imported.segments.size()!=local.segments.size())return false;
    for(size_t i=0;i<local.segments.size();++i){
        const auto& a=imported.segments[i].name;const auto& b=local.segments[i].name;
        if(a!=b&&(imported.map!="L_ReturnToHell_P"||corporate_split_name(a)!=corporate_split_name(b)))return false;
    }
    normalize_corporate_split_names(imported);
    const bool local_pb=local.segments.back().pb_ms>=0&&(imported.segments.back().pb_ms<0||local.segments.back().pb_ms<=imported.segments.back().pb_ms);
    const auto rta_pb_count=[](const split_plan& p){return std::count_if(p.segments.begin(),p.segments.end(),[](const auto& segment){return segment.rta_pb_ms>=0;});};
    const auto local_final=local.segments.back().rta_pb_ms,imported_final=imported.segments.back().rta_pb_ms;
    const bool local_rta_pb=local_final>=0?(imported_final<0||local_final<=imported_final):
        imported_final<0&&rta_pb_count(local)>rta_pb_count(imported);
    for(size_t i=0;i<local.segments.size();++i){
        auto& dst=imported.segments[i];const auto& src=local.segments[i];
        // Preserve hand-edited gates, but promote an old manual-only
        // Corporate import when recognized automatic gates are now available.
        if(!(src.gate==split_gate::manual&&(dst.gate==split_gate::corporate_checkpoint||dst.gate==split_gate::native_finish))){
            dst.gate=src.gate;dst.target=src.target;dst.radius=src.radius;
        }
        if(local.local_comparisons_only){
            dst.pb_ms=src.pb_ms;dst.best_ms=src.best_ms;dst.rta_pb_ms=src.rta_pb_ms;dst.rta_best_ms=src.rta_best_ms;
        }else{
            if(local_pb)dst.pb_ms=src.pb_ms;
            if(src.best_ms>=0&&(dst.best_ms<0||src.best_ms<dst.best_ms))dst.best_ms=src.best_ms;
            if(local_rta_pb)dst.rta_pb_ms=src.rta_pb_ms;
            if(src.rta_best_ms>=0&&(dst.rta_best_ms<0||src.rta_best_ms<dst.rta_best_ms))dst.rta_best_ms=src.rta_best_ms;
        }
    }
    imported.local_comparisons_only=local.local_comparisons_only;
    imported.attempts=local.local_comparisons_only?local.attempts:std::max(imported.attempts,local.attempts);
    imported.rta_attempts=local.local_comparisons_only?local.rta_attempts:std::max(imported.rta_attempts,local.rta_attempts);return true;
}
// A lobby import has an explicit target, so no native pawn is required.
// If a game starts during that picker, discard the stale result rather than
// applying an incorrect route or replacing an active attempt.
inline bool manual_split_import_context(bool from_lobby,bool live_map,std::string_view native_map,
        std::string_view target,std::string_view draft_map,bool timer_running){
    return valid_split_map(target)&&target==draft_map&&!timer_running&&
        (from_lobby?!live_map:(live_map&&native_map==target));
}
struct split_timing_update {split_plan plan;uint64_t revision=0,sequence=0;};
inline bool within_split_gate(const practice_segment& s,const split_point& p){
    if(!valid_split_point(p))return false;
    switch(s.gate){
        case split_gate::altitude:return p.z>=s.target.z;
        case split_gate::sphere:return std::hypot(p.x-s.target.x,p.y-s.target.y,p.z-s.target.z)<=s.radius;
        case split_gate::sphere_above:return p.z>=s.target.z&&std::hypot(p.x-s.target.x,p.y-s.target.y,p.z-s.target.z)<=s.radius;
        case split_gate::corporate_checkpoint:{
            const double dz=p.z-s.target.z;
            return (dz>=-150.&&std::hypot(p.x-s.target.x,p.y-s.target.y)<=s.radius)||dz>=4000.;
        }
        case split_gate::native_finish:return false; // requires a native flag edge
        default:return false;
    }
}
inline bool entering_split_gate(const practice_segment& s,const split_point& before,const split_point& after){
    // The supplied Corporate reference checks the current checkpoint's
    // level predicate, one split per observation, even after a cut bypasses it.
    if(s.gate==split_gate::corporate_checkpoint)return within_split_gate(s,after);
    return s.gate!=split_gate::manual&&s.gate!=split_gate::native_finish&&!within_split_gate(s,before)&&within_split_gate(s,after);
}
// Independently implemented practice preset using published legacy positional
// timing references: wRadion/xiaoxiao921, Chained Together ASL v2.3 (1.8.6).
// Never passed to the Godot TAS route planner; validate the triggers in current game.
inline split_plan classic_reference_plan(){
    using G=split_gate;
    return {"L_Game02",{
        {"Underworld",G::sphere,{48169.70,-6670.38,10415.32},1600},
        {"Hell cliffs",G::sphere,{58518.04,-5896.68,22762.73},600},
        {"Car race",G::sphere,{60736,-5806,34473},2000},
        {"Whispering vault",G::altitude,{0,0,47380},500},
        {"Subway station",G::sphere,{61164.22,-16430.15,66112.40},875},
        {"City",G::altitude,{0,0,114310},500},
        {"Over the buildings",G::altitude,{0,0,139850},500},
        {"Warehouse",G::altitude,{0,0,155996},500},
        {"Harbor",G::sphere_above,{58833.19,-10168.21,167476},4100},
        {"Temple",G::altitude,{0,0,209230},500},
        {"Asian shrine",G::altitude,{0,0,244140},500},
        {"Deities",G::sphere,{40703.73,-1902.68,278480.62},2270},
        {"Garden",G::sphere,{47610.46,-11083.54,334514.26},4200},
        {"Sun",G::sphere,{89000,-4500,373000},8500}
    },0};
}
// Coordinates and horizontal/height tolerances supplied in
// Corporate_Ladder_LiveSplit.zip (game build 17 December 2026).
// Lightbringer uses the native finish flag edge, not a position gate.
inline split_plan corporate_reference_plan(){
    using G=split_gate;
    return {"L_ReturnToHell_P",{
        {"Career path",G::corporate_checkpoint,{20708.4,1565.6,11949.9},2500},
        {"Dumping grounds",G::corporate_checkpoint,{27422.2,5982.7,55535.0},2500},
        {"Rush hour",G::corporate_checkpoint,{27672.2,9682.7,73235.0},2500},
        {"Chains of torment",G::corporate_checkpoint,{28767.7,5280.4,92146.2},2500},
        {"Career steps",G::corporate_checkpoint,{18622.2,1732.7,118985.0},2500},
        {"Lower city",G::corporate_checkpoint,{27672.2,4982.7,142485.0},2500},
        {"Concrete jungle",G::corporate_checkpoint,{24511.4,-85.0,168682.4},2500},
        {"World summit",G::corporate_checkpoint,{10847.2,-4186.3,188450.4},2500},
        {"One with nature",G::corporate_checkpoint,{29528.5,-2953.8,201062.1},2500},
        {"Container yard",G::corporate_checkpoint,{34044.8,-1224.7,229762.1},2500},
        {"Retirement path",G::corporate_checkpoint,{18312.6,8707.7,252612.4},2500},
        {"Lightbringer",G::native_finish,{},500}
    },0};
}
inline bool split_read_line(std::istream& in,std::string& line,size_t max){
    line.clear();char c{};
    while(in.get(c)){if(c=='\n')return true;if(c=='\r')return in.get(c)&&c=='\n';if(line.size()>=max)return false;line.push_back(c);}
    return !line.empty()&&in.eof();
}
inline bool write_split_plan(std::ostream& out,const split_plan& plan){
    if(!valid_split_plan(plan))return false;
    out.imbue(std::locale::classic());
    const bool dual=plan.rta_attempts||has_rta_comparisons(plan);
    out<<(dual?"WOUFF_SPLIT_PLAN_V3\n":plan.local_comparisons_only?"WOUFF_SPLIT_PLAN_V2\n":"WOUFF_SPLIT_PLAN_V1\n")<<plan.map<<' '<<plan.attempts<<' '<<plan.segments.size();
    if(dual)out<<' '<<int(plan.local_comparisons_only)<<' '<<plan.rta_attempts;
    else if(plan.local_comparisons_only)out<<" 1";
    out<<'\n'<<std::setprecision(17);
    for(const auto& s:plan.segments){
        out<<std::quoted(s.name)<<' '<<int(s.gate)<<' '<<s.target.x<<' '<<s.target.y<<' '<<s.target.z<<' '<<s.radius<<' '<<s.pb_ms<<' '<<s.best_ms;
        if(dual)out<<' '<<s.rta_pb_ms<<' '<<s.rta_best_ms;
        out<<'\n';
    }
    return out.good();
}
inline std::optional<split_plan> read_split_plan(std::istream& in){
    split_plan p;std::string line,extra;size_t count=0;
    if(!split_read_line(in,line,32)||(line!="WOUFF_SPLIT_PLAN_V1"&&line!="WOUFF_SPLIT_PLAN_V2"&&line!="WOUFF_SPLIT_PLAN_V3"))return {};
    const bool v2=line=="WOUFF_SPLIT_PLAN_V2",v3=line=="WOUFF_SPLIT_PLAN_V3";
    if(!split_read_line(in,line,200))return {};
    std::istringstream meta(line);meta.imbue(std::locale::classic());
    if(!(meta>>p.map>>p.attempts>>count)||!valid_split_map(p.map)||count==0||count>split_max_segments)return {};
    if(v2){int local=0;if(!(meta>>local)||local!=1)return {};p.local_comparisons_only=true;}
    if(v3){int local=0;if(!(meta>>local>>p.rta_attempts)||(local!=0&&local!=1))return {};p.local_comparisons_only=local!=0;}
    if(meta>>extra)return {};
    for(size_t i=0;i<count;++i){
        if(!split_read_line(in,line,512))return {};
        std::istringstream row(line);row.imbue(std::locale::classic());practice_segment s;int kind=0;
        if(!(row>>std::quoted(s.name)>>kind>>s.target.x>>s.target.y>>s.target.z>>s.radius>>s.pb_ms>>s.best_ms)||kind<0||kind>5)return {};
        if(v3&&!(row>>s.rta_pb_ms>>s.rta_best_ms))return {};
        if(row>>extra)return {};
        s.gate=static_cast<split_gate>(kind);if(!valid_segment(s))return {};p.segments.push_back(std::move(s));
    }
    if(in.peek()!=std::char_traits<char>::eof()||!valid_split_plan(p))return {};
    normalize_corporate_split_names(p);
    return p;
}
// The main clock keeps the original millisecond display. Rendering uses
// the widest digit advance for every cell; punctuation has its own fixed
// advance. Reserve two hour cells from the first frame, so the minute,
// second and millisecond fields never shift when hours first appear.
inline std::string split_main_timer_text(int64_t ms){
    if(ms<0)return "-";
    const auto h=ms/3600000,m=(ms/60000)%60,sec=(ms/1000)%60;
    std::ostringstream out;out.imbue(std::locale::classic());out<<std::setfill('0');
    if(h)out<<std::setw(2)<<h<<':';
    out<<std::setw(2)<<m<<':'<<std::setw(2)<<sec<<'.'<<std::setw(3)<<ms%1000;
    return out.str();
}
struct split_clock_cells {
    float digit,colon,dot,scale,total_width,hidden_hours_width;
    constexpr float advance(char c)const noexcept{return (c==':'?colon:c=='.'?dot:digit)*scale;}
};
constexpr split_clock_cells split_main_clock_cells(float available,float digit,float colon,float dot,std::size_t hours_digits=2) noexcept{
    hours_digits=std::max<std::size_t>(2,hours_digits);
    digit=std::max(1.f,digit);colon=std::max(1.f,colon);dot=std::max(1.f,dot);
    const float full=(7.f+static_cast<float>(hours_digits))*digit+2.f*colon+dot;
    const float scale=std::min(1.f,std::max(1.f,available)/full);
    return {digit,colon,dot,scale,full*scale,(static_cast<float>(hours_digits)*digit+colon)*scale};
}
constexpr std::size_t split_main_clock_hours_digits(std::string_view text) noexcept{
    return text.size()>10?text.size()-10:2;
}
constexpr float split_main_clock_start(const split_clock_cells& cells,float left,float available,bool align_right,bool has_hours) noexcept{
    return left+(align_right?std::max(0.f,available-cells.total_width):0.f)+(has_hours?0.f:cells.hidden_hours_width);
}
inline std::string split_time_text(int64_t ms,bool xml=false){
    if(ms<0)return "-";
    const auto h=ms/3600000,m=(ms/60000)%60,sec=(ms/1000)%60,frac=ms%1000;
    std::ostringstream out;out.imbue(std::locale::classic());out<<std::setfill('0');
    if(xml||h)out<<std::setw(2)<<h<<':';
    out<<std::setw(2)<<m<<':'<<std::setw(2)<<sec<<'.'<<std::setw(3)<<frac;
    return out.str();
}
// Keep comparisons tied to the PB that existed when the attempt began.
// Updating a PB on completion must not erase the winning deltas.
inline int64_t split_reference_pb(const split_view& v,size_t i){
    if(i>=v.plan.segments.size())return -1;
    return v.comparison_pb.size()==v.plan.segments.size()?v.comparison_pb[i]:v.plan.segments[i].pb_ms;
}
inline int64_t split_reference_best(const split_view& v,size_t i){
    if(i>=v.plan.segments.size())return -1;
    return v.comparison_best.size()==v.plan.segments.size()?v.comparison_best[i]:v.plan.segments[i].best_ms;
}
enum class split_pace_tone {neutral,ahead_gaining,ahead_losing,behind_gaining,behind_losing,gold,new_pb};
inline split_pace_tone split_delta_tone(int64_t delta,std::optional<int64_t> previous={}){
    if(delta==0)return split_pace_tone::neutral;
    if(delta<0)return previous&&delta>*previous?split_pace_tone::ahead_losing:split_pace_tone::ahead_gaining;
    return previous&&delta<*previous?split_pace_tone::behind_gaining:split_pace_tone::behind_losing;
}
struct split_row_comparison{
    std::optional<int64_t> delta_ms;
    split_pace_tone tone=split_pace_tone::neutral;
    bool best_segment=false;
};
inline split_row_comparison completed_split_comparison(const split_view& v,size_t i){
    split_row_comparison result;
    if(i>=v.current.size()||i>=v.plan.segments.size())return result;
    const auto pb=split_reference_pb(v,i);
    if(pb>=0){
        result.delta_ms=v.current[i]-pb;
        const auto prev_pb=i?split_reference_pb(v,i-1):0;
        const std::optional<int64_t> previous=prev_pb>=0?std::optional<int64_t>{(i?v.current[i-1]:0)-prev_pb}:std::nullopt;
        result.tone=split_delta_tone(*result.delta_ms,previous);
    }
    const auto best=split_reference_best(v,i),duration=v.current[i]-(i?v.current[i-1]:0);
    // Gold only for a valid recorded segment beating the pre-attempt best.
    result.best_segment=duration>=0&&v.comparison_best.size()==v.plan.segments.size()&&(best<0||duration<best);
    if(result.best_segment)result.tone=split_pace_tone::gold;
    return result;
}
// Stable width based on the longest split in the selected route. Reserve
// the timer and delta columns before handing remaining pixels to the name.
struct split_hud_columns {float width=336.f,name_end=156.f,delta_end=231.f,time_end=324.f;};
inline split_hud_columns make_split_hud_columns(float longest_name,float available_width){
    const float max_width=std::clamp(available_width-40.f,336.f,460.f);
    const float name=std::clamp(longest_name+8.f,144.f,max_width-192.f);
    const float width=name+192.f;
    return {width,12.f+name,87.f+name,width-12.f};
}
struct split_live_comparison{
    std::optional<int64_t> delta_ms;      // last confirmed or live cumulative difference
    std::optional<int64_t> target_gap_ms; // clock minus next PB target, not spatial progress
    split_pace_tone tone=split_pace_tone::neutral;
    bool live=false,personal_best=false,first_pb=false;
};
// Between gates we cannot measure spatial progress from .lss alone. Hold
// the last confirmed split delta until the running segment is losing time
// against the matching PB segment, or the next cumulative PB is exceeded.
inline split_live_comparison live_split_comparison(const split_view& v,int64_t elapsed,bool clock_running){
    split_live_comparison result;
    const auto n=v.plan.segments.size(),done=v.current.size();
    if(!n||done>n)return result;
    std::optional<int64_t> previous;
    if(done){
        const auto pb=split_reference_pb(v,done-1);
        if(pb>=0){previous=v.current.back()-pb;result.delta_ms=previous;
            std::optional<int64_t> prior;
            if(done>1&&split_reference_pb(v,done-2)>=0)prior=v.current[done-2]-split_reference_pb(v,done-2);
            result.tone=split_delta_tone(*previous,prior);
        }
    }
    if(v.state==split_state::complete&&done==n&&v.comparison_pb.size()==n){
        const auto old=split_reference_pb(v,n-1);
        result.first_pb=old<0;result.personal_best=result.first_pb||v.current.back()<old;
        if(result.personal_best)result.tone=split_pace_tone::new_pb;
        return result;
    }
    if(!clock_running||v.state!=split_state::running||done>=n)return result;
    const auto target=split_reference_pb(v,done);
    if(target<0)return result;
    // Render snapshots can lag a newly committed split by one frame.
    if(done)elapsed=std::max(elapsed,v.current.back());
    if(elapsed<0||elapsed>split_max_ms)return result;
    const auto gap=elapsed-target;
    result.target_gap_ms=gap;
    if(gap>0||gap>previous.value_or(0)){
        result.delta_ms=gap;result.live=true;
        result.tone=split_delta_tone(gap,previous.value_or(0));
    }
    return result;
}
// HUD presentation is derived from the same frozen comparison as the split
// engine. Do not invent a lead before the first checkpoint or use PB=0 as a loss.
enum class split_timer_hud_tone { neutral, ahead, behind };
inline split_timer_hud_tone timer_hud_tone(const split_view& v,const split_live_comparison& pace,bool running,bool stale=false){
    using T=split_timer_hud_tone;
    if(stale||v.state==split_state::cancelled)return T::neutral;
    const auto n=v.plan.segments.size();
    if(!n||(!running&&v.state!=split_state::complete))return T::neutral;
    const auto pb=split_reference_pb(v,n-1);
    if(pb<=0)return T::ahead;
    if(pace.delta_ms)return *pace.delta_ms<0?T::ahead:*pace.delta_ms>0?T::behind:T::neutral;
    return T::neutral;
}
struct split_hud_window {size_t first=0,last=0;};
inline split_hud_window make_split_hud_window(size_t count,size_t done,size_t capacity){
    if(!count||!capacity)return {};
    const auto shown=std::min(count,capacity);
    const auto active=std::min(done,count-1);
    const auto previous=shown/2;
    const auto first=std::min(active>previous?active-previous:0,count-shown);
    return {first,first+shown};
}
// Presentation only: keep timer/recording lifecycle independent of HUD visibility.
inline bool timer_hud_visible(bool enabled,bool menu_open,bool snapshot_valid,bool native_run,bool pawn_valid)noexcept{
    return enabled&&(menu_open||(snapshot_valid&&native_run&&pawn_valid));
}
struct split_hud_rows{
    split_hud_window window{};
    static constexpr float row_height=23.f,final_gap=40.f;
    bool separate_finish=false;
    float offset(size_t i)const noexcept{
        return row_height*static_cast<float>(i-window.first)+(separate_finish&&i+1==window.last?final_gap:0.f);
    }
    float height()const noexcept{
        return row_height*static_cast<float>(window.last-window.first)+(separate_finish?final_gap:0.f);
    }
};
inline split_hud_rows make_split_hud_rows(size_t count,size_t done,float available){
    auto capacity=static_cast<size_t>(std::max(1.f,std::floor(available/split_hud_rows::row_height)));
    auto window=make_split_hud_window(count,done,capacity);
    const auto separate=[&]{return window.last==count&&window.last-window.first>1;};
    while(separate()&&split_hud_rows::row_height*(window.last-window.first)+split_hud_rows::final_gap>available&&capacity>1)
        window=make_split_hud_window(count,done,--capacity);
    return {window,separate()};
}
struct split_hud_summary{
    std::optional<int64_t> previous_segment_delta_ms,sum_best_ms,best_possible_ms;
    bool previous_segment_gold=false;
};
inline split_hud_summary summarize_split_hud(const split_view& v,int64_t elapsed,bool running){
    split_hud_summary out;
    const auto n=v.plan.segments.size(),done=v.current.size();
    if(!n||done>n)return out;
    if(done){
        const auto i=done-1;const auto old=split_reference_pb(v,i),prev=i?split_reference_pb(v,i-1):0;
        if(old>=0&&prev>=0)out.previous_segment_delta_ms=(v.current[i]-(i?v.current[i-1]:0))-(old-prev);
        out.previous_segment_gold=completed_split_comparison(v,i).best_segment;
    }
    int64_t total=0;bool all=true;
    for(const auto& s:v.plan.segments){if(s.best_ms<0){all=false;break;}total+=s.best_ms;}
    if(all)out.sum_best_ms=total;
    if(v.state==split_state::complete&&done==n){out.best_possible_ms=v.current.back();return out;}
    if(v.state==split_state::cancelled)return out;
    if(!running||v.state!=split_state::running){if(!done)out.best_possible_ms=out.sum_best_ms;return out;}
    if(done>=n||elapsed<0)return out;
    const auto completed=done?v.current.back():0;
    const auto best_current=v.plan.segments[done].best_ms;
    if(best_current<0)return out;
    // The active segment cannot finish in less than its already elapsed time.
    int64_t projected=std::max(elapsed,completed+best_current);
    for(size_t i=done+1;i<n;++i){const auto best=v.plan.segments[i].best_ms;if(best<0)return out;projected+=best;}
    out.best_possible_ms=projected;
    return out;
}
inline std::string split_delta_text(int64_t ms){
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<(ms<0?'-':'+');const auto magnitude=ms<0?-ms:ms;
    if(magnitude>=60000)out<<split_time_text(magnitude);
    else out<<std::fixed<<std::setprecision(2)<<magnitude/1000.;
    return out.str();
}
// Compact HUD display follows the familiar LiveSplit convention. The full
// millisecond values remain in the comparison data, export and main timer.
inline std::string split_hud_time_text(int64_t ms){
    if(ms<0)return "-";
    const auto seconds=ms/1000;
    std::ostringstream out;out.imbue(std::locale::classic());
    if(seconds>=3600)out<<seconds/3600<<':'<<std::setfill('0')<<std::setw(2)<<(seconds/60)%60;
    else out<<seconds/60;
    out<<':'<<std::setfill('0')<<std::setw(2)<<seconds%60;
    return out.str();
}
inline std::string split_hud_delta_text(int64_t ms){
    const auto magnitude=ms<0?-ms:ms;
    std::ostringstream out;out.imbue(std::locale::classic());out<<(ms<0?'-':'+');
    if(magnitude>=60000)out<<split_hud_time_text(magnitude);
    else out<<std::fixed<<std::setprecision(1)<<magnitude/1000.;
    return out.str();
}
inline std::string xml_escape_split(std::string_view s){
    std::string out;for(char c:s){switch(c){case '&':out+="&amp;";break;case '<':out+="&lt;";break;case '>':out+="&gt;";break;case '"':out+="&quot;";break;case '\'':out+="&apos;";break;default:out+=c;}}
    return out;
}
// Standard LSS layout, real-time practice compared only. No invented IGT or leaderboard claims.
inline bool export_practice_lss(std::ostream& out,const split_plan& plan,bool game_time=false){
    if(!valid_split_plan(plan))return false;
    out<<"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Run version=\"1.7.0\">\n"
       <<"<GameIcon/><GameName>"<<(plan.map=="L_ReturnToHell_P"?"Chained Together - The Corporate Ladder":"Chained Together")<<"</GameName><CategoryName>Wouff private practice ("<<(game_time?(prefer_rta(plan)?"RTA":"IGT"):"RTA")<<")</CategoryName>"
       <<"<Metadata><Run id=\"\"/><Platform usesEmulator=\"False\">PC</Platform><Region/><Variables/></Metadata>"
       <<"<Offset>00:00:00</Offset><AttemptCount>"<<(game_time?std::max(plan.attempts,plan.rta_attempts):plan.attempts)<<"</AttemptCount><AttemptHistory/><Segments>\n";
    for(const auto& s:plan.segments){
        out<<"<Segment><Name>"<<xml_escape_split(s.name)<<"</Name><Icon/><SplitTimes><SplitTime name=\"Personal Best\">";
        const auto tag=game_time?"GameTime":"RealTime";
        if(s.pb_ms>=0)out<<'<'<<tag<<'>'<<split_time_text(s.pb_ms,true)<<"</"<<tag<<'>';
        if(game_time&&s.rta_pb_ms>=0)out<<"<RealTime>"<<split_time_text(s.rta_pb_ms,true)<<"</RealTime>";
        out<<"</SplitTime></SplitTimes><BestSegmentTime>";
        if(s.best_ms>=0)out<<'<'<<tag<<'>'<<split_time_text(s.best_ms,true)<<"</"<<tag<<'>';
        if(game_time&&s.rta_best_ms>=0)out<<"<RealTime>"<<split_time_text(s.rta_best_ms,true)<<"</RealTime>";
        out<<"</BestSegmentTime><SegmentHistory/></Segment>\n";
    }
    out<<"</Segments><AutoSplitterSettings/></Run>\n";return out.good();
}
class practice_timer {
    mutable std::mutex mutex_;
    split_plan plan_;
    std::vector<split_plan> map_drafts_;
    split_state state_=split_state::idle;
    split_context identity_;
    split_point previous_{};
    bool previous_end_passed_=false,previous_end_launched_=false;
    uint64_t start_=0,last_=0,last_wall_=0,revision_=0,completion_revision_=0;
    std::optional<split_plan> latest_completed_;
    std::vector<split_timing_update> pending_timing_;
    uint64_t timing_sequence_=0;
    bool auto_save_=true;
    void publish_timing(){
        if(!auto_save_)return;
        auto it=std::find_if(pending_timing_.begin(),pending_timing_.end(),[&](const auto& x){return x.plan.map==plan_.map;});
        split_timing_update update{plan_,revision_,++timing_sequence_};
        if(it!=pending_timing_.end())*it=std::move(update);
        else if(pending_timing_.size()<16)pending_timing_.push_back(std::move(update));
    }
    int64_t elapsed_=0;
    int observed_igt_=-1;
    std::vector<int64_t> current_,comparison_pb_,comparison_best_,rta_current_,rta_comparison_pb_,rta_comparison_best_;
    std::optional<int64_t> rta_elapsed_;
    bool compare_rta_=true,requested_rta_=true,requested_save_both_=true,save_both_attempt_=true;
    static bool valid(const split_context& c){return c.allowed&&c.world>=0&&c.pawn>=0&&c.mode>=0&&c.mode<=5&&valid_split_map(c.map)&&valid_split_point(c.position);}
    bool same(const split_context& c)const{return valid(c)&&c.world==identity_.world&&c.pawn==identity_.pawn&&c.mode==identity_.mode&&c.map==identity_.map;}
    bool active()const{return state_==split_state::armed||state_==split_state::running;}
    bool remember_current_map(){
        if(!valid_split_map(plan_.map))return true;
        auto it=std::find_if(map_drafts_.begin(),map_drafts_.end(),[&](const auto& item){return item.map==plan_.map;});
        if(it!=map_drafts_.end()){*it=plan_;return true;}
        if(map_drafts_.size()>=64)return false;
        map_drafts_.push_back(plan_);return true;
    }
    void clear_attempt(){current_.clear();comparison_pb_.clear();comparison_best_.clear();rta_current_.clear();rta_comparison_pb_.clear();rta_comparison_best_.clear();rta_elapsed_.reset();compare_rta_=requested_rta_;save_both_attempt_=requested_save_both_;elapsed_=0;}
    void install_plan(split_plan plan){plan_=std::move(plan);state_=split_state::idle;clear_attempt();++revision_;}
    void clear_comparisons(){for(auto& s:plan_.segments){s.pb_ms=-1;s.best_ms=-1;s.rta_pb_ms=-1;s.rta_best_ms=-1;}plan_.attempts=0;plan_.rta_attempts=0;++revision_;}
    void start_now(uint64_t now,const split_point& p,std::optional<uint64_t> rta={},std::optional<bool> active_rta={},std::optional<bool> save_both={}){
        state_=split_state::running;start_=last_=now;last_wall_=0;clear_attempt();
        previous_=p;previous_end_passed_=identity_.end_passed;previous_end_launched_=identity_.end_launched;
        compare_rta_=active_rta.value_or(requested_rta_);save_both_attempt_=save_both.value_or(requested_save_both_);
        if(rta&&*rta<=static_cast<uint64_t>(split_max_ms)){rta_elapsed_=static_cast<int64_t>(*rta);if((save_both_attempt_||compare_rta_)&&plan_.rta_attempts<10000000)++plan_.rta_attempts;}
        for(const auto& segment:plan_.segments){
            comparison_pb_.push_back(segment.pb_ms);comparison_best_.push_back(segment.best_ms);
            rta_comparison_pb_.push_back(segment.rta_pb_ms);rta_comparison_best_.push_back(segment.rta_best_ms);
        }
        if((save_both_attempt_||!compare_rta_)&&plan_.attempts<10000000)++plan_.attempts;++revision_;publish_timing();
    }
    void invalidate_rta(){rta_elapsed_.reset();rta_current_.clear();}
    void sample_rta(std::optional<uint64_t> rta){
        if(!rta_elapsed_)return;
        if(!rta||*rta>static_cast<uint64_t>(split_max_ms)||*rta<static_cast<uint64_t>(*rta_elapsed_)){
            invalidate_rta();return;
        }
        rta_elapsed_=static_cast<int64_t>(*rta);
    }
    void split_now(){
        if(state_!=split_state::running||current_.size()>=plan_.segments.size())return;
        auto& next=plan_.segments[current_.size()];
        const auto duration=elapsed_-(current_.empty()?0:current_.back());
        if((save_both_attempt_||!compare_rta_)&&(next.best_ms<0||duration<next.best_ms))next.best_ms=duration;
        current_.push_back(elapsed_);if(rta_elapsed_)rta_current_.push_back(*rta_elapsed_);++revision_;
        if(current_.size()==plan_.segments.size()){
            if((save_both_attempt_||!compare_rta_)&&(plan_.segments.back().pb_ms<0||elapsed_<plan_.segments.back().pb_ms))
                for(size_t i=0;i<current_.size();++i)plan_.segments[i].pb_ms=current_[i];
            // Commit RTA only when every clean gate was sampled in the same observed native run.
            if((save_both_attempt_||compare_rta_)&&rta_elapsed_&&rta_current_.size()==current_.size()){
                const bool new_pb=plan_.segments.back().rta_pb_ms<0||rta_current_.back()<plan_.segments.back().rta_pb_ms;
                for(size_t i=0;i<rta_current_.size();++i){
                    auto& segment=plan_.segments[i];const auto duration=rta_current_[i]-(i?rta_current_[i-1]:0);
                    if(segment.rta_best_ms<0||duration<segment.rta_best_ms)segment.rta_best_ms=duration;
                    if(new_pb)segment.rta_pb_ms=rta_current_[i];
                }
            }
            state_=split_state::complete;latest_completed_=plan_;completion_revision_=revision_;
        }
        publish_timing();
    }
public:
    // These are view/recording preferences, not clock origins. Changes are
    // latched for the next attempt; the active attempt keeps its method(s).
    void set_timing_preferences(bool rta,bool both){std::lock_guard lock(mutex_);requested_rta_=rta;requested_save_both_=both;}
    void set_auto_save(bool enabled){std::lock_guard lock(mutex_);auto_save_=enabled;if(!enabled)pending_timing_.clear();}
    std::vector<split_timing_update> take_timing_updates(){std::lock_guard lock(mutex_);std::vector<split_timing_update> result;result.swap(pending_timing_);return result;}
    split_state state()const{std::lock_guard lock(mutex_);return state_;}
    bool matches_map(std::string_view map)const{std::lock_guard lock(mutex_);return plan_.map==map;}
    split_view view()const{std::lock_guard lock(mutex_);return {state_,plan_,current_,elapsed_,observed_igt_,revision_,completion_revision_,comparison_pb_,comparison_best_,rta_current_,rta_comparison_pb_,rta_comparison_best_,rta_elapsed_,(state_==split_state::running||state_==split_state::complete||state_==split_state::cancelled)?compare_rta_:requested_rta_};}
    std::optional<uint64_t> completed_elapsed() const {std::lock_guard lock(mutex_);if(state_!=split_state::complete)return {};return static_cast<uint64_t>(elapsed_);}
    std::optional<std::pair<split_plan,uint64_t>> completed_plan() const {std::lock_guard lock(mutex_);if(!latest_completed_)return {};return std::pair{*latest_completed_,completion_revision_};}
    // Both the lobby editor and gameplay select from one synchronized draft
    // cache. An empty draft is remembered too; it must not resurrect old splits.
    bool select_map(std::string map,std::optional<split_plan> fallback={},bool native_switch=false,
                    std::optional<uint64_t> expected_revision={}){
        std::lock_guard lock(mutex_);
        if(!valid_split_map(map)||(expected_revision&&revision_!=*expected_revision))return false;
        if(plan_.map==map)return true;
        if(active()&&!native_switch)return false;
        if(fallback&&(!valid_split_plan(*fallback)||fallback->map!=map))return false;
        if(!remember_current_map())return false;
        auto it=std::find_if(map_drafts_.begin(),map_drafts_.end(),[&](const auto& item){return item.map==map;});
        if(it!=map_drafts_.end()){auto next=std::move(*it);map_drafts_.erase(it);install_plan(std::move(next));}
        else if(fallback)install_plan(std::move(*fallback));
        else install_plan({std::move(map),{},0});
        return true;
    }
    bool replace_plan(split_plan plan){
        std::lock_guard lock(mutex_);
        if(active()||!valid_split_plan(plan)||(plan_.map!=plan.map&&!remember_current_map()))return false;
        install_plan(std::move(plan));return true;
    }
    bool replace_plan_if_unchanged(split_plan plan,uint64_t revision,uint64_t completion){
        std::lock_guard lock(mutex_);if(active()||revision_!=revision||completion_revision_!=completion||!valid_split_plan(plan))return false;
        if(plan_.map!=plan.map&&!remember_current_map())return false;
        install_plan(std::move(plan));return true;
    }
    bool add_segment(std::string map,practice_segment item){
        std::lock_guard lock(mutex_);if(active()||!valid_split_map(map)||!valid_segment(item)||plan_.segments.size()>=split_max_segments)return false;
        if(!plan_.map.empty()&&plan_.map!=map)return false;
        if(static_cast<int>(item.gate)>=4&&map!="L_ReturnToHell_P")return false;
        plan_.map=std::move(map);plan_.segments.push_back(std::move(item));clear_comparisons();state_=split_state::idle;clear_attempt();return true;
    }
    bool edit_segment(size_t index,practice_segment item){
        std::lock_guard lock(mutex_);if(active()||index>=plan_.segments.size()||!valid_segment(item)||(static_cast<int>(item.gate)>=4&&plan_.map!="L_ReturnToHell_P"))return false;
        plan_.segments[index]=std::move(item);clear_comparisons();state_=split_state::idle;clear_attempt();return true;
    }
    bool remove_segment(size_t index){
        std::lock_guard lock(mutex_);if(active()||index>=plan_.segments.size())return false;
        plan_.segments.erase(plan_.segments.begin()+static_cast<std::ptrdiff_t>(index));clear_comparisons();state_=split_state::idle;clear_attempt();return true;
    }
    bool move_segment(size_t index,int direction){
        std::lock_guard lock(mutex_);
        if(active()||index>=plan_.segments.size()||(direction!=-1&&direction!=1))return false;
        if((direction<0&&index==0)||(direction>0&&index+1>=plan_.segments.size()))return false;
        const auto next=static_cast<size_t>(static_cast<std::ptrdiff_t>(index)+direction);
        std::swap(plan_.segments[index],plan_.segments[next]);clear_comparisons();state_=split_state::idle;clear_attempt();return true;
    }
    // Clear one or both independent drafts without changing the selected map.
    // Validate the entire requested scope before mutating any draft or queued save.
    using history_target=std::pair<std::string,std::optional<split_plan>>;
    std::optional<std::vector<split_view>> clear_timing_history_for_maps(
        uint64_t expected_revision,std::string_view expected_map,const std::vector<history_target>& targets){
        std::lock_guard lock(mutex_);
        if(active()||revision_!=expected_revision||plan_.map!=expected_map||targets.empty()||targets.size()>2)return {};
        auto drafts=map_drafts_;
        auto selected=plan_;
        std::vector<split_view> cleared;
        bool selected_cleared=false;
        for(const auto& [map,fallback]:targets){
            if(!valid_split_map(map))return {};
            if(std::any_of(cleared.begin(),cleared.end(),[&](const auto& v){return v.plan.map==map;}))return {};
            auto it=std::find_if(drafts.begin(),drafts.end(),[&](const auto& item){return item.map==map;});
            split_plan* target=nullptr;
            if(selected.map==map){target=&selected;selected_cleared=true;}
            else if(it!=drafts.end())target=&*it;
            else{
                if(!fallback||fallback->map!=map||!valid_split_plan(*fallback)||drafts.size()>=64)return {};
                drafts.push_back(*fallback);target=&drafts.back();
            }
            if(!valid_split_plan(*target))return {};
            for(auto& segment:target->segments){segment.pb_ms=-1;segment.best_ms=-1;segment.rta_pb_ms=-1;segment.rta_best_ms=-1;}
            target->attempts=0;target->rta_attempts=0;target->local_comparisons_only=true;
            split_view cleared_view;cleared_view.plan=*target;cleared_view.revision=revision_+1;
            cleared.push_back(std::move(cleared_view));
        }
        plan_=std::move(selected);map_drafts_=std::move(drafts);++revision_;
        if(selected_cleared){state_=split_state::idle;clear_attempt();}
        const auto affected=[&](std::string_view map){
            return std::any_of(cleared.begin(),cleared.end(),[&](const auto& v){return v.plan.map==map;});
        };
        pending_timing_.erase(std::remove_if(pending_timing_.begin(),pending_timing_.end(),
            [&](const auto& pending){return affected(pending.plan.map);}),pending_timing_.end());
        if(latest_completed_&&affected(latest_completed_->map))latest_completed_.reset();
        return cleared;
    }
    bool clear_timing_history(uint64_t expected_revision,std::string_view expected_map){
        return clear_timing_history_for_maps(expected_revision,expected_map,{{std::string(expected_map),{}}}).has_value();
    }
    bool clear_plan(){std::lock_guard lock(mutex_);if(active())return false;plan_.segments.clear();plan_.attempts=0;plan_.rta_attempts=0;state_=split_state::idle;clear_attempt();++revision_;return true;}
    bool arm(const split_context& ctx){
        std::lock_guard lock(mutex_);if(active()||!valid(ctx)||!valid_split_plan(plan_)||plan_.map!=ctx.map)return false;
        identity_=ctx;state_=split_state::armed;clear_attempt();return true;
    }
    // A native stopwatch start is authoritative even if the pawn appears one
    // snapshot later. Match its monotonic origin, without inventing passed gates.
    bool start_from_native(const split_context& ctx,uint64_t now,uint64_t elapsed,std::optional<uint64_t> wall={},std::optional<uint64_t> rta={},std::optional<bool> active_rta={},std::optional<bool> save_both={}){
        std::lock_guard lock(mutex_);if(!valid(ctx)||!valid_split_plan(plan_)||plan_.map!=ctx.map||elapsed>now||elapsed>static_cast<uint64_t>(split_max_ms))return false;
        identity_=ctx;start_now(now-elapsed,ctx.position,rta,active_rta,save_both);last_=now;last_wall_=wall.value_or(0);elapsed_=static_cast<int64_t>(elapsed);return true;
    }
    void reset(){std::lock_guard lock(mutex_);state_=split_state::idle;clear_attempt();}
    // A native finish edge may coincide with the game stopping its clock.
    // Accept only the explicit final native gate in the same live identity.
    bool observe_native_finish(const split_context& ctx,uint64_t now,bool discontinuity=false,bool autosplit=true,std::optional<uint64_t> wall={},std::optional<uint64_t> rta={}){
        std::lock_guard lock(mutex_);
        if(!autosplit||discontinuity||!same(ctx)||state_!=split_state::running||current_.size()>=plan_.segments.size()||
           current_.size()+1!=plan_.segments.size()||plan_.segments[current_.size()].gate!=split_gate::native_finish||ctx.map!="L_ReturnToHell_P"||
           now<last_||now-start_>static_cast<uint64_t>(split_max_ms)||(!wall&&now-last_>1000))return false;
        const bool edge=(ctx.end_passed&&!previous_end_passed_)||(ctx.end_launched&&!previous_end_launched_);
        previous_end_passed_=ctx.end_passed;previous_end_launched_=ctx.end_launched;
        if(!edge)return false;
        elapsed_=static_cast<int64_t>(now-start_);last_=now;sample_rta(rta);split_now();return true;
    }
    void cancel(){std::lock_guard lock(mutex_);if(active()){state_=split_state::cancelled;invalidate_rta();}observed_igt_=-1;}
    // manual_action begins an armed/idle practice attempt or marks the next split.
    // Movement arms the timer without requiring the menu to be clicked mid-run.
    void observe(const split_context& ctx,uint64_t now,bool movement,bool manual_action,bool discontinuity=false,bool autosplit=true,std::optional<uint64_t> wall={},std::optional<uint64_t> rta={}){
        std::lock_guard lock(mutex_);
        observed_igt_=ctx.allowed&&ctx.mode>=0&&ctx.mode<5&&ctx.observed_igt_s>=0?ctx.observed_igt_s:-1;
        if(discontinuity||!valid(ctx)|| (active()&&!same(ctx))){
            if(active()){state_=split_state::cancelled;invalidate_rta();}
            return;
        }
        if(manual_action&&!active()){
            if(valid_split_plan(plan_)&&plan_.map==ctx.map){identity_=ctx;start_now(now,ctx.position,rta);}return;
        }
        if(state_==split_state::armed&&(movement||manual_action)){identity_=ctx;start_now(now,ctx.position,rta);return;}
        if(state_!=split_state::running)return;
        if(now<last_||now-start_>static_cast<uint64_t>(split_max_ms)||(!wall&&now-last_>1000)){state_=split_state::cancelled;invalidate_rta();return;}
        // IGT may remain unchanged while the player is moving, or advance
        // several seconds between observations after Alt-Tab. Wall sample
        // gaps govern movement validation, never elapsed/recorded split time.
        const auto sample_gap=wall&&last_wall_&&*wall>=last_wall_?*wall-last_wall_:now-last_;
        const auto distance=std::hypot(ctx.position.x-previous_.x,ctx.position.y-previous_.y,ctx.position.z-previous_.z);
        if(distance>std::max(500.,15000.*double(sample_gap)/1000.)){state_=split_state::cancelled;invalidate_rta();return;}
        elapsed_=static_cast<int64_t>(now-start_);last_=now;last_wall_=wall.value_or(0);sample_rta(rta);
        const bool finish_edge=(ctx.end_passed&&!previous_end_passed_)||(ctx.end_launched&&!previous_end_launched_);
        if(current_.size()<plan_.segments.size()){
            const auto& segment=plan_.segments[current_.size()];
            const bool native_finish=segment.gate==split_gate::native_finish&&ctx.map=="L_ReturnToHell_P"&&finish_edge;
            if(manual_action||(autosplit&&(native_finish||(sample_gap<=1000&&entering_split_gate(segment,previous_,ctx.position)))))split_now();
        }
        previous_=ctx.position;previous_end_passed_=ctx.end_passed;previous_end_launched_=ctx.end_launched;
    }
};
enum class basic_timer_phase { waiting, running, stopped };
struct basic_timer_view {
    basic_timer_phase phase=basic_timer_phase::waiting;
    std::uint64_t elapsed_ms=0;
    bool matched_native_start=false;
    int observed_igt_s=-1;
    int observed_countdown_s=-1;
    bool native_igt_locked=false;
    bool completed=false;
    std::optional<uint64_t> final_rta_ms;
    std::optional<uint64_t> rta_elapsed_ms;
    bool timing_rta=true,save_both_timing_methods=true;
};
// Only the visual RTA readout extrapolates briefly between confirmed monotonic
// samples. Split times, native IGT/countdown and final elapsed are never altered.
struct basic_timer_display_view {std::uint64_t elapsed_ms=0;bool stale=false;};
inline basic_timer_display_view basic_timer_display(const basic_timer_view& view,std::uint64_t sampled_at,std::uint64_t now) noexcept {
    constexpr std::uint64_t max_visual_age=250;
    if(view.phase!=basic_timer_phase::running)return {view.elapsed_ms,false};
    if(!sampled_at||now<sampled_at)return {view.elapsed_ms,true};
    const auto age=now-sampled_at;
    if(age>max_visual_age)return {view.elapsed_ms,true};
    // Native IGT never extrapolates from wall time while rendering.
    return {view.elapsed_ms+(view.native_igt_locked?0:age),false};
}
// The selected display clock is separate from the native IGT gate clock.
// RTA is projected only briefly from an observed native GO sample; stale
// data freezes visibly until the next real sample rather than drifting.
struct selected_timer_display_view {std::optional<uint64_t> elapsed_ms;bool stale=false;};
inline selected_timer_display_view selected_timer_display(const basic_timer_view& view,uint64_t sampled_at,uint64_t now) noexcept {
    const auto igt=basic_timer_display(view,sampled_at,now);
    if(!view.timing_rta)return {igt.elapsed_ms,igt.stale};
    if(view.phase==basic_timer_phase::waiting)return {uint64_t{0},false};
    if(!view.rta_elapsed_ms)return {{},igt.stale};
    if(view.phase!=basic_timer_phase::running||igt.stale)return {view.rta_elapsed_ms,igt.stale};
    return {std::min(*view.rta_elapsed_ms+(now-sampled_at),static_cast<uint64_t>(split_max_ms)),false};
}
// The native upward timer and Race countdown both start when characters
// attach; GameBegun alone can be observed earlier. Race can begin independently
// of that flag. No game state is written by this predicate.
inline bool practice_native_running(int mode,bool begun,bool attached,int timer,bool finished,bool resetting=false)noexcept{
    return !resetting&&attached&&timer>0&&(mode==5 ? !finished : begun);
}
// UObject indices may be recycled during a same-map reload. Identify a new
// native world/GameState instance even if the package name and indices match.
class native_attempt_identity {
    std::uintptr_t world_=0,game_=0;
    int world_index_=-1,game_index_=-1,epoch_=0;
public:
    int observe(std::uintptr_t world,int world_index,std::uintptr_t game,int game_index) noexcept{
        if(!world||!game||world_index<0||game_index<0){
            world_=game_=0;world_index_=game_index_=-1;return -1;
        }
        if(world!=world_||game!=game_||world_index!=world_index_||game_index!=game_index_){
            world_=world;game_=game;world_index_=world_index;game_index_=game_index;
            epoch_=epoch_==2147483647?1:epoch_+1;
        }
        return epoch_;
    }
};
class basic_practice_timer {
    basic_timer_view state_{};
    bool enabled_=false,seen_wait_=false,previous_begun_=false;
    int world_=-1;
    std::uint64_t start_=0;
public:
    basic_timer_view view()const noexcept{return state_;}
    void finish_at(uint64_t elapsed)noexcept{
        if(state_.phase==basic_timer_phase::running){state_.elapsed_ms=elapsed;state_.phase=basic_timer_phase::stopped;}
    }
    // A native start edge arms a monotonic real-world clock. The IGT is
    // displayed only as a separate observation; it never drives elapsed_ms.
    bool observe(bool enabled,int world,bool begun,bool finished,int native_s,
                 std::uint64_t now,int action=0,int countdown_s=-1,bool resetting=false) noexcept {
        if(!enabled){*this=basic_practice_timer{};return false;}
        if(!enabled_){enabled_=true;state_={};world_=-1;seen_wait_=false;previous_begun_=false;}
        if(world<0){
            if(action==2||action==3){state_={};}
            else if(state_.phase==basic_timer_phase::running){if(now>=start_)state_.elapsed_ms=now-start_;state_.phase=basic_timer_phase::stopped;}
            world_=-1;previous_begun_=false;seen_wait_=true;return false;}
        if(world_!=world){
            const bool waiting_before=seen_wait_;
            world_=world;state_={};previous_begun_=false;seen_wait_=waiting_before||!begun;
        }
        state_.observed_igt_s=native_s;
        state_.observed_countdown_s=countdown_s;
        if(resetting){state_.phase=basic_timer_phase::waiting;state_.elapsed_ms=0;
            state_.matched_native_start=false;seen_wait_=true;previous_begun_=false;return false;}
        if(!begun){seen_wait_=true;if(state_.phase==basic_timer_phase::running){if(now>=start_)state_.elapsed_ms=now-start_;state_.phase=basic_timer_phase::stopped;}}
        if(action==2||action==3){state_.phase=basic_timer_phase::waiting;state_.elapsed_ms=0;state_.matched_native_start=false;previous_begun_=begun;return false;}
        const bool start_edge=begun&&!previous_begun_&&seen_wait_&&!finished;
        previous_begun_=begun;
        if(state_.phase==basic_timer_phase::running){
            if(now>=start_)state_.elapsed_ms=now-start_;
            if(finished||action==1||action==4)state_.phase=basic_timer_phase::stopped;
            return false;
        }
        if(action==4)return false;
        if(start_edge||((action==1||action==5)&&begun&&!finished)){
            state_.phase=basic_timer_phase::running;
            state_.matched_native_start=start_edge;
            state_.elapsed_ms=0;start_=now;seen_wait_=false;return true;
        }
        return false;
    }
};

// The authoritative game exposes whole seconds. Interpolate only inside the
// current native second using the world clock (which pauses with the game).
// Never accumulate real-world time, and never enter a second that the game
// has not reported. Subseconds are estimates; native whole seconds are exact.
// A native rescue pauses attachment/reset flags without necessarily starting
// a new attempt. Preserve the observed run while the same authoritative
// clock continues in the same world/mode; reset at an actual clock rollback.
struct native_run_continuity_result {bool hold=false,clock_reset=false;};
class native_run_continuity {
    int epoch_=-1,mode_=-1,seconds_=-1;bool live_=false,finished_=false;
public:
    native_run_continuity_result observe(int epoch,int mode,int seconds,bool native_live,bool finished)noexcept{
        if(epoch<0||mode<0){*this={};return {};}
        const bool changed_mode=epoch==epoch_&&mode_>=0&&mode!=mode_&&live_;
        if(epoch!=epoch_||mode!=mode_){*this={};epoch_=epoch;mode_=mode;}
        if(finished){live_=false;finished_=true;seconds_=seconds;return {};}
        const bool regression=live_&&seconds>0&&seconds_>0&&(mode==5?seconds>seconds_:seconds<seconds_);
        const bool new_after_finish=(finished_&&native_live)||changed_mode;
        if(regression||new_after_finish){
            live_=native_live;finished_=false;seconds_=seconds;return {false,true};
        }
        if(seconds<=0){live_=false;finished_=false;seconds_=seconds;return {};}
        if(native_live){live_=true;finished_=false;seconds_=seconds;return {};}
        if(live_){seconds_=seconds;return {true,false};}
        return {};
    }
};
// Only an explicit local native menu action can authorize a rescue. A game
// rescue dispatch inside that action may complete asynchronously; unrelated
// teleports and completed/no-op duplicates cannot increment the counter.
struct native_teleport_sample {
    split_point location{};
    bool teleporting=false,recently_teleported=false;
    std::optional<split_point> rescue_target,alternate_target;
};
class native_rescue_assist {
    int epoch_=-1,pawn_=-1;uint64_t deadline_=0;unsigned confirmed_=0,scope_=0;
    bool dispatched_=false,awaiting_=false,confirmed_request_=false;
    bool native_started_in_scope_=false,sample_valid_=false,failed_target_=false;
    native_teleport_sample click_{},last_{};
    split_point before_{},target_{},alternate_{};
    bool alternate_valid_=false;
    static constexpr uint64_t window_ms=5000;
    static bool within_rescue_distance(split_point a,split_point b,double tolerance=8.)noexcept{
        return valid_split_point(a)&&valid_split_point(b)&&std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<=tolerance;
    }
    void expire(uint64_t now)noexcept{
        if(deadline_&&now>deadline_){scope_=0;dispatched_=false;awaiting_=false;confirmed_request_=false;
            native_started_in_scope_=false;sample_valid_=false;failed_target_=false;deadline_=0;}
    }
    bool confirm_once()noexcept{
        if(confirmed_request_)return false;
        awaiting_=false;dispatched_=false;native_started_in_scope_=false;confirmed_request_=true;
        if(confirmed_<999999)++confirmed_;return true;
    }
public:
    void context(int epoch,int pawn,int mode,uint64_t now)noexcept{
        if(epoch<0||pawn<0||mode<0||mode==5||epoch!=epoch_||pawn!=pawn_){*this={};epoch_=epoch;pawn_=pawn;}
        expire(now);
    }
    bool begin_menu(int epoch,int pawn,int mode,uint64_t now,std::optional<native_teleport_sample> sample={})noexcept{
        context(epoch,pawn,mode,now);
        if(epoch<0||pawn<0||mode<0||mode==5)return false;
        // A W_Button event may broadcast the settings delegate inside it.
        // Both belong to one physical click, not two rescue requests.
        if(scope_&&deadline_){if(scope_>=8)return false;++scope_;return true;}
        scope_=1;deadline_=now+window_ms;dispatched_=awaiting_=confirmed_request_=native_started_in_scope_=failed_target_=false;
        sample_valid_=sample&&valid_split_point(sample->location);
        if(sample_valid_)click_=last_=*sample;
        return true;
    }
    void end_menu()noexcept{if(scope_)--scope_;}
    bool in_menu()const noexcept{return scope_!=0&&!confirmed_request_;}
    bool observing(uint64_t now)noexcept{expire(now);return deadline_&&!confirmed_request_;}
    void dispatch(uint64_t now)noexcept{expire(now);if(scope_&&!confirmed_request_)dispatched_=true;}
    bool begin_teleport(int epoch,int pawn,int mode,uint64_t now,split_point before,split_point target,std::optional<split_point> alternate={},bool refine=false)noexcept{
        context(epoch,pawn,mode,now);
        if(mode==5||!deadline_||(!scope_&&!awaiting_&&!native_started_in_scope_)||
            (awaiting_&&!refine)||confirmed_request_||!valid_split_point(before)||!valid_split_point(target))return false;
        // The local PC's Rescue(Srv) destination can be refined by the
        // subsequent exact pawn RescueTeleport location, without resetting
        // the original location or permitting a second counted request.
        if(awaiting_&&!scope_&&!within_rescue_distance(target,target_)&&(!alternate_valid_||!within_rescue_distance(target,alternate_)))return false;
        if(!awaiting_)before_=before;
        target_=target;alternate_valid_=alternate&&valid_split_point(*alternate);
        if(alternate_valid_)alternate_=*alternate;
        awaiting_=true;dispatched_=false;failed_target_=false;return true;
    }
    bool confirm_arrival(int epoch,int pawn,int mode,uint64_t now,split_point here)noexcept{
        context(epoch,pawn,mode,now);
        if(!awaiting_||within_rescue_distance(here,before_,1.)||(!within_rescue_distance(here,target_)&&(!alternate_valid_||!within_rescue_distance(here,alternate_))))return false;
        return confirm_once();
    }
    // A native BP can execute nested nodes entirely inside its outer
    // ProcessEvent. Observe native teleport flags at that exact event boundary
    // as well as native completion, rather than relying on nested ProcessEvent.
    // Unknown destination requires causal native state inside the click.
    // Delayed generic movement or a stale flag never qualifies.
    bool observe_native(int epoch,int pawn,int mode,uint64_t now,native_teleport_sample sample,bool completion=false)noexcept{
        context(epoch,pawn,mode,now);
        if(!deadline_||confirmed_request_||!valid_split_point(sample.location))return false;
        const bool teleport_edge=sample_valid_&&sample.teleporting&&!last_.teleporting;
        const bool recent_edge=sample_valid_&&sample.recently_teleported&&!last_.recently_teleported;
        const bool moved=sample_valid_&&!within_rescue_distance(sample.location,click_.location,1.);
        if(scope_&&(teleport_edge||recent_edge||(completion&&moved)))native_started_in_scope_=true;
        const bool ended_without_movement=sample_valid_&&last_.teleporting&&!sample.teleporting&&!sample.recently_teleported&&!moved;
        if(sample_valid_)last_=sample;
        // A newly assigned native RescueTransform inside the explicit click
        // is exact destination evidence even if the Blueprint skipped flags
        // between outer ProcessEvent entry/return. Never use a stale transform.
        if(scope_&&!failed_target_&&moved&&sample.rescue_target&&click_.rescue_target&&
            !within_rescue_distance(*sample.rescue_target,*click_.rescue_target,1.)&&
            (within_rescue_distance(sample.location,*sample.rescue_target)||
             (sample.alternate_target&&within_rescue_distance(sample.location,*sample.alternate_target))))return confirm_once();
        // Known exact destination: asynchronous arrival still requires a
        // native event/edge, not incidental movement into a checkpoint.
        if(awaiting_&&(completion||teleport_edge||recent_edge||
                (native_started_in_scope_&&sample.recently_teleported))){
            if(confirm_arrival(epoch,pawn,mode,now,sample.location))return true;
        }
        // No destination observed: only a transition inside the explicit
        // click can authorize, followed by moved native completion.
        if(!awaiting_&&!failed_target_&&native_started_in_scope_&&moved&&
            (recent_edge||completion))
            return confirm_once();
        if((ended_without_movement||(completion&&!moved))&&!awaiting_)native_started_in_scope_=false;
        return false;
    }
    // Called ONLY at return from a verified native menu button's synchronous
    // ProcessEvent on the game thread. No game tick occurred between entry
    // and return. A relocated same pawn is direct evidence of execution of
    // the explicit manual rescue, even when Blueprint nodes bypass hooks.
    // Generic per-tick movement, dispatch-only tokens and failed exact
    // setters must never use this path.
    bool confirm_menu_return(int epoch,int pawn,int mode,uint64_t now,const native_teleport_sample& sample)noexcept{
        context(epoch,pawn,mode,now);
        if(mode==5||!scope_||!deadline_||confirmed_request_||failed_target_||!sample_valid_||
            !valid_split_point(sample.location)||within_rescue_distance(sample.location,click_.location,1.))return false;
        if(awaiting_)return confirm_arrival(epoch,pawn,mode,now,sample.location);
        // No explicit target: reject sub-metre adjustment/jitter even at
        // this synchronous, verified manual menu boundary.
        if(within_rescue_distance(sample.location,click_.location,100.))return false;
        return confirm_once();
    }
    void reject_target()noexcept{awaiting_=false;alternate_valid_=false;native_started_in_scope_=false;failed_target_=true;}
    bool pending(uint64_t now)noexcept{expire(now);return !confirmed_request_&&(awaiting_||dispatched_||native_started_in_scope_);}
    unsigned consume()noexcept{const auto n=confirmed_;confirmed_=0;return n;}
};

struct run_assist_counts {unsigned fly=0,teleport=0;bool assisted()const noexcept{return fly||teleport;}};
class run_assist_counter{
    int world_=-1;bool live_=false,fly_=false,finished_=false;
    run_assist_counts counts_{};
public:
    run_assist_counts observe(int world,bool live,std::optional<bool> flying,unsigned successful_manual_tp=0,bool finished=false)noexcept{
        if(world<0||(!live&&!finished)){world_=world;live_=false;fly_=false;finished_=false;counts_={};return counts_;}
        if(world!=world_||!live_){world_=world;live_=true;fly_=false;finished_=false;counts_={};if(finished){finished_=true;return counts_;}}
        if(finished_)return counts_;
        if(flying){
            if(*flying&&!fly_&&counts_.fly<999999)++counts_.fly;
            fly_=*flying;
        }
        counts_.teleport+=std::min(successful_manual_tp,999999u-counts_.teleport);
        finished_=finished;
        return counts_;
    }
};
// Real Time uses the monotonic wall clock, independently of native IGT.
// A run observed only after GO has no reliable RTA origin.
class native_run_wall_timer {
    int world_=-1;
    bool waiting_=false,active_=false,completed_=false;
    uint64_t start_=0,last_=0;
    std::optional<uint64_t> result_;
public:
    std::optional<uint64_t> observe(int world,bool begun,bool finished,bool resetting,uint64_t now)noexcept{
        if(world<0){*this=native_run_wall_timer{};return {};}
        if(world!=world_||resetting){
            *this=native_run_wall_timer{};world_=world;
            if(resetting){waiting_=true;return {};}
        }
        if(completed_){
            if(finished||begun)return result_;
            waiting_=true;active_=false;completed_=false;result_.reset();return {};
        }
        if(finished){
            completed_=true;
            if(active_&&now>=last_)result_=now-start_;
            active_=false;return result_;
        }
        if(!begun){
            waiting_=true;active_=false;result_.reset();return {};
        }
        if(!active_){
            if(!waiting_)return {};
            start_=last_=now;active_=true;waiting_=false;
        }
        if(now<last_){active_=false;return {};}
        last_=now;
        return now-start_;
    }
};
class native_igt_sampler {
    int whole_=-1;
    double anchor_=0.;
    uint64_t value_=0;
public:
    std::optional<uint64_t> observe(int whole,double world_seconds)noexcept{
        if(whole<0||whole>split_max_ms/1000||whole<whole_)return {};
        const auto base=static_cast<uint64_t>(whole)*1000;
        if(whole!=whole_){whole_=whole;anchor_=world_seconds;value_=base;}
        else if(std::isfinite(world_seconds)&&std::isfinite(anchor_)&&world_seconds>=anchor_){
            const auto part=static_cast<uint64_t>(std::clamp(std::floor((world_seconds-anchor_)*1000.),0.,999.));
            value_=std::max(value_,base+part);
        }
        // Do not falsely extrapolate beyond maximum supported run time.
        return std::min(value_,static_cast<uint64_t>(split_max_ms));
    }
};
class native_practice_timer {
    basic_timer_view state_{};
    native_igt_sampler clock_;
    bool enabled_=false,seen_wait_=false,previous_begun_=false,rta_origin_valid_=false;
    int world_=-1,race_base_=-1;
    void reset_clock()noexcept{clock_={};race_base_=-1;}
public:
    basic_timer_view view()const noexcept{return state_;}
    void observe_timing_preferences(bool requested_rta,bool requested_both,std::optional<uint64_t> wall,bool started,bool was_running)noexcept{
        if(started||state_.phase==basic_timer_phase::waiting){state_.timing_rta=requested_rta;state_.save_both_timing_methods=requested_both;}
        if(state_.phase==basic_timer_phase::waiting){state_.rta_elapsed_ms.reset();rta_origin_valid_=false;return;}
        if(state_.completed){state_.rta_elapsed_ms=state_.final_rta_ms;return;}
        if(wall&&*wall>static_cast<uint64_t>(split_max_ms))wall.reset();
        if(started){rta_origin_valid_=wall.has_value();state_.rta_elapsed_ms=wall;return;}
        if(state_.phase==basic_timer_phase::running||was_running){
            // A lost or rebased wall origin cannot be recovered mid-attempt.
            // Keep IGT intact while making RTA unavailable for this run.
            if(!rta_origin_valid_||!wall||!state_.rta_elapsed_ms||*wall<*state_.rta_elapsed_ms){
                rta_origin_valid_=false;state_.rta_elapsed_ms.reset();return;
            }
            state_.rta_elapsed_ms=wall;
        }
    }
    void finish_at(uint64_t elapsed,std::optional<uint64_t> rta={})noexcept{
        if(state_.phase!=basic_timer_phase::waiting&&!state_.completed){
            state_.elapsed_ms=elapsed;state_.phase=basic_timer_phase::stopped;
            state_.completed=true;state_.final_rta_ms=rta;state_.rta_elapsed_ms=rta;
        }
    }
    bool observe(bool enabled,int world,bool begun,bool finished,int native_s,
                 double world_seconds,int action=0,int countdown_s=-1,bool resetting=false,int race_initial=-1)noexcept{
        if(!enabled){*this=native_practice_timer{};return false;}
        if(!enabled_){enabled_=true;state_={};world_=-1;seen_wait_=false;previous_begun_=false;}
        if(world<0){
            if(action==2||action==3)state_={};
            else if(state_.phase==basic_timer_phase::running)state_.phase=basic_timer_phase::stopped;
            state_.native_igt_locked=true;
            world_=-1;previous_begun_=false;seen_wait_=true;reset_clock();return false;
        }
        if(world_!=world){
            const bool waiting_before=seen_wait_;
            world_=world;state_={};previous_begun_=false;seen_wait_=waiting_before||!begun;
            reset_clock();
        }
        state_.native_igt_locked=true;state_.observed_igt_s=native_s;state_.observed_countdown_s=countdown_s;
        if(resetting){state_.phase=basic_timer_phase::waiting;state_.elapsed_ms=0;
            state_.matched_native_start=false;state_.completed=false;state_.final_rta_ms.reset();seen_wait_=true;previous_begun_=false;reset_clock();return false;}
        if(action==2||action==3){state_.phase=basic_timer_phase::waiting;state_.elapsed_ms=0;
            state_.matched_native_start=false;state_.completed=false;state_.final_rta_ms.reset();previous_begun_=begun;reset_clock();return false;}
        const bool start_edge=begun&&!previous_begun_&&seen_wait_&&!finished;
        previous_begun_=begun;
        if(!begun){
            seen_wait_=true;
            // Race completes at native zero. Preserve the final exact elapsed.
            if(state_.phase==basic_timer_phase::running){
                if(finished){
                    const int end_seconds=countdown_s==0&&race_base_>=0?race_base_:native_s;
                    if(auto end=clock_.observe(end_seconds,world_seconds))state_.elapsed_ms=*end;
                }
                state_.phase=basic_timer_phase::stopped;
            }
            return false;
        }
        const bool start=start_edge||((action==1||action==5)&&!finished&&state_.phase!=basic_timer_phase::running);
        if(state_.phase!=basic_timer_phase::running&&!start)return false;
        if(start_edge)reset_clock();
        int elapsed_seconds=native_s;
        if(countdown_s>=0){
            // The host's initial countdown is usable when it agrees with the
            // first observed live sample. For clients without a replicated
            // custom duration, latch the observed GO countdown instead.
            if(race_base_<0)race_base_=race_initial>=countdown_s&&race_initial-countdown_s<=2?race_initial:countdown_s;
            if(countdown_s>race_base_){reset_clock();state_.phase=basic_timer_phase::stopped;return false;}
            elapsed_seconds=race_base_-countdown_s;
        }
        const auto elapsed=clock_.observe(elapsed_seconds,world_seconds);
        if(!elapsed){state_.phase=basic_timer_phase::stopped;return false;}
        state_.elapsed_ms=*elapsed;
        if(start){state_.phase=basic_timer_phase::running;state_.matched_native_start=start_edge;state_.completed=false;state_.final_rta_ms.reset();seen_wait_=false;return true;}
        if(finished||action==1||action==4)state_.phase=basic_timer_phase::stopped;
        return false;
    }
};

}
