// UNITS BEFORE BUILDINGS (`units_first`): a unit that picked a building by itself turns on an enemy unit that comes
// near, between its shots. The unit scripts search for a target only when idle (generic attack.tai: Idle's
// CanISeeEnemy - the scan 0x61AC11 through the search unit_functions.find_target); once a unit attacks
// (FaceEnemyUnit, AttackEnemyUnit, WaitForReload) it keeps its target until that dies or goes out of sight, so a unit
// whose first look found a building shot at it while the enemy's soldiers walked up and shot it (the player
// 2026-10-28, P6's tanks at their town: "they just attack the first thing they see - once they looked at a building
// they keep shooting at that"). Running that search again doesn't help: it rates a building beside the unit (in range,
// near) above a soldier a few tiles off - on a copy of the player's save 6438 looks found a unit 13 times. So the
// unit's own rule: every UF_EVERY ms at the safe point, a unit waiting to reload or turning to its target whose attack
// goal is its own (goal +0x1C 0: not an order - a player's click or the AI's order is never changed) and aimed at a
// building takes the nearest enemy unit within its range + UF_REACH tiles that its player sees and its weapon can hurt
// (the to-hit table's bonus above 0, as the search asks) - in the same goal (unit_functions.attack_retarget, the game's
// own: the target swapped, CheckRange as after an order; an attack-move under the goal stays). Every unit of every
// player alike: the same on every PC. Measured on that save (638-672 min, exact runs): 70 turns in 2438 looks; P6
// killed 185 and lost 229 (off: 177, 209) - the player's defenders turn as well -, with attack_commit 189 / 169 (commit
// alone 224 / 133). Off until a map that sets an attack against defenders among their buildings shows it.

#define UF_EVERY 500
#define UF_REACH 4
#define UF_STATE_WAIT_RELOAD 2021   // WaitForReload
#define UF_STATE_FACE 2012          // FaceEnemyUnit
#define UF_STATE_IDLE 5000

internal int g_uf_on;
internal unsigned g_uf_looked, g_uf_switched;   // `units_first` lines: building attackers looked at, targets changed

internal int uf_building(ee_unit *u) {
    ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
    if (!td) return 0;
    return class_is_structure(unit_type_get_class_id(td));
}
// a unit worth turning on: one that walks, sails or hovers (not aircraft passing over, shots, animals, resources)
internal int uf_unit(ee_unit_type *td) {
    switch (unit_type_get_class_id(td)) {
    case CLS_LAND: case CLS_LAND_CITIZEN: case CLS_LAND_PRIEST: case CLS_LAND_TRANSPORT: case CLS_LAND_MILITARY_HERO: case CLS_NAVAL:
    case CLS_NAVAL_TRANSPORT: case CLS_NAVAL_CITIZEN: case CLS_SUBMERGED_NAVAL: case CLS_HELICOPTER: case CLS_HELICOPTER_TRANSPORT:
    case CLS_HELICOPTER_PRIEST: return 1;
    default: return 0;
    }
}
internal int uf_seen(ee_unit *u, unsigned pi) {
    ee_unit_vis *v = unit_get_vis(u);
    uint16_t *vis = v ? unit_vis_get_seen(v) : NULL;
    return vis && pi < PLAYER_SLOTS && sight_count(vis[pi]) != 0;
}
// the nearest enemy unit u can hurt within its range + reach tiles that its player sees, NULL none
internal ee_unit *uf_pick(ee_unit *u, int reach) {
    ee_player *pl = unit_get_owner(u);
    ee_unit_type *td = unit_get_type_data(u);
    ee_unit_stats *st = unit_get_stats(u);
    if (!pl || !td) return NULL;
    unsigned pi = (unsigned)player_get_index(pl);
    float r = (st ? unit_stats_get_range(st) : unit_type_get_range(td)) + (float)reach;
    ivec2 p = unit_get_tile(u);
    ee_unit *best = NULL;
    long bd = 0;
    for (struct grid_it it = grid_it_box(p.x, p.y, (int)r + 1, 1); grid_it_next(&it); ) {
        ee_unit *e = it.u;
        ee_player *o = unit_get_owner(e);
        if (!it.td || !uf_unit(it.td) || !unit_alive(e) || !unit_on_map(e) || !is_enemy(pl, o)) continue;
        long d = ivec2_dist2(unit_get_tile(e), p);
        if ((float)d > r * r || (best && d >= bd) || !uf_seen(e, pi) || attack_bonus(td, it.td, (int)pi, player_get_index(o)) <= 0.0f) continue;
        best = e; bd = d;
    }
    return best;
}

