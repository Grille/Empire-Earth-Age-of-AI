// A UNIT'S GOAL (ee_goal: EEUnitGoal and its kinds): fields, the goals the mod makes, the goal sets, hooks.

// FIELDS: a unit's +0x1EC; the kind by its vtable (goal_is_attack(g) ...), the fields of each kind from +0x20 on
// (GOAL_ARGS) its own
// a move goal (goal_is_location): where to
// an attack goal (goal_is_attack): the unit it attacks
internal inline ee_unit *goal_get_target(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x10, ee_unit *); }   // +0x30
// a gather goal (EEUGGather): the resource site
internal inline ee_unit *goal_get_site(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x18, ee_unit *); }     // +0x38
// a build or repair goal (EEUGBuildRepair, goal_is_build): the building
internal inline ee_unit *goal_get_building(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x1C, ee_unit *); } // +0x3C
// a load goal (goal_is_load): the transport or building to board
// a load goal: the passengers still to come (a std::vector at +0x20: begin +0x28, end +0x2C) - NoMoreLoadableUnitsToPickUp
// counts them, a passenger leaves it by boarding, by a new order or by CannotReachContainer
internal inline ee_unit **goal_get_pending_begin(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x8, ee_unit **); }
internal inline ee_unit **goal_get_pending_end(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0xC, ee_unit **); }
// a load goal's meeting point, tiles: the transport's +0x54, its passengers' +0x5C - set by its constructor (the
// transport class's vf56: EEUCNavalTransport's toward the first passenger), read by HaveReachedRendezvousPoint
internal inline void goal_set_meeting(ee_goal *g, int sx, int sy, int px, int py) {
    FIELD(g, of_goal_dest_x + 0x34, int) = sx; FIELD(g, of_goal_dest_x + 0x38, int) = sy;
    FIELD(g, of_goal_dest_x + 0x3C, int) = px; FIELD(g, of_goal_dest_x + 0x40, int) = py;
}
internal inline int goal_get_meeting_ship_x(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x34, int); }
internal inline int goal_get_meeting_ship_y(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x38, int); }
internal inline int goal_get_meeting_x(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x3C, int); }
internal inline int goal_get_meeting_y(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x40, int); }
// an unload goal (goal_is_unload): the water tiles +0x24 / +0x2C, the point to unload at +0x34, the reach (squared)
internal inline int goal_get_water_x(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x4, int); }
internal inline int goal_get_water_y(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x8, int); }
internal inline int goal_get_water2_x(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0xC, int); }
internal inline int goal_get_water2_y(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x10, int); }
internal inline int goal_get_unload_x(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x14, int); }
internal inline int goal_get_unload_y(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x18, int); }
internal inline float goal_get_reach_sq(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x1C, float); }

