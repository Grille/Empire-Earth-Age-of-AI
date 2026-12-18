// EXPLORING (with honest_map; its own key, [ai_base] explore, until 2026-11-27; the player 2026-11-20, after honest_map left his AIs standing by their Town Centers
// with no food in sight: "i usualy select all citezens and set them to auto explore until at least food is found, its
// crude but works, the ai probably can micros its citezens more targeted to uncover unexplored tile until it has what
// it needs to start (abselut focus is food until it can reach stonage)", "a scouting dog that systematicly circles the
// base should aslo be a good option, later the scouts just walk toward sthe center of each territory, missing evrething
// around it, they also should be more systematic in uncovering undsicovered terrain"). With the map handed over
// (honest_map off, intel.c) everything is explored and none of it does anything.
//   THE MAP UNEXPLORED - per AI, cells of XP_CELL x XP_CELL tiles: how many tiles of each it has not explored (the
//     game's own state, the tile's sight count for it 0). A cell all explored is never counted again - exploring is for
//     good. Counted anew every XP_EVERY, XP_SCAN cells at most a look.
//   A GOAL (xp_goal) - an explored land tile beside one it hasn't explored, on the land the unit stands on: what lies in
//     the dark is not known (land or water, how far), its edge is, and a unit there sees into it. The nearest to the
//     base first (a ring round it, then the next one out), the unit's own way counted half (along the ring, not across
//     it); none within XP_SPREAD of another explorer's goal, none under an enemy tower it has seen (work.c wk_danger),
//     none where one gave up lately (not reached in XP_GIVE_UP: a cliff, a wall) for XP_FORGET.
//   THE FOOD SEARCH - while citizens wanted on food find no site (work.c food_short), that many more of its free
//     citizens - the idle first, then the woodcutters - explore from their nearest drop site, within XP_HOME_R tiles
//     first, then anywhere on their land: in the Prehistoric age with no food worked at all as many as there are (the
//     player's own start), else XP_CIT_MAX. A look with every food citizen placed gives half of those out XP_FOOD_MIN
//     back to work; one back with nothing left to go to on its land (all explored, or the dark beyond reach: under a
//     tower, given up) holds the search for XP_FORGET (until 2026-11-24 the search stopped at XP_HOME_R, and each
//     explorer with nothing left inside it was sent back to stand idle - and taken again at the next look: food further
//     out was never found).
//   THE BASE SCOUT - from XP_DOG_CITS citizens on (before that the food search explores: the scout's 50 food is a
//     citizen's), while unexplored land lies within XP_SCOUT_R of a town of its, one Canine Scout (the player's
//     "scouting dog": 50 food at a Town Center or Capitol, 0.8 fast against a citizen's 0.5, sight 4 against 3) is
//     ordered every XP_DOG_EVERY till one comes - the economy's money, not the army's, and past the queues' depth
//     (econ.c: a Town Center's queue is its citizens') - and circles that town outward, ring after ring, as far as its
//     land goes; it stays a scout, waiting where it is when nothing is left. Every Canine Scout of its is one. While
//     the orders are refused (XP_DOG_TRIES in a row: the start's food goes to its citizens) a citizen stands in for it
//     (the idle first, then a woodcutter, the nearest), XP_SCOUT_R out, back to work when one comes or nothing is left.
//   THE TERRITORY SCOUTS (stations.c) take their goals here too: the unexplored edge inside the territory first, then
//     the part of it looked at longest ago (xp_stale), then its middle.
//   THE SEA (the player 2026-12-03: "sea dosnt has propper scouting like land yet right?" - the scouts' frigates went to
//     the middles of the sea territories, one counted as seen once a ship touched it, nothing before two frigates): goals
//     as on land, on the explored water beside the dark (xsea_goal), by the nearest of its docks on that sea first, a cell
//     by a coast it knows XS_COAST tiles nearer; the squadrons' scouts (squadrons.c SCOUT) take them, then the water
//     looked at longest ago (xsea_stale). Space is a sea here (forces.c SPACE AS A SEA).
//     THE BOATS - until a sea has a warship scouting, one fishing boat explores it within XS_BOAT_R of a dock: one
//     without a fish, or with XS_BOAT_FISH at work there the next new one, one ordered for it when none would come
//     (fleet.c boats_tick). One lost: no boat for XP_FORGET, twice as long after the second (4 times at most).
//     NO FISH, NO REST (the player 2026-12-15, of 49 boats lying by the docks: "maybe they should explore/patrol instead of
//     sitting around when they cant find fish?"; until then the first scout alone, or three while food was short, and
//     within XS_BOAT_R only): with no fish free for it a boat explores, XS_BOATS at most - the dark round its docks,
//     then other coasts, then the rest of its sea, and with nothing left there it patrols: the water looked at longest ago
//     (xsea_stale); one lost keeps none of these at home. A fish free again has one of them back. A coast: the nearest territory on its sea none of them went
//     for yet, on a land it holds nothing of and with ground it hasn't explored, along that coast, and then the next
//     (xsea_coast) - ring by ring round the docks they laid 1,700 tiles of 37,000 open in 20 minutes and reached none.
//     Never a boat from the fish for that: three kept exploring though there were fish cost an AI 7 of 21 boats at
//     work (Small Islands, minute 85, 10 games each) - those sunk, and no new ones ordered for a while after each.
// The explorers are claimed (claims.c CLW_EXPLORE, routine): work.c, the builders and the stations - routine too - leave
// them alone; the citizens' safety (a task, the militia survival) takes one off, and it is no explorer then.
#define XP_CELL 8
#define XP_EVERY 2000
#define XP_STEP 250
#define XP_SCAN 2048
#define XP_SPREAD 10
#define XP_GIVE_UP 40000
#define XP_FORGET 180000
#define XP_HOME_R 40
#define XP_SCOUT_R 48
#define XP_DOG_EVERY 30000
#define XP_DOG_WAIT 120000
#define XP_DOG_CITS 10
#define XP_DOG_TRIES 3
#define XP_CIT_MAX 4
#define XP_CLAIM_T 15000
#define XP_UNITS 32
#define XP_BAD 32
#define XP_CAND 24
#define XP_ROUNDS 16
#define XP_FOOD_BANK 3000         // food in the bank the food search waits with
#define XP_FOOD_MIN 60000
#define XS_COAST 12.0f
#define XS_BOAT_R 60
#define XS_BOAT_FISH 2
#define XS_BOATS 24
#define XS_ROUNDS 64       // THE SEA's rounds of XP_CAND cells: most of the dark nearest its docks is land
#define XS_GIVE_UP 90000
#define XS_HAS_T 20000     // whether a sea has a goal: asked again
#define XS_GOALS 48
#define XP_STALE 300000   // a part of a territory looked at this long ago is looked at again (xp_stale)
struct xp_unit { ee_unit *u; int id; uint8_t kind; ivec2 goal, base; uint32_t since, taken; };   // kind 1 the food search, 2 the base scout (a citizen), 3 a Canine Scout (base: its town); since: its goal since then; taken: an explorer since then
internal struct xp_st {
    ee_map *map; int size, n, dark; uint16_t *left; int scan;   // dark: cells with tiles unexplored
    uint32_t t, log_t, dog_t, dog_ok, step_t, food_done;   // step_t: THE NEXT GOAL AT ONCE's last step   // dog_t: a Canine Scout ordered then, dog_ok: one paid then (in training: XP_DOG_WAIT before the next)   // food_done: THE FOOD SEARCH's last explorer back with its land explored
    int nu; struct xp_unit u[XP_UNITS];
    int nbad; ivec2 bad[XP_BAD]; uint32_t bad_t[XP_BAD];
    ee_player *pl;   // whose it is, at its last look
    // THE SEA's goals now: the squadrons' and the boats' (who: xp_who)
    struct { int who; ivec2 g; uint32_t t; } sg[XS_GOALS]; int nsg;
    struct { unsigned sea; uint32_t t; int has; } sh[8]; int nsh;             // xsea_has
    struct xsea_boat { ee_unit *u; int id; unsigned sea; ivec2 goal; uint32_t since; int patrol; } sb[XS_BOATS]; int nsb;
    unsigned sb_taken, sb_lost, sb_row, xsea_goals, xsea_looks; uint32_t sb_lost_t;
    unsigned sent, back, gave_up, goals, scouts, dog_asks, dogs, steps, food_holds;
} g_xp[PLAYER_SLOTS];
internal uint8_t g_xp_ter[PLAYER_SLOTS][PR_T];   // the territories with cells it hasn't all explored (xp_count)
// the goals of explorers that are not this file's (founding.c's transports at sea: each its own): the others keep
// XP_SPREAD away from them, as from its own; a goal noted more than 10 s ago no longer counts
#define XP_OTHERS 10
internal struct { int who; ivec2 g; uint32_t t; } g_xp_other[PLAYER_SLOTS][XP_OTHERS];   // who: xp_who, 0 none
// Who an explorer is, as the goals above note it: a unit by its serial, a squadron by -(1 + its index) (squadrons.c
// sq_scout), nobody 0 - not an address, which another unit takes over once the first is gone
internal int xp_who(const ee_unit *u) { return u ? unit_get_serial(u) : 0; }

