// A PLAYER (ee_player: EEPlayer, EEComputerPlayer), the players' list and statistics: fields, functions, hooks.

// THE GAME'S TABLES BY PLAYER hold 17 entries, nature's and 16 players' (spec player.cs stance, damage_by,
// chat_to_player; attack.cs terrain_ok): the mod reads them over its own PLAYER_SLOTS (base/players.h). More players
// than the game's 16 need those patched first.
_Static_assert(PLAYER_SLOTS <= 17, "the game's tables by player hold 17: more players need them patched");

// A PLAYER'S UNITS, walked: FOR_PLAYER_UNITS(u, pl) { ... } - its list from player_get_units, at most PLAYER_UNITS_MAX
// of them (a guard against a list run in a circle; buildings and wall pieces count, and walks that stopped at 8,192 of
// a player's units counted fewer than others at 16,384 - scripts/build/dup_check.py: the one walk). pl may be NULL: no
// units. A walk with a stop of its own breaks out of it first thing; break and continue work as in any for.
#define PLAYER_UNITS_MAX 65536
// the index of a unit's owner, -1 none (scripts/build/dup_check.py: the one place)
internal inline int unit_owner_index(const ee_unit *u) { ee_player *o = u ? unit_get_owner(u) : NULL; return o ? player_get_index(o) : -1; }
#define FOR_PLAYER_UNITS(u, pl) \
    for (int u##_k_ = 0; u##_k_ >= 0; u##_k_ = -1) \
        for (ee_unit *u = (pl) ? player_get_units(pl) : NULL; u && u##_k_ < PLAYER_UNITS_MAX; u = unit_get_next(u), u##_k_++)

// FIELDS (engine-notes.md "Players", the AI settings table's fields: ai/settings.c)
// +0x18 / +0x1C: a list of 4-byte entries - not known; the population check's log counts it
internal inline const char *player_get_name(const ee_player *pl) { return wstring_text(player_name_at(pl)); }   // the name's text
// does gate g let player pl's units through. The game has no test by player: the only one is lets_pass(gate, unit)
// (EEComplexUnit::lets_pass 0x5EC317, the movement's for each unit stepping on its tiles - the one place the lock is
// read), and it reads of the unit only its owner (the gate's owner, or one its owner is allied with: stance 0) and its
// type (0xD1 passes enemy gates too). So it is asked with any of pl's units not of type 0xD1: the player's answer,
// the game's own rule (frozen, half-built in a wall chain, locked; AoC's one test more). A copy of the rule by hand
// shut 62 of 155 gates the game keeps open (2026-10-31). A player without such a unit: shut (nothing of it walks).
// Not the passing moment: a gate out of its closed state (goal 15001: swinging open for its own side's units) lets
// everyone through while it stands open - asked then, an enemy got "open" for a second that a route through it can't
// count on (a corridor through an enemy gate broke when it shut, 2026-10-31). So only its owner and the players its
// owner is allied with count, and of those whom the game lets through.
// A gate its owner's AI locked itself (g_gate_lock, ai/gatelock.c) is asked as if it were not: it opens it when it wants
// to go through.
#define GATE_LOCKS 64
internal int g_gate_lock[PLAYER_SLOTS][GATE_LOCKS];   // per player: the serials of the gates (their middle pieces) its AI locked, 0 none
internal int gate_lock_find(unsigned idx, int serial) {   // g_gate_lock's place, -1 not there
    for (int k = 0; k < GATE_LOCKS; k++) if (serial && g_gate_lock[pslot((int)idx)][k] == serial) return k;
    return -1;
}
internal int gate_lock_own(ee_unit *g, ee_player *pl) {   // g a piece of a gate pl's AI locked
    for (int n = 0; n < 8 && unit_get_chain(g); n++) g = unit_get_chain(g);   // the middle piece: the last of the chain
    return gate_lock_find((unsigned)player_get_index(pl), unit_get_serial(g)) >= 0;
}
internal int gate_opens_for(ee_unit *g, ee_player *pl) {
    ee_player *owner = unit_get_owner(g);
    if (!pl || (owner && owner != pl && player_get_stance(owner, player_get_index(pl)) != 0)) return 0;
    ee_unit *w = player_get_units(pl);
    for (int n = 0; w && n < 64 && (!unit_get_type_data(w) || unit_type_get_id(unit_get_type_data(w)) == 0xD1); n++) w = unit_get_next(w);
    if (!w || !unit_get_type_data(w) || unit_type_get_id(unit_get_type_data(w)) == 0xD1) return 0;
    uint8_t lock = unit_get_gate_locked(g);
    if (!lock || owner != pl || !gate_lock_own(g, pl)) return unit_lets_pass(g, w);
    unit_set_gate_locked(g, 0);
    int ok = unit_lets_pass(g, w);
    unit_set_gate_locked(g, lock);
    return ok;
}
// +0xB10 / +0xB1C / +0xB20: population counts - +0xB1C and +0xB20 in production (0x556E11), +0xB10 not known
// the price percent with Cheat (AdjustCost 0x430FBD): easy +0xD48 (int), medium +0xBB4 (float), hard +0xD4C (int)
// attacks (the AI settings table, 0x431697): chances in percent, minutes, the next attack's game time
// +0xEF4.. the AI toggles: Angreifen EF4, Aktiv EF9, Cheat EFB, Bauen EFC, Erkunden EFD, Sammeln EFF, Verteidigen F00,
// Ignorieren F02 - and +0xEF5 the first update done (0x43F91A), +0xF05 the first attack done, +0xEFA boats instead of fields (a water map with fish)
internal inline uint8_t player_get_toggle(const ee_player *pl, int i) { return FIELD(pl, of_player_toggles + i, uint8_t); }
// a scenario's AI toggle (enum sm_ai_toggle: the editor's player dialog, the trigger Set AI Toggle), 1 = on
internal inline int player_ai_toggle(const ee_player *pl, int t) {
    switch (t) {
    case SM_AIT_ACTIVE: return player_get_active(pl) != 0;
    case SM_AIT_CHEAT: return player_get_cheat(pl) != 0;
    case SM_AIT_ATTACK: return player_get_toggle(pl, 0) != 0;
    case SM_AIT_DEFEND: return player_get_defend(pl) != 0;
    case SM_AIT_BUILD_REPAIR: return player_get_build(pl) != 0;
    case SM_AIT_EXPLORE: return player_get_explore(pl) != 0;
    case SM_AIT_IGNORE: return player_get_ignore(pl) != 0;
    case SM_AIT_GATHER: return player_get_gather(pl) != 0;
    default: return 0;
    }
}
// one set as the trigger Set AI Toggle sets it (0x5B16EF: a byte each) - not Active, which it sets through 0x43F3E7
// (a manager's records freed and rebuilt): 0 for Active or no toggle
internal inline int player_set_ai_toggle(ee_player *pl, int t, int on) {
    uint8_t v = (uint8_t)(on != 0);
    switch (t) {
    case SM_AIT_CHEAT: player_set_cheat(pl, v); return 1;
    case SM_AIT_ATTACK: FIELD(pl, of_player_toggles, uint8_t) = v; return 1;
    case SM_AIT_DEFEND: player_set_defend(pl, v); return 1;
    case SM_AIT_BUILD_REPAIR: player_set_build(pl, v); return 1;
    case SM_AIT_EXPLORE: player_set_explore(pl, v); return 1;
    case SM_AIT_IGNORE: player_set_ignore(pl, v); return 1;
    case SM_AIT_GATHER: player_set_gather(pl, v); return 1;
    default: return 0;
    }
}
// a player's statistics (player_stats_at): series k {?, begin, end, ..} of 8-byte samples
internal inline uint8_t *player_stats_get_begin(const ee_player_stats *st, int k) { return FIELD(st, of_player_stats_lists + k * 0x18, uint8_t *); }
internal inline uint8_t *player_stats_get_end(const ee_player_stats *st, int k) { return FIELD(st, of_player_stats_lists + 0x4 + k * 0x18, uint8_t *); }
// the object at a player's +0xB98 (not known): its +0x2D the attention's activity 7

// FUNCTIONS
// a statistics counter n of the stats object +d (the kill counter's original: diplo.c)

// the population: player +0xB10, with_list: and the units of its +0x18 list, with_aboard: and the units inside
// transports (class_id 0x1D: CLS_FORTRESS) - (1, 0) is what the AI's unit manager counts
// the game's unit limit (EEPlayer::vf31(0) called directly: a computer player's own vf31 returns its cap, +0xCCC)
internal inline int game_unit_limit(ee_player *pl) { return fn_player_game_limit(pl, 0); }
// can it build or train type now: available, affordable, a builder (0x20: as the AI's own checks ask)
internal inline char can_build(ee_player *pl, int type) { return fn_player_can_build(pl, type, 0x20, 0); }
// a foundation of type laid out at x, y (the player pays): the new building, NULL: none
// can a building of type stand at x, y (size x size tiles: the game's placement test, every tile)
internal inline char can_place_area(ee_player *pl, int type, int x, int y, int size) { return fn_can_place_game(pl, type, x, y, size, size, 0); }
// AN AIRPORT'S STRIP (the player 2026-11-24, Airports the AI laid through forests and buildings: "placing that
// foundation should be a hard refusal like the player gets"): the game lays three runway pieces beside the hangar, a
// runway's size apart the way airport_facing gives (EEUCBuilding::vf17's footprint: the hangar's low corner + the
// runway's size x 1, 2, 3), and the player's preview refuses the Airport when the per-tile test fails on one of them
// (its ghosts, each tested as its own type; hangar and runway are of one size in both builds, so its ghosts' places
// are these). airport_strip: the pieces' low corners for a hangar at x, y - 3, 0 when the build has no rule for the way
internal inline int is_airport_type(int type) { return type == (int)value_unit_type_type_airport; }
internal inline int airport_piece_size(int type) {
    ee_unit_type *td = type >= 0 && type < type_table_count() ? type_table()[type] : NULL;
    return td && unit_type_get_size(td) > 0 ? unit_type_get_size(td) : 1;
}
internal inline int airport_strip(int x, int y, ivec2 *q) {
    int rs = airport_piece_size((int)value_unit_type_type_runway), f = airport_facing(x, y);
    if (f < 0 || f > 3) return 0;
    for (int j = 1; j <= 3; j++) q[j - 1] = iv2(x + (f == 2 ? rs * j : f == 3 ? -rs * j : 0), y + (f == 0 ? rs * j : f == 1 ? -rs * j : 0));
    return 3;
}
// may pl's Airport stand with its hangar's low corner at x, y: hangar and runways by the game's per-tile test, as the
// player's preview asks it - no way known for the runways: no
internal inline int airport_fits(ee_player *pl, int x, int y) {
    ivec2 q[3];
    int rt = (int)value_unit_type_type_runway, rs = airport_piece_size(rt), m = airport_strip(x, y, q);
    if (!m || !can_place_area(pl, (int)value_unit_type_type_airport, x, y, airport_piece_size((int)value_unit_type_type_airport))) return 0;
    for (int j = 0; j < m; j++) if (!can_place_area(pl, rt, q[j].x, q[j].y, rs)) return 0;
    return 1;
}
// the player's per-type stats records (player +0x874, a vector): their count, the record of type
internal inline unsigned type_stats_count(ee_player *pl) { return fn_vector_size(FIELD_AT(pl, of_player_type_stats)); }
internal inline ee_unit_stats **type_stats(ee_player *pl, int type) { return (ee_unit_stats **)fn_type_stats_game(FIELD_AT(pl, of_player_type_stats), type); }
// the player whose statistics these are (they sit inside it, its stats)
internal inline ee_player *player_of_stats(ee_player_stats *s) { return (ee_player *)((uint8_t *)s - of_player_stats); }
// the player resigns (how: 2 as the resign message does)
// player a's stance towards b (1 enemy, 0 ally) set as the game does (EEPlayer's diplomacy, both its lists)
internal inline void set_diplomacy(ee_player *a, ee_player *b, int stance, int flag) {
    fn_player_set_diplomacy(a, b, stance, flag);
}
// the player's attacks on target called off (the units back to the pool)
// units of the player deleted to make room for req (the original of fleet.c's hook)
// the game's unit limit for the player (EEPlayer::vf31(0) through the player's own vtable, as player_game_limit; it pops
// its argument)
internal inline int unit_limit(ee_player *pl) { return ((int (__thiscall *)(void *, int))(*(void ***)pl)[value_player_slot_unit_limit])(pl, 0); }
// does the game count the player as human (EEHumanPlayer's answers 1; highest_human_epoch's test)
internal inline char player_is_human(ee_player *pl) { return ((char (__thiscall *)(void *))(*(void ***)pl)[value_player_slot_player_human])(pl); }

// COMPUTER PLAYERS (the originals of econ.c's hooks)
// the computer player's update (EEComputerPlayer::Update - the original of engine/scenario_ai.c's hook)
// the next attack's time drawn (player +0xED8), a price as the cheat makes it (AdjustCost, vf27)
// the population cap that follows the humans, set every minute (player +0xCCC)
// the game's catch-up: ai's next epoch attempt redrawn soon when human is ahead

// HOOKS
// COMPUTER PLAYERS (econ.c)
// the computer player's update (engine/scenario_ai.c: the scenario flag cleared meanwhile)
typedef void (__thiscall *cp_pay_hook)(ee_player *pl, void *what, int b, int c);
internal inline int patch_cp_pay(cp_pay_hook h) { return patch_vtable(vt_ee_computer_player, value_player_slot_cp_pay, (uintptr_t)fn_player_pay, (void *)h); }
typedef void (__thiscall *cp_add_resource_hook)(ee_player *pl, int type, int amount);
internal inline int patch_cp_add_resource(cp_add_resource_hook h) {
    return patch_vtable(vt_ee_computer_player, value_player_slot_cp_add_resource, (uintptr_t)fn_player_add_resource, (void *)h);
}
// a human's stock add (EEHumanPlayer's vtable holds EEPlayer's own; the hook calls ee_player_stock_add)
internal inline int patch_human_stock_add(player_stock_add_fn h) {
    return patch_vtable(vt_ee_human_player, (int)slot_player_stock_add, (uintptr_t)fn_ee_player_stock_add, (void *)h);
}
// whether a stock add (EEPlayer.stock_add, the computer player's add_resource) whose caller returns to ret is what
// its player gathered: a load brought home, a mining building's yield (the spec's deposit_add_ret, mining_add_ret) -
// not a refund, a tribute received, a trigger's or a cheat's resources. ret: the hook's own
// __builtin_return_address(0)
internal inline int stock_add_gathered(const void *ret) {
    return ret == (const void *)player_deposit_add_ret_at() || ret == (const void *)player_mining_add_ret_at();
}
// the maintenance's deletion of units for room (the navy keeps its ships: fleet.c)
// a kill counted in the statistics (diplo.c - a thunk)
internal inline int patch_kill_stat(thunk_fn thunk) { return patch_call(data_player_call_kill_stat, (uintptr_t)fn_player_stats_add, (void *)thunk); }
// ART OF CONQUEST'S CIVILIZATION POWERS (engine/civ_powers.c): has_civ_power and apply_civ_attribute sent to the hooks
// at their starts (push ebp; mov ebp, esp; push ecx; mov eax, [ebp + 8] - and sub esp, 0xC), the originals through
// *has_orig / *apply_orig. 0: a build without them, or code not as expected
internal inline int patch_civ_powers(has_civ_power_fn has, has_civ_power_fn *has_orig, apply_civ_attribute_fn apply, apply_civ_attribute_fn *apply_orig) {
    static const uint8_t ph[7] = { 0x55, 0x8B, 0xEC, 0x51, 0x8B, 0x45, 0x08 }, pa[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C };
    void *oh = NULL, *oa = NULL;
    if (value_player_of_player_civ_attributes == NA || !fn_has_civ_power || !fn_apply_civ_attribute) return 0;
    if (memcmp((const void *)fn_has_civ_power, ph, sizeof ph) || memcmp((const void *)fn_apply_civ_attribute, pa, sizeof pa)) return 0;
    if (!patch_entry((uintptr_t)fn_has_civ_power, ph, 7, (void *)has, &oh)) return 0;
    *has_orig = (has_civ_power_fn)oh;
    if (!patch_entry((uintptr_t)fn_apply_civ_attribute, pa, 6, (void *)apply, &oa)) return 0;
    *apply_orig = (apply_civ_attribute_fn)oa;
    return 1;
}
// THE NEUTRAL STANCE (game/neutral.c): the game's code that decides what only allies get - the teams that win together,
// shared sight, gates, healing - sent to hooks at the functions' starts, each original through *orig. 0: a build
// without the function, or its first bytes not as expected (another hook)
internal inline int patch_fn_entry(const void *fn, const uint8_t *prologue, int n, void *hook, void *orig) {
    return fn && patch_entry((uintptr_t)fn, prologue, n, hook, (void **)orig);
}
// push ebp; mov ebp, esp; and its next instruction (both builds alike)
internal inline int patch_set_stance(world_set_stance_fn h, world_set_stance_fn *orig) {
    static const uint8_t p[6] = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x0C };   // mov eax, [ebp + 0xC]
    return patch_fn_entry((const void *)fn_world_set_stance, p, 6, (void *)h, orig);
}
internal inline int patch_teams_build(world_teams_build_fn h, world_teams_build_fn *orig) {
    static const uint8_t p[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x38 };   // sub esp, 0x38
    return patch_fn_entry((const void *)fn_world_teams_build, p, 6, (void *)h, orig);
}
internal inline int patch_team_refit(world_team_refit_fn h, world_team_refit_fn *orig) {
    static const uint8_t p[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x60 };   // sub esp, 0x60
    return patch_fn_entry((const void *)fn_world_team_refit, p, 6, (void *)h, orig);
}
internal inline int patch_allied_both(player_allied_both_fn h, player_allied_both_fn *orig) {
    static const uint8_t p[6] = { 0x8B, 0x44, 0x24, 0x04, 0x3B, 0xC1 };   // mov eax, [esp + 4]; cmp eax, ecx (a jz follows)
    return patch_fn_entry((const void *)fn_player_allied_both, p, 6, (void *)h, orig);
}
// EEComplexUnit's (a gate is one): push ebx; push esi; mov esi, ecx; mov edx / eax, [esi + 0x2C] (AoC's other register)
internal inline int patch_lets_pass(unit_lets_pass_fn h, unit_lets_pass_fn *orig) {
    static const uint8_t ee[7] = { 0x53, 0x56, 0x8B, 0xF1, 0x8B, 0x56, 0x2C }, aoc[7] = { 0x53, 0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x2C };
    return patch_fn_entry((const void *)fn_ee_complex_unit_lets_pass, build_is("aoc") ? aoc : ee, 7, (void *)h, orig);
}
internal inline int patch_gate_scans(gate_enemies_near_fn enemies, gate_enemies_near_fn *enemies_orig, gate_passer_near_fn passer, gate_passer_near_fn *passer_orig) {
    static const uint8_t p[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x34 };   // sub esp, 0x34 (both)
    return patch_fn_entry((const void *)fn_gate_enemies_near, p, 6, (void *)enemies, enemies_orig)
        && patch_fn_entry((const void *)fn_gate_passer_near, p, 6, (void *)passer, passer_orig);
}
internal inline int patch_healable(unit_healable_fn h, unit_healable_fn *orig) {
    static const uint8_t p[6] = { 0x55, 0x8B, 0xEC, 0x51, 0x51, 0x53 };   // push ecx; push ecx; push ebx
    return patch_fn_entry((const void *)fn_unit_healable, p, 6, (void *)h, orig);
}
// the player's civilization's attributes, (level << 6) | id: [0] the first, [1] past the last (a vector's); NULL in a
// build without them
internal inline uint16_t **player_civ_attributes(ee_player *pl) {
    return value_player_of_player_civ_attributes == NA ? NULL : (uint16_t **)((uint8_t *)pl + value_player_of_player_civ_attributes + 4);
}
// the memory of a computer player (EEComputerPlayer's size), for player_construct (test/takeover.c)
internal inline ee_player *computer_player_alloc(void) { return (ee_player *)game_new(size_ee_computer_player); }
// the computer players' turns made anew from the players (after a player is added: test/takeover.c)
internal inline void ai_turns_refresh(void) { void *t = *(void **)player_ai_turns_at(); if (t) ai_turns_rebuild(t); }
