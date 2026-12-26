/// the game's one manager of the area effects - what a building or a unit gives those round it: healing, morale,
/// immunity to calamities (a Temple's, kind 3) and to conversion, cloaking. Every 2 game seconds (0x663DBD, AoC
/// 0x67B634) each unit's are applied anew and the list of all of them is made again
[c_type("ee_area_effects")]
unsafe struct EEAEManager
{
    /// every live area effect (a vector of references, EEAreaEffect*)
    [offset(0x1C), found(c)]
    void** effects_begin;

    [offset(0x20), found(c)]
    void** effects_end;

    /// the list emptied - its references given back - and filled again from every player's units
    [address((ee)0x00663CFF, (aoc)0x0067B576)]
    [call_site("area_effects_rebuild", (ee)0x00663DE4, (aoc)0x0067B65B)]
    extern void rebuild();

    /// whether an effect of kind covers (x, y) for the player: any_side 1 asks the effect itself first (its vf8) and
    /// takes the other test of whose it is, the list without's effects are passed over (0 none). The 2017 update says
    /// so in al, AoC gives the effect (NULL none). Its two callers are every reader of the list: a tile's test (the
    /// calamities' placement preview 0x5F436F, their targets, the AI's) and the marching icons' (AoC: that and a
    /// tile's test behind one, 0x67B527 the other)
    [address((ee)0x00663BC8, (aoc)0x0067B3D2)]
    [call_site("area_effects_find", (ee)0x004DCF88, (aoc)0x0067B4BF)]
    [call_site("area_effects_find", (ee)0x00663C97, (aoc)0x0067B543)]
    extern uint32 find(int32 kind, float32 x, float32 y, int32 player, uint32 any_side, void* without);
}

/// a unit's graphics (EEGraphicObject, its stats' gfx and its vf21's; RTTI in a running game, every unit's)
[c_type("ee_dmg_model")]
unsafe struct EEGraphicObject
{
    /// its damage points by state (a map; the end node +0x150)
    /// damage_points 0x4D291F / AoC 0x4D84EC: the map's end node +0x150 compared in both
    [offset(0x14C), found(c)]
    block map;

    /// per animation (GEModel* each): its model - the animation setter (0x5EFD6D, AoC 0x5FE02A) gives it to the unit
    /// (EEUnit.model); a wall's: 9 the straight piece, 10 the diagonal, 11 the post (a building site draws another
    /// meanwhile)
    [offset((ee)0x234, (aoc)0x244), found(c)]
    block anim_model;

    /// per animation (UString* each, 0 none): its texture's file name - acquire (0x4D29BC, AoC 0x4D85ED) loads each
    /// into anim_keys (0x4D2ED8, AoC 0x4D8B09), the graphics' default texture where it has none; a tank's death
    /// animation (5) names the game's generic death texture, gen_deathT (logged 2026-11-12: a Panzer's and a Sherman's
    /// the same texture there, every other animation its own)
    [offset((ee)0x1C4, (aoc)0x1D4), found(c)]
    block anim_texture_names;

    /// per animation (uint32 each): the key its record goes into the sort map by (the units' fill: FillUnit's insert)
    /// - objects of one key are drawn together
    [offset((ee)0x1FC, (aoc)0x20C), found(c)]
    block anim_keys;

    /// the key of its second insert, into the sort map engine_display.sort_maps + 0x18 (an object with a complex unit
    /// not under construction)
    [offset((ee)0x278, (aoc)0x288), found(c)]
    uint32 shadow_key;

    /// per animation (int32 each): its first frame - the animation setter (0x5EFD6D, AoC 0x5FE02A) starts there
    [offset((ee)0x350, (aoc)0x360), found(c)]
    block anim_first;

    /// per animation (int32 each): its last frame - after it the animation's next frame is its first (0x5F1463)
    [offset((ee)0x388, (aoc)0x398), found(c)]
    block anim_last;