internal int xp_known(ee_tile *t, unsigned pi) { return (tile_get_sight(t)[pi] & 0xFFu) != 0; }   // the low byte: 0 unexplored, 1 explored, 2+ in sight (sight.c)
internal void xp_count(struct xp_st *e, ee_player *pl) {
    ee_map *map = game_map();
    ee_tile **tiles = map_tile_table();
    int size = map ? (int)map_get_size(map) : 0;
    if (!tiles || size < XP_CELL) return;
    unsigned pi = pslot(player_get_index(pl));
    if (map != e->map || size != e->size || !e->left) {
        free(e->left);
        e->n = (size + XP_CELL - 1) / XP_CELL; e->size = size; e->map = map; e->scan = 0;
        e->left = malloc((size_t)e->n * (size_t)e->n * sizeof *e->left);
        if (!e->left) { e->map = NULL; return; }
        for (int c = 0; c < e->n * e->n; c++) e->left[c] = 0xFFFF;
    }
    int nc = e->n * e->n, done = 0, k = 0;
    for (; k < nc && done < XP_SCAN; k++) {
        int c = (e->scan + k) % nc;
        if (!e->left[c]) continue;
        done++;
        int x0 = c % e->n * XP_CELL, y0 = c / e->n * XP_CELL, cnt = 0;
        for (int y = y0; y < y0 + XP_CELL && y < size; y++)
            for (int x = x0; x < x0 + XP_CELL && x < size; x++) {
                ee_tile *t = tiles[y * size + x];
                cnt += t && !xp_known(t, pi);
            }
        e->left[c] = (uint16_t)cnt;
    }
    e->scan = (e->scan + k) % nc;
    e->dark = 0;
    memset(g_xp_ter[pi], 0, sizeof g_xp_ter[pi]);
    for (int c = 0; c < nc; c++) {
        if (!e->left[c]) continue;
        e->dark++;
        unsigned r = ter_near(c % e->n * XP_CELL + XP_CELL / 2, c / e->n * XP_CELL + XP_CELL / 2);
        if (r < PR_T) g_xp_ter[pi][r] = 1;
    }
}
// territory r has ground player idx hasn't explored (by its cells' middles; the stations' scouts: A LOOK INSIDE)
internal int xp_ter_dark(unsigned idx, int r) { return r >= 0 && r < PR_T && g_xp_ter[pslot(idx)][r]; }
// the explored tile x, y lies at the edge of the unexplored: one of its four neighbours not explored
internal int xp_edge(ee_tile **tiles, int size, unsigned pi, int x, int y) {
    if (x < 0 || y < 0 || x >= size || y >= size) return 0;
    ee_tile *t = tiles[y * size + x];
    if (!t || !xp_known(t, pi)) return 0;
    static const int d[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int k = 0; k < 4; k++) {
        int nx = x + d[k][0], ny = y + d[k][1];
        if (nx < 0 || ny < 0 || nx >= size || ny >= size) continue;
        ee_tile *q = tiles[ny * size + nx];
        if (q && !xp_known(q, pi)) return 1;
    }
    return 0;
}
// the land at p: its own, else the nearest within 4 tiles' (a Town Center's tile lies under the building: no land)
internal unsigned xp_land(ivec2 p) {
    unsigned l = area_id(p, 2);
    for (int r = 1; r <= 4 && !l; r++)
        for (int dy = -r; dy <= r && !l; dy++)
            for (int dx = -r; dx <= r && !l; dx++) if (dx == -r || dx == r || dy == -r || dy == r) l = area_id(iv2(p.x + dx, p.y + dy), 2);
    return l;
}
// A GOAL for a unit at p: the edge tile (see above) nearest base first, within rmax of base (0: anywhere), in territory
// ter (-1: any); self: the explorer asking, xp_who (its own goal no hindrance). 1 and *out, 0 none
// kind, area: what it stands on (area_id: 2 a land, 1 a sea)
internal int xp_goal_on(unsigned idx, ee_player *pl, ivec2 p, ivec2 base, int rmax, int ter, int self, int kind,
                        unsigned area, ivec2 *out) {
    struct xp_st *e = &g_xp[pslot(idx)];
    ee_map *map = game_map();
    ee_tile **tiles = map_tile_table();
    if (!e->left || map != e->map || !tiles || !e->dark) return 0;
    unsigned pi = pslot(player_get_index(pl));
    if (!area) return 0;
    uint32_t now = game_time();
    ivec2 avoid[XP_UNITS + XP_BAD + XS_GOALS + XP_OTHERS];
    int na = 0;
    for (int k = 0; k < e->nu; k++) if (e->u[k].id != self && e->u[k].goal.x >= 0) avoid[na++] = e->u[k].goal;
    for (int k = 0; k < XP_OTHERS; k++)
        if (g_xp_other[pslot(idx)][k].who && g_xp_other[pslot(idx)][k].who != self && now >= g_xp_other[pslot(idx)][k].t && now - g_xp_other[pslot(idx)][k].t < 10000) avoid[na++] = g_xp_other[pslot(idx)][k].g;
    for (int k = 0; k < e->nbad; k++) if (now >= e->bad_t[k] && now - e->bad_t[k] < XP_FORGET) avoid[na++] = e->bad[k];
    if (kind == 1) for (int k = 0; k < e->nsg; k++) if (e->sg[k].who != self && now >= e->sg[k].t && now - e->sg[k].t < 10000) avoid[na++] = e->sg[k].g;
    static float coast[65536];   // THE SEA: a cell beside land it knows, so much nearer
    int coasts = kind == 1 && e->n * e->n <= 65536, rounds = kind == 1 ? XS_ROUNDS : XP_ROUNDS;
    for (int c = 0; coasts && c < e->n * e->n; c++) {
        coast[c] = 0;
        if (!e->left[c]) continue;
        int x0 = c % e->n * XP_CELL - 1, y0 = c / e->n * XP_CELL - 1;
        for (int y = y0; y <= y0 + XP_CELL + 1 && !coast[c]; y++)
            for (int x = x0; x <= x0 + XP_CELL + 1 && !coast[c]; x++) {
                if (x < 0 || y < 0 || x >= e->size || y >= e->size || !tiles[y * e->size + x] || !xp_known(tiles[y * e->size + x], pi)) continue;
                if (area_id(iv2(x, y), 2)) coast[c] = XS_COAST;
            }
    }
    struct { int c; float s; } cand[XP_CAND];
    float rr = rmax > 0 ? (float)(rmax + XP_CELL) : 0, past = -1e9f;
    // the dark cells nearest first, XP_CAND at a time: none of them with an edge to go to (water, another land, avoided,
    // under a tower), the next XP_CAND further out - XP_ROUNDS times (until 2026-11-24 the nearest XP_CAND alone: on a
    // big map they lay over the sea, and land further out was never a goal)
    for (int round = 0; round < rounds; round++) {
        int nc = 0;
        for (int c = 0; c < e->n * e->n; c++) {
            if (!e->left[c]) continue;
            ivec2 cc = iv2(c % e->n * XP_CELL + XP_CELL / 2, c / e->n * XP_CELL + XP_CELL / 2);
            float db = sqrtf((float)ivec2_dist2(cc, base)), s = db + 0.5f * sqrtf((float)ivec2_dist2(cc, p)) - (coasts ? coast[c] : 0.0f);
            if ((rmax > 0 && db > rr) || s <= past) continue;
            if (ter >= 0 && ter_near(cc.x, cc.y) != (unsigned)ter && ter_near(cc.x - XP_CELL / 2, cc.y - XP_CELL / 2) != (unsigned)ter &&
                ter_near(cc.x + XP_CELL / 2 - 1, cc.y + XP_CELL / 2 - 1) != (unsigned)ter) continue;
            if (nc == XP_CAND && s >= cand[nc - 1].s) continue;
            int j = nc < XP_CAND ? nc++ : nc - 1;
            while (j > 0 && cand[j - 1].s > s) { cand[j] = cand[j - 1]; j--; }
            cand[j].c = c; cand[j].s = s;
        }
        for (int i = 0; i < nc; i++) {
            int x0 = cand[i].c % e->n * XP_CELL, y0 = cand[i].c / e->n * XP_CELL, best = -1, bd = 0;
            for (int y = y0 - 1; y <= y0 + XP_CELL; y++)   // the cell and the ring round it: a dark cell's edge lies in its neighbour
                for (int x = x0 - 1; x <= x0 + XP_CELL; x++) {
                    if (!xp_edge(tiles, e->size, pi, x, y)) continue;
                    ivec2 q = iv2(x, y);
                    if (area_id(q, kind) != area || (rmax > 0 && ivec2_dist2(q, base) > rmax * rmax)) continue;
                    if (ter >= 0 && ter_near(x, y) != (unsigned)ter) continue;
                    int close = 0;
                    for (int a = 0; a < na && !close; a++) close = ivec2_dist2(q, avoid[a]) < XP_SPREAD * XP_SPREAD;
                    if (close || wk_danger(idx, q) || (kind == 1 && g_fs.idx == idx && fl_in_danger(q))) continue;
                    int d = ivec2_dist2(q, p);
                    if (best < 0 || d < bd) { best = y * e->size + x; bd = d; }
                }
            if (best >= 0) { *out = iv2(best % e->size, best / e->size); return 1; }
        }
        if (nc < XP_CAND) return 0;   // every dark cell in reach looked at
        past = cand[nc - 1].s;
    }
    return 0;
}
internal int xp_goal(unsigned idx, ee_player *pl, ivec2 p, ivec2 base, int rmax, int ter, ee_unit *self, ivec2 *out) {
    return xp_goal_on(idx, pl, p, base, rmax, ter, xp_who(self), 2, xp_land(p), out);
}
// THE TERRITORY SCOUTS' second goal: the land of territory ter (on the land of p) looked at longest ago, XP_STALE ago at
// least (intel.c's looks: a unit of its or an ally's within 8 tiles) - by the middles of the cells; 0 none
internal int xp_stale(unsigned idx, ee_player *pl, ivec2 p, int ter, ivec2 *out) {
    struct xp_st *e = &g_xp[pslot(idx)];
    unsigned land = xp_land(p);
    if (!e->left || !land) return 0;
    uint32_t best = 0;
    int found = 0;
    for (int c = 0; c < e->n * e->n; c++) {
        ivec2 cc = iv2(c % e->n * XP_CELL + XP_CELL / 2, c / e->n * XP_CELL + XP_CELL / 2);
        if (ter_near(cc.x, cc.y) != (unsigned)ter || area_id(cc, 2) != land || wk_danger(idx, cc)) continue;
        uint32_t ago = intel_looked_ago(pl, cc.x, cc.y);
        if (ago < XP_STALE || (found && ago <= best)) continue;
        best = ago; *out = cc; found = 1;
    }
    return found;
}

