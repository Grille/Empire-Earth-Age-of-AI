// LOCKED GATES (the player 2026-12-03: "the ai should consider locking gates towards enemies if it dosnt want to go
// through, elsewise its own melee units always let the enemy units in"). A gate swings open for any unit of its side
// that comes within its reach, and while it stands open it lets everyone through (EEComplexUnit::lets_pass: only the
// closed state asks who it is) - a town's own melee soldiers, walking at the enemy before the wall, held it open for him.
// The game's lock (the player's button) keeps it shut for its own side too. Once every GL_EVERY each AI looks at each of
// its finished gates:
//   OUTSIDE   - the side of the gate with fewer of its buildings within GL_HOME tiles (level: the side away from its
//               base point). Where its walls close - the ground on the gate's two sides are two regions of the reach
//               map, its gates aside - outside is all that isn't the inner region: an enemy that walks round the wall
//               stays outside. Else it is the half of the ground before the gate's line.
//   LOCKED    - with an enemy land soldier it sees outside, within GL_SEE tiles of the gate, unless it wants to go
//               through: one of its soldiers inside has an order that ends outside (a move there, an attack on a unit
//               there; not one that fires over the wall - its shots at them are no way out: the gate opened as soon
//               as the archers behind it took aim), and its own and its allies' land soldiers within GL_SEE - not those that fire over a wall, they
//               stay behind it (wallposts.c) - are worth (unit_power) GL_GO times the
//               enemy's it sees there (a locked gate opens again from GL_OUT times) - on either side of the gate, both:
//               counting those outside alone opened and shut it as they walked round the wall. Strength alone opened
//               it (the player 2026-12-04: "fix ... the gates opening too early"): the archers behind the wall thinned
//               the attackers, the idle spearmen inside outweighed the rest, and the gate stood open to the next.
//               A locked gate's enemy is the most it saw there in the last GL_PEAK: they drop out of its sight and come
//               back (it opened for 2 of 13 seen, tests/probes/wall_posts.eeai); with none in sight it stays locked
//               GL_GONE after the last, but for one coming in.
//   COMING IN - not locked while one of its side outside, on its way in (a move order that ends inside; a citizen within
//               GL_CITIZEN tiles), is nearer to the gate than the nearest enemy by GL_LEAD tiles: it is let in first. An
//               ally's unit inside with a move order that ends outside holds it open too - its player wants to go out.
//   FLEEING IN - (the player 2026-12-04: "the ai should be able to open gates shortly for fleeing units, right now its
//               leting its hero die befor eits gates. letting him and his few units in, would be worth washing in a few
//               enemies that have to be dealt with"): with the enemy on their heels nobody is GL_LEAD ahead. Not locked
//               while its side's units outside within GL_FLEE tiles walk in (a move order that ends inside), or are a
//               hero or hurt (below GL_HURT percent of their hit points) with an enemy within GL_CHASE tiles of them,
//               are worth with its soldiers inside (those that fire over the wall too) GL_WASH times the enemy within
//               GL_WASH_R of the gate - what would come in with them, to be dealt with inside. A hero is worth GL_HERO
//               times his fighting strength. Its own of those not walking in already are sent in through the gate
//               (claims.c CLP_SURVIVE for GL_FLEE_T): a hero the probe drove at the gate stood beside it open, his own
//               orders elsewhere, and walked round the wall (tests/probes/gate_flee.eeai). Shut again the look after
//               they are in - never on one of its side in the gateway (within GL_DOOR of the gate, on its tiles): he
//               counted neither outside nor in, and the gate shut on the hero standing in it. Of those in the gateway
//               only one hurt, or a hero not on his way out, with an enemy on his heels is sent in: every soldier of a
//               push going out through its own gate was turned back (the player 2026-12-05: "p3 want to push 80 units
//               from t33 to t18 but dosnt gets trough its own open gate" - all of them sent to the same spot inside).
//   OPENED    - GL_CALM after the last look that wanted it shut; at once to go through or for one coming in.
// The gates it locked are remembered (g_gate_lock, kept over a load: persist.c): only those are unlocked again - a
// scenario's own locks stay. To the AI's plans such a gate is open (gate_opens_for): it opens whenever the AI wants it
// to, and its walls would be taken down as shutting its own in, its lands taken for cut off. The movement meets the lock
// as it is. "# gate locks:" lines: each gate locked and opened.
#define GL_EVERY 1000
#define GL_SEE 16
#define GL_HOME 20
#define GL_GO 1.2f
#define GL_OUT 1.5f
#define GL_LEAD 4.0f
#define GL_CITIZEN 8
#define GL_CALM 6000
#define GL_PEAK 45000
#define GL_GONE 20000
#define GL_FLEE 10
#define GL_DOOR 3
#define GL_HURT 60
#define GL_WASH_R 6
#define GL_WASH 1.0f
#define GL_HERO 3.0f
#define GL_CHASE 5
#define GL_GATEWAY 0.6f   // on the gate's own tiles (a tile beside it: the archers posted behind a locked gate kept it open)
#define GL_FLEE_T 8000
#define GL_FLEEING 32
internal struct { uint32_t t, want[GATE_LOCKS], peak_t[GATE_LOCKS], seen_t[GATE_LOCKS]; float peak[GATE_LOCKS]; unsigned locked, opened; } g_gtl[PLAYER_SLOTS];   // want: the last look that wanted g_gate_lock's shut
// its middle piece, the two beside it; the middle of its tile, the way out. A gate's five pieces hang together (chain,
// +0x1CC: the next, chained, +0x1D0: the one before) in the order the one end, the other end, the two beside the middle,
// the middle - the last of the chain (0x602AF1; its orders set it and the two before it, 0x6031B9)
struct gl_gate { ee_unit *m, *a, *b; float x, y, nx, ny; int in; };   // in: the inner region (the reach map's, gates aside), -1 its walls don't close

