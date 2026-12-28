// HAGGLING (the player 2026-12-15: "the price naming or full numbers should maybe be hidden into an debug mode only?
// leaving the player only with vaque hints and the ai's lines"; "what do you think of anyoance? kinda a short term
// opinion that increases the ais limits for each failed offer, fadding quickly"; told both as one thing: "yes, build
// both together"). Until then a refusal named the exact tribute that would tip it and "What would it take?" asked for
// it beforehand: diplomacy was paying the number on the screen. Included by eeaimod.c after trade.c.
//
// A HINT INSTEAD OF A PRICE (haggle_hint): a refusal says how far off the offer was, in four steps - almost, somewhat
// more, far more, out of the question (a trade: an insult) -, and what the AI is short of. The steps are read from
// the points missing (treaty_score); a trade's from the part missing of what the AI wants back (a small trade is worth
// a point or two: in points every one would be "almost"), tributes offered for a peace or an alliance also by their
// part of what it takes (200 gold where 3000 would do is far from it, whatever the points). A threat's: whether it made the AI waver; a surrender's
// (ai/treaty.c A SURRENDER): that it would take a smaller income share, or that it fights on. What the rules don't
// allow at all is said as ever. The numbers: [general] diplomacy_numbers, this PC's alone - it changes words only.
//
// ANNOYANCE: what player j's refused offers make the AI ask more for the next one: 0 to HAGGLE_MAX, at the most half as
// much again of all it wants for the deal (haggle_weight; one that costs no tribute: at least as if it wanted
// HAGGLE_LEAST points - so a peace it would just take is refused for a while). No part of its opinion: it fades by itself, from the most in 5 minutes (the forgiving in 3, the unforgiving in
// 10), and a deal made ends it. An offer adds by how far off it was (2, 4, 7, 10 points, for the proud up to half as
// much again, for the humble half): the first of its kind half of that, one no better than those before it the whole,
// one that closes a quarter of the gap they left a fifth - that is haggling -, a smaller step between the two (offers
// of the same items within HAGGLE_AGAIN_MS). What the rules forbid adds
// nothing, nor a gift, nor a threat (a threat has its own memory: memory.c OP_THREATENED). From HAGGLE_TIRED on it
// says so and makes no counter-offers. AIs' offers among themselves count alike.
//
// THE COUNTER-OFFER: a human's offer that is almost or somewhat too little, while the AI isn't tired of them, is
// answered with an offer of its own (g_tr_pend, the screen's card): the same treaty with more of the tribute in it,
// or with one of what it is short of - not the least it would take but what it would like, 1.1 to 1.4 times that by
// its greed and the dice, as far as they can pay, and after a better offer half way down from what it asked last
// (haggling leads somewhere); a surrender asked for with too large a share: its vassalage with a
// smaller one. It is gone after HAGGLE_ANSWER_MS or with their next offer; not taking it costs nothing.
// Tests: treaty offer A B ITEM... [ask], treaty annoyed A B [V].
#define HAGGLE_MAX 20.0f
#define HAGGLE_TIRED 10.0f
#define HAGGLE_LEAST 10.0f
#define HAGGLE_FADE 4.0f            // points a minute (forgiveness 50)
#define HAGGLE_AGAIN_MS 300000u     // an offer within it is the last one's successor
#define HAGGLE_ANSWER_MS 180000u
enum { HG_NONE, HG_ALMOST, HG_MORE, HG_FAR, HG_NEVER };
internal struct haggle_st {
    float v[PLAYER_SLOTS][PLAYER_SLOTS];                // [ai][j]: ai's annoyance by j's offers as of at
    uint32_t at[PLAYER_SLOTS][PLAYER_SLOTS];
    uint32_t last[PLAYER_SLOTS][PLAYER_SLOTS];          // j's last refused offer to ai (0: none, or a deal since), its kind and the least missing so far
    uint32_t shape[PLAYER_SLOTS][PLAYER_SLOTS];
    float miss[PLAYER_SLOTS][PLAYER_SLOTS];
    int32_t asked[PLAYER_SLOTS][PLAYER_SLOTS];          // ai's last counter-offer to j: its tribute's amount and resource (0: none since a deal)
    uint8_t asked_res[PLAYER_SLOTS][PLAYER_SLOTS], better[PLAYER_SLOTS][PLAYER_SLOTS];   // ... and whether j's last offer was better than those before it
    uint8_t counter[PLAYER_SLOTS][PLAYER_SLOTS];        // [h][ai]: the proposal waiting in g_tr_pend is ai's counter-offer
} g_haggle;                         // (saved with the game)
internal int g_haggle_raw;          // treaty_score without the annoyance (haggle_score)

