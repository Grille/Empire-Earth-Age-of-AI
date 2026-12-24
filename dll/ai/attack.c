// Attack routing: armies avoid known enemy defences instead of marching through them.
//
// The game plans an attack group's march (EECPASGLand::vf94 0x44BC57 -> path request 0x4A15E7) on a graph
// of path sectors. The cost of each step is EEAIGPGModifierLandAttackSubGroupRoutePlanner::vf1 0x4141E8
// (vtable 0x825CC4, slot 1): 10/14 per step + 750/3750 for owned territory + 1.85 x the target player's
// influence in the step's 9x9-tile cell (EEInfluenceTable [0x918E20], per player the sum of the units'
// type data +0x540). A guard tower counts 175 there, a house 90, so a tower line is just "more base" and
// the route goes straight through it. We add a penalty for every step inside the range of an enemy
// defence building this AI has seen (fair: only what the player could know), so routes go around.
//
// Units: 3-tile grid [[0x9183BC]+0x181724] (+4 cells of 16 bytes {?, begin, end, cap} holding EEUnit*,
//   +8 cell size, +0x10/+0x14 cells per axis). EEUnit: +0x18 owner player, +0x1C/+0x20 tile x/y,
//   +0x2C type data, +0x34 live stats (+0x9C range, +0xD8 attack; floats), +0x14 -> +0xC uint16 per player:
//   low byte != 0 = seen by that player (0x404A8A "explored").
// Type data: +0x4B4 class_id (CLS_BUILDING, CLS_FORTRESS), +0x4B8 type id, +0x420 range, +0x510 attack,
//   +0x55C hit points.

struct defence { int x, y, owner; float range, attack; int type; ee_unit *u; };
internal struct {
    struct defence *d;
    int n;
    uint32_t refreshed;
} g_threat[PLAYER_SLOTS];

internal int g_avoid_weight = 2000;     // route cost per tower covering a step (a step costs 10-14)
internal int g_avoid_margin = 6;        // tiles added to the tower's range


// What player pl knows of unit u. The count (u +0x14 -> +0xC, per player slot) is its tile's: 0 never explored, 1
// explored, 2 and more in sight (game/api/map.c THE SIGHT COUNT). [ai_base] honest_vision (intel.c): seen = in sight, or
// a building pl has seen before (still where it was - a human remembers it on the map), the default; 0: anything on
// ground it has explored - with the whole map handed over (honest_map 0) all there is. Until 2026-12-19 the count had
// to be above the least one of its owner's units, taken for a "floor" the game gave the human's: that was the 1 of a map
// explored whole, and with honest_map a single unit on unexplored ground made it 0 - everything of that player on
// explored ground was seen from then on (Small Islands from epoch 8, minute 60: 598 of an AI's enemies' "seen", 64 in
// its sight).
internal int g_honest_vision = 1;
internal int honest_vision_on(void) { return g_honest_vision; }   // eeaimod.c rm_tick: the others' foundations unseen too
internal int intel_remembers(ee_player *pl, ee_unit *u);   // intel.c: a building pl has seen
internal void intel_soldiers(ee_player *pl, int x, int y, int r, float *hp, float *att, float *pw, int *n);   // intel.c
internal void intel_army(ee_player *pl, float *hp, float *att, float *pw, int *n);
internal uint32_t intel_looked_ago(ee_player *pl, int x, int y);
internal int intel_revealed(unsigned pi, ee_unit *u);   // intel.c: hitting one of pl's units now
internal int seen_by(ee_unit *u, ee_player *pl) {
    unsigned pi = (unsigned)player_get_index(pl);
    if (pi >= PLAYER_SLOTS || !unit_get_vis(u)) return 0;
    if (!g_honest_vision) return explored_by(u, pl) != 0;
    if (foundation_unseen(u, unit_get_type_data(u), pl)) return 0;   // another's foundation: its owner's (grid.c)
    if (unit_in_sight(u, pi) || intel_revealed(pi, u)) return 1;
    int fam = unit_type_get_class_id(unit_get_type_data(u));
    return (class_is_structure(fam)) && intel_remembers(pl, u);   // intel.c intel_kind: what stays where it was
}

// Defence building with a ground attack (AA guns and missile towers only shoot at aircraft).
internal int defence_stats(ee_unit *u, float *range, float *attack) {
    ee_unit_type *td = unit_get_type_data(u);
    if (!td) return 0;
    int fam = unit_type_get_class_id(td), type = unit_type_get_id(td);
    if (!class_is_building(fam)) return 0;
    if (type == UT(B_AA10_GUN_88MM) || type == UT(B_AA13_MISSILE_TOWER)) return 0;
    ee_unit_stats *st = unit_get_stats(u);
    float r = st ? unit_stats_get_range(st) : unit_type_get_range(td);
    float a = st ? unit_stats_get_attack(st) : (float)unit_type_get_attack(td);
    if (!(a > 0.0f) || !(r > 1.0f) || r > 30.0f) return 0;
    *range = r; *attack = a;
    return 1;
}

internal void threat_refresh(ee_player *pl, uint32_t now) {
    unsigned pi = pslot(player_get_index(pl));
    if (g_threat[pi].refreshed && now >= g_threat[pi].refreshed && now - g_threat[pi].refreshed < 5000) return;
    g_threat[pi].refreshed = now ? now : 1;
    int n = 0;
    for (struct grid_it it = grid_it_all(1); list_room(g_threat[pi].d, n + 1) && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        float r, a;
        if (!is_enemy(pl, unit_get_owner(u)) || !defence_stats(u, &r, &a) || !seen_by(u, pl)) continue;
        int x = unit_get_x(u), y = unit_get_y(u), k;
        for (k = 0; k < n; k++)                     // one defence per tile (the iterator already visits a big building once)
            if (g_threat[pi].d[k].x == x && g_threat[pi].d[k].y == y) break;
        if (k < n) continue;
        struct defence *d = &g_threat[pi].d[n++];
        d->x = x; d->y = y; d->range = r; d->attack = a;
        d->owner = unit_owner_index(u);
        d->type = unit_type_id(u);
        d->u = u;
    }
    g_threat[pi].n = n;
}

// Sum of known defences covering tile (x, y), each weighted by its attack (a guard tower = 1).
internal float threat_at(unsigned pi, ivec2 p) {
    float t = 0;
    for (int k = 0; k < g_threat[pslot(pi)].n; k++) {
        struct defence *d = &g_threat[pslot(pi)].d[k];
        float r = d->range + (float)g_avoid_margin;
        if ((float)ivec2_dist2(p, iv2(d->x, d->y)) <= r * r) t += d->attack / 50.0f;
    }
    return t;
}

typedef int (__thiscall *RouteCostFn)(void *self, int *edge, uint8_t *node);
internal struct { unsigned calls, penalised; } g_route_stats[PLAYER_SLOTS];
internal DWORD g_route_thread;

internal int __thiscall hook_route_cost(ee_route_planner *self, int *edge, ee_route_node *node) {
    int cost = route_planner_cost(self, edge, node);
    unsigned pi = pslot(route_planner_get_player_index(self));     // planner +0x48 = own player index
    ee_player *pl = is_vanilla_idx((int)pi) ? NULL : g_players[pi];   // a vanilla player: the game's cost
    if (!g_route_thread) {
        g_route_thread = os_thread_id();
        if (g_log) fprintf(g_log, "# routes: cost hook runs on thread %lu\n", (unsigned long)g_route_thread);
    }
    if (!pl || !node) return cost;
    g_route_stats[pi].calls++;
    float t = threat_at(pi, iv2(route_node_get_x(node), route_node_get_y(node)));
    if (t > 0) {
        g_route_stats[pi].penalised++;
        cost += (int)(t * (float)g_avoid_weight);
    }
    return cost;
}

// Weak spot: when the goal of a march lies inside known defences, pick instead a known enemy building near
// it that no known defence covers (the economy behind the towers, the undefended flank) - the closest to
// the group, not too far from the original goal. The subgroup's target (+0x100: +4/+8 tile, +0xC unit id
// = unit+0x60, +0x10 kind 1 = unit, +0x14 player) is switched to that building, so it attacks it on arrival.
internal int g_weak_radius = 60;        // tiles around the original goal searched for a weak spot


// Only goals at an enemy building are retargeted: the subgroup also marches to other goals (enemy armies,
// own territory to defend), which must not be diverted.
internal int building_at(ee_player *pl, const int *dest, int r) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) return 0;
    for (struct grid_it it = grid_it_box(dest[0], dest[1], r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_type_get_class_id(td) != CLS_BUILDING || is_wall(unit_type_get_id(td)) || !is_enemy(pl, unit_get_owner(u)))
            continue;
        if (ivec2_dist2(unit_get_tile(u), iv2(dest[0], dest[1])) <= r * r) return 1;
    }
    return 0;
}

internal ee_unit *find_weak_spot(ee_player *pl, unsigned pi, const int *start, const int *dest) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) return NULL;
    short home = (short)map_area(iv2(start[0], start[1]), 2);
    ee_unit *best = NULL;
    float best_score = 1e30f;
    int r = g_weak_radius;
    for (struct grid_it it = grid_it_box(dest[0], dest[1], r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_type_get_class_id(td) != CLS_BUILDING || is_wall(unit_type_get_id(td)) || !is_enemy(pl, unit_get_owner(u)) ||
            !seen_by(u, pl))
            continue;
        ivec2 pos = unit_get_tile(u);
        float d2 = (float)ivec2_dist2(pos, iv2(dest[0], dest[1]));
        if (d2 > (float)(r * r) || threat_at(pi, pos) > 0) continue;
        if ((short)map_area(pos, 2) != home) continue;
        float score = sqrtf((float)ivec2_dist2(pos, iv2(start[0], start[1]))) + 0.5f * sqrtf(d2);
        if (score < best_score) { best_score = score; best = u; }
    }
    return best;
}

// Breach: the route planner works on ~10-tile sectors and ignores walls, so an army marches straight to an enemy
// wall and piles up in front of it - next to the towers that guard the gap. When the straight line to the goal
// crosses a known enemy wall, the subgroup first attacks a wall segment outside known tower range, the one with
// the shortest detour along that wall (find_breach); the scorer makes that segment the units' target (walls score
// below zero otherwise). Walls are tough: without siege the breach takes long or fails.
// The owner is kept with the entry: a subgroup the game deleted (its attack over) is never read again. An entry,
// subgroup (of player pl) -> the wall tile it is to breach, is its subgroup by address, owner and id
// (attack_subgroup_get_id, never reused within a player's combat manager): a new subgroup at a deleted one's address
// took over its breach, and the heap reuses addresses differently on each PC.
internal struct { ee_attack_subgroup *sg; ee_player *pl; uint32_t sgid; int x, y; } g_breaches[64];
internal int breach_is(int k, ee_player *pl, ee_attack_subgroup *sg) {   // entry k is live subgroup sg of player pl's
    return g_breaches[k].sg == sg && g_breaches[k].pl == pl && g_breaches[k].sgid == attack_subgroup_get_id(sg);
}

internal void breach_note(ee_player *pl, ee_attack_subgroup *sg, int x, int y) {
    int free_k = -1;
    for (int k = 0; k < 64; k++) {
        if (g_breaches[k].sg && breach_is(k, pl, sg)) {
            g_breaches[k].x = x; g_breaches[k].y = y;
            if (x < 0) g_breaches[k].sg = NULL;
            return;
        }
        if (!g_breaches[k].sg && free_k < 0) free_k = k;
    }
    if (x < 0) return;
    static int next;
    if (free_k < 0) free_k = next++ & 63;   // full: overwrite one in turn (not by the subgroup's address: the heap differs between runs)
    g_breaches[free_k].sg = sg; g_breaches[free_k].pl = pl; g_breaches[free_k].sgid = attack_subgroup_get_id(sg);
    g_breaches[free_k].x = x; g_breaches[free_k].y = y;
}

// THE FORCE'S BREACH (armies.c AR_BREACH): the mod's force stands off before a defended position on its way - focus
// where the danger begins, standoff where it waits -, and the siege weapons gather at the stand-off and shell what
// holds the position (siege_tick below)
internal struct { int on; ivec2 focus, standoff; } g_ar_breach[PLAYER_SLOTS];
#define AR_BREACH_R 14             // the position: what holds it within this of the focus
// before the game deletes subgroups of player pl (diplo.c: attacks called off): forget their breaches
internal void breach_forget(ee_player *pl) {
    for (int k = 0; k < 64; k++)
        if (g_breaches[k].sg && g_breaches[k].pl == pl) g_breaches[k].sg = NULL;
}
// every AI tick: breaches of subgroups no longer in pl's attack groups (the attack ended, the subgroup was deleted -
// nothing told the table, and a phantom breach kept siege_want at 2 and the siege firing at that wall for good) or
// whose address is another subgroup's now (its id differs: asg_live found it, so reading it is safe)
internal int asg_live(ee_player *pl, ee_attack_subgroup *sg);   // forces.c
internal void breach_prune(ee_player *pl) {
    for (int k = 0; k < 64; k++)
        if (g_breaches[k].sg && g_breaches[k].pl == pl &&
            (!asg_live(pl, g_breaches[k].sg) || attack_subgroup_get_id(g_breaches[k].sg) != g_breaches[k].sgid))
            g_breaches[k].sg = NULL;
}

internal int breach_of(ee_attack_subgroup *sg, int *x, int *y) {   // sg: a live subgroup (the scorer's)
    ee_player *pl = attack_subgroup_get_player(sg);
    for (int k = 0; k < 64; k++)
        if (g_breaches[k].sg && breach_is(k, pl, sg)) { *x = g_breaches[k].x; *y = g_breaches[k].y; return 1; }
    return 0;
}

internal ee_unit *wall_at(ee_player *pl, int x, int y) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) return NULL;
    int cs = grid_get_cell_size(grid), nx = grid_get_nx(grid), ny = grid_get_ny(grid);
    ee_grid_cell *cells = grid_get_cells(grid);
    if (cs <= 0 || !cells || x < 0 || y < 0 || x / cs >= nx || y / cs >= ny) return NULL;
    ee_grid_cell *cell = grid_cell_at(cells, (x / cs) * ny + y / cs);
    for (ee_unit **b = grid_cell_get_units_begin(cell); b && b < grid_cell_get_units_end(cell); b++) {
        ee_unit *u = *b;
        ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
        if (td && unit_get_x(u) == x && unit_get_y(u) == y && is_wall(unit_type_get_id(td)) &&
            is_enemy(pl, unit_get_owner(u)) && seen_by(u, pl))
            return u;
    }
    return NULL;
}

// First known enemy wall tile on the straight line start -> dest (half-tile steps), or NULL.
internal ee_unit *wall_crossing(ee_player *pl, const int *start, const int *dest) {
    int dx = dest[0] - start[0], dy = dest[1] - start[1];
    int n = 2 * (abs(dx) > abs(dy) ? abs(dx) : abs(dy));
    for (int i = 1; i < n; i++) {
        ee_unit *w = wall_at(pl, start[0] + (dx * i + (dx >= 0 ? n / 2 : -n / 2)) / n,
                             start[1] + (dy * i + (dy >= 0 ? n / 2 : -n / 2)) / n);
        if (w) return w;
    }
    return NULL;
}

// Follows the crossed wall (8-connected wall tiles) up to 60 tiles from the crossing and takes the segment outside
// known tower range with the shortest detour start -> segment -> dest.
internal ee_unit *find_breach(ee_player *pl, unsigned pi, const int *start, const int *dest, const ee_unit *cross) {
    enum { MAXQ = 512 };
    static int qx[MAXQ], qy[MAXQ];
    int head = 0, tail = 0, cx = unit_get_x(cross), cy = unit_get_y(cross);
    qx[tail] = cx; qy[tail++] = cy;
    ee_unit *best = NULL;
    float best_score = 1e30f;
    while (head < tail) {
        int x = qx[head], y = qy[head++];
        ee_unit *u = wall_at(pl, x, y);
        if (!u) continue;
        if (!(threat_at(pi, iv2(x, y)) > 0)) {
            float ax = (float)(x - start[0]), ay = (float)(y - start[1]), bx = (float)(dest[0] - x), by = (float)(dest[1] - y);
            float score = sqrtf(ax * ax + ay * ay) + sqrtf(bx * bx + by * by);
            if (score < best_score) { best_score = score; best = u; }
        }
        for (int ddx = -1; ddx <= 1; ddx++)
            for (int ddy = -1; ddy <= 1; ddy++) {
                int nx = x + ddx, ny = y + ddy, seen = 0;
                if (ivec2_dist2(iv2(nx, ny), iv2(cx, cy)) > 60 * 60 || tail >= MAXQ) continue;
                for (int k = 0; k < tail && !seen; k++) seen = qx[k] == nx && qy[k] == ny;
                if (!seen && wall_at(pl, nx, ny)) { qx[tail] = nx; qy[tail++] = ny; }
            }
    }
    return best;
}

