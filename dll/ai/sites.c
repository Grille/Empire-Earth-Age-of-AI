// SITES: the resource manager's site searches - mines (0x48C204), food (0x48BBA8), wood - and its field and hunt
// lists, hooked. The originals take the FIRST acceptable site in zone order, anywhere on the map, and only check for
// enemies at the site itself - the game's pathfinding then walks citizens straight through enemy defences
// (observed: red mining iron under yellow's towers 25 tiles away, losing its workforce). Here a site behind known
// enemy towers is refused (avoid_towers_citizens, attack.c site_danger), a mine is the free one nearest to a drop
// site (mine_choice), a bush the one nearest to a drop site (food_plan, food.c), an overseas mine search gets only
// a mine overseas (overseas_mines). (safe_sites - the nearest site to the base within site_max_distance, the
// leftover pass only to mines short of workers - removed: docs/experiments.md.) Included by eeaimod.c before econ.c.

internal int g_site_max_dist = 20;   // tiles from the base, ageofai.ini [ai_base] site_max_distance (econ.c: the wild food counted)

internal int site_danger(ee_player *pl, ee_unit *site, int food);   // attack.c: known enemy towers on the way
internal int tv_unsafe(unsigned idx, int x, int y);   // territories.c: the tile's territory is being lost for that AI
internal int tv_refuge(ee_player *pl, unsigned idx, ivec2 p, ivec2 *out);   // TVF_...
enum { TVF_NONE, TVF_SITE, TVF_ASIDE, TVF_STAY };   // nowhere to go; to a drop site; only out of the enemy's reach; no way that doesn't lead through the enemy: it stays
internal void tv_count(unsigned idx, int what);
internal void tv_count_way(unsigned idx, int what);
#define TV_REACH 30               // a fortress this near takes the citizens of a territory being lost
internal int overrun_at(ee_player *pl, ivec2 p);   // attack.c: WHERE THE FLIGHT TAKES THEM FROM
internal int site_danger_res(ee_player *pl, ee_unit *site, int food, int res);   // attack.c: res 2 food .. 6 iron
internal ee_unit *food_near_pick(ee_resource_mgr *rm, int near_base, ee_unit *unit);   // food.c (food_plan NEAR)
internal ee_unit *food_bush(ee_player *pl, ee_resource_mgr *rm, ee_unit *u, int max_d2);   // food.c: the free bush nearest to a food drop site
internal unsigned g_site_refused[PLAYER_SLOTS];   // dangerous sites the searches refused (logged by attack.c)
internal unsigned g_site_why[PLAYER_SLOTS][3];    // DIAG: why the danger test said so - raiders near, citizens hurt near, the way (ecolog.c)

internal int route_safe(void *bm, ivec2 base, ivec2 to) {
    ivec2 d = ivec2_sub(to, base);
    int len = (int)sqrtf((float)ivec2_len2(d));
    for (int t = 3; t < len; t += 2)   // skip the first tiles: our own base
        if (build_mgr_enemy_near(bm, base.x + d.x * t / len, base.y + d.y * t / len)) return 0;
    return 1;
}

// Drop sites of a player from the unit grid: Town Center, Capitol, Settlement (also the single player one) take
// everything, Granary (also the improved one) only food. Up to `max` entries.
struct drop { ivec2 p; int food; ee_unit *u; int id; };   // a drop site: its tile, a granary (food only), the building
internal int drop_sites(ee_player *pl, struct drop *out, int max) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) return 0;
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_owner(u) != pl || n >= max) continue;
        int t = unit_type_get_id(td), food = t == UT(B_GRANARY) || t == UT(B_GRANARY_IMPROVED);
        if (!food && !UT_IN(t, UT_TOWNS, UT_X_SINGLE_PLAYER_SETTLEMENT)) continue;
        out[n].p = unit_get_tile(u); out[n].food = food; out[n].u = u; out[n].id = unit_get_serial(u);
        n++;
    }
    return n;
}
internal int drop_dist(const struct drop *d, int nd, ivec2 p, int food) {   // whole tiles to the nearest
    int best = 999;
    for (int i = 0; i < nd; i++) {
        if (d[i].food && !food) continue;
        int r = (int)sqrtf((float)ivec2_dist2(d[i].p, p));
        if (r < best) best = r;
    }
    return best;
}
// a cached drop site's building if it still stands: found among the units on its tile's grid cell with its serial -
// the address alone may be another unit's by now (g_drops is up to 5 s old), and a gone one's memory isn't read
internal ee_unit *drop_unit(const struct drop *d) {
    for (struct grid_it it = grid_it_box(d->p.x, d->p.y, 0, 1); d->u && grid_it_next(&it); )
        if (it.u == d->u) return unit_get_serial(it.u) == d->id && unit_alive(it.u) ? it.u : NULL;
    return NULL;
}

