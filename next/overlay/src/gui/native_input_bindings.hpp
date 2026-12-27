#pragma once
#include "features/input_overlay_sample.hpp"

// Include after the pinned SDK declarations; no game object crosses the
// render mailbox. The reader itself is owned by the game thread.
namespace wouff {
// The local EnhancedPlayerInput list is the engine's active, rebuilt
// mapping list (including remaps), not a guessed keyboard layout or
// the default context assets. Only the game thread touches these objects.
struct native_input_binding_ref {
    int index=-1;
    SDK::UInputAction* action=nullptr;
    SDK::FName key{};
    int analog_direction=0;
    bool analog=false;
};
struct native_input_binding_cache {
    SDK::UEnhancedPlayerInput* owner=nullptr;
    SDK::APlayerController* controller=nullptr;
    const SDK::FEnhancedActionKeyMapping* data=nullptr;
    int count=0;
    uint64_t updated=0;
    wouff::input_binding_set bindings{};
    std::array<std::array<native_input_binding_ref,wouff::input_binding_slots>,wouff::input_binding_actions> refs{};
};
class native_input_binding_reader {
    native_input_binding_cache cache_{};
    static bool apply_input_axis_modifiers(const SDK::TArray<SDK::UInputModifier*>& modifiers,wouff::input_axis_vector& v){
        const int n=modifiers.Num();
        if(n<0||n>32||modifiers.Max()<n||(n&&!modifiers.GetDataPtr()))return false;
        for(int i=0;i<n;++i){
            auto* m=modifiers[i];if(!m)return false;
            if(m->IsA(SDK::UInputModifierNegate::StaticClass())){
                const auto* a=static_cast<SDK::UInputModifierNegate*>(m);
                wouff::input_axis_negate(v,a->bX,a->bY,a->bZ);
            }else if(m->IsA(SDK::UInputModifierScalar::StaticClass())){
                const auto& a=static_cast<SDK::UInputModifierScalar*>(m)->Scalar;
                wouff::input_axis_scale(v,a.X,a.Y,a.Z);
            }else if(m->IsA(SDK::UInputModifierSwizzleAxis::StaticClass())){
                using O=SDK::EInputAxisSwizzle;
                switch(static_cast<SDK::UInputModifierSwizzleAxis*>(m)->Order){
                    case O::YXZ:wouff::input_axis_swizzle(v,1,0,2);break;
                    case O::ZYX:wouff::input_axis_swizzle(v,2,1,0);break;
                    case O::XZY:wouff::input_axis_swizzle(v,0,2,1);break;
                    case O::YZX:wouff::input_axis_swizzle(v,1,2,0);break;
                    case O::ZXY:wouff::input_axis_swizzle(v,2,0,1);break;
                    default:return false;
                }
            }else if(!m->IsA(SDK::UInputModifierDeadZone::StaticClass())&&
                     !m->IsA(SDK::UInputModifierSmooth::StaticClass())&&
                     !m->IsA(SDK::UInputModifierScaleByDeltaTime::StaticClass())&&
                     !m->IsA(SDK::UInputModifierResponseCurveExponential::StaticClass())&&
                     !m->IsA(SDK::UInputModifierFOVScaling::StaticClass())){
                // Custom transforms can alter direction. Don't guess.
                return false;
            }
        }
        return true;
    }
    void refresh_native_input_bindings(SDK::APlayerController* controller,SDK::UEnhancedPlayerInput* input,bool gamepad,uint64_t now){
        auto& cache=cache_;
        cache={};cache.owner=input;cache.controller=controller;cache.updated=now;
        cache.bindings.controller=gamepad;
        auto& mappings=input->EnhancedActionMappings;
        const int count=mappings.Num();
        if(count<=0||count>512||mappings.Max()<count||!mappings.GetDataPtr())return;
        cache.data=mappings.GetDataPtr();cache.count=count;
        bool recognized_action=false;
        for(int i=0;i<count;++i){
            const auto& mapping=mappings[i];
            if(!mapping.Action||mapping.Key.KeyName.IsNone())continue;
            const auto action=mapping.Action->GetName();
            const int row=wouff::input_action_index(action);
            if(row<0)continue;
            recognized_action=true;
            if(!SDK::UKismetInputLibrary::Key_IsValid(mapping.Key)||
                SDK::UKismetInputLibrary::Key_IsGamepadKey(mapping.Key)!=gamepad)continue;
            const auto name=mapping.Key.KeyName.ToString();
            const bool analog=SDK::UKismetInputLibrary::Key_IsAxis1D(mapping.Key);
            const auto add=[&](int target,int analog_direction){
                auto& bindings=cache.bindings.actions[static_cast<unsigned>(target)];
                const int slot=wouff::append_input_binding(bindings,name);
                if(slot<0)return;
                cache.refs[static_cast<unsigned>(target)][static_cast<unsigned>(slot)]={i,mapping.Action,mapping.Key.KeyName,analog_direction,analog};
            };
            const bool movement=action=="MoveForward"||action=="MoveRight";
            if(!movement){add(row,0);continue;}
            wouff::input_axis_vector axis{1.,0.,0.};
            const bool verified=mapping.Action->ValueType==SDK::EInputActionValueType::Axis1D&&
                apply_input_axis_modifiers(mapping.Modifiers,axis)&&apply_input_axis_modifiers(mapping.Action->Modifiers,axis);
            const int direction=verified?wouff::input_axis_sign(axis):0;
            if(!direction){
                cache.bindings.actions[static_cast<unsigned>(wouff::input_action_index(action,1))].partial=true;
                cache.bindings.actions[static_cast<unsigned>(wouff::input_action_index(action,-1))].partial=true;
                continue;
            }
            if(analog){
                // Axis input can move in both directions. The engine's actual
                // axis sign plus modifiers determines the pressed indicator.
                add(wouff::input_action_index(action,direction),1);
                add(wouff::input_action_index(action,-direction),-1);
            }else add(wouff::input_action_index(action,direction),0);
        }
        cache.bindings.resolved=recognized_action;
    }
public:
    void clear() noexcept {cache_={};}
    void read(SDK::APlayerController* controller,wouff::input_binding_set* out,uint64_t now,bool wheel_up,bool wheel_down){
        *out={};
        if(!controller||!controller->IsA(SDK::APC_Game_C::StaticClass())||!controller->PlayerInput||
            !controller->PlayerInput->IsA(SDK::UEnhancedPlayerInput::StaticClass()))return;
        auto* input=static_cast<SDK::UEnhancedPlayerInput*>(controller->PlayerInput);
        const bool gamepad=static_cast<SDK::APC_Game_C*>(controller)->OnGamepad;
        auto& cache=cache_;
        auto& mappings=input->EnhancedActionMappings;
        bool changed=cache.owner!=input||cache.controller!=controller||cache.bindings.controller!=gamepad||
            cache.data!=mappings.GetDataPtr()||cache.count!=mappings.Num();
        // Catch in-place rebinding before polling any old key. A periodic
        // refresh also discovers newly added keys and modifier changes.
        if(!changed&&cache.bindings.resolved){
            for(unsigned a=0;a<wouff::input_binding_actions&&!changed;++a){
                for(unsigned k=0;k<cache.bindings.actions[a].count;++k){
                    const auto& ref=cache.refs[a][k];
                    if(!mappings.IsValidIndex(ref.index)||mappings[ref.index].Action!=ref.action||
                        !(mappings[ref.index].Key.KeyName==ref.key)){changed=true;break;}
                }
            }
        }
        if(wouff::input_binding_refresh_due(now,cache.updated,changed))
            refresh_native_input_bindings(controller,input,gamepad,now);
        *out=cache.bindings;
        if(!out->resolved)return;
        for(unsigned a=0;a<wouff::input_binding_actions;++a){
            auto& row=out->actions[a];
            for(unsigned k=0;k<row.count;++k){
                const auto& ref=cache.refs[a][k];auto& key=row.keys[k];
                if(!mappings.IsValidIndex(ref.index))continue;
                const auto& mapping=mappings[ref.index];
                if(mapping.Action!=ref.action||!(mapping.Key.KeyName==ref.key))continue;
                if(ref.analog){
                    const float value=controller->GetInputAnalogKeyState(mapping.Key);
                    key.down=std::isfinite(value)&&(ref.analog_direction?value*ref.analog_direction>.15f:std::abs(value)>.15f);
                }else key.down=controller->IsInputKeyDown(mapping.Key)||
                    wouff::input_wheel_pressed(wouff::input_key_name(key),wheel_up,wheel_down);
            }
        }
    }
};
}
