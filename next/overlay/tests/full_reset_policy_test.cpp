#include "features/full_reset_policy.hpp"
#include <cassert>
using namespace wouff;
int main(){
    assert(full_reset_supported_map("L_Game02")&&full_reset_supported_map("L_ReturnToHell_P"));
    assert(!full_reset_supported_map("L_MainMenu")&&!full_reset_supported_map("Workshop"));
    assert(full_reset_race_button_allowed(5,true,true,false,true,true,"L_ReturnToHell_P"));
    assert(full_reset_race_button_allowed(5,true,true,false,true,true,"L_Game02"));
    assert(!full_reset_race_button_allowed(0,true,true,false,true,true,"L_Game02"));
    assert(!full_reset_race_button_allowed(5,false,true,false,true,true,"L_Game02"));
    assert(!full_reset_race_button_allowed(5,true,false,false,true,true,"L_Game02"));
    assert(!full_reset_race_button_allowed(5,true,true,true,true,true,"L_Game02"));
    assert(!full_reset_race_button_allowed(5,true,true,false,false,true,"L_Game02"));
    assert(!full_reset_race_button_allowed(5,true,true,false,true,false,"L_Game02"));
    assert(!full_reset_race_button_allowed(5,true,true,false,true,true,"Workshop"));
    assert(valid_full_reset_behavior(0)&&valid_full_reset_behavior(1)&&valid_full_reset_behavior(2)&&!valid_full_reset_behavior(3));
    assert(normalize_full_reset_behavior(0)==full_reset_behavior::native);
    assert(normalize_full_reset_behavior(1)==full_reset_behavior::character_selection);
    assert(normalize_full_reset_behavior(2)==full_reset_behavior::character_selection);
    for(int pref=0;pref<=2;++pref){
        assert(effective_full_reset_behavior(pref,true)==full_reset_behavior::native);
        assert(effective_full_reset_behavior(pref,false)==normalize_full_reset_behavior(pref));
        assert(!full_reset_race_button_allowed(5,true,true,false,
            effective_full_reset_behavior(pref,true)!=full_reset_behavior::native,true,"L_Game02"));
    }
    assert(effective_full_reset_behavior(2,false)==full_reset_behavior::character_selection);
    assert(full_reset_lava_retry_allowed(2,true,true,false,2,true,"L_Game02"));
    assert(full_reset_lava_retry_allowed(2,true,true,false,1,true,"L_ReturnToHell_P"));
    assert(!full_reset_lava_retry_allowed(2,true,true,true,2,true,"L_Game02"));
    assert(!full_reset_lava_retry_allowed(2,true,true,false,0,true,"L_Game02"));
    assert(!full_reset_lava_retry_allowed(2,true,true,false,2,false,"L_Game02")); // Back to menu / unverified
    assert(!full_reset_lava_retry_allowed(2,false,true,false,2,true,"L_Game02"));
    assert(!full_reset_lava_retry_allowed(2,true,false,false,2,true,"L_Game02"));
    assert(!full_reset_lava_retry_allowed(0,true,true,false,2,true,"L_Game02"));
    assert(!full_reset_lava_retry_allowed(5,true,true,false,2,true,"L_Game02"));
    assert(!full_reset_lava_retry_allowed(2,true,true,false,2,true,"Workshop"));
    const full_reset_selection placeholder{},saved{2,1,1,3,4,5,6},other{3,1,1,3,4,5,6},outfit{2,1,1,9,4,5,6};
    assert(choose_reset_selection(false,placeholder,placeholder)==full_reset_choice_action::wait);
    assert(choose_reset_selection(false,placeholder,other)==full_reset_choice_action::wait);
    assert(choose_reset_selection(true,placeholder,placeholder)==full_reset_choice_action::restore);
    assert(choose_reset_selection(true,saved,saved)==full_reset_choice_action::restore);
    assert(choose_reset_selection(true,placeholder,other)==full_reset_choice_action::preserve);
    assert(choose_reset_selection(true,saved,outfit)==full_reset_choice_action::preserve);
    full_reset_player_keys old{},now{};full_reset_matches match{};
    old[0]={100,1};old[1]={200,2};now[0]={200,12};now[1]={100,11};
    assert(match_full_reset_players(old,2,now,2,match)&&match[0]==1&&match[1]==0);
    now[0]={300,2};assert(!match_full_reset_players(old,2,now,2,match));
    assert(!match_full_reset_players(old,2,now,1,match));
    old[0]={100,1};old[1]={100,2};now[0]={100,2};now[1]={100,1};
    assert(match_full_reset_players(old,2,now,2,match)&&match[0]==1&&match[1]==0);
    now[0]={100,3};assert(!match_full_reset_players(old,2,now,2,match));
    old[0]={0,0};now[0]={0,0};assert(match_full_reset_players(old,1,now,1,match));
    now[0]={0,-1};assert(!match_full_reset_players(old,1,now,1,match));
    old[0]={0,10,true};now[0]={0,11,true};assert(match_full_reset_players(old,1,now,1,match));
    old[0]={100,10,true};now[0]={200,11,true};assert(!match_full_reset_players(old,1,now,1,match));
    old[0]={100,10,true};now[0]={0,11,true};assert(match_full_reset_players(old,1,now,1,match));
    old[0]={0,10,false};now[0]={0,11,true};assert(!match_full_reset_players(old,1,now,1,match));
}