// MINE CHOICE (no switch since 2026-11-27; it was [ai_base] mine_choice): the original mine search takes the first acceptable mine in
// reverse zone order - with mines next to its town centers free, P2 sent 20 citizens to iron 35 tiles from any drop
// site (3-5 iron per worker-minute against 10-12 for wood next door). Mines are practically endless (300000), so the
// walk decides the income: take the free mine nearest to one of the AI's drop sites (Town Center, Capitol,
// Settlement) instead, with the original's checks (active zone, explored, gatherer cap, no enemy near, the unit's
// continent) and no known enemy on the straight way from that drop site. Nothing found -> the original search.
// MINE CROWDS (no switch since 2026-11-27, it was [ai_base] mine_crowds; the player 2026-10-27 on the save "standing army": very many
// villagers overassigned to mines): the game counts a mine's gatherers (0x52E772, from the unit's +0x1F8 the site it
// works, set when it starts) only while they work - at most the cap (6); the citizens walking there or waiting beside
// it for a place are not counted, so every search (the game's and select_mine_near_drop) saw the mine free and sent
// more: P6 at minute 595 had 86 citizens on one gold mine, 33 and 30 on two others, while dozens of its mines had
// nobody. Here a mine counts as full when its gatherer count or the AI's own citizens aiming at it (their gather goal's
// site, counted every 2 s, a pick added at once) reach the cap, and every 10 s the citizens beyond the cap at a mine
// (the farthest from it first, 20 at most) go to the nearest free mine of the same kind.
// A BUSH THE SAME (the player 2026-11-29, his game: 8 citizens on one forage patch): its gatherers are counted by the
// game the same way, so the bush searches (food.c food_bush - the hunters' next site, PULL, NEAR -, the game's own
// food search) handed a patch with 6 citizens out again while some of them walked to unload. The aim counts forage
// bushes too, a bush counts as full the same way, and those beyond the cap go to the nearest free bush.
internal int aim_site(ee_unit *s) {   // a site the aim counts: a mine, a forage bush (no animal: the hunters' own crowd, work.c)
    int r = s ? unit_get_resource(s) : 0;
    return (r >= 4 && r <= 6) || (r == 2 && unit_type_id(s) == UT(RES_FORAGE_BUSH));
}
// a site by its address and serial (id): a gone bush's address may be another site's before the next count
internal struct aim_st { uint32_t t; int n; ee_unit **s; int *id; uint16_t *c; } g_aim[PLAYER_SLOTS];
internal int aim_room(struct aim_st *a) { return list_room(a->s, a->n + 1) && list_room(a->id, a->n + 1) && list_room(a->c, a->n + 1); }
internal void aim_count(ee_player *pl, unsigned pi) {
    struct aim_st *a = &g_aim[pslot(pi)];
    uint32_t now = game_time();
    if (a->t && now >= a->t && now - a->t < 2000) return;
    a->t = now ? now : 1;
    a->n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !is_citizen_type(unit_type_get_id(it.td))) continue;
        ee_goal *g = unit_get_goal(u);
        ee_unit *s = g && !strcmp(rtti_name(g), "EEUGGather@@") ? goal_get_site(g) : NULL;
        if (!aim_site(s)) continue;
        int k, id = unit_get_serial(s);
        for (k = 0; k < a->n && (a->s[k] != s || a->id[k] != id); k++) ;
        if (k == a->n) { if (!aim_room(a)) continue; a->s[k] = s; a->id[k] = id; a->c[k] = 0; a->n++; }
        a->c[k]++;
    }
}
internal unsigned aim_of(unsigned pi, ee_unit *s) {
    struct aim_st *a = &g_aim[pslot(pi)];
    int id = s ? unit_get_serial(s) : 0;
    for (int k = 0; k < a->n; k++) if (a->s[k] == s && a->id[k] == id) return a->c[k];
    return 0;
}
internal void aim_add(unsigned pi, ee_unit *s) {
    struct aim_st *a = &g_aim[pslot(pi)];
    int k, id = s ? unit_get_serial(s) : 0;
    for (k = 0; k < a->n && (a->s[k] != s || a->id[k] != id); k++) ;
    if (k == a->n) { if (!aim_room(a)) return; a->s[k] = s; a->id[k] = id; a->c[k] = 0; a->n++; }
    a->c[k]++;
}
internal struct { ee_player *pl; uint32_t t; int n; struct drop d[512]; } g_drops[PLAYER_SLOTS];
internal void drops_cached(ee_player *pl) {
    unsigned pi = pslot(player_get_index(pl));
    uint32_t now = game_time();
    if (g_drops[pi].pl != pl || now < g_drops[pi].t || now - g_drops[pi].t > 5000) {   // cached 5 s
        g_drops[pi].pl = pl; g_drops[pi].t = now;
        g_drops[pi].n = drop_sites(pl, g_drops[pi].d, 512);   // 64 until 2026-11-15: an AI with more had drop sites nobody knew of
    }
}
// the nearest of player pi's cached drop sites to p (food: granaries count too): its squared distance, 0x7FFFFFFF
// none; *k its index (k may be NULL) - the first of equally near ones
internal int drop_nearest(unsigned pi, ivec2 p, int food, int *k) {
    int best = 0x7FFFFFFF;
    for (int i = 0; i < g_drops[pi].n; i++) {
        const struct drop *d = &g_drops[pi].d[i];
        int d2 = ivec2_dist2(d->p, p);
        if ((d->food && !food) || d2 >= best) continue;
        best = d2;
        if (k) *k = i;
    }
    return best;
}
internal int nearest_drop(ee_player *pl, ivec2 p, int food, ivec2 *out) {   // its tile into *out; 0: none
    drops_cached(pl);
    unsigned pi = pslot(player_get_index(pl));
    int k = -1;
    if (drop_nearest(pi, p, food, &k) == 0x7FFFFFFF) return 0;
    *out = g_drops[pi].d[k].p;
    return 1;
}
internal void *refuse_danger(ee_resource_mgr *rm, void *site, int food, int res) {
    ee_player *pl = resource_mgr_player(rm);
    if (site && pl && tv_unsafe(pslot(player_get_index(pl)), unit_get_x((ee_unit *)site), unit_get_y((ee_unit *)site))) {   // no site in a territory being lost
        tv_count(pslot(player_get_index(pl)), 2);
        return NULL;
    }
    if (!site || !site_danger_res(pl, site, food, res)) return site;
    g_site_refused[pslot(player_get_index(pl))]++;
    return NULL;
}
// minecheck P type: every mine of that resource in P's zones and the first check of select_mine_near_drop that
// refuses it (tests)
internal void cmd_minecheck(char *out, const char *args) {
    int p = 0, type = 5;
    sscanf(args, "%d %d", &p, &type);
    ee_player *pl = p > 0 && p < PLAYER_SLOTS ? g_players[p] : NULL;
    ee_civ_mgr *cm = pl ? player_get_civ_mgr(pl) : NULL;
    void *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!bm) { REPLY("error: no AI P%d\n", p); return; }
    drops_cached(pl);
    int nd = g_drops[p].n;
    const struct drop *d = g_drops[p].d;
    unsigned cap = table_value(0x16);
    ee_zone **zb = player_get_zones_begin(pl); ee_zone **ze = player_get_zones_end(pl);
    REPLY("P%d type %d, %d drop sites:", p, type, nd);
    for (int i = 0; i < nd; i++) REPLY(" %d,%d%s", d[i].p.x, d[i].p.y, d[i].food ? "g" : "");
    REPLY("\n");
    for (int z = 0; zb && zb + z < ze; z++) {
        ee_zone *zone = zb[z];
        ee_unit *s = zone ? zone_site(zone, type) : NULL;
        if (!s) continue;
        ivec2 pos = unit_get_tile(s);
        int k = -1, dd = drop_nearest((unsigned)p, pos, 0, &k);
        unsigned g = site_gatherers(s);
        const char *why = !zone_get_active(zone) ? "zone inactive" : unit_get_amount(s) <= 0 ? "empty" :
            unit_vis_get_flag(unit_get_vis(s)) == 1 ? "site flag" : k < 0 ? "no drop site" :
            !explored_by(s, pl) ? "unexplored" :
            g >= cap ? "full" : build_mgr_enemy_near(bm, pos.x, pos.y) ? "enemy near" : NULL;
        if (!why) why = !route_safe(bm, d[k].p, pos) ? "route not safe" : site_danger(pl, s, 0) ? "site danger" : "ok";
        REPLY("  %d,%d zone %d: %u gatherers, drop %d,%d at %.0f tiles - %s\n", pos.x, pos.y, z, g, k >= 0 ? d[k].p.x : 0,
              k >= 0 ? d[k].p.y : 0, k >= 0 ? sqrtf((float)dd) : 0.0f, why);
    }
}
// not_region: a continent (region class 2) whose mines don't count, -1 none (overseas_mines)
internal ee_unit *select_mine_near_drop(ee_resource_mgr *rm, int type, ee_unit *unit, int not_region) {
    ee_player *pl = resource_mgr_player(rm);
    ee_civ_mgr *cm = resource_mgr_get_owner(rm);
    void *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!pl || !bm) return NULL;
    unsigned pi = pslot(player_get_index(pl));
    drops_cached(pl);
    aim_count(pl, pi);
    const struct drop *d = g_drops[pi].d;
    unsigned cap = table_value(0x16);
    short ref_region = unit ? (short)map_area(unit_get_tile(unit), 2) : 0;
    ee_unit *best = NULL;
    int best_d = 0x7FFFFFFF;
    ivec2 at = unit ? unit_get_tile(unit) : (ivec2){ 0, 0 };
    ee_zone **zb = player_get_zones_begin(pl); ee_zone **ze = player_get_zones_end(pl);
    for (int z = 0; zb && zb + z < ze; z++) {
        ee_zone *zone = zb[z];
        if (!zone || !zone_get_active(zone)) continue;
        ee_unit *s = zone_site(zone, type);
        if (!s || unit_get_amount(s) <= 0 || unit_vis_get_flag(unit_get_vis(s)) == 1) continue;
        ivec2 pos = unit_get_tile(s);
        int k = -1, dd = drop_nearest(pi, pos, 0, &k);   // nearest drop site for all resources (squared distance)
        if (k < 0) continue;
        if (dd >= best_d) continue;
        if (!explored_by(s, pl)) continue;
        if (site_gatherers(s) >= cap) continue;
        if (aim_of(pi, s) >= cap) continue;   // the citizens on their way or waiting there count
        if (unit && (short)map_area(pos, 2) != ref_region) continue;
        if (not_region >= 0 && (short)map_area(pos, 2) == not_region) continue;
        if (build_mgr_enemy_near(bm, pos.x, pos.y)) continue;
        if (!route_safe(bm, d[k].p, pos) || site_danger_res(pl, s, 0, type)) continue;
        best = s;
        best_d = dd;
    }
    if (best) aim_add(pi, best);
    if (g_set.order_log && g_log && best) {   // tests: each pick - from where, how far
        ivec2 bp = unit_get_tile(best);
        log_locked("# mine pick: P%u res %d %s %d,%d -> %d,%d, caller %06x\n", pi, type, unit ? "citizen at" : "no citizen,", at.x, at.y,
                   bp.x, bp.y, (unsigned)(CALLER() & 0xFFFFFF));
    }
    return best;
}
// MINE CROWDS: the citizens beyond the cap at a mine to the nearest free one of the same kind (every 10 s)
internal unsigned g_crowd_moved[PLAYER_SLOTS];
internal void mine_crowds(ee_resource_mgr *rm) {
    ee_player *pl = resource_mgr_player(rm);
    if (!pl || is_vanilla(pl)) return;
    unsigned pi = pslot(player_get_index(pl));
    static uint32_t last[PLAYER_SLOTS], logged[PLAYER_SLOTS];
    uint32_t now = game_time();
    if (g_autotest && g_log && (!logged[pi] || now < logged[pi] || now - logged[pi] >= 60000)) {   // the crowds once a minute (also with it off)
        logged[pi] = now ? now : 1;
        g_aim[pi].t = 0;
        aim_count(pl, pi);
        unsigned cap = table_value(0x16);
        int over[2] = { 0 }, sites[2] = { 0 }, most[2] = { 0 };   // [0] mines, [1] bushes
        for (int k = 0; k < g_aim[pi].n; k++) {
            int b = unit_get_resource(g_aim[pi].s[k]) == 2;
            if (g_aim[pi].c[k] > cap) { over[b] += (int)(g_aim[pi].c[k] - cap); sites[b]++; if ((int)g_aim[pi].c[k] > most[b]) most[b] = g_aim[pi].c[k]; }
        }
        fprintf(g_log, "# mine crowds: P%u at %.1f min: %d citizens beyond the cap at %d mines (at most %d at one), %d at %d bushes (at most %d at one)\n", pi, now / 60000.0,
                over[0], sites[0], most[0], over[1], sites[1], most[1]);
    }
    if (last[pi] && now >= last[pi] && now - last[pi] < 10000) return;
    last[pi] = now ? now : 1;
    g_aim[pi].t = 0;
    aim_count(pl, pi);
    unsigned cap = table_value(0x16);
    int moved = 0;
    for (int k = 0; k < g_aim[pi].n && moved < 20; k++) {
        if (g_aim[pi].c[k] <= cap) continue;
        ee_unit *s = g_aim[pi].s[k];
        int type = unit_get_resource(s), over = (int)g_aim[pi].c[k] - (int)cap;
        ivec2 sp = unit_get_tile(s);
        static struct { ee_unit *u; int d; } *v;
        int nv = 0;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && list_room(v, nv + 1); ) {
            ee_unit *u = it.u;
            if (unit_get_owner(u) != pl || !unit_alive(u) || !is_citizen_type(unit_type_get_id(it.td))) continue;
            ee_goal *g = unit_get_goal(u);
            if (!g || strcmp(rtti_name(g), "EEUGGather@@") || goal_get_site(g) != s) continue;
            v[nv].u = u; v[nv].d = ivec2_dist2(unit_get_tile(u), sp); nv++;
        }
        while (over > 0 && nv > 0 && moved < 20) {   // the farthest from the mine first: those walking, then those waiting
            int bj = 0;
            for (int j = 1; j < nv; j++) if (v[j].d > v[bj].d) bj = j;
            ee_unit *u = v[bj].u;
            v[bj] = v[--nv];
            ee_unit *to = type == 2 ? food_bush(pl, rm, u, player_get_dropoff_distance(pl) * player_get_dropoff_distance(pl) * 36) : select_mine_near_drop(rm, type, u, -1);
            if (!to || to == s) break;   // no free mine of the kind (a bush: no free bush in reach): they wait
            if (type == 2) aim_add(pi, to);   // select_mine_near_drop adds its own
            resource_mgr_assign(rm, u, to);
            over--; moved++;
        }
    }
    g_crowd_moved[pi] += (unsigned)moved;
    if (moved && g_log) fprintf(g_log, "# mine crowds: P%u at %.1f min: %d citizens beyond the cap moved to free mines (%u in all)\n", pi, now / 60000.0, moved, g_crowd_moved[pi]);
}