internal void diplo_cancel_attacks(int ai, int j);   // diplo.c
typedef void (__thiscall *AsgRouteFn)(void *self, int *start, int *dest);
// CITIZEN ATTACKS ([ai_base] citizen_attacks, default 0): an AI that trains no soldiers (short of wood: 1237 requests in
// 5 minutes, none trained) still launched its attacks on time - and the groups took citizens: 34 of them walked
// into the player's army at the target, the soldiers stayed home. A subgroup's members are records at +0x54..+0x58
// (record +0x44 = unit); at least half of them citizens: that AI's attacks on that target are called off at the next
// safe point (diplo.c, the same call as for peace: units sent home and handed back) - the citizens go back to work.
// Checked when a subgroup is routed and every 5 s over the running attacks (citizen_attack_scan): the last leg of an
// attack - from the route's end to the target building - is an order of its own (move to 101.5,98.5 beside the
// player's Town Center, all 43 of Hedda's citizens) that no route computation sees. Attack commander = player
// +0xB8C +0x48: its groups a deque at +4 (count +0x14), a group's target player +0x48, its subgroups a vector +8..+0xC
// (0x4510F2 / 0x454B90, the call-off).
internal int g_citizen_attacks;
internal void cancel_citizen_attack(int ai, int target);   // diplo.c
internal const char *g_cancel_why[PLAYER_SLOTS][PLAYER_SLOTS];   // why the next call-off (NULL: citizens) - diplo_safe_point logs it
internal void subgroup_count(ee_attack_subgroup *sg, int *n, int *cit) {   // members of an attack subgroup, citizens among them
    ee_asg_unit **b = attack_subgroup_get_units_begin(sg); ee_asg_unit **e = attack_subgroup_get_units_end(sg);
    for (ee_asg_unit **r = b; b && r < e && *n < 1000; r++) {
        ee_unit *u = *r ? asg_unit_get_unit(*r) : NULL;
        ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
        if (!td) continue;
        (*n)++;
        *cit += is_citizen_type(unit_type_get_id(td));
    }
}
internal void citizen_attack_scan(ee_player *pl, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    unsigned i = pslot(player_get_index(pl));
    if (g_citizen_attacks || (now >= last[i] && now - last[i] < 5000)) return;
    last[i] = now;
    ee_combat_mgr *cbm = player_get_combat_mgr(pl); ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    if (!cmd) return;
    uint8_t *dq = attack_cmd_groups_at(cmd);
    unsigned first = deque_front(dq), cnt = deque_count(dq);
    for (unsigned k = 0; k < cnt && k < 64; k++) {
        ee_attack_group *g = deque_at(dq, first + k);
        ee_player *target = g ? attack_group_get_target(g) : NULL;
        if (!target) continue;
        int n = 0, cit = 0;
        for (ee_attack_subgroup **s = attack_group_get_subgroups_begin(g); s && s < attack_group_get_subgroups_end(g); s++)
            if (*s) subgroup_count(*s, &n, &cit);
        if (n && cit * 2 >= n) {
            cancel_citizen_attack((int)i, pslot(player_get_index(target)));
            if (g_log) fprintf(g_log, "# attack: P%u's attack on P%d at %.1f min is %d citizens of %d - called off\n", i,
                               player_get_index(target), now / 60000.0, cit, n);
        }
    }
}
struct wv;
internal struct wv *wave_focus(ee_player *pl, unsigned pi, ee_attack_subgroup *sg, int *start, int *dest);   // stage.c
internal void wave_focus_weak(struct wv *w, ee_unit *u);
internal void __thiscall hook_asg_route(ee_attack_subgroup *self, int *start, int *dest) {
    ee_player *pl = attack_subgroup_get_player(self);
    if (is_vanilla(pl)) pl = NULL;   // the game's own route: no weak spot, breach, call-off, nor its log
    void *target = attack_subgroup_get_target(self);
    if (pl && target && !g_citizen_attacks) {
        int n = 0, cit = 0;
        subgroup_count(self, &n, &cit);
        if (n && cit * 2 >= n) {
            cancel_citizen_attack(pslot(player_get_index(pl)), pslot(player_get_index(target)));
            if (g_log) fprintf(g_log, "# attack: P%d's subgroup on P%d is %d citizens of %d - attack called off\n",
                               player_get_index(pl), player_get_index(target), cit, n);
        }
    }
    struct wv *wave = pl && start && dest ? wave_focus(pl, pslot(player_get_index(pl)), self, start, dest) : NULL;
    if (pl && start && dest) {
        unsigned pi = pslot(player_get_index(pl));
        float t = threat_at(pi, iv2(dest[0], dest[1]));
        ee_unit *u = t > 0 && building_at(pl, dest, 4) ? find_weak_spot(pl, pi, start, dest) : NULL;
        if (u) {
            ee_location *tg = attack_subgroup_target_rec_at(self);
            if (g_log)
                fprintf(g_log, "# weak spot: P%u goal %d,%d (threat %.1f, target kind %d id %d) -> type %d of P%d at %d,%d\n",
                        pi, dest[0], dest[1], t, location_get_kind(tg), location_get_unit_id(tg),
                        unit_type_id(u), unit_owner_index(u),
                        unit_get_x(u), unit_get_y(u));
            dest[0] = unit_get_x(u); dest[1] = unit_get_y(u);
            location_set_unit(tg, dest[0], dest[1], unit_get_serial(u));
            if (wave) wave_focus_weak(wave, u);   // the wave's goal now
        }
    }
    if (pl && start && dest) {
        unsigned pi = pslot(player_get_index(pl));
        ee_unit *cross = wall_crossing(pl, start, dest);
        ee_unit *w = cross ? find_breach(pl, pi, start, dest, cross) : NULL;
        breach_note(pl, self, w ? unit_get_x(w) : -1, w ? unit_get_y(w) : -1);
        if (w) {
            ee_location *tg = attack_subgroup_target_rec_at(self);
            if (g_log)
                fprintf(g_log, "# breach: P%u goal %d,%d: wall crossed at %d,%d (threat %.1f) -> attack wall at %d,%d\n",
                        pi, dest[0], dest[1], unit_get_x(cross), unit_get_y(cross),
                        threat_at(pi, unit_get_tile(cross)), unit_get_x(w), unit_get_y(w));
            dest[0] = unit_get_x(w); dest[1] = unit_get_y(w);
            location_set_unit(tg, dest[0], dest[1], unit_get_serial(w));
        }
    }
    if (g_log && pl && start && dest) {
        unsigned pi = pslot(player_get_index(pl));
        int dx = dest[0] - start[0], dy = dest[1] - start[1];
        // known defences within 4 tiles of the straight line start -> dest
        int on_line = 0;
        for (int k = 0; k < g_threat[pi].n; k++) {
            struct defence *d = &g_threat[pi].d[k];
            float len2 = (float)(dx * dx + dy * dy), u = 0;
            if (len2 > 0) u = ((d->x - start[0]) * dx + (d->y - start[1]) * dy) / len2;
            if (u < 0) u = 0; else if (u > 1) u = 1;
            float px = start[0] + u * dx - d->x, py = start[1] + u * dy - d->y;
            if (px * px + py * py <= (d->range + 2) * (d->range + 2)) on_line++;
        }
        fprintf(g_log, "# route: P%u -> P%d at %.1f min: %d,%d -> %d,%d (%.0f tiles), defences known %d, "
                "on the straight line %d, at the goal %.1f; steps costed %u, penalised %u\n",
                pi, target ? player_get_index(target) : -1, game_time() / 60000.0, start[0], start[1],
                dest[0], dest[1], sqrt((double)(dx * dx + dy * dy)), g_threat[pi].n, on_line,
                threat_at(pi, iv2(dest[0], dest[1])), g_route_stats[pi].calls, g_route_stats[pi].penalised);
        fflush(g_log);
    }
    // the target player is chosen once, at the launch (0x46F4FF): after peace or an alliance the march goes on -
    // diplo.c calls such attacks off at the next safe point (never here: it deletes this subgroup)
    int hostile = pl && target && player_get_stance(pl, pslot(player_get_index(target)));
    if (pl && target && !hostile) {
        if (g_log) fprintf(g_log, "# route: P%d marches on P%d, no enemy any more\n", player_get_index(pl), player_get_index(target));
        diplo_cancel_attacks(pslot(player_get_index(pl)), pslot(player_get_index(target)));
    }
    if (pl && hostile) persona_attack(pl, target);
    if (chat_level() && pl && start && dest) {
        unsigned pi = pslot(player_get_index(pl));
        ai_say(pl, CHAT_ROUTE, "[ai] marching on P%d at %d,%d (%.0f tiles), %d enemy defences known",
               target ? player_get_index(target) : -1, dest[0], dest[1], sqrt((double)ivec2_dist2(iv2(dest[0], dest[1]), iv2(start[0], start[1]))), g_threat[pi].n);
    }
    attack_subgroup_plan_route(self, start, dest);
}

// Leash: each unit of an attack subgroup picks its target itself (EECPAttackSubGroupUnit vf5 0x46286F -> vf4
// 0x4620DF scores every enemy the subgroup sees with vf2 0x461854, 0.0 = skip; the best one is attacked via the
// subgroup's slot 7, and while the unit has a target, rec+0x48, it counts as engaged and the march waits).
// Enemy units waiting next to their towers draw the whole army into tower range that way, however good the
// route. So for a land subgroup, an enemy inside known tower range scores 0 - not a target - unless the
// subgroup's own goal (asg+0x100 +4/+8) lies in tower range too; then the attack is meant to go in anyway.
// Unit record: +0x44 unit, +0x48 current target, +0x4C subgroup. Scorer argument: +4 the enemy unit.
internal struct { unsigned skipped, logged; } g_leash_stats[PLAYER_SLOTS];

internal unsigned g_ram_waits, g_air_skips, g_lost_skips;   // g_lost_skips: enemies in a lost fight not chosen (danger_routes)

// Enemy soldiers (no citizens, no siege) of player pl's enemies within r tiles of (x, y)?
internal int guarded(ee_player *pl, int x, int y, int r) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!pl || !grid) return 0;
    for (struct grid_it it = grid_it_box(x, y, r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_type_get_class_id(td) != CLS_LAND || !unit_alive(u) || !is_enemy(pl, unit_get_owner(u)))
            continue;
        int t = unit_type_get_id(td);
        if (ut_role(t, UTR_CITIZEN | UTR_RAM | UTR_SIEGE))
            continue;
        if (ivec2_dist2(unit_get_tile(u), iv2(x, y)) <= r * r) return 1;
    }
    return 0;
}

internal int mass_tether(ee_attack_subgroup *sg, ee_unit *me, ee_unit *enemy);   // mass.c
internal int stage_skip(ee_attack_subgroup *sg, ee_unit *me, ee_unit *enemy);    // stage.c
internal int stage_committed(ee_player *pl, ee_unit *u);                       // stage.c: in a push, nothing holds it back
typedef float (__thiscall *AsguScoreFn)(void *self, uint8_t *info);
internal float __thiscall hook_asgu_score(ee_asg_unit *self, ee_asgu_info *info) {
    float s = asg_unit_score(self, info);
    ee_attack_subgroup *sg = asg_unit_get_subgroup(self);
    ee_unit *enemy = info ? asgu_info_get_enemy(info) : NULL;
    if (!sg || !enemy || !attack_subgroup_is_land(sg) || is_vanilla(attack_subgroup_get_player(sg))) return s;
    // rams (melee, helpless against soldiers): no building while enemy soldiers guard it - they wait with the
    // army until the guards are dealt with
    ee_unit *me = asg_unit_get_unit(self);
    ee_unit_type *mtd = me ? unit_get_type_data(me) : NULL;
    if (mtd && is_ram(unit_type_get_id(mtd)) && s != 0.0f &&
        guarded(attack_subgroup_get_player(sg), unit_get_x(enemy), unit_get_y(enemy), 5)) {
        g_ram_waits++;
        return 0.0f;
    }
    // aircraft out of reach: no target. The scorer rates them like any enemy; the subgroup's members chase planes
    // circling over their own town and its march waits while any member is engaged (user's game: 25 of the player's
    // planes over P3's town kept its main force at its docks for 9+ minutes, AA tanks running after them). In reach
    // (its range + 3 tiles) they still shoot.
    ee_unit_type *etd = unit_get_type_data(enemy);
    int efam = etd ? unit_type_get_class_id(etd) : 0;
    if (s != 0.0f && me && (efam == CLS_AIRPLANE || efam == CLS_HELICOPTER || efam == CLS_HELICOPTER_TRANSPORT)) {
        ee_unit_stats *st = unit_get_stats(me);
        float r = (st ? unit_stats_get_range(st) : unit_type_get_range(mtd)) + 3.0f;
        if ((float)ivec2_dist2(unit_get_tile(enemy), unit_get_tile(me)) > r * r) {
            g_air_skips++;
            return 0.0f;
        }
    }
    // breach: the scorer rates walls below zero (never chosen while anything else is around); the subgroup's
    // breach segment and its neighbours become the best targets
    int bx, by;
    if (etd && is_wall(unit_type_get_id(etd)) && breach_of(sg, &bx, &by) &&
        abs(unit_get_x(enemy) - bx) <= 1 && abs(unit_get_y(enemy) - by) <= 1)
        return unit_get_x(enemy) == bx && unit_get_y(enemy) == by ? 1000.0f : 500.0f;
    int committed = s != 0.0f && me && stage_committed(attack_subgroup_get_player(sg), me);   // stage.c attack_commit
    if (s != 0.0f && !committed && mass_tether(sg, me, enemy)) return 0.0f;   // mass.c army_mass 16: not far from the pack
    if (s != 0.0f && !committed && stage_skip(sg, me, enemy)) return 0.0f;    // stage.c: the army waits at its staging point
    // danger_routes: no enemy in a lost fight (game/danger.c DANGER_LOST, cover.c cv_zones) beyond its own range + 2 -
    // the members ran at a standing army one by one and died (the player's save "standing army"); in reach it fights
    ee_map *map = game_map();
    const uint8_t *lz = s != 0.0f && me && map && !committed ?
                        danger_map((unsigned)player_get_index(attack_subgroup_get_player(sg)), DANGER_LOST, (int)map_get_size(map)) : NULL;
    if (lz) {
        int size = (int)map_get_size(map), ex = unit_get_x(enemy), ey = unit_get_y(enemy);
        ee_unit_stats *st = unit_get_stats(me);
        float r = (st ? unit_stats_get_range(st) : unit_type_get_range(mtd)) + 2.0f;
        if (ex >= 0 && ey >= 0 && ex < size && ey < size && lz[ey * size + ex] && (float)ivec2_dist2(unit_get_tile(enemy), unit_get_tile(me)) > r * r) {
            g_lost_skips++;
            return 0.0f;
        }
    }
    if (s == 0.0f || committed) return s;
    ee_player *pl = attack_subgroup_get_player(sg);
    if (!pl) return s;
    unsigned pi = pslot(player_get_index(pl));
    int ex = unit_get_x(enemy), ey = unit_get_y(enemy);
    float t = threat_at(pi, iv2(ex, ey));
    if (!(t > 0) || threat_at(pi, iv2(attack_subgroup_get_goal_x(sg), attack_subgroup_get_goal_y(sg))) > 0) return s;
    g_leash_stats[pi].skipped++;
    if (g_log && g_leash_stats[pi].logged < 10) {
        g_leash_stats[pi].logged++;
        ee_unit *u = asg_unit_get_unit(self);
        fprintf(g_log, "# leash: P%u at %.1f min: unit at %d,%d skips enemy at %d,%d (threat %.1f), goal %d,%d\n",
                pi, game_time() / 60000.0, u ? unit_get_x(u) : -1, u ? unit_get_y(u) : -1,
                ex, ey, t, attack_subgroup_get_goal_x(sg), attack_subgroup_get_goal_y(sg));
        fflush(g_log);
    }
    return 0.0f;
}

// Waypoint i of the route deque at asg+0x60 (std::deque of {x, y, ?}): its {x, y} into out, NULL past the route's
// end - game/world.c's route_point, which reads the deque as its own type (OpenEE64 holds the points as longs)
internal int *route_waypoint(ee_attack_subgroup *asg, unsigned i, int *out) {
    return route_point(attack_subgroup_route_at(asg), i, out);
}

// overlay layer "routes" ([display] overlay): a subgroup's route as its player's line from waypoint to waypoint, a
// red ring at each one in reach of known defences, a ring at the goal; kept 3 game minutes or until its next route
internal void route_overlay(ee_attack_subgroup *sg) {
    static int layer = -2;
    if (layer == -2) layer = overlay_layer("routes");
    ee_player *pl = attack_subgroup_get_player(sg);
    if (!overlay_on(layer) || !pl) return;
    unsigned pi = pslot(player_get_index(pl)), n = attack_subgroup_get_waypoints(sg);
    uint32_t col = overlay_player_argb((int)pi, 200);
    overlay_begin(layer, (uintptr_t)sg, game_time(), 180000);
    vec2 prev = v2(0, 0);
    for (unsigned i = 0; i < n && i < 400; i++) {
        int wv[2], *w = route_waypoint(sg, i, wv);
        if (!w) break;
        vec2 p = v2((float)w[0] + 0.5f, (float)w[1] + 0.5f);
        if (i) overlay_line(prev, p, col, 0.25f);
        if (threat_at(pi, iv2(w[0], w[1])) > 0) overlay_circle(p, 0.8f, 0xC0FF2020, 0.2f);
        if (i + 1 == n) overlay_circle(p, 1.5f, col, 0.3f);
        prev = p;
    }
    overlay_end();
}

// overlay layer "danger": a player's danger map - in its colour, a faint fill where enemies reach (DANGER_THREATS), a
// little more where its fight is lost (DANGER_LOST), each zone's edge strong (a fill alone tinted half the map); runs
// of tiles along a row, again every 5 game seconds
internal int danger_class(const uint8_t *th, const uint8_t *lost, int size, int x, int y) {
    if (x < 0 || y < 0 || x >= size || y >= size) return 0;
    return (lost && lost[y * size + x]) ? 2 : (th && th[y * size + x]) ? 1 : 0;
}
internal void danger_overlay(unsigned pi, uint32_t now) {
    static int layer = -2;
    static uint32_t drawn[PLAYER_SLOTS];
    if (layer == -2) layer = overlay_layer("danger");
    ee_map *map = game_map();
    if (!overlay_on(layer) || !map || pi >= PLAYER_SLOTS || (drawn[pi] && now - drawn[pi] < 5000)) return;
    drawn[pi] = now;
    int size = (int)map_get_size(map);
    const uint8_t *th = danger_map(pi, DANGER_THREATS, size), *lost = danger_map(pi, DANGER_LOST, size);
    overlay_begin(layer, pi, now, 30000);
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; ) {
            int k = danger_class(th, lost, size, x, y), e = x + 1;
            if (!k) { x++; continue; }
            while (e < size && danger_class(th, lost, size, e, y) == k) e++;
            overlay_tiles(iv2(x, y), e - x, overlay_player_argb((int)pi, k == 2 ? 40 : 18));
            for (int t = x; t < e; t++)   // the edge: a neighbour of a lower class
                if (danger_class(th, lost, size, t - 1, y) < k || danger_class(th, lost, size, t + 1, y) < k ||
                    danger_class(th, lost, size, t, y - 1) < k || danger_class(th, lost, size, t, y + 1) < k)
                    overlay_tiles(iv2(t, y), 1, overlay_player_argb((int)pi, k == 2 ? 150 : 90));
            x = e;
        }
    overlay_end();
}

typedef void (__thiscall *AsgFn)(void *self);
internal void __thiscall hook_asg_route_done(ee_attack_subgroup *self) {
    ee_player *pl = attack_subgroup_get_player(self);
    if (g_log && pl) {
        unsigned pi = pslot(player_get_index(pl)), n = attack_subgroup_get_waypoints(self), hot = 0;
        char buf[600]; int len = 0;
        for (unsigned i = 0; i < n && i < 400; i++) {
            int wv[2], *w = route_waypoint(self, i, wv);
            if (!w) break;
            int h = threat_at(pi, iv2(w[0], w[1])) > 0;
            hot += h;
            if (len < (int)sizeof buf - 24) len += sprintf(buf + len, " %d,%d%s", w[0], w[1], h ? "!" : "");
        }
        fprintf(g_log, "# route done: P%u %u waypoints, %u in reach of known defences:%s\n", pi, n, hot, buf);
        fflush(g_log);
    }
    route_overlay(self);
    attack_subgroup_route_done(self);
}

// Soldiers (not buildings, walls, citizens) of a player, from the unit grid.
internal int army_size(ee_player *pl) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) return -1;
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_owner(u) != pl) continue;
        // units only sit in the cell of their position
        if (is_army_family(unit_type_get_class_id(td))) n++;
    }
    return n;
}

// Siege like a player: the AI never sends its siege weapons into its attacks (they stay at home). Every 2 s each
// AI picks a siege target - the nearest known enemy defence its siege outranges, or a wall segment one of its
// subgroups is to breach - and a firing position at (siege range - 0.7) from it, on the side facing the siege,
// where no other known defence reaches. The siege moves there and attacks; idle soldiers (1.5 per siege
// weapon, at least 4) guard the firing position instead of charging in.
// Orders are given like the subgroup's (EECPAttackSubGroup::vf57 0x45CBEA): unit 0x5F05BD(goal, append, 0),
// 0x5EFCF0(state: 0x1F40 PrepareToMove), typedata slot 29 (unit). Goals: EEUGAttackUnit (new 0x40, ctor 0x60AD45(attacker, target,
// 1)), EEUGLocation (new 0x38, ctor 0x614CE6(float xy[2], 1, 1, 0, 0.0, 0, 0); +0x20/+0x24 = xy).
internal struct {
    int tx, ty, ttype, px, py; uint32_t last; unsigned logged;
    int wave;                    // a wave is out: newcomers wait at the gathering point
    int prev_id[24], nprev;      // the siege weapons' serials at the last look (losses: those gone; by serial, as an
                                 // address of a dead one is reused by a new unit differently on each PC)
    uint32_t loss_t[3];          // the last 3 losses; all within 10 min: training paused
    uint32_t pause_until, seen_t;
    unsigned waves, lost, pauses, held, logged_min;
} g_siege_st[PLAYER_SLOTS];


internal ee_unit *unit_at(int x, int y, int type) {
    if (x < 0 || y < 0) return NULL;
    for (struct grid_it it = grid_it_box(x, y, 0, 1); grid_it_next(&it); ) {   // the one cell of x, y
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (td && unit_get_x(u) == x && unit_get_y(u) == y && unit_type_get_id(td) == type && unit_alive(u))
            return u;
    }
    return NULL;
}

// 0 = refused (dead, off the map, or +0x33B): the goal is deleted then (its vf0, as the game's callers do) - the
// caller must not touch it any more (a load goal: no parts from it)
internal int tn_garrison(unsigned idx, ee_unit *u);   // towns.c: a soldier of a town's garrison (towns fort)
internal int g_sg_order;   // set around the orders of those a held unit belongs to (towns.c a garrison, armies.c)
internal int unit_goal(ee_unit *u, ee_goal *goal, int append, unsigned state) {
    if (!goal) return 0;
    ee_player *uo = unit_get_owner(u);
    // a town's garrison takes orders from its town only (as the shore guns did until 2026-11-30, the player: "in a line
    // beside a hospital in hold position mode, they should not try to chase or get attack commands")
    if (!unit_alive(u) || !unit_on_map(u) || ((char)unit_get_frozen(u)) || pc_held(u) ||   // pc_held: the player's order stands (messages.c)
        (!g_sg_order && uo && tn_garrison(pslot(player_get_index(uo)), u))) {
        OBJ_DELETE(goal);
        return 0;
    }
    unit_assign_goal(u, goal, append, 0);
    unit_set_state(u, state);
    ee_unit_type *td = unit_get_type_data(u);
    unit_type_goal_assigned(td, u);
    return 1;
}