internal float annoyance(int ai, int j) {
    float v = g_haggle.v[pslot(ai)][pslot(j)];
    uint32_t now = game_time(), at = g_haggle.at[pslot(ai)][pslot(j)];
    if (v <= 0 || now < at) return v > 0 ? v : 0;
    v -= HAGGLE_FADE * (0.5f + (float)trait(player_at(ai), T_FORGIVENESS) / 100) * (float)(now - at) / 60000.0f;
    return v > 0 ? v : 0;
}
internal void annoyance_set(int ai, int j, float v) {
    g_haggle.v[pslot(ai)][pslot(j)] = v < 0 ? 0 : v > HAGGLE_MAX ? HAGGLE_MAX : v;
    g_haggle.at[pslot(ai)][pslot(j)] = game_time();
}
internal int haggle_tired(int ai, int j) { return annoyance(ai, j) >= HAGGLE_TIRED; }
internal void haggle_clear(int ai, int j) {   // a deal made
    g_haggle.v[pslot(ai)][pslot(j)] = 0;
    g_haggle.last[pslot(ai)][pslot(j)] = 0;
    g_haggle.asked[pslot(ai)][pslot(j)] = 0;
}
// the other side's tributes to AI ai in t, in points
internal float haggle_given(const struct treaty *t, int ai) {
    struct treaty in = *t;
    const char *hard = NULL;
    in.n = 0;
    for (int i = 0; i < t->n; i++) if (t->item[i].kind == TI_TRIBUTE && t->item[i].by != ai) in.item[in.n++] = t->item[i];
    return in.n ? trade_points(&in, ai, &hard) : 0;
}
// what AI ai wants for what it gives in t - its tributes, its peace ... -, t worth s to it, in points
internal float haggle_wanted(const struct treaty *t, int ai, float s) {
    float want = haggle_given(t, ai) - s;
    return want > 0 ? want : 0;
}
// the points ai's annoyance takes off offer t that is worth s to it (treaty_score)
internal float haggle_weight(const struct treaty *t, int ai, float s) {
    if (g_haggle_raw || ai != t->to) return 0;
    float v = annoyance(ai, t->from);
    if (v <= 0 || treaty_kind(t) != TK_PROPOSAL) return 0;
    float want = haggle_wanted(t, ai, s);
    if (want < HAGGLE_LEAST && !tr_only_tributes(t)) want = HAGGLE_LEAST;
    return want * 0.5f * v / HAGGLE_MAX;
}
internal float haggle_score(const struct treaty *t) {   // what t is worth to the AI asked, its mood aside
    const char *hard = NULL;
    g_haggle_raw = 1;
    float s = treaty_score(t, t->to, &hard);
    g_haggle_raw = 0;
    return s;
}
// how far off t is, worth s points to the AI asked: *miss the part of its wanted (a trade) or the points missing
internal int haggle_grade(const struct treaty *t, float s, float *miss) {
    static const float k_part[3] = { 0.1f, 0.3f, 0.6f }, k_points[3] = { 5, 15, 40 };
    int trade = tr_only_tributes(t), g = HG_ALMOST;
    *miss = 0;
    if (s > 0) return HG_NONE;
    float want = trade ? haggle_wanted(t, t->to, s) : 0;
    *miss = !trade ? -s : want > 0.001f ? -s / want : 0;
    while (g < HG_NEVER && *miss > (trade ? k_part : k_points)[g - 1]) g++;
    float got = trade ? 0 : haggle_given(t, t->to);   // (a tribute for a peace: by its part too, up to "far more")
    for (int q = HG_ALMOST; got > 0 && q < HG_FAR; q++) if (-s / (got - s) > k_part[q - 1] && g <= q) g = q + 1;
    return g;
}
// what kind of offer t is, for "the same again": its items but the amounts (every trade is one kind)
internal uint32_t haggle_shape(const struct treaty *t) {
    uint32_t h = 1;
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        if (it->kind == TI_TRIBUTE || it->kind == TI_SHARE) continue;
        h += ((uint32_t)it->kind << 10 | (uint32_t)it->by << 5 | it->third) * 2654435761u;   // (a sum: in any order)
    }
    return h;
}
// the AI asked refuses offer t for its worth alone: the annoyance it adds
internal int g_mediate_ask;   // ai/mediate.c: asked because another agreed - not an offer j thought of
internal void haggle_refused(const struct treaty *t) {
    static const float k_add[5] = { 0, 2, 4, 7, 10 };
    static const char *const k_word[5] = { "-", "almost", "somewhat short", "far too little", "out of the question" };
    int ai = t->to, j = t->from;
    float miss, raw = haggle_score(t);
    if (treaty_kind(t) != TK_PROPOSAL || g_mediate_ask || (mod_ai(j) && supply_asked(t))) return;   // (an AI asks for supplies in its need, seldom: no bad offer)
    int g = haggle_grade(t, raw, &miss);
    if (!g) return;   // (its mood alone refused it: that is the answer to the offers before)
    uint32_t now = game_time(), last = g_haggle.last[ai][j], shape = haggle_shape(t);
    int again = last && now >= last && now - last < HAGGLE_AGAIN_MS && shape == g_haggle.shape[ai][j];
    float gap = g_haggle.miss[ai][j], closed = again && gap > 0.001f ? 1 - miss / gap : 0;
    int better = closed > 0.02f;
    float part = !again ? 0.5f : closed >= 0.25f ? 0.2f : closed > 0 ? 1 - closed * 3.2f : 1;
    float was = annoyance(ai, j), add = k_add[g] * (0.5f + (float)trait(player_at(ai), T_PRIDE) / 100) * part;
    annoyance_set(ai, j, was + add);
    g_haggle.last[ai][j] = now ? now : 1;
    g_haggle.shape[ai][j] = shape;
    g_haggle.better[ai][j] = (uint8_t)better;
    if (!again) g_haggle.asked[ai][j] = 0;
    if (!again || miss < g_haggle.miss[ai][j]) g_haggle.miss[ai][j] = miss;
    if (g_log) fprintf(g_log, "# haggle: P%d's offer to P%d at %.1f min: %s (%.2f missing, score %.1f without its mood), %s - annoyance %.1f + %.1f = %.1f\n", j, ai,
                       now / 60000.0, k_word[g], miss, raw, better ? "better than before" : again ? "no better than before" : "a new one", was, add, annoyance(ai, j));
}
// the resource AI ai lacks most for its plans and doesn't give away in t (0: none)
internal int haggle_short(const struct treaty *t, int ai) {
    struct trade_view v;
    int best = 0;
    trade_view_of(player_at(ai), ai, &v);
    for (int r = 2; r < 7; r++) {
        int gives = 0;
        for (int i = 0; i < t->n; i++) gives |= t->item[i].kind == TI_TRIBUTE && t->item[i].by == ai && t->item[i].res == r;
        if (!gives && v.need[r] - v.stock[r] >= TRADE_MIN && (!best || v.need[r] - v.stock[r] > v.need[best] - v.stock[best])) best = r;
    }
    return best;
}
// offer t, worth s <= 0 to the AI asked, in a hint
internal void haggle_hint(const struct treaty *t, float s, char *out, int cap) {
    static const char *const k_hint[5] = { "", "ds_h_almost", "ds_h_more", "ds_h_far", "ds_h_never" };
    int ai = t->to, trade = tr_only_tributes(t), tired = annoyance(ai, t->from) >= HAGGLE_TIRED, r;
    float miss;
    int g = haggle_grade(t, s, &miss);
    const char *k;
    if (treaty_kind(t) == TK_THREAT) {   // (a threat that weighs nothing moves nobody, however little is missing)
        int moved = g <= HG_MORE && threat_weight(t->from, ai, tr_against_kind(t) == TI_LEAVE, NULL) > 0;
        snprintf(out, (size_t)cap, "%s", word(moved ? "ds_h_wavers" : "ds_h_unmoved"));
        return;
    }
    if (surrender_asked(t)) k = surrender_share(t) >= 0 ? "ds_h_less" : "ds_tr_fights_on";
    else if (tired && haggle_score(t) > 0) { snprintf(out, (size_t)cap, "%s", word("ds_h_tired")); return; }
    else k = g == HG_NEVER && trade ? "ds_h_insult" : k_hint[g];
    if (tired) snprintf(out, (size_t)cap, "%s; %s", word(k), word("ds_h_tired"));
    else if (!surrender_asked(t) && g <= HG_FAR && (r = haggle_short(t, ai)) != 0) snprintf(out, (size_t)cap, "%s; %s: %s", word(k), word("ds_h_short"), word(k_tr_res[r]));
    else snprintf(out, (size_t)cap, "%s", word(k));
}
// why t, worth s <= 0 to the AI asked, is refused, for the player at this PC: the hint, or ([general]
// diplomacy_numbers) the price
internal void haggle_why(const struct treaty *t, float s, char *out, int cap, int *price, int *res) {
    *price = 0, *res = 5;
    if (!g_set.diplomacy_numbers) { haggle_hint(t, s, out, cap); return; }
    char why[200];
    tr_short_text(t, s, player_at(t->from), player_at(t->to), why, sizeof why, price, res);
    snprintf(out, (size_t)cap, "%s; %.0f %s %.0f", why, s, word("ds_h_annoyed"), annoyance(t->to, t->from));
}
// what an AI asks where `least` would do: what it would like to have, more the greedier (dice: some more yet, 0..15)
internal int haggle_like(ee_player *pl, int least, int dice) {
    int want = (int)((float)least * (1.1f + (float)trait(pl, T_GREED) * 0.0015f + (float)dice * 0.01f));
    int step = want >= 500 ? 50 : 10;
    return (want + step - 1) / step * step;
}
// the AI's own offer for human's t it refuses (worth s to it): 1 made in *c, from the AI
internal int haggle_counter(const struct treaty *t, float s, struct treaty *c) {
    int h = t->from, ai = t->to, at = -1;
    ee_player *ph = player_at(h), *pl = player_at(ai);
    const char *hard = NULL;
    float miss;
    c->n = 0;
    if (mod_ai(h) || s > 0 || treaty_kind(t) != TK_PROPOSAL || annoyance(ai, h) >= HAGGLE_TIRED) return 0;
    *c = *t;
    if (surrender_asked(t)) {   // its vassalage for a smaller share: a step under the largest it would give, 25% at least if it gives any
        int share = surrender_share(t);
        for (int i = 0; i < c->n; i++) if (c->item[i].kind == TI_SHARE && c->item[i].by == ai) at = i;
        if (share < 0 || at < 0) { c->n = 0; return 0; }
        if (share > SHARE_STEP) share -= SHARE_STEP;
        if (share) c->item[at].amount = share;
        else memmove(&c->item[at], &c->item[at + 1], sizeof c->item[0] * (size_t)(c->n - at - 1)), c->n--;
    } else {
        int g = haggle_grade(t, s, &miss);
        if (tr_only_tributes(t) ? g > HG_MORE : miss > 15) { c->n = 0; return 0; }
        for (int i = 0; i < c->n && at < 0; i++) if (c->item[i].kind == TI_TRIBUTE && c->item[i].by == h) at = i;
        if (at < 0) {   // none yet: one more item, of what does the most for it
            int res = 5;
            tr_price(t, s, ph, pl, &res);
            for (int i = 0; i < t->n; i++) if (t->item[i].kind == TI_TRIBUTE && t->item[i].res == res) res = 0;   // (it gives that itself)
            if (!res || c->n >= TREATY_ITEMS) { c->n = 0; return 0; }
            memset(&c->item[at = c->n++], 0, sizeof c->item[0]);
            c->item[at].kind = TI_TRIBUTE, c->item[at].by = (uint8_t)h, c->item[at].res = (uint8_t)res;
        }
        float fee = player_get_tribute_fee(ph);
        int lo = c->item[at].amount, hi = (int)((float)player_get_stock(ph, c->item[at].res) / (1 + (fee > 0 ? fee : 0))) / 10 * 10, most = hi;
        c->item[at].amount = hi;
        if (hi <= lo || treaty_score(c, ai, &hard) <= 0 || hard) { c->n = 0; return 0; }   // (they can't pay it)
        while (hi - lo > 10) {
            int mid = (lo + hi) / 20 * 10;
            if (mid <= lo) break;
            c->item[at].amount = mid;
            if (treaty_score(c, ai, &hard) > 0 && !hard) hi = mid; else lo = mid;
        }
        int want = haggle_like(pl, hi, rnd_game(16)), was = g_haggle.asked[ai][h];
        if (was > 0 && g_haggle.better[ai][h] && g_haggle.asked_res[ai][h] == c->item[at].res) {
            int down = was > hi + hi / 10 ? (was + hi) / 2 : hi + hi / 20;
            if (down < want) want = (down + 9) / 10 * 10;
        }
        want = want < most ? want : most;
        c->item[at].amount = want;
        g_haggle.asked[ai][h] = want, g_haggle.asked_res[ai][h] = c->item[at].res;
    }
    c->from = (uint8_t)ai, c->to = (uint8_t)h, c->op = TR_PROPOSE;
    if (treaty_check(c)) c->n = 0;
    return c->n > 0;
}
// counter-offer c of an AI's goes to its human
internal void haggle_send(const struct treaty *c) {
    if (treaty_check(c)) return;   // (a language model took its time)
    g_tr_counter = 1;
    treaty_proposed(c);
    g_tr_counter = 0;
    g_haggle.counter[c->to][c->from] = 1;
}
// h's new offer to ai: ai's counter-offer to the last one is off
internal void haggle_off(int h, int ai) {
    if (!g_haggle.counter[pslot(h)][pslot(ai)]) return;
    g_haggle.counter[pslot(h)][pslot(ai)] = 0;
    if (!g_tr_pend[pslot(h)][pslot(ai)].at) return;
    g_tr_pend[pslot(h)][pslot(ai)].at = 0;
    os_atomic_inc(&g_tr_pend_seq);
}
internal int haggle_countered(int h, int ai) { return g_haggle.counter[pslot(h)][pslot(ai)]; }
// every safe point (before trade_tick: no trade offer of its own): the counter-offers without an answer are gone
internal void haggle_tick(void) {
    uint32_t now = game_time();
    for (int h = 1; h < PLAYER_SLOTS; h++)
        for (int p = 1; p < PLAYER_SLOTS; p++) {
            if (!g_haggle.counter[h][p]) continue;
            uint32_t at = g_tr_pend[h][p].at;
            if (at && now >= at && now - at < HAGGLE_ANSWER_MS) continue;
            if (at && g_log) fprintf(g_log, "# haggle: P%d's counter-offer to P%d unanswered at %.1f min - gone\n", p, h, now / 60000.0);
            if (at) talk_note_for(p, h, word("ds_trade_expired"));
            haggle_off(h, p);
        }
}
internal void haggle_new_game(void) { memset(&g_haggle, 0, sizeof g_haggle); }

