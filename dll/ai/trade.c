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
// that has the AI give anything while the two are at war, without peace, an alliance or a vassalage in it (that ends
// the war too - the player 2026-12-23: he had to add peace to one) and no threat, is refused whatever it offers
// (ds_tr_r_war_trade).
// ITS OWN OFFERS (trade_pass, each AI's minute, from minute 10): short of a resource for TRADE_SHORT_MIN minutes in a
// row (the one it lacks most) and with another spare, it offers a spare one for it - as much as is spare (with
// its fee) and no more than fills the lack, trade.rate of what it gives asked back (eeaimod's 70%: with the fee of
// 40% the other pays about what it gets; 0: it makes no offers), in steps of TRADE_STEP, TRADE_MIN at least. To
// whom: the players it is not at war with and does not dislike, the one it thinks most of first - an AI that would
// say yes (its own treaty_score: asked and answered at once), else a human (the diplomacy
// screen's card; TRADE_ANSWER_MS to answer, then the offer is gone - no answer costs nothing, nor does a refusal).
// The offer is cut to what the other can pay, and for an AI that would refuse it tried at a half and a quarter (the
// first units of a trade are the best ones for both: its spare stock is finite, as is what the other lacks).
// WHAT IT GIVES (the player 2026-12-20: "maybe the ai should "see" the other players resources before offering a
// trade deal? ... offering deals that are more likely to be relevant"): of its spare resources the one the other has
// least of - a human's stock, an AI's stock less what its plans hold -, the next ones in turn for an AI that refuses.
// A human is offered a trade only if it evens out his stock: what he gives, fee and all, leaves him at least as much
// of it as he has of what he gets (an offer of his last gold for wood he has plenty of is no offer he takes).
// Not the same player again within TRADE_AGAIN_MS, one offer a minute. A human is not pestered: TRADE_MIN_HUMAN at
// least, one AI's offer in TRADE_HUMAN_ANY_MS, the same AI's after TRADE_HUMAN_MS - twice, three, four times that
// after one, two, three of its offers he refused or left unanswered in a row. Line offer_trade.
// THE EPOCH'S LAST UNITS (2026-12-15, the player's game: two AIs on one continent stood before the Copper Age from
// minute 67 on, one 60 iron short of it, the other 26 gold, each with the other's lack in its bank - a shortage under
// TRADE_MIN asked for nothing, an offer gave only what was spare over all its plans, and the iron the other held for
// later plans was worth as much to it as the gold its epoch waited for): an AI whose next epoch is due and nothing but
// a part of its price missing - every resource it is short of there by less than TRADE_EPOCH_CLOSE of its price -
// counts the units up to the epoch's price TRADE_EPOCH_WORTH times as much as any it is short of, and those its other plans hold beyond
// that price as plain: the epoch comes first, they wait for it anyway. Once that has lasted TRADE_SHORT_MIN minutes it
// asks the players it would trade with for exactly what is missing (to the next 10; an AI for no more than that one
// has beyond its own next epoch's price) and pays with whatever it has beyond the epoch's price, the cheapest to it first,
// at its personality's trade.rate; an AI that refuses is offered half as much again, twice and up to five times that -
// as long as what comes is worth more to it than what goes, without its margin: what it waits for is the epoch. Its minute's
// ordinary offer comes only when nothing is missing so, or nobody takes it. A human's smallest offer (TRADE_MIN_HUMAN)
// doesn't count for it, the times between two offers do.
// A MINE CLAIMED (ai/landclaim.c): while it claims another's mine it asks for that resource before any other it is short
// of, and its holder before the rest; nobody to trade it, then its ordinary offer. The first to the holder names the
// mine (line claim_mine); a human holder is offered a trade for that resource no second time (lc_open) until a deal
// and its rest are over - the last units of its epoch apart.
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
#define TRADE_EPOCH_WORTH 3        // ... such a unit's worth, times that of one it is short of
#define TRADE_EPOCH_PART 20        // ... the least of them it asks for
#define TRADE_EPOCH_CLOSE 0.5f     // THE EPOCH'S LAST UNITS: less than this share of the epoch's price of a resource missing