// a scout's goal g is done: no longer at the edge of the unexplored and looked at within XP_STALE (stations.c)
internal int xp_done(unsigned idx, ee_player *pl, ivec2 g) {
    struct xp_st *e = &g_xp[pslot(idx)];
    ee_map *map = game_map();
    ee_tile **tiles = map_tile_table();
    if (g.x < 0 || !tiles || map != e->map) return 1;
    return !xp_edge(tiles, e->size, pslot(idx), g.x, g.y) && intel_looked_ago(pl, g.x, g.y) < XP_STALE;
}
internal int xp_alive(const struct xp_unit *m) {
    return unit_same(m->u, m->id) && unit_alive(m->u) && unit_on_map(m->u);
}
internal int xp_own(const struct xp_unit *m, ee_player *pl) { return xp_alive(m) && unit_get_owner(m->u) == pl; }   // alive and still its own (a priest may have converted it)
internal void xp_release(struct xp_st *e, int k, int stop) {
    struct xp_unit *m = &e->u[k];
    if (xp_alive(m)) {
        if (stop) { ivec2 p = unit_get_tile(m->u); unit_goal(m->u, goal_move((float)p.x + 0.5f, (float)p.y + 0.5f), 0, 0x1F40); }   // where it stands: idle at once, work.c's again
        cl_end(m->u, CLW_EXPLORE);
    }
    e->u[k] = e->u[--e->nu];
}
// the base an explorer works round: its nearest drop site that is no granary (drops_cached), else where it stands
internal ivec2 xp_base(unsigned pi, ivec2 p) {
    int k = -1;
    if (drop_nearest(pi, p, 0, &k) == 0x7FFFFFFF || k < 0) return p;
    return g_drops[pi].d[k].p;
}
internal void xp_bad(struct xp_st *e, ivec2 g, uint32_t now) {   // a goal given up: avoided for XP_FORGET
    int b = -1;
    for (int j = 0; j < e->nbad && b < 0; j++) if (now - e->bad_t[j] >= XP_FORGET) b = j;   // a forgotten one's place
    if (b < 0) b = e->nbad < XP_BAD ? e->nbad++ : 0;
    e->bad[b] = g; e->bad_t[b] = now ? now : 1; e->gave_up++;
}
// THE SEA: who's goal now (a squadron, a boat) - the others keep XP_SPREAD away from it
internal void xsea_note(unsigned idx, int who, ivec2 g, uint32_t now) {
    struct xp_st *e = &g_xp[pslot(idx)];
    int k = 0, old = 0;
    while (k < e->nsg && e->sg[k].who != who) { if (e->sg[k].t < e->sg[old].t) old = k; k++; }
    if (k == e->nsg) { if (e->nsg < XS_GOALS) e->nsg++; else k = old; }
    e->sg[k].who = who; e->sg[k].g = g; e->sg[k].t = now;
}
internal int xsea_edge(unsigned idx, ivec2 g) {
    struct xp_st *e = &g_xp[pslot(idx)];
    ee_map *map = game_map();
    ee_tile **tiles = map_tile_table();
    return tiles && map == e->map && xp_edge(tiles, e->size, pslot(idx), g.x, g.y);
}
// its finished docks and the water beside each (every XSEA_DOCK_T; not fleet.c's g_fs: that one is whichever AI's fleet
// looked last - with it no boat was ever taken)
#define XSEA_DOCK_T 5000
internal struct { uint32_t t; int n; struct { ivec2 p, w; unsigned sea; } d[16]; } g_xsea_dk[PLAYER_SLOTS];
internal int xsea_docks(unsigned idx, uint32_t now) {
    idx = pslot(idx);
    typeof(g_xsea_dk[0]) *k = &g_xsea_dk[idx];
    if (k->t && now >= k->t && now - k->t < XSEA_DOCK_T) return k->n;
    k->t = now ? now : 1; k->n = 0;
    FOR_PLAYER_UNITS(u, g_xp[idx].pl) {
        if (k->n >= 16) break;
        ee_unit_type *td = unit_get_type_data(u);
        int ty = td ? unit_type_get_id(td) : 0;
        if (!td || (ty != UT(B_DOCK) && ty != UT(B_SPACE_DOCK)) || !unit_alive(u) || !unit_on_map(u) || !unit_is_built(u)) continue;
        ivec2 w;
        unsigned sea = ocean_near(unit_get_tile(u), 4, &w);
        if (!sea) continue;
        k->d[k->n].p = unit_get_tile(u); k->d[k->n].w = w; k->d[k->n++].sea = sea;
    }
    return k->n;
}
// its dock on the sea nearest p, else p itself
internal ivec2 xsea_base(unsigned idx, ivec2 p, unsigned sea) {
    ivec2 best = p;
    int bd = 0x7FFFFFFF;
    for (int k = 0, n = xsea_docks(idx, game_time()); k < n; k++) {
        int d = ivec2_dist2(g_xsea_dk[pslot(idx)].d[k].p, p);
        if (d < bd && g_xsea_dk[pslot(idx)].d[k].sea == sea) { bd = d; best = g_xsea_dk[pslot(idx)].d[k].p; }
    }
    return best;
}
internal int xsea_goal(unsigned idx, ee_player *pl, ivec2 p, unsigned sea, int rmax, int who, uint32_t now,
                       ivec2 *out) {
    if (!xp_goal_on(idx, pl, p, xsea_base(idx, p, sea), rmax, -1, who, 1, sea, out)) return 0;
    xsea_note(idx, who, *out, now);
    g_xp[pslot(idx)].xsea_goals++;
    return 1;
}
// the sea has water beside the dark to go to, by one of its docks or warships there (every XS_HAS_T)
internal int xsea_has(unsigned idx, unsigned sea, uint32_t now) {
    struct xp_st *e = &g_xp[pslot(idx)];
    if (!e->left || !e->dark) return 0;
    int k = 0;
    while (k < e->nsh && e->sh[k].sea != sea) k++;
    if (k == 8) return 0;
    if (k == e->nsh) { e->nsh++; e->sh[k].sea = sea; e->sh[k].t = 0; }
    if (e->sh[k].t && now >= e->sh[k].t && now - e->sh[k].t < XS_HAS_T) return e->sh[k].has;
    ivec2 at = iv2(-1, -1), o;
    for (int d = 0, n = xsea_docks(idx, now); d < n && at.x < 0; d++) if (g_xsea_dk[pslot(idx)].d[d].sea == sea) at = g_xsea_dk[pslot(idx)].d[d].w;
    for (int j = 0; j < g_fl[idx].n && at.x < 0; j++)   // fleet.c's list, read outside its prune: the serial first
        if (unit_same(g_fl[idx].u[j], g_fl[idx].id[j]) && (unsigned)fl_ship_ocean(g_fl[idx].u[j]) == sea)
            at = unit_get_tile(g_fl[idx].u[j]);
    ee_player *pl = g_xp[pslot(idx)].pl;
    e->sh[k].has = at.x >= 0 && pl && xp_goal_on(idx, pl, at, at, 0, -1, 0, 1, sea, &o);
    e->sh[k].t = now ? now : 1;
    return e->sh[k].has;
}
// the squadrons' second goal: the middle of a cell of the sea not looked at for XP_STALE - the longest ago, the nearest,
// the unheld water twice; 0 none
internal int xsea_stale(unsigned idx, ee_player *pl, ivec2 p, unsigned sea, int who, uint32_t now, ivec2 *out) {
    struct xp_st *e = &g_xp[pslot(idx)];
    struct tv_st *s = &g_tv[pslot(idx)];
    if (!e->left || !sea) return 0;
    float best = 0;
    for (int c = 0; c < e->n * e->n; c++) {
        ivec2 cc = iv2(c % e->n * XP_CELL + XP_CELL / 2, c / e->n * XP_CELL + XP_CELL / 2);
        if (area_id(cc, 1) != sea) continue;
        uint32_t ago = intel_looked_ago(pl, cc.x, cc.y);
        if (ago < XP_STALE) continue;
        if (ago > 1800000) ago = 1800000;
        unsigned r = ter_near(cc.x, cc.y);
        float w = (float)ago * (r < (unsigned)s->n && s->t[r].role ? 1.0f : 2.0f) / (1.0f + sqrtf((float)ivec2_dist2(cc, p)) / 20.0f);
        if (w <= best || wk_danger(idx, cc) || (g_fs.idx == idx && fl_in_danger(cc))) continue;
        int close = 0;
        for (int k = 0; k < e->nsg && !close; k++) close = e->sg[k].who != who && now - e->sg[k].t < 10000 && ivec2_dist2(e->sg[k].g, cc) < 2 * XP_SPREAD * 2 * XP_SPREAD;
        for (int k = 0; k < e->nbad && !close; k++) close = now - e->bad_t[k] < XP_FORGET && ivec2_dist2(e->bad[k], cc) < XP_SPREAD * XP_SPREAD;
        if (close) continue;
        best = w; *out = cc;
    }
    if (best > 0) e->xsea_looks++;
    return best > 0;
}
// THE BOATS
internal int xsea_is_boat(unsigned idx, ee_unit *u) {
    struct xp_st *e = &g_xp[pslot(idx)];
    for (int k = 0; k < e->nsb; k++) if (e->sb[k].u == u && e->sb[k].id == (int)unit_get_serial(u)) return 1;
    return 0;
}
internal void xsea_boat_release(struct xp_st *e, int k, int stop) {
    struct xsea_boat *b = &e->sb[k];
    if (unit_same(b->u, b->id) && unit_alive(b->u) && unit_on_map(b->u)) {
        if (stop) { ivec2 p = unit_get_tile(b->u); unit_goal(b->u, goal_move((float)p.x + 0.5f, (float)p.y + 0.5f), 0, 0x1F40); }   // idle at once: fleet.c boats_work's again
        cl_end(b->u, CLW_EXPLORE);
    }
    e->sb[k] = e->sb[--e->nsb];
}
internal int sq_scouts_on(unsigned idx, unsigned sea);   // squadrons.c
internal int xsea_rest(struct xp_st *e, uint32_t now) {    // one lost lately
    unsigned m = e->sb_row > 2 ? 4 : e->sb_row > 1 ? 2 : 1;
    return e->sb_lost_t && now >= e->sb_lost_t && now - e->sb_lost_t < XP_FORGET * m;
}
internal int xsea_boats_on(struct xp_st *e, unsigned sea) {
    int n = 0;
    for (int k = 0; k < e->nsb; k++) n += e->sb[k].sea == sea;
    return n;
}
// A BOAT TO ANOTHER COAST: the goals of boat id at p, 0: no coast left
#define XC_NEAR 30          // a goal this near the territory's middle lies along its coast
#define XC_FOR 360000u      // a boat's time for one territory
internal struct { struct { int id, ter, close; uint32_t t; } b[XS_BOATS]; uint8_t been[PR_T]; unsigned version; } g_xcoast[PLAYER_SLOTS];   // close: it has had a goal along the coast
internal int xsea_coast(unsigned idx, ee_player *pl, int id, ivec2 p, unsigned sea, uint32_t now, ivec2 *out) {
    typeof(g_xcoast[0]) *x = &g_xcoast[pslot(idx)];
    struct tv_st *s = &g_tv[pslot(idx)];
    int k = 0, old = 0;
    if (x->version != g_ter.version) { memset(x, 0, sizeof *x); x->version = g_ter.version; }   // other territories
    while (k < XS_BOATS && x->b[k].id != id) k++;
    if (k == XS_BOATS) {   // a new one: the place of the one that asked longest ago
        for (int j = 1; j < XS_BOATS; j++) if (x->b[j].t < x->b[old].t) old = j;
        k = old; x->b[k].id = id; x->b[k].ter = -1;
    }
    if (s->version != g_ter.version) return 0;
    for (int tries = 0; tries < 4; tries++) {
        int r = x->b[k].ter, best = -1, bd = 0;
        if (r >= 0 && r < g_ter.n) {
            int late = now < x->b[k].t || now - x->b[k].t >= XC_FOR;
            if (!late && xp_goal_on(idx, pl, p, g_ter.t[r].c, XC_NEAR, -1, id, 1, sea, out)) { x->b[k].close = 1; return 1; }
            if (!late && !x->b[k].close && xp_goal_on(idx, pl, p, g_ter.t[r].c, 0, -1, id, 1, sea, out)) return 1;   // towards it
            if (r < PR_T) x->been[r] = 1;
        }
        for (r = 0; r < s->n && r < PR_T; r++) {
            if (g_ter.t[r].water || x->been[r] || s->t[r].role != TVR_NONE || !xp_ter_dark(idx, r)) continue;
            int on = 0, other = 0;
            for (int i = 0; i < g_ter.t[r].nbn && !on; i++) {
                unsigned o = g_ter.nb[g_ter.t[r].nb0 + i].to;
                on = o < (unsigned)s->n && g_ter.t[o].water && area_id(g_ter.t[o].c, 1) == sea;
            }
            for (int j = 0; j < XS_BOATS && !other; j++) other = j != k && x->b[j].ter == r && now - x->b[j].t < XC_FOR;
            if (!on || other) continue;
            unsigned land = area_id(g_ter.t[r].c, 2);
            int held = 0, d = ivec2_dist2(g_ter.t[r].c, p);
            if (best >= 0 && d >= bd) continue;
            for (int q = 0; q < s->n && !held; q++) held = !g_ter.t[q].water && s->t[q].role != TVR_NONE && area_id(g_ter.t[q].c, 2) == land;
            if (!held) { best = r; bd = d; }
        }
        x->b[k].ter = best; x->b[k].close = 0; x->b[k].t = now;
        if (best < 0) return 0;
        if (g_log) log_locked("# sea scouting: P%u at %.1f min: boat %d at %d,%d to the coast of territory %d (%d,%d)\n", idx, now / 60000.0, id, p.x, p.y, best, g_ter.t[best].c.x, g_ter.t[best].c.y);
    }
    return 0;
}
// a boat's next goal (NO FISH, NO REST): the dark round its docks, another coast, the rest of the sea; none: 2, water to
// look at again
internal int xsea_boat_goal(unsigned idx, ee_player *pl, int id, ivec2 p, unsigned sea, uint32_t now, ivec2 *out) {
    if (xsea_goal(idx, pl, p, sea, XS_BOAT_R, id, now, out)) return 1;
    if (xsea_coast(idx, pl, id, p, sea, now, out)) { xsea_note(idx, id, *out, now); g_xp[pslot(idx)].xsea_goals++; return 1; }
    if (xsea_goal(idx, pl, p, sea, 0, id, now, out)) return 1;
    if (!xsea_stale(idx, pl, p, sea, id, now, out)) return 0;
    xsea_note(idx, id, *out, now);
    return 2;
}
// an idle boat made an explorer: 1, else 0 (fishing: the boats at a fish on its sea; free_fish: there is one for it)
internal int xsea_boat_take(unsigned idx, ee_player *pl, ee_unit *u, unsigned sea, int fishing, int free_fish, uint32_t now) {
    struct xp_st *e = &g_xp[pslot(idx)];
    if (!e->left || !sea || e->nsb >= XS_BOATS || (free_fish && xsea_rest(e, now)) || !player_ai_toggle(pl, SM_AIT_EXPLORE)) return 0;
    if (free_fish && fishing < XS_BOAT_FISH) return 0;
    if (free_fish && (xsea_boats_on(e, sea) || sq_scouts_on(idx, sea))) return 0;
    static struct { uint32_t t; unsigned sea; } none[PLAYER_SLOTS];   // no goal on that sea this look: none for the next boat either
    if (none[pslot(idx)].t == now && none[pslot(idx)].sea == sea) return 0;
    ivec2 g;
    int how = 0;
    if (!cl_may(u, CLP_ROUTINE, CLW_EXPLORE)) return 0;
    if (!(how = xsea_boat_goal(idx, pl, xp_who(u), unit_get_tile(u), sea, now, &g))) { none[pslot(idx)].t = now; none[pslot(idx)].sea = sea; return 0; }
    if (!unit_goal(u, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40)) return 0;
    cl_take(u, CLP_ROUTINE, CLW_EXPLORE, XP_CLAIM_T);
    struct xsea_boat *b = &e->sb[e->nsb++];
    b->u = u; b->id = (int)unit_get_serial(u); b->sea = sea; b->goal = g; b->since = now ? now : 1; b->patrol = how == 2;
    e->sb_taken++;
    return 1;
}
// a fish free on the sea: one of the boats beyond its one scout goes to it (none kept while a squadron scouts there)
internal void xsea_boats_free(unsigned idx, unsigned sea) {
    struct xp_st *e = &g_xp[pslot(idx)];
    int keep = !sq_scouts_on(idx, sea);
    for (int k = e->nsb - 1; k >= 0; k--) if (e->sb[k].sea == sea && xsea_boats_on(e, sea) > keep) { xsea_boat_release(e, k, 1); return; }
}
// the first of the seas (those of its docks) nobody explores and that has something to: a boat may be ordered for it
internal unsigned xsea_boat_wanted(unsigned idx, const unsigned *seas, int n, uint32_t now) {
    struct xp_st *e = &g_xp[pslot(idx)];
    ee_player *pl = g_xp[pslot(idx)].pl;
    if (!e->left || !pl || e->nsb >= XS_BOATS || xsea_rest(e, now) || !player_ai_toggle(pl, SM_AIT_EXPLORE)) return 0;
    for (int k = 0; k < n; k++)
        if (!sea_is_space(seas[k]) && !xsea_boats_on(e, seas[k]) && !sq_scouts_on(idx, seas[k]) && xsea_has(idx, seas[k], now)) {
            ivec2 o;
            for (int d = 0, nd = xsea_docks(idx, now); d < nd; d++)   // within a boat's reach
                if (g_xsea_dk[pslot(idx)].d[d].sea == seas[k] &&
                    xp_goal_on(idx, pl, g_xsea_dk[pslot(idx)].d[d].w, g_xsea_dk[pslot(idx)].d[d].w, XS_BOAT_R, -1, 0, 1,
                               seas[k], &o))
                    return seas[k];
        }
    return 0;
}
// their goals, with the explorers' (xp_goals): the next one before the boat stops
internal void xsea_boats(ee_player *pl, unsigned idx, uint32_t now) {
    struct xp_st *e = &g_xp[pslot(idx)];
    for (int k = e->nsb - 1; k >= 0; k--) {
        struct xsea_boat *b = &e->sb[k];
        if (!unit_same(b->u, b->id) || !unit_alive(b->u) || unit_get_owner(b->u) != pl) {
            e->sb_lost++; e->sb_row++; e->sb_lost_t = now ? now : 1;
            e->sb[k] = e->sb[--e->nsb];
            continue;
        }
        if (!cl_take(b->u, CLP_ROUTINE, CLW_EXPLORE, XP_CLAIM_T)) { xsea_boat_release(e, k, 0); continue; }
        int edge = xsea_edge(idx, b->goal), idle = !unit_get_goal(b->u);
        xsea_note(idx, b->id, b->goal, now);
        if (b->patrol && !idle && now - b->since < XS_GIVE_UP && intel_looked_ago(pl, b->goal.x, b->goal.y) >= XP_STALE) continue;   // on its way to look at it
        if (edge && !idle && now - b->since < XS_GIVE_UP) continue;   // on its way (or off to its dock from a warship: fleet.c fl_boats)
        if (edge && (now - b->since >= XS_GIVE_UP || ivec2_dist2(unit_get_tile(b->u), b->goal) <= 4)) xp_bad(e, b->goal, now);
        ivec2 g;
        int how = 0;
        if (!(how = xsea_boat_goal(idx, pl, b->id, unit_get_tile(b->u), b->sea, now, &g)) ||
            !unit_goal(b->u, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40)) {
            xsea_boat_release(e, k, 1);   // nothing left within its reach
            continue;
        }
        b->goal = g; b->since = now ? now : 1; b->patrol = how == 2;
    }
}
internal int xp_send(unsigned idx, ee_player *pl, struct xp_unit *m, uint32_t now) {
    ivec2 p = unit_get_tile(m->u), g;
    ivec2 base = m->kind >= 2 ? m->base : xp_base(pslot(idx), p);
    // THE FOOD SEARCH WIDENS: within XP_HOME_R of its drop site first, then anywhere on its land
    if (!xp_goal(idx, pl, p, base, m->kind == 1 ? XP_HOME_R : m->kind == 2 ? XP_SCOUT_R : 0, -1, m->u, &g) &&
        (m->kind != 1 || !xp_goal(idx, pl, p, base, 0, -1, m->u, &g))) return 0;
    if (!unit_goal(m->u, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40)) return 0;
    m->goal = g; m->since = now ? now : 1;
    g_xp[pslot(idx)].goals++;
    return 1;
}