// OVERSEAS MINES ([patches] overseas_mines, default on - Art of Conquest's fix): on a water map the citizen assignment
// (0x48A554) asks at its last call (data_ai_managers_mine_sites[5]) for any mine, no unit given, whenever a mine type is still short or
// the overseas timer (0x43123A) is due - with nobody short too - and puts every idle citizen of the home island on the
// transport manager's crossing to it (0x48A382). Any free mine does, the home island's too (60-75% of the searches;
// with mine_choice the nearest to a drop site): the boat mostly never comes, and the citizens taken off that pass miss
// the leftover pass after it (run only while idle ones are left) - idle until the next. Art of Conquest (0x48F3F5)
// ships only citizens connected to home and not to the mine. Here that search gets only a mine on another continent
// (region class 2, as the searches compare) than the base, none if there is none. Counted for every player (the
// game's own AI too): "# overseas mines:" with the islands log. Measured (tests/scenarios/islands.eeai, 60 min, 36 seeds x 2
// AIs, on - off): Small Islands e5 citizens +4.2 (se 2.5), home miners +3.1 (1.7), income +659 (1017); Large Islands e9
// citizens +2.3 (1.1), home miners +1.7 (1.3), income +25 (536); kills, losses, epochs within noise - a small gain
// within 2 standard errors, on since it costs nothing (2026-10-21, the user).
internal int g_overseas_mines = 1;
internal unsigned g_oversea[PLAYER_SLOTS][4];   // per player: searches, home mines found, overseas mines found, home ones replaced
internal void *find_mine_pick(ee_resource_mgr *rm, int type, ee_unit *unit, uintptr_t rev);
internal ee_unit *__thiscall hook_find_mine(ee_resource_mgr *rm, int type, ee_unit *unit, uintptr_t rev) {
    uintptr_t caller = CALLER();
    if (g_set.order_log && g_log) { char at[96]; crash_addr(at, sizeof at, caller); log_locked("# mine ask: res %d from %s%s\n", type, at, unit ? "" : ", no citizen"); }
    ee_unit *r = find_mine_pick(rm, type, unit, rev);
    ee_player *pl = resource_mgr_player(rm);
    ee_civ_mgr *cm = resource_mgr_get_owner(rm); ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (mine_site(caller) != 5 || !pl || !bm) return r;
    ivec2 base = build_mgr_get_base(bm);
    if (base.x == -10000) return r;   // no base point: the game ships everyone
    int home = (short)map_area(base, 2);
    unsigned *n = g_oversea[pslot(player_get_index(pl))];
    n[0]++;
    if (!r) return r;
    if ((short)map_area(unit_get_tile(r), 2) != home) { n[2]++; return r; }
    n[1]++;
    if (!g_overseas_mines || is_vanilla(pl) || build_is("aoc")) return r;   // AoC: its own fix (it ships only who can't walk there)
    r = type >= 4 && type < 7 ? select_mine_near_drop(rm, type, NULL, home) : NULL;
    if (r) n[3]++;
    return r;
}
internal void *find_mine_pick(ee_resource_mgr *rm, int type, ee_unit *unit, uintptr_t rev) {
    if (is_vanilla(resource_mgr_player(rm))) return resource_mgr_find_mine(rm, (uintptr_t)type, unit, rev);   // the game's search
    ee_unit *r = type >= 4 && type < 7 ? select_mine_near_drop(rm, type, unit, -1) : NULL;
    if (r) return r;
    r = refuse_danger(rm, resource_mgr_find_mine(rm, (uintptr_t)type, unit, rev), type == 2, type);
    if (r && type >= 4 && type < 7) {   // the game's search knows only the working gatherers: a full mine refused
        ee_player *pl = resource_mgr_player(rm);
        unsigned pi = pslot(player_get_index(pl));
        aim_count(pl, pi);
        if (aim_of(pi, r) >= table_value(0x16)) return NULL;
        aim_add(pi, r);
    }
    return r;
}

