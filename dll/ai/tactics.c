// IN THE FIGHT - which enemy each soldier of an AI goes for, once it is in a fight (while the game's computer player is
// off). The game's unit behaviour takes the nearest enemy, and the managers only send soldiers somewhere (stations.c's
// attack-moves). The player 2026-12-28, on his early Bowmen and Horsemen: "the horseman are only there to deven the
// archers, horses pull back and let the archer handle sperman for example, only stepping in whern something gets close
// the archers arent strong against" - against that each AI soldier walked into the arrows and met the horses one by
// one (tests/scenarios/rush_screen.eeai, the scripted opponent dll/test/landop.c). And, of the same opponent: "maybe
// integrating that offensive tactical skill is worth integrating into the main ai" - so this is the AI's side of it,
// for its defence and its pushes alike.
// Every TC_EVERY per AI, each land soldier of its on the map (no siege weapon or ram: they go for buildings) with an
// enemy land soldier it can hurt within its range + TC_REACH:
// - THE SCREEN (bit 2; the player's own way with archers and horses, dll/test/landop.c): an archer (range 2 or more)
//   with a threat - a melee unit that kills it sooner than it kills that, or one it can't hurt - within TC_KITE that no
//   melee unit of its own stands within TC_HELD of, steps back to TC_BEHIND behind its nearest melee within TC_SCREEN_R
//   (seen from the threat), else TC_STEP away when it is the faster (a Bowman is no faster than a Maceman: kiting it,
//   it never shoots). Its melee count an enemy within TC_GUARD_R of one of its archers TC_GUARD times.
// - LEFT TO ITS FIGHT: one with an enemy it can hurt in its reach gets no order, whatever stands further off: each order
//   breaks off the blow it is at (until 2026-12-31 it was sent at a better one at once - about every 3 s: in the same
//   places, at the same enemies, the army did about a fifth less damage). So an archer is never sent at a target.
// - THE LEASH: one of an army held back at its defences (stations.c DEFEND TOGETHER) goes only for who comes there, and
//   back there when it was drawn off and no melee unit is at it.
// - LET THEM COME: melee with none in reach goes to an archer (they stay off) or to one that is at its own already
//   (within TC_JOIN of one of them); who else comes is met by all at once where they stand.
// - THE TARGET: of those, that it sees (attack.c seen_by), on its land, and not under an enemy defence's cover (cover.c
//   cv_enemy_def) unless it stands under one itself, the one whose damage a second against it is largest for the time
//   it takes to get there and kill it (stats.c st_shot, the reload; its hit points left). One running from it - further
//   off than at the last look and beyond its reach + 1 - counts a third (Bowmen stepping back are never caught).
// - THE SWITCH: sent there when it isn't on it already and it is worth TC_SWITCH times its current one (its attack
//   goal's target; one that is none of those is worth nothing). Claimed at CLP_HOLD for TC_HOLD (claims.c CLW_TACTICS):
//   the managers' moves wait meanwhile, survival (FALL BACK TO COVER, healing) and repair go first.
// "# tactics:" a minute per AI: soldiers in a fight, sent at a target - a better one, a runner dropped, one under cover
// dropped - and what they were sent at by kind (melee at ranged, at cavalry ...). [autotest] v_tactics for the variant
// players: 0 without it, 1 without the screen.
// MEASURED 2026-12-31, the fight alone (scripts/test/mixed_fight.sh: 10 Bowmen with 6 Horsemen, 12 Macemen or 12
// Spearmen before their town against five attackers of the same price, ~1420): what is left of its own less what is
// left of the attackers', against no tactics at all, a fight - 24 seeds none of it was tuned on: +66 (se 17), without
// the screen +18 (16), the rule before -112 (20) - that one lost 300 to 450 to Macemen with infantry beside the
// Bowmen and won only against archers; 24 more seeds: +55 (15), without the screen +25 (14). Tried and dropped there: melee kept by its archers until something comes close
// (+6 (16) over the rule before), an order only for one worth three times as much (level with none).
// In whole games against the rule before: archers with a horse screen (rush_screen.eeai, game_seed 1-60) level - the AI
// lost 57.5 soldiers, +0.6 (2.5), destroyed 84.9, -4.4 (4.1), and had 25.2, -4.3 (2.0), at the end, the last 30 seeds
// alone -1.6 (2.7); between AIs, 60 min, mirrored, B - A losses -4.5 (4.6) and -0.1 (1.3) from the Copper Age (Continental,
// Plains, 20 games each), +4.5 (4.5) from the Middle Ages (60).
// Earlier, 2026-12-29, the rule before against none: 81 (se 7) lost against 98 (12) at rush_screen's 9th wave, level
// between AIs.
// Its cost (the log's "its looks took"): on the player's save zz_drip (~280 soldiers a side, minute 150 to 156) 0.33 s
// of the CPU per AI in 5.5 game minutes - the cover look only for a candidate that would be chosen (else it scanned
// 12 tiles round every enemy near every soldier).
#define TC_EVERY 1000u
#define TC_REACH 5.0f
#define TC_SWITCH 1.3f
#define TC_HOLD 3000u
#define TC_RUNNER 3.0f
#define TC_KITE 3.0f      // THE SCREEN: an archer steps back from a threat this near
#define TC_HELD 2.0f      // ... unless a melee unit of its own is this near the threat
#define TC_SCREEN_R 8.0f  // ... to behind its nearest melee within this many tiles
#define TC_BEHIND 2.0f    // ... this far behind it, seen from the threat
#define TC_STEP 3.0f      // ... else this far away, when it is the faster
#define TC_GUARD_R 3.0f   // melee: an enemy this near one of its own archers
#define TC_GUARD 2.0f     // ... counts this many times
#define TC_JOIN 2.0f      // LET THEM COME: an enemy this near one of its own is in the fight already
#define TC_MEM 8192   // LIMIT: a hash by serial of the last look's target and distance; a collision only forgets a runner
internal int g_tac_on = 3, g_v_tac = -1;   // bits: 1 THE TARGET, 2 THE SCREEN
internal struct { uint32_t t, log_t; unsigned fight, sent, better, runner, cover, kites, guards, home, kinds[3][3]; int64_t cost; } g_tac[PLAYER_SLOTS];   // cost: its looks' time, counter ticks
internal struct { int uid, tid; float d; } g_tac_mem[TC_MEM];
// for the log: 0 melee, 1 ranged, 2 cavalry (melee on a horse: armies.c ar_fast)
internal int tc_kind(ee_unit *u) { return unit_range(u) >= 2.0f ? 1 : ar_fast(unit_get_type_data(u)) ? 2 : 0; }
// seconds for a to kill t (its damage a shot against t, its reload; t's hit points left); 0: it can't hurt t
internal float tc_kill_s(ee_unit *a, ee_unit *t) {
    int sh = st_shot(a, t);
    return sh > 0 ? (float)unit_get_hp(t) * st_reload_t(unit_get_type_data(a), unit_get_stats(a)) / (float)sh : 0.0f;
}
internal float tc_dps(ee_unit *a, ee_unit *t) {
    int sh = st_shot(a, t);
    return sh > 0 ? (float)sh / st_reload_t(unit_get_type_data(a), unit_get_stats(a)) : 0.0f;
}
// what t is worth to u as a target: t's damage a second against u over the seconds to get there and kill it
internal float tc_worth(ee_unit *u, ee_unit *t, float d) {
    float k = tc_kill_s(u, t);
    if (k <= 0.0f) return 0.0f;
    float sp = unit_speed(u), walk = d - unit_range(u);
    float travel = walk > 0.0f && sp > 0.1f ? walk / sp : 0.0f;
    return (tc_dps(t, u) + 0.1f) / (k + travel);   // + 0.1: one that can't hurt u is still worth killing
}
internal int tc_soldier(ee_unit_type *td) {
    int ty = unit_type_get_id(td);
    return tv_own_soldier(td) && !is_siege(ty) && !is_ram(ty) && unit_type_get_attack(td) > 0;
}
struct tc_cand { ee_unit *e; float d, w; vec2 q; };
// THE SCREEN (bit 2): a threat to an archer - a melee unit that kills it sooner than it kills that (or that it can't hurt)
internal int tc_threat(ee_unit *u, ee_unit *e) {
    if (unit_range(e) >= 2.0f || tc_dps(e, u) <= 0.0f) return 0;
    float mine = tc_kill_s(u, e);
    return mine <= 0.0f || tc_kill_s(e, u) < mine;
}
internal int dt_held(unsigned idx, ee_unit *u, unsigned land, ivec2 *at);   // stations.c DEFEND TOGETHER
internal void tactics_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    int bits = PV(idx, g_v_tac, g_tac_on);
    if (!bits) return;
    if (now < g_tac[idx].t) memset(&g_tac[idx], 0, sizeof g_tac[idx]);   // a new game
    if (g_tac[idx].t && now - g_tac[idx].t < TC_EVERY) return;
    g_tac[idx].t = now ? now : 1;
    LARGE_INTEGER t0, t1, fq;
    os_perf_count(&t0);
    static struct tc_cand *cand;
    static vec2 *own_r, *own_m;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !tc_soldier(td)) continue;
        ivec2 at = unit_get_tile(u);
        vec3 p3 = unit_get_pos(u);
        vec2 p = vec3_xy(p3);
        float reach = unit_range(u) + TC_REACH;
        int self_cov = -1, sid = unit_get_serial(u), ranged = unit_range(u) >= 2.0f, nc = 0, nr = 0, nm = 0;
        unsigned land = area_id(at, 2);
        for (struct grid_it it = grid_it_box(at.x, at.y, (int)reach + 1, 1); grid_it_next(&it); ) {
            ee_unit *e = it.u;
            if (e == u || !tc_soldier(it.td) || !unit_alive(e) || !unit_on_map(e)) continue;
            vec2 q = vec3_xy(unit_get_pos(e));
            float d = sqrtf(vec2_dist2(p, q));
            if (d > reach) continue;
            if (unit_get_owner(e) == pl) {   // its own near it, for THE SCREEN and LET THEM COME
                if (unit_range(e) >= 2.0f) list_add(own_r, nr, q); else list_add(own_m, nm, q);
                continue;
            }
            if (!is_enemy(pl, unit_get_owner(e)) || !seen_by(e, pl) || area_id(unit_get_tile(e), 2) != land) continue;
            float w = tc_worth(u, e, d);
            if (w <= 0.0f && !(ranged && (bits & 2))) continue;   // an archer keeps what it can't hurt: it may step back from it
            list_add(cand, nc, (struct tc_cand){ e, d, w, q });
        }
        if (!nc) continue;
        g_tac[idx].fight++;
        // THE LEASH (stations.c DEFEND TOGETHER): held back, it stays by the place and goes for who comes there
        ivec2 hp = iv2(0, 0);
        int leash = dt_held(idx, u, land, &hp);
        vec2 hq = v2((float)hp.x + 0.5f, (float)hp.y + 0.5f);
        if (leash && vec2_dist2(p, hq) > (float)(leash * leash)) {
            int hit = 0;
            for (int k = 0; k < nc && !hit; k++) hit = cand[k].w > 0.0f && cand[k].d <= unit_range(u) + 0.5f && unit_range(cand[k].e) < 2.0f;   // a melee one at it: it fights
            if (!hit) {
                if (!goal_near(u, hq.x, hq.y, 3.0f) && cl_take(u, CLP_HOLD, CLW_TACTICS, TC_HOLD) && unit_goal(u, goal_move(hq.x, hq.y), 0, 0x1F40)) g_tac[idx].home++;
                continue;
            }
        }
        // THE SCREEN: an archer steps back from a threat within TC_KITE that none of its own melee holds - to behind its
        // nearest melee, else away from it if it is the faster (a Bowman kiting a Maceman never shoots)
        if ((bits & 2) && ranged) {
            const struct tc_cand *th = NULL;
            for (int k = 0; k < nc; k++) {
                if (cand[k].d > TC_KITE || (th && cand[k].d >= th->d) || !tc_threat(u, cand[k].e)) continue;
                int held = 0;
                for (int m = 0; m < nm && !held; m++) held = vec2_dist2(own_m[m], cand[k].q) <= TC_HELD * TC_HELD;
                if (!held) th = &cand[k];
            }
            if (th) {
                int go = 0, mi = -1;
                vec2 to = p;
                float md = TC_SCREEN_R * TC_SCREEN_R;
                for (int m = 0; m < nm; m++) { float d2 = vec2_dist2(own_m[m], p); if (d2 < md) { md = d2; mi = m; } }
                if (mi >= 0) {   // behind its melee, seen from the threat
                    vec2 a = vec2_sub(own_m[mi], th->q);
                    float l = vec2_len(a);
                    if (l > 0.1f) { to = vec2_add(own_m[mi], vec2_scale(a, TC_BEHIND / l)); go = 1; }
                } else if (unit_speed(u) > unit_speed(th->e) * 1.05f) {
                    vec2 a = vec2_sub(p, th->q);
                    float l = vec2_len(a);
                    if (l > 0.1f) { to = vec2_add(p, vec2_scale(a, TC_STEP / l)); go = 1; }
                }
                if (go && cl_take(u, CLP_HOLD, CLW_TACTICS, TC_HOLD) && unit_goal(u, goal_move(to.x, to.y), 0, 0x1F40)) { g_tac[idx].kites++; continue; }
            }
        }
        if (!(bits & 1) || ranged) continue;
        // LEFT TO ITS FIGHT
        float in = unit_range(u) + 1.0f;
        int busy = 0;
        for (int k = 0; k < nc && !busy; k++) busy = cand[k].w > 0.0f && cand[k].d <= in;
        if (busy) continue;
        // THE TARGET
        ee_goal *g = unit_get_goal(u);
        ee_unit *cur = g && goal_is_attack(g) ? goal_get_target(g) : NULL, *best = NULL;
        float best_w = 0.0f, cur_w = 0.0f;
        int guard = 0;
        for (int k = 0; k < nc; k++) {
            ee_unit *e = cand[k].e;
            float w = cand[k].w, d = cand[k].d;
            if (w <= 0.0f || (leash && vec2_dist2(cand[k].q, hq) > (float)(leash * leash))) continue;
            int go = unit_range(e) >= 2.0f;   // LET THEM COME
            for (int m = 0; m < nm && !go; m++) go = vec2_dist2(own_m[m], cand[k].q) <= TC_JOIN * TC_JOIN;
            for (int m = 0; m < nr && !go; m++) go = vec2_dist2(own_r[m], cand[k].q) <= TC_JOIN * TC_JOIN;
            if (!go) continue;
            int gd = 0;   // THE SCREEN: melee at one by an archer of its own
            if (bits & 2) for (int r = 0; r < nr && !gd; r++) gd = vec2_dist2(own_r[r], cand[k].q) <= TC_GUARD_R * TC_GUARD_R;
            if (gd) w *= TC_GUARD;
            if ((e == cur || w > best_w) && cv_enemy_def(pl, unit_get_tile(e))) {   // only for one that counts: a cover look scans 12 tiles
                if (self_cov < 0) self_cov = cv_enemy_def(pl, at);
                if (!self_cov) { if (e == cur) g_tac[idx].cover++; continue; }
            }
            int slot = unit_get_serial(e) * 31 + sid;
            slot &= TC_MEM - 1;
            if (g_tac_mem[slot].uid == sid && g_tac_mem[slot].tid == unit_get_serial(e) && d > g_tac_mem[slot].d + 0.5f && d > unit_range(u) + 1.0f) {
                w /= TC_RUNNER;   // running from it
                if (e == cur) g_tac[idx].runner++;
            }
            g_tac_mem[slot].uid = sid; g_tac_mem[slot].tid = unit_get_serial(e); g_tac_mem[slot].d = d;
            if (e == cur) cur_w = w;
            if (w > best_w) { best_w = w; best = e; guard = gd; }
        }
        if (!best || best == cur || best_w < cur_w * TC_SWITCH) continue;
        if (!cl_take(u, CLP_HOLD, CLW_TACTICS, TC_HOLD)) continue;
        if (!unit_goal(u, goal_attack(u, best), 0, 0x1F40)) continue;
        g_tac[idx].sent++;
        if (cur_w > 0.0f) g_tac[idx].better++;
        g_tac[idx].guards += (unsigned)guard;
        g_tac[idx].kinds[tc_kind(u)][tc_kind(best)]++;
    }
    os_perf_count(&t1);
    g_tac[idx].cost += t1.QuadPart - t0.QuadPart;
    if (g_log && now - g_tac[idx].log_t >= 60000) {
        g_tac[idx].log_t = now;
        const unsigned (*k)[3] = g_tac[idx].kinds;
        os_perf_freq(&fq);
        log_locked("# tactics: P%u at %.1f min: soldier looks in a fight %u, sent at a target %u (instead of a worse one %u) | dropped: a runner %u, under cover %u | the screen: archers stepped back %u, melee sent at one by its archers %u | held back, called back %u | melee at melee/ranged/cavalry %u/%u/%u, ranged at %u/%u/%u, cavalry at %u/%u/%u | its looks took %.0f ms so far\n",
                   idx, now / 60000.0, g_tac[idx].fight, g_tac[idx].sent, g_tac[idx].better, g_tac[idx].runner, g_tac[idx].cover, g_tac[idx].kites, g_tac[idx].guards, g_tac[idx].home,
                   k[0][0], k[0][1], k[0][2], k[1][0], k[1][1], k[1][2], k[2][0], k[2][1], k[2][2], fq.QuadPart ? (double)g_tac[idx].cost * 1000.0 / (double)fq.QuadPart : 0.0);
    }
}
internal void tactics_install(const char *autotest_ini) {
    if (autotest_ini) g_v_tac = ini_int("autotest", "v_tactics", -1, autotest_ini);
}