    /// per animation (int32 each): the time a frame of it is shown (ms) - read in a running game (EE) beside the
    /// frames' times measured: an Ares' death animation (frames 0 .. 15) 97 against 95 ms seen, an Apollo's (14 .. 29)
    /// 60 against 59, an Apache's (none: 0 .. 0) 0
    [offset((ee)0x3C0, (aoc)0x3D0), found(b)]
    block anim_frame_ms;

    /// per animation (int32 each): the frame its blow lands (a citizen's attack: 8 of 0..15) - the attack's tick
    /// (EEUGAttackUnit.tick) strikes when the frame is it, else waits its reload with the animation restarted
    [offset((ee)0x3F8, (aoc)0x408), found(c)]
    block anim_strike;

    /// one user more (+0x4A8 counts them): the first loads its models into anim_model, under the engine's lock; 0
    /// done. Its users take one as they need its pictures - a doppelganger (EEComplexDoppelganger::vf2 0x406909, the
    /// fog of war's last-seen copy: so on each PC by what its player saw), the effects (EEE2DImpact::vf12 ...); a
    /// wall's are none until a finished piece or a ghost of one needs them. AoC made it virtual (vf1, its callers through
    /// the vtable; the 2017 update's class has vf0 alone): the same code, its fields 0x10 on (+0x4C0 -> +0x4D0)
    [address((ee)0x004D29BC, (aoc)0x004D85ED)]
    extern int32 acquire();

    /// one user less (acquire's other half; under the engine's lock, waiting while its models load): the last frees
    /// its models and empties anim_model - a drawn record's are given back so at the units' update, the mod's kept
    /// corpses' (collect.c) when they go. AoC: vf2 (EEGraphicObject::vf2, the same code, its fields 0x10 on)
    [address((ee)0x004D343B, (aoc)0x004D907E)]
    extern void release();

    /// its users (acquire counts them, under engine_display.graphics_lock; the first loads its models)
    [offset((ee)0x4A8, (aoc)0x4B8), found(c)]
    int32 users;

    /// its first user is loading its models (acquire: the others wait for it, Sleep(1))
    [offset((ee)0x4DE, (aoc)0x4EE), found(c)]
    uint8 loading;

    /// the damage points of a state - the impact effects place theirs by it (EEE2DImpact::vf21 0x4DA7B2,
    /// EEE2DLightGlow::vf12 0x4DB2DF; game.call_damage_points hooked by the mod's guard)
    [address((ee)0x004D291F, (aoc)0x004D84EC)]
    extern int32 damage_points(int32 index, uint32 state);

    // WHAT THE UNITS' RECORD DRAW READS (engine_display EEROUnits.draw_record, EE 0x50B4AC, AoC 0x515CC7; render_units.c
    // its port)

    /// nonzero: its models can be drawn - the record draw draws nothing, its gfx_built's nothing, while it is 0
    [offset((ee)0x4BF, (aoc)0x4CF), found(c)]
    uint8 drawable;

    /// the detail bias the record draw gives DrawModelHierarchy (engine_display.detail_mode 0; mode 1 half of it,
    /// another mode 1) - and always the one of what a record's gfx_built draws
    [offset((ee)0x2FC, (aoc)0x30C), found(c)]
    float32 detail_bias;

    /// the alpha test's reference value the record draw sets while the record's opacity is at least it, else
    /// engine_display.alpha_ref_low
    [offset((ee)0x300, (aoc)0x310), found(c)]
    float32 alpha_ref;

    /// a model a record of another graphics draws on itself when this is its gfx_built (its first material's texture
    /// built_texture; at the record's place, its scale)
    [offset((ee)0x26C, (aoc)0x27C), found(c)]
    GEModel* built_model;

    [offset((ee)0x270, (aoc)0x280), found(c)]
    GETexture* built_texture;

    /// its model's materials of the player's colour, for an animation (a list per animation from +0x38, 0x10 each, of
    /// a model and its materials' numbers) set to colour - the record draw's first step, with the record's colour
    [address((ee)0x004D33C5, (aoc)0x004D9008)]
    extern void set_player_colour(vec3* colour, int32 anim);
}