// Art of Conquest's constructor takes a fourth argument, a byte it keeps at the goal's new +0x40: 0 as the AI's own
// calls pass it
// NO IMPOSSIBLE ORDERS (the player 2026-11-16: "our unit targeting is a bit fucked, units attack airplanes, figheter
// planes attack ground units, a priest just converted an animal from nature, i saw helicopters attack fish... none of
// this should even be possible"): every attack order of the mod's goes through here, so here it is refused - a target
// of its own side (not an enemy), of nature's (player 0: animals, fish) but for a land animal a citizen or soldier on
// foot turns on (the first test: citizens against the elephants and hippos that went for them), and one the
// attacker's weapon cannot hit by the game's own table (attack_bonus 0: ground soldiers at aircraft, fighters at ground
// units, anti-air at a howitzer). A priest's or prophet's "attack" converts: for them an enemy player's unit only.
// "# no impossible orders:" names the first callers refused.
// NO CONVERSION THE GAME REFUSES (the player 2026-11-24, a player's report: "the ai's priests converted units in the
// influence area of his universities"): the game tests a conversion (priest_can_convert: a University's protection,
// the techs for priests and buildings, the priest's power ...) only before its own orders, never when the goal is
// given or the unit changes hands - a priest's order of the mod's goes through that test too
internal unsigned g_ga_refused;
internal int ga_converts(ee_unit *u) {   // a priest's: its attack a conversion by the game's test (a prophet's casts are calamity goals)
    ee_unit_type *td = unit_get_type_data(u);
    int c = td ? unit_type_get_class_id(td) : -1;
    return (c == CLS_LAND_PRIEST || c == CLS_HELICOPTER_PRIEST || c == CLS_BUILDING_PRIEST) && unit_type_get_id(td) != UT(PROPHET);
}
internal int ga_possible(ee_unit *u, ee_unit *target) {
    if (!u || !target) return 0;
    ee_player *uo = unit_get_owner(u), *to = unit_get_owner(target);
    ee_unit_type *atd = unit_get_type_data(u), *ttd = unit_get_type_data(target);
    if (!uo || !to || !atd || !ttd) return 0;
    int af = unit_type_get_class_id(atd), tf = unit_type_get_class_id(ttd), holy = af == CLS_LAND_PRIEST || af == CLS_HELICOPTER_PRIEST || af == CLS_BUILDING_PRIEST || unit_type_get_id(atd) == UT(PROPHET);
    if (player_get_index(to) <= 0) {   // nature's: a land animal, by one on foot
        if (holy || (af != CLS_LAND && af != CLS_LAND_CITIZEN && af != CLS_LAND_MILITARY_HERO) || tf == CLS_SEA_ANIMAL || tf == CLS_AIR_ANIMAL) return 0;
    } else if (!is_enemy(uo, to)) return 0;
    if (holy) return !ga_converts(u) || priest_can_convert(u, target, NULL);
    return attack_bonus(atd, ttd, player_get_index(uo), player_get_index(to)) > 0.0f;
}
internal ee_goal *goal_attack(ee_unit *u, ee_unit *target) {
    if (!ga_possible(u, target)) {
        if (g_log && g_ga_refused++ < 40) {
            ee_unit_type *atd = u ? unit_get_type_data(u) : NULL, *ttd = target ? unit_get_type_data(target) : NULL;
            ee_player *to = target ? unit_get_owner(target) : NULL;
            log_locked("# no impossible orders: type %d at type %d of P%d refused (caller %p)\n", atd ? unit_type_get_id(atd) : -1, ttd ? unit_type_get_id(ttd) : -1,
                       to ? player_get_index(to) : -1, __builtin_return_address(0));
        }
        return NULL;
    }
    void *mem = goal_attack_alloc();
    if (!mem) return NULL;
    return goal_attack_init(mem, u, target);
}

// a transport's (or a fortress's) load goal (EEUGLoadTransport, engine-notes.md: new(0x68), 0x61487F with the units'
// vector - sorted in place) given to holder; NULL when it could not be made or holder refused it (deleted by
// unit_goal: no parts from it). Each unit to walk in then gets goal_load_part(g) - its vf4 product.
internal ee_goal *goal_load(ee_unit *holder, ee_unit **units, int n) {
    uint8_t *vec[4] = { 0, (uint8_t *)units, (uint8_t *)(units + n), (uint8_t *)(units + n) };
    void *mem = goal_load_alloc();
    ee_goal *g = mem ? goal_load_init(mem, holder, vec) : NULL;
    return g && unit_goal(holder, g, 0, 0x1F40) ? g : NULL;
}
internal ee_goal *goal_load_part(ee_goal *g) { return goal_part(g); }
// an unload goal at x, y (EEUGUnloadTransport: new(0x40), 0x615A1F; flag 1 as the AI passes it), not given yet
internal ee_goal *goal_unload(ee_unit *holder, int x, int y, int flag) {
    void *mem = goal_unload_alloc();
    return mem ? goal_unload_init(mem, holder, x, y, flag) : NULL;
}

// A GROUP OF THE GAME'S OWN with a target, as the scenario effect "Create AI Military Group" makes one (0x5AB8BE,
// docs/triggers.md) - an EECPAttackGroup whose subgroups march, fight and fall back as the AI's own attacks do (those on
// a player, mission 1, have no target and walk legs). Mission 7 (attack the goal unit); units by serial, ones the combat
// manager calls free (0x4707D8: in no group). Task (0x34, ctor 0x441FB3): +4 location (0x47C8B7 = location 0x18, ctor
// 0x47C4E8, point at +4), target unit via 0x442246, +0x20 target player, +0x28 mission, +0x2C 2, +0x30 1. Strategy
// (0x44, ctor 0x473BC4, reset 0x473CA7): +0x3C 4 attack / 5 defend. Then cm 0x47067A(task, strategy, vector<int> ids)
// - *ok - and [cm+0x48] 0x45106C(same). The pipe's aigroup, army.c's outdated units.
internal ee_attack_group *ag_launch(ee_player *pl, const int *serials, int n, ee_unit *target, int *ok, int *nsg) {
    ee_combat_mgr *cm = player_get_combat_mgr(pl);
    ee_attack_cmd *cmd = cm ? combat_mgr_get_commander(cm) : NULL;
    *ok = 0; *nsg = 0;
    if (!cmd || n <= 0 || !target) return NULL;
#ifdef EE_MOD_NATIVE
    // OPENEE64: not yet - the task, the strategy and the id list below are the game's objects laid out by hand as the
    // 32-bit game has them (docs/openee64.md "Not yet"): no group
    static int told;
    if (!told && g_log) { told = 1; log_line("# openee64: ag_launch not yet - no group of the game's own launched\n"); }
    return NULL;
#endif
    ee_player *tpl = unit_get_owner(target);
    __attribute__((aligned(8))) uint8_t task_mem[0x40], loc_mem[0x20], strat_mem[0x50];
    ee_task *task = (ee_task *)task_mem; ee_strategy *strat = (ee_strategy *)strat_mem; ee_location *loc = (ee_location *)loc_mem;
    task_init(task);
    location_init(loc);
    strategy_init(strat);
    task_set_target(task, target);
    int pt[2] = { unit_get_x(target), unit_get_y(target) };
    point_set(loc_mem + 4, pt);
    location_set(task_location_at(task), loc);
    task_set_target_player(task, game_players()[pslot(player_get_index(tpl))]);
    task_set_unknown_28(task, 7); task_set_unknown_2c(task, 2); task_set_unknown_30(task, 1);
    strategy_reset(strat);
    strategy_set_unknown_3c(strat, 4); strategy_set_unknown_40(strat, 0);
    // vector<int> {allocator, first, last, end} with the game's heap (its dtor 0x61ABEC frees with the game's delete)
    __attribute__((aligned(8))) uint8_t vec[16] = { 0 };
    int *ids = game_new((unsigned)n * 4);
    memcpy(ids, serials, (size_t)n * 4);
    FIELD(vec, 4, int *) = ids; FIELD(vec, 8, int *) = ids + n; FIELD(vec, 0xC, int *) = ids + n;
    *ok = combat_mgr_attack_plan_ok(cm, task, strat, vec) != 0;
    ee_attack_group *g = *ok ? attack_cmd_new_group(cmd, task, strat, vec) : NULL;
    vector_free(vec);
    task_free(task);
    strategy_free(strat);
    *nsg = g && attack_group_get_subgroups_begin(g) ? (int)(attack_group_get_subgroups_end(g) - attack_group_get_subgroups_begin(g)) : 0;
    return g;
}
internal ee_goal *goal_move(float x, float y) {
    float xy[2] = { x, y };
    void *mem = goal_move_alloc();
    return mem ? goal_move_init(mem, xy) : NULL;
}

