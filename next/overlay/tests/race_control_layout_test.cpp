#include "features/studio_interface.hpp"
#include <cassert>
#include <iostream>
using namespace wouff;
int main(){
    for(float width:{120.f,240.f,340.f,580.f,800.f,1600.f,2560.f}){
        for(float scale:{.75f,1.f,1.5f}){
            const auto group=make_studio_race_controls(width,436.f*scale,460.f*scale,590.f*scale);
            assert(group.width<=width&&group.width>0.f&&group.offset>=0.f);
            assert(group.offset*2.f+group.width==width);
            if(width>=590.f*scale)assert(group.width==590.f*scale);
            const auto presets=make_studio_preset_grid(group.width,12.f*scale,65.f*scale);
            assert(presets.columns*presets.card_width+(presets.columns-1)*12.f*scale<=group.width+.01f);
        }
    }
    studio_information_dismiss modal;
    assert(!modal.observe(true,true,true,false)); // opening click cannot dismiss
    assert(!modal.observe(false,false,false,false));
    assert(!modal.observe(false,true,true,true)); // inside click leaves open
    assert(!modal.observe(false,false,false,true));
    assert(!modal.observe(false,true,true,false)); // keep modal open for press
    assert(modal.pending);
    assert(!modal.observe(false,false,true,false)); // hold
    assert(modal.observe(false,false,false,false)); // consume release then close
    assert(!modal.pending);
    assert(!modal.observe(true,false,false,false)); // reopening fresh
    assert(!modal.observe(false,true,true,false)); // outside press then drag inside
    assert(modal.observe(false,false,false,true));
    std::cout<<"RACE_CENTER_MODAL_DISMISS_PASS\n";
}