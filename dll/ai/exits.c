// THE EXITS - a production building's way out kept clear. The player 2026-12-09, P5's Dock at minute 172 with a
// Fishing Boat in production, an upgrade, a warship and 25 transports queued behind it: "the ai blocks the spawn area on
// top of nonsensical orders ... it should move units away from production buildings". A building places what it made
// beside itself; where it finds no room it tries again 5 s later (EEUCBuilding's update: its work left set back to
// 5000), for good - that Dock had two of its idle Fishing Boats and a warship lying at its water side (the ferry parks
// its free transports by a dock as well, ferry.c HOME TO A DOCK), and had tried since minute 78: the research handed
// to it then (research.c) never started. Every EXITS_EVERY a look at the AI's buildings with a unit in production:
// one whose unit stayed and whose work left grew again to at most the retry's 5000, its queue the same, failed to
// place it (more: an order of the same unit started afresh behind one placed, a Barracks' next soldier - its whole
// time, which the 2 s between two looks leave above 5000 but for the quickest units); twice within EXITS_RETRY_T, it
// is STUCK for EXITS_STUCK_T. While stuck, the AI's own idle units within EXITS_CLEAR_R tiles of its footprint - at
// rest with no goal (armies.c ar_idle: one on its way goes anyway, a Fishing Boat unloading at the Dock is at work),
// not sent already (its claim on), no aircraft - are sent EXITS_AWAY tiles further out, straight away from its middle
// (or 45 / 90 degrees off that, on the same sea or land), claimed for EXITS_CLAIM_T (claims.c CLW_EXIT, at CLP_TASK:
// the routine orders that put them there wait). A stuck one gets no research (research.c rs_maker) and its queue counts no room for
// the AI's orders (econ.c queue_room_of).
// "# exits:" at each building found stuck, and once a minute while any was.
#define EXITS_EVERY 2000
#define EXITS_SLOTS 256
#define EXITS_STUCK_T 30000
#define EXITS_RETRY_T 12000
#define EXITS_RETRY_LEFT 5000
#define EXITS_CLEAR_R 3
#define EXITS_AWAY 6
#define EXITS_CLAIM_T 20000
struct exits_bld { int id, cur, nq, left; uint32_t seen_t, fail_t, stuck_t; };
struct exits_st {
    struct exits_bld b[EXITS_SLOTS]; int n;
    uint32_t t, log_t;
    unsigned fails, moved, nowhere, stuck_now;
};
internal struct exits_st g_exits[PLAYER_SLOTS];
internal struct exits_bld *exits_slot(struct exits_st *s, int id, int make) {
    int old = 0;
    for (int k = 0; k < s->n; k++) {
        if (s->b[k].id == id) return &s->b[k];
        if (s->b[k].seen_t < s->b[old].seen_t) old = k;
    }
    if (!make) return NULL;
    int k = s->n < EXITS_SLOTS ? s->n++ : old;   // full: the one looked at longest ago (a building gone)
    memset(&s->b[k], 0, sizeof s->b[k]);
    s->b[k].id = id;
    return &s->b[k];
}
// b failed to place what it made within the last EXITS_STUCK_T (research.c: no research handed to it)
internal int exits_stuck(ee_unit *b) {
    unsigned idx = b ? unit_owner_index(b) : 0;
    struct exits_bld *e = b ? exits_slot(&g_exits[pslot(idx)], unit_get_serial(b), 0) : NULL;
    uint32_t now = game_time();
    return e && e->stuck_t && now >= e->stuck_t && now - e->stuck_t < EXITS_STUCK_T;
}
internal int exits_flies(ee_unit_type *td) {
    switch (unit_type_get_class_id(td)) {
    case CLS_AIRPLANE: case CLS_HELICOPTER: case CLS_HELICOPTER_TRANSPORT: case CLS_HELICOPTER_PRIEST: case CLS_PLANET_SPACESHIP: case CLS_AIR_ANIMAL:
        return 1;
    default:
        return 0;
    }
}
internal int exits_sent(ee_unit *u) {   // u holds the exits' claim: sent already
    struct cl_entry *e = cl_find(u, NULL);
    return e && e->who == CLW_EXIT && cl_live(e, game_time());
}
// the AI's idle units by b sent out of its way; the count sent
internal int exits_clear(ee_player *pl, struct exits_st *s, ee_unit *b, ee_unit_type *bt) {
    int sz = unit_type_get_size(bt), sent = 0;
    if (sz < 1) sz = 1;
    float cx = (float)unit_get_x(b) + (float)sz * 0.5f, cy = (float)unit_get_y(b) + (float)sz * 0.5f, r = (float)sz * 0.5f + EXITS_CLEAR_R;
    static const float k_turn[5] = { 0.0f, 0.785398f, -0.785398f, 1.570796f, -1.570796f };
    for (struct grid_it it = grid_it_box((int)cx, (int)cy, (int)r + 1, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (u == b || !td || unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !ar_idle(u) || !unit_moves(u) || exits_sent(u) ||
            class_is_building(unit_type_get_class_id(td)) || exits_flies(td))
            continue;
        vec3 p = unit_get_pos(u);
        float dx = p.x - cx, dy = p.y - cy, d = sqrtf(dx * dx + dy * dy);
        if (d > r) continue;
        ivec2 at = unit_get_tile(u);
        int kind = area_id(at, 2) ? 2 : 1;   // where it stands: land, else the sea
        unsigned area = area_id(at, kind);
        if (!area) continue;
        if (d < 0.1f) { dx = 1.0f; dy = 0.0f; d = 1.0f; }
        float ux = dx / d, uy = dy / d;
        ivec2 to = iv2(-1, -1);
        for (int k = 0; k < 5 && to.x < 0; k++) {
            float cs = cosf(k_turn[k]), sn = sinf(k_turn[k]), vx = ux * cs - uy * sn, vy = ux * sn + uy * cs;
            ivec2 q = iv2((int)(cx + vx * (r + EXITS_AWAY)), (int)(cy + vy * (r + EXITS_AWAY)));
            if (area_id(q, kind) == area) to = q;
        }
        if (to.x < 0) { s->nowhere++; continue; }
        if (!cl_take(u, CLP_TASK, CLW_EXIT, EXITS_CLAIM_T)) continue;
        if (unit_goal(u, goal_move((float)to.x + 0.5f, (float)to.y + 0.5f), 0, 0x1F40)) sent++;
    }
    s->moved += (unsigned)sent;
    return sent;
}
internal void exits_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    struct exits_st *s = &g_exits[idx];
    if (now < s->t) memset(s, 0, sizeof *s);   // a new game
    if (s->t && now - s->t < EXITS_EVERY) return;
    s->t = now ? now : 1;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt) return;
    s->stuck_now = 0;
    FOR_PLAYER_UNITS(b, pl) {
        ee_unit_type *bt = unit_get_type_data(b);
        if (!bt || !unit_alive(b) || !class_is_building(unit_type_get_class_id(bt)) || !unit_is_built(b)) continue;
        int cur = unit_get_producing(b);
        if (cur <= 0 || cur == 100000) continue;
        ee_tech *t = tech_tree_lookup(tt, cur);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        if (!d || !tech_data_get_is_object(d)) continue;   // research: nothing to place
        int *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b), nq = qb && qe > qb && qe - qb < 4096 ? (int)(qe - qb) : 0;
        int left = unit_get_produce_left(b);
        struct exits_bld *e = exits_slot(s, unit_get_serial(b), 1);
        int fail = e->seen_t && e->cur == cur && e->nq == nq && left > e->left && left <= EXITS_RETRY_LEFT;   // set back: not placed
        int again = fail && e->fail_t && now - e->fail_t < EXITS_RETRY_T;
        if (fail) e->fail_t = now ? now : 1;
        if (again) {
            if (!e->stuck_t || now - e->stuck_t >= EXITS_STUCK_T) {
                s->fails++;
                if (g_log) log_locked("# exits: P%u at %.1f min: the %s at %d,%d can't place its unit (tech %d, %d more queued) - its way out cleared\n",
                                      idx, now / 60000.0, unit_type_get_name(bt), unit_get_x(b), unit_get_y(b), cur, nq);
            }
            e->stuck_t = now ? now : 1;
        }
        e->cur = cur; e->nq = nq; e->left = left; e->seen_t = now ? now : 1;
        if (e->stuck_t && now - e->stuck_t < EXITS_STUCK_T) { s->stuck_now++; exits_clear(pl, s, b, bt); }
    }
    if (g_log && s->fails && (!s->log_t || now - s->log_t >= 60000)) {
        s->log_t = now ? now : 1;
        log_locked("# exits: P%u at %.1f min: %u buildings stuck now | so far %u times a unit not placed, %u units sent out of the way, %u with nowhere to go\n",
                   idx, now / 60000.0, s->stuck_now, s->fails, s->moved, s->nowhere);
    }
}
