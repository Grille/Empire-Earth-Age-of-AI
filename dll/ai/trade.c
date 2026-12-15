// TRADE (the player 2026-12-15: "does the ai alredy handle trade? (i give 100 food, you give 300 gold) for example?" -
// it answered such a treaty, but a unit received counted 1 and a unit given 1.5 whatever the resource: it sold the iron
// it was short of for wood it could not spend, at the same rate to a friend and to one it was at war with, as often
// as it had the stock, and never asked for a trade itself. Told so and asked whether to make it real trade: "yes").
// WHAT A RESOURCE IS WORTH TO AN AI: a unit's worth by how much of it the AI would have with it - short while under
// what its plans hold of that resource (the priority list's rows, every one: the buildings laid and wanted, the
// research, the next epoch, the units saved for - priority.c prio_hold_all), spare once over that by more than a
// cushion (its personality's trade.cushion minutes of what it gathers of it, TRADE_CUSHION_MIN at least), plain
// between (100%). The personality's trade.short and trade.spare are the two worths (eeaimod's: 200%, 50%). What a
// treaty's tributes bring and take is the sum over its stock's way through these: the first units of a resource it
// is short of count double, the rest of a big delivery less; what it gives counts with the game's tribute fee on
// top (ai/treaty.c tr_cost: it pays that too).
// A TREATY'S TRIBUTES IN ITS SCORE (trade_points, for ai/treaty.c treaty_score): what it receives less
// trade.margin times what it gives, by that worth, at tribute_worth units a point of the opinion - a peace bought,
// a war paid for and a plain trade alike. The margin is worked out with them (eeaimod's: 100% for one it likes
// well, 120% for a stranger, up to 150% for one it dislikes, more for the greedy). No trade with an enemy: a treaty
// that has the AI give anything while the two are at war, without peace or an alliance in it and no threat, is
// refused whatever it offers (ds_tr_r_war_trade).
// ITS OWN OFFERS (trade_pass, each AI's minute, from minute 10): short of a resource for TRADE_SHORT_MIN minutes in a
// row (the one it lacks most) and with another spare, it offers the spare one for it - as much as is spare (with
// its fee) and no more than fills the lack, trade.rate of what it gives asked back (eeaimod's 70%: with the fee of
// 40% the other pays about what it gets; 0: it makes no offers), in steps of TRADE_STEP, TRADE_MIN at least. To
// whom: the players it is not at war with and does not dislike, the one it thinks most of first - an AI that would
// say yes (its own treaty_score: asked and answered at once), else a human (the diplomacy
// screen's card; TRADE_ANSWER_MS to answer, then the offer is gone - no answer costs nothing, nor does a refusal).
// The offer is cut to what the other can pay, and for an AI that would refuse it tried at a half and a quarter (the
// first units of a trade are the best ones for both: its spare stock is finite, as is what the other lacks).
// Not the same player again within TRADE_AGAIN_MS, one offer a minute. A human is not pestered: TRADE_MIN_HUMAN at
// least, one AI's offer in TRADE_HUMAN_ANY_MS, the same AI's after TRADE_HUMAN_MS - twice, three, four times that
// after one, two, three of its offers he refused or left unanswered in a row. Line trade_offer.
// Tests: diplo trade A [B] (its view of the five resources, what it would offer, and to B: its margin, why not).
#define TRADE_MIN 100              // an offer's spare amount at least
#define TRADE_STEP 50              // ... in steps of
#define TRADE_SHORT_MIN 2          // the minutes in a row short of a resource before it asks for it
#define TRADE_AGAIN_MS 300000u     // the same AI offered a trade again
#define TRADE_HUMAN_MS 600000u     // ... a human (times 1 + its offers he did not take in a row, 3 at most)
#define TRADE_HUMAN_ANY_MS 300000u // a human offered a trade by any AI again
#define TRADE_MIN_HUMAN 200        // an offer to a human at least (smaller ones are not worth his look)
#define TRADE_ANSWER_MS 180000u    // a human's time to answer an AI's offer
#define TRADE_CUSHION_MIN 300      // spare: at least this much over what its plans hold

