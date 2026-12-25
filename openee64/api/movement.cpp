// Age of AI on OpenEE64: the names of his game/api/movement.c (and gen/movement.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <vector>
#include <math.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/U2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/FSFileSpec.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEPhysics.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEModOverride.h"
#include <typeinfo>
#include <string.h>
#include "lle/UMFastMath.h"
#include "ee/EEUGHealUnit.h"
#include "ee/EEUGLocation.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEEffectManager.h"
#include "ee/EEMathInline.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" int has_spaceships(void)
{
    // slot 11: the spaceship model a mod's module makes
    return (gPhysicsModels[11] != NULL || gPhysicsModelClasses.Find(11) != NULL) ? 1 : 0;
}

// over: EEPhysicsModel::AfterStep
extern "C" { typedef void (*collide_hook)(void *, ee_unit *); }
static collide_hook sHook_collide[5];   // by CollideModel
static bool sHasCollideHook;
extern "C" void (*sNext_collide)(EEPhysicsModel*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?AfterStep@EEPhysicsModel@@UEAAXPEAVEEComplexUnit@@@Z$next", "_ZN14EEPhysicsModel9AfterStepEP13EEComplexUnit$next"));

// Which of the models he hooks inModel is, by its exact class (he compares vtable addresses): 1 the ships', 2 the
// submarines', 3 the land units' and the hovercraft's, 4 Art of Conquest's spaceships' (a class of AoC's module,
// known here by its name only), else 0
static int CollideModel(const EEPhysicsModel* inModel)
{
    if (inModel == NULL)
        return 0;
    const std::type_info& theType = typeid(*inModel);
    if (theType == typeid(EEPMNaval))
        return 1;
    if (theType == typeid(EEPMSubmergedNaval))
        return 2;
    if (theType == typeid(EEPMLand) || theType == typeid(EEPMHovercraft))
        return 3;
    return strstr(layer::class_name(theType), "EEPMSpaceship") != NULL ? 4 : 0;
}

// his installer: MODEL_SHIPS 1 and MODEL_SUBS 2 one vtable each, any other kind the land units' and the hovercraft's two
extern "C" int patch_collide(int kind, collide_hook h)
{
    int theModel = kind == 1 || kind == 2 ? kind : 3;
    sHook_collide[theModel] = h;
    sHasCollideHook = true;
    return theModel == 3 ? 2 : 1;
}

// the collide argument of his patch_spaceship (its fourth): for the one definition of patch_spaceship to call
extern "C" int layer_spaceship_collide(collide_hook h) { sHook_collide[4] = h; sHasCollideHook = true; return 1; }

// EEPhysicsModel::AfterStep: his patch_collide and patch_spaceship's collide (hook_collide, collide.c), for the models
// whose vtables he patches; every other model's step is the game's
void EEPhysicsModel::AfterStep(EEComplexUnit* inUnit)
{
    collide_hook theHook = sHasCollideHook ? sHook_collide[CollideModel(this)] : NULL;
    if (theHook == NULL) {
        sNext_collide(this, inUnit);
        return;
    }
    theHook(layer::as<void *>(this), layer::give<ee_unit *>(inUnit));
}

extern "C" void eepm_land_collide(ee_physics_model *physics_model, ee_unit *u) { sNext_collide(layer::obj<EEPhysicsModel>(physics_model), layer::arg(u)); }
extern "C" int model_kind(const void *model) { int theModel = CollideModel(layer::obj<EEPhysicsModel>(model)); return theModel == 4 ? 1 : theModel; }
extern "C" void model_push(void *model, ee_unit *u) { layer::obj<EEPhysicsModel>(model)->Move(layer::arg(u)); }

// over: EEPhysicsModel::Accelerate
// over: EEPhysicsModel::TurnToward
// over: EEPhysicsModel::SpeedMode
// The movement models' shared functions (EEPhysicsModel::Accelerate, TurnToward, SpeedMode): his patch_land_speed_step,
// patch_ship_speed_step, patch_land_turn_towards, patch_ship_turn_towards, patch_ship_speed_decide and patch_spaceship.
// He patches the slot in one model's vtable; here the model is told by 'this' (the singletons of gPhysicsModels).
extern "C" {
typedef int (*speed_decide_hook)(void *model, ee_unit *u, float dist, float angle);
typedef void (*turn_towards_hook)(void *model, ee_unit *u, float *pos, float *target, float *left, float *rate, float *heading, char facing);
typedef float (*speed_step_hook)(void *model, ee_unit *u, float dist, float angle);
typedef void (*collide_hook)(void *model, ee_unit *u);
}
static speed_step_hook sHook_land_speed_step;
static speed_step_hook sHook_ship_speed_step;
static speed_step_hook sHook_space_speed_step;
static turn_towards_hook sHook_land_turn_towards;
static turn_towards_hook sHook_ship_turn_towards;
static turn_towards_hook sHook_space_turn_towards;
static speed_decide_hook sHook_ship_speed_decide;
static speed_decide_hook sHook_space_speed_decide;

// whose vtable of his a model stands for: the land units' and the hovercraft's, the ships' and the submarines',
// the spaceships' (the twelfth model, a mod's), or none of them (aircraft, sea animals, buildings ...)
enum { kLayerModelOther = 0, kLayerModelLand, kLayerModelShip, kLayerModelSpace };
static int LayerModelOf(const EEPhysicsModel* inModel)
{
    if (inModel == gPhysicsModels[0] || inModel == gPhysicsModels[3]) return kLayerModelLand;
    if (inModel == gPhysicsModels[4] || inModel == gPhysicsModels[5]) return kLayerModelShip;
    if (inModel == gPhysicsModels[11]) return kLayerModelSpace;
    return kLayerModelOther;
}

// his installers: two vtables each (2 is what his code compares the result with)
extern "C" int patch_land_speed_step(speed_step_hook h) { sHook_land_speed_step = h; return 2; }
extern "C" int patch_ship_speed_step(speed_step_hook h) { sHook_ship_speed_step = h; return 2; }
extern "C" int patch_land_turn_towards(turn_towards_hook h) { sHook_land_turn_towards = h; return 2; }
extern "C" int patch_ship_turn_towards(turn_towards_hook h) { sHook_ship_turn_towards = h; return 2; }
extern "C" int patch_ship_speed_decide(speed_decide_hook h) { sHook_ship_speed_decide = h; return 2; }
// the spaceships' model: the hooks given are kept (a NULL leaves what was set) and counted; they run only once a mod
// has made the twelfth model. Collision and speed are installed in separate calls.
extern "C" int patch_spaceship(speed_decide_hook decide, speed_step_hook step, turn_towards_hook turn, collide_hook collide)
{
    int n = 0;
    if (collide != NULL) n += layer_spaceship_collide(collide);
    if (decide != NULL) { sHook_space_speed_decide = decide; n++; }
    if (step != NULL) { sHook_space_speed_step = step; n++; }
    if (turn != NULL) { sHook_space_turn_towards = turn; n++; }
    return n;
}

extern "C" double (*sNext_speed_step)(EEPhysicsModel*, EEComplexUnit*, float, float) __asm__(EE_MOD_DECORATED("?Accelerate@EEPhysicsModel@@UEAANPEAVEEComplexUnit@@MM@Z$next", "_ZN14EEPhysicsModel10AccelerateEP13EEComplexUnitff$next"));
extern "C" void (*sNext_turn_towards)(EEPhysicsModel*, EEComplexUnit*, const GE3DPoint&, const GE3DPoint&, float*, float*, float*, bool) __asm__(EE_MOD_DECORATED("?TurnToward@EEPhysicsModel@@UEAAXPEAVEEComplexUnit@@AEBVGE3DPoint@@1PEAM22_N@Z$next", "_ZN14EEPhysicsModel10TurnTowardEP13EEComplexUnitRK9GE3DPointS4_PfS5_S5_b$next"));
extern "C" long (*sNext_speed_decide)(EEPhysicsModel*, EEComplexUnit*, float, float) __asm__(EE_MOD_DECORATED("?SpeedMode@EEPhysicsModel@@UEAAJPEAVEEComplexUnit@@MM@Z$next", "_ZN14EEPhysicsModel9SpeedModeEP13EEComplexUnitff$next"));

// EEPhysicsModel::Accelerate: his patch_land_speed_step, patch_ship_speed_step and patch_spaceship's step
double EEPhysicsModel::Accelerate(EEComplexUnit* inUnit, float inDistance, float inTurn)
{
    speed_step_hook theHook = NULL;
    switch (LayerModelOf(this)) {
    case kLayerModelLand: theHook = sHook_land_speed_step; break;
    case kLayerModelShip: theHook = sHook_ship_speed_step; break;
    case kLayerModelSpace: theHook = sHook_space_speed_step; break;
    }
    if (theHook == NULL) return sNext_speed_step(this, inUnit, inDistance, inTurn);
    return (double)theHook(this, layer::as<ee_unit *>(inUnit), inDistance, inTurn);
}

// EEPhysicsModel::TurnToward: his patch_land_turn_towards, patch_ship_turn_towards and patch_spaceship's turn
void EEPhysicsModel::TurnToward(EEComplexUnit* inUnit, const GE3DPoint& inFrom, const GE3DPoint& inTo, float* outA, float* outB, float* outC, bool inUseFacingOffset)
{
    turn_towards_hook theHook = NULL;
    switch (LayerModelOf(this)) {
    case kLayerModelLand: theHook = sHook_land_turn_towards; break;
    case kLayerModelShip: theHook = sHook_ship_turn_towards; break;
    case kLayerModelSpace: theHook = sHook_space_turn_towards; break;
    }
    if (theHook == NULL) { sNext_turn_towards(this, inUnit, inFrom, inTo, outA, outB, outC, inUseFacingOffset); return; }
    theHook(this, layer::as<ee_unit *>(inUnit), layer::give<float *>(inFrom), layer::give<float *>(inTo), outA, outB, outC, (char)(inUseFacingOffset ? 1 : 0));
}

// EEPhysicsModel::SpeedMode: his patch_ship_speed_decide and patch_spaceship's decision
long EEPhysicsModel::SpeedMode(EEComplexUnit* inUnit, float inDistance, float inTurn)
{
    speed_decide_hook theHook = NULL;
    switch (LayerModelOf(this)) {
    case kLayerModelShip: theHook = sHook_ship_speed_decide; break;
    case kLayerModelSpace: theHook = sHook_space_speed_decide; break;
    }
    if (theHook == NULL) return sNext_speed_decide(this, inUnit, inDistance, inTurn);
    return (long)theHook(this, layer::as<ee_unit *>(inUnit), inDistance, inTurn);
}

// the originals his hooks call
extern "C" float physics_model_speed_step(ee_physics_model *o, ee_unit *u, float dist, float angle)
{
    return (float)sNext_speed_step(layer::obj<EEPhysicsModel>(o), layer::obj<EEComplexUnit>(u), dist, angle);
}
extern "C" void physics_model_turn_towards(ee_physics_model *o, ee_unit *u, float *pos, float *target, float *left, float *rate, float *heading, char facing)
{
    sNext_turn_towards(layer::obj<EEPhysicsModel>(o), layer::obj<EEComplexUnit>(u), *layer::obj<GE3DPoint>(pos), *layer::obj<GE3DPoint>(target), left, rate, heading, facing != 0);
}
extern "C" int physics_model_speed_decide(ee_physics_model *o, ee_unit *u, float dist, float angle)
{
    return (int)sNext_speed_decide(layer::obj<EEPhysicsModel>(o), layer::obj<EEComplexUnit>(u), dist, angle);
}

// the spaceship's own turn underneath his hook_space_turn_towards (his g_space_turn): what EEPMSpaceship::TurnToward
// does, without passing through the override again
static void LayerSpaceTurn(void *model, ee_unit *u, float *pos, float *target, float *left, float *rate, float *heading, char facing)
{
    EEPhysicsModel* theModel = layer::obj<EEPhysicsModel>(model);
    EEComplexUnit* theUnit = layer::obj<EEComplexUnit>(u);
    if (theUnit->mCurrentPhysicsOrder == 5)
        sNext_turn_towards(theModel, theUnit, *layer::obj<GE3DPoint>(pos), *layer::obj<GE3DPoint>(target), left, rate, heading, facing != 0);
    else
        theModel->SteadyTurn(theUnit, left, rate, heading);
}
extern "C" { turn_towards_hook g_space_turn = LayerSpaceTurn; }

// over: EEPMNaval::Step1
// EEPMNaval::Step1: his patch_naval_step (hook_naval_step, dll/engine/shiproute.c: a ship whose goal is gone stands)
extern "C" { typedef void (*physics_model_naval_step_fn)(ee_physics_model *, ee_unit *); }
static physics_model_naval_step_fn sHook_naval_step;
extern "C" int patch_naval_step(physics_model_naval_step_fn h) { sHook_naval_step = h; return 1; }
extern "C" void (*sNext_naval_step)(EEPMNaval*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?Step1@EEPMNaval@@UEAAXPEAVEEComplexUnit@@@Z$next", "_ZN9EEPMNaval5Step1EP13EEComplexUnit$next"));
void EEPMNaval::Step1(EEComplexUnit* inUnit)
{
    if (sHook_naval_step == NULL) { sNext_naval_step(this, inUnit); return; }
    sHook_naval_step(layer::as<ee_physics_model *>(this), layer::as<ee_unit *>(inUnit));
}
// the game's step
extern "C" void physics_model_naval_step(ee_physics_model *o, ee_unit *u)
{
    sNext_naval_step(layer::obj<EEPMNaval>(o), layer::obj<EEComplexUnit>(u));
}

// over: EEPhysicsModel::YawMode
extern "C" { typedef int (*turn_decide_hook)(void *, ee_unit *, float, float); }
static turn_decide_hook sHook_turn_decide;
extern "C" int build_is(const char *name);   // his: whether Art of Conquest runs
// his installer: nothing on Art of Conquest, whose own text has the fix; else the 9 models' vtables
extern "C" int patch_turn_decide(turn_decide_hook h)
{
    if (build_is("aoc"))
        return 0;
    sHook_turn_decide = h;
    return 9;
}
extern "C" long (*sNext_turn_decide)(EEPhysicsModel*, EEComplexUnit*, float, float) __asm__(EE_MOD_DECORATED("?YawMode@EEPhysicsModel@@UEAAJPEAVEEComplexUnit@@MM@Z$next", "_ZN14EEPhysicsModel7YawModeEP13EEComplexUnitff$next"));

// EEPhysicsModel::YawMode: his patch_turn_decide (hook_turn_decide, turns.c), for the models whose turn is the shared
// EEPhysicsModel::TurnToward; the three with a turn of their own he leaves alone are passed through
long EEPhysicsModel::YawMode(EEComplexUnit* inUnit, float inRate, float inAngle)
{
    if (sHook_turn_decide == NULL)
        return sNext_turn_decide(this, inUnit, inRate, inAngle);
    const std::type_info& theType = typeid(*this);
    if (theType == typeid(EEPMAirplane) || theType == typeid(EEPMAirAnimal) || theType == typeid(EEPMSeaAnimal))
        return sNext_turn_decide(this, inUnit, inRate, inAngle);
    return layer::as<long>(sHook_turn_decide(layer::as<void *>(this), layer::give<ee_unit *>(inUnit), layer::give<float>(inRate), layer::give<float>(inAngle)));
}

extern "C" int physics_model_turn_decide(ee_physics_model *physics_model, ee_unit *u, float rate, float left) { return layer::as<int>(sNext_turn_decide(layer::obj<EEPhysicsModel>(physics_model), layer::arg(u), layer::arg(rate), layer::arg(left))); }
