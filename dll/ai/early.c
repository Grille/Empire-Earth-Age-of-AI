// EARLY GAME: the playtester's opening (docs/economy.md). Included by eeaimod.c after bunker.c.
// Against the base game's AI (hard, cheating) the mod's AI won 0 of 158: on Continental it trained no soldier until
// minute ~22, 1-6 Clubmen and Rock Throwers killed 39-48 of its citizens at the town, its citizens were sent against
// them as militia 40-63 times a game and lost, and its towers were queued but stood unfinished. The playtester:
// "I don't train military in the first epoch and rely on towers and citizens, but I go heavy on bowmen/rock slingers
// from the second epoch on. My first-age tactic is getting towers up and baiting enemy troops under the towers with my
// citizens - it needs active management."
//
// TOWERS FIRST ([ai_base] early_towers (gone 2026-11-27: always on)): in the first two epochs the town's first EARLY_CORE towers stand by the Town
// Center (the base the AI plans around), EARLY_DIST tiles out - one towards the front (the defence layout's direction:
// the nearest enemy seen, else the map centre), one on the side where the citizens work - so the town and the berries
// beside it are covered (the defence layout put the game's first requests 10 tiles out, at the front). The game's own
// tower requests take these spots first (defence_spot); missing ones are queued by the mod every 10 s while stone
// allows. Every 10 s each unfinished tower within 20 tiles of the base gets 2 builders (bk_builders: the nearest
// gatherers) unless enemy soldiers stand within 8 tiles. Before farms the worker plan asks for the missing towers'
// stone (econ_targets).
// THE BAIT ([ai_base] tower_bait (gone 2026-11-27: always on)): up to the Bronze Age, every 2 s - a citizen with an enemy soldier within 5 tiles (or one
// attacking it) and outside its own towers' reach walks to the nearest finished tower (or other own building that
// shoots: its range, defence_stats) within 25 tiles, to the spot 1.5 tiles behind it from the enemy: the raiders that
// follow come under the tower. Once it is there the order ends and the assignment sends it back to work (the searches
// refuse raided sites - sites.c - so work elsewhere until the raiders are gone). Citizens the militia sent at the enemy
// are left alone.
// The militia (early_militia) and the economy (copper_plan=next_epoch): econ.c train_budget / econ_targets, defence.c
// militia_answer (the first army, early_army - none in the first epoch, then food-free ranged soldiers and an Archery
// Range asked of the game's build list: gone 2026-11-30, measured level with the game's computer player off).
#define EARLY_CORE 2
#define EARLY_DIST 4
internal struct early_st {
    uint32_t tower_t, bait_t, log_t;
    struct { int x, y; uint32_t t; } pend[EARLY_CORE];   // core spots handed out recently (the foundation may not show yet)
    unsigned queued, placed, builders, baits;
    float range;   // the first tower type's range (log)
} g_early[PLAYER_SLOTS];

internal void early_new_game(void) {
    memset(g_early, 0, sizeof g_early);
    memset(g_early_mil_refused, 0, sizeof g_early_mil_refused);
}