internal ee_unit *__thiscall hook_find_food(ee_resource_mgr *rm, uintptr_t need_drop, uintptr_t near_base, ee_unit *unit) {
    if (is_vanilla(resource_mgr_player(rm))) return resource_mgr_find_food(rm, need_drop, near_base, unit);
    ee_unit *s = food_near_pick(rm, (int)(near_base & 0xFF), unit);   // food_plan NEAR: the bush nearest to a drop site
    if (s) return s;
    s = refuse_danger(rm, resource_mgr_find_food(rm, need_drop, near_base, unit), 1, 2);
    if (s && aim_site(s)) {   // A BUSH THE SAME: the game's search knows only the working gatherers
        ee_player *pl = resource_mgr_player(rm);
        unsigned pi = pslot(player_get_index(pl));
        aim_count(pl, pi);
        if (aim_of(pi, s) >= table_value(0x16)) return NULL;
        aim_add(pi, s);
    }
    return s;
}

// The assignment's lists (std::vector out: game/world.c VECTOR_FIRST begin, VECTOR_LAST end): finished fields without farmer (0x48BFD0, called at
// 0x48AC54), unfinished fields (0x48BF4F at 0x48B0FD), game to hunt (0x48BA3B at 0x48ACE4, 0x48AFC4) - the
// dangerous entries are taken out, as the searches refuse dangerous sites.
internal void list_filter(ee_resource_mgr *rm, uint8_t *v, int food) {
    ee_player *pl = resource_mgr_player(rm);
    void **b = v ? FIELD(v, VECTOR_FIRST, void **) : NULL, **e = v ? FIELD(v, VECTOR_LAST, void **) : NULL, **w = b;
    if (!pl || !b || is_vanilla(pl)) return;   // a vanilla player: the game's list
    for (void **i = b; i < e; i++) {
        if (site_danger(pl, *i, food)) { g_site_refused[pslot(player_get_index(pl))]++; continue; }
        *w++ = *i;
    }
    FIELD(v, VECTOR_LAST, void **) = w;
}
internal void *__thiscall hook_farms(ee_resource_mgr *rm, uintptr_t n, uintptr_t out) {
    void *r = resource_mgr_farms(rm, n, out);
    list_filter(rm, (uint8_t *)out, 1);
    return r;
}
internal void *__thiscall hook_unbuilt_farms(ee_resource_mgr *rm, uintptr_t n, uintptr_t out) {
    void *r = resource_mgr_unbuilt_farms(rm, n, out);
    list_filter(rm, (uint8_t *)out, 1);
    return r;
}
internal void *__thiscall hook_hunt(ee_resource_mgr *rm, uintptr_t n, uintptr_t f, uintptr_t out) {
    void *r = resource_mgr_hunt(rm, n, f, out);
    list_filter(rm, (uint8_t *)out, 1);
    return r;
}
internal ee_unit *__thiscall hook_find_wood(ee_resource_mgr *rm, uintptr_t flag, ee_unit *unit) {
    if (is_vanilla(resource_mgr_player(rm))) return resource_mgr_find_wood(rm, flag, unit);
    return refuse_danger(rm, resource_mgr_find_wood(rm, flag, unit), 0, 3);
}


internal void sites_install(void) {
    g_site_max_dist = g_set_ai[1].site_max_distance;
    g_overseas_mines = g_set.overseas_mines;
    int ok = 0, total = 0;
    // always: the searches refuse sites behind known enemy towers (avoid_towers_citizens, attack.c)
    ok += patch_find_mine(hook_find_mine, &total) + patch_find_food(hook_find_food, &total) + patch_find_wood(hook_find_wood, &total) +
          patch_farms(hook_farms, hook_unbuilt_farms, &total) + patch_hunt(hook_hunt, &total);
    if (g_log) fprintf(g_log, "# site hooks: %d/%d, max distance %d; overseas_mines=%d\n", ok, total, g_site_max_dist, g_overseas_mines);
}

// a new game (the game start hook)
internal void sites_new_game(void) {
    memset(g_drops, 0, sizeof g_drops);
    memset(g_site_refused, 0, sizeof g_site_refused);
    memset(g_site_why, 0, sizeof g_site_why);
    memset(g_oversea, 0, sizeof g_oversea);
}
