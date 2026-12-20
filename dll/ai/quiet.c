// A QUIET WAR (the player 2026-12-15: "the ai needs to diferentiat betwen an active enemy and an inactive one. im
// basicly in peace with livia in the current game, we never fought, yet i get vassal demands worded like im losing
// to here. offering peace should be something the ai do, and maybe than taking in a weaker neutral friend as
// vassal?"). Computer players begin at war with everyone, so "at war" says little by itself: Livia, twice his
// strength and seeing him as her ward, demanded vassalage of him four times in a game in which the two never fought
// - in a conqueror's words ("You cannot win this war"). Included by eeaimod.c after treaty.c.
// A war is QUIET when the two have been at war and have known each other for QUIET_MIN minutes, fewer than
// QUIET_KILLS units of either were killed by the other in the last QUIET_MIN minutes (diplo.c's ring of the kills by
// minute; a building counts 3, as in the memory - a scout lost to a tower is no fighting) and no soldiers of one
// stand at the other's base (g_pressure). What follows:
//  - NO DEMAND OF VASSALAGE without fighting (diplo.c demand_whom: war_fought - the kills or the soldiers above;
//    not in a quiet war, and not in the 10 minutes before a war can be called quiet either): nothing was won to
//    demand it by.
//  - A QUIET WAR ADDS TO THE PEACE IT WOULD MAKE: its personality's attitude.quiet_<role> for how it sees them
//    (peace_quiet, in the scores' points: those it has no quarrel with - 0 for the ones it would end a peace with
//    again; a third side about to win by its Wonders adds wonders.c's WN_PEACE, and makes any war of the two that lose by
//    it a quiet one), in its answer to a treaty's peace (treaty.c treaty_score; peace alone - an alliance takes more than
//    not having fought) and in its terms (diplo.c peace_terms).
//  - AN AI OFFERS PEACE (quiet_pass: each minute, diplo.c diplo_initiative, when it did nothing else): to the player
//    of its quiet wars it has a quiet_<role> above 0 for and would make peace with by its own score (peace_score
//    and that), the highest first; not a vassal (its lord decides), not one its side can't stand (block_veto), not
//    while an offer or a proposal stands between the two; one offer to a player per 10 minutes, 20 and 40 after
//    offers refused or left unanswered in a row (g_offer_last, g_offer_ignored: an alliance offer's). Its line
//    offer_peace. A computer player answers at once, as to any treaty's peace (treaty_proposed: its own score with
//    its own quiet term; its lines accept_peace, refuse_peace). A human gets it as a standing offer (diplo.c
//    STANDING OFFERS, g_offer_kind 4: the system line peace_offer, the diplomacy screen's card with Accept and
//    Reject) - accepted: at peace (the neutral stance); off without a line once the war is no longer quiet;
//    withdrawn unanswered after OFFER_HUMAN_MS (its line they_ignore_offer).
//  - PROTECTION OFFERED AT PEACE (the same pass, when it offered no peace): what it demands of the beaten in a war
//    it offers to a weaker friend in peace - to one it has been at peace with (neutral, not allied) for
//    PEACE_HOLD_MS, would have as a vassal for nothing (attitude.vassal_<role> above 0: by default its wards and
//    friends) and is attitude.demand_vassal times as strong as; the weakest such first; not a vassal's, not one its
//    side can't stand, not while anything stands between the two (a threat too); one to a player per DEMAND_MS (the
//    demand's clock), 20 and 40 minutes after offers not taken. They become its vassal - allied with it, under its
//    protection - and give it the share of what they gather its attitude.demand_share asks. Its line
//    offer_protection. A computer player answers as to a treaty's "becomes vassal" (treaty_proposed: its
//    treaty_vassal_score and the share's - and, the two not at war, PROTECT_NEED points when it is at war with
//    someone no weaker than itself whom the offerer is not allied with: it needs the protection, protect_need; that
//    counts for a human's proposal too); one that would be the vassal but not at that price is asked without the
//    share. A human gets a standing offer (g_offer_kind 5: the system line protection_offer, the card "offers you
//    its protection") - accepted as a demand given in to (diplo.c offer_accept); refused or left unanswered
//    (OFFER_HUMAN_MS) it costs nothing but the wait until the next; off without a line once the two are at war,
//    one of them is a vassal or the offerer is no longer 3/4 of demand_vassal times as strong.
// Nothing is saved for it: the kills by minute, the offers and the peace's time are diplo.c's.
// Tests: diplo quiet A (AI A's wars - quiet or why not, its score for peace, whether it would offer it - and its
// peaces - whether it would offer protection), diplo quiet A B (A offers B peace now: the war must be quiet and
// nothing stand between the two - its score, its role for them and the offers' clock are not asked), diplo
// protect A B (A offers B its protection now: the two must be at peace, neither a vassal, nothing between them).
#define QUIET_MIN 10
#define QUIET_KILLS 3
#define PROTECT_NEED 40