/// the game data, [game.game_data]: dbworld.dat's records, 0x1C bytes each (+0x10 the value, +0x14 a second one) -
/// record 26's 50 and 1200 are unit_limit and unit_limit_max
unsafe struct ee_game_data
{
    /// the code reading [game.game_data]
    [offset(0x2CC), found(c)]
    int32 line_ms;

    /// the code reading [game.game_data] (the setup copy 0x524B8F)
    [offset(0x2E8), found(c)]
    int32 unit_limit;

    /// the code reading [game.game_data] (the setup copy 0x524B8F)
    [offset(0x2EC), found(c)]
    int32 unit_limit_max;

    /// record 34: the Wonders' countdown in seconds (1800 in both builds' data): the victory tracker's time left
    /// (0x52C3F9, AoC 0x5372F9) counts it from the finishing of the team's winning Wonder
    [offset(0x3C8), found(c)]
    int32 wonder_s;

    /// the lowest and highest game speed, and the step of the + and - keys (EEUIEMGChangeGameSpeed::execute, their only
    /// reader; 0.5, 2.5 and 0.5 from the game's data)
    [offset(0x4B4), found(c)]
    float32 speed_min;

    [offset(0x4B8), found(c)]
    float32 speed_max;

    [offset(0x4D0), found(c)]
    float32 speed_step;

    /// record 47: the improvement points a player may spend on one unit type (EEUnitClassUpgrade.points; 10 in both
    /// builds' data, read in a running game)
    [offset(0x534), found(c)]
    int32 improvement_points;
}

/// the simulation, [api.world_clock] (EEPhysics)
[vtable((ee)0x0082CB5C, (aoc)0x00842304)]
unsafe struct EEPhysics
{
    /// the game generator
    [offset(0x18), found(c)]
    uint32 seed;

    /// the simulation runs: its thread's loop (0x5532FB) steps only while it is set, else idles (Sleep(1)); its
    /// messages (RTSPhysics vf6 0x5534F8, AoC 0x561609) - 0x404 sets it, 0x402 and 0x403 clear it. A game starts it at
    /// the server's go-ahead (engine message 0x2D: 0x4C3F1A posts 0x404 at 0x4C42AF and waits for it); a loaded game
    /// too, its clock already at the save's time
    [offset(0x2C), found(c)]
    uint8 running;

    /// 0x553663 sets it with +0x54 (it in ms) and +0x58 (1 / it) and sets the timer; the step 0x546C63 passes it to
    /// 0x51EE75 every step; the game speed message 0x4B9378 resets it (the AoC decompilation: RTSPhysics::SetSpeed
    /// "sets the seconds per tick")
    [offset(0x50), found(c)]
    float32 tick_s;

    /// tick_s in ms (0x553663), the timer's interval: each step adds it to autosave_ms (the AoC decompilation:
    /// mTimerInterval)
    [offset(0x54), found(c)]
    uint32 tick_ms;

    /// steps done
    [offset(0x80), found(c)]
    uint32 steps;

    /// a step's length (s)
    [offset(0x8C), found(c)]
    float32 step_s;

    /// the day/night cycle's carry: day_cycle_step adds step_s / 600 to it (hooks.float_1_600) and, at 0 or more (always),
    /// moves the time of day on by it and zeroes it - what is left between steps is 0
    [offset(0x90), found(c)]
    float32 day_carry;

    /// game time in ms as a float: + step_ms each step
    [offset(0x94), found(c)]
    float32 time_ms;

    /// a step's length in ms (step_s x 1000)
    [offset(0x98), found(c)]
    float32 step_ms;

    /// TMGetTime at this step's start
    [offset(0xA8), found(c)]
    uint32 step_start;

    /// TMGetTime at the last step's start
    [offset(0xAC), found(c)]
    uint32 prev_step_start;

    /// each step's draw from the game's generator (+0x18, URandom::Generate) rounded; an argument of 0x40CFC7 (the
    /// map's code) (the AoC decompilation: mTickRandom)
    [offset(0xB0), found(c), guess]
    int32 step_random;