internal struct trade_st {
    uint32_t asked[PLAYER_SLOTS][PLAYER_SLOTS];   // when AI [a] last offered [b] a trade (0: never)
    uint8_t short_min[PLAYER_SLOTS][7];   // the minutes in a row AI [a] has been short of resource [r]; [0]: of the last units of its epoch
    uint8_t ignored[PLAYER_SLOTS][PLAYER_SLOTS];   // AI [a]'s offers human [b] refused or left unanswered in a row (3 at most)
    uint32_t human_at[PLAYER_SLOTS];   // when human [b] was last offered a trade by any AI
    uint16_t offered[PLAYER_SLOTS], agreed[PLAYER_SLOTS];   // its offers, those an AI accepted (the pipe)
} g_trade;   // (saved with the game)
internal const char *const k_trade_res[7] = { "", "", "food", "wood", "stone", "gold", "iron" };

// an AI's resources as a trade sees them
struct trade_view { int stock[7], need[7], epoch[7], last; float cushion[7], rate[7], u_short, u_spare, fee; };   // last: THE EPOCH'S LAST UNITS - the resource most is missing of (0: not so), epoch[]: its price then
internal void trade_view_of(ee_player *pl, int ai, struct trade_view *v) {
    double d;
    memset(v, 0, sizeof *v);
    v->u_short = persona_number(pl, "trade.short", &d) == 1 ? (float)d : 2.0f;
    v->u_spare = persona_number(pl, "trade.spare", &d) == 1 ? (float)d : 0.5f;
    v->u_short = v->u_short < 1 ? 1 : v->u_short > 10 ? 10 : v->u_short;      // (short never worth less than plain,
    v->u_spare = v->u_spare < 0.1f ? 0.1f : v->u_spare > 1 ? 1 : v->u_spare;   // spare never more: one way down)
    float min = persona_number(pl, "trade.cushion", &d) == 1 ? (float)d : 3.0f;
    min = min < 0 ? 0 : min > 30 ? 30 : min;
    if (mod_ai(ai)) prio_hold_all(pl, v->need);   // (a human, asked in a mediation: no plans, and no managers of the game's AI to read)
    v->fee = player_get_tribute_fee(pl);
    for (int r = 2; r < 7; r++) {
        v->stock[r] = player_get_stock(pl, r);
        v->need[r] = v->need[r] < 0 ? 0 : v->need[r];
        v->rate[r] = g_rate[pslot(ai)].rate[r] > 0 ? g_rate[pslot(ai)].rate[r] : 0;
        v->cushion[r] = min * v->rate[r] > TRADE_CUSHION_MIN ? min * v->rate[r] : TRADE_CUSHION_MIN;
    }
    int next = g_rs_epoch[pslot(ai)], miss = 0;   // THE EPOCH'S LAST UNITS
    for (int r = 2; r < 7 && next; r++) {
        int e = epoch_cost(pl, next, r), m = e - v->stock[r];
        if (m > 0 && (float)m >= TRADE_EPOCH_CLOSE * (float)e) next = 0;
        if (m > miss) miss = m, v->last = r;
    }
    if (!next) v->last = 0;
    for (int r = 2; r < 7 && v->last; r++) {
        v->epoch[r] = epoch_cost(pl, next, r);
        if (v->need[r] < v->epoch[r]) v->need[r] = v->epoch[r];
    }
}
// the k-th step of resource r's worth: up to the stock level *to (the last one: no end) a unit counts that much
#define TRADE_STEPS 4
internal float trade_step(const struct trade_view *v, int r, int k, float *to) {
    float n = (float)v->need[r];
    if (k == 0) { *to = (float)v->epoch[r]; return v->u_short * TRADE_EPOCH_WORTH; }
    if (k == 1) { *to = n; return v->last ? 1 : v->u_short; }
    if (k == 2) { *to = n + v->cushion[r]; return 1; }
    *to = 1e12f;
    return v->u_spare;
}
// the worth of resource r between the stock levels a and b (a <= b)
internal float trade_span(const struct trade_view *v, int r, float a, float b) {
    float w = 0, to;
    for (int k = 0; k < TRADE_STEPS && a < b; k++) {
        float u = trade_step(v, r, k, &to);
        if (a >= to) continue;
        w += ((b < to ? b : to) - a) * u;
        a = to;
    }
    return w;
}
// how much more of resource res is worth value to AI ai (rounded up)
internal int trade_amount_worth(ee_player *pl, int ai, int res, float value) {
    struct trade_view v;
    trade_view_of(pl, ai, &v);
    float x = (float)v.stock[res], a = 0, to;
    if (value <= 0) return 0;
    for (int k = 0; k < TRADE_STEPS; k++) {
        float u = trade_step(&v, res, k, &to);
        if (x >= to) continue;
        if (value <= (to - x) * u) return (int)ceilf(a + value / u);
        value -= (to - x) * u, a += to - x, x = to;
    }
    return (int)ceilf(a);
}
// what AI pl wants back for what it gives them, by worth (1: an even trade)
internal float trade_margin(ee_player *pl, ee_player *them) {
    double d;
    if (!them || persona_value(pl, them, "trade.margin", &d, NULL, 0) != 1) return 1.2f;
    return d < 0.5 ? 0.5f : d > 5 ? 5.0f : (float)d;
}
// the tributes of treaty t in AI ai's score of it, in the opinion's points (0: none in it); *hard: a word's key when
// nothing would do
internal const struct treaty_item *mediated(const struct treaty *t);
internal float trade_points(const struct treaty *t, int ai, const char **hard) {
    ee_player *pl = player_at(ai);
    int h = ai == t->from ? t->to : t->from, delta[7] = { 0 }, gives = 0, any = 0, calm = 0;
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        calm |= it->kind == TI_PEACE || it->kind == TI_ALLIANCE || it->kind == TI_VASSAL;
        if (it->kind != TI_TRIBUTE || it->res < 2 || it->res > 6 || it->amount <= 0) continue;
        if (it->third && mediated(t) && mediated(t)->by != ai) continue;   // (passed between two others: ai/mediate.c)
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

// what of resource r AI ai has beyond its plans and their cushion (over 0: spare)
internal float trade_over(const struct trade_view *v, int r) { return (float)(v->stock[r] - v->need[r]) - v->cushion[r]; }
// what AI pl gives of resource give for resource want it lacks: as much as is spare, no more than fills the lack
// (0: too little for an offer); *w what it asks back, at its trade.rate
internal int trade_size(ee_player *pl, const struct trade_view *v, int want, int give, int *w) {
    double rate = 0;
    *w = 0;
    if (persona_number(pl, "trade.rate", &rate) != 1 || rate <= 0) return 0;
    if (rate > 10) rate = 10;
    int lack = v->need[want] - v->stock[want];
    int g = (int)(trade_over(v, give) / (1 + (v->fee > 0 ? v->fee : 0)));
    if ((double)g * rate > lack) g = (int)(lack / rate);
    g = g / TRADE_STEP * TRADE_STEP;
    *w = (int)(g * rate) / 10 * 10;
    return g < TRADE_MIN || *w < TRADE_STEP ? 0 : g;
}
// how much player j has of each resource as a trade with it goes: a human's stock, an AI's beyond its plans
internal void trade_has(int j, int has[7]) {
    ee_player *pj = player_at(j);
    struct trade_view pv;
    if (mod_ai(j)) trade_view_of(pj, j, &pv);
    for (int r = 2; r < 7; r++) has[r] = mod_ai(j) ? pv.stock[r] - pv.need[r] : player_get_stock(pj, r);
}
// WHAT IT GIVES: whether trade t evens out human h's stock - what he gives costs him no more than leaves him as much
// of it as he then has of what he gets (an AI: always)
internal int trade_evens(const struct treaty *t, int h) {
    ee_player *ph = player_at(h);
    if (mod_ai(h)) return 1;
    int give = t->item[0].res, get = t->item[1].res;
    return player_get_stock(ph, get) - tr_cost(ph, (int)t->item[1].amount) >= player_get_stock(ph, give) + (int)t->item[0].amount;
}
// the trade AI ai would offer now, as a treaty without its other side yet (item 0 what it gives, item 1 what it
// asks, t->to 0); why not (NULL: it would). claimed: for the resource it claims another's mine of alone
internal const char *trade_offer(ee_player *pl, int ai, const struct trade_view *v, struct treaty *t, int claimed) {
    int want = 0, give = 0;
    double rate = 0;
    memset(t, 0, sizeof *t);
    for (int r = 2; r < 7; r++)
        if (g_trade.short_min[pslot(ai)][r] >= TRADE_SHORT_MIN && (!want || v->need[r] - v->stock[r] > v->need[want] - v->stock[want])) want = r;
    int cres = 0, cj = claimed ? lc_of(ai, &cres) : 0;
    if (claimed && (!cj || g_trade.short_min[pslot(ai)][cres] < TRADE_SHORT_MIN)) return "no mine claimed, or not short of it";
    if (claimed) want = cres;
    if (!want) return "short of nothing for 2 minutes";
    for (int r = 2; r < 7; r++) {
        float over = (float)(v->stock[r] - v->need[r]) - v->cushion[r];
        if (r != want && over > 0 && (!give || over > trade_over(v, give))) give = r;
    }
    if (!give) return "nothing spare";
    if (persona_number(pl, "trade.rate", &rate) != 1 || rate <= 0) return "its personality makes no offers (trade.rate)";
    int w, g = trade_size(pl, v, want, give, &w);
    if (!g) return "too little spare, or too little lacking, for an offer";
    t->from = (uint8_t)ai, t->op = TR_PROPOSE, t->n = 2;
    t->item[0].kind = TI_TRIBUTE, t->item[0].by = (uint8_t)ai, t->item[0].res = (uint8_t)give, t->item[0].amount = g;
    t->item[1].kind = TI_TRIBUTE, t->item[1].res = (uint8_t)want, t->item[1].amount = w;
    return NULL;
}
// why AI ai offers player j no trade now, whatever it is (NULL: it may); g: the amount it would give (-1: any)
internal const char *trade_gate(int ai, int j, int g, uint32_t now) {
    ee_player *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    if (!pj || j == ai || is_out(pj)) return "no player in the game";
    if (!have_met(ai, j)) return "the two have not met";   // (ai/contact.c FIRST CONTACT)
    if (!mod_ai(j) && !hum_pair(j, ai)) return "neither a human nor an AI of the mod";
    if (relation_of(ai, j) == REL_ENEMY || relation_of(j, ai) == REL_ENEMY) return "at war";
    if (regard_dislikes(ai, j)) return "it dislikes them";
    uint32_t last = g_trade.asked[pslot(ai)][j];
    if (last && now >= last && now - last < (mod_ai(j) ? TRADE_AGAIN_MS : TRADE_HUMAN_MS * (1u + g_trade.ignored[pslot(ai)][j]))) return "offered a trade lately";
    if (!mod_ai(j) && g >= 0 && g < TRADE_MIN_HUMAN) return "too small an offer for a human";
    if (!mod_ai(j) && g_trade.human_at[j] && now >= g_trade.human_at[j] && now - g_trade.human_at[j] < TRADE_HUMAN_ANY_MS) return "another AI offered them a trade lately";
    if (g_tr_pend[j][ai].at || g_tr_pend[ai][j].at) return "a proposal between the two waits for an answer";
    if (threat_open(ai, j) || threat_open(j, ai)) return "a threat between the two stands";
    return NULL;
}
// why AI ai does not offer its trade t to player j now (NULL: it does, t made j's, with what it gives chosen and cut
// to its size for j)
internal const char *trade_partner(ee_player *pl, int ai, const struct trade_view *v, int j, struct treaty *t, uint32_t now) {
    ee_player *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    int want = t->item[1].res, give0 = t->item[0].res, g0 = t->item[0].amount, w0 = t->item[1].amount;
    const char *bad, *hard = NULL, *why = trade_gate(ai, j, -1, now);
    if (why) return why;
    why = "nothing spare to offer";
    float fee = player_get_tribute_fee(pj);
    int min = mod_ai(j) ? TRADE_MIN : TRADE_MIN_HUMAN, has[7], tried[7] = { 0 };
    int can = (int)((float)player_get_stock(pj, want) / (1 + (fee > 0 ? fee : 0)));
    trade_has(j, has);
    t->to = (uint8_t)j, t->item[1].by = (uint8_t)j;
    for (;;) {   // WHAT IT GIVES: what they have least of first
        int give = 0, w1, g1, g;
        for (int r = 2; r < 7; r++)
            if (!tried[r] && r != want && trade_over(v, r) > 0 && (!give || has[r] < has[give])) give = r;
        if (!give) break;
        tried[give] = 1;
        if (!(g = g1 = trade_size(pl, v, want, give, &w1))) continue;
        if (w1 > can) g = (int)((double)can * g1 / w1) / TRADE_STEP * TRADE_STEP;   // no more than they can pay
        if (g < min) why = !mod_ai(j) && g == g1 ? "too small an offer for a human" : "they have too little of it to pay";
        t->item[0].res = (uint8_t)give;
        for (int k = 0; k < 3 && g >= min; k++, g = g / 2 / TRADE_STEP * TRADE_STEP) {
            t->item[0].amount = g, t->item[1].amount = ((int)((double)g * w1 / g1) + 5) / 10 * 10;   // (the same rate, to the nearest 10)
            if ((bad = treaty_check(t)) != NULL) { why = word(bad); continue; }
            if (!trade_evens(t, j)) { why = "it would not even out their stock"; continue; }
            if (!mod_ai(j) || (treaty_score(t, j, &hard) > 0 && !hard)) return NULL;
            why = "they would refuse";
        }
    }
    t->item[0].res = (uint8_t)give0, t->item[0].amount = g0, t->item[1].amount = w0;   // (as it was, for the next one asked)
    return why;
}
// THE EPOCH'S LAST UNITS: AI ai's trade with player j for them, made t; why none (NULL: it would offer it)
internal const char *trade_epoch(ee_player *pl, int ai, const struct trade_view *v, int j, struct treaty *t, uint32_t now) {
    static const float more[] = { 1, 1.5f, 2, 3, 5 };
    double rate = 0;
    const char *hard = NULL, *why = trade_gate(ai, j, -1, now);
    if (!v->last) return "its epoch is not due, or more than its last units are missing";
    if (why) return why;
    if (persona_number(pl, "trade.rate", &rate) != 1 || rate <= 0) return "its personality makes no offers (trade.rate)";
    if (rate > 10) rate = 10;
    ee_player *pj = player_at(j);
    float fee = player_get_tribute_fee(pj);
    int w = (v->epoch[v->last] - v->stock[v->last] + 9) / 10 * 10, least[7] = { 0 };
    if (!mod_ai(j)) trade_has(j, least);
    int part = v->last, has = player_get_stock(pj, part);
    if (mod_ai(j) && g_rs_epoch[j]) has -= epoch_cost(pj, g_rs_epoch[j], part);
    if (tr_cost(pj, w) > has) w = (int)((float)has / (1 + (fee > 0 ? fee : 0))) / 10 * 10;   // a part of it then
    if (w < TRADE_EPOCH_PART && w < v->epoch[part] - v->stock[part]) return "they have too little of it to spare";
    memset(t, 0, sizeof *t);
    t->from = (uint8_t)ai, t->to = (uint8_t)j, t->op = TR_PROPOSE, t->n = 2;
    t->item[0].kind = t->item[1].kind = TI_TRIBUTE;
    t->item[0].by = (uint8_t)ai, t->item[1].by = (uint8_t)j;
    t->item[1].res = (uint8_t)v->last, t->item[1].amount = w;
    why = "nothing beyond the epoch's price to pay with";
    for (int k = 0; k < (mod_ai(j) ? (int)(sizeof more / sizeof *more) : 1); k++) {   // (a human: one offer, at its rate)
        int g = ((int)((double)w / rate * more[k]) + 9) / 10 * 10, tried[7] = { 0 };
        for (;;) {   // the cheapest to it first (a human: WHAT IT GIVES, what he has least of first)
            int give = 0;
            float cost = 0;
            for (int r = 2; r < 7; r++) {
                float s = (float)v->stock[r], out = (float)tr_cost(pl, g), c;   // (the fee is its own to pay)
                if (tried[r] || r == v->last || s - out < (float)v->epoch[r]) continue;
                c = trade_span(v, r, s - out, s);
                if (!give || (mod_ai(j) ? c < cost : least[r] < least[give])) give = r, cost = c;
            }
            if (!give) break;
            tried[give] = 1;
            if (cost >= trade_span(v, part, (float)v->stock[part], (float)(v->stock[part] + w))) { why = "they ask more than it is worth"; if (mod_ai(j)) break; continue; }
            t->item[0].res = (uint8_t)give, t->item[0].amount = g;
            if (treaty_check(t)) { why = "no such treaty"; continue; }
            if (!trade_evens(t, j)) { why = "it would not even out their stock"; continue; }
            if (!mod_ai(j) || (treaty_score(t, j, &hard) > 0 && !hard)) return NULL;
            why = "they would refuse";
        }
    }
    return why;
}
// AI ai's offer *t to j goes out (ep: for the last of its epoch's price; open: it names the mine it claims of them, ai/landclaim.c)
internal struct treaty g_trade_words[PLAYER_SLOTS];   // [ai]: the offer whose words are being written (voice/say.h A DEED WAITS FOR ITS WORDS)
internal const char *quiet_between(int ai, int j);   // ai/quiet.c
internal void trade_send(ee_player *pl, int ai, int j, const struct treaty *t, int ep, int open, uint32_t now);
internal void trade_again(ee_player *pl, const int *arg, uint32_t now) {   // arg: whom, ep, open
    int ai = pslot(player_get_index(pl));
    struct treaty t = g_trade_words[ai];
    if (treaty_check(&t) || quiet_between(ai, arg[0])) return;
    trade_send(pl, ai, arg[0], &t, arg[1], arg[2], now);
}
internal void trade_send(ee_player *pl, int ai, int j, const struct treaty *t, int ep, int open, uint32_t now) {
    if (say_waits(ai, j)) return;
    g_trade_words[ai] = *t;
    if (say_first(pl, open ? L_CLAIM_MINE : L_OFFER_TRADE, player_at(j), NULL, trade_again, j, ep, open)) return;
    struct trade_view v;
    trade_view_of(pl, ai, &v);
    g_trade.asked[ai][j] = now ? now : 1;
    if (g_trade.offered[ai] < 60000) g_trade.offered[ai]++;
    if (mod_ai(j) && g_trade.agreed[ai] < 60000) g_trade.agreed[ai]++;
    if (!mod_ai(j)) g_trade.human_at[j] = now ? now : 1;
    if (g_log) fprintf(g_log, "# trade: P%d at %.1f min offers P%d (%s, opinion %.0f) %d %s for %d %s - it has %d %s, its plans hold %d; %d %s, holding %d (short for %d min); they have %d %s, %d %s%s\n",
                       ai, now / 60000.0, j, mod_ai(j) ? "AI" : "human", g_opinion[ai][j], (int)t->item[0].amount, k_trade_res[t->item[0].res], (int)t->item[1].amount,
                       k_trade_res[t->item[1].res], v.stock[t->item[0].res], k_trade_res[t->item[0].res], v.need[t->item[0].res], v.stock[t->item[1].res],
                       k_trade_res[t->item[1].res], v.need[t->item[1].res], g_trade.short_min[ai][t->item[1].res], player_get_stock(player_at(j), t->item[0].res),
                       k_trade_res[t->item[0].res], player_get_stock(player_at(j), t->item[1].res), k_trade_res[t->item[1].res], ep ? " - the last of its epoch's price" : "");
    if (open) lc_offered(ai, now);
    treaty_proposed(t);
}
// each AI's minute: the minutes it has been short of each resource; its offer of the minute
internal void supply_minute(int ai, int traded);   // ai/supplies.c
internal void supply_pay(int ai, uint32_t now);
internal void trade_pass(ee_player *pl, int ai, uint32_t now) {
    if (!pl || !mod_ai(ai) || !g_ai_diplomacy || TEAMS_LOCKED || scenario_game()) return;
    struct trade_view v;
    struct treaty t, ct;
    trade_view_of(pl, ai, &v);
    for (int r = 2; r < 7; r++) {
        uint8_t *m = &g_trade.short_min[ai][r];
        *m = v.need[r] - v.stock[r] >= TRADE_MIN ? (uint8_t)(*m < 250 ? *m + 1 : 250) : 0;
    }
    uint8_t *lm = &g_trade.short_min[ai][0];   // THE EPOCH'S LAST UNITS
    *lm = v.last ? (uint8_t)(*lm < 250 ? *lm + 1 : 250) : 0;
    int last = *lm >= TRADE_SHORT_MIN, plain = !trade_offer(pl, ai, &v, &t, 0), claim = !trade_offer(pl, ai, &v, &ct, 1);
    supply_minute(ai, 0);   // (a trade found below: 1)
    supply_pay(ai, now);
    if (now < 600000 || (!last && !plain && !claim)) return;
    int order[PLAYERS_MAX], n = 0;   // the players, the one it thinks most of first
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        int k = n++;
        for (; k > 0 && g_opinion[ai][order[k - 1]] < g_opinion[ai][j]; k--) order[k] = order[k - 1];
        order[k] = j;
    }
    int cres = 0, cj = claim ? lc_of(ai, &cres) : 0;   // the holder of the mine it claims first
    for (int k = n - 1; cj && k > 0; k--) if (order[k] == cj) order[k] = order[k - 1], order[k - 1] = cj;
    for (int q = last ? 0 : 2 * n; q < 4 * n; q++) {   // the epoch's last units from the AIs (a yes or no at once), then the humans; then the resource it claims a mine of; then the ordinary trade
        struct treaty e;
        int j = order[q % n], ep = q < 2 * n;
        if (!ep && !(q < 3 * n ? claim : plain)) continue;
        if (ep && !mod_ai(j) != (q >= n)) continue;
        int named = !ep && lc_res(ai, j) == (q < 3 * n ? ct : t).item[1].res, open = named && lc_open(ai, j, now);   // A MINE CLAIMED: theirs, for that resource
        if (named && !open && !mod_ai(j)) continue;
        if (ep ? trade_epoch(pl, ai, &v, j, &e, now) : trade_partner(pl, ai, &v, j, q < 3 * n ? &ct : &t, now)) continue;
        if (ep) t = e; else if (q < 3 * n) t = ct;
        supply_minute(ai, 1);
        trade_send(pl, ai, j, &t, ep, open, now);
        return;
    }
}
// human h's answer to AI ai's trade offer (ai/treaty.c; none in time: no): the offers not taken in a row
internal void trade_answered(int ai, int h, int yes) {
    uint8_t *n = &g_trade.ignored[pslot(ai)][pslot(h)];
    *n = yes ? 0 : (uint8_t)(*n < 3 ? *n + 1 : 3);
}
// every safe point: an AI's trade offer a human left unanswered for TRADE_ANSWER_MS is gone (the stocks it was made
// for are not the stocks now; no answer costs nothing)
internal void trade_tick(void) {
    uint32_t now = game_time();
    for (int h = 1; h < PLAYER_SLOTS; h++)
        for (int p = 1; p < PLAYER_SLOTS; p++) {
            if (!g_tr_pend[h][p].at || !mod_ai(p) || now < g_tr_pend[h][p].at || now - g_tr_pend[h][p].at < TRADE_ANSWER_MS) continue;
            if (mr_asked(&g_tr_pend[h][p].t)) {   // a vassal's request for a mine (ai/mining.c)
                g_tr_pend[h][p].at = 0;
                os_atomic_inc(&g_tr_pend_seq);
                mr_refused(&g_tr_pend[h][p].t, -2);
                talk_note_for(p, h, word("ds_mine_unanswered"));
                continue;
            }
            if (!tr_only_tributes(&g_tr_pend[h][p].t)) continue;
            g_tr_pend[h][p].at = 0;
            os_atomic_inc(&g_tr_pend_seq);
            if (supply_asked(&g_tr_pend[h][p].t)) {   // a vassal's request
                supply_refused(&g_tr_pend[h][p].t, -3);
                talk_note_for(p, h, word("ds_supplies_unanswered"));
                continue;
            }
            trade_answered(p, h, 0);
            talk_note_for(p, h, word("ds_trade_expired"));
            if (g_log) fprintf(g_log, "# trade: P%d's offer to P%d unanswered for %u s at %.1f min - gone\n", p, h, TRADE_ANSWER_MS / 1000, now / 60000.0);
        }
}
internal void trade_new_game(void) { memset(&g_trade, 0, sizeof g_trade); }
// diplo trade A [B]: AI A's view of its resources and the trade it would offer; with B: what it wants of B, and
// whether its offer would go to B - nothing done
internal void trade_dump(char *out, int a, int b) {
    ee_player *pl = a > 0 && a < PLAYER_SLOTS ? player_at(a) : NULL, *pb = b > 0 && b < PLAYER_SLOTS ? player_at(b) : NULL;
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
    if (v.last) REPLY("  its next epoch lacks only its last units for %d min (%s the most: %d of %d)\n", g_trade.short_min[a][0], k_trade_res[v.last], v.stock[v.last], v.epoch[v.last]);
    if (v.last && pb && b != a) {
        struct treaty e;
        const char *no = trade_epoch(pl, a, &v, b, &e, game_time());
        if (no) REPLY("  no trade for them with P%d: %s\n", b, no);
        else REPLY("  its offer to P%d for them: %d %s for %d %s\n", b, (int)e.item[0].amount, k_trade_res[e.item[0].res], (int)e.item[1].amount, k_trade_res[e.item[1].res]);
    }
    const char *why = trade_offer(pl, a, &v, &t, 1);
    if (why) why = trade_offer(pl, a, &v, &t, 0);
    if (why) REPLY("  no offer: %s\n", why);
    else REPLY("  its offer: %d %s for %d %s\n", (int)t.item[0].amount, k_trade_res[t.item[0].res], (int)t.item[1].amount, k_trade_res[t.item[1].res]);
    if (!pb || b == a) return;
    REPLY("  with P%d (opinion %.0f): it wants %.0f%% of what it gives back, by worth\n", b, g_opinion[a][b], trade_margin(pl, pb) * 100);
    if (why) return;
    why = trade_partner(pl, a, &v, b, &t, game_time());
    if (!mod_ai(b)) REPLY("  P%d is a human: %d of its offers not taken in a row\n", b, g_trade.ignored[a][pslot(b)]);
    if (why) REPLY("  its offer does not go to P%d: %s\n", b, why);
    else REPLY("  its offer would go to P%d: %d %s for %d %s\n", b, (int)t.item[0].amount, k_trade_res[t.item[0].res], (int)t.item[1].amount, k_trade_res[t.item[1].res]);
}
