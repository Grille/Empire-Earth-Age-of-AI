// Defences: how the AI fortifies its base. Included by eeaimod.c after attack.c (uses its defence_stats, is_wall).

// DEFENCE LAYOUT (no switch since 2026-11-27; it had [ai_base] defence_layout, and defence_towers for the towers of its
// own). The game's AI decides when and how many towers to
// build (its building plan, cm 0x46CD18) and puts each where its spot finder (0x466ED4) finds room along paths from
// the base - observed: 4 bronze towers scattered one by one on the side away from the enemy, none at the mines. A
// player masses towers where the attacks come from and guards his outlying mines. Here the AI's own tower requests
// (build queue entries without a position) are placed instead:
//   front: towards the nearest enemy building this AI has seen (up to 2 enemies; nothing seen yet -> the map centre),
//          defence_distance (10) tiles from the centre - its main town (TOWNS BY WORTH), the start until it is known -, slots 3 tiles apart across that direction - close
//          enough that the towers cover each other (range 5+);
//   outposts: one slot on the enemy side of every own drop site 12+ tiles from the centre (settlements at mines).
//   Order: 3 at the first front, 3 at the second, the outposts, then 2 more per front.
// Each slot is checked with the game's own placement test (0x62E940, every tile of the footprint) within 2 tiles.
// WALLS: not here any more. Until 2026-11-27 an 11-tile wall went up 3 tiles in front of a front's towers once two
// stood there ([ai_base] defence_walls; straight along the tiles or exactly diagonal and with a gate in its middle
// since 2026-10-27) - the player 2026-11-06: "the tower line with a wall is silly anyways, even on land you just go
// around it"; 2026-11-27, of the list of switches whose "off" only kept an older way alive: [ai_base] base_ring "just
// becomes the general setting if our ai builds walls or not" - THE TOWN RING below and territories.c BORDER WALLS
// with it, no walls at all without. What the wall work found out stays true for those: the wall manager's own
// 0x497C3F(from, to, type) gives the citizens the build-wall order a player gives; a gate is laid as the player lays
// one - the gate button over a run of five finished pieces, there at once (build_gate, 0x6022E3: the pieces turned
// into the gate's type; the wall manager's own gates go that way too, 0x498017); a gate laid as a building never got
// built (into a gap, before the wall, by the wall manager's drag, or onto the finished wall: it stayed at 1 hit
// point); a run into the water or off the map crashed the game's placement (0x497C3F -> 0x636E30, a null tile).
internal int g_def_dist = 10;
internal unsigned g_wall_next[PLAYER_SLOTS], g_wall_next_none[PLAYER_SLOTS];   // ALONG THE WALL: builders sent on to the next piece; done with none within reach
internal int g_aa_ahead_b = 3;   // [ai_base] anti_air (gone 2026-11-27: always on), aa_ahead, aa_ahead_buildings (below)
                 // [ai_base] aa_expected, [autotest] v_aa_expected (ANTI-AIR, BY THE AIR FORCE IT EXPECTS)
#define AAS_SCALE 50   // STRONG, THE SIZE FOR A THREAT: percent
internal int g_aa_strong = 0, g_v_aa_strong = -1;           // [ai_base] aa_strong, [autotest] v_aa_strong (ANTI-AIR, STRONG)
internal int g_v_aa_bound = -1;                             // [autotest] v_aa_bound (STRONG: WHAT IT HAS SEEN BOUNDS WHAT IT EXPECTS)
internal int g_aa_mobile = 3, g_v_aa_mobile = -1;           // [autotest] aa_mobile, v_aa_mobile (STRONG: APART AND ON WHEELS; 1 apart, 2 on wheels, 3 both; 0 the blocks of before)
internal int g_aa_scale = AAS_SCALE, g_v_aa_scale = -1;           // [autotest] aa_scale, v_aa_scale (STRONG: THE SIZE FOR A THREAT, percent)
internal uint8_t g_def_off[PLAYER_SLOTS];   // per player, pipe "defence P 0|1" (A/B scenarios)
internal unsigned g_def_towers[PLAYER_SLOTS];
struct front { int fx, fy, enemy; float dx, dy; };   // its wall's gate: middle, direction (0 no wall), tries
internal struct def_plan {
    ee_player *pl; uint32_t t; int bx, by, nf, nout;
    struct front f[2];
    int out[8][2];
    struct { int x, y; uint32_t t; } pend[8];   // slots given out recently (the construction may not show yet)
} g_plan[PLAYER_SLOTS];

internal unsigned area_id(ivec2 p, int kind);   // forces.c: 1 the sea, 2 the land there (0 none)
internal const enum ut_name k_tower_line[] = { UT_TOWER_LINE };   // oldest first (Art of Conquest's Space Age: the Space tower after the Digital)
#define TOWER_LINE_N ((int)(sizeof k_tower_line / sizeof *k_tower_line))
internal int tower_newest(ee_player *pl) {   // the best tower the game lets this player build now (0: none)
    for (int i = TOWER_LINE_N - 1; i >= 0; i--)
        if (ut_has(g_ut[k_tower_line[i]]) && can_build(pl, g_ut[k_tower_line[i]])) return g_ut[k_tower_line[i]];
    return 0;
}
internal int bq_has(ee_build_mgr *bm, int type);   // attack.c
internal int tower_queued(ee_build_mgr *bm) {   // a tower of the line in the build manager's queues
    for (int i = 0; i < TOWER_LINE_N; i++) if (bq_has(bm, g_ut[k_tower_line[i]])) return 1;
    return 0;
}
// AN AIRPORT'S RUNWAYS (the player 2026-11-15, screenshots of a strip through a Hospital, a University and a row of
// towers: "the airport only checks for its hanger while the runway can go trough existing buildings or other
// blockers"): the game lays three runway pieces beside the hangar, and its own placement test asked for the hangar
// says nothing of them - the player's preview tests every piece. can_place asks game/api/player.c airport_fits, the
// preview's test of the whole strip, which the mod's every lay of an Airport asks too (game/world.c). Until
// 2026-11-24 the way the runways run was taken to be the 2017 update's - towards the map's middle - for both builds:
// Art of Conquest points them at the middle of the hangar's planet on Small Planets, and the player's games there
// showed strips through forests and buildings on the side the test hadn't looked at. g_ap_pend: the strips of the
// Airports laid in the last AP_PEND - the foundation and its runways show only when the builder gets there, and until
// then anything could be laid onto the strip.
#define AP_PEND 300000
internal struct { ivec2 p; uint32_t t; } g_ap_pend[PLAYER_SLOTS][6];
internal void ap_laid(unsigned idx, ivec2 p, uint32_t now) {   // build.c: an Airport laid there
    int o = 0;
    for (int k = 1; k < 6; k++) if (g_ap_pend[pslot(idx)][k].t < g_ap_pend[pslot(idx)][o].t) o = k;
    g_ap_pend[pslot(idx)][o].p = p; g_ap_pend[pslot(idx)][o].t = now ? now : 1;
}
// A DOCK ACROSS THE WATER (the player 2026-12-06: "the ai often blocks rivers off with docks, they should use the same
// check used for building on land for the water to ensure they are not in the way"): the land's test (packing.c NO
// SHUT-IN PLACES, its ring one unbroken arc) on the water - the tiles a ship may sail (water or shallows, space for a
// Space Dock; no building on them) round the footprint must be one unbroken arc, so what sailed past the spot sails
// round the dock. Asked on the ring round the footprint and on the one a tile further out: a dock that leaves a channel
// a tile wide by the far bank is in the way too (a ship is wider than a citizen).
internal int dock_sail_tile(ee_map *map, int n, int x, int y, int space) {
    if (x < 0 || y < 0 || x >= n || y >= n) return 0;
    ee_tile *t = map_tile_of(map, x, y);
    if (!t || (space ? !tile_is_space(t) : !(tile_is_deep(t) || tile_is_shallows(t)))) return 0;
    for (void *node = tile_get_objects(t); node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *otd = o ? unit_get_type_data(o) : NULL;
        if (otd && !unit_moves(o) && class_is_structure(unit_type_get_class_id(otd))) return 0;
    }
    return 1;
}
internal int dock_water_open(ee_map *map, int x, int y, int s, int space) {
    int n = (int)map_get_size(map);
    for (int r = 1; r <= 2; r++) {
        int x0 = x - r, y0 = y - r, w = s + 2 * r - 1, arcs = 0, first = -1, prev = -1;   // the ring's square x0..x0+w, y0..y0+w
        for (int i = 0; i < 4 * w; i++) {   // round it: along the top, down the right, back along the bottom, up the left
            int side = i / w, j = i % w;
            int tx = side == 0 ? x0 + j : side == 1 ? x0 + w : side == 2 ? x0 + w - j : x0;
            int ty = side == 0 ? y0 : side == 1 ? y0 + j : side == 2 ? y0 + w : y0 + w - j;
            int ok = dock_sail_tile(map, n, tx, ty, space);
            if (first < 0) first = ok;
            arcs += ok && prev == 0;
            prev = ok;
        }
        arcs += first && prev == 0;   // the arc through the ring's start
        if (arcs > 1) return 0;
    }
    return 1;
}
internal int can_place(ee_player *pl, int type, ivec2 p) {
    ee_unit_type *td = type_data(type);
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0, sz = td ? unit_type_get_size(td) : 0;
    if (!td || p.x < 2 || p.y < 2 || p.x >= n - 2 || p.y >= n - 2) return 0;
    if (sz < 1) sz = 1;
    if (!can_place_area(pl, type, p.x, p.y, sz)) return 0;
    // a Dock or a Navy Yard: the shore the player's preview asks for (the player 2026-11-19: docks laid with too little
    // land beside them - "there has to be some check by the game"; map.c dock_shore_ok)
    if ((type == UT(B_DOCK) || type == UT(B_NAVY_YARD)) && !dock_shore_ok(map, p.x, p.y, sz)) return 0;
    if (type == UT(B_SPACE_DOCK) && !space_dock_ok(map, p.x, p.y, sz)) return 0;   // part land, part space (map.c)
    if ((type == UT(B_DOCK) || type == UT(B_NAVY_YARD) || type == UT(B_SPACE_DOCK)) && !dock_water_open(map, p.x, p.y, sz, type == UT(B_SPACE_DOCK))) return 0;   // A DOCK ACROSS THE WATER
    ivec2 q[3];
    unsigned idx = pslot(player_get_index(pl));
    uint32_t now = game_time();
    if (!is_wall(type) && !is_field_type(type))   // not onto the strip of an Airport of its that is laid and not there yet
        for (int k = 0; k < 6; k++) {
            if (!g_ap_pend[idx][k].t || now < g_ap_pend[idx][k].t || now - g_ap_pend[idx][k].t >= AP_PEND) continue;
            int m = airport_strip(g_ap_pend[idx][k].p.x, g_ap_pend[idx][k].p.y, q);
            if (abs(p.x - g_ap_pend[idx][k].p.x) <= sz + 1 && abs(p.y - g_ap_pend[idx][k].p.y) <= sz + 1) return 0;
            for (int j = 0; j < m; j++) if (abs(p.x - q[j].x) <= sz + 1 && abs(p.y - q[j].y) <= sz + 1) return 0;
        }
    if (is_airport_type(type)) {   // its runways as the player's preview tests them, none of them by the map's edge
        int m = airport_strip(p.x, p.y, q);
        for (int j = 0; j < m; j++) if (q[j].x < 2 || q[j].y < 2 || q[j].x >= n - 2 || q[j].y >= n - 2) return 0;
        if (!airport_fits(pl, p.x, p.y)) return 0;
    }
    return 1;
}
// THE GROUND UNDER THE NEIGHBOURS (the player 2026-11-16, a screenshot of buildings on a slope standing askew in each
// other's ground: "a building shouldt be placable when it changes the terrain under anothers"): a new building levels
// the ground's corners of its footprint (x .. x + s, y .. y + s); a building beside it that shares one of those corners
// (footprints side by side or corner to corner - a wall piece or gate too, not a field) had its own ground moved.
// The levelling (the game's, EEUnitClass.level_ground) cuts every corner of the footprint down to its lowest, so beside
// another building only where the corners they share are that lowest already (within GROUND_LEVEL): level ground, or
// the new one uphill of it, cut down to its level (the player 2026-12-07: "packing cant place buildings next to each
// other on sloped ground, while the game allows flattening the ground to match the existing building height to an
// extend" - before, any slope under the new one kept it a tile off); downhill of it a tile's gap is left instead.
#define GROUND_LEVEL 0.05f
internal int g_ground_rule = 1;
// a House, granary or tower stands on the ground as it is (the player: "silos and house can be placed on uneven
// ground"; towers alone on a slope stand on it unlevelled, askew P list) - it levels nothing
internal int ground_unlevelled(int type) { return type == UT(B_HOUSE) || type == UT(B_GRANARY) || type == UT(B_GRANARY_IMPROVED) || is_tower_type(type); }
internal int ground_keeps(int x, int y, int s) {
    ee_map *map = game_map();
    if (!map || s < 1) return 1;
    float lo = 1e9f, hi = -1e9f;
    for (int cy = y; cy <= y + s; cy++)
        for (int cx = x; cx <= x + s; cx++) {
            float h = ground_corner(map, cx, cy);
            if (h != h) continue;   // off the map
            if (h < lo) lo = h;
            if (h > hi) hi = h;
        }
    if (hi - lo <= GROUND_LEVEL) return 1;
    for (struct grid_it it = grid_it_box(x + s / 2, y + s / 2, s + 8, 1); grid_it_next(&it); ) {
        int c = unit_type_get_class_id(it.td), t = unit_type_get_id(it.td);
        if ((!class_is_structure(c)) || is_field_type(t) || !unit_alive(it.u)) continue;
        int bx = unit_get_x(it.u), by = unit_get_y(it.u), bs = unit_type_get_size(it.td);
        if (bs < 1) bs = 1;
        if (!(bx <= x + s && x <= bx + bs && by <= y + s && y <= by + bs)) continue;
        for (int cy = by > y ? by : y; cy <= (by + bs < y + s ? by + bs : y + s); cy++)   // the corners in common
            for (int cx = bx > x ? bx : x; cx <= (bx + bs < x + s ? bx + bs : x + s); cx++) {
                float h = ground_corner(map, cx, cy);
                if (h == h && h - lo > GROUND_LEVEL) return 0;   // cut down under the other's ground
            }
    }
    return 1;
}
// can_place, and standing there it shuts nothing in (packing.c NO SHUT-IN PLACES): every spot the mod picks for a
// building of its own - a field lets everyone pass, a wall is meant to close (the ring has its own check)
// - nor onto a place round a granary of its that could still take a field (build.c bd_on_field_place, THE SILO'S
// FIELDS KEPT)
internal int bd_on_field_place(unsigned idx, ivec2 q, int s);   // build.c
internal int can_place_open(ee_player *pl, int type, ivec2 p) {
    if (!can_place(pl, type, p)) return 0;
    if (is_field_type(type) || is_wall(type)) return 1;
    ee_unit_type *td = type_data(type);
    int sz = td ? unit_type_get_size(td) : 1;
    if (bd_on_field_place(pslot(player_get_index(pl)), p, sz)) return 0;
    return (!g_ground_rule || ground_unlevelled(type) || ground_keeps(p.x, p.y, sz)) && tb_access_ok(pl, p.x, p.y, sz);
}

struct def_scan { ee_player *pl; int bx, by; int d2[PLAYER_SLOTS], x[PLAYER_SLOTS], y[PLAYER_SLOTS]; int towers, *tx, *ty; };
internal void def_scan_unit(ee_unit *u, void *ctx) {
    struct def_scan *s = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *owner = unit_get_owner(u);
    int fam = unit_type_get_class_id(td), x = unit_get_x(u), y = unit_get_y(u);
    if (!class_is_building(fam)) return;
    if (owner == s->pl) {
        if (is_tower_type(unit_type_get_id(td)) && list_room(s->tx, s->towers + 1) && list_room(s->ty, s->towers + 1)) { s->tx[s->towers] = x; s->ty[s->towers++] = y; }
        return;
    }
    if (!owner || !is_enemy(s->pl, owner) || !seen_by(u, s->pl)) return;
    unsigned pi = pslot(player_get_index(owner));
    int d2 = ivec2_dist2(iv2(x, y), iv2(s->bx, s->by));
    if (d2 < s->d2[pi]) { s->d2[pi] = d2; s->x[pi] = x; s->y[pi] = y; }
}

internal struct def_scan g_scan;   // last scan (own towers), sim thread only
internal void def_refresh(ee_player *pl, unsigned idx, uint32_t now) {
    struct def_plan *p = &g_plan[idx];
    if (p->pl == pl && now >= p->t && now - p->t < 30000) return;
    if (p->pl != pl) memset(p, 0, sizeof *p);
    p->pl = pl; p->t = now;
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    p->nf = p->nout = 0;
    if (!build_mgr_has_base(bm)) return;
    // the layout's centre: the base point - its main town (econ.c citizens_home moves it there, TOWNS BY WORTH)
    p->bx = build_mgr_get_base_x(bm); p->by = build_mgr_get_base_y(bm);
    struct def_scan *s = &g_scan;
    *s = (struct def_scan){ .pl = pl, .bx = p->bx, .by = p->by, .tx = s->tx, .ty = s->ty };
    for (int i = 0; i < PLAYER_SLOTS; i++) s->d2[i] = 0x7FFFFFFF;
    grid_each(def_scan_unit, s);
    for (int k = 0; k < 2; k++) {   // the two nearest enemies
        int best = -1;
        for (int i = 0; i < PLAYER_SLOTS; i++)
            if (s->d2[i] != 0x7FFFFFFF && (best < 0 || s->d2[i] < s->d2[best]) && (k == 0 || i != p->f[0].enemy)) best = i;
        float dx, dy;
        if (best >= 0) { dx = (float)(s->x[best] - p->bx); dy = (float)(s->y[best] - p->by); }
        else if (k == 0) {   // nothing seen yet: towards the map centre
            ee_map *map = game_map();
            int n = map ? (int)map_get_size(map) : 0;
            dx = (float)(n / 2 - p->bx); dy = (float)(n / 2 - p->by);
        } else break;
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 4.0f) break;
        struct front *f = &p->f[p->nf];
        f->dx = dx / len; f->dy = dy / len; f->enemy = best;
        f->fx = p->bx + (int)lroundf(f->dx * (float)g_def_dist);
        f->fy = p->by + (int)lroundf(f->dy * (float)g_def_dist);
        p->nf++;
    }
    static struct drop d[64];
    int nd = drop_sites(pl, d, 64);
    for (int i = 0; i < nd && p->nout < 8; i++) {
        if (d[i].food || ivec2_dist2(d[i].p, iv2(p->bx, p->by)) < 144 || !p->nf) continue;
        p->out[p->nout][0] = d[i].p.x + (int)lroundf(p->f[0].dx * 3.0f);
        p->out[p->nout][1] = d[i].p.y + (int)lroundf(p->f[0].dy * 3.0f);
        p->nout++;
    }
}

// ENCLOSE (the coast ring of the town ring, base_ring - [ai_base] enclose until 2026-11-29; the player 2026-11-06: "the tower line with a wall is silly
// anyways, even on land you just go around it, the ai should try to enclose itself fully" - and on an island the wall
// stands at the water's edge, which makes landings impossible instead of keeping the landed troops out; towers packed
// tightly along the coast keep the ships away). Against the cheating base AI on Small Islands (docs/testing.md
// 2026-11-06) 86% of the mod's dead citizens were killed by troops that had landed, the first at 17-40 min. On since
// 2026-11-29 with its dock pockets, the ships not stopping its runs and enclose_safe_tiles 200: a head-to-head on Small
// Islands from epoch 5 (4 AIs, 60 min, 10 games) soldiers +19 (7), units lost -43 (18), citizens +6 (7); on large
// islands (1100 tiles, 300-380 of them safe) the coast walled cost citizens -7 (3.5) for nothing seen - the town ring there.
// A plan per AI every minute (encl_plan): its home continent flood-filled from the base point - at most ENCL_ISLAND
// tiles and no enemy building seen on it: an island, its ring the coast; else the town rings (below). Until
// 2026-12-05 the coast was its land tiles beside the ocean, laid nearest the own buildings first, the tower spots 1
// tile inland and 5 apart; since, the line is ringfit.c's (THE ISLAND'S COAST: at the deep water's edge on the
// shallows, pulled straight, round the docks' pockets). Walls (in defence_tick): up to two straight runs a tick (8
// directions, at most 12 pieces) of free ring tiles the wall can take. Towers: the defence layout's slots become spots
// along the ring, the outposts' after them; the front walls are not built. Stone: the walls first - a whole coast of 77 tiles is 770 stone, 4-5 towers; with 6 stone gatherers the extra
// towers took it all (from minute 10 every tick found under the 110 a piece needs): the extra towers wait for the open
// ring's stone (up to 40 pieces), and the economy puts workers on stone for it (econ.c, encl_stone).
#define ENCL_RING 2048
#define ENCL_LEFT 16   // A PIECE THE GAME DIDN'T LAY: tiles left out a ring remembers
internal unsigned g_bd_picks[PLAYER_SLOTS], g_bd_nopick[PLAYER_SLOTS];   // DIAG (A PIECE THE GAME DIDN'T LAY): builders asked of build.c's pick, none found
#define ENCL_ISLAND 8000
#define ENCL_SAFE 9
internal int g_encl_safe = 0;
internal int g_encl_from = 40, g_encl_runs = 1, g_encl_flight = 0;
// DOCK POCKETS (enclose_dock_gates until 2026-11-29; the player 2026-11-07: "a small open section with a gate that has space for docks and
// boarding, or several on larger islands"): the coast within ENCL_POCKET - 1 tiles of its dock nearest the town (and
// of one ringfit.c's FIT_POCKET_APART from it on a larger island; the other docks stand in the line) stays open for
// the ships - room beside the dock for the landings' boarding (2 tiles were the dock's: on a walled Small
// Islands coast 28 of 56 boardings found no meeting point, every free tile by the sea taken) - and the coast's line goes
// round it, with a gate: what lands in the pocket meets the gate (ringfit.c THE ISLAND'S COAST).
#define ENCL_POCKET 5
// THE TOWN RING ([ai_base] base_ring: the AI's walls or none - this ring and territories.c BORDER WALLS; on since
// 2026-11-27 by the player's call, "turn it on", its measurement in ringfit.c and docs/testing.md: no gain shown against
// the AIs. The player 2026-11-13: "right now its open lines and messy, is it possible to plan a propper ring with
// gates and towers around the base? extending it once the base grew enough with stuff worth protecting" - and his
// choices: the town and the mines worked near it inside, an outgrown side moved out with the old stretch left standing
// as an inner wall, the ring only once the economy stands). Round a town - its buildings within RING_SPAN of its
// anchor joined by gaps of RING_LINK at most (TOWNS BY WORTH below; not its towers: they stand on the ring's inside) - and
// every mine its citizens work within RING_MINE of one of them. Its line, its gates and its tower spots: ringfit.c
// THE FITTED RING. The ring's tiles and those beside it are kept free of new buildings (the packing asks ring_blocks).
// Until 2026-11-27 the line was an octagon - eight straight sides 4 tiles beyond what it held, a side moved out 8
// further when the town pressed on it, a gate in the middle of each ([ai_base] ring_fitted = 0 for a day): it walled
// the sea's side too and stood open as long (shut off at none of 188 looks against 7 of 268, docs/testing.md).
#define RING_MINE 8
#define RING_LINK 8
#define RING_BOX 128
internal int g_ring = 0, g_v_ring = -1;
// TOWNS BY WORTH (the player 2026-11-30: "is it just the ai's starting town or would it wall other valuable centers an
// territories? id like to get away from threating the starting point as special, games like a new world are expected
// to more or less abandon it" - the ring went round the build manager's base point, the start, whatever became of
// it): its buildings (not towers) joined by gaps of RING_LINK at most are a town, worth its buildings' (a house or a
// field 1, another building 3, a Town Center or Settlement 9); the RING_N most valuable of at least RING_WORTH get a
// slot each (struct encl and ringfit.c's plan) kept by the town it went to - the town with a building nearest the
// slot's anchor; a town under it, or gone, loses its slot and no piece more is laid there. A town's anchor: its Town
// Center or Settlement nearest its middle, else its building nearest it. A ring's line keeps halfway to its other
// ringed towns (as to the enemy's buildings). The most valuable is the main town: the coast ring's island is its
// (g_tn_main; the base point moves there - econ.c THE BASE AT THE MAIN TOWN). ([ai_base] ring_towns, how many, for an hour: the player, "would it do harm to just set it unlimited?
// than the ai simply rings any valuable towns if it has them" - and:)
// WORTH ITS STONE (the player 2026-11-30: "maaybe scale town worth against stone icome? aka how valuable is the stone
// cinvestment compared to the town its suposed to protect"): a ring is started only where its price - all its pieces -
// is at most RING_SHARE of what its town's buildings cost, both in work: each resource weighed by what a citizen
// gathers of it a minute against the average (ring_work - stone dear where it is slow to get). Weighed by the stone
// income first: the AI's stone workers are staffed for the rings that pay, so a ring that didn't pay kept the income
// low and itself unpaid (the main town's ring started at 16-87 minutes against about 15, the weight at its cap of 4). A ring that doesn't pay is planned and nothing more: no
// stone held, no tower spots, no ground kept free; one being laid is laid to its end; the coast ring of an island
// always pays (the player's: the island's wall, [[island-wall-timing]]).
// ONE RING AN AREA (the player 2026-11-30, of three screenshots - walls beside walls, pockets, towers in clumps: "it
// aint winning no architecture contest with these..."; one AI's log: six towns, four of them camps of worth 12-18 - a
// Settlement and a few houses by a mine - 20-40 tiles apart, each with its own ring keeping halfway to the others, its
// main ring planned 8 times as the town grew out of it, 19 towers by mines beside the rings' own):
// - towns whose buildings come within RING_JOIN of each other are one town for the ring - one line round them all, not
//   one between them -, while the whole fits in RING_SPAN (the window's reach round its anchor); RING_JOIN 40, as two
//   rings' margins and more: at 24 towns 25-60 tiles apart kept their own rings, each keeping halfway to the other -
//   by its own buildings, so the plan never held and was planned anew every look (25 plans in 40 minutes);
// - RING_WORTH 40, not 12: a camp gets no ring of its own (its mine its tower), it joins a near town's or grows into one;
// - ringfit.c ROOM TO GROW: the line's margin grows with its town's worth and with each time the town walked out of it;
// - towers keep TOWER_GAP tiles from each other (tower_crowds: the ring's spots, the defence slots, a fort's corners - a
//   tower there is its corner - and a mine's tower), and a mine a laid ring holds gets no tower of its own.
#define RING_N 8
#define RING_WORTH 40
#define RING_JOIN 40
#define RING_SPAN 60
#define RING_MID 10
#define TOWER_GAP 3
#define RING_SHARE 50   // percent
// THE QUIET LAND'S RINGS (the player 2026-12-13, of a screenshot - one AI's eight rings, nine gates in 77 x 77 tiles of
// a territory with nothing but its own land and a back sea round it: "the ais wall placment still feels a bit
// spammy"; asked for the realm walled, not its towns, and none in the backland: "yes, go ahead", and "walling in in
// the backland preemtivly can still be resonable, but it better be valuable and focused"). A town is ringed where the
// enemy comes by land: a building of its on land that is not quiet (territories.c tv_quiet) - enemy soldiers seen in
// or by its territory in the last RING_QUIET_MS (a landing too), or an enemy's building seen on it or on the land
// beside it. A town all on quiet land - the backland, a front nobody came to - gets a ring only when it is valuable,
// worth RING_QUIET_WORTH, and the line focused: RING_QUIET_TILES pieces at most for 100 of its worth (those eight
// rings: 37 to 115 pieces for towns worth 72 to 179, 0.40 to 1.13 a point). A lesser one has its slot after all other
// towns (ring_assign). A ring begun is laid to its end as any - chosen for its stone, or a quarter of its line
// standing (a loaded save knows no more of it) -, and walls that stand stay. An island's coast ring is not asked.
// What told nothing apart (the player's own game played on from minute 45 to 160, four times each way):
// - the backland alone: a town is founded at the realm's edge, a front, and had its ring before the land beyond was
//   taken - one or two towns a game in the backland without a ring begun, 678 pieces laid against 648;
// - a front's seas: with a border sea along it (an enemy's land on the same sea) or enemy warships seen there in the
//   last ten minutes no land was quiet - every coast is such (of 190 looks at a town 14 found it on quiet land), 598
//   pieces against 552. A wall stops no ship; what lands shows as soldiers;
// - land it doesn't hold (no tower, no production building of its there): a few houses over a territory's border made
//   a town a front's at 60 of those looks. Asked as its own land now.
// WORTH ITS STONE holds back no ring of a grown AI: those lines cost 26 to 169 against towns of 1700 to 3500.
// MEASURED (one DLL, the rule for one side - [autotest] v_ring_quiet=0 for the variant players -, 8 + 8 games each,
// the seat's edge taken out): Continental, 4 AIs, small to 100 min: 34 ring pieces an AI against 50 (the rule -16, se
// 12), kills +10 (18), losses +8 (14), buildings lost +3 (8), citizens at the end +11 (19); large to 120 min: 74
// pieces against 90 (-16, se 13), kills +15 (19), losses +1 (9), buildings lost -9 (10), citizens +5 (9) - fewer
// pieces, nothing else told from noise. The player's game from minute 45 to 160, every AI each way, 4 + 4 games: 552
// pieces against 650 (305 to 704, 510 to 812); of the 107 towns found on quiet land 43 were valuable and focused, 43
// had their ring begun before, 21 were left without one.
#define RING_QUIET_WORTH 100
#define RING_QUIET_TILES 60
#define RING_QUIET_MS 600000
internal int g_v_ring_quiet = -1;   // [autotest] v_ring_quiet=0: the variant players ring the quiet land's towns as all others
#define RING_QUIET(idx) PV(idx, g_v_ring_quiet, 1)
internal int tv_quiet(unsigned idx, int x, int y, uint32_t now, uint32_t memory, int *why);   // territories.c: 1 quiet land of its, 0 not (why: TVQ_ bits), -1 no view of its territories yet
enum { TVQ_SOLDIERS = 1, TVQ_BUILDINGS = 2 };
internal void fit_ordered(unsigned idx, int slot, uint32_t now);   // ringfit.c
internal int fit_begun(unsigned idx, int slot);
internal void fit_waits(unsigned idx, int slot, uint32_t now);
internal int fit_chosen(unsigned idx, int slot);
internal int fit_ungated(unsigned idx, int slot);
internal int fit_mine_in(unsigned idx, int slot, int x, int y);
internal void fit_clear(unsigned idx, int slot);
internal int ally_untrusted(ee_player *pl, ee_player *o);   // diplo.c TRUST
internal int trusts(int ai, int j);
internal struct encl {
    ee_player *pl; uint32_t t, log_t; int island, tiles, walled;
    int nring; int16_t rx[ENCL_RING], ry[ENCL_RING];   // in build order
    int nslot; int16_t sx[96], sy[96];                 // tower spots
    int ngate; struct { int16_t x, y; uint8_t dir, tries; } gate[16];
    int town;   // the town ring (base_ring): its line and gates ringfit.c's
    int nopen; int16_t open_x[32], open_y[32];   // pieces taken down for a pocket: never walled again
    int box_x, box_y; uint8_t box[RING_BOX * RING_BOX / 8];   // the ring and the tiles beside it: no building there
    struct { int16_t ax, ay, bx, by; uint32_t t; uint8_t seen, picked, nopick; int type; } pend[24];   // runs ordered (seen: encl_refused looked at it; DIAG the builders picked for it, picks that found none)
    struct { int16_t x, y; uint8_t n; uint32_t t; unsigned pocket; } left[ENCL_LEFT];   // A PIECE THE GAME DIDN'T LAY: tiles left out, times, when last; the land it was left out on when not its town's (A CLEARING IN THE WOODS)
    unsigned left_n;   // pieces left out so far
    unsigned land, skip_pocket;   // the land its town (its island) stands on (encl_lay; 0 none known), tiles skipped as a pocket of another (A CLEARING IN THE WOODS)
    unsigned runs, pieces, gates;
    int stone;   // the open ring's walls (the wall it builds now)
    int ready;   // citizens enough for the walls (enclose_citizens), at the last tick
    int safe, mines, safe_mines, sheltered;   // safe space: land and mines beyond ENCL_SAFE of the sea; enough of it
    unsigned skip_pend, skip_fire, skip_raid, skip_stone, skip_econ, skip_shut, skip_lay;   // DIAG: why the scans since the last log ordered nothing
    int slot, worth, cl; int16_t ax, ay;   // TOWNS BY WORTH: its slot; its town's worth (0: no town), its town in the scan (g_tn_cl), its anchor
    int value, price, pays, scarce;   // WORTH ITS STONE: what its town's buildings cost, the ring's price (stone weighed), it pays; stone's weight in percent
    int quiet, loud;   // THE QUIET LAND'S RINGS: its town stands on quiet land (2: and gets no ring for it); else why not (TVQ_ bits)
} g_encs[PLAYER_SLOTS][RING_N];   // [0] the coast ring on an island, else the town rings
// ONE PLAN (the player 2026-11-30, of a screenshot - stubs of wall all over a town's shore: "has the ai any idea what it
// want to archive with its walls? its a completyl wild mess"). Three things had each laid a part of a different line:
// - the coast ring or the town rings was decided each look by an enemy building seen on the land right then - one AI
//   laid 42 pieces of its 288-tile coast ring between minutes 33 and 47, the town rings had their turn before and
//   after: a land an enemy building was ever seen on is shared from then on (g_encl_shared), town rings only;
// - a ring begun was weighed again as worth its stone or not - one stood at 27 of its 85 pieces, given up after 20
//   minutes without stone (one ring at a time waits for it) and planned anew, then "not worth its stone": a ring with
//   pieces of its line standing pays, its price the pieces still open, and waits in no line for its stone;
// - SITE FORTS put their square round a mine a ring holds in (ringfit.c fit_mine_in): none there.
internal unsigned g_encl_shared[PLAYER_SLOTS][8];   // ONE PLAN: the lands (area_id 2) an enemy building was seen on, this game
internal int encl_shared(unsigned idx, unsigned hc, int seen) {   // seen: one is now - remembered
    for (int i = 0; i < 8; i++) {
        if (g_encl_shared[idx][i] == hc) return 1;
        if (!g_encl_shared[idx][i] && seen) { g_encl_shared[idx][i] = hc; return 1; }
    }
    return seen;
}
internal int ring_holds(unsigned idx, int x, int y) {   // ONE PLAN: a mine at x, y inside a town ring that is laid
    for (int r = 0; r < RING_N; r++) {
        struct encl *e = &g_encs[pslot(idx)][r];
        if (e->town && e->pays && e->nring && fit_mine_in(idx, r, x, y)) return 1;
    }
    return 0;
}
internal int tower_crowds(ee_player *pl, int x, int y) {   // ONE RING AN AREA: a tower of pl's (any state) within TOWER_GAP tiles of x, y
    for (int ty = y - TOWER_GAP; ty <= y + TOWER_GAP; ty++)
        for (int tx = x - TOWER_GAP; tx <= x + TOWER_GAP; tx++) {
            ee_tile *tile = map_tile_at(tx, ty);
            for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
                ee_unit *o = tilenode_get_object(node);
                ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                if (td && unit_get_owner(o) == pl && unit_alive(o) && is_tower_type(unit_type_get_id(td))) return 1;
            }
        }
    return 0;
}
internal ivec2 g_tn_main[PLAYER_SLOTS];   // TOWNS BY WORTH: the main town's anchor (the base point while there is none)
internal int16_t g_tn_cl[2048];   // the last scan's building i: its town (-1: a tower)