    /// steps run (a second counter: zeroed by the reset 0x54650E, saved)
    [offset(0xB4), found(c)]
    uint32 step_ticks;

    /// steps it may still run
    [offset(0xB8), found(c)]
    uint32 steps_granted;

    /// ms between step starts, summed; past 999 the average goes to +0xDC and it restarts
    [offset(0xBC), found(c)]
    uint32 gap_ms_sum;

    /// how many gap_ms_sum holds
    [offset(0xC0), found(c)]
    uint32 gap_count;

    /// ms the steps' work took, summed; past 999 the average goes to +0xD8 and it restarts
    [offset(0xC4), found(c)]
    uint32 work_ms_sum;

    /// how many work_ms_sum holds
    [offset(0xC8), found(c)]
    uint32 work_count;

    /// ms since the last autosave: the server's step (EEPhysics::step 0x546C63) adds tick_ms and past the settings'
    /// "AutoSave In Milliseconds" [0x91943C] (game.settings +0x594, the options screen 0x5C76A2 sets it to minutes x
    /// 60000; not in a cinematic or a scenario dialog) zeroes it, posts the autosave 0x547676 and reads the
    /// communications tick twice; 0x520DE3 zeroes it (the AoC decompilation: mAutoSaveClock)
    [offset(0xCC), found(c)]
    uint32 autosave_ms;

    /// game time (ms)
    [offset(0xD0), found(c)]
    uint32 time;

    /// the day/night cycle on: each step day_cycle_step moves the time of day (EEWorld.set_time_of_day) on by step_s /
    /// 600 - a whole day in 600 s of game time. The scenario effect Day/Night Cycle Time sets it (its number only as on / off: docs/triggers.md); off in
    /// a new game
    [offset(0xE0), found(c)]
    uint8 day_cycle;

    [address((ee)0x00546C63, (aoc)0x00553082)]
    extern void step();

    /// vf5: the world's write lock taken (TSReadWriteLock::WriteLock on the world's lock; the AoC decompilation:
    /// EEPhysics::Lock) - the simulation's loop takes it round its steps and its idle
    [slot(5)]
    extern void @lock();

    /// vf7: the simulation's idle, called by its loop while no step runs (the AoC decompilation: EEPhysics::Idle) - only
    /// with the free camera on (game.free_camera: the scenario editor): under the world's write lock drain_input and
    /// step_end. Its drain reads the communications (game.server) unchecked, so the editor's simulation uses them
    /// between steps too (engine/clear_game.c)
    [slot(7), address((ee)0x00546C3B, (aoc)0x0055305A)]
    [vtable_site("physics_idle")]
    extern void idle();

    /// vf10: the world's write lock let go (the AoC decompilation: EEPhysics::Unlock)
    [slot(10)]
    extern void unlock();

    /// the queued tick messages run (the AoC decompilation: EEPhysics::DrainInput): a tick message's players' inputs,
    /// and the communications' counters (game.server +0x10 ...) bumped without a check that they exist
    [address((ee)0x005470B0, (aoc)0x0055355C)]
    extern void drain_input();

    /// a step's day/night cycle and the sky's light (step calls it each step): with day_cycle set the time of day moves
    /// on (day_carry), then the world's +0xB78 drifts by a random step (step_ms x 0.005) and goes to the engine's light
    /// (AoC the same code). Its only call is step's, where a step runs (not a paused game's): the call site is where a
    /// new random map's start hour goes (engine/day_night.c - set before, the start's own hour came after it)
    [address((ee)0x00547B6B, (aoc)0x005540FB)]
    [call_site("day_cycle_step", (ee)0x00546D4C, (aoc)0x00553200)]
    extern void day_cycle_step();

    /// a step's end: step calls it last, on every path through a step that ran (AoC the same): the world's settle
    /// (EEWorld.settle) and each player's vf1(0, 1) - what the mod does once a step, the same step on every PC, goes
    /// after it (walls.c: the walls' joins; the safe point between steps may come after two of them)
    [address((ee)0x00545C8F, (aoc)0x00551E9F)]
    [call_site("step_end", (ee)0x00546E12, (aoc)0x005532BE)]
    extern void step_end();

