// FRONTS: where an AI's land meets land the enemy can walk over, and how much each stretch matters - the ground for
// standing front armies (the player 2026-10-31: "1 or 2 front armies, they hold the front, push in, retreat into
// fortified positions when losing; smaller defence forces in the backland" - and "it depends a lot on the map: in
// middle ocean two armies for both ends of my reach, on flatland more to spread over my whole open border, with
// concentrations only where I want to attack or fear a concentrated enemy push"). No count of armies is set: the
// border found here decides - water, cliffs and the map's edge are no border, so the terrain makes the fronts.
// Every 10 s per AI, the map in FR_CELL-tile cells (land: FR_CELL of its tiles walkable - a strip across it, so a
// one-tile ford of shallow water counts (the player: "1 tile deep water is walkable") - inside the map's diamond: a
// citizen may stand on the tile's terrain kind, as the route planner tests; the AI areas' ids mark a coastal area both
// sea and land; the terrain doesn't change, so the cells are looked at once a game):
//   its territory - land cells within FR_TERR cells of its buildings, along land (not over water);
//   the enemy's - the same round the enemy buildings it knows (intel, honest);
//   border - a cell of its territory beside a land cell that isn't, in the walking region (game/reachmap.c) of an
//            enemy building it knows (the enemy can walk there), or beside the enemy's territory;
//   fronts - border cells within 2 cells of each other, joined, a long one split in sections of FR_SECTION cells
//            (fronts_look); each one's width (cells), middle, threat (the enemy
//            buildings and soldiers it knows within FR_REACH tiles beyond, by strength), value (its own buildings
//            within FR_REACH tiles behind) and weight = width x (1 + threat) x (1 + value) / 4, its share of the
//            weights its share of the army to be.
// Nothing moves yet: logged ("# fronts:", every 5 minutes in tests) and drawn on the overlay's "fronts" layer (its
// territory faint, the border strong, each front's middle a circle by its weight). ai_base fronts_log (tests).
#define FR_CELL 8
#define FR_SIDE 128              // a 1024-tile map; a bigger one folds its far cells onto the edge
#define FR_TERR 3                // territory: 3 cells (24 tiles) round its buildings
#define FR_REACH 48
#define FR_MAX 32
#define FR_SECTION 12            // a front at most ~12 cells (96 tiles) of border; a longer border is split
struct front_st { ivec2 c; int width, threat, value; float weight, share; };
internal struct fronts_st { uint32_t t, log_t; int n; struct front_st f[FR_MAX]; int border, terr; } g_fronts[PLAYER_SLOTS];
internal uint8_t g_fr_land[FR_SIDE * FR_SIDE], g_fr_own[FR_SIDE * FR_SIDE], g_fr_foe[FR_SIDE * FR_SIDE];   // per look (sim thread)
internal short g_fr_q[FR_SIDE * FR_SIDE * 2];
internal unsigned g_fr_area[FR_SIDE * FR_SIDE];   // per cell: its walking region for this player + 1 (0 none)
internal int g_fr_node[FR_SIDE * FR_SIDE];        // per cell: the reach map node of its first walkable tile
internal int g_fr_lab[FR_SIDE * FR_SIDE];
internal ee_map *g_fr_land_map;   // the map g_fr_land was made for
internal int g_fr_land_size;
internal uint32_t g_fr_land_built;   // the reach map's build g_fr_land was made from
internal int fr_tile_land(ee_map *map, int size, int x, int y) { (void)map; (void)size; return rm_node(x, y) >= 0; }   // game/reachmap.c
internal int fr_building(ee_unit_type *td) {
    int fam = unit_type_get_class_id(td);   // the class (attack.c), not the family field
    return class_is_building(fam) || is_tower_type(unit_type_get_id(td));
}
// an enemy building an attack goes at: a building, a fortress, a tower - no wall piece, and no gate either (the player
// 2026-11-17, after gates had been made targets the day before: "dosnt work since gates arent attacked by units
// automaticly (good, it would bind them for to long) ... ignored like other walls, but siege shoulkd take intrest in
// them and attack them directly" - stations.c SIEGE AT THE GATES)
internal int fr_target(ee_unit_type *td) {
    return fr_building(td) && !is_wall(unit_type_get_id(td));
}
// territory: distance in cells from the seeds marked 1 in m, along land, up to FR_TERR (m: 0 none, else 1 + distance)
internal void fr_spread(uint8_t *m, int side) {
    int h = 0, t = 0;
    for (int i = 0; i < side * side; i++) if (m[i] == 1) { g_fr_q[t++] = (short)(i % side); g_fr_q[t++] = (short)(i / side); }
    while (h < t) {
        int x = g_fr_q[h++], y = g_fr_q[h++], d = m[y * side + x];
        if (d > FR_TERR) continue;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int nx = x + dx, ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= side || ny >= side) continue;
                int j = ny * side + nx;
                if (m[j] || !g_fr_land[j] || (g_fr_area[y * side + x] && g_fr_area[j] != g_fr_area[y * side + x]) || t + 2 > (int)(sizeof g_fr_q / sizeof *g_fr_q)) continue;   // along land a unit walks
                m[j] = (uint8_t)(d + 1);
                g_fr_q[t++] = (short)nx; g_fr_q[t++] = (short)ny;
            }
    }
}
internal void fronts_look(ee_player *pl, unsigned idx, uint32_t now) {
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, side = (size + FR_CELL - 1) / FR_CELL;
    if (side <= 0) return;
    if (side > FR_SIDE) side = FR_SIDE;
    struct fronts_st *s = &g_fronts[idx];
    int n = side * side;
    rm_ready();
    if (g_fr_land_map != map || g_fr_land_size != size || g_fr_land_built != g_reach.version) {   // the cells' land, with each change of the reach map
        g_fr_land_map = map; g_fr_land_size = size; g_fr_land_built = g_reach.version;
        for (int i = 0; i < n; i++) {
            int x0 = (i % side) * FR_CELL, y0 = (i / side) * FR_CELL, land = 0;
            ivec2 first = iv2(-1, -1);
            for (int y = y0; y < y0 + FR_CELL; y++)
                for (int x = x0; x < x0 + FR_CELL; x++)
                    if (fr_tile_land(map, size, x, y)) { if (!land++) first = iv2(x, y); }
            g_fr_land[i] = land >= FR_CELL;
            g_fr_node[i] = g_fr_land[i] ? rm_node(first.x, first.y) : -1;
        }
    }
    int pidx = player_get_index(pl);
    for (int i = 0; i < n; i++) g_fr_area[i] = (unsigned)(rm_node_region_of(pidx, g_fr_node[i]) + 1);   // its walking region for this player (gates open to it), 0 none
    memset(g_fr_own, 0, (size_t)n); memset(g_fr_foe, 0, (size_t)n);
    #define FR_IDX(p) ((((p).y / FR_CELL) < side ? (p).y / FR_CELL : side - 1) * side + (((p).x / FR_CELL) < side ? (p).x / FR_CELL : side - 1))
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // its buildings
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !fr_building(it.td)) continue;
        int i = FR_IDX(unit_get_tile(u));
        g_fr_own[i] = 1;   // a cell of buildings may have no walkable tiles left: a seed all the same
    }
    static unsigned foe_area[64];
    int nfa = 0;
    struct intel *in = &g_intel[idx];
    for (int k = 0; k < in->n; k++) {   // the enemy buildings it knows
        struct intel_rec *r = &in->r[k];
        ee_player *o = r->owner > 0 && r->owner < PLAYER_SLOTS ? player_at(r->owner) : NULL;
        if (r->kind != 0 || !o || !is_enemy(pl, o) || r->x < 0 || r->y < 0) continue;
        int i = FR_IDX(iv2(r->x, r->y));
        if (g_fr_land[i]) g_fr_foe[i] = 1;
        unsigned a = (unsigned)(rm_region_of(pidx, r->x, r->y) + 1);
        int seen = 0;
        for (int j = 0; j < nfa; j++) seen |= foe_area[j] == a;
        if (!seen && a && nfa < 64) foe_area[nfa++] = a;
    }
    fr_spread(g_fr_own, side);
    fr_spread(g_fr_foe, side);
    // border cells: labelled 0 not, -1 border (to be joined)
    int border = 0, terr = 0;
    for (int i = 0; i < n; i++) {
        g_fr_lab[i] = 0;
        if (!g_fr_own[i]) continue;
        terr++;
        int x = i % side, y = i / side, b = 0;
        for (int dy = -1; dy <= 1 && !b; dy++)
            for (int dx = -1; dx <= 1 && !b; dx++) {
                int nx = x + dx, ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= side || ny >= side) continue;
                int j = ny * side + nx;
                if (!g_fr_land[j]) continue;
                if (g_fr_foe[j]) { b = 1; break; }
                if (g_fr_own[j]) continue;
                for (int a = 0; a < nfa && !b; a++) b = g_fr_area[j] == foe_area[a];
            }
        if (b) { g_fr_lab[i] = -1; border++; }
    }
    // fronts: border cells within 2 cells of each other
    s->n = 0;
    struct front_st f[FR_MAX];
    int nf = 0;
    for (int i = 0; i < n; i++) {
        if (g_fr_lab[i] != -1) continue;
        int lab = nf < FR_MAX ? nf + 1 : FR_MAX, h = 0, t = 0, cnt = 0, sx = 0, sy = 0;
        g_fr_lab[i] = lab;
        g_fr_q[t++] = (short)(i % side); g_fr_q[t++] = (short)(i / side);
        while (h < t) {
            int x = g_fr_q[h++], y = g_fr_q[h++];
            cnt++; sx += x; sy += y;
            for (int dy = -2; dy <= 2; dy++)
                for (int dx = -2; dx <= 2; dx++) {
                    int nx = x + dx, ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= side || ny >= side) continue;
                    int j = ny * side + nx;
                    if (g_fr_lab[j] != -1 || t + 2 > (int)(sizeof g_fr_q / sizeof *g_fr_q)) continue;
                    g_fr_lab[j] = lab;
                    g_fr_q[t++] = (short)nx; g_fr_q[t++] = (short)ny;
                }
        }
        (void)sx; (void)sy;
        // a long border in sections of about FR_SECTION cells (an open border on flatland: several fronts, the weight
        // where the enemy stands): seeds spread along it - the cell farthest from the seeds so far - each cell to its
        // nearest seed, the seeds moved to their sections' middles once
        int k = (cnt + FR_SECTION - 1) / FR_SECTION;
        if (k > FR_MAX - nf) k = FR_MAX - nf;
        if (k <= 0) continue;   // more fronts than kept: logged as border cells only
        static ivec2 seed[FR_MAX];
        static int sec_n[FR_MAX], sec_x[FR_MAX], sec_y[FR_MAX];
        seed[0] = iv2(g_fr_q[0], g_fr_q[1]);
        for (int j = 1; j < k; j++) {
            int most = -1, bi = 0;
            for (int q = 0; q < t; q += 2) {
                int d = 0x7FFFFFFF;
                for (int m = 0; m < j; m++) { int e = ivec2_dist2(iv2(g_fr_q[q], g_fr_q[q + 1]), seed[m]); if (e < d) d = e; }
                if (d > most) { most = d; bi = q; }
            }
            seed[j] = iv2(g_fr_q[bi], g_fr_q[bi + 1]);
        }
        for (int pass = 0; pass < 2; pass++) {
            memset(sec_n, 0, sizeof sec_n); memset(sec_x, 0, sizeof sec_x); memset(sec_y, 0, sizeof sec_y);
            for (int q = 0; q < t; q += 2) {
                ivec2 c = iv2(g_fr_q[q], g_fr_q[q + 1]);
                int bm = 0, bd = 0x7FFFFFFF;
                for (int m = 0; m < k; m++) { int e = ivec2_dist2(c, seed[m]); if (e < bd) { bd = e; bm = m; } }
                sec_n[bm]++; sec_x[bm] += c.x; sec_y[bm] += c.y;
            }
            for (int m = 0; m < k; m++) if (sec_n[m]) seed[m] = iv2(sec_x[m] / sec_n[m], sec_y[m] / sec_n[m]);
        }
        for (int m = 0; m < k; m++) {
            if (!sec_n[m]) continue;
            struct front_st *fr = &f[nf++];
            memset(fr, 0, sizeof *fr);
            fr->width = sec_n[m];
            fr->c = iv2(sec_x[m] * FR_CELL / sec_n[m] + FR_CELL / 2, sec_y[m] * FR_CELL / sec_n[m] + FR_CELL / 2);
        }
    }
    // threat beyond and value behind each front
    for (int k = 0; k < in->n; k++) {
        struct intel_rec *r = &in->r[k];
        ee_player *o = r->owner > 0 && r->owner < PLAYER_SLOTS ? player_at(r->owner) : NULL;
        if (!o || !is_enemy(pl, o) || (r->kind != 0 && r->kind != 1)) continue;
        for (int j = 0; j < nf; j++)
            if (ivec2_dist2(f[j].c, iv2(r->x, r->y)) <= FR_REACH * FR_REACH) f[j].threat += r->kind == 1 ? 2 : 1;   // a soldier counts twice a building
    }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && nf; ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !fr_building(it.td)) continue;
        for (int j = 0; j < nf; j++) if (ivec2_dist2(f[j].c, unit_get_tile(u)) <= FR_REACH * FR_REACH) f[j].value++;
    }
    float total = 0;
    for (int j = 0; j < nf; j++) {
        f[j].weight = (float)f[j].width * (1.0f + (float)f[j].threat) * (1.0f + (float)f[j].value) / 4.0f;
        total += f[j].weight;
    }
    for (int j = 0; j < nf; j++) f[j].share = total > 0 ? f[j].weight / total : 0;
    memcpy(s->f, f, (size_t)nf * sizeof *f);
    s->n = nf; s->border = border; s->terr = terr;
    // the overlay
    static int layer = -2;
    if (layer == -2) layer = overlay_layer("fronts");
    if (overlay_on(layer)) {
        overlay_begin(layer, idx, now, 30000);
        for (int i = 0; i < n; i++) {
            if (!g_fr_own[i]) continue;
            int x0 = (i % side) * FR_CELL, y0 = (i / side) * FR_CELL;
            for (int y = 0; y < FR_CELL; y += g_fr_lab[i] ? 1 : FR_CELL / 2)
                overlay_tiles(iv2(x0, y0 + y), FR_CELL, overlay_player_argb((int)idx, g_fr_lab[i] ? 120 : 16));
        }
        for (int j = 0; j < nf; j++)
            overlay_circle(v2((float)f[j].c.x, (float)f[j].c.y), 4.0f + 20.0f * f[j].share, overlay_player_argb((int)idx, 220), 0.5f);
        overlay_end();
    }
    if (g_log && g_set.fronts_log && (!s->log_t || now < s->log_t || now - s->log_t >= 300000)) {
        s->log_t = now ? now : 1;
        os_lock_enter(&g_lock);
        int nl = 0, ns = 0;
        for (int i = 0; i < n; i++) { nl += g_fr_land[i]; ns += g_fr_own[i] == 1; }
        fprintf(g_log, "# fronts: P%u at %.1f min: map %d cells (%d land), its buildings in %d, territory %d cells, border %d, %d fronts", idx, now / 60000.0, n, nl, ns, terr, border, nf);
        for (int j = 0; j < nf; j++)
            fprintf(g_log, " | %d,%d width %d threat %d value %d share %.0f%%", f[j].c.x, f[j].c.y, f[j].width, f[j].threat, f[j].value, 100 * f[j].share);
        fputc('\n', g_log);
        os_lock_leave(&g_lock);
    }
    #undef FR_IDX
}
// THE FRONT STATIONS: every 10 s its armies' places - the heaviest front, and a second one weighing at least FA_SECOND
// of the heaviest; each station its own tower nearest the front's middle (within FR_REACH; none: its building nearest),
// FA_BEHIND tiles back towards its base (fronts_station: armies.c's force waits there). (THE FRONT ARMY - front_army,
// its idle soldiers walked to the stations in groups of 5, and stage.c's stage put at one: gone 2026-11-30, measured
// level four times since 2026-10-31 - last Continental from epoch 5, 4 AIs, 60 min, 10 games: soldiers +2.7 (4.7),
// units lost -1.8 (12.6), citizens +8.7 (12.3) - where the soldiers wait between attacks mattered little.)
#define FA_SECOND 0.5f
#define FA_BEHIND 4
#define FA_NEAR 10
#define FA_ARMIES 2
internal struct fa_st {
    int n; ivec2 at[FA_ARMIES]; float share[FA_ARMIES]; int have[FA_ARMIES];
} g_fa[PLAYER_SLOTS];
// the armies' stations: every look
internal void fa_stations(ee_player *pl, unsigned idx) {
    struct fronts_st *s = &g_fronts[idx];
    struct fa_st *a = &g_fa[idx];
    ivec2 base;
    a->n = 0;
    if (!s->n || !ms_base(pl, &base)) return;
    int pick[FA_ARMIES], np = 0;   // the heaviest front, a second one heavy enough
    for (int k = 0; k < FA_ARMIES; k++) {
        int best = -1;
        for (int j = 0; j < s->n; j++) {
            int used = 0;
            for (int q = 0; q < np; q++) used |= pick[q] == j;
            if (!used && (best < 0 || s->f[j].weight > s->f[best].weight)) best = j;
        }
        if (best < 0 || (np && s->f[best].weight < FA_SECOND * s->f[pick[0]].weight)) break;
        pick[np++] = best;
    }
    for (int k = 0; k < np; k++) {   // each army's station: its tower nearest the front (else its building nearest), a bit back
        struct front_st *f = &s->f[pick[k]];
        ee_unit *tower = NULL, *bld = NULL;
        int td2 = FR_REACH * FR_REACH + 1, bd2 = FR_REACH * FR_REACH + 1;
        for (struct grid_it it = grid_it_box(f->c.x, f->c.y, FR_REACH, 1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !fr_building(it.td)) continue;
            int d2 = ivec2_dist2(unit_get_tile(u), f->c);
            if (is_tower_type(unit_type_get_id(it.td)) && d2 < td2) { td2 = d2; tower = u; }
            if (d2 < bd2) { bd2 = d2; bld = u; }
        }
        ee_unit *anchor = tower ? tower : bld;
        if (!anchor) continue;
        ivec2 t = unit_get_tile(anchor);
        float ex = (float)(base.x - t.x), ey = (float)(base.y - t.y), el = sqrtf(ex * ex + ey * ey);
        ivec2 at = el >= 1 ? iv2(t.x + (int)((float)FA_BEHIND * ex / el), t.y + (int)((float)FA_BEHIND * ey / el)) : t;
        int same = -1;
        for (int q = 0; q < a->n && same < 0; q++) if (ivec2_dist2(a->at[q], at) <= 4 * FA_NEAR * FA_NEAR) same = q;
        if (same >= 0) { a->share[same] += f->weight; continue; }   // one front for two sections that close
        a->at[a->n] = at; a->share[a->n] = f->weight; a->have[a->n] = 0; a->n++;
    }
    float wsum = 0;
    for (int k = 0; k < a->n; k++) wsum += a->share[k];
    for (int k = 0; k < a->n; k++) a->share[k] = wsum > 0 ? a->share[k] / wsum : 1.0f / (float)a->n;
}
// bunker.c: station k of AI idx (0: none)
internal int fronts_station(unsigned idx, int k, ivec2 *at) {
    struct fa_st *a = &g_fa[pslot(idx)];
    if (k < 0 || k >= a->n) return 0;
    *at = a->at[k];
    return 1;
}
internal void fronts_tick(ee_player *pl, unsigned idx, uint32_t now) {
    struct fronts_st *s = &g_fronts[idx];
    if (now < s->t) { memset(s, 0, sizeof *s); memset(&g_fa[idx], 0, sizeof g_fa[idx]); }   // a new game
    if (s->t && now - s->t < 10000) return;
    s->t = now ? now : 1;
    fronts_look(pl, idx, now);
    fa_stations(pl, idx);
}
internal void fronts_new_game(void) { rm_new_game(); memset(g_fronts, 0, sizeof g_fronts); memset(g_fa, 0, sizeof g_fa); memset(g_fr_land, 0, sizeof g_fr_land); g_fr_land_map = NULL; }
