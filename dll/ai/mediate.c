// PEACE BETWEEN OTHERS (the player 2026-12-23: "There is no way to negotiate peace between 2 other parties yet"; of
// the plan proposed - an item, both sides asked, consequences - "Yes"). Until then a treaty could ask a player for a war
// on a third or an alliance left, never for a peace: two others stopped fighting only when both wanted it by
// themselves and had an ally in common (diplo.c ALLIES OF ENEMIES). Included by eeaimod.c after quiet.c.
//
// THE ITEM (treaty.c TI_PEACE_WITH): player a of the treaty makes peace with b, who is not in it. The other side of the
// treaty is the mediator m, whoever proposed it and whoever pays: "make peace with him, and I give you 500 gold", "or
// else war", "I make peace with your friend for 500 gold". One such item a treaty: it waits for one answer.
// AN AI WEIGHS IT (treaty_score) as a peace offered by b itself - its peace_score for b, a quiet war's part, the hard
// refusals of a peace: too soon after b's declaration, an ally with a grudge (block_veto), a vassal's lord decides - and
// its personality's attitude.mediate for the one who asks. The rest of the treaty as ever: a tribute buys it, a threat
// weighs what it weighs, a refusal is a hint and maybe a counter-offer.
// A PEACE NEEDS BOTH. a's yes is its word: the treaty is held (g_mediate.word[m][a]), nothing of it paid or done, and b
// is asked at once whether it makes peace with a, a proposal of m's with nothing else in it. b says yes: the peace and
// both treaties are carried out together. b says no (its hint, its counter-offer to m): a's word stands for MEDIATE_MS, in
// which m may come to terms with b - any treaty in which b makes peace with a closes it. So does a peace the two make
// some other way: then a's treaty is due as well. A word is off when its time is over, when a or b has become a
// vassal, when m and a go to war over something else, or when its tributes can't be paid any more as b agrees.
// WHAT IT LEAVES BEHIND (memory.c). a and b think as much better of each other as after any peace. Of the mediator an
// AI thinks better the more it needed the peace: 5 points, and up to 15 more by how much stronger the other's side was
// (OP_MEDIATED) - nothing if it only agreed under m's threat (that has its own: OP_THREATENED, OP_GAVE_IN).
// Whoever breaks such a peace breaks it to the mediator too: 20 points with an AI mediator (OP_BROKE_MEDIATED), less by
// the minute the peace has held, none after MEDIATE_HOLD_MS; a human mediator is told (mediated_broken). A war a
// vassal is drawn into is its lord's.
// Lines: accept_mediation, refuse_mediation ({them} the mediator, {enemy} the other). System lines peace_mediated,
// mediated_broken. Tests: treaty offer A B peace:N, own_peace:N; treaty (the words that stand, the peaces made);
// tests/probes/mediate.eeai.
#define MEDIATE_MS 300000u
#define MEDIATE_HOLD_MS 1800000u
internal struct {
    struct treaty word[PLAYER_SLOTS][PLAYER_SLOTS];     // [m][a]: the treaty of m and a that a agreed to, held for b's yes
    uint32_t until[PLAYER_SLOTS][PLAYER_SLOTS];         // ... to then (game time; 0: none)
    uint8_t war[PLAYER_SLOTS][PLAYER_SLOTS];            // ... and whether the two were at war as it did
    uint8_t by[PLAYER_SLOTS][PLAYER_SLOTS];             // [a][b], a < b: who made peace between the two (0: nobody)
    uint32_t at[PLAYER_SLOTS][PLAYER_SLOTS];            // ... and when
} g_mediate;                                            // (saved with the game)
internal int g_mediate_ask;     // b is being asked because a agreed: no offer m thought of - no annoyance (ai/haggle.c)