    /// a draw from the game's generator (+0x18, the same on every PC) between lo and hi: lo + (hi - lo) x its
    /// next number - AoC's reload (unit.reload_wait) draws its factor by it
    [address((ee)0x005531A8, (aoc)0x005612B9)]
    extern float32 random_range(float32 lo, float32 hi);
}

/// the world, game.world - a static object: its players at +0x74 (game.players), its map at +0xBC (EEWorld)
[c_type("ee_world"), vtable((ee)0x0082C84C, (aoc)0x00841FEC)]
unsafe struct EEWorld
{
    /// 17 EEPlayer* by index (game.players is this memory): the RTSWorld constructor 0x53B637 zeroes them, set_stance
    /// 0x52D5D7 and player_out 0x52E2B7 index them
    [offset(0x74), found(c)]
    block players;

    /// the map (game.map is this memory): set_stance 0x52D5D7 passes it to set_diplomacy
    [offset(0xBC), found(c)]
    EEMap* map;

    /// the population of all players together (vf8 change_pop_total sets it; recount divides it among them)
    [offset(0xD0), found(c)]
    uint32 pop_total;

    /// a player's share of pop_total (recount)
    [offset(0xD4), found(c)]
    uint32 pop_each;

    /// the influence table: new_influence replaces it
    [offset(0xB20), found(c)]
    EEInfluenceTable* influence;

    /// the players' count (game.players_n is this memory): player 0x52E6EF and unit_by_id 0x53B889 (id >> 24 against
    /// it) bound by it
    [offset(0xCC), found(c)]
    uint32 players_n;

    /// the Wonders for victory of the game's setup, 0 none: 0x52C3A0 (AoC 0x5372A6) asks whether a team's finished
    /// Wonders are that many (with the standard victory on: victory_check)
    [offset(0xB88), found(c)]
    int32 wonders_to_win;

    /// the players' count the game started with (the world's setup 0x52E7C8 sets it from the game state's +0x4F0, both
    /// builds): a save's players block (0x53EE8A, AoC the same offset) records it, and the load (0x53E2A3) takes the
    /// players past it for players added later - each pushed onto the game state's list with a setup slot of its own
    /// (type 4), its stances made anew - which the world's setup then can't use: its tech tree's upgrades found no
    /// player in game.players (EECBProcessUpgrade's +4, 0x66A091). 0x52E6B0 copies this many players
    [offset(0xB8C), found(c)]
    uint32 players_start;

    /// the game's setup, an ee_setup in it (the constructor 0x52CCC9 builds one here and a second at +0x51C):
    /// game.end_epoch is its +0x3E4, game.scenario_flag its +0x409 (the AoC decompilation: mGameOptions)
    [offset(0x110), found(c), guess]
    block setup;

    /// a second ee_setup the constructor 0x52CCC9 builds (its use not read yet)
    [offset(0x51C), found(c), guess]
    block setup_2;

    /// a map site -> gatherers (allocator byte, head +4, size +8): site_gatherers 0x52E5F7 finds the site (0x404CA6)
    /// against its head +0x9A8 and returns the node's +0x10
    /// (the AoC decompilation: mResourceUsers, a resource unit -> its gatherers)
    [offset(0x9A4), found(c), guess]
    block gatherer_counts;

    /// the teams: EETeam records held in the vector itself (0x18 bytes each: its vtable, the players' indices a vector
    /// at +4, a victory tracker at +0x14) - set_stance's team_join and team_split keep them; the standard victory check
    /// (victory_check) ends the game when one is left
    [offset(0x9B4), found(c)]
    vector alliances;

    /// the time of day, 0..1 (0 is 6 o'clock): set_time_of_day 0x531292 (AoC 0x53C301) stores its argument here;
    /// EEComputerPlayer::vf9 0x43DED9 and 0x53FC80 read it (both builds' +0xB74)
    [offset(0xB74), found(c)]
    float32 daytime;