// CITIZENS AND TOWERS (no switch since 2026-11-27; it was [ai_base] avoid_towers_citizens). The game's site searches check for enemies
// only at the site itself (0x4660B9), and once a citizen gathers somewhere it walks the same way until it dies - past
// enemy towers too. With slow projectiles leading their targets (aim.c) every such trip is a loss. Danger = the site
// lies within a known enemy defence's range + 2 tiles, or the straight way from the nearest drop site to it crosses
// one (g_threat: defences this AI has seen). New sites: the searches (sites.c) refuse dangerous ones. Citizens already
// gathering at one are sent back to their drop site every 10 s (as a player would); there the assignment gives them
// new work. Also gatherers and builders with enemy soldiers within 6 tiles of their site (raiders_near) - a few
// bowmen at a raided field got every citizen sent to rebuild or farm it, one by one. Builders of any building with
// enemy soldiers within 8 tiles of it, from every list (also the idle and build lists), every 4 s: a player's army in
// the base got the AI's citizens sent into it one by one to a Capitol it was rebuilding, a tower, walls (112 citizens
// in 20 minutes). Builders of walls and towers near known enemy towers only (no soldiers there) are left alone: the
// wall manager sends them again and again.
internal int nearest_drop(ee_player *pl, ivec2 p, int food, ivec2 *out);   // sites.c
internal int tower_covers(unsigned pi, float x, float y) {
    for (int k = 0; k < g_threat[pi].n; k++) {
        struct defence *d = &g_threat[pi].d[k];
        float r = d->range + 2.0f;
        if (vec2_dist2(v2(x, y), v2((float)d->x, (float)d->y)) <= r * r) return 1;
    }
    return 0;
}
internal int route_covered(ee_player *pl, int fx, int fy, int tx, int ty) {   // fx = -10000: the site only
    if (!pl) return 0;
    unsigned pi = pslot(player_get_index(pl));
    threat_refresh(pl, game_time());
    if (!g_threat[pi].n) return 0;
    if (tower_covers(pi, (float)tx, (float)ty)) return 1;
    if (fx == -10000) return 0;
    float dx = (float)(tx - fx), dy = (float)(ty - fy);
    int n = (int)sqrtf(dx * dx + dy * dy);
    for (int t = 2; t < n; t++)   // not the first tiles: the drop site itself may be in range (towers at the base)
        if (tower_covers(pi, (float)fx + dx * (float)t / (float)n, (float)fy + dy * (float)t / (float)n)) return 1;
    return 0;
}
internal int route_danger(ee_player *pl, int fx, int fy, int tx, int ty) {
    return route_covered(pl, fx, fy, tx, ty);
}
// Raiders: enemy soldiers (land units or ships with an attack, not citizens) this AI can see within r tiles of x, y -
// or within their own range + RAID_MARGIN if that is more (up to RAID_MAX): 8 tiles kept citizens safe from clubmen,
// but in the later ages riflemen and artillery shoot from there already.
// Not the game's 0x4660B9: that reads the enemy influence, which enemy buildings make too - builders at the front were
// sent back every 10 s (166 times in 13 minutes).
#define RAID_MARGIN 3
#define RAID_MAX    15
#define RAID_FAR    27   // citizen_threats: artillery (12-14), mortars (10-11), ships (24) at their own reach
// SHIPS AT THEIR REACH (ship_reach_exact until 2026-11-29, on since; the player 2026-11-07: on the islands the
// citizens are surrounded by ships that reach deep into the island). A ship counted within its range + RAID_MARGIN in a
// square - a frigate of range 7 up to 10 tiles off, 14 at a corner: on Small Islands 4615 of 8168 citizens sent back
// in 40 long games were sent for ships alone (land units alone 1566) while ships killed a quarter of the dead
// (2026-11-07, docs/testing.md). Now a ship (and a remembered one, and its disc on the danger map) counts within
// its range + SHIP_SLACK, round; land units as before (a head-to-head on Small Islands, 10 games: level - losses
// -18 (13), citizens +10 (11) - on as the rule that is right, 2026-11-29).
#define SHIP_SLACK 1.0f
internal int ship_out_of_reach(ee_unit_type *td, float rng, int dx, int dy) {   // beyond a ship's own reach
    int fam = td ? unit_type_get_class_id(td) : 0;
    if (fam != CLS_NAVAL && fam != CLS_SUBMERGED_NAVAL) return 0;
    float r = rng + SHIP_SLACK;
    return (float)(dx * dx + dy * dy) > r * r;
}
internal int cv_mem_raider(ee_player *pl, ivec2 p, int r0, int rmax);   // cover.c threat_memory: a remembered one
internal void cv_mem_threats(ee_player *pl, unsigned pi);
// BEHIND THE WALLS (behind_walls until 2026-11-30, on since; the player 2026-11-07: a few riders passing must
// not stop the economy, and walls are what keeps them out - some units fire over one, ships don't). An enemy soldier
// in reach of a place doesn't count when it can't get at it: it can't walk there - the reach map (game/reachmap.c:
// walls, buildings, trees and water between, its own and its allies' gates open to it, an AI's shut) puts its tile and
// the place in two of its walking regions; ships never walk - and it can't shoot there: it fights hand to hand, or it
// can't fire over a wall (the type's high_arc, the stats' lob: docs/engine-notes.md "Walls and fire") and a wall
// stands on its line of fire (line_of_fire_at_game, the game's own from a tile: only objects with is_wall block it).
// A wall broken open joins the regions again (the reach map's scan, every tile within 2 s). No reach map (a map over
// 1024 tiles) or a tile off walkable land: it counts as before. A head-to-head (Continental map_size 3 from epoch 5,
// 4 AIs, 60 min, 10 games, mirrored): 5293 enemies walled out on the B side, level - soldiers +3.6 (11.3), units lost
// +10 (19), citizens +9 (19) - on as the rule asked for.
internal unsigned g_bw_out[PLAYER_SLOTS];   // enemies within reach taken for walled out (the # citizens log)
internal int walled_out(ee_player *pl, ivec2 from, ee_unit_type *td, ee_unit_stats *st, int owner, ivec2 p) {
    if (!pl || !td || owner <= 0 || owner >= RM_PLAYERS) return 0;
    if (unit_type_get_high_arc(td) || (st && unit_stats_get_lob(st))) return 0;   // fires over a wall
    int fam = unit_type_get_class_id(td);
    if (fam == CLS_LAND) {   // it walks: not to p
        int a = rm_node_region_of(owner, rm_node_near(from.x, from.y)), b = rm_node_region_of(owner, rm_node_near(p.x, p.y));
        if (a < 0 || b < 0 || a == b) return 0;
    } else if (fam != CLS_NAVAL && fam != CLS_SUBMERGED_NAVAL) return 0;
    float rng = st ? unit_stats_get_range(st) : unit_type_get_range(td);
    ee_unit *w = NULL; uint32_t sx = 0, sy = 0;
    if (rng >= 2.0f && !(line_of_fire_at_game((uint32_t)from.x, (uint32_t)from.y, (uint32_t)p.x, (uint32_t)p.y, &w, &sx, &sy) && w))
        return 0;   // a shooter with a clear line
    g_bw_out[pslot(player_get_index(pl))]++;
    return 1;
}
// behind P x y [r]: the enemy soldiers P sees within r tiles of x y (default 20) - those that can't get at it, by why
internal void cmd_behind(char *out, const char *args) {
    int p = -1, x = -1, y = -1, r = 20;
    sscanf(args, "%d %d %d %d", &p, &x, &y, &r);
    ee_player *pl = p > 0 && p < PLAYER_SLOTS ? game_player(p) : NULL;
    if (!pl || x < 0 || y < 0) { REPLY("error: behind P x y [r]\n"); return; }
    int seen = 0, out_n = 0;
    unsigned before = g_bw_out[p];
    REPLY("P%d at %d,%d (region %d for P%d):", p, x, y, rm_node_region_of(p, rm_node_near(x, y)), p);
    for (struct grid_it it = grid_it_box(x, y, r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u; ee_unit_type *td = it.td; ee_player *o = unit_get_owner(u);
        if (!td || !unit_alive(u) || unit_type_get_attack(td) <= 0 || is_citizen_type(unit_type_get_id(td))) continue;
        if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !seen_by(u, pl)) continue;
        if (abs(unit_get_x(u) - x) > r || abs(unit_get_y(u) - y) > r) continue;
        seen++;
        int oi = player_get_index(o), out1 = walled_out(pl, unit_get_tile(u), td, unit_get_stats(u), oi, iv2(x, y));
        out_n += out1;
        if (seen <= 16)
            REPLY(" [type %d P%d at %d,%d region %d: %s]", unit_type_get_id(td), oi, unit_get_x(u), unit_get_y(u),
                  rm_node_region_of(oi, rm_node_near(unit_get_x(u), unit_get_y(u))), out1 ? "walled out" : "counts");
    }
    g_bw_out[p] = before;
    REPLY(" - seen %d, walled out %d\n", seen, out_n);
}
// a soldier type raiders_scan looks at: on land or water, not a citizen, with an attack
internal int raid_type(ee_unit_type *td) {
    int fam = unit_type_get_class_id(td);
    return (fam == CLS_LAND || fam == CLS_NAVAL || fam == CLS_SUBMERGED_NAVAL) && !is_citizen_type(unit_type_get_id(td)) &&
           unit_type_get_attack(td) > 0;
}
// raiders_scan's look at one unit in its box of r: 1 a raider at p (its kind into *kinds)
internal int raid_one(ee_player *pl, ivec2 p, int r0, int r, ee_unit *u, ee_unit_type *td, int *kinds) {
    int rmax = RAID_FAR;
    if (!td || !unit_alive(u) || abs(unit_get_x(u) - p.x) > r || abs(unit_get_y(u) - p.y) > r || !raid_type(td)) return 0;
    ee_unit_stats *st = unit_get_stats(u);
    float rng = st ? unit_stats_get_range(st) : unit_type_get_range(td);
    int reach = rng > 0.0f && rng < 30.0f ? (int)(rng + 0.5f) + RAID_MARGIN : 0;
    if (reach > rmax) reach = rmax;
    if (reach < r0) reach = r0;
    if (abs(unit_get_x(u) - p.x) > reach || abs(unit_get_y(u) - p.y) > reach) return 0;
    if (ship_out_of_reach(td, rng, unit_get_x(u) - p.x, unit_get_y(u) - p.y)) return 0;
    ee_player *o = unit_get_owner(u);   // not nature (player 0: wild animals)
    if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !seen_by(u, pl) || walled_out(pl, unit_get_tile(u), td, st, player_get_index(o), p))
        return 0;
    if (kinds) *kinds |= unit_type_get_class_id(td) == CLS_LAND ? 1 : 2;
    return 1;
}
// THE TURN'S SOLDIERS (the player 2026-12-09: "the simulation slows down noticably at 1000+ units"): in his save of
// 217 minutes (6 AIs, some 7800 objects) the simulation ran at 5x in turbo, over half of it the mod's, a fifth the
// unit grid's walks - and raiders_scan's (raiders_known, site_danger_res, citizens_safety: thousands of looks a turn,
// each over every unit within 27 tiles - trees, buildings, citizens) the most after the collisions'. Within an AI's
// turn (rm_tick: raid_list_turn) nothing of anyone else moves, dies or is made, so the grid's soldiers of the other
// players are taken once, at its first look, in the grid's own order with the cell each stands listed in; a look
// then goes over those of its box's cells only, by the very tests the walk made (raid_one, the own-cell rule of
// grid_it_next): the same raiders found in the same order - the same game, and the same counts of g_bw_out. Only
// for the turn's player (its own units it may take up meanwhile are not in the list); else, and outside a turn, the
// walk.
struct raid_cand { ee_unit *u; ee_unit_type *td; int lx, ly; };   // a soldier and the cell it is listed in
internal struct {
    ee_player *pl;            // whose turn: NULL outside one
    int built, n, cap, nx, cs;
    struct raid_cand *c;      // in the grid's order: columns, rows, each cell's vector
    int *col;                 // column cx's soldiers: c[col[cx]] .. c[col[cx + 1] - 1], their rows ascending
    int colcap;
} g_rl;
// rm_tick: counted up as an AI's turn begins and as it ends - odd within one, while nothing of the others' moves, is made
// or goes, nor any tree (THE TURN'S SOLDIERS, work.c THE TURN'S TREES)
internal uint32_t g_ai_turn;
internal void raid_list_turn(ee_player *pl) { g_rl.pl = pl; g_rl.built = 0; g_ai_turn++; }   // eeaimod.c rm_tick: a turn begins (pl), ends (NULL)
internal int raid_list_build(void) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    int nx = grid ? grid_get_nx(grid) : 0, cs = grid ? grid_get_cell_size(grid) : 0;
    if (nx <= 0 || cs <= 0) return 0;
    if (g_rl.colcap < nx + 1) {
        int *c = realloc(g_rl.col, sizeof(int) * (size_t)(nx + 1));
        if (!c) return 0;
        g_rl.col = c; g_rl.colcap = nx + 1;
    }
    int n = 0, at = 0;
    for (struct grid_it it = grid_it_all(0); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (!o || o == g_rl.pl || player_get_index(o) <= 0 || !raid_type(it.td)) continue;
        if (n == g_rl.cap) {
            int cap = g_rl.cap ? g_rl.cap * 2 : 1024;
            struct raid_cand *c = realloc(g_rl.c, sizeof *c * (size_t)cap);
            if (!c) return 0;
            g_rl.c = c; g_rl.cap = cap;
        }
        while (at <= it.cx) g_rl.col[at++] = n;
        g_rl.c[n++] = (struct raid_cand){ u, it.td, it.cx, it.cy };
    }
    while (at <= nx) g_rl.col[at++] = n;
    g_rl.n = n; g_rl.nx = nx; g_rl.cs = cs; g_rl.built = 1;
    return 1;
}
// kinds: NULL - the first raider found answers; else every one looked at, *kinds bit 1 one on land, bit 2 a ship (the
// # citizens log's reasons)
internal int raiders_scan(ee_player *pl, ivec2 p, int r0, int *kinds) {
    int rmax = RAID_FAR;
    int r = r0 > rmax ? r0 : rmax;   // the search box; each unit then by its own reach
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid || !pl) return 0;
    if (pl == g_rl.pl && (g_rl.built || raid_list_build())) {   // the turn's soldiers, as the walk below meets them
        struct grid_it a = grid_it_box(p.x, p.y, r, 1);   // its cells (gx > x1: none)
        for (int cx = a.gx; cx <= a.x1 && cx < g_rl.nx; cx++)
            for (int k = g_rl.col[cx]; k < g_rl.col[cx + 1]; k++) {
                struct raid_cand *c = &g_rl.c[k];
                if (c->ly < a.y0) continue;
                if (c->ly > a.y1) break;
                int ox = unit_get_x(c->u) / g_rl.cs, oy = unit_get_y(c->u) / g_rl.cs;   // grid_it_next's once
                ox = ox < a.x0 ? a.x0 : ox > a.x1 ? a.x1 : ox;
                oy = oy < a.y0 ? a.y0 : oy > a.y1 ? a.y1 : oy;
                if (ox != cx || oy != c->ly) continue;
                if (raid_one(pl, p, r0, r, c->u, c->td, kinds) && !kinds) return 1;
            }
        return kinds && *kinds;
    }
    for (struct grid_it it = grid_it_box(p.x, p.y, r, 1); grid_it_next(&it); )
        if (raid_one(pl, p, r0, r, it.u, it.td, kinds) && !kinds) return 1;
    return kinds && *kinds;
}
internal int raiders_near(ee_player *pl, ivec2 p, int r0) { return raiders_scan(pl, p, r0, NULL); }
// raiders_near or one it remembers there (threat_memory) - only where a citizen is sent: the builders' and gatherers'
// sites, the builders' orders, the way (its first runs had it in every use - shelters, the sites of towers and drop
// sites, the defence - and read worse head-to-head, unmirrored: docs/testing.md threat_memory)
internal int raiders_known(ee_player *pl, ivec2 p, int r0) {
    return raiders_near(pl, p, r0) || cv_mem_raider(pl, p, r0, RAID_FAR);
}
// enemy soldiers on the way from x0,y0 to x1,y1 (every 4 tiles from the 5th, within 4) or within 6 of the end
internal int path_raided(ee_player *pl, int x0, int y0, int x1, int y1) {
    float dx = (float)(x1 - x0), dy = (float)(y1 - y0), l = sqrtf(dx * dx + dy * dy);
    for (float t = 5; t < l; t += 4)
        if (raiders_known(pl, iv2(x0 + (int)(dx / l * t), y0 + (int)(dy / l * t)), 4)) return 1;
    return raiders_known(pl, iv2(x1, y1), 6);
}
// path_raided on the next `ahead` tiles of the way only (a citizen on a long walk: what it walks into before the next
// look, 4 s later; its end within reach)
internal int way_raided(ee_player *pl, int x0, int y0, int x1, int y1, int ahead) {
    float dx = (float)(x1 - x0), dy = (float)(y1 - y0), l = sqrtf(dx * dx + dy * dy);
    if (l <= (float)ahead) return path_raided(pl, x0, y0, x1, y1);
    for (float t = 5; t < (float)ahead; t += 4)
        if (raiders_known(pl, iv2(x0 + (int)(dx / l * t), y0 + (int)(dy / l * t)), 4)) return 1;
    return 0;
}
// where a citizen at x,y flees while the base is overrun: the rally point if the way is clear, else 12 tiles in the
// clear direction (of 8) nearest the rally point; none clear: the rally point after all
internal void flee_point(ee_player *pl, int x, int y, float rx, float ry, float *fx, float *fy) {
    *fx = rx; *fy = ry;
    if (!path_raided(pl, x, y, (int)rx, (int)ry)) return;
    float msz = (float)map_get_size(game_map()), best = 1e9f;
    static const float dir[8][2] = { { 1, 0 }, { .7071f, .7071f }, { 0, 1 }, { -.7071f, .7071f }, { -1, 0 },
                                     { -.7071f, -.7071f }, { 0, -1 }, { .7071f, -.7071f } };
    for (int k = 0; k < 8; k++) {
        float px = (float)x + dir[k][0] * 12, py = (float)y + dir[k][1] * 12;
        if (msz > 8) {
            px = px < 3 ? 3 : px > msz - 4 ? msz - 4 : px;
            py = py < 3 ? 3 : py > msz - 4 ? msz - 4 : py;
        }
        float d = vec2_dist2(v2(px, py), v2(rx, ry));
        if (d >= best || path_raided(pl, x, y, (int)px, (int)py)) continue;
        best = d; *fx = px; *fy = py;
    }
}
// DAMAGE MEMORY (no switch since 2026-11-27, it was [ai_base] citizen_threats; the playtester: "they should just stay away from the frontline, a
// single artillery in range can kill multiple citizens in a single shot; gold and iron might be worth some risk, but
// wood can be gathered elsewhere, and farms rebuilt at a safer spot - in the WW1 save lots of citizens gather wood right
// under my artillery and my planes"). raiders_near saw land units and ships within 15 tiles only, and nothing it
// can't see: artillery shooting from the fog, aircraft. With citizen_threats: the reach up to 27 tiles (ships of
// class 10 too), and every 4 s (citizens_safety) each citizen's hit points are compared with the last look - where
// one lost some, the spot is remembered for 2 minutes. A site within 6 tiles of such spots is dangerous: food and wood
// from one (they can be had elsewhere), stone, gold and iron from 3 (worth some risk). Aircraft count only where they
// do harm, so a town they merely fly over keeps working. The searches refuse such sites too (no sent back, sent again).
// Hunters' losses don't count (the animals). tests/scenarios/shelling.eeai, bombing.eeai (10 seeds, P3 off vs on): shelling
// alive 5 vs 7 of 10, workers 7.1 vs 17.6, losses 14.3 vs 10.8, buildings lost 6.1 vs 3.9; bombing workers 42.9 vs
// 54.7, losses 25.5 vs 21.0. Idle citizens rose (bombing 2.9 vs 6.3 on average): no safe site of their resource left.
// SEEN HURTS ([ai_base] hurt_seen_short (gone 2026-11-27: always on), default 1 with raid_held - defence.c; the player: citizens keep working, a few riders
// passing through must not stop the economy for minutes): a spot where a citizen was hurt with an enemy soldier in
// sight within 6 tiles (raiders_near) counts HURT_SEEN_MS - what hurt it was seen, and while it stays its own reach
// keeps the site dangerous; what the AI can't see (artillery from the fog, aircraft) keeps the 2 minutes.
#define HURT_N 64
#define HURT_SEEN_MS 20000
internal struct { unsigned at; struct { int x, y; uint32_t t; uint8_t seen; } h[HURT_N]; } g_hurt[PLAYER_SLOTS];
internal struct { int id, hp; uint8_t on; } g_cit_hp[PLAYER_SLOTS][512];   // by the unit's serial (hurt_note)
internal unsigned g_hurt_count[PLAYER_SLOTS];
internal int hurt_live(typeof(&g_hurt[0].h[0]) r, uint32_t now, uint32_t ms) {   // a spot still counting (ms: its full time)
    return r->t && now >= r->t && now - r->t <= (r->seen ? HURT_SEEN_MS : ms);
}
internal int raiders_near(ee_player *pl, ivec2 p, int r0);
// a wild animal (nature's, player 0) within 3 tiles fights u: it fights only the citizen that hit it (the player
// 2026-11-18), so the spot is no danger to the others - a woodcutter its hunter had been before marked the trees, and
// the citizens there were sent back from them (Small Islands: 18 in a minute, the hippo's carcasses among them)
internal int hurt_by_animal(ee_unit *u) {
    for (struct grid_it it = grid_it_box(unit_get_x(u), unit_get_y(u), 3, 1); grid_it_next(&it); ) {
        ee_player *o = unit_get_owner(it.u);
        ee_goal *g = unit_get_goal(it.u);
        if (o && player_get_index(o) == 0 && unit_alive(it.u) && g && goal_is_attack(g) && goal_get_target(g) == u) return 1;
    }
    return 0;
}
internal void hurt_note(ee_player *pl, unsigned pi, ee_unit *u, uint32_t now, int mark) {   // remembers u's hit points; a loss marks its spot
    // keyed by the serial, not the address: a new citizen at a dead one's address took over its hit points, and the
    // heap reuses addresses differently on each PC (the table's filling too followed the addresses)
    int hp = unit_get_hp(u), id = unit_get_serial(u);
    unsigned h = (unsigned)id & 511;
    for (int k = 0; k < 512; k++) {
        typeof(&g_cit_hp[0][0]) e = &g_cit_hp[pi][(h + k) & 511];
        if (e->on && e->id == id) {
            if (hp < e->hp && mark && !hurt_by_animal(u)) {
                typeof(&g_hurt[0].h[0]) r = &g_hurt[pi].h[g_hurt[pi].at++ % HURT_N];
                r->x = unit_get_x(u); r->y = unit_get_y(u); r->t = now ? now : 1;
                r->seen = (uint8_t)(raiders_near(pl, iv2(r->x, r->y), 6));
                g_hurt_count[pi]++;
            }
            e->hp = hp;
            return;
        }
        if (!e->on) { e->on = 1; e->id = id; e->hp = hp; return; }
    }
    memset(g_cit_hp[pi], 0, sizeof g_cit_hp[pi]);   // full (dead citizens' entries): start over
}
internal int hurt_near(unsigned pi, int x, int y) {   // citizens hurt within 6 tiles in the last 2 minutes
    uint32_t now = game_time();
    int n = 0;
    for (int k = 0; k < HURT_N; k++) {
        typeof(&g_hurt[0].h[0]) r = &g_hurt[pi].h[k];
        if (hurt_live(r, now, 120000) && abs(r->x - x) <= 6 && abs(r->y - y) <= 6) n++;
    }
    return n;
}
internal int hurt_danger(ee_player *pl, int x, int y, int res) {   // res: 2 food, 3 wood, 4 stone, 5 gold, 6 iron, -1 unknown
    if (!pl) return 0;
    return hurt_near(pslot(player_get_index(pl)), x, y) >= (res >= 4 ? 3 : 1);
}
internal int raid_held(ee_player *pl, ivec2 p);   // defence.c: its soldiers and towers there beat the raiders
internal int build_held(ee_player *pl, ivec2 p);   // defence.c BUILDERS UNDER COVER: its soldiers there, not losing
internal int bd_hold_site(ee_player *pl, ee_unit *b);   // build.c HOLDING THE GROUND: a building its idle citizens were sent to build there
internal int muster_rally(unsigned idx, float *x, float *y);   // defence.c: the rally point while the base is overrun
// WHERE THE FLIGHT TAKES THEM FROM (2026-12-15, the player: "i just found hedda's citezens walk in circles"): while the
// base is overrun citizens_safety takes every citizen from a site with enemy soldiers within 8 tiles - and nothing that
// hands out sites asked for them: a citizen fled 12 tiles, its claim ran out after 30 s, the work sent it back to the
// tree by the archers, it fled again, about every 40 s for as long as the enemy stood there; the food search sent
// others 80 tiles off past the enemy and the flight called them back. Replayed from the player's save (90 archers in
// the town, 144 citizens): 0.7 to 0.9 turns back a citizen a minute. Now no search offers such a site (site_danger_res,
// the trees, the fields), the work sends nobody a way that leads by the enemy, the food search sends nobody out
// meanwhile (explore.c), and the flight goes where a lost territory's does (cit_refuge). Those it remembers count too: out
// of its sight they still stand there.
internal int overrun_at(ee_player *pl, ivec2 p) {
    float x, y;
    return pl && muster_rally(pslot(player_get_index(pl)), &x, &y) && raiders_known(pl, p, 8);
}
internal int site_danger_res(ee_player *pl, ee_unit *site, int food, int res) {   // from the nearest drop site
    if (!pl || !site) return 0;
    int x = unit_get_x(site), y = unit_get_y(site);
    if (overrun_at(pl, iv2(x, y))) return 1;   // a mine too: the flight leaves nobody there
    // the searches refuse a raided site too (else: sent back, sent again) - not one the town holds
    unsigned pi = pslot(player_get_index(pl));
    // GOLD AND IRON STAY (the player 2026-11-15: "it scares citezens away from work way to agresevly, for farms and wood
    // thats fine, go somwhere saver, but gold and iron are abandoned way to quickly"; 2026-10: citizens away from the
    // front, "risk only for gold/iron"): a gold or iron mine is left only when its citizens are being hit there - 3
    // hits within 6 tiles in the last 2 minutes (hurt_danger) - and its soldiers and towers there do not win. Not
    // for enemy soldiers seen or remembered near it, not for the danger map on the way, not for a territory that
    // counts as being lost while nobody is hit there.
    if (res >= 5) {
        int h = hurt_danger(pl, x, y, res) && !raid_held(pl, iv2(x, y));
        g_site_why[pi][1] += (unsigned)h;
        return h;
    }
    int raided = raiders_near(pl, iv2(x, y), 6), hurt = !raided && hurt_danger(pl, x, y, res);
    if ((raided || hurt) && !raid_held(pl, iv2(x, y))) { g_site_why[pi][raided ? 0 : 1]++; return 1; }
    ivec2 d = iv2(-10000, 0);
    nearest_drop(pl, iv2(x, y), food, &d);
    int way = route_danger(pl, d.x, d.y, x, y);
    g_site_why[pi][2] += (unsigned)way;
    return way;
}
internal int site_danger(ee_player *pl, ee_unit *site, int food) { return site_danger_res(pl, site, food, food ? 2 : -1); }
// DANGER MAP ([ai_base] danger_routes (gone 2026-11-27: always on); game/danger.c): this AI's map of enemy reach, every 4 s (citizens_safety's tick) -
// what the checks above look at, as tiles: each enemy defence it has seen (g_threat) at its range + 2, each enemy
// soldier or warship it sees at its reach as raiders_near counts it (its range + RAID_MARGIN, up to RAID_FAR), each
// spot where its citizens were hurt in the last 2 minutes within 6. Its units that can't fight are routed round them
// (engine/shiproute.c).
internal unsigned g_dr_refreshed;   // tests: maps made
internal void danger_refresh(ee_player *pl, uint32_t now) {
    ee_map *map = game_map();
    if (!pl || !map) return;
    unsigned pi = pslot(player_get_index(pl));
    threat_refresh(pl, now);
    if (!danger_begin(pi, DANGER_THREATS, (int)map_get_size(map), now)) return;
    g_dr_refreshed++;
    for (int k = 0; k < g_threat[pi].n; k++) {
        struct defence *d = &g_threat[pi].d[k];
        danger_disc(pi, DANGER_THREATS, (float)d->x + 0.5f, (float)d->y + 0.5f, d->range + 2.0f);
    }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || !unit_alive(u)) continue;
        int fam = unit_type_get_class_id(td);
        if ((fam != CLS_LAND && fam != CLS_NAVAL && fam != CLS_SUBMERGED_NAVAL) || is_citizen_type(unit_type_get_id(td)) || unit_type_get_attack(td) <= 0) continue;
        ee_player *o = unit_get_owner(u);
        if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !seen_by(u, pl)) continue;
        ee_unit_stats *st = unit_get_stats(u);
        float rng = st ? unit_stats_get_range(st) : unit_type_get_range(td);
        float reach = rng > 0.0f && rng < 30.0f ? rng + RAID_MARGIN : RAID_MARGIN;
        if (reach > RAID_FAR) reach = RAID_FAR;
        if (fam != CLS_LAND && rng > 0.0f && rng < 30.0f) reach = rng + SHIP_SLACK;   // SHIPS AT THEIR REACH
        vec3 q = unit_get_pos(u);
        danger_disc(pi, DANGER_THREATS, q.x, q.y, reach);
    }
    cv_mem_threats(pl, pi);   // threat_memory: those it remembers
    for (int k = 0; k < HURT_N; k++) {
        typeof(&g_hurt[0].h[0]) r = &g_hurt[pi].h[k];
        if (hurt_live(r, now, 120000)) danger_disc(pi, DANGER_THREATS, (float)r->x + 0.5f, (float)r->y + 0.5f, 6.0f);
    }
    static uint32_t logged[PLAYER_SLOTS];
    if (g_log && (!logged[pi] || now / 300000 != logged[pi] / 300000)) {   // the first, then every 5 minutes
        logged[pi] = now;
        fprintf(g_log, "# danger: P%u at %.1f min: %d tiles in enemy reach (%d defences known), %d where its fight is lost; all players: %u routes by a danger map, "
                "%u danger tiles on them, %u soldiers' routes round lost fights, %u marches stopped at their edge, %u enemies in them not chosen as targets\n", pi, now / 60000.0, danger_count(pi, DANGER_THREATS),
                g_threat[pi].n, danger_count(pi, DANGER_LOST), g_dr_routes, g_dr_tiles, g_dr_lost_routes, g_dr_legs_held, g_lost_skips);
    }
    danger_overlay(pi, now);
}
internal ee_goal *goal_move(float x, float y);
internal int unit_goal(ee_unit *u, ee_goal *goal, int append, unsigned state);
internal struct { unsigned sent, held, stayed, by_ship, by_land, by_both, by_other, way, why[2][5]; } g_cit_stats[PLAYER_SLOTS];   // held: kept at work by raid_held (safety ticks x citizens); by_*: the sent back's raiders
internal unsigned g_repair_refused[PLAYER_SLOTS];   // repair orders refused at buildings under attack (hook_repair_goal)
internal unsigned g_repair_walking[PLAYER_SLOTS], g_repair_unsafe[PLAYER_SLOTS];   // ... at buildings a citizen walks to already, by an unsafe way
// STRAY CITIZENS: an attack that ends hands its units back to the resource manager's list 0 (not assigned) with the
// attack's last order still on them - march to the target's Town Center. The assignment only gives work to idle
// citizens, so they marched on and died there: all 34 of Hedda's, first into the player's town, then into Livia's
// (her economy dead at minute 46, the stock frozen). A citizen of list 0 walking to a point within 6 tiles of an
// enemy building and over 15 tiles from its own drop sites is sent home (not to the muster's rally point).
internal int building_at(ee_player *pl, const int *dest, int r);
internal unsigned g_noroom[PLAYER_SLOTS][6];   // econ.c
internal void bk_refresh(ee_player *pl, unsigned pi);
internal int bk_shelter(ee_player *pl, ee_unit *u);
internal void bk_flush(ee_player *pl, unsigned pi, uint32_t now);
internal int bk_shelter_in(ee_player *pl, ee_unit *u, int force, int reach);
internal void bk_build(ee_player *pl, unsigned pi, uint32_t now);
internal void bk_reserve_tick(ee_player *pl, unsigned pi, uint32_t now);
internal void bunker_install(void);
internal void shelf_tick(ee_player *pl, unsigned pi, uint32_t now);   // bunker.c
internal int g_bk_res;
// game: 1 from the game's citizen assignment (its resource lists walked); 0 the game's computer player off (rm_tick,
// eeaimod.c): nobody calls that assignment then - P2 in the player's game at 175 min had never sent a citizen back,
// its builders walked to a Settlement's foundation behind P4's army in a column, 36 dead on the way. Then its
// citizens on the map are walked (builders and walkers are in no list), the stray's recall (an attack's leftover
// order - the mod's own walks are no such) and the fortresses' list and builds (bunker.c shelf_off_tick has them) left out.
// the threats (danger map) on the next `tiles` of u's way, the most on one tile: what it walks into by the route it has
internal int way_danger(unsigned idx, ee_unit *u, float tiles) {
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, most = 0;
    const uint8_t *dm = map ? danger_map(idx, DANGER_THREATS, size) : NULL;
    if (!dm) return 0;
    vec3 q = unit_get_pos(u);
    float x = q.x, y = q.y, pt[3];
    for (int i = 0; tiles > 0 && !unit_waypoint_at(u, i, pt); i++) {
        float dx = pt[0] - x, dy = pt[1] - y, l = sqrtf(dx * dx + dy * dy);
        for (float t = 1; t <= l + 1; t += 1) {
            float a = t < l ? t / l : 1;
            int tx = (int)floorf(x + dx * a), ty = (int)floorf(y + dy * a);
            if (tx >= 0 && ty >= 0 && tx < size && ty < size && dm[ty * size + tx] > most) most = dm[ty * size + tx];
        }
        tiles -= l; x = pt[0]; y = pt[1];
    }
    return most;
}
internal int danger_here(unsigned idx, ivec2 p) {
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    const uint8_t *dm = map ? danger_map(idx, DANGER_THREATS, size) : NULL;
    return dm && p.x >= 0 && p.y >= 0 && p.x < size && p.y < size ? dm[p.y * size + p.x] : 0;
}
// NO MORE THAN THEY CAN HURT (found 2026-12-24 in the player's save: a few ships passing the shore sent over 400 of
// Zheng's woodcutters home in one look; in nine test games two soldiers shooting at a field sent 170 - of the 1020 sent
// back by raiders in sight, 10 and more at once, 15 were hurt or dead half a minute later): a look sends back CS_SCARED
// gatherers for each raider in sight of their sites, those nearest a raider first - more than it can hit until the next
// look, 4 s later. The others work on; while the raider stays, each look sends the next ones. Builders, and those sent
// back for what is not in sight (hurt there, an unsafe way, remembered raiders), as before.
#define CS_SCARED 8
struct cs_go { ee_unit *u, *site; ivec2 home; int id, d2; };   // a gatherer to be sent back, its distance to the nearest raider
internal int cs_order(const void *a, const void *b) {   // the nearest first, ties by the serial (lockstep)
    const struct cs_go *x = a, *y = b;
    return x->d2 != y->d2 ? (x->d2 > y->d2) - (x->d2 < y->d2) : (x->id > y->id) - (x->id < y->id);
}
// the raiders in sight that count at the site p, added to seen (each once); *d2: the nearest one's distance to at. Within
// the AI's turn (THE TURN'S SOLDIERS), else 0
internal int cs_raiders(ee_player *pl, ivec2 p, int r0, ivec2 at, ee_unit ***seen, int *ns, int *d2) {
    int n = 0;
    if (pl != g_rl.pl || !g_rl.built) return 0;
    for (int k = 0; k < g_rl.n; k++) {
        struct raid_cand *c = &g_rl.c[k];
        if (abs(unit_get_x(c->u) - p.x) > RAID_FAR || abs(unit_get_y(c->u) - p.y) > RAID_FAR || !raid_one(pl, p, r0, RAID_FAR, c->u, c->td, NULL)) continue;
        int d = ivec2_dist2(at, unit_get_tile(c->u)), j = 0;
        if (!n++ || d < *d2) *d2 = d;
        while (j < *ns && (*seen)[j] != c->u) j++;
        if (j == *ns) list_add(*seen, *ns, c->u);
    }
    return n;
}
#define CS_AHEAD 24.0f            // tiles of its way a citizen on its way to a refuge looks at, every 4 s (it walks about 8 meanwhile)
internal void citizens_safety(ee_resource_mgr *rm, int game) {   // before the citizen assignment
    ee_player *pl = resource_mgr_player(rm);
    if (!pl) return;
    unsigned idx = pslot(player_get_index(pl));
    static uint32_t next[PLAYER_SLOTS], logged[PLAYER_SLOTS];
    uint32_t now = game_time();
    if (now < next[idx] && next[idx] - now <= 4000) return;
    next[idx] = now + 4000;
    danger_refresh(pl, now);
    threat_refresh(pl, now);
    int sent = 0, fled = 0, aside = 0, stray = 0, held = 0, kinds[4][2] = { { 0 } };   // site types sent back from (log)
    int doing[7][4] = { { 0 } };   // per list: gathering, building, walking, nothing (the minute's log)
    float rx, ry;
    int mus = muster_rally(idx, &rx, &ry), sheltered = 0;
    if (game) bk_refresh(pl, idx);
    static struct cs_go *flee;   // NO MORE THAN THEY CAN HURT
    static ee_unit **scared_by;
    int ngo = 0, nby = 0, stay = 0;
    static struct { ee_unit *u; int r; } *cits;   // the citizens to look at, with their resource list (0: none)
    int nc = 0;
    if (game)
        for (int r = 0; r < 7; r++) {
            uint8_t *list = resource_mgr_list_at(rm, r);
            for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt && list_room(cits, nc + 1); k++) {
                ee_unit *u = deque_at(list, first + k);
                if (u) { cits[nc].u = u; cits[nc++].r = r; }
            }
        }
    else {   // its citizens on the map, the resource as work.c reads it; not those held for a landing or an outpost
        FOR_PLAYER_UNITS(u, pl) {
            if (!list_room(cits, nc + 1)) break;
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(td)) || unit_get_frozen(u) || unit_get_ai_held(u)) continue;
            ee_goal *g = unit_get_goal(u);
            ee_unit *site = g && !strcmp(rtti_name(g), "EEUGGather@@") ? goal_get_site(g) : NULL;
            ee_unit_type *sd = site ? unit_get_type_data(site) : NULL;
            int r = sd && is_field_type(unit_type_get_id(sd)) ? 2 : site && unit_get_amount(site) > 0 ? unit_get_resource(site) : 0;
            cits[nc].u = u; cits[nc++].r = r >= 2 && r <= 6 ? r : 0;
        }
    }
    for (int i = 0; i < nc; i++) {
        {
            ee_unit *u = cits[i].u;
            int r = cits[i].r;
            ee_goal *goal = u ? unit_get_goal(u) : NULL;
            if (!u || !unit_alive(u)) continue;
            {
                const char *gd = goal ? rtti_name(goal) : "";
                doing[r][!goal ? 3 : !strcmp(gd, "EEUGGather@@") ? 0 : !strcmp(gd, "EEUGBuildRepair@@") ? 1 :
                         goal_is_location(goal) ? 2 : 3]++;
            }
            {   // not hunters: the animals hurt them (a farm is a building, CLS_BUILDING)
                ee_unit *gs = goal && !strcmp(rtti_name(goal), "EEUGGather@@") ? goal_get_site(goal) : NULL;
                // nor one attacking a wild animal (nature's, player 0): the hunt's first half. With the game's computer
                // player off its citizens are walked without the game's lists, a hunter at its kill in none - its wounds
                // marked the spot, it was sent back and its carcass refused while it rotted (the player 2026-11-15: "its
                // citecens in stoneage near its start capitol" kill animals and leave them)
                ee_unit *prey = goal && goal_is_attack(goal) ? goal_get_target(goal) : NULL;
                ee_player *po = prey ? unit_get_owner(prey) : NULL;
                int hunting = (r == 2 && gs && unit_type_get_class_id(unit_get_type_data(gs)) != CLS_BUILDING) || (po && player_get_index(po) == 0);
                hurt_note(pl, idx, u, now, !hunting);
            }
            if (game && r == 0 && goal && goal_is_location(goal)) {   // a stray: an attack's leftover order
                float gx = goal_get_dest_x(goal), gy = goal_get_dest_y(goal);
                int dest[2] = { (int)gx, (int)gy };
                ivec2 d;
                int rally = mus && fabsf(gx - rx) < 2 && fabsf(gy - ry) < 2;
                if (!rally && building_at(pl, dest, 6) &&
                    (!nearest_drop(pl, iv2(dest[0], dest[1]), 0, &d) || ivec2_dist2(d, iv2(dest[0], dest[1])) > 225) &&
                    nearest_drop(pl, unit_get_tile(u), 0, &d) && cl_take(u, CLP_TASK, CLW_SAFETY, CL_CIT_T) &&
                    unit_goal(u, goal_move((float)d.x + 0.5f, (float)d.y + 0.5f), 0, 0x1F40)) {
                    stray++;
                    continue;
                }
            }
            if (mus) {   // the base is overrun: citizens near the enemy (or working near it) flee to the rally point
                int ux = unit_get_x(u), uy = unit_get_y(u);
                if (vec2_dist2(v2((float)ux, (float)uy), v2(rx, ry)) <= 36) continue;   // there already
                const char *gn0 = goal ? rtti_name(goal) : "";
                ee_unit *st = !goal ? NULL : !strcmp(gn0, "EEUGBuildRepair@@") ? goal_get_building(goal) :
                              !strcmp(gn0, "EEUGGather@@") ? goal_get_site(goal) : NULL;
                if (!st && goal && goal_is_attack(goal)) {   // a hunter: its prey
                    ee_unit *prey = goal_get_target(goal);
                    if (prey && unit_type_get_family(unit_get_type_data(prey)) == KIND_ANIMAL) st = prey;
                }
                int walk = goal && goal_is_location(goal), danger;
                if (walk)   // on its way somewhere: only if enemy soldiers stand on the way or at the end
                    danger = path_raided(pl, ux, uy, (int)goal_get_dest_x(goal), (int)goal_get_dest_y(goal));
                else
                    danger = raiders_near(pl, iv2(ux, uy), 8) || (st && raiders_near(pl, unit_get_tile(st), 8));
                if (danger && st && !strcmp(gn0, "EEUGBuildRepair@@") && (build_held(pl, unit_get_tile(st)) || bd_hold_site(pl, st))) continue;   // BUILDERS UNDER COVER (defence.c), HOLDING THE GROUND (build.c)
                if (danger && bk_shelter(pl, u)) { sheltered++; continue; }
                if (danger) {
                    // to its nearest safe drop site by a way the enemy doesn't reach, else out of its reach (as a lost
                    // territory's citizens, below); no way and not in its reach: it stops where it is
                    float fx, fy;
                    ivec2 rf = iv2(ux, uy);
                    int go = tv_refuge(pl, idx, rf, &rf);
                    if (go == TVF_NONE) flee_point(pl, ux, uy, rx, ry, &fx, &fy);
                    else { fx = (float)rf.x + 0.5f; fy = (float)rf.y + 0.5f; }
                    if (!goal && go != TVF_NONE && ivec2_dist2(rf, iv2(ux, uy)) <= 4) continue;   // out of its reach already, nothing to stop
                    if (walk && fabsf(goal_get_dest_x(goal) - fx) < 2 && fabsf(goal_get_dest_y(goal) - fy) < 2) continue;
                    if (cl_take(u, CLP_TASK, CLW_SAFETY, CL_CIT_T) && unit_goal(u, goal_move(fx, fy), 0, 0x1F40)) {   // ORDERS BY PRIORITY (claims.c)
                        fled++;
                        if (go != TVF_SITE && (fx != rx || fy != ry)) aside++;
                    }
                }
                continue;
            }
            ee_unit *bsite = goal && !strcmp(rtti_name(goal), "EEUGBuildRepair@@") ? goal_get_building(goal) : NULL;   // a builder's site
            if (unit_on_map(u) && tv_unsafe(idx, unit_get_x(u), unit_get_y(u)) && !(r >= 5 && hurt_near(idx, unit_get_x(u), unit_get_y(u)) < 1) &&
                !(bsite && (build_held(pl, unit_get_tile(bsite)) || bd_hold_site(pl, bsite)))) {   // nor a builder whose soldiers there hold (BUILDERS UNDER COVER), nor one HOLDING THE GROUND   // its territory is being lost (territories.c); GOLD AND IRON STAY while nobody is hit there
                ivec2 at = unit_get_tile(u), rf;
                int in = bk_shelter_in(pl, u, 1, TV_REACH);   // into a fortress on its land
                if (in) { sheltered++; if (in > 1) tv_count(idx, 0); continue; }
                int go = tv_refuge(pl, idx, at, &rf), walks = goal && goal_is_location(goal);   // else to a drop site in a territory that is not, by a calm way
                int into = go != TVF_NONE && walks && way_danger(idx, u, CS_AHEAD) > danger_here(idx, at);   // the enemy has come onto its way: routed anew, or it stops
                if (go == TVF_STAY) {
                    tv_count_way(idx, 1);
                    if (into && cl_take(u, CLP_TASK, CLW_SAFETY, CL_CIT_T) && unit_goal(u, goal_move((float)at.x + 0.5f, (float)at.y + 0.5f), 0, 0x1F40)) tv_count_way(idx, 2);
                    if (walks) continue;   // one at work: its site is looked at below
                } else if (go != TVF_NONE) {
                    float fx = (float)rf.x + 0.5f, fy = (float)rf.y + 0.5f;
                    int same = walks && (go == TVF_ASIDE ? !danger_here(idx, iv2((int)goal_get_dest_x(goal), (int)goal_get_dest_y(goal))) : fabsf(goal_get_dest_x(goal) - fx) < 2 && fabsf(goal_get_dest_y(goal) - fy) < 2);
                    int there = ivec2_dist2(at, rf) <= (go == TVF_SITE ? 16 : 1) || (same && !into);
                    if (!there && cl_take(u, CLP_TASK, CLW_SAFETY, CL_CIT_T) && unit_goal(u, goal_move(fx, fy), 0, 0x1F40)) {
                        if (same) tv_count_way(idx, 2); else if (go == TVF_ASIDE) tv_count_way(idx, 0); else tv_count(idx, 1);
                    }
                    continue;
                }
            }
            if (!goal) continue;
            const char *gn = rtti_name(goal);
            int build = !strcmp(gn, "EEUGBuildRepair@@");
            if (!build && strcmp(gn, "EEUGGather@@")) continue;
            ee_unit *site = build ? goal_get_building(goal) : goal_get_site(goal);
            ivec2 d;
            if (!site || !nearest_drop(pl, unit_get_tile(u), r == 2, &d)) continue;
            int cause = -1;   // THE CAUSE: 2 the way, 3 hurt there, 4 the site's danger (the way from its drop site); else raiders at the site, seen or remembered
            int raided = !(!build && r >= 5) && raiders_known(pl, unit_get_tile(site), build ? 8 : 6);   // GOLD AND IRON STAY: its miners go for hits only (below)
            if (raided && (build ? build_held(pl, unit_get_tile(site)) || bd_hold_site(pl, site) : raid_held(pl, unit_get_tile(site)))) { held++; continue; }   // its soldiers and towers there win (a builder's: not losing, defence.c)
            // builders near known towers only: only of fields (walls and towers at the front: the wall manager sends
            // them again and again)
            if (build && !raided && !is_field_type(unit_type_id(site))) {
                // ON THE WAY: a builder still walking (8 tiles off) into enemy soldiers it sees or remembers on the
                // next 24 tiles - the site in the fog looked safe, the way there was not (P2's column above)
                ivec2 at = unit_get_tile(u), sp = unit_get_tile(site);
                int near_r = raiders_near(pl, at, 8), ahead = way_raided(pl, at.x, at.y, sp.x, sp.y, 24);
                if (ivec2_dist2(at, sp) <= 64 || !(near_r || ahead)) continue;
                if (near_r && build_held(pl, at) && (!ahead || build_held(pl, sp))) { held++; continue; }   // its soldiers around it (BUILDERS UNDER COVER)
                raided = 1; cause = 2;
                g_cit_stats[idx].way++;
            }
            if (!build && !raided && hurt_danger(pl, unit_get_x(site), unit_get_y(site), r)) {   // hurt there
                if (raid_held(pl, unit_get_tile(site))) { held++; continue; }
                raided = 1; cause = 3;
            }
            if (!raided && (build || !site_danger_res(pl, site, r == 2, r))) continue;
            if (!raided) cause = 4;
            if (bk_shelter(pl, u)) { sheltered++; continue; }   // under fire: into a fortress
            if (raided && abs(d.x - unit_get_x(site)) <= 3 && abs(d.y - unit_get_y(site)) <= 3) continue;   // at home already
            int d2 = 0;
            if (!build && raided && cause < 0 && cs_raiders(pl, unit_get_tile(site), 6, unit_get_tile(u), &scared_by, &nby, &d2)) {
                list_add(flee, ngo, (struct cs_go){ u, site, d, (int)unit_get_serial(u), d2 });   // sent below, the nearest first
                continue;
            }
            if (!cl_take(u, CLP_TASK, CLW_SAFETY, CL_CIT_T) || !unit_goal(u, goal_move((float)d.x + 0.5f, (float)d.y + 0.5f), 0, 0x1F40)) continue;   // ORDERS BY PRIORITY: not the militia's
            sent++;
            {   // who it was sent back for: the raiders there now (else remembered ones or hurts)
                int seen_kinds = 0;
                raiders_scan(pl, unit_get_tile(site), build ? 8 : 6, &seen_kinds);
                if (seen_kinds == 2) g_cit_stats[idx].by_ship++;
                else if (seen_kinds == 1) g_cit_stats[idx].by_land++;
                else if (seen_kinds == 3) g_cit_stats[idx].by_both++;
                else g_cit_stats[idx].by_other++;
                g_cit_stats[idx].why[build][cause >= 0 ? cause : seen_kinds ? 0 : 1]++;   // THE CAUSE (the log)
            }
            int st = unit_type_id(site), j = 0;
            while (j < 4 && kinds[j][1] && kinds[j][0] != st) j++;
            if (j < 4) { kinds[j][0] = st; kinds[j][1]++; }
        }
    }
    if (ngo > nby * CS_SCARED) { sim_sort(flee, (size_t)ngo, sizeof *flee, cs_order); stay = ngo - nby * CS_SCARED; }
    for (int i = 0; i < ngo - stay; i++) {
        if (!cl_take(flee[i].u, CLP_TASK, CLW_SAFETY, CL_CIT_T) || !unit_goal(flee[i].u, goal_move((float)flee[i].home.x + 0.5f, (float)flee[i].home.y + 0.5f), 0, 0x1F40)) continue;
        sent++;
        int seen_kinds = 0, st = unit_type_id(flee[i].site), j = 0;
        raiders_scan(pl, unit_get_tile(flee[i].site), 6, &seen_kinds);
        if (seen_kinds == 2) g_cit_stats[idx].by_ship++;
        else if (seen_kinds == 1) g_cit_stats[idx].by_land++;
        else if (seen_kinds == 3) g_cit_stats[idx].by_both++;
        g_cit_stats[idx].why[0][0]++;   // THE CAUSE (the log): in sight
        while (j < 4 && kinds[j][1] && kinds[j][0] != st) j++;
        if (j < 4) { kinds[j][0] = st; kinds[j][1]++; }
    }
    g_cit_stats[idx].stayed += (unsigned)stay;
    g_cit_stats[idx].sent += sent + fled;
    g_cit_stats[idx].held += (unsigned)held;
    bk_flush(pl, idx, now);
    if (game) { bk_build(pl, idx, now); bk_reserve_tick(pl, idx, now); shelf_tick(pl, idx, now); }
    (void)sheltered;
    static uint32_t doing_t[PLAYER_SLOTS];
    if (g_log && (now < doing_t[idx] || now - doing_t[idx] >= 60000)) {   // what the citizens do, per resource list
        doing_t[idx] = now;
        char b[256] = "";
        static const char *nm = "-?FWSGI";
        for (int r = 0; r < 7; r++) {
            size_t l = strlen(b);
            snprintf(b + l, sizeof b - l, " %c %d/%d/%d/%d", nm[r], doing[r][0], doing[r][1], doing[r][2], doing[r][3]);
        }
        int all[6] = { 0 };   // every citizen on the map: gathering, building, walking, attacking, other goal, none
        char other[64] = "";
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            ee_unit_type *td = it.td;
            if (unit_get_owner(u) != pl || !unit_alive(u) || !is_citizen_type(unit_type_get_id(td))) continue;
            ee_goal *g = unit_get_goal(u);
            const char *gd = g ? rtti_name(g) : "";
            int k = !g ? 5 : !strcmp(gd, "EEUGGather@@") ? 0 : !strcmp(gd, "EEUGBuildRepair@@") ? 1 :
                    goal_is_location(g) ? 2 : goal_is_attack(g) ? 3 : 4;
            all[k]++;
            if (k == 4 && !other[0]) os_strcpyn(other, gd, sizeof other);
        }
        {   // the population as the buildings' start check sees it (0x624DF8: cap vf31 < population (1, 0) + the unit -> wait)
            ee_civ_mgr *cmp = player_get_civ_mgr(pl); void *ump = cmp ? civ_mgr_get_unit_mgr(cmp) : NULL;
            uint8_t *v0 = player_get_list_begin(pl), *v1 = player_get_list_end(pl);
            fprintf(g_log, "# popcheck: P%u at %.1f min: cap %d, population %d (with production %d, list +0x18 %d), +0xB10 %d, +0xB1C %d +0xB20 %d, limit %d, AI's in production %d (queued %d); ordered with no room by call site 46cce6/490cac/490e12/490f1f/490fa9/mod: %u/%u/%u/%u/%u/%u; counted and never queued %u\n",
                    idx, now / 60000.0, unit_limit(pl),
                    player_population(pl, 0, 0), player_population(pl, 1, 0),
                    v0 && v1 ? (int)((v1 - v0) / (int)sizeof(void *)) : -1, player_get_pop_b10(pl), player_get_pop_b1c(pl), player_get_pop_b20(pl), pop_limit_setting(),
                    ump ? unit_mgr_get_in_production(ump) : -1, units_queued(pl), g_noroom[idx][0], g_noroom[idx][1], g_noroom[idx][2], g_noroom[idx][3], g_noroom[idx][4], g_noroom[idx][5], g_train_leak[idx]);
        }
        fprintf(g_log, "# doing: P%u at %.1f min (list: gather/build/walk/nothing):%s; all citizens: gather %d build %d walk %d attack %d other %d (%s) none %d\n",
                idx, now / 60000.0, b, all[0], all[1], all[2], all[3], all[4], other, all[5]);
    }
    if (stray && g_log) fprintf(g_log, "# citizens: P%u at %.1f min: %d unassigned citizens marching on an enemy town (an "
                                "attack's leftover order) sent home\n", idx, now / 60000.0, stray);
    if (fled && g_log) fprintf(g_log, "# citizens: P%u at %.1f min: %d fled (base overrun): %d to a safe drop site, %d only out "
                               "of the enemy's reach or stopped\n", idx, now / 60000.0, fled, fled - aside, aside);
    if (g_log && (sent || now / 300000 != logged[idx] / 300000) && (g_cit_stats[idx].sent || g_site_refused[idx] || g_repair_refused[idx] || g_repair_walking[idx] || g_repair_unsafe[idx])) {
        logged[idx] = now;
        char ks[64] = "";
        for (int j = 0; j < 4 && kinds[j][1]; j++) { size_t l = strlen(ks); snprintf(ks + l, sizeof ks - l, " %dx%d", kinds[j][0], kinds[j][1]); }
        fprintf(g_log, "# citizens: P%u at %.1f min: %d sent back from sites near enemy towers or raiders (site type x count:%s; %u in all, %u dangerous sites refused, %u repairs refused, %u hurt; repairs refused with a citizen on its way %u, by an unsafe way %u; kept at work, the town holds %u, more than the raiders can hurt %u; enemies walled out %u; sent back for ships only %u, land units only %u, both %u, neither in sight %u; builders sent back from the way %u) | THE CAUSE, gatherers / builders: raiders in sight at the site %u / %u, remembered there %u / %u, on the way - / %u, citizens hurt there %u / -, the way from the drop site or a site refused %u / -\n",
                idx, now / 60000.0, sent, ks, g_cit_stats[idx].sent, g_site_refused[idx], g_repair_refused[idx], g_hurt_count[idx],
                g_repair_walking[idx], g_repair_unsafe[idx], g_cit_stats[idx].held, g_cit_stats[idx].stayed, g_bw_out[idx],
                g_cit_stats[idx].by_ship, g_cit_stats[idx].by_land, g_cit_stats[idx].by_both, g_cit_stats[idx].by_other, g_cit_stats[idx].way,
                g_cit_stats[idx].why[0][0], g_cit_stats[idx].why[1][0], g_cit_stats[idx].why[0][1], g_cit_stats[idx].why[1][1], g_cit_stats[idx].why[1][2], g_cit_stats[idx].why[0][3], g_cit_stats[idx].why[0][4]);
    }
}

