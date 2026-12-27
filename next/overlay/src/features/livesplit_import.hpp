#pragma once
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// The overlay precompiled header removes or repurposes the Windows COM
// interface macro. Restore the SDK spelling only within these includes.
#pragma push_macro("interface")
#undef interface
#define interface struct
#include <xmllite.h>
#include <shlwapi.h>
#pragma pop_macro("interface")
#include <memory>
#include <string>
#include <vector>
#include "practice_splits.hpp"
#pragma comment(lib,"xmllite.lib")
#pragma comment(lib,"shlwapi.lib")
namespace wouff {
inline constexpr size_t lss_max_bytes=4*1024*1024;
template<typename T>struct com_release {void operator()(T* p)const{if(p)p->Release();}};
inline std::wstring lss_trim(std::wstring text){
    const auto first=text.find_first_not_of(L" \t\r\n");
    if(first==std::wstring::npos)return {};
    return text.substr(first,text.find_last_not_of(L" \t\r\n")-first+1);
}
inline std::optional<int64_t> lss_rta_ms(std::wstring text){
    text=lss_trim(std::move(text));
    if(text.empty())return {};
    const auto a=text.find(L':');
    if(a==std::wstring::npos)return {};
    const auto b=text.find(L':',a+1);
    if(b==std::wstring::npos)return {};
    const auto dot=text.find(L'.',b+1);
    const auto number=[](std::wstring_view part)->std::optional<int64_t>{
        if(part.empty()||part.size()>7)return {};
        int64_t value=0;
        for(wchar_t c:part){if(c<L'0'||c>L'9')return {};value=value*10+(c-L'0');}
        return value;
    };
    const auto h=number(std::wstring_view(text).substr(0,a));
    const auto m=number(std::wstring_view(text).substr(a+1,b-a-1));
    const auto sec=number(std::wstring_view(text).substr(b+1,dot==std::wstring::npos?std::wstring::npos:dot-b-1));
    if(!h||!m||!sec||*h>24||*m>59||*sec>59)return {};
    int64_t ms=(*h*3600+*m*60+*sec)*1000;
    if(dot!=std::wstring::npos){
        const auto frac=std::wstring_view(text).substr(dot+1);
        if(!number(frac)||frac.size()>7)return {};
        int factor=100;
        for(size_t i=0;i<frac.size()&&i<3;++i){ms+=(frac[i]-L'0')*factor;factor/=10;}
    }
    if(ms>split_max_ms)return {};
    return ms;
}
inline std::optional<std::string> lss_name_utf8(std::wstring value){
    value=lss_trim(std::move(value));
    if(value.empty()||value.size()>96)return {};
    const auto n=::WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0,nullptr,nullptr);
    if(n<=0||n>96)return {};
    std::string result(static_cast<size_t>(n),'\0');
    if(::WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),result.data(),n,nullptr,nullptr)!=n||
        !valid_split_name(result))return {};
    return result;
}
// XML Lite, DTD prohibited and bounded in size/depth; file is never executed.
// The overlay's GameTime mode imports both methods into separate timing fields.
// Split geometry does not exist in LSS; imported segments are manual gates.
inline std::optional<split_plan> import_lss(std::string_view bytes,std::string map,bool game_time=false){
    if(bytes.empty()||bytes.size()>lss_max_bytes||!valid_split_map(map))return {};
    IXmlReader* raw=nullptr;
    if(FAILED(::CreateXmlReader(__uuidof(IXmlReader),reinterpret_cast<void**>(&raw),nullptr))||!raw)return {};
    std::unique_ptr<IXmlReader,com_release<IXmlReader>> reader(raw);
    if(FAILED(reader->SetProperty(XmlReaderProperty_DtdProcessing,DtdProcessing_Prohibit))||
       FAILED(reader->SetProperty(XmlReaderProperty_MaxElementDepth,32)))return {};
    std::unique_ptr<IStream,com_release<IStream>> stream(::SHCreateMemStream(reinterpret_cast<const BYTE*>(bytes.data()),static_cast<UINT>(bytes.size())));
    if(!stream||FAILED(reader->SetInput(stream.get())))return {};
    split_plan plan;plan.map=std::move(map);
    std::vector<std::wstring> path;
    std::wstring game_name,segment_name,pb_time,best_time,rta_pb_time,rta_best_time,attempts;
    bool pb_active=false,root_seen=false;
    const auto is=[&](std::initializer_list<std::wstring_view> wanted){
        if(wanted.size()!=path.size())return false;
        size_t i=0;for(auto item:wanted)if(path[i++]!=item)return false;return true;
    };
    const auto finish_segment=[&](){
        auto name=lss_name_utf8(std::move(segment_name));
        if(!name||plan.segments.size()>=split_max_segments)return false;
        practice_segment s;s.name=std::move(*name);s.pb_ms=lss_rta_ms(pb_time).value_or(-1);s.best_ms=lss_rta_ms(best_time).value_or(-1);
        if(game_time){s.rta_pb_ms=lss_rta_ms(rta_pb_time).value_or(-1);s.rta_best_ms=lss_rta_ms(rta_best_time).value_or(-1);}
        plan.segments.push_back(std::move(s));
        segment_name.clear();pb_time.clear();best_time.clear();rta_pb_time.clear();rta_best_time.clear();pb_active=false;
        return true;
    };
    HRESULT hr=S_OK;XmlNodeType type;
    while((hr=reader->Read(&type))==S_OK){
        if(type==XmlNodeType_DocumentType)return {};
        UINT depth=0;if(FAILED(reader->GetDepth(&depth))||depth>32)return {};
        if(type==XmlNodeType_Element){
            const wchar_t* name=nullptr;UINT count=0;
            if(FAILED(reader->GetLocalName(&name,&count))||!name||count>128||depth>path.size())return {};
            path.resize(depth);path.emplace_back(name,count);
            if(depth==0){if(root_seen||path[0]!=L"Run")return {};root_seen=true;}
            const bool empty=reader->IsEmptyElement()!=FALSE;
            if(is({L"Run",L"Segments",L"Segment"})){
                if(empty)return {};
                segment_name.clear();pb_time.clear();best_time.clear();rta_pb_time.clear();rta_best_time.clear();pb_active=false;
            }
            if(is({L"Run",L"Segments",L"Segment",L"SplitTimes",L"SplitTime"})){
                pb_active=false;
                if(reader->MoveToAttributeByName(L"name",nullptr)==S_OK){
                    const wchar_t* value=nullptr;UINT size=0;
                    if(SUCCEEDED(reader->GetValue(&value,&size))&&value&&std::wstring_view(value,size)==L"Personal Best")pb_active=true;
                    if(FAILED(reader->MoveToElement()))return {};
                }
            }
            if(empty){if(is({L"Run",L"Segments",L"Segment",L"SplitTimes",L"SplitTime"}))pb_active=false;path.pop_back();}
        }else if(type==XmlNodeType_EndElement){
            if(path.size()!=depth)return {};
            if(is({L"Run",L"Segments",L"Segment"})&&!finish_segment())return {};
            if(is({L"Run",L"Segments",L"Segment",L"SplitTimes",L"SplitTime"}))pb_active=false;
            path.pop_back();
        }else if(type==XmlNodeType_Text||type==XmlNodeType_CDATA||type==XmlNodeType_Whitespace){
            std::wstring* dest=nullptr;
            if(is({L"Run",L"GameName"}))dest=&game_name;
            else if(is({L"Run",L"AttemptCount"}))dest=&attempts;
            else if(is({L"Run",L"Segments",L"Segment",L"Name"}))dest=&segment_name;
            else if(pb_active&&is({L"Run",L"Segments",L"Segment",L"SplitTimes",L"SplitTime",game_time?L"GameTime":L"RealTime"}))dest=&pb_time;
            else if(is({L"Run",L"Segments",L"Segment",L"BestSegmentTime",game_time?L"GameTime":L"RealTime"}))dest=&best_time;
            else if(game_time&&pb_active&&is({L"Run",L"Segments",L"Segment",L"SplitTimes",L"SplitTime",L"RealTime"}))dest=&rta_pb_time;
            else if(game_time&&is({L"Run",L"Segments",L"Segment",L"BestSegmentTime",L"RealTime"}))dest=&rta_best_time;
            if(dest){
                const wchar_t* value=nullptr;UINT size=0;
                if(FAILED(reader->GetValue(&value,&size))||!value||dest->size()+size>256)return {};
                dest->append(value,size);
            }
        }
    }
    if(hr!=S_FALSE||!root_seen||!path.empty()||plan.segments.empty())return {};
    auto game=lss_trim(game_name);
    const bool corporate_title=_wcsicmp(game.c_str(),L"Chained Together - The Corporate Ladder")==0;
    if(corporate_title&&plan.map!="L_ReturnToHell_P")return {};
    if(!game.empty()&&!corporate_title&&_wcsicmp(game.c_str(),L"Chained Together")!=0&&_wcsicmp(game.c_str(),L"ChainedTogether")!=0)return {};
    attempts=lss_trim(attempts);
    unsigned n=0;for(wchar_t c:attempts){if(c<L'0'||c>L'9'||n>1000000){n=0;break;}n=n*10+unsigned(c-L'0');}
    plan.attempts=std::min(n,10000000u);
    int64_t last=0,last_rta=0;bool whole_pb=true,whole_rta_pb=true;
    for(const auto& segment:plan.segments){
        if(segment.pb_ms<last||segment.pb_ms<0)whole_pb=false;
        if(segment.rta_pb_ms>=0){if(segment.rta_pb_ms<last_rta)whole_rta_pb=false;last_rta=segment.rta_pb_ms;}
        last=segment.pb_ms;
    }
    if(!whole_pb)for(auto& segment:plan.segments)segment.pb_ms=-1;
    if(!whole_rta_pb)for(auto& segment:plan.segments)segment.rta_pb_ms=-1;
    if(game_time){
        // AttemptCount is global to LiveSplit, not split by method; attribute
        // it to the comparison methods which actually have recorded times.
        plan.rta_attempts=has_rta_comparisons(plan)?plan.attempts:0;
        if(!has_igt_comparisons(plan))plan.attempts=0;
    }
    if(!valid_split_plan(plan))return {};
    normalize_corporate_split_names(plan);
    return plan;
}
inline size_t attach_classic_reference_gates(split_plan& plan){
    if(plan.map!="L_Game02")return 0;
    const auto reference=classic_reference_plan();
    size_t mapped=0;
    for(auto& segment:plan.segments){
        const auto key=classic_split_key(segment.name);
        for(const auto& entry:reference.segments){
            if(key!=classic_split_key(entry.name))continue;
            segment.gate=entry.gate;segment.target=entry.target;segment.radius=entry.radius;++mapped;break;
        }
    }
    return mapped;
}
inline size_t attach_corporate_reference_gates(split_plan& plan){
    if(plan.map!="L_ReturnToHell_P")return 0;
    const auto reference=corporate_reference_plan();
    size_t mapped=0;
    for(auto& segment:plan.segments){
        const auto key=corporate_split_name(segment.name);
        for(const auto& entry:reference.segments){
            if(key!=entry.name)continue;
            segment.gate=entry.gate;segment.target=entry.target;segment.radius=entry.radius;++mapped;break;
        }
    }
    return mapped;
}

}
#endif