// a free citizen made an explorer of kind (2: round base): the idle ones first, then the woodcutters, the nearest to at
// first; 1 sent, 0 none (or nothing to explore for it)
internal int xp_take(unsigned idx, ee_player *pl, int kind, ivec2 at, ivec2 base, uint32_t now) {
    struct xp_st *e = &g_xp[pslot(idx)];
    if (e->nu >= XP_UNITS) return 0;
    for (int pass = 0; pass < 2; pass++) {
        ee_unit *best = NULL;
        int bd = 0;
        FOR_PLAYER_UNITS(u, pl) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(td))) continue;
            if (unit_get_frozen(u) || unit_get_ai_held(u) || unit_get_busy(u) || expand_has(pl, u)) continue;
            ee_goal *g = unit_get_goal(u);
            ee_unit *site = g && goal_is_gather(g) ? goal_get_site(g) : NULL;
            if (pass ? !site || unit_get_resource(site) != 3 : g != NULL) continue;
            int mine = 0, d = ivec2_dist2(unit_get_tile(u), at), id = (int)unit_get_serial(u);
            for (int j = 0; j < e->nu && !mine; j++) mine = e->u[j].u == u && e->u[j].id == id;
            if (mine || !cl_may(u, CLP_ROUTINE, CLW_EXPLORE) || (best && d >= bd)) continue;
            best = u; bd = d;
        }
        if (!best) continue;
        struct xp_unit *m = &e->u[e->nu];
        memset(m, 0, sizeof *m);
        m->u = best; m->id = (int)unit_get_serial(best); m->kind = (uint8_t)kind; m->goal = iv2(-1, -1); m->base = base; m->taken = now ? now : 1;
        if (!xp_send(idx, pl, m, now)) return 0;   // nothing to explore for it: it stays at work
        cl_take(best, CLP_ROUTINE, CLW_EXPLORE, XP_CLAIM_T);
        e->nu++;
        return 1;
    }
    return 0;
}

