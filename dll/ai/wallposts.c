// BEHIND THE WALL (the player 2026-12-03: "the main idea with the locked gate is tho place the idle bowman (and othe
// runit sthat can fire over it) in the territory behind the wall so they can pick of attackers while bwing protected.
// right now they walk by the gate, open it, and let in riders and other units that kill them and raid citezens behind
// the walls"): the stations send a territory's soldiers at the enemy seen in it, out through the gate. Every WP_EVERY a
// soldier of the main force or a siege weapon, on no push, whose nearest enemy land soldier (seen, within WP_SEE) stands
// beyond a wall or gate of its own side is held behind it (claims.c, CLP_TASK, standing its ground):
//   A WALL    - the straight line to the enemy meets a finished piece, and from the tile before it no walk of WP_ROUND
//               steps gets to the tile after it (the gates shut) - a stub or an open end is no wall.
//   OVER IT   - what fires over a wall (the type's high_arc, the stats' lob - docs/engine-notes.md "Walls and fire")
//               stands at the place by the wall farthest from the enemy that is still in its range, else the nearest to
//               it; where it stands already in range, it stays. Never within WP_GATE tiles of a gate that isn't locked: it
//               would open it. There it is told to shoot at the nearest enemy in its range.
//   THE REST  - stays WP_BACK tiles behind the wall, as long as the enemy is worth WP_GO times what would go out (the
//               rest within WP_SEE of the same enemy); else it is free to go, through the gate.
//   FREE      - an enemy on its own side within WP_IN: the claim ends, the stations have it - they fight it.
// "# wall posts:" lines: a minute's holds.
#define WP_EVERY 2000
#define WP_HOLD 5000
#define WP_SEE 20
#define WP_IN 12
#define WP_ROUND 24
#define WP_GATE 4
#define WP_BACK 4
#define WP_GO 1.2f
#define WP_TAKEN 1024
#define WP_BOX (2 * WP_ROUND + 4)
internal struct { uint32_t t, log_t; unsigned over, rest, orders, shots, freed, n; } g_wp[PLAYER_SLOTS];   // the last minute's: soldiers held a look (over a wall, the rest), orders; looks with enemies
internal struct {
    struct { ee_unit *u; ivec2 p; float pow, rest; } *foe; int nfoe;   // rest: what would go out at it
    ivec2 taken[WP_TAKEN]; int ntaken;
    struct { ivec2 a, b; int wall; } bar[256]; int nbar;   // this look's walls tried: the tiles before and after, whether one
    uint8_t seen[WP_BOX * WP_BOX];
    ivec2 q[WP_BOX * WP_BOX];
} g_wpw;   // one look's work, the sim thread's
internal int wp_over(ee_unit *u) {   // it fires over a wall
    ee_unit_stats *st = unit_get_stats(u);
    return unit_type_get_high_arc(unit_get_type_data(u)) || (st && unit_stats_get_lob(st));
}
internal int gate_locked_at(ee_unit *g) {   // a piece of a gate that is locked: its middle piece, the last of the chain, is
    for (int n = 0; n < 8 && unit_get_chain(g); n++) g = unit_get_chain(g);
    return unit_get_gate_locked(g);
}
internal int wp_piece(ee_player *pl, int x, int y) {   // a finished wall or locked gate (1), or a gate not locked (2), of pl's side on the tile
    ee_map *map = game_map();
    int n = (int)map_get_size(map);
    if (x < 0 || y < 0 || x >= n || y >= n) return 0;
    ee_tile *tile = map_tile_at(x, y);
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (!td || !unit_alive(o)) continue;
        int gate = unit_type_get_class_id(td) == CLS_GATE;
        if (!gate && !is_wall(unit_type_get_id(td))) continue;
        ee_player *w = unit_get_owner(o);
        if (unit_is_built(o) && w && player_get_index(w) > 0 && (w == pl || is_ally(pl, w))) return 1 + (gate && !gate_locked_at(o));
    }
    return 0;
}
// the line p -> q meets a wall of pl's side: the tile before it and the one after (1); 0 none
internal int wp_line(ee_player *pl, ivec2 p, ivec2 q, ivec2 *before, ivec2 *after) {
    float dx = (float)(q.x - p.x), dy = (float)(q.y - p.y), l = fabsf(dx) > fabsf(dy) ? fabsf(dx) : fabsf(dy);
    int steps = (int)(l * 2.0f), on = 0;
    ivec2 last = p;
    for (int k = 1; k <= steps; k++) {
        ivec2 c = iv2((int)floorf((float)p.x + 0.5f + dx * (float)k / (float)steps), (int)floorf((float)p.y + 0.5f + dy * (float)k / (float)steps));
        if (c.x == last.x && c.y == last.y) continue;
        int w = wp_piece(pl, c.x, c.y) != 0;
        if (w && !on) { *before = last; on = 1; }
        if (!w && on) { *after = c; return 1; }
        last = c;
    }
    return 0;
}
internal int wp_wall(ee_player *pl, ivec2 p, ivec2 q, ivec2 *before) {   // A WALL (above) between p and q
    ivec2 a, b;
    if (!wp_line(pl, p, q, &a, &b)) return 0;
    *before = a;
    for (int k = 0; k < g_wpw.nbar; k++) if (g_wpw.bar[k].a.x == a.x && g_wpw.bar[k].a.y == a.y && g_wpw.bar[k].b.x == b.x && g_wpw.bar[k].b.y == b.y) return g_wpw.bar[k].wall;
    ee_map *map = game_map();
    int n = (int)map_get_size(map), x0 = a.x - WP_BOX / 2, y0 = a.y - WP_BOX / 2, head = 0, tail = 0, end = 0, wall = 1;
    memset(g_wpw.seen, 0, sizeof g_wpw.seen);
    g_wpw.seen[(a.y - y0) * WP_BOX + a.x - x0] = 1;
    g_wpw.q[tail++] = a;
    for (int step = 0; step < WP_ROUND && wall && head < tail; step++)
        for (end = tail; head < end && wall; head++)
            for (int d = 0; d < 4; d++) {
                static const int8_t nx4[4] = { 1, -1, 0, 0 }, ny4[4] = { 0, 0, 1, -1 };
                int x = g_wpw.q[head].x + nx4[d], y = g_wpw.q[head].y + ny4[d], i = (y - y0) * WP_BOX + x - x0;
                if (x < 0 || y < 0 || x >= n || y >= n || x < x0 || y < y0 || x >= x0 + WP_BOX || y >= y0 + WP_BOX || g_wpw.seen[i]) continue;
                if (x == b.x && y == b.y) { wall = 0; break; }
                g_wpw.seen[i] = 1;
                if (rm_tile_ok(map, n, x, y) == 1) g_wpw.q[tail++] = iv2(x, y);
            }
    if (g_wpw.nbar < 256) { g_wpw.bar[g_wpw.nbar].a = a; g_wpw.bar[g_wpw.nbar].b = b; g_wpw.bar[g_wpw.nbar++].wall = wall; }   // LIMIT: a look's cache: past it asked again
    return wall;
}
internal int wp_by_gate(ee_player *pl, ivec2 p) {
    for (int dy = -WP_GATE; dy <= WP_GATE; dy++)
        for (int dx = -WP_GATE; dx <= WP_GATE; dx++) if (wp_piece(pl, p.x + dx, p.y + dy) == 2) return 1;
    return 0;
}
internal int wp_take(ivec2 p, int only_ask) {
    for (int k = 0; k < g_wpw.ntaken; k++) if (g_wpw.taken[k].x == p.x && g_wpw.taken[k].y == p.y) return 0;
    if (!only_ask && g_wpw.ntaken < WP_TAKEN) g_wpw.taken[g_wpw.ntaken++] = p;
    return 1;
}
// a place for u behind the wall at `before`, the enemy at f: range > 0 OVER IT, else THE REST
internal int wp_place(ee_player *pl, ivec2 p, ivec2 before, ivec2 f, float range, ivec2 *out) {
    ee_map *map = game_map();
    int n = (int)map_get_size(map), found = 0, dbest = 0;
    for (int dy = -7; dy <= 7; dy++)
        for (int dx = -7; dx <= 7; dx++) {
            ivec2 c = iv2(before.x + dx, before.y + dy), x, y;
            if (c.x < 0 || c.y < 0 || c.x >= n || c.y >= n || rm_tile_ok(map, n, c.x, c.y) != 1 || !wp_take(c, 1)) continue;
            int d2 = ivec2_dist2(c, f), score;
            if (range > 0) score = (float)d2 <= range * range ? d2 : 100000 - d2 * 4 - 200000;   // in range the farthest, else the nearest
            else { int b2 = dx * dx + dy * dy; if (b2 < WP_BACK * WP_BACK) continue; score = -b2 - ivec2_dist2(c, p); }
            if (found && score <= dbest) continue;
            if (wp_line(pl, before, c, &x, &y) || wp_piece(pl, c.x, c.y) || !wp_line(pl, c, f, &x, &y) || wp_by_gate(pl, c)) continue;   // on this side, the wall between
            *out = c; dbest = score; found = 1;
        }
    return found;
}
internal void wall_posts_tick(ee_player *pl, unsigned idx, uint32_t now) {
    typeof(&g_wp[0]) w = &g_wp[idx];
    struct sn_st *z = &g_sn[idx];
    if (w->t && now >= w->t && now - w->t < WP_EVERY) return;
    w->t = now ? now : 1;
    if (!rm_ready() || now < z->t) return;
    g_wpw.nfoe = g_wpw.ntaken = g_wpw.nbar = 0;
    for (struct grid_it it = grid_it_all(1); list_room(g_wpw.foe, g_wpw.nfoe + 1) && grid_it_next(&it); ) {
        int c = unit_type_get_class_id(it.td);
        ee_player *o = unit_get_owner(it.u);
        if ((c != CLS_LAND && c != CLS_LAND_MILITARY_HERO) || !o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(it.u) || !unit_on_map(it.u)) continue;
        if (unit_type_get_attack(it.td) <= 0 || is_citizen_type(unit_type_get_id(it.td)) || !seen_by(it.u, pl)) continue;
        typeof(&g_wpw.foe[0]) f = &g_wpw.foe[g_wpw.nfoe++];
        f->u = it.u; f->p = unit_get_tile(it.u); f->pow = unit_power(it.u); f->rest = 0;
    }
    if (!g_wpw.nfoe) return;
    w->n++;
    static struct { short foe; uint8_t over, held; ivec2 before; } *hold; static int hold_cap;
    if (!SN_SCRATCH(hold, z->n)) return;
    for (int i = 0; i < z->n; i++) {
        struct sn_unit *m = &z->m[i];
        hold[i].held = 0;
        if (m->scout || m->post || (m->pool != SNP_MAIN && m->pool != SNP_SIEGE)) continue;
        if (!unit_same(m->u, m->id) || !unit_alive(m->u) || unit_get_owner(m->u) != pl || !unit_on_map(m->u)
            || sn_is_ram(m->u)) continue;
        int pushing = 0;
        for (int k = 0; k < SN_PUSHES; k++) pushing |= z->push[k].on && z->push[k].from == m->ter;
        if (pushing) continue;
        ivec2 p = unit_get_tile(m->u);
        int best = -1, bd = WP_SEE * WP_SEE + 1;
        for (int k = 0; k < g_wpw.nfoe; k++) { int d = ivec2_dist2(p, g_wpw.foe[k].p); if (d < bd) { bd = d; best = k; } }
        if (best < 0) continue;
        int wall = wp_wall(pl, p, g_wpw.foe[best].p, &hold[i].before), in = !wall;
        for (int k = 0; wall && k < g_wpw.nfoe && !in; k++) { ivec2 b; in = k != best && ivec2_dist2(p, g_wpw.foe[k].p) <= WP_IN * WP_IN && !wp_wall(pl, p, g_wpw.foe[k].p, &b); }   // FREE
        hold[i].foe = (short)best; hold[i].over = (uint8_t)wp_over(m->u);
        hold[i].held = (uint8_t)(wall && !in);
        if (hold[i].held && !hold[i].over)   // what would go out, at every enemy round that one
            for (int k = 0; k < g_wpw.nfoe; k++) if (ivec2_dist2(p, g_wpw.foe[k].p) <= WP_SEE * WP_SEE) g_wpw.foe[k].rest += unit_power(m->u);
    }
    for (int i = 0; i < z->n; i++) {
        struct sn_unit *m = &z->m[i];
        if (!hold[i].held) {   // (every z->m entry, not only those looked at above: by serial first)
            if (unit_same(m->u, m->id) && cl_find(m->u, NULL) && cl_find(m->u, NULL)->who == CLW_WALL) {
                cl_end(m->u, CLW_WALL);
                w->freed++;
            }
            continue;
        }
        ivec2 p = unit_get_tile(m->u), f = g_wpw.foe[hold[i].foe].p, to = p, x, y;
        if (!hold[i].over) {   // THE REST
            float foe = 0;
            for (int k = 0; k < g_wpw.nfoe; k++) if (ivec2_dist2(g_wpw.foe[k].p, f) <= 12 * 12) foe += g_wpw.foe[k].pow;
            if (g_wpw.foe[hold[i].foe].rest >= foe * WP_GO) { cl_end(m->u, CLW_WALL); continue; }
        }
        if (!cl_take(m->u, CLP_TASK, CLW_WALL, WP_HOLD)) continue;
        cl_stance(m->u, 1);
        ee_unit_stats *st = unit_get_stats(m->u);
        float range = hold[i].over ? (st ? unit_stats_get_range(st) : unit_type_get_range(unit_get_type_data(m->u))) - 0.5f : 0;
        int stays = !wp_by_gate(pl, p) && wp_take(p, 1) && wp_line(pl, p, f, &x, &y);
        if (hold[i].over) { w->over++; stays = stays && (float)ivec2_dist2(p, f) <= range * range; }
        else { w->rest++; stays = stays && ivec2_dist2(p, hold[i].before) >= WP_BACK * WP_BACK; }
        ee_goal *going = unit_get_goal(m->u);   // a place it walks to already is kept while it still does
        ivec2 dst = going && goal_is_location(going) ? iv2((int)goal_get_dest_x(going), (int)goal_get_dest_y(going)) : iv2(-1, -1);
        int keeps = !stays && dst.x >= 0 && !wp_line(pl, hold[i].before, dst, &x, &y) && wp_line(pl, dst, f, &x, &y) && wp_take(dst, 1) && !wp_by_gate(pl, dst) &&
                    (hold[i].over ? (float)ivec2_dist2(dst, f) <= range * range : ivec2_dist2(dst, hold[i].before) >= WP_BACK * WP_BACK && ivec2_dist2(dst, hold[i].before) <= 100);
        if (keeps) to = dst;
        else if (!stays && !wp_place(pl, p, hold[i].before, f, range, &to)) to = p;
        wp_take(to, 0);
        ee_goal *g = unit_get_goal(m->u);
        ee_unit *tg = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
        float tx = (float)to.x + 0.5f, ty = (float)to.y + 0.5f;
        float r2 = (range + 0.5f) * (range + 0.5f);
        if (tg && hold[i].over && unit_alive(tg) && (float)ivec2_dist2(p, unit_get_tile(tg)) <= r2) continue;   // at one in its range
        if (ivec2_dist2(p, to) <= 2 && hold[i].over && (float)ivec2_dist2(p, f) <= r2) {
            ee_goal *at = goal_attack(m->u, g_wpw.foe[hold[i].foe].u);
            if (at && unit_goal(m->u, at, 0, 0x1F40)) w->shots++;
            continue;
        }
        if (goal_near(m->u, tx, ty, 2.0f) || (ivec2_dist2(p, to) <= 2 && !g)) continue;
        if (unit_goal(m->u, goal_move(tx, ty), 0, 0x1F40)) w->orders++;
    }
    if (g_log && (!w->log_t || now < w->log_t || now - w->log_t >= 60000)) {
        w->log_t = now ? now : 1;
        log_locked("# wall posts: P%u at %.1f min: so far %u looks with enemies, held %u that fire over a wall, %u others (soldiers times looks), %u orders to a place, %u to shoot, %u set free\n",
                   idx, now / 60000.0, w->n, w->over, w->rest, w->orders, w->shots, w->freed);
    }
}
internal void wall_posts_new_game(void) { memset(g_wp, 0, sizeof g_wp); }
