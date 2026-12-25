#include "features/ghost_session.hpp"
#include <cassert>
using namespace wouff;
int main(){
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
    assert(s.step(wrong,p,1600,true).state==ghost_state::cancelled&&s.status().completion==1);
    assert(s.arm(c,false,"OnlyGhost"));p.x=3000;
    assert(s.step(c,p,2000,true).state==ghost_state::incompatible);
    p={0,0,0,100,0};assert(s.arm(c,false,"OnlyGhost"));
    assert(s.step(c,p,2100,true).visible==1);
    assert(s.step(c,p,2201,true).state==ghost_state::stopped);
    assert(s.arm(c,true,"Run3"));
    assert(s.step(c,p,2300,true).state==ghost_state::running_record);
    p.x=50000;assert(s.step(c,p,2350,true).state==ghost_state::cancelled);
    p={0,0,0,100,0};assert(s.arm(c,true,"Run4"));
    s.step(c,p,2500,true);
    assert(s.step(c,p,2550,true,true).state==ghost_state::cancelled);
    assert(s.arm(c,true,"Run5"));s.step(c,p,2600,true);
    assert(s.step(c,p,3200,true).state==ghost_state::cancelled);
    for(int i=0;i<15;++i){auto item=*last;item.label="Archive_"+std::to_string(i);assert(s.import_run(std::move(item)));}
    assert(s.status().archived==10);
    assert(s.arm(c,false,"Many"));assert(s.step(c,{0,0,0,100,0},4000,true,false,3).selected==3);
    s.cancel();assert(s.status().visible==0);
    assert(s.arm(c,true,"RunStopped"));s.stop();assert(s.status().completion==1);
    assert(s.arm(c,true,"RunImport"));assert(!s.import_run(*last));s.cancel();
    auto blocked=c;blocked.allowed=false;assert(!s.arm(blocked,true,"Blocked"));

    // Selecting a different archive bank is atomic, bounded, and idle-only.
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
    ghost_session ranked;
    for(int i=0;i<10;++i){auto item=*last;item.label="Best_"+std::to_string(i);item.poses.back().z=2000+i*100;assert(ranked.import_run(std::move(item)));}
    assert(ranked.arm(c,true,"Low"));ranked.step(c,{0,0,0,100,0},10000,true);ranked.step(c,{0,0,0,110,0},10050,true);ranked.stop();
    assert(ranked.completed()&&ranked.completed()->label=="Low"&&ranked.status().archived==10);
    assert(ranked.arm(c,false,"BestAgain"));assert(ranked.step(c,{0,0,0,100,0},11000,true).selected==10);
    auto best_frame=ranked.step(c,{0,0,0,100,0},11100,true);for(size_t i=0;i<best_frame.visible;++i)assert(best_frame.ghosts[i].pose.z>=2000);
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
}
