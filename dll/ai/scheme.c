// THE SCHEME (the player 2026-12-26, of a neighbour's towers on their land in peace - a bug, gone since: "having an ai scheme
// and bring towers and army in position under peace could be intrestinmg tough"; to the plan below: "yes"). Until now an
// AI that turned on a player at peace did it on the spot (diplo.c PEACE BROKEN), its army wherever it stood. Now it may
// prepare first and in secret - me.scheme(p), a deed as any (ai/deeds.c): whom and how often is its personality's
// (mod/computer.eeai end_peace, attitude.scheme):
// - WHERE: a territory of its own, on its own side of the border (nothing goes up on theirs: build.c bd_spot_on), beside
//   the land territory with the most of what holds ground of theirs it has seen (sch_place).
// - GATHERING: that territory wants twice as much of the force as all others' wishes together, an attack on it aside (produce.c
//   SHARES), and no push starts elsewhere (stations.c - a territory that pushes gives nobody: Temur, a third of his army
//   out at another player's, stood at 99 of 300 soldiers there and gave up; one that began before, or a vassal's aid, keeps
//   what is with it and hands on who is nearer the border, as long as it is judged SN_PUSH to one: sn_give): soldiers are stationed there, SCH_BACK tiles short of the border on the way to them (sch_spot; from as far as to a
//   territory under attack: stations.c sn_give), and a share too far from its production brings a Barracks of its own. The
//   border towers go to the edge towards them first (territories.c BORDER TOWERS). Under the bar with what it has, its soldiers
//   come before its savings (econ.c soldiers_first).
// - READY: SCH_MIN soldiers there and more, SCH_BAR times what it knows of them round the nearest place of theirs
//   (soldiers and defences it sees), and its whole army no weaker than theirs: it breaks the peace (line break_peace) -
//   the soldiers stay for SCH_STRIKE_MS, the push from there is stations.c's.
//   Come no SCH_GAIN further for SCH_STALL_MS, SCH_SOME times is enough, unless it was SCH_GAIN stronger before.
// - THE SIGNS: the soldiers and towers at the border; and once they have seen SCH_SEEN of its soldiers there, or it is two thirds of
//   the way to its strike, it explains itself, once, asked or not (line excuse_buildup): who sees nothing coming hears that.
// - CALLED OFF, without a word: they are on their guard (for SCH_STALL_MS no SCH_GAIN stronger against what stands on
//   their side, and not SCH_SOME times: towers and soldiers at the border keep up with it), or it can't bring enough, it thinks better of them (its attitude.war for how it sees them 0 - gifts, treaties), they pay it, it gave in to a
//   threat of theirs, they are its allies or its side's, it is at war with someone no weaker than itself. Then none against them for SCH_AGAIN_MS.
// - A FRIEND'S WARNING (the player 2026-12-26: "yes, add that"): an AI that has seen SCH_SEEN of the soldiers there and a third
//   of them at once - with its own eyes, or its allies' - may tell a human they gather against: me.warn_of(p, q), a deed;
//   whom it cares for enough is its personality's (mod/computer.eeai warn_friends, attitude.warn). One warning a
//   scheme, from whoever is first (line warn_of_buildup), with one flare on their minimap where the soldiers stand.
//   It never takes an ordinary garrison for one: only a real scheme is told of.
// Not over water: no place, and the deed gives false (the peace ends as before). Tests: diplo scheme A [B]; "# scheme:" lines.
#define SCH_BAR 1.5f
#define SCH_SOME 1.2f
#define SCH_MIN 6
#define SCH_SEEN 4
#define SCH_BACK 4
#define SCH_GAIN 1.15f
#define SCH_STALL_MS 300000u
#define SCH_STRIKE_MS 300000u
#define SCH_AGAIN_MS 900000u
internal struct sch_st {   // [ai], saved
    uint32_t since, best_t, struck_t, off_t[PLAYER_SLOTS];     // since when; its last gain; the war begun; [j]: the last one against j over
    float ratio, best;                                         // it against what it knows of them there, evened out over a minute or so (they come and go in sight); the strongest it was, by SCH_GAIN
    int best_n;                                                // its soldiers there then
    ivec2 at, spot, aim;                                       // its territory's middle; where its soldiers stand; the place of theirs
    uint8_t j, excused, few, warned;                           // whom (0: none); few: more soldiers wanted; warned: who told them of it (0: nobody)
    player_set eyes;                                           // the AIs that have seen it gather
    uint16_t begun, struck, off;                               // the pipe's counts
} g_sch[PLAYER_SLOTS];
internal float army_power(int i) { float p = g_ws.power[i] - 30.0f * (float)g_ws.buildings[i]; return p > 0 ? p : 0; }   // its soldiers' hit points (diplo.c world_scan)
internal void sch_new_game(void) { memset(g_sch, 0, sizeof g_sch); }
internal int sch_on(int ai, int j) { return g_sch[pslot(ai)].j && g_sch[pslot(ai)].j == j; }
internal uint32_t sch_since(int ai, int j) { return sch_on(ai, j) ? g_sch[pslot(ai)].since : 0; }   // me.scheme_minutes
internal uint32_t sch_off_at(int ai, int j) { return g_sch[pslot(ai)].off_t[pslot(j)]; }           // me.scheme_off_minutes
internal int sch_few(unsigned idx) { return g_sch[pslot(idx)].j && g_sch[pslot(idx)].few; }   // econ.c soldiers_first
internal int sch_gathers(unsigned idx, int r) {   // produce.c: territory r is where it gathers
    struct sch_st *z = &g_sch[pslot(idx)];
    return z->j && (int)ter_near(z->at.x, z->at.y) == r;
}
internal int sch_gathering(unsigned idx) { return g_sch[pslot(idx)].j && !g_sch[pslot(idx)].struck_t; }   // stations.c: no push elsewhere meanwhile
internal int sch_edge(unsigned idx, ivec2 p) {   // territories.c: a border place on the way to them, nearer to them than its middle
    struct sch_st *z = &g_sch[pslot(idx)];
    return z->j && ter_near(p.x, p.y) == ter_near(z->at.x, z->at.y) && ivec2_dist2(p, z->aim) < ivec2_dist2(z->at, z->aim);
}
internal int sch_stands(unsigned idx, int r, ivec2 *p) {   // stations.c: where its soldiers stand in territory r
    if (!sch_gathers(idx, r)) return 0;
    *p = g_sch[pslot(idx)].spot;
    return 1;
}
// on the way from its territory's middle to them: SCH_BACK tiles short of where the territory ends
internal ivec2 sch_spot(ivec2 at, ivec2 aim) {
    float dx = (float)(aim.x - at.x), dy = (float)(aim.y - at.y), len = sqrtf(dx * dx + dy * dy);
    unsigned r = ter_near(at.x, at.y), land = area_id(at, 2);
    int n = 0;
    ivec2 last[SCH_BACK + 1];   // the last tiles passed, on its land
    for (int i = 0; i <= SCH_BACK; i++) last[i] = at;
    for (float d = 1; d < len; d += 1.0f, n++) {
        ivec2 q = iv2(at.x + (int)lroundf(dx * d / len), at.y + (int)lroundf(dy * d / len));
        if (ter_near(q.x, q.y) != r) break;
        if (area_id(q, 2) != land) continue;
        for (int i = SCH_BACK; i > 0; i--) last[i] = last[i - 1];
        last[0] = q;
    }
    return last[SCH_BACK];
}
// where AI ai would gather against j: 1, *at the middle of its territory, *aim their place (0: nowhere)
internal int sch_place(ee_player *pl, int ai, int j, ivec2 *at, ivec2 *aim) {
    static int held[PR_T];
    struct tv_st *s = &g_tv[pslot(ai)];
    ee_player *pj = player_at(j);
    int n = s->n < PR_T ? s->n : PR_T, best = -1, into = -1;
    long bs = 0;
    if (!pj || !n || s->version != g_ter.version) return 0;
    memset(held, 0, (size_t)n * sizeof *held);
    FOR_PLAYER_UNITS(u, pj) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !class_is_building(unit_type_get_class_id(td)) || !tv_holder(u, td) || !seen_by(u, pl)) continue;
        unsigned r = ter_near(unit_get_x(u), unit_get_y(u));
        if (r < (unsigned)n && !g_ter.t[r].water) held[r]++;
    }
    for (int r = 0; r < n; r++) {
        if (g_ter.t[r].water || s->t[r].role == TVR_NONE || s->t[r].state == TV_UNSAFE || held[r]) continue;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            struct ter_nb *nb = &g_ter.nb[g_ter.t[r].nb0 + k];
            if (nb->to >= (unsigned)n || g_ter.t[nb->to].water || !held[nb->to]) continue;
            long sc = (long)held[nb->to] * nb->len;
            if (sc > bs) bs = sc, best = r, into = (int)nb->to;
        }
    }
    if (best < 0) return 0;
    *at = g_ter.t[best].c;
    int bd = 0x7FFFFFFF;
    FOR_PLAYER_UNITS(u, pj) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !class_is_building(unit_type_get_class_id(td)) || !tv_holder(u, td) || !seen_by(u, pl)) continue;
        ivec2 p = unit_get_tile(u);
        int d = ivec2_dist2(p, *at);
        if ((int)ter_near(p.x, p.y) == into && d < bd) bd = d, *aim = p;
    }
    return 1;
}
// its soldiers gathered (*have) against what it sees of j round the place; *seen: those of them j sees
internal float sch_judge(ee_player *pl, ee_player *pj, struct sch_st *z, int *have, int *seen) {
    unsigned r = ter_near(z->at.x, z->at.y);
    st_side_clear(&g_sgs_own); st_side_clear(&g_sgs_foe);
    *have = *seen = 0;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !tv_own_soldier(td) || ter_near(unit_get_x(u), unit_get_y(u)) != r) continue;
        st_side_add(&g_sgs_own, u);
        ++*have;
        *seen += seen_by(u, pj) != 0;
    }
    FOR_PLAYER_UNITS(u, pj) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !seen_by(u, pl)) continue;
        float rg, att, d2 = (float)ivec2_dist2(unit_get_tile(u), z->aim);
        if (class_is_building(unit_type_get_class_id(td)) ? unit_is_built(u) && defence_stats(u, &rg, &att) && att > 0 && d2 <= (rg + 1) * (rg + 1)
                                                          : tv_own_soldier(td) && d2 <= SG_FOE * SG_FOE) st_side_add(&g_sgs_foe, u);
    }
    return st_ratio(&g_sgs_own, &g_sgs_foe);
}
// what ends AI ai's scheme against j, or keeps it from one (NULL: nothing)
internal const char *sch_against(ee_player *pl, int ai, int j, uint32_t now) {
    double war = 0;
    if (is_vassal(ai)) return "a vassal: its lord decides";
    const char *kept = g_offer_t[ai][j] || g_offer_t[j][ai] ? NULL : peace_kept(ai, j, now);
    if (kept) return kept;
    if (threat_paid(j, ai, now)) return "it gave in to a threat of theirs";
    if (peace_front(pl, ai)) return "at war with someone no weaker than itself";
    if (lc_minutes(ai, j, now) < 0 && regard_attitude(pl, ai, j, "war", &war) && war <= 0) return "as it sees them now they are not worth a war";
    return NULL;
}
internal const char *sch_refused(int ai, int j, uint32_t now) {   // ai/deeds.c: why it can't begin one (NULL: it can)
    ee_player *pl = player_at(ai);
    struct sch_st *z = &g_sch[pslot(ai)];
    ivec2 a, b;
    if (z->j) return "one is under way";
    if (z->off_t[pslot(j)] && now - z->off_t[pslot(j)] < SCH_AGAIN_MS) return "it called one off against them lately";
    const char *why = sch_against(pl, ai, j, now);
    if (why) return why;
    return sch_place(pl, ai, j, &a, &b) ? NULL : "no border by land with a place of theirs it knows";
}
internal void sch_begin(ee_player *pl, int ai, int j, uint32_t now) {
    struct sch_st *z = &g_sch[pslot(ai)];
    if (!sch_place(pl, ai, j, &z->at, &z->aim)) return;
    z->j = (uint8_t)j, z->since = now ? now : 1, z->best_t = z->since, z->ratio = z->best = 0, z->best_n = 0, z->struck_t = 0, z->excused = z->few = z->warned = 0, z->eyes = 0;
    z->spot = sch_spot(z->at, z->aim);
    z->begun++;
    if (g_log) fprintf(g_log, "# scheme: P%d at %.1f min schemes against P%d (its %s): gathers at %d,%d for their place at %d,%d - army %.0f vs %.0f\n", ai, now / 60000.0, j,
                       regard_role_key(ai, j), z->at.x, z->at.y, z->aim.x, z->aim.y, army_power(ai), army_power(j));
}
internal void sch_end(int ai, uint32_t now, const char *why) {
    struct sch_st *z = &g_sch[pslot(ai)];
    if (g_log) fprintf(g_log, "# scheme: P%d at %.1f min %s P%d after %.1f min: %s\n", ai, now / 60000.0, z->struck_t ? "is through with its strike at" : "calls off its scheme against",
                       z->j, (now - z->since) / 60000.0, why);
    if (!z->struck_t) z->off++;
    z->off_t[pslot(z->j)] = now ? now : 1;
    z->j = 0;
}
// A FRIEND'S WARNING: which AIs see enough of the have soldiers AI ai has gathered against a human
internal void sch_sighted(ee_player *pl, int ai, struct sch_st *z, int have, uint32_t now) {
    unsigned r = ter_near(z->at.x, z->at.y);
    for (int w = 1; w < PLAYER_SLOTS; w++) {
        ee_player *pw = player_at(w);
        if (!pw || w == ai || w == z->j || !mod_ai(w) || is_out(pw) || (z->eyes >> w & 1)) continue;
        int n = 0;
        FOR_PLAYER_UNITS(u, pl) {
            ee_unit_type *td = unit_get_type_data(u);
            n += td && unit_alive(u) && unit_on_map(u) && tv_own_soldier(td) && ter_near(unit_get_x(u), unit_get_y(u)) == r && seen_by(u, pw);
        }
        if (n < SCH_SEEN || n * 3 < have) continue;
        z->eyes |= (player_set)1 << w;
        if (g_log) fprintf(g_log, "# scheme: P%d at %.1f min sees P%d's army gather against P%d: %d of %d soldiers (P%d is its %s)\n", w, now / 60000.0, ai, z->j, n, have,
                           z->j, regard_role_key(w, z->j));
    }
}
internal const char *sch_warn_refused(int ai, int j, int q) {   // ai/deeds.c: why AI ai can't warn j of q's army (NULL: it can)
    ee_player *pj = player_at(j), *pq = q > 0 && q < PLAYER_SLOTS ? player_at(q) : NULL;
    if (!pq || q == ai || q == j || is_out(pq)) return "of no other player in the game";
    if (!player_is_human(pj)) return "a computer player: only a human is warned";
    if (stance_of(player_at(ai), j) || stance_of(pj, ai)) return "at war with it";
    if (!sch_on(q, j) || g_sch[q].struck_t) return "no army of theirs gathers against it";
    if (g_sch[q].warned) return "it has been warned of this one";
    return g_sch[q].eyes >> ai & 1 ? NULL : "it hasn't seen it";
}
internal void sch_warn(ee_player *pl, int ai, int j, int q, uint32_t now) {
    ee_player *pj = player_at(j);
    int at[2] = { g_sch[q].spot.x, g_sch[q].spot.y };
    if (say_first(pl, L_WARN_OF_BUILDUP, pj, player_at(q), deed_again, DEED_WARN, j, q)) return;
    g_sch[q].warned = (uint8_t)ai;
    flare_add(player_flares_at(pj), at, 3, pj, -1, 1);
    if (g_log) fprintf(g_log, "# scheme: P%d at %.1f min warns P%d of P%d's army (its %s, opinion %.0f; of P%d %.0f)\n", ai, now / 60000.0, j, q, regard_role_key(ai, j),
                       g_opinion[ai][j], q, g_opinion[ai][q]);
}
// every 10 s (diplo.c, after the scan)
internal void sch_tick(ee_player *pl, int ai, uint32_t now) {
    struct sch_st *z = &g_sch[pslot(ai)];
    int j = z->j, have, seen;
    if (!j) return;
    ee_player *pj = player_at(j);
    if (!pj || is_out(pj)) { sch_end(ai, now, "they are out"); return; }
    if (stance_of(pl, j) || stance_of(pj, ai)) {   // the war is on, whoever began it
        if (!z->struck_t) z->struck_t = now ? now : 1, z->few = 0, z->struck++;
        if (now - z->struck_t >= SCH_STRIKE_MS) sch_end(ai, now, "the war goes on as any");
        return;
    }
    const char *why = z->struck_t ? "at peace again" : sch_against(pl, ai, j, now);
    ivec2 at, aim;
    if (!why && !sch_place(pl, ai, j, &at, &aim)) why = "no border with a place of theirs any more";
    if (why) { sch_end(ai, now, why); return; }
    if (tv_own_ground((unsigned)ai, ter_near(z->at.x, z->at.y))) aim = ter_near(aim.x, aim.y) == ter_near(z->aim.x, z->aim.y) ? aim : z->aim;   // (it stays where it gathers)
    else z->at = at;
    z->aim = aim;
    z->spot = sch_spot(z->at, aim);
    z->ratio += (sch_judge(pl, pj, z, &have, &seen) - z->ratio) * 0.2f;
    float ratio = z->ratio;
    unsigned r = ter_near(z->at.x, z->at.y);
    int want = r < PR_T ? g_pr_share[pslot(ai)][r] : 0, has = r < PR_T ? g_pr_has[pslot(ai)][r] : 0;
    int there = have >= SCH_MIN, strong = ratio >= SCH_BAR && army_power(ai) >= army_power(j);
    z->few = (uint8_t)!strong;
    if (have >= SCH_MIN && player_is_human(pj)) sch_sighted(pl, ai, z, have, now);
    if (!z->excused && (seen >= SCH_SEEN || (have >= SCH_MIN && ratio >= SCH_BAR * 2 / 3))) {   // THE SIGNS
        z->excused = 1;
        persona_say(pl, L_EXCUSE_BUILDUP, pj, NULL);
    }
    if (g_log && now / 60000 != (now - 10000) / 60000)
        fprintf(g_log, "# scheme: P%d at %.1f min against P%d: %d soldiers at %d,%d (standing %d,%d; %d of 1000 of the force, wants %d), %d of them seen, %.2f of what it knows at %d,%d, army %.0f vs %.0f\n",
                ai, now / 60000.0, j, have, z->at.x, z->at.y, z->spot.x, z->spot.y, has, want, seen, (double)ratio, z->aim.x, z->aim.y, army_power(ai), army_power(j));
    if (there && strong) { deed_ask(ai, DEED_WAR, j, 0); return; }   // (its words may still be written: asked again)
    if (ratio > z->best * SCH_GAIN) z->best = ratio, z->best_n = have, z->best_t = now ? now : 1;
    if (now - z->best_t < SCH_STALL_MS) return;
    int fell = ratio * SCH_GAIN < z->best;
    if (there && !fell && ratio >= SCH_SOME && army_power(ai) >= army_power(j)) deed_ask(ai, DEED_WAR, j, 0);   // as strong as it gets
    else sch_end(ai, now, fell || (float)have > (float)z->best_n * SCH_GAIN ? "they are on their guard" : "it can't bring enough there");
}
// diplo scheme A: its scheme, or whom it could scheme against; diplo scheme A B: one against B now
internal int sch_cmd(char *out, const char *args) {
    int a = 0, b = 0, n = sscanf(args, "scheme %d %d", &a, &b);
    uint32_t now = game_time();
    if (n < 1) return 0;
    ee_player *pl = a > 0 && a < PLAYER_SLOTS ? player_at(a) : NULL;
    if (!pl || !mod_ai(a)) { REPLY("error: diplo scheme A [B] - A an AI of the mod\n"); return 1; }
    struct sch_st *z = &g_sch[a];
    if (n == 2) {
        const char *why = deed_refused(a, DEED_SCHEME, b, 0, now);
        if (why) { REPLY("P%d doesn't scheme against P%d: %s\n", a, b, why); return 1; }
        sch_begin(pl, a, b, now);
    }
    REPLY("P%d (ai/scheme.c): %d begun, %d struck, %d called off\n", a, z->begun, z->struck, z->off);
    if (z->j) REPLY("  against P%d since %.1f min: gathers at %d,%d for their place at %d,%d%s\n", z->j, z->since / 60000.0, z->at.x, z->at.y, z->aim.x, z->aim.y,
                    z->struck_t ? " - struck" : z->few ? " - wants more soldiers" : "");
    if (z->j) {
        REPLY("  seen gathering by:");
        for (int w = 1; w < PLAYER_SLOTS; w++) if (z->eyes >> w & 1) REPLY(" P%d (%s of P%d)", w, regard_role_key(w, z->j), z->j);
        if (z->warned) REPLY("; P%d warned P%d\n", z->warned, z->j);
        else REPLY("%s\n", z->eyes ? "; nobody has told" : " nobody");
    }
    for (int j = 1; j < PLAYER_SLOTS; j++) {
        if (j == a || j == z->j || !player_at(j) || is_out(player_at(j))) continue;
        const char *why = deed_refused(a, DEED_SCHEME, j, 0, now);
        REPLY("  P%d: %s\n", j, why ? why : "it could");
    }
    return 1;
}
