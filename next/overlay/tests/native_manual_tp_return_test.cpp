#include "features/practice_splits.hpp"
#include <cassert>
#include <iostream>
using namespace wouff;
int main(){
    native_rescue_assist tp;
    const int epoch=17,pawn=39,mode=1;
    const native_teleport_sample before{{1000,2000,3000},false,false};
    const native_teleport_sample arrived{{1800,2300,1600},false,false};
    // Actual trace: mode Beginner, outer+inner accepted at 5406ms, no
    // observed native flags, both callback returns within the same ms.
    assert(tp.begin_menu(epoch,pawn,mode,5406,before));
    assert(tp.begin_menu(epoch,pawn,mode,5406,before));
    assert(!tp.observe_native(epoch,pawn,mode,5406,arrived));
    assert(tp.confirm_menu_return(epoch,pawn,mode,5406,arrived));
    tp.end_menu();
    assert(!tp.confirm_menu_return(epoch,pawn,mode,5406,arrived));
    tp.end_menu();
    assert(!tp.observe_native(epoch,pawn,mode,5422,arrived));
    assert(tp.consume()==1&&tp.consume()==0);
    // Verified button that did nothing, including later generic position
    // changes/pad boosts, cannot authorize a manual TP.
    assert(tp.begin_menu(epoch,pawn,mode,6000,before));
    assert(!tp.confirm_menu_return(epoch,pawn,mode,6000,before));
    tp.end_menu();
    assert(!tp.confirm_menu_return(epoch,pawn,mode,6016,arrived));
    assert(!tp.observe_native(epoch,pawn,mode,6016,arrived));
    assert(tp.consume()==0);
    // Small position noise/ordinary adjustment is not a relocation.
    assert(tp.begin_menu(epoch,pawn,mode,6100,before));
    auto small=before;small.location.x+=10.;
    assert(!tp.confirm_menu_return(epoch,pawn,mode,6100,small));
    tp.end_menu();assert(tp.consume()==0);
    // Failed explicit setter and incorrect exact target cannot be
    // rescued by a different synchronous position.
    assert(tp.begin_menu(epoch,pawn,mode,6200,before));
    assert(tp.begin_teleport(epoch,pawn,mode,6200,before.location,{3000,4000,5000}));
    tp.reject_target();
    assert(!tp.confirm_menu_return(epoch,pawn,mode,6200,arrived));tp.end_menu();assert(tp.consume()==0);
    assert(tp.begin_menu(epoch,pawn,mode,6300,before));
    assert(tp.begin_teleport(epoch,pawn,mode,6300,before.location,{3000,4000,5000}));
    assert(!tp.confirm_menu_return(epoch,pawn,mode,6300,arrived));tp.end_menu();assert(tp.consume()==0);
    // Race, stale epoch or changed pawn are always excluded.
    assert(!tp.begin_menu(epoch,pawn,5,6400,before));
    assert(!tp.confirm_menu_return(epoch,pawn,5,6400,arrived));
    assert(tp.begin_menu(epoch,pawn,mode,6500,before));
    assert(!tp.confirm_menu_return(epoch+1,pawn,mode,6500,arrived));
    assert(tp.begin_menu(epoch,pawn,mode,6600,before));
    assert(!tp.confirm_menu_return(epoch,pawn+1,mode,6600,arrived));
    assert(tp.consume()==0);
    std::cout<<"NATIVE_MANUAL_TP_RETURN_PASS\n";
}