// A VASSAL ASKS FOR SUPPLIES (the player 2026-12-28: "what could also be good is vassals requesting resources (when they
// are unable to trade) often time vassels end up in a broken position with no acess to mines and are unable to epoch up").
// They were: in 6 games on the player's save every vassal stood without gold or iron from its first minute of service to
// the end, 5000 to 20000 food and wood in its stock and its next epoch due for an hour. Trade didn't help it (ai/trade.c):
// the others had more food and wood than they could spend too. Included by eeaimod.c after trade.c.
// WHAT IT ASKS its lord for (supply_treaty): what its next epoch's price lacks, or with none due what its plans lack.
// Of a human lord a treaty of its tributes alone, of each no more than leaves the lord, the fee paid, as much of it as the
// vassal has then: who has as little is asked for nothing. The request must be worth his look (TRADE_MIN_HUMAN), and comes
// not within any trade offer's time (ai/trade.c TRADE_HUMAN_ANY_MS).
// AN AI LORD PROMISES IT and pays by and by (supply_answer, supply_pay): each minute SUPPLY_PART of what it gathers of
// the resource, all its vassals' together, as long as the vassal lacks it. From its stock at once it could give next to nothing - it
// spends what comes in: 6 games gave a vassal 270 gold and 300 iron in an hour, no epoch of 840 each, from lords that gathered
// 100 to 650 gold a minute. One that would refuse all of it promises a half, a quarter ... down to SUPPLY_LEAST: with a
// quarter the least, a poor lord mostly gave nothing. So it refuses one it dislikes, or with nothing to spare.
// WHEN: after TRADE_SHORT_MIN minutes in a row in which it was short of something and found no trade (no_trade), as its
// personality says (mod/computer.eeai would_ask_supplies: the longer its own gathering would need to fill the gap,
// me.supply_wait, and the less proud it is). Again after SUPPLY_AGAIN_MS, twice and four times that once its lord has refused.
// THE ANSWER is a treaty's: what the tributes cost the lord (trade_points) against its personality's attitude.supplies -
// not to a human vassal within SUPPLY_AGAIN_MS of the last ones, nor for more than leaves the lord as much of it (he asks as
// often as he likes, on the diplomacy screen, and gets it from the lord's stock at once).
// WHAT FOLLOWS: supplies are a tribute to the vassal (its opinion, a human lord's its thanks: diplo.c diplo_tribute) - an AI
// lord's as they come in, not as promised: a badly protected vassal liked its lord again for words alone. A refusal
// costs the lord its goodwill (memory.c OP_REFUSED -5; unanswered for TRADE_ANSWER_MS -3).
// Lines: ask_supplies, they_refuse_supplies; the lord's send_supplies, refuse_supplies.
// Tests: diplo supplies V; "# supplies:" in the log.
#define SUPPLY_AGAIN_MS 600000u
#define SUPPLY_PART 0.25f          // AN AI LORD PROMISES IT: the part of what it gathers
#define SUPPLY_LEAST 50            // of a resource, unless less than that is all its epoch lacks
#define SUPPLY_WAIT_MAX 1000.0f    // supply_wait: it gathers none of it
internal struct {
    uint32_t asked[PLAYER_SLOTS], sent[PLAYER_SLOTS];    // [vassal]: when it last asked its lord, and last got something (0: never)
    int owed[PLAYER_SLOTS][7];   // ... what its AI lord has promised it and not paid yet, by resource
    uint8_t refused[PLAYER_SLOTS], no_trade[PLAYER_SLOTS];   // ... how often its lord refused in a row; [AI]: the minutes in a row it was short and found no trade
} g_supply;   // (saved with the game)
internal void supply_begin(int v) {   // v's service begins: another lord's refusals are not this one's
    g_supply.asked[pslot(v)] = g_supply.sent[pslot(v)] = 0;
    g_supply.refused[pslot(v)] = 0;
    memset(g_supply.owed[pslot(v)], 0, sizeof g_supply.owed[0]);
}
internal void supply_new_game(void) { memset(&g_supply, 0, sizeof g_supply); }
// AI ai's minute (trade_pass): short of something, and no trade made or offered
internal void supply_minute(int ai, int traded) {
    int lacks = 0;
    for (int r = 2; r < 7; r++) lacks |= g_trade.short_min[ai][r] > 0;
    lacks |= g_trade.short_min[ai][0] > 0;   // (the last units of its epoch)
    g_supply.no_trade[ai] = traded || !lacks ? 0 : (uint8_t)(g_supply.no_trade[ai] < 250 ? g_supply.no_trade[ai] + 1 : 250);
}
// treaty t is a vassal's request for supplies: nothing in it but its lord's tributes to it
internal int supply_asked(const struct treaty *t) {
    if (!is_vassal(t->from) || g_lord[pslot(t->from)] != t->to || !tr_only_tributes(t)) return 0;
    for (int i = 0; i < t->n; i++) if (t->item[i].by != t->to || t->item[i].third) return 0;
    return 1;
}
// what AI ai lacks of each resource: of its next epoch's price when that is due, else of what its plans hold
internal int supply_lacks(ee_player *pl, int ai, int lack[7]) {
    struct trade_view v;
    int next = g_rs_epoch[pslot(ai)], any = 0;
    trade_view_of(pl, ai, &v);
    for (int r = 0; r < 7; r++) {
        lack[r] = r < 2 ? 0 : (next ? epoch_cost(pl, next, r) : v.need[r]) - v.stock[r];
        if (lack[r] < (next ? 1 : TRADE_MIN)) lack[r] = 0;
        any |= lack[r] > 0;
    }
    return any;
}
// me.supply_wait: the minutes its own gathering needs for the most of that (0: it lacks nothing)
internal float supply_wait(int ai) {
    int lack[7];
    float most = 0;
    if (!mod_ai(ai) || !player_at(ai) || is_out(player_at(ai)) || !supply_lacks(player_at(ai), ai, lack)) return 0;
    for (int r = 2; r < 7; r++) {
        float rate = g_rate[pslot(ai)].rate[r], w = (float)lack[r];
        if (!lack[r]) continue;
        w = rate * SUPPLY_WAIT_MAX > w ? w / rate : SUPPLY_WAIT_MAX;
        if (w > most) most = w;
    }
    return most;
}
// how much of resource r lord l has to share with vassal v: with the fee paid it keeps as much as v has then
internal int supply_room(int l, int v, int r) {
    ee_player *pl = player_at(l);
    float fee = player_get_tribute_fee(pl);
    int has = player_get_stock(pl, r) - (mod_ai(l) && g_rs_epoch[pslot(l)] ? epoch_cost(pl, g_rs_epoch[pslot(l)], r) : 0);
    int room = (int)((float)(has - player_get_stock(player_at(v), r)) / (2 + (fee > 0 ? fee : 0)));
    return room > 0 ? room : 0;
}
// AI lord ai's points for request t (treaty_score), against what the tributes cost it
internal float supply_score(const struct treaty *t, int ai) {
    int v = t->from;
    uint32_t now = game_time(), last = g_supply.sent[pslot(v)];
    double d = 0;
    if (ai != t->to || !supply_asked(t) || (!mod_ai(v) && last && now >= last && now - last < SUPPLY_AGAIN_MS)) return 0;
    for (int i = 0; i < t->n && !mod_ai(v); i++) if (t->item[i].amount > supply_room(ai, v, t->item[i].res)) return 0;
    return persona_value(player_at(ai), player_at(v), "attitude.supplies", &d, NULL, 0) == 1 ? (float)(d * 100) : 0;
}
// vassal ai's request to its lord now (*t); why there is none, NULL: there is
internal const char *supply_treaty(int ai, struct treaty *t) {
    int l = g_lord[pslot(ai)], lack[7], all = 0;
    memset(t, 0, sizeof *t);
    if (!mod_ai(ai) || !is_vassal(ai)) return "no vassal of anyone's";
    ee_player *pl = player_at(ai);
    if (threat_open(ai, l) || threat_open(l, ai)) return "a threat between the two stands";
    if (g_tr_pend[l][ai].at || g_tr_pend[ai][l].at) return "a proposal between the two waits for an answer";
    uint32_t now = game_time(), at = g_trade.human_at[pslot(l)];
    if (!mod_ai(l) && at && now >= at && now - at < TRADE_HUMAN_ANY_MS) return "its lord was asked for something by an AI lately";
    if (!supply_lacks(pl, ai, lack)) return "it lacks nothing";
    t->from = (uint8_t)ai, t->to = (uint8_t)l, t->op = TR_PROPOSE;
    for (int r = 2; r < 7; r++) {
        int room = !lack[r] ? 0 : mod_ai(l) ? lack[r] + 1 : supply_room(l, ai, r), n = ((lack[r] < room ? lack[r] : room) + (lack[r] < room ? 9 : 0)) / 10 * 10;
        if (!n || (n < SUPPLY_LEAST && n < lack[r])) continue;
        struct treaty_item it = { TI_TRIBUTE, (uint8_t)l, (uint8_t)r, 0, n };
        t->item[t->n++] = it;
        all += n;
    }
    if (!t->n) return "its lord has no more of what it lacks than itself";
    if (!mod_ai(l) && all < TRADE_MIN_HUMAN) return "too little for a human's look";
    const char *bad = mod_ai(l) ? NULL : treaty_check(t);   // (an AI's needn't be in its stock now)
    return bad ? word(bad) : NULL;
}
// AI lord l's answer to its AI vassal's request t: all of it promised, a half, a quarter ... or nothing
internal void supply_answer(const struct treaty *t) {
    int v = t->from, l = t->to, amount[7] = { 0 }, all = 0;
    const char *hard = NULL;
    struct treaty h = *t;
    float s = treaty_score(&h, l, &hard);
    for (int k = 0; h.n && s <= 0; k++) {
        h.n = 0;
        for (int i = 0; i < t->n; i++) {
            struct treaty_item it = t->item[i];
            it.amount = (it.amount >> (k + 1)) / 10 * 10;
            if (it.amount >= SUPPLY_LEAST) h.item[h.n++] = it;
        }
        s = h.n ? treaty_score(&h, l, &hard) : -1;
    }
    persona_say(player_at(l), s > 0 ? L_SEND_SUPPLIES : L_REFUSE_SUPPLIES, player_at(v), NULL);
    if (s <= 0) { supply_refused(t, -5); return; }
    for (int i = 0; i < h.n; i++) amount[h.item[i].res & 7] += h.item[i].amount, all += h.item[i].amount;
    memcpy(g_supply.owed[v], amount, sizeof amount);
    if (g_log) fprintf(g_log, "# supplies: P%d is promised %d of its lord P%d (score %.1f)\n", v, all, l, s);
    g_supply.sent[v] = game_time() ? game_time() : 1;
    g_supply.refused[v] = 0;
}
// vassal ai's minute: what its AI lord pays of its promise
internal void supply_pay(int ai, uint32_t now) {
    int l = g_lord[pslot(ai)], *owed = g_supply.owed[pslot(ai)], lack[7], n = 0, paid[7] = { 0 }, any = 0;
    ee_player *pl = player_at(ai), *ph = player_at(l);
    for (int r = 2; r < 7; r++) any |= owed[r] > 0;
    if (!any) return;
    if (!is_vassal(ai) || !ph || !mod_ai(l) || is_out(ph)) { memset(owed, 0, sizeof g_supply.owed[0]); return; }
    supply_lacks(pl, ai, lack);
    for (int v = 1; v < PLAYER_SLOTS; v++) {   // the lord's vassals it owes something
        int o = 0;
        for (int r = 2; r < 7 && g_lord[v] == l; r++) o |= g_supply.owed[v][r] > 0;
        n += o;
    }
    float fee = player_get_tribute_fee(ph);
    any = 0;
    for (int r = 2; r < 7; r++) {
        if (lack[r] < owed[r]) owed[r] = lack[r];   // (its own by now)
        if (!owed[r]) continue;
        int has = (int)((float)player_get_stock(ph, r) / (1 + (fee > 0 ? fee : 0)));
        int x = (int)(g_rate[pslot(l)].rate[r] * SUPPLY_PART / (float)(n > 0 ? n : 1) / (1 + (fee > 0 ? fee : 0)));
        x = x < owed[r] ? x : owed[r];
        x = x < has ? x : has;
        if (x <= 0 || !tr_pay(l, ai, r, x)) continue;
        owed[r] -= x, paid[r] = x, any += x;
    }
    if (any) op_event(OP_TRIBUTE, ai, l, (float)any / tribute_worth(pl), any);
    if (any && g_log) fprintf(g_log, "# supplies: P%d gets %d food, %d wood, %d stone, %d gold, %d iron of its lord P%d at %.1f min, owed still %d, %d, %d, %d, %d\n", ai,
                              paid[2], paid[3], paid[4], paid[5], paid[6], l, now / 60000.0, owed[2], owed[3], owed[4], owed[5], owed[6]);
}
internal const char *supply_wont(int ai) {   // why AI ai can't ask now, nothing done (ai/deeds.c)
    struct treaty t;
    uint32_t now = game_time(), last = g_supply.asked[pslot(ai)];
    int n = g_supply.refused[pslot(ai)];
    if (g_supply.no_trade[pslot(ai)] < TRADE_SHORT_MIN) return "short of nothing, or it found a trade";
    if (last && now >= last && now - last < SUPPLY_AGAIN_MS << (n < 2 ? n : 2)) return "it asked for supplies lately";
    for (int r = 2; r < 7; r++) if (g_supply.owed[pslot(ai)][r] > 0) return "its lord still pays what it promised";
    return supply_treaty(ai, &t);
}
// vassal ai asks its lord now: 1 done (answered at once by an AI, waiting for a human), 0 not - *why (may be NULL)
internal int supply_make(int ai, uint32_t now, const char **why) {
    struct treaty t;
    const char *no = supply_treaty(ai, &t);
    if (why) *why = no;
    if (no) return 0;
    int l = t.to;
    char what[600];
    if (say_first(player_at(ai), L_ASK_SUPPLIES, player_at(l), NULL, deed_again, DEED_SUPPLIES, l, 0)) return 1;
    g_supply.asked[ai] = now ? now : 1;
    if (!mod_ai(l)) g_trade.human_at[l] = now ? now : 1;
    treaty_text(&t, what, sizeof what);
    if (g_log) fprintf(g_log, "# supplies: P%d at %.1f min asks its lord P%d (%s): %s - %d min without a trade, its own gathering would take %.0f min%s; opinion %.0f, "
                       "its lord's of it %.0f, refused %d times\n", ai, now / 60000.0, l, mod_ai(l) ? "AI" : "human", what, g_supply.no_trade[ai], supply_wait(ai),
                       g_rs_epoch[ai] ? " for its next epoch" : "", g_opinion[ai][l], g_opinion[l][ai], g_supply.refused[ai]);
    if (mod_ai(l)) supply_answer(&t); else treaty_proposed(&t);
    return 1;
}
// request t granted, carried out and answered: the vassal's gratitude
internal void supply_sent(const struct treaty *t) {
    int v = t->from, amount[7] = { 0 };
    uint32_t now = game_time();
    for (int i = 0; i < t->n; i++) amount[t->item[i].res & 7] += t->item[i].amount;
    g_supply.sent[pslot(v)] = now ? now : 1;
    g_supply.refused[pslot(v)] = 0;
    if (g_log) fprintf(g_log, "# supplies: P%d gets %d food, %d wood, %d stone, %d gold, %d iron of its lord P%d at %.1f min\n", v, amount[2], amount[3], amount[4],
                       amount[5], amount[6], t->to, now / 60000.0);
    diplo_tribute(player_at(v), player_at(t->to), amount);
}
// ... refused, or unanswered (points: what that costs its lord)
internal void supply_refused(const struct treaty *t, float points) {
    int v = t->from;
    if (!mod_ai(v)) return;
    if (g_supply.refused[v] < 250) g_supply.refused[v]++;
    op_event(OP_REFUSED, v, t->to, points, 0);
    if (g_log) fprintf(g_log, "# supplies: P%d gets none of its lord P%d at %.1f min (refused %d times)\n", v, t->to, game_time() / 60000.0, g_supply.refused[v]);
}
