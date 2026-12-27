#include "../src/features/input_overlay_sample.hpp"
#include <cassert>
#include <atomic>
#include <thread>
#include <iostream>

#include <string>
#include <vector>
#include <map>
// Mock the exact generated SDK surface used by the production reader;
// no game initialization, injected input or platform key guesses.
namespace SDK {
template<class T> struct TArray {
    std::vector<T> values;
    int Num()const{return static_cast<int>(values.size());}
    int Max()const{return static_cast<int>(values.capacity());}
    const T* GetDataPtr()const{return values.data();}
    bool IsValidIndex(int i)const{return i>=0&&i<Num();}
    const T& operator[](int i)const{return values[i];}
    T& operator[](int i){return values[i];}
};
struct FName {std::string text;bool IsNone()const{return text.empty();}std::string ToString()const{return text;}bool operator==(const FName&)const=default;};
struct FKey {FName KeyName;};
enum class EInputActionValueType{Boolean,Axis1D,Axis2D,Axis3D};
enum class EInputAxisSwizzle{YXZ,ZYX,XZY,YZX,ZXY};
struct Object {int kind=0;bool IsA(int klass)const{return kind==klass;}};
struct UInputModifier:Object{};
#define MODIFIER(name,id,fields) struct name:UInputModifier {name(){kind=id;}static int StaticClass(){return id;} fields };
MODIFIER(UInputModifierNegate,1,bool bX=true;bool bY=false;bool bZ=false;)
MODIFIER(UInputModifierScalar,2,struct {double X=1;double Y=1;double Z=1;} Scalar;)
MODIFIER(UInputModifierSwizzleAxis,3,EInputAxisSwizzle Order=EInputAxisSwizzle::YXZ;)
MODIFIER(UInputModifierDeadZone,4,)
MODIFIER(UInputModifierSmooth,5,)
MODIFIER(UInputModifierScaleByDeltaTime,6,)
MODIFIER(UInputModifierResponseCurveExponential,7,)
MODIFIER(UInputModifierFOVScaling,8,)
#undef MODIFIER
struct UInputAction:Object {
    std::string name;
    EInputActionValueType ValueType=EInputActionValueType::Boolean;
    TArray<UInputModifier*> Modifiers;
    UInputAction(std::string n,EInputActionValueType type=EInputActionValueType::Boolean):name(std::move(n)),ValueType(type){}
    std::string GetName()const{return name;}
};
struct FEnhancedActionKeyMapping {
    TArray<UInputModifier*> Modifiers;
    UInputAction* Action=nullptr;
    FKey Key;
};
struct UEnhancedPlayerInput:Object {
    UEnhancedPlayerInput(){kind=20;}
    static int StaticClass(){return 20;}
    TArray<FEnhancedActionKeyMapping> EnhancedActionMappings;
};
struct APlayerController:Object {
    Object* PlayerInput=nullptr;
    std::map<std::string,float> key_values;
    float GetInputAnalogKeyState(const FKey& k)const {
        auto it=key_values.find(k.KeyName.text);return it==key_values.end()?0.f:it->second;
    }
    bool IsInputKeyDown(const FKey& k)const{return GetInputAnalogKeyState(k)>.5f;}
};
struct APC_Game_C:APlayerController {
    APC_Game_C(){kind=21;}
    static int StaticClass(){return 21;}
    bool OnGamepad=false;
};
struct UKismetInputLibrary {
    static bool Key_IsValid(const FKey& k){return !k.KeyName.IsNone();}
    static bool Key_IsGamepadKey(const FKey& k){return k.KeyName.text.starts_with("Gamepad_");}
    static bool Key_IsAxis1D(const FKey& k){return k.KeyName.text=="Gamepad_LeftX"||k.KeyName.text=="Gamepad_LeftY";}
};
}
#include "../src/gui/native_input_bindings.hpp"

