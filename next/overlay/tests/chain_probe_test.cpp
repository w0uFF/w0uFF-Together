#include "features/chain_probe.hpp"
#include <cassert>
#include <cstdio>
#include <type_traits>

int main(){
    using namespace wouff;
    static_assert(std::is_trivially_copyable_v<chain_probe_snapshot>);
    static_assert(std::is_trivially_destructible_v<chain_probe_snapshot>);
    assert(chain_array_header_valid(0,0,false));
    assert(chain_array_header_valid(2,4,true));
    assert(!chain_array_header_valid(2,1,true));
    assert(!chain_array_header_valid(-1,4,true));
    assert(!chain_array_header_valid(1,4,false));
    assert(!chain_array_header_valid(17,17,true));
    assert(!chain_array_header_valid(1,5000,true));
    assert(chain_array_header_valid(32,32,true,64));
    auto c=count_chain_references(nullptr,0,1);
    assert(c.valid&&c.count==0);
    assert(!count_chain_references(nullptr,1,1).valid);
    const std::uintptr_t ids[]={1,2,0,2,1,0};
    c=count_chain_references(ids,6,1);
    assert(c.valid&&c.count==6&&c.nulls==2&&c.duplicates==2&&c.self_refs==2);
    c=count_chain_references(ids,6,0);
    assert(c.valid&&c.self_refs==0&&c.duplicates==2);
    assert(!count_chain_references(ids,17,1).valid);
    chain_probe_snapshot snap{};
    assert(!snap.available&&snap.replicated_locations==-1&&!snap.connected.valid);
    std::puts("CHAIN_PROBE_TEST_OK");
}