    /// the local player's index (game.local_player is this memory): player_out 0x52E2B7 runs the local defeat 0x5150F2
    /// when it is the player going out
    [offset(0xB84), found(c)]
    int32 local_player;

    /// the standard victory (the game settings' +0x408 at the start, the editor's flag): while set, 0x531913 ends the
    /// game once one alliance is left and takes out every player without units (both builds' +0xB96)
    [offset(0xB96), found(c)]
    uint8 standard_victory;

    /// thiscall(game.game_state, index)
    [address((ee)0x0052E6EF, (aoc)0x00539670)]
    extern void* player(int32 index);

    /// thiscall(game.game_state): its vf10 and the release of the references at +8 - after the scenario's Create (unit.c
    /// unit_create)
    [address((ee)0x0053B8AC, (aoc)0x00548072), guess]
    extern void settle();

    /// thiscall(game.game_state, char won, index)
    [address((ee)0x0052E2B7, (aoc)0x005391F2)]
    extern void player_out(int32 won, int32 index);

    /// from's stance towards to (EEPlayer.set_diplomacy); an enemy stance turned allied where to is allied already (a
    /// mutual alliance new) team_join, an allied one turned enemy where to was allied (a mutual alliance broken)
    /// team_split - EEMSetDiplomaticStance's execute and the scenario's Diplomacy effect (each player towards each
    /// other, one way; allied also calls the computer player's call_off_attacks) call it
    [address((ee)0x0052D5D7, (aoc)0x005384DD)]
    extern void set_stance(int32 from, int32 to, int32 stance);

    /// a team of a and b made, then the teams whose members are all mutually allied with both merged into it (which
    /// teams merge exactly: not read)
    [address((ee)0x0052D27F, (aoc)0x00538185)]
    extern void team_join(int32 a, int32 b);

    /// each team holding both a and b taken apart and its pieces added again (0x52D075)
    [address((ee)0x00530F24, (aoc)0x0053BF76)]
    extern void team_split(int32 a, int32 b);

    /// the teams made from the stances - the game's start (0x52E7C8) when the world holds none (a loaded game has its
    /// saved ones): every player its own team, then team_join for each pair i < j whose i is allied towards j, one way
    [address((ee)0x0052DF23, (aoc)0x00538E5E)]
    extern void teams_build();

    /// a team taken apart and its members put into teams again by their stances, each to a team whose members it is
    /// mutually allied with (read loosely) - a player out (0x530C2F) and team_split, for each team they break
    [address((ee)0x0052D075, (aoc)0x00537F7B)]
    extern void team_refit(void* team);


    /// thiscall(world, index, player): players[index] set (an old one there released first) - the game start's after
    /// a player's construction
    [address((ee)0x0053BA03, (aoc)0x005481C9)]
    extern void set_player(int32 index, EEPlayer* p);

    /// vf7: the players' count (+0xCC) set, then recount(1) and every player's +0xB1C counted again (0x52D3FE)
    [slot(7)]
    extern void set_player_count(uint32 n);

    /// vf8: the population of all players together (+0xD0; RTSWorld's 0x53BA3C) set, every player's +0xB1C counted
    /// again - recount gives each its share
    [slot(8)]
    extern void change_pop_total(uint32 n);

    /// vf1: each player's share of the population (+0xD4 = +0xD0 / the players that are in, by their vf5), with all
    /// every player's vf2 too (its population +0xB10 and objects counted again)
    [slot(1)]
    extern void recount(char8 all);

    /// thiscall(world, map): a new influence table for the players' count (EEInfluenceTable, 0x1C bytes, 0x4A028D)
    /// in the place of the old one (0x5334BF deletes it) - the world's setup 0x52E912. Empty: the units are added to it
    /// again one by one (EEInfluenceTable.add)
    [address((ee)0x0052F26A, (aoc)0x0053A255)]
    extern void new_influence(EEMap* map);