struct encl_scan { ee_player *pl; unsigned hc; int nb, enemy; ivec2 b[2048]; uint8_t bs[2048], btower[2048], bw[2048]; int16_t bt[2048]; int nd; ivec2 *d; int nfoe; ivec2 foe[8]; int neb; ivec2 *eb; uint8_t *esz; int nab; ivec2 *ab; uint8_t *asz; };   // esz: eb's sides, 0 a tower (ringfit.c THE MIXED BORDER); ab, asz: a trusted ally's buildings (ringfit.c A TRUSTED ALLY'S TOWN BESIDE IT)
internal void encl_scan_unit(ee_unit *u, void *ctx) {   // own buildings and docks, an enemy building on the continent
    struct encl_scan *s = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *o = unit_get_owner(u);
    int fam = unit_type_get_class_id(td), t = unit_type_get_id(td);
    if (o && o != s->pl && fam == CLS_LAND && unit_alive(u) && unit_on_map(u) && player_get_index(o) > 0 && is_enemy(s->pl, o)) {
        ivec2 p = unit_get_tile(u);   // DIAG: enemy soldiers on the continent
        if (area_id(p, 2) == s->hc) { if (s->nfoe < 8) s->foe[s->nfoe] = p; s->nfoe++; }
        return;
    }
    if (!o || (!class_is_building(fam)) || !unit_alive(u) || is_wall(t)) return;
    ivec2 p = unit_get_tile(u);
    if (o == s->pl) {
        if (t == UT(B_DOCK)) list_add(s->d, s->nd, p);
        if (s->nb < 2048) {   // its tile is its footprint's corner (packing.c), size its side
            int sz = unit_type_get_size(td);
            s->bs[s->nb] = (uint8_t)(sz < 1 ? 1 : sz > 16 ? 16 : sz);
            s->btower[s->nb] = (uint8_t)is_tower_type(t);
            s->bt[s->nb] = (int16_t)t;
            s->bw[s->nb] = (uint8_t)(t == UT(B_HOUSE) || is_field_type(t) ? 1 : UT_IN(t, UT_TOWNS) ? 9 : 3);   // TOWNS BY WORTH
            s->b[s->nb++] = p;
        }
    } else if (player_get_index(o) > 0 && ((is_enemy(s->pl, o) && seen_by(u, s->pl)) || ally_untrusted(s->pl, o))) {   // diplo.c TRUST: an ally not trusted yet as an enemy here
        if (area_id(p, 2) == s->hc) s->enemy = 1;
        if (list_room(s->esz, s->neb + 1)) {   // the town ring keeps halfway to them
            int sz = unit_type_get_size(td);
            s->esz[s->neb] = (uint8_t)(is_tower_type(t) ? 0 : sz < 1 ? 1 : sz > 16 ? 16 : sz);
            list_add(s->eb, s->neb, p);
        }
    } else if (player_get_index(o) > 0 && !is_enemy(s->pl, o) && trusts((int)pslot(player_get_index(s->pl)), player_get_index(o)) && !is_tower_type(t)
               && list_room(s->ab, s->nab + 1) && list_room(s->asz, s->nab + 1)) {   // a trusted ally's, not its towers (they stand on its ring's inside)
        int sz = unit_type_get_size(td);
        s->asz[s->nab] = (uint8_t)(sz < 1 ? 1 : sz > 16 ? 16 : sz);
        s->ab[s->nab++] = p;
    }
}
internal int encl_walled(int x, int y);
internal int encl_coast(ivec2 q) {
    for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++)
            if ((dx || dy) && area_id(iv2(q.x + dx, q.y + dy), 1)) return 1;
    return 0;
}
// INLAND WATER (the player 2026-12-08, of the "Age of AI" planets map: "the ais never explore the water or settle
// across it" - his P2 had walled its town in by minute 14 and had 2 - 7 citizens at work for the rest of the game): a
// water that touches one landmass at most - a river or a lake inside a land - brings nobody from elsewhere, and its
// banks are no coast to wall. P2's town stood on a strip between two arms of a river: the island's flood stopped at the
// fords (THE LAND OVER THE FORDS below), the strip was an island of 263 tiles, and its coast ring walled both banks -
// the fords too - and put its gates on the river. A water: its tiles joined side by side (the game's number won't do:
// one number held the rivers of several planets), space with space; a landmass: ground and shallow water joined side by
// side (cliffs and trees in it), SEA_MASS tiles at least - an islet in a river is none. Worked out once a map.
#define SEA_MASS 40
internal struct { ee_map *map; int size; uint8_t *open; } g_inland;   // per tile: 1 a water of two landmasses or more
internal int sea_ground(ivec2 p) {   // ground or shallow water: a landmass's
    ee_tile *t = map_tile_at(p.x, p.y);
    return t && (!area_id(p, 1) || tile_is_shallows(t));
}
internal int sea_space(ivec2 p) { ee_tile *t = map_tile_at(p.x, p.y); return t && tile_is_space(t); }
internal void sea_waters(ee_map *map, int n) {
    free(g_inland.open);
    g_inland.map = map; g_inland.size = n;
    g_inland.open = calloc((size_t)n * (size_t)n, 1);
    uint32_t *mass = calloc((size_t)n * (size_t)n, sizeof *mass), id = 0;
    uint8_t *seen = calloc((size_t)n * (size_t)n, 1);
    int *q = malloc((size_t)n * (size_t)n * sizeof *q);
    static const int nb4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int s = 0; g_inland.open && mass && seen && q && s < n * n; s++) {   // the landmasses, those under SEA_MASS tiles taken out again
        if (mass[s] || !sea_ground(iv2(s % n, s / n))) continue;
        int h = 0, t = 0;
        mass[s] = ++id; q[t++] = s;
        while (h < t) {
            int c = q[h++];
            for (int d = 0; d < 4; d++) {
                int x = c % n + nb4[d][0], y = c / n + nb4[d][1];
                if (x < 0 || y < 0 || x >= n || y >= n || mass[y * n + x] || !sea_ground(iv2(x, y))) continue;
                mass[y * n + x] = id; q[t++] = y * n + x;
            }
        }
        if (t < SEA_MASS) for (int k = 0; k < t; k++) mass[q[k]] = UINT32_MAX;
    }
    for (int s = 0; g_inland.open && mass && seen && q && s < n * n; s++) {   // the waters, each with its landmasses
        if (seen[s] || !area_id(iv2(s % n, s / n), 1)) continue;
        int h = 0, t = 0, space = sea_space(iv2(s % n, s / n)), many = 0;
        uint32_t first = 0;
        seen[s] = 1; q[t++] = s;
        while (h < t) {
            int c = q[h++];
            for (int d = -1; d < 4; d++) {
                int x = c % n + (d < 0 ? 0 : nb4[d][0]), y = c / n + (d < 0 ? 0 : nb4[d][1]);
                if (x < 0 || y < 0 || x >= n || y >= n) continue;
                uint32_t m = mass[y * n + x];
                if (m && m != UINT32_MAX) { if (!first) first = m; else if (first != m) many = 1; }
                if (d < 0 || seen[y * n + x] || !area_id(iv2(x, y), 1) || sea_space(iv2(x, y)) != space) continue;
                seen[y * n + x] = 1; q[t++] = y * n + x;
            }
        }
        if (many) for (int k = 0; k < t; k++) g_inland.open[q[k]] = 1;
    }
    free(mass); free(seen); free(q);
}
internal int sea_inland_at(ivec2 p) {   // a water tile of an inland water
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    if (n <= 0 || p.x < 0 || p.y < 0 || p.x >= n || p.y >= n || !area_id(p, 1)) return 0;
    if (g_inland.map != map || g_inland.size != n) sea_waters(map, n);
    return g_inland.open && !g_inland.open[p.y * n + p.x];
}
internal int encl_sea_coast(ivec2 q) {   // beside a water that isn't inland
    for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++) {
            ivec2 w = iv2(q.x + dx, q.y + dy);
            if ((dx || dy) && area_id(w, 1) && !sea_inland_at(w)) return 1;
        }
    return 0;
}
internal int encl_walled(int x, int y) {   // a wall or gate piece on the tile (anyone's, any state)
    ee_tile *tile = map_tile_at(x, y);
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (td && unit_type_get_is_wall(td)) return 1;
    }
    return 0;
}
struct encl_key { int16_t x, y; };   // a tile of a ring's line
internal int encl_on(unsigned idx) { return PV(idx, g_v_ring, g_ring); }   // a ring of either kind
internal int ring_own_gate(ee_player *pl, int x, int y) {   // a gate piece of pl's on the tile
    ee_tile *tile = map_tile_at(x, y);
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (td && unit_get_owner(o) == pl && ut_role(unit_type_get_id(td), UTR_GATE)) return 1;
    }
    return 0;
}
// WORTH ITS STONE: a unit of resource r in units of the average one's work - what a citizen gathers of each a minute
// (econ.c g_rate: the walk and the epoch's gathering in it), 0.5 to 4 times: stone's price as dear as it is to get
internal float ring_work(unsigned idx, int r) {
    float avg = 0, pw = g_rate[idx].per_worker[r];
    for (int q = 2; q < 7; q++) avg += g_rate[idx].per_worker[q] / 5.0f;
    float w = pw > 0.1f ? avg / pw : 4.0f;
    return w < 0.5f ? 0.5f : w > 4.0f ? 4.0f : w;
}
internal int tn_find(int16_t *par, int i) { while (par[i] != i) { par[i] = par[par[i]]; i = par[i]; } return i; }
internal int tn_gap(ivec2 a, int sa, ivec2 b, int sb) {   // the gap between two footprints (corner, side): the greater of its two ways, 0 touching
    int gx = b.x > a.x + sa - 1 ? b.x - (a.x + sa - 1) : a.x > b.x + sb - 1 ? a.x - (b.x + sb - 1) : 0;
    int gy = b.y > a.y + sa - 1 ? b.y - (a.y + sa - 1) : a.y > b.y + sb - 1 ? a.y - (b.y + sb - 1) : 0;
    return gx > gy ? gx : gy;
}
// TOWNS BY WORTH: the towns of the scan (g_tn_cl), the slots given to the most valuable; the main town's anchor
internal ivec2 ring_assign(struct encl_scan *s, unsigned idx, ivec2 base, uint32_t now) {
    static int16_t par[2048];
    static int worth[2048], value[2048], sx[2048], sy[2048], cnt[2048];
    static uint8_t loud[2048];   // THE QUIET LAND'S RINGS: a building of the town on land that is not quiet - why (TVQ_ bits)
    struct { int cl, worth, value, loud; ivec2 at; int slot; } cand[RING_N];
    int nb = s->nb, nc = 0, want = RING_N;
    for (int i = 0; i < nb; i++) { par[i] = (int16_t)i; worth[i] = value[i] = sx[i] = sy[i] = cnt[i] = 0; loud[i] = 0; }
    for (int i = 0; i < nb; i++) {   // joined by gaps of RING_LINK at most
        if (s->btower[i]) continue;
        for (int j = i + 1; j < nb; j++) {
            if (s->btower[j] || tn_gap(s->b[i], s->bs[i], s->b[j], s->bs[j]) > RING_LINK) continue;
            int a = tn_find(par, i), c = tn_find(par, j);
            if (a != c) par[c] = (int16_t)a;
        }
    }
    {   // ONE RING AN AREA: towns within RING_JOIN of each other joined while the whole spans RING_SPAN at most
        static int16_t bx0[2048], by0[2048], bx1[2048], by1[2048];
        for (int i = 0; i < nb; i++) bx0[i] = by0[i] = 0x7FFF, bx1[i] = by1[i] = -1;
        for (int i = 0; i < nb; i++) {
            if (s->btower[i]) continue;
            int r = tn_find(par, i), x1 = s->b[i].x + s->bs[i] - 1, y1 = s->b[i].y + s->bs[i] - 1;
            if (s->b[i].x < bx0[r]) bx0[r] = (int16_t)s->b[i].x;
            if (s->b[i].y < by0[r]) by0[r] = (int16_t)s->b[i].y;
            if (x1 > bx1[r]) bx1[r] = (int16_t)x1;
            if (y1 > by1[r]) by1[r] = (int16_t)y1;
        }
        for (int joined = 1; joined; ) {
            joined = 0;
            for (int a = 0; a < nb; a++) {
                if (par[a] != a || bx1[a] < 0) continue;
                for (int c = a + 1; c < nb; c++) {
                    if (par[c] != c || bx1[c] < 0) continue;
                    int gx = bx0[c] > bx1[a] ? bx0[c] - bx1[a] : bx0[a] > bx1[c] ? bx0[a] - bx1[c] : 0;
                    int gy = by0[c] > by1[a] ? by0[c] - by1[a] : by0[a] > by1[c] ? by0[a] - by1[c] : 0;
                    int x0 = bx0[a] < bx0[c] ? bx0[a] : bx0[c], x1 = bx1[a] > bx1[c] ? bx1[a] : bx1[c];
                    int y0 = by0[a] < by0[c] ? by0[a] : by0[c], y1 = by1[a] > by1[c] ? by1[a] : by1[c];
                    if (gx > RING_JOIN || gy > RING_JOIN || x1 - x0 > RING_SPAN || y1 - y0 > RING_SPAN) continue;
                    par[c] = (int16_t)a; bx1[c] = -1;
                    bx0[a] = (int16_t)x0; by0[a] = (int16_t)y0; bx1[a] = (int16_t)x1; by1[a] = (int16_t)y1;
                    joined = 1;
                }
            }
        }
    }
    for (int i = 0; i < nb; i++) {
        if (s->btower[i]) { g_tn_cl[i] = -1; continue; }
        int r = tn_find(par, i);
        g_tn_cl[i] = (int16_t)r;
        worth[r] += s->bw[i];
        for (int q = 2; q < 7; q++) value[r] += (int)((float)unit_cost(s->pl, s->bt[i], q) * ring_work(idx, q));
        sx[r] += s->b[i].x * 2 + s->bs[i]; sy[r] += s->b[i].y * 2 + s->bs[i]; cnt[r]++;
        int why = TVQ_SOLDIERS | TVQ_BUILDINGS;   // the rule off: as if the enemy came everywhere
        if (!(RING_QUIET(idx) && tv_quiet(idx, s->b[i].x + s->bs[i] / 2, s->b[i].y + s->bs[i] / 2, now, RING_QUIET_MS, &why) > 0)) loud[r] |= (uint8_t)why;
    }
    for (int k = 0; k < want; k++) {   // the most valuable of RING_WORTH or more - THE QUIET LAND'S RINGS: its lesser towns after the others
        int best = -1;
        for (int r = 0; r < nb; r++) {
            if (par[r] != r || s->btower[r] || worth[r] < RING_WORTH) continue;
            int low = !loud[r] && worth[r] < RING_QUIET_WORTH, blow = best >= 0 && !loud[best] && worth[best] < RING_QUIET_WORTH;
            if (best >= 0 && (low != blow ? low : worth[r] <= worth[best])) continue;
            int taken = 0;
            for (int c = 0; c < nc && !taken; c++) taken = cand[c].cl == r;
            if (!taken) best = r;
        }
        if (best < 0) break;
        int mx = sx[best] / (2 * cnt[best]), my = sy[best] / (2 * cnt[best]), at = -1, ad = 0;
        for (int pass = 0; pass < 2 && at < 0; pass++)   // its Town Center or Settlement nearest its middle (within RING_MID), else its building
            for (int i = 0; i < nb; i++) {
                if (g_tn_cl[i] != best || (!pass && s->bw[i] != 9)) continue;
                int cx = s->b[i].x + s->bs[i] / 2, cy = s->b[i].y + s->bs[i] / 2, d = (cx - mx) * (cx - mx) + (cy - my) * (cy - my);
                if (!pass && d > RING_MID * RING_MID) continue;   // ONE RING AN AREA: one at a joined town's edge left its far side out of the plan's reach
                if (at < 0 || d < ad) { at = i; ad = d; }
            }
        cand[nc].cl = best; cand[nc].worth = worth[best]; cand[nc].value = value[best]; cand[nc].loud = loud[best]; cand[nc].slot = -1;
        cand[nc++].at = iv2(s->b[at].x + s->bs[at] / 2, s->b[at].y + s->bs[at] / 2);
    }
    for (int r = 0; r < RING_N; r++) {   // a slot kept by its town: the one with a building nearest its anchor
        struct encl *e = &g_encs[idx][r];
        int best = -1, bd = 12 * 12 + 1;
        for (int i = 0; e->worth && i < nb; i++) {
            if (g_tn_cl[i] < 0) continue;
            int c = 0, d = ivec2_dist2(s->b[i], iv2(e->ax, e->ay));
            while (c < nc && cand[c].cl != g_tn_cl[i]) c++;
            if (c < nc && cand[c].slot < 0 && d < bd) { bd = d; best = c; }
        }
        e->worth = 0; e->quiet = e->loud = 0;
        if (best >= 0) cand[best].slot = r;
    }
    for (int c = 0; c < nc; c++) {
        for (int r = 0; r < RING_N && cand[c].slot < 0; r++) {
            int used = 0;
            for (int o = 0; o < nc && !used; o++) used = cand[o].slot == r;
            if (!used) cand[c].slot = r;
        }
        struct encl *e = &g_encs[idx][cand[c].slot];
        e->worth = cand[c].worth; e->value = cand[c].value; e->cl = cand[c].cl; e->ax = (int16_t)cand[c].at.x; e->ay = (int16_t)cand[c].at.y;
        e->quiet = !cand[c].loud; e->loud = cand[c].loud;
    }
    g_tn_main[idx] = nc ? cand[0].at : base;
    return g_tn_main[idx];
}
// THE BASE AT THE MAIN TOWN (econ.c citizens_home): 1 when the main town is away from the base point (over 20 tiles) and
// worth half as much again as the most valuable ringed town by the base - its anchor into *mt (none by the base: 0)
internal int ring_main_away(ee_player *pl, unsigned idx, ivec2 base, ivec2 *mt, int *mw, int *bw) {
    int best = -1, at_base = 0;
    for (int r = 0; r < RING_N; r++) {
        struct encl *e = &g_encs[pslot(idx)][r];
        if (e->pl != pl || !e->worth) continue;
        if (best < 0 || e->worth > g_encs[pslot(idx)][best].worth) best = r;
        if (ivec2_dist2(iv2(e->ax, e->ay), base) <= 20 * 20 && e->worth > at_base) at_base = e->worth;
    }
    if (best < 0) return 0;
    struct encl *e = &g_encs[pslot(idx)][best];
    if (ivec2_dist2(iv2(e->ax, e->ay), base) <= 20 * 20) return 0;   // the base is by it
    *mt = iv2(e->ax, e->ay); *mw = e->worth; *bw = at_base;
    return e->worth * 2 > at_base * 3;
}
// packing.c: footprint (x, y, s) on the town ring or a tile beside it
internal int ring_blocks(ee_player *pl, int x, int y, int s) {
    for (int r = 0; pl && r < RING_N; r++) {
        struct encl *e = &g_encs[pslot(player_get_index(pl))][r];
        if (e->pl != pl || !e->town || !e->nring || !e->pays) continue;
        for (int ty = y; ty < y + s; ty++)
            for (int tx = x; tx < x + s; tx++) {
                int bx = tx - e->box_x, by = ty - e->box_y;
                if (bx >= 0 && by >= 0 && bx < RING_BOX && by < RING_BOX && (e->box[(by * RING_BOX + bx) >> 3] >> (bx & 7) & 1)) return 1;
            }
    }
    return 0;
}
internal int ring_order(unsigned idx, int *ord) {   // the slots with a ring, the most valuable town first
    int n = 0;
    for (int r = 0; r < RING_N; r++) {
        if (!g_encs[idx][r].nring || !g_encs[idx][r].pays) continue;   // WORTH ITS STONE: only what pays is laid, owed, guarded
        int k = n++;
        while (k > 0 && g_encs[idx][ord[k - 1]].worth < g_encs[idx][r].worth) { ord[k] = ord[k - 1]; k--; }
        ord[k] = r;
    }
    return n;
}
internal void fit_plan(ee_player *pl, unsigned idx, struct encl *e, struct encl_scan *s, ivec2 b, int n, struct encl_key *k, int *pnk, uint32_t now);   // ringfit.c
internal void fit_slots(struct encl *e, unsigned idx);
internal int fit_on_line(unsigned idx, int x, int y);
internal void encl_plan(ee_player *pl, unsigned idx, struct def_plan *p, uint32_t now) {
    struct encl *e = &g_encs[idx][0];
    if (e->pl == pl && now >= e->t && now - e->t < 60000) return;
    if (e->pl != pl) { memset(g_encs[idx], 0, sizeof g_encs[idx]); memset(g_encl_shared[idx], 0, sizeof g_encl_shared[idx]); for (int r = 0; r < RING_N; r++) fit_clear(idx, r); }
    for (int r = 0; r < RING_N; r++) {
        struct encl *er = &g_encs[idx][r];
        er->pl = pl; er->t = now ? now : 1; er->slot = r;
        er->nring = er->nslot = er->ngate = 0; er->town = 0;
    }
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    ivec2 b = iv2(p->bx, p->by);
    unsigned hc = n > 16 && p->pl == pl ? area_id(b, 2) : 0;
    if (!hc) return;
    {   // THE QUIET LAND'S RINGS: no view of its territories yet (a game's first look, a loaded save's - a ring chosen then is
        // laid to its end): looked again in 5 s, a minute long - then without it, no land quiet
        static uint8_t waited[PLAYER_SLOTS];
        int view = RING_QUIET(idx) ? tv_quiet(idx, b.x, b.y, now, RING_QUIET_MS, NULL) : 0;
        if (view >= 0) waited[idx] = 0;
        else if (waited[idx] < 12) { waited[idx]++; e->t = now > 55000 ? now - 55000 : 1; return; }
    }
    static struct encl_scan s;
    ivec2 *d0 = s.d, *eb0 = s.eb, *ab0 = s.ab;   // the lists kept
    uint8_t *asz0 = s.asz, *esz0 = s.esz;
    memset(&s, 0, sizeof s);
    s.d = d0; s.eb = eb0; s.ab = ab0; s.asz = asz0; s.esz = esz0;
    s.pl = pl; s.hc = hc;
    grid_each(encl_scan_unit, &s);
    ivec2 mt = ring_assign(&s, idx, b, now);   // TOWNS BY WORTH: the main town's land, not the start's
    if (area_id(mt, 2) && area_id(mt, 2) != hc) {   // scanned again for its land's enemies (the buildings the same)
        hc = area_id(mt, 2);
        s.hc = hc; s.enemy = 0; s.nfoe = 0; s.nb = 0; s.nd = 0; s.neb = 0; s.nab = 0;
        grid_each(encl_scan_unit, &s);
    }
    b = mt;
    static struct encl_key k[ENCL_RING];
    int nk = 0;
    e->island = 0; e->tiles = 0; e->sheltered = 0;   // (sheltered was left from before an enemy was seen: "island, safe room enough" on a shared land)
    s.enemy = encl_shared(idx, hc, s.enemy);   // ONE PLAN: once seen, shared
    if (!s.enemy) {   // the continent, flood-filled over its land
        static int16_t qx[ENCL_ISLAND], qy[ENCL_ISLAND];
        uint8_t *mark = calloc((size_t)n * (size_t)n, 1);
        int qn = 0, over = 0;
        if (mark) {
            mark[b.y * n + b.x] = 1; qx[qn] = (int16_t)b.x; qy[qn++] = (int16_t)b.y;
            static const int nb4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
            for (int h = 0; h < qn && !over; h++)
                for (int d = 0; d < 4 && !over; d++) {
                    ivec2 q = iv2(qx[h] + nb4[d][0], qy[h] + nb4[d][1]);
                    if (q.x < 0 || q.y < 0 || q.x >= n || q.y >= n || mark[q.y * n + q.x]) continue;
                    mark[q.y * n + q.x] = 1;
                    // a wall piece takes its tile out of the continent: kept, or the walled coast left the ring.
                    // THE LAND OVER THE FORDS: shallow water is walked, whatever its number (a river's shallows carry
                    // the river's) - the flood stopped at it, and a town between two arms of a river was an island
                    // (INLAND WATER above)
                    if ((area_id(q, 1) ? !tile_is_shallows(map_tile_at(q.x, q.y)) : area_id(q, 2) != hc) && !encl_walled(q.x, q.y)) continue;
                    if (qn >= ENCL_ISLAND) { over = 1; break; }
                    qx[qn] = (int16_t)q.x; qy[qn++] = (int16_t)q.y;
                }
            free(mark);
            e->tiles = qn;
            e->island = !over;
        }
        // SAFE SPACE (enclose_safe_share; the player 2026-11-07: walling a large island is too much, there is safe space
        // inland - "the question the AI has to ask is if it has enough safe space to build without walling in"): its land
        // tiles beyond ENCL_SAFE tiles of the sea (no ship reaches them; not a river's or a lake's: INLAND WATER), by a walk inward from the coast, and the mines
        // (stone, gold, iron) on them. With at least enclose_safe_tiles of them the coast isn't walled (2026-11-07: Small
        // Islands 40 and 152 of 472 / 437, Large Islands 297 and 378 of 983 / 900)
        e->safe = e->safe_mines = e->mines = 0;
        uint8_t *dist = e->island && qn > 0 ? calloc((size_t)n * (size_t)n, 1) : NULL;
        if (dist) {
            static int16_t wx[ENCL_ISLAND], wy[ENCL_ISLAND];
            int wn = 0;
            for (int h = 0; h < qn; h++) dist[qy[h] * n + qx[h]] = 0xFF;   // the land, not reached yet
            for (int h = 0; h < qn; h++)
                if (encl_sea_coast(iv2(qx[h], qy[h]))) { dist[qy[h] * n + qx[h]] = 1; wx[wn] = qx[h]; wy[wn++] = qy[h]; }
            for (int h = 0; h < wn; h++)
                for (int dx = -1; dx <= 1; dx++)
                    for (int dy = -1; dy <= 1; dy++) {
                        int x = wx[h] + dx, y = wy[h] + dy;
                        if (x < 0 || y < 0 || x >= n || y >= n || dist[y * n + x] != 0xFF || wn >= ENCL_ISLAND) continue;
                        dist[y * n + x] = (uint8_t)(dist[wy[h] * n + wx[h]] + 1 < 0xFE ? dist[wy[h] * n + wx[h]] + 1 : 0xFE);
                        wx[wn] = (int16_t)x; wy[wn++] = (int16_t)y;
                    }
            for (int h = 0; h < qn; h++) e->safe += dist[qy[h] * n + qx[h]] > ENCL_SAFE;
            ee_zone **zb = player_get_zones_begin(pl), **ze = player_get_zones_end(pl);   // the mines it knows
            for (int z = 0; zb && zb + z < ze; z++)
                for (int t = 4; zb[z] && t < 7; t++) {
                    ee_unit *ms = zone_site(zb[z], t);
                    int x = ms ? unit_get_x(ms) : -1, y = ms ? unit_get_y(ms) : -1;
                    if (x < 0 || y < 0 || x >= n || y >= n || !dist[y * n + x]) continue;
                    e->mines++;
                    e->safe_mines += dist[y * n + x] > ENCL_SAFE;
                }
            free(dist);
        }
        e->sheltered = e->island && g_encl_safe > 0 && e->safe >= g_encl_safe;
        if (e->sheltered) e->island = 0, nk = 0;   // no coast ring: enough room out of the ships' reach
    }
    struct encl *e0 = e;
    int towns = !e0->island && PV(idx, g_v_ring, g_ring);   // the town rings (base_ring): where no coast ring is built
    for (int r = 0; r < RING_N; r++) {   // the coast ring in slot 0, else a town ring a slot
        e = &g_encs[idx][r];
        if (r && !towns) break;
        if (towns || e0->island) {   // ringfit.c THE ISLAND'S COAST: the coast ring planned as a town's, round its main town
            if (towns && !e->worth) { fit_clear(idx, r); continue; }   // no town of its: nothing more laid there
            e->town = 1; b = towns ? iv2(e->ax, e->ay) : mt; nk = 0;
            if (r) { e->island = 0; e->tiles = e0->tiles; e->sheltered = e0->sheltered; e->safe = e0->safe; e->mines = e0->mines; e->safe_mines = e0->safe_mines; }
            fit_plan(pl, idx, e, &s, b, n, k, &nk, now);
        }
        int m = nk < ENCL_RING ? nk : ENCL_RING, walled = 0;   // in ringfit.c's order along the line
        for (int i = 0; i < m; i++) { e->rx[i] = k[i].x; e->ry[i] = k[i].y; walled += encl_walled(k[i].x, k[i].y); }
        e->nring = m; e->walled = walled;
        if (e->town) fit_slots(e, idx);   // its tower spots
        {
            static const enum ut_name wl[] = { UT_WALL_LINE };
            int wt = 0;
            for (int i = (int)(sizeof wl / sizeof *wl) - 1; i >= 0 && !wt; i--) if (ut_has(g_ut[wl[i]]) && can_build(pl, g_ut[wl[i]])) wt = g_ut[wl[i]];
            e->stone = wt ? (m - walled) * unit_cost(pl, wt, 4) : 0;
            // WORTH ITS STONE: the whole line's price in work, as the town's value
            e->scarce = (int)(ring_work(idx, 4) * 100.0f);
            e->price = 0;
            for (int q = 2; wt && q < 7; q++) e->price += (int)((float)((m - walled) * unit_cost(pl, wt, q)) * ring_work(idx, q));   // ONE PLAN: what is still to lay
            e->pays = !e->town || e->island || fit_chosen(idx, e->slot) || (m && !fit_ungated(idx, e->slot) && (walled > 0 || (int64_t)e->price * 100 <= (int64_t)e->value * RING_SHARE));   // ways without a gate: never begun, also where a neighbour's ring already stands on its line (P3 2026-12-02: 11 such pieces, 79 ways without a gate, laid)   // ONE PLAN: begun, finished
            if (e->quiet) e->quiet = 1;
            if (e->pays && e->town && !e->island && e->quiet && !fit_chosen(idx, e->slot) && walled * 4 < m && (e->worth < RING_QUIET_WORTH || m * 100 > e->worth * RING_QUIET_TILES)) { e->pays = 0; e->quiet = 2; }   // THE QUIET LAND'S RINGS
        }
        if (g_log && s.nfoe) {   // DIAG: enemy soldiers on the island, the open ring tiles
            char buf[512];
            int len = snprintf(buf, sizeof buf, "# enclose diag: P%u at %.1f min: %d enemy soldiers on the continent (", idx, now / 60000.0, s.nfoe);
            for (int i = 0; i < s.nfoe && i < 8 && len < 400; i++) len += snprintf(buf + len, sizeof buf - (size_t)len, "%s%d,%d", i ? " " : "", s.foe[i].x, s.foe[i].y);
            len += snprintf(buf + len, sizeof buf - (size_t)len, "), open ring:");
            for (int i = 0, shown = 0; i < m && shown < 16 && len < 480; i++)
                if (!encl_walled(k[i].x, k[i].y)) { len += snprintf(buf + len, sizeof buf - (size_t)len, " %d,%d", k[i].x, k[i].y); shown++; }
            fprintf(g_log, "%s\n", buf);
        }
        if (g_log && (!e->log_t || now - e->log_t >= 300000)) {
            e->log_t = now ? now : 1;
            // DIAG: what the open ring tiles hold, and what the island's land borders on
            static const enum ut_name wline[] = { UT_WALL_LINE };
            int wtype = 0, place = 0, obj = 0, bare = 0, nb_ocean = 0, nb_none = 0, nb_other = 0;
            for (int i = (int)(sizeof wline / sizeof *wline) - 1; i >= 0 && !wtype; i--) if (ut_has(g_ut[wline[i]]) && can_build(pl, g_ut[wline[i]])) wtype = g_ut[wline[i]];
            for (int i = 0; i < m && wtype; i++) {
                int x = e->rx[i], y = e->ry[i];
                if (encl_walled(x, y)) continue;
                if (can_place(pl, wtype, iv2(x, y))) { place++; continue; }
                ee_tile *tile = map_tile_at(x, y);
                int any = 0;
                for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
                    ee_unit *o = tilenode_get_object(node);
                    ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                    if (td && !any) {
                        any = 1;
                        if (obj < 6) fprintf(g_log, "# enclose diag: P%u ring %d,%d holds type %d class %d\n", idx, x, y, unit_type_get_id(td), unit_type_get_class_id(td));
                    }
                }
                if (any) obj++; else bare++;
            }
            for (int dx = -40; e->island && dx <= 40; dx++)
                for (int dy = -40; dy <= 40; dy++) {
                    ivec2 q = iv2(b.x + dx, b.y + dy);
                    if (q.x < 1 || q.y < 1 || q.x >= n - 1 || q.y >= n - 1 || area_id(q, 2) != hc || area_id(q, 1)) continue;
                    static const int nb4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
                    for (int d = 0; d < 4; d++) {
                        ivec2 r2 = iv2(q.x + nb4[d][0], q.y + nb4[d][1]);
                        unsigned c = area_id(r2, 2), o = area_id(r2, 1);
                        if (c == hc && !o) continue;
                        if (o) nb_ocean++; else if (!c) nb_none++; else nb_other++;
                    }
                }
            fprintf(g_log, "# enclose diag: P%u open ring tiles: %d placeable, %d hold an object, %d bare but refused; the land's edges: %d ocean, %d no area, %d another land\n",
                    idx, place, obj, bare, nb_ocean, nb_none, nb_other);
            fprintf(g_log, "# enclose: P%u at %.1f min: %s (continent %d tiles%s), town %d at %d,%d worth %d - value %d, the ring's price %d (stone weighed %d%%): %s%s%s%s%s; ring %d tiles, %d walled, tower spots %d, gates %d, docks %d; runs %u, pieces %u, gates built %u; skipped: pending %u, tower fire %u, enemies near %u, no stone %u, few citizens %u, would shut in %u, refused by the game %u, in a clearing of the woods %u; pieces the game left out %u so far; builders sent on along the wall %u, none in reach %u; safe space %d of %d tiles, mines %d of %d%s\n",
                    idx, now / 60000.0, e->sheltered ? "island, safe room enough" : e->island ? "island" : "town ring", e->tiles,
                    e->island || e->sheltered ? "" : s.enemy ? ", an enemy on it" : " or more", e->slot, e->ax, e->ay, e->worth, e->value, e->price, e->scarce, e->pays ? (e->quiet ? "pays, on quiet land" : "pays") : e->quiet == 2 ? "on quiet land, not valuable and focused enough" : e->town && fit_ungated(idx, e->slot) ? "ways without a gate" : "not worth its stone",
                    e->town && !e->island && RING_QUIET(idx) && e->loud ? " (the enemy comes there:" : "", e->loud & TVQ_SOLDIERS && RING_QUIET(idx) ? " soldiers seen" : "", e->loud & TVQ_BUILDINGS && RING_QUIET(idx) ? " its buildings beside it" : "",
                    e->town && !e->island && RING_QUIET(idx) && e->loud ? ")" : "",
                    m, walled, e->nslot, e->ngate, s.nd, e->runs, e->pieces, e->gates, e->skip_pend, e->skip_fire, e->skip_raid, e->skip_stone, e->skip_econ, e->skip_shut, e->skip_lay, e->skip_pocket, e->left_n,
                    g_wall_next[idx], g_wall_next_none[idx], e->safe, e->tiles, e->safe_mines, e->mines, e->sheltered ? " - no ring" : "");
            e->skip_pend = e->skip_fire = e->skip_raid = e->skip_stone = e->skip_econ = e->skip_shut = e->skip_lay = e->skip_pocket = 0;
        }
    }
}