// THE NEXT GOAL AT ONCE (the player 2026-11-20: "exploring is very slow, with much idle time, scouts should get a new
// order the moment they reached their goal"): every XP_STEP, not with the look - a goal uncovered (no longer at the
// edge: the unit's sight took it in on the way) gives the next one before the unit stops; one without a goal asks
// again every XP_EVERY
internal void xp_goals(ee_player *pl, unsigned idx, uint32_t now) {
    struct xp_st *e = &g_xp[pslot(idx)];
    e->step_t = now ? now : 1; e->steps++;
    xsea_boats(pl, idx, now);
    // each explorer's goal: reached (or no longer at the edge), not reached in XP_GIVE_UP (given up, avoided a while):
    // the next; none left: a citizen back to work, a scout stays where it is
    ee_tile **tiles = map_tile_table();
    for (int k = e->nu - 1; k >= 0 && tiles; k--) {
        struct xp_unit *m = &e->u[k];
        // dead, converted or taken by its safety since the look: let go, no order (the next goal sent a citizen its
        // safety had sent home back towards the dark until the look)
        if (!xp_own(m, pl) || !cl_may(m->u, CLP_ROUTINE, CLW_EXPLORE)) { xp_release(e, k, 0); continue; }
        int edge = m->goal.x >= 0 && xp_edge(tiles, e->size, idx, m->goal.x, m->goal.y);
        if (edge && now - m->since < XP_GIVE_UP && unit_get_goal(m->u)) continue;   // on its way
        int there = m->goal.x >= 0 && ivec2_dist2(unit_get_tile(m->u), m->goal) <= 4 && !unit_get_goal(m->u);   // stands there and it stays dark: the same goal again would hold it
        if (edge && (now - m->since >= XP_GIVE_UP || there)) {
            xp_bad(e, m->goal, now);
        }
        if (m->goal.x < 0 && m->since && now - m->since < XP_EVERY) continue;   // none found lately: asked again later
        m->goal = iv2(-1, -1);
        if (xp_send(idx, pl, m, now)) continue;
        m->since = now ? now : 1;
        if (m->kind == 1) { e->back++; e->food_done = now ? now : 1; }   // nothing left to go to on its land: THE FOOD SEARCH holds
        if (m->kind < 3) xp_release(e, k, 1);   // nothing left for it: back to work (a Canine Scout waits)
    }
}

