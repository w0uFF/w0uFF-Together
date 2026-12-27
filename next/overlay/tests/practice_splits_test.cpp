#include "features/discord_presence.hpp"
#include "features/practice_splits.hpp"
#include "features/settings_profiles.hpp"
#include "features/passive_ui_input.hpp"
#include "features/frame_metrics.hpp"
#include <cassert>
#include <sstream>
using namespace wouff;
int main(){
    { // Selected display and saving policy are latched at actual attempt start.
     native_practice_timer timer;native_run_wall_timer wall;
     auto tick=[&](bool begun,bool finished,int native_s,double world,uint64_t now,bool requested_rta,bool both,int action=0){
         const bool was_running=timer.view().phase==basic_timer_phase::running;
         auto wall_sample=wall.observe(8,begun,finished,false,now);
         const bool started=timer.observe(true,8,begun,finished,native_s,world,action);
         timer.observe_timing_preferences(requested_rta,both,wall_sample,started,was_running);
         if(finished&&was_running)timer.finish_at(timer.view().elapsed_ms,timer.view().rta_elapsed_ms);
         return timer.view();
     };
     tick(false,false,0,0.,1000,true,true);
     assert(tick(true,false,1,1.,2000,true,true).timing_rta);
     auto v=tick(true,false,40,40.,52000,false,false);
     assert(v.timing_rta&&v.save_both_timing_methods&&v.elapsed_ms==40000&&v.rta_elapsed_ms==50000);
     assert(selected_timer_display(v,52000,52100).elapsed_ms==50100);
     auto stale=selected_timer_display(v,52000,60000);assert(stale.stale&&stale.elapsed_ms==50000);
     v=tick(true,false,40,40.5,72000,false,false); // Alt-Tab time counted, IGT still follows native
     assert(v.rta_elapsed_ms==70000&&v.elapsed_ms==40500&&selected_timer_display(v,72000,72000).elapsed_ms==70000);
     v=tick(true,true,42,42.,73000,false,false);
     assert(v.completed&&v.timing_rta&&v.final_rta_ms==71000&&v.elapsed_ms==42000);
     assert(selected_timer_display(v,73000,74000).elapsed_ms==71000);
     v.timing_rta=false;assert(selected_timer_display(v,73000,74000).elapsed_ms==42000);
     // A lost origin cannot switch to a new wall start mid-run.
     native_practice_timer lost;lost.observe(true,9,false,false,0,0.);
     auto started=lost.observe(true,9,true,false,1,1.);lost.observe_timing_preferences(true,true,1000,started,false);
     lost.observe(true,9,true,false,2,2.);lost.observe_timing_preferences(true,true,{},false,true);
     lost.observe(true,9,true,false,3,3.);lost.observe_timing_preferences(true,true,100,false,true);
     assert(!selected_timer_display(lost.view(),5000,5100).elapsed_ms);
     lost.observe(true,9,true,false,4,4.,4);lost.observe_timing_preferences(true,true,{},false,true);
     assert(!lost.view().rta_elapsed_ms&&lost.view().elapsed_ms==4000);
     // User Stop freezes RTA: later game ticks do not move the stopped view.
     native_practice_timer stopped;stopped.observe(true,10,false,false,0,0.);
     started=stopped.observe(true,10,true,false,1,1.);stopped.observe_timing_preferences(true,true,1000,started,false);
     stopped.observe(true,10,true,false,2,2.,4);stopped.observe_timing_preferences(true,true,3000,false,true);
     stopped.observe(true,10,true,false,10,10.);stopped.observe_timing_preferences(true,true,11000,false,false);
     assert(stopped.view().rta_elapsed_ms==3000&&selected_timer_display(stopped.view(),10000,11000).elapsed_ms==3000);
    }
    { // Both clocks stay separate and the save policy cannot change mid-run.
     split_plan p{"L_Game02",{{"First",split_gate::manual,{},500,30000,30000,40000,40000},{"Finish",split_gate::manual,{},500,60000,30000,80000,40000}},4,false,6};
     practice_timer t;split_context ctx{1,1,0,0,"L_Game02",true,{}};
     assert(t.replace_plan(p));t.set_timing_preferences(true,false);
     assert(t.start_from_native(ctx,1,0,1000,0));
     t.set_timing_preferences(false,true);assert(t.view().compare_rta); // active RTA remains
     t.observe(ctx,10001,false,true,false,true,13000,12000);
     t.observe(ctx,20001,false,true,false,true,26000,25000);
     auto v=t.view();
     assert(v.state==split_state::complete&&v.compare_rta&&v.plan.attempts==4&&v.plan.rta_attempts==7);
     assert(v.plan.segments.back().pb_ms==60000&&v.plan.segments[0].best_ms==30000);
     assert(v.plan.segments.back().rta_pb_ms==25000&&v.plan.segments[0].rta_best_ms==12000);
     t.reset();t.set_timing_preferences(false,false);
     assert(t.start_from_native(ctx,1,0,30000,0));
     t.observe(ctx,5001,false,true,false,true,36000,6000);
     t.observe(ctx,10001,false,true,false,true,43000,13000);
     v=t.view();assert(v.plan.attempts==5&&v.plan.rta_attempts==7);
     assert(v.plan.segments.back().pb_ms==10000&&v.plan.segments.back().rta_pb_ms==25000);
     assert(v.plan.segments[0].rta_best_ms==12000);
     t.reset();t.set_timing_preferences(true,true);
     assert(t.start_from_native(ctx,1,0,50000,0));
     t.observe(ctx,2001,false,true,false,true,53000,3000);
     t.observe(ctx,4001,false,true,false,true,57000,7000);
     v=t.view();assert(v.plan.attempts==6&&v.plan.rta_attempts==8&&v.plan.segments.back().pb_ms==4000&&v.plan.segments.back().rta_pb_ms==7000);
     t.reset();t.set_timing_preferences(true,false);
     assert(t.start_from_native(ctx,1,0,60000)); // no observed GO, no RTA record
     t.observe(ctx,1001,false,true,false,true,61000,1000);t.observe(ctx,2001,false,true,false,true,62000,2000);
     v=t.view();assert(v.plan.attempts==6&&v.plan.rta_attempts==8&&v.plan.segments.back().pb_ms==4000&&v.plan.segments.back().rta_pb_ms==7000);
    }

    {
        // Section resumed after native GO: no automatic start or invented PB.
        native_practice_timer timer;
        assert(!timer.observe(false,9,true,false,120,120.));
        assert(!timer.observe(true,9,true,false,121,121.));
        assert(timer.view().phase==basic_timer_phase::waiting&&!timer.view().matched_native_start);
        assert(!timer.observe(true,9,true,false,122,122.));
        assert(!timer.observe(true,9,false,false,0,123.,0,-1,true));
        assert(timer.observe(true,9,true,false,1,124.));
        assert(timer.view().matched_native_start);
    }

    {
        native_run_continuity continuity;run_assist_counter assists;
        native_practice_timer timer;native_run_wall_timer wall;
        native_rescue_assist rescue;
        const int epoch=17,pawn=39,mode=0;
        assert(!continuity.observe(epoch,mode,0,false,false).hold);
        timer.observe(true,epoch,false,false,0,0.);wall.observe(epoch,false,false,false,1000);
        auto go=continuity.observe(epoch,mode,1,true,false);assert(!go.hold);
        assert(timer.observe(true,epoch,true,false,1,1.));wall.observe(epoch,true,false,false,2000);
        auto counts=assists.observe(epoch,true,true,0);assert(counts.fly==1&&counts.teleport==0);
        counts=assists.observe(epoch,true,false,1);assert(counts.fly==1&&counts.teleport==1);
        timer.observe(true,epoch,true,false,251,251.);
        auto gap=continuity.observe(epoch,mode,251,false,false);assert(gap.hold&&!gap.clock_reset);
        counts=assists.observe(epoch,gap.hold,false,0);assert(counts.fly==1&&counts.teleport==1);
        assert(!timer.observe(true,epoch,gap.hold,false,251,251.1));
        assert(timer.view().phase==basic_timer_phase::running&&timer.view().elapsed_ms>=251000);
        assert(wall.observe(epoch,true,false,false,252000)==250000);
        // Explicit click, authoritative native dispatch, delayed local event.
        assert(rescue.begin_menu(epoch,pawn,mode,252000));rescue.dispatch(252000);
        assert(rescue.begin_teleport(epoch,pawn,mode,252010,{0,0,0},{100,100,100}));rescue.end_menu();
        assert(!rescue.confirm_arrival(epoch,pawn,mode,252011,{0,0,0}));assert(rescue.consume()==0);
        assert(rescue.confirm_arrival(epoch,pawn,mode,252100,{100,100,100}));assert(rescue.consume()==1);
        assert(!rescue.confirm_arrival(epoch,pawn,mode,252101,{100,100,100})&&rescue.consume()==0);
        counts=assists.observe(epoch,true,false,1);
        assert(counts.fly==1&&counts.teleport==2&&counts.assisted());
        assert(!continuity.observe(epoch,mode,252,true,false).hold);
        timer.observe(true,epoch,true,false,252,252.);assert(timer.view().elapsed_ms==252000);
        // Unrelated movement, a failed request and a native Race teleport must not count.
        assert(!rescue.begin_teleport(epoch,pawn,mode,253000,{1,2,3},{20,30,40}));
        assert(rescue.begin_menu(epoch,pawn,mode,253000));rescue.end_menu();
        assert(!rescue.begin_teleport(epoch,pawn,mode,253100,{1,2,3},{20,30,40}));
        assert(rescue.begin_menu(epoch,pawn,mode,253200));
        assert(rescue.begin_teleport(epoch,pawn,mode,253201,{1,2,3},{1,2,3}));
        rescue.end_menu();assert(!rescue.confirm_arrival(epoch,pawn,mode,253202,{1,2,3}));
        assert(!rescue.pending(259000)&&rescue.consume()==0);
        assert(!rescue.begin_menu(epoch,pawn,5,259001));
        assert(!rescue.begin_teleport(epoch,pawn,5,259002,{1,2,3},{20,30,40}));
        assert(rescue.consume()==0);
        // Actual game reset zeroes timer and starts a clean attempt.
        assert(!continuity.observe(epoch,mode,0,false,false).hold);
        counts=assists.observe(epoch,false,false,0);assert(!counts.assisted());
        assert(!continuity.observe(epoch,mode,1,true,false).hold);
        counts=assists.observe(epoch,true,false,0);assert(!counts.assisted());
        // Direct clock rollback (without an observed zero), world and mode changes.
        continuity.observe(epoch,mode,40,true,false);
        assert(continuity.observe(epoch,mode,1,true,false).clock_reset);
        assert(!continuity.observe(epoch+1,mode,251,false,false).hold);
    }

    {
        native_rescue_assist TP;
        const int epoch=17,pawn=39,mode=0;
        const native_teleport_sample start{{0,0,0},false,false};
        // Nearest safe location: outer button plus inner settings delegate
        // are one request, even when nested BP nodes bypass ProcessEvent.
        assert(TP.begin_menu(epoch,pawn,mode,100,start));
        assert(TP.begin_menu(epoch,pawn,mode,101,start));
        assert(!TP.observe_native(epoch,pawn,mode,102,{{10,0,0},false,false}));
        TP.end_menu();
        assert(!TP.observe_native(epoch,pawn,mode,103,{{100,100,100},true,false}));
        assert(TP.observe_native(epoch,pawn,mode,104,{{100,100,100},false,true}));
        TP.end_menu();
        assert(!TP.observe_native(epoch,pawn,mode,105,{{100,100,100},false,true},true));
        assert(TP.consume()==1&&TP.consume()==0);
        // Highest unlocked point: native state starts inside exact button,
        // arrival/replication may happen after its return (client or host).
        assert(TP.begin_menu(epoch,pawn,mode,200,start));
        assert(!TP.observe_native(epoch,pawn,mode,201,{{0,0,0},true,false}));
        TP.end_menu();
        assert(TP.pending(202));
        assert(!TP.observe_native(epoch,pawn,mode,203,{{0,0,0},true,false}));
        assert(TP.observe_native(epoch,pawn,mode,204,{{200,0,0},false,true},true));
        assert(TP.consume()==1);
        // Load checkpoint: exact local Rescue(Srv) target; unobserved
        // incidental motion is not proof. Only native completion/edge at
        // the verified target may count. No later unrelated target refine.
        assert(TP.begin_menu(epoch,pawn,mode,300,start));TP.dispatch(301);
        assert(TP.begin_teleport(epoch,pawn,mode,302,{0,0,0},{300,0,0},split_point{300,0,90}));
        TP.end_menu();
        assert(!TP.begin_teleport(epoch,pawn,mode,303,{0,0,0},{999,0,0},{},true));
        assert(!TP.observe_native(epoch,pawn,mode,304,{{300,0,90},false,false}));
        assert(TP.observe_native(epoch,pawn,mode,305,{{300,0,90},false,true},true));
        assert(TP.consume()==1);
        // Native RescueTransform changed to the exact arrived location
        // within the verified click, even with no observable flag edge.
        assert(TP.begin_menu(epoch,pawn,mode,400,native_teleport_sample{{0,0,0},false,false,split_point{10,0,0},{}}));
        assert(TP.observe_native(epoch,pawn,mode,401,{{400,0,90},false,false,split_point{400,0,0},split_point{400,0,90}}));
        TP.end_menu();assert(TP.consume()==1);
        // Failed menu/cancel, unrelated pads, cuts, stale native flags, and
        // automatic native TP after a dispatch-only failure are never counted.
        assert(TP.begin_menu(epoch,pawn,mode,500,start));TP.end_menu();
        assert(!TP.observe_native(epoch,pawn,mode,501,{{1000,0,0},false,true},true));
        assert(TP.consume()==0);
        assert(TP.begin_menu(epoch,pawn,mode,600,start));TP.dispatch(601);TP.end_menu();
        assert(!TP.begin_teleport(epoch,pawn,mode,602,{0,0,0},{999,0,0}));
        assert(!TP.observe_native(epoch,pawn,mode,603,{{999,0,0},false,true},true));
        assert(TP.consume()==0);
        assert(TP.begin_menu(epoch,pawn,mode,700,start));
        assert(!TP.observe_native(epoch,pawn,mode,701,{{0,0,0},true,false}));
        TP.end_menu();
        assert(!TP.observe_native(epoch,pawn,mode,702,{{0,0,0},false,false},true));
        assert(!TP.observe_native(epoch,pawn,mode,703,{{999,0,0},false,true},true));
        assert(TP.consume()==0);
        assert(TP.begin_menu(epoch,pawn,mode,800,native_teleport_sample{{0,0,0},false,true}));
        assert(!TP.observe_native(epoch,pawn,mode,801,{{0,0,0},false,true}));
        TP.end_menu();
        assert(!TP.observe_native(epoch,pawn,mode,802,{{100,0,0},false,true}));
        assert(TP.consume()==0);
        // A direct native setter returned false. Even a new flag/partial
        // motion cannot stand in for its failed exact result.
        assert(TP.begin_menu(epoch,pawn,mode,850,start));
        assert(TP.begin_teleport(epoch,pawn,mode,851,{0,0,0},{100,0,0}));
        TP.reject_target();
        assert(!TP.observe_native(epoch,pawn,mode,852,{{50,0,0},false,true},true));
        TP.end_menu();assert(TP.consume()==0);
        assert(!TP.begin_menu(epoch,pawn,5,900,start));
        assert(!TP.observe_native(epoch,pawn,5,901,{{1000,0,0},true,true},true)&&TP.consume()==0);
        // Genuinely new world/pawn and expired clicks invalidate evidence.
        assert(TP.begin_menu(epoch,pawn,mode,1000,start));
        assert(!TP.observe_native(epoch+1,pawn,mode,1001,{{1000,0,0},true,true},true));
        assert(TP.consume()==0);
        assert(TP.begin_menu(epoch,pawn,mode,2000,start));TP.end_menu();
        assert(!TP.observe_native(epoch,pawn,mode,8000,{{1000,0,0},true,true},true));
        assert(TP.consume()==0);
    }

    {native_igt_sampler sampler;
     assert(sampler.observe(40,40.)==40000);
     auto sub=sampler.observe(40,40.5);assert(sub&&*sub==40500);
     // A large wall-time delay, even a long world-clock delay inside a
     // frozen native second, cannot move the display into second 41.
     assert(sampler.observe(40,50.)==40999);
     assert(sampler.observe(41,50.1)==41000);
     assert(!sampler.observe(0,51.));
     native_practice_timer timer;
     assert(!timer.observe(true,-1,false,false,-1,0.));
     assert(!timer.observe(true,1,false,false,0,0.));
     assert(timer.observe(true,1,true,false,1,1.));
     assert(timer.view().elapsed_ms==1000&&timer.view().native_igt_locked);
     timer.observe(true,1,true,false,40,40.);
     assert(timer.view().elapsed_ms==40000);
     assert(basic_timer_display(timer.view(),50000,50150).elapsed_ms==40000);
     timer.observe(true,1,true,false,40,40.5);
     assert(timer.view().elapsed_ms==40500);
     assert(basic_timer_display(timer.view(),60000,70000).stale&&basic_timer_display(timer.view(),60000,70000).elapsed_ms==40500);
     timer.observe(true,1,true,false,41,40.9);assert(timer.view().elapsed_ms==41000);
     timer.observe(true,1,false,false,41,41.,0,-1,true);assert(timer.view().phase==basic_timer_phase::waiting&&timer.view().elapsed_ms==0);
     assert(timer.observe(true,1,true,false,1,42.));assert(timer.view().elapsed_ms==1000);
     // The native countdown is the source of Race elapsed time.
     native_practice_timer race;race.observe(true,-1,false,false,-1,0.);
     race.observe(true,2,false,false,-1,0.,0,900,false,900);
     assert(race.observe(true,2,true,false,-1,1.,0,899,false,900));
     assert(race.view().elapsed_ms==1000);
     race.observe(true,2,true,false,-1,40.,0,860,false,900);
     assert(race.view().elapsed_ms==40000);
     race.observe(true,2,false,true,-1,900.,0,0,false,900);
     assert(race.view().elapsed_ms==900000&&race.view().phase==basic_timer_phase::stopped);
    }
    {native_run_wall_timer wall;
     assert(!wall.observe(1,false,false,false,1000));
     assert(wall.observe(1,true,false,false,2000)==0);
     assert(wall.observe(1,true,false,false,52000)==50000);
     native_practice_timer timer;
     timer.observe(true,1,false,false,0,0.);
     assert(timer.observe(true,1,true,false,1,1.));
     timer.observe(true,1,true,false,40,40.);
     const auto end=wall.observe(1,true,true,false,52000);
     timer.observe(true,1,true,true,40,40.);
     timer.finish_at(timer.view().elapsed_ms,end);
     assert(timer.view().completed&&timer.view().elapsed_ms==40000&&timer.view().final_rta_ms==50000);
     assert(wall.observe(1,true,true,false,62000)==50000);
     timer.finish_at(42000,60000);
     assert(timer.view().elapsed_ms==40000&&timer.view().final_rta_ms==50000);
     timer.observe(true,1,false,false,0,0.,0,-1,true);
     assert(!timer.view().completed&&!timer.view().final_rta_ms);
     assert(!wall.observe(1,false,false,true,63000));
     assert(wall.observe(1,true,false,false,64000)==0);
     assert(wall.observe(1,true,true,false,65000)==1000);
     assert(!wall.observe(2,true,false,false,66000)); // joined after GO
     assert(!wall.observe(2,true,true,false,67000)); // never invent RTA
     assert(!wall.observe(3,false,false,false,68000));
     assert(wall.observe(3,true,false,false,69000)==0);
     assert(!wall.observe(-1,false,false,false,70000));
     assert(!wall.observe(3,true,false,false,71000)); // missing origin after lost identity
     timer.observe(true,3,false,false,0,0.);
     assert(timer.observe(true,3,true,false,1,1.));
     timer.observe(true,3,false,true,11,11.);
     timer.finish_at(timer.view().elapsed_ms,{});
     assert(timer.view().completed&&timer.view().elapsed_ms==11000&&!timer.view().final_rta_ms);
    }
    {practice_timer timer;split_context ctx{1,1,0,1,"Map",true,{0,0,0}};
     assert(timer.add_segment("Map",{"First",split_gate::manual,{},500}));
     assert(timer.add_segment("Map",{"Finish",split_gate::manual,{},500}));
     assert(timer.start_from_native(ctx,1001,1000,1000));
     timer.observe(ctx,40001,false,true,false,true,50000);
     assert(timer.view().current==std::vector<int64_t>{40000});
     timer.observe(ctx,41001,false,true,false,true,51000);
     assert(timer.view().state==split_state::complete&&timer.completed_elapsed()==41000);
    }
    {split_plan old{"Map",{{"Start",split_gate::sphere,{1,2,3},500,1250,1250}},17,true};
     auto migrated=migrate_rta_route_to_igt(old);
     assert(old.attempts==17&&old.segments[0].pb_ms==1250);
     assert(migrated.attempts==0&&migrated.segments[0].pb_ms==-1&&migrated.segments[0].best_ms==-1);
     assert(migrated.rta_attempts==17&&migrated.segments[0].rta_pb_ms==1250&&migrated.segments[0].rta_best_ms==1250);
     assert(migrated.segments[0].name=="Start"&&migrated.segments[0].target.z==3);
     std::stringstream lss;assert(export_practice_lss(lss,old,true));
     assert(lss.str().find("<GameTime>")!=std::string::npos&&lss.str().find("<RealTime>")==std::string::npos);
    }
    { // Explicit RTA uses only the independently observed elapsed wall time.
     split_plan old{"L_Game02",{{"First",split_gate::manual,{},500,30000,30000},{"Finish",split_gate::manual,{},500,70000,40000}},17};
     auto rta=migrate_rta_route_to_igt(old);
     assert(valid_split_plan(rta)&&prefer_rta(rta)&&!has_igt_comparisons(rta)&&has_rta_comparisons(rta));
     std::stringstream file;assert(write_split_plan(file,rta)&&file.str().starts_with("WOUFF_SPLIT_PLAN_V3"));
     auto roundtrip=read_split_plan(file);assert(roundtrip&&roundtrip->rta_attempts==17&&roundtrip->attempts==0&&roundtrip->segments.back().rta_pb_ms==70000);
     std::stringstream fallback_xml;assert(export_practice_lss(fallback_xml,*roundtrip,true));
     assert(fallback_xml.str().find("<RealTime>00:01:10.000</RealTime>")!=std::string::npos&&fallback_xml.str().find("<GameTime>")==std::string::npos);
     practice_timer t;assert(t.replace_plan(*roundtrip));split_context ctx{1,1,0,0,"L_Game02",true,{}};
     assert(t.view().compare_rta&&split_comparison_view(t.view()).plan.segments.back().pb_ms==70000);
     assert(t.start_from_native(ctx,1,0,1000,1000));
     // Simulate Alt-Tab: wall advances far more than native IGT. Manual gate is exact.
     t.observe(ctx,40001,false,true,false,true,55000,55000);
     auto v=t.view();auto cmp=split_comparison_view(v);
     assert(v.current==std::vector<int64_t>{40000}&&cmp.current==std::vector<int64_t>{55000}&&cmp.elapsed_ms==55000);
     assert(completed_split_comparison(cmp,0).delta_ms==25000);
     t.observe(ctx,41001,false,false,false,true,70500,70500);
     cmp=split_comparison_view(t.view());
     assert(live_split_comparison(cmp,cmp.elapsed_ms,true).target_gap_ms==500);
     t.observe(ctx,42001,false,true,false,true,71000,71000);
     v=t.view();assert(v.state==split_state::complete&&v.compare_rta&&t.completed_elapsed()==42000);
     assert(v.plan.segments.back().pb_ms==42000&&v.plan.segments.back().rta_pb_ms==70000);
     assert(split_comparison_view(v).current.back()==71000&&!live_split_comparison(split_comparison_view(v),71000,false).personal_best);
     t.reset();assert(t.view().compare_rta); // Default RTA stays selected even with IGT history.
     t.set_timing_preferences(false,true);assert(!t.view().compare_rta);
     assert(t.start_from_native(ctx,1,0,80000,0));
     t.observe(ctx,10001,false,true,false,true,90000,10000);
     t.observe(ctx,20001,false,true,false,true,100000,20000);
     v=t.view();assert(v.plan.segments.back().pb_ms==20000&&v.plan.segments.back().rta_pb_ms==20000&&!v.compare_rta);
     std::stringstream both_xml;assert(export_practice_lss(both_xml,v.plan,true));
     assert(both_xml.str().find("<GameTime>00:00:20.000</GameTime>")!=std::string::npos&&both_xml.str().find("<RealTime>00:00:20.000</RealTime>")!=std::string::npos);
     // No observed native GO: later wall samples cannot invent an origin.
     practice_timer missing;assert(missing.replace_plan(rta)&&missing.start_from_native(ctx,1,0,1000));
     missing.observe(ctx,10001,false,true,false,true,11000,15000);
     cmp=split_comparison_view(missing.view());assert(cmp.current.empty()&&!cmp.rta_elapsed_ms&&!live_split_comparison(cmp,15000,true).delta_ms);
     missing.observe(ctx,20001,false,true,false,true,21000,25000);
     assert(missing.view().plan.segments.back().rta_pb_ms==70000&&missing.view().plan.rta_attempts==17);
     // A confirmed assist/discontinuity cancels the RTA attempt without writing a new best.
     practice_timer assisted;assert(assisted.replace_plan(rta)&&assisted.start_from_native(ctx,1,0,1000,0));
     assisted.observe(ctx,5001,false,true,false,true,6000,5000);
     assert(assisted.view().plan.segments[0].rta_best_ms==30000);
     assisted.cancel();cmp=split_comparison_view(assisted.view());
     assert(cmp.current.empty()&&!cmp.rta_elapsed_ms&&assisted.view().plan.segments[0].rta_pb_ms==30000);
     assisted.reset();assert(assisted.start_from_native(ctx,1,0,7000,0));
     assisted.observe(ctx,5001,false,true,false,true,12000,5000);
     assisted.observe(ctx,6001,false,false,false,true,13000,4000); // nonmonotonic invalidates RTA only
     assisted.observe(ctx,7001,false,true,false,true,14000,7000);
     assert(assisted.view().plan.segments.back().rta_pb_ms==70000&&!assisted.view().rta_elapsed_ms);
     assisted.reset();assert(assisted.select_map("L_ReturnToHell_P",corporate_reference_plan()));
     assert(!has_rta_comparisons(assisted.view().plan));assert(assisted.select_map("L_Game02"));
     assert(assisted.view().plan.segments.back().rta_pb_ms==70000);
     assert(assisted.clear_timing_history(assisted.view().revision,"L_Game02"));
     assert(!has_igt_comparisons(assisted.view().plan)&&!has_rta_comparisons(assisted.view().plan)&&assisted.view().plan.rta_attempts==0);
     auto incoming=rta;assert(merge_linked_split_comparisons(incoming,assisted.view().plan));
     assert(!has_rta_comparisons(incoming)); // A linked source cannot resurrect cleared history.
    }
    { // Native finish edge samples both domains independently.
     split_plan p{"L_ReturnToHell_P",{{"Lightbringer",split_gate::native_finish,{},500,-1,-1,10000,10000}},0};
     practice_timer t;assert(t.replace_plan(p));
     split_context ctx{1,1,0,0,"L_ReturnToHell_P",true,{}};
     assert(t.start_from_native(ctx,1,0,1000,0));ctx.end_launched=true;
     assert(t.observe_native_finish(ctx,5001,false,true,8000,7000));
     const auto v=t.view();assert(v.state==split_state::complete&&v.plan.segments[0].pb_ms==5000&&v.plan.segments[0].rta_pb_ms==7000);
     assert(split_comparison_view(v).current[0]==7000);
    }
    {run_assist_counter c;
     assert(!c.observe(1,false,true,1).assisted());
     assert(c.observe(1,true,true).fly==1);
     assert(c.observe(1,true,true).fly==1);
     assert(c.observe(1,true,std::nullopt).fly==1);
     assert(c.observe(1,true,true).fly==1);
     auto x=c.observe(1,true,false,2);assert(x.fly==1&&x.teleport==2);
     x=c.observe(1,true,true);assert(x.fly==2&&x.teleport==2);
     assert(!c.observe(1,false,false).assisted());
     assert(!c.observe(1,true,false).assisted());
     assert(c.observe(2,true,true,1).fly==1);
     x=c.observe(2,false,false,0,true);assert(x.fly==1&&x.teleport==1);
     x=c.observe(2,false,true,2,true);assert(x.fly==1&&x.teleport==1);
     assert(!c.observe(2,false,false).assisted());
    }

    {wouff::practice_timer imported;auto first=wouff::classic_reference_plan();assert(imported.replace_plan(first));
     auto prior=imported.view();auto changed=first;changed.segments[0].name="Imported";
     assert(!imported.replace_plan_if_unchanged(changed,prior.revision+1,prior.completion_revision));
     assert(!imported.replace_plan_if_unchanged(changed,prior.revision,prior.completion_revision+1));
     assert(imported.replace_plan_if_unchanged(changed,prior.revision,prior.completion_revision));
     assert(imported.view().plan.segments[0].name=="Imported");
     assert(!imported.replace_plan_if_unchanged(first,prior.revision,prior.completion_revision));}

    {practice_timer t;split_context ctx{1,1,0,0,"Map",true,{0,0,0}};
     assert(t.add_segment("Map",{"Rise",split_gate::altitude,{0,0,100},500}));
     assert(t.add_segment("Map",{"Finish",split_gate::altitude,{0,0,200},500}));
     assert(t.start_from_native(ctx,1000,0));ctx.position.z=110;t.observe(ctx,1100,false,false,false,false);
     assert(t.view().current.empty()&&t.view().state==split_state::running);
     t.observe(ctx,1200,false,true,false,false);assert(t.view().current==std::vector<int64_t>{200});
     ctx.position.z=210;t.observe(ctx,1300,false,false,false,true);assert(t.view().state==split_state::complete);
    }
    {practice_timer t;split_context ctx{1,1,0,0,"L_ReturnToHell_P",true,{0,0,0}};
     assert(t.add_segment(ctx.map,{"Finish",split_gate::native_finish,{},500}));
     assert(t.start_from_native(ctx,1000,0));ctx.end_launched=true;
     assert(!t.observe_native_finish(ctx,1100,false,false));t.observe(ctx,1100,false,false,false,false);
     assert(t.view().current.empty());t.observe(ctx,1200,false,false,false,true);assert(t.view().current.empty());
     t.observe(ctx,1300,false,true,false,false);assert(t.view().state==split_state::complete);
    }
    {practice_timer partial;split_context ctx{1,1,0,0,"Map",true,{0,0,0}};
     const split_plan plan{"Map",{{"A",split_gate::manual},{"B",split_gate::manual}},0};
     assert(partial.replace_plan(plan));assert(partial.take_timing_updates().empty());
     partial.observe(ctx,1000,false,true);auto started=partial.take_timing_updates();
     assert(started.size()==1&&started[0].plan.attempts==1&&started[0].plan.segments[0].best_ms==-1);
     partial.observe(ctx,1400,false,true);partial.reset();auto saved=partial.take_timing_updates();
     assert(saved.size()==1&&saved[0].plan.segments[0].best_ms==400&&saved[0].plan.segments[1].pb_ms==-1);
     std::stringstream file;assert(write_split_plan(file,saved[0].plan));auto reloaded=read_split_plan(file);
     assert(reloaded&&reloaded->attempts==1&&reloaded->segments[0].best_ms==400);
     partial.set_auto_save(false);partial.observe(ctx,2000,false,true);partial.observe(ctx,2300,false,true);
     assert(partial.take_timing_updates().empty());assert(partial.view().plan.segments[0].best_ms==300);
     partial.reset();partial.set_auto_save(true);assert(partial.take_timing_updates().empty());
     partial.observe(ctx,3000,false,true);partial.observe(ctx,3400,false,true);partial.observe(ctx,3800,false,true);
     auto completed=partial.take_timing_updates();assert(completed.size()==1&&completed[0].plan.segments.back().pb_ms==800);
     auto source=plan;source.attempts=2;source.segments[0].pb_ms=450;source.segments[1].pb_ms=900;source.segments[0].best_ms=350;
     assert(merge_linked_split_comparisons(source,completed[0].plan));
     assert(source.segments[0].pb_ms==400&&source.segments[1].pb_ms==800&&source.segments[0].best_ms==300&&source.attempts==3);
     source.segments[0].name="Different";assert(!merge_linked_split_comparisons(source,completed[0].plan));
    }
    {practice_timer maps;const auto initial=maps.view();
     assert(maps.select_map("L_Game02",classic_reference_plan(),false,initial.revision));
     const auto first=maps.view();assert(first.plan.segments.size()==14);
     assert(!maps.select_map("L_ReturnToHell_P",{},false,initial.revision));
     assert(maps.select_map("L_ReturnToHell_P",{},false,first.revision));
     assert(maps.view().plan.map=="L_ReturnToHell_P"&&maps.view().plan.segments.empty());
     assert(!maps.add_segment("L_Game02",{"Wrong",split_gate::manual}));
     assert(maps.add_segment("L_ReturnToHell_P",{"Second map",split_gate::manual}));
     assert(maps.select_map("L_Game02"));assert(maps.view().plan.segments.size()==14);
     assert(maps.clear_plan());assert(maps.view().plan.map=="L_Game02");
     assert(maps.select_map("L_ReturnToHell_P"));assert(maps.view().plan.segments[0].name=="Second map");
     split_context live{1,1,0,0,"L_ReturnToHell_P",true,{0,0,0}};
     assert(maps.start_from_native(live,1000,0));assert(!maps.select_map("L_Game02"));
     assert(maps.select_map("L_Game02",classic_reference_plan(),true));assert(maps.view().plan.segments.empty());
     assert(maps.select_map("L_ReturnToHell_P"));assert(maps.view().plan.attempts==1);
     assert(manual_split_import_context(true,false,"","L_Game02","L_Game02",false));
     assert(!manual_split_import_context(true,true,"L_Game02","L_Game02","L_Game02",false));
     assert(!manual_split_import_context(true,false,"","L_Game02","L_ReturnToHell_P",false));
     assert(manual_split_import_context(false,true,"L_Game02","L_Game02","L_Game02",false));
     assert(!manual_split_import_context(false,true,"L_ReturnToHell_P","L_Game02","L_Game02",false));
     assert(!manual_split_import_context(false,true,"L_Game02","L_Game02","L_Game02",true));
     assert(!manual_split_import_context(false,false,"","L_Game02","L_Game02",false));
    }
    {practice_timer delta;
     split_plan comparison{"Map",{{"First",split_gate::manual,{},500,1000,950},{"Final",split_gate::manual,{},500,3000,1800}},8};
     assert(delta.replace_plan(comparison));split_context ctx{1,1,0,0,"Map",true,{0,0,0}};
     delta.observe(ctx,10000,false,true);
     auto d=live_split_comparison(delta.view(),500,true);
     assert(!d.live&&!d.delta_ms&&d.target_gap_ms==-500); // target remaining, not a fictional lead
     d=live_split_comparison(delta.view(),1100,true);
     assert(d.live&&d.delta_ms==100&&d.tone==split_pace_tone::behind_losing);
     delta.observe(ctx,10800,false,true);auto view=delta.view();
     auto row=completed_split_comparison(view,0);
     assert(row.delta_ms==-200&&row.best_segment&&row.tone==split_pace_tone::gold);
     assert(view.plan.segments[0].best_ms==800&&split_reference_best(view,0)==950);
     d=live_split_comparison(view,1800,true);assert(!d.live&&d.delta_ms==-200&&d.target_gap_ms==-1200);
     d=live_split_comparison(view,2900,true);assert(d.live&&d.delta_ms==-100&&d.tone==split_pace_tone::ahead_losing);
     d=live_split_comparison(view,3100,true);assert(d.live&&d.delta_ms==100&&d.tone==split_pace_tone::behind_losing);
     assert(!live_split_comparison(view,3100,false).live);
     // Keep the 1s snapshot gap guard satisfied while reaching last split.
     delta.observe(ctx,11700,false,false);delta.observe(ctx,12600,false,true);view=delta.view();
     assert(view.state==split_state::complete&&view.plan.segments.back().pb_ms==2600);
     assert(split_reference_pb(view,1)==3000&&completed_split_comparison(view,1).delta_ms==-400);
     d=live_split_comparison(view,2600,false);assert(d.personal_best&&d.delta_ms==-400&&d.tone==split_pace_tone::new_pb);
     delta.reset();view=delta.view();assert(view.comparison_pb.empty()&&split_reference_pb(view,1)==2600);
     delta.observe(ctx,20000,false,true);assert(split_reference_pb(delta.view(),1)==2600);
     assert(split_delta_text(-1234)=="-1.23"&&split_delta_text(567)=="+0.57"&&split_delta_text(61000)=="+01:01.000");
     practice_timer first;auto no_pb=comparison;for(auto& x:no_pb.segments){x.pb_ms=-1;x.best_ms=-1;}
     assert(first.replace_plan(no_pb));first.observe(ctx,30000,false,true);assert(!live_split_comparison(first.view(),500,true).delta_ms);
     first.observe(ctx,30500,false,true);assert(completed_split_comparison(first.view(),0).best_segment);
     first.observe(ctx,31000,false,true);auto new_first=live_split_comparison(first.view(),1000,false);
     assert(new_first.first_pb&&new_first.personal_best&&!new_first.delta_ms);
    }
    {practice_timer history;
     split_plan old{"L_Game02",{{"First",split_gate::manual,{},500,1000,900},{"Final",split_gate::manual,{},500,2000,800}},23};
     assert(history.replace_plan(old));const auto before=history.view();
     assert(!history.clear_timing_history(before.revision+1,before.plan.map));
     assert(!history.clear_timing_history(before.revision,"L_ReturnToHell_P"));
     assert(history.select_map("L_ReturnToHell_P",split_plan{"L_ReturnToHell_P",{{"Other",split_gate::manual,{},500,5000,4500}},3}));
     assert(history.select_map("L_Game02"));split_context ctx{1,1,0,0,"L_Game02",true,{0,0,0}};
     history.observe(ctx,1000,false,true);assert(!history.clear_timing_history(history.view().revision,"L_Game02"));
     history.observe(ctx,1500,false,true);history.reset();
     assert(history.clear_timing_history(history.view().revision,"L_Game02"));const auto reset=history.view();
     assert(reset.plan.attempts==0&&reset.plan.local_comparisons_only&&reset.plan.segments.size()==2);
     assert(reset.plan.segments[0].name=="First"&&reset.plan.segments[0].gate==split_gate::manual&&reset.plan.segments[0].pb_ms==-1&&reset.plan.segments[0].best_ms==-1);
     assert(history.take_timing_updates().empty());
     std::stringstream file;assert(write_split_plan(file,reset.plan));assert(file.str().starts_with("WOUFF_SPLIT_PLAN_V2"));
     auto read=read_split_plan(file);assert(read&&read->local_comparisons_only);
     auto incoming=old;assert(merge_linked_split_comparisons(incoming,*read));
     assert(incoming.local_comparisons_only&&incoming.attempts==0&&incoming.segments[0].pb_ms==-1);
     assert(history.select_map("L_ReturnToHell_P"));assert(history.view().plan.attempts==3);
     assert(history.select_map("L_Game02"));history.observe(ctx,2000,false,true);history.observe(ctx,2600,false,true);
     assert(history.view().plan.attempts==1&&history.view().plan.segments[0].best_ms==600);
     incoming=old;assert(merge_linked_split_comparisons(incoming,history.view().plan));
     assert(incoming.attempts==1&&incoming.segments[0].best_ms==600&&incoming.segments[1].pb_ms==-1);
     std::stringstream v1;assert(write_split_plan(v1,old));assert(v1.str().starts_with("WOUFF_SPLIT_PLAN_V1"));auto v1r=read_split_plan(v1);assert(v1r&&!v1r->local_comparisons_only);
    }
    {assert(discord_choice_default(-1)==1&&discord_choice_default(1)==1&&discord_choice_default(0)==0&&discord_choice_default(99)==0);
     discord_run_tracker tracker;
     discord_run_sample run;run.world=1;run.mode=0;run.players=2;run.map="L_ReturnToHell_P";run.live=false;
     auto a=tracker.observe(run);assert(a.details=="The Corporate Ladder"&&a.state=="Normal \xC2\xB7 Duo | Waiting to start"&&a.start==0&&a.end==0);
     run.live=true;run.seconds=12;run.unix_seconds=1000;run.height=910.0;
     a=tracker.observe(run);assert(a.details=="The Corporate Ladder"&&a.state=="Normal \xC2\xB7 Duo | 910m (Peak 910m) | IGT 00:12"&&a.start==988&&a.end==0);
     run.height=842;run.seconds=13;run.unix_seconds=1001;
     a=tracker.observe(run);assert(a.details=="The Corporate Ladder"&&a.state=="Normal \xC2\xB7 Duo | 842m (Peak 910m) | IGT 00:13"&&a.start==988);
     run.flying=true;run.height=1000;a=tracker.observe(run);assert(a.details=="The Corporate Ladder"&&a.state=="[FLYING] \xC2\xB7 Normal \xC2\xB7 Duo | 1000m (Peak 1000m) | IGT 00:13");
     run.flying=false;run.height=900;a=tracker.observe(run);assert(a.details=="The Corporate Ladder"&&a.state.find("[FLYING]")==std::string::npos&&a.state.starts_with("[Training] \xC2\xB7 Normal \xC2\xB7 Duo"));
     run.resetting=true;run.live=false;a=tracker.observe(run);assert(a.state=="Normal \xC2\xB7 Duo | Resetting run"&&a.start==0);
     run.resetting=false;run.live=true;run.height=2;run.seconds=0;run.unix_seconds=1100;a=tracker.observe(run);assert(a.details=="The Corporate Ladder"&&a.state=="Normal \xC2\xB7 Duo | 2m (Peak 2m) | IGT 00:00"&&a.start==1100);
     run.teleported=true;a=tracker.observe(run);assert(a.state.starts_with("[Training] \xC2\xB7 Normal \xC2\xB7 Duo"));
     run.teleported=false;a=tracker.observe(run);assert(a.state.starts_with("[Training] \xC2\xB7 Normal \xC2\xB7 Duo"));
     run.world=2;run.mode=5;run.players=6;run.map="L_Game02";run.seconds=900;run.unix_seconds=1200;run.height=40;
     a=tracker.observe(run);assert(a.details=="Hell To Heaven"&&a.state=="Race \xC2\xB7 6 players | 40m (Peak 40m) | Time left 15:00"&&a.end==2100&&a.start==0);
     run.seconds=899;run.unix_seconds=1201;run.height=10;a=tracker.observe(run);assert(a.end==2100&&a.state=="Race \xC2\xB7 6 players | 10m (Peak 40m) | Time left 14:59");
     run.height.reset();a=tracker.observe(run);assert(a.state=="Race \xC2\xB7 6 players | Height unavailable | Time left 14:59");
     run.finished=true;run.live=false;a=tracker.observe(run);assert(a.details=="Hell To Heaven"&&a.state=="Race \xC2\xB7 6 players | Run finished"&&a.end==0);
     assert(discord_group_name(0,1)=="Solo"&&discord_group_name(1,3)=="Trio"&&discord_group_name(2,4)=="Squad");
     assert(discord_group_name(5,1)=="1 player"&&discord_group_name(5,4)=="4 players"&&discord_group_name(0,-1).empty());
     assert(discord_mode_name(1)=="Beginner"&&discord_mode_name(2)=="Lava");
     assert(discord_clock_text(3723,false)=="IGT 1:02:03"&&discord_clock_text(0,true)=="Time left 00:00"&&discord_clock_text(-1,false).empty());
     a=tracker.observe({});assert(a.details=="Main menu"&&a.state.empty()&&a.start==0&&a.end==0);
     discord_run_sample waiting;waiting.world=3;waiting.map="L_Game02";
     for(int mode:{0,1,2})for(int players:{1,2,3,4}){
         waiting.mode=mode;waiting.players=players;
         a=tracker.observe(waiting);
         assert(a.details=="Hell To Heaven"&&a.state==discord_mode_name(mode)+" \xC2\xB7 "+discord_group_name(mode,players)+" | Waiting to start");
         assert(a.details.find('|')==std::string::npos&&a.state.find('\n')==std::string::npos&&a.state.size()<=128);
     }
     waiting.mode=5;waiting.players=4;waiting.map="L_ReturnToHell_P";
     a=tracker.observe(waiting);assert(a.details=="The Corporate Ladder"&&a.state=="Race \xC2\xB7 4 players | Waiting to start");
     waiting.players=-1;a=tracker.observe(waiting);assert(a.state=="Race | Waiting to start");
     waiting.flying=true;a=tracker.observe(waiting);assert(a.details=="The Corporate Ladder"&&a.state=="[FLYING] \xC2\xB7 Race | Waiting to start");
     waiting.world=4;waiting.map="Workshop";waiting.mode=4;waiting.players=16;waiting.flying=true;waiting.live=true;
     waiting.height=1000000.;waiting.seconds=86400;waiting.unix_seconds=100000;
     a=tracker.observe(waiting);assert(a.details=="Workshop map"&&a.state.size()<=128&&a.state.find('\n')==std::string::npos);
    }
    {practice_timer timer;auto original=classic_reference_plan(),corporate=corporate_reference_plan();
     original.attempts=25;corporate.attempts=12;
     for(size_t i=0;i<original.segments.size();++i){original.segments[i].pb_ms=(i+1)*2000;original.segments[i].best_ms=1500;}
     for(size_t i=0;i<corporate.segments.size();++i){corporate.segments[i].pb_ms=(i+1)*3000;corporate.segments[i].best_ms=2500;}
     const auto serialize=[](const split_plan& p){std::ostringstream o;assert(write_split_plan(o,p));return o.str();};
     assert(timer.replace_plan(original));const auto initial=timer.view();
     assert(!timer.clear_timing_history_for_maps(initial.revision,original.map,{{original.map,{}},{corporate.map,{}}}));
     assert(serialize(timer.view().plan)==serialize(original)); // no partial clear when other plan unavailable
     const auto only_other=timer.clear_timing_history_for_maps(initial.revision,original.map,{{corporate.map,corporate}});
     assert(only_other&&only_other->size()==1&&only_other->front().plan.map==corporate.map);
     assert(serialize(timer.view().plan)==serialize(original)); // selected map and data unchanged
     assert(timer.select_map(corporate.map));auto cleared=timer.view().plan;
     assert(cleared.attempts==0&&cleared.local_comparisons_only&&cleared.segments.back().pb_ms==-1);
     assert(cleared.segments.back().gate==corporate.segments.back().gate);
     assert(timer.replace_plan(corporate));assert(timer.select_map(original.map));
     auto both=timer.clear_timing_history_for_maps(timer.view().revision,original.map,{{original.map,{}},{corporate.map,{}}});
     assert(both&&both->size()==2&&timer.view().plan.map==original.map);
     for(const auto& item:*both){assert(item.plan.attempts==0&&item.plan.local_comparisons_only);for(const auto& segment:item.plan.segments)assert(segment.pb_ms==-1&&segment.best_ms==-1);}
     assert(timer.select_map(corporate.map)&&timer.view().plan.attempts==0);
     assert(timer.select_map(original.map)&&timer.view().plan.attempts==0);
    }
    {const auto route=corporate_reference_plan();assert(valid_split_plan(route)&&route.segments.size()==12);
     const std::vector<std::string> expected={"Career path","Dumping grounds","Rush hour","Chains of torment","Career steps","Lower city","Concrete jungle","World summit","One with nature","Container yard","Retirement path","Lightbringer"};
     for(size_t i=0;i<expected.size();++i)assert(route.segments[i].name==expected[i]);
     auto legacy=route;legacy.segments[0].name="The Career Path (143m)";legacy.segments[7].name="On Top of the World (1908m)";legacy.segments.back().name="Finish";
     legacy.attempts=19;legacy.local_comparisons_only=true;
     for(size_t i=0;i<legacy.segments.size();++i){legacy.segments[i].pb_ms=1000*(i+1);legacy.segments[i].best_ms=1000;}
     std::stringstream previous;assert(write_split_plan(previous,legacy));auto migrated=read_split_plan(previous);assert(migrated&&migrated->attempts==19&&migrated->local_comparisons_only);
     for(size_t i=0;i<expected.size();++i){const auto& x=migrated->segments[i];const auto& y=legacy.segments[i];assert(x.name==expected[i]&&x.gate==y.gate&&x.target.x==y.target.x&&x.target.y==y.target.y&&x.target.z==y.target.z&&x.radius==y.radius&&x.pb_ms==y.pb_ms&&x.best_ms==y.best_ms);}
     auto fresh=route;assert(merge_linked_split_comparisons(fresh,legacy)&&fresh.attempts==19&&fresh.segments.back().pb_ms==12000);
     auto custom=route;custom.segments[0].name="My Career path variant";normalize_corporate_split_names(custom);assert(custom.segments[0].name=="My Career path variant");
     auto first_map=classic_reference_plan();first_map.segments[0].name="Finish";normalize_corporate_split_names(first_map);assert(first_map.segments[0].name=="Finish");
     const auto first=route.segments[0];assert(first.name=="Career path"&&first.target.x==20708.4&&first.target.z==11949.9);
     const auto& p=first.target;
     assert(within_split_gate(first,{p.x+2499,p.y,p.z-150}));
     assert(!within_split_gate(first,{p.x+2501,p.y,p.z-150}));
     assert(!within_split_gate(first,{p.x,p.y,p.z-151}));
     assert(within_split_gate(first,{p.x+10000,p.y,p.z+4000}));
     assert(!within_split_gate(first,{p.x+10000,p.y,p.z+3999}));
     assert(entering_split_gate(first,{p.x,p.y,p.z},{p.x,p.y,p.z})); // current-level predicate, not sphere edge
     std::stringstream file;assert(write_split_plan(file,route));auto loaded=read_split_plan(file);
     assert(loaded&&loaded->segments.front().gate==split_gate::corporate_checkpoint&&loaded->segments.back().gate==split_gate::native_finish);
     auto wrong=route;wrong.map="L_Game02";assert(!valid_split_plan(wrong));
     practice_timer t;split_plan compact{"L_ReturnToHell_P",{{"A",split_gate::corporate_checkpoint,{0,0,100},2500},{"B",split_gate::corporate_checkpoint,{0,0,200},2500},{"Finish",split_gate::native_finish,{},500}},0};
     assert(t.replace_plan(compact));split_context ctx{1,1,0,0,"L_ReturnToHell_P",true,{0,0,4500}};
     assert(t.start_from_native(ctx,1000,0));t.observe(ctx,1100,false,false);assert(t.view().current.size()==1);
     t.observe(ctx,1200,false,false);assert(t.view().current.size()==2);
     t.observe(ctx,1300,false,false);assert(t.view().current.size()==2);
     ctx.end_launched=true;assert(t.observe_native_finish(ctx,1400));assert(t.view().state==split_state::complete&&t.view().current.back()==400);
     assert(!t.observe_native_finish(ctx,1500));t.reset();
     assert(t.start_from_native(ctx,2000,0));t.observe(ctx,2100,false,false);t.observe(ctx,2200,false,false);
     assert(!t.observe_native_finish(ctx,2300)); // a stale true flag cannot finish the next attempt
     ctx.end_passed=true;t.observe(ctx,2400,false,false);assert(t.view().state==split_state::complete);
     auto incoming=route,manual=route;for(auto& x:manual.segments)x.gate=split_gate::manual;
     assert(merge_linked_split_comparisons(incoming,manual));assert(incoming.segments[0].gate==split_gate::corporate_checkpoint);
    }
    {const auto short_columns=make_split_hud_columns(100,2560);assert(short_columns.width==336&&short_columns.name_end==156);
     const auto long_columns=make_split_hud_columns(230,2560);assert(long_columns.width>336&&long_columns.name_end-12>=230);
     assert(long_columns.delta_end-long_columns.name_end==75&&long_columns.time_end-long_columns.delta_end>=90);
     const auto narrow=make_split_hud_columns(300,390);assert(narrow.width<=350&&narrow.name_end<narrow.delta_end&&narrow.delta_end<narrow.time_end);
    }
    {using T=split_timer_hud_tone;
     split_view v;v.state=split_state::running;
     v.plan={"Map",{{"First",split_gate::manual,{},500,1000,900},{"Second",split_gate::manual,{},500,3000,1700},{"Finish",split_gate::manual,{},500,5000,1800}},5};
     v.comparison_pb={1000,3000,5000};v.comparison_best={900,1700,1800};
     assert(timer_hud_tone(v,live_split_comparison(v,500,true),true)==T::neutral);
     assert(timer_hud_tone(v,live_split_comparison(v,1100,true),true)==T::behind);
     v.current={800};v.plan.segments[0].best_ms=800;
     assert(timer_hud_tone(v,live_split_comparison(v,2000,true),true)==T::ahead);
     assert(timer_hud_tone(v,live_split_comparison(v,3000,true),true)==T::neutral);
     assert(timer_hud_tone(v,live_split_comparison(v,3100,true),true)==T::behind);
     assert(timer_hud_tone(v,live_split_comparison(v,2000,true),true,true)==T::neutral);
     auto summary=summarize_split_hud(v,2000,true);
     assert(summary.previous_segment_delta_ms==-200&&summary.previous_segment_gold&&summary.sum_best_ms==4300&&summary.best_possible_ms==4300);
     assert(summarize_split_hud(v,3000,true).best_possible_ms==4800);
     v.current={800,2900};summary=summarize_split_hud(v,2900,true);
     assert(summary.previous_segment_delta_ms==100&&!summary.previous_segment_gold&&summary.best_possible_ms==4700);
     v.state=split_state::complete;v.current={800,2900,4700};
     assert(timer_hud_tone(v,live_split_comparison(v,4700,false),false)==T::ahead);
     assert(summarize_split_hud(v,4700,false).best_possible_ms==4700);
     v.current.back()=5000;assert(timer_hud_tone(v,live_split_comparison(v,5000,false),false)==T::neutral);
     v.current.back()=5100;assert(timer_hud_tone(v,live_split_comparison(v,5100,false),false)==T::behind);
     v.state=split_state::idle;v.current.clear();assert(timer_hud_tone(v,{},false)==T::neutral);
     v.state=split_state::running;v.comparison_pb={-1,-1,-1};
     assert(timer_hud_tone(v,live_split_comparison(v,100,true),true)==T::ahead);
     v.comparison_pb={0,0,0};assert(timer_hud_tone(v,live_split_comparison(v,100,true),true)==T::ahead);
     v.plan.segments[2].best_ms=-1;assert(!summarize_split_hud(v,100,true).sum_best_ms&&!summarize_split_hud(v,100,true).best_possible_ms);
     v.state=split_state::cancelled;assert(timer_hud_tone(v,{},true)==T::neutral&&!summarize_split_hud(v,100,true).best_possible_ms);
     auto all=make_split_hud_window(14,9,20);assert(all.first==0&&all.last==14);
     auto start=make_split_hud_window(64,0,8);assert(start.first==0&&start.last==8);
     auto middle=make_split_hud_window(64,30,8);assert(middle.first<=30&&middle.last>30&&middle.last-middle.first==8);
     auto end=make_split_hud_window(64,64,8);assert(end.first==56&&end.last==64);
     assert(make_split_hud_window(64,30,0).last==0);
     const auto rows=make_split_hud_rows(14,0,500);assert(rows.separate_finish&&rows.window.last==14);
     assert(rows.offset(13)-rows.offset(12)==63.f&&rows.height()==362.f);
     const auto short_rows=make_split_hud_rows(64,0,184);assert(!short_rows.separate_finish&&short_rows.height()<=184.f);
     const auto finish_rows=make_split_hud_rows(64,63,184);assert(finish_rows.separate_finish&&finish_rows.window.last==64&&finish_rows.height()<=184.f);
     const auto one=make_split_hud_rows(1,0,23);assert(!one.separate_finish&&one.height()==23.f);
     assert(split_hud_delta_text(-53700)=="-53.7"&&split_hud_delta_text(-69000)=="-1:09");
     assert(split_hud_time_text(2486000)=="41:26"&&split_hud_time_text(3661000)=="1:01:01"&&split_hud_time_text(-1)=="-");
     assert(!timer_hud_visible(false,true,true,true,true));
     assert(timer_hud_visible(true,true,false,false,false));
     assert(!timer_hud_visible(true,false,true,false,true));
     assert(!timer_hud_visible(true,false,true,true,false));
     assert(!timer_hud_visible(true,false,false,true,true));
     assert(timer_hud_visible(true,false,true,true,true));
    }
    wouff::basic_timer_view timer{wouff::basic_timer_phase::running,1000,true,1,-1};
    assert(wouff::basic_timer_display(timer,10000,10040).elapsed_ms==1040);
    auto delayed=wouff::basic_timer_display(timer,10000,11000);assert(delayed.stale&&delayed.elapsed_ms==1000);
    timer.phase=wouff::basic_timer_phase::stopped;assert(!wouff::basic_timer_display(timer,10000,11000).stale&&wouff::basic_timer_display(timer,10000,11000).elapsed_ms==1000);

 practice_timer t;
 split_context c{5,17,0,0,"Map",true,{0,0,0}};
 assert(t.add_segment("Map",{"Rise",split_gate::altitude,{0,0,100},500}));
 assert(t.add_segment("Map",{"Finish",split_gate::sphere,{300,0,150},100}));
 assert(t.arm(c));t.observe(c,1000,false,false);assert(t.view().state==split_state::armed);
 t.observe(c,1100,true,false);assert(t.view().state==split_state::running);
 c.position.z=110;c.observed_igt_s=1;t.observe(c,1550,true,false);
 assert(t.view().current==std::vector<int64_t>{450});
 c.position={300,0,150};t.observe(c,1900,true,false);
 auto v=t.view();assert(v.state==split_state::complete&&v.current==std::vector<int64_t>({450,800})&&v.plan.segments[1].pb_ms==800&&v.plan.segments[1].best_ms==350);
 assert(v.observed_igt_s==1&&v.completion_revision>0);
 auto completed=t.completed_plan();assert(completed&&completed->first.segments[1].pb_ms==800);assert(t.completed_elapsed()==800);
 std::stringstream file;assert(write_split_plan(file,v.plan));auto roundtrip=read_split_plan(file);assert(roundtrip&&roundtrip->segments[1].pb_ms==800);
 std::stringstream xml;assert(export_practice_lss(xml,*roundtrip));assert(xml.str().find("<RealTime>00:00:00.800</RealTime>")!=std::string::npos);
 assert(xml_escape_split("<&\"")=="&lt;&amp;&quot;");
 assert(valid_split_name("Départ")&&!valid_split_name(std::string("Bad\xff")));
 assert(split_time_text(3723456)=="01:02:03.456");
 t.reset();assert(t.completed_plan()->first.segments[1].pb_ms==800);c.position={0,0,0};t.observe(c,3000,false,true);c.position.z=120;t.observe(c,3500,true,false);
 c.position={300,0,150};t.observe(c,3900,true,false);v=t.view();assert(v.plan.segments[1].pb_ms==800);
 t.reset();c.position={0,0,0};t.observe(c,4000,false,true);c.position.z=110;t.observe(c,4100,true,false,true);assert(t.view().state==split_state::cancelled&&t.view().plan.segments[1].pb_ms==800);
 auto preset=classic_reference_plan();assert(valid_split_plan(preset)&&preset.segments.size()==14);
 assert(!entering_split_gate({"Z",split_gate::altitude,{0,0,100},500},{0,0,120},{0,0,130}));
 assert(!entering_split_gate({"S",split_gate::sphere_above,{0,0,100},100},{0,0,0},{0,0,50}));
 auto bad=*roundtrip;bad.segments[0].pb_ms=-1;assert(!valid_split_plan(bad));
 std::stringstream oversized("WOUFF_SPLIT_PLAN_V1\nMap 0 999999999\n");assert(!read_split_plan(oversized));
 t.reset();c.map="Wrong";assert(!t.arm(c));
 assert(t.add_segment("Map",{"Manual Finish",split_gate::manual,{0,0,0},500}));assert(t.view().plan.segments[0].pb_ms==-1);
 assert(t.move_segment(2,-1)&&t.view().plan.segments[1].name=="Manual Finish");
 assert(t.edit_segment(1,{"Updated",split_gate::altitude,{0,0,1000},500}));
 assert(t.remove_segment(1)&&t.view().plan.segments.size()==2);assert(!t.move_segment(0,-1));
    practice_timer automatic;
    c={5,17,5,-1,"Map",true,{0,0,0}};
    assert(automatic.add_segment("Map",{"Rise",split_gate::altitude,{0,0,100},500}));
    assert(automatic.start_from_native(c,1000,250));
    c.position.z=110;
    automatic.observe(c,1100,false,false);
    assert(automatic.view().state==split_state::complete&&automatic.view().current[0]==350);
    perf_metrics metrics;perf_window stats;
    assert(!stats.record(6900,metrics,4));
    assert(!stats.record(7100,metrics,4));
    assert(!stats.record(7000,metrics,4));
    assert(stats.record(22000,metrics,4));
    assert(metrics.count.load()==4&&metrics.mean_us.load()==10750&&metrics.max_us.load()==22000);
    assert(metrics.p95_us.load()>=22000&&metrics.p99_us.load()>=22000);
    assert(overlay_slot_ready(5,5)&&!overlay_slot_ready(4,5));
    assert(!overlay_slot_ready(std::numeric_limits<uint64_t>::max(),0));
    bool presenting=false;
    {present_scope a(presenting);assert(a.owner());{present_scope b(presenting);assert(!b.owner());}assert(presenting);}
    assert(!presenting);
    passive_ui_input route;
    assert(!route.route(false,false,ui_input_edge::pointer_down,1));
    assert(!route.route(false,false,ui_input_edge::pointer_up,1));
    assert(route.route(false,true,ui_input_edge::pointer_down,1));
    assert(route.route(true,false,ui_input_edge::other));
    assert(!route.route(false,false,ui_input_edge::pointer_down,2));
    assert(route.route(false,false,ui_input_edge::pointer_up,1));
    assert(!route.route(false,false,ui_input_edge::pointer_up,2));
    assert(route.route(false,false,ui_input_edge::focus));
    assert(route.route(false,false,ui_input_edge::key_up));
    // Native pointer events go to exactly one owner; keyboard/focus stay separate.
    for(unsigned bit:{1u,2u,4u,8u,16u}){
        native_pointer_input native;
        assert(!native.route_buttons(false,bit,0)); // Passive HUD: native down.
        assert(!native.route_buttons(false,0,bit));
        assert(native.route_buttons(true,bit,0));
        assert(native.route_motion(true));
        assert(native.route_scroll(true));
        assert(native.route_motion(false,bit)); // Drag continues across close.
        assert(!native.route_motion(false,0)); // Lost capture must not freeze movement.
        assert(native.route_buttons(false,0,bit)); // No unmatched native up.
        assert(!native.route_motion(false));
        assert(!native.route_scroll(false));
        assert(!native.route_buttons(false,bit,0));
        assert(!native.route_buttons(true,0,bit)); // Open during game-owned press.
        assert(native.route_buttons(true,bit,0));
        assert(native.route_buttons(true,0,bit));
        assert(native.route_buttons(true,bit,0));
        native.focus_lost();
        assert(!native.route_motion(false));
        assert(!native.route_buttons(false,bit,0));
        assert(!native.route_buttons(false,0,bit));
    }
    native_pointer_input mouse, raw;
    assert(mouse.route_buttons(true,1,0));
    assert(!raw.route_buttons(false,1,0)); // Independent raw/legacy streams.
    assert(mouse.route_buttons(false,0,1));
    assert(!raw.route_buttons(true,0,1));
    // Raw packets are indivisible. A forwarded game release with another down
    // must keep that new press game-owned to avoid leaving it stuck.
    assert(!raw.route_buttons(false,1,0));
    assert(!raw.route_buttons(true,2,1));
    assert(!raw.route_buttons(true,0,2));
    assert(raw.route_buttons(true,4,0));
    assert(raw.route_buttons(false,8,4));
    assert(raw.route_buttons(false,0,8));
    assert(!raw.route_motion(false));
    settings_profiles profiles;
    assert(profiles.choose("Default").feature_mask==0&&!profiles.choose("Default").timer);
    assert(profiles.choose("Speedrun Training").input&&profiles.choose("Speedrun Training").timer);
    mod_settings settings=training_settings();settings.fly_speed=1299.5f;settings.hud.input={true,91,92};settings.hud.coordinates={true,21,32};
    settings.action_keys[0]='F';settings.race_seconds=1800;
    assert(profiles.upsert("Race test",settings,false));assert(!profiles.upsert("RACE TEST",settings,false));
    assert(!profiles.upsert("Default",settings,true));assert(!profiles.remove("Speedrun Training"));
    assert(profiles.upsert("Practice \"Two\"",settings,false));
    profiles.startup="Race test";
    std::stringstream config;assert(write_settings_profiles(config,profiles));
    auto restored=read_settings_profiles(config);assert(restored&&*restored==profiles);
    const auto legacy_bytes=[&](bool v2){
        std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(9);
        out<<(v2?"WOUFF_SETTINGS_V2 ":"WOUFF_SETTINGS_V1 ")<<std::quoted(profiles.startup)<<' '<<profiles.entries.size()<<'\n';
        for(const auto& e:profiles.entries){
            const auto& s=e.settings;
            out<<std::quoted(e.name)<<' '<<s.feature_mask<<' '<<s.input<<' '<<s.minimap<<' '<<s.timer<<' '<<s.splits<<' '
               <<s.fly_scroll<<' '<<s.fly_pitch<<' '<<s.fly_hold<<' '<<s.fly_speed<<' '<<s.race_seconds<<' '<<s.ghost_limit;
            for(auto k:s.action_keys)out<<' '<<k;
            for(auto v:{s.hud.input,s.hud.race,s.hud.ghost,s.hud.timer})out<<' '<<v.custom<<' '<<v.horizontal<<' '<<v.vertical;
            if(v2){auto v=s.hud.coordinates;out<<' '<<v.custom<<' '<<v.horizontal<<' '<<v.vertical;}
            out<<' '<<s.foot<<' '<<s.hitbox<<' '<<s.nearby<<' '<<s.radius<<' '<<s.segments;
            for(auto c:s.color)out<<' '<<c;out<<'\n';
        }
        return out.str();
    };
    std::stringstream legacy_profile(legacy_bytes(false));
    auto migrated=read_settings_profiles(legacy_profile);
    assert(migrated&&migrated->choose("Race test").hud.input==settings.hud.input&&!migrated->choose("Race test").hud.coordinates.custom);
    std::stringstream legacy_v2(legacy_bytes(true));
    auto migrated_v2=read_settings_profiles(legacy_v2);
    assert(migrated_v2&&migrated_v2->choose("Race test").hud.coordinates==settings.hud.coordinates&&migrated_v2->choose("Race test").ghost_opacity==.82f);
    assert(restored->choose("race TEST")==settings);assert(restored->remove("Race test")&&restored->startup=="Default");
    settings.fly_speed=0;assert(!profiles.upsert("bad",settings,false));
    std::stringstream invalid_config("WOUFF_SETTINGS_V1 \"missing\" 0");assert(!read_settings_profiles(invalid_config));
    assert(!practice_native_running(0,true,false,0,false));
    assert(!practice_native_running(0,true,true,0,false));
    assert(practice_native_running(0,true,true,1,false));
    assert(!practice_native_running(0,false,true,1,false));
    assert(practice_native_running(5,false,true,1799,false));
    assert(settings_profiles{}.choose("Default").action_keys[5]==33&&settings_profiles{}.choose("Default").action_keys[6]==34);
    wouff::basic_practice_timer basic;
    assert(!basic.observe(true,-1,false,false,-1,100));
    assert(!basic.observe(true,5,false,false,0,200));
    assert(basic.observe(true,5,true,false,0,350));
    assert(basic.view().matched_native_start&&basic.view().elapsed_ms==0);
    basic.observe(true,5,true,false,1,1355);
    assert(basic.view().elapsed_ms==1005&&basic.view().observed_igt_s==1);
    basic.observe(true,5,true,true,2,2355);
    assert(basic.view().phase==wouff::basic_timer_phase::stopped&&basic.view().elapsed_ms==2005);
    basic.observe(true,5,false,false,0,3000);
    assert(basic.observe(true,5,true,false,0,3100));
    basic.observe(true,5,true,false,0,3200,3);
    assert(!basic.observe(true,5,true,false,1,3300));
    assert(basic.observe(true,5,true,false,1,3400,1)&&!basic.view().matched_native_start);
    basic.observe(false,5,true,false,1,3500);
    assert(basic.view().elapsed_ms==0);
    assert(!basic.observe(true,6,true,false,12,4000)); // mid-run enable never claims synchronized
    {basic_practice_timer controls;
     assert(!controls.observe(true,1,false,false,0,100));
     assert(controls.observe(true,1,true,false,1,200));
     assert(!controls.observe(true,1,true,false,2,1200,5)); // Start does not toggle a running timer.
     assert(controls.view().phase==basic_timer_phase::running&&controls.view().elapsed_ms==1000);
     assert(!controls.observe(true,1,true,false,2,1300,4));assert(controls.view().phase==basic_timer_phase::stopped&&controls.view().elapsed_ms==1100);
     assert(!controls.observe(true,1,true,false,3,2000));assert(controls.view().elapsed_ms==1100);
     assert(!controls.observe(true,1,true,false,3,2100,3));assert(controls.view().phase==basic_timer_phase::waiting&&controls.view().elapsed_ms==0);
     assert(!controls.observe(true,1,true,false,4,3000)); // Reset never re-starts on the same live edge.
     assert(controls.observe(true,1,true,false,4,3100,5));controls.finish_at(1250);
     assert(controls.view().phase==basic_timer_phase::stopped&&controls.view().elapsed_ms==1250);
     assert(!controls.observe(true,-1,false,false,-1,4500,3));assert(controls.view().phase==basic_timer_phase::waiting&&controls.view().elapsed_ms==0);
     assert(!controls.observe(true,2,false,false,0,5000));
     assert(controls.observe(true,2,true,false,1,5100));assert(controls.view().matched_native_start);
    }
    basic_practice_timer race;
    assert(!race.observe(true,-1,false,false,-1,100));
    // GameBegun is already true while chained characters are not yet attached.
    assert(!race.observe(true,10,practice_native_running(5,true,false,1800,false),false,-1,200,0,1800));
    assert(!race.observe(true,10,practice_native_running(5,true,true,0,false),false,-1,250,0,0));
    assert(race.observe(true,10,practice_native_running(5,true,true,1799,false),false,-1,300,0,1799));
    assert(race.view().matched_native_start&&race.view().observed_countdown_s==1799);
    race.observe(true,10,practice_native_running(5,true,true,1798,false),false,-1,1300,0,1798);
    assert(race.view().elapsed_ms==1000&&race.view().observed_igt_s==-1);
    race.observe(true,10,practice_native_running(5,true,true,0,true),true,-1,2300,0,0);
    assert(race.view().phase==basic_timer_phase::stopped);
    race.observe(true,-1,false,false,-1,2500);
    assert(race.view().phase==basic_timer_phase::stopped);
    assert(!race.observe(true,11,practice_native_running(5,false,false,0,false),false,-1,2600,0,0));
    assert(race.observe(true,11,practice_native_running(5,false,true,1799,false),false,-1,2800,0,1799));
    assert(race.view().elapsed_ms==0);

    // Reset on the same map: recycled UObject indices alone cannot identify
    // attempts. The new GameState instance must use a fresh epoch.
    native_attempt_identity identity;
    const auto old_epoch=identity.observe(100,5,200,7);
    assert(old_epoch>0&&identity.observe(100,5,200,7)==old_epoch);
    const auto new_epoch=identity.observe(100,5,201,7);
    assert(new_epoch!=old_epoch);
    assert(identity.observe(0,-1,0,-1)==-1);
    assert(identity.observe(100,5,201,7)!=new_epoch);
    assert(!practice_native_running(5,true,true,1790,false,true));
    assert(!practice_native_running(0,true,true,42,false,true));
    basic_practice_timer reset;
    assert(!reset.observe(true,old_epoch,false,false,0,100));
    assert(reset.observe(true,old_epoch,true,false,1,200));
    reset.observe(true,old_epoch,true,false,24,24200);
    assert(!reset.observe(true,old_epoch,false,false,24,24210,0,-1,true));
    assert(reset.view().phase==basic_timer_phase::waiting&&reset.view().elapsed_ms==0);
    assert(!reset.observe(true,new_epoch,false,false,0,26000));
    assert(reset.observe(true,new_epoch,true,false,1,27000));
    assert(reset.view().matched_native_start&&reset.view().elapsed_ms==0);
    reset.observe(true,new_epoch,true,false,2,28000);
    assert(reset.view().elapsed_ms==1000);

}