// Slot i of the plan in build order, 0 when there is none.
internal int def_slot(struct def_plan *p, int i, int *x, int *y) {
    static const int first[3] = { 0, -1, 1 }, more[2] = { -2, 2 };
    unsigned di = pslot((int)(p - g_plan));
    int ord[RING_N], no = encl_on(di) ? ring_order(di, ord) : 0, any = 0;
    for (int o = 0; o < no; o++) {
        struct encl *e = &g_encs[di][ord[o]];
        if (e->pl != p->pl || !e->nslot || !e->ready) continue;
        any = 1;
        if (i < e->nslot) { *x = e->sx[i]; *y = e->sy[i]; return 1; }
        i -= e->nslot;
    }
    if (any) {
        if (i < p->nout) { *x = p->out[i][0]; *y = p->out[i][1]; return 1; }
        return 0;
    }
    for (int k = 0; k < p->nf; k++, i -= 3)
        if (i < 3) { *x = p->f[k].fx + (int)lroundf(-p->f[k].dy * 3.0f * first[i]); *y = p->f[k].fy + (int)lroundf(p->f[k].dx * 3.0f * first[i]); return 1; }
    if (i < p->nout) { *x = p->out[i][0]; *y = p->out[i][1]; return 1; }
    i -= p->nout;
    for (int k = 0; k < p->nf; k++, i -= 2)
        if (i < 2) { *x = p->f[k].fx + (int)lroundf(-p->f[k].dy * 3.0f * more[i]); *y = p->f[k].fy + (int)lroundf(p->f[k].dx * 3.0f * more[i]); return 1; }
    return 0;
}

// From the build manager's placement (econ.c hook_place): a position for a tower request without one.
// TOWERS BY THE COAST'S WORK ([ai_base] coast_towers, 2 since 2026-11-30 - level with the towers row, the player's call; the player 2026-11-07: "before walling
// towers are the first priority, they can defend resources inland and sink ships on the coast"). On an island map
// (navy_islands) the towers go first where the citizens work within a ship's reach of the sea: the sites of the
// gatherers (resource lists 2-6) with ocean within CT_SEA tiles, in CT_CELL-tile cells; the cell with the most of them
// that no own tower (or a tower ordered in the last 90 s) covers within CT_COVER gets one, CT_IN tiles in from the shore
// on the way from the cell's centre to the nearest sea - it covers the workers and the water the ships come by. The
// defence layout's slots after those. Ships alone sent most of the citizens back on the islands (docs/testing.md).
#define CT_SEA 9
#define CT_CELL 6
#define CT_COVER 6
#define CT_IN 2
internal int g_def_dry;   // THE TOWERS DUE (defence_tick): defence_spot only looks - nothing noted, nothing logged
internal int g_coast_towers = 2;   // [ai_base] coast_towers
internal int navy_islands(unsigned idx);   // navy.c: the map known, every enemy across the water
internal int coast_spot(ee_player *pl, unsigned idx, struct def_plan *p, struct def_scan *s, int type, uint32_t now, int *ox, int *oy) {
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!rm) return 0;
    static struct { int x, y, n; } *c;
    int nc = 0;
    for (int r = 2; r < 7; r++) {
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt && k < 1024; k++) {
            ee_unit *u = deque_at(list, first + k);
            ee_goal *goal = u && unit_alive(u) ? unit_get_goal(u) : NULL;
            ee_unit *site = goal && !strcmp(rtti_name(goal), "EEUGGather@@") ? goal_get_site(goal) : NULL;
            if (!site || unit_type_get_class_id(unit_get_type_data(u)) == CLS_NAVAL_CITIZEN) continue;   // not the fishing boats
            int sx = unit_get_x(site), sy = unit_get_y(site), j = 0;
            while (j < nc && (c[j].x / CT_CELL != sx / CT_CELL || c[j].y / CT_CELL != sy / CT_CELL)) j++;
            if (j == nc) { if (!list_room(c, nc + 1)) continue; c[nc].x = sx; c[nc].y = sy; c[nc++].n = 0; }
            c[j].n++;
        }
    }
    int n_cov = 0, n_in = 0, n_place = 0, workers = 0;
    for (int j = 0; j < nc; j++) workers += c[j].n;
    for (;;) {
        int best = -1;
        for (int j = 0; j < nc; j++) if (c[j].n > 0 && (best < 0 || c[j].n > c[best].n)) best = j;
        if (best < 0) {
            static uint32_t logged[PLAYER_SLOTS];
            if (g_log && (!logged[idx] || now - logged[idx] >= 120000)) {
                logged[idx] = now ? now : 1;
                fprintf(g_log, "# defence: P%u no coast tower spot: %d places of work (%d at work), %d covered, %d inland, %d without a free tile\n",
                        idx, nc, workers, n_cov, n_in, n_place);
            }
            return 0;
        }
        int cx = c[best].x, cy = c[best].y, at = c[best].n;
        c[best].n = 0;
        int covered = 0;   // towers by it, standing or ordered in the last 90 s: coast_towers of them
        for (int t = 0; t < s->towers; t++) covered += abs(s->tx[t] - cx) <= CT_COVER && abs(s->ty[t] - cy) <= CT_COVER;
        for (int t = 0; t < 8; t++)
            covered += p->pend[t].t && now - p->pend[t].t < 90000 && abs(p->pend[t].x - cx) <= CT_COVER && abs(p->pend[t].y - cy) <= CT_COVER;
        if (covered >= g_coast_towers) { n_cov++; continue; }
        int wx = 0, wy = 0, wd = 0x7FFFFFFF;   // the nearest sea
        for (int dx = -CT_SEA; dx <= CT_SEA; dx++)
            for (int dy = -CT_SEA; dy <= CT_SEA; dy++) {
                int d = dx * dx + dy * dy;
                if (d < wd && d <= CT_SEA * CT_SEA && map_area(iv2(cx + dx, cy + dy), 1)) { wd = d; wx = cx + dx; wy = cy + dy; }
            }
        if (wd == 0x7FFFFFFF) { n_in++; continue; }   // inland: no ship reaches it
        float l = sqrtf((float)wd), f = l > (float)CT_IN ? (l - (float)CT_IN) / l : 0.0f;
        int tx = cx + (int)lroundf((float)(wx - cx) * f), ty = cy + (int)lroundf((float)(wy - cy) * f);
        for (int r = 0; r <= 2; r++)
            for (int ax = -r; ax <= r; ax++)
                for (int ay = -r; ay <= r; ay++) {
                    if ((abs(ax) != r && abs(ay) != r) || raiders_near(pl, iv2(tx + ax, ty + ay), 10) ||
                        !can_place_open(pl, type, iv2(tx + ax, ty + ay))) continue;
                    *ox = tx + ax; *oy = ty + ay;
                    if (g_def_dry) return 1;   // THE TOWERS DUE: only whether there is one
                    int o = 0;
                    for (int t = 1; t < 8; t++) if (p->pend[t].t < p->pend[o].t) o = t;
                    p->pend[o].x = *ox; p->pend[o].y = *oy; p->pend[o].t = now ? now : 1;
                    g_def_towers[idx]++;
                    if (g_log) fprintf(g_log, "# defence: P%u coast tower %d at %d,%d (%d at work by %d,%d, the sea %d,%d)\n",
                                       idx, type, *ox, *oy, at, cx, cy, wx, wy);
                    return 1;
                }
        n_place++;
    }
}
internal int defence_spot(ee_player *pl, int type, int *ox, int *oy) {
    if (!pl || !is_tower_type(type)) return 0;
    unsigned idx = pslot(player_get_index(pl));
    if (g_def_off[idx]) return 0;
    if (GAME_AI(idx) && early_core_spot(pl, type, ox, oy)) return 1;   // early.c: the town's first towers by the Town Center (with the game's computer player off none: early.c)
    uint32_t now = game_time();
    def_refresh(pl, idx, now);
    struct def_plan *p = &g_plan[idx];
    struct def_scan *s = &g_scan;
    if (s->pl != pl) { p->t = now - 60000; def_refresh(pl, idx, now); }   // the scan belongs to another AI
    if (encl_on(idx)) encl_plan(pl, idx, p, now);
    int x, y;
    threat_refresh(pl, now);   // slots inside known enemy defences would cost the builders (attack.c)
    if (g_coast_towers && navy_islands(idx) && coast_spot(pl, idx, p, s, type, now, ox, oy)) return 1;
    for (int i = 0; def_slot(p, i, &x, &y); i++) {
        int taken = 0;
        for (int t = 0; t < s->towers && !taken; t++) taken = abs(s->tx[t] - x) <= TOWER_GAP && abs(s->ty[t] - y) <= TOWER_GAP;   // ONE RING AN AREA: not beside another
        for (int t = 0; t < 8 && !taken; t++)
            taken = p->pend[t].t && now - p->pend[t].t < 90000 && abs(p->pend[t].x - x) <= 2 && abs(p->pend[t].y - y) <= 2;
        if (taken) continue;
        for (int r = 0; r <= 2; r++)
            for (int ax = -r; ax <= r; ax++)
                for (int ay = -r; ay <= r; ay++) {
                    if ((abs(ax) != r && abs(ay) != r) || route_covered(pl, p->bx, p->by, x + ax, y + ay) ||
                        raiders_near(pl, iv2(x + ax, y + ay), 10) ||   // an enemy army there: its builders would walk into it
                        !can_place_open(pl, type, iv2(x + ax, y + ay))) continue;   // the builders' way too
                    *ox = x + ax; *oy = y + ay;
                    if (g_def_dry) return 1;   // THE TOWERS DUE: only whether there is one
                    int o = 0;
                    for (int t = 1; t < 8; t++) if (p->pend[t].t < p->pend[o].t) o = t;
                    p->pend[o].x = *ox; p->pend[o].y = *oy; p->pend[o].t = now ? now : 1;
                    g_def_towers[idx]++;
                    if (g_log) fprintf(g_log, "# defence: P%u tower %d at %d,%d (slot %d; base %d,%d, front %d,%d)\n",
                                       idx, type, *ox, *oy, i, p->bx, p->by, p->nf ? p->f[0].fx : -1, p->nf ? p->f[0].fy : -1);
                    return 1;
                }
    }
    return 0;
}


// build_gate's five tiles at (x, y) along dir: each with exactly one object of the type flag it takes (+0x612), that
// one a finished wall piece of pl's - build_gate checks nothing, and reads past its list on fewer than five
// (half a height step until 2026-12-02: six straight pieces of P3's wall rose 0.26-0.34 over five, the limit 0.20 - no
// gate, a piece knocked out six times; the player: "the wall is level enough that a gate would be no problem")
internal float gate_level(ee_map *map) { return map_get_height_step(map) + 0.001f; }
internal int gate_fits(ee_player *pl, int x, int y, int dir) {
    static const int step[5][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { -1, 1 }, { 1, 1 } };
    ee_map *map = game_map();
    if (dir < 1 || dir > 4) return 0;
    // ... and on level ground (the player 2026-11-15, a gate laid flat across a dip between two hills: "gates can be
    // places over walls that arent level like over hills"): the five tiles within one step of the ground's height of
    // each other - the gate is one flat model, the wall pieces it replaces followed the slope
    float lo = 0, hi = 0;
    for (int i = -2; i <= 2; i++) {
        int tx = x + step[dir][0] * i, ty = y + step[dir][1] * i, cnt = 0, ok = 0;
        ee_tile *tile = map_tile_at(tx, ty);
        if (!tile) return 0;
        float h = tile_get_height(tile);
        if (i == -2 || h < lo) lo = h;
        if (i == -2 || h > hi) hi = h;
        if (hi - lo > gate_level(map)) return 0;
        for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
            ee_unit *o = tilenode_get_object(node);
            ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
            if (!td || !unit_type_get_is_wall(td)) continue;
            int t = unit_type_get_id(td);
            cnt++;
            ok = unit_get_owner(o) == pl && ut_role(t, UTR_WALL) && !ut_role(t, UTR_GATE) && unit_alive(o) && unit_is_built(o);
        }
        if (cnt != 1 || !ok) return 0;
    }
    return 1;
}