// the quick step at a simulation step's end (eeaimod.c ai_step_end: the AI's own update comes every second or two -
// a step every 1.6 s on average in the first test): the explorers' next goals, every XP_STEP, for a player whose look
// ran in this game lately
internal void explore_step(ee_player *pl, uint32_t now) {
    if (!pl || is_vanilla(pl)) return;
    unsigned idx = pslot(player_get_index(pl));
    struct xp_st *e = &g_xp[idx];
    if (!e->left || !(e->nu + e->nsb) || !e->t || now < e->t || now - e->t > 3 * XP_EVERY) return;
    if (e->step_t && now >= e->step_t && now - e->step_t < XP_STEP) return;
    xp_goals(pl, idx, now);
}
internal void explore_new_game(void) {
    for (int i = 0; i < PLAYER_SLOTS; i++) free(g_xp[i].left);
    memset(g_xcoast, 0, sizeof g_xcoast);
    memset(g_xp, 0, sizeof g_xp); memset(g_xp_ter, 0, sizeof g_xp_ter); memset(g_xsea_dk, 0, sizeof g_xsea_dk);
}

internal void explore_tick(ee_player *pl, ee_resource_mgr *rm, uint32_t now) {
    (void)rm;
    if (!pl || is_vanilla(pl)) return;
    unsigned idx = pslot(player_get_index(pl));
    struct xp_st *e = &g_xp[idx];
    if (now < e->t) { free(e->left); memset(e, 0, sizeof *e); memset(g_xp_ter[idx], 0, sizeof g_xp_ter[idx]); }   // a new game
    if (e->t && now - e->t < XP_EVERY) {   // between the looks: the explorers' next goals only
        if (e->left && e->nu + e->nsb && (!e->step_t || now < e->step_t || now - e->step_t >= XP_STEP)) xp_goals(pl, idx, now);
        return;
    }
    e->t = now ? now : 1;
    e->pl = pl; xp_count(e, pl);
    if (!e->left) return;
    int on = player_ai_toggle(pl, SM_AIT_EXPLORE);   // a scenario's Explore off: nobody explores
    drops_cached(pl);
    for (int k = e->nu - 1; k >= 0; k--) {   // the explorers: alive, still its own (its safety may have taken a citizen)
        struct xp_unit *m = &e->u[k];
        if (!xp_own(m, pl) || !on || !cl_take(m->u, CLP_ROUTINE, CLW_EXPLORE, XP_CLAIM_T)) { xp_release(e, k, 0); continue; }
    }
    if (!on) { while (e->nsb) xsea_boat_release(e, e->nsb - 1, 0); return; }
    // THE FOOD SEARCH
    struct wk_st *w = &g_wk[idx];
    int nfood = 0;
    for (int k = 0; k < e->nu; k++) nfood += e->u[k].kind == 1;
    if (w->t && e->dark) {
        int all = current_epoch(pl) == 0 && w->have[2] == 0, cap = all ? XP_UNITS - 2 : XP_CIT_MAX;
        // THE FOOD SEARCH HOLDS: an explorer of it came back with nothing left to go to - none taken for XP_FORGET,
        // the time a goal it gave up is avoided (the player 2026-11-24: with no food on the map citizens were sent off
        // and called back to stand idle every look, 670 times in a game)
        // nor while its base is overrun (attack.c WHERE THE FLIGHT TAKES THEM FROM: the flight called them back), nor with
        // food piled up in the bank (19,000 in the player's game 2026-12-15, the search still sending citizens off)
        float mx, my;
        int hold = (e->food_done && now >= e->food_done && now - e->food_done < XP_FORGET) || muster_rally(idx, &mx, &my) ||
                   player_get_stock(pl, 2) >= XP_FOOD_BANK;
        if (w->food_short > 0 && nfood < cap && hold) e->food_holds++;
        else if (w->food_short > 0 && nfood < cap) {
            int want = w->food_short < cap - nfood ? w->food_short : cap - nfood;
            ivec2 at = g_drops[idx].n ? g_drops[idx].d[0].p : iv2(0, 0);
            for (; want > 0 && xp_take(idx, pl, 1, at, at, now); want--) { nfood++; e->sent++; }
        } else if (w->food_short <= 0 && nfood > 0) {   // every food citizen placed: half of them back to work
            // THE TASK KEPT: one out less than XP_FOOD_MIN goes on - the shortage comes and goes with citizens starting
            // and finishing a building, and each time it was naught half of them came back to be sent again at the
            // next (Continental from the first epoch: 106 sent and 106 back in 24 minutes)
            for (int k = e->nu - 1, give = (nfood + 1) / 2; k >= 0 && give > 0; k--)
                if (e->u[k].kind == 1 && (!e->u[k].taken || now < e->u[k].taken || now - e->u[k].taken >= XP_FOOD_MIN)) { xp_release(e, k, 1); give--; e->back++; }
        }
    }
    // THE BASE SCOUT: its Canine Scouts (each one a scout, round its nearest town); none and unexplored land within
    // XP_SCOUT_R of a town: one ordered, or a citizen while none is to be had
    int dogs = 0, scouts = 0;
    if (ut_has(UT(DOMESTIC_WOLF)))
        FOR_PLAYER_UNITS(u, pl) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || unit_type_get_id(td) != UT(DOMESTIC_WOLF) || !unit_alive(u) || !unit_on_map(u)) continue;
            dogs++;
            int mine = 0, id = (int)unit_get_serial(u);
            for (int j = 0; j < e->nu && !mine; j++) mine = e->u[j].u == u && e->u[j].id == id;
            if (mine || e->nu >= XP_UNITS || !cl_take(u, CLP_ROUTINE, CLW_EXPLORE, XP_CLAIM_T)) continue;
            struct xp_unit *m = &e->u[e->nu++];
            memset(m, 0, sizeof *m);
            m->u = u; m->id = (int)unit_get_serial(u); m->kind = 3; m->goal = iv2(-1, -1); m->base = xp_base(idx, unit_get_tile(u));
            e->dogs++;
        }
    for (int k = e->nu - 1; k >= 0 && dogs; k--)   // a Canine Scout out: the citizen standing in for one back to work
        if (e->u[k].kind == 2) xp_release(e, k, 1);
    if (dogs) e->dog_asks = 0;
    for (int k = 0; k < e->nu; k++) scouts += e->u[k].kind == 2;
    // not before XP_DOG_CITS citizens (the player 2026-11-20: "keep the scout dog back until at least 10 citizens,
    // before it's too huge an opportunity cost") - the food search explores meanwhile
    ee_civ_mgr *xcm = player_get_civ_mgr(pl);
    ee_unit_mgr *xum = xcm ? civ_mgr_get_unit_mgr(xcm) : NULL;
    int cits = xum ? unit_mgr_citizens(xum) : 0;
    for (int i = 0; i < g_drops[idx].n && !dogs && e->dark && cits >= XP_DOG_CITS; i++) {
        ivec2 g, t = g_drops[idx].d[i].p;
        ee_unit *bu = drop_unit(&g_drops[idx].d[i]);
        ee_unit_type *bt = bu ? unit_get_type_data(bu) : NULL;
        if (!bt || !UT_IN(unit_type_get_id(bt), UT_TOWNS) || !xp_goal(idx, pl, t, t, XP_SCOUT_R, -1, NULL, &g)) continue;
        if (ut_has(UT(DOMESTIC_WOLF)) && (!e->dog_t || now - e->dog_t >= XP_DOG_EVERY) && (!e->dog_ok || now - e->dog_ok >= XP_DOG_WAIT)) {   // a Canine Scout ordered, every XP_DOG_EVERY till one comes
            ee_civ_mgr *cm = player_get_civ_mgr(pl);
            ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
            int req[4] = { UT(DOMESTIC_WOLF), 1, 0, 0 };
            unsigned got = 0;
            if (um) hook_train_units(um, req, (uintptr_t)&got);
            e->dog_t = now ? now : 1;
            if (got) e->dog_ok = now ? now : 1;
            if (!got) e->dog_asks++;   // the stock short (the budget's say: the start's food is the citizens') or no Town Center
        }
        // XP_DOG_TRIES orders refused in a row (the start's food went to its citizens): a citizen meanwhile
        if (!scouts && (!ut_has(UT(DOMESTIC_WOLF)) || e->dog_asks >= XP_DOG_TRIES) && xp_take(idx, pl, 2, t, t, now)) { scouts++; e->scouts++; }
        break;
    }
    xp_goals(pl, idx, now);
    if (g_log && (!e->log_t || now - e->log_t >= 60000)) {
        e->log_t = now ? now : 1;
        nfood = scouts = 0;
        for (int k = 0; k < e->nu; k++) { nfood += e->u[k].kind == 1; scouts += e->u[k].kind == 2; }
        int land = 0, land_dark = 0, sea = 0, sea_dark = 0;   // the log's only: the land the AI doesn't know is land (the game's areas)
        ee_tile **tiles = map_tile_table();
        for (int y = 0; tiles && y < e->size; y++)
            for (int x = 0; x < e->size; x++) {
                ee_tile *t = tiles[y * e->size + x];
                if (!t) continue;
                if (area_id(iv2(x, y), 1)) { sea++; sea_dark += !xp_known(t, idx); }
                if (!area_id(iv2(x, y), 2)) continue;
                land++; land_dark += !xp_known(t, idx);
            }
        log_locked("# explore: P%u at %.1f min: land tiles unexplored %d of %d, cells %d of %d | the food search %d citizens out (food short %d), %u sent, %u back, %u looks held (nothing left to go to) | Canine Scouts %d (%u so far, orders refused %u) | a citizen as the base scout %d (%u so far) | %u goals, %u given up, %u steps\n",
                   idx, now / 60000.0, land_dark, land, e->dark, e->n * e->n, nfood, w->food_short, e->sent, e->back, e->food_holds, dogs, e->dogs, e->dog_asks, scouts, e->scouts, e->goals, e->gave_up, e->steps);
        int boats = e->nsb, fish = 0;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) fish += unit_type_get_id(it.td) == UT(RES_FISH) && unit_get_amount(it.u) > 0 && explored_by(it.u, pl);
        log_locked("# sea scouting: P%u at %.1f min: water tiles unexplored %d of %d, fish known %d | %u goals, %u looks again, %u given up (land too) | boats out %d (%u taken, %u lost)\n",
                   idx, now / 60000.0, sea_dark, sea, fish, e->xsea_goals, e->xsea_looks, e->gave_up, boats, e->sb_taken, e->sb_lost);
    }
}