static void check_native_reader(){
    using namespace wouff;
    using A=input_action;
    using namespace SDK;
    UInputAction forward("MoveForward",EInputActionValueType::Axis1D),right("MoveRight",EInputActionValueType::Axis1D);
    UInputAction jump("Jump"),sprint("Sprint"),use("Use"),pull("Pull");
    UInputModifierNegate negative;
    UEnhancedPlayerInput input;APC_Game_C controller;controller.PlayerInput=&input;
    const auto add=[&](UInputAction& action,const char* key,UInputModifier* modifier=nullptr){
        FEnhancedActionKeyMapping m;m.Action=&action;m.Key.KeyName.text=key;
        if(modifier)m.Modifiers.values.push_back(modifier);
        input.EnhancedActionMappings.values.push_back(m);
    };
    add(forward,"W");add(right,"A",&negative);add(forward,"S",&negative);add(right,"D");
    add(jump,"SpaceBar");add(jump,"MouseScrollDown");add(jump,"MouseScrollDown");
    add(sprint,"LeftShift");add(use,"E");add(pull,"E");
    add(forward,"Gamepad_LeftY");add(right,"Gamepad_LeftX");add(jump,"Gamepad_FaceButton_Bottom");
    native_input_binding_reader reader;
    input_binding_set result;
    const auto row=[&](A a)->const input_action_bindings&{return result.actions[static_cast<unsigned>(a)];};
    const auto name=[&](A a,unsigned i=0){return input_key_name(row(a).keys[i]);};
    controller.key_values["W"]=1;controller.key_values["E"]=1;
    reader.read(&controller,&result,100,false,true);
    assert(result.resolved&&!result.controller&&name(A::forward)=="W"&&name(A::left)=="A"&&name(A::back)=="S"&&name(A::right)=="D");
    assert(row(A::jump).count==2&&name(A::jump)=="SpaceBar"&&name(A::jump,1)=="MouseScrollDown");
    assert(!row(A::jump).keys[0].down&&row(A::jump).keys[1].down);
    assert(name(A::use)=="E"&&name(A::pull)=="E"&&row(A::use).keys[0].down&&row(A::pull).keys[0].down);
    // In-place changes must relabel before querying old keys, even before
    // the background 250ms refresh. Use a nonstandard arbitrary bind too.
    input.EnhancedActionMappings[0].Key.KeyName.text="Z";
    input.EnhancedActionMappings[1].Key.KeyName.text="Q";
    input.EnhancedActionMappings[7].Key.KeyName.text="F12";
    reader.read(&controller,&result,110,false,false);
    assert(name(A::forward)=="Z"&&name(A::left)=="Q"&&name(A::back)=="S"&&name(A::right)=="D");
    assert(name(A::sprint)=="F12"&&!row(A::forward).keys[0].down&&!row(A::jump).keys[1].down);
    controller.key_values["Z"]=1;controller.key_values["SpaceBar"]=1;
    reader.read(&controller,&result,120,false,false);
    assert(row(A::forward).keys[0].down&&row(A::jump).keys[0].down);
    // A changed device selects that player's actual controller mapping;
    // a signed analog direction highlights only the appropriate movement.
    controller.OnGamepad=true;controller.key_values["Gamepad_LeftY"]=-.8f;
    controller.key_values["Gamepad_LeftX"]=.9f;
    reader.read(&controller,&result,130,false,false);
    assert(result.controller&&name(A::forward)=="Gamepad_LeftY"&&name(A::back)=="Gamepad_LeftY");
    assert(!row(A::forward).keys[0].down&&row(A::back).keys[0].down&&row(A::right).keys[0].down&&!row(A::left).keys[0].down);
    assert(input_key_label(name(A::jump))=="Pad South");
    controller.OnGamepad=false;
    // Modifier-only changes refresh without a different key or array.
    input.EnhancedActionMappings[0].Modifiers.values={&negative};
    reader.read(&controller,&result,400,false,false);
    assert(row(A::forward).count==0&&row(A::back).count==2);
    // An unrecognized modifier may reverse the axis: report uncertainty,
    // never assign it to the wrong direction.
    UInputModifier custom;custom.kind=99;
    input.EnhancedActionMappings[0].Modifiers.values={&custom};
    reader.read(&controller,&result,700,false,false);
    assert(row(A::forward).partial&&row(A::back).partial&&row(A::back).count==1);
    // Scalar sign and ordered swizzles must classify a digital mapping correctly.
    UInputModifierScalar scalar;scalar.Scalar.X=-1.;
    UInputModifierSwizzleAxis swizzle;
    input.EnhancedActionMappings[0].Modifiers.values={&swizzle,&swizzle,&scalar,&negative};
    reader.read(&controller,&result,1000,false,false);
    assert(name(A::forward)=="Z"&&name(A::back)=="S"&&!row(A::forward).partial);
    controller.PlayerInput=nullptr;reader.read(&controller,&result,1010,false,false);
    assert(!result.resolved);
    assert(input_key_label("F12")=="F12"&&input_key_label("MouseScrollDown")=="Wheel Down");
    assert(!input_binding_refresh_due(200,100,false)&&input_binding_refresh_due(350,100,false));
    assert(input_binding_refresh_due(101,100,true));
}

