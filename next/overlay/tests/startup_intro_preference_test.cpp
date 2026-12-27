#include "features/startup_intro_preference.hpp"
#include <cassert>
#include <initializer_list>
#include <string_view>
using namespace wouff;
int main(){
    static_assert(default_skip_game_intro);
    static_assert(decode_startup_intro("1")==true);
    static_assert(decode_startup_intro("0")==false);
    static_assert(!decode_startup_intro("01"));
    static_assert(!decode_startup_intro("1\n"));
    static_assert(encode_startup_intro(false)=='0'&&encode_startup_intro(true)=='1');
    assert(decode_startup_intro("1")==true);
    assert(decode_startup_intro("0")==false);
    assert(!decode_startup_intro(""));
    assert(!decode_startup_intro("01"));
    assert(!decode_startup_intro("1\n"));
    assert(!decode_startup_intro("true"));
    for(bool enabled:{false,true}){
        const char persisted=encode_startup_intro(enabled);
        assert(decode_startup_intro(std::string_view(&persisted,1))==enabled);
    }
}