// REPAIRS UNDER ATTACK: the computer player's repair round (0x46D77D, every 31 s) sends a citizen to each damaged
// building - also to the wall or dock a player's army is hitting that moment: one citizen every 31 s walked into the
// army (P3: 17 in 15 minutes, sent back by citizens_safety only once it was on its way). Its order (EEUGBuildRepair,
// 0x60BAD0) is refused at the handing-over (0x5F05BD at 0x46DA88) while enemy soldiers stand within 8 tiles (or their range + 3) of the
// building (as citizens_safety): the goal deleted (its vf0, which lets go of the building), the citizen keeps its work.
// ONE AT A TIME ([ai_base] repair_one_walker (gone 2026-11-27: always on)): the round picks buildings with no builder at work (+0x274) - one still
// walking there doesn't count, so a foundation 150+ tiles away got another citizen every 31 s until one arrived. In
// the player's game 2026-11-05 four of a town's (towns.c) foundations far out, their builders killed on the way, drew
// P2's farmers and miners: builders 64 -> 166 in four minutes, 218 citizens -> 57. Refused when another of its
// citizens already holds a build goal on the building. SAFE WAY (repair_safe_way): refused when enemy soldiers it
// knows stand on the straight way or known enemy towers cover it (path_raided, route_covered).
internal int repair_walker(ee_player *pl, ee_unit *b, ee_unit *self) {   // one of its units on its way to build b
    FOR_PLAYER_UNITS(w, pl) {
        if (w == self || !unit_alive(w)) continue;
        ee_goal *g = unit_get_goal(w);
        if (g && goal_is_build(g) && goal_get_building(g) == b) return 1;
    }
    return 0;
}
internal void __thiscall hook_repair_goal(ee_unit *u, ee_goal *goal, int8_t append, int prio) {
    ee_player *pl = u ? unit_get_owner(u) : NULL;
    ee_unit *b = goal && goal_is_build(goal) ? goal_get_building(goal) : NULL;
    unsigned pi = pl ? pslot(player_get_index(pl)) : 0;
    int refuse = 0;
    if (pl && b && !is_vanilla(pl)) {
        ivec2 bt = unit_get_tile(b);
        if (raiders_known(pl, bt, 8) && !build_held(pl, bt)) { g_repair_refused[pi]++; refuse = 1; }
        else if (repair_walker(pl, b, u)) { g_repair_walking[pi]++; refuse = 1; }
    }
    if (refuse) {
        OBJ_DELETE(goal);
        return;
    }
    unit_assign_goal(u, goal, append, prio);
}

