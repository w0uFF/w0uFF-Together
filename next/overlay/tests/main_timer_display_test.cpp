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
    assert(split_main_timer_text(3600000)=="01:00:00.000");
    assert(split_main_timer_text(3600999)=="01:00:00.999");
    assert(split_main_timer_text(12837773)=="03:33:57.773");
    assert(split_main_timer_text(86399999)=="23:59:59.999");
    assert(split_main_timer_text(86400000)=="24:00:00.000");
    // Millisecond precision remains in split/history/export and final results.
    assert(split_time_text(59999)=="00:59.999");
    assert(split_time_text(59999,true)=="00:00:59.999");
    assert(split_time_text(12837773)=="03:33:57.773");
    // Cell positions depend on the font metrics and available width only,
    // never on the changing digit, elapsed value or sampling cadence.
    for(float dpi:{.75f,1.f,1.5f,2.f})for(float width:{120.f,220.f,310.f,500.f})for(bool align_right:{false,true}){
        const auto cells=split_main_clock_cells(width,23.f*dpi,9.f*dpi,8.f*dpi);
        assert(cells.total_width<=width+.001f&&cells.scale<=1.f);
        const auto full=split_main_clock_start(cells,10.f,width,align_right,true);
        const auto short_start=split_main_clock_start(cells,10.f,width,align_right,false);
        assert(std::fabs(short_start-(full+2.f*cells.advance('0')+cells.advance(':')))<.001f);
        for(char d='0';d<='9';++d)assert(cells.advance(d)==cells.advance('0'));
        for(int fps:{30,60,144,240})for(int tick=0;tick<fps;++tick){
            const auto time=split_main_timer_text(3600000+tick*1000/fps);
            assert(time.size()==12&&split_main_clock_hours_digits(time)==2);
            const auto current=split_main_clock_cells(width,23.f*dpi,9.f*dpi,8.f*dpi,split_main_clock_hours_digits(time));
            assert(current.total_width==cells.total_width&&current.scale==cells.scale);
            assert(split_main_clock_start(current,10.f,width,align_right,true)==full);
            float x=full;for(char c:time)x+=current.advance(c);
            assert(std::fabs(x-(full+cells.total_width))<.002f);
        }
        const auto short_text=split_main_timer_text(3599999);
        float x=short_start;for(char c:short_text)x+=cells.advance(c);
        assert(std::fabs(x-(full+cells.total_width))<.002f);
    }
    std::cout<<"MAIN_TIMER_DISPLAY_PASS\n";
}