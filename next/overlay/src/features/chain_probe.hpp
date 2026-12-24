#pragma once

// Portable accounting of observed local chain references. No UObject is dereferenced
// here, no gameplay classification is made from the references or the Chained flag.
#include <cstddef>
#include <cstdint>

namespace wouff {
constexpr int chain_probe_max_refs=16;
struct chain_reference_counts {
    int count=-1;
    int nulls=0;
    int duplicates=0;
    int self_refs=0;
    bool valid=false;
};

inline bool chain_array_header_valid(int count,int capacity,bool has_data,int limit=chain_probe_max_refs) noexcept {
    return limit>=0&&count>=0&&count<=limit&&capacity>=count&&capacity<=4096&&
        (count==0||has_data);
}

inline chain_reference_counts count_chain_references(const std::uintptr_t* values,int count,
                                                     std::uintptr_t self) noexcept {
    if(count<0||count>chain_probe_max_refs||(!values&&count))return {};
    chain_reference_counts out{};
    out.count=count;
    for(int i=0;i<count;++i){
        const auto value=values[i];
        if(!value){++out.nulls;continue;}
        if(self&&value==self)++out.self_refs;
        for(int j=0;j<i;++j)if(values[j]==value){++out.duplicates;break;}
    }
    out.valid=true;
    return out;
}

struct chain_probe_snapshot {
    bool available=false;
    bool local_authority=false;
    bool game_authority=false;
    bool game_attached_flag=false;
    bool pawn_chained_flag=false;
    bool game_begun=false;
    bool recently_teleported=false;
    bool pulling_reference_present=false;
    bool primary_chain_reference_present=false;
    int replicated_locations=-1;
    chain_reference_counts initial{};
    chain_reference_counts replicated{};
    chain_reference_counts connected{};
};
}