// Known defences covering tile (x, y) by their real range (+1), not counting the one at (ex, ey).
internal int covered(unsigned pi, float x, float y, int ex, int ey) {
    for (int k = 0; k < g_threat[pi].n; k++) {
        struct defence *d = &g_threat[pi].d[k];
        if (d->x == ex && d->y == ey) continue;
        float r = d->range + 1.5f;
        if (vec2_dist2(v2(x, y), v2((float)d->x, (float)d->y)) <= r * r) return 1;
    }
    return 0;
}

// Siege training: the AI builds a Siege Factory now and then but hardly trains siege weapons. While it knows
// enemy defences (or a wall to breach) and has fewer than 2..4 siege weapons, it requests the best one of its
// epoch - through the train hook, so the budget applies (unit manager: player +0xB90 -> +0x44; request
// {type, count, building 0 = any, area 0}). Types newest first with their tech epoch; a type the civ can't
// train simply trains 0.
internal const struct { enum ut_name type; int epoch; } k_siege_types[] = {
    { UT_GUN_SIEGE13_PALADIN_CANNON, 13 }, { UT_GUN_SIEGE10_HOWITZER_CANNON, 10 }, { UT_GUN_SIEGE09_SERPENTINE_CANNON, 9 },
    { UT_GUN_SIEGE07_BASILISK_CANNON, 7 }, { UT_GUN_SIEGE06_TREBUCHET, 6 }, { UT_GUN_SIEGE04_CATAPULT, 4 } };
internal struct { uint32_t last_try, factory_req; unsigned trained, failed, no_factory; } g_siege_train[PLAYER_SLOTS];

// Entry i of the build manager's queue for epoch e (bm +4 + e*0x14: deque of {type, x, y}, 0x155 per block), NULL
// past the end. 14 queues (epochs 0..13); the placement area follows at +0x11C. Read by game/world.c's
// build_queue_entry as its own type (OpenEE64 holds the entries as longs: a 12-byte read split them on Linux and
// macOS) into a copy: valid until the next call - every caller reads an entry before it asks for the next
internal int g_bq_entry[3];
internal int *bq_entry(ee_build_mgr *bm, int e, unsigned i) {
    if (e < 0 || e >= epoch_lists()) return NULL;
    return build_queue_entry(build_mgr_queue_at(bm, e), i, g_bq_entry);
}
internal int bq_has(ee_build_mgr *bm, int type) {
    for (int e = 0; e < 14; e++)
        for (unsigned i = 0; ; i++) {
            int *ent = bq_entry(bm, e, i);
            if (!ent) break;
            if (ent[0] == type) return 1;
        }
    return 0;
}

internal int ld_type_avail(ee_player *pl, int t);   // landing.c: its tech record allows the type now
internal int siege_want(ee_player *pl, unsigned pi) {   // 2 + a quarter of the known enemy defences, at most 4; a breach: 2, the force's 4
    if (g_ar_breach[pi].on) return 4;
    int want = g_threat[pi].n ? 2 + g_threat[pi].n / 4 : 0;
    for (int k = 0; k < 64 && !want; k++)
        if (g_breaches[k].sg && g_breaches[k].pl == pl) want = 2;
    return want > 4 ? 4 : want;
}
internal void siege_train(ee_player *pl, unsigned pi, int have, uint32_t now) {
    int want = siege_want(pl, pi);
    if (have >= want || (now >= g_siege_train[pi].last_try && now - g_siege_train[pi].last_try < 30000)) return;
    if (now < g_siege_st[pi].pause_until && g_siege_st[pi].pause_until - now <= 600000) return;   // lost too many
    g_siege_train[pi].last_try = now;
    // no siege weapon in this epoch yet (the catapult comes with the Bronze Age): no factory either - the build
    // manager can't place it before and would keep the request in its queue for good
    if (current_epoch(pl) + 1 < k_siege_types[sizeof k_siege_types / sizeof *k_siege_types - 1].epoch) return;
    // a Siege Factory of our own
    int factory = 0;
    for (struct grid_it it = grid_it_all(1); !factory && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (td && unit_get_owner(u) == pl && unit_type_get_id(td) == UT(B_SIEGE_FACTORY)) { factory = 1; break; }
    }
    if (!factory) {
        // the build manager (cm +0x3C) works through per-epoch queues (+4 + epoch*0x14, 12-byte entries {type, x, y};
        // 0,0 = it picks the place) every 3 s (0x468540); 0x468C37 appends an entry. Queue a Siege Factory.
        g_siege_train[pi].no_factory++;
        void *cm = player_get_civ_mgr(pl);
        ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
        int e = current_epoch(pl);
        if (bm && e >= 0 && e < 14 && !own_orders(pi) && ut_has(UT(B_SIEGE_FACTORY)) && !bq_has(bm, UT(B_SIEGE_FACTORY)) &&   // own orders: produce.c's
            (!g_siege_train[pi].factory_req || now - g_siege_train[pi].factory_req >= 300000)) {
            g_siege_train[pi].factory_req = now ? now : 1;
            int entry[3] = { UT(B_SIEGE_FACTORY), 0, 0 };
            build_mgr_queue_add(bm, e, entry);
            if (g_log) fprintf(g_log, "# siege: P%u at %.1f min queues a Siege Factory (wants %d siege, has %d)\n", pi, now / 60000.0, want, have);
            ai_say(pl, CHAT_SIEGE, "[ai] need siege (%d of %d): queued a Siege Factory", have, want);
        }
        return;
    }
    void *cm = player_get_civ_mgr(pl), *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    int epoch = current_epoch(pl) + 1;   // tech tree epoch 0 = Prehistoric; tech ids count from 1
    int saving = 0;
    for (size_t k = 0; k < sizeof k_siege_types / sizeof *k_siege_types; k++) {
        if (k_siege_types[k].epoch > epoch || !ut_has(g_ut[k_siege_types[k].type])) continue;
        if (!saving && ld_type_avail(pl, g_ut[k_siege_types[k].type])) { saving = 1; special_want(pi, SP_SIEGE, g_ut[k_siege_types[k].type], want - have); }   // econ.c SPECIAL ORDERS
        int req[4] = { g_ut[k_siege_types[k].type], want - have, 0, 0 };
        unsigned got = 0;
        g_priority_mil = 1;
        hook_train_units(um, req, (uintptr_t)&got);
        g_priority_mil = 0;
        if (got) {
            g_siege_train[pi].trained += got;
            if (g_log) fprintf(g_log, "# siege: P%u at %.1f min trains %u x type %d (has %d, wants %d)\n", pi, now / 60000.0, got,
                               req[0], have, want);
            ai_say(pl, CHAT_SIEGE, "[ai] training %u siege (type %d), have %d of %d", got, req[0], have, want);
            return;
        }
    }
    g_siege_train[pi].failed++;
}