// econ.c: the stone the ring still needs - its open walls, and once there is a ring 200 for repairs (0: no ring).
// Without it nobody mined stone on a finished ring (the walls owed nothing, few towers asked) and the pieces the
// enemy broke from minute 35 stayed open: its soldiers, stranded on the beach since minute 20, walked in.
internal int sf_stone(ee_player *pl);   // site forts: the stone the fort being built still needs
internal int encl_owed(ee_player *pl) {   // the open walls' stone alone: the extra towers wait for it
    int sum = 0;
    for (int r = 0; pl && encl_on(pslot(player_get_index(pl))) && r < RING_N; r++) {
        struct encl *e = &g_encs[pslot(player_get_index(pl))][r];
        if (e->pl == pl && e->nring && e->pays) sum += e->stone;
    }
    return sum;
}
internal int encl_stone(ee_player *pl) {   // with the site forts' (econ.c staffs stone for it)
    struct encl *e = pl ? &g_encs[pslot(player_get_index(pl))][0] : NULL;
    return (e && e->pl == pl && e->ready && encl_owed(pl) ? encl_owed(pl) + 200 : 0) + sf_stone(pl);   // the rings not before their walls start
}
internal int encl_ring_has(struct encl *e, int x, int y) {
    for (int i = 0; i < e->nring; i++) if (e->rx[i] == x && e->ry[i] == y) return 1;
    return 0;
}
// A PIECE THE GAME DIDN'T LAY (the player 2026-12-09, P6's town ring with a hole of one tile beside a wall, "even
// though a gate is near"): the game lays a run's foundations at once, as the order is carried out (EEMBuildWall ->
// wall_place 0x629DDB), and leaves out each piece it can't pay or place right then - nothing tells the orderer. A run
// counted as ordered for 4 minutes whatever stood, so a piece left out was a hole for 4 minutes and longer: P6's run of
// 12 at 224,131 - 142 came out with two holes, one laid again alone 4 minutes later and left out again; ordered by the
// pipe a minute after, it stood at once. A tile of a run counts as ordered only ENCL_LAID ms after the order unless a
// piece of wall stands on it; one left out is laid again after ENCL_LEFT_WAIT x the times it was left out (at most 8:
// pick_builder takes citizens off their work for each order). encl_refused logs what stood on it.
#define ENCL_LAID 5000
#define ENCL_LEFT_WAIT 15000
internal int encl_pending(struct encl *e, int x, int y, uint32_t now) {   // on a run ordered in the last 4 minutes
    for (int i = 0; i < 24; i++) {
        if (!e->pend[i].t || now - e->pend[i].t >= 240000) continue;
        int ax = e->pend[i].ax, ay = e->pend[i].ay, dx = e->pend[i].bx - ax, dy = e->pend[i].by - ay;
        int len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
        for (int j = 0; j <= len; j++)
            if (ax + sx * j == x && ay + sy * j == y && (now - e->pend[i].t < ENCL_LAID || encl_walled(x, y))) return 1;
    }
    for (int k = 0; k < ENCL_LEFT; k++)   // left out: laid again after its wait
        if (e->left[k].t && !e->left[k].pocket && e->left[k].x == x && e->left[k].y == y && now - e->left[k].t < (uint32_t)ENCL_LEFT_WAIT * e->left[k].n) return 1;
    return 0;
}
internal int encl_built(int x, int y) {   // a finished wall or gate piece on the tile
    ee_tile *tile = map_tile_at(x, y);
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (td && unit_type_get_is_wall(td) && unit_alive(o) && unit_is_built(o)) return 1;
    }
    return 0;
}
// enclose_in_flight: the runs ordered in the last 4 minutes with a piece not standing finished yet
internal int encl_in_flight(struct encl *e, uint32_t now) {
    int n = 0;
    for (int i = 0; i < 24; i++) {
        if (!e->pend[i].t || now - e->pend[i].t >= 240000) continue;
        int ax = e->pend[i].ax, ay = e->pend[i].ay, dx = e->pend[i].bx - ax, dy = e->pend[i].by - ay;
        int len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
        for (int j = 0; j <= len; j++)   // a piece left out (A PIECE THE GAME DIDN'T LAY) has nobody building it
            if (!encl_built(ax + sx * j, ay + sy * j) && (now - e->pend[i].t < ENCL_LAID || encl_walled(ax + sx * j, ay + sy * j))) { n++; break; }
    }
    return n;
}
// A PIECE THE GAME DIDN'T LAY: each run once ENCL_LAID ms after its order - its tiles without a piece of wall are
// noted (laid again after their wait) and logged with what stood on them and the stock
internal void encl_refused(ee_player *pl, unsigned idx, struct encl *e, uint32_t now, const char *what) {
    for (int i = 0; i < 24; i++) {
        if (!e->pend[i].t || e->pend[i].seen || now - e->pend[i].t < ENCL_LAID) continue;
        e->pend[i].seen = 1;
        if (now - e->pend[i].t >= 240000) continue;
        int ax = e->pend[i].ax, ay = e->pend[i].ay, dx = e->pend[i].bx - ax, dy = e->pend[i].by - ay;
        int len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
        for (int j = 0; j <= len; j++) {
            int x = ax + sx * j, y = ay + sy * j;
            if (encl_walled(x, y)) continue;
            int k = 0, o = 0;
            while (k < ENCL_LEFT && !(e->left[k].t && e->left[k].x == x && e->left[k].y == y)) k++;
            if (k == ENCL_LEFT) {   // a new one: the slot longest unused
                for (int m = 1; m < ENCL_LEFT; m++) if (e->left[m].t < e->left[o].t) o = m;
                k = o;
                e->left[k].x = (int16_t)x; e->left[k].y = (int16_t)y; e->left[k].n = 0;
            }
            if (e->left[k].n < 8) e->left[k].n++;
            e->left[k].t = now ? now : 1;
            unsigned l = area_id(iv2(x, y), 2);
            e->left[k].pocket = l && e->land && l != e->land ? l : 0;   // A CLEARING IN THE WOODS
            e->left_n++;
            if (!g_log) continue;
            ee_tile *tile = map_tile_at(x, y);
            fprintf(g_log, "# %s: P%u the game laid no piece at %d,%d of the run from %d,%d to %d,%d (ordered %.1f s ago, left out %d times; stone %d; builders picked %d, none found %d; tile kind %d, land %u, sea %u, placeable now %d) - on the tile:",
                    what, idx, x, y, ax, ay, e->pend[i].bx, e->pend[i].by, (now - e->pend[i].t) / 1000.0, e->left[k].n, player_get_stock(pl, 4),
                    e->pend[i].picked, e->pend[i].nopick, tile ? tile_get_kind(tile) : -1, area_id(iv2(x, y), 2), area_id(iv2(x, y), 1), can_place(pl, e->pend[i].type, iv2(x, y)));
            int none = 1;
            for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
                ee_unit *u = tilenode_get_object(node);
                if (!u || !unit_get_type_data(u)) continue;
                fprintf(g_log, " %d of P%d", unit_type_id(u), unit_owner_index(u));
                none = 0;
            }
            fprintf(g_log, "%s\n", none ? " nothing" : "");
        }
    }
}
internal int raiders_scan(ee_player *pl, ivec2 p, int r0, int *kinds);   // attack.c
internal int rf_mark_holds(struct encl *e, int x, int y);   // A WOODCUTTER'S POCKET, below
internal int encl_free(ee_player *pl, struct encl *e, int wtype, int x, int y, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    int ring = e >= &g_encs[idx][0] && e < &g_encs[idx][RING_N], marked = 0;
    for (int r = 0; r < RING_N; r++)   // any of its rings': a piece one ring took down, the ring beside it laid again (13 times in 35 minutes)
        for (int i = 0; g_encs[idx][r].pl == pl && i < g_encs[idx][r].nopen; i++) marked |= g_encs[idx][r].open_x[i] == x && g_encs[idx][r].open_y[i] == y;
    if (marked && rf_mark_holds(e, x, y)) return 0;
    // A CLEARING IN THE WOODS (P7 in the player's game of 2026-12-09: three tiles of its ring left out 8 times each,
    // nothing on them): a few open tiles shut in by trees are a land of their own to the game (land 366 in P7's land 78),
    // and its wall placing lays a piece only on its builder's land (0x638D96: the selected unit's area against the
    // tile's) - nobody stands there, so nothing was laid, and a run that began there was not laid at all. Nobody walks
    // in either: closed by its trees as a tree's tile is. Only a tile the game left out on a land not its town's, while
    // its land stays that one (its trees cut, it is the town's again)
    for (int k = 0; k < ENCL_LEFT; k++)
        if (e->left[k].t && e->left[k].pocket && e->left[k].x == x && e->left[k].y == y && area_id(iv2(x, y), 2) == e->left[k].pocket) { e->skip_pocket++; return 0; }
    for (int i = 0; !ring && i < e->nopen; i++) if (e->open_x[i] == x && e->open_y[i] == y) return 0;   // a border wall's gap (territories.c)
    return encl_ring_has(e, x, y) && !encl_walled(x, y) && !encl_pending(e, x, y, now) && can_place(pl, wtype, iv2(x, y));
}
// NOTHING SHUT IN (the player 2026-11-13, with base_ring on: "the ai now has a tendency to close sections off, box
// resources or its citizens in, it should check that gates can actually be placed in a way to keep everything
// accessible"). Each tick a walk from the base (four ways, as the reach map's corners allow; gates open, the runs
// ordered and not built yet shut) over the ring's box and RF_PAD round it: a run is ordered only if every tile that
// walk reached it still reaches, but for the run's own - else its first piece alone, else the next tile. A planned
// gate's five pieces go first (the gate is laid over them finished, so it stands before its side closes) and are
// exempt while a gate can be built. What is shut in already - a citizen or a building of its own the walk over what
// stands (the ordered runs open) doesn't reach, where its own walls are part of what closes it - gets a gate in a
// straight run of five of its finished pieces between it and the base's side; where none fits (a short stretch
// between trees, cliffs and a Town Center laid after it: a woodcutter shut in by its diagonal of three) the piece
// between them is taken down, and its tile is never walled again (built again, it shut the pocket again: 4 times a game).
#define RF_W 192
#define RF_PAD 16
internal struct rflood {
    int x0, y0, w, h, sx, sy, n0;
    uint8_t walk[RF_W * RF_W], base[RF_W * RF_W], seen[RF_W * RF_W];   // walk: the ordered runs shut too
    uint8_t real[RF_W * RF_W], base_real[RF_W * RF_W];   // what stands: the pockets' look
    uint8_t *on;   // the tiles rf_walk walks
    struct encl *e;   // whose box it is (rf_setup)
    int16_t q[RF_W * RF_W][2];
} g_shut;
internal const int8_t k_gate_step[5][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { -1, 1 }, { 1, 1 } };   // gate_fits' dirs
internal int rf_in(int x, int y) { return x >= g_shut.x0 && y >= g_shut.y0 && x < g_shut.x0 + g_shut.w && y < g_shut.y0 + g_shut.h; }
internal int rf_at(int x, int y) { return (y - g_shut.y0) * RF_W + x - g_shut.x0; }
// the walk from (sx, sy) into seen with the run a-b shut (ax < 0: none); the tiles reached
internal int rf_walk(int sx, int sy, int ax, int ay, int bx, int by, uint8_t *seen) {
    uint8_t *walk = g_shut.on ? g_shut.on : g_shut.walk;
    int dx = bx - ax, dy = by - ay, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), ux = dx > 0 ? 1 : dx < 0 ? -1 : 0, uy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
    static int16_t shut[16][2];
    int ns = 0;
    for (int j = 0; ax >= 0 && j <= len && ns < 16; j++) {
        int x = ax + ux * j, y = ay + uy * j;
        if (rf_in(x, y) && walk[rf_at(x, y)]) { walk[rf_at(x, y)] = 0; shut[ns][0] = (int16_t)x; shut[ns++][1] = (int16_t)y; }
    }
    memset(seen, 0, sizeof g_shut.seen);
    int head = 0, tail = 0, n = 0;
    if (rf_in(sx, sy) && walk[rf_at(sx, sy)]) { seen[rf_at(sx, sy)] = 1; g_shut.q[tail][0] = (int16_t)sx; g_shut.q[tail++][1] = (int16_t)sy; }
    static const int8_t nx4[4] = { 1, -1, 0, 0 }, ny4[4] = { 0, 0, 1, -1 };
    while (head < tail) {
        int cx = g_shut.q[head][0], cy = g_shut.q[head][1];
        head++; n++;
        for (int d = 0; d < 4; d++) {
            int x = cx + nx4[d], y = cy + ny4[d];
            if (!rf_in(x, y) || seen[rf_at(x, y)] || !walk[rf_at(x, y)]) continue;
            seen[rf_at(x, y)] = 1; g_shut.q[tail][0] = (int16_t)x; g_shut.q[tail++][1] = (int16_t)y;
        }
    }
    for (int j = 0; j < ns; j++) walk[rf_at(shut[j][0], shut[j][1])] = 1;
    return n;
}
// the box, its walkable tiles and the base's walk; 0: no room for it
internal int rf_setup(ee_player *pl, struct encl *e, ivec2 b, uint32_t now) {
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0, x0 = b.x, y0 = b.y, x1 = b.x, y1 = b.y;
    if (!n) return 0;
    for (int i = 0; i < e->nring; i++) {
        if (e->rx[i] < x0) x0 = e->rx[i];
        if (e->rx[i] > x1) x1 = e->rx[i];
        if (e->ry[i] < y0) y0 = e->ry[i];
        if (e->ry[i] > y1) y1 = e->ry[i];
    }
    x0 -= RF_PAD; y0 -= RF_PAD; x1 += RF_PAD; y1 += RF_PAD;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= n) x1 = n - 1;
    if (y1 >= n) y1 = n - 1;
    if (x1 - x0 + 1 > RF_W || y1 - y0 + 1 > RF_W) return 0;
    g_shut.x0 = x0; g_shut.y0 = y0; g_shut.w = x1 - x0 + 1; g_shut.h = y1 - y0 + 1;
    g_shut.e = e;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            // a gate open only as the game opens it to its units: one still going up, half built in its chain or locked
            // is a wall (P3's first border wall: its gate ordered at minute 2 and shut at 40, 12 of its buildings behind it)
            int ok = rm_tile_ok(map, n, x, y);
            if (ok == 2) { ee_unit *g = rm_gate_on(map_tile_at(x, y)); ok = g && gate_opens_for(g, pl); }
            g_shut.real[rf_at(x, y)] = (uint8_t)(ok != 0);
            g_shut.walk[rf_at(x, y)] = (uint8_t)(g_shut.real[rf_at(x, y)] && !encl_pending(e, x, y, now));
        }
    g_shut.sx = -1;
    for (int r = 0; r <= 6 && g_shut.sx < 0; r++)   // the walkable tile nearest the base point
        for (int dx = -r; dx <= r && g_shut.sx < 0; dx++)
            for (int dy = -r; dy <= r; dy++)
                if ((abs(dx) == r || abs(dy) == r) && rf_in(b.x + dx, b.y + dy) && g_shut.walk[rf_at(b.x + dx, b.y + dy)]) { g_shut.sx = b.x + dx; g_shut.sy = b.y + dy; break; }
    if (g_shut.sx < 0) return 0;
    g_shut.on = NULL;
    g_shut.n0 = rf_walk(g_shut.sx, g_shut.sy, -1, 0, 0, 0, g_shut.base);
    g_shut.on = g_shut.real;
    rf_walk(g_shut.sx, g_shut.sy, -1, 0, 0, 0, g_shut.base_real);
    g_shut.on = NULL;
    return 1;
}
// SLIVERS: a run may shut off up to RF_SLIVER tiles with nothing on or beside them but trees and walls - the dead ends
// between a wood's trees, each of which held a hole in the line open for good (the player 2026-12-02: "why is the
// wall so on/off along the forest?" - single open tiles with ground on both sides, "would shut in" 25-33 a look)
#define RF_SLIVER 8
internal int rf_bare(int x, int y) {   // nothing on or beside the tile but trees and walls
    for (int ty = y - 1; ty <= y + 1; ty++)
        for (int tx = x - 1; tx <= x + 1; tx++) {
            ee_tile *tile = map_tile_at(tx, ty);
            for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
                ee_unit *o = tilenode_get_object(node);
                ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                if (!td || !unit_alive(o)) continue;
                if (unit_type_get_class_id(td) == CLS_RESOURCE ? unit_type_get_resource_type(td) == 3
                    : unit_type_get_is_wall(td) && !ut_role(unit_type_get_id(td), UTR_GATE)) continue;
                return 0;
            }
        }
    return 1;
}
// the run a-b shuts nothing in: what the base's walk reached, it still reaches, but the run's own tiles and slivers
internal int rf_run_ok(int ax, int ay, int bx, int by) {
    int dx = bx - ax, dy = by - ay, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), ux = dx > 0 ? 1 : dx < 0 ? -1 : 0, uy = dy > 0 ? 1 : dy < 0 ? -1 : 0, own = 0;
    for (int j = 0; j <= len; j++) { int x = ax + ux * j, y = ay + uy * j; own += rf_in(x, y) && g_shut.base[rf_at(x, y)]; }
    int lost = g_shut.n0 - own - rf_walk(g_shut.sx, g_shut.sy, ax, ay, bx, by, g_shut.seen);
    if (lost <= 0) return 1;
    if (lost > RF_SLIVER) return 0;
    for (int y = g_shut.y0; y < g_shut.y0 + g_shut.h; y++)
        for (int x = g_shut.x0; x < g_shut.x0 + g_shut.w; x++) {
            if (!g_shut.base[rf_at(x, y)] || g_shut.seen[rf_at(x, y)]) continue;
            int on = 0;
            for (int j = 0; j <= len && !on; j++) on = x == ax + ux * j && y == ay + uy * j;
            if (!on && !rf_bare(x, y)) return 0;
        }
    return 1;
}
// a ring's tile taken down for a pocket stays open while walling it would shut something in still - the pocket's
// citizen gone (or a woodcutter's sliver: SLIVERS), it is walled again (A WOODCUTTER'S POCKET: those holes stood for the
// rest of the game; a woodcutter stepping into the sliver after it takes no piece down any more)
internal int rf_mark_holds(struct encl *e, int x, int y) {
    return g_shut.e != e || !rf_in(x, y) || !rf_run_ok(x, y, x, y);
}
internal void rf_ordered(int ax, int ay, int bx, int by) {   // a run ordered: shut from now on, the base's walk again
    int dx = bx - ax, dy = by - ay, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), ux = dx > 0 ? 1 : dx < 0 ? -1 : 0, uy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
    for (int j = 0; j <= len; j++) { int x = ax + ux * j, y = ay + uy * j; if (rf_in(x, y)) g_shut.walk[rf_at(x, y)] = 0; }
    g_shut.n0 = rf_walk(g_shut.sx, g_shut.sy, -1, 0, 0, 0, g_shut.base);
}
internal int encl_gate_type(ee_player *pl) {   // the newest gate it can build, 0 none
    static const enum ut_name gline[] = { UT_GATE_LINE };   // oldest first
    for (int i = (int)(sizeof gline / sizeof *gline) - 1; i >= 0; i--) if (ut_has(g_ut[gline[i]]) && can_build(pl, g_ut[gline[i]])) return g_ut[gline[i]];
    return 0;
}
internal ee_unit *encl_own_piece(ee_player *pl, int x, int y) {   // a wall piece of pl's (not a gate) on the tile
    ee_tile *tile = map_tile_at(x, y);
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (td && unit_get_owner(o) == pl && unit_type_get_is_wall(td) && !ut_role(unit_type_get_id(td), UTR_GATE) && unit_alive(o)) return o;
    }
    return NULL;
}
// over the whole map (a ring's box ends short of the gates a spot by its edge is reached through - the player 2026-12-02:
// "the hole beside the gate is wall thats repetadly removed and than build again"): does (sx, sy) reach the base's tile?
internal int rf_reaches(ee_player *pl, int sx, int sy) {
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    uint8_t *seen = n ? calloc((size_t)n * n, 1) : NULL;
    int *q = n ? malloc((size_t)n * n * sizeof *q) : NULL;
    int head = 0, tail = 0, found = 0;
    static const int8_t nx4[4] = { 1, -1, 0, 0 }, ny4[4] = { 0, 0, 1, -1 };
    if (seen && q) { seen[sy * n + sx] = 1; q[tail++] = sy * n + sx; }
    while (head < tail && !found) {
        int c = q[head++];
        for (int d = 0; d < 4 && !found; d++) {
            int x = c % n + nx4[d], y = c / n + ny4[d];
            if (x < 0 || y < 0 || x >= n || y >= n || seen[y * n + x]) continue;
            seen[y * n + x] = 1;
            int ok = rm_tile_ok(map, n, x, y);
            if (ok == 2) { ee_unit *g = rm_gate_on(map_tile_at(x, y)); ok = g && gate_opens_for(g, pl); }
            if (!ok) continue;
            found = x == g_shut.sx && y == g_shut.sy;
            q[tail++] = y * n + x;
        }
    }
    free(seen); free(q);
    return found;
}
// A WOODCUTTER'S POCKET (the player 2026-12-05, of a wall with two pieces gone beside a wood: "it plans the wall
// corectly and that removes pieces probably because some citezens tought it needs that tree behind it right now"; his
// game's log: P2's piece at 153,164 and P3's at 170,143 taken down for a pocket of one tile, its citizen in it, and
// their tiles never walled again): a woodcutter cuts a tree just behind a piece - past the piece's corner, as the game
// lets it - and stands on its tile, shut in by the wall and the wood. Such a pocket - RF_WOODCUT tiles at most, a tree
// beside it, only citizens in it - is the citizen's doing and its way out (it came in that way, or cuts on through the
// wood): the wall stays. A larger pocket, or a building in one, as before.
#define RF_WOODCUT 12
internal unsigned g_rf_woodcut[PLAYER_SLOTS];
internal int rf_woodcut(int px, int py) {   // the pocket of (px, py) on what stands into g_shut.seen: a woodcutter's?
    g_shut.on = g_shut.real;
    int size = rf_walk(px, py, -1, 0, 0, 0, g_shut.seen);
    g_shut.on = NULL;
    if (size > RF_WOODCUT) return 0;
    int tree = 0;
    for (int y = g_shut.y0; y < g_shut.y0 + g_shut.h; y++)
        for (int x = g_shut.x0; x < g_shut.x0 + g_shut.w; x++) {
            if (!g_shut.seen[rf_at(x, y)]) continue;
            for (int ty = y - 1; ty <= y + 1; ty++)
                for (int tx = x - 1; tx <= x + 1; tx++) {
                    ee_tile *tile = map_tile_at(tx, ty);
                    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
                        ee_unit *o = tilenode_get_object(node);
                        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                        if (!td) continue;
                        int cls = unit_type_get_class_id(td);
                        if (cls == CLS_RESOURCE && unit_type_get_resource_type(td) == 3) tree = 1;
                        else if ((tx == x && ty == y) && (class_is_building(cls)) && unit_alive(o)) return 0;   // a building in it
                    }
                }
        }
    return tree;
}
// something of its own shut in already: a gate in a straight run of five of its finished pieces between that and the
// base's side - 1 when one was ordered
internal int rf_free_pocket(ee_player *pl, unsigned idx, struct encl *e, uint32_t now) {
    static uint32_t logged[PLAYER_SLOTS], logged_wc[PLAYER_SLOTS];
    int px = -1, py = -1;
    FOR_PLAYER_UNITS(u, pl) {
        if (px >= 0) break;
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u)) continue;
        int t = unit_type_get_id(td), cls = unit_type_get_class_id(td), x = unit_get_x(u), y = unit_get_y(u);
        if (!rf_in(x, y) || is_wall(t)) continue;
        if (is_citizen_type(t)) {
            if (g_shut.real[rf_at(x, y)] && !g_shut.base_real[rf_at(x, y)]) { px = x; py = y; }
        } else if (class_is_building(cls)) {   // a free tile round it, none the base reaches
            int s = unit_type_get_size(td), fx = -1, fy = -1, reached = 0;
            if (s < 1 || s > 8) continue;
            for (int ry = y - 1; ry <= y + s && !reached; ry++)
                for (int rx = x - 1; rx <= x + s && !reached; rx++) {
                    if ((rx >= x && rx < x + s && ry >= y && ry < y + s) || !rf_in(rx, ry) || !g_shut.real[rf_at(rx, ry)]) continue;
                    if (g_shut.base_real[rf_at(rx, ry)]) reached = 1; else if (fx < 0) { fx = rx; fy = ry; }
                }
            if (!reached && fx >= 0) { px = fx; py = fy; }
        }
        if (px >= 0 && rf_reaches(pl, px, py)) {   // reached round the box's edge: no pocket, the next
            g_shut.on = g_shut.real;
            rf_walk(px, py, -1, 0, 0, 0, g_shut.seen);
            g_shut.on = NULL;
            for (int j = 0; j < RF_W * RF_W; j++) g_shut.base_real[j] |= g_shut.seen[j];
            px = py = -1;
        } else if (px >= 0 && is_citizen_type(t) && rf_woodcut(px, py)) {   // A WOODCUTTER'S POCKET: the wall stays, the next
            for (int j = 0; j < RF_W * RF_W; j++) g_shut.base_real[j] |= g_shut.seen[j];
            g_rf_woodcut[idx]++;
            if (g_log && (!logged_wc[idx] || now - logged_wc[idx] >= 300000)) {
                logged_wc[idx] = now ? now : 1;
                fprintf(g_log, "# enclose: P%u a citizen at %d,%d in a pocket by the trees it cuts: no piece taken down for it (%u such looks)\n", idx, px, py, g_rf_woodcut[idx]);
            }
            px = py = -1;
        }
    }
    if (px < 0) return 0;
    g_shut.on = g_shut.real;
    int size = rf_walk(px, py, -1, 0, 0, 0, g_shut.seen);   // the pocket
    g_shut.on = NULL;
    int gtype = encl_gate_type(pl), walls = 0;
    ee_unit *piece = NULL;   // else a piece of its own between the pocket and the base's side, taken down
    int qx = 0, qy = 0;
    static const int8_t nx4[4] = { 1, -1, 0, 0 }, ny4[4] = { 0, 0, 1, -1 };
    for (int y = g_shut.y0; y < g_shut.y0 + g_shut.h; y++)
        for (int x = g_shut.x0; x < g_shut.x0 + g_shut.w; x++) {
            int pocket = 0, base = 0;   // a wall tile with the pocket on one side and the base's side on the other
            for (int d = 0; d < 4; d++) {
                int ax = x + nx4[d], ay = y + ny4[d];
                if (!rf_in(ax, ay)) continue;
                pocket |= g_shut.seen[rf_at(ax, ay)];
                base |= g_shut.base_real[rf_at(ax, ay)];
            }
            if (!pocket || !encl_built(x, y)) continue;
            walls = 1;   // its own walls close it (not only buildings, cliffs or trees: not the ring's doing)
            if (!base) continue;
            if (!piece) piece = encl_own_piece(pl, x, y), qx = x, qy = y;
            if (!gtype) continue;
            for (int dir = 1; dir <= 4; dir++)
                for (int off = -2; off <= 2; off++) {
                    int cx = x + k_gate_step[dir][0] * off, cy = y + k_gate_step[dir][1] * off;
                    if (!gate_fits(pl, cx, cy, dir)) continue;
                    int tile[2] = { cx, cy };
                    build_gate(tile, player_get_index(pl), unit_type_get_tech(type_data(gtype)), dir);
                    if (g_log) fprintf(g_log, "# enclose: P%u gate %d at %d,%d frees a pocket of %d tiles (its unit at %d,%d)\n", idx, gtype, cx, cy, size, px, py);
                    return 1;
                }
        }
    if (piece) {   // no gate fits there (a corner, a short stretch between trees and buildings): the piece goes
        unit_destroy(piece, 0, 0, 0);
        if (e->nopen < 32) { e->open_x[e->nopen] = (int16_t)qx; e->open_y[e->nopen++] = (int16_t)qy; }   // built again it shut the pocket again (4 times a game) - LIMIT: a ring's record
        if (g_log) fprintf(g_log, "# enclose: P%u wall piece at %d,%d taken down: it shut in a pocket of %d tiles (its unit at %d,%d), no gate fits (town %d's, box %d,%d %dx%d)\n",
                           idx, qx, qy, size, px, py, e->slot, g_shut.x0, g_shut.y0, g_shut.w, g_shut.h);
        return 1;
    }
    if (walls && g_log && (!logged[idx] || now - logged[idx] >= 300000)) {
        logged[idx] = now ? now : 1;
        fprintf(g_log, "# enclose: P%u a pocket of %d tiles at %d,%d shut in - none of its pieces borders the base's side\n", idx, size, px, py);
    }
    return 0;
}
internal int encl_gate_tile(struct encl *e, int x, int y) {   // the planned gate whose five pieces hold the tile, -2 none
    for (int g = 0; g < e->ngate; g++) {
        int dir = e->gate[g].dir;
        if (dir < 1 || dir > 4) continue;
        for (int j = -2; j <= 2; j++)
            if (e->gate[g].x + k_gate_step[dir][0] * j == x && e->gate[g].y + k_gate_step[dir][1] * j == y) return g;
    }
    return -2;
}
// The ring's walls and gates (defence_tick): up to two runs a tick, the stone above a tower's 100 kept back.
internal void encl_lay(ee_player *pl, unsigned idx, struct encl *e, ivec2 base, void *wm, int *stock, uint32_t now, int flight, int runs, const char *what);
internal void encl_walls(ee_player *pl, unsigned idx, struct def_plan *p, void *wm, uint32_t now) {
    struct encl *e = &g_encs[idx][0];
    int stock[7];   // what this tick's runs leave (the game takes it as they are built)
    for (int r = 0; r < 7; r++) stock[r] = player_get_stock(pl, r);
    encl_plan(pl, idx, p, now);
    int ord[RING_N], no = ring_order(idx, ord);
    if (e->pl != pl || !no) { for (int r = 0; r < RING_N; r++) g_encs[idx][r].ready = 0; return; }
    // the economy first (2026-11-07, 40 long games against the cheating AI: the ring from the start had 10 of a Small
    // Islands start's 12 citizens building walls at 5 min, 19 gathering at 15 min against 33 - every game lost by
    // minute 39 on average): until enclose_citizens citizens the defence layout's towers and front walls as without
    // enclose (def_slot, defence_tick), then the ring - enclose_runs runs a tick
    void *cmr = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cmr ? civ_mgr_get_resource_mgr(cmr) : NULL;
    int cit = 0;
    for (int r = 0; rm && r < 7; r++) cit += (int)deque_count(resource_mgr_list_at(rm, r));
    for (int r = 0; r < RING_N; r++) g_encs[idx][r].ready = cit >= g_encl_from;
    if (!e->ready) { e->skip_econ++; return; }
    static const enum ut_name wl[] = { UT_WALL_LINE };
    int wt = 0, waits = 0, held = 0;
    for (int i = (int)(sizeof wl / sizeof *wl) - 1; i >= 0 && !wt; i--) if (ut_has(g_ut[wl[i]]) && can_build(pl, g_ut[wl[i]])) wt = g_ut[wl[i]];
    memset(g_rg_hold[idx], 0, sizeof g_rg_hold[idx]);
    for (int o = 0; o < no; o++) {   // the most valuable town's first
        e = &g_encs[idx][ord[o]];
        if (e->town && !e->island && e->nring > e->walled && wt) {   // ringfit.c COMMITTED: the open pieces' price held (priority.c the row "ring") - not an island's: laid as its stone comes, its towers first (the coast ring always was: encl_stone)
            int open = e->nring - e->walled, short_of = 0, begun = fit_begun(idx, e->slot) || e->walled > 0;   // ONE PLAN: pieces stand - no line to wait in
            if (!begun && waits) continue;   // one ring at a time waits for its stone
            if (!begun) fit_waits(idx, e->slot, now);   // chosen: its line kept from now (ringfit.c COMMITTED)
            for (int r = 2; r < 7; r++) {
                int price = open * unit_cost(pl, wt, r) + (r == 4 && !held ? 100 : 0);
                g_rg_hold[idx][r] += price;
                short_of |= stock[r] < price;
            }
            held = 1;
            if (short_of && !begun) { e->skip_stone++; waits = 1; continue; }   // no piece before the stone for all of them is there
        }
        encl_lay(pl, idx, e, e->town && !e->island ? iv2(e->ax, e->ay) : g_tn_main[idx], wm, stock, now, g_encl_flight, g_encl_runs, "enclose");
    }
    if (held) g_rg_hold_t[idx] = now ? now : 1;
}
// A ring's gates and walls laid (the ring's own, and territories.c BORDER WALLS with a ring of its own round `base`):
// a planned gate once its five pieces stand, else up to `runs` runs of wall - none while `flight` runs stand unfinished
// (0 = no limit) -, nothing that would shut something in (NOTHING SHUT IN, above). stock: what it may spend, counted down.
internal void encl_lay(ee_player *pl, unsigned idx, struct encl *e, ivec2 base, void *wm, int *stock, uint32_t now, int flight, int runs, const char *what) {
    encl_refused(pl, idx, e, now, what);
    e->land = area_id(base, 2);   // A CLEARING IN THE WOODS
    for (int g = 0; g < e->ngate; g++) {   // a gate, once the side's middle stands finished: the newest it can build
        if (e->gate[g].tries >= 20 || !gate_fits(pl, e->gate[g].x, e->gate[g].y, e->gate[g].dir)) continue;
        int gtype = encl_gate_type(pl);
        e->gate[g].tries++;
        if (!gtype) continue;
        int tile[2] = { e->gate[g].x, e->gate[g].y };
        build_gate(tile, player_get_index(pl), unit_type_get_tech(type_data(gtype)), e->gate[g].dir);
        e->gate[g].tries = 20;
        e->gates++;
        if (g_log) fprintf(g_log, "# %s: P%u gate %d at %d,%d\n", what, idx, gtype, tile[0], tile[1]);
        return;
    }
    static const enum ut_name wline[] = { UT_WALL_LINE };   // oldest first
    int wtype = 0;
    for (int i = (int)(sizeof wline / sizeof *wline) - 1; i >= 0 && !wtype; i--)   // the newest it can build
        if (ut_has(g_ut[wline[i]]) && can_build(pl, g_ut[wline[i]])) wtype = g_ut[wline[i]];
    if (!wtype) return;
    threat_refresh(pl, now);
    // MP's way (the player 2026-11-07: "the wall is the meta in mp games, and the only way to have peace on an own island
    // from ships"): the coast ring never closed - at 30-50 min a third of a Small Islands ring still open, its runs
    // skipped for the ships off the coast. enclose_in_flight: a new run only while fewer than that many stand unfinished
    // (a few builders at a time, from the start); on an island only enemy land units near stop a run (enclose_under_ships until 2026-11-29)
    // (a piece that stands stops the ships' fire)
    if (flight > 0 && encl_in_flight(e, now) >= flight) { e->skip_pend++; return; }
    if (!rf_setup(pl, e, base, now)) { e->skip_shut++; return; }   // nothing ordered that can't be checked
    if (rf_free_pocket(pl, idx, e, now)) return;
    int gtype = encl_gate_type(pl), along = e->town;   // the town ring (ringfit.c COMMITTED): along the line, a gate's five where it gets there
    for (int order = 0; order < runs; order++) {
        int most = 12;   // the pieces the stock pays for
        for (int r = 2; r < 7; r++) {
            int c = unit_cost(pl, wtype, r), have = stock[r] - (r == 4 ? 100 : 0);
            if (c > 0 && have / c < most) most = have / c;
        }
        if (most < 1) { e->skip_stone++; return; }
        int ax = -1, ay = -1, bx = -1, by = -1;
        // the planned gates' pieces first (only those: a run along the gate's line within its five), then the ring
        // A free tile whose piece would shut something in doesn't hold the line up: it waits for that very gate (the
        // player 2026-12-02, P2's ring for 20 minutes: three single holes skipped as shutting the town in, its one gate's
        // five never laid because the line's next free tile was one of them - a hole for good where a gate had room)
        int gate_at = -1;   // along: the gate whose five the line's next free tile is one of (-2: a wall's tile, the run below)
        for (int i = 0; along && i < e->nring && gate_at == -1; i++)
            if (encl_free(pl, e, wtype, e->rx[i], e->ry[i], now)) {
                int g = encl_gate_tile(e, e->rx[i], e->ry[i]);
                if (g >= 0 || rf_run_ok(e->rx[i], e->ry[i], e->rx[i], e->ry[i])) gate_at = g;
            }
        for (int g = 0; g < e->ngate && ax < 0; g++) {
            int dir = e->gate[g].dir, ux = k_gate_step[dir][0], uy = k_gate_step[dir][1], f = -3, l = -3;
            if (dir < 1 || dir > 4 || !gtype || (along && g != gate_at)) continue;
            for (int i = -2; i <= 2; i++) {
                int x = e->gate[g].x + ux * i, y = e->gate[g].y + uy * i;
                if (!encl_free(pl, e, wtype, x, y, now)) { if (f > -3) break; continue; }
                if (f == -3) f = i;
                l = i;
                if (l - f + 1 >= most) break;
            }
            if (f == -3) continue;
            if (route_covered(pl, base.x, base.y, e->gate[g].x, e->gate[g].y)) { e->skip_fire++; continue; }
            if (raiders_near(pl, iv2(e->gate[g].x, e->gate[g].y), 10)) { e->skip_raid++; continue; }
            ax = e->gate[g].x + ux * f; ay = e->gate[g].y + uy * f; bx = e->gate[g].x + ux * l; by = e->gate[g].y + uy * l;   // exempt: its gate opens it
        }
        static int16_t skip[64][2];
        int nskip = 0;
        for (int i = 0; i < e->nring && ax < 0; i++) {
            int x = e->rx[i], y = e->ry[i], skipped = 0;
            for (int k = 0; k < nskip && !skipped; k++) skipped = skip[k][0] == x && skip[k][1] == y;
            if (skipped || (along && encl_gate_tile(e, x, y) >= 0)) continue;   // along: a gate's five by its own run above
            if (!encl_free(pl, e, wtype, x, y, now)) { e->skip_pend += !encl_walled(x, y) && encl_pending(e, x, y, now); continue; }
            if (route_covered(pl, base.x, base.y, x, y)) { e->skip_fire++; continue; }   // the builders would walk into enemy fire
            int foes = 0;
            if (e->island ? (raiders_scan(pl, iv2(x, y), 10, &foes), foes & 1) : raiders_near(pl, iv2(x, y), 10)) {
                e->skip_raid++;   // or an enemy army, ships off the coast (on an island: land units only)
                continue;
            }
            static const int axis[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };
            int best = 0;
            for (int a = 0; a < 4; a++) {
                int f = 0, bk = 0, dx = axis[a][0], dy = axis[a][1];
                // each tile out of an enemy tower's reach too, not only the first (spentwalls.c took up the rest again)
                while (f + 1 < most && encl_free(pl, e, wtype, x + dx * (f + 1), y + dy * (f + 1), now) && !(along && encl_gate_tile(e, x + dx * (f + 1), y + dy * (f + 1)) >= 0) && !route_covered(pl, -10000, 0, x + dx * (f + 1), y + dy * (f + 1))) f++;
                while (f + bk + 1 < most && encl_free(pl, e, wtype, x - dx * (bk + 1), y - dy * (bk + 1), now) && !(along && encl_gate_tile(e, x - dx * (bk + 1), y - dy * (bk + 1)) >= 0) && !route_covered(pl, -10000, 0, x - dx * (bk + 1), y - dy * (bk + 1))) bk++;
                if (f + bk + 1 > best) { best = f + bk + 1; ax = x - dx * bk; ay = y - dy * bk; bx = x + dx * f; by = y + dy * f; }
            }
            if (rf_run_ok(ax, ay, bx, by)) break;
            if (rf_run_ok(x, y, x, y)) { ax = bx = x; ay = by = y; break; }   // the run would shut something in: this piece alone
            e->skip_shut++;   // even that one would: the next tile
            if (nskip < 64) { skip[nskip][0] = (int16_t)x; skip[nskip++][1] = (int16_t)y; }   // LIMIT: tiles tried a look
            ax = -1;
        }
        if (ax < 0) return;
        rf_ordered(ax, ay, bx, by);
        int a[2] = { ax, ay }, bb[2] = { bx, by }, len = abs(bx - ax) > abs(by - ay) ? abs(bx - ax) : abs(by - ay);
        unsigned pk0 = g_bd_picks[idx], np0 = g_bd_nopick[idx];
        if (!lay_wall(pl, wm, a, bb, wtype)) { e->skip_lay++; return; }   // world.c: refused (the scenario, a disabled wall)
        int o = 0;
        for (int i = 1; i < 24; i++) if (e->pend[i].t < e->pend[o].t) o = i;
        e->pend[o].picked = (uint8_t)(g_bd_picks[idx] - pk0); e->pend[o].nopick = (uint8_t)(g_bd_nopick[idx] - np0); e->pend[o].type = wtype;
        e->pend[o].ax = (int16_t)ax; e->pend[o].ay = (int16_t)ay; e->pend[o].bx = (int16_t)bx; e->pend[o].by = (int16_t)by;
        e->pend[o].t = now ? now : 1; e->pend[o].seen = 0;
        e->runs++; e->pieces += (unsigned)len + 1;
        if (along) fit_ordered(idx, e->slot, now);   // its plan kept until laid
        for (int r = 2; r < 7; r++) stock[r] -= (len + 1) * unit_cost(pl, wtype, r);
        if (g_log) fprintf(g_log, "# %s: P%u wall %d from %d,%d to %d,%d (%d pieces; ring %d, %d walled)\n",
                           what, idx, wtype, ax, ay, bx, by, len + 1, e->nring, e->walled);
    }
}

// SITE FORTS ([ai_base] site_forts, forts per AI, 2 since 2026-11-30 - level with the towers row, the player's call; the player 2026-11-07 with a picture: a mine
// in a small square, a tower at each corner, walls between them, one side closed by a building with a gap - "walling
// the whole island is hard ... could also be useful on land maps", decided by the place, not the map's kind). Every 20 s
// (defence_tick): while it has fewer forts than site_forts and none is being built, the mine (stone, gold, iron) the
// most of its citizens work - at least SF_MIN - gets one, sea within CT_SEA tiles (ships reach it) or citizens hurt by
// it in the last 2 minutes counting SF_EXPOSED more; none within 2 x SF_R of another fort. Its square SF_R tiles round
// the mine: the four corner towers first (one at a time through the build queue, as the own towers), then the walls of
// the three sides away from the base point, run by run where a piece can stand; the side towards the base stays open
// for the citizens, its corners' towers over it. Ships' fire stops at the walls (docs/engine-notes.md "Walls and
// fire"), raiders come in only by the open side.
#define SF_MAX 6
#define SF_R 4
#define SF_MIN 2
#define SF_EXPOSED 4
internal int g_site_forts = 2;   // [ai_base] site_forts
internal struct sfort { int x, y, open, towers, tries; uint32_t t; } g_sf[PLAYER_SLOTS][SF_MAX];
internal int g_sf_n[PLAYER_SLOTS];
internal unsigned g_sf_towers[PLAYER_SLOTS], g_sf_runs[PLAYER_SLOTS];
internal void sf_corner(const struct sfort *f, int k, int *x, int *y) {   // 0 (-,-), 1 (+,-), 2 (+,+), 3 (-,+)
    *x = f->x + (k == 1 || k == 2 ? SF_R : -SF_R);
    *y = f->y + (k >= 2 ? SF_R : -SF_R);
}
internal int mr_ground(unsigned v, ivec2 p, int open);   // mining.c
internal int sf_pick(ee_player *pl, unsigned idx, uint32_t now) {   // a new fort's mine: 1 found
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    void *bmv = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    ee_build_mgr *bm = bmv;
    if (!rm || !build_mgr_has_base(bm)) return 0;
    static struct { ee_unit *s; int n; } *c;
    int nc = 0;
    for (int r = 4; r < 7; r++) {
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt && k < 1024; k++) {
            ee_unit *u = deque_at(list, first + k);
            ee_goal *goal = u && unit_alive(u) ? unit_get_goal(u) : NULL;
            ee_unit *site = goal && !strcmp(rtti_name(goal), "EEUGGather@@") ? goal_get_site(goal) : NULL;
            if (!site) continue;
            int j = 0;
            while (j < nc && c[j].s != site) j++;
            if (j == nc) { if (!list_room(c, nc + 1)) continue; c[nc].s = site; c[nc++].n = 0; }
            c[j].n++;
        }
    }
    int best = -1, bscore = 0, bx = 0, by = 0, bsea = 0, bhurt = 0;
    for (int j = 0; j < nc; j++) {
        if (c[j].n < SF_MIN || mr_ground(idx, unit_get_tile(c[j].s), 0)) continue;   // (its lord's, worked by its leave: ai/mining.c)
        ee_unit_type *td = unit_get_type_data(c[j].s);
        int sz = td ? unit_type_get_size(td) : 0, x = unit_get_x(c[j].s) + (sz > 1 && sz < 8 ? sz / 2 : 0), y = unit_get_y(c[j].s) + (sz > 1 && sz < 8 ? sz / 2 : 0);
        int taken = ring_holds(idx, x, y);   // ONE PLAN: a ring holds it in
        for (int f = 0; f < g_sf_n[idx] && !taken; f++) taken = abs(g_sf[idx][f].x - x) < 2 * SF_R && abs(g_sf[idx][f].y - y) < 2 * SF_R;
        if (taken) continue;
        int sea = 0;
        for (int dx = -CT_SEA; dx <= CT_SEA && !sea; dx++)
            for (int dy = -CT_SEA; dy <= CT_SEA && !sea; dy++) sea = dx * dx + dy * dy <= CT_SEA * CT_SEA && map_area(iv2(x + dx, y + dy), 1);
        int hurt = hurt_near(idx, x, y) > 0, score = c[j].n + (sea || hurt ? SF_EXPOSED : 0);
        if (score > bscore) { bscore = score; best = j; bx = x; by = y; bsea = sea; bhurt = hurt; }
    }
    if (best < 0) return 0;
    struct sfort *f = &g_sf[idx][g_sf_n[idx]++];
    memset(f, 0, sizeof *f);
    f->x = bx; f->y = by; f->t = now ? now : 1;
    int gx = build_mgr_get_base_x(bm) - bx, gy = build_mgr_get_base_y(bm) - by;   // the side towards the base: 0 -x, 1 +x, 2 -y, 3 +y
    f->open = abs(gx) >= abs(gy) ? (gx < 0 ? 0 : 1) : (gy < 0 ? 2 : 3);
    if (g_log) fprintf(g_log, "# fort: P%u at %.1f min: fort %d round the mine (type %d) at %d,%d - %d at work%s%s, open towards the base (side %d)\n",
                       idx, now / 60000.0, g_sf_n[idx], unit_type_id(c[best].s), bx, by, c[best].n,
                       bsea ? ", the sea in a ship's reach" : "", bhurt ? ", citizens hurt by it" : "", f->open);
    return 1;
}
// the fort's towers and walls, one order a tick: 1 ordered or waiting
internal int sf_walls(ee_player *pl, unsigned idx, struct sfort *f, void *wm, const int *stock, uint32_t now);
// THE TOWERS DUE (the player 2026-11-30, after the own order measured: "yes, continue" - the towers as a row of the
// priority list): with the game's computer player off, a tower of the defence layout (a free slot, or the coast's spot
// with coast_towers) or a fort's next corner that waits for its stone asks priority.c's row "towers" to hold it - the
// stone it waits for (its price + 100, the ring's open walls before it), for 60 s from each ask (defence_tick every
// 20 s) - and work.c gathers for it. From the Copper Age (the economy first; the first towers by the Town Center cost
// citizens, early.c). Its own order passes the row (g_def_ordering: S_DEF). Head-to-heads 2026-11-30 (10 games each,
// mirrored, `late`, 4 AIs, hard, 60 min, B - A per game): Small Islands from epoch 5 soldiers -3.3 (4.0), units lost -6.9
// (6.2), citizens +3.4 (1.8); Continental from the Copper Age soldiers +0.8 (3.5), units lost -4.6 (11.4), epoch +0.20
// (0.13) - level; with it towers of these get laid at all (a diagnostic game: 15 in 40 min, none before).
// ... and with it the build queue's towers are nobody's: one stood in it from the start (a twdbg game, Small Islands from
// epoch 5: queued from minute 1) and tower_queued held every tower of the defence layout, the forts and the fleet's sea
internal void towers_due(ee_player *pl, unsigned idx, int type, int stone, uint32_t now) {
    if (!own_orders(idx)) return;
    memset(g_tw_hold[idx], 0, sizeof g_tw_hold[idx]);
    for (int r = 2; r < 7; r++) g_tw_hold[idx][r] = r == 4 ? stone : unit_cost(pl, type, r);
    g_tw_hold_t[idx] = now ? now : 1;
    g_tw_asked[idx]++;
}
internal int sf_build(ee_player *pl, unsigned idx, struct sfort *f, ee_build_mgr *bm, void *wm, uint32_t now) {
    int ttype = tower_newest(pl), e = current_epoch(pl);
    if (f->towers < 4) {   // the corner towers
        if (!ttype || (!own_orders(idx) && tower_queued(bm)) || player_get_stock(pl, 4) < unit_cost(pl, ttype, 4) + 100
            || e < 0 || e >= epoch_lists()) {
            if (ttype && (own_orders(idx) || !tower_queued(bm)) && e >= 0 && e < epoch_lists()) towers_due(pl, idx, ttype, unit_cost(pl, ttype, 4) + 100, now);   // THE TOWERS DUE
            static uint32_t logged[PLAYER_SLOTS];
            if (g_log && (!logged[idx] || now - logged[idx] >= 120000)) {
                logged[idx] = now ? now : 1;
                fprintf(g_log, "# fort: P%u waits for its corner tower %d: tower type %d, %s, stone %d of %d\n", idx, f->towers, ttype,
                        tower_queued(bm) ? "a tower queued" : "none queued", player_get_stock(pl, 4),
                        ttype ? unit_cost(pl, ttype, 4) + 100 : 0);
            }
            return 1;
        }
        int cx, cy;
        sf_corner(f, f->towers, &cx, &cy);
        if (tower_crowds(pl, cx, cy)) { f->towers++; return 1; }   // ONE RING AN AREA: a tower there is its corner
        for (int r = 0; r <= 1; r++)
            for (int ax = -r; ax <= r; ax++)
                for (int ay = -r; ay <= r; ay++) {
                    if ((abs(ax) != r && abs(ay) != r) || !can_place(pl, ttype, iv2(cx + ax, cy + ay))) continue;
                    g_def_ordering = 1;   // priority.c S_DEF
                    int ok = mod_order(pl, bm, e, ttype, cx + ax, cy + ay);   // econ.c THE OWN ORDER (not now: the next tick)
                    g_def_ordering = 0;
                    if (!ok) return 1;
                    g_sf_towers[idx]++;
                    if (g_log) fprintf(g_log, "# fort: P%u tower %d at %d,%d (corner %d of the fort at %d,%d)\n", idx, ttype, cx + ax, cy + ay, f->towers, f->x, f->y);
                    f->towers++;
                    return 1;
                }
        f->towers++;   // no room at that corner: the next
        return 1;
    }
    int stock[7];   // by index (OpenEE64 keeps the stock as longs): sf_walls reads it before it lays anything
    for (int r = 0; r < 7; r++) stock[r] = player_get_stock(pl, r);
    return sf_walls(pl, idx, f, wm, stock, now);
}
// the fort's walls, a run at a time (also an outpost's fort, expand.c): 1 ordered or waiting
internal int sf_walls(ee_player *pl, unsigned idx, struct sfort *f, void *wm, const int *stock, uint32_t now) {
    static const enum ut_name wline[] = { UT_WALL_LINE };
    int wtype = 0;
    for (int i = (int)(sizeof wline / sizeof *wline) - 1; i >= 0 && !wtype; i--) if (ut_has(g_ut[wline[i]]) && can_build(pl, g_ut[wline[i]])) wtype = g_ut[wline[i]];
    if (!wtype || f->tries >= 12) return 0;
    static const int sides[4][2] = { { 3, 0 }, { 1, 2 }, { 0, 1 }, { 2, 3 } };   // side 0 -x .. 3 +y: its corners
    for (int sd = 0; sd < 4; sd++) {
        if (sd == f->open) continue;
        int ax, ay, bx, by;
        sf_corner(f, sides[sd][0], &ax, &ay);
        sf_corner(f, sides[sd][1], &bx, &by);
        int dx = bx > ax ? 1 : bx < ax ? -1 : 0, dy = by > ay ? 1 : by < ay ? -1 : 0, len = abs(bx - ax) > abs(by - ay) ? abs(bx - ax) : abs(by - ay);
        int rs = -1, best_s = -1, best_l = 0;   // the longest run of free tiles between the corners' towers
        for (int j = 2; j <= len - 1; j++) {
            int x = ax + dx * j, y = ay + dy * j, free_ = !encl_walled(x, y) && can_place(pl, wtype, iv2(x, y)) && j < len - 1 && !route_covered(pl, -10000, 0, x, y);   // spentwalls.c: none in an enemy tower's reach
            if (free_ && rs < 0) rs = j;
            if (!free_ && rs >= 0) { if (j - rs > best_l) { best_l = j - rs; best_s = rs; } rs = -1; }
        }
        if (best_l < 1) continue;
        int most = 12;
        for (int r = 2; r < 7; r++) {
            int c = unit_cost(pl, wtype, r), have = stock[r] - (r == 4 ? 100 : 0);
            if (c > 0 && have / c < most) most = have / c;
        }
        if (most < 1) return 1;
        if (best_l > most) best_l = most;
        int a[2] = { ax + dx * best_s, ay + dy * best_s }, b[2] = { ax + dx * (best_s + best_l - 1), ay + dy * (best_s + best_l - 1) };
        if (!lay_wall(pl, wm, a, b, wtype)) return 0;
        f->tries++;
        g_sf_runs[idx]++;
        if (g_log) fprintf(g_log, "# fort: P%u wall %d from %d,%d to %d,%d (side %d of the fort at %d,%d)\n", idx, wtype, a[0], a[1], b[0], b[1], sd, f->x, f->y);
        return 1;
    }
    (void)now;
    return 0;   // its walls stand (or can't)
}
internal void site_forts_tick(ee_player *pl, unsigned idx, ee_build_mgr *bm, void *wm, uint32_t now) {
    if (!g_site_forts) return;
    int busy = 0;
    for (int f = 0; f < g_sf_n[idx] && !busy; f++)
        if (now - g_sf[idx][f].t < 1800000) busy = sf_build(pl, idx, &g_sf[idx][f], bm, wm, now);   // 30 minutes a fort
    if (!busy && g_sf_n[idx] < g_site_forts && g_sf_n[idx] < SF_MAX) sf_pick(pl, idx, now);
}
internal void site_forts_new_game(void) { memset(g_sf_n, 0, sizeof g_sf_n); }
internal int sf_busy(unsigned idx, uint32_t now) {   // a fort being built (its towers or walls not all ordered)
    for (int f = 0; f < g_sf_n[pslot(idx)]; f++)
        if (now - g_sf[pslot(idx)][f].t < 1800000 && (g_sf[pslot(idx)][f].towers < 4 || g_sf[pslot(idx)][f].tries < 3)) return 1;
    return 0;
}
internal int sf_stone(ee_player *pl) {   // the towers still to order and three sides of walls, about
    if (!pl) return 0;
    unsigned idx = pslot(player_get_index(pl));
    if (!g_site_forts) return 0;
    uint32_t now = game_time();
    int ttype = tower_newest(pl), need = 0;
    for (int f = 0; f < g_sf_n[idx]; f++) {
        struct sfort *o = &g_sf[idx][f];
        if (now - o->t >= 1800000) continue;
        need += (4 - o->towers) * (ttype ? unit_cost(pl, ttype, 4) : 150);
        if (o->tries < 3) need += 3 * (2 * SF_R - 3) * 10;   // a piece of wall about 10 stone
    }
    return need;
}