// treaty t's peace with one who is not in it (NULL: none)
internal const struct treaty_item *mediated(const struct treaty *t) {
    for (int i = 0; i < t->n; i++) if (t->item[i].kind == TI_PEACE_WITH) return &t->item[i];
    return NULL;
}
internal int mediate_who(const struct treaty *t, int *a, int *b) {   // the mediator of t; a makes peace with b
    const struct treaty_item *it = mediated(t);
    *a = it->by, *b = it->third;
    return it->by == t->from ? t->to : t->from;
}
// why what else is in t can't be carried out now (a word's key; NULL: it can) - without the peace itself and a threat's
// war, which is no part of the deal
internal const char *mediate_rest(const struct treaty *t) {
    struct treaty c = *t;
    c.n = 0;
    for (int i = 0; i < t->n; i++)
        if (t->item[i].kind != TI_PEACE_WITH && !tr_against_other(t, &t->item[i])) c.item[c.n++] = t->item[i];
    return c.n ? treaty_check(&c) : NULL;
}
// whether every tribute of t and u (NULL: t alone) together can be paid
internal int mediate_pays(const struct treaty *t, const struct treaty *u) {
    int cost[PLAYER_SLOTS][7];
    memset(cost, 0, sizeof cost);
    for (int k = 0; k < 2; k++) {
        const struct treaty *q = k ? u : t;
        for (int i = 0; q && i < q->n; i++) {
            const struct treaty_item *it = &q->item[i];
            if (it->kind != TI_TRIBUTE) continue;
            cost[it->by][it->res] += tr_cost(player_at(it->by), it->amount);
            if (player_get_stock(player_at(it->by), it->res) < cost[it->by][it->res]) return 0;
        }
    }
    return 1;
}
// a's word to m to make peace with b, while it stands (NULL: none)
internal const struct treaty *mediate_word(int m, int a, int b) {
    if (!g_mediate.until[m][a]) return NULL;
    return mediated(&g_mediate.word[m][a])->third == b ? &g_mediate.word[m][a] : NULL;
}
// m's question to b about a, still waiting for human b: off
internal void mediate_ask_off(int m, int b, int a) {
    const struct treaty *q = &g_tr_pend[b][m].t;
    if (!g_tr_pend[b][m].at || q->n != 1 || q->item[0].kind != TI_PEACE_WITH || q->item[0].by != b || q->item[0].third != a) return;
    g_tr_pend[b][m].at = 0;
    os_atomic_inc(&g_tr_pend_seq);
}
// what AI x, at war with y until now, thinks of the one who made the peace (OP_MEDIATED)
internal float mediate_thanks(int x, int y) {
    float o = odds_counted(x, y, 0), v = o > 1 ? 10 * det_log2f(o) : 0;
    return 5 + (v > 15 ? 15 : v);
}
// t carried out with u, the other side's treaty with the same mediator: the peace of the two first - or alone (u NULL),
// the two at peace already
internal void mediate_done(const struct treaty *t, const struct treaty *u) {
    struct treaty c[2] = { *t, u ? *u : *t };
    uint32_t now = game_time();
    int a, b, m = mediate_who(t, &a, &b);
    g_mediate.until[m][a] = g_mediate.until[m][b] = 0;
    mediate_ask_off(m, a, b), mediate_ask_off(m, b, a);
    if (u) {
        float thanks[2] = { mediate_thanks(a, b), mediate_thanks(b, a) };   // (by the strengths as they were at war)
        tr_relation(a, b, REL_NEUTRAL, now);
        for (int k = 0; k < 2; k++) {
            int x = k ? b : a, y = k ? a : b, threat = treaty_kind(&c[k]) == TK_THREAT;
            if (mod_ai(x)) {
                op_event(OP_PEACE, x, y, 10, 0);
                if (!threat) op_event(OP_MEDIATED, x, m, thanks[k], y);
            } else block_line(x, sysf("now_neutral", player_at(y), player_at(x), NULL, NULL));
        }
        if (!mod_ai(m)) block_line(m, sysf("peace_mediated", player_at(a), player_at(m), player_at(b), NULL));
        int lo = a < b ? a : b, hi = a < b ? b : a;
        g_mediate.by[lo][hi] = (uint8_t)m;
        g_mediate.at[lo][hi] = now ? now : 1;
        if (g_log) fprintf(g_log, "# mediate: P%d and P%d make peace at %.1f min, by P%d (thanks %.0f%s and %.0f%s)\n", a, b, now / 60000.0, m,
                           thanks[0], treaty_kind(&c[0]) == TK_THREAT ? " - none, threatened" : "", thanks[1], treaty_kind(&c[1]) == TK_THREAT ? " - none, threatened" : "");
    }
    for (int k = 0; k < (u ? 2 : 1); k++) {
        char what[600], line[800];
        treaty_text(&c[k], what, sizeof what);
        treaty_carry_out(&c[k]);
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_accepted"), what);
        tr_answer(c[k].from, c[k].to, line, 1, 0);
        if (g_log) fprintf(g_log, "# mediate: carried out at %.1f min: %s\n", now / 60000.0, what);
    }
}
// treaty t with a peace in it agreed to by both its sides (treaty.c, in place of carrying it out; words: the language
// model said its answer)
internal void mediate_agreed(const struct treaty *t, int words) {
    int a, b, m = mediate_who(t, &a, &b), threat = treaty_kind(t) == TK_THREAT;
    uint32_t now = game_time();
    struct treaty held = *t;   // (t may be a place that is emptied below)
    if (mod_ai(t->to)) haggle_clear(t->to, t->from);
    if (threat) {   // given in to, whatever b says: paid (treaty.c A THREAT'S WEIGHT)
        if (mod_ai(t->to)) op_event(OP_GAVE_IN, t->to, t->from, -10, 0);
        g_tr_made.gave[t->from][t->to] = now ? now : 1;
    }
    if (mod_ai(t->to) && !words && (threat || a == t->to))
        persona_say(player_at(t->to), threat ? L_GIVE_IN_TO_THREAT : L_ACCEPT_MEDIATION, player_at(t->from), threat ? NULL : player_at(b));
    const struct treaty *other = mediate_word(m, b, a);
    if (other && !mediate_rest(other) && mediate_pays(&held, other)) {
        mediate_done(&held, other);
        return;
    }
    if (other && g_log) fprintf(g_log, "# mediate: P%d's word to P%d is off at %.1f min: what goes with it can't be done any more\n", b, m, now / 60000.0);
    if (other) g_mediate.until[m][b] = 0;
    g_mediate.word[m][a] = held;
    g_mediate.until[m][a] = now + MEDIATE_MS;
    g_mediate.war[m][a] = (uint8_t)at_war(m, a);
    char line[200];
    word_names(line, sizeof line, "ds_tr_agrees_if", player_name(player_at(b)), "");
    tr_answer(held.from, held.to, line, 2, 0);
    if (g_log) fprintf(g_log, "# mediate: P%d gives P%d its word at %.1f min to make peace with P%d\n", a, m, now / 60000.0, b);
    if (g_mediate_ask) return;   // (b's word was off just now: asked already)
    struct treaty q;
    memset(&q, 0, sizeof q);
    q.from = (uint8_t)m, q.to = (uint8_t)b, q.op = TR_PROPOSE, q.n = 1;
    q.item[0].kind = TI_PEACE_WITH, q.item[0].by = (uint8_t)b, q.item[0].third = (uint8_t)a;
    g_mediate_ask = 1;
    treaty_proposed(&q);
    g_mediate_ask = 0;
    if (mod_ai(b) && !mod_ai(a) && g_mediate.until[m][a]) {   // human a hears from its mediator that b won't
        char what[300], note[400];
        treaty_text(&q, what, sizeof what);
        snprintf(note, sizeof note, "%s: %s", word("ds_tr_refused"), what);
        talk_note_for(a, b, note);
    }
}
// every safe point (every PC, by game time): the words given - due, or off -, and the peaces made, broken or old
internal void mediate_tick(void) {
    uint32_t now = game_time();
    for (int m = 1; m < PLAYER_SLOTS; m++)
        for (int a = 1; a < PLAYER_SLOTS; a++) {
            if (!g_mediate.until[m][a]) continue;
            struct treaty t = g_mediate.word[m][a];
            int b = mediated(&t)->third;
            ee_player *pm = player_at(m), *pa = player_at(a), *pb = player_at(b);
            const char *why = !pm || !pa || !pb || is_out(pm) || is_out(pa) || is_out(pb) ? "one of them is out" : NULL;
            if (!why && !at_war(a, b)) {   // the two have made peace some other way: the word is kept, what goes with it due
                if (!mediate_rest(&t) && mediate_pays(&t, NULL)) { mediate_done(&t, NULL); continue; }
                why = "at peace, but what goes with it can't be done any more";
            }
            if (!why && (is_vassal(a) || is_vassal(b))) why = "one of them is a vassal now";
            if (!why && at_war(m, a) && !g_mediate.war[m][a]) why = "at war with the mediator";
            if (!why && now >= g_mediate.until[m][a]) why = "its time is over";
            if (!why) continue;
            g_mediate.until[m][a] = 0;
            mediate_ask_off(m, b, a);
            if (g_log) fprintf(g_log, "# mediate: P%d's word to P%d about P%d is off at %.1f min: %s\n", a, m, b, now / 60000.0, why);
            if (!pm || !pa || !pb) continue;
            char line[200], na[64], nb[64];
            os_strcpyn(na, player_name(pa), sizeof na), os_strcpyn(nb, player_name(pb), sizeof nb);
            word_names(line, sizeof line, "ds_tr_word_off", na, nb);
            talk_note_for(m, a, line);
        }
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = a + 1; b < PLAYER_SLOTS; b++) {
            int m = g_mediate.by[a][b];
            if (!m) continue;
            uint32_t age = now - g_mediate.at[a][b];
            ee_player *pa = player_at(a), *pb = player_at(b), *pm = player_at(m);
            if (age >= MEDIATE_HOLD_MS || !pa || !pb || !pm || is_out(pa) || is_out(pb) || is_out(pm)) { g_mediate.by[a][b] = 0; continue; }
            if (!at_war(a, b)) continue;
            g_mediate.by[a][b] = 0;
            int k = war_begun_by(a, b) ? a : war_begun_by(b, a) ? b : 0, x = k == a ? b : a;
            if (!k && (is_vassal(a) || is_vassal(b))) k = is_vassal(a) ? vassal_top(a) : vassal_top(b), x = is_vassal(a) ? b : a;   // (drawn into it by its lord)
            if (!k || k == m || k == x) continue;
            float left = 1 - (float)age / MEDIATE_HOLD_MS;
            if (mod_ai(m)) op_event(OP_BROKE_MEDIATED, m, k, -20 * left, x);
            else block_line(m, sysf("mediated_broken", player_at(k), pm, player_at(x), NULL));
            if (g_log) fprintf(g_log, "# mediate: P%d breaks the peace with P%d that P%d made, after %.1f min\n", k, x, m, age / 60000.0);
        }
}
internal void mediate_new_game(void) { memset(&g_mediate, 0, sizeof g_mediate); }
// treaty: the words that stand, the peaces made
internal void mediate_dump(char *out) {
    uint32_t now = game_time();
    for (int m = 1; m < PLAYER_SLOTS; m++)
        for (int a = 1; a < PLAYER_SLOTS; a++) {
            if (!g_mediate.until[m][a]) continue;
            char what[600];
            treaty_text(&g_mediate.word[m][a], what, sizeof what);
            REPLY("  P%d's word to P%d for %d s more: %s\n", a, m, (int)(g_mediate.until[m][a] - now) / 1000, what);
        }
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = a + 1; b < PLAYER_SLOTS; b++)
            if (g_mediate.by[a][b]) REPLY("  P%d and P%d at peace by P%d since %.1f min\n", a, b, g_mediate.by[a][b], g_mediate.at[a][b] / 60000.0);
}