#include "../src/features/input_hud_layout.hpp"
#include <set>
static void check_compact_input_hud(){
    using namespace wouff;
    using A=input_action;using S=input_hud_slot;
    input_binding_set native;native.resolved=true;
    const auto set=[&](A a,std::initializer_list<std::string_view> names){
        auto& row=native.actions[static_cast<unsigned>(a)];row={};
        for(auto name:names)append_input_binding(row,name);
    };
    const auto pressed=[&](A a,unsigned i){native.actions[static_cast<unsigned>(a)].keys[i].down=true;};
    set(A::forward,{"W"});set(A::left,{"A"});set(A::back,{"S"});set(A::right,{"D"});
    set(A::sprint,{"LeftShift"});set(A::jump,{"SpaceBar","MouseScrollDown"});set(A::use,{"E"});set(A::pull,{"E"});
    pressed(A::pull,0);pressed(A::jump,1);
    auto layout=make_input_hud_layout(native,true,{false,false,false,false});
    assert(layout[S::forward].keys[0].name=="W"&&layout[S::left].keys[0].name=="A");
    assert(layout[S::use_pull].count==1&&layout[S::use_pull].keys[0].name=="E"&&layout[S::use_pull].keys[0].down);
    assert(layout[S::use_pull].keys[0].actions==(input_hud_action_bit(A::use)|input_hud_action_bit(A::pull)));
    assert(layout[S::jump].count==1&&layout[S::jump].keys[0].name=="SpaceBar");
    assert(layout[S::wheel_down].keys[0].name=="MouseScrollDown"&&layout[S::wheel_down].keys[0].down);
    assert(layout[S::wheel_down].keys[0].actions==input_hud_action_bit(A::jump));
    const auto unique=[&](const input_hud_layout& hud){
        std::set<std::string_view> keys;
        for(const auto& group:hud.groups)for(unsigned i=0;i<group.count;++i)
            if(!group.keys[i].directional)assert(keys.insert(group.keys[i].name).second);
    };
    unique(layout);
    // Rebind midway; the physical cross keeps its original positions.
    set(A::forward,{"Z"});set(A::left,{"Q"});set(A::use,{"F12"});set(A::pull,{"VeryLongCustomDeviceKey"});
    layout=make_input_hud_layout(native,true,{});
    assert(layout[S::forward].keys[0].name=="Z"&&layout[S::left].keys[0].name=="Q"&&layout[S::back].keys[0].name=="S"&&layout[S::right].keys[0].name=="D");
    assert(layout[S::use_pull].count==2&&layout[S::use_pull].keys[0].name=="F12"&&layout[S::use_pull].keys[1].name=="VeryLongCustomDeviceKey");unique(layout);
    // If even movement and a mouse action share a physical key, one
    // indicator retains every action and ORs the pressed state.
    set(A::forward,{"LeftMouseButton"});set(A::use,{"LeftMouseButton"});set(A::jump,{"LeftMouseButton","MouseScrollDown"});
    pressed(A::use,0);
    layout=make_input_hud_layout(native,true,{});
    assert(layout[S::forward].count==1&&layout[S::forward].keys[0].down);
    assert(layout[S::forward].keys[0].actions==(input_hud_action_bit(A::forward)|input_hud_action_bit(A::use)|input_hud_action_bit(A::jump)));
    assert(layout[S::mouse_left].count==0&&layout[S::mouse_left].claimed&&layout[S::jump].count==0);
    unique(layout);
    layout=make_input_hud_layout(native,false,{true,true,true,true});
    for(const auto& group:layout.groups)for(unsigned i=0;i<group.count;++i)assert(!group.keys[i].down);
    layout=make_input_hud_layout({},true,{});
    assert(layout[S::forward].unknown&&layout[S::jump].unknown&&layout[S::use_pull].unknown&&layout[S::forward].count==0);
    // A stick's opposite directions are separate movement states rather
    // than duplicate digital buttons.
    native.controller=true;set(A::left,{"Gamepad_LeftX"});set(A::right,{"Gamepad_LeftX"});pressed(A::right,0);
    layout=make_input_hud_layout(native,true,{});
    assert(layout[S::left].keys[0].directional&&!layout[S::left].keys[0].down&&layout[S::right].keys[0].down);
    assert(input_hud_key_label("MouseScrollDown",true)=="SCROLL DOWN");
    assert(input_hud_key_label("MouseScrollUp",true)=="SCROLL UP");
    assert(input_hud_key_label("MouseScrollDown",false)=="Scr Dn");
    static_assert(input_hud_width==292.f&&input_hud_height==250.f);
    for(const auto rect:input_hud_rects){
        assert(rect.x>=0&&rect.y>=0&&rect.x+rect.w<=input_hud_width&&rect.y+rect.h<=input_hud_height);
        for(unsigned n=1;n<=8;++n){
            const auto chips=make_input_hud_chips(rect,n);
            assert(chips.count<=4&&chips.count<=n&&chips.width>0&&chips.height>0);
            assert(chips.columns*chips.width+(chips.columns-1)*chips.gap<=rect.w+.01f);
            assert(chips.rows*chips.height+(chips.rows-1)*chips.gap<=rect.h+.01f);
        }
    }
}