// Walls: per AI every 20 s (econ_tick). Best wall type the player can build now (0x555710: available, affordable).
internal void spent_walls_tick(ee_player *pl, unsigned idx, void *wm, uint32_t now);   // spentwalls.c
internal void defence_tick(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (g_def_off[idx] || (now >= last[idx] && now - last[idx] < 20000)) return;
    last[idx] = now;
    def_refresh(pl, idx, now);
    struct def_plan *p = &g_plan[idx];
    struct def_scan *s = &g_scan;
    if (s->pl != pl) return;
    void *cm = player_get_civ_mgr(pl), *wm = cm ? civ_mgr_get_wall_mgr(cm) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!wm || !bm) return;
    // Towers of our own: the game's plan asks for few (P3: none in the first 15 minutes of a Bronze start, with 685
    // stone in stock - stone has hardly another use). While a slot of the plan is free and the stone allows (100 kept
    // back), one tower per minute goes into the build queue with its position; nothing while one is still queued.
    static uint32_t last_tower[PLAYER_SLOTS];
    if (!(g_site_forts && sf_busy(idx, now)) && (!last_tower[idx] || now < last_tower[idx] || now - last_tower[idx] >= 60000)) {   // a fort's towers first
        int queued = (!own_orders(idx) && tower_queued(bm)), ttype = tower_newest(pl);   // own orders: the queue is nobody's (a tower stood in it from the start)
        int x, y, e = current_epoch(pl);
        int owed = encl_owed(pl);   // enclose: the open ring's walls first
        owed = owed > 400 ? 400 : owed;
        int need = ttype ? unit_cost(pl, ttype, 4) + 100 + owed : 0;
        if (!queued && ttype && player_get_stock(pl, 4) >= need && e >= 0 && e < 14 &&
            defence_spot(pl, ttype, &x, &y)) {
            last_tower[idx] = now ? now : 1;
            g_def_ordering = 1;   // priority.c S_DEF: the row "towers" held this stone for it
            int ok = mod_order(pl, bm, e, ttype, x, y);   // econ.c THE OWN ORDER
            g_def_ordering = 0;
            if (ok) {
                if (g_log)
                    fprintf(g_log, "# defence: P%u %s tower %d at %d,%d (stone %d)\n", idx,
                            own_orders(idx) ? "lays" : "queues", ttype, x, y, player_get_stock(pl, 4));
                ai_say(pl, CHAT_TOWER, "[ai] extra tower (type %d) at %d,%d, stone %d", ttype, x, y,
                       player_get_stock(pl, 4));
            }
        } else if (!queued && ttype && player_get_stock(pl, 4) < need && e >= FARM_EPOCH && e < 14) {
            g_def_dry = 1;   // THE TOWERS DUE: a spot there - its stone held (priority.c the row "towers")
            int due = defence_spot(pl, ttype, &x, &y);
            g_def_dry = 0;
            if (due) towers_due(pl, idx, ttype, need, now);
        }
    }
    // the stock is read by index where each looks at it (OpenEE64 keeps it as longs, which an int* can't walk there)
    site_forts_tick(pl, idx, bm, wm, now);
    if (encl_on(idx)) encl_walls(pl, idx, p, wm, now);
    // spentwalls.c: its walls on no plan that close nothing taken down, those under enemy towers up
    spent_walls_tick(pl, idx, wm, now);
}

// COUNTER-TOWER (same switch): a player walks citizens up to an AI's mine or berries and puts a tower beside it - the
// AI let it be built and the tower killed its gatherers. Enemy defences under construction ([u+0x30]+0x340 = 0) it
// can see within 12 tiles of its buildings or citizens get the same answer as siege: the nearest soldiers (or, short
// of soldiers, its citizens) attack the builders - the enemy citizens whose EEUGBuildRepair holds it - spread over
// them, and the foundation only when nobody builds it. Finished towers are the siege weapons' job (attack.c siege_tick).
// COUNTER-SIEGE (no switch since 2026-11-27; it was [ai_base] counter_siege): catapults outrange towers (bronze: 7 against 5) and the
// AI just watched its towers being shelled. A player sends a few soldiers out at them. Every 2 s per AI: enemy siege
// weapons (and rams) it can see within their range + 4 tiles of one of its buildings are threats; its soldiers within
// 20 tiles of one - idle, marching, or fighting something more than 4 tiles away - attack it (nearest first, priority
// like the siege controller's orders). Only when they are at least 2x + 3 the enemy soldiers within 8 tiles of the
// siege weapon: a sally into the escorting army (siege_towers: 14 defenders against 36) lost the base that towers and
// walls would have held. And then that many go, 5 when it is unguarded (CS_SEND at most).
internal unsigned g_csiege_orders[PLAYER_SLOTS], g_csiege_skipped[PLAYER_SLOTS];
#define CS_SEND 40   // the most soldiers one enemy siege weapon or defence going up is answered with
struct cs_scan {
    ee_player *pl;
    int nb, *bx, *by;           // own buildings
    int ns; ee_unit **sold;          // own soldiers
    int ne; ee_unit **esiege;         // enemy siege weapons seen
    int nx; int *ex, *ey;        // enemy soldiers (positions)
    int nc; int *cx, *cy;        // own citizens (positions)
    ee_unit **civ;                   // own citizens
    int nu; ee_unit **eu;            // enemy soldiers and citizens (militia)
    int nt; ee_unit **etow;              // enemy defences under construction, seen
};
internal void cs_unit(ee_unit *u, void *ctx) {
    struct cs_scan *s = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *owner = unit_get_owner(u);
    if (!unit_alive(u) || !owner) return;
    int fam = unit_type_get_class_id(td), type = unit_type_get_id(td), x = unit_get_x(u), y = unit_get_y(u);
    if (owner == s->pl) {
        if ((class_is_building(fam)) && list_room(s->bx, s->nb + 1) && list_room(s->by, s->nb + 1)) { s->bx[s->nb] = x; s->by[s->nb++] = y; }
        else if (is_soldier(td)) list_add(s->sold, s->ns, u);
        else if (is_citizen_type(type) && list_room(s->civ, s->nc + 1) && list_room(s->cx, s->nc + 1) && list_room(s->cy, s->nc + 1)) { s->civ[s->nc] = u; s->cx[s->nc] = x; s->cy[s->nc++] = y; }
    } else if (is_enemy(s->pl, owner)) {
        ee_unit *bs = unit_get_physics(u);
        float r, a;
        if ((is_soldier(td) || is_citizen_type(type)) && seen_by(u, s->pl)) list_add(s->eu, s->nu, u);
        if ((is_siege(type) || is_ram(type)) && seen_by(u, s->pl)) list_add(s->esiege, s->ne, u);
        else if ((class_is_building(fam)) && bs && !unit_is_built(u) && defence_stats(u, &r, &a) &&
                 seen_by(u, s->pl)) list_add(s->etow, s->nt, u);
        else if (is_soldier(td) && list_room(s->ex, s->nx + 1) && list_room(s->ey, s->nx + 1)) { s->ex[s->nx] = x; s->ey[s->nx++] = y; }
    }
}
// CITIZEN MILITIA (no switch since 2026-11-27; it was [ai_base] citizen_militia). A player answers citizens that walk up to his mine or
// berries and start a tower there with his own citizens, and in the early ages his citizens beat off a small rush.
// The AI's citizens never fought. Every 2 s (with the counter-siege scan):
// - enemy citizens building a defence (EEUGBuildRepair, target +0x3C unfinished, a ground attack) within 12 tiles of
//   the AI's buildings or citizens, any epoch;
// - up to the Bronze Age: enemy units attacking (EEUGAttackUnit, target +0x30) a unit of the AI within 10 tiles of
//   its citizens;
// are attacked by the AI's citizens within 10 tiles, at most 3 per enemy and against at most 6 - only when those
// citizens' strength (hit points x attack) is 3 times that of the enemies within 6 tiles: Bronze Age soldiers (119 hp)
// killed 10 citizens of a count-based militia while losing 49 hit points. Gathering or idle citizens only; afterwards the assignment puts them back to work.
// [ai_base] militia_estimate (on for good and the key gone 2026-11-28, stats.c): the citizens decide with the stats estimate (dll/ai/stats.c) instead, in every
// epoch (the playtester: "a hard limit isn't right... tower builders without guards should always be engaged; troops
// in later ages should be avoided, but many units are faster than citizens - caught alone and running, they get
// chased down"): enemies without soldiers among them (builders, a foundation) when the citizens win (ratio >= 1);
// soldiers when the citizens win clearly (ratio >= 1.5), or when they are caught - the soldiers attack one of ours
// and are faster than citizens - and would still win (militia_caught_share 1: the share of the attackers destroyed;
// 0.33 had 3 citizens attack a Mk V tank 42 times - 0.2 of their damage gets through, a third of a tank is no use). A fallback ("when the
// citizens have a chance and no military is near to do the job"): not when own soldiers within 12 tiles win on their own.
internal float g_militia_share = 1.0f;   // [ai_base] militia_caught_share: the share of the attackers caught citizens must still destroy
internal unsigned g_militia_caught[PLAYER_SLOTS];
internal unsigned g_militia_orders[PLAYER_SLOTS];
internal unsigned g_militia_covered[PLAYER_SLOTS];   // answers refused with an enemy tower covering the target (UNDER AN ENEMY TOWER)
internal unsigned g_militia_out[PLAYER_SLOTS];       // citizens called out of a fight in an enemy tower's reach
internal float unit_power(ee_unit *u) {   // hit points x attack (live stats), a rough fighting strength
    ee_unit_stats *st = unit_get_stats(u);
    float a = st ? unit_stats_get_attack(st) : (float)unit_type_get_attack(unit_get_type_data(u));
    return (float)unit_get_hp(u) * (a > 0 ? a : 0);
}
internal struct st_side g_mil_own, g_mil_foe;   // fight_estimate (dll/ai/stats.c)
// the enemy's finished defences, seen, whose reach (and a tile) takes in x, y - counted, and added to *foe when given
// (UNDER AN ENEMY TOWER, militia_answer and militia)
internal int mil_tower_cover(ee_player *pl, int x, int y, struct st_side *foe) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    int n = 0;
    for (struct grid_it it = grid_it_box(x, y, 12, 1); grid && grid_it_next(&it); ) {
        ee_unit *b = it.u;
        ee_player *o = unit_get_owner(b);
        float r, a;
        if (!o || o == pl || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(b) || !unit_is_built(b) ||
            !defence_stats(b, &r, &a) || !seen_by(b, pl)) continue;
        if ((float)ivec2_dist2(unit_get_tile(b), iv2(x, y)) > (r + 1.0f) * (r + 1.0f)) continue;
        if (foe) st_side_add(foe, b);
        n++;
    }
    return n;
}
internal int militia_answer(struct cs_scan *s, ee_unit *t, int *nfree) {   // citizens -> t; returns the number ordered
    int x = unit_get_x(t), y = unit_get_y(t), enemies = 0, ordered = 0, have = 0;   // have: citizens on an animal already
    float fast = 1e9f, cspeed = 0;
    unsigned pi = pslot(player_get_index(s->pl));
    int soldiers = 0;
    st_side_clear(&g_mil_own); st_side_clear(&g_mil_foe);
    // AN ANIMAL'S FIGHT (the player 2026-11-18: "an animal only attacks the citezen that attacked it, the hunter
    // probably becoame a woodcuter after"): a wild animal (nature's, player 0) fights the one citizen that hit it, its
    // herd stays out - so it alone is answered, by 3 citizens (a hunt's party). Counted with the herd round it, a hippo
    // that followed its hunter to the trees drew 9 citizens a time, 39 at once, and the herd died to its last young.
    // One fighting back its hunter is the hunt's (it fights one at a time, the work's look sends up to 3); the 3 count
    // those already on it - else every 2 s check pulled 3 more from their work (an elephant drew 23 answers)
    ee_player *towner = unit_get_owner(t);
    int animal = towner && player_get_index(towner) == 0;
    if (animal) {
        ee_goal *tg = unit_get_goal(t);
        ee_unit *victim = tg && goal_is_attack(tg) ? goal_get_target(tg) : NULL;
        ee_goal *vg = victim ? unit_get_goal(victim) : NULL;
        if (vg && goal_is_attack(vg) && goal_get_target(vg) == t) return 0;   // its hunter's fight
        for (int c = 0; c < s->nc; c++) {
            ee_goal *g = s->civ[c] ? unit_get_goal(s->civ[c]) : NULL;
            if (g && goal_is_attack(g) && goal_get_target(g) == t) have++;
        }
        if (have >= 3) return 0;
    }
    for (int k = 0; k < s->nu && !animal; k++) {
        ee_unit *e = s->eu[k];
        if (!unit_alive(e) || abs(unit_get_x(e) - x) > 6 || abs(unit_get_y(e) - y) > 6) continue;
        enemies++;
        st_side_add(&g_mil_foe, e);
        if (is_soldier(unit_get_type_data(e))) { soldiers++; if (unit_speed(e) < fast) fast = unit_speed(e); }
    }
    if (enemies < 1) {   // a foundation (no fight, only its hit points), an animal: it alone
        enemies = 1;
        st_side_add(&g_mil_foe, t);
    }
    // UNDER AN ENEMY TOWER (the player 2026-12-05, Old World / New World crowded, starts 16 tiles apart: "build that" -
    // the side a neighbour's tower hits should deal with it, not feed it): the enemy's finished defences whose reach
    // takes in the target fight too. Without them three citizens at a time went at a builder beside a neighbour's
    // finished tower, every 2 s look again (seed 1: P3 18 citizens dead in 10 minutes, 1 left, the deaths "attack" at 1-3
    // tiles from the tower). A tower still going up is no cover: its builders are what the militia is for.
    int covered = animal ? 0 : mil_tower_cover(s->pl, x, y, &g_mil_foe);
    if (enemies > 6) return 0;
    if (!animal)   // NO CHASE: those on it already count - every 2 s three more went
        for (int c = 0; c < s->nc; c++) {
            ee_goal *g = s->civ[c] ? unit_get_goal(s->civ[c]) : NULL;
            ee_unit *tt = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
            if (!tt) continue;
            int on = tt == t;
            for (int k = 0; k < s->nu && !on; k++) on = s->eu[k] == tt && abs(unit_get_x(tt) - x) <= 6 && abs(unit_get_y(tt) - y) <= 6;
            have += on;
        }
    if (ordered + have >= 3 * enemies) return 0;
    for (int c = 0, n = 0; c < s->nc && n < 3 * enemies; c++)
        if (s->civ[c] && abs(s->cx[c] - x) <= 10 && abs(s->cy[c] - y) <= 10) {
            n++;
            st_side_add(&g_mil_own, s->civ[c]);
            if (unit_speed(s->civ[c]) > cspeed) cspeed = unit_speed(s->civ[c]);
        }
    // EARLY MILITIA ([ai_base] early_militia (gone 2026-11-27: always on); dll/ai/early.c): against soldiers the citizens fight only next to their own
    // soldiers or under their own towers, and only where the estimate has them win without a loss - in the first
    // epoch 1-6 Clubmen and Rock Throwers killed 39-48 citizens a game at the town, militia ordered 40-63 times a
    // game. Otherwise the citizens fall back under a tower (tower_bait) and the tower does the fighting.
    if (soldiers) {
        int cover = early_cover(s->pl, x, y);
        for (int k = 0; k < s->ns && !cover; k++)
            cover = s->sold[k] && abs(unit_get_x(s->sold[k]) - x) <= 12 && abs(unit_get_y(s->sold[k]) - y) <= 12;
        struct st_result r;
        if (cover && g_mil_own.n) st_estimate(&g_mil_own, &g_mil_foe, &r);
        // their damage while ours destroys them, in citizens: under one
        float lost = cover && g_mil_own.n && r.time[0] < 1e9f ? r.dps_contact[1] * r.time[0] * (float)g_mil_own.n / g_mil_own.hp : 99.0f;
        if (lost >= 1.0f) { g_early_mil_refused[pi]++; return 0; }
    }
    {
        if (!g_mil_own.n) return 0;
        // a fallback (the playtester): soldiers near that win it on their own do the job instead
        static struct st_side mil_sold;
        st_side_clear(&mil_sold);
        for (int k = 0; k < s->ns; k++)
            if (s->sold[k] && abs(unit_get_x(s->sold[k]) - x) <= 12 && abs(unit_get_y(s->sold[k]) - y) <= 12) st_side_add(&mil_sold, s->sold[k]);
        if (mil_sold.n && st_ratio(&mil_sold, &g_mil_foe) >= 1.0f) return 0;
        float stand = st_ratio(&g_mil_own, &g_mil_foe);
        if (!soldiers) { if (stand < 1.0f) { g_militia_covered[pi] += covered > 0; return 0; } }   // builders, a foundation
        else if (stand < 1.5f) {
            struct st_result r;   // caught: running is no way out - fight if the citizens still do some good
            st_estimate(&g_mil_own, &g_mil_foe, &r);
            float share = r.time[0] < 1e9f ? r.time[1] / (r.time[0] > 0.1f ? r.time[0] : 0.1f) : 0;
            int attacking = unit_get_goal(t) && goal_is_attack(unit_get_goal(t));
            if (!attacking || fast <= cspeed * 1.1f || share < g_militia_share) { g_militia_covered[pi] += covered > 0; return 0; }
            g_militia_caught[pslot(player_get_index(s->pl))]++;
        }
    }
    for (int c = 0; c < s->nc && ordered + have < 3 * enemies; c++) {
        ee_unit *u = s->civ[c];
        if (!u || abs(s->cx[c] - x) > 10 || abs(s->cy[c] - y) > 10) continue;
        ee_goal *g = unit_get_goal(u);
        if (g && goal_is_attack(g)) { s->civ[c] = NULL; continue; }   // already fighting
        if (g && strcmp(rtti_name(g), "EEUGGather@@")) continue;   // building, walking: leave it
        if (!cl_take(u, CLP_SURVIVE, CLW_MILITIA, CL_CIT_T)) continue;   // ORDERS BY PRIORITY (claims.c): its safety leaves it in the fight
        if (unit_goal(u, goal_attack(u, t), 0, 0x1F40)) ordered++;
        s->civ[c] = NULL;   // one target per citizen per tick
    }
    *nfree -= ordered;
    return ordered;
}
// RAIDS THE TOWN HOLDS ([ai_base] raid_held, default 150% since 2026-11-07; the player 2026-11-07: citizens keep working,
// even under attack - "what i look at is if my towers and local soldiers can handle the raiders before they can kill
// my citizens"; six knights riding through a town kept the AI's gathering 8-15 down for 10 minutes after they had
// gone, tests/scenarios/riders.eeai): a site with raiders near is not dangerous while the AI's soldiers within 10
// tiles of it and its towers covering it beat the enemy soldiers it sees within 12 tiles on the fight estimate
// (st_ratio >= raid_held, 150% = clearly). Asked by the citizens' safety (attack.c citizens_safety, site_danger_res);
// a cell of 4 x 4 tiles keeps its answer for 4 s (one safety tick). Raiders only remembered, not seen: no answer here
// (the safety's own). Measured with hurt_seen_short (attack.c), 2026-11-07: riders.eeai, 30 seeds - in the games
// without riders too (P2's own raids) citizens killed 6.1 -> 2.6, at 40 min citizens 96 -> 107, soldiers 37 -> 48;
// against the cheating game AI, 40 long games a map (quit at 600 min) - Small Islands won 0 -> 2, lost 36 -> 29,
// kills - vanilla's +6 -> +98, workers -116 -> -62; Large Islands won 11 -> 16, lost 24 -> 22; Continental 26 -> 27.
internal float g_raid_held = 0;
struct rh_scan { ee_player *pl; ivec2 p; int own_r; };   // own_r: its soldiers within this many tiles count
internal struct st_side g_rh_own, g_rh_foe;
internal void rh_unit(ee_unit *u, void *ctx) {
    struct rh_scan *s = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *o = unit_get_owner(u);
    if (!td || !o || !unit_alive(u) || !unit_on_map(u)) return;
    int d = abs(unit_get_x(u) - s->p.x) > abs(unit_get_y(u) - s->p.y) ? abs(unit_get_x(u) - s->p.x) : abs(unit_get_y(u) - s->p.y);
    int fam = unit_type_get_class_id(td);
    float rng, att;
    if (o == s->pl) {
        if ((class_is_building(fam)) ? defence_stats(u, &rng, &att) && (float)d <= rng + 1.0f : is_soldier(td) && d <= s->own_r)
            st_side_add(&g_rh_own, u);
    } else if (d <= 12 && (fam == CLS_LAND || fam == CLS_NAVAL) && unit_type_get_attack(td) > 0 && !is_citizen_type(unit_type_get_id(td)) &&
               player_get_index(o) > 0 && is_enemy(s->pl, o) && seen_by(u, s->pl))
        st_side_add(&g_rh_foe, u);
}
internal int raid_held(ee_player *pl, ivec2 p) {
    if (g_raid_held <= 0 || !pl) return 0;
    unsigned pi = pslot(player_get_index(pl));
    static struct { int cx, cy; uint32_t t; uint8_t held; } cache[PLAYER_SLOTS][32];
    uint32_t now = game_time();
    int cx = p.x >> 2, cy = p.y >> 2;
    typeof(&cache[0][0]) c = &cache[pi][(unsigned)(cx * 31 + cy) & 31];
    if (c->t && c->cx == cx && c->cy == cy && now >= c->t && now - c->t < 4000) return c->held;
    st_side_clear(&g_rh_own); st_side_clear(&g_rh_foe);
    struct rh_scan s = { pl, iv2(cx * 4 + 2, cy * 4 + 2), 10 };
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    for (struct grid_it it = grid_it_box(s.p.x, s.p.y, 14, 1); grid && grid_it_next(&it); ) rh_unit(it.u, &s);
    c->cx = cx; c->cy = cy; c->t = now ? now : 1;
    c->held = (uint8_t)(g_rh_foe.n > 0 && st_ratio(&g_rh_own, &g_rh_foe) >= g_raid_held);
    return c->held;
}
// BUILDERS UNDER COVER (the player 2026-11-17: "builders are way to easily scared off, if they are alone that ok, if
// there is a whole army nerby they should just try to pull of their task like putting towers down etc"): a builder
// is no gatherer - its site can't be had elsewhere, and a tower or fortress going up is what the soldiers there are
// for. raid_held keeps a site only where its soldiers win clearly (150%) against raiders in sight; a builder whose
// raiders were only remembered (threat_memory) was sent back with an army standing beside it. Its site holds while
// at least BH_MIN of its soldiers (and its towers) stand within BH_OWN tiles and match the enemy soldiers it sees
// within 12 (st_ratio >= 1, not losing) - or the enemy is only remembered there. Alone it still goes. Asked by the
// citizens' safety for builders (attack.c citizens_safety: raided sites, the way there, a territory being lost,
// the base overrun) and the repair round's hook; the same 4 x 4 cell's answer kept 4 s.
#define BH_MIN 4
#define BH_OWN 14
internal int build_held(ee_player *pl, ivec2 p) {
    if (!pl) return 0;
    unsigned pi = pslot(player_get_index(pl));
    static struct { int cx, cy; uint32_t t; uint8_t held; } cache[PLAYER_SLOTS][32];
    uint32_t now = game_time();
    int cx = p.x >> 2, cy = p.y >> 2;
    typeof(&cache[0][0]) c = &cache[pi][(unsigned)(cx * 31 + cy) & 31];
    if (c->t && c->cx == cx && c->cy == cy && now >= c->t && now - c->t < 4000) return c->held;
    st_side_clear(&g_rh_own); st_side_clear(&g_rh_foe);
    struct rh_scan s = { pl, iv2(cx * 4 + 2, cy * 4 + 2), BH_OWN };
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    for (struct grid_it it = grid_it_box(s.p.x, s.p.y, BH_OWN + 2, 1); grid && grid_it_next(&it); ) rh_unit(it.u, &s);
    c->cx = cx; c->cy = cy; c->t = now ? now : 1;
    c->held = (uint8_t)(g_rh_own.n >= BH_MIN && (g_rh_foe.n == 0 || st_ratio(&g_rh_own, &g_rh_foe) >= 1.0f));
    return c->held;
}

// NO CHASE ([ai_base] militia_no_chase (gone 2026-11-27: always on); the player 2026-11-23: "a scout comes over, and the citezens run away but than
// just stand around since there is nothing else to do yet" - on small maps from the Copper Age; his way with raiders:
// leaving ones are not chased). A lone Maceman of P3's walking through P2's town (Plains small, seed 1, minute 23):
// militia_answer counted the citizens already on an animal only, so every 2 s three more left their work for the one
// soldier - 37 of 45 gatherers chased it across the map, 16-22 walked back for 3 minutes, and again at 27. Now those on
// it (or on an enemy within 6 tiles of it) count against the 3 an enemy, the militia answers only enemies within
// MIL_LEASH tiles of a building of its own (its citizens near were enough: the next look called them off again, 27
// times a minute), and a citizen whose enemy is farther than that from every building of its own is called off - to
// its nearest drop site, as the safety sends citizens back; the work's look gives it work there (a halt in the middle
// of the fight crashed the game's land movement: EEPMLand vf4, 0x54DBED, a target gone).
// MEASURED 2026-11-23 (Plains small, 3 AIs, from the Copper Age, 30 min, seeds 1-6, off -> on, per AI): citizens at the
// end 76.6 -> 83.2 (se 4.3 / 3.4), gatherer-minutes from minute 10 882.6 -> 906.3, the most citizens fighting at once
// 12.1 -> 10.7, militia orders 31.5 -> 25.4, citizens hurt 6.4 -> 6.3, kills 3.2 -> 4.1, losses 3.8 -> 4.8. On: the
// 3 an enemy was the militia's own rule, and no chase the player's.
#define MIL_LEASH 12
internal unsigned g_militia_leashed[PLAYER_SLOTS];
internal void militia(ee_player *pl, unsigned idx, struct cs_scan *s, uint32_t now) {
    if (!s->nc) return;
    for (int c = 0; c < s->nc; c++) {
        ee_unit *u = s->civ[c];
        ee_goal *g = u ? unit_get_goal(u) : NULL;
        ee_unit *t = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
        ee_player *o = t ? unit_get_owner(t) : NULL;
        if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(t) || pc_held(u)) continue;   // nature's: the hunt's; the player's orders first
        int tx = unit_get_x(t), ty = unit_get_y(t), close = 0;
        for (int b = 0; b < s->nb && !close; b++) close = abs(s->bx[b] - tx) <= MIL_LEASH && abs(s->by[b] - ty) <= MIL_LEASH;
        // UNDER AN ENEMY TOWER: a fight in a finished enemy tower's reach is called off too - one sent at a builder
        // before the tower beside it was finished fought on under it, and a citizen the tower shot hit back at it
        // (the game's own answer, no order of the AI's): seed 1's P3 lost its citizens that way with the militia held
        int under = mil_tower_cover(pl, unit_get_x(u), unit_get_y(u), NULL) || mil_tower_cover(pl, tx, ty, NULL);
        ivec2 d;
        if ((close && !under) || !nearest_drop(pl, unit_get_tile(u), 0, &d)) continue;
        cl_end(u, CLW_MILITIA);
        if (cl_take(u, CLP_TASK, CLW_SAFETY, CL_CIT_T) && unit_goal(u, goal_move((float)d.x + 0.5f, (float)d.y + 0.5f), 0, 0x1F40)) {   // home, as the safety sends them (a halt in the fight crashed the game's land movement, 0x54DBED)
            if (under) g_militia_out[idx]++;
            else g_militia_leashed[idx]++;
        }
    }
    if (!s->nu) return;
    int nfree = s->nc, total = 0, targets = 0;
    char what[160] = "";
    for (int k = 0; k < s->nu && nfree > 2; k++) {
        ee_unit *e = s->eu[k];
        ee_goal *g = unit_get_goal(e);
        ee_unit *t;
        if (!g || !unit_alive(e)) continue;
        int x = unit_get_x(e), y = unit_get_y(e), why = 0;
        if (!strcmp(rtti_name(g), "EEUGBuildRepair@@") && (t = goal_get_building(g)) && unit_get_owner(t) != pl) {
            ee_unit *bs = unit_get_physics(t);
            float r, a;
            if (bs && !unit_is_built(t) && defence_stats(t, &r, &a)) why = 1;   // a tower going up
        } else if (goal_is_attack(g) && (t = goal_get_target(g)) && unit_get_owner(t) == pl)
            why = 2;   // attacking one of ours
        if (!why) continue;
        int close = 0;
        for (int b = 0; b < s->nb && !close; b++) close = abs(s->bx[b] - x) <= MIL_LEASH && abs(s->by[b] - y) <= MIL_LEASH;   // NO CHASE: by its buildings only
        if (!close) continue;
        int n = militia_answer(s, e, &nfree);
        if (n) {
            total += n; targets++;
            size_t l = strlen(what);
            if (l < sizeof what - 32)
                snprintf(what + l, sizeof what - l, " %s P%d type %d at %d,%d", why == 1 ? "builder" : "attacker",
                         unit_owner_index(e), unit_type_id(e), x, y);
        }
    }
    if (!total) return;
    g_militia_orders[idx] += (unsigned)total;
    if (g_log) fprintf(g_log, "# militia: P%u at %.1f min: %d citizens against %d enemies:%s (caught so far %u, called off a chase so far %u, held back under an enemy tower %u, called out from under one %u)\n", idx, now / 60000.0, total, targets, what, g_militia_caught[idx], g_militia_leashed[idx], g_militia_covered[idx], g_militia_out[idx]);
}
internal void counter_fire(ee_player *pl, unsigned idx, uint32_t now);   // counterfire.c: shooters out of reach
internal void counter_siege(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    counter_fire(pl, idx, now);
    if (g_def_off[idx] || (now >= last[idx] && now - last[idx] < 2000)) return;
    last[idx] = now;
    static struct cs_scan s;
    s.nb = s.ns = s.ne = s.nx = s.nc = s.nu = s.nt = 0;
    s.pl = pl;
    grid_each(cs_unit, &s);
    militia(pl, idx, &s, now);
    for (int i = 0; i < s.ne + s.nt; i++) {
        int tower = i >= s.ne;   // an enemy defence going up near our buildings or citizens (counter-tower)
        ee_unit *e = tower ? s.etow[i - s.ne] : s.esiege[i];
        ee_unit_type *etd = unit_get_type_data(e); ee_unit_stats *st = unit_get_stats(e);
        int x = unit_get_x(e), y = unit_get_y(e);
        float r = tower ? 12.0f : (st ? unit_stats_get_range(st) : unit_type_get_range(etd)) + 4.0f;
        int threat = 0;
        for (int b = 0; b < s.nb && !threat; b++)
            threat = (float)ivec2_dist2(iv2(s.bx[b], s.by[b]), iv2(x, y)) <= r * r;
        for (int c = 0; tower && c < s.nc && !threat; c++)
            threat = (float)ivec2_dist2(iv2(s.cx[c], s.cy[c]), iv2(x, y)) <= r * r;
        if (!threat) continue;
        // a tower going up: its builders first (a player kills the citizens, the foundation is harmless without them)
        ee_unit *bl[8];
        ee_unit *site = tower ? field_site(e) : NULL;   // what their EEUGBuildRepair holds (+0x3C)
        int nbl = 0;
        for (int k = 0; tower && k < s.nu && nbl < 8; k++) {
            ee_goal *g = unit_get_goal(s.eu[k]);
            // the goal's kind before its building: a smaller goal ends before +0x3C (one at the end of the heap's
            // page faulted there, 2026-11-13)
            if (g && unit_alive(s.eu[k]) && !strcmp(rtti_name(g), "EEUGBuildRepair@@") &&
                (goal_get_building(g) == site || goal_get_building(g) == e)) bl[nbl++] = s.eu[k];
        }
        int guards = 0;
        for (int k = 0; k < s.nx; k++) guards += abs(s.ex[k] - x) <= 8 && abs(s.ey[k] - y) <= 8;
        // responders: nearest first, 5 - or, against guards, the 2x + 3 the sally is judged by (ALL IT COUNTED ON): 5 of
        // them at a time ran into the escort, 5 more 2 s later as those fell (the player's game of 2026-12-08, P2: 28
        // soldiers in a minute in ones to fives against 11 riders guarding his catapults, the force at 21 after)
        int send = guards ? 2 * guards + 3 : 5;
        if (send < 5) send = 5;
        if (send > CS_SEND) send = CS_SEND;
        int pick[CS_SEND], np = 0, avail = 0, already = 0;
        for (int k = 0; k < s.ns; k++) {
            ee_unit *u = s.sold[k];
            if (!u) continue;   // already ordered this tick
            ee_goal *g = unit_get_goal(u);
            int d2 = ivec2_dist2(unit_get_tile(u), iv2(x, y));
            if (d2 > 400) continue;
            if (g && goal_is_attack(g)) {
                ee_unit *t = goal_get_target(g);
                int mine = t == e;
                for (int b = 0; b < nbl && !mine; b++) mine = t == bl[b];
                if (mine) { already++; s.sold[k] = NULL; continue; }
                if (t && abs(unit_get_x(t) - unit_get_x(u)) <= 4 && abs(unit_get_y(t) - unit_get_y(u)) <= 4)
                    continue;   // busy fighting close by
            }
            avail++;
            if (np < send) pick[np++] = k;
            else {   // keep the nearest
                int worst = 0, fd = -1;
                for (int j = 0; j < send; j++) {
                    ee_unit *v = s.sold[pick[j]];
                    int vx = unit_get_x(v) - x, vy = unit_get_y(v) - y;
                    if (vx * vx + vy * vy > fd) { fd = vx * vx + vy * vy; worst = j; }
                }
                if (d2 < fd) pick[worst] = k;
            }
        }
        if (already >= send) continue;
        if (avail + already < 2 * guards + 3) {
            int nfree = s.nc, n = 0;   // a tower going up and too few soldiers: the citizens go at the builders
            for (int b = 0; tower && b < nbl && nfree > 2; b++) n += militia_answer(&s, bl[b], &nfree);
            if (tower && !nbl) n += militia_answer(&s, e, &nfree);   // nobody building: the foundation
            if (n) g_militia_orders[idx] += (unsigned)n;
            else g_csiege_skipped[idx]++;
            continue;
        }
        int ordered = 0;
        for (int j = 0; j < np && already + ordered < send; j++) {
            ee_unit *u = s.sold[pick[j]];
            ee_unit *t = nbl ? bl[(already + ordered) % nbl] : e;   // spread over the builders
            if (cl_take(u, CLP_TASK, CLW_CSIEGE, CL_CIT_T) && unit_goal(u, goal_attack(u, t), 0, 0x1F40)) ordered++;   // ORDERS BY PRIORITY (claims.c): not called back meanwhile
            s.sold[pick[j]] = NULL;   // one target per unit per tick
        }
        g_csiege_orders[idx] += (unsigned)ordered;
        if (ordered)
            ai_say(pl, CHAT_COUNTER, "[ai] enemy siege at %d,%d - %d soldiers sent against it (%d guards)", x, y,
                   ordered + already, guards);
        if (ordered && g_log)
            fprintf(g_log, "# counter-%s: P%u at %.1f min: enemy type %d at %d,%d (%d guards, %d builders) <- %d soldiers (%d already on it)\n",
                    tower ? "tower" : "siege", idx, now / 60000.0, unit_type_get_id(etd), x, y, guards, nbl, ordered, already);
    }
}