// the units a and b killed of each other in the last `minutes` (whole minutes, the ring's KILLS_RING at most; a
// building 3)
internal uint32_t fought_within(int a, int b, uint32_t minutes) {
    uint32_t m = game_time() / 60000u + 1, n = 0;
    for (int r = 0; r < KILLS_RING; r++) {
        if (!g_kills_min_t[r] || g_kills_min_t[r] + minutes <= m) continue;
        for (int s = 0; s < 2; s++) {
            const uint16_t *k = g_kills_min[r][s ? b : a][s ? a : b];
            for (int c = 0; c < K_N; c++) n += c == K_BUILDINGS ? 3u * k[c] : k[c];
        }
    }
    return n;
}
// the two fight: QUIET_KILLS units or more lost between them in the last QUIET_MIN minutes, or soldiers of one at
// the other's base
internal int war_fought(int a, int b) {
    return fought_within(a, b, QUIET_MIN) >= QUIET_KILLS || g_pressure[pslot(a)][pslot(b)] >= 1 || g_pressure[pslot(b)][pslot(a)] >= 1;
}
internal float wn_peace(int ai, int j);   // ai/wonders.c: both lose by a third side's Wonders
// why the war of a and b is not a quiet one (NULL: it is)
internal const char *war_quiet_why(int a, int b, uint32_t now) {
    static char why[120];
    ee_player *pa = a > 0 && a < PLAYER_SLOTS ? player_at(a) : NULL, *pb = b > 0 && b < PLAYER_SLOTS ? player_at(b) : NULL;
    if (!pa || !pb || a == b || is_out(pa) || is_out(pb)) return "no player in the game";
    if (relation_of(a, b) != REL_ENEMY || relation_of(b, a) != REL_ENEMY) return "not at war";
    if (!have_met(a, b)) return "the two have not met";
    if (wn_peace(a, b) > 0 || wn_peace(b, a) > 0) return NULL;
    if (!g_hist.war[a][b] || now - g_hist.war[a][b] < QUIET_MIN * 60000u) return "at war under 10 minutes";
    if (contact_rule() && now - g_contact.at[a][b] < QUIET_MIN * 60000u) return "met under 10 minutes ago";
    uint32_t n = fought_within(a, b, QUIET_MIN);
    if (n >= QUIET_KILLS) {
        snprintf(why, sizeof why, "fighting: %u units lost between the two in the last %d minutes", n, QUIET_MIN);
        return why;
    }
    if (g_pressure[a][b] >= 1 || g_pressure[b][a] >= 1) return "soldiers of one at the other's base";
    return NULL;
}
// what a quiet war with j adds to AI ai's will for peace with it, in the scores' points (0: no quiet war, or no
// role for j yet)
internal float peace_quiet(ee_player *pl, int ai, int j, uint32_t now) {
    double q;
    if (war_quiet_why(ai, j, now)) return 0;
    return (regard_attitude(pl, ai, j, "quiet", &q) ? (float)(q * 100) : 0) + wn_peace(ai, j);
}
// the wait after AI ai's last offer to j: 10 minutes, 20 and 40 after offers not taken in a row
internal uint32_t quiet_gap(int ai, int j) { return 600000u << (g_offer_ignored[ai][j] < 2 ? g_offer_ignored[ai][j] : 2); }
internal const char *quiet_between(int ai, int j) {
    if (g_offer_t[ai][j] || g_offer_t[j][ai]) return "an offer stands between the two";
    if (g_tr_pend[j][ai].at || g_tr_pend[ai][j].at) return "a proposal between the two waits for an answer";
    return NULL;
}
// why AI ai offers j no peace now (NULL: it would - *score: its peace score with the quiet war's part)
internal const char *peace_offer_why(ee_player *pl, int ai, int j, uint32_t now, float *score) {
    static char why[160];
    ee_player *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    const char *w;
    double q;
    *score = 0;
    if (!pj || j == ai || is_out(pj)) return "no player in the game";
    if ((w = war_quiet_why(ai, j, now)) != NULL) return w;
    if (is_vanilla_idx(j)) return "the game's own computer player";
    if (is_vassal(ai) || is_vassal(j)) return "a vassal: its lord decides";
    if ((w = quiet_between(ai, j)) != NULL) return w;
    if (g_offer_last[ai][j] && now - g_offer_last[ai][j] < quiet_gap(ai, j)) {
        snprintf(why, sizeof why, "its last offer to them under %u minutes ago", quiet_gap(ai, j) / 60000u);
        return why;
    }
    if (!regard_attitude(pl, ai, j, "quiet", &q)) q = 0;
    q += wn_peace(ai, j) / 100;
    if (q <= 0) {
        snprintf(why, sizeof why, "not one it sees as %s (quiet 0)", regard_role_key(ai, j));
        return why;
    }
    *score = peace_score(pl, ai, j, now) + (float)(q * 100);
    if (*score <= 0) {
        snprintf(why, sizeof why, "its peace score %.0f (the quiet war %+.0f in it, its %s)", *score, q * 100, regard_role_key(ai, j));
        return why;
    }
    g_veto_quiet = 1;
    int veto = block_veto(ai, j, now, NULL);
    g_veto_quiet = 0;
    if (veto) {
        snprintf(why, sizeof why, "its ally P%d stands in the way", veto);
        return why;
    }
    return NULL;
}
// AI ai offers j peace (AN AI OFFERS PEACE)
internal void peace_propose(ee_player *pl, int ai, int j, uint32_t now, float score) {
    ee_player *pj = player_at(j);
    g_offer_last[ai][j] = now ? now : 1;
    persona_say(pl, L_OFFER_PEACE, pj, NULL);
    if (!mod_ai(j)) {   // a human: it stands (diplo.c STANDING OFFERS)
        g_offer_t[ai][j] = now ? now : 1;
        g_offer_kind[ai][j] = 4;
        g_offer_vs[ai][j] = 0;
        offer_line(j, pl, sysf("peace_offer", pl, pj, NULL, NULL));
        if (g_log) fprintf(g_log, "# diplomacy: quiet: P%d at %.1f min offers P%d (human) peace - no fighting between the two (%u units in %d "
                           "minutes), its %s, score %.0f - it stands\n", ai, now / 60000.0, j, fought_within(ai, j, QUIET_MIN), QUIET_MIN,
                           regard_role_key(ai, j), score);
        return;
    }
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)ai, t.to = (uint8_t)j, t.op = TR_PROPOSE, t.n = 1;
    t.item[0].kind = TI_PEACE, t.item[0].by = (uint8_t)ai;
    if (g_log) fprintf(g_log, "# diplomacy: quiet: P%d at %.1f min offers P%d (AI) peace - no fighting between the two (%u units in %d "
                       "minutes), its %s, score %.0f; P%d its %s, the quiet war %+.0f in its answer\n", ai, now / 60000.0, j,
                       fought_within(ai, j, QUIET_MIN), QUIET_MIN, regard_role_key(ai, j), score, ai, regard_role_key(j, ai),
                       peace_quiet(pj, j, ai, now));
    treaty_proposed(&t);
    if (relation_of(ai, j) != REL_ENEMY) g_offer_ignored[ai][j] = 0;
    else if (g_offer_ignored[ai][j] < 250) g_offer_ignored[ai][j]++;
}

