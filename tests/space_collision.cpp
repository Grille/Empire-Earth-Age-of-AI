#include <cassert>
#include <cstdio>
#include <cstring>
#include <typeinfo>

struct EEComplexUnit {};
using ee_unit = EEComplexUnit;
struct EEPhysicsModel { virtual void AfterStep(EEComplexUnit*); };
struct EEPMSpaceship : EEPhysicsModel { void AfterStep(EEComplexUnit*) override; };
struct EEPMNaval : EEPhysicsModel {};
struct EEPMSubmergedNaval : EEPhysicsModel {};
struct EEPMLand : EEPhysicsModel {};
struct EEPMHovercraft : EEPhysicsModel {};
namespace layer {
const char* class_name(const std::type_info& type) { return type.name(); }
template<class T, class U> T as(U p) { return static_cast<T>(p); }
template<class T, class U> T give(U p) { return static_cast<T>(p); }
}

using collide_hook = void (*)(void*, ee_unit*);
static collide_hook sHook_collide[5];
static bool sHasCollideHook;
static int stock, ships, space;
static EEComplexUnit unit;
static void sNext_collide(EEPhysicsModel*, EEComplexUnit* u) { assert(u == &unit); ++stock; }

#include "movement.inc"

int main(int argc, char**)
{
    EEPMSpaceship model;
    EEPMNaval naval;
    EEPMLand land;
    model.AfterStep(&unit);
    assert(stock == 1);
    auto onSpace = +[](void* m, ee_unit* u) {
        assert(u == &unit && CollideModel(static_cast<EEPhysicsModel*>(m)) == 4);
        ++space;
    };
    auto decide = +[](void*, ee_unit*, float, float) { return 7; };
    auto step = +[](void*, ee_unit*, float, float) { return 1.0f; };
    auto turn = +[](void*, ee_unit*, float*, float*, float*, float*, float*, char) {};
    if (argc == 1) assert(patch_spaceship(decide, step, turn, nullptr) == 3);
    if (patch_spaceship(nullptr, nullptr, nullptr, onSpace) != 1) {
        std::fprintf(stderr, "Expected one spaceship collision registration (%s first)\n",
                     argc == 1 ? "speed" : "collision");
        return 1;
    }
    if (argc != 1) assert(patch_spaceship(decide, step, turn, nullptr) == 3);
    assert(patch_spaceship(nullptr, nullptr, nullptr, nullptr) == 0);
    assert(sHook_space_speed_decide == decide && sHook_space_speed_step == step && sHook_space_turn_towards == turn);
    model.AfterStep(&unit);
    naval.AfterStep(&unit);
    assert(stock == 2 && space == 1);
    assert(patch_collide(1, [](void*, ee_unit*) { ++ships; }) == 1);
    naval.AfterStep(&unit);
    model.AfterStep(&unit);
    land.AfterStep(&unit);
    assert(stock == 3 && ships == 1 && space == 2);
}
