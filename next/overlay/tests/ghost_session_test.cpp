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
}