// HOME GUARD (ageofai.ini [ai_base] home_guard = soldiers per epoch, default 4; 0 = off): the unit manager (0x490AD6)
// only trains what is ordered into its request queues - mostly the next attack's group, ordered shortly before the
// attack. Between attacks nothing is trained: at minute 45 a Bronze Age AI had 10 soldiers, 25 requests in 5
// minutes and 1555 food + 1554 wood in its military account; a raid met 2-5 defenders. A player keeps a force at
// home. Every 10 s: fewer than max(6 + home_guard x epoch, home_guard_share x military room) own soldiers within 25
// tiles of the base (room = population cap x (1 - citizen share): 0.35 x 166 x 0.55 = 32) -> up to 5 more through
// the train hook (budget applies), type: the strongest trainable land soldier (substitution picks what the budget
// pays for).
internal int g_home_guard = 4;
internal float g_home_share = 0.35f;   // the medium AI's home_guard_share (the log; each AI uses its own: cfg_of)
internal unsigned g_home_trained[PLAYER_SLOTS];
struct home_scan { ee_player *pl; int bx, by, n; };
internal void home_unit(ee_unit *u, void *ctx) {
    struct home_scan *h = ctx;
    if (unit_get_owner(u) != h->pl || !unit_alive(u) || !is_soldier(unit_get_type_data(u))) return;
    h->n += ivec2_dist2(unit_get_tile(u), iv2(h->bx, h->by)) <= 625;
}
internal int home_soldiers(ee_player *pl, int bx, int by) {
    struct home_scan h = { pl, bx, by, 0 };
    grid_each(home_unit, &h);
    return h.n;
}
internal int home_soldiers_now(ee_player *pl) {
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    return build_mgr_has_base(bm) ? home_soldiers(pl, build_mgr_get_base_x(bm), build_mgr_get_base_y(bm)) : -1;
}
internal void home_guard(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (!g_home_guard || g_def_off[idx] || (now >= last[idx] && now - last[idx] < 10000)) return;
    // the game's computer player off: no home to guard - the territories' shares say where soldiers stand (stations.c:
    // they left, and it trained without end for a count that never filled), army.c FILL trains them
    if (!GAME_AI(idx)) return;
    last[idx] = now;
    void *cm = player_get_civ_mgr(pl), *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!um || !build_mgr_has_base(bm)) return;
    int e = current_epoch(pl), target = 6 + g_home_guard * e;
    // and a share of the military room: population cap (vf31 - follows the human's population unless Ignorieren) x
    // (1 - citizen share +0xBDC)
    int cap = unit_limit(pl);
    float share = cfg_of(pl)->home_guard_share;   // the difficulty's (its section, else [ai_base]) or the personality's
    int room = (int)((float)cap * (1.0f - player_get_citizen_share(pl)) * share);
    if (room > target) target = room;
    int home = home_soldiers(pl, build_mgr_get_base_x(bm), build_mgr_get_base_y(bm));
    if (home >= target) return;
    int big[7] = { 0, 0, 1 << 20, 1 << 20, 1 << 20, 1 << 20, 1 << 20 }, got = 0;
    int type = substitute_soldier(pl, idx, big, 1, &got);   // the strongest the game can train now
    if (!type) return;
    int req[4] = { type, target - home < 5 ? target - home : 5, 0, 0 };
    unsigned n = 0;
    hook_train_units(um, req, (uintptr_t)&n);
    g_home_trained[idx] += n;
    if (n) ai_say(pl, CHAT_GUARD, "[ai] home guard %d of %d, training %u more", home, target, n);
    if (n && g_log) fprintf(g_log, "# home guard: P%u at %.1f min: %d of %d soldiers at home, %u more (type %d asked)\n",
                            idx, now / 60000.0, home, target, n, type);
}

// MUSTER (no switch since 2026-11-27, it was [ai_base] muster; with fight_estimate the sides are compared with dll/ai/stats.c's estimate): an enemy army in the base got the AI's defenders one by one - every soldier the
// home guard trained walked into it alone, and the next one, and the next. A player would pull back what is left,
// gather, and strike once there is a force that can win. Every 3 s per AI: enemy soldiers within 22 tiles of the
// base (strength = hit points x attack) against its own soldiers within 35 and its towers within 22. Only when the
// fight at home is hopeless - at least 8 enemies, twice the strength of soldiers and towers: muster - every own
// soldier there goes to a rally point 18 tiles beyond the base, on the side away from the enemy's centre; new ones
// join as they are trained. Strike once the soldiers at the rally point are 1.3 x the enemy in the base: each attacks
// the nearest enemy soldier. The muster ends without a strike when the enemy is gone (fewer than 3), when soldiers
// and towers can stand up to it again, or when the enemy follows to the rally point a third time (then it fights
// where it is) - and no new muster for 30 s / 60 s. Citizens near the enemy go to the rally point too
// (citizens_safety, attack.c) - their drop site is where the fight is - unless enemy soldiers stand on the way: then
// 12 tiles in the clear direction nearest the rally point (since 2026-12-15 only where the ways on foot aren't known:
// else the nearest safe drop site by a calm way, tv_refuge) (Hedda's citizens, working east of her base, crossed it to
// the rally point in the west - through the player's army camped there).
// First version (any superiority, 5 enemies, no way out): assault scenario, 4 seeds - the defender gave up a base it
// would have held (9 attackers against 4 soldiers, towers and militia: off 88% alive, on 62%), the attackers followed
// to the rally point, its fleeing citizens stopped the economy and it surrendered.
// ITS SOLDIERS CLAIMED (claims.c CLW_MUSTER; v_claims part 16; the player 2026-11-21, of the review's finding that the
// muster ordered soldiers without asking whose they were: "integrate it into the claim system, then remeasure it"):
// with the game's computer player off the stations sent the mustered soldiers at the enemy's middle, the muster sent
// them back to the rally point 3 s later, for as long as it lasted - and it pulled the hurt out of the Hospital (cover's
// healing), the beaten from under their towers, the strikes of counter-fire and counter-siege, a prophet's escorts and
// the plague's quarantined (stations.c) into the rally group. Now each soldier it orders is claimed at CLP_TASK, the
// gathering's claim for MUS_CLAIM_T renewed each pass, a strike's for MUS_STRIKE_T: healing, cover and the ferry hold
// theirs above it, the strikes theirs beside it, and the stations (routine) leave its soldiers alone meanwhile. An
// escort or a quarantined soldier (or any with the plague) it doesn't take, nor warships and aircraft near the base
// (they count in its strength - is_soldier is any army family - but the rally point is on land: claimed, the squadrons
// could no longer move the ships the muster sent at it, 22 of their orders refused in 10 test games); a muster that
// ends without a strike gives its soldiers back at once. MEASURED 2026-11-21 (aoai_enabled=1; A the claims, B v_claims=15 -
// the muster as before): tests/scenarios/muster.eeai (Continental 101, 1 AI, 5 x its army 12 tiles from its Town
// Center at 40, 50 and 60 min, 70 min), 10 games a side: the AI's kills 338 against 348, losses 212 (se 26) against
// 226 (12), buildings lost 31.1 against 36.5, citizens 112 against 111; mustered in 6 games of each, the stations' orders
// to its soldiers refused 737 times, counter-fire's 410, the muster refused by cover (healing) 175. Head-to-head,
// Small Islands large, 4 AIs from epoch 5, 120 min, seeds 6-10 mirrored (10 games; musters in 4): B - A alive -0.20
// (se 0.13), soldiers -19.9 (24.0), losses +22.8 (32.1), razed -28.8 (21.6), citizens -23.1 (17.0) - within noise,
// no worse. On.
#define MUS_CLAIM_T 6000
#define MUS_STRIKE_T 15000
internal int sn_scout_of(unsigned idx, ee_unit *u);   // stations.c
internal struct { int on, moves; float rx, ry; uint32_t since, cool, cool_len; unsigned episodes, orders, strikes; } g_mus[PLAYER_SLOTS];
struct mus_scan {
    ee_player *pl; int bx, by, en, no, ne;
    float epow, opow, tpow, ex, ey;
    ee_unit **own, **enemy;
    struct st_side *os, *es;   // fight_estimate: own soldiers and towers, the enemies (dll/ai/stats.c)
};
internal struct mus_scan g_ms;
internal struct st_side g_ms_own, g_ms_foe, g_ms_rally;
internal void mus_unit(ee_unit *u, void *ctx) {
    struct mus_scan *m = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    if (!unit_alive(u) || !td) return;
    ee_player *o = unit_get_owner(u);
    int x = unit_get_x(u), y = unit_get_y(u), d2 = ivec2_dist2(iv2(x, y), iv2(m->bx, m->by));
    float tr, ta;
    if (o == m->pl && d2 <= 22 * 22 && defence_stats(u, &tr, &ta)) {
        m->tpow += (float)unit_get_hp(u) * ta;
        if (m->os) st_side_add(m->os, u);
        return;
    }
    if (!is_soldier(td)) return;
    if (o == m->pl) {
        if (d2 > 35 * 35) return;
        list_add(m->own, m->no, u);
        m->opow += unit_power(u);
        if (m->os) st_side_add(m->os, u);
    } else if (o && player_get_index(o) > 0 && is_enemy(m->pl, o) && d2 <= 22 * 22) {
        float p = unit_power(u);
        if (m->es) st_side_add(m->es, u);
        m->epow += p;
        m->ex += (float)x * p;
        m->ey += (float)y * p;
        m->en++;
        list_add(m->enemy, m->ne, u);
    }
}
internal void mus_rally(unsigned idx, struct mus_scan *s) {
    float cx = s->epow > 0 ? s->ex / s->epow : (float)s->bx + 1, cy = s->epow > 0 ? s->ey / s->epow : (float)s->by;
    float dx = (float)s->bx - cx, dy = (float)s->by - cy, l = sqrtf(dx * dx + dy * dy);
    if (l < 1.0f) { dx = 1.0f; dy = 0.0f; l = 1.0f; }
    float msz = (float)map_get_size(game_map());
    float rx = (float)s->bx + dx / l * 18.0f, ry = (float)s->by + dy / l * 18.0f;
    if (msz > 8) {
        rx = rx < 3 ? 3 : rx > msz - 4 ? msz - 4 : rx;
        ry = ry < 3 ? 3 : ry > msz - 4 ? msz - 4 : ry;
    }
    g_mus[idx].rx = rx;
    g_mus[idx].ry = ry;
}
internal int muster_rally(unsigned idx, float *x, float *y) {   // citizens_safety: the rally point while mustering
    if (idx >= PLAYER_SLOTS || !g_mus[idx].on) return 0;
    *x = g_mus[idx].rx;
    *y = g_mus[idx].ry;
    return 1;
}
internal ee_unit *mus_nearest_enemy(struct mus_scan *s, ee_unit *u) {
    ee_unit *best = NULL;
    int bd = 0x7FFFFFFF, x = unit_get_x(u), y = unit_get_y(u);
    for (int k = 0; k < s->ne; k++) {
        ee_unit *e = s->enemy[k];
        if (!unit_alive(e)) continue;
        int d = ivec2_dist2(unit_get_tile(e), iv2(x, y));
        if (d < bd) { bd = d; best = e; }
    }
    return best;
}
// 1: the muster may order u now (claimed for it for dur) - without part 16 of the claims every soldier, as before
internal int mus_take(unsigned idx, ee_unit *u, uint32_t dur) {
    if (!(PV(idx, g_v_cl, g_cl_on) & 16)) return 1;
    int sc = sn_scout_of(idx, u);
    if (sc == 2 || sc == 4 || unit_plagued(u)) return 0;   // AN ESCORT, QUARANTINE (stations.c): theirs
    ee_unit_type *td = unit_get_type_data(u);
    if (!td || is_ship_or_air(td)) return 0;   // the squadrons' and the air's: the rally point is on land
    return cl_take(u, CLP_TASK, CLW_MUSTER, dur);
}
internal void mus_release(struct mus_scan *s) { for (int k = 0; k < s->no; k++) cl_end(s->own[k], CLW_MUSTER); }
internal void muster(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (g_def_off[idx] || (now >= last[idx] && now - last[idx] < 3000)) return;
    last[idx] = now;
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!build_mgr_has_base(bm)) { g_mus[idx].on = 0; return; }
    struct mus_scan *s = &g_ms;
    *s = (struct mus_scan){ .pl = pl, .own = s->own, .enemy = s->enemy };
    s->bx = build_mgr_get_base_x(bm);
    s->by = build_mgr_get_base_y(bm);
    st_side_clear(&g_ms_own); st_side_clear(&g_ms_foe);
    s->os = &g_ms_own; s->es = &g_ms_foe;
    grid_each(mus_unit, s);
    // how the home side stands against the enemy in the base: the fight estimate (stats.c; the strengths, summed hit
    // points x attack, only for the log)
    float stand = st_ratio(&g_ms_own, &g_ms_foe);
    if (!g_mus[idx].on) {
        if (s->en < 8 || stand >= 0.5f ||
            (g_mus[idx].cool && now - g_mus[idx].cool < g_mus[idx].cool_len)) return;
        g_mus[idx].on = 1;
        g_mus[idx].moves = 0;
        g_mus[idx].since = now ? now : 1;
        g_mus[idx].episodes++;
        mus_rally(idx, s);
        if (g_log) fprintf(g_log, "# muster: P%u at %.1f min: %d enemy soldiers in the base (strength %.0f) against %d own "
                           "(%.0f) and towers (%.0f), %s %.2f - gathering at %.0f,%.0f\n", idx, now / 60000.0, s->en, s->epow, s->no, s->opow,
                           s->tpow, "estimate", stand, g_mus[idx].rx, g_mus[idx].ry);
        ai_say(pl, CHAT_GUARD, "[ai] base overrun (%d enemies), gathering at %.0f,%.0f", s->en, g_mus[idx].rx, g_mus[idx].ry);
    } else {
        if (s->en < 3 || stand >= 1.0f) {
            g_mus[idx].on = 0;
            g_mus[idx].cool = now ? now : 1;
            g_mus[idx].cool_len = 30000;
            if (g_log) fprintf(g_log, "# muster: P%u at %.1f min: %s - muster ends after %.1f min\n", idx, now / 60000.0,
                               s->en < 3 ? "the enemy is gone from the base" : "soldiers and towers can hold the base again",
                               (now - g_mus[idx].since) / 60000.0);
            mus_release(s);   // ITS SOLDIERS CLAIMED: the stations' again
            return;
        }
        float rpow = 0;
        int rn = 0, near_rally = 0;
        st_side_clear(&g_ms_rally);
        for (int k = 0; k < s->no; k++) {
            ee_unit *u = s->own[k];
            if (vec2_dist2(v2((float)unit_get_x(u), (float)unit_get_y(u)), v2(g_mus[idx].rx, g_mus[idx].ry)) <= 100) {
                rpow += unit_power(u); rn++;
                st_side_add(&g_ms_rally, u);
            }
        }
        float gathered = st_ratio(&g_ms_rally, &g_ms_foe);
        if (gathered >= 1.3f) {   // strike
            int ordered = 0;
            for (int k = 0; k < s->no; k++) {
                ee_unit *u = s->own[k];
                ee_unit *t = mus_nearest_enemy(s, u);
                if (t && is_citizen_type(unit_type_id(u)) && !cl_take(u, CLP_SURVIVE, CLW_MILITIA, CL_CIT_T)) continue;   // ORDERS BY PRIORITY: a citizen in the strike, its safety leaves it there
                if (t && !is_citizen_type(unit_type_id(u)) && !mus_take(idx, u, MUS_STRIKE_T)) continue;   // ITS SOLDIERS CLAIMED: the strike's for its start
                if (t && unit_goal(u, goal_attack(u, t), 0, 0x1F40)) ordered++;
            }
            g_mus[idx].on = 0;
            g_mus[idx].cool = now ? now : 1;
            g_mus[idx].cool_len = 30000;
            g_mus[idx].strikes++;
            if (g_log) fprintf(g_log, "# muster: P%u at %.1f min: strike - %d gathered (strength %.0f) against %d enemies "
                               "(%.0f), %s %.2f, %d ordered\n", idx, now / 60000.0, rn, rpow, s->en, s->epow,
                               "estimate", gathered, ordered);
            ai_say(pl, CHAT_GUARD, "[ai] strike with %d against %d", rn, s->en);
            return;
        }
        for (int k = 0; k < s->ne && !near_rally; k++) {
            near_rally = vec2_dist2(v2((float)unit_get_x(s->enemy[k]), (float)unit_get_y(s->enemy[k])), v2(g_mus[idx].rx, g_mus[idx].ry)) <= 100;
        }
        if (near_rally && ++g_mus[idx].moves >= 3) {   // it follows: no getting away - fight where it is
            g_mus[idx].on = 0;
            g_mus[idx].cool = now ? now : 1;
            g_mus[idx].cool_len = 60000;
            int ordered = 0;
            for (int k = 0; k < s->no; k++) {
                ee_unit *u = s->own[k];
                ee_unit *t = mus_nearest_enemy(s, u);
                if (t && is_citizen_type(unit_type_id(u)) && !cl_take(u, CLP_SURVIVE, CLW_MILITIA, CL_CIT_T)) continue;   // ORDERS BY PRIORITY: a citizen in the strike, its safety leaves it there
                if (t && !is_citizen_type(unit_type_id(u)) && !mus_take(idx, u, MUS_STRIKE_T)) continue;   // ITS SOLDIERS CLAIMED: the strike's for its start
                if (t && unit_goal(u, goal_attack(u, t), 0, 0x1F40)) ordered++;
            }
            if (g_log) fprintf(g_log, "# muster: P%u at %.1f min: the enemy follows to the rally point - fighting where it is "
                               "(%d ordered)\n", idx, now / 60000.0, ordered);
            return;
        }
        if (near_rally) {
            mus_rally(idx, s);
            if (g_log) fprintf(g_log, "# muster: P%u at %.1f min: enemies at the rally point - now %.0f,%.0f\n", idx,
                               now / 60000.0, g_mus[idx].rx, g_mus[idx].ry);
        }
    }
    int ordered = 0;   // everyone who isn't there or on the way
    for (int k = 0; k < s->no; k++) {
        ee_unit *u = s->own[k];
        if (!mus_take(idx, u, MUS_CLAIM_T)) continue;   // ITS SOLDIERS CLAIMED: another's (healing, cover, a strike, an escort ...); those there or on the way kept too
        ee_goal *goal = unit_get_goal(u);
        if (vec2_dist2(v2((float)unit_get_x(u), (float)unit_get_y(u)), v2(g_mus[idx].rx, g_mus[idx].ry)) <= 36) continue;
        if (goal && goal_is_location(goal) && fabsf(goal_get_dest_x(goal) - g_mus[idx].rx) < 2 &&
            fabsf(goal_get_dest_y(goal) - g_mus[idx].ry) < 2) continue;
        if (unit_goal(u, goal_move(g_mus[idx].rx, g_mus[idx].ry), 0, 0x1F40)) ordered++;
    }
    g_mus[idx].orders += ordered;
}


// basemap P [r]: the map around AI player P's base (build manager +0x12C/+0x130), 2 characters per tile:
// T tower (own defence with a ground attack), W wall, G gate, C Town Center/Capitol/Settlement, b other own building,
// c citizen, s soldier, m mine (stone/gold/iron site), digits = other players' buildings/units (player index),
// o planned tower slot (defence layout).
struct basemap { ee_player *pl; int x0, y0, r; char *g; };
internal void basemap_unit(ee_unit *u, void *ctx) {
    struct basemap *m = ctx;
    int x = unit_get_x(u) - m->x0 + m->r, y = unit_get_y(u) - m->y0 + m->r, w = 2 * m->r + 1;
    if (x < 0 || y < 0 || x >= w || y >= w) return;
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *owner = unit_get_owner(u);
    int type = unit_type_get_id(td), fam = unit_type_get_class_id(td);
    char ch, *cell = &m->g[y * w + x];
    float r, a;
    if (owner != m->pl) {
        if (!owner) return;
        int pi = player_get_index(owner);
        if (pi <= 0) return;   // nature / gaia
        ch = (char)('0' + pi % 10);
    } else if (is_wall(type)) ch = ut_role(type, UTR_GATE) ? 'G' : 'W';
    else if (defence_stats(u, &r, &a)) ch = 'T';
    else if (UT_IN(type, UT_TOWNS, UT_X_SINGLE_PLAYER_SETTLEMENT)) ch = 'C';
    else if (class_is_building(fam)) ch = 'b';
    else if (is_citizen_type(type)) ch = 'c';
    else ch = 's';
    static const char prio[] = ".mcs0123456789bWGCT";   // what wins when several things share a tile
    if (strchr(prio, ch) > strchr(prio, *cell)) *cell = ch;
}
internal void cmd_basemap(char *out, const char *args) {
    int p = 0, r = 20;
    sscanf(args, "%d %d", &p, &r);
    if (r < 5) r = 5;
    if (r > 40) r = 40;
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!bm) { REPLY("error: no AI player %d\n", p); return; }
    static char g[81 * 81];
    int w = 2 * r + 1;
    memset(g, '.', (size_t)(w * w));
    struct basemap m = { pl, build_mgr_get_base_x(bm), build_mgr_get_base_y(bm), r, g };
    ee_zone **zb = player_get_zones_begin(pl); ee_zone **ze = player_get_zones_end(pl);   // mines
    for (int z = 0; zb && zb + z < ze; z++)
        for (int t = 4; zb[z] && t < 7; t++) {
            ee_unit *s = zone_site(zb[z], t);
            if (!s) continue;
            int x = unit_get_x(s) - m.x0 + r, y = unit_get_y(s) - m.y0 + r;
            if (x >= 0 && y >= 0 && x < w && y < w) g[y * w + x] = 'm';
        }
    grid_each(basemap_unit, &m);
    unsigned pi = pslot(p);   // planned tower slots of the defence layout: o; the enclosing ring: ,
    for (int q = 0; encl_on(pi) && q < RING_N; q++)
        for (int i = 0; g_encs[pi][q].pl == pl && i < g_encs[pi][q].nring; i++) {
            int gx = g_encs[pi][q].rx[i] - m.x0 + r, gy = g_encs[pi][q].ry[i] - m.y0 + r;
            if (gx >= 0 && gy >= 0 && gx < w && gy < w && g[gy * w + gx] == '.') g[gy * w + gx] = ',';
        }
    if (g_plan[pi].pl == pl) {
        int sx, sy;
        for (int i = 0; def_slot(&g_plan[pi], i, &sx, &sy); i++) {
            int gx = sx - m.x0 + r, gy = sy - m.y0 + r;
            if (gx >= 0 && gy >= 0 && gx < w && gy < w && g[gy * w + gx] == '.') g[gy * w + gx] = 'o';
        }
    }
    REPLY("P%d base %d,%d (x down, y right)\n", p, m.x0, m.y0);
    for (int x = 0; x < w; x++) {
        char line[2 * 81 + 2];
        for (int y = 0; y < w; y++) { line[2 * y] = g[y * w + x]; line[2 * y + 1] = ' '; }
        line[2 * w] = 0;
        REPLY("%s\n", line);
    }
}
// `ringmap P [r]`: the ground round AI player P's base point for a picture of its walls (scripts/results/ringmap.py),
// one character a tile, a row per y: . walkable, ~ water, ^ other ground no citizen walks, t tree, m mine or other
// resource, W its wall, w its wall going up, G its gate, T its tower, C its Town Center, B its other buildings, E another
// player's building or wall, x something else in the way, , its ring's tile still open, f a tree on its ring's line
// (the fitted ring's: walled once it is cut), o a tower spot of its ring.
// `ringmap P r x y`: round that tile instead (a town away from the base point)
internal void cmd_ringmap(char *out, const char *args) {
    int p = 0, r = 50, cx = -1, cy = -1;
    sscanf(args, "%d %d %d %d", &p, &r, &cx, &cy);
    if (r < 5) r = 5;
    if (r > 56) r = 56;
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    if (!bm || !n || !build_mgr_has_base(bm)) { REPLY("error: no AI player %d with a base\n", p); return; }
    unsigned pi = pslot(p);
    ivec2 mt = iv2(build_mgr_get_base_x(bm), build_mgr_get_base_y(bm));   // round its base point: its main town
    int x0 = (cx >= 0 ? cx : mt.x) - r, y0 = (cy >= 0 ? cy : mt.y) - r, w = 2 * r + 1;
    int ring = encl_on(pi) && g_encs[pi][0].pl == pl;
    int nx = 0, xt[8], xc[8];   // what the x tiles hold
    REPLY("P%d ringmap %d,%d %d (x right, y down)\n", p, x0, y0, w);
    for (int y = y0; y < y0 + w; y++) {
        char line[2 * 56 + 3];
        for (int x = x0; x < x0 + w; x++) {
            char c = '^';
            if (x >= 0 && y >= 0 && x < n && y < n) {
                ee_tile *tile = map_tile_at(x, y);
                c = rm_tile_ok(map, n, x, y) ? '.' : area_id(iv2(x, y), 1) ? '~' : '^';
                for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
                    ee_unit *o = tilenode_get_object(node);
                    ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                    if (!td || unit_moves(o) || !unit_alive(o)) continue;
                    int t = unit_type_get_id(td), cls = unit_type_get_class_id(td);
                    ee_player *ow = unit_get_owner(o);
                    float fr, fa;
                    char ch = cls == CLS_RESOURCE ? (unit_type_get_resource_type(td) == 3 ? 't' : 'm')
                            : ow != pl ? (ow && player_get_index(ow) > 0 && (class_is_building(cls) || unit_type_get_is_wall(td)) ? 'E' : 0)
                            : unit_type_get_is_wall(td) ? (ut_role(t, UTR_GATE) ? 'G' : unit_is_built(o) ? 'W' : 'w')
                            : defence_stats(o, &fr, &fa) ? 'T' : UT_IN(t, UT_TOWNS) ? 'C' : (class_is_building(cls)) ? 'B' : 0;
                    if (ch) { c = ch; break; }
                    if (c == '^') {   // in the way, none of the above: x, the first few named after the map
                        c = 'x';
                        if (nx < 8) { xt[nx] = t; xc[nx++] = cls; }   // LIMIT: for the log
                    }
                }
            }
            for (int q = 0; ring && q < RING_N && c == '.'; q++) if (encl_ring_has(&g_encs[pi][q], x, y)) c = ',';
            if (ring && c == 't' && fit_on_line(pi, x, y)) c = 'f';
            line[x - x0] = c;
        }
        line[w] = 0;
        REPLY("%s\n", line);
    }
    for (int q = 0; ring && q < RING_N; q++) {
        struct encl *e = &g_encs[pi][q];
        for (int i = 0; i < e->nslot; i++) REPLY("slot %d,%d\n", e->sx[i], e->sy[i]);
        for (int i = 0; i < e->ngate; i++) REPLY("gate %d,%d dir %d\n", e->gate[i].x, e->gate[i].y, e->gate[i].dir);
    }
    for (int i = 0; i < nx; i++) REPLY("x type %d class %d\n", xt[i], xc[i]);
    for (int q = 0; ring && q < RING_N; q++)   // after the rest: ringmap.py's picture ends at the first other line
        if (g_encs[pi][q].worth) REPLY("town %d at %d,%d worth %d, ring %d tiles\n", q, g_encs[pi][q].ax, g_encs[pi][q].ay, g_encs[pi][q].worth, g_encs[pi][q].nring);
}


// defence P [0|1]: switch the defence layout off/on for one player (scenario A/B tests)
internal void cmd_defence(char *out, const char *args) {
    int p = -1, on = -1;
    sscanf(args, "%d %d", &p, &on);
    if (p < 0 || p > PLAYERS_MAX) { REPLY("error: defence P [0|1]\n"); return; }
    if (on >= 0) g_def_off[p] = !on;
    REPLY("defence P%d %s (towers placed %u)\n", p, g_def_off[p] ? "off" : "on", g_def_towers[p]);
}