internal struct trade_st {
    uint32_t asked[16][16];        // when AI [a] last offered [b] a trade (0: never)
    uint8_t short_min[16][7];      // the minutes in a row AI [a] has been short of resource [r]
    uint8_t ignored[16][16];       // AI [a]'s offers human [b] refused or left unanswered in a row (3 at most)
    uint32_t human_at[16];         // when human [b] was last offered a trade by any AI
    uint16_t offered[16], agreed[16];   // its offers, those an AI accepted (the pipe)
} g_trade;   // (saved with the game)
internal const char *const k_trade_res[7] = { "", "", "food", "wood", "stone", "gold", "iron" };

// an AI's resources as a trade sees them
struct trade_view { int stock[7], need[7]; float cushion[7], rate[7], u_short, u_spare, fee; };
internal void trade_view_of(ee_player *pl, int ai, struct trade_view *v) {
    double d;
    memset(v, 0, sizeof *v);
    v->u_short = persona_number(pl, "trade.short", &d) == 1 ? (float)d : 2.0f;
    v->u_spare = persona_number(pl, "trade.spare", &d) == 1 ? (float)d : 0.5f;
    v->u_short = v->u_short < 1 ? 1 : v->u_short > 10 ? 10 : v->u_short;      // (short never worth less than plain,
    v->u_spare = v->u_spare < 0.1f ? 0.1f : v->u_spare > 1 ? 1 : v->u_spare;   // spare never more: one way down)
    float min = persona_number(pl, "trade.cushion", &d) == 1 ? (float)d : 3.0f;
    min = min < 0 ? 0 : min > 30 ? 30 : min;
    prio_hold_all(pl, v->need);
    v->fee = player_get_tribute_fee(pl);
    for (int r = 2; r < 7; r++) {
        v->stock[r] = player_get_stock(pl, r);
        v->need[r] = v->need[r] < 0 ? 0 : v->need[r];
        v->rate[r] = g_rate[ai & 15].rate[r] > 0 ? g_rate[ai & 15].rate[r] : 0;
        v->cushion[r] = min * v->rate[r] > TRADE_CUSHION_MIN ? min * v->rate[r] : TRADE_CUSHION_MIN;
    }
}
// the worth of resource r between the stock levels a and b (a <= b)
internal float trade_span(const struct trade_view *v, int r, float a, float b) {
    float n = (float)v->need[r], c = n + v->cushion[r], w = 0;
    if (a < n) w += ((b < n ? b : n) - a) * v->u_short;
    if (b > n && a < c) w += (b < c ? b : c) - (a > n ? a : n);
    if (b > c) w += (b - (a > c ? a : c)) * v->u_spare;
    return w;
}
// how much more of resource res is worth value to AI ai (rounded up)
internal int trade_amount_worth(ee_player *pl, int ai, int res, float value) {
    struct trade_view v;
    trade_view_of(pl, ai, &v);
    float x = (float)v.stock[res], n = (float)v.need[res], c = n + v.cushion[res], a = 0;
    if (value <= 0) return 0;
    if (x < n) {
        float cap = (n - x) * v.u_short;
        if (value <= cap) return (int)ceilf(value / v.u_short);
        value -= cap, a += n - x, x = n;
    }
    if (x < c) {
        if (value <= c - x) return (int)ceilf(a + value);
        value -= c - x, a += c - x;
    }
    return (int)ceilf(a + value / v.u_spare);
}
// what AI pl wants back for what it gives them, by worth (1: an even trade)
internal float trade_margin(ee_player *pl, ee_player *them) {
    double d;
    if (!them || persona_value(pl, them, "trade.margin", &d, NULL, 0) != 1) return 1.2f;
    return d < 0.5 ? 0.5f : d > 5 ? 5.0f : (float)d;
}
// the tributes of treaty t in AI ai's score of it, in the opinion's points (0: none in it); *hard: a word's key when
// nothing would do
internal float trade_points(const struct treaty *t, int ai, const char **hard) {
    ee_player *pl = player_at(ai);
    int h = ai == t->from ? t->to : t->from, delta[7] = { 0 }, gives = 0, any = 0, calm = 0;
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        calm |= it->kind == TI_PEACE || it->kind == TI_ALLIANCE;
        if (it->kind != TI_TRIBUTE || it->res < 2 || it->res > 6 || it->amount <= 0) continue;
        any = 1;
        if (it->by == ai) delta[it->res] -= tr_cost(pl, it->amount), gives = 1;
        else delta[it->res] += it->amount;
    }
    if (!any || !pl) return 0;
    int war = relation_of(ai, h) == REL_ENEMY || relation_of(h, ai) == REL_ENEMY;
    if (gives && war && !calm && treaty_kind(t) != TK_THREAT) { *hard = "ds_tr_r_war_trade"; return -1000; }
    struct trade_view v;
    trade_view_of(pl, ai, &v);
    float in = 0, out = 0;
    for (int r = 2; r < 7; r++) {
        float s = (float)v.stock[r];
        if (delta[r] > 0) in += trade_span(&v, r, s, s + (float)delta[r]);
        else if (delta[r] < 0) out += trade_span(&v, r, s + (float)delta[r], s);
    }
    return (in - (gives ? trade_margin(pl, player_at(h)) : 1) * out) / tribute_worth(pl);
}