// FUNCTIONS
// where the goal sends unit u (its vtable: PrepareToMove asks it before the route request)
internal inline vec3 goal_target(ee_goal *goal, ee_unit *u) {
    float p[3] = { 0, 0, 0 };
    ((void (__thiscall *)(ee_goal *, ee_unit *, float *))(*(void ***)goal)[value_goal_slot_goal_target])(goal, u, p);
    return v3(p[0], p[1], p[2]);
}
// the goals the mod makes: built in game_new(value_goal_size_goal_..) memory, then given with unit_assign_goal
// build or repair: pl's builder at building
// attack target (Art of Conquest's constructor takes a byte more: 0)
internal inline ee_goal *goal_attack_init(void *mem, ee_unit *u, ee_unit *target) {
    if (build_is("aoc")) return ((ee_goal *(__thiscall *)(void *, void *, void *, int, int))data_goal_fn_goal_attack_ctor)(mem, u, target, 1, 0);
    return ((ee_goal *(__thiscall *)(void *, void *, void *, int))data_goal_fn_goal_attack_ctor)(mem, u, target, 1);
}
// a power cast (EEUGCastCalamity): caster at the tile x, y - or on target (0: the ground) - the power's tech; the caster's
// power is the caller's to check (calamity_cost), as the right-click's message does before it gives the goal
internal inline ee_goal *goal_cast_init(void *mem, ee_unit *caster, ee_unit *target, int x, int y, int tech) {
    return ((ee_goal *(__thiscall *)(void *, void *, void *, int, int, int, int))data_goal_fn_goal_cast_ctor)(mem, caster, target, x, y, tech, 1);
}
// the units of vec (a std::vector) into holder (a transport or a building)
internal inline ee_goal *goal_load_init(void *mem, ee_unit *holder, void *vec) { return (ee_goal *)fn_load_goal_init(mem, holder, vec, 1); }
// the citizens of vec into holder for good (a garrison, EEUGLoadGarrison: a Settlement, Town Center or Capitol takes
// them in to grow; flag 1 as the game's own AI passes it, 0x46CA7E)
internal inline ee_goal *goal_garrison_init(void *mem, ee_unit *holder, void *vec) { return (ee_goal *)fn_garrison_goal_init(mem, holder, vec, 1); }
// the holder's units out at x, y
// a move to xy (float[2])
internal inline ee_goal *goal_move_init(void *mem, float *xy) { return (ee_goal *)fn_location_goal_init(mem, xy, 1, 1, 0, 0.0f, 0, 0); }
// an attack-move to xy: not forced (the scenario's Attack-Move task, 0x614CE6 with task == 0 as forced) - the unit takes
// on enemies it spots on the way
internal inline ee_goal *goal_attack_move_init(void *mem, float *xy) { return (ee_goal *)fn_location_goal_init(mem, xy, 1, 0, 0, 0.0f, 0, 0); }
// a goal's kind, by its vtable: an attack (EEUGAttackUnit, its target +0x30), a move (EEUGLocation), build or repair
// (EEUGBuildRepair, the building +0x3C), a load (EEUGLoadTransport, the holder +0x50), an unload (EEUGUnloadTransport),
// a garrison (EEUGLoadGarrison), a gathering (EEUGGather, the site +0x38)
internal inline int goal_is_attack(const ee_goal *g) { return *(const uintptr_t *)g == data_goal_vt_goal_attack; }
internal inline int goal_is_location(const ee_goal *g) { return *(const uintptr_t *)g == data_goal_vt_goal_location; }
internal inline int goal_is_build(const ee_goal *g) { return *(const uintptr_t *)g == data_goal_vt_goal_build; }
internal inline int goal_is_load(const ee_goal *g) { return *(const uintptr_t *)g == data_goal_vt_goal_load; }
internal inline int goal_is_unload(const ee_goal *g) { return *(const uintptr_t *)g == data_goal_vt_goal_unload; }
internal inline int goal_is_garrison(const ee_goal *g) { return *(const uintptr_t *)g == vt_eeug_load_garrison; }
internal inline int goal_is_gather(const ee_goal *g) { return *(const uintptr_t *)g == vt_eeug_gather; }
internal inline int goal_is_cast(const ee_goal *g) { return *(const uintptr_t *)g == vt_eeug_cast_calamity; }   // a power cast (EEUGCastCalamity)
internal inline int goal_is_heal(const ee_goal *g) { return *(const uintptr_t *)g == vt_eeug_heal_unit; }   // a heal (EEUGHealUnit)
// a gather goal's storage, where its citizen unloads (+0x3C; the constructor's second argument, the player's drop-off
// order's building)
internal inline ee_unit *goal_get_storage(const ee_goal *g) { return FIELD(g, of_goal_dest_x + 0x1C, ee_unit *); }
// the player's drop-off order for one citizen, as the group's plan gives it (0x5DD463, case 0xFAB) to a loaded citizen
// that keeps its gathering: its resource let go, on its way to the storage - its goal's, else the one its type finds
// (the AI's assignment leaves a new goal without one until the citizen is full) -, its type told (vf29); it unloads
// there and goes back to its resource. 0: not done (no load, no gathering, no drop site that takes the load)
internal inline int unit_drop_off(ee_unit *u) {
    ee_goal *g = unit_get_goal(u);
    ee_unit_type *td = unit_get_type_data(u);
    if (!g || !td || !goal_is_gather(g) || unit_get_amount(u) <= 0) return 0;
    ee_unit *st = citizen_find_storage(td, u, 0);
    if (!st || unit_get_hp(st) <= 0) return 0;
    if (st != goal_get_storage(g)) eeug_gather_store_at((eeug_gather *)g, st);
    unit_set_gathered(u, NULL);
    unit_set_state(u, (int)value_unit_state_to_storage);
    unit_type_goal_assigned(td, u);
    return 1;
}
// a garrison order with units still to come in (its holder keeps an order whose last unit is in, unless that filled it)
internal inline int goal_garrison_waits(const ee_goal *g) {
    return goal_is_garrison(g) && garrison_goal_get_pending_first((const ee_garrison_goal *)g) != garrison_goal_get_pending_last((const ee_garrison_goal *)g);
}
// whether u is one of those still to come in for the garrison order g (one taking another order leaves the list)
internal inline int goal_garrison_awaits(const ee_goal *g, const ee_unit *u) {
    if (!g || !goal_is_garrison(g)) return 0;
    ee_unit **p = garrison_goal_get_pending_first((const ee_garrison_goal *)g), **e = garrison_goal_get_pending_last((const ee_garrison_goal *)g);
    while (p && p < e && *p != u) p++;
    return p && p < e;
}
// the memory of a goal the game may free (game_new of its size), then made with its _init
internal inline void *goal_build_alloc(void) { return game_new(value_goal_size_goal_build); }
internal inline void *goal_attack_alloc(void) { return game_new(value_goal_size_goal_attack); }
internal inline void *goal_cast_alloc(void) { return game_new(value_goal_size_goal_cast); }
// whether caster may cast the power of calamity number cal at the tile x, y - on target, a unit there or 0 - now: 0
// yes (the power's own check, as the right-click's order asks it with the unit clicked; 2: under an enemy Temple's
// protection), -1 unknown power
internal inline int calamity_check(int cal, ee_unit *caster, ee_unit *target, int x, int y) {
    if (!goal_get_calamities()) ((void (*)(void))data_goal_fn_calamities_make)();
    ee_calamity_mgr *m = goal_get_calamities();
    if (!m || cal < 0) return -1;
    ee_calamity **b = calamity_mgr_get_begin(m), **e = calamity_mgr_get_end(m);
    if (!b || e - b <= cal || !b[cal]) return -1;
    float pos[3] = { 0, 0, 0 };
    return ((int (__thiscall *)(void *, void *, float *, int, int, int, void *))(*(void ***)b[cal])[value_goal_slot_calamity_check])(b[cal], caster, pos, x, y, 1, target);
}
// a power's cost by its calamity number (tech data's calamity), -1 unknown (the powers are made at the first ask, as the game's first cast makes them)
internal inline int calamity_cost(int cal) {
    if (!goal_get_calamities()) ((void (*)(void))data_goal_fn_calamities_make)();
    ee_calamity_mgr *m = goal_get_calamities();
    if (!m || cal < 0) return -1;
    ee_calamity **b = calamity_mgr_get_begin(m), **e = calamity_mgr_get_end(m);
    if (!b || e - b <= cal || !b[cal]) return -1;
    return calamity_get_cost(b[cal]);
}
internal inline void *goal_load_alloc(void) { return game_new(value_goal_size_goal_load); }
internal inline void *goal_garrison_alloc(void) { return game_new(value_goal_size_goal_garrison); }
internal inline void *goal_unload_alloc(void) { return game_new(value_goal_size_goal_unload); }
internal inline void *goal_move_alloc(void) { return game_new(value_goal_size_goal_move); }
// a load goal's part the units walk into (the goal's vtable)
internal inline ee_goal *goal_part(ee_goal *goal) { return ((ee_goal *(__thiscall *)(void *))(*(void ***)goal)[value_goal_slot_goal_part])(goal); }
// a load goal's passenger u no longer awaited - the game's own when a passenger takes another order: only if u is in
// nothing (+0x1D8) and the holder's goal is a load goal, then u leaves that goal's pending passengers (if there)
// u into a load goal under way: one more pending passenger (if not there yet), as the player's load command adds to it
internal inline void goal_drop_passenger(ee_goal *goal, ee_unit *u) { ((void (__thiscall *)(void *, void *))(*(void ***)goal)[value_goal_slot_goal_drop])(goal, u); }
// may the goal be handed to the unit (the original of attack.c's hook_goal_cast)
// a goal set's answer for the unit (the original of landing.c's hook)

// HOOKS
// a group move's location goal for each unit at its slot (the group's dispatch, after units and slots are paired:
// groupmove.c); pt the caller's copy of the slot's point, the rest passed on as they are
internal inline void *goal_move_at(ee_goal *g, float *pt, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f) {
    return fn_goal_move_at_game(g, pt, a, b, c, d, e, f);
}
// the unload goal's construction (landing.c)
// the goal set's read of a unit's goal object (6 bytes: mov ecx, [esi+0x1E8]) -> call thunk; nop
internal inline int patch_goalset_read(thunk_fn thunk) {
    static const uint8_t want[6] = { 0x8B, 0x8E, 0xE8, 0x01, 0x00, 0x00 };
    uint8_t *p = (uint8_t *)data_goal_at_goal_set_read;
    DWORD old;
    if (memcmp(p, want, 6) || !VirtualProtect(p, 6, PAGE_EXECUTE_READWRITE, &old)) return 0;
    p[0] = 0xE8; *(int32_t *)(p + 1) = (int32_t)((uintptr_t)thunk - (data_goal_at_goal_set_read + 5)); p[5] = 0x90;
    VirtualProtect(p, 6, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 6);
    return 1;
}