// what AI ai, asked to become lord's vassal while the two are not at war, adds for the protection (PROTECTION
// OFFERED AT PEACE): PROTECT_NEED when it is at war with someone no weaker than itself whom lord is not allied with
internal float protect_need(int ai, int lord) {
    if (!player_at(ai) || !player_at(lord) || at_war(ai, lord)) return 0;
    for (int e = 1; e < nplayers() && e < PLAYER_SLOTS; e++) {
        ee_player *pe = player_at(e);
        if (e == ai || e == lord || !pe || is_out(pe) || !have_met(ai, e) || !at_war(ai, e) || allied_with(lord, e)) continue;
        if (power_of(e) >= power_of(ai)) return PROTECT_NEED;
    }
    return 0;
}
// the two are at peace, neither a vassal, nothing between them: what an offer of protection needs to stand at all
internal const char *protect_can(int ai, int j) {
    ee_player *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    if (!pj || j == ai || is_out(pj)) return "no player in the game";
    if (is_vanilla_idx(j)) return "the game's own computer player";
    if (relation_of(ai, j) != REL_NEUTRAL || relation_of(j, ai) != REL_NEUTRAL) return "not at peace with it (peace is the neutral stance)";
    if (is_vassal(ai) || is_vassal(j)) return "one of the two is a vassal";
    if (threat_open(ai, j) || threat_open(j, ai)) return "a threat between the two stands";
    return quiet_between(ai, j);
}
// why AI ai offers j no protection now (NULL: it would)
internal const char *protect_why(ee_player *pl, int ai, int j, uint32_t now) {
    static char why[160];
    ee_player *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    const char *w = protect_can(ai, j);
    double at, v;
    if (w) return w;
    if (!g_peace_since[ai][j] || now - g_peace_since[ai][j] < PEACE_HOLD_MS) return "at peace under 10 minutes";
    if (g_demand_last[ai][j] && now - g_demand_last[ai][j] < (DEMAND_MS << (g_offer_ignored[ai][j] < 2 ? g_offer_ignored[ai][j] : 2))) {
        snprintf(why, sizeof why, "its last offer or demand to them under %u minutes ago", (DEMAND_MS << (g_offer_ignored[ai][j] < 2 ? g_offer_ignored[ai][j] : 2)) / 60000u);
        return why;
    }
    if (persona_value(pl, pj, "attitude.demand_vassal", &at, NULL, 0) != 1 || at <= 0) return "it takes no vassals (demand_vassal 0)";
    if (power_of(ai) < (float)at * power_of(j)) {
        snprintf(why, sizeof why, "not %.1f times as strong (power %.0f vs %.0f)", at, power_of(ai), power_of(j));
        return why;
    }
    if (!regard_attitude(pl, ai, j, "vassal", &v) || v <= 0) {
        snprintf(why, sizeof why, "not one it sees as %s (vassal 0)", regard_role_key(ai, j));
        return why;
    }
    g_veto_quiet = 1;
    int veto = block_veto(ai, j, now, NULL);
    g_veto_quiet = 0;
    if (veto) {
        snprintf(why, sizeof why, "its ally P%d stands in the way", veto);
        return why;
    }
    return NULL;
}
// AI ai offers j its protection: j its vassal, with the share of j's income its attitude.demand_share asks
internal void protect_offer(ee_player *pl, int ai, int j, uint32_t now) {
    ee_player *pj = player_at(j);
    int share = share_asked(ai, j, "attitude.demand_share");
    g_demand_last[ai][j] = now ? now : 1;
    persona_say(pl, L_OFFER_PROTECTION, pj, NULL);
    if (!mod_ai(j)) {   // a human: it stands (diplo.c STANDING OFFERS)
        char pct[8];
        snprintf(pct, sizeof pct, "%d%%", share);
        g_offer_t[ai][j] = now ? now : 1;
        g_offer_kind[ai][j] = 5;
        g_offer_vs[ai][j] = 0;
        share_ask(ai, j, share);
        offer_line(j, pl, share ? sysf("protection_offer_share", pl, pj, NULL, "share", pct, NULL) : sysf("protection_offer", pl, pj, NULL, NULL));
        if (g_log) fprintf(g_log, "# diplomacy: quiet: P%d at %.1f min offers P%d (human) its protection, for %d%% of what it gathers: at peace "
                           "since %.1f min, power %.0f vs %.0f, its %s - it stands\n", ai, now / 60000.0, j, share, g_peace_since[ai][j] / 60000.0,
                           power_of(ai), power_of(j), regard_role_key(ai, j));
        return;
    }
    struct treaty t;
    const char *hard = NULL;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)ai, t.to = (uint8_t)j, t.op = TR_PROPOSE, t.n = 1;
    t.item[0].kind = TI_VASSAL, t.item[0].by = (uint8_t)j;
    float alone = treaty_score(&t, j, &hard), with = alone;
    if (share) {
        t.item[1].kind = TI_SHARE, t.item[1].by = (uint8_t)j, t.item[1].amount = share;
        t.n = 2;
        with = treaty_score(&t, j, &hard);
        if (with <= 0) t.n = 1, share = 0;   // (the vassal alone, when it would be that: a demand's way)
    }
    if (g_log) fprintf(g_log, "# diplomacy: quiet: P%d at %.1f min offers P%d (AI) its protection: at peace since %.1f min, power %.0f vs "
                       "%.0f, its %s; P%d's score %.0f (it needs protection: %+.0f), with the share asked %.0f - %d%% of what it gathers "
                       "(P%d its %s)\n", ai, now / 60000.0, j, g_peace_since[ai][j] / 60000.0, power_of(ai), power_of(j), regard_role_key(ai, j),
                       j, alone, protect_need(j, ai), with, share, ai, regard_role_key(j, ai));
    treaty_proposed(&t);
    if (g_lord[j] == ai) g_offer_ignored[ai][j] = 0;
    else if (g_offer_ignored[ai][j] < 250) g_offer_ignored[ai][j]++;
}
// AI ai's minute (diplo.c diplo_initiative, when it did nothing else): 1 when it offered someone peace or its
// protection
internal int quiet_pass(ee_player *pl, int ai, uint32_t now) {
    int best = 0;
    float bs = 0, s;
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++)
        if (!peace_offer_why(pl, ai, j, now, &s) && (!best || s > bs)) best = j, bs = s;
    if (best) { peace_propose(pl, ai, best, now, bs); return 1; }
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++)
        if (!protect_why(pl, ai, j, now) && (!best || power_of(j) < power_of(best))) best = j;
    if (best) protect_offer(pl, ai, best, now);
    return best != 0;
}
// diplo quiet A [B], diplo protect A B (the header's tests): 1 when args was one of them
internal int quiet_cmd(char *out, const char *args) {
    int a = 0, b = 0;
    uint32_t now = game_time();
    if (sscanf(args, "protect %d %d", &a, &b) == 2) {
        const char *w = mod_ai(a) ? protect_can(a, b) : "no AI of the mod";
        if (w) { REPLY("P%d offers P%d no protection: %s\n", a, b, w); return 1; }
        const char *self = protect_why(player_at(a), a, b, now);
        protect_offer(player_at(a), a, b, now);
        REPLY("P%d offers P%d its protection: %s (by itself now: %s)\n", a, b, g_lord[b] == a ? "taken - its vassal" : g_offer_t[a][b] ?
              "it stands" : "refused", self ? self : "yes");
        return 1;
    }
    int n = sscanf(args, "quiet %d %d", &a, &b);
    if (n < 1) return 0;
    ee_player *pl = mod_ai(a) ? player_at(a) : NULL;
    float s;
    if (!pl) { REPLY("error: diplo quiet A [B] - P%d is no AI of the mod\n", a); return 1; }
    if (n == 2) {
        const char *w = war_quiet_why(a, b, now), *self = peace_offer_why(pl, a, b, now, &s);
        if (!w) w = quiet_between(a, b);
        if (w) { REPLY("P%d offers P%d no peace: %s\n", a, b, w); return 1; }
        peace_propose(pl, a, b, now, s);
        REPLY("P%d offers P%d peace: %s (by itself now: %s)\n", a, b, relation_of(a, b) != REL_ENEMY ? "made" : g_offer_t[a][b] ? "it stands" :
              "refused", self ? self : "yes");
        return 1;
    }
    REPLY("P%d (ai/quiet.c A QUIET WAR):\n", a);
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        ee_player *pj = player_at(j);
        if (j == a || !pj || is_out(pj)) continue;
        if (at_war(a, j)) {
            const char *w = war_quiet_why(a, j, now), *o = peace_offer_why(pl, a, j, now, &s);
            REPLY("  at war with P%d (its %s, %u units lost between the two in %d min): %s%s - %s%s\n", j, regard_role_key(a, j),
                  fought_within(a, j, QUIET_MIN), QUIET_MIN, w ? "not quiet: " : "quiet", w ? w : "", o ? "no peace offered: " :
                  "would offer peace", o ? o : "");
        } else if (relation_of(a, j) == REL_NEUTRAL) {
            const char *o = protect_why(pl, a, j, now);
            REPLY("  at peace with P%d (its %s) since %.1f min - %s%s\n", j, regard_role_key(a, j), g_peace_since[a][j] / 60000.0,
                  o ? "no protection offered: " : "would offer its protection", o ? o : "");
        }
    }
    return 1;
}
