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
// An AI that paid the mediator for it thanks it half as much.
// AN AI IN THE MIDDLE (the player 2026-12-23, asked whether AIs should arrange peace between others too: "yes, build that
// next"): its deed me.settle_war(p, q [, paid]) (ai/deeds.c) asks both sides itself, for p's sake or p's fee. WHEN is its
// personality's (mod/computer.eeai make_peace_between: a war of two others that is fought, p a friend who is losing -
// attitude.peacemaker - or a customer - attitude.sell_peace).
// WHO PAYS. In a fought war one of the two wants the peace and the other doesn't - mostly the winning side: in 8 games of
// 120 minutes hardly a peace was to be had for the asking (the losing side at 0 to +60 points, the winning one at -20 to
// -100). So the one that wants it pays what tips the other's refusal, of all it has (mediate_price), and a human gets
// half of what the peace is worth to the other side (mediate_present). It goes through the mediator, but straight from the
// one to the other as the peace is made: the game's tribute fee once, the thanks to the giver, nothing of it in the
// mediator's hands. In the two treaties it is a tribute with the item's `third`: for q in p's, from p in q's (mediate_from).
// Paid, the mediator's fee comes on top (attitude.peace_fee, less where they wouldn't bear it). For a friend's sake
// there is none, and what the one who pays can't bear the mediator adds itself, as long as the peace is worth that to it
// (its own treaty_score). An AI pays only what the peace is worth to it.
// It speaks only when something can come of it (mediate_offer works both treaties out before the first word): a human never
// gets an offer the other side turns down by itself. A human in the war is the one asked first, else the one who buys
// the peace or whom a friend's sake is asked of; the other's treaty waits for that yes (g_mediate.next) - and, when the
// mediator has spent the gift of its own meanwhile, for that. No mediator at war with either, or a vassal; the two are
// bothered by any mediator again after MEDIATE_AGAIN_MS, twice and four times that once such an attempt came to
// nothing, a human by any AI no sooner than MEDIATE_HUMAN_MS. A human has MEDIATE_ANSWER_MS to answer; no answer costs
// nothing, nor does it to refuse what was for sale; to refuse a plea costs 3 points of the mediator's opinion, as any
// refused proposal.
// Lines: accept_mediation, refuse_mediation ({them} the mediator, {enemy} the other); an AI mediator's
// ask_peace_for_friend (to the stronger side), sell_peace (to a losing side, for a fee), arrange_peace (to anyone else asked
// first: a human friend, a human on the other side, a winning customer) ({them} the one asked, {enemy} the other). System lines peace_mediated,
// mediated_broken. Tests: treaty offer A B peace:N, own_peace:N; treaty (the words that stand, the peaces made);
// diplo mediate M P Q [paid]; tests/probes/mediate.eeai, tests/probes/peacemaker.eeai.
#define MEDIATE_MS 300000u
#define MEDIATE_HOLD_MS 1800000u
#define MEDIATE_AGAIN_MS 600000u    // AN AI IN THE MIDDLE: the same two asked again (twice, four times that after failures)
#define MEDIATE_HUMAN_MS 900000u    // ... a human asked by any AI (5 minutes until 2026-12-28: too often for the player)
#define MEDIATE_ANSWER_MS 180000u   // ... a human's time to answer
internal struct {
    struct treaty word[PLAYER_SLOTS][PLAYER_SLOTS];     // [m][a]: the treaty of m and a that a agreed to, held for b's yes
    uint32_t until[PLAYER_SLOTS][PLAYER_SLOTS];         // ... to then (game time; 0: none)
    uint8_t war[PLAYER_SLOTS][PLAYER_SLOTS];            // ... and whether the two were at war as it did
    uint8_t by[PLAYER_SLOTS][PLAYER_SLOTS];             // [a][b], a < b: who made peace between the two (0: nobody)
    uint32_t at[PLAYER_SLOTS][PLAYER_SLOTS];            // ... and when
    uint32_t tried[PLAYER_SLOTS][PLAYER_SLOTS];         // [a][b], a < b: when an AI last asked for a peace of the two
    uint8_t failed[PLAYER_SLOTS][PLAYER_SLOTS];         // ... and how often in a row nothing came of it
    struct treaty next[PLAYER_SLOTS][PLAYER_SLOTS];     // [m][a]: what AI m asks the other of the two once a has agreed (n 0: nothing)
    uint8_t sale[PLAYER_SLOTS][PLAYER_SLOTS];           // ... and whether m gets a fee for it
    uint32_t human_at[PLAYER_SLOTS];                    // [h]: when an AI last asked human h for one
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
// whether item it of t, a tribute of the mediator's, comes from the other of the two (WHO PAYS): not the mediator's to pay
internal int mediate_from(const struct treaty *t, const struct treaty_item *it) {
    const struct treaty_item *p = mediated(t);
    return p && it->kind == TI_TRIBUTE && it->third && it->by != p->by;
}
// why what else is in t can't be carried out now (a word's key; NULL: it can) - without the peace itself and a threat's
// war, which is no part of the deal
internal const char *mediate_rest(const struct treaty *t) {
    struct treaty c = *t;
    c.n = 0;
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        if (it->kind == TI_PEACE_WITH || tr_against_other(t, it) || mediate_from(t, it)) continue;
        c.item[c.n] = *it;
        if (it->kind == TI_TRIBUTE) c.item[c.n].third = 0;   // (whom it is for: nothing to its cost)
        c.n++;
    }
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
            if (it->kind != TI_TRIBUTE || mediate_from(q, it)) continue;
            cost[it->by][it->res] += tr_cost(player_at(it->by), it->amount);
            if (player_get_stock(player_at(it->by), it->res) < cost[it->by][it->res]) return 0;
        }
    }
    return 1;
}
// whether `by` pays a tribute in t
internal int mediate_paid_by(const struct treaty *t, int by) {
    for (int i = 0; i < t->n; i++) if (t->item[i].kind == TI_TRIBUTE && t->item[i].by == by) return 1;
    return 0;
}
// t a peace its human h would pay for, or one the AI is paid for: refusing it costs nothing (ai/treaty.c)
internal int mediate_sold(const struct treaty *t, int h) {
    const struct treaty_item *it = mediated(t);
    return it && it->by == h && (mediate_paid_by(t, h) || g_mediate.sale[t->from][h]);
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
        for (int k = 0; k < 2; k++) if (mediate_paid_by(&c[k], k ? b : a)) thanks[k] /= 2;   // (paid for)
        tr_relation(a, b, REL_NEUTRAL, now);
        for (int k = 0; k < 2; k++) {
            int x = k ? b : a, y = k ? a : b, threat = treaty_kind(&c[k]) == TK_THREAT;
            if (mod_ai(x)) {
                op_event(OP_PEACE, x, y, 10, 0);
                if (!threat) op_event(OP_MEDIATED, x, m, thanks[k], y);
            } else block_line(x, sysf("now_neutral", player_at(y), player_at(x), NULL, NULL));
        }
        if (treaty_kind(&c[0]) != TK_THREAT && treaty_kind(&c[1]) != TK_THREAT) ideology_deed(DEED_MAKES_PEACE, m, a);
        if (!mod_ai(m)) block_line(m, sysf("peace_mediated", player_at(a), player_at(m), player_at(b), NULL));
        int lo = a < b ? a : b, hi = a < b ? b : a;
        g_mediate.by[lo][hi] = (uint8_t)m;
        g_mediate.at[lo][hi] = now ? now : 1;
        g_mediate.failed[lo][hi] = 0;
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
// a treaty of m's to `who`: its peace with `with`
internal struct treaty mediate_treaty(int m, int who, int with) {
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)m, t.to = (uint8_t)who, t.op = TR_PROPOSE, t.n = 1;
    t.item[0].kind = TI_PEACE_WITH, t.item[0].by = (uint8_t)who, t.item[0].third = (uint8_t)with;
    return t;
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
    struct treaty q = mediate_treaty(m, b, a), *next = &g_mediate.next[m][a];
    if (held.from == m && next->n && next->to == b) {   // AI m's own plan: its treaty for b
        if (treaty_check(next)) return;   // (m has spent what it passes on: mediate_tick asks once it has it again)
        q = *next;
        next->n = 0;
    }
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
// t gives `amount` more of res by `by` - for or from `third` (WHO PAYS; 0: its own)
internal void mediate_add(struct treaty *t, int by, int third, int res, int amount) {
    int i = 0;
    while (i < t->n && !(t->item[i].kind == TI_TRIBUTE && t->item[i].by == by && t->item[i].third == third && t->item[i].res == res)) i++;
    if (i == TREATY_ITEMS) return;
    if (i == t->n) t->item[t->n++] = (struct treaty_item){ TI_TRIBUTE, (uint8_t)by, (uint8_t)res, (uint8_t)third, 0 };
    t->item[i].amount += amount;
}
// what of res player `by` gives in t costs it
internal int mediate_cost(const struct treaty *t, int by, int res) {
    int cost = 0;
    for (int i = 0; i < t->n; i++)
        if (t->item[i].kind == TI_TRIBUTE && t->item[i].by == by && t->item[i].res == res) cost += tr_cost(player_at(by), t->item[i].amount);
    return cost;
}
// whether AI `who` says yes to t now; a human may
internal int mediate_takes(const struct treaty *t, int who) {
    const char *hard = NULL;
    return !treaty_check(t) && (!mod_ai(who) || (treaty_score(t, who, &hard) > 0 && !hard));
}
// the price u, who refuses its peace with w at su points, wants for it: added to *tw and *tu in steps, each of the
// resource that brings u the most for what it costs w (to whom the peace alone is worth sw points; a human: by the share
// of its stock) - and, `gift`, of the mediator's own once w can't bear any more. 1: u agrees
internal int mediate_price(int m, int w, int u, float sw, float su, int gift, struct treaty *tw, struct treaty *tu) {
    const char *hard = NULL;
    for (int k = 0, step = TRADE_MIN; k < 200; k++, step += k % 10 ? 0 : TRADE_MIN) {
        float have = trade_points(tu, u, &hard), paid = trade_points(tw, w, &hard), best = 0;
        if (su + have > 0 && mediate_takes(tu, u)) return 1;
        int by = 0, res = 0;
        for (int r = 2; r < 7; r++) {
            struct treaty a = *tw, b = *tu;
            mediate_add(&a, w, u, r, step), mediate_add(&b, m, w, r, step);
            int cost = mediate_cost(&a, w, r), stock = player_get_stock(player_at(w), r);
            if (cost > stock) continue;
            float after = trade_points(&a, w, &hard);
            if (mod_ai(w) && sw + after <= 0) continue;
            float much = mod_ai(w) ? paid - after : (float)cost / (float)stock, v = (trade_points(&b, u, &hard) - have) / (much > 0.001f ? much : 0.001f);
            if (v > best) best = v, by = w, res = r;
        }
        for (int r = 2; r < 7 && gift && !by; r++) {
            struct treaty b = *tu;
            const char *h1 = NULL, *h2 = NULL;
            mediate_add(&b, m, 0, r, step);
            if (mediate_cost(&b, m, r) > player_get_stock(player_at(m), r)) continue;
            if (treaty_score(tw, m, &h1) + treaty_score(&b, m, &h2) <= 0 || h1 || h2) continue;
            float v = trade_points(&b, u, &hard) - have;
            if (v > best) best = v, res = r;
        }
        if (!res) return 0;
        if (by) mediate_add(tw, w, u, res, step), mediate_add(tu, m, w, res, step);
        else mediate_add(tu, m, 0, res, step);
    }
    return 0;
}
// what AI w, to whom the peace is worth sw points, offers human u for it: half of that, in what costs w the least for
// what u has of it - nothing under TRADE_MIN_HUMAN
internal void mediate_present(int m, int w, int u, float sw, struct treaty *tw, struct treaty *tu) {
    struct treaty a0 = *tw, b0 = *tu;
    const char *hard = NULL;
    int sum = 0;
    for (;; sum += TRADE_MIN) {
        float paid = trade_points(tw, w, &hard), best = 0;
        int res = 0;
        for (int r = 2; r < 7; r++) {
            struct treaty a = *tw;
            mediate_add(&a, w, u, r, TRADE_MIN);
            float after = trade_points(&a, w, &hard);
            if (mediate_cost(&a, w, r) > player_get_stock(player_at(w), r) || sw + after < sw / 2) continue;
            float much = paid - after, v = 1 / ((much > 0.001f ? much : 0.001f) * (float)(player_get_stock(player_at(u), r) + mediate_cost(&a, w, r)));
            if (v > best) best = v, res = r;
        }
        if (!res) break;
        mediate_add(tw, w, u, res, TRADE_MIN), mediate_add(tu, m, w, res, TRADE_MIN);
    }
    if (sum < TRADE_MIN_HUMAN) *tw = a0, *tu = b0;
}
// the two treaties AI m could end the war of p and q with, for p's sake or for a fee of p's (AN AI IN THE MIDDLE): *tp
// p's, *tq q's, and *first who is asked first; why not (NULL: it could)
internal const char *mediate_offer(int m, int p, int q, int paid, uint32_t now, struct treaty *tp, struct treaty *tq, int *first) {
    ee_player *pm = player_at(m), *pp = p > 0 && p < PLAYER_SLOTS ? player_at(p) : NULL, *pq = q > 0 && q < PLAYER_SLOTS ? player_at(q) : NULL;
    const char *hard = NULL, *w;
    if (!pm || !pp || !pq || p == q || p == m || q == m || is_out(pp) || is_out(pq)) return "no two others in the game";
    if (relation_of(p, q) != REL_ENEMY || relation_of(q, p) != REL_ENEMY) return "the two are not at war both ways";
    if (is_vanilla_idx(p) || is_vanilla_idx(q)) return "the game's own computer player";
    if (is_vassal(p) || is_vassal(q)) return "a vassal: its lord decides";
    if (at_war(m, p) || at_war(m, q)) return "at war with one of the two itself";
    if (!have_met(m, p) || !have_met(m, q)) return "it has not met both";
    if (g_mediate.until[m][p] || g_mediate.until[m][q]) return "it has the word of one of them already";
    if ((w = quiet_between(m, p)) != NULL || (w = quiet_between(m, q)) != NULL) return w;
    *first = mod_ai(p) != mod_ai(q) ? (mod_ai(p) ? q : p) : paid ? p : q;
    int lo = p < q ? p : q, hi = p < q ? q : p, f = g_mediate.failed[lo][hi];
    uint32_t last = g_mediate.tried[lo][hi];
    if (last && now >= last && now - last < MEDIATE_AGAIN_MS << (f < 2 ? f : 2)) return "the two were asked lately";
    last = g_mediate.human_at[*first];
    if (!mod_ai(*first) && last && now >= last && now - last < MEDIATE_HUMAN_MS) return "an AI asked them for a peace lately";
    *tp = mediate_treaty(m, p, q), *tq = mediate_treaty(m, q, p);
    if ((w = treaty_check(tp)) != NULL || (w = treaty_check(tq)) != NULL) return word(w);
    float sp = mod_ai(p) ? treaty_score(tp, p, &hard) : 1;
    if (hard) return "the first would refuse, whatever it is offered";
    float sq = mod_ai(q) ? treaty_score(tq, q, &hard) : 1;
    if (hard) return "the other would refuse, whatever it is offered";
    if (sp <= 0 && (sq <= 0 || paid || !mod_ai(q))) return "the first would refuse";
    if (sp <= 0) {   // (a friend that won't have the peace: the other side pays for it)
        if (!mediate_price(m, q, p, sq, sp, 1, tq, tp)) return "the first would want more than anyone would pay for it";
    } else if (sq <= 0) {
        if (!mediate_price(m, p, q, sp, sq, !paid, tp, tq)) return "the other would want more than anyone would pay for it";
    }
    if (paid) {   // the fee, a quarter less each time: what they have, what the peace is worth to them
        double fee = 0;
        if (persona_value(pm, pp, "attitude.peace_fee", &fee, NULL, 0) != 1 || fee < 1) return "its personality asks no fee (attitude.peace_fee)";
        int res = 0, most = 0, amount = ((int)(fee > 1000000 ? 1000000 : fee) + 9) / 10 * 10;
        for (int r = 2; r < 7; r++) {
            int left = player_get_stock(pp, r) - mediate_cost(tp, p, r);
            if (left > most) most = left, res = r;
        }
        for (;; amount = amount * 3 / 40 * 10) {
            if (!res || amount < TRADE_MIN) return "they can't pay a fee, or it is not worth that to them";
            struct treaty t = *tp;
            mediate_add(&t, p, 0, res, amount);
            if (!mediate_takes(&t, p)) continue;
            *tp = t;
            break;
        }
    }
    if (!mod_ai(q) && mod_ai(p)) mediate_present(m, p, q, sp + trade_points(tp, p, &hard), tp, tq);
    return mediate_takes(tp, p) && mediate_takes(tq, q) ? NULL : "one of them would refuse";
}
// why AI m can't end the war of p and q now (NULL: it can) - whether it would is its personality's
// (ai/deeds.c)
internal const char *mediate_refused(int m, int p, int q, int paid, uint32_t now) {
    struct treaty tp, tq;
    int first;
    g_veto_quiet = 1;
    const char *why = mediate_offer(m, p, q, paid, now, &tp, &tq, &first);
    g_veto_quiet = 0;
    return why;
}
// AI m asks the first of the two; the other when that one has agreed (mediate_agreed)
internal void mediate_make(ee_player *pl, int m, int p, int q, int paid, uint32_t now) {
    struct treaty tp, tq;
    char what[600], then[600];
    int first;
    g_veto_quiet = 1;
    const char *why = mediate_offer(m, p, q, paid, now, &tp, &tq, &first);
    g_veto_quiet = 0;
    if (why) return;
    const struct treaty *t = first == p ? &tp : &tq, *u = first == p ? &tq : &tp;
    int losing = side_power(p, q) < side_power(q, p), what_deed = paid ? DEED_SELL_PEACE : DEED_ASK_PEACE;
    if (say_first(pl, paid && first == p && losing ? L_SELL_PEACE : !paid && first == q && losing ? L_ASK_PEACE_FOR_FRIEND : L_ARRANGE_PEACE,
                  player_at(first), player_at(u->to), deed_again, what_deed, p, q)) return;
    int lo = p < q ? p : q, hi = p < q ? q : p, a = first, b = u->to;
    g_mediate.tried[lo][hi] = now ? now : 1;
    if (g_mediate.failed[lo][hi] < 250) g_mediate.failed[lo][hi]++;   // (until the peace is made: mediate_done)
    if (!mod_ai(a)) g_mediate.human_at[a] = now ? now : 1;
    g_mediate.next[m][a] = *u;
    g_mediate.sale[m][a] = (uint8_t)paid;
    treaty_text(t, what, sizeof what);
    treaty_text(u, then, sizeof then);
    if (g_log) fprintf(g_log, "# mediate: P%d at %.1f min asks P%d (%s) for peace with P%d%s: %s; then P%d (%s): %s - P%d (%s) its %s, P%d its %s; "
                       "power %.0f and %.0f, %u units lost between the two in %d minutes\n", m, now / 60000.0, a, mod_ai(a) ? "AI" : "human", b,
                       paid ? ", for a fee" : "", what, b, mod_ai(b) ? "AI" : "human", then, p, losing ? "losing" : "winning", regard_role_key(m, p), q,
                       regard_role_key(m, q), side_power(p, q), side_power(q, p), fought_within(p, q, QUIET_MIN), QUIET_MIN);
    treaty_proposed(t);
}
// diplo mediate M P Q [paid]: AI M ends the war of P and Q now, for P's sake or for a fee of P's; the clocks are not asked. 1: args were this
internal int mediate_cmd(char *out, const char *args) {
    int m = 0, a = 0, b = 0, n = 0;
    if (sscanf(args, "mediate %d %d %d%n", &m, &a, &b, &n) < 3) return 0;
    if (!mod_ai(m) || !player_at(m)) { REPLY("error: diplo mediate M P Q [paid] - P%d is no AI of the mod\n", m); return 1; }
    int paid = strstr(args + n, "paid") != NULL, lo = pslot(a < b ? a : b), hi = pslot(a < b ? b : a);
    uint32_t now = game_time();
    const char *self = deed_refused(m, paid ? DEED_SELL_PEACE : DEED_ASK_PEACE, a, b, now);
    g_mediate.tried[lo][hi] = g_mediate.human_at[pslot(a)] = g_mediate.human_at[pslot(b)] = 0;
    const char *why = mediate_refused(m, a, b, paid, now);
    if (!why) mediate_make(player_at(m), m, a, b, paid, now);
    REPLY("P%d for peace between P%d and P%d: %s (its deed now: %s)\n", m, a, b, why ? why : !at_war(a, b) ? "made" :
          g_tr_pend[pslot(a)][pslot(m)].at || g_tr_pend[pslot(b)][pslot(m)].at ? "it waits for the answer" : "asked", self ? self : "it may");
    return 1;
}
// every safe point: what an AI asked a human for and got no answer to, or what has come about without him, is gone
internal void mediate_unanswered(uint32_t now) {
    for (int h = 1; h < PLAYER_SLOTS; h++)
        for (int p = 1; p < PLAYER_SLOTS; p++) {
            uint32_t at = g_tr_pend[h][p].at;
            if (!at || !mod_ai(p) || !mediated(&g_tr_pend[h][p].t) || haggle_countered(h, p)) continue;
            int late = now >= at && now - at >= MEDIATE_ANSWER_MS;
            const char *bad = late ? NULL : treaty_check(&g_tr_pend[h][p].t);
            if (!late && !bad) continue;
            g_tr_pend[h][p].at = 0;
            os_atomic_inc(&g_tr_pend_seq);
            if (late) talk_note_for(p, h, word("ds_offer_expired"));
            if (g_log) fprintf(g_log, "# mediate: P%d's proposal to P%d is gone at %.1f min: %s\n", p, h, now / 60000.0, late ? "unanswered" : bad);
        }
}
// every safe point (every PC, by game time): the words given - due, or off -, and the peaces made, broken or old
internal void mediate_tick(void) {
    uint32_t now = game_time();
    mediate_unanswered(now);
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
            if (!why && g_mediate.next[m][a].n && g_mediate.next[m][a].to == b && !treaty_check(&g_mediate.next[m][a])) {   // (AI m can pay b now)
                struct treaty q = g_mediate.next[m][a];
                g_mediate.next[m][a].n = 0;
                g_mediate_ask = 1;
                treaty_proposed(&q);
                g_mediate_ask = 0;
                continue;
            }
            if (!why) continue;
            g_mediate.next[m][a].n = 0;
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
