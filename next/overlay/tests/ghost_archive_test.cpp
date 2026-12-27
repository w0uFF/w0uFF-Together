#include "features/ghost_archive.hpp"
#include "features/ghost_trash_policy.hpp"
#include "features/ghost_legacy_climb.hpp"
#include <cassert>
#include <sstream>
#include <limits>
#include <random>
using namespace wouff;
int main(){
    const auto trashed=ghost_trash_name(L"original.wghost",100000,1);
    assert(ghost_trash_removed_at(trashed)==100000);
    assert(!ghost_trash_expired(trashed,99999));
    assert(!ghost_trash_expired(trashed,186399));
    assert(ghost_trash_expired(trashed,186400));
    assert(!ghost_trash_removed_at(L"original.wghost"));
    assert(!ghost_trash_removed_at(L"WouffTrash-v1_18446744073709551616_1_original.wghost"));
    assert(!ghost_trash_removed_at(L"WouffTrash-v1_100000_bad_original.wghost"));
    assert(!ghost_trash_removed_at(L"WouffTrash-v1_100000_1_../original.wghost"));
    assert(!ghost_trash_expired(L"original.wghost",9999999));
    const std::filesystem::path trash="Ghosts/Trash";
    assert(ghost_trash_direct_archive(trash,trash/"one.wghost"));
    assert(!ghost_trash_direct_archive(trash,"Ghosts/one.wghost"));
    assert(!ghost_trash_direct_archive(trash,trash/"nested"/"one.wghost"));
    assert(!ghost_trash_direct_archive(trash,trash/"one.txt"));

    assert(std::abs(smooth_ghost_yaw(179.,-179.,.05)+179.)<1e-8);
    assert(std::abs(legacy_ghost_heading(30.,0.,0.,.05,-90.)-30.)<1e-8);
    assert(std::abs(legacy_ghost_heading(0.,100.,0.,.05,-90.)+15.)<1e-8);
    ghost_run metadata{"Classic","Build","Owner",false,{{0,0,0,3000,0},{50,10,0,3100,20},{100,5000,0,9000,25,true},{150,5010,0,8900,30}}};
    metadata.floor_cm=2790.;metadata.player="w0uFF";metadata.body_yaw=true;
    std::stringstream v2;assert(write_ghost_archive(v2,metadata));
    auto header=read_ghost_preview(v2);assert(header&&header->summary&&header->summary->peak_z_cm==9000&&header->summary->duration_ms==150&&header->summary->player=="w0uFF"&&header->summary->body_yaw);
    v2.clear();v2.seekg(0);auto decoded=read_ghost_archive(v2);assert(decoded&&decoded->poses[2].cut&&decoded->body_yaw&&decoded->player=="w0uFF");
    auto before=ghost_sample(*decoded,75);assert(before&&before->x==10&&before->z==3100);
    auto after=ghost_sample(*decoded,100);assert(after&&after->x==5000&&after->cut);
    assert(!valid_ghost_player("bad\nname"));assert(valid_ghost_player("w0uFF"));
    assert(decode_ghost_player(encode_ghost_player("w0uFF")).value()=="w0uFF");
    assert(!decode_ghost_player("ff"));
    std::stringstream wrong_summary("WOUFF_GHOST_V2\nClassic Build A 0 2\n50 50 9999 1 0 1 -\n0 0 0 0 0 0\n50 0 0 100 0 0\n");assert(!read_ghost_archive(wrong_summary));
    assert(ghost_height_m(10958.4,2790.4).has_value());
    assert(std::abs(*ghost_height_m(10958.4,2790.4)-81.68)<1e-8);
    assert(*ghost_height_m(100,200)==-1.0);
    assert(!ghost_height_m(NAN,0));
    assert(!ghost_height_m(0,INFINITY));
    assert(ghost_map_identity("L_Game02",false,"",false,"")=="L_Game02");
    assert(ghost_map_identity("L_ReturnToHell_P",false,"0",false,"None")=="L_ReturnToHell_P");
    const auto workshop_a=ghost_map_identity("L_Game02",true,"1234567890",true,"1234567890");
    const auto workshop_b=ghost_map_identity("L_Game02",true,"1234567891",true,"1234567891");
    assert(workshop_a=="Workshop_1234567890"&&workshop_b=="Workshop_1234567891"&&workshop_a!=workshop_b);
    assert(ghost_map_identity("L_Game02",false,"1234567890",false,"")==workshop_a);
    assert(ghost_map_identity("Wrapper",true,"",true,"1234567890")==workshop_a);
    assert(ghost_map_identity("L_Game02",true,"123",true,"456").empty());
    assert(ghost_map_identity("L_Game02",true,"",true,"").empty());
    assert(ghost_map_identity("UnknownWrapper",false,"",false,"").empty());
    assert(ghost_map_identity("L_Game02",true,"18446744073709551616",false,"").empty());
    assert(ghost_map_display(workshop_a)=="Workshop 1234567890");
    assert(ghost_map_filename("Workshop_18446744073709551615")=="Workshop_18446744073709551615");
    ghost_run workshop_record{workshop_a,"Build","Run",false,{{0,0,0,300,0}}};
    assert(ghost_compatible(workshop_record,workshop_a,"Build",{0,0,0,300,0}));
    assert(!ghost_compatible(workshop_record,workshop_b,"Build",{0,0,0,300,0}));
    assert(!ghost_compatible(workshop_record,"L_Game02","Build",{0,0,0,300,0}));

    assert(ghost_player_lead_m(1230.,1000.)==2.3);
    assert(ghost_player_lead_m(1000.,1230.)==-2.3);
    assert(ghost_player_lead_m(1000.,1000.)==0.);
    assert(ghost_player_lead_m(1000.,1004.)==0.);
    assert(!std::signbit(*ghost_player_lead_m(1000.,1004.)));
    assert(ghost_player_lead_m(-200.,-300.)==1.);
    assert(!ghost_player_lead_m(NAN,0.));
    assert(!ghost_player_lead_m(0.,INFINITY));

    ghost_run r{"Map_A","SteamBuild_123","Practice_1",false,{{0,0,0,100,170},{50,10,20,110,-170},{100,30,40,130,-160}}};
    assert(valid_ghost_run(r));
    std::stringstream s;assert(write_ghost_archive(s,r));auto parsed=read_ghost_archive(s);
    assert(parsed&&parsed->poses.size()==3&&parsed->map_key==r.map_key);
    auto mid=ghost_sample(*parsed,25);assert(mid&&mid->x==5&&mid->y==10&&mid->z==105&&std::abs(mid->yaw)==180);
    assert(!ghost_sample(*parsed,101));
    assert(ghost_compatible(*parsed,"Map_A","SteamBuild_123",{0,100,0,100,0}));
    assert(!ghost_compatible(*parsed,"Map_B","SteamBuild_123",{0,0,0,100,0}));
    assert(!ghost_compatible(*parsed,"Map_A","SteamBuild_124",{0,0,0,100,0}));
    assert(!ghost_compatible(*parsed,"Map_A","SteamBuild_123",{0,500,0,100,0}));
    auto bad=r;bad.poses[1].elapsed_ms=0;assert(!valid_ghost_run(bad));
    bad=r;bad.poses[1].z=std::numeric_limits<double>::quiet_NaN();assert(!valid_ghost_run(bad));
    bad=r;bad.label="../path";assert(!valid_ghost_run(bad));
    bad=r;bad.poses[2].elapsed_ms=1000;assert(valid_ghost_run(bad));assert(!ghost_sample(bad,500));
    std::stringstream excess("WOUFF_GHOST_V1\nMap_A Build Label 0 999999999\n");assert(!read_ghost_archive(excess));
    std::stringstream duplicate("WOUFF_GHOST_V1\nMap_A Build Label 0 2\n0 0 0 0 0\n0 0 0 0 0\n");assert(!read_ghost_archive(duplicate));
    std::stringstream trailing("WOUFF_GHOST_V1\nMap_A Build Label 0 1\n0 0 0 0 0\nadditional data\n");assert(!read_ghost_archive(trailing));
    std::stringstream oversize("WOUFF_GHOST_V1\n"+std::string(400,'a'));assert(!read_ghost_archive(oversize));

    std::stringstream preview_stream;assert(write_ghost_archive(preview_stream,r));
    auto preview=read_ghost_preview(preview_stream);
    assert(preview&&preview->pose_count==3&&preview->start.z==100&&preview->label=="Practice_1");
    assert(ghost_preview_compatible(*preview,"Map_A","SteamBuild_123",{0,100,0,100,0}));
    assert(!ghost_preview_compatible(*preview,"Map_B","SteamBuild_123",{0,0,0,100,0}));
    assert(!ghost_preview_compatible(*preview,"Map_A","SteamBuild_123",{0,201,0,100,0}));
    // Preview accepts only a header and first row; complete parsing still rejects malformed tail.
    std::stringstream malformed_preview("WOUFF_GHOST_V1\nMap Build Run 0 2\n0 0 0 0 0\ninvalid\n");
    assert(read_ghost_preview(malformed_preview));
    malformed_preview.clear();malformed_preview.seekg(0);assert(!read_ghost_archive(malformed_preview));
    std::stringstream bad_first("WOUFF_GHOST_V1\nMap Build Run 0 1\n50 0 0 0 0\n");
    assert(!read_ghost_preview(bad_first));

    // Deterministic malformed-file regression; never trusts input metadata.
    std::mt19937 rng(17313);
    const std::string base="WOUFF_GHOST_V1\nMap Build Run 0 3\n0 0 0 0 0\n50 1 2 3 4\n100 5 6 7 8\n";
    for(int i=0;i<20000;++i){
        auto text=base;
        const int edits=1+int(rng()%5);
        for(int j=0;j<edits;++j){
            const auto at=static_cast<size_t>(rng()%text.size());
            if(rng()%3==0)text.insert(at,1,char(rng()%128));
            else if(rng()%3==0)text.erase(at,1);
            else text[at]=char(rng()%128);
        }
        std::stringstream in(text);auto result=read_ghost_archive(in);
        if(result){assert(valid_ghost_run(*result));std::stringstream out;assert(write_ghost_archive(out,*result));assert(read_ghost_archive(out));}
    }
    auto faster=r;faster.poses[1].z=300;faster.poses[2].z=300;
    auto higher=r;higher.poses[2].z=450;
    auto slower=faster;slower.poses[1].z=200;
    assert(better_ghost(rank_ghost(higher),rank_ghost(faster)));
    assert(better_ghost(rank_ghost(faster),rank_ghost(slower)));
    auto transfer_label=make_imported_ghost_label(std::string(96,'a'),"12345_1");
    assert(transfer_label&&valid_ghost_token(*transfer_label)&&imported_ghost_label(*transfer_label));
    assert(!make_imported_ghost_label("../evil","42"));assert(!make_imported_ghost_label("Good","../bad"));
    std::stringstream transfer;assert(write_ghost_archive(transfer,r));
    auto shared=parse_ghost_transfer(transfer.str(),r.build_key);assert(shared&&shared->poses.size()==r.poses.size());
    assert(!parse_ghost_transfer(transfer.str(),"OtherSDK"));
    assert(!parse_ghost_transfer(transfer.str()+"extra",r.build_key));
    assert(!parse_ghost_transfer(std::string(ghost_transfer_max_bytes+1,'x'),r.build_key));
    ghost_run named{"L_Game02","SDK","Run_123",false,{{0,0,0,0,0},{135123,0,0,24500,0}},0.,"w0uFF",false};
    assert(ghost_file_basename(named)=="w0uFF_1st_map_245m_02m15s123ms_Run_123");
    named.player="a/b:c";named.floor_cm.reset();named.label="Assisted_Run_123";
    assert(ghost_file_basename(named)=="a_b_c_1st_map_245m_gain_02m15s123ms_Assisted_Run_123");
    named.body_yaw=true;named.body_pitch=true;
    named.poses.front().pitch=15.;
    named.poses.back().pitch=45.;
    std::stringstream pitch_archive;assert(write_ghost_archive(pitch_archive,named));
    assert(pitch_archive.str().starts_with("WOUFF_GHOST_V3"));
    auto pitch_run=read_ghost_archive(pitch_archive);
    assert(pitch_run&&pitch_run->body_pitch&&pitch_run->poses.back().pitch==45.);
    auto midpoint=ghost_sample(*pitch_run,67561);assert(!midpoint); // too large a sampling gap
    named.poses.back().elapsed_ms=100;auto smooth=ghost_sample(named,50);assert(smooth&&smooth->pitch==30.);
    named.body_yaw=false;assert(!valid_ghost_run(named));
    ghost_motion_state motion;
    motion.observe(55,0,0,.1,false);assert(motion.kind==ghost_anim_kind::run);
    motion.observe(0,0,0,0,false);assert(motion.kind==ghost_anim_kind::run);
    motion.observe(0,0,40,.1,false);assert(motion.kind==ghost_anim_kind::rise);
    motion.observe(0,0,-40,.1,false);assert(motion.kind==ghost_anim_kind::fall);
    motion.observe(1000,0,0,.1,true);assert(motion.kind==ghost_anim_kind::idle);
    assert(ghost_animation_score("ALS_N_Run_F",ghost_anim_kind::run)>ghost_animation_score("A_M_Walk",ghost_anim_kind::run));
    assert(!ghost_animation_score("Run_Stop",ghost_anim_kind::run));
    assert(!ghost_animation_score("A_M_Idle",ghost_anim_kind::run));
    assert(ghost_animation_score("Jump_Loop",ghost_anim_kind::rise)>0);
    assert(ghost_animation_score("Ladder_Climb_Loop",ghost_anim_kind::climb)>0);
    assert(!ghost_animation_score("Ladder_Climb_Loop",ghost_anim_kind::run));
    assert(!ghost_animation_score("Climb_Idle",ghost_anim_kind::idle));
    ghost_native_motion real{};real.climbing=true;real.jumping=true;
    assert(classify_native_motion(real,400.)==ghost_anim_kind::climb);
    real.climbing=false;real.swimming=true;
    assert(classify_native_motion(real,400.)==ghost_anim_kind::swim);
    real.swimming=false;real.jumping=false;real.grounded=true;
    assert(classify_native_motion(real,300.)==ghost_anim_kind::idle); // lift
    real.moving=true;real.sprinting=true;
    assert(classify_native_motion(real,0.)==ghost_anim_kind::sprint);
    assert(ghost_mantle_kind("ALS_N_Mantle_1m_Montage_LH")==ghost_anim_kind::mantle_low);
    assert(ghost_mantle_kind("ALS_N_Mantle_2m_Montage_Default")==ghost_anim_kind::mantle_high);
    assert(ghost_mantle_kind("Ladder_Climb_Loop")==ghost_anim_kind::unknown);
    real.mantle=ghost_anim_kind::mantle_high;real.climbing=true;
    assert(classify_native_motion(real,400.)==ghost_anim_kind::mantle_high);
    real={};real.grounded=true;real.speed=420.;
    assert(classify_native_motion(real,0.)==ghost_anim_kind::run);
    real.speed=0.;assert(classify_native_motion(real,300.)==ghost_anim_kind::idle);
    real.sliding=true;real.speed=420.;assert(classify_native_motion(real,0.)==ghost_anim_kind::run);
    real.grounded=false;assert(classify_native_motion(real,-400.)==ghost_anim_kind::slide);
    assert(ghost_animation_score("ALS_N_Mantle_1m",ghost_anim_kind::mantle_low)>0);
    assert(!ghost_animation_score("ALS_N_Mantle_1m",ghost_anim_kind::climb));
    assert(!ghost_animation_score("Ladder_Climb_Loop",ghost_anim_kind::mantle_high));
    ghost_animation_continuity continuity;
    assert(continuity.resolve(ghost_anim_kind::run,400.,0.,100,false)==ghost_anim_kind::run);
    assert(continuity.resolve(ghost_anim_kind::idle,400.,0.,160,false)==ghost_anim_kind::run);
    assert(continuity.resolve(ghost_anim_kind::idle,400.,0.,290,false)==ghost_anim_kind::run);
    assert(continuity.resolve(ghost_anim_kind::idle,400.,0.,300,false)==ghost_anim_kind::idle);
    assert(continuity.resolve(ghost_anim_kind::run,400.,0.,350,false)==ghost_anim_kind::run);
    assert(continuity.resolve(ghost_anim_kind::idle,400.,0.,400,true)==ghost_anim_kind::idle);
    assert(continuity.resolve(ghost_anim_kind::idle,400.,0.,500,false)==ghost_anim_kind::idle); // transport
    assert(continuity.resolve(ghost_anim_kind::mantle_low,400.,300.,550,false)==ghost_anim_kind::mantle_low);
    ghost_motion_state legacy;
    for(int i=0;i<5;++i)legacy.observe(0,0,20,.1,false,true);
    assert(legacy.kind==ghost_anim_kind::climb);
    legacy.observe(0,0,20,.1,false,false);assert(legacy.kind!=ghost_anim_kind::climb);
    assert(legacy_near_ladder("L_Game02",classic_ladders[0].x,classic_ladders[0].y,classic_ladders[0].z));
    assert(!legacy_near_ladder("Workshop_123",classic_ladders[0].x,classic_ladders[0].y,classic_ladders[0].z));
    auto motions=*pitch_run;motions.poses.back().elapsed_ms=100;motions.native_motion=true;
    motions.poses.front().motion=ghost_anim_kind::climb;motions.poses.back().motion=ghost_anim_kind::run;
    std::stringstream v5;assert(write_ghost_archive(v5,motions));
    assert(v5.str().starts_with("WOUFF_GHOST_V5"));
    auto v5preview=read_ghost_preview(v5);assert(v5preview&&v5preview->native_motion&&v5preview->start.motion==ghost_anim_kind::climb);
    v5.clear();v5.seekg(0);auto real_run=read_ghost_archive(v5);
    assert(real_run&&real_run->native_motion&&ghost_sample(*real_run,50)->motion==ghost_anim_kind::climb&&ghost_sample(*real_run,100)->motion==ghost_anim_kind::run);
    const auto invalid_motion=v5.str().substr(0,v5.str().find_last_of(' ')+1)+"99\n";
    std::istringstream invalid_motion_archive(invalid_motion);assert(!read_ghost_archive(invalid_motion_archive));
    motions.poses.front().motion=ghost_anim_kind::mantle_low;motions.poses.back().motion=ghost_anim_kind::mantle_high;
    std::stringstream ledge;assert(write_ghost_archive(ledge,motions));auto ledge_run=read_ghost_archive(ledge);
    assert(ledge_run&&ledge_run->poses.front().motion==ghost_anim_kind::mantle_low&&ledge_run->poses.back().motion==ghost_anim_kind::mantle_high);
    assert(ghost_animation_score("Ladder_Climb_Up_Loop",ghost_anim_kind::climb)>0);
    assert(!ghost_animation_score("Arms_Sprint_Loop",ghost_anim_kind::sprint));
    assert(ghost_animation_score("ALS_N_Sprint_F",ghost_anim_kind::sprint)>0);
    assert(!ghost_animation_score("UpperBody_Slide",ghost_anim_kind::slide));
    auto phase=*ledge_run;phase.poses.front().motion=ghost_anim_kind::mantle_low;phase.poses.back().motion=ghost_anim_kind::mantle_low;
    phase.poses.front().mantle_position_ms=410;phase.poses.back().mantle_position_ms=510;phase.native_mantle_phase=true;
    std::stringstream v6;assert(write_ghost_archive(v6,phase));assert(v6.str().starts_with("WOUFF_GHOST_V6"));
    std::istringstream v6in(v6.str());auto phase_run=read_ghost_archive(v6in);assert(phase_run&&phase_run->native_mantle_phase);
    auto middle=ghost_sample(*phase_run,50);assert(middle&&middle->mantle_position_ms==460);
    phase.native_mantle_phase=false;assert(!valid_ghost_run(phase));
    phase.poses.front().mantle_position_ms=-1;phase.poses.back().mantle_position_ms=-1;
    auto legacy_phase=ghost_sample(phase,50);assert(legacy_phase&&legacy_phase->inferred_mantle_progress==.5f);
    auto legacy_end=ghost_sample(phase,100);assert(legacy_end&&legacy_end->inferred_mantle_progress==1.f);
    phase.poses.back().cut=true;assert(ghost_sample(phase,50)->inferred_mantle_progress<0.f);
    assert(ghost_needs_screen_label(ghost_anim_kind::swim,false));
    assert(ghost_needs_screen_label(ghost_anim_kind::run,true));
    assert(ghost_needs_screen_label(ghost_anim_kind::swim,true));
    assert(!ghost_needs_screen_label(ghost_anim_kind::run,false));
    assert(!ghost_needs_screen_label(ghost_anim_kind::mantle_low,false));
    using SC=ghost_swim_clip;
    assert(select_ghost_swim_clip(1,150.,0.,60.)==SC::surface_forward);
    assert(select_ghost_swim_clip(1,0.,0.,0.)==SC::surface_idle);
    assert(select_ghost_swim_clip(2,150.,0.,0.)==SC::underwater_forward);
    assert(select_ghost_swim_clip(2,150.,120.,0.)==SC::underwater_up);
    assert(select_ghost_swim_clip(2,150.,-120.,0.)==SC::underwater_down);
    assert(select_ghost_swim_clip(0,150.,0.,0.)==SC::surface_forward);
    assert(select_ghost_swim_clip(0,150.,-120.,-45.)==SC::underwater_down);
    assert(ghost_animation_score("Swim_Surface_Forward",ghost_anim_kind::swim)>0);
    assert(!ghost_animation_score("Swim_Underwater_Forward_Up",ghost_anim_kind::swim));
    auto swim_run=*phase_run;swim_run.native_swim_visual=true;
    for(auto& p:swim_run.poses){p.motion=ghost_anim_kind::swim;p.mantle_position_ms=-1;}
    swim_run.poses.front().swim=capture_ghost_swim_visual(true,0,10,35);
    swim_run.poses.back().swim=capture_ghost_swim_visual(false,20,30,-25);
    std::stringstream v7;assert(write_ghost_archive(v7,swim_run));assert(v7.str().starts_with("WOUFF_GHOST_V7"));
    auto p7=read_ghost_preview(v7);assert(p7&&p7->native_swim_visual&&p7->start.swim.state==1);
    v7.clear();v7.seekg(0);auto decoded_swim=read_ghost_archive(v7);
    assert(decoded_swim&&decoded_swim->poses.back().swim.state==2&&decoded_swim->poses.back().swim.z==-25);
    auto halfway=ghost_sample(*decoded_swim,50);
    assert(halfway&&halfway->swim.state==1&&halfway->swim.x==10&&halfway->swim.y==20&&halfway->swim.z==5);
    assert(halfway->x==ghost_sample(*phase_run,50)->x&&halfway->z==ghost_sample(*phase_run,50)->z);
    swim_run.poses.back().cut=true;
    assert(ghost_sample(swim_run,50)->swim.z==35);
    swim_run.poses.back().cut=false;
    swim_run.poses.back().swim.z=450;assert(!valid_ghost_run(swim_run));
    swim_run.poses.back().swim=capture_ghost_swim_visual(false,0,0,9999);
    assert(!swim_run.poses.back().swim.offset_valid&&valid_ghost_run(swim_run));
    swim_run.poses.back().motion=ghost_anim_kind::run;assert(!valid_ghost_run(swim_run));
    assert(!phase_run->native_swim_visual);
    assert(pitch_run->poses.front().motion==ghost_anim_kind::unknown);

    assert(ghost_map_display("L_Game02")=="1st Map");
    assert(ghost_map_display("L_ReturnToHell_P")=="2nd Map");
    assert(ghost_map_display("UnknownLevel")=="UnknownLevel");
    assert(!race_ghost_label("Run_123")&&!race_ghost_label("Imported_Run_123"));
    assert(race_ghost_label("Imported_Assisted_RACE_Run_123"));
    named.map_key="L_ReturnToHell_P";named.label="RACE_Run_456";
    assert(ghost_file_basename(named).find("_2nd_map_")!=std::string::npos);
    assert(ghost_file_basename(named).find("_RACE_Run_456")!=std::string::npos);
}
