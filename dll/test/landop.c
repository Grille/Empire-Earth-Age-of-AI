// LAND OPPONENT: ARCHERS WITH A HORSE SCREEN (tests only; docs/testing.md "the player's early opening"). The player
// 2026-12-28: "my default early tactic is spaming archers and horseman since they cover their weaknesses well" - "i mass
// them up, and than use them tacticly, the horseman are only there to deven the archers, horses pull back and let the
// archer handle sperman for example, only stepping in whern something gets close the archers arent strong against".
// The AIs fight with the game's own unit behaviour (each soldier at the nearest enemy) and none plays this, so an AI's
// answer can't be measured against another AI (and charge's waves walk in as a crowd). "screen A D [x y]" makes the
// soldiers of A (the idle human P1, spawned by the scenario: tests/scenarios/rush_screen.eeai) play it against D, every
// SC_TICK, new ones joining as they come; "screen off" stops it. Nothing here runs in normal play.
// - ARCHERS: A's soldiers with a range of SC_RANGED tiles or more; the rest are the SCREEN. Both stand their ground (no
//   chase of their own: they go where they are sent). The army's middle is the archers' densest group (sc_body; the
//   screen's without archers): a new wave goes to it.
// - A THREAT: a soldier of D within SC_THREAT tiles of an archer that is strong against archers - it kills an archer
//   sooner than an archer kills it (the game's own damage, stats.c st_shot: Horsemen and Macemen are, Spearmen are not).
// - THE SCREEN: each at the threat nearest to it within SC_LEASH of the army's middle, else at the nearest soldier
//   there it beats one against one (enemy archers and slingers, which the archers would only trade with); none: back
//   to its place SC_BEHIND tiles behind the archers (towards A's home), so the archers do the shooting; below SC_HURT
//   of its hit points it goes behind them too.
// - THE ARCHERS: one with a threat within SC_KITE tiles that no screen unit fights steps back SC_STEP tiles away from
//   it (the screen comes); else it shoots D's soldier nearest to it within its range + 2 (one already shooting keeps
//   its target), else a citizen there, else a building; else it joins the army's advance.
// - THE ADVANCE: with no soldier of D within SC_LOOK tiles of the middle, the army goes on together, SC_STEP tiles a
//   pass towards its objective: D's nearest soldier within SC_FAR, else citizen, else building not under a defence's
//   cover (cover.c cv_enemy_def) - towers and what they cover only when BOLD (below). Archers more than
//   SC_GATHER from the middle go to it first. A step into a defence's cover is not taken.
// - DEFENCES: unless BOLD (the whole army against D's defences within SC_BOLD_R of its middle and its soldiers within
//   SC_LOOK, stats.c st_ratio, SC_BOLD or more) nobody stays under a defence's cover or goes for a target under one -
//   one standing there steps SC_STEP towards home (the AI baits with citizens: its early log's "baits"; a soldier
//   ordered at one follows it into the towers, a player calls it back). Bold, the objective is the nearest defence
//   (after D's soldiers), the screen's too: a player takes a lone tower down with a few dozen.
// - A LOST FIGHT: the sides within SC_LOOK of the middle (D's soldiers and defences) by stats.c's estimate below
//   SC_LOSE: everyone back towards home (x,y: default A's Town Center) for SC_BACK_MS - a player pulls out of a fight
//   he loses and comes again.
// "# screen:" a minute: archers, screen, the passes' threats met, kites, steps out of cover, advances, retreats,
// orders, what each side destroyed of the other.
#define SC_TICK 1000u
#define SC_RANGED 2.0f
#define SC_THREAT 6
#define SC_LEASH 9
#define SC_BEHIND 3
#define SC_HURT 0.35f
#define SC_KITE 3
#define SC_STEP 4
#define SC_LOOK 12
#define SC_FAR 30
#define SC_BOLD 1.5f
#define SC_BOLD_R 18
#define SC_GATHER 8
#define SC_LOSE 0.6f
#define SC_BACK_MS 20000u
internal struct {
    int a, d, hx, hy, bold;
    uint32_t t, logged, back_until;
    unsigned threats, kites, covers, advances, retreats, orders;
} g_sc = { -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
internal struct st_side g_sc_own, g_sc_foe;
// seconds for a to kill t (the game's damage a shot, its reload)
internal float sc_kill_s(ee_unit *a, ee_unit *t) {
    int sh = st_shot(a, t);
    return sh > 0 ? (float)unit_get_hp(t) / ((float)sh / st_reload_t(unit_get_type_data(a), unit_get_stats(a))) : 1e9f;
}
internal int sc_order_attack(ee_unit *u, ee_unit *t) {
    ee_goal *g = unit_get_goal(u);
    if (g && !strcmp(rtti_name(g), "EEUGAttackUnit@@") && goal_get_target(g) == t) return 0;
    g_sc.orders++;
    return unit_goal(u, goal_attack(u, t), 0, 0x1F40);
}
internal int sc_order_move(ee_unit *u, vec2 to) {
    ee_goal *g = unit_get_goal(u);
    if (g && !strcmp(rtti_name(g), "EEUGLocation@@") && vec2_dist2(v2(goal_get_dest_x(g), goal_get_dest_y(g)), to) < 1.0f) return 0;
    g_sc.orders++;
    return unit_goal(u, goal_move(to.x, to.y), 0, 0x1F40);
}
internal vec2 sc_pos(ee_unit *u) { return v2((float)unit_get_x(u) + 0.5f, (float)unit_get_y(u) + 0.5f); }
internal vec2 sc_toward(vec2 from, vec2 to, float d) {   // d tiles from from towards to (away from it: d < 0)
    float l = sqrtf(vec2_dist2(from, to));
    return l < 0.01f ? from : v2(from.x + (to.x - from.x) / l * d, from.y + (to.y - from.y) / l * d);
}
// under a defence's cover while the army is too weak to take it on (cover.c cv_enemy_def: its range + 1)
internal int sc_covered(ee_player *pa, ee_unit *u) { return !g_sc.bold && cv_enemy_def(pa, unit_get_tile(u)); }
// THE BODY: the middle of the densest group (the one with the most others within SC_GATHER, they and it averaged) - an
// average of all would put it between the front and a new wave at home, and the front would walk back to it
internal vec2 sc_body(ee_unit *const *l, int n) {
    int best = -1, bn = -1;
    for (int i = 0; i < n; i++) {
        int c = 0;
        vec2 p = sc_pos(l[i]);
        for (int j = 0; j < n; j++) c += vec2_dist2(sc_pos(l[j]), p) <= (float)(SC_GATHER * SC_GATHER);
        if (c > bn) { bn = c; best = i; }
    }
    vec2 at = sc_pos(l[best]), m = v2(0, 0);
    int c = 0;
    for (int j = 0; j < n; j++) { vec2 q = sc_pos(l[j]); if (vec2_dist2(q, at) <= (float)(SC_GATHER * SC_GATHER)) { m.x += q.x; m.y += q.y; c++; } }
    return v2(m.x / (float)c, m.y / (float)c);
}
internal void screen_pass(uint32_t now) {
    static struct w_scan mine, foe, bld, civ;
    static ee_unit *arch[1024], *scr[1024], *thr[1024], *prey[1024];
    ee_player *pa = game_player(g_sc.a);
    if (!pa || !game_player(g_sc.d)) return;
    units_of(g_sc.a, 0, &mine);
    units_of(g_sc.d, 0, &foe);
    units_of(g_sc.d, 1, &bld);
    units_of(g_sc.d, 2, &civ);
    int na = 0, ns = 0, nt = 0, np = 0;
    for (int i = 0; i < mine.n; i++) {
        ee_unit *u = mine.u[i];
        if (!unit_on_map(u) || is_ship_or_air(unit_get_type_data(u))) continue;
        unit_set_stance(u, 1);   // stand ground: where it is sent, no chase of its own
        if (unit_range(u) >= SC_RANGED) arch[na++] = u; else scr[ns++] = u;
    }
    if (!na && !ns) return;
    vec2 mid = na ? sc_body(arch, na) : sc_body(scr, ns);
    vec2 home = v2((float)g_sc.hx + 0.5f, (float)g_sc.hy + 0.5f);
    // BOLD: the whole army against D's defences within SC_BOLD_R of its middle and the soldiers within SC_LOOK - a player
    // takes a lone tower down with a few dozen, and waits before a row of them
    st_side_clear(&g_sc_own); st_side_clear(&g_sc_foe);
    int defs = 0;
    for (int k = 0; k < bld.n; k++) { float rg, at; if (unit_is_built(bld.u[k]) && defence_stats(bld.u[k], &rg, &at) && at > 0 && vec2_dist2(sc_pos(bld.u[k]), mid) <= (float)(SC_BOLD_R * SC_BOLD_R)) { st_side_add(&g_sc_foe, bld.u[k]); defs++; } }
    if (defs) {
        for (int i = 0; i < na; i++) st_side_add(&g_sc_own, arch[i]);
        for (int i = 0; i < ns; i++) st_side_add(&g_sc_own, scr[i]);
        for (int k = 0; k < foe.n; k++) if (unit_on_map(foe.u[k]) && vec2_dist2(sc_pos(foe.u[k]), mid) <= (float)(SC_LOOK * SC_LOOK)) st_side_add(&g_sc_foe, foe.u[k]);
    }
    g_sc.bold = defs && st_ratio(&g_sc_own, &g_sc_foe) >= SC_BOLD;
    // the threats: D's soldiers near an archer that beat an archer one against one
    int near_foe = 0, near_def = 0;
    for (int k = 0; k < foe.n && nt < 1024; k++) {
        ee_unit *f = foe.u[k];
        if (!unit_on_map(f)) continue;
        vec2 fp = sc_pos(f);
        near_foe += vec2_dist2(fp, mid) <= (float)(SC_LOOK * SC_LOOK);
        // PREY: one the screen beats one against one, near the army (enemy archers and slingers: the archers only trade)
        if (ns && vec2_dist2(fp, mid) <= (float)(SC_LEASH * SC_LEASH) && sc_kill_s(scr[0], f) < sc_kill_s(f, scr[0]) && !sc_covered(pa, f)) prey[np++] = f;
        for (int i = 0; i < na; i++)
            if (vec2_dist2(fp, sc_pos(arch[i])) <= (float)(SC_THREAT * SC_THREAT)) {
                if (sc_kill_s(f, arch[i]) < sc_kill_s(arch[i], f) && !sc_covered(pa, f)) thr[nt++] = f;
                break;
            }
    }
    g_sc.threats += (unsigned)nt;
    for (int k = 0; k < bld.n && !near_def; k++) { float rg, at; near_def = unit_is_built(bld.u[k]) && defence_stats(bld.u[k], &rg, &at) && at > 0 && vec2_dist2(sc_pos(bld.u[k]), mid) <= (float)(SC_LOOK * SC_LOOK); }
    // A LOST FIGHT: back home for a while
    if ((near_foe || near_def) && now >= g_sc.back_until) {
        st_side_clear(&g_sc_own); st_side_clear(&g_sc_foe);
        for (int i = 0; i < na; i++) st_side_add(&g_sc_own, arch[i]);
        for (int i = 0; i < ns; i++) if (vec2_dist2(sc_pos(scr[i]), mid) <= (float)(SC_LOOK * SC_LOOK)) st_side_add(&g_sc_own, scr[i]);
        for (int k = 0; k < foe.n; k++) if (unit_on_map(foe.u[k]) && vec2_dist2(sc_pos(foe.u[k]), mid) <= (float)(SC_LOOK * SC_LOOK)) st_side_add(&g_sc_foe, foe.u[k]);
        for (int k = 0; k < bld.n; k++) { float rg, at; if (unit_is_built(bld.u[k]) && defence_stats(bld.u[k], &rg, &at) && at > 0 && vec2_dist2(sc_pos(bld.u[k]), mid) <= (float)(SC_LOOK * SC_LOOK)) st_side_add(&g_sc_foe, bld.u[k]); }
        if (st_ratio(&g_sc_own, &g_sc_foe) < SC_LOSE) { g_sc.back_until = now + SC_BACK_MS; g_sc.retreats++; }
    }
    if (now < g_sc.back_until) {
        for (int i = 0; i < na; i++) sc_order_move(arch[i], v2(home.x + (float)(i % 5) - 2.0f, home.y + (float)(i / 5 % 5) - 2.0f));
        for (int i = 0; i < ns; i++) sc_order_move(scr[i], v2(home.x + (float)(i % 5) - 2.0f, home.y + 3.0f + (float)(i / 5 % 5)));
        return;
    }
    // THE OBJECTIVE: D's nearest soldier, else (bold) the nearest defence, else citizen, else building out of a
    // defence's cover (all when bold)
    ee_unit *obj = NULL;
    float best = (float)(SC_FAR * SC_FAR);
    for (int k = 0; k < foe.n; k++) { float d2 = vec2_dist2(sc_pos(foe.u[k]), mid); if (unit_on_map(foe.u[k]) && d2 < best && (g_sc.bold || !cv_enemy_def(pa, unit_get_tile(foe.u[k])))) { best = d2; obj = foe.u[k]; } }
    int obj_def = 0;
    best = (float)(SC_BOLD_R * SC_BOLD_R);
    if (!obj && g_sc.bold) for (int k = 0; k < bld.n; k++) { float rg, at, d2 = vec2_dist2(sc_pos(bld.u[k]), mid); if (d2 < best && unit_is_built(bld.u[k]) && defence_stats(bld.u[k], &rg, &at) && at > 0) { best = d2; obj = bld.u[k]; obj_def = 1; } }
    for (int pass = 0; pass < 2 && !obj; pass++) {
        const struct w_scan *s = pass ? &bld : &civ;
        best = 1e12f;
        for (int k = 0; k < s->n; k++) {
            float d2 = vec2_dist2(sc_pos(s->u[k]), mid);
            if (d2 < best && unit_on_map(s->u[k]) && (g_sc.bold || !cv_enemy_def(pa, unit_get_tile(s->u[k])))) { best = d2; obj = s->u[k]; }
        }
    }
    vec2 front = obj ? sc_pos(obj) : mid;   // which way the enemy is
    vec2 back = obj ? sc_toward(mid, front, -(float)SC_BEHIND) : sc_toward(mid, home, (float)SC_BEHIND);
    // THE SCREEN
    for (int i = 0; i < ns; i++) {
        ee_unit *u = scr[i], *t = NULL;
        vec2 p = sc_pos(u);
        float bd = 1e12f;
        if ((float)unit_get_hp(u) >= SC_HURT * (float)unit_hp_max(u))
            for (int k = 0; k < nt; k++) {
                float d2 = vec2_dist2(sc_pos(thr[k]), p);
                if (d2 < bd && vec2_dist2(sc_pos(thr[k]), mid) <= (float)(SC_LEASH * SC_LEASH)) { bd = d2; t = thr[k]; }
            }
        if (!t && (float)unit_get_hp(u) >= SC_HURT * (float)unit_hp_max(u))
            for (int k = 0; k < np; k++) { float d2 = vec2_dist2(sc_pos(prey[k]), p); if (d2 < bd) { bd = d2; t = prey[k]; } }
        if (!t && obj_def) t = obj;   // bold: everyone at the tower
        if (sc_covered(pa, u)) { g_sc.covers++; sc_order_move(u, sc_toward(p, home, (float)SC_STEP)); }
        else if (t) sc_order_attack(u, t);
        else if (vec2_dist2(p, back) > 4.0f) sc_order_move(u, v2(back.x + (float)(i % 3) - 1.0f, back.y + (float)(i / 3 % 3) - 1.0f));
    }
    // THE ARCHERS
    int advance = obj && !near_foe;
    vec2 step = advance ? sc_toward(mid, front, (float)SC_STEP) : mid;
    if (advance && cv_enemy_def(pa, iv2((int)step.x, (int)step.y)) && !g_sc.bold) advance = 0;   // not into a defence's cover
    if (advance) g_sc.advances++;
    for (int i = 0; i < na; i++) {
        ee_unit *u = arch[i], *k_from = NULL, *t = NULL;
        vec2 p = sc_pos(u);
        float rg = unit_range(u) + 2.0f, bd = (float)(SC_KITE * SC_KITE);
        for (int k = 0; k < nt; k++) {
            float d2 = vec2_dist2(sc_pos(thr[k]), p);
            if (d2 > bd) continue;
            int held = 0;   // a screen unit at it: keep shooting (a Bowman is no faster than a Maceman, kiting it never shoots)
            for (int j = 0; j < ns && !held; j++) held = vec2_dist2(sc_pos(scr[j]), sc_pos(thr[k])) <= 2.0f * 2.0f;
            if (!held) { bd = d2; k_from = thr[k]; }
        }
        if (k_from) { g_sc.kites++; sc_order_move(u, sc_toward(p, sc_pos(k_from), -(float)SC_STEP)); continue; }
        if (sc_covered(pa, u)) { g_sc.covers++; sc_order_move(u, sc_toward(p, home, (float)SC_STEP)); continue; }
        ee_goal *g = unit_get_goal(u);
        ee_unit *cur = g && !strcmp(rtti_name(g), "EEUGAttackUnit@@") ? goal_get_target(g) : NULL;
        if (cur && unit_alive(cur) && unit_owner_index(cur) == g_sc.d && vec2_dist2(sc_pos(cur), p) <= rg * rg && !sc_covered(pa, cur)) continue;
        bd = rg * rg;
        for (int k = 0; k < foe.n; k++) { float d2 = vec2_dist2(sc_pos(foe.u[k]), p); if (d2 <= bd && unit_on_map(foe.u[k]) && !sc_covered(pa, foe.u[k])) { bd = d2; t = foe.u[k]; } }
        if (!t && obj_def && vec2_dist2(front, p) <= rg * rg) t = obj;   // bold: the tower before what it covers
        for (int pass = 0; pass < 2 && !t; pass++) {   // else a citizen in range, else a building
            const struct w_scan *s = pass ? &bld : &civ;
            bd = rg * rg;
            for (int k = 0; k < s->n; k++) { float d2 = vec2_dist2(sc_pos(s->u[k]), p); if (d2 <= bd && unit_on_map(s->u[k]) && !sc_covered(pa, s->u[k])) { bd = d2; t = s->u[k]; } }
        }
        if (!t && obj && vec2_dist2(front, p) <= rg * rg) t = obj;
        if (t) { sc_order_attack(u, t); continue; }
        if (vec2_dist2(p, mid) > (float)(SC_GATHER * SC_GATHER)) sc_order_move(u, mid);
        else if (advance) sc_order_move(u, v2(p.x + step.x - mid.x, p.y + step.y - mid.y));
    }
    if (g_log && g_autotest && now - g_sc.logged >= 60000) {
        g_sc.logged = now;
        uint32_t ka[KC_N], kd[KC_N];
        kills_by_class(g_sc.a, g_sc.d, ka); kills_by_class(g_sc.d, g_sc.a, kd);
        os_lock_enter(&g_lock);
        fprintf(g_log, "# screen: P%d at %.1f min: %d archers, %d screen at %.0f,%.0f%s | so far threats met %u, kites %u, out of cover %u, advances %u, retreats %u, orders %u | P%d destroyed of P%d soldiers %u citizens %u buildings %u, P%d of P%d soldiers %u\n",
                g_sc.a, now / 60000.0, na, ns, mid.x, mid.y, now < g_sc.back_until ? " (pulling back)" : g_sc.bold ? " (bold)" : "", g_sc.threats, g_sc.kites, g_sc.covers, g_sc.advances, g_sc.retreats, g_sc.orders,
                g_sc.a, g_sc.d, ka[KC_SOLDIERS], ka[KC_CITIZENS], ka[KC_BUILDINGS] + ka[KC_LIGHT], g_sc.d, g_sc.a, kd[KC_SOLDIERS]);
        os_lock_leave(&g_lock);
    }
}
internal void cmd_screen(char *out, const char *args) {
    int a, d, x = -1, y = -1;
    if (!strncmp(args, "off", 3)) { g_sc.a = g_sc.d = -1; REPLY("screen: off\n"); return; }
    if (sscanf(args, "%d %d %d %d", &a, &d, &x, &y) < 2 || a < 0 || a > PLAYERS_MAX || d < 0 || d > PLAYERS_MAX || a == d) {
        REPLY("error: usage: screen A D [x y] | off\n"); return;
    }
    ee_player *pa = game_player(a), *pd = game_player(d);
    if (!pa || !pd) { REPLY("error: no player %d or %d\n", a, d); return; }
    if (player_get_stance(pa, d) != 1) set_diplomacy(pa, pd, 1, 0);   // 1 = enemy
    if (player_get_stance(pd, a) != 1) set_diplomacy(pd, pa, 1, 0);
    if (x < 0) {   // home: A's Town Center, else any building of its
        static struct w_scan b;
        units_of(a, 1, &b);
        for (int i = 0; i < b.n; i++) if (x < 0 || unit_type_id(b.u[i]) == UT(B_TOWN_CENTER)) { x = unit_get_x(b.u[i]); y = unit_get_y(b.u[i]); }
        if (x < 0) { REPLY("error: P%d has no buildings, give x y\n", a); return; }
    }
    memset(&g_sc, 0, sizeof g_sc);
    g_sc.a = a; g_sc.d = d; g_sc.hx = x; g_sc.hy = y; g_sc.t = g_sc.logged = game_time();
    screen_pass(g_sc.t);
    REPLY("screen: P%d's archers with a horse screen against P%d, home %d,%d\n", a, d, x, y);
}
internal void screen_tick(uint32_t now) {
    if (g_sc.d < 0) return;
    if (now < g_sc.t) { g_sc.a = g_sc.d = -1; return; }   // a new game
    if (now - g_sc.t < SC_TICK) return;
    g_sc.t = now;
    screen_pass(now);
}