// the safe point (control.c's hook_sim_receive)
internal void units_first_tick(void) {
    static uint32_t last;
    uint32_t now = game_time();
    if (!g_uf_on || !game_map()) return;
    if (now < last) last = 0;   // a new game
    if (last && now - last < UF_EVERY) return;
    last = now ? now : 1;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        unsigned st = unit_ai_state_id(u);
        if (st != UF_STATE_WAIT_RELOAD && st != UF_STATE_FACE) continue;
        ee_goal *g = unit_get_goal(u);
        if (!g || !goal_is_attack(g) || goal_get_ordered(g) || !unit_alive(u) || !uf_building(goal_get_target(g))) continue;
        g_uf_looked++;
        ee_unit *t = uf_pick(u, UF_REACH);
        if (!t) continue;
        attack_retarget(u, g, t);
        g_uf_switched++;
    }
    static uint32_t logged;
    if (g_log && (now < logged || now - logged >= 60000)) {
        logged = now;
        fprintf(g_log, "# units_first: at %.1f min: %u looks at a building's attackers, %u turned on a unit\n", now / 60000.0,
                g_uf_looked, g_uf_switched);
    }
}

// ANSWERING FIRE (`answer_fire`): an idle soldier shot by an enemy beyond its reply range goes for it. The
// script enters UnderAttack (generic attack.tai) only from Idle and retaliates only when the attacker is within its
// retaliation range (IsAttackerInRetaliationRange) - else ReacquireGoal, back to Idle: a unit shot from further off
// stands and dies. Seen in the player's game (2026-10-28, setup3): P6's Leopard tanks (range 6) waiting at their wave's
// leg point south of the player's fort, shot to wrecks one by one by heavy mortars and snipers out of their reach. So
// every UF_EVERY ms at the safe point: a fighting unit (not a citizen, priest or transport) Idle without a goal that an
// enemy's attack goal aims at - alive on the map within AF_REACH tiles, seen by its player, one its weapon can hurt and
// on its own land or water area - gets an attack goal on that enemy (the unit's own attacker field +0x1DC doesn't
// last: UnderAttack's conditions clear it, 0x5F1214, in the step it turns the attack down) - its own (ordered 0, as
// the scan's: units_first and the next scan may change it), so an order never waits behind it. 1: every player's units
// alike, 2: the computer players' only. Measured on a copy of that save (674-700 min, exact runs): P6 killed 60 and lost
// 107 off; 1: 28 / 98 (339 sent), 2: 30 / 96 (233 sent) - the tanks that charge the mortars die all the same and no
// longer kill what came near them. Off. (attack_commit there: 216 / 135.)
#define AF_REACH 24

internal int g_af_on;
internal unsigned g_af_looked, g_af_sent;   // `answer_fire` lines: idle units under fire, sent at their attacker

internal int af_fighter(ee_unit_type *td) {
    switch (unit_type_get_class_id(td)) {
    case CLS_LAND: case CLS_LAND_MILITARY_HERO: case CLS_NAVAL: case CLS_SUBMERGED_NAVAL: case CLS_HELICOPTER: return unit_type_get_attack(td) > 0;
    default: return 0;
    }
}
// u and its attacker e on one connected area (land units on land, ships on water; helicopters fly)
internal int af_reachable(ee_unit *u, ee_unit_type *td, ee_unit *e) {
    int cls = unit_type_get_class_id(td), kind = cls == CLS_LAND || cls == CLS_LAND_MILITARY_HERO ? 2 : cls == CLS_HELICOPTER ? 0 : 1;
    if (!kind) return 1;
    unsigned short a = map_area(unit_get_tile(u), kind);
    return a && a == map_area(unit_get_tile(e), kind);
}

internal void answer_fire_tick(void) {
    static uint32_t last;
    uint32_t now = game_time();
    if (!g_af_on || !game_map()) return;
    if (now < last) last = 0;   // a new game
    if (last && now - last < UF_EVERY) return;
    last = now ? now : 1;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *e = it.u;
        ee_goal *eg = unit_get_goal(e);
        ee_unit *u = eg && goal_is_attack(eg) ? goal_get_target(eg) : NULL;
        ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
        if (!td || unit_ai_state_id(u) != UF_STATE_IDLE || unit_get_goal(u) || !unit_alive(u) || !af_fighter(td) || !it.td) continue;
        ee_player *pl = unit_get_owner(u), *o = unit_get_owner(e);
        if (!pl || !unit_alive(e) || !unit_on_map(e) || !is_enemy(pl, o) || (g_af_on == 2 && player_is_human(pl))) continue;
        g_af_looked++;
        unsigned pi = (unsigned)player_get_index(pl);
        if (ivec2_dist2(unit_get_tile(e), unit_get_tile(u)) > AF_REACH * AF_REACH || !uf_seen(e, pi)
            || attack_bonus(td, it.td, (int)pi, player_get_index(o)) <= 0.0f || !af_reachable(u, td, e)) continue;
        void *mem = goal_attack_alloc();
        ee_goal *g = mem ? goal_attack_init(mem, u, e) : NULL;
        if (!g) continue;
        goal_set_ordered(g, 0);
        unit_assign_goal(u, g, 0, 0);
        unit_set_state(u, 0x1F40);   // PrepareToMove, as every order
        unit_type_goal_assigned(td, u);
        g_af_sent++;
    }
    static uint32_t logged;
    if (g_log && (now < logged || now - logged >= 60000)) {
        logged = now;
        fprintf(g_log, "# answer_fire: at %.1f min: %u idle units under fire, %u sent at their attacker\n", now / 60000.0,
                g_af_looked, g_af_sent);
    }
}