    /// thiscall(world): the victory check, every step (0x546DE2): with the standard victory a team whose victory tracker
    /// (EETeam +0x14's vf1: a wonder's count down) says so wins, and a player without objects (+0xB14 < 1) is out; in
    /// every mode the game ends when no human player is left in; with the standard victory and one team left its
    /// members win, everyone else out
    [address((ee)0x00531913, (aoc)0x0053C9B4)]
    [call_site("victory_check", (ee)0x00546DE2, (aoc)0x00553290)]
    extern int32 victory_check();

    /// thiscall(game.game_state, id): a unit's handle by its id (the player in bits 24..31), its +0x30 the unit; NULL
    /// unknown
    [address((ee)0x0053B889, (aoc)0x0054804F)]
    extern EEUnit* unit_by_id(uint32 id);

    [address((ee)0x0052E5F7, (aoc)0x00539532)]
    extern uint32 site_gatherers(EEUnit* site);

    /// the time of day, 0..1 (the daylight-hour effect passes ((hour + 18) % 24) / 24: 0 is 6 o'clock): kept at +0xB74,
    /// the light's two direction vectors at +0x980 / +0x98C turned to it; the physics' day/night cycle calls it as its
    /// timer runs (0x547BE3)
    [address((ee)0x00531292, (aoc)0x0053C301)]
    extern void set_time_of_day(float32 t);

    /// vf5: a unit's place in the world's x-sorted unit list after a move - thiscall(world, its handle: +0x30 the
    /// unit); out of the list (0x60xxxx unlink), the list walked from its old neighbours by the unit's tile x, linked in
    /// again (0x628D34). A unit out of the list (its node {NULL, NULL}) has no neighbour to start from and the link
    /// reads NULL+8 (Empire Earth.exe+228D6F under a holder's unload; engine/offmap.c list_relink; asg_queue.c: the
    /// same address when a unit given back twice broke the list)
    [slot(5), address((ee)0x005310B3, (aoc)0x0053C105)]
    [vtable_site("world_resort")]
    extern void resort(EEUnit* handle);

    /// a placement ghost onto the end of engine_display.ghost_units (+0x9C0; EEGhostUnit::Create's push)
    [address((ee)0x0052D062, (aoc)0x00537F68)]
    extern void push_ghost(EEGhostUnit* g);
}

/// the game being started (EEGameState, EE 0x917588 - its constructor 0x53B48D, RTTI by its vtable; not the world,
/// game.game_state): its own copy of the setup at +0x8, the players, the speed and the map seed for the start
[vtable((ee)0x0082CA14, (aoc)0x00842178)]
unsafe struct EEGameState
{
    /// starts the game the setup describes (the menu's start 0x4CEC14 calls it; the spec had it as EEWorld's until
    /// 2026-10-25)
    [address((ee)0x0052599B, (aoc)0x005306F2)]
    [call_site("game_start", (ee)0x004CEC14, (aoc)0x004D4443)]
    extern char8 start(ee_setup* setup, void* p2);
}

/// the players' influence over the map (EEInfluenceTable, world.influence; 0x1C bytes): a cell per 9 tiles, each an
/// array of the players' count + 1 {key, value} records - the last the total, so it holds the count it was made for
/// (EEWorld.new_influence)
[c_type("ee_influence"), vtable((ee)0x00827C2C, (aoc)0x0083C41C)]
unsafe struct EEInfluenceTable
{
    /// thiscall(table, unit, x, y): the unit's influence added at its tile - for a unit whose type has influence (the
    /// world's vf10 0x5313D6, a unit's placement 0x6171F7)
    [address((ee)0x004A04FD, (aoc)0x004A5839)]
    extern uint32 add(EEUnit* u, int32 x, int32 y);
}

/// the game's tables of values, game.table_values (EEWorldTable)
[c_type("ee_world_table"), vtable((ee)0x0082AB14, (aoc)0x0083F810)]
unsafe struct EEWorldTable
{
    [address((ee)0x0048E817, (aoc)0x004CD4B3)]
    extern uint32 value(int32 key);
}