internal int early_tower_type(ee_player *pl) { return tower_newest(pl); }   // the best tower it can build now (as defence_tick)
internal int early_base(ee_player *pl, int *bx, int *by) {
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!build_mgr_has_base(bm)) return 0;
    *bx = build_mgr_get_base_x(bm); *by = build_mgr_get_base_y(bm);
    return 1;
}
// own towers within r of x, y: finished / all (foundations too)
internal void early_towers_at(ee_player *pl, int x, int y, int r, int *fin, int *all) {
    *fin = *all = 0;
    for (struct grid_it it = grid_it_box(x, y, r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_owner(u) != pl || !unit_alive(u) || !is_tower_type(unit_type_get_id(td))) continue;
        if (abs(unit_get_x(u) - x) > r || abs(unit_get_y(u) - y) > r) continue;
        (*all)++;
        *fin += unit_is_built(u);
    }
}
internal int early_core_on(ee_player *pl) {
    return current_epoch(pl) <= 1 && !is_vanilla(pl);
}
// core slot k: towards the front (0), on the citizens' side across it (1)
internal void early_slot(ee_player *pl, unsigned idx, int bx, int by, int k, int *x, int *y) {
    uint32_t now = game_time();
    def_refresh(pl, idx, now);
    struct def_plan *p = &g_plan[idx];
    float dx, dy;
    if (p->nf) { dx = p->f[0].dx; dy = p->f[0].dy; }
    else {
        ee_map *map = game_map();
        int n = map ? (int)map_get_size(map) : 0;
        dx = (float)(n / 2 - bx); dy = (float)(n / 2 - by);
        float l = sqrtf(dx * dx + dy * dy);
        if (l < 1) { dx = 1; dy = 0; } else { dx /= l; dy /= l; }
    }
    if (k == 1) {   // across the front, on the side of the citizens (their centroid within 15 tiles)
        float sx = 0, sy = 0;
        for (struct grid_it it = grid_it_box(bx, by, 15, 1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            ee_unit_type *td = it.td;
            if (!td || unit_get_owner(u) != pl || !unit_alive(u) || !is_citizen_type(unit_type_get_id(td))) continue;
            sx += (float)(unit_get_x(u) - bx); sy += (float)(unit_get_y(u) - by);
        }
        float px = -dy, py = dx;
        if (px * sx + py * sy < 0) { px = -px; py = -py; }
        dx = px; dy = py;
    }
    *x = bx + (int)lroundf(dx * EARLY_DIST);
    *y = by + (int)lroundf(dy * EARLY_DIST);
}
// a spot for a tower of the town's core (defence_spot, the queueing below): 0 when the core stands or none fits
internal int early_core_spot(ee_player *pl, int type, int *ox, int *oy) {
    if (!pl || !early_core_on(pl)) return 0;
    unsigned idx = pslot(player_get_index(pl));
    int bx, by;
    if (!early_base(pl, &bx, &by)) return 0;
    uint32_t now = game_time();
    struct early_st *st = &g_early[idx];
    for (int k = 0; k < EARLY_CORE; k++) {
        int x, y, fin, all;
        early_slot(pl, idx, bx, by, k, &x, &y);
        early_towers_at(pl, x, y, 2, &fin, &all);
        if (all) continue;
        if (st->pend[k].t && now >= st->pend[k].t && now - st->pend[k].t < 90000) continue;
        for (int r = 0; r <= 2; r++)
            for (int ax = -r; ax <= r; ax++)
                for (int ay = -r; ay <= r; ay++) {
                    if ((abs(ax) != r && abs(ay) != r) || raiders_near(pl, iv2(x + ax, y + ay), 10) || !can_place_open(pl, type, iv2(x + ax, y + ay)))
                        continue;
                    *ox = x + ax; *oy = y + ay;
                    st->pend[k].x = *ox; st->pend[k].y = *oy; st->pend[k].t = now ? now : 1;
                    st->placed++;
                    if (g_log) fprintf(g_log, "# early: P%u tower %d at %d,%d (core %d; base %d,%d)\n", idx, type, *ox, *oy, k, bx, by);
                    return 1;
                }
    }
    return 0;
}
// the stone the core's missing towers still need (econ_targets, before farms)
internal int early_tower_stone(ee_player *pl) {
    if (!pl || !early_core_on(pl)) return 0;
    int bx, by, fin, all, type = early_tower_type(pl);
    if (!type || !early_base(pl, &bx, &by)) return 0;
    early_towers_at(pl, bx, by, EARLY_DIST + 3, &fin, &all);
    return all >= EARLY_CORE ? 0 : (EARLY_CORE - all) * unit_cost(pl, type, 4);
}
internal void early_towers_tick(ee_player *pl, unsigned idx, uint32_t now) {
    struct early_st *st = &g_early[idx];
    if (!early_core_on(pl) || (st->tower_t && now >= st->tower_t && now - st->tower_t < 10000)) return;
    st->tower_t = now ? now : 1;
    int bx, by;
    if (!early_base(pl, &bx, &by)) return;
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int type = early_tower_type(pl), e = current_epoch(pl);
    if (type && !st->range) { ee_unit_type *td = type_data(type); st->range = td ? unit_type_get_range(td) : 0; }
    int fin, all, x, y;
    early_towers_at(pl, bx, by, EARLY_DIST + 3, &fin, &all);
    if (!bm) return;
    // the game's computer player on: the first towers queued (its round lays them). Off: none of its own (2026-11-30, a
    // head-to-head of econ.c THE OWN ORDER, Continental from the Prehistoric age, 10 games: this tower the only building
    // laid by it - citizens -27 (12.5), epoch -0.35 (0.13); the entry before stood in a queue nobody works)
    int queued = tower_queued(bm);
    if (GAME_AI(idx) && type && all < EARLY_CORE && !queued && player_get_stock(pl, 4) >= unit_cost(pl, type, 4) &&
        e >= 0 && e < 14 && early_core_spot(pl, type, &x, &y)) {
        int entry[3] = { type, x, y };
        build_mgr_queue_add(bm, e, entry);
        st->queued++;
        if (g_log)
            fprintf(g_log, "# early: P%u queues tower %d at %d,%d (stone %d)\n", idx, type, x, y,
                    player_get_stock(pl, 4));
    }
    // builders for every unfinished tower near the town (the game's own and the defence layout's too)
    ee_unit *todo[8];
    int nt = 0;
    for (struct grid_it it = grid_it_box(bx, by, 20, 1); grid_it_next(&it) && nt < 8; ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_owner(u) != pl || !unit_alive(u) || !is_tower_type(unit_type_get_id(td)) ||
            unit_is_built(u)) continue;
        todo[nt++] = u;
    }
    for (int i = 0; i < nt; i++)
        if (!raiders_near(pl, unit_get_tile(todo[i]), 8)) st->builders += (unsigned)bk_builders(pl, todo[i], 2);
}

