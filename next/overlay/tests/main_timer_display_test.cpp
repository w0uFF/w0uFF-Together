#include "features/practice_splits.hpp"
#include <cassert>
#include <iostream>
using namespace wouff;
int main(){
    assert(split_main_timer_text(-1)=="-");
    assert(split_main_timer_text(0)=="00:00.000");
    assert(split_main_timer_text(999)=="00:00.999");
    assert(split_main_timer_text(59999)=="00:59.999");
    assert(split_main_timer_text(60000)=="01:00.000");
    assert(split_main_timer_text(3599999)=="59:59.999");
    assert(split_main_timer_text(3600000)=="01:00:00");
    assert(split_main_timer_text(3600999)=="01:00:00");
    assert(split_main_timer_text(12837773)=="03:33:57");
    assert(split_main_timer_text(86399999)=="23:59:59");
    assert(split_main_timer_text(86400000)=="24:00:00");
    // Millisecond precision remains in split/history/export and final results.
    assert(split_time_text(59999)=="00:59.999");
    assert(split_time_text(59999,true)=="00:00:59.999");
    assert(split_time_text(12837773)=="03:33:57.773");
    std::cout<<"MAIN_TIMER_DISPLAY_PASS\n";
}