// ENGINE GUARD: the damage effect (smoke/fire on damaged buildings, EEEDamagedEffect::vf19 0x4F8048) asks the
// object's model (unit vtable +0x54) for its damage points: 0x4D291F(index, state) looks up the model's map at +0x14C
// by state, then the map found there by the index. Twice (in ~60 runs, not reproducible, since the defence layout) the
// inner map had no head (+4 = 0) and the lookup crashed (0x4D3BD3, read 00000004). The call at 0x4F80A4 goes through
// a check: such a model gets "no damage points" (the effect then shows one), logged once per type with the unit.
__attribute__((used)) ee_unit *g_dmg_unit;   // the effect's unit: esi at the call site
internal uint8_t *rb_find(uint8_t *map, unsigned key) {   // MSVC map: +4 head; node +0 left, +4 parent, +8 right, +0xC key, +0x15 nil
    uint8_t *head = FIELD(map, 4, uint8_t *), *res, *n;
    if (!head) return NULL;
    res = head; n = FIELD(head, 4, uint8_t *);
    while (n && !n[0x15]) {
        if (FIELD(n, 0xC, unsigned) < key) n = FIELD(n, 8, uint8_t *);
        else { res = n; n = FIELD(n, 0, uint8_t *); }
    }
    return (res == head || key < FIELD(res, 0xC, unsigned)) ? NULL : res;
}
__attribute__((used)) int __thiscall hook_damage_points(ee_dmg_model *model, int index, unsigned state) {
    uint8_t *n = model ? rb_find(dmg_model_map_at(model), state) : NULL, *sub = n ? FIELD(n, 0x10, uint8_t *) : NULL;
    if (n && (!sub || !FIELD(sub, 4, void *))) {
        static int logged;
        ee_unit *u = g_dmg_unit;
        ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
        if (g_log && logged < 20) {
            logged++;
            fprintf(g_log, "# engine guard: damage points of a model without them - unit type %d owner P%d at %d,%d, state %u index %d\n",
                    td ? unit_type_get_id(td) : -1, unit_owner_index(u),
                    u ? unit_get_x(u) : -1, u ? unit_get_y(u) : -1, state, index);
            fflush(g_log);
        }
        return 0;
    }
    return dmg_model_damage_points(model, index, state);
}
__attribute__((naked, used)) void damage_points_thunk(void) {
    X86_THUNK("movl %esi, _g_dmg_unit\n\t"
            "jmp _hook_damage_points");
}

// THE GAME'S WALLS ([ai_base] game_walls, default 0 since 2026-10-27; the player: the AI's own wall building is between
// useless and annoying, a little ugly too - and much of the deadly build orders, citizens sent one by one to wall
// segments at the front): the wall manager's update (EECPWallManager 0x499E20, called by the civilization manager's
// update at 0x46E3E1 - its ring around the base, one segment at a time, a stray piece with a gate in practice) is
// skipped for the mod's AIs. The walls defence_walls builds go through the wall manager's build_wall, not its update.
internal int g_game_walls = 0;
internal void __thiscall hook_wall_update(ee_wall_mgr *wm, uint32_t now) {
    for (int i = 1; !g_game_walls && i < PLAYER_SLOTS && (unsigned)i < game_player_count(); i++) {
        ee_player *pl = game_players()[i];
        ee_civ_mgr *cm = pl && g_players[i] && !is_vanilla(pl) ? player_get_civ_mgr(pl) : NULL;
        if (cm && civ_mgr_get_wall_mgr(cm) == wm) return;
    }
    wall_mgr_update(wm, now);
}
// ALONG THE WALL (the player 2026-12-06: "a single citezens comes, builds a single piece of wall, and than walks away
// to another task again, while anothjer citezens comes for the next piece"): the game sends a human's builder on from
// a finished wall piece to the player's nearest construction site within 10 tiles (EEUGBuildRepair 0x60D36C, from the
// citizen script's TaskSmartCitizen, and only for a player its computer_is_human calls human); a computer's citizen
// never gets there - its build order ends with the piece (hooked there first: not once in 9 test games, a log of the
// goal's steps showed none) and sending it on was its computer player's, off for the mod's AIs. So each piece had a
// builder of its own, the one before back at its work by then (build.c WALLS sends one a look, BD_EVERY). Here the
// build goal's BuildingRepaired (its condition 0xFA1, true as the piece is done: engine/buildretry.c's hook calls
// g_build_done_also) notes a mod AI's builder of a wall piece (not a tower, not a gate's frame - the game's test,
// is_wall and not is_guard_tower), and at the step's end (ai_step_end: the goal is not changed under the script) he
// goes on to the nearest unfinished piece of theirs within WN_REACH tiles on the same land, not where raiders are -
// unless he was given other work meanwhile. A finished piece is replaced as the pieces join up: its tile kept, its
// unit may be gone by the step's end.
// MEASURED 2026-12-06, Continental huge, 3 AIs from epoch 3, 90 min, 5 seeds each (a piece followed by its tile from
// foundation to BuildingRepaired), without - with: pieces finished 2638 / 2783, a piece's age 106 / 100 s, of it with
// no build order on it 59 / 56 s; income at 85 min 59362 / 60256, soldiers trained 333 / 371. More than half a piece's
// time is still spent waiting for its first builder (build.c WALLS: one builder a stretch, BD_WALL_SENDS a look).
#define WN_REACH 1  // the piece beside the finished one: the next of its run (10 tiles: the nearest was often on the other line of two side by side, behind the wall just finished - builders stood at pieces they couldn't reach)
#define WN_MAX 64
internal int bd_send(ee_player *pl, ee_unit *cit, ee_unit *building);   // build.c
internal struct { uint32_t unit, piece; ivec2 at; } g_aw[WN_MAX];   // at: the piece's tile - joined up with its neighbours it is replaced, gone by the step's end
internal int g_aw_n;
internal void wall_built_by(ee_build_goal *g, ee_unit *u) {
    ee_unit *done = goal_get_building((ee_goal *)g);
    ee_unit_type *td = done ? unit_get_type_data(done) : NULL;
    ee_player *pl = td && u ? unit_get_owner(u) : NULL;
    if (!pl || !unit_type_get_is_wall(td) || unit_type_get_is_guard_tower(td) || is_vanilla(pl) || player_is_human(pl) || g_aw_n >= WN_MAX) return;
    uint32_t id = (uint32_t)unit_get_serial(u);
    for (int i = 0; i < g_aw_n; i++) if (g_aw[i].unit == id) return;
    g_aw[g_aw_n].unit = id; g_aw[g_aw_n].at = unit_get_tile(done); g_aw[g_aw_n++].piece = (uint32_t)unit_get_serial(done);
}
internal void wall_next_step(void) {
    for (int k = 0; k < g_aw_n; k++) {
        ee_unit *u = unit_by_id(g_aw[k].unit), *done = unit_by_id(g_aw[k].piece);
        ee_player *pl = u && unit_alive(u) && unit_on_map(u) ? unit_get_owner(u) : NULL;
        ee_goal *gl = pl ? unit_get_goal(u) : NULL;
        if (!pl || (gl && (strcmp(rtti_name(gl), "EEUGBuildRepair@@") || !done || goal_get_building(gl) != done))) continue;   // other work meanwhile
        ivec2 at = g_aw[k].at;
        unsigned land = area_id(unit_get_tile(u), 2), idx = pslot(player_get_index(pl));
        ee_unit *best = NULL;
        int bd = 2 * WN_REACH * WN_REACH + 1;
        FOR_PLAYER_UNITS(w, pl) {
            ee_unit_type *wd = unit_get_type_data(w);
            if ((done && w == done) || !wd || !unit_type_get_is_wall(wd) || unit_type_get_is_guard_tower(wd) || unit_is_built(w) || !unit_alive(w) || !unit_on_map(w)) continue;
            ivec2 q = unit_get_tile(w);
            int d = ivec2_dist2(q, at);
            if (abs(q.x - at.x) > WN_REACH || abs(q.y - at.y) > WN_REACH) continue;
            if (d < bd && (!land || area_id(q, 2) == land || !area_id(q, 2))) { bd = d; best = w; }
        }
        if (!best || raiders_known(pl, unit_get_tile(best), 8)) { g_wall_next_none[idx]++; continue; }
        if (bd_send(pl, u, best)) g_wall_next[idx]++;
    }
    g_aw_n = 0;
}
internal void defence_install(const char *autotest_ini) {
    g_game_walls = g_set_ai[1].game_walls;
    if (!patch_wall_update(hook_wall_update) && g_log) fprintf(g_log, "# defence: the wall manager's update not hooked - the game's walls stay\n");
    g_def_dist = g_set_ai[1].defence_distance;
    g_ring = g_set_ai[1].base_ring;
    if (autotest_ini) g_v_ring = ini_int("autotest", "v_base_ring", -1, autotest_ini);
    if (autotest_ini) g_v_ring_quiet = ini_int("autotest", "v_ring_quiet", -1, autotest_ini);
    g_coast_towers = g_set_ai[1].coast_towers;
    g_site_forts = g_set_ai[1].site_forts;
    g_encl_from = g_set_ai[1].enclose_citizens;
    g_encl_runs = g_set_ai[1].enclose_runs;
    g_encl_flight = g_set_ai[1].enclose_in_flight;
    g_encl_safe = g_set_ai[1].enclose_safe_tiles;
    g_raid_held = g_set_ai[1].raid_held;
    g_militia_share = g_set_ai[1].militia_caught_share;
    g_home_guard = g_set_ai[1].home_guard;
    g_home_share = g_set_ai[1].home_guard_share;
    g_aa_strong = g_set_ai[1].aa_strong;
    if (autotest_ini) g_v_aa_bound = ini_int("autotest", "v_aa_bound", -1, autotest_ini);   // WHAT IT HAS SEEN BOUNDS WHAT IT EXPECTS
    if (autotest_ini) { g_aa_scale = ini_int("autotest", "aa_scale", AAS_SCALE, autotest_ini); g_v_aa_scale = ini_int("autotest", "v_aa_scale", -1, autotest_ini); }   // THE SIZE FOR A THREAT
    if (autotest_ini) { g_aa_mobile = ini_int("autotest", "aa_mobile", g_aa_mobile, autotest_ini); g_v_aa_mobile = ini_int("autotest", "v_aa_mobile", -1, autotest_ini); }   // APART AND ON WHEELS
    g_aa_ahead_b = g_set_ai[1].aa_ahead_buildings;
    BOOL guard = patch_damage_points(damage_points_thunk);
    if (g_log) fprintf(g_log, "# engine guard: damage points %s\n", guard ? "ok" : "FAILED");
    if (g_log) fprintf(g_log, "# defence: distance=%d walls (base_ring)=%d/%d home guard=%d/epoch, %.2f of the military room\n", g_def_dist, g_ring, g_v_ring, g_home_guard, g_home_share);
}

// ANTI-AIR (no switch since 2026-11-27; it was [ai_base] anti_air). The game's unit choice hardly asks for anti-air: the user's planes overran
// both AIs' towns, one asked for an AA tank once in 5 minutes among hundreds of orders, built 2 88mm guns and lost its
// few AA tanks for good. Every 5 s: enemy aircraft it can see within 25 tiles of its drop sites (the most seen in the
// last 5 minutes counts). While there were any: it wants 2 + half their number in anti-air (at most 16), a quarter of
// that (1..4) as AA buildings next to the drop site nearest to where the aircraft were - the rest AA units, the
// newest of its epoch, up to 3 at a time every 15 s; one building at a time in the build queue, a minute apart.
// Orders as the siege's (priority: the stock above the epoch reserve, not the army's account); losses are replaced.
// AHEAD (no switch since 2026-11-27, it was [ai_base] aa_ahead; the playtester: "they only build as reaction? then it's already too late, getting
// them up while the town is actively bombed is nearly impossible"): from World War I, once an enemy is there too, AA
// stands before any aircraft come - an AA building at each of the first aa_ahead_buildings (3) drop sites nearest the
// base point that has none within 7 tiles, and 2 AA units; enemy aircraft seen anywhere count (half of them, they fly
// fast), and the most seen is kept 10 minutes instead of 5. tests/scenarios/bombing.eeai (10 seeds, P3 reactive vs ahead): 25
// aircraft and 4 bombers - workers 36 vs 52, buildings lost 4.3 vs 1.2, losses 25 vs 19; 12 aircraft (they did little
// harm) - workers 65 vs 57: the guns cost a little where the air threat stays small.
internal const struct { enum ut_name type; int epoch; } k_aa_units[] = {
    { UT_AA13_TANK_SKYWATCHER, 13 }, { UT_AA10_STINGER_SOLDIER, 12 }, { UT_AA10_TANK, 10 } };
internal const struct { enum ut_name type; int epoch; } k_aa_bldgs[] = { { UT_B_AA13_MISSILE_TOWER, 13 }, { UT_B_AA10_GUN_88MM, 10 } };
// an aircraft's weight in the threat (STRONG below): in fighters' worth, 1 + attack / 100 (fighters 1.2, the bombers 2-2.8,
// the late fighter-bombers 2.9-3.9), at most 6; an atomic bomber 6; none without an attack (transports, balloons)
internal float aa_weight(ee_unit_type *td) {
    if (!td) return 0;
    if (unit_type_get_family(td) == KIND_ATOMIC_BOMBER) return 6.0f;
    int at = unit_type_get_attack(td);
    if (at <= 0) return 0;
    float w = 1.0f + (float)at / 100.0f;
    return w > 6.0f ? 6.0f : w;
}
internal int aa_named_unit(int t) { for (size_t k = 0; k < sizeof k_aa_units / sizeof *k_aa_units; k++) if (t == g_ut[k_aa_units[k].type]) return 1; return 0; }
internal int aa_named_bldg(int t) { for (size_t k = 0; k < sizeof k_aa_bldgs / sizeof *k_aa_bldgs; k++) if (t == g_ut[k_aa_bldgs[k].type]) return 1; return 0; }
struct aa_raid { ivec2 p; float w; int n; uint32_t t; };   // aircraft over its ground: the drop site nearest them, their weight, how many, last seen
#define AA_RAIDS 8
struct aa_scan { ee_player *pl; int nair, have_u, have_b, nall, nbx, bxy[256][2]; float axs, ays, wair, wall; struct aa_raid rd[AA_RAIDS]; int nrd; };
internal void aa_scan_unit(ee_unit *u, void *ctx) {   // anti_air: own AA, enemy aircraft
    struct aa_scan *a = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    if (!unit_alive(u)) return;
    int fam = unit_type_get_class_id(td), t = unit_type_get_id(td);
    ee_player *o = unit_get_owner(u), *pl = a->pl;
    if (o == pl) {
        for (size_t k = 0; k < sizeof k_aa_units / sizeof *k_aa_units; k++) a->have_u += t == g_ut[k_aa_units[k].type];
        if (g_aa_strong || g_v_aa_strong > 0) {   // STRONG: every type of the families, a data mod's too
            int f = unit_type_get_family(td);
            if (f == KIND_LAND_AA && !aa_named_unit(t)) a->have_u++;
            if (f == KIND_AA_BUILDING && !aa_named_bldg(t)) {
                a->have_b++;
                if (a->nbx < 256) { a->bxy[a->nbx][0] = unit_get_x(u); a->bxy[a->nbx++][1] = unit_get_y(u); }   // LIMIT: more than any player's guns
            }
        }
        for (size_t k = 0; k < sizeof k_aa_bldgs / sizeof *k_aa_bldgs; k++)
            if (t == g_ut[k_aa_bldgs[k].type]) {
                a->have_b++;
                if (a->nbx < 256) { a->bxy[a->nbx][0] = unit_get_x(u); a->bxy[a->nbx++][1] = unit_get_y(u); }   // LIMIT: more than any player's guns
            }
        return;
    }
    if (!is_air_class(fam) || !o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !seen_by(u, pl)) return;
    a->nall++; a->wall += aa_weight(td);
    int x = unit_get_x(u), y = unit_get_y(u);
    ivec2 d;
    if (!nearest_drop(pl, iv2(x, y), 0, &d) || ivec2_dist2(d, iv2(x, y)) > 625) return;
    a->nair++; a->wair += aa_weight(td); a->axs += (float)x; a->ays += (float)y;
    int k = 0;   // APART AND ON WHEELS: which of its places they are over
    while (k < a->nrd && ivec2_dist2(a->rd[k].p, d) > 8 * 8) k++;
    if (k == a->nrd && k < AA_RAIDS) { a->rd[k].p = d; a->rd[k].w = 0; a->rd[k].n = 0; a->nrd++; }
    if (k < a->nrd) { a->rd[k].w += aa_weight(td); a->rd[k].n++; }
}