// own buildings that shoot (finished) near x, y: 1 when one reaches x, y (its range - 0.5)
internal int early_cover(ee_player *pl, int x, int y) {
    for (struct grid_it it = grid_it_box(x, y, 16, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        float r, a;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !defence_stats(u, &r, &a) || !unit_is_built(u)) continue;
        if ((float)ivec2_dist2(unit_get_tile(u), iv2(x, y)) <= (r - 0.5f) * (r - 0.5f)) return 1;
    }
    return 0;
}
internal void early_bait(ee_player *pl, unsigned idx, uint32_t now) {
    struct early_st *st = &g_early[idx];
    if (current_epoch(pl) > 3 || (st->bait_t && now >= st->bait_t && now - st->bait_t < 2000)) return;
    st->bait_t = now ? now : 1;
    int bx, by;
    if (!early_base(pl, &bx, &by)) return;
    static struct { ivec2 p; float r; } *cov;      // own towers: where, their reach
    static struct { ee_unit *u, *t; ivec2 p; } *en;   // enemy soldiers: where, whom they attack
    int nc = 0, ne = 0;
    for (struct grid_it it = grid_it_box(bx, by, 36, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || !unit_alive(u)) continue;
        ee_player *o = unit_get_owner(u);
        float r, a;
        if (o == pl) {
            if (defence_stats(u, &r, &a) && unit_is_built(u) && list_room(cov, nc + 1)) { cov[nc].p = unit_get_tile(u); cov[nc++].r = r; }
        } else if (o && player_get_index(o) > 0 && is_soldier(td) && is_enemy(pl, o) && seen_by(u, pl) && list_room(en, ne + 1)) {
            ee_goal *g = unit_get_goal(u);
            en[ne].u = u; en[ne].p = unit_get_tile(u);
            en[ne++].t = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
        }
    }
    if (!nc || !ne) return;
    int sent = 0;
    for (struct grid_it it = grid_it_box(bx, by, 32, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_owner(u) != pl || !unit_alive(u) || !is_citizen_type(unit_type_get_id(td)) ||
            unit_get_frozen(u) || !unit_on_map(u)) continue;
        ivec2 up = unit_get_tile(u);
        int hit = -1;
        for (int k = 0; k < ne && hit < 0; k++)
            if (en[k].t == u || (abs(en[k].p.x - up.x) <= 5 && abs(en[k].p.y - up.y) <= 5)) hit = k;
        if (hit < 0) continue;
        int best = -1;
        float bd = 25.0f * 25.0f;
        for (int c = 0; c < nc; c++) {
            float d = (float)ivec2_dist2(cov[c].p, up);
            if (d <= (cov[c].r - 0.5f) * (cov[c].r - 0.5f)) { best = -2; break; }   // covered already: the tower fights
            if (d < bd) { bd = d; best = c; }
        }
        if (best < 0) continue;
        ee_goal *g = unit_get_goal(u);
        if (g && goal_is_attack(g)) continue;   // the militia's: a fight it wins
        ivec2 cp = cov[best].p, e = ivec2_sub(cp, en[hit].p);   // the tower, from the enemy to it
        float ex = (float)e.x, ey = (float)e.y, l = sqrtf(ex * ex + ey * ey);
        float sx = (float)cp.x + 0.5f + (l > 0.5f ? ex / l * 1.5f : 0), sy = (float)cp.y + 0.5f + (l > 0.5f ? ey / l * 1.5f : 0);
        if (g && goal_is_location(g) && fabsf(goal_get_dest_x(g) - sx) < 2 && fabsf(goal_get_dest_y(g) - sy) < 2)
            continue;   // on its way there
        if (unit_goal(u, goal_move(sx, sy), 0, 0x1F40)) sent++;
    }
    st->baits += (unsigned)sent;
}

internal void early_tick(ee_player *pl, unsigned idx, uint32_t now) {
    if (is_vanilla(pl)) return;
    early_towers_tick(pl, idx, now);
    early_bait(pl, idx, now);
    struct early_st *st = &g_early[idx];
    if (!g_autotest || !g_log || (st->log_t && now >= st->log_t && now / 60000 == st->log_t / 60000)) return;
    st->log_t = now ? now : 1;
    int bx = 0, by = 0, cf = 0, ca = 0, tf = 0, ta = 0;
    if (early_base(pl, &bx, &by)) { early_towers_at(pl, bx, by, EARLY_DIST + 3, &cf, &ca); early_towers_at(pl, bx, by, 20, &tf, &ta); }
    fprintf(g_log, "# early: P%u at %u min: epoch %d, core towers %d/%d, towers %d/%d (finished/all), range %.1f, stone %d, "
            "queued %u, placed %u, builders %u, baits %u, militia refused %u, soldiers %d, account F%.0f W%.0f G%.0f I%.0f, epoch account F%.0f G%.0f I%.0f, food %d\n",
            idx, now / 60000, current_epoch(pl), cf, ca, tf, ta, st->range, player_get_stock(pl, 4), st->queued,
            st->placed, st->builders,
            st->baits, g_early_mil_refused[idx], army_size(pl), g_bud[idx].mil[2], g_bud[idx].mil[3], g_bud[idx].mil[5],
            g_bud[idx].mil[6], g_epoch_acc[idx][2], g_epoch_acc[idx][5], g_epoch_acc[idx][6],
            player_get_stock(pl, 2));
}