int main(){
    check_compact_input_hud();
    check_native_reader();
    using namespace wouff;
    input_overlay_mailbox box;
    input_overlay_sample view{};
    assert(box.try_read(view)&&!input_sample_fresh(view,100));
    input_overlay_sample first{};
    first.input_overlay_valid=true;
    first.captured_ms=100;
    first.input_speed=1234.;
    first.input_yaw=42.;
    box.publish(first);
    assert(box.try_read(view)&&view.input_speed==1234.&&view.input_yaw==42.);
    assert(input_sample_fresh(view,100));
    assert(input_sample_fresh(view,350));
    assert(!input_sample_fresh(view,351));
    assert(!input_sample_fresh(view,99));
    // Simulate the game owning the heavy world snapshot for the remainder
    // of its tick after the independent sample has already been published.
    std::mutex world_snapshot;
    std::atomic<bool> published{false},render_read{false};
    std::thread game([&]{
        std::lock_guard<std::mutex> heavy(world_snapshot);
        auto next=first;next.input_speed=5678.;next.captured_ms=200;
        box.publish(next);
        published.store(true,std::memory_order_release);
        while(!render_read.load(std::memory_order_acquire))std::this_thread::yield();
    });
    while(!published.load(std::memory_order_acquire))std::this_thread::yield();
    assert(!world_snapshot.try_lock());
    assert(box.try_read(view)&&view.input_speed==5678.&&input_sample_fresh(view,201));
    render_read.store(true,std::memory_order_release);
    game.join();
    // Invalidation or age expiry must not surface an old value as live.
    box.publish({});
    assert(box.try_read(view)&&!input_sample_fresh(view,202));
    std::cout<<"Input overlay freshness and independent publication PASS\n";
}