// STRONG ANTI-AIR ([ai_base] aa_strong, off until measured; [autotest] v_aa_strong; the player, 2026-11-11: "anti aa in
// general is still far too weak ... the game has nuclear bombers, and even normal ones can ruin an economy. right now
// building up air forces is an easy way to outplay the ai, it needs aa units and more static aa, i often place 2x2 aa
// units in a block or line, while the ai occasionally places a single one"). In place of the counts above, every 5 s:
// - THE THREAT, in fighters' worth (aa_weight): the most of the aircraft it saw near its towns and anywhere (kept
//   AAS_KEEP), the air force it expects of its enemies (army_view.c aa_threat_expected: what each fields, and the
//   aircraft among its counters to what it saw of the AI's), and before any is seen AAS_FLOOR - an enemy in World War I
//   or later - or AAS_FLOOR_PORT - an enemy airport it knows: aircraft can come any minute. Until it has seen an
//   aircraft, AAS_AHEAD of that.
// - STATIC AA IN BLOCKS: its places - its Town Centers, Capitols and Settlements first, then its other drop sites, the
//   nearest its base first - each want a block of AA buildings within AAS_R: 2 while the threat is below AAS_BIG, else
//   4 - a 2x2 of the building's footprint where it fits, else a line -, laid out at once as foundations (paid, as the
//   build manager's placing does) with AAS_BUILDERS of its nearest gathering citizens each (bunker.c bk_builders), a
//   block every AAS_EVERY - through the build manager's queue they came too late: in the test 54 queued by minute 27, 1
//   standing, 158 queued to 14 by the end. Its foundations it keeps builders on, each counted for its place, until done
//   or AAS_FOUND_MS. One place per AAS_PER_SITE of the threat (one at least), as many as it has. Places within AAS_R of
//   one already chosen are that one's; each AA building counts for the place nearest it. Without a real threat (the row
//   "air", priority.c) a foundation waits for the rows as a building does (prio_refuses).
// - AA UNITS: 2 + the threat (THE SIZE FOR A THREAT: half of it), no more than a quarter of its unit limit; the newest land AA type the game offers it now
//   (the game's data: family land_aa), up to AAS_TRAIN every 10 s; without a building that makes it (the type's makers
//   in the game's data) one is asked of the build manager first (the test's P3 in World War I wanted 19-22 and had
//   none: no factory for the Flak halftrack).
// The AA building type: the newest of family aa_building the game offers it. "# anti-air: P<n> strong ..." a minute.
// Measured (tests/scenarios/air_war.eeai, air_war_heavy.eeai: Small Islands, P2's growing air force at P3's town, 8 games
// each, off / on): World War I fighter-bombers - citizens killed from the air 7.8 / 8.2, buildings lost 3.9 / 2.6,
// aircraft shot down 30 / 35, workers 138 / 127, 28 AA buildings and 12.5 AA units standing; World War II B-17s, ME262s
// and B-29s - citizens killed from the air 15.8 / 10.2 (se 4.9 / 3.8), units lost 52 / 37, buildings lost 6.5 / 5.0,
// workers 111 / 102. The scripted air forces barely hurt even the AI without it (its citizens grew from 13 to 84 under
// the bombs): no measure yet of what the player's air force does - it picks the economy's targets, pulls planes back,
// masses them. Massed raids as the player flies them (tests/scenarios/air_raid.eeai: 30 B-17s, air_raid_nuclear.eeai: 30
// B-29s, the pipe's airraid - anti-air first, half lost: home and filled up again; 60 min, 8 games each, off / on): B-17s
// citizens killed from the air 67 / 27, buildings lost 36 / 20, but its citizens at the end 19 / 24 and the town dead as
// soon (3 of the 8 on cut short); B-29s 46 / 53, 1 / 3 citizens left - nothing. It trained no AA unit at all: its maker
// waited in the game's build list the whole game (now laid out by itself). With that (4 seeds each): 2 - 6 AA units up
// by the first run, the raid's whole runs at its anti-air, half of them shot down by minute 34 - and the refilled wave
// razed the 8 AA buildings by minute 44, the AA units never trained again: its citizens at minute 30 / 40 / 50 25 / 27
// / 1 against 34 / 29 / 24 off (B-17s), the B-29s' towns dead by minute 30 either way. Static AA and a few AA units
// don't hold a wave that comes back full; off.
#define AAS_KEEP 600000u
#define AAS_FLOOR 3.0f
#define AAS_FLOOR_PORT 6.0f
#define AAS_AHEAD 0.5f   // the threat while no aircraft is seen (expected, floor): this share of it
#define AAS_BIG 8.0f
#define AAS_PER_SITE 6.0f
#define AAS_R 8
#define AAS_R_MAKER 16   // the building that makes its AA units: this far round its base
#define AAS_EVERY 20000u
#define AAS_TRAIN 5
#define AAS_BUILDERS 2
#define AAS_FOUND_MS 300000u
#define AAS_FOUNDS 32
#define AA_STRONG(idx) PV(idx, g_v_aa_strong, g_aa_strong)
// WHAT IT HAS SEEN BOUNDS WHAT IT EXPECTS ([autotest] v_aa_bound = 0: without, for the variant players): the air force
// expected of its enemies counts up to AAS_EXPECT times the most it has seen at once (near its towns, anywhere; before
// any, the floor). The expectation alone ran away: it counts every aircraft seen in the last 10 minutes, the ones shot
// down out of sight among them, fading over 20 more, and half of each enemy's whole army by the counter vote - 4 AIs
// that trained 24 aircraft between them in an hour and never had more than 5 at once expected 70-85 fighters' worth of
// each other from minute 45 (Small Islands from epoch 12, 2026-11-24): at minute 60 an AI stood at 43 AA buildings and
// 29 AA units against a main force of 7, more than half its gold in AA Missile Towers, their builders sent out and
// back every 10 s (attack.c citizens_safety: 45% of all its citizens sent back) - and each one's AA units and ships
// raised what the others expected of it.
#define AAS_EXPECT 2.0f
#define AA_BOUND(idx) PV(idx, g_v_aa_bound, 1)
// THE SIZE FOR A THREAT (AAS_SCALE percent; [autotest] aa_scale, v_aa_scale for the variant players): the blocks and
// the AA units a threat buys, at half of the first measure (the player 2026-11-24: "yes, half it"; 2026-11-20: "half
// of the aa would probably be more than enough for normal games"). With the bound an AI on water still held 21 AA units
// (100 iron each, 2.5 Sentinels) and 24 AA buildings against 8 infantry for 2-5 enemy aircraft at a time, 28% of its
// iron and 18% of its gold. Half against all of it, head-to-head (Small Islands from epoch 12, 10 games): AA buildings
// 34 -> 20, AA units 25 -> 20, gold into buildings 2720 -> 1376, aircraft of its own 2.5 -> 5.5, warships 8.8 -> 12.8,
// the epoch +0.25 (se 0.08), soldiers, kills and losses level; under the massed raid (air_raid.eeai) no difference -
// its 2 AA buildings and 2 AA units of minute 14 stop no wave of 30 either way.
#define AA_SCALE(idx) PV(idx, g_v_aa_scale, g_aa_scale)
// APART AND ON WHEELS (the player 2026-12-19, of the two kinds' numbers - the same damage, 160 and no population against
// 200 and one: "i wonder if the ai should go for mobile units for its devences than? keeping the static one mostly as a
// fallback when the poplimit is low?", then, of 2 static ones at every town: "i would go away from the blocks, it makes
// them a easy target for bombers to take out, they should spread more i think").
// - APART (bit 1): a bomb hurts everything within 1.5 tiles of where it falls, an atomic one within 3.5 (the data's area
//   of effect): the 2x2 was one bomb's. Its guns stand AAS_APART tiles from each other - out of one bomb's reach, in
//   each other's cover (their range 7 and more) -, AAS_APART_MIN where there is no room. A place without any room no
//   longer keeps the next ones from theirs. Airports are places too, like the towns: a player's raid begins there.
// - ON WHEELS (bit 2): 2 guns a place whatever the threat; what a threat of AAS_BIG asked for beyond that is AA units,
//   up to an eighth of its unit limit. What it can't have as units - beyond that eighth, or, with aircraft seen, no
//   building that makes them, no room in its population, food or iron short with wood and gold to spare, or more than
//   those buildings make in about two minutes (AAS_SOON; the first raid games: 38 wanted, one Tank Factory, one unit each
//   45 s) - it lays as guns. The units stand and move in groups: stations.c THE ANTI-AIR'S GROUPS.
// - Guns enough in all, only a place without any gets another (his save zz_air: 29 guns grew to 40 with the threat met).
// MEASURED 2026-12-19 (tests/scenarios/air_raid_weak.eeai: from minute 30 a wave of 30 B-17s at P3's weakest spot, again
// and again; 70 min, 30 games each; before / apart / on wheels / both, the last with whole escorts and steady stations):
// citizens killed from the air 97 (se 5) / 89 / 89 / 75 (6), citizens at minute 45 62 (6) / 64 / 72 / 87 (7), at 68 83 /
// 89 / 80 / 91, buildings and citizens lost worth 8790 / 8350 / 8200 / 7900, towns dead 4 / 2 / 5 / 4; its AA units lost
// worth 1470 / 2040 / 2350 / 2590 - they go where the bombs fall. No raids (air_rich, Continental from World War I, 60
// min, 10 mirrored games, against the same seats with the blocks): soldiers +4.6, losses +7, level. zz_air, 6 games each:
// P2's soldiers killed by aircraft 35 / 33. ON.
#define AAS_APART 5
#define AAS_APART_MIN 3
#define AAS_SOON 3   // ON WHEELS: units one building makes in about two minutes (45 s each)
#define AA_APART(idx) (PV(idx, g_v_aa_mobile, g_aa_mobile) & 1)
#define AA_WHEELS(idx) (PV(idx, g_v_aa_mobile, g_aa_mobile) & 2)
#define AA_RAID_KEEP 45000u   // ... aircraft over a place count this long after the last was seen there
internal struct { struct aa_raid rd[AA_RAIDS]; int n; } g_aa_rd[PLAYER_SLOTS];
internal void aa_raids(unsigned idx, const struct aa_scan *a, uint32_t now) {
    __typeof__(g_aa_rd[0]) *r = &g_aa_rd[idx];
    int n = 0;
    for (int k = 0; k < r->n; k++) if (now >= r->rd[k].t && now - r->rd[k].t <= AA_RAID_KEEP) r->rd[n++] = r->rd[k];
    r->n = n;
    for (int k = 0; k < a->nrd; k++) {
        int j = 0;
        while (j < r->n && ivec2_dist2(r->rd[j].p, a->rd[k].p) > 8 * 8) j++;
        if (j == r->n) { if (j == AA_RAIDS) continue; r->n++; }
        r->rd[j] = a->rd[k]; r->rd[j].t = now;
    }
}
internal float aa_threat_expected(ee_player *pl, unsigned idx, uint32_t now, int *port, float *counters);   // army_view.c
internal struct { float w_near, w_all; int seen_x, seen_y; uint32_t seen_t, near_t, all_t, block_t, train_t, log_t, prod_t, pf_t, pf_b_t; unsigned prods; ee_unit *pf_u; int pf_id; struct { ee_unit *u; int id; uint32_t t, b_t; } fnd[AAS_FOUNDS]; int nf; unsigned blocks, queued, trained, done, gave_up; } g_aas[PLAYER_SLOTS];
// the newest type of family fam the game offers pl now (the strongest of those: hit points x attack); 0 none
internal int aa_type_of(ee_player *pl, int fam, int land_unit) {
    int best = 0, bep = -1; float bs = 0;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    for (int t = 0; tt && t < G_TYPES_N; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || unit_type_get_id(td) != t || unit_type_get_family(td) != fam || unit_type_get_attack(td) <= 0) continue;
        if (land_unit && unit_type_get_class_id(td) != CLS_LAND) continue;
        if (!prio_buildable(pl, t)) continue;
        ee_tech *x = tech_tree_lookup(tt, unit_type_get_tech(td));
        int ep = x ? tech_get_epoch(x) : 0;
        float sc = (float)unit_type_get_hp(td) * (float)unit_type_get_attack(td);
        if (ep > bep || (ep == bep && sc > bs)) { best = t; bep = ep; bs = sc; }
    }
    return best;
}
// a block of n (2 or 4) of type bt at site p: a 2x2 (or 2 side by side) of its footprint, else a line, the nearest spot
// out from p (3 .. rmax tiles); the spots in out, how many (0: none fits)
internal int aa_block_at(ee_player *pl, int bt, ivec2 p, int n, ivec2 *out, int rmax) {
    ee_unit_type *td = type_data(bt);
    int sz = td ? unit_type_get_size(td) : 1;
    if (sz < 1) sz = 1;
    static const int sq[4][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } };
    for (int shape = 0; shape < 3; shape++)   // 0: the square, 1: a line along x, 2: along y
        for (int r = 3; r <= rmax; r++)
            for (int ax = -r; ax <= r; ax++)
                for (int ay = -r; ay <= r; ay++) {
                    if (abs(ax) != r && abs(ay) != r) continue;
                    ivec2 o = iv2(p.x + ax, p.y + ay);
                    if (raiders_near(pl, o, 8)) continue;
                    int ok = 1;
                    for (int k = 0; k < n && ok; k++) {
                        ivec2 q = shape == 0 ? iv2(o.x + sq[k][0] * sz, o.y + sq[k][1] * sz) : shape == 1 ? iv2(o.x + k * sz, o.y) : iv2(o.x, o.y + k * sz);
                        ok = can_place(pl, bt, q);
                        out[k] = q;
                    }
                    if (ok) return n;
                }
    return 0;
}
// APART: the spot within rmax of p for a gun of type bt farthest from the ng at g (10 tiles are as good as more), the
// nearest to p of those; 0: none AAS_APART_MIN from them
internal int aa_apart_at(ee_player *pl, int bt, ivec2 p, const ivec2 *g, int ng, int rmax, ivec2 *out) {
    if (raiders_near(pl, p, 8)) return 0;
    float best = 0;
    int far_ = 0;
    for (int r = 3; r <= rmax; r++)
        for (int ax = -r; ax <= r; ax++)
            for (int ay = -r; ay <= r; ay++) {
                if (abs(ax) != r && abs(ay) != r) continue;
                ivec2 q = iv2(p.x + ax, p.y + ay);
                int d2 = 100;
                for (int k = 0; k < ng; k++) { int dd = ivec2_dist2(g[k], q); if (dd < d2) d2 = dd; }
                if (d2 < AAS_APART_MIN * AAS_APART_MIN) continue;
                int apart = d2 >= AAS_APART * AAS_APART;
                float sc = sqrtf((float)d2) - 0.5f * (float)r + 20.0f;
                if (apart < far_ || (apart == far_ && sc <= best) || !can_place(pl, bt, q)) continue;
                far_ = apart; best = sc; *out = q;
            }
    return best > 0;
}
internal void am_bld(void *um, int type, int *have, int *busy);   // army.c
internal int bk_builders(ee_player *pl, ee_unit *b, int n);            // bunker.c: n builders for b, the nearest gathering citizens
// the building that makes type t (the first building among its tech's makers in the game's data); 0 none
internal int aa_producer(ee_player *pl, int t) {
    ee_unit_type *td = type_data(t);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *x = td && tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    ee_tech_data *d = x ? tech_get_data(x) : NULL;
    int *b = d ? tech_data_get_makers_begin(d) : NULL, *e = d ? tech_data_get_makers_end(d) : NULL;
    for (int *q = b; b && e > b && e - b < 16 && q < e; q++) {
        ee_unit_type *m = type_data(*q);
        int c = m ? unit_type_get_class_id(m) : -1;
        if (class_is_building(c)) return *q;
    }
    return 0;
}
internal int aa_is_town(ee_unit *u) {
    int t = unit_type_id(u);
    return t >= 0 && (t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || t == UT(B_SETTLEMENT));
}
internal void aa_strong(ee_player *pl, unsigned idx, uint32_t now, const struct aa_scan *a, int epoch) {
    idx = pslot(idx);
    __typeof__(g_aas[0]) *z = &g_aas[idx];
    if (now < z->log_t || now < z->block_t || now < z->train_t) memset(z, 0, sizeof *z);   // a new game
    if (a->wair >= z->w_near || now - z->near_t > AAS_KEEP) { z->w_near = a->wair; z->near_t = now ? now : 1; }
    if (a->wall >= z->w_all || now - z->all_t > AAS_KEEP) { z->w_all = a->wall; z->all_t = now ? now : 1; }
    if (a->nair) { z->seen_t = now ? now : 1; z->seen_x = (int)(a->axs / (float)a->nair); z->seen_y = (int)(a->ays / (float)a->nair); }   // where they were near its towns, last (stations.c's anti-air)
    int port = 0, ahead = 0;
    float ex_cn = 0, ex = aa_threat_expected(pl, idx, now, &port, &ex_cn);
    for (int q = 1; q < PLAYER_SLOTS && !ahead; q++) {
        void *o = game_player(q);
        ahead = o && o != pl && is_enemy(pl, o) && current_epoch(o) + 1 >= 10;
    }
    float threat = z->w_near > z->w_all ? z->w_near : z->w_all, ex_all = ex;
    float least = port ? AAS_FLOOR_PORT : ahead ? AAS_FLOOR : 0.0f;
    if (AA_BOUND(idx) && ex > AAS_EXPECT * (threat > least ? threat : least)) ex = AAS_EXPECT * (threat > least ? threat : least);   // WHAT IT HAS SEEN BOUNDS WHAT IT EXPECTS
    if (ex > threat) threat = ex;
    if (least > threat) threat = least;
    // ahead of any aircraft seen, half of it (the player 2026-11-20: "its a bit to agresive, half of the aa would probably
    // be more than enough for normal games" - Continental from World War I, 45 min, 6 games: 5.2 AA buildings and 9.3 AA
    // units per AI with no aircraft seen in any, all of it from the air force expected of its enemies)
    if (z->w_near <= 0 && z->w_all <= 0) {   // plans.c: its plan's anti_air - the share ahead of any aircraft, at most all
        float ah = AAS_AHEAD * plan_f(idx, LN_ANTI_AIR);
        threat *= ah > 1.0f ? 1.0f : ah;
    }
    g_aa_urgent[idx] = 0; memset(g_aa_hold[idx], 0, sizeof g_aa_hold[idx]); g_aa_maker[idx] = 0;
    if (threat <= 0) return;
    // priority.c the row "air": aircraft over its towns, an enemy airport, or its first 2 AA buildings once enemy aircraft
    // are seen anywhere or expected (the test's town had none standing when the first wave came: the farms first; from
    // minute 0 on, before any of that, it cost the economy the army then broke)
    g_aa_urgent[idx] = z->w_near > 0 || least >= AAS_FLOOR_PORT || (a->have_b < 2 && (z->w_all > 0 || ex > 0));
    float sized = threat * (float)AA_SCALE(idx) / 100.0f;   // THE SIZE FOR A THREAT
    int block = sized < AAS_BIG ? 2 : 4;
    int sites = 1 + (int)(sized / AAS_PER_SITE);
    // the places, towns first then the nearest its base; covered: block AA buildings within AAS_R, or a block queued there
    // within the last 2 minutes
    unsigned pi = idx;
    void *cm0 = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm0 ? civ_mgr_get_build_mgr(cm0) : NULL;
    ivec2 base = bm ? build_mgr_get_base(bm) : iv2(0, 0);
    drops_cached(pl);
    int used[64] = { 0 }, covered = 0, want_site = -1, chosen[64], nch = 0, cnt[64] = { 0 };
    struct { ivec2 p; int town; } cand[64];   // its drop sites, with guns APART its Airports too
    int ncand = 0;
    for (int i = 0; i < g_drops[pi].n && i < 64; i++) {
        const struct drop *d = &g_drops[pi].d[i];
        if (d->food) continue;
        ee_unit *du = drop_unit(d);   // the cache's unit only if it still stands (sites.c): not a reused address
        cand[ncand].p = d->p; cand[ncand++].town = du ? aa_is_town(du) : 0;
    }
    if (AA_APART(idx)) {
        FOR_PLAYER_UNITS(u, pl) if (ncand < 64 && unit_type_id(u) == UT(B_AIRPORT) && unit_alive(u) && unit_is_built(u)) { cand[ncand].p = unit_get_tile(u); cand[ncand++].town = 1; }   // LIMIT: places a look, each with its rows below
    }
    // AA units
    int lim = (int)game_unit_limit(pl) / 4, want_u = 2 + (int)(sized + 0.5f);
    if (lim < 4) lim = 4;
    if (want_u > lim) want_u = lim;
    void *um = cm0 ? civ_mgr_get_unit_mgr(cm0) : NULL;
    int ut = aa_type_of(pl, KIND_LAND_AA, 1), prod = ut ? aa_producer(pl, ut) : 0, prod_have = 0, prod_busy = 0;
    if (um && prod) am_bld(um, prod, &prod_have, &prod_busy);
    int bt = aa_type_of(pl, KIND_AA_BUILDING, 0), want_m = want_u, want_b = 0;   // want_m: the units its maker is laid for
    const char *as_guns = NULL;
    if (AA_WHEELS(idx)) {   // ON WHEELS: total = what both kinds came to before, the guns 2 a place, the rest units
        int base_b = 2 * sites, all = base_b + 2 + (int)(sized + 0.5f) + (block - 2) * sites, have_b = a->have_b;   // (its foundations are among them)
        lim = (int)game_unit_limit(pl) / 8;
        if (lim < 4) lim = 4;
        want_u = all - (have_b > base_b ? have_b : base_b);
        if (want_u < 2 + (int)(sized / 2 + 0.5f)) want_u = 2 + (int)(sized / 2 + 0.5f);
        if (want_u > lim) want_u = lim;
        want_m = want_u;
        if (threat > 0 && (z->w_near > 0 || z->w_all > 0) && want_u > a->have_u) {
            int cap = player_get_pop_cap(pl), food_iron = 0, wood_gold = 1;
            if (ut) for (int r = 2; r < 7; r++) if (r != 3 && r != 5) food_iron |= player_get_stock(pl, r) < unit_cost(pl, ut, r);
            for (int r = 2; bt && r < 7; r++) wood_gold &= player_get_stock(pl, r) >= 4 * unit_cost(pl, bt, r);
            as_guns = !ut ? "no unit for it yet" : !prod_have ? "no building that makes them" : cap > 0 && player_population(pl, 1, 0) >= cap - 1 ? "no room in its population" : food_iron && wood_gold ? "food or iron short" : NULL;
            if (as_guns) want_u = a->have_u;
            else if (want_u > a->have_u + AAS_SOON * prod_have) { want_u = a->have_u + AAS_SOON * prod_have; as_guns = "its factories too slow"; }
        }
        want_b = all - want_u;
        if (want_b < base_b) want_b = base_b;
        block = 2;
        if ((want_b + 1) / 2 > sites) sites = (want_b + 1) / 2;
    }
    while (nch < sites && nch < 64) {
        int bi = -1, bd = 0x7FFFFFFF, btown = 0;
        for (int i = 0; i < ncand; i++) {
            if (used[i]) continue;
            int town = cand[i].town, dd = ivec2_dist2(cand[i].p, base);
            if (bi < 0 || town > btown || (town == btown && dd < bd)) { bi = i; bd = dd; btown = town; }
        }
        if (bi < 0) break;
        used[bi] = 1;
        int near_one = 0;
        for (int c = 0; c < nch && !near_one; c++) near_one = ivec2_dist2(cand[chosen[c]].p, cand[bi].p) <= AAS_R * AAS_R;
        if (!near_one) chosen[nch++] = bi;
    }
    if (AA_WHEELS(idx) && nch > 0 && 2 * nch < want_b) { block = (want_b + nch - 1) / nch; if (block > 4) block = 4; }   // fewer places than guns: more at each
    for (int k = 0; k < a->nbx; k++) {   // each AA building for the place nearest it
        int bc = -1, bd = (AAS_R + 3) * (AAS_R + 3) + 1;
        for (int c = 0; c < nch; c++) {
            int dd = ivec2_dist2(cand[chosen[c]].p, iv2(a->bxy[k][0], a->bxy[k][1]));
            if (dd < bd) { bd = dd; bc = c; }
        }
        if (bc >= 0) cnt[bc]++;
    }
    // its foundations going up: builders kept on them, each counted for the place nearest it
    int nf = 0, going = 0;
    for (int k = 0; k < z->nf; k++) {
        ee_unit *f = z->fnd[k].u;
        int live = unit_same(f, z->fnd[k].id) && unit_get_owner(f) == pl;
        if (live && unit_is_built(f)) { z->done++; continue; }   // standing: the scan counts it
        if (!live || now - z->fnd[k].t > AAS_FOUND_MS) { z->gave_up += live; continue; }
        if (!z->fnd[k].b_t || now - z->fnd[k].b_t >= 15000) { z->fnd[k].b_t = now ? now : 1; bk_builders(pl, f, AAS_BUILDERS); }
        int bc = -1, bd = (AAS_R + 3) * (AAS_R + 3) + 1;
        for (int c = 0; c < nch; c++) {
            int dd = ivec2_dist2(cand[chosen[c]].p, unit_get_tile(f));
            if (dd < bd) { bd = dd; bc = c; }
        }
        if (bc >= 0 && !AA_APART(idx)) cnt[bc]++;   // (APART: once - the scan has the foundations too)
        going++;
        z->fnd[nf++] = z->fnd[k];
    }
    z->nf = nf;
    if (AA_WHEELS(idx) && a->have_b >= want_b) block = 1;   // ON WHEELS: guns enough in all - only a place without any gets one
    for (int c = 0; c < nch; c++) {
        int have = cnt[c];
        if (have >= block) covered++;
        else if (want_site < 0) want_site = chosen[c];
    }
    sites = nch;
    if (prod && !prod_have) g_aa_maker[idx] = prod;
    if (g_aa_urgent[idx]) {   // the row "air" holds a round of units and the block still missing
        int nu = want_u - a->have_u > AAS_TRAIN ? AAS_TRAIN : want_u - a->have_u, bt0 = aa_type_of(pl, KIND_AA_BUILDING, 0);
        int nb = want_site >= 0 ? block : 0;
        for (int r = 2; r < 7; r++)
            g_aa_hold[idx][r] = (ut && nu > 0 && prod_have ? nu * unit_cost(pl, ut, r) : 0) + (bt0 ? nb * unit_cost(pl, bt0, r) : 0) +
                                (prod && !prod_have ? unit_cost(pl, prod, r) : 0);
    }
    // nothing makes them: the building first, laid out by itself with builders kept on it (asked of the build manager it
    // never came - the massed raids' 8 games: "makers asked for 0", 0 AA units of up to 77 wanted: the game's list of
    // epoch 10 held the Tank Factory all game, so queued() said yes and the ask never went out; the game's request adds
    // nothing for a type already listed either. Its list works only its front entry each 3 s, one building a round, an
    // entry it can't build now to the back - in ordinary games its entries go up within 1 - 8 minutes)
    ee_unit *pf = unit_same(z->pf_u, z->pf_id) && unit_get_owner(z->pf_u) == pl ? z->pf_u : NULL;
    if (pf && unit_is_built(pf)) pf = NULL, z->pf_u = NULL;   // standing: am_bld counts it
    if (pf && now - z->pf_t > AAS_FOUND_MS) pf = NULL, z->pf_u = NULL, z->gave_up++;
    if (pf && (!z->pf_b_t || now - z->pf_b_t >= 15000)) { z->pf_b_t = now ? now : 1; bk_builders(pl, pf, AAS_BUILDERS + 1); }
    if (!pf) z->pf_u = NULL;
    if (bm && prod && !prod_have && !pf && a->have_u < want_m && prio_buildable(pl, prod) && (!z->prod_t || now - z->prod_t >= AAS_EVERY)) {
        z->prod_t = now ? now : 1;
        int pay = 1;
        for (int r = 2; r < 7; r++) pay &= unit_cost(pl, prod, r) <= player_get_stock(pl, r);
        ivec2 spot[1];
        if (pay && !prio_refuses(pl, prod) && aa_block_at(pl, prod, base, 1, spot, AAS_R_MAKER)) {
            ee_unit *f = lay_foundation(pl, prod, spot[0].x, spot[0].y);
            if (f) {
                z->pf_u = f; z->pf_id = unit_get_serial(f); z->pf_t = now ? now : 1; z->pf_b_t = z->pf_t;
                bk_builders(pl, f, AAS_BUILDERS + 1);
                z->prods++;
                if (g_log) fprintf(g_log, "# anti-air: P%u at %.1f min strong: a type %d laid out at %d,%d to make its AA units (type %d)\n", idx, now / 60000.0, prod, spot[0].x, spot[0].y, ut);
            }
        }
    }
    if (um && ut && a->have_u < want_u && (!z->train_t || now - z->train_t >= 10000)) {
        z->train_t = now ? now : 1;
        int n = want_u - a->have_u > AAS_TRAIN ? AAS_TRAIN : want_u - a->have_u;
        special_want(idx, SP_AA, ut, want_u - a->have_u);   // econ.c SPECIAL ORDERS: saved up for
        int req[4] = { ut, n, 0, 0 };
        unsigned got = 0;
        g_priority_mil = 1;
        hook_train_units(um, req, (uintptr_t)&got);
        g_priority_mil = 0;
        z->trained += got;
    }
    // a block at the first place not covered
    int e = current_epoch(pl);
    if (AA_APART(idx) && bm && bt && want_site >= 0 && e >= 0 && e < 14 && (!z->block_t || now - z->block_t >= AAS_EVERY)) {   // APART: as many as a block would be, each where it stands alone
        z->block_t = now ? now : 1;
        static ivec2 g[256 + AAS_FOUNDS];
        int ng = 0, laid = 0, pay = 1;
        for (int k = 0; k < a->nbx; k++) g[ng++] = iv2(a->bxy[k][0], a->bxy[k][1]);
        for (int c = 0; c < nch && laid < block && pay; c++) {
            ivec2 p = cand[chosen[c]].p, q;
            for (int k = cnt[c]; k < block && laid < block && z->nf < AAS_FOUNDS && ng < (int)(sizeof g / sizeof *g); k++) {
                for (int r = 2; r < 7; r++) pay &= unit_cost(pl, bt, r) <= player_get_stock(pl, r);
                if (!pay || prio_refuses(pl, bt)) { pay = 0; break; }
                if (!aa_apart_at(pl, bt, p, g, ng, AAS_R, &q)) break;
                g[ng++] = q;
                ee_unit *f = lay_foundation(pl, bt, q.x, q.y);
                if (!f) break;
                z->fnd[z->nf].u = f; z->fnd[z->nf].id = unit_get_serial(f); z->fnd[z->nf].t = now ? now : 1; z->fnd[z->nf].b_t = now ? now : 1;
                z->nf++; laid++; z->queued++;
                bk_builders(pl, f, AAS_BUILDERS);
                if (g_log) fprintf(g_log, "# anti-air: P%u at %.1f min strong: a type %d laid out at %d,%d for the place at %d,%d (threat %.1f%s%s)\n",
                                   idx, now / 60000.0, bt, q.x, q.y, p.x, p.y, threat, as_guns ? ", in place of units: " : "", as_guns ? as_guns : "");
            }
        }
        z->blocks += laid > 0;
    } else if (!AA_APART(idx) && bm && bt && want_site >= 0 && e >= 0 && e < 14 && (!z->block_t || now - z->block_t >= AAS_EVERY)) {
        z->block_t = now ? now : 1;
        ivec2 p = cand[want_site].p, spot[4];
        int n = aa_block_at(pl, bt, p, block, spot, AAS_R), laid = 0;
        if (!n && block == 4) n = aa_block_at(pl, bt, p, block = 2, spot, AAS_R);
        for (int k = 0; k < n && z->nf < AAS_FOUNDS; k++) {
            int pay = 1;
            for (int r = 2; r < 7; r++) pay &= unit_cost(pl, bt, r) <= player_get_stock(pl, r);
            if (!pay || prio_refuses(pl, bt)) break;   // the row "air" lets it through under a real threat
            ee_unit *f = lay_foundation(pl, bt, spot[k].x, spot[k].y);
            if (!f) continue;
            z->fnd[z->nf].u = f; z->fnd[z->nf].id = unit_get_serial(f); z->fnd[z->nf].t = now ? now : 1; z->fnd[z->nf].b_t = now ? now : 1;
            z->nf++; laid++;
            bk_builders(pl, f, AAS_BUILDERS);
        }
        n = laid;
        if (n) {
            z->blocks++; z->queued += (unsigned)n;
            if (g_log) fprintf(g_log, "# anti-air: P%u at %.1f min strong: a block of %d type %d laid out at %d,%d for the place at %d,%d (threat %.1f)\n",
                               idx, now / 60000.0, n, bt, spot[0].x, spot[0].y, p.x, p.y, threat);
        }
    }
    if (g_log && g_autotest && (!z->log_t || now - z->log_t >= 60000)) {
        z->log_t = now ? now : 1;
        if (AA_APART(idx) && a->nbx > 1) {   // APART: do they stand so
            int close = 0, built = 0, far2 = 1 << 30;
            for (int i = 0; i < a->nbx; i++)
                for (int j = 0; j < i; j++) {
                    int dd = ivec2_dist2(iv2(a->bxy[i][0], a->bxy[i][1]), iv2(a->bxy[j][0], a->bxy[j][1]));
                    close += dd < AAS_APART * AAS_APART; if (dd < far2) far2 = dd;
                }
            for (int k = 0; k < z->nf; k++) built += unit_is_built(z->fnd[k].u);
            fprintf(g_log, "# anti-air: P%u at %.1f min apart: %d guns (foundations with them, %d going up, %d of those built), the closest two %.1f tiles apart, pairs under %d: %d\n",
                    idx, now / 60000.0, a->nbx, z->nf, built, sqrtf((float)far2), AAS_APART, close);
        }
        fprintf(g_log, "# anti-air: P%u at %.1f min strong: threat %.1f (seen near its towns %.1f, anywhere %.1f, expected %.1f - unbounded %.1f, %.1f of that the aircraft among its enemies' counters -, floor %.0f%s), places covered %d of %d (blocks of %d), AA buildings %d, AA units %d of %d (type %d, made in %d: %d of them); blocks %u (%u foundations: done %u, going up %d, given up %u), units trained %u, makers asked for %u\n",
                idx, now / 60000.0, threat, z->w_near, z->w_all, ex, ex_all, ex_cn, least, port ? ", an enemy airport known" : "", covered, sites, block, a->have_b, a->have_u, want_u, ut, prod, prod_have,
                z->blocks, z->queued, z->done, going, z->gave_up, z->trained, z->prods);
        // where the game's own build lists hold that building (one list per epoch; queued() looks through all 14)
        for (int e2 = 0; bm && prod && !prod_have && e2 < 14 && e2 < epoch_lists(); e2++)
            for (unsigned i = 0, n2 = 0; ; i++) {
                int buf[3], *ent = build_queue_entry(build_mgr_queue_at(bm, e2), i, buf);   // {type, x, y}
                if (!ent) { if (n2) fprintf(g_log, "# anti-air: P%u at %.1f min strong: the game's list of epoch %d (its epoch now %d) holds the type %d, %u of %u entries\n", idx, now / 60000.0, e2 + 1, current_epoch(pl) + 1, prod, n2, i); break; }
                n2 += ent[0] == prod;
            }
    }
    (void)epoch;
}
internal struct { uint32_t last, seen_t, train_t, build_t, all_t, exp_log_t; int air, ax, ay, all; unsigned trained, queued; } g_aa_st[PLAYER_SLOTS];
// BY THE AIR FORCE IT EXPECTS ([ai_base] aa_expected until 2026-11-29: half the aircraft it expects of its enemies
// counted as seen; with the game's computer player off never read - aa_strong returns first -, measured without a
// result: Continental from WWI, 75 min, 10 games, razed +2.5 (se 9.3)): the expected air force only logged (tests)
internal float avx_air_expected(ee_player *pl, unsigned idx, uint32_t now);   // army_view.c
internal void anti_air(ee_player *pl, unsigned idx, uint32_t now) {
    if (!pl) return;
    if (now < g_aa_st[idx].last) memset(&g_aa_st[idx], 0, sizeof g_aa_st[idx]);   // a new game
    if (g_aa_st[idx].last && now - g_aa_st[idx].last < 5000) return;
    g_aa_st[idx].last = now ? now : 1;
    int epoch = current_epoch(pl) + 1;   // tech ids count from 1
    if (epoch < 10) return;
    struct aa_scan a = { 0 };   // each unit once (grid_each): counted by hand per grid cell, an AA building in 2-4 cells
    a.pl = pl;                   // counted 2-4 times - fewer AA units trained, the AA buildings stopped early
    grid_each(aa_scan_unit, &a);
    // the game's computer player off: the counts below queue their AA buildings in the game's build list, which nobody
    // works then (the player's game of 2026-11-19: an 88mm gun queued ahead at minute 70 by both AIs, none ever built, and
    // the entry still there kept every other from being queued) - the strong one lays its own foundations
    if (AA_STRONG(idx) || !GAME_AI(idx)) { aa_raids(pslot(idx), &a, now); aa_strong(pl, idx, now, &a, epoch); return; }
    int nair = a.nair, have_u = a.have_u, have_b = a.have_b, nall = a.nall, nbx = a.nbx;
    int (*bxy)[2] = a.bxy;
    float axs = a.axs, ays = a.ays;
    if (nair) {
        if (nair >= g_aa_st[idx].air || now - g_aa_st[idx].seen_t > 300000) g_aa_st[idx].air = nair;
        g_aa_st[idx].seen_t = now ? now : 1;
        g_aa_st[idx].ax = (int)(axs / (float)nair); g_aa_st[idx].ay = (int)(ays / (float)nair);
    } else if (g_aa_st[idx].seen_t && now - g_aa_st[idx].seen_t > 600000u) g_aa_st[idx].air = 0;
    int ahead = 0, air = g_aa_st[idx].air;
    if (g_log && g_autotest && (!g_aa_st[idx].exp_log_t || now - g_aa_st[idx].exp_log_t >= 60000)) {
        float ex = avx_air_expected(pl, idx, now);
        g_aa_st[idx].exp_log_t = now ? now : 1;
        fprintf(g_log, "# anti-air: P%u at %.1f min: enemy aircraft near its towns %d, anywhere %d, expected %.1f\n", idx, now / 60000.0, air, g_aa_st[idx].all, ex);
    }
    if (nall >= g_aa_st[idx].all || now - g_aa_st[idx].all_t > 600000) { g_aa_st[idx].all = nall; g_aa_st[idx].all_t = now ? now : 1; }
    if (g_aa_st[idx].all / 2 > air) air = g_aa_st[idx].all / 2;
    for (int q = 1; q < PLAYER_SLOTS && !ahead; q++) {
        void *o = game_player(q);   // every player (g_players: the AIs only)
        ahead = o && o != pl && is_enemy(pl, o) && current_epoch(o) + 1 >= 10;
    }
    if (!ahead && !air) return;
    int want = 2 + (air + 1) / 2;
    if (want > 16) want = 16;
    int want_b = air ? 1 + want / 4 : 0;
    if (want_b > 4) want_b = 4;
    // ahead: the drop sites nearest the base point without an AA building within 7 tiles - the first of them gets the
    // next one, as many as aa_ahead_buildings
    ivec2 cover = iv2(0, 0);
    int uncovered = 0;
    if (ahead) {
        unsigned pi = pslot(player_get_index(pl));
        void *cm0 = player_get_civ_mgr(pl);
        ee_build_mgr *bm0 = cm0 ? civ_mgr_get_build_mgr(cm0) : NULL;
        ivec2 base = bm0 ? build_mgr_get_base(bm0) : iv2(0, 0);
        int used[64] = { 0 };
        drops_cached(pl);
        for (int pick = 0; pick < g_aa_ahead_b && pick < g_drops[pi].n; pick++) {
            int bi = -1, bd = 0x7FFFFFFF;
            for (int i = 0; i < g_drops[pi].n && i < 64; i++) {
                const struct drop *d = &g_drops[pi].d[i];
                int dd = ivec2_dist2(d->p, base);
                if (!used[i] && !d->food && dd < bd) { bd = dd; bi = i; }
            }
            if (bi < 0) break;
            used[bi] = 1;
            ivec2 d = g_drops[pi].d[bi].p;
            int covered = 0;
            for (int k = 0; k < nbx && !covered; k++) covered = abs(bxy[k][0] - d.x) <= 7 && abs(bxy[k][1] - d.y) <= 7;
            if (!covered && !uncovered++) cover = d;
        }
        if (have_b + uncovered > want_b) want_b = have_b + uncovered;
        if (want_b > 4 + g_aa_ahead_b) want_b = 4 + g_aa_ahead_b;
        if (want < 2 + want_b) want = 2 + want_b;
    }
    int want_u = want - (have_b < want_b ? have_b : want_b);
    void *cm = player_get_civ_mgr(pl), *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    // AA units
    if (um && have_u < want_u && (!g_aa_st[idx].train_t || now - g_aa_st[idx].train_t >= 15000)) {
        g_aa_st[idx].train_t = now ? now : 1;
        for (size_t k = 0; k < sizeof k_aa_units / sizeof *k_aa_units; k++) {
            if (k_aa_units[k].epoch > epoch || !ut_has(g_ut[k_aa_units[k].type])) continue;
            int n = want_u - have_u > 3 ? 3 : want_u - have_u;
            special_want(idx, SP_AA, g_ut[k_aa_units[k].type], want_u - have_u);   // econ.c SPECIAL ORDERS: saved up for
            int req[4] = { g_ut[k_aa_units[k].type], n, 0, 0 };
            unsigned got = 0;
            g_priority_mil = 1;
            hook_train_units(um, req, (uintptr_t)&got);
            g_priority_mil = 0;
            if (!got) continue;
            g_aa_st[idx].trained += got;
            if (g_log) fprintf(g_log, "# anti-air: P%u at %.1f min trains %u x type %d (enemy aircraft %d, AA units %d of %d, AA buildings %d of %d)\n",
                               idx, now / 60000.0, got, req[0], g_aa_st[idx].air, have_u, want_u, have_b, want_b);
            break;
        }
    }
    // AA buildings: next to the drop site nearest to where the aircraft were
    int queued = 0;
    for (size_t k = 0; bm && k < sizeof k_aa_bldgs / sizeof *k_aa_bldgs; k++) queued |= bq_has(bm, g_ut[k_aa_bldgs[k].type]);
    int e = current_epoch(pl);
    ivec2 d;
    if (uncovered && !g_aa_st[idx].air) d = cover;   // ahead: no aircraft over a drop site yet
    if (bm && !queued && have_b < want_b && e >= 0 && e < 14 && (!g_aa_st[idx].build_t || now - g_aa_st[idx].build_t >= 60000) &&
        ((uncovered && !g_aa_st[idx].air) || nearest_drop(pl, iv2(g_aa_st[idx].ax, g_aa_st[idx].ay), 0, &d))) {
        int bt = 0;
        for (size_t k = 0; k < sizeof k_aa_bldgs / sizeof *k_aa_bldgs && !bt; k++)
            if (k_aa_bldgs[k].epoch <= epoch && ut_has(g_ut[k_aa_bldgs[k].type]) && can_build(pl, g_ut[k_aa_bldgs[k].type]))
                bt = g_ut[k_aa_bldgs[k].type];
        for (int r = 3; bt && r <= 7; r++)
            for (int ax = -r; ax <= r; ax++)
                for (int ay = -r; ay <= r; ay++) {
                    if ((abs(ax) != r && abs(ay) != r) || !can_place(pl, bt, iv2(d.x + ax, d.y + ay)) ||
                        raiders_near(pl, iv2(d.x + ax, d.y + ay), 8)) continue;
                    int entry[3] = { bt, d.x + ax, d.y + ay };
                    build_mgr_queue_add(bm, e, entry);
                    g_aa_st[idx].build_t = now ? now : 1;
                    g_aa_st[idx].queued++;
                    if (g_log) fprintf(g_log, "# anti-air: P%u at %.1f min queues type %d at %d,%d (enemy aircraft %d near %d,%d, %d seen anywhere; AA buildings %d of %d%s)\n",
                                       idx, now / 60000.0, bt, d.x + ax, d.y + ay, g_aa_st[idx].air, g_aa_st[idx].ax, g_aa_st[idx].ay, g_aa_st[idx].all,
                                       have_b, want_b, uncovered && !g_aa_st[idx].air ? ", ahead" : "");
                    goto placed;
                }
        g_aa_st[idx].build_t = now ? now : 1;   // no room: try again in a minute
    }
placed:;
}

// (SHORE GUNS - shore_guns, siege or artillery by each dock enemy warships came near, in a Hospital's reach, and
// shore_walls, wall pieces on the coast before them: gone 2026-11-30, worse in both measurements - Small Islands
// from epoch 5, 10 games each: citizens -9.4 (9.4), units lost +15.9 (17.2); on the own building with the towers row
// soldiers -7.2 (3.3) against -2.2 (4.9) without them - and stations.c COAST BATTERIES posts the siege along the
// coasts; the player: "since it didnt work and is redundandt remove it")

// UPGRADE STRAGGLERS: a researched line upgrade (effect kind 0x13, 0x5BA59D: e.g. 3051 guard tower 47 -> 461)
// converts the player's finished objects of the old type on the spot (0x62F192 cdecl(unit, player index, type data
// 0x9418A0[new type]) - hit points in proportion), and from then on the old type can't be built. Nothing converts what
// is finished later: a tower still a foundation or in the AI's build queue at that moment (the queue names the type:
// 47) was finished as the old type and stayed it (the Khan: 4 Paleo towers beside 4 Copper ones, 3051 researched).
// Every 30 s of game time, at the safe point between simulation steps: per AI and line (guard towers, walls, gates)
// the newest type it can build (0x555710), and every finished object of an older type of that line that it can no
// longer build is converted (still buildable = its upgrade not researched: the Copper tower comes with its own tech,
// the conversion of the old ones is the paid upgrade - paid_upgrades).
#define UPG_N 8
internal const enum ut_name k_upg_names[3][UPG_N] = {
    { UT_TOWER_LINE },        // guard towers Paleo..Digital, Space (Art of Conquest)
    { UT_WALL_LINE, UT_N },   // walls Copper..Digital, Space
    { UT_GATE_LINE, UT_N },   // gates Copper..Digital, Space
};
#define UPG(l, i) (k_upg_names[l][i] == UT_N ? -1 : g_ut[k_upg_names[l][i]])   // the type, -1 past the line's end
internal struct { ee_player *pl; int best[3]; uint8_t avail[3][UPG_N]; ee_unit *u[64]; int to[64], n; } g_upg;
internal void upg_scan(ee_unit *u, void *ctx) {
    (void)ctx;
    if (g_upg.n >= 64 || unit_get_owner(u) != g_upg.pl || !unit_alive(u)) return;
    ee_unit_type *td = unit_get_type_data(u); ee_unit *st = unit_get_physics(u);
    if (!td || !unit_is_built(u)) return;   // finished only
    if (((int)unit_get_list_node(u)) && ((int)unit_get_chain(st))) return;  // the effect's own condition (0x5BA645)
    int t = unit_type_get_id(td);
    for (int l = 0; l < 3; l++)
        for (int i = 0; i < UPG_N && UPG(l, i) >= 0; i++)
            if (UPG(l, i) == t && i < g_upg.best[l] && !g_upg.avail[l][i]) {
                g_upg.u[g_upg.n] = u;
                g_upg.to[g_upg.n++] = UPG(l, g_upg.best[l]);
                return;
            }
}
internal unsigned g_upg_done[PLAYER_SLOTS];
internal void upgrade_stragglers(void) {   // the safe point (control.c hook_sim_receive)
    static uint32_t last;
    uint32_t now = game_time();
    if (!now || (last && now >= last && now - last < 30000)) return;
    last = now;
    for (int p = 1; p < PLAYER_SLOTS; p++) {
        ee_player *pl = g_players[p];
        if (!pl || player_get_out(pl) || is_vanilla(pl)) continue;
        int any = 0;
        for (int l = 0; l < 3; l++) {
            g_upg.best[l] = -1;
            for (int i = 0; i < UPG_N; i++) {
                g_upg.avail[l][i] = UPG(l, i) >= 0 &&
                    can_build(pl, UPG(l, i));
                if (g_upg.avail[l][i]) g_upg.best[l] = i;
            }
            any |= g_upg.best[l] > 0;
        }
        if (!any) continue;
        g_upg.pl = pl;
        g_upg.n = 0;
        grid_each(upg_scan, NULL);   // collected first: the conversion replaces the object
        int pi = player_get_index(pl);
        for (int k = 0; k < g_upg.n; k++) {
            ee_unit_type *ntd = type_data(g_upg.to[k]);
            if (!ntd) continue;
            int from = unit_type_id(g_upg.u[k]), x = unit_get_x(g_upg.u[k]), y = unit_get_y(g_upg.u[k]);
            unit_convert(g_upg.u[k], pi, ntd);
            if (g_unit_converted) g_unit_converted(g_upg.to[k], x, y);
            g_upg_done[p]++;
            if (g_log) fprintf(g_log, "# upgrades: P%d at %.1f min: %d at %d,%d left behind by its upgrade - now %d\n", p,
                               now / 60000.0, from, x, y, g_upg.to[k]);
        }
    }
}

// The AI's build queue names types: an entry queued before its line's upgrade (the defence planner's "tower 47" in
// the Stone Age) was laid out afterwards as the old type, which the upgrade then never converts - a player's build
// menu only offers the new one. hook_place (econ.c) asks here: a tower, wall or gate type the AI can no longer
// build becomes the newest one of its line it can.
internal int upgraded_type(ee_player *pl, int type) {
    if (!pl) return type;
    for (int l = 0; l < 3; l++)
        for (int i = 0; i < UPG_N && UPG(l, i) >= 0; i++) {
            if (UPG(l, i) != type) continue;
            if (can_build(pl, type)) return type;
            for (int j = UPG_N - 1; j > i; j--)
                if (UPG(l, j) >= 0 && can_build(pl, UPG(l, j))) {
                    if (g_log) fprintf(g_log, "# upgrades: P%d places %d instead of %d (upgraded since it was queued)\n",
                                       player_get_index(pl), UPG(l, j), type);
                    return UPG(l, j);
                }
            return type;
        }
    return type;
}

// a new game (the game start hook): plans, scans and musters of the last game (its players, groups and
// times; a muster still on sent the citizens to the old rally point)
internal void defence_new_game(void) {
    g_inland.map = NULL;   // INLAND WATER: the next game's map may sit at the same address
    memset(g_wall_next, 0, sizeof g_wall_next); memset(g_wall_next_none, 0, sizeof g_wall_next_none); g_aw_n = 0;
    memset(g_plan, 0, sizeof g_plan);
    list_free(g_scan.tx); list_free(g_scan.ty);
    memset(&g_scan, 0, sizeof g_scan);
    memset(g_def_towers, 0, sizeof g_def_towers);
    memset(g_csiege_orders, 0, sizeof g_csiege_orders);
    memset(g_csiege_skipped, 0, sizeof g_csiege_skipped);
    memset(g_militia_caught, 0, sizeof g_militia_caught);
    memset(g_militia_orders, 0, sizeof g_militia_orders);
    memset(g_militia_covered, 0, sizeof g_militia_covered);
    memset(g_militia_out, 0, sizeof g_militia_out);
    memset(g_home_trained, 0, sizeof g_home_trained);
    memset(g_mus, 0, sizeof g_mus);
    memset(g_aa_st, 0, sizeof g_aa_st);
    memset(g_upg_done, 0, sizeof g_upg_done);
}