// treaty offer A B ITEM... [ask]: A's offer to AI B, as A's screen sends it (ask: only what B makes of it); an ITEM:
// peace, alliance, vassal (B becomes A's), share:N (N% of B's income), +gold:N (A gives), -gold:N (B gives), peace:N (B's
// peace with player N), own_peace:N (A's; ai/mediate.c). 1: args were this
internal int haggle_cmd(char *out, const char *args) {
    int a = 0, b = 0, n = 0;
    float v;
    if (sscanf(args, "annoyed %d %d", &a, &b) == 2) {
        if (a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX || !mod_ai(a) || !player_at(b)) { REPLY("error: treaty annoyed A B [V] - AI A, player B\n"); return 1; }
        if (sscanf(args, "annoyed %d %d %f", &a, &b, &v) == 3) annoyance_set(a, b, v);
        REPLY("P%d's annoyance by P%d's offers: %.1f of %.0f%s\n", a, b, annoyance(a, b), HAGGLE_MAX, annoyance(a, b) >= HAGGLE_TIRED ? " - tired of them" : "");
        return 1;
    }
    if (sscanf(args, "offer %d %d %n", &a, &b, &n) < 2) return 0;
    struct treaty t, c;
    int ask = 0;
    char w[32];
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)a, t.to = (uint8_t)b, t.op = TR_PROPOSE;
    if (a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX || a == b || !player_at(a) || !mod_ai(b)) { REPLY("error: treaty offer A B ITEM... - player A, AI B\n"); return 1; }
    for (const char *p = args + n; sscanf(p, "%31s%n", w, &n) == 1 && t.n < TREATY_ITEMS; p += n) {
        struct treaty_item it = { 0 };
        int amount = strchr(w, ':') ? atoi(strchr(w, ':') + 1) : 0;
        it.by = (uint8_t)a, it.amount = amount;
        if (!strcmp(w, "ask")) { ask = 1; continue; }
        if (!strcmp(w, "peace")) it.kind = TI_PEACE;
        else if (!strncmp(w, "peace:", 6)) it.kind = TI_PEACE_WITH, it.by = (uint8_t)b, it.third = (uint8_t)pslot(amount), it.amount = 0;
        else if (!strncmp(w, "own_peace:", 10)) it.kind = TI_PEACE_WITH, it.third = (uint8_t)pslot(amount), it.amount = 0;
        else if (!strcmp(w, "alliance")) it.kind = TI_ALLIANCE;
        else if (!strcmp(w, "vassal")) it.kind = TI_VASSAL, it.by = (uint8_t)b;
        else if (!strcmp(w, "free")) it.kind = TI_FREE, it.by = (uint8_t)(g_lord[a] == b ? b : a);   // (by the lord of the two)
        else if (!strcmp(w, "war")) it.kind = TI_WAR, it.third = (uint8_t)b;   // or else war: a threat with the rest
        else if (!strncmp(w, "share:", 6)) it.kind = TI_SHARE, it.by = (uint8_t)b;
        else if (w[0] == '+' || w[0] == '-') {
            it.kind = TI_TRIBUTE, it.by = (uint8_t)(w[0] == '+' ? a : b);
            for (int r = 2; r < 7; r++) if (!strncmp(w + 1, k_trade_res[r], strlen(k_trade_res[r]))) it.res = (uint8_t)r;
        }
        if (!it.kind || (it.kind == TI_TRIBUTE && !it.res)) { REPLY("error: %s - peace, alliance, vassal, free, war, share:N, +gold:N, -gold:N, peace:N, own_peace:N, ask\n", w); return 1; }
        t.item[t.n++] = it;
    }
    const char *hard = NULL, *bad = treaty_check(&t);
    char hint[300] = "would accept", what[600];
    if (bad) { REPLY("not possible: %s\n", bad); return 1; }
    float s = treaty_score(&t, b, &hard), raw = haggle_score(&t), miss;
    int g = haggle_grade(&t, s, &miss);
    if (!hard && s <= 0) haggle_hint(&t, s, hint, sizeof hint);
    REPLY("score %.1f (%.1f without its mood, annoyance %.1f), step %d, %.2f missing - %s\n", s, raw, annoyance(b, a), g, miss, hard ? hard : hint);
    if (ask) return 1;
    treaty_proposed(&t);
    REPLY("annoyance now %.1f\n", annoyance(b, a));
    if (!g_tr_pend[a][b].at) return 1;
    c = g_tr_pend[a][b].t;
    treaty_text(&c, what, sizeof what);
    REPLY("waiting for P%d: %s%s\n", a, what, haggle_countered(a, b) ? " (its counter-offer)" : "");
    return 1;
}
