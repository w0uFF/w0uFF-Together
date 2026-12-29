#include "features/hud_snapshot_mailbox.hpp"
#include <cassert>
struct observed {int value=0;static inline int copies=0;observed& operator=(const observed& o){value=o.value;++copies;return *this;}};
int main(){
    wouff::hud_snapshot_mailbox<observed> m;observed o{1},out;std::uint64_t rev=0;
    assert(!m.try_read_new(out,rev));m.publish(o);assert(m.try_read_new(out,rev)&&out.value==1);
    auto copies=observed::copies;for(int i=0;i<10000;++i)assert(!m.try_read_new(out,rev));assert(observed::copies==copies);
    o.value=8;m.publish(o);assert(m.try_read_new(out,rev)&&out.value==8);
    assert(m.read(out)&&out.value==8);
}