// the trade AI ai would offer now, as a treaty without its other side yet (item 0 what it gives, item 1 what it
// asks, t->to 0); why not (NULL: it would)
internal const char *trade_offer(ee_player *pl, int ai, const struct trade_view *v, struct treaty *t) {
    int want = 0, give = 0;
    double rate = 0;
    memset(t, 0, sizeof *t);
    for (int r = 2; r < 7; r++)
        if (g_trade.short_min[ai & 15][r] >= TRADE_SHORT_MIN && (!want || v->need[r] - v->stock[r] > v->need[want] - v->stock[want])) want = r;
    if (!want) return "short of nothing for 2 minutes";
    for (int r = 2; r < 7; r++) {
        float over = (float)(v->stock[r] - v->need[r]) - v->cushion[r];
        if (r != want && over > 0 && (!give || over > (float)(v->stock[give] - v->need[give]) - v->cushion[give])) give = r;
    }
    if (!give) return "nothing spare";
    if (persona_number(pl, "trade.rate", &rate) != 1 || rate <= 0) return "its personality makes no offers (trade.rate)";
    if (rate > 10) rate = 10;
    int lack = v->need[want] - v->stock[want];
    int g = (int)(((float)(v->stock[give] - v->need[give]) - v->cushion[give]) / (1 + (v->fee > 0 ? v->fee : 0)));
    if ((double)g * rate > lack) g = (int)(lack / rate);
    g = g / TRADE_STEP * TRADE_STEP;
    int w = (int)(g * rate) / 10 * 10;
    if (g < TRADE_MIN || w < TRADE_STEP) return "too little spare, or too little lacking, for an offer";
    t->from = (uint8_t)ai, t->op = TR_PROPOSE, t->n = 2;
    t->item[0].kind = TI_TRIBUTE, t->item[0].by = (uint8_t)ai, t->item[0].res = (uint8_t)give, t->item[0].amount = g;
    t->item[1].kind = TI_TRIBUTE, t->item[1].res = (uint8_t)want, t->item[1].amount = w;
    return NULL;
}
// why AI ai does not offer its trade t to player j now (NULL: it does, t made j's and cut to its size for j)
internal const char *trade_partner(int ai, int j, struct treaty *t, uint32_t now) {
    ee_player *pj = j > 0 && j < 16 ? player_at(j) : NULL;
    const char *bad, *hard = NULL, *why = "they have too little of it to pay";
    int g0 = t->item[0].amount, w0 = t->item[1].amount;
    if (!pj || j == ai || is_out(pj)) return "no player in the game";
    if (!have_met(ai, j)) return "the two have not met";   // (ai/contact.c FIRST CONTACT)
    if (!mod_ai(j) && !hum_pair(j, ai)) return "neither a human nor an AI of the mod";
    if (relation_of(ai, j) == REL_ENEMY || relation_of(j, ai) == REL_ENEMY) return "at war";
    if (regard_dislikes(ai, j)) return "it dislikes them";
    uint32_t last = g_trade.asked[ai & 15][j];
    if (last && now >= last && now - last < (mod_ai(j) ? TRADE_AGAIN_MS : TRADE_HUMAN_MS * (1u + g_trade.ignored[ai & 15][j]))) return "offered a trade lately";
    if (!mod_ai(j) && g0 < TRADE_MIN_HUMAN) return "too small an offer for a human";
    if (!mod_ai(j) && g_trade.human_at[j] && now >= g_trade.human_at[j] && now - g_trade.human_at[j] < TRADE_HUMAN_ANY_MS) return "another AI offered them a trade lately";
    if (g_tr_pend[j][ai].at || g_tr_pend[ai][j].at) return "a proposal between the two waits for an answer";
    if (threat_open(ai, j) || threat_open(j, ai)) return "a threat between the two stands";
    float fee = player_get_tribute_fee(pj);
    int min = mod_ai(j) ? TRADE_MIN : TRADE_MIN_HUMAN, g = g0;
    int can = (int)((float)player_get_stock(pj, t->item[1].res) / (1 + (fee > 0 ? fee : 0)));
    if (w0 > can) g = (int)((double)can * g0 / w0) / TRADE_STEP * TRADE_STEP;   // no more than they can pay
    t->to = (uint8_t)j, t->item[1].by = (uint8_t)j;
    for (int k = 0; k < 3 && g >= min; k++, g = g / 2 / TRADE_STEP * TRADE_STEP) {
        t->item[0].amount = g, t->item[1].amount = ((int)((double)g * w0 / g0) + 5) / 10 * 10;   // (the same rate, to the nearest 10)
        if ((bad = treaty_check(t)) != NULL) { why = word(bad); continue; }
        if (!mod_ai(j) || (treaty_score(t, j, &hard) > 0 && !hard)) return NULL;
        why = "they would refuse";
    }
    t->item[0].amount = g0, t->item[1].amount = w0;   // (as it was, for the next one asked)
    return why;
}
// each AI's minute: the minutes it has been short of each resource; its offer of the minute
internal void trade_pass(ee_player *pl, int ai, uint32_t now) {
    if (!pl || !mod_ai(ai) || !g_ai_diplomacy || TEAMS_LOCKED || scenario_game()) return;
    struct trade_view v;
    struct treaty t;
    trade_view_of(pl, ai, &v);
    for (int r = 2; r < 7; r++) {
        uint8_t *m = &g_trade.short_min[ai][r];
        *m = v.need[r] - v.stock[r] >= TRADE_MIN ? (uint8_t)(*m < 250 ? *m + 1 : 250) : 0;
    }
    if (now < 600000 || trade_offer(pl, ai, &v, &t)) return;
    int order[16], n = 0;   // the players, the one it thinks most of first
    for (int j = 1; j < nplayers() && j < 16; j++) {
        int k = n++;
        for (; k > 0 && g_opinion[ai][order[k - 1]] < g_opinion[ai][j]; k--) order[k] = order[k - 1];
        order[k] = j;
    }
    for (int q = 0; q < n; q++) {
        int j = order[q];
        if (trade_partner(ai, j, &t, now)) continue;
        g_trade.asked[ai][j] = now ? now : 1;
        if (g_trade.offered[ai] < 60000) g_trade.offered[ai]++;
        if (mod_ai(j) && g_trade.agreed[ai] < 60000) g_trade.agreed[ai]++;
        if (!mod_ai(j)) g_trade.human_at[j] = now ? now : 1;
        if (g_log) fprintf(g_log, "# trade: P%d at %.1f min offers P%d (%s, opinion %.0f) %d %s for %d %s - it has %d %s, its plans hold %d; %d %s, holding %d (short for %d min)\n",
                           ai, now / 60000.0, j, mod_ai(j) ? "AI" : "human", g_opinion[ai][j], (int)t.item[0].amount, k_trade_res[t.item[0].res], (int)t.item[1].amount,
                           k_trade_res[t.item[1].res], v.stock[t.item[0].res], k_trade_res[t.item[0].res], v.need[t.item[0].res], v.stock[t.item[1].res],
                           k_trade_res[t.item[1].res], v.need[t.item[1].res], g_trade.short_min[ai][t.item[1].res]);
        persona_say(pl, L_TRADE_OFFER, player_at(j), NULL);
        treaty_proposed(&t);
        return;
    }
}
// human h's answer to AI ai's trade offer (ai/treaty.c; none in time: no): the offers not taken in a row
internal void trade_answered(int ai, int h, int yes) {
    uint8_t *n = &g_trade.ignored[ai & 15][h & 15];
    *n = yes ? 0 : (uint8_t)(*n < 3 ? *n + 1 : 3);
}
// every safe point: an AI's trade offer a human left unanswered for TRADE_ANSWER_MS is gone (the stocks it was made
// for are not the stocks now; no answer costs nothing)
internal void trade_tick(void) {
    uint32_t now = game_time();
    for (int h = 1; h < 16; h++)
        for (int p = 1; p < 16; p++) {
            if (!g_tr_pend[h][p].at || !mod_ai(p) || now < g_tr_pend[h][p].at || now - g_tr_pend[h][p].at < TRADE_ANSWER_MS) continue;
            if (!tr_only_tributes(&g_tr_pend[h][p].t)) continue;
            g_tr_pend[h][p].at = 0;
            os_atomic_inc(&g_tr_pend_seq);
            trade_answered(p, h, 0);
            talk_note_for(p, h, word("ds_trade_expired"));
            if (g_log) fprintf(g_log, "# trade: P%d's offer to P%d unanswered for %u s at %.1f min - gone\n", p, h, TRADE_ANSWER_MS / 1000, now / 60000.0);
        }
}
internal void trade_new_game(void) { memset(&g_trade, 0, sizeof g_trade); }
// diplo trade A [B]: AI A's view of its resources and the trade it would offer; with B: what it wants of B, and
// whether its offer would go to B - nothing done
internal void trade_dump(char *out, int a, int b) {
    ee_player *pl = a > 0 && a < 16 ? player_at(a) : NULL, *pb = b > 0 && b < 16 ? player_at(b) : NULL;
    if (!pl || !mod_ai(a)) { REPLY("error: diplo trade A [B] - A an AI of the mod\n"); return; }
    struct trade_view v;
    struct treaty t;
    trade_view_of(pl, a, &v);
    REPLY("P%d's trade: a unit short %.0f%%, spare %.0f%%; its tribute fee %.0f%%; %.0f units a point of opinion; %d offers made, %d of them accepted by an AI\n", a,
          v.u_short * 100, v.u_spare * 100, v.fee * 100, tribute_worth(pl), g_trade.offered[a], g_trade.agreed[a]);
    for (int r = 2; r < 7; r++)
        REPLY("  %-5s stock %6d, its plans hold %6d, spare from %6.0f (it gathers %4.0f a minute): %s, %d min short by %d or more\n", k_trade_res[r], v.stock[r],
              v.need[r], (float)v.need[r] + v.cushion[r], v.rate[r],
              v.stock[r] < v.need[r] ? "short" : (float)v.stock[r] >= (float)v.need[r] + v.cushion[r] ? "spare" : "plain", g_trade.short_min[a][r], TRADE_MIN);
    const char *why = trade_offer(pl, a, &v, &t);
    if (why) REPLY("  no offer: %s\n", why);
    else REPLY("  its offer: %d %s for %d %s\n", (int)t.item[0].amount, k_trade_res[t.item[0].res], (int)t.item[1].amount, k_trade_res[t.item[1].res]);
    if (!pb || b == a) return;
    REPLY("  with P%d (opinion %.0f): it wants %.0f%% of what it gives back, by worth\n", b, g_opinion[a][b], trade_margin(pl, pb) * 100);
    if (why) return;
    why = trade_partner(a, b, &t, game_time());
    if (!mod_ai(b)) REPLY("  P%d is a human: %d of its offers not taken in a row\n", b, g_trade.ignored[a][b & 15]);
    if (why) REPLY("  its offer does not go to P%d: %s\n", b, why);
    else REPLY("  its offer would go to P%d: %d %s for %d %s\n", b, (int)t.item[0].amount, k_trade_res[t.item[0].res], (int)t.item[1].amount, k_trade_res[t.item[1].res]);
}
