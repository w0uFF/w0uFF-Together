#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Reproduce the overlay PCH's missing COM interface macro.
#undef interface
#include "features/livesplit_import.hpp"
#include "features/split_export_windows.hpp"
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
#include <fstream>
using namespace wouff;
int main(){
 OPENFILENAMEW compile_dialog{};compile_dialog.lStructSize=sizeof(compile_dialog);assert(compile_dialog.lStructSize>0);
 split_plan p{"L_Game02",{{"Start & <test>",split_gate::sphere,{1,2,3},500,1250,1250},{"Finish",split_gate::manual,{0,0,0},500,3000,1750}},17};
 std::stringstream s;assert(export_practice_lss(s,p));
 auto parsed=import_lss(s.str(),"L_Game02");
 assert(parsed&&parsed->segments.size()==2&&parsed->segments[0].name=="Start & <test>"&&parsed->segments[0].gate==split_gate::manual);
 assert(parsed->segments[0].pb_ms==1250&&parsed->segments[1].pb_ms==3000&&parsed->segments[1].best_ms==1750&&parsed->attempts==17);
 auto rta_only_as_igt=import_lss(s.str(),"L_Game02",true);
 assert(rta_only_as_igt&&rta_only_as_igt->attempts==0&&rta_only_as_igt->segments[0].pb_ms==-1&&rta_only_as_igt->segments[1].best_ms==-1);
 assert(rta_only_as_igt->rta_attempts==17&&rta_only_as_igt->segments[0].rta_pb_ms==1250&&rta_only_as_igt->segments[1].rta_best_ms==1750&&prefer_rta(*rta_only_as_igt));
 std::stringstream rta_roundtrip;assert(export_practice_lss(rta_roundtrip,*rta_only_as_igt,true));
 auto rta_again=import_lss(rta_roundtrip.str(),"L_Game02",true);assert(rta_again&&prefer_rta(*rta_again)&&rta_again->segments[1].rta_pb_ms==3000);
 auto both=p;both.rta_attempts=17;
 both.segments[0].rta_pb_ms=2000;both.segments[0].rta_best_ms=2000;
 both.segments[1].rta_pb_ms=5000;both.segments[1].rta_best_ms=3000;
 std::stringstream both_xml;assert(export_practice_lss(both_xml,both,true));
 auto both_again=import_lss(both_xml.str(),"L_Game02",true);
 assert(both_again&&!prefer_rta(*both_again)&&both_again->segments[1].pb_ms==3000&&both_again->segments[1].rta_pb_ms==5000&&both_again->segments[1].rta_best_ms==3000);
 std::stringstream igt;assert(export_practice_lss(igt,p,true));
 auto igt_plan=import_lss(igt.str(),"L_Game02",true);
 assert(igt_plan&&igt_plan->segments[0].pb_ms==1250&&igt_plan->segments[1].best_ms==1750&&igt_plan->attempts==17);
 assert(!has_rta_comparisons(*igt_plan)&&!prefer_rta(*igt_plan));
 auto igt_as_rta=import_lss(igt.str(),"L_Game02");
 assert(igt_as_rta&&igt_as_rta->segments[0].pb_ms==-1&&igt_as_rta->segments[1].best_ms==-1);
 auto missing=import_lss("<Run><GameName>Chained Together</GameName><Segments><Segment><Name>A</Name><SplitTimes><SplitTime name=\"Personal Best\"><GameTime>00:00:03</GameTime></SplitTime></SplitTimes></Segment><Segment><Name>B</Name><SplitTimes><SplitTime name=\"Personal Best\"><RealTime>00:00:05.1234567</RealTime></SplitTime></SplitTimes></Segment></Segments></Run>","Map");
 assert(missing&&missing->segments[0].pb_ms==-1&&missing->segments[1].pb_ms==-1);
 auto partial_rta=both;partial_rta.segments[0].rta_pb_ms=-1;partial_rta.segments[0].pb_ms=-1;partial_rta.segments[1].pb_ms=-1;
 partial_rta.segments[0].best_ms=-1;partial_rta.segments[1].best_ms=-1;
 std::stringstream partial_xml;assert(export_practice_lss(partial_xml,partial_rta,true));
 auto partial=import_lss(partial_xml.str(),"L_Game02",true);
 assert(partial&&prefer_rta(*partial)&&partial->segments[0].rta_pb_ms==-1&&partial->segments[1].rta_pb_ms==5000);
 assert(lss_rta_ms(L"01:02:03.1234567")==3723123);
 assert(!lss_rta_ms(L"00:99:00.000")&&!lss_rta_ms(L"-00:00:01.00"));
 assert(!import_lss("<!DOCTYPE Run [<!ENTITY x SYSTEM 'file:///C:/Windows/win.ini'>]><Run><Segments><Segment><Name>&x;</Name></Segment></Segments></Run>","Map"));
 assert(!import_lss("<Run><GameName>Other Game</GameName><Segments><Segment><Name>A</Name></Segment></Segments></Run>","Map"));
 assert(!import_lss("<Run><Segments><Segment><Name>A</Name>","Map"));
 split_plan match{"L_Game02",{{"The Car Race (313m)",split_gate::manual,{0,0,0},500,3000,3000},{"Car race experiment",split_gate::manual,{0,0,0},500,4000,1000}},1};
 assert(attach_classic_reference_gates(match)==1&&match.segments[0].gate==split_gate::sphere&&match.segments[0].pb_ms==3000&&match.segments[1].gate==split_gate::manual);
 match.map="OtherMap";assert(attach_classic_reference_gates(match)==0);
 const auto corporate=corporate_reference_plan();std::stringstream corporate_xml;assert(export_practice_lss(corporate_xml,corporate));
 assert(corporate_xml.str().find("Chained Together - The Corporate Ladder")!=std::string::npos);
 auto corp=import_lss(corporate_xml.str(),"L_ReturnToHell_P");assert(corp&&corp->segments.size()==12);
 assert(!import_lss(corporate_xml.str(),"L_Game02"));assert(attach_classic_reference_gates(*corp)==0);
 assert(attach_corporate_reference_gates(*corp)==12&&corp->segments[0].gate==split_gate::corporate_checkpoint&&corp->segments.back().gate==split_gate::native_finish);
 auto legacy_corporate=corporate;legacy_corporate.segments[0].name="The Career Path (143m)";legacy_corporate.segments[7].name="On Top of the World (1908m)";legacy_corporate.segments[11].name="Finish";
 std::stringstream legacy_xml;assert(export_practice_lss(legacy_xml,legacy_corporate));auto legacy_import=import_lss(legacy_xml.str(),"L_ReturnToHell_P");assert(legacy_import&&attach_corporate_reference_gates(*legacy_import)==12);
 assert(legacy_import->segments[0].name=="Career path"&&legacy_import->segments[7].name=="World summit"&&legacy_import->segments[11].name=="Lightbringer");
 auto unknown=*corp;unknown.segments[0].name="Not the Career Path";unknown.segments[0].gate=split_gate::manual;
 assert(attach_corporate_reference_gates(unknown)==11&&unknown.segments[0].gate==split_gate::manual);
 // Exercise the exact atomic writer called by the asynchronous Save As worker.
 const auto dir=std::filesystem::temp_directory_path()/(L"WouffSplitExportTest_"+std::to_wstring(::GetCurrentProcessId())+L"_"+std::to_wstring(::GetTickCount64()));
 assert(std::filesystem::create_directory(dir));
 const auto destination=dir/L"Custom Splits.lss";
 assert(export_split_lss_atomic(destination,p,false));
 auto load=[&]{std::ifstream in(destination,std::ios::binary);return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>{});};
 const auto first=load();assert(first==s.str()&&import_lss(first,"L_Game02"));
 p.attempts=19;assert(!export_split_lss_atomic(destination,p,false));assert(load()==first);
 assert(export_split_lss_atomic(destination,p,true));const auto updated=import_lss(load(),"L_Game02");assert(updated&&updated->attempts==19);
 assert(!export_split_lss_atomic(dir/L"Wrong.txt",p,false));assert(!std::filesystem::exists(dir/L"Wrong.txt"));
 assert(!export_split_lss_atomic({},p,false));
 assert(std::distance(std::filesystem::directory_iterator(dir),std::filesystem::directory_iterator{})==1);
 std::filesystem::remove(destination);std::filesystem::remove(dir);
 std::cout<<"LIVESPLIT_IMPORT_XMLLITE_OK\n";
}