// NEAREST FIRST (`nearest_first`; the player 2026-12-07: "its a general problem, units fixate on a single unit and walk
// straigh trough the enemy lines to hunt it down instead of engaging the enemies near it"): a unit that picked an enemy
// unit by itself walks after it as long as it sees it (generic attack.tai: CheckRange -> ShouldIFollowEnemyUnit with
// CanIMoveFreely, the stance's pursuit), and looks at nothing else on the way - UnderAttack answers an attacker only
// while it is idle or shooting a defenceless building. So every UF_EVERY ms at the safe point: a fighting unit (not a
// citizen, priest or transport) whose attack goal is its own (goal +0x1C 0: a click's or an AI's order is never
// changed) and aimed at a unit beyond its range + NF_REACH takes the nearest enemy unit within that reach that its player
// sees and its weapon can hurt, when there is one nearer than its target - in the same goal (attack_retarget, as
// units_first). 1: every player's units, 2: the computer players' only. Tests: [autotest] nearest_first_players (the
// players' numbers apart by +, e.g. 2+3) - only those players' units, for a comparison in one game.
// MEASURED 2026-12-07 on his save zz_siege (minute 99.5 to 131, P3 attacking P2's towns, 6 games each; the value of
// what each side killed and lost): nobody - P2 killed 24.0k / lost 28.1k, P3 28.2k / 24.0k; P2's units only - P2 29.2k
// / 27.2k; P3's only - P3 26.4k / 19.5k: whichever side has it trades better (P2 +22% killed for the same losses, P3
// -19% lost); 100-400 turns a game. On for every player's units.
#define NF_REACH 2

internal int g_nf_on;
internal player_set g_nf_mask = ((player_set)1 << PLAYER_SLOTS) - 1;
internal unsigned g_nf_looked, g_nf_switched;   // `nearest_first` lines: units walking after their pick looked at, turned on a nearer one

internal void nearest_first_tick(void) {
    static uint32_t last;
    uint32_t now = game_time();
    if (!g_nf_on || !game_map()) return;
    if (now < last) last = 0;   // a new game
    if (last && now - last < UF_EVERY) return;
    last = now ? now : 1;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_goal *g = unit_get_goal(u);
        if (!g || !it.td || !goal_is_attack(g) || goal_get_ordered(g) || !af_fighter(it.td) || !unit_alive(u) || !unit_on_map(u)) continue;
        ee_unit *t = goal_get_target(g);
        ee_unit_type *tt = t ? unit_get_type_data(t) : NULL;
        if (!tt || !uf_unit(tt) || !unit_alive(t)) continue;   // a building: units_first's
        ee_player *pl = unit_get_owner(u);
        int pi = pl ? player_get_index(pl) : 0;
        if (pi <= 0 || pi > PLAYERS_MAX || !(g_nf_mask >> pi & 1) || (g_nf_on == 2 && player_is_human(pl))) continue;
        ee_unit_stats *st = unit_get_stats(u);
        float r = (st ? unit_stats_get_range(st) : unit_type_get_range(it.td)) + NF_REACH;
        ivec2 p = unit_get_tile(u);
        long dt = ivec2_dist2(unit_get_tile(t), p);
        if ((float)dt <= r * r) continue;   // at it, or nearly
        g_nf_looked++;
        ee_unit *e = uf_pick(u, NF_REACH);
        if (!e || e == t || ivec2_dist2(unit_get_tile(e), p) >= dt) continue;
        attack_retarget(u, g, e);
        g_nf_switched++;
    }
    static uint32_t logged;
    if (g_log && (now < logged || now - logged >= 60000)) {
        logged = now;
        fprintf(g_log, "# nearest_first: at %.1f min: %u looks at units walking after their pick, %u turned on a nearer one\n", now / 60000.0,
                g_nf_looked, g_nf_switched);
    }
}

internal void units_first_new_game(void) { g_uf_looked = g_uf_switched = g_af_looked = g_af_sent = g_nf_looked = g_nf_switched = 0; }

internal void units_first_install(void) {
    g_uf_on = g_set.units_first;
    g_af_on = g_set.answer_fire;
    g_nf_on = g_set.nearest_first;
    if (g_autotest) {   // NEAREST FIRST: only these players' units
        char vp[32];
        os_ini_get("autotest", "nearest_first_players", "", vp, sizeof vp, g_ini);
        if (vp[0]) g_nf_mask = 0;
        const char *bad;
        g_nf_mask |= player_list(vp, &bad);
        if (bad && g_log) fprintf(g_log, "# units_first: nearest_first_players=%s - \"%s\" is no player number (players apart by +: 2+3)\n", vp, bad);
    }
    if (g_log) fprintf(g_log, "# units_first: %d, answer_fire %d, nearest_first %d (players %05x)\n", g_uf_on, g_af_on, g_nf_on, g_nf_mask);
}
