#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Reproduce the overlay PCH's missing COM interface macro.
#undef interface
#include "features/livesplit_import.hpp"
#ifdef interface
#error XmlLite wrapper failed to restore the prior macro state
#endif
#pragma push_macro("interface")
#undef interface
#define interface struct
#include <commdlg.h>
#pragma pop_macro("interface")
#ifdef interface
#error Common-dialog include failed to restore prior macro state
#endif
#include <cassert>
#include <sstream>
#include <iostream>
using namespace wouff;
int main(){
 OPENFILENAMEW compile_dialog{};compile_dialog.lStructSize=sizeof(compile_dialog);assert(compile_dialog.lStructSize>0);
 split_plan p{"L_Game02",{{"Start & <test>",split_gate::sphere,{1,2,3},500,1250,1250},{"Finish",split_gate::manual,{0,0,0},500,3000,1750}},17};
 std::stringstream s;assert(export_practice_lss(s,p));
 auto parsed=import_lss(s.str(),"L_Game02");
 assert(parsed&&parsed->segments.size()==2&&parsed->segments[0].name=="Start & <test>"&&parsed->segments[0].gate==split_gate::manual);
 assert(parsed->segments[0].pb_ms==1250&&parsed->segments[1].pb_ms==3000&&parsed->segments[1].best_ms==1750&&parsed->attempts==17);
 auto missing=import_lss("<Run><GameName>Chained Together</GameName><Segments><Segment><Name>A</Name><SplitTimes><SplitTime name=\"Personal Best\"><GameTime>00:00:03</GameTime></SplitTime></SplitTimes></Segment><Segment><Name>B</Name><SplitTimes><SplitTime name=\"Personal Best\"><RealTime>00:00:05.1234567</RealTime></SplitTime></SplitTimes></Segment></Segments></Run>","Map");
 assert(missing&&missing->segments[0].pb_ms==-1&&missing->segments[1].pb_ms==-1);
 assert(lss_rta_ms(L"01:02:03.1234567")==3723123);
 assert(!lss_rta_ms(L"00:99:00.000")&&!lss_rta_ms(L"-00:00:01.00"));
 assert(!import_lss("<!DOCTYPE Run [<!ENTITY x SYSTEM 'file:///C:/Windows/win.ini'>]><Run><Segments><Segment><Name>&x;</Name></Segment></Segments></Run>","Map"));
 assert(!import_lss("<Run><GameName>Other Game</GameName><Segments><Segment><Name>A</Name></Segment></Segments></Run>","Map"));
 assert(!import_lss("<Run><Segments><Segment><Name>A</Name>","Map"));
 split_plan match{"L_Game02",{{"The Car Race (313m)",split_gate::manual,{0,0,0},500,3000,3000},{"Car race experiment",split_gate::manual,{0,0,0},500,4000,1000}},1};
 assert(attach_classic_reference_gates(match)==1&&match.segments[0].gate==split_gate::sphere&&match.segments[0].pb_ms==3000&&match.segments[1].gate==split_gate::manual);
 match.map="OtherMap";assert(attach_classic_reference_gates(match)==0);
 std::cout<<"LIVESPLIT_IMPORT_XMLLITE_OK\n";
}
