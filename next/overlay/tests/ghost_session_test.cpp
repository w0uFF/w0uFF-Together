#include "features/ghost_session.hpp"
#include <cassert>
using namespace wouff;
int main(){
    {
        ghost_session session;
        ghost_context ctx{1,1,0,"Map","Build",true};
        assert(session.arm(ctx,true,"PoseCadence",false));
        assert(session.pose_capture_due(1000));
        session.step(ctx,{0,0,0,100,0},1000,true);
        int captures=1,frames=1;
        for(uint64_t ms=1007;ms<=7000;ms+=7){
            const auto prior=session.status().recorded;
            const bool due=session.pose_capture_due(ms);
            const auto result=session.step(ctx,{0,0,0,100,0},ms,false);
            assert((result.recorded>prior)==due);
            captures+=due;frames++;
        }
        assert(captures>100&&captures<130&&frames>800);
        session.stop();auto saved=session.completed();
        assert(saved&&saved->poses.size()==static_cast<size_t>(captures));
        for(size_t n=1;n<saved->poses.size();++n)assert(saved->poses[n].elapsed_ms-saved->poses[n-1].elapsed_ms>=50);
    }

    {
        // Resuming automatic Ghosts mid-run must await the next native GO.
        ghost_auto_record automatic;ghost_prearm arm;
        assert(!automatic.offer(false,true,false,false));
        assert(!automatic.offer(true,true,false,false));
        assert(arm.pending()==0);
        assert(automatic.offer(true,false,false,false));
        arm.request(1,false);
        assert(!arm.observe(false,false,100));
        assert(arm.observe(true,true,200)==1);
    }

    {
        ghost_session session;
        ghost_context ctx{3,4,0,"Map","Build",true};
        ghost_run replay{"Map","Build","Existing",false,{}};
        for(int ms=0;ms<=3000;ms+=50)replay.poses.push_back({static_cast<uint32_t>(ms),0,0,100.+ms,0});
        assert(session.import_run(replay));assert(session.arm(ctx,true,"NativeRescue",true));
        const auto first=session.step(ctx,{0,0,0,100,0},1000,true);
        assert(first.state==ghost_state::running_record&&first.selected==1);
        session.step(ctx,{0,0,0,110,0},1050,false);
        const auto attempt=first.attempt,completion=first.completion;
        auto hold=session.hold_native_gap(3,0,1700,false,false);
        assert(hold.state==ghost_state::running_record&&hold.attempt==attempt&&hold.completion==completion&&hold.selected==1&&hold.elapsed_ms==700&&hold.recorded==2);
        // Same native attempt, delayed confirmed rescue: keep the original
        // bank and playback origin, mark the next valid pose as a hard cut.
        hold=session.hold_native_gap(3,0,2000,true,false);
        assert(hold.attempt==attempt&&hold.selected==1&&hold.elapsed_ms==1000);
        auto resumed=session.step(ctx,{0,10000,0,500,0},2050,false);
        assert(resumed.state==ghost_state::running_record&&resumed.attempt==attempt&&resumed.selected==1&&resumed.elapsed_ms==1050);
        session.stop();auto saved=session.completed();
        assert(saved&&assisted_ghost_label(saved->label)&&saved->poses.back().cut&&saved->poses.back().elapsed_ms==1050);
        // Failed/no-op request does not label a clean recording; same gap
        // does not cause a new automatic attempt or discard the bank.
        assert(session.arm(ctx,true,"FailedRescue",true));
        session.step(ctx,{0,0,0,100,0},3000,true);
        session.step(ctx,{0,0,0,110,0},3050,false);
        session.hold_native_gap(3,0,3700,false,false);
        assert(session.step(ctx,{0,0,0,120,0},3750,false).state==ghost_state::running_record);
        session.stop();saved=session.completed();assert(saved&&!assisted_ghost_label(saved->label)&&saved->poses.back().cut);
        // A genuine new world is never held as the previous attempt.
        assert(session.arm(ctx,false,"Playback",true));
        const auto playing=session.step(ctx,{0,0,0,100,0},4000,true);
        assert(playing.state==ghost_state::running_play);
        const auto wrong=session.hold_native_gap(4,0,4500,true,false);
        assert(wrong.elapsed_ms==playing.elapsed_ms&&wrong.attempt==playing.attempt);
        session.stop();
    }

    {
        ghost_session session;
        ghost_context ctx{1,1,0,"Map","Build",true};
        assert(session.arm(ctx,true,"PartialRun"));
        session.step(ctx,{0,0,0,100,0},1000,true);
        session.step(ctx,{0,0,0,110,0},1050,false);
        session.stop_partial();
        assert(session.status().state==ghost_state::saved_prefix);
        assert(session.status().archived==0);
        auto saved=session.completed();assert(saved&&partial_ghost_label(saved->label)&&saved->poses.size()==2);
        std::stringstream wire;assert(write_ghost_archive(wire,*saved));
        auto decoded=read_ghost_archive(wire);assert(decoded&&partial_ghost_label(decoded->label));
        session.stop_partial();assert(session.status().completion==1);
        assert(!partial_ghost_label("PartialRun")&&partial_ghost_label("Imported_Example_Partial_123"));
        assert(session.arm(ctx,true,"InFlight"));
        session.step(ctx,{0,0,0,100,0},2000,true);
        session.step(ctx,{0,0,0,110,0},2050,false);
        session.hold_native_gap(1,0,2100,true,false);
        session.stop_partial();saved=session.completed();
        assert(saved&&assisted_ghost_label(saved->label)&&partial_ghost_label(saved->label));
    }
    const auto label_near=ghost_label_scale(500.,90.,1920);
    const auto label_far=ghost_label_scale(1000.,90.,1920);
    assert(label_near&&label_far&&*label_far>*label_near);
    assert(ghost_label_scale(10000.,90.,1920).value()>*label_far);
    assert(ghost_label_scale(10000000.,90.,1920).value()==20.);
    assert(!ghost_label_scale(NAN,90.,1920)&&!ghost_label_scale(500.,NAN,1920));
    assert(!ghost_label_scale(0.,90.,1920)&&!ghost_label_scale(500.,90.,0));

    assert(ghost_library_edit_allowed(ghost_state::idle,false));
    assert(ghost_library_edit_allowed(ghost_state::saved,false));
    assert(!ghost_library_edit_allowed(ghost_state::idle,true));
    assert(!ghost_library_edit_allowed(ghost_state::armed_record,false));
    assert(!ghost_library_edit_allowed(ghost_state::armed_play,false));
    assert(!ghost_library_edit_allowed(ghost_state::running_record,false));
    assert(!ghost_library_edit_allowed(ghost_state::running_play,false));
    assert(ghost_visual_session_allowed(true,true,false,false,false)); // true solo without lobby flags
    assert(ghost_visual_session_allowed(true,false,false,true,false)); // solo-start metadata
    assert(ghost_visual_session_allowed(true,false,false,false,true)); // private lobby host
    assert(!ghost_visual_session_allowed(true,false,false,false,false)); // remote client unless allowed later
    assert(!ghost_visual_session_allowed(false,true,true,true,true)); // never remote pawn

    ghost_prearm waiting;
    waiting.request(1,false);
    assert(waiting.observe(false,false,100)==0&&waiting.pending()==1);
    assert(waiting.observe(true,true,200)==1&&waiting.pending()==0);
    waiting.request(2,true);
    assert(waiting.observe(true,true,300)==0);
    assert(waiting.observe(false,false,500)==0);
    assert(waiting.observe(true,true,600)==2);
    waiting.request(1,false);
    assert(waiting.observe(true,false,700)==0);
    assert(waiting.observe(true,false,751)==0&&waiting.missed()&&waiting.pending()==0);
    waiting.request(1,false);waiting.cancel();assert(waiting.observe(true,true,800)==0);
    // A delayed destructive confirmation may never cancel a different run.
    {
        ghost_session guarded;
        ghost_context ctx{1,1,0,"Map","Build",true};
        ghost_pose pose{0,0,0,100,0};
        assert(guarded.arm(ctx,true,"First"));
        const auto first=guarded.status().attempt;
        assert(first&&!guarded.cancel_recording(first)); // armed is not a recording
        guarded.step(ctx,pose,1000,true);
        assert(guarded.status().state==ghost_state::running_record);
        assert(!guarded.cancel_recording(0)&&guarded.cancel_recording(first));
        assert(guarded.status().state==ghost_state::cancelled);
        assert(guarded.arm(ctx,true,"Second"));guarded.step(ctx,pose,2000,true);
        const auto second=guarded.status().attempt;
        assert(second!=first&&!guarded.cancel_recording(first));
        assert(guarded.status().state==ghost_state::running_record&&guarded.cancel_recording(second));
    }
    ghost_session exact;
    ghost_context ec{1,1,0,"Map","Build",true};ec.body_yaw=true;ec.body_pitch=true;
    ghost_pose ep{0,0,0,100,0};
    assert(exact.arm(ec,true,"Exact"));
    exact.step(ec,ep,1000,true);
    assert(exact.rig_capture_due());
    ghost_rig_frame rf;rf.bones[0]=*encode_rig_bone(ghost_rig_transform{});
    assert(exact.record_rig_frame("Josh",{"root"},rf));
    exact.step(ec,ep,1050,false);
    assert(!exact.rig_capture_due());
    exact.step(ec,ep,1100,false);
    assert(exact.rig_capture_due()&&exact.record_rig_frame("Josh",{"root"},rf));
    exact.stop();auto recorded=exact.completed();assert(recorded&&recorded->rig&&recorded->rig->frames.size()==2);
    std::stringstream v4;assert(write_ghost_archive(v4,*recorded));
    assert(v4.str().starts_with("WOUFF_GHOST_V4"));
    auto preview4=read_ghost_preview(v4);assert(preview4&&preview4->has_rig);
    v4.clear();v4.seekg(0);auto decoded4=read_ghost_archive(v4);assert(decoded4&&decoded4->rig);
    std::istringstream malformed4(v4.str().substr(0,v4.str().size()-1));assert(!read_ghost_archive(malformed4));
    assert(exact.arm(ec,false,"Review"));assert(exact.step(ec,ep,1200,true).selected==1);
    auto active=exact.playback_run(0);assert(active&&active->rig&&sample_rig(*active->rig,50));
    exact.stop();
    ghost_session s;
    ghost_context c{5,17,0,"Map","Build",true};
    ghost_pose p{0,0,0,100,0};
    assert(s.arm(c,true,"Run1"));
    assert(s.step(c,p,1000,false).state==ghost_state::armed_record);
    assert(s.step(c,p,1200,true).state==ghost_state::running_record);
    p.x=15;assert(s.step(c,p,1220,true).recorded==1);
    assert(s.step(c,p,1250,true).recorded==2);
    p.z=140;assert(s.step(c,p,1300,true).recorded==3);
    s.stop();
    auto last=s.completed();assert(last&&last->poses.size()==3&&last->poses.back().elapsed_ms==100);
    assert(s.status().completion==1);
    p={0,0,0,100,0};assert(s.arm(c,true,"Run2"));
    auto f=s.step(c,p,1500,true);assert(f.selected==1&&f.visible==1);
    f=s.step(c,p,1575,true);assert(f.visible==1&&f.ghosts[0].pose.z==120);
    auto wrong=c;wrong.world=6;
    assert(s.step(wrong,p,1600,true).state==ghost_state::saved_prefix&&s.status().completion==2);
    assert(s.replace_bank({*last}));
    assert(s.arm(c,false,"OnlyGhost"));p.x=3000;
    assert(s.step(c,p,2000,true).state==ghost_state::incompatible);
    p={0,0,0,100,0};assert(s.arm(c,false,"OnlyGhost"));
    assert(s.step(c,p,2100,true).visible==1);
    assert(s.step(c,p,2201,true).state==ghost_state::stopped);
    assert(s.arm(c,true,"Run3"));
    assert(s.step(c,p,2300,true).state==ghost_state::running_record);
    p.x=50000;assert(s.step(c,p,2350,true).state==ghost_state::stopped);
    p={0,0,0,100,0};assert(s.arm(c,true,"Run4"));
    s.step(c,p,2500,true);
    assert(s.step(c,p,2550,true,true).state==ghost_state::cancelled);
    assert(s.arm(c,true,"Run5"));s.step(c,p,2600,true);
    assert(s.step(c,p,3200,true).state==ghost_state::stopped);
    for(int i=0;i<15;++i){auto item=*last;item.label="Archive_"+std::to_string(i);assert(s.import_run(std::move(item)));}
    assert(s.status().archived==ghost_default_active);
    assert(s.arm(c,false,"Many"));assert(s.step(c,{0,0,0,100,0},4000,true,false,3).selected==3);
    s.cancel();assert(s.status().visible==0);
    assert(s.arm(c,true,"RunStopped"));s.stop();assert(s.status().completion==2);
    assert(s.arm(c,true,"RunImport"));assert(!s.import_run(*last));s.cancel();
    auto blocked=c;blocked.allowed=false;assert(!s.arm(blocked,true,"Blocked"));

    // Selecting a different archive bank is atomic, bounded, and idle-only.
    // Identical spawn and same persistent wrapper must never mix map archives.
    ghost_session isolated;
    auto official_one=*last,official_two=*last,workshop_one=*last,workshop_two=*last;
    official_one.map_key="L_Game02";official_two.map_key="L_ReturnToHell_P";
    workshop_one.map_key="Workshop_1234567890";workshop_two.map_key="Workshop_1234567891";
    assert(isolated.replace_bank({official_one,official_two,workshop_one,workshop_two}));
    for(const auto& item:{official_one,official_two,workshop_one,workshop_two}){
        auto map_ctx=c;map_ctx.map=item.map_key;
        assert(isolated.arm(map_ctx,false,"Isolated"));
        assert(isolated.step(map_ctx,item.poses.front(),4500,true).selected==1);
        isolated.cancel();
    }
    ghost_session selection;
    auto first=*last;first.label="First";
    auto second=*last;second.label="Second";
    assert(selection.replace_bank({first,second}));
    assert(selection.status().archived==2);
    auto malformed=first;malformed.poses.front().elapsed_ms=99;
    assert(!selection.replace_bank({second,malformed}));
    assert(selection.status().archived==2);
    assert(!selection.replace_bank({first,first}));
    assert(selection.status().archived==2);
    assert(selection.arm(c,false,"Manual"));
    assert(!selection.replace_bank({second}));
    selection.cancel();
    assert(selection.replace_bank({second}));
    assert(selection.arm(c,false,"Selected"));
    auto selected=selection.step(c,{0,0,0,100,0},5000,true);
    assert(selected.selected==1&&selected.visible==1);
    selection.cancel();
    std::vector<ghost_run> staged;
    for(int i=0;i<20;++i){auto item=*last;item.label="Staged_"+std::to_string(i);if(i<10)item.map_key="Another";staged.push_back(item);}
    assert(selection.replace_bank(std::move(staged)));assert(selection.status().archived==20);
    assert(selection.arm(c,false,"MultiMap"));assert(selection.step(c,{0,0,0,100,0},6000,true).selected==10);
    selection.cancel();assert(selection.replace_bank({}));
    assert(selection.status().archived==0);
    ghost_auto_record auto_record;
    assert(!auto_record.offer(false,false,false,false));
    assert(auto_record.offer(true,false,false,false));
    assert(!auto_record.offer(true,false,false,false));
    assert(!auto_record.offer(true,true,true,false));
    assert(auto_record.offer(true,false,false,false));
    auto_record.suppress();assert(!auto_record.offer(true,false,false,false));
    assert(!auto_record.offer(true,true,false,false));
    assert(auto_record.offer(true,false,false,false));
    ghost_session partial;
    assert(partial.arm(c,true,"Partial"));partial.step(c,{0,0,0,100,0},1000,true);
    partial.step(c,{0,0,0,300,0},1050,true);assert(partial.context_changed(wrong));partial.stop();
    assert(partial.completed()&&partial.completed()->poses.size()==2&&partial.status().completion==1);
    assert(partial.arm(c,true,"Cancelled"));partial.step(c,{0,0,0,100,0},2000,true);
    partial.step(c,{0,0,0,300,0},2050,true);partial.cancel();assert(partial.status().completion==1);
    // Quit/load can first show a large movement delta or a missing pose;
    // a valid prefix remains exportable, but explicit cancel still discards.
    ghost_session hitch;
    assert(hitch.arm(c,true,"Gap"));hitch.step(c,{0,0,0,100,0},3000,true);
    hitch.step(c,{0,0,0,200,0},3050,true);
    assert(hitch.step(c,{0,0,0,90000,0},3700,true).state==ghost_state::saved_prefix);
    assert(hitch.completed()->poses.size()==2&&hitch.completed()->poses.back().elapsed_ms==50);
    assert(hitch.arm(c,true,"Fault"));hitch.step(c,{0,0,0,100,0},4000,true);
    hitch.step(c,{0,0,0,200,0},4050,true);hitch.interrupt();
    assert(hitch.status().state==ghost_state::saved_prefix&&hitch.completed()->label=="Fault");
    assert(hitch.arm(c,true,"Teleport"));hitch.step(c,{0,0,0,100,0},5000,true);
    hitch.step(c,{0,0,0,200,0},5050,true);
    assert(hitch.step(c,{0,0,0,90000,0},5100,true,true).state==ghost_state::cancelled);
    assert(hitch.completed()->label=="Fault");
    ghost_session race_tp;
    auto race_ctx=c;race_ctx.mode=5;race_ctx.body_yaw=true;race_ctx.floor_cm=0.;race_ctx.player="w0uFF";
    assert(race_tp.arm(race_ctx,true,"RaceTeleport"));
    race_tp.step(race_ctx,{0,0,0,100,0},1000,true);
    race_tp.step(race_ctx,{0,0,0,200,0},1050,true);
    auto cut=race_tp.step(race_ctx,{0,30000,0,20000,45},1100,true);
    assert(cut.state==ghost_state::running_record&&cut.recorded==3);
    race_tp.step(race_ctx,{0,30100,0,20100,45},1150,true);race_tp.stop();
    auto race_done=race_tp.completed();assert(race_done&&race_done->poses.size()==4&&race_done->poses[2].cut&&race_done->body_yaw&&race_done->player=="w0uFF");
    assert(ghost_sample(*race_done,75)->x==0&&ghost_sample(*race_done,100)->x==30000);
    assert(race_tp.arm(race_ctx,true,"ModTeleport"));race_tp.step(race_ctx,{0,0,0,100,0},2000,true);
    race_tp.step(race_ctx,{0,0,0,200,0},2050,true);
    assert(race_tp.step(race_ctx,{0,30000,0,20000,45},2100,true,true).state==ghost_state::cancelled);
    assert(race_tp.completed()->label=="RaceTeleport");
    // Assist actions continue by default, including teleports between sample ticks.
    ghost_session assisted;
    auto training=c;training.mode=0;
    assert(assisted.arm(training,true,"Run_Assist"));
    assisted.step(training,{0,0,0,100,0},1000,true);
    training.assisted_teleport=true;
    assisted.step(training,{0,50000,0,25000,0},1010,true);
    training.assisted_teleport=false;
    assert(assisted.step(training,{0,50000,0,25000,0},1050,true).state==ghost_state::running_record);
    training.assisted_fly=true;
    assisted.step(training,{0,50000,0,40000,0},1100,true);
    training.assisted_fly=false;
    assisted.step(training,{0,50000,0,50000,0},1150,true);
    assisted.stop();
    auto assisted_run=assisted.completed();
    assert(assisted_run&&assisted_run->poses.size()==4&&assisted_run->poses[1].cut);
    assert(assisted_ghost_label(assisted_run->label)&&assisted_ghost_label("Imported_Assisted_Run_1"));
    assert(assisted.status().archived==0); // don't displace unassisted automatic best runs
    assert(ghost_sample(*assisted_run,25)->x==0&&ghost_sample(*assisted_run,50)->x==50000);
    // Strict recording explicitly cancels, even when Fly/TP is active at GO.
    training.cancel_on_assist=true;
    assert(assisted.arm(training,true,"Strict"));
    assisted.step(training,{0,0,0,100,0},2000,true);
    training.assisted_fly=true;
    assert(assisted.step(training,{0,0,0,100,0},2050,true).state==ghost_state::cancelled);
    assert(assisted.completed()->label==assisted_run->label);
    assert(assisted.arm(training,true,"StrictAtGo"));
    assert(assisted.step(training,{0,0,0,100,0},3000,true).state==ghost_state::cancelled);
    training.assisted_fly=false;
    assert(assisted.arm(training,true,"StrictTP"));
    assisted.step(training,{0,0,0,100,0},4000,true);
    training.assisted_teleport=true;
    assert(assisted.step(training,{0,10000,0,100,0},4050,true).state==ghost_state::cancelled);
    ghost_session recorded_state;
    auto cstate=c;cstate.body_yaw=cstate.body_pitch=true;
    ghost_pose mp{0,0,0,100,0};mp.motion=ghost_anim_kind::climb;
    assert(recorded_state.arm(cstate,true,"Motion"));
    recorded_state.step(cstate,mp,9900,true);
    mp.motion=ghost_anim_kind::run;recorded_state.step(cstate,mp,9950,false);recorded_state.stop();
    assert(recorded_state.completed()&&recorded_state.completed()->native_motion);
    assert(recorded_state.completed()->poses.front().motion==ghost_anim_kind::climb);
    ghost_session swimming;auto swim_context=ec;
    ghost_pose swim_pose{0,0,0,100,0};
    swim_pose.motion=ghost_anim_kind::swim;
    swim_pose.swim=capture_ghost_swim_visual(true,0,0,-12);
    assert(swimming.arm(swim_context,true,"Swim"));
    swimming.step(swim_context,swim_pose,10000,true);
    swim_pose.swim=capture_ghost_swim_visual(false,0,0,-40);swim_pose.z=95;
    swimming.step(swim_context,swim_pose,10050,false);swimming.stop();
    auto swim_recorded=swimming.completed();assert(swim_recorded&&swim_recorded->native_swim_visual&&valid_ghost_run(*swim_recorded));
    assert(swim_recorded->poses.back().swim.state==2);
    ghost_session swim_partial;assert(swim_partial.arm(swim_context,true,"SwimPartial"));
    swim_partial.step(swim_context,swim_pose,10200,true);
    swim_context.body_pitch=false;swim_pose.motion=ghost_anim_kind::unknown;swim_pose.swim={};
    swim_partial.step(swim_context,swim_pose,10250,false);swim_partial.stop();
    auto partial_run=swim_partial.completed();assert(partial_run&&valid_ghost_run(*partial_run)&&!partial_run->native_swim_visual);
    ghost_session ranked;
    for(std::size_t i=0;i<ghost_max_active;++i){auto item=*last;item.label="Best_"+std::to_string(i);item.poses.back().z=2000+i*100;assert(ranked.import_run(std::move(item)));}
    assert(ranked.arm(c,true,"Low"));ranked.step(c,{0,0,0,100,0},10000,true);ranked.step(c,{0,0,0,110,0},10050,true);ranked.stop();
    assert(ranked.completed()&&ranked.completed()->label=="Low"&&ranked.status().archived==ghost_max_active);
    assert(ranked.arm(c,false,"BestAgain"));assert(ranked.step(c,{0,0,0,100,0},11000,true,false,ghost_max_active).selected==ghost_max_active);
    auto best_frame=ranked.step(c,{0,0,0,100,0},11100,true);for(size_t i=0;i<best_frame.visible;++i)assert(best_frame.ghosts[i].pose.z>=2000);
    // Explicit bulk selections can stage 100 real archives. The render frame
    // is bounded independently of archive count and the caller's requested cap.
    std::vector<ghost_run> many;
    for(int i=99;i>=0;--i){auto item=*last;item.label="Capacity_"+std::to_string(i);item.poses.back().z=2000+i;many.push_back(std::move(item));}
    ghost_session expanded;assert(expanded.replace_bank(many,true));
    for(auto count:std::array<std::size_t,5>{1,16,32,64,100}){
        assert(expanded.arm(c,false,"MassPlayback"));auto full=expanded.step(c,{0,0,0,100,0},15000,true,false,count);
        assert(full.selected==count&&full.visible==count);
        for(size_t i=0;i<full.visible;++i)assert(full.ghosts[i].slot==static_cast<int>(i));
        auto final=expanded.step(c,{0,0,0,100,0},15100,true,false,count);
        for(size_t i=0;i<final.visible;++i)assert(final.ghosts[i].pose.z==2000+static_cast<double>(i));
        expanded.cancel();
    }
    assert(expanded.arm(c,false,"DefaultLimit"));assert(expanded.step(c,{0,0,0,100,0},16000,true).selected==ghost_default_active);expanded.cancel();
    assert(expanded.arm(c,false,"ClampedLimit"));assert(expanded.step(c,{0,0,0,100,0},17000,true,false,1000).selected==ghost_max_active);expanded.cancel();
    auto other_map=many.front();other_map.map_key="L_ReturnToHell_P";other_map.label="OtherMap";
    auto other_sdk=many.front();other_sdk.build_key="OtherSDK";other_sdk.label="OtherSDK";
    many.push_back(other_map);many.push_back(other_sdk);assert(expanded.replace_bank(std::move(many),true));
    assert(expanded.arm(c,false,"SeparateMapsAndSDKs"));assert(expanded.step(c,{0,0,0,100,0},18000,true,false,100).selected==100);expanded.cancel();
    assert(ghost_automatic_limit(100,16)==16&&ghost_automatic_limit(10,100)==10);
    assert(ghost_playback_limit(0)==1&&ghost_playback_limit(101)==100);
    { // 100 drag frames must coalesce into exactly one archive reload.
        ghost_limit_restage restage;int rebuilds=0;
        for(int i=1;i<=100;++i){restage.edited();if(restage.take(true,true))++rebuilds;}
        assert(rebuilds==0&&restage.pending());
        assert(!restage.take(false,false)); // live game / unavailable context
        assert(restage.take(false,true));++rebuilds;
        assert(!restage.take(false,true)&&rebuilds==1&&!restage.pending());
        restage.edited();restage.clear();assert(!restage.take(false,true)); // other refresh handled it
    }
    assert(ghost_staging_fits(0,ghost_staging_memory_budget));
    assert(!ghost_staging_fits(ghost_staging_memory_budget,1));
    assert(!ghost_staging_fits(ghost_staging_memory_budget+1,0));
    assert(ghost_run_memory_bytes(*last)>=last->poses.size()*sizeof(ghost_pose));
    // Recording and playback can be independently selected in the same attempt.
    ghost_session independent;assert(independent.replace_bank({*last},true));
    assert(independent.arm(c,true,"RecordOnly",false));
    auto ro=independent.step(c,{0,0,0,100,0},12000,true);
    assert(ro.state==ghost_state::running_record&&ro.selected==0&&ro.recorded==1);
    independent.step(c,{0,0,0,200,0},12050,true);independent.stop();
    assert(independent.completed()&&independent.completed()->label=="RecordOnly"&&independent.status().archived==1);
    assert(independent.arm(c,true,"RecordAndPlay",true));
    auto both=independent.step(c,{0,0,0,100,0},13000,true);
    assert(both.state==ghost_state::running_record&&both.selected==1&&both.visible==1);
    independent.step(c,{0,0,0,300,0},13050,true);independent.stop();
    assert(independent.completed()->label=="RecordAndPlay"&&independent.status().archived==1); // pinned older ghost retained
    assert(independent.arm(c,false,"PlayPinned",true));
    assert(independent.step(c,{0,0,0,100,0},14000,true).selected==1);
    independent.cancel();
    assert(!independent.arm(c,false,"Neither",false));
    // While prearmed, the ghost session remains idle, so the chosen bank can change.
    ghost_prearm prearm;prearm.request(1,false);
    assert(independent.replace_bank({second},true));assert(prearm.pending()==1);
    assert(independent.replace_bank({first,second},true));assert(prearm.observe(true,true,15000)==1);
    assert(independent.arm(c,true,"EditedBeforeGO"));
    assert(independent.step(c,{0,0,0,100,0},15000,true).selected==2);
    auto intent=resolve_ghost_intent(2,true,false);assert(intent.record&&intent.play);
    intent=resolve_ghost_intent(2,false,false);assert(!intent.record&&intent.play);
    intent=resolve_ghost_intent(1,false,true);assert(intent.record&&intent.play);
    intent=resolve_ghost_intent(1,false,false);assert(intent.record&&!intent.play);
    intent=resolve_ghost_intent(0,true,true);assert(!intent.record&&!intent.play);
    assert(automatic_ghost_command(false,false)==0);
    assert(automatic_ghost_command(true,false)==1);
    assert(automatic_ghost_command(false,true)==2);
    assert(automatic_ghost_command(true,true)==1);
    for(bool record:{false,true})for(bool play:{false,true}){
        auto auto_intent=automatic_ghost_intent(record,play);
        assert(auto_intent.record==record&&auto_intent.play==play);
    }
    using P=ghost_selection_policy;
    assert(choose_ghost_selection(1,false)==P::selected_only);
    assert(choose_ghost_selection(1,true)==P::selected_only);
    assert(choose_ghost_selection(0,false)==P::none);
    assert(choose_ghost_selection(0,true)==P::automatic_best);
    const bool checks[]{false,true,false,false,true,false};
    std::size_t chosen=0;for(bool check:checks)if(include_ghost_candidate(choose_ghost_selection(2,true),check))++chosen;
    assert(chosen==2);
    assert(!include_ghost_candidate(P::none,true)&&!include_ghost_candidate(P::selected_only,false)&&include_ghost_candidate(P::automatic_best,false));
    // Actual gameplay wings flag, not a cosmetic, controls the optional tag.
    ghost_session wings;auto wing_ctx=c;wing_ctx.mode=5;
    assert(wings.arm(wing_ctx,true,"RACE_Run_Wing"));
    wings.step(wing_ctx,{0,0,0,100,0},1000,true);
    wing_ctx.has_gameplay_wings=true;
    wings.step(wing_ctx,{0,0,0,200,0},1050,true);
    wing_ctx.assisted_fly=true;
    wings.step(wing_ctx,{0,0,0,300,0},1100,true);wings.stop();
    auto wingrun=wings.completed();assert(wingrun&&wings_ghost_label(wingrun->label)&&race_ghost_label(wingrun->label)&&assisted_ghost_label(wingrun->label));
    assert(!wings_ghost_label("RACE_Run_NoWings")&&!wings_ghost_label("Imported_RACE_Run_123"));
    // One waiting snapshot between attempts: finish the first recording,
    // offer the next auto-arm on that very snapshot, and retain the saved run
    // when the second session starts. Explicit manual cancel is separate.
    ghost_session fast_reset;
    ghost_auto_record reset_auto;ghost_prearm reset_prearm;
    auto first_context=c;first_context.world=10;
    auto next_context=first_context;next_context.world=11;
    assert(reset_auto.offer(true,false,false,false));reset_prearm.request(1,false);
    assert(reset_prearm.observe(true,true,1000)==1);
    assert(fast_reset.arm(first_context,true,"FastReset1",false));
    fast_reset.step(first_context,{0,0,0,100,0},1000,true);
    fast_reset.step(first_context,{0,0,0,200,0},1100,false);
    assert(!reset_auto.offer(true,true,true,false));
    assert(!reset_auto.offer(true,false,true,false)); // active old attempt
    fast_reset.stop();
    assert(fast_reset.status().completion==1);
    assert(reset_auto.offer(true,false,false,false)); // re-arm immediately
    reset_prearm.request(1,false);
    assert(reset_prearm.observe(true,true,2000)==1); // next tick is GO
    assert(fast_reset.arm(next_context,true,"FastReset2",false));
    fast_reset.step(next_context,{0,0,0,100,0},2000,true);
    assert(fast_reset.completed()->label=="FastReset1");
    assert(fast_reset.status().elapsed_ms==0&&fast_reset.status().completion==1);
    fast_reset.step(next_context,{0,0,0,200,0},2100,false);
    fast_reset.stop();assert(fast_reset.status().completion==2&&fast_reset.completed()->label=="FastReset2");

}
