#include "features/performance_audit.hpp"
#include <cassert>
int main(){
    using namespace wouff;
    performance_audit p;
    assert(!p.running()&&p.generation()==0);
    p.record(audit_stage::ghost_capture,0,500);
    assert(p.get(audit_stage::ghost_capture).calls==0);
    assert(p.begin(100));auto g=p.generation();assert(!p.begin(101));
    p.record(audit_stage::ghost_capture,g,7);
    p.record(audit_stage::ghost_capture,g,14);
    p.record(audit_stage::timer,g,1);
    auto s=p.get(audit_stage::ghost_capture);assert(s.calls==2&&s.total_us==21&&s.peak_us==14);
    p.poll(2099);assert(!p.collecting());p.poll(2100);assert(p.collecting());p.poll(12099);assert(p.running());p.poll(12100);assert(!p.running());
    assert(p.begin(12200));assert(p.generation()!=g);
    p.record(audit_stage::ghost_capture,g,1000);assert(p.get(audit_stage::ghost_capture).calls==0);
    p.record(audit_stage::ghost_capture,p.generation(),3);
    assert(p.get(audit_stage::ghost_capture).calls==1);
}