internal void siege_tick(ee_player *pl, uint32_t now) {
    unsigned pi = pslot(player_get_index(pl));
    if ((now >= g_siege_st[pi].last && now - g_siege_st[pi].last < 2000)) return;
    g_siege_st[pi].last = now;
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) return;
    // own siege weapons
    enum { MAXS = 24, MAXE = 48 };
    ee_unit *siege[MAXS]; int ns = 0; float sx = 0, sy = 0, srange = 99;
    for (struct grid_it it = grid_it_all(1); ns < MAXS && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_owner(u) != pl || !is_siege(unit_type_get_id(td)) || !unit_alive(u)) continue;
        ee_unit_stats *st = unit_get_stats(u);
        float r = st ? unit_stats_get_range(st) : unit_type_get_range(td);
        if (r < srange) srange = r;
        siege[ns++] = u; sx += (float)unit_get_x(u); sy += (float)unit_get_y(u);
    }
    // losses: siege weapons of the last look gone now (3 within 10 minutes: no new ones for 10 minutes - a Howitzer is
    // 170 wood and 170 iron, and P3 trained 45 in 40 minutes into the player's army)
    if (now < g_siege_st[pi].seen_t) {   // a new game
        g_siege_st[pi].nprev = 0; g_siege_st[pi].wave = 0; g_siege_st[pi].pause_until = 0;
        memset(g_siege_st[pi].loss_t, 0, sizeof g_siege_st[pi].loss_t);
    }
    for (int i = 0; i < g_siege_st[pi].nprev; i++) {
        int alive = 0;
        for (int j = 0; j < ns && !alive; j++) alive = unit_get_serial(siege[j]) == g_siege_st[pi].prev_id[i];
        if (alive) continue;
        g_siege_st[pi].lost++;
        g_siege_st[pi].loss_t[0] = g_siege_st[pi].loss_t[1];
        g_siege_st[pi].loss_t[1] = g_siege_st[pi].loss_t[2];
        g_siege_st[pi].loss_t[2] = now ? now : 1;
        if (g_siege_st[pi].loss_t[0] && now - g_siege_st[pi].loss_t[0] < 600000 &&
            !(now < g_siege_st[pi].pause_until && g_siege_st[pi].pause_until - now <= 600000)) {
            g_siege_st[pi].pause_until = now + 600000;
            g_siege_st[pi].pauses++;
            if (g_log) fprintf(g_log, "# siege: P%u at %.1f min lost 3 siege within %.1f min - no new ones for 10 min\n", pi,
                               now / 60000.0, (now - g_siege_st[pi].loss_t[0]) / 60000.0);
        }
    }
    g_siege_st[pi].nprev = ns;
    for (int i = 0; i < ns; i++) g_siege_st[pi].prev_id[i] = unit_get_serial(siege[i]);
    g_siege_st[pi].seen_t = now;
    siege_train(pl, pi, ns, now);
    // the game's computer player off: its siege is stations.c's (the pool SIEGE, with the force - THE SIEGE'S ESCORT);
    // the waves here took every siege weapon of its at an enemy tower with any 2 idle soldiers of the map as escorts
    // (the player 2026-11-16: "sometimes siege attacks completly alone, huge waste of resources" - his P3, minute 132-136:
    // two waves, 3 siege lost within 5 minutes)
    if (ns < 1 || !GAME_AI(pi)) return;
    sx /= (float)ns; sy /= (float)ns;
    // target: a breach wall of one of our subgroups, else the nearest known defence we outrange
    ee_unit *t = NULL; float best = 1e30f;
    for (int k = 0; k < 64; k++) {
        if (!g_breaches[k].sg || g_breaches[k].pl != pl) continue;
        ee_unit *w = wall_at(pl, g_breaches[k].x, g_breaches[k].y);
        float d = vec2_dist2(v2((float)g_breaches[k].x, (float)g_breaches[k].y), v2(sx, sy));
        if (w && d < best) { best = d; t = w; }
    }
    if (!t && g_ar_breach[pi].on) {   // the force's breach: what holds the position, the nearest to the stand-off first - walls and
        // gates (they don't shoot), defences and shooters (artillery, archers, gunners) the siege outranges
        ivec2 f = g_ar_breach[pi].focus, so = g_ar_breach[pi].standoff;
        for (struct grid_it it = grid_it_box(f.x, f.y, AR_BREACH_R, 1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            ee_player *o = unit_get_owner(u);
            if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(u) || !seen_by(u, pl)) continue;
            ivec2 p = unit_get_tile(u);
            if (ivec2_dist2(p, f) > AR_BREACH_R * AR_BREACH_R) continue;
            int type = unit_type_get_id(it.td), fam = unit_type_get_class_id(it.td);
            float rg = 0, at = 0;
            if (is_wall(type) || fam == CLS_GATE) rg = 0;
            else if (class_is_building(fam)) { if (!defence_stats(u, &rg, &at) || at <= 0) continue; }
            else if (fam == CLS_LAND && unit_type_get_attack(it.td) > 0) {
                ee_unit_stats *es = unit_get_stats(u);
                rg = es ? unit_stats_get_range(es) : unit_type_get_range(it.td);
                if (rg < 3.0f) continue;   // the melee are the force's
            } else continue;
            if (rg + 0.5f >= srange) continue;
            float dd = (float)ivec2_dist2(p, so);
            if (dd < best) { best = dd; t = u; }
        }
    }
    if (!t) {
        threat_refresh(pl, now);
        for (int k = 0; k < g_threat[pi].n; k++) {
            struct defence *d = &g_threat[pi].d[k];
            if (d->range + 0.5f >= srange) continue;
            float dd = vec2_dist2(v2((float)d->x, (float)d->y), v2(sx, sy));
            if (dd < best) { best = dd; t = unit_at(d->x, d->y, d->type); }
        }
    }
    if (!t) return;
    int tx = unit_get_x(t), ty = unit_get_y(t);
    // firing position: range - 0.7 from the target, facing the siege, outside every other known defence
    // (the direction rotated by fixed steps, no trigonometry: the C runtime's sin/cos may differ between Windows
    // versions, and in multiplayer every PC must decide the same)
    static const float k_cos15[7] = { 1.0f, 0.96592583f, 0.86602540f, 0.70710678f, 0.5f, 0.25881905f, 0.0f };
    static const float k_sin15[7] = { 0.0f, 0.25881905f, 0.5f, 0.70710678f, 0.86602540f, 0.96592583f, 1.0f };
    float ux = sx - (float)tx, uy = sy - (float)ty, ul = sqrtf(ux * ux + uy * uy), r = srange - 0.7f, px = 0, py = 0;
    if (ul > 0) { ux /= ul; uy /= ul; } else { ux = 1; uy = 0; }
    int found = 0;
    for (int k = 0; k <= 12 && !found; k++) {
        int st = (k + 1) / 2;   // 0, +-15, +-30 ... +-90 degrees
        float c = k_cos15[st], s = k & 1 ? k_sin15[st] : -k_sin15[st];
        px = (float)tx + 0.5f + r * (ux * c - uy * s); py = (float)ty + 0.5f + r * (ux * s + uy * c);
        found = !covered(pi, px, py, tx, ty);
    }
    if (!found) return;
    int changed = tx != g_siege_st[pi].tx || ty != g_siege_st[pi].ty;
    g_siege_st[pi].tx = tx; g_siege_st[pi].ty = ty; g_siege_st[pi].ttype = unit_type_id(t);
    g_siege_st[pi].px = (int)px; g_siege_st[pi].py = (int)py;
    // WAVES: every siege weapon used to be sent to the firing position the moment it existed - one by one, without
    // escorts, through the player's army camped outside the town (user's game: "1 ordered, 0 escorts" again and
    // again, 45 Howitzers of P3 lost). Now they gather at the town (the drop site nearest the target, 3 tiles back)
    // and go together: at least 3 (or all it wants, if fewer), at least 2 idle soldiers along, and no enemy soldiers
    // at the firing position or on the way there. While a wave is out (siege attacking the target or on the way),
    // newcomers wait for the next one.
    ivec2 d;
    float gx, gy;
    if (g_ar_breach[pi].on) { gx = (float)g_ar_breach[pi].standoff.x + 0.5f; gy = (float)g_ar_breach[pi].standoff.y + 0.5f; }   // the force's stand-off
    else {
        if (!nearest_drop(pl, iv2(tx, ty), 0, &d)) return;
        gx = (float)d.x - (float)tx; gy = (float)d.y - (float)ty;
        float gl = sqrtf(gx * gx + gy * gy);
        if (gl > 0) { gx = (float)d.x + 0.5f + gx / gl * 3.0f; gy = (float)d.y + 0.5f + gy / gl * 3.0f; }
        else { gx = (float)d.x + 0.5f; gy = (float)d.y + 0.5f; }
    }
    ee_unit *out[MAXS];
    ee_unit *home[MAXS];
    ee_unit *away[MAXS]; int nout = 0, nhome = 0, naway = 0;
    for (int i = 0; i < ns; i++) {
        ee_unit *u = siege[i];
        ee_goal *g = unit_get_goal(u);
        float ox = (float)unit_get_x(u) + 0.5f - px, oy = (float)unit_get_y(u) + 0.5f - py;
        float hx = (float)unit_get_x(u) + 0.5f - gx, hy = (float)unit_get_y(u) + 0.5f - gy;
        int committed = (g && goal_is_attack(g) && goal_get_target(g) == t) || ox * ox + oy * oy <= 9.0f ||
                        (g && goal_is_location(g) && fabsf(goal_get_dest_x(g) - px) < 2 && fabsf(goal_get_dest_y(g) - py) < 2);
        if (committed && !changed) out[nout++] = u;
        else if (hx * hx + hy * hy <= 25.0f) home[nhome++] = u;
        else away[naway++] = u;
    }
    int launched = 0, need = siege_want(pl, pi);
    if (need > 3) need = 3;
    if (need < 2) need = 2;
    // the wave out: keep it at it (attack once there)
    for (int i = 0; i < nout; i++) {
        ee_unit *u = out[i];
        ee_goal *g = unit_get_goal(u);
        if (g && goal_is_attack(g) && goal_get_target(g) == t) continue;
        float ox = (float)unit_get_x(u) + 0.5f - px, oy = (float)unit_get_y(u) + 0.5f - py;
        if (ox * ox + oy * oy <= 4.0f) unit_goal(u, goal_attack(u, t), 0, 0x1F40);
    }
    g_siege_st[pi].wave = nout > 0;
    // the rest to the gathering point (not those walking there)
    for (int i = 0; i < naway; i++) {
        ee_unit *u = away[i];
        ee_goal *g = unit_get_goal(u);
        if (g && goal_is_location(g) && fabsf(goal_get_dest_x(g) - gx) < 2 && fabsf(goal_get_dest_y(g) - gy) < 2) continue;
        unit_goal(u, goal_move(gx, gy), 0, 0x1F40);
    }
    const char *hold = NULL;
    if (g_siege_st[pi].wave) hold = "a wave is out";
    else if (nhome < need) hold = "gathering";
    else if (raiders_near(pl, iv2((int)px, (int)py), 8) || path_raided(pl, (int)gx, (int)gy, (int)px, (int)py)) hold = "enemy soldiers on the way";
    // escorts: idle soldiers (no goal) along with a wave
    int want = nhome * 3 / 2 < 4 ? 4 : nhome * 3 / 2, escorts = 0, idle = 0;
    for (struct grid_it it = grid_it_all(1); idle < 2 && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_owner(u) != pl || unit_get_goal(u) || !unit_alive(u)) continue;
        int fam = unit_type_get_class_id(td);
        idle += fam == CLS_LAND && is_soldier(td);   // land soldiers (is_soldier: no citizens, siege, rams - the ram 158 was missed)
    }
    if (!hold && idle < 2 && !g_ar_breach[pi].on) hold = "no escorts";   // a breach's escort is the force at the stand-off
    if (hold) {
        if (strcmp(hold, "a wave is out")) g_siege_st[pi].held++;
        if (g_log && (changed || now / 60000 != g_siege_st[pi].logged_min) && strcmp(hold, "a wave is out") && g_siege_st[pi].logged < 80) {
            g_siege_st[pi].logged++;
            g_siege_st[pi].logged_min = now / 60000;
            fprintf(g_log, "# siege: P%u at %.1f min holds %d siege at %.0f,%.0f (%d there, %d wanted; %s) - target type %d at %d,%d\n",
                    pi, now / 60000.0, ns, gx, gy, nhome, need, hold, g_siege_st[pi].ttype, tx, ty);
        }
        return;
    }
    for (int i = 0; i < nhome; i++)
        launched += unit_goal(home[i], goal_move(px, py), 0, 0x1F40) && unit_goal(home[i], goal_attack(home[i], t), 1, 0x1F40);
    g_siege_st[pi].waves++;
    // escorts: idle soldiers (no goal) to the firing position (want <= 36 with nhome <= MAXS: MAXE never cuts it short -
    // the hand-written loop checked MAXE only per cell)
    for (struct grid_it it = grid_it_all(1); escorts < want && escorts < MAXE && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (unit_get_owner(u) != pl || unit_get_goal(u) || !unit_alive(u)) continue;
        int fam = unit_type_get_class_id(td);
        if (fam != CLS_LAND || !is_soldier(td)) continue;   // land soldiers only (no citizens, siege, rams - 158 too)
        float ex = (float)unit_get_x(u) - px, ey = (float)unit_get_y(u) - py;
        if (ex * ex + ey * ey < 9.0f) { escorts++; continue; }   // already there
        escorts += unit_goal(u, goal_move(px + (float)(escorts % 3) - 1.0f, py + (float)(escorts / 3 % 3) - 1.0f), 0, 0x1F40);
    }
    if (g_log && g_siege_st[pi].logged < 80) {
        g_siege_st[pi].logged++;
        fprintf(g_log, "# siege: P%u at %.1f min: a wave of %d siege (range %.1f) from %.0f,%.0f -> type %d at %d,%d from %.0f,%.0f; %d escorts\n",
                pi, now / 60000.0, launched, srange, gx, gy, g_siege_st[pi].ttype, tx, ty, px, py, escorts);
        fflush(g_log);
    }
}

internal void charge_tick(uint32_t now);
// asgtrace P [off] (test): log every state change (+0x1D0) of AI P's attack subgroups - class, state, mission, goal,
// members alive and their centre, waypoints, engaged members, what the members do (march/fight/other/idle)
internal player_set g_trace_mask;
internal struct { ee_attack_subgroup *sg; int state, goal_x, goal_y; } g_trace[64];
internal void asg_trace_tick(ee_player *pl, uint32_t now) {
    unsigned p = pslot(player_get_index(pl));
    if (!(g_trace_mask & (1u << p)) || !g_log) return;
    ee_combat_mgr *cbm = player_get_combat_mgr(pl); ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    if (!cmd) return;
    uint8_t *dq = attack_cmd_groups_at(cmd);
    unsigned first = deque_front(dq), cnt = deque_count(dq);
    for (unsigned k = 0; k < cnt && k < 32; k++) {
        ee_attack_group *g = deque_at(dq, first + k);
        for (ee_attack_subgroup **sp = g ? attack_group_get_subgroups_begin(g) : NULL; sp && sp < attack_group_get_subgroups_end(g); sp++) {
            ee_attack_subgroup *sg = *sp;
            if (!sg) continue;
            int st = attack_subgroup_get_state(sg), gx = attack_subgroup_get_goal_x(sg), gy = attack_subgroup_get_goal_y(sg), slot = -1, fre = -1;
            for (int q = 0; q < 64; q++) {
                if (g_trace[q].sg == sg) { slot = q; break; }
                if (!g_trace[q].sg && fre < 0) fre = q;
            }
            if (slot >= 0 && g_trace[slot].state == st && g_trace[slot].goal_x == gx && g_trace[slot].goal_y == gy) continue;
            if (slot < 0) { if (fre < 0) continue; slot = fre; g_trace[slot].sg = sg; g_trace[slot].state = -1; }
            int n = 0, walk = 0, fight = 0, other = 0, none = 0, engaged = 0;
            float cx = 0, cy = 0;
            for (ee_asg_unit **r = attack_subgroup_get_units_begin(sg); r && r < attack_subgroup_get_units_end(sg) && n < 1000; r++) {
                ee_unit *u = *r ? asg_unit_get_unit(*r) : NULL;
                ee_goal *gl;
                if (!u || !unit_alive(u)) continue;
                if (asg_unit_get_engaged(*r)) engaged++;
                n++; cx += (float)unit_get_x(u); cy += (float)unit_get_y(u);
                gl = unit_get_goal(u);
                if (!gl) none++;
                else if (goal_is_location(gl)) walk++;
                else if (goal_is_attack(gl)) fight++;
                else other++;
            }
            fprintf(g_log, "# asgtrace: P%u at %.2f min: group %u %s %p: state %d -> %d mission %d goal %d,%d; %d alive at %.0f,%.0f, "
                    "%u waypoints, %d engaged; %d march %d fight %d other %d idle", p, now / 60000.0, k, rtti_name(sg),
                    (void *)sg, g_trace[slot].state, st, attack_subgroup_get_mission(sg), gx, gy, n, n ? cx / n : 0.0f, n ? cy / n : 0.0f,
                    attack_subgroup_get_waypoints(sg), engaged, walk, fight, other, none);
            for (int w = 0; w < 2; w++) {   // the subgroup's target unit (+0x118) and the group's (+0x28 + 0x1C)
                ee_unit *t = w ? attack_group_get_target_unit(g) : attack_subgroup_get_target_unit(sg);
                ee_unit_type *ttd = t ? unit_get_type_data(t) : NULL;
                if (ttd) fprintf(g_log, "; %s target type %d at %d,%d hp %d", w ? "group" : "its", unit_type_get_id(ttd),
                                 unit_get_x(t), unit_get_y(t), unit_get_hp(t));
            }
            fprintf(g_log, "; group %p +28:", (void *)g);
            for (int o = 0x28; o < 0x6C; o += 4) fprintf(g_log, " %x", FIELD(g, o, unsigned));
            fputc('\n', g_log);
            g_trace[slot].state = st; g_trace[slot].goal_x = gx; g_trace[slot].goal_y = gy;
        }
    }
}
internal void cmd_asgtrace(char *out, const char *args) {
    int p = atoi(args);
    if (p <= 0 || p >= PLAYER_SLOTS) { REPLY("error: asgtrace P [off]\n"); return; }
    if (strstr(args, "off")) g_trace_mask &= ~(1u << p); else g_trace_mask |= 1u << p;
    REPLY("attack subgroup trace: mask %x\n", g_trace_mask);
}


internal void attack_log(ee_player *pl, uint32_t now);
internal void attack_tick(ee_player *pl, uint32_t now) {
    asg_trace_tick(pl, now);
    charge_tick(now);
    threat_refresh(pl, now);   // also with avoid_towers=0: the route log compares both
    citizen_attack_scan(pl, now);
    breach_prune(pl);
    siege_tick(pl, now);
    attack_log(pl, now);
}
// a vanilla player (game/players.c is_vanilla): the game's own AI - only the mod's log lines (army, battle statistics,
// spending, gathering, attack times), so the scorers see both sides
internal void vanilla_tick(ee_player *pl, uint32_t now) {
    econ_vanilla_log(pl, now);
    attack_log(pl, now);
}
// the army line every 5 minutes, the battle statistics every 10
internal void attack_log(ee_player *pl, uint32_t now) {
    {
        unsigned i = pslot(player_get_index(pl));
        if (g_log && now / 300000 != g_mil[i].last_log / 300000) {
            fprintf(g_log, "# army: P%u at %u min: %d soldiers; military requests %u, trained %u (substituted %u, saved for %u), "
                    "failed short of food %u wood %u stone %u gold %u iron %u; budget left %d/%d/%d/%d/%d\n", i, now / 60000,
                    army_size(pl), g_mil[i].req, g_mil[i].trained, g_mil[i].subs, g_mil[i].saving, g_mil[i].short_of[2], g_mil[i].short_of[3],
                    g_mil[i].short_of[4], g_mil[i].short_of[5], g_mil[i].short_of[6], (int)g_bud[i].mil[2],
                    (int)g_bud[i].mil[3], (int)g_bud[i].mil[4], (int)g_bud[i].mil[5], (int)g_bud[i].mil[6]);
            fprintf(g_log, "# army: P%u failed types:", i);
            for (int k = 0; k < 4; k++)
                if (g_mil[i].fcount[k])
                    fprintf(g_log, " type %d from %06x x%u", g_mil[i].ftype[k] & 0x7FF,
                            (unsigned)g_mil[i].ftype[k] >> 11, g_mil[i].fcount[k]);
            fputc('\n', g_log);
            fprintf(g_log, "# leash: P%u: enemies in tower range skipped as targets %u times; rams held back %u, aircraft out of reach ignored %u (all), siege trained %u, "
                    "failed %u, no factory %u; siege waves %u, lost %u, training paused %u times, held %u times\n", i,
                    g_leash_stats[i].skipped, g_ram_waits, g_air_skips, g_siege_train[i].trained, g_siege_train[i].failed,
                    g_siege_train[i].no_factory, g_siege_st[i].waves, g_siege_st[i].lost, g_siege_st[i].pauses, g_siege_st[i].held);
            memset(&g_mil[i], 0, sizeof g_mil[i]);
        }
        g_mil[i].last_log = now;
    }
    // battle statistics every 10 min: series n = Language.dll string 31201+n (1 buildings lost, 2 buildings
    // destroyed, 3 units killed, 4 units lost, 5 conversions, 7..11 resources, 12 epoch, 13 army, 14 citizens)
    static uint32_t last_stats[PLAYER_SLOTS];
    unsigned pi = pslot(player_get_index(pl));
    if (g_log && now / 600000 != last_stats[pi] / 600000) {
        // EEPlayerStatistics (player+0x4A8): series i at +0x18 + i*0x18 {?, begin, end, ..} of 8-byte samples,
        // latest value = first dword of the last sample (0x55DCD3)
        fprintf(g_log, "# battle: P%u at %u min:", pi, now / 60000);
        ee_player_stats *st = player_stats_at(pl);
        for (int k = 0; k < 30; k++) {
            uint8_t *b = player_stats_get_begin(st, k), *e = player_stats_get_end(st, k);
            int ok = b && e > b && (e - b) % STAT_POINT_BYTES == 0 && e - b < (1 << 20) &&
                     mem_readable(e - STAT_POINT_BYTES, 8);
            fprintf(g_log, " %d", ok ? FIELD(e, -STAT_POINT_BYTES, int) : 0);
        }
        fputc('\n', g_log);
        fflush(g_log);
    }
    last_stats[pi] = now;
}


// Engine guard: an attack subgroup's member records (+0x50 vector, record +0x44 = unit) are summed up by 0x4504FD ->
// 0x450554 (thiscall(stats, unit)) without a check. A record without its unit crashed there (read [0 + 0x34]) in a
// long game, one AI step after two AIs surrendered and attacks on them were called off (0x43033E with 1: the
// subgroups hand their units back, 0x455C90). Such a record is skipped and logged.
internal void __thiscall hook_group_stat(void *stats, ee_unit *unit) {
    if (!unit) {
        static int logged;
        if (g_log && logged < 20) {
            logged++;
            fprintf(g_log, "# engine guard: attack subgroup member without its unit skipped at %.1f min\n", game_time() / 60000.0);
            fflush(g_log);
        }
        return;
    }
    group_stat(stats, unit);
}

// The same records read without a check by each subgroup class's vf20 (members' stats into +0x160: 0x45AD2F, land
// 0x4472A9) - a crash at 0x45AD70 (read [0 + 0x2C]) in the user's game at 49.6 min, right after the guard above had
// skipped such a record (12 minutes after attacks were called off for an alliance), and five more readers of the
// pattern. Before vf20 runs, records without a unit leave the member vector (+0x54..+0x58; the records themselves are
// left alone, in case anything else still points at them).
internal void asg_purge(ee_attack_subgroup *sg) {
    ee_asg_unit **b = attack_subgroup_get_units_begin(sg); ee_asg_unit **e = attack_subgroup_get_units_end(sg); ee_asg_unit **w = b;
    if (!b || e < b || e - b > 4096) return;
    for (ee_asg_unit **r = b; r < e; r++)
        if (*r && asg_unit_get_unit(*r)) *w++ = *r;
    if (w == e) return;
    attack_subgroup_set_units_end(sg, w);
    static int logged;
    if (g_log && logged < 20) {
        logged++;
        fprintf(g_log, "# engine guard: %d attack subgroup members without their unit taken out at %.1f min\n", (int)(e - w),
                game_time() / 60000.0);
        fflush(g_log);
    }
}
// every attack subgroup of AI pl: before the mod calls its attacks off (0x43033E with 1, which reads the members first,
// 0x454B90) - with a record without its unit it crashed there at once (test: nullmember P off)
internal void asg_purge_all(ee_player *pl) {
    ee_combat_mgr *cbm = pl ? player_get_combat_mgr(pl) : NULL; ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    if (!cmd) return;
    uint8_t *dq = attack_cmd_groups_at(cmd);
    unsigned first = deque_front(dq), cnt = deque_count(dq);
    for (unsigned k = 0; k < cnt && k < 64; k++) {
        ee_attack_group *g = deque_at(dq, first + k);
        for (ee_attack_subgroup **sp = g ? attack_group_get_subgroups_begin(g) : NULL; sp && sp < attack_group_get_subgroups_end(g); sp++)
            if (*sp) asg_purge(*sp);
    }
}
internal void __thiscall hook_asg_stats(ee_attack_subgroup *sg) {
    asg_purge(sg);
    attack_subgroup_stats(sg);
}
internal void __thiscall hook_asg_land_stats(ee_attack_subgroup *sg) {
    asg_purge(sg);
    attack_subgroup_land_stats(sg);
}

// The same family, now reproducible: the reference save, P2's attack called off at 86.6 min (attack_retreat, or the
// test command calloff 2 1 - with and without honest_vision or landings) crashed every time. The call-off
// (0x43033E -> 0x46FD01) hands each unit of the attack back, and each one is offered to the attack groups at once
// (0x483ADE -> 0x4824BF -> 0x450E07 -> 0x453E10) - including groups the same call-off has just freed (their subgroup
// vectors garbage, a jump to 0). While the mod calls attacks off (g_in_calloff, diplo.c) no unit is offered: "not
// taken" (the caller only notes it), the unit stays free and the game assigns it on its next pass. The call-off's
// release of a subgroup (EECPAttackSubGroup::vf26 0x45B4FB, by 0x454B90) offers its units directly too (0x45B6B3,
// its answer not read): the player's game died there at a capitulation's call-off (2026-11-24, a jump to 0 under
// 0x453E10) - both call sites hooked.
internal int g_in_calloff;
internal unsigned g_calloff_skips;
internal int armies_refuses_offer(ee_attack_cmd *cmd, ee_unit *unit);   // armies.c: a mod-army player's land soldier - not taken
internal int fleet_own_ship(ee_player *pl, ee_unit *u);   // fleet.c: a warship of the mod's fleet - not taken
internal char __thiscall hook_unit_to_group(ee_attack_cmd *cmd, ee_unit *unit) {
    if (g_in_calloff) { g_calloff_skips++; return 0; }
    if (armies_refuses_offer(cmd, unit)) return 0;
    if (unit && fleet_own_ship(unit_get_owner(unit), unit)) return 0;   // fleet.c EVERY WARSHIP THE MOD'S
    if (own_transport(unit)) return 0;   // econ.c THE TRANSPORTS THE MOD'S
    char r = attack_cmd_unit_to_group(cmd, unit);
    if (r) census_join(unit_get_owner(unit));   // econ.c WHO DECIDES
    return r;
}