internal int wp_over(ee_unit *u);   // wallposts.c: it fires over a wall
internal struct { float own, foe, flee, wash, inside; int nown, nfoe, nflee; } g_gl_look;
internal struct {   // FLEEING IN: this look's candidates - its side's heroes and hurt outside, the enemy soldiers outside
    struct { ee_unit *u; float x, y, pow; uint8_t in, own, door; } c[GL_FLEEING]; int nc;
    struct { float x, y; } *e; int ne;
    int open;   // the look opened it for them
} g_glf;   // the last look's strengths and soldiers, for the log
internal int gl_gate_of(ee_unit *u, struct gl_gate *g) {   // u the middle one of a finished gate's five pieces
    ee_unit_type *td = unit_get_type_data(u);
    if (!td || unit_type_get_class_id(td) != CLS_GATE || !unit_alive(u)) return 0;
    ee_unit *a = unit_get_chained(u), *b = a ? unit_get_chained(a) : NULL;
    if (unit_get_chain(u) || !b || !unit_get_chained(b) || !unit_get_chained(unit_get_chained(b)) || !unit_is_built(u)) return 0;
    g->m = u; g->a = a; g->b = b;
    g->x = (float)unit_get_x(u) + 0.5f; g->y = (float)unit_get_y(u) + 0.5f;
    float ax = (float)(unit_get_x(a) - unit_get_x(b)), ay = (float)(unit_get_y(a) - unit_get_y(b)), l = sqrtf(ax * ax + ay * ay);
    if (l < 0.5f) return 0;
    g->nx = -ay / l; g->ny = ax / l;
    return 1;
}
internal float gl_side(const struct gl_gate *g, float x, float y) { return (x - g->x) * g->nx + (y - g->y) * g->ny; }   // how far outside (nx, ny), below 0 inside
internal int gl_region(float x, float y) {   // the reach map's region, the gates in none
    int i = rm_node_near((int)x, (int)y);
    return i < 0 ? -1 : g_reach.region[i];
}
internal int gl_out(const struct gl_gate *g, float x, float y) {   // outside the gate
    int r = g->in >= 0 ? gl_region(x, y) : -1;
    return r >= 0 ? r != g->in : gl_side(g, x, y) > 0;
}
internal void gl_outward(ee_player *pl, struct gl_gate *g) {   // nx, ny turned to the outside
    int in = 0, out = 0;
    for (struct grid_it it = grid_it_box((int)g->x, (int)g->y, GL_HOME, 1); grid_it_next(&it); ) {
        int c = unit_type_get_class_id(it.td), x = unit_get_x(it.u), y = unit_get_y(it.u);
        if ((!class_is_building(c)) || unit_get_owner(it.u) != pl || !unit_alive(it.u) || unit_type_get_is_wall(it.td)) continue;
        if (abs(x - (int)g->x) > GL_HOME || abs(y - (int)g->y) > GL_HOME) continue;
        float s = gl_side(g, (float)x + 0.5f, (float)y + 0.5f);
        if (s > 1.0f) out++; else if (s < -1.0f) in++;
    }
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int away = build_mgr_has_base(bm) && gl_side(g, (float)build_mgr_get_base_x(bm), (float)build_mgr_get_base_y(bm)) > 0;
    if (out > in || (out == in && away)) { g->nx = -g->nx; g->ny = -g->ny; }
    int r = gl_region(g->x + g->nx * 3.0f, g->y + g->ny * 3.0f);
    g->in = gl_region(g->x - g->nx * 3.0f, g->y - g->ny * 3.0f);
    if (r < 0 || r == g->in) g->in = -1;
}
// does it want the gate shut: 1 yes, 0 no enemy there, -1 no - to go through, or for one coming in
internal int gl_wants(ee_player *pl, const struct gl_gate *g, int idx, int k, uint32_t now, const char **why) {   // k: its place among the locks, -1 not locked
    float foe = 0, own = 0, near_foe = 1e9f, near_in = 1e9f, flee = 0, inside = 0, wash = 0;
    int gx = (int)g->x, gy = (int)g->y, ally_out = 0, own_out = 0, door = 0;
    g_gl_look.nown = g_gl_look.nfoe = g_gl_look.nflee = 0;
    g_glf.nc = g_glf.ne = g_glf.open = 0;
    for (struct grid_it it = grid_it_box(gx, gy, GL_SEE, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        int c = unit_type_get_class_id(it.td), x = unit_get_x(u), y = unit_get_y(u), cit = is_citizen_type(unit_type_get_id(it.td)), hero = unit_type_get_family(it.td) == KIND_HERO;
        if ((c != CLS_LAND && c != CLS_LAND_MILITARY_HERO && !cit && !hero) || !unit_alive(u)) continue;
        if (abs(x - gx) > GL_SEE || abs(y - gy) > GL_SEE) continue;
        ee_player *o = unit_get_owner(u);
        if (!o || player_get_index(o) <= 0) continue;
        int soldier = !cit && unit_type_get_attack(it.td) > 0;
        float ux = (float)x + 0.5f, uy = (float)y + 0.5f, d = sqrtf((ux - g->x) * (ux - g->x) + (uy - g->y) * (uy - g->y));
        int out = gl_out(g, ux, uy);
        if (is_enemy(pl, o)) {
            if (!soldier || !seen_by(u, pl)) continue;
            foe += unit_power(u); g_gl_look.nfoe++;
            if (out && d < near_foe) near_foe = d;
            if (out && d <= GL_WASH_R) wash += unit_power(u);   // FLEEING IN: what would come in with them
            if (out && list_room(g_glf.e, g_glf.ne + 1)) { g_glf.e[g_glf.ne].x = ux; g_glf.e[g_glf.ne++].y = uy; }
            continue;
        }
        if (soldier && !wp_over(u)) { own += unit_power(u); g_gl_look.nown++; }   // what fires over a wall stays behind it (wallposts.c)
        if (!out && d <= (float)GL_DOOR && fabsf(gl_side(g, ux, uy)) <= GL_GATEWAY) {   // in the gateway: kept open; one fleeing sent on in
            ee_goal *dg = unit_get_goal(u);
            int going = dg && goal_is_location(dg), outward = going ? gl_side(g, goal_get_dest_x(dg), goal_get_dest_y(dg)) > 0 : dg && goal_is_attack(dg);
            door = 1;
            int hurt = (float)unit_get_hp(u) * 100.0f < (float)unit_type_get_hp(it.td) * GL_HURT;
            if (o == pl && (soldier || hero) && g_glf.nc < GL_FLEEING && (hurt || (hero && !outward))) {   // one hurt even on his way out
                typeof(&g_glf.c[0]) cd = &g_glf.c[g_glf.nc++];
                memset(cd, 0, sizeof *cd);
                cd->u = u; cd->x = ux; cd->y = uy; cd->own = 1; cd->door = 1;
                cd->in = (uint8_t)(going && gl_side(g, goal_get_dest_x(dg), goal_get_dest_y(dg)) < -1.0f);
            }
            continue;
        }
        if (soldier && !out) inside += unit_power(u);
        ee_goal *goal = unit_get_goal(u);
        int walks = goal && goal_is_location(goal);
        ee_unit *tu = goal && goal_is_attack(goal) ? goal_get_target(goal) : NULL;
        int to = walks ? gl_out(g, goal_get_dest_x(goal), goal_get_dest_y(goal)) : out;
        if (out && d < near_in && (!to || (cit && d <= GL_CITIZEN && !(goal && goal_is_attack(goal))))) near_in = d;
        if (!out && o != pl && to) ally_out = 1;
        int in = walks && !to;
        if (out && (soldier || hero) && d <= GL_FLEE && g_glf.nc < GL_FLEEING && (in || hero || (float)unit_get_hp(u) * 100.0f < (float)unit_type_get_hp(it.td) * GL_HURT)) {
            typeof(&g_glf.c[0]) cd = &g_glf.c[g_glf.nc++];   // FLEEING IN: chased or not, below
            cd->u = u; cd->x = ux; cd->y = uy; cd->pow = unit_power(u) * (hero ? GL_HERO : 1.0f); cd->in = (uint8_t)in; cd->own = o == pl; cd->door = 0;
        }
        if (!out && o == pl && soldier && !wp_over(u) && (walks ? to : tu && unit_alive(tu) && gl_out(g, (float)unit_get_x(tu) + 0.5f, (float)unit_get_y(tu) + 0.5f))) own_out = 1;
    }
    for (int i = 0; i < g_glf.nc; i++) {   // FLEEING IN: those walking in, and the rest with the enemy on their heels
        typeof(&g_glf.c[0]) cd = &g_glf.c[i];
        int chased = cd->in;
        for (int e = 0; e < g_glf.ne && !chased; e++) chased = (g_glf.e[e].x - cd->x) * (g_glf.e[e].x - cd->x) + (g_glf.e[e].y - cd->y) * (g_glf.e[e].y - cd->y) <= (float)(GL_CHASE * GL_CHASE);
        if (!chased) { g_glf.c[i--] = g_glf.c[--g_glf.nc]; continue; }
        flee += cd->pow; g_gl_look.nflee++;
    }
    g_gl_look.own = own; g_gl_look.foe = foe; g_gl_look.flee = flee;
    if (door) { *why = "for one in the gateway"; g_glf.open = 1; return -1; } g_gl_look.wash = wash; g_gl_look.inside = inside;
    if (near_foe > 1e8f) {   // none outside: a locked gate stays so a while, but for one coming in
        if (k < 0 || now < g_gtl[idx].seen_t[k] || now - g_gtl[idx].seen_t[k] >= GL_GONE) return 0;
        *why = "for one coming in";
        return near_in < 1e8f ? -1 : 1;
    }
    if (k >= 0) g_gtl[idx].seen_t[k] = now;
    *why = "to go through";
    if (k >= 0) {
        if (foe >= g_gtl[idx].peak[k] || now < g_gtl[idx].peak_t[k] || now - g_gtl[idx].peak_t[k] >= GL_PEAK) { g_gtl[idx].peak[k] = foe; g_gtl[idx].peak_t[k] = now; }
        foe = g_gtl[idx].peak[k];
    }
    if (own_out && own >= foe * (k >= 0 ? GL_OUT : GL_GO)) return -1;
    *why = "for an ally going out";
    if (ally_out) return -1;
    *why = "for one coming in";
    if (near_in + GL_LEAD <= near_foe) return -1;
    *why = "for those fleeing in";
    if (flee > 0 && wash <= (flee + inside) * GL_WASH) { g_glf.open = 1; return -1; }
    return 1;
}
internal void gl_send_in(const struct gl_gate *g) {   // FLEEING IN: its own of them, not walking in already, through the gate
    float tx = g->x - g->nx * 4.0f, ty = g->y - g->ny * 4.0f;
    for (int i = 0; i < g_glf.nc; i++) {
        ee_unit *u = g_glf.c[i].u;
        if (!g_glf.c[i].own || g_glf.c[i].in || !cl_take(u, CLP_SURVIVE, CLW_GATE, GL_FLEE_T)) continue;
        cl_stance(u, 0);   // scout: it turned to fight in the gateway and stayed there
        unit_goal(u, goal_move(tx, ty), 0, 0x1F40);
    }
}
internal void gl_set(const struct gl_gate *g, int on) {   // the lock button's: the middle piece and the two beside it (EEMLockUnlock::vf10)
    unit_set_gate_locked(g->m, (uint8_t)on); unit_set_gate_locked(g->a, (uint8_t)on); unit_set_gate_locked(g->b, (uint8_t)on);
}
internal void gate_lock_tick(ee_player *pl, unsigned idx, uint32_t now) {
    if (idx >= PLAYER_SLOTS || (g_gtl[idx].t && now >= g_gtl[idx].t && now - g_gtl[idx].t < GL_EVERY)) return;
    g_gtl[idx].t = now ? now : 1;
    uint8_t stands[GATE_LOCKS] = { 0 };
    FOR_PLAYER_UNITS(u, pl) {
        struct gl_gate g;
        if (!gl_gate_of(u, &g)) continue;
        int k = gate_lock_find(idx, unit_get_serial(u)), shut = unit_get_gate_locked(u);
        if (k >= 0 && !shut) { g_gate_lock[idx][k] = 0; k = -1; }   // unlocked by another hand (a trigger, a player it was handed to)
        if (k < 0 && shut) continue;   // not its lock
        gl_outward(pl, &g);
        const char *why = "the enemy is gone";
        int want = gl_wants(pl, &g, (int)idx, k, now, &why);
        if (g_glf.open) gl_send_in(&g);
        if (k < 0 && want == 1) {
            for (k = 0; k < GATE_LOCKS && g_gate_lock[idx][k]; k++) ;
            if (k == GATE_LOCKS) continue;
            g_gate_lock[idx][k] = unit_get_serial(u);
            g_gtl[idx].want[k] = g_gtl[idx].peak_t[k] = g_gtl[idx].seen_t[k] = now;
            g_gtl[idx].peak[k] = g_gl_look.foe;
            gl_set(&g, 1);
            g_gtl[idx].locked++;
            if (g_log) fprintf(g_log, "# gate locks: P%u at %.1f min locks its gate at %d,%d (the way out %.1f,%.1f; fleeing in %d worth %.0f, inside %.0f, the enemy at the gate %.0f); locked %u, opened %u so far\n", idx, now / 60000.0, (int)g.x, (int)g.y, g.nx, g.ny, g_gl_look.nflee, g_gl_look.flee, g_gl_look.inside, g_gl_look.wash, g_gtl[idx].locked, g_gtl[idx].opened);
        } else if (k >= 0 && want == 1) g_gtl[idx].want[k] = now;
        else if (k >= 0 && (want < 0 || now < g_gtl[idx].want[k] || now - g_gtl[idx].want[k] >= GL_CALM)) {
            g_gate_lock[idx][k] = 0;
            gl_set(&g, 0);
            g_gtl[idx].opened++;
            if (g_log) fprintf(g_log, "# gate locks: P%u at %.1f min opens its gate at %d,%d: %s (%d soldiers worth %.0f against %d worth %.0f; fleeing in %d worth %.0f, inside %.0f, the enemy at the gate %.0f)\n", idx, now / 60000.0, (int)g.x, (int)g.y, why, g_gl_look.nown, g_gl_look.own, g_gl_look.nfoe, g_gl_look.foe, g_gl_look.nflee, g_gl_look.flee, g_gl_look.inside, g_gl_look.wash);
            continue;
        }
        if (k >= 0) stands[k] = 1;
    }
    for (int k = 0; k < GATE_LOCKS; k++) if (!stands[k]) g_gate_lock[idx][k] = 0;   // a gate that is gone
}
internal void gate_lock_new_game(void) { memset(g_gtl, 0, sizeof g_gtl); memset(g_gate_lock, 0, sizeof g_gate_lock); }   // a save's g_gate_lock read after it