// WONDERS ([ai_base] wonder_reactions, default off - the player 2026-11-10: "it just baits the ai to its death"): a
// Wonder that appears is told to every other player (EECPCombatManager::wonder), and the game's AI throws its groups
// at an enemy's or sends them to its own; for the mod's players that answer is left out (theirs: wonders.c).
internal int g_wonder_reactions = 0;
internal void __thiscall hook_wonder(ee_combat_mgr *cm, ee_unit *u) {
    ee_player *pl = combat_mgr_get_player(cm);
    int skip = !g_wonder_reactions && pl && !is_vanilla(pl);
    if (g_log && pl && u)
        fprintf(g_log, "# wonder: P%d at %.1f min: a Wonder (type %d) of P%d - the game's answer %s\n", player_get_index(pl),
                game_time() / 60000.0, unit_type_id(u), unit_owner_index(u), skip ? "left out" : "runs");
    if (!skip) combat_mgr_wonder(cm, u);
}

// UNIT LIST: every unit - also the PathPoint markers (type 223) of an attack's route - sits in one list sorted by tile
// x (unit +8 -> node {next, prev}; the head the RTSDummyUnit at 0x918314, its +4 the first), re-sorted at each move
// (0x616F9D -> 0x5310B3) and walked by range searches (0x62FE01). The call-off frees a subgroup's PathPoints
// (EECPAttackSubGroup vf26 0x45B4FB -> the unit pool's release, EEComplexUnit vf13 0x5ED71E -> vf12 -> 0x628BC6) while
// they are still in that list (mIsValid +0x2B already 0, so the destructor's check stays quiet): the node is deleted,
// the neighbours keep pointing at the unit, the pool hands the memory out again (an arrow, a stone ball) and it is
// linked in elsewhere - the list gets a loop (the stalls: 0x5310B3 / 0x62FE01 spin for good) or a NULL link (crashes
// at 0x628D6F, 0x53110D, 0x531131). Older than the 2026-10-17 review (the DLL before it stalled too), set off by the
// mod's own call-offs at the safe point (attack_retreat then, citizen attacks, diplomacy). Guard: the node delete of both
// destructor parts (0x628BE7 in 0x628BC6, 0x628B7F in 0x628B58) first takes a unit still linked out of the list with the
// game's own unlink (0x628E29: the neighbours, or the head, get its links).
internal unsigned g_unlinked;
__attribute__((used)) void __cdecl unit_node_free(uint8_t **node, ee_unit *u) {
    if (!node || (!node[0] && !node[1]) || ((uint8_t **)unit_get_list_node(u)) != node) return;
    unit_unlink(u);
    if (g_log && g_unlinked++ < 5) {
        ee_unit_type *td = unit_get_type_data(u);
        fprintf(g_log, "# engine guard: a unit (type %d) freed while still in the unit list - taken out at %.1f min\n",
                td ? unit_type_get_id(td) : -1, game_time() / 60000.0);
    }
}
__attribute__((used)) uintptr_t g_op_delete;   // game_op_delete(), set with the hooks
__attribute__((naked, used)) void unit_node_free_thunk(void) {   // at the call of operator delete(node), ESI = the unit
    X86_THUNK(
        "pushal\n\t"
        "pushl %esi\n\t"
        "pushl 40(%esp)\n\t"          // the node (the pushed argument: 32 pushal + 4 esi + 4 return address)
        "call _unit_node_free\n\t"
        "addl $8, %esp\n\t"
        "popal\n\t"
        "movl _g_op_delete, %eax\n\t"  // data_unit_fn_op_delete (eax is free: the delete's result is not used)
        "jmp *%eax\n\t");
}

// The units are reference counted (+4; 0x4FCAD3 releases one: above 1 the count goes down, else vf13) and come from a
// pool (0x9413B0, 0x348 bytes each): EEComplexUnit vf13 (0x5ED71E) runs vf12 (0x628BC6 deletes the list node, sets
// +0x2A) and gives the memory back. An attack subgroup that still holds a unit already given back releases it again
// (seen from 0x482028 under the subgroups' vf85 and from the world's deferred deletions 0x53066A, the count already
// 0): the pool then holds it twice and hands one memory out to two units - one of them is reset while it is linked
// (0x628CDD from the projectile set-up 0x5EA105), the unit list loops or breaks as above. Once the memory is out again
// such a stale release hits a live unit (mIsValid +0x2B still 1: a unit is taken out of the game - 0x628B8E, mIsValid
// 0 - before its last release; 0 such releases in normal play). Guard: a release of a unit that is back in the pool
// (+0x2A set, no node - kept until the pool's reset on reuse) or still in the game is skipped - whatever its count:
// the last release leaves it at 1 (0x4FCAD3 calls vf13 without counting down), and the strong anti-air's 88mm guns
// came back with 1 (2026-11-12, massed raids, deterministic on two seeds: a crash at 0x53110D and a hang spinning in
// the heap under the list's re-sort). A gun going up was given back by a dying citizen's cleanup (EEComplexUnit vf1
// 0x5E91C3, its held units at +0x58) while builders' orders still held it; each order's end (EEUGBuildRepair's
// destructor 0x60BC04) released it again, the count 1 let it through, and the pool handed its memory to the next
// building - a concrete tower linked in after a B-29 that still pointed at it.
internal unsigned g_release_again;
internal void __thiscall hook_unit_release(ee_unit *u) {
    int again = unit_get_released(u) == 1 && !unit_get_list_node(u), live = unit_get_valid(u) != 0;
    if (again || live) {
        if (g_log && g_release_again++ < 10) {
            ee_unit_type *td = unit_get_type_data(u);
            fprintf(g_log, "# engine guard: a unit (type %d) %s - not given back to the pool at %.1f min\n", td ? unit_type_get_id(td) : -1,
                    again ? "released a second time" : "released while still in the game", game_time() / 60000.0);
        }
        return;
    }
    ee_complex_unit_release(u);   // the class's own (the slot holds this hook)
}

// RANGE SORT: 0x630466 (under EEUnitClass vf48 0x620122, a unit's look at the enemies around it) sorts the enemies in
// its range by 0x62D5A4(unit, enemy) (a distance) with std::sort (0x63A355; 0x63AB78 / 0x63B79D). Its unguarded
// partition (0x63B9E5) compares a key just computed on the x87 stack (80 bits) with the pivot's, stored as a float: the
// pivot can compare greater than itself, and the scan runs off the array - a crash at 0x62D5AC reading 0x88000F20 /
// 0x8C000F8D (6 of 360 games against the base AI with more citizens, deterministic: it takes 17+ enemies in range,
// below that the game's insertion sort is guarded). Replaced by an insertion sort on keys computed once (floats), ties
// kept in their order - the order of the game's insertion sort.
internal void __cdecl hook_range_sort(void **b, void **e, ee_unit *unit) {
    int n = b && e > b ? (int)(e - b) : 0;
    if (n < 2) return;
    if (n > 1024) { range_sort(b, e, unit); return; }
    static float key[1024];   // the simulation's thread only
    for (int i = 0; i < n; i++) key[i] = unit_distance(unit, b[i]);
    for (int i = 1; i < n; i++) {
        float k = key[i];
        void *v = b[i];
        int j = i;
        for (; j > 0 && key[j - 1] > k; j--) { key[j] = key[j - 1]; b[j] = b[j - 1]; }
        key[j] = k; b[j] = v;
    }
}

// A unit whose goal says 0xFBA (+0x1E8 -> +0x24) but whose goal object (+0x1F0) is not of the class that goal id
// belongs to: 0x5ED24B dynamic_casts +0x1F0 (0x5ED9B4) and calls 0x60FE7E on the result unchecked - NULL, read at
// +0x38 (0x60FED3). Seen with workforce_plan ARMY in one Tournament Islands Huge game (3 of 3 runs at minute 31). The
// guard answers "no" for a NULL goal, as the cast's own failure would mean (the branch then changes nothing).
internal unsigned g_goal_cast_null;
internal char __thiscall hook_goal_cast(ee_goal *goal, void *unit) {
    if (goal) return goal_fits(goal, unit);
    if (g_log && g_goal_cast_null++ < 5)
        fprintf(g_log, "# engine guard: a unit's goal 0xFBA without its goal object (type %d) at %.1f min - skipped\n",
                unit_type_id(unit), game_time() / 60000.0);
    return 0;
}
// A unit in the move state (8000) whose goal list is empty: EEUnitClass::vf29's case reads through its goal object
// (+0x1F0) unchecked - a crash at 0x61B2E5 (the player's game of 2026-11-13, 227 minutes, 6 players). What empties it
// under a moving unit is not known yet; the guard sends such a unit to the case's own end for goals run out: idle
// (set_state 5000), as if its last goal were done.
internal unsigned g_move_goal_null;
__attribute__((used)) uintptr_t __stdcall move_goal_null(ee_unit *u) {
    if (g_log && g_move_goal_null++ < 5)
        fprintf(g_log, "# engine guard: P%d's unit (type %d) moving without a goal at %.1f min - set idle\n",
                unit_owner_index(u), unit_type_id(u),
                game_time() / 60000.0);
    return g_move_goal_idle;
}
// called in place of mov ecx, [esi+0x1F0] (hooks.c patch_move_goal): ecx the goal object; with none the return goes to
// the case's idle branch instead (move_goal_null's answer, written over the return address above pushal's 32 bytes)
__attribute__((naked, used)) void move_goal_thunk(void) {
    X86_THUNK(
        "movl 0x1F0(%esi), %ecx\n\t"
        "testl %ecx, %ecx\n\t"
        "jz 1f\n\t"
        "ret\n\t"
        "1:\n\t"
        "pushal\n\t"
        "pushl %esi\n\t"
        "call _move_goal_null@4\n\t"
        "movl %eax, 32(%esp)\n\t"
        "popal\n\t"
        "ret\n\t");
}
internal void attack_install(void) {
    BOOL cast_guard = patch_goal_fits(hook_goal_cast);
    if (g_log) fprintf(g_log, "# engine guard: goal 0xFBA without its object %s\n", cast_guard ? "ok" : "FAILED");
    if (g_log) fprintf(g_log, "# engine guard: a moving unit without a goal %s\n", patch_move_goal(move_goal_thunk) ? "ok" : "FAILED");
    g_op_delete = game_op_delete();
    BOOL sort_guard = patch_range_sort(hook_range_sort);
    if (g_log) fprintf(g_log, "# engine guard: the range sort %s\n", sort_guard ? "ok" : "FAILED");
    int list_guard = patch_unit_node_free(unit_node_free_thunk, NULL) + patch_unit_release(hook_unit_release);
    if (g_log) fprintf(g_log, "# engine guard: units freed while in the unit list or twice %d/3\n", list_guard);
    BOOL stat_guard = patch_group_stat(hook_group_stat);
    int sg_guard = patch_asg_land_stats(hook_asg_land_stats) + patch_asg_stats(hook_asg_stats, NULL);
    if (g_log) fprintf(g_log, "# engine guard: attack subgroup stats %d/7\n", sg_guard);
    if (g_log) fprintf(g_log, "# engine guard: attack subgroup members %s\n", stat_guard ? "ok" : "FAILED");
    int add_guard = patch_unit_to_group(hook_unit_to_group, NULL);
    if (g_log) fprintf(g_log, "# engine guard: no unit offered to attack groups during a call-off %d/2\n", add_guard);
    g_wonder_reactions = g_set_ai[1].wonder_reactions;
    if (!patch_wonder(hook_wonder) && g_log) fprintf(g_log, "# wonder: the combat manager's Wonder answer not hooked - the game's stays\n");
    g_bk_res = g_set_ai[1].bunker_reserve;
    bunker_install();   // bunker.c
    BOOL repair = patch_repair_goal(hook_repair_goal);
    if (g_log) fprintf(g_log, "# repairs under attack: refused (hook %s)\n", repair ? "ok" : "FAILED");
    g_avoid_weight = g_set_ai[1].avoid_towers_weight;
    g_avoid_margin = g_set_ai[1].avoid_towers_margin;
    g_weak_radius = g_set_ai[1].attack_weak_spot_radius;
    g_citizen_attacks = g_set_ai[1].citizen_attacks;
    int a = patch_route_cost(hook_route_cost);
    int b = patch_asg_route(hook_asg_route);
    int c = patch_asg_route_done(hook_asg_route_done);
    int nd = 0, d = patch_asgu_score(hook_asgu_score, &nd) == nd;   // land unit records: base, hero, priests and prophets
    if (g_log) fprintf(g_log, "# attack routing: weight=%d margin=%d radius=%d hooks %d/4\n",
                       g_avoid_weight, g_avoid_margin, g_weak_radius, a + b + c + d);
}

// threat <player>: the enemy defences this AI knows about
internal void cmd_threat(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no AI player %d\n", p); return; }
    threat_refresh(pl, 0);
    REPLY("P%d knows %d enemy defences (route steps costed %u, penalised %u)\n", p, g_threat[p].n,
          g_route_stats[p].calls, g_route_stats[p].penalised);
    for (int k = 0; k < g_threat[p].n; k++) {
        struct defence *d = &g_threat[p].d[k];
        REPLY("  type %3d of P%d at %d,%d range %.1f attack %.0f\n", d->type, d->owner, d->x, d->y, d->range, d->attack);
    }
}

// attacks P (test): AI P's attack groups - target, and per subgroup its class, members alive and their centre, and how
// many of them march (EEUGLocation), fight (EEUGAttackUnit), sit in or wait for a transport, or do nothing
internal void cmd_attacks(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p > 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_combat_mgr *cbm = pl ? player_get_combat_mgr(pl) : NULL; ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    if (!cmd) { REPLY("error: no AI player %d with an attack commander\n", p); return; }
    uint8_t *dq = attack_cmd_groups_at(cmd);
    unsigned first = deque_front(dq), cnt = deque_count(dq);
    REPLY("P%d: %u attack groups, next attack at %.1f min\n", p, cnt, player_get_next_attack(pl) / 60000.0);
    for (unsigned k = 0; k < cnt && k < 64; k++) {
        ee_attack_group *g = deque_at(dq, first + k);
        ee_player *target = g ? attack_group_get_target(g) : NULL;
        if (!g) continue;
        int ns = 0;
        for (ee_attack_subgroup **sp = attack_group_get_subgroups_begin(g); sp && sp < attack_group_get_subgroups_end(g); sp++) ns++;
        REPLY(" group %u: target P%d, %d subgroups\n", k, target ? player_get_index(target) : -1, ns);
        for (ee_attack_subgroup **sp = attack_group_get_subgroups_begin(g); sp && sp < attack_group_get_subgroups_end(g); sp++) {
            if (!*sp) continue;
            int n = 0, walk = 0, fight = 0, other = 0, none = 0, engaged = 0;
            float cx = 0, cy = 0;
            ee_asg_unit **b = attack_subgroup_get_units_begin(*sp); ee_asg_unit **e = attack_subgroup_get_units_end(*sp);
            for (ee_asg_unit **r = b; b && r < e && n < 1000; r++) {
                ee_unit *u = *r ? asg_unit_get_unit(*r) : NULL;
                ee_goal *gl;
                if (!u || !unit_alive(u)) continue;
                if (asg_unit_get_engaged(*r)) engaged++;
                n++; cx += (float)unit_get_x(u); cy += (float)unit_get_y(u);
                gl = unit_get_goal(u);
                if (!gl) none++;
                else if (goal_is_location(gl)) walk++;
                else if (goal_is_attack(gl)) fight++;
                else other++;
            }
            const char *cls = rtti_name(*sp);
            REPLY("   %-28s %3d alive at %.0f,%.0f: %d march, %d fight, %d other, %d idle\n", cls, n,
                  n ? cx / n : 0.0f, n ? cy / n : 0.0f, walk, fight, other, none);
            ee_attack_subgroup *sg = *sp;
            REPLY("     state %d mission %d, goal %d,%d, %u waypoints, at %d,%d, %d engaged\n",
                  attack_subgroup_get_state(sg), attack_subgroup_get_mission(sg), attack_subgroup_get_goal_x(sg), attack_subgroup_get_goal_y(sg),
                  attack_subgroup_get_waypoints(sg), attack_subgroup_get_x(sg), attack_subgroup_get_y(sg), engaged);
            if (n && strstr(args, "raw")) {   // the subgroup's fields as dwords, to compare over time
                for (ee_asg_unit **r = b; b && r < e; r++) {   // each member: type, tile, goal (and its target)
                    ee_unit *u = *r ? asg_unit_get_unit(*r) : NULL;
                    if (!u || !unit_alive(u)) continue;
                    ee_goal *gl = unit_get_goal(u);
                    ee_unit *t = NULL;
                    if (gl && goal_is_attack(gl)) t = goal_get_target(gl);
                    REPLY("       %d at %d,%d hp %d: %s", unit_type_id(u),
                          unit_get_x(u), unit_get_y(u), unit_get_hp(u), gl ? rtti_name(gl) : "-");
                    if (t) REPLY(" P%d's %d (family %d) at %d,%d", unit_owner_index(t),
                                 unit_type_id(t), unit_type_get_class_id(unit_get_type_data(t)),
                                 unit_get_x(t), unit_get_y(t));
                    REPLY(" rec+48 %08x\n", (unsigned)(uintptr_t)asg_unit_get_engaged(*r));
                }
                for (int o = 0x100; o < 0x260; o += 0x20) {
                    REPLY("     %03x:", o);
                    for (int q = 0; q < 0x20; q += 4) REPLY(" %08x", FIELD(sg, o + q, unsigned));
                    REPLY("\n");
                }
            }
        }
    }
}

// a ship or an aircraft, by the class of its type data (bunkers, outposts and two test commands pick land soldiers by
// it). Until 2026-10-25 it tested the classes 11..17 - bombs, missiles, priests, the land and helicopter transports -
// so a fortress took ships and aircraft near it as candidates and left priests and strategist heroes out. Head-to-head
// (h2h.sh, tests/scenarios/lowpop.eeai, 20 seeds, the old test for one AI of each game): B - A soldiers -0.65 (se 1.0),
// kills +1.3 (se 4.0), losses -1.7 (se 4.0), none lost - no difference either way; the right classes stay.
internal int is_ship_or_air(ee_unit_type *td) {
    switch (unit_type_get_class_id(td)) {
    case CLS_NAVAL: case CLS_SUBMERGED_NAVAL: case CLS_NAVAL_TRANSPORT: case CLS_NAVAL_BUILDING: case CLS_NAVAL_CITIZEN:
    case CLS_AIRPLANE: case CLS_HELICOPTER: case CLS_HELICOPTER_TRANSPORT: case CLS_HELICOPTER_PRIEST:
        return 1;
    default:
        return 0;
    }
}

// a new game (the game start hook): subgroups, units and times of the last game - a breach, a citizen's hit points
// (hurt_note: a new citizen at a dead one's address seemed hurt), a traced subgroup, a pending call-off's reason
internal void attack_new_game(void) {
    for (int i = 0; i < PLAYER_SLOTS; i++) { list_free(g_threat[i].d); g_threat[i].n = 0; g_threat[i].refreshed = 0; }
    memset(g_breaches, 0, sizeof g_breaches);
    memset(g_route_stats, 0, sizeof g_route_stats);
    memset(g_cancel_why, 0, sizeof g_cancel_why);
    memset(g_leash_stats, 0, sizeof g_leash_stats);
    memset(g_siege_st, 0, sizeof g_siege_st);
    memset(g_hurt, 0, sizeof g_hurt);
    memset(g_cit_hp, 0, sizeof g_cit_hp);
    memset(g_hurt_count, 0, sizeof g_hurt_count);
    memset(g_cit_stats, 0, sizeof g_cit_stats);
    memset(g_repair_refused, 0, sizeof g_repair_refused);
    memset(g_repair_walking, 0, sizeof g_repair_walking);
    memset(g_repair_unsafe, 0, sizeof g_repair_unsafe);
    memset(g_siege_train, 0, sizeof g_siege_train);
    memset(g_trace, 0, sizeof g_trace);
}
