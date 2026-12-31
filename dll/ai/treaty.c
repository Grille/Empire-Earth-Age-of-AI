// TREATIES (the diplomacy screen's, screens/diplomacy.c; the player 2026-12-10: "treaties built of items added and
// removed: tribute and trade, alliance, war on someone, betrayal"; 2026-12-11: peace is the neutral stance, an alliance
// a step on top). A treaty is a list of items, each given by one of its two players: a tribute (a resource, once),
// peace, an alliance (both mutual, whoever gives them), war on a third player
// (on an ally of the giver's: a betrayal), vassalage (the giver, an AI, becomes the other's vassal), the giver's
// alliance with a third player left (TI_LEAVE: the two neutral, no war - the player 2026-12-13), the giver's peace with
// a third player it is at war with (TI_PEACE_WITH: ai/mediate.c PEACE BETWEEN OTHERS), a share of the
// giver's income from now on (TI_SHARE: INCOME SHARES below), the giver's vassal set free (TI_FREE: A VASSAL'S FREEDOM
// below). Included by eeaimod.c after diplo.c.
//
// WHAT AN OFFER IS (the player 2026-12-13: "some items dont need acapting, like an one sided tribute from the player
// would turn propose into a gift. also decalre war should become an item, on its own its a declaration, combined with
// demands it becomes threat"; "we make the war declaration not binding ... war has to be declarerd seperatly after
// the deal was refused. but that allow empty threats"), by its items (treaty_kind): one the other gives, or peace or
// an alliance (mutual), needs its answer - a proposal; nothing of the other's - a gift (tributes, wars on others of the
// proposer's own), carried out at once; war on the other side by the proposer (the only war on one of the two a
// treaty can hold) alone - a declaration, at once; with what it needs to answer - a THREAT: accepted, the rest is
// carried out and no war; refused, nothing happens either - the war is not part of the deal (g_tr_threat): the
// threatener has THREAT_MS to declare it (a declaration of its own), else the threat was empty. Both are counted per
// pair for whom the threats are made to, an AI's belief in the next one (A THREAT'S WEIGHT below). Leaving the
// alliance with the other side goes the same way: alone at once, with demands a threat ("or else the alliance
// ends"), kept when they part. An AI threatens too (AN AI THREATENS below).
// A PROPOSAL IS THE MOD'S OWN MESSAGE (game/api/messages.c MOD_MSG_TREATY): sent by the proposer's PC, carried out on
// every PC at the step it is scheduled for - an AI's answer by the rules on every PC alike (the rules are the
// simulation's: deterministic), what an accepted treaty does inside the simulation, so every PC changes the same
// stances and stocks at the same step. Nothing is taken from anyone before a treaty is accepted (the game's own screen
// took a tribute at the click and gave it back on Cancel - and minted resources when the stock had changed meanwhile).
// "What would it take" is a message too (TR_ASK: the rules run on the simulation's thread, not the screen's), for a
// computer player only - on the screen with [general] diplomacy_numbers alone (ai/haggle.c).
// A PROPOSAL TO A HUMAN waits for his answer (g_tr_pend, saved with the game; a newer one from the same player takes
// its place): his screen shows it with Accept and Reject, his answer is a message too (TR_ACCEPT, TR_REJECT - the
// treaty as he saw it: what is accepted is what was shown), checked again and carried out then. An AI's STANDING OFFER
// (diplo.c: an alliance, a capitulation, a block's peace) shows there too: Accept turns his stance allied, as the game's
// screen did - diplo.c offer_accept does the rest (TR_OFFER_ACCEPT); Reject takes it off (TR_OFFER_REJECT).
// A STANCE SET ALLIED BY ONE SIDE (game/neutral.c TWO-SIDED RELATIONS: the game's own diplomacy screen, outside
// scenarios) changes nothing by itself: treaty_requests (diplo_safe_point, every PC alike) makes it the answer to what
// the other proposed or offered - its proposal waiting for him accepted, an AI's standing offer accepted - or else a
// proposal of its own: peace while at war, an alliance while neutral, decided as any (the rules, the model, the human).
// THE LANGUAGE MODEL ([llm] llm_decide=1, single player: voice/llm.c DECIDE): the local player's proposal to an AI is
// put to the model first, the rules' verdict as its advisers' (llm_treaty) - the treaty waits in g_tr_llm meanwhile,
// "considers it" on the screen; its answer (treaty_llm_done) is checked again, a refusal the rules call hard holds
// while [llm] llm_constrained=1 (such a treaty is never put to it), its words are its answer in the chat. No answer
// in time: the rules decide. In the chat the model may propose a treaty of its own (the tool propose_treaty: tributes
// both ways, peace, an alliance) - it waits for his answer as any proposal to a human.
//
// THE RULES' ANSWER (treaty_score), in the opinion's points, from the AI's side - accepted when the sum is above 0:
//   its tributes: what it receives less its margin times what it gives, each resource by what it is worth to it now -
//     short, plain or spare (ai/trade.c TRADE: trade_points) -, at tribute_worth units a point; what it gives it must
//     have now (with the game's tribute fee); an enemy at war gets nothing of it but for peace or under a threat;
//   peace while at war: its peace score (peace_offer's: its decide peace_score, its pride's time after a declaration)
//     - and, peace alone in a war nobody fights, its attitude.quiet_<role> (ai/quiet.c A QUIET WAR);
//     an alliance: the same - 15, + 15 with a common enemy (its strongest enemy at war with the other too), from peace
//     (opinion - 20) / 2 instead of the peace score; an ally of its block that vetoes it: no (block_veto);
//   war on X by the other: + 10 (+ 10 when X is its strongest enemy) when it is at war with X, - 20 - its opinion of X /
//     2 when it is allied with X, else - its opinion of X / 4;
//   war on X by it: - 15 - its opinion of X / 2 (from 0), on an ally + 20 + loyalty / 2 more (a betrayal), - 30 when X
//     is stronger than the two of them; never on its lord;
//   becoming the other's vassal: - 80 + 40 x log2(his power / its power) (4 x its power: even); not at war with
//     him, + 40 while it is at war with someone no weaker than itself he is not allied with (it needs the protection:
//     ai/quiet.c PROTECTION OFFERED AT PEACE); beaten already, his army in its town: from the strength on at which it
//     gives in by itself (A SURRENDER); peace or an alliance beside it count nothing (it brings both);
//   its peace with X: its peace score for X, as X's own offer would have, + its attitude.mediate for the one who asks; the
//     other's peace with X: + 10 + its opinion of X / 4 when it is allied with X, - 8 (- 16 when X is its strongest enemy)
//     when it is at war with X - it fights alone then -, else + its opinion of X / 8;
//   an income share: as a tribute of the giver's income a minute x the share x SHARE_MINUTES (INCOME SHARES);
//   its vassal set free, itself set free: A VASSAL'S FREEDOM (freedom_score);
//   a threat's war on it (its alliance left): + its weight (A THREAT'S WEIGHT: how far the AI believes it, by the
//     threatener's record, times what the war would cost it, by their strengths);
//   a vassal decides no peace, alliance or war of its own (it asks its lord), fixed teams none at all.
//   a vassal's request for supplies, of its lord: + its attitude.supplies (ai/supplies.c); the right to work a mine of its
//     lord's: + the lord's attitude.mining_rights, - 40 while it has none to spare (ai/mining.c);
//   its annoyance by the proposer's refused offers (ai/haggle.c): less its points.
// Refused for the score alone, the answer is a hint how far off it was, often with an offer of the AI's own
// (ai/haggle.c HAGGLING). With [general] diplomacy_numbers it names the tribute that would tip it instead: the
// resource the proposer can pay of which the least does it - what the AI is short of -, rounded up to 50 (tr_price);
// a surrender asked of it, at which income share it would give in (A SURRENDER).
// A treaty's items at most: every one it can hold (the player 2026-12-12: the screen's offer "dosnt need a limit") -
// resources given both ways (10), peace, an alliance, vassalage, war on each other player declared by either (26) -,
// one mod message (MOD_MSG_MAX) at that (an alliance left as well: the screen says when it is full)
#define TREATY_ITEMS 40
// TI_LEAVE: player by leaves its alliance with third, the two neutral (the player 2026-12-13: "beside war there shoudl
// also be an leave alliance option")
// TI_SHARE: player by gives the other amount percent of what it gathers (INCOME SHARES; amount 0: no longer)
// 2 stays free: a tribute each minute for 10 minutes until 2026-12-14 (the player: "the 10 minutes thing is janky
// anyways"; asked whether it should go off the screen: "yes, remove it") - a save's proposals waiting hold these
// numbers, one of before reads as it was made (that item: not possible, treaty_check)
enum { TI_NONE, TI_TRIBUTE, TI_PEACE = 3, TI_ALLIANCE, TI_WAR, TI_VASSAL, TI_LEAVE, TI_SHARE, TI_FREE, TI_PEACE_WITH, TI_MINE, TI_KINDS };
enum { TK_PROPOSAL, TK_GIFT, TK_DECLARATION, TK_THREAT };   // what an offer is (treaty_kind)
enum { TR_PROPOSE, TR_ASK, TR_ACCEPT, TR_REJECT, TR_OFFER_ACCEPT, TR_OFFER_REJECT };
struct treaty_item { uint8_t kind, by, res, third; int32_t amount; };   // by: the player who gives it; third: whom it is about (a tribute's: ai/mediate.c WHO PAYS); res 2..6 (food..iron)
struct treaty { uint8_t from, to, n, op; struct treaty_item item[TREATY_ITEMS]; };
_Static_assert(sizeof(struct treaty) <= MOD_MSG_MAX, "a treaty goes out as one mod message");
// [to][from]: from's proposal waiting for human to's answer since at (0: none; saved with the game)
internal struct { struct treaty t; uint32_t at; } g_tr_pend[PLAYER_SLOTS][PLAYER_SLOTS];
internal volatile LONG g_tr_pend_seq;   // raised by every change of g_tr_pend and of an answer to an offer (the screen)
// the last answer to player from's treaty with to, for the screen: its text, raised seq; TR_ASK's tribute (0 none)
internal struct { LONG seq; char text[200]; int accepted, price, res; LONG ask_seq; } g_tr_answer[PLAYER_SLOTS][PLAYER_SLOTS];
internal unsigned g_tr_n[4];   // proposals, accepted, refused, not possible (the pipe)
// THREATS [from][to] (saved with the game): a refused one's end of the time to declare the war (game time, 0 none
// open); how many from kept (war declared in time) and left empty; whether it was to leave their alliance
#define THREAT_MS 180000
internal struct { uint32_t until[PLAYER_SLOTS][PLAYER_SLOTS]; uint16_t kept[PLAYER_SLOTS][PLAYER_SLOTS], empty[PLAYER_SLOTS][PLAYER_SLOTS]; uint8_t leave[PLAYER_SLOTS][PLAYER_SLOTS]; } g_tr_threat;
// more of the threats (saved with the game; a block of its own: g_tr_threat's saves stay readable)
#define THREAT_AGAIN_MS 600000u   // a threat given in to buys so long: no threat weighs, an AI keeps the peace
#define THREAT_ANSWER_MS 180000u
internal struct {
    uint32_t last[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: AI ai's last threat to j, game time (the next after THREAT_AGAIN_MS)
    uint32_t gave[PLAYER_SLOTS][PLAYER_SLOTS];   // [from][to]: to gave in to a threat of from's at (paid: none weighs with it for THREAT_AGAIN_MS)
    uint8_t bluff[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: that threat of ai's is a bluff - refused, it lets the time to declare run out
} g_tr_made;
// A VASSAL'S FREEDOM [vassal] (saved with the game; below)
internal struct { uint32_t asked[PLAYER_SLOTS]; uint8_t refused[PLAYER_SLOTS]; } g_tr_free;   // when AI [v] last asked its lord for its freedom (or threatened for it; 0 never), how often this lord refused it
internal volatile LONG g_tr_game;   // raised by a game's start: the screen forgets the treaties written
// INCOME SHARES (the player 2026-12-14: "what do you think of an income share item? 0 25 50 75 %"; "it fits well
// with vassals ... make it a common demand from the ai for vassalage"). TI_SHARE: player by gives the other `amount`
// percent (SHARE_STEP steps; SHARE_MAX at most to all its takers together) of what it gathers from then on - a
// standing agreement, not a timed one: it runs until a treaty of the two sets another share (0: none), until they
// are at war, or one of them is out (treaty_shares). Both sign it, whoever gives (treaty_kind: it always needs the
// answer) - so the giver alone ends it only by a war.
// WHAT IS SHARED is what the giver gathers: a load brought home and a mining building's yield - the two calls of
// the game's stock add that are income (game/api/player.c stock_add_gathered); not a tribute received, a refund, a
// trigger's or a cheat's resources: nothing is shared twice, and a share passed on is no income of its taker's (no
// chains). The stock add's hooks (econ.c: hook_add_resource the computer players', hook_stock_add the humans') take
// the share off the amount before it reaches the stock (share_taken) - in the simulation, on every PC alike. The
// taker gets it less the game's tribute fee: taken / (1 + the giver's fee), what a tribute costing the giver that
// much would bring. Parts of a resource are carried to the next load, per pair and resource.
// AN AI WEIGHS IT (treaty_score: share_score) as a tribute of the giver's income - what it gathered a minute over
// the last SHARE_MARKS - 1 minutes, all resources together, SHARE_INCOME_MIN at least - times the share for
// SHARE_MINUTES. Giving weighs 1.5 times that, a half more from 50% and 2.5 times at 75%
// (an economy that keeps a quarter is none); getting it 0.7 times (it may end), less the fee; losing one it gets,
// once. Tests: treaty share A B PCT (set at once), treaty (the shares running, what arrived, the incomes).
#define SHARE_STEP 25
#define SHARE_MAX 75
#define SHARE_MARKS 6
#define SHARE_MINUTES 10
#define SHARE_INCOME_MIN 200
internal struct {
    uint8_t pct[PLAYER_SLOTS][PLAYER_SLOTS];   // [giver][taker]: percent of what giver gathers that goes to taker (0: none)
    uint8_t ask[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: the share AI ai's standing demand of vassalage asks of j (diplo.c demand_vassalage)
    uint16_t part[PLAYER_SLOTS][PLAYER_SLOTS][7];   // [giver][taker][res]: hundredths of a resource not yet taken
    uint16_t rest[PLAYER_SLOTS][PLAYER_SLOTS][7];   // ... of what was taken, the part not yet handed on (in 1 / (1000 + the fee's thousandths))
    uint32_t paid[PLAYER_SLOTS][PLAYER_SLOTS];   // [giver][taker]: what arrived in all
    uint32_t gathered[PLAYER_SLOTS];   // what a player gathered in all (food..iron)
    uint32_t mark[PLAYER_SLOTS][SHARE_MARKS];   // ... at the last minutes' starts, the newest first
    uint32_t minute;                  // the game minute of the newest mark + 1 (0: none yet)
    uint8_t marks;                    // how many marks hold
} g_tr_share;
internal int treaty_share_of(int from, int to) { return g_tr_share.pct[pslot(from)][pslot(to)]; }   // (diplo.c PEACE BROKEN: a peace paid for)
// what player p gathers a minute (all resources; 0 until two marks hold)
internal int share_income(int p) {
    int n = g_tr_share.marks;
    return n >= 2 ? (int)((g_tr_share.mark[p][0] - g_tr_share.mark[p][n - 1]) / (uint32_t)(n - 1)) : 0;
}
// by's share for `to` set (0: ended), the carried parts dropped
internal void share_set(int by, int to, int pct) {
    g_tr_share.pct[by][to] = (uint8_t)pct;
    memset(g_tr_share.part[by][to], 0, sizeof g_tr_share.part[by][to]);
    memset(g_tr_share.rest[by][to], 0, sizeof g_tr_share.rest[by][to]);
    if (g_log) fprintf(g_log, "# treaty: P%d's income share for P%d at %.1f min: %d%%\n", by, to, game_time() / 60000.0, pct);
}
// the stock add's hooks (econ.c): player pl is given amount of resource res by a caller returning to ret - when that
// is what it gathered, counted as its income and its shares taken off: what is left for its own stock
internal int share_taken(ee_player *pl, int res, int amount, const void *ret) {
    if (!pl || amount <= 0 || res < 2 || res > 6 || !stock_add_gathered(ret)) return amount;
    int p = player_get_index(pl), left = amount;
    if (p < 1 || p > PLAYERS_MAX) return amount;
    g_tr_share.gathered[p] += (uint32_t)amount;
    for (int q = 1; q < PLAYER_SLOTS && left > 0; q++) {
        unsigned pct = g_tr_share.pct[p][q];
        if (!pct) continue;
        ee_player *pq = player_at(q);
        if (!pq || is_out(pq) || relation_of(p, q) == REL_ENEMY || relation_of(q, p) == REL_ENEMY) continue;   // (ended at the safe point)
        unsigned a = g_tr_share.part[p][q][res] + (unsigned)amount * pct;
        int take = (int)(a / 100);
        g_tr_share.part[p][q][res] = (uint16_t)(a % 100);
        if (take > left) take = left;
        if (take <= 0) continue;
        left -= take;
        unsigned per = 1000 + (unsigned)(player_get_tribute_fee(pl) * 1000.0f + 0.5f);
        unsigned g = g_tr_share.rest[p][q][res] + (unsigned)take * 1000u;
        int give = (int)(g / per);
        g_tr_share.rest[p][q][res] = (uint16_t)(g % per);
        if (give <= 0) continue;
        player_stock_add(pq, res, give);   // (not gathered: no share of a share)
        g_tr_share.paid[p][q] += (uint32_t)give;
    }
    return left;
}
internal void talk_note_for(int a, int b, const char *text);
// the shares at the safe point (diplo_safe_point: every PC, by game time): each minute's mark of what the players
// gathered; a share ended when its two are at war or one of them is out - a line for those at this PC
internal void treaty_shares(void) {
    uint32_t now = game_time(), m = now / 60000 + 1;
    if (m != g_tr_share.minute) {
        for (int p = 0; p < PLAYER_SLOTS; p++) {
            memmove(&g_tr_share.mark[p][1], &g_tr_share.mark[p][0], (SHARE_MARKS - 1) * sizeof g_tr_share.mark[p][0]);
            g_tr_share.mark[p][0] = g_tr_share.gathered[p];
        }
        if (g_tr_share.marks < SHARE_MARKS) g_tr_share.marks++;
        g_tr_share.minute = m;
    }
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = 1; b < PLAYER_SLOTS; b++) {
            if (!g_tr_share.pct[a][b]) continue;
            ee_player *pa = player_at(a), *pb = player_at(b);
            int out = !pa || !pb || is_out(pa) || is_out(pb);
            if (!out && relation_of(a, b) != REL_ENEMY && relation_of(b, a) != REL_ENEMY) continue;
            if (g_log) fprintf(g_log, "# treaty: P%d's income share for P%d (%d%%, %u arrived) ends at %.1f min: %s\n", a, b, g_tr_share.pct[a][b],
                               g_tr_share.paid[a][b], now / 60000.0, out ? "one of them is out" : "they are at war");
            share_set(a, b, 0);
            os_atomic_inc(&g_tr_pend_seq);
            if (out) continue;
            char line[200];
            snprintf(line, sizeof line, "%s (%s)", word("ds_share_ended"), player_name(pa));
            talk_note_for(a, b, line);
        }
}
// [ai]: the local player's proposal the language model decides for AI ai since at (0: none)
internal struct { struct treaty t; uint32_t at; struct treaty counter; } g_tr_llm[PLAYER_SLOTS];   // counter: the AI's offer if it refuses (n 0: none)

// whether item it of treaty t is a war on the treaty's other side (by one of the two on the other)
internal int tr_war_on_other(const struct treaty *t, const struct treaty_item *it) {
    return it->kind == TI_WAR && it->third == (it->by == t->from ? t->to : t->from);
}
// ... the alliance with the other side left; either of the two (a declaration's, a threat's)
internal int tr_leave_on_other(const struct treaty *t, const struct treaty_item *it) {
    return it->kind == TI_LEAVE && it->third == (it->by == t->from ? t->to : t->from);
}
internal int tr_against_other(const struct treaty *t, const struct treaty_item *it) {
    return tr_war_on_other(t, it) || tr_leave_on_other(t, it);
}
// what the proposer does against the other in treaty t: TI_WAR, TI_LEAVE, 0 nothing
internal int tr_against_kind(const struct treaty *t) {
    for (int i = 0; i < t->n; i++) if (tr_against_other(t, &t->item[i])) return t->item[i].kind;
    return 0;
}
// what the offer is: a proposal (the other gives something, or peace or an alliance), a gift (nothing of the other's),
// a declaration (war on the other or the alliance with it left, nothing of the other's), a threat (that with what the
// other needs to answer)
internal int treaty_kind(const struct treaty *t) {
    int answer = 0, war = 0;
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        if (tr_against_other(t, it)) war = 1;
        else if (it->by != t->from || it->kind == TI_PEACE || it->kind == TI_ALLIANCE || it->kind == TI_VASSAL || it->kind == TI_SHARE || it->kind == TI_PEACE_WITH) answer = 1;
    }
    return war ? (answer ? TK_THREAT : TK_DECLARATION) : answer ? TK_PROPOSAL : TK_GIFT;
}
// the vassal treaty t sets free (0: none): the side its lord's TI_FREE isn't by
internal int tr_frees(const struct treaty *t) {
    for (int i = 0; i < t->n; i++) if (t->item[i].kind == TI_FREE) return t->item[i].by == t->from ? t->to : t->from;
    return 0;
}
// nothing but resources in it: a trade, a gift
internal int tr_only_tributes(const struct treaty *t) {
    for (int i = 0; i < t->n; i++) if (t->item[i].kind != TI_TRIBUTE) return 0;
    return t->n > 0;
}
internal float trade_points(const struct treaty *t, int ai, const char **hard);   // ai/trade.c TRADE
internal int trade_amount_worth(ee_player *pl, int ai, int res, float value);
internal float trade_margin(ee_player *pl, ee_player *them);
internal void trade_new_game(void);
internal int supply_asked(const struct treaty *t);   // ai/supplies.c: a vassal's request for supplies
internal float supply_score(const struct treaty *t, int ai);
internal void supply_sent(const struct treaty *t);
internal void supply_refused(const struct treaty *t, float points);
internal void supply_new_game(void);
internal int mr_asked(const struct treaty *t);   // ai/mining.c MINING RIGHTS: a vassal's request to work a mine of its lord's
internal int mr_valid(int l, int v, int res, int amount);
internal float mr_points(const struct treaty_item *it, int ai, int h);
internal void mr_grant(int l, int v, int res, int amount);
internal void mr_refused(const struct treaty *t, float points);
internal void mining_new_game(void);
internal int mr_open(unsigned v, ivec2 p);   // ... v's citizens may work its lord's mine at p now (work.c, build.c)
internal int mr_shut(unsigned v, ivec2 p);   // ... no longer
internal int mr_lent(unsigned l, ivec2 p);   // ... l has lent the mine at p to a vassal
internal int mr_ground(unsigned v, ivec2 p, int open);   // ... the ground of v's Settlement by such a mine (build.c, territories.c, garrison.c)
internal float haggle_weight(const struct treaty *t, int ai, float s);   // ai/haggle.c HAGGLING: the annoyance's part
internal void haggle_refused(const struct treaty *t);
internal void haggle_hint(const struct treaty *t, float s, char *out, int cap);
internal void haggle_why(const struct treaty *t, float s, char *out, int cap, int *price, int *res);
internal int haggle_grade(const struct treaty *t, float s, float *miss);
internal int haggle_counter(const struct treaty *t, float s, struct treaty *c);
internal void haggle_send(const struct treaty *c);
internal void haggle_off(int h, int ai);
internal void haggle_clear(int ai, int j);
internal int haggle_countered(int h, int ai);
internal int haggle_tired(int ai, int j);
internal void haggle_new_game(void);
internal int haggle_cmd(char *out, const char *args);
internal int g_tr_counter;   // treaty_proposed for an AI's counter-offer: no line on the screen, he has the diplomacy screen open
internal void trade_answered(int ai, int h, int yes);
internal float protect_need(int ai, int lord);   // ai/quiet.c: what protection is worth to one asked to be a vassal in peace
internal const struct treaty_item *mediated(const struct treaty *t);   // ai/mediate.c PEACE BETWEEN OTHERS: t's peace with one not in it
internal int mediate_from(const struct treaty *t, const struct treaty_item *it);   // ... its tribute that comes from the other of the two
internal void mediate_agreed(const struct treaty *t, int words);
internal int mediate_sold(const struct treaty *t, int h);   // ... a peace an AI sells human h
internal void mediate_new_game(void);
internal void mediate_dump(char *out);
internal const char *const k_tr_res[7] = { "", "", "res_food", "res_wood", "res_stone", "res_gold", "res_iron" };
// an item in words: "500 Gold", "Peace", "War on Khan Temur", "Becomes vassal"
internal void treaty_item_text(const struct treaty_item *it, char *out, int cap) {
    ee_player *px = it->third ? player_at(it->third) : NULL;
    switch (it->kind) {
    case TI_TRIBUTE:   // (for or from a third: "500 Gold - Khan Temur", ai/mediate.c WHO PAYS)
        snprintf(out, (size_t)cap, "%d %s%s%s", it->amount, word(k_tr_res[it->res & 7]), px ? " - " : "", px ? player_name(px) : "");
        break;
    case TI_PEACE: snprintf(out, (size_t)cap, "%s", word("ds_ti_peace")); break;
    case TI_ALLIANCE: snprintf(out, (size_t)cap, "%s", word("ds_ti_alliance")); break;
    case TI_WAR: snprintf(out, (size_t)cap, "%s %s", word("ds_ti_war_on"), px ? player_name(px) : "?"); break;
    case TI_VASSAL: snprintf(out, (size_t)cap, "%s", word("ds_ti_vassal")); break;
    case TI_PEACE_WITH: snprintf(out, (size_t)cap, "%s %s", word("ds_ti_peace_with"), px ? player_name(px) : "?"); break;
    case TI_LEAVE: snprintf(out, (size_t)cap, "%s %s", word("ds_ti_leave_with"), px ? player_name(px) : "?"); break;
    case TI_SHARE: snprintf(out, (size_t)cap, "%s %d%%", word("ds_ti_share"), (int)it->amount); break;
    case TI_FREE: snprintf(out, (size_t)cap, "%s", word("ds_ti_free")); break;
    case TI_MINE: snprintf(out, (size_t)cap, "%s (%s)", word("ds_ti_mine"), word(k_tr_res[it->res & 7])); break;
    default: snprintf(out, (size_t)cap, "?"); break;
    }
}
// the whole treaty: "Mensch: 500 Gold; Hedda: Peace" (a threat's war: "or else war", its alliance left: "or else the
// alliance ends")
internal void treaty_text(const struct treaty *t, char *out, int cap) {
    int o = 0, threat = treaty_kind(t) == TK_THREAT;
    out[0] = 0;
    for (int i = 0; i < t->n && o < cap - 8; i++) {
        char s[120];
        ee_player *pb = player_at(t->item[i].by);
        if (threat && tr_against_other(t, &t->item[i]))
            o += snprintf(out + o, (size_t)(cap - o), "%s%s", i ? "; " : "", word(t->item[i].kind == TI_LEAVE ? "ds_ti_or_leave" : "ds_ti_or_war"));
        else {
            treaty_item_text(&t->item[i], s, sizeof s);
            o += snprintf(out + o, (size_t)(cap - o), "%s%s: %s", i ? "; " : "", pb ? player_name(pb) : "?", s);
        }
    }
}

// a line in the talk of a and b, for whichever of them plays at this PC
internal void talk_note_for(int a, int b, const char *text) {
    int me = own_player();
    if (me == a) talk_note(b, text);
    else if (me == b) talk_note(a, text);
}

// what a tribute costs its giver: the amount and the game's tribute fee (EEPlayer.tribute_fee: 0.4, the upgrades halve it)
internal int tr_cost(ee_player *pl, int amount) { return amount + (int)((float)amount * player_get_tribute_fee(pl) + 0.5f); }
// pays: the giver's stock less the cost, the taker's more the amount; 0: it hasn't got it (nothing paid)
internal int tr_pay(int from, int to, int res, int amount) {
    ee_player *pf = player_at(from), *pt = player_at(to);
    if (!pf || !pt || res < 2 || res > 6 || amount <= 0) return 0;
    int cost = tr_cost(pf, amount);
    if (player_get_stock(pf, res) < cost) return 0;
    player_set_stock(pf, res, player_get_stock(pf, res) - cost);
    player_set_stock(pt, res, player_get_stock(pt, res) + amount);
    hist_tribute(from, to, amount);
    return 1;
}

// the screen's answer line for player from about its treaty with to (every PC writes it: only the proposer's screen
// reads it; accepted: the word alone, the treaty is on the screen - 2: agreed, but it waits for a third: the text), into the
// talk of the two too
internal void tr_answer(int from, int to, const char *text, int accepted, int ask) {
    if (from < 0 || from > PLAYERS_MAX || to < 0 || to > PLAYERS_MAX) return;
    os_strcpyn(g_tr_answer[from][to].text, accepted == 1 ? word("ds_tr_accepted") : text, sizeof g_tr_answer[from][to].text);
    g_tr_answer[from][to].accepted = accepted;
    os_atomic_inc(ask ? &g_tr_answer[from][to].ask_seq : &g_tr_answer[from][to].seq);   // (the screen: a proposal's answer, an ask's)
    int me = own_player();
    if (me == from) talk_note(to, text);
    else if (me == to) talk_note(from, text);
}

// the screen's line for from's proposal to `to` while to's model considers it (no line in the chat)
internal void tr_status(int from, int to, const char *text) {
    os_strcpyn(g_tr_answer[from][to].text, text, sizeof g_tr_answer[from][to].text);
    g_tr_answer[from][to].accepted = 0;
    os_atomic_inc(&g_tr_answer[from][to].seq);
}

// why the treaty can't be carried out as it stands (a word's key), NULL: it can
internal const char *treaty_check(const struct treaty *t) {
    ee_player *pf = player_at(t->from), *pt = player_at(t->to);
    if (!pf || !pt || t->from == t->to || is_out(pf) || is_out(pt)) return "ds_tr_r_player";
    if (!t->n || t->n > TREATY_ITEMS) return "ds_tr_r_empty";
    if (TEAMS_LOCKED) return "ds_tr_r_teams";
    if (!have_met(t->from, t->to)) return "ds_tr_r_unmet";   // FIRST CONTACT (ai/contact.c): no diplomacy between strangers
    int cost[PLAYER_SLOTS][7], war_other = 0, against = 0, gift = 0, share = 0, calm = 0;
    memset(cost, 0, sizeof cost);
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        int by = it->by, other = by == t->from ? t->to : t->from;
        if (by != t->from && by != t->to) return "ds_tr_r_player";
        switch (it->kind) {
        case TI_TRIBUTE:
            if (it->res < 2 || it->res > 6 || it->amount <= 0 || it->amount > 1000000) return "ds_tr_r_amount";
            if (it->third && !mediated(t)) return "ds_tr_r_player";
            if (mediate_from(t, it)) break;   // (the other of the two pays it: ai/mediate.c)
            cost[by][it->res] += tr_cost(player_at(by), it->amount);
            gift |= by == t->from;
            if (player_get_stock(player_at(by), it->res) < cost[by][it->res]) return "ds_tr_r_pay";
            break;
        case TI_PEACE:
            if (relation_of(t->from, t->to) != REL_ENEMY && relation_of(t->to, t->from) != REL_ENEMY) return "ds_tr_r_peace";
            if (is_vassal(t->from) || is_vassal(t->to)) return "ds_tr_r_lord";   // (its lord's to make: ai/vassals.c)
            calm = 1;
            break;
        case TI_ALLIANCE:
            if (relation_of(t->from, t->to) == REL_ALLIED && relation_of(t->to, t->from) == REL_ALLIED) return "ds_tr_r_allied";
            if (is_vassal(t->from) || is_vassal(t->to)) return "ds_tr_r_lord";
            calm = 1;
            break;
        case TI_SHARE: {   // a step, another than runs now, once a giver; all of by's takers' together SHARE_MAX at most
            int total = it->amount;
            if (it->res || it->third || it->amount < 0 || it->amount > SHARE_MAX || it->amount % SHARE_STEP) return "ds_tr_r_amount";
            if (it->amount == g_tr_share.pct[by][other] && tr_frees(t) != by) return "ds_tr_r_share_same";   // (a vassal set free may go on paying what it pays)
            for (int q = 0; q < i; q++) if (t->item[q].kind == TI_SHARE && t->item[q].by == by) return "ds_tr_r_player";
            for (int q = 1; q < PLAYER_SLOTS; q++) if (q != other) total += g_tr_share.pct[by][q];
            if (total > SHARE_MAX) return "ds_tr_r_share_max";
            share |= it->amount > 0;
            break;
        }
        case TI_WAR: {
            ee_player *px = player_at(it->third);
            if (is_vassal(by) && it->third != g_lord[by]) return "ds_tr_r_lord";   // (on its lord: its rebellion)
            if (lord_above(it->third, by) && g_lord[it->third] != by) return "ds_tr_r_subvassal";   // (diplo.c A VASSAL'S VASSAL)
            if (it->third == other) {   // war on the other side: the proposer's declaration or threat
                if (by != t->from || against) return "ds_tr_r_player";
                if (relation_of(by, other) == REL_ENEMY || relation_of(other, by) == REL_ENEMY) return "ds_tr_r_at_war";
                war_other = against = 1;
                break;
            }
            if (!px || is_out(px) || it->third == t->from || it->third == t->to) return "ds_tr_r_player";
            if (!have_met(by, it->third) || !have_met(other, it->third)) return "ds_tr_r_unmet_third";   // (both know whom it is about)
            if (relation_of(by, it->third) == REL_ENEMY) return "ds_tr_r_at_war";
            break;
        }
        case TI_VASSAL:
            if (!mod_ai(by) || is_vassal(by) || vassal_top(other) == by) return "ds_tr_r_vassal";
            calm = 1;
            break;
        case TI_FREE:   // by's own vassal, the other side
            if (!is_vassal(other) || g_lord[other] != by) return "ds_tr_r_free";
            for (int q = 0; q < i; q++) if (t->item[q].kind == TI_FREE) return "ds_tr_r_player";
            break;
        case TI_LEAVE: {   // by's alliance with third left: allied both ways, not lord and vassal (that is a rebellion)
            ee_player *px = player_at(it->third);
            if (!px || is_out(px) || it->third == by) return "ds_tr_r_player";
            if (!have_met(other, it->third)) return "ds_tr_r_unmet_third";
            if (it->third == other) {   // with the other side: the proposer's own, alone or as a threat
                if (by != t->from || against) return "ds_tr_r_player";
                against = 1;
            } else if (it->third == t->from || it->third == t->to) return "ds_tr_r_player";
            if (relation_of(by, it->third) != REL_ALLIED || relation_of(it->third, by) != REL_ALLIED) return "ds_tr_r_not_allied";
            if (g_lord[by] == it->third || g_lord[it->third] == by) return "ds_tr_r_leave_vassal";
            for (int q = 0; q < t->n; q++)   // and a war of by's on the same player: one or the other
                if (t->item[q].kind == TI_WAR && t->item[q].by == by && t->item[q].third == it->third) return "ds_tr_r_player";
            break;
        }
        case TI_PEACE_WITH: {   // by's peace with third, who is asked too (ai/mediate.c)
            ee_player *px = player_at(it->third);
            if (!px || is_out(px) || it->third == t->from || it->third == t->to || is_vanilla_idx(it->third)) return "ds_tr_r_player";
            if (!have_met(by, it->third) || !have_met(other, it->third)) return "ds_tr_r_unmet_third";
            if (relation_of(by, it->third) != REL_ENEMY && relation_of(it->third, by) != REL_ENEMY) return "ds_tr_r_no_war";
            if (is_vassal(by) || is_vassal(it->third)) return "ds_tr_r_lord";
            for (int q = 0; q < i; q++) if (t->item[q].kind == TI_PEACE_WITH) return "ds_tr_r_one_peace";
            break;
        }
        case TI_MINE:   // by's mine (amount: its tile), worked by its vassal, the other side (ai/mining.c)
            if (it->third || !mr_valid(by, other, it->res, it->amount)) return "ds_tr_r_mine";
            break;
        default: return "ds_tr_r_empty";
        }
    }
    if (war_other && gift && treaty_kind(t) == TK_DECLARATION) return "ds_tr_r_gift_war";   // (a threat may offer something too)
    if (share && !calm && (relation_of(t->from, t->to) == REL_ENEMY || relation_of(t->to, t->from) == REL_ENEMY)) return "ds_tr_r_share_war";
    return NULL;
}

// A SURRENDER (the player 2026-12-15: "i demanded surender and 50% income from the hopeless ais, both refused
// demanding gold"). P2, a tenth as strong as they and its town full of their soldiers, had offered its surrender
// itself 40 s before - and answered "refused, its price: 700 gold"; P4 wanted 5550 three minutes before it gave in.
// Three things were wrong, all of them the answer of one who could as well go on as it is:
//   the strength: asked, an AI wanted four times its own, where one that is beaten gives in by itself from about two
//     times on (diplo.c check_capitulation, capit_need). Now a beaten one - being_beaten, the same test: his army in
//     its town to stay, a tenth of its buildings lost - answers by the same need;
//   the share: weighed as a tribute out of an income that was its to keep. At war with the taker it is worth to it
//     what it can still hope to keep by fighting on: all of it up to the strength it gives in at, above that the less
//     the stronger he is, by the square as armies fight (surrender_keeps: twice that strength, a quarter of it);
//   the answer: no price in gold. It says that it would take a smaller share (or none), or that it fights on
//     (haggle_hint, tr_short_text; the language model is told the same).
// Since 2026-12-23 the strength is both sides' in this war, not the two's alone (diplo.c BESIDE ITS ALLIES).
internal int being_beaten(int ai, int a);   // diplo.c
// how strong player lord is for AI ai's giving in to it: its power against ai's - each with its side in their war
// (diplo.c BESIDE ITS ALLIES; with: as if allied with that one too) -, in times of what it takes; 0: never
internal float surrender_edge(int ai, int lord, int with) {
    double y = 1;
    if (regard_attitude(player_at(ai), ai, lord, "yield", &y) && y <= 0) return 0;
    if (y <= 0) y = 1;   // (no role for lord yet: the strength alone)
    float need = 4 / (float)y, own = capit_need(player_at(ai), ai, lord);
    if (own < need && being_beaten(ai, lord)) need = own;
    return odds_counted(ai, lord, with) / need;
}
internal float surrender_keeps(int ai, int lord) {   // the part of its income ai still hopes to keep from lord, at war with it
    float x = relation_of(ai, lord) == REL_ENEMY || relation_of(lord, ai) == REL_ENEMY ? surrender_edge(ai, lord, 0) : 1;
    return x > 1 ? 1 / (x * x) : 1;
}
// AI ai asked to become lord's vassal - the screen's item, an AI's demand (diplo.c demand_vassalage): the rules'
// points, above 0 yes - lord's strength against its own, four times: 0; times its yield for the role it sees lord
// in (diplo.c capit_need alike), 0: *hard a word's key, at no strength
internal float treaty_vassal_score(int ai, int lord, const char **hard) {
    float x = surrender_edge(ai, lord, 0);
    if (x <= 0) { *hard = "ds_tr_r_yield"; return -1000; }
    return 40 * det_log2f(x);
}
// A THREAT'S WEIGHT (the player 2026-12-13, to the threats not being binding: an AI "answers threats by
// credibility"; 2026-12-14: "yes, go ahead"). Until then the war a threat names counted nothing in the AI's answer -
// "500 gold or else war" was weighed as "500 gold for nothing" and refused. Now it adds, in the score's points,
//   belief x cost x yield:
//   belief: how far the AI takes the threatener at its word - its record of threats refused, (1 + kept) / (2 + kept +
//     empty): none yet 1/2, one kept 2/3, one left empty 1/3; a threat to someone else counts THREAT_HEARD of one to
//     itself (it hears of it);
//   cost: what the war would cost it, by the two's strength: 20 + 20 x log2(the threatener's power / its own), 0 from
//     half its strength down (one who couldn't win it), 60 at most - and 10 more while it is at war with someone no
//     weaker than itself already (a second front). An alliance left: 10 + 10 x log2, 30 at most, 10 more alike (it
//     needs its ally);
//   yield: its personality's attitude.yield_<role> for how it sees the threatener -
//     the share it gives in to such a one at all, 0 for the weak (a capitulation's and a vassalage's row).
// Nothing while it has paid: THREAT_AGAIN_MS after it gave in to a threat of the same player's the next one weighs
// nothing (threat_paid; else every minute's threat would be paid again). Giving in costs the threatener the AI's
// opinion (memory.c
// OP_THREATENED -5 for the threat, OP_GAVE_IN -10), an empty threat -3 and the belief in
// the next. Tests: diplo threat A B (the parts).
#define THREAT_HEARD 0.5f
internal float threat_belief(int from, int ai) {
    float k = 0, n = 0;
    for (int x = 1; x < PLAYER_SLOTS; x++) {
        float w = x == ai ? 1.0f : THREAT_HEARD;
        k += w * (float)g_tr_threat.kept[from][x];
        n += w * (float)(g_tr_threat.kept[from][x] + g_tr_threat.empty[from][x]);
    }
    return (1 + k) / (2 + n);
}
// whether `to` gave in to a threat of from's within THREAT_AGAIN_MS: paid (diplo.c PEACE BROKEN too: an AI's peace
// paid for)
internal int threat_paid(int from, int to, uint32_t now) {
    uint32_t gave = g_tr_made.gave[pslot(from)][pslot(to)];
    return gave && now >= gave && now - gave < THREAT_AGAIN_MS;
}
internal uint32_t threat_gave_in(int by, int to) { return g_tr_made.gave[pslot(to)][pslot(by)]; }
// the weight of from's threat (leave: to leave their alliance, else of war) in AI ai's answer; part (may be NULL):
// belief, cost, yield, paid (1: it gave in to one lately - the weight 0)
internal float threat_weight(int from, int ai, int leave, float *part) {
    ee_player *pl = player_at(ai);
    float b = threat_belief(from, ai), base = leave ? 10 : 20, r = det_log2f(power_of(from) / power_of(ai));
    float c = base + base * r, top = 3 * base;
    c = c < 0 ? 0 : c > top ? top : c;
    int lead = pl ? strongest_enemy(pl, ai) : 0;
    if (c > 0 && lead && lead != from && power_of(lead) >= power_of(ai)) c += 10;
    double y = 1;
    if (!pl || !regard_attitude(pl, ai, from, "yield", &y)) y = 1;   // (no role for it yet: the strength alone)
    if (y < 0) y = 0;
    int paid = threat_paid(from, ai, game_time());
    if (part) part[0] = b, part[1] = c, part[2] = (float)y, part[3] = (float)paid;
    return paid ? 0 : b * c * (float)y;
}
// what AI ai - its giver g or its taker k - makes of g's income share for k set to pct, in the score's points
// (INCOME SHARES: AN AI WEIGHS IT)
internal float share_load(int pct) { return (float)pct * (pct >= 75 ? 2.5f : pct >= 50 ? 1.5f : 1.0f); }
internal float share_score(int ai, int g, int k, int pct) {
    ee_player *pg = player_at(g), *pl = player_at(ai);
    int was = g_tr_share.pct[g][k], income = share_income(g);
    if (!pg || !pl) return 0;
    if (income < SHARE_INCOME_MIN) income = SHARE_INCOME_MIN;
    float point = (float)income * SHARE_MINUTES / 100 / tribute_worth(pl);   // a percent of it, in points
    if (ai == g) return -1.5f * point * (share_load(pct) - share_load(was)) * surrender_keeps(ai, k);
    return (pct > was ? 0.7f : 1.0f) * point * (float)(pct - was) / (1 + player_get_tribute_fee(pg));
}
// AN AI ASKS A SHARE (the player 2026-12-14: no vassal pays by itself, but "make it a common demand from the ai for
// vassalage"; in a threat "a single payment or in more extrem cases the resource share (resource share witout getting
// vassal protection is a very raw deal for the victim)"): the percent of j's income AI ai asks by its personality's
// value key - attitude.demand_share with a demand of vassalage (diplo.c demand_vassalage), attitude.threat_share in
// a threat (AN AI THREATENS), each worked out with j -, down to a SHARE_STEP, no more than j's shares for others
// leave of SHARE_MAX; 0: none, or j gives it that much already
internal int share_fit(int to, int by, double v) {   // v of by's income for player to, as a share can be
    int pct = (int)(v * 100 + 0.5) / SHARE_STEP * SHARE_STEP, room = SHARE_MAX;
    for (int q = 1; q < PLAYER_SLOTS; q++) if (q != to) room -= g_tr_share.pct[by][q];
    if (pct > room) pct = room;
    return pct > g_tr_share.pct[by][to] ? pct : 0;
}
internal int share_asked(int ai, int j, const char *key) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    double v = 0;
    if (!pl || !pj || persona_value(pl, pj, key, &v, NULL, 0) != 1 || v <= 0) return 0;
    return share_fit(ai, j, v);
}
// NO VASSAL FOR NOTHING (the player 2026-12-28: "the ai should need to really like a player to offer protection witout
// resource share, the share should also be on default be part of the surender offer"). Until then whoever would be a vassal
// but not at that price became it without the share: the strongest took one attacked player after the other under its
// protection for nothing, and a vassal's wars end with its lord's peace - in 6 games on the player's save that ended most of
// them. Now the share is part of it: vassal_share, what AI ai asks of j - a demand's and its protection's -, none only of one
// it really likes (its personality's attitude.forgo_share, worked out with j); refused, there is no vassal. And one that
// surrenders offers a share itself: capit_income, what AI ai offers a with its capitulation (attitude.surrender_share).
internal int forgoes_share(int ai, int j) {
    double v = 0;
    return player_at(ai) && player_at(j) && persona_value(player_at(ai), player_at(j), "attitude.forgo_share", &v, NULL, 0) == 1 && v > 0;
}
internal int vassal_share(int ai, int j) { return forgoes_share(ai, j) ? 0 : share_asked(ai, j, "attitude.demand_share"); }
internal int capit_income(int ai, int a) {
    double v = 0;
    if (!player_at(ai) || !player_at(a) || persona_value(player_at(ai), player_at(a), "attitude.surrender_share", &v, NULL, 0) != 1 || v <= 0) return 0;
    return mod_ai(a) && forgoes_share(a, ai) ? 0 : share_fit(a, ai, v);
}
// the share AI ai's standing demand of vassalage asks of human j (the screen's card shows it; offer_accept sets it):
// kept with the demand, read as far as j can still give it
internal void share_ask(int ai, int j, int pct) { g_tr_share.ask[pslot(ai)][pslot(j)] = (uint8_t)pct; }
internal int share_ask_of(int ai, int j) {
    int pct = g_tr_share.ask[pslot(ai)][pslot(j)], room = SHARE_MAX;
    for (int q = 1; q < PLAYER_SLOTS; q++) if (q != ai) room -= g_tr_share.pct[pslot(j)][q];
    return pct > room ? room : pct;
}
// A VASSAL'S FREEDOM (the player 2026-12-20: "do we alredy have a way for a vassal to demand to be set free wanting to
// turn it into a mutual alliance?"; until then it served until it rebelled, its lord turned on it or was out).
// TI_FREE, given by the lord: the other is its vassal no more, the two stay allied (the alliance's time begins anew:
// diplo.c's ten minutes before anyone leaves it), and the share of its income the vassal paid ends - unless the treaty
// sets one itself. Given for nothing it is a gift; asked for by the vassal, or sold, it needs the answer.
// WHAT IT IS WORTH (freedom_score). To the vassal: 15, its pride's 30 at most, and the share it needn't pay any more. To
// its lord: what it loses - 25, its greed's 20 at most, the share - against what holding on risks: x, twice the
// vassal's power over the lord's side's without it: 30 x log2(x), from - 30 to 80 (half as strong as the lord: 0, as strong:
// 30, twice: 60); above x = 1 the share counts by 1 / x^2 as a surrender's (it would end with a rebellion too); and a
// quarter of its opinion of the vassal. So a lord its vassal has outgrown lets it go, one far stronger wants a lot for it.
// ASKED POLITELY by the vassal (no threat in it; the player 2026-12-22, of requests that only worked with one) its
// personality's attitude.let_go comes on top (mod/computer.eeai: its liking of the vassal and how long it has served,
// less the greedier it is). Without a threat's dice: a human vassal can't ask until it works.
// WHEN AN AI ASKS is its personality's (mod/computer.eeai would_ask_freedom: me.demand_freedom, ai/deeds.c): its lord
// is asked (line ask_freedom), or told to free it or face war (line demand_freedom: a threat as any - A THREAT'S WEIGHT,
// THREAT_ANSWER_MS for a human; refused, it rebels at its next minute, freedom_due, unless it bluffed). Not again for
// FREEDOM_AGAIN_MS, twice and four times that once its lord has refused it. A request refused costs the lord the
// vassal's opinion (memory.c OP_REFUSED -8; unanswered for THREAT_ANSWER_MS: gone, -3), freedom given earns it (OP_FREED: 30,
// bought 15, under a threat 10).
// Lines: ask_freedom, demand_freedom, they_grant_freedom, they_refuse_freedom; the lord's grant_freedom, refuse_freedom.
// Tests: diplo freedom V [threat|bluff], treaty offer A B free.
#define FREEDOM_AGAIN_MS 600000u
internal float freedom_score(const struct treaty *t, int ai, int v) {
    int l = g_lord[v], ends = 1;   // ends: the share goes with it
    ee_player *pl = player_at(ai);
    if (!l || !pl) return 0;
    for (int i = 0; i < t->n; i++) if (t->item[i].kind == TI_SHARE && t->item[i].by == v) ends = 0;   // (weighed there)
    float share = ends && g_tr_share.pct[v][l] ? share_score(ai, v, l, 0) : 0;
    if (ai == v) return 15 + 0.3f * (float)trait(pl, T_PRIDE) + share;
    float x = 2 * power_of(v) / side_power(l, v), risk = 30 * det_log2f(x);
    risk = risk < -30 ? -30 : risk > 80 ? 80 : risk;
    double let_go = 0;
    if (t->from != v || treaty_kind(t) == TK_THREAT || persona_value(pl, player_at(v), "attitude.let_go", &let_go, NULL, 0) != 1) let_go = 0;
    return risk - 25 - 0.2f * (float)trait(pl, T_GREED) + share * (x > 1 ? 1 / (x * x) : 1) + g_opinion[ai][v] / 4 + 100 * (float)let_go;
}
// vassal v's lord l said no to its freedom, or nothing (points: what that costs it)
internal void freedom_refused(int v, int l, float points) {
    if (!mod_ai(v)) return;
    if (g_tr_free.refused[v] < 250) g_tr_free.refused[v]++;
    if (points != 0) op_event(OP_REFUSED, v, l, points, 0);   // (memory.c)
}
// the rules' answer of AI ai (one side of the treaty) to it: the sum in the opinion's points (above 0: yes); *hard a
// word's key when no price would do (NULL: the score alone)
internal float treaty_score(const struct treaty *t, int ai, const char **hard) {
    ee_player *pl = player_at(ai);
    int h = ai == t->from ? t->to : t->from;
    uint32_t now = game_time();
    float s = 0;
    int war = relation_of(ai, h) == REL_ENEMY || relation_of(h, ai) == REL_ENEMY, peace = 0, ally = 0, vassal = 0, lead = strongest_enemy(pl, ai);
    *hard = NULL;
    s += trade_points(t, ai, hard);   // its tributes together, each resource by what it is worth to it now (ai/trade.c)
    if (*hard) return -1000;
    s += supply_score(t, ai);
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        int mine = it->by == ai;
        switch (it->kind) {
        case TI_TRIBUTE: break;   // (trade_points, above)
        case TI_PEACE: peace = 1; break;
        case TI_ALLIANCE: ally = 1; break;
        case TI_WAR: {
            int x = it->third, rx = relation_of(ai, x);
            float op = g_opinion[ai][x];
            if (x == ai || x == h) break;   // a threat's war: not part of the deal
            if (mine) {
                if (is_vassal(ai)) { *hard = "ds_tr_r_lord"; return -1000; }
                if (g_lord[ai] == x) { *hard = "ds_tr_r_never"; return -1000; }
                s -= 15 + (op > 0 ? op / 2 : 0);
                if (rx == REL_ALLIED) s -= 20 + (float)trait(pl, T_LOYALTY) / 2;
                if (g_ws.power[x] > g_ws.power[ai] + g_ws.power[h]) s -= 30;
            } else if (rx == REL_ENEMY) s += 10 + (x == lead ? 10 : 0);
            else if (rx == REL_ALLIED) s -= 20 + (op > 0 ? op / 2 : 0);
            else s -= op / 4;
            break;
        }
        case TI_VASSAL:
            vassal = 1;
            if (mine) {
                float v = treaty_vassal_score(ai, h, hard);
                if (*hard) return -1000;
                s += v + protect_need(ai, h);
            }
            break;
        case TI_SHARE: s += share_score(ai, it->by, it->by == t->from ? t->to : t->from, it->amount); break;
        case TI_FREE: s += freedom_score(t, ai, tr_frees(t)); break;
        case TI_MINE: s += mr_points(it, ai, h); break;
        case TI_LEAVE: {   // an alliance left: as a war on a third, milder (no fighting)
            int x = it->third, rx = relation_of(ai, x);
            float op = g_opinion[ai][x];
            if (x == ai || x == h) break;   // a threat's: not part of the deal
            if (mine) s -= 10 + (op > 0 ? op / 2 : 0) + (float)trait(pl, T_LOYALTY) / 5;
            else if (rx == REL_ENEMY) s += 8 + (x == lead ? 8 : 0);
            else if (rx == REL_ALLIED) s -= 10 + (op > 0 ? op / 4 : 0);
            else s -= op / 8;
            break;
        }
        }
    }
    const struct treaty_item *with = mediated(t);
    if (with) {   // a peace with one who is not in it (ai/mediate.c)
        int x = with->third;
        float op = g_opinion[ai][x];
        if (with->by == ai) {
            if (block_veto(ai, x, now, NULL)) { *hard = "ds_tr_r_block"; return -1000; }
            float p = peace_score(pl, ai, x, now);
            double asks = 0;
            if (p <= -1000) { *hard = "ds_tr_r_soon"; return -1000; }
            if (persona_value(pl, player_at(h), "attitude.mediate", &asks, NULL, 0) != 1) asks = 0;
            s += p + peace_quiet(pl, ai, x, now) + (float)(asks * 100);
        } else if (relation_of(ai, x) == REL_ENEMY) s -= 8 + (x == lead ? 8 : 0);
        else if (relation_of(ai, x) == REL_ALLIED) s += 10 + (op > 0 ? op / 4 : 0);
        else s += op / 8;
    }
    // peace or an alliance beside a vassalage: nothing more - the vassalage ends the war and allies the two itself, its
    // points (treaty_vassal_score: at war a surrender's) weigh that already (the player 2026-12-23: the peace he added
    // to one was redundant)
    if (vassal) peace = ally = 0;
    if (ai == t->to && treaty_kind(t) == TK_THREAT) s += threat_weight(t->from, ai, tr_against_kind(t) == TI_LEAVE, NULL);
    if (peace || ally) {
        if (is_vassal(ai)) { *hard = "ds_tr_r_lord"; return -1000; }
        int own = 0;
        if (block_veto(ai, h, now, &own)) { *hard = "ds_tr_r_block"; return -1000; }
        float p = war ? peace_score(pl, ai, h, now) : 0;
        if (p <= -1000) { *hard = "ds_tr_r_soon"; return -1000; }
        if (war && !ally) p += peace_quiet(pl, ai, h, now);   // (a war nobody fights: ai/quiet.c)
        if (ally) {
            if (!war) p = (g_opinion[ai][h] - 20) / 2;
            p -= 15;
            if (lead && lead != h && relation_of(h, lead) == REL_ENEMY) p += 15;
        }
        s += p;
    }
    return s - haggle_weight(t, ai, s);
}

// a stance pair set by a treaty: both ways, with diplo.c's bookkeeping as make_peace's (no war pending, no peace offer
// to decide) - the alliance's start for the betrayal's two minutes, none for peace (a neutral's war is no betrayal)
internal void tr_relation(int a, int b, int rel, uint32_t now) {
    relation_pair(a, b, rel);
    g_war_since[a][b] = g_war_since[b][a] = 0;
    g_ally_since[a][b] = g_ally_since[b][a] = rel == REL_ALLIED ? (now ? now : 1) : 0;
    g_peace_due[a][b] = g_peace_due[b][a] = 0;
    g_peace_refused[a][b] = g_peace_refused[b][a] = 0;
    g_diplo_due[a][b] = g_diplo_due[b][a] = 0;
    g_offer_t[a][b] = g_offer_t[b][a] = 0;
    g_diplo_prev[a][b] = g_diplo_prev[b][a] = 0;   // (the tick's look: the other's stance, now not at war)
}
// AN ALLIANCE LEFT (every PC): player a leaves its alliance with b - the two neutral, no answer; b (an AI) thinks worse
// of a (memory.c OP_LEFT_ALLIANCE). No betrayal: that is a war out of an alliance (diplo.c
// reputation_pass). A threat of b's to leave a still open: b was left first, its threat neither kept nor empty
internal void tr_leave(int a, int b) {
    ee_player *pa = player_at(a), *pb = player_at(b);
    if (TEAMS_LOCKED || a == b || !pa || !pb || is_out(pa) || is_out(pb)) return;
    if (relation_of(a, b) != REL_ALLIED || relation_of(b, a) != REL_ALLIED || g_lord[a] == b || g_lord[b] == a) return;
    tr_relation(a, b, REL_NEUTRAL, game_time());
    if (mod_ai(b)) op_event(OP_LEFT_ALLIANCE, b, a, -15, 0);
    g_tr_threat.until[b][a] = 0;
    char line[200];
    snprintf(line, sizeof line, "%s %s", player_name(pa), word("ds_leaves_alliance"));
    talk_note_for(a, b, line);
    if (g_log) fprintf(g_log, "# treaty: P%d leaves its alliance with P%d at %.1f min\n", a, b, game_time() / 60000.0);
}
// an accepted treaty carried out (every PC, the simulation's thread): stances first, then the tributes
internal void treaty_carry_out(const struct treaty *t) {
    uint32_t now = game_time();
    int ally = 0, peace = 0, vassal = 0, lord = 0, vpaid[7] = { 0 };
    for (int i = 0; i < t->n; i++) ally |= t->item[i].kind == TI_ALLIANCE, peace |= t->item[i].kind == TI_PEACE;
    if (ally || peace) tr_relation(t->from, t->to, ally ? REL_ALLIED : REL_NEUTRAL, now);
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        int other = it->by == t->from ? t->to : t->from;
        switch (it->kind) {
        case TI_WAR:
            if (tr_war_on_other(t, it)) break;   // a threat's: not part of the deal (a declaration's: treaty_given)
            if (mod_ai(it->by)) declare_war(it->by, it->third, now);   // diplo.c's: its bookkeeping, its line
            else relation_war(it->by, it->third);
            break;
        case TI_LEAVE:
            if (!tr_leave_on_other(t, it)) tr_leave(it->by, it->third);   // (a threat's: not part of the deal; a declaration's: treaty_given)
            break;
        case TI_VASSAL: {
            int paid[7] = { 0 };   // what the vassal gives with it in this treaty (diplo.c THE SPOILS)
            for (int q = 0; q < t->n; q++)
                if (t->item[q].kind == TI_TRIBUTE && t->item[q].by == it->by) paid[t->item[q].res & 7] += t->item[q].amount;
            tr_relation(it->by, other, REL_ALLIED, now);
            vassal_make(it->by, other, now);
            vassal = it->by, lord = other;
            memcpy(vpaid, paid, sizeof vpaid);
            break;
        }
        case TI_TRIBUTE:
            if (mediate_from(t, it)) break;   // (its giver's treaty pays it: ai/mediate.c WHO PAYS)
            if (it->third) other = it->third;
            tr_pay(it->by, other, it->res, it->amount);
            if (mod_ai(other)) lc_deal(other, it->by, it->res);   // (a claim on a mine of theirs rests: ai/landclaim.c)
            break;
        case TI_SHARE: share_set(it->by, other, it->amount); os_atomic_inc(&g_tr_pend_seq); break;
        case TI_MINE: mr_grant(it->by, other, it->res, it->amount); break;
        case TI_FREE: {   // A VASSAL'S FREEDOM: allied on, as equals
            int paid = 0, share = g_tr_share.pct[other][it->by];
            for (int q = 0; q < t->n; q++) {
                paid |= t->item[q].by == other && (t->item[q].kind == TI_TRIBUTE || t->item[q].kind == TI_SHARE);
                if (t->item[q].kind == TI_SHARE && t->item[q].by == other) share = 0;   // (it sets its own)
            }
            g_lord[other] = 0;
            g_lord_since[other] = 0;
            g_tr_free.asked[other] = 0, g_tr_free.refused[other] = 0;
            tr_relation(it->by, other, REL_ALLIED, now);
            if (share) share_set(other, it->by, 0);
            os_atomic_inc(&g_tr_pend_seq);
            if (mod_ai(other)) op_event(OP_FREED, other, it->by, treaty_kind(t) == TK_THREAT ? 10 : paid ? 15 : 30, 0);
            if (treaty_kind(t) != TK_THREAT) ideology_deed(DEED_FREES_VASSAL, it->by, other);
            if (g_log) fprintf(g_log, "# treaty: P%d sets its vassal P%d free at %.1f min%s - allied on, power %.0f vs its vassal's %.0f\n", it->by, other,
                               now / 60000.0, treaty_kind(t) == TK_THREAT ? " under its threat" : paid ? ", paid for it" : "", power_of(it->by), power_of(other));
            break;
        }
        }
    }
    if (vassal) spoils_taken(lord, vassal, vpaid, NULL);   // (after the tributes: the lord's allies that fought it too)
    if (treaty_kind(t) == TK_THREAT) g_tr_made.gave[t->from][t->to] = now ? now : 1;   // given in to: paid (A THREAT'S WEIGHT)
    for (int s = 0; s < 2 && treaty_kind(t) == TK_PROPOSAL && !supply_asked(t); s++) {   // a deal made: goodwill (not under a threat)
        int a = s ? t->to : t->from, b = s ? t->from : t->to;
        if (mod_ai(a)) op_event(OP_DEAL, a, b, 5, 0);
    }
    int gives[2] = { 0, 0 };   // resources both ways: a trade, for the others to see (ai/ideology.c)
    for (int i = 0; i < t->n; i++) if (t->item[i].kind == TI_TRIBUTE && !t->item[i].third) gives[t->item[i].by == t->to] = 1;
    if (gives[0] && gives[1] && treaty_kind(t) == TK_PROPOSAL) ideology_deed(DEED_TRADES, t->from, t->to), ideology_deed(DEED_TRADES, t->to, t->from);
}

// A WAR DECLARED (a declaration, every PC): one-sided, no answer - at war both ways, begun by a (game/neutral.c; one
// way in a scenario, as the game's own stance); diplo.c's diplo_tick sees an AI attacked as ever, an AI's declaration
// its own bookkeeping
internal void tr_declare(int a, int b) {
    if (TEAMS_LOCKED || a == b || is_out(player_at(a)) || is_out(player_at(b)) || relation_of(a, b) == REL_ENEMY) return;
    if (!have_met(a, b)) {   // FIRST CONTACT (ai/contact.c): no war declared on a stranger (the game's own screen lists everyone)
        if (g_log) fprintf(g_log, "# treaty: P%d declares war on P%d - the two have not met: nothing\n", a, b);
        return;
    }
    if (mod_ai(a)) declare_war(a, b, game_time());
    else if (g_rel_two_sided) relation_war(a, b);
    else relation_set(a, b, REL_ENEMY);
    char line[200];
    snprintf(line, sizeof line, "%s %s", player_name(player_at(a)), word("ds_declares_war"));
    talk_note_for(a, b, line);
    if (g_log) fprintf(g_log, "# treaty: P%d declares war on P%d at %.1f min\n", a, b, game_time() / 60000.0);
}
// A GIFT OR A DECLARATION (every PC): nothing of the other's in it - carried out at once, no answer (a declaration: of
// war, or the alliance left). A gift's tributes
// reach an AI as the game's own tribute does (diplo_tribute: its opinion, its thanks)
internal void treaty_given(const struct treaty *t, int kind, const char *what) {
    int amount[7] = { 0 };
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        if (tr_war_on_other(t, it)) tr_declare(t->from, t->to);
        else if (tr_leave_on_other(t, it)) tr_leave(t->from, t->to);
        else if (it->kind == TI_TRIBUTE) amount[it->res & 7] += it->amount;
    }
    treaty_carry_out(t);
    diplo_tribute(player_at(t->to), player_at(t->from), amount);
    if (kind == TK_GIFT) ideology_gift(t->from, t->to, amount);
    if (tr_frees(t) == t->to && mod_ai(t->to)) persona_say(player_at(t->to), L_THEY_GRANT_FREEDOM, player_at(t->from), NULL);
    g_tr_n[1]++;
    if (kind == TK_GIFT) {
        char line[800];
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_gift"), what);
        talk_note_for(t->from, t->to, line);
    }
    int leave = tr_against_kind(t) == TI_LEAVE;
    os_strcpyn(g_tr_answer[t->from][t->to].text, word(kind == TK_GIFT ? "ds_tr_given" : leave ? "ds_tr_left" : "ds_tr_declared"),
               sizeof g_tr_answer[t->from][t->to].text);
    g_tr_answer[t->from][t->to].accepted = 1;
    os_atomic_inc(&g_tr_answer[t->from][t->to].seq);
    if (g_log) fprintf(g_log, "# treaty: P%d to P%d at %.1f min: %s - %s at once\n", t->from, t->to, game_time() / 60000.0, what,
                       kind == TK_GIFT ? "a gift" : leave ? "the alliance left" : "a declaration");
}
// a threat refused (every PC): the time to declare the war (to leave the alliance) begins
internal void threat_refused(const struct treaty *t) {
    if (treaty_kind(t) != TK_THREAT) return;
    g_tr_threat.until[t->from][t->to] = game_time() + THREAT_MS;
    g_tr_threat.leave[t->from][t->to] = (uint8_t)(tr_against_kind(t) == TI_LEAVE);
    if (g_log) fprintf(g_log, "# treaty: P%d's threat to P%d refused at %.1f min - %d s to %s\n", t->from, t->to,
                       game_time() / 60000.0, THREAT_MS / 1000, g_tr_threat.leave[t->from][t->to] ? "leave the alliance" : "declare the war");
}
// the threats refused (diplo_safe_point: every PC, by game time): kept when the two are at war (the threatener began it
// - the other beginning it ends it, neither) or, a threat to leave, no longer allied (the other leaving first ends it
// too: tr_leave), empty when the time ran out; a line for those at this PC
internal void treaty_threats(void) {
    uint32_t now = game_time();
    for (int h = 1; h < PLAYER_SLOTS; h++)   // an AI's threat a human left unanswered for THREAT_ANSWER_MS: refused (AN AI THREATENS)
        for (int p = 1; p < PLAYER_SLOTS; p++) {
            if (!g_tr_pend[h][p].at || now - g_tr_pend[h][p].at < THREAT_ANSWER_MS || !mod_ai(p)) continue;
            struct treaty pend = g_tr_pend[h][p].t;
            if (treaty_kind(&pend) != TK_THREAT) {   // its vassal's request for its freedom: gone, and refused all the same
                if (tr_frees(&pend) != p || haggle_countered(h, p)) continue;
                g_tr_pend[h][p].at = 0;
                os_atomic_inc(&g_tr_pend_seq);
                g_tr_n[2]++;
                freedom_refused(p, h, -3);
                talk_note_for(p, h, word("ds_free_unanswered"));
                if (g_log) fprintf(g_log, "# treaty: P%d's request for its freedom to P%d unanswered for %d s at %.1f min - gone\n", p, h, THREAT_ANSWER_MS / 1000, now / 60000.0);
                continue;
            }
            g_tr_pend[h][p].at = 0;
            os_atomic_inc(&g_tr_pend_seq);
            g_tr_n[2]++;
            talk_note_for(p, h, word("ds_threat_unanswered"));
            if (g_log) fprintf(g_log, "# treaty: P%d's threat to P%d unanswered for %d s at %.1f min - refused\n", p, h, THREAT_ANSWER_MS / 1000, now / 60000.0);
            threat_refused(&pend);
        }
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = 1; b < PLAYER_SLOTS; b++) {
            if (!g_tr_threat.until[a][b]) continue;
            ee_player *pa = player_at(a), *pb = player_at(b);
            int war = relation_of(a, b) == REL_ENEMY, kept = war && (!g_rel_two_sided || war_begun_by(a, b));
            if (g_tr_threat.leave[a][b] && !war && relation_of(a, b) != REL_ALLIED) kept = 1;   // (left: neutral)
            if (!pa || !pb || is_out(pa) || is_out(pb) || (war && !kept)) { g_tr_threat.until[a][b] = 0; continue; }
            if (kept) {
                g_tr_threat.until[a][b] = 0;
                if (g_tr_threat.kept[a][b] < 60000) g_tr_threat.kept[a][b]++;
                if (g_log) fprintf(g_log, "# treaty: P%d kept its threat to P%d at %.1f min (kept %d, empty %d)\n", a, b, now / 60000.0,
                                   g_tr_threat.kept[a][b], g_tr_threat.empty[a][b]);
                continue;
            }
            if (now < g_tr_threat.until[a][b]) continue;
            g_tr_threat.until[a][b] = 0;
            if (g_tr_threat.empty[a][b] < 60000) g_tr_threat.empty[a][b]++;
            if (mod_ai(b)) op_event(OP_EMPTY_THREAT, b, a, -3, 0);   // (memory.c)
            char line[200];
            snprintf(line, sizeof line, "%s %s", player_name(pa), word("ds_threat_empty"));
            talk_note_for(a, b, line);
            if (g_log) fprintf(g_log, "# treaty: P%d's threat to P%d empty at %.1f min (kept %d, empty %d)%s\n", a, b, now / 60000.0,
                               g_tr_threat.kept[a][b], g_tr_threat.empty[a][b], mod_ai(a) && g_tr_made.bluff[a][b] ? " - its bluff" : "");
        }
}


// the tribute that would tip a refusal by the score alone: the points missing (and one more) in the resource the
// proposer can pay of which the least does it - what the AI is short of is worth more to it (ai/trade.c; gold when
// alike) -, else the one the proposer has most of; rounded up to 50, and raised until the rules say yes (what the
// treaty itself moves of that resource changes what more of it is worth)
internal int tr_price(const struct treaty *t, float s, ee_player *pf, ee_player *pt, int *res) {
    static const int k_order[5] = { 5, 6, 2, 3, 4 };
    float value = (1.0f - s) * tribute_worth(pt);
    int best = 0, most = 5;
    for (int q = 0; q < 5; q++) {
        int r = k_order[q], a = (trade_amount_worth(pt, t->to, r, value) + 49) / 50 * 50;
        if (player_get_stock(pf, r) > player_get_stock(pf, most)) most = r;
        if (tr_cost(pf, a) <= player_get_stock(pf, r) && (!best || a < best)) best = a, *res = r;
    }
    if (!best) *res = most, best = (trade_amount_worth(pt, t->to, most, value) + 49) / 50 * 50;
    if (t->n < TREATY_ITEMS) {
        struct treaty c = *t;
        struct treaty_item *it = &c.item[c.n++];
        const char *hard = NULL;
        memset(it, 0, sizeof *it);
        it->kind = TI_TRIBUTE, it->by = t->from, it->res = (uint8_t)*res, it->amount = best;
        for (int k = 0; k < 40 && treaty_score(&c, t->to, &hard) <= 0 && !hard; k++) it->amount += 50;
        best = it->amount;
    }
    return best;
}

// t a surrender asked of the AI: its vassalage, the two at war, nothing offered for it (A SURRENDER)
internal int surrender_asked(const struct treaty *t) {
    int vassal = 0, gift = 0;
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        vassal |= it->kind == TI_VASSAL && it->by == t->to;
        gift |= (it->kind == TI_TRIBUTE || it->kind == TI_SHARE) && it->by == t->from;
    }
    return vassal && !gift && (relation_of(t->from, t->to) == REL_ENEMY || relation_of(t->to, t->from) == REL_ENEMY);
}
// the largest share of its income under the one t asks at which the AI would give in (-1: none, it fights on)
internal int surrender_share(const struct treaty *t) {
    struct treaty c = *t;
    for (int i = 0; i < c.n; i++) {
        if (c.item[i].kind != TI_SHARE || c.item[i].by != c.to) continue;
        while (c.item[i].amount > 0) {
            const char *hard = NULL;
            c.item[i].amount = c.item[i].amount > SHARE_STEP ? c.item[i].amount - SHARE_STEP : 0;
            if (treaty_score(&c, t->to, &hard) > 0 && !hard) return c.item[i].amount;
        }
    }
    return -1;
}
// a refusal by the score alone in numbers ([general] diplomacy_numbers): the tribute that would tip it (*price of
// *res) - but a surrender asked of the AI has no price: the income share it would give in at, or that it fights on
// (*price 0)
internal void tr_short_text(const struct treaty *t, float s, ee_player *pf, ee_player *pt, char *out, int cap, int *price, int *res) {
    *price = 0, *res = 5;
    if (!surrender_asked(t)) {
        *price = tr_price(t, s, pf, pt, res);
        snprintf(out, (size_t)cap, "%s: %d %s", word("ds_tr_price"), *price, word(k_tr_res[*res]));
        return;
    }
    int share = surrender_share(t);
    if (share >= 0) snprintf(out, (size_t)cap, "%s %d%%", word("ds_tr_yields_at"), share);
    else snprintf(out, (size_t)cap, "%s", word("ds_tr_fights_on"));
}

// a human's answer (every PC): t.from the human, t.to the proposer - to its proposal (the items as he saw them) or to
// an AI's standing offer
internal void treaty_answer_seen(const struct treaty *t) {
    int h = t->from, p = t->to;
    ee_player *ph = player_at(h), *pp = player_at(p);
    uint32_t now = game_time();
    char what[600], line[800];
    if (t->op == TR_OFFER_ACCEPT || t->op == TR_OFFER_REJECT) {
        if (!g_offer_t[p][h] || !mod_ai(p)) {
            if (g_log) fprintf(g_log, "# treaty: P%d answers P%d's offer - none stands\n", h, p);
            return;
        }
        int capit = g_offer_kind[p][h] == 1, demand = g_offer_kind[p][h] == 3, protect = g_offer_kind[p][h] == 5;
        if (g_offer_kind[p][h] == 6 && t->op == TR_OFFER_REJECT) {   // peace with its vassal: no - war with it too (ai/vassals.c)
            g_offer_t[p][h] = 0;
            truce_answer(h, p, g_offer_vs[p][h], 0, now);
            os_atomic_inc(&g_tr_pend_seq);
            return;
        }
        const char *what_offer = capit ? "capitulation" : demand ? "demand" : protect ? "protection" : "offer";
        if (t->op == TR_OFFER_ACCEPT) {
            offer_accept(p, h, now);
            if (g_log) fprintf(g_log, "# treaty: P%d accepts P%d's %s at %.1f min\n", h, p, what_offer, now / 60000.0);
        } else {
            g_offer_t[p][h] = 0;
            if (capit) memset(g_promise[p], 0, sizeof g_promise[p]);
            else if (!demand) g_offer_ignored[p][h]++;   // (the next offer later, as for one left unanswered; a demand: diplo.c DEMAND_MS)
            if (!protect) {   // (its protection refused costs nothing: ai/quiet.c)
                hist_refused(h, p);
                op_event(OP_REFUSED, p, h, -3, 0);
            }
            snprintf(line, sizeof line, "%s", word("ds_tr_rejected"));
            talk_note_for(h, p, line);
            if (g_log) fprintf(g_log, "# treaty: P%d rejects P%d's %s at %.1f min\n", h, p, what_offer, now / 60000.0);
        }
        os_atomic_inc(&g_tr_pend_seq);
        return;
    }
    struct treaty pend = g_tr_pend[h][p].t;
    int stands = g_tr_pend[h][p].at && pend.n == t->n && !memcmp(pend.item, t->item, sizeof *t->item * t->n);
    if (!stands) {
        if (g_log) fprintf(g_log, "# treaty: P%d answers P%d's proposal - it no longer stands as shown\n", h, p);
        return;
    }
    int counter = haggle_countered(h, p);   // its answer to an offer of his (ai/haggle.c): not taking it costs nothing
    g_tr_pend[h][p].at = 0;
    haggle_off(h, p);
    os_atomic_inc(&g_tr_pend_seq);
    int supplies = supply_asked(&pend), rights = mr_asked(&pend);
    if (mod_ai(p) && !counter && !supplies && tr_only_tributes(&pend)) trade_answered(p, h, t->op != TR_REJECT);
    treaty_text(&pend, what, sizeof what);
    char ev[900];
    if (mod_ai(p) && h == own_player()) {   // the AI's memory of its exchange with him (the language model)
        tsub(ev, sizeof ev, t->op == TR_REJECT ? "ev_treaty_they_rejected" : "ev_treaty_they_accepted", pp, ph, "treaty", what, NULL);
        llm_happened(p, "%s", ev);
    }
    if (t->op == TR_REJECT) {
        g_tr_n[2]++;
        threat_refused(&pend);
        tr_answer(p, h, word("ds_tr_refused"), 0, 0);
        for (int i = 0; i < pend.n; i++)
            if (!counter && (pend.item[i].kind == TI_PEACE || pend.item[i].kind == TI_ALLIANCE)) { hist_refused(h, p); break; }
        if (mod_ai(p) && !counter && tr_frees(&pend) == p) {   // its freedom (a threat's: it rebels, freedom_due)
            int threat = treaty_kind(&pend) == TK_THREAT;
            freedom_refused(p, h, threat ? -3 : -8);
            if (!threat) persona_say(pp, L_THEY_REFUSE_FREEDOM, ph, NULL);
        } else if (mod_ai(p) && !counter && supplies) {
            supply_refused(&pend, -5);
            persona_say(pp, L_THEY_REFUSE_SUPPLIES, ph, NULL);
        } else if (mod_ai(p) && !counter && rights) {
            mr_refused(&pend, -3);
            persona_say(pp, L_THEY_REFUSE_MINE, ph, NULL);
        } else if (mod_ai(p) && !counter && !tr_only_tributes(&pend) && !mediate_sold(&pend, h)) op_event(OP_REFUSED, p, h, -3, 0);   // (a trade refused costs nothing: ai/trade.c)
        if (g_log) fprintf(g_log, "# treaty: P%d rejects P%d's at %.1f min: %s\n", h, p, now / 60000.0, what);
        return;
    }
    const char *bad = treaty_check(&pend);
    if (bad || !ph || !pp) {
        g_tr_n[3]++;
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_impossible"), word(bad ? bad : "ds_tr_r_player"));
        tr_answer(p, h, line, 0, 0);
        if (g_log) fprintf(g_log, "# treaty: P%d accepts P%d's at %.1f min: %s - not possible any more (%s)\n", h, p, now / 60000.0, what, bad ? bad : "out");
        return;
    }
    g_tr_n[1]++;
    if (mod_ai(p)) haggle_clear(p, h);
    if (g_log && mediated(&pend)) fprintf(g_log, "# treaty: P%d accepts P%d's at %.1f min: %s\n", h, p, now / 60000.0, what);
    if (mediated(&pend)) { mediate_agreed(&pend, 0); return; }   // (held for the third's answer)
    treaty_carry_out(&pend);
    snprintf(line, sizeof line, "%s: %s", word("ds_tr_accepted"), what);
    tr_answer(p, h, line, 1, 0);
    if (mod_ai(p) && tr_frees(&pend) == p) persona_say(pp, L_THEY_GRANT_FREEDOM, ph, NULL);
    if (supplies) supply_sent(&pend);   // (its thanks)
    if (mod_ai(p) && rights) persona_say(pp, L_THEY_GRANT_MINE, ph, NULL);
    if (g_log) fprintf(g_log, "# treaty: P%d accepts P%d's at %.1f min: %s\n", h, p, now / 60000.0, what);
}

// an AI's line to its answer (tr_decided's cases): 0 none; *third: the other side of a peace between others
internal int tr_line(const struct treaty *t, int yes, int step, const struct treaty *counter, enum line_kind *k, ee_player **third) {
    int ally = 0, peace = 0, vassal = 0, freed = tr_frees(t), threat = treaty_kind(t) == TK_THREAT;   // vassal: the asked AI becomes the proposer's; freed: the vassal set free in it
    const struct treaty_item *with = mediated(t);
    for (int i = 0; i < t->n; i++) ally |= t->item[i].kind == TI_ALLIANCE, peace |= t->item[i].kind == TI_PEACE;
    for (int i = 0; i < t->n; i++) vassal |= t->item[i].kind == TI_VASSAL && t->item[i].by == t->to;
    if (vassal) ally = peace = 0;   // (beside a vassalage they are part of it: treaty_score)
    *third = NULL;
    if (yes) {
        if (with) {   // (mediate_agreed says it)
            if (threat) *k = L_GIVE_IN_TO_THREAT;
            else if (with->by == t->to) *k = L_ACCEPT_MEDIATION, *third = player_at(with->third);
            else return 0;
        } else if (ally) *k = L_ACCEPT_ALLIANCE;
        else if (peace) *k = L_ACCEPT_PEACE;
        else if (vassal) *k = L_ACCEPT_VASSALAGE;
        else if (freed) *k = freed == t->to ? L_THEY_GRANT_FREEDOM : L_GRANT_FREEDOM;
        else if (threat) *k = L_GIVE_IN_TO_THREAT;
        else if (supply_asked(t)) *k = L_SEND_SUPPLIES;
        else return 0;
        return 1;
    }
    int human = !mod_ai(t->from) && step && !threat;
    if (human && counter && counter->n) *k = L_COUNTER_OFFER;
    else if (human && haggle_tired(t->to, t->from)) *k = L_REFUSE_DEAL_TIRED;
    else if (with && with->by == t->to && !threat) *k = L_REFUSE_MEDIATION, *third = player_at(with->third);
    else if (ally || peace) *k = ally ? L_REFUSE_ALLIANCE : L_REFUSE_PEACE;
    else if (freed == t->from) *k = L_REFUSE_FREEDOM;
    else if (threat) *k = L_DEFY_THREAT;
    else if (supply_asked(t)) *k = L_REFUSE_SUPPLIES;
    else if (human && vassal) *k = L_REFUSE_VASSALAGE;
    else if (human) *k = step >= 4 ? L_REFUSE_DEAL_INSULTED : L_REFUSE_DEAL_LOW;
    else return 0;
    return 1;
}
// an AI's answer carried out (yes: accepted; words: the language model's are its answer, else its personality's line);
// refused: step how far off it was (ai/haggle.c HG_*, 0: not for its worth), counter its own offer (NULL, n 0: none)
internal void tr_decided(const struct treaty *t, int yes, int words, const char *refusal, const char *what, int step, const struct treaty *counter) {
    ee_player *pf = player_at(t->from), *pt = player_at(t->to);
    char line[800];
    ee_player *third;
    enum line_kind k;
    if (yes) {
        g_tr_n[1]++;
        if (mediated(t)) { mediate_agreed(t, words); return; }   // (held for the third's answer)
        treaty_carry_out(t);
        haggle_clear(t->to, t->from);
        if (treaty_kind(t) == TK_THREAT && mod_ai(t->to)) op_event(OP_GAVE_IN, t->to, t->from, -10, 0);   // (memory.c)
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_accepted"), what);
        tr_answer(t->from, t->to, line, 1, 0);
        if (!words && tr_line(t, 1, step, counter, &k, &third)) persona_say(pt, k, pf, third);
        if (supply_asked(t)) supply_sent(t);
        return;
    }
    g_tr_n[2]++;
    threat_refused(t);
    tr_answer(t->from, t->to, refusal, 0, 0);
    int threat = treaty_kind(t) == TK_THREAT, asked = 0, own = !mod_ai(t->from) && step && !threat && counter && counter->n;
    if (tr_frees(t) == t->from) freedom_refused(t->from, t->to, threat ? -3 : -8);
    if (supply_asked(t)) supply_refused(t, -5);
    if (!words && tr_line(t, 0, step, counter, &k, &third)) persona_say(pt, k, pf, third);
    for (int i = 0; i < t->n; i++) asked |= t->item[i].kind == TI_ALLIANCE || t->item[i].kind == TI_PEACE;
    if (asked) hist_refused(t->to, t->from);
    if (own) haggle_send(counter);
}
// a proposal of the local player's an AI's rules have decided, its words being written (voice/say.h A DEED WAITS FOR ITS
// WORDS): the answer goes out with them - the screen says "considers it" until then, as while a model decides
internal struct tr_said { struct treaty t, counter; int on, yes, step; char line[800], what[600]; } g_tr_said[PLAYER_SLOTS];
internal void tr_answer_again(ee_player *pl, const int *arg, uint32_t now) {
    struct tr_said *s = &g_tr_said[pslot(player_get_index(pl))];
    (void)arg;
    if (!s->on) return;
    s->on = 0;
    const char *bad = s->yes ? treaty_check(&s->t) : NULL;
    if (bad) {   // (things change in seconds)
        char line[800];
        g_tr_n[3]++;
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_impossible"), word(bad));
        tr_answer(s->t.from, s->t.to, line, 0, 0);
    } else tr_decided(&s->t, s->yes, 0, s->line, s->what, s->step, &s->counter);
    if (g_log) fprintf(g_log, "# treaty: P%d's answer to P%d goes out at %.1f min, its words written: %s - %s\n", s->t.to, s->t.from, now / 60000.0, s->what,
                       bad ? bad : s->yes ? "accepted" : "refused");
}
// the rules' answer to a proposal to an AI (every PC alike)
internal void treaty_rules_answer(const struct treaty *t, const char *what) {
    const char *hard = NULL;
    float s = treaty_score(t, t->to, &hard);
    char line[800] = "";
    struct treaty counter;
    int step = 0;
    counter.n = 0;
    if (hard) snprintf(line, sizeof line, "%s: %s", word("ds_tr_refused"), word(hard));
    else if (s <= 0) {
        char why[300];
        int res, price;
        float miss;
        step = haggle_grade(t, s, &miss);
        haggle_refused(t);
        haggle_why(t, s, why, sizeof why, &price, &res);
        snprintf(line, sizeof line, "%s (%s)", word("ds_tr_refused"), why);
        haggle_counter(t, s, &counter);
    }
    char thr[160] = "";
    if (treaty_kind(t) == TK_THREAT) {   // (before it is carried out: giving in is "paid")
        float part[4], w = threat_weight(t->from, t->to, tr_against_kind(t) == TI_LEAVE, part);
        snprintf(thr, sizeof thr, " (the threat in it %.1f: believed %.0f%%, its cost %.0f, yield %.0f%%%s)", w, part[0] * 100, part[1],
                 part[2] * 100, part[3] != 0 ? " - it has paid lately: nothing" : "");
    }
    int words = 0, waits = 0;
    enum line_kind k;
    ee_player *third;
    if (say_may_wait(t->to, t->from) && tr_line(t, s > 0, step, &counter, &k, &third)) {
        struct tr_said *w = &g_tr_said[t->to];
        w->t = *t, w->counter = counter, w->on = 1, w->yes = s > 0, w->step = step;
        os_strcpyn(w->line, line, sizeof w->line);
        os_strcpyn(w->what, what, sizeof w->what);
        waits = say_first(player_at(t->to), k, player_at(t->from), third, tr_answer_again, 0, 0, 0);
        if (waits) tr_status(t->from, t->to, word("ds_tr_thinking"));
        else w->on = 0, words = 1;   // (said, or its chance says nothing)
    }
    if (!waits) tr_decided(t, s > 0, words, line, what, step, &counter);
    if (g_log) fprintf(g_log, "# treaty: P%d to P%d at %.1f min: %s - score %.1f%s%s%s: %s%s\n", t->from, t->to, game_time() / 60000.0, what, s,
                       thr, hard ? ", " : "", hard ? hard : "", s > 0 ? "accepted" : "refused", waits ? " - as its words are written" : "");
}
// the local player's proposal to AI t->to put to its language model (llm_treaty), the rules' verdict as advice: 1 it
// decides (g_tr_llm[t->to] waits for its answer), 0 the rules decide - no model deciding, or a refusal the rules call
// hard while the model is bound by them
internal int treaty_to_model(const struct treaty *t, const char *what) {
    ee_player *pf = player_at(t->from), *pt = player_at(t->to);
    const char *hard = NULL;
    float s = treaty_score(t, t->to, &hard);
    char verdict[900];
    struct treaty counter;
    counter.n = 0;
    if (hard && !llm_unbound()) return 0;
    if (hard) tsub(verdict, sizeof verdict, "treaty_never", pt, pf, "reason", word(hard), NULL);
    else if (s > 0) tsub(verdict, sizeof verdict, "treaty_good", pt, pf, NULL);
    else {
        char why[300], own[600];   // (no number: it would say it - but its own offer's, which goes out with its answer)
        haggle_hint(t, s, why, sizeof why);
        int n = tsub(verdict, sizeof verdict, "treaty_low", pt, pf, "hint", why, NULL);
        if (haggle_counter(t, s, &counter) && n > 0 && n < (int)sizeof verdict - 2) {
            treaty_text(&counter, own, sizeof own);
            verdict[n++] = ' ', verdict[n] = 0;
            tsub(verdict + n, (int)sizeof verdict - n, "treaty_counter", pt, pf, "offer", own, NULL);
        }
    }
    if (!llm_treaty(t->to, t->from, what, verdict)) return 0;
    g_tr_llm[t->to].t = *t;
    g_tr_llm[t->to].counter = counter;
    g_tr_llm[t->to].at = game_time() ? game_time() : 1;
    tr_status(t->from, t->to, word("ds_tr_thinking"));
    if (g_log) fprintf(g_log, "# treaty: P%d to P%d at %.1f min: %s - put to the model (score %.1f%s%s)\n", t->from, t->to,
                       game_time() / 60000.0, what, s, hard ? ", " : "", hard ? hard : "");
    return 1;
}
// the language model's answer for AI ai (voice/llm.c, the game's thread, single player): yes 1 accept, 0 refuse, -1 no
// answer (the rules decide); words: it said something (its answer in the chat). what: the treaty in words. -1 nothing
// waits, 0 refused, 1 accepted, 2 not possible any more, 3 the rules decided
internal int treaty_llm_done(int ai, int yes, int words, char *what, int cap) {
    if (ai < 1 || ai > PLAYERS_MAX || !g_tr_llm[ai].at) return -1;
    struct treaty t = g_tr_llm[ai].t;
    g_tr_llm[ai].at = 0;
    treaty_text(&t, what, cap);
    if (yes < 0) { treaty_rules_answer(&t, what); return 3; }
    const char *bad = treaty_check(&t), *hard = NULL;
    char line[800];
    if (!bad && !llm_unbound()) {   // bound by the rules: their hard refusals hold (things change in seconds)
        treaty_score(&t, ai, &hard);
        bad = hard;
    }
    if (bad) {
        g_tr_n[3]++;
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_impossible"), word(bad));
        tr_answer(t.from, ai, line, 0, 0);
        if (g_log) fprintf(g_log, "# treaty: P%d's model on P%d's: %s - not possible any more (%s)\n", ai, t.from, what, bad);
        return 2;
    }
    float s = yes ? 1 : treaty_score(&t, ai, &hard), miss;
    int step = s > 0 || hard ? 0 : haggle_grade(&t, s, &miss);
    if (step) {
        char why[300];
        int res, price;
        haggle_refused(&t);
        haggle_why(&t, s, why, sizeof why, &price, &res);
        snprintf(line, sizeof line, "%s (%s)", word("ds_tr_refused"), why);
    } else snprintf(line, sizeof line, "%s", word("ds_tr_refused"));
    tr_decided(&t, yes, words, line, what, step, &g_tr_llm[ai].counter);
    if (g_log) fprintf(g_log, "# treaty: P%d's model on P%d's at %.1f min: %s - %s\n", ai, t.from, game_time() / 60000.0, what,
                       yes ? "accepted" : "refused");
    return yes;
}

// a proposal (every PC alike: the message's, a stance request's): not possible, waiting for a human, or decided by an
// AI - its model's or its rules' answer
internal void treaty_proposed(const struct treaty *t) {
    ee_player *pf = player_at(t->from);
    char what[600], line[800];
    treaty_text(t, what, sizeof what);
    const char *bad = treaty_check(t);
    int kind = treaty_kind(t);
    g_tr_n[0]++;
    if (own_player() == t->from && (bad || kind == TK_PROPOSAL || kind == TK_THREAT)) {   // the proposer's own line: the answer follows it
        snprintf(line, sizeof line, "%s %s", word(kind == TK_THREAT ? "ds_tr_you_threaten" : "ds_tr_you_propose"), what);
        talk_note(t->to, line);
    }
    if (bad) {
        g_tr_n[3]++;
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_impossible"), word(bad));
        tr_answer(t->from, t->to, line, 0, 0);
        if (g_log) fprintf(g_log, "# treaty: P%d to P%d: %s - not possible (%s)\n", t->from, t->to, what, bad);
        return;
    }
    if (kind == TK_GIFT || kind == TK_DECLARATION) { treaty_given(t, kind, what); return; }
    haggle_off(mod_ai(t->to) ? t->from : t->to, mod_ai(t->to) ? t->to : t->from);   // a new offer between the two: an AI's counter-offer to the last is off
    if (kind == TK_THREAT && mod_ai(t->to)) op_event(OP_THREATENED, t->to, t->from, -5, 0);   // (memory.c)
    if (kind == TK_THREAT && tr_against_kind(t) == TI_WAR && g_lord[t->from] != t->to) ideology_deed(DEED_THREATENS, t->from, t->to);   // (a vassal's for its freedom is none)
    if (!mod_ai(t->to)) {   // a human answers himself: it waits for him
        g_tr_pend[t->to][t->from].t = *t;
        g_tr_pend[t->to][t->from].at = game_time() ? game_time() : 1;
        os_atomic_inc(&g_tr_pend_seq);
        if (own_player() == t->to) {
            snprintf(line, sizeof line, "%s %s %s", player_name(pf), word(kind == TK_THREAT ? "ds_in_threatens" : "ds_in_proposes"), what);
            talk_note(t->from, line);
            // the game's own diplomacy screen: his stance set allied accepts it (treaty_requests) - while it can be set
            int stance = !g_set.diplomacy_screen && relation_of(t->to, t->from) != REL_ALLIED;
            int timed = kind == TK_THREAT && mod_ai(t->from);   // an AI's threat: THREAT_ANSWER_MS to answer (treaty_threats)
            snprintf(line, sizeof line, "%s %s%s%s", player_name(pf),
                     word(timed ? (stance ? "ds_in_threatens_stance" : "ds_in_threatens_see") : stance ? "ds_in_proposes_stance" : "ds_in_proposes_see"),
                     stance ? " " : "", stance ? what : "");
            if (stance || !g_tr_counter) block_line(t->to, line);
        }
        if (g_log) fprintf(g_log, "# treaty: P%d to P%d (human) at %.1f min: %s - waits for the answer\n", t->from, t->to, game_time() / 60000.0, what);
        return;
    }
    if (t->from == own_player() && !g_tr_llm[t->to].at && treaty_to_model(t, what)) return;
    treaty_rules_answer(t, what);
}

// AN AI THREATENS (the player 2026-12-13: AIs threaten, "keep by default, a bluff
// trait"; 2026-12-14: "yes, go ahead"). Where an AI would end a peace (diplo.c PEACE BROKEN: its dice have fallen on
// a player it is at peace with) it may say so first: a treaty of its own - they pay it a tribute, once (its
// personality's attitude.threat_tribute, worked out with them: of the resource they have most of - of the one it
// claims a mine of theirs for, ai/landclaim.c, once a claim and while they have some of it -, rounded up to 10 -
// no more than their stock of it pays, with the tribute's fee; under 10 it asks nothing: who has nothing gets no
// warning), or else war. Until 2026-12-14 it was a tribute each minute for 10 minutes (the player: "the 10
// minutes thing is janky anyways, ai either should ask for a single payment or in more extrem cases the resource
// share"): the extreme case is attitude.threat_share above 0 with them (eeaimod's: 25% of one it is four times as
// strong as) - then it asks that share of what they gather from then on instead (INCOME SHARES; share_asked).
// attitude.threaten is the share of such peaces it announces (the rest end without a word, as before), one threat
// to a player per THREAT_AGAIN_MS. An AI answers at once, by its rules (A THREAT'S WEIGHT; lines give_in_to_threat,
// defy_threat); a human has THREAT_ANSWER_MS (the diplomacy screen's card; with the game's own screen his stance
// set allied: treaty_requests) - no answer is a refusal (treaty_threats). Accepted: the tribute is paid and the
// peace holds for THREAT_AGAIN_MS (PEACE BROKEN's "paid for": threat_paid), then the next threat may come; a share:
// while it runs. Refused: the AI declares the war at its next minute (diplo.c diplo_initiative, threat_due: its threat
// kept) - unless it was a bluff: attitude.bluff is the share of its threats it doesn't mean (the time runs out, the
// threat was empty: the next is believed less), and with a bluff above 0 it also threatens where it can't afford the
// war (PEACE BROKEN's second front) - those always bluffs. Line threaten. Tests: diplo threaten A B [bluff], diplo
// threat A B.
internal int threat_open(int ai, int j) {   // ai's threat to j stands: unanswered, or refused and the war still to declare
    return g_tr_threat.until[ai][j] || (g_tr_pend[j][ai].at && treaty_kind(&g_tr_pend[j][ai].t) == TK_THREAT);
}
internal int threat_may(int ai, int j, uint32_t now) {   // no threat of ai's to j in the last THREAT_AGAIN_MS
    uint32_t last = g_tr_made.last[ai][j];
    if (sch_on(ai, j)) return 0;   // (it prepares a war on them in secret: ai/scheme.c)
    return !last || now < last || now - last >= THREAT_AGAIN_MS;
}
// whom AI ai owes a war: its threat refused, the time to declare still running, no bluff, still at peace (0 no one)
internal int threat_due(int ai) {
    for (int j = 1; j < PLAYER_SLOTS; j++)
        if (g_tr_threat.until[ai][j] && !g_tr_threat.leave[ai][j] && !g_tr_made.bluff[ai][j] && player_at(j) && !is_out(player_at(j))
            && relation_of(ai, j) == REL_NEUTRAL && relation_of(j, ai) == REL_NEUTRAL) return j;
    return 0;
}
// whom AI ai owes the end of their alliance: its ultimatum refused (THE ULTIMATUM below), the time to leave still
// running, no bluff, still allied (0 no one)
internal int leave_due(int ai) {
    for (int j = 1; j < PLAYER_SLOTS; j++)
        if (g_tr_threat.until[ai][j] && g_tr_threat.leave[ai][j] && !g_tr_made.bluff[ai][j] && player_at(j) && !is_out(player_at(j))
            && relation_of(ai, j) == REL_ALLIED && relation_of(j, ai) == REL_ALLIED) return j;
    return 0;
}
// ai's threat to j refused is off, its reason gone: neither kept nor empty
internal void threat_drop(int ai, int j) { g_tr_threat.until[pslot(ai)][pslot(j)] = 0; }
// what AI ai would ask of j for its peace, once: the amount (0: nothing - its personality asks none, or j has none
// to give) and the resource
#define THREAT_CLAIM 200   // of the resource it claims a mine of theirs for: this much in their bank at least
internal int threat_demand(int ai, int j, int *res) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    double per = 0;
    *res = 5;
    if (!pl || !pj || persona_value(pl, pj, "attitude.threat_tribute", &per, NULL, 0) != 1 || per < 1) return 0;
    if (per > 1000000) per = 1000000;
    int claim = lc_ask(ai, j);   // a mine of theirs it claims: what it would bring - unless they have next to none of it
    if (claim && player_get_stock(pj, claim) >= THREAT_CLAIM) *res = claim;
    else for (int r = 2; r < 7; r++) if (player_get_stock(pj, r) > player_get_stock(pj, *res)) *res = r;
    int amount = ((int)per + 9) / 10 * 10, has = player_get_stock(pj, *res);
    while (amount >= 10 && tr_cost(pj, amount) > has) amount = amount > 2 * has ? has / 10 * 10 : amount - 10;   // (down to what it can pay)
    return amount < 10 ? 0 : amount;
}
// the threat of AI ai's to j as a treaty (*t; what it asks in words: ask, 64 bytes): why it can't make it, NULL: it can
internal const char *threat_treaty(int ai, int j, struct treaty *t, int *res, int *share, char *ask) {
    ee_player *pl = player_at(ai), *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    const char *bad;
    *res = 5, *share = pl && pj && j != ai ? share_asked(ai, j, "attitude.threat_share") : 0;   // (the extreme case: instead of the tribute)
    int amount = pl && pj && !*share ? threat_demand(ai, j, res) : 0;
    memset(t, 0, sizeof *t);
    t->from = (uint8_t)ai, t->to = (uint8_t)j, t->op = TR_PROPOSE, t->n = 2;
    t->item[0].by = (uint8_t)j;
    if (*share) t->item[0].kind = TI_SHARE, t->item[0].amount = *share, snprintf(ask, 64, "%d%% of what they gather", *share);
    else t->item[0].kind = TI_TRIBUTE, t->item[0].res = (uint8_t)*res, t->item[0].amount = amount, snprintf(ask, 64, "%d of res %d", amount, *res);
    t->item[1].kind = TI_WAR, t->item[1].by = (uint8_t)ai, t->item[1].third = (uint8_t)j;
    if (!pl || !pj || j == ai || is_out(pj)) return "no player in the game";
    if (relation_of(ai, j) != REL_NEUTRAL || relation_of(j, ai) != REL_NEUTRAL) return "not at peace with it (a threat of war is for the neutral stance)";
    if (threat_open(ai, j)) return "its threat to them stands";
    if (!amount && !*share) return "nothing to ask: its personality's attitude.threat_tribute and threat_share, or they have nothing to pay with";
    return (bad = treaty_check(t)) != NULL ? word(bad) : NULL;
}
internal const char *threat_wont(int ai, int j) {   // why AI ai can't threaten j now, nothing done (ai/deeds.c)
    struct treaty t;
    int res, share;
    char ask[64];
    return threat_treaty(ai, j, &t, &res, &share, ask);
}
// AI ai threatens j now: 1 made (answered at once by an AI, waiting for a human), 2 its words are being written (voice/say.h
// A DEED WAITS FOR ITS WORDS), 0 not - *why (may be NULL)
internal uint8_t g_threat_claims[PLAYER_SLOTS];   // [ai]: the threat whose words are being written is its claim's demand (ai/landclaim.c)
internal void lc_demanded(int ai, int j, uint32_t now);
internal int threat_make(int ai, int j, uint32_t now, int bluff, const char **why);
internal void threat_again(ee_player *pl, const int *arg, uint32_t now) {   // arg: whom, a bluff
    int ai = pslot(player_get_index(pl)), j = arg[0], claims = g_threat_claims[ai];
    g_threat_claims[ai] = 0;
    if (!deed_refused(ai, arg[1] ? DEED_BLUFF : DEED_THREAT, j, 0, now) && threat_make(ai, j, now, arg[1], NULL) == 1 && claims) lc_demanded(ai, j, now);
}
internal int threat_make(int ai, int j, uint32_t now, int bluff, const char **why) {
    struct treaty t;
    int res, share;
    char ask[64];
    const char *no = threat_treaty(ai, j, &t, &res, &share, ask);
    ee_player *pl = player_at(ai), *pj = no ? NULL : player_at(j);
    if (why) *why = no;
    if (no) return 0;
    int claim = lc_ask(ai, j);   // (for the mine it claims of them: ai/landclaim.c)
    claim = claim && (share || res == claim);
    if (say_first(pl, claim ? L_THREATEN_OVER_MINE : L_THREATEN, pj, NULL, threat_again, j, bluff, 0)) return 2;
    g_tr_made.last[ai][j] = now ? now : 1;
    g_tr_made.bluff[ai][j] = (uint8_t)(bluff != 0);
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min threatens P%d (%s): %s or else war%s - its %s, power %.0f vs %.0f\n", ai,
                       now / 60000.0, j, mod_ai(j) ? "AI" : "human", ask, bluff ? " (a bluff)" : "", regard_role_key(ai, j), power_of(ai), power_of(j));
    if (claim) lc_asked(ai, now);
    treaty_proposed(&t);
    return 1;
}
// A VASSAL ASKS FOR ITS FREEDOM (above), or threatens for it: vassal ai's treaty to its lord (*t); why it can't, NULL: it can
internal const char *freedom_treaty(int ai, int threat, struct treaty *t) {
    int l = g_lord[pslot(ai)];
    const char *bad;
    memset(t, 0, sizeof *t);
    t->from = (uint8_t)ai, t->to = (uint8_t)l, t->op = TR_PROPOSE, t->n = threat ? 2 : 1;
    t->item[0].kind = TI_FREE, t->item[0].by = (uint8_t)l;
    if (threat) t->item[1].kind = TI_WAR, t->item[1].by = (uint8_t)ai, t->item[1].third = (uint8_t)l;
    if (!mod_ai(ai) || !is_vassal(ai)) return "no vassal of anyone's";
    if (threat_open(ai, l)) return "its threat to them stands";
    if (g_tr_pend[l][ai].at) return "its last proposal still waits for their answer";
    return (bad = treaty_check(t)) != NULL ? word(bad) : NULL;
}
internal const char *freedom_wont(int ai, int threat) {   // why AI ai can't ask now, nothing done (ai/deeds.c)
    struct treaty t;
    return freedom_treaty(ai, threat, &t);
}
internal int freedom_may(int ai, uint32_t now) {   // not asked lately: FREEDOM_AGAIN_MS, longer by its lord's refusals
    uint32_t last = g_tr_free.asked[ai];
    int n = g_tr_free.refused[ai];
    return !last || now < last || last < g_lord_since[ai] || now - last >= FREEDOM_AGAIN_MS << (n < 2 ? n : 2);
}
// AI ai asks its lord for its freedom now, threat: or else war: 1 made (answered at once by an AI, waiting for a human), 0 not
// - *why (may be NULL)
internal int freedom_make(int ai, uint32_t now, int threat, int bluff, const char **why) {
    struct treaty t;
    const char *no = freedom_treaty(ai, threat, &t);
    if (why) *why = no;
    if (no) return 0;
    int l = t.to;
    if (say_first(player_at(ai), threat ? L_DEMAND_FREEDOM : L_ASK_FREEDOM, player_at(l), NULL, deed_again, !threat ? DEED_FREE : bluff ? DEED_FREE_BLUFF : DEED_FREE_THREAT, l, 0)) return 1;
    if (g_tr_free.asked[ai] < g_lord_since[ai]) g_tr_free.refused[ai] = 0;   // (another lord's)
    g_tr_free.asked[ai] = now ? now : 1;
    if (threat) g_tr_made.last[ai][l] = now ? now : 1, g_tr_made.bluff[ai][l] = (uint8_t)(bluff != 0);
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min %s its lord P%d (%s) for its freedom%s - its %s, opinion %.0f, power %.0f vs its lord's side %.0f, "
                       "pays %d%%, refused %d times, its lord's opinion of it %.0f\n", ai, now / 60000.0, threat ? "threatens" : "asks", l, mod_ai(l) ? "AI" : "human",
                       !threat ? "" : bluff ? " or else war (a bluff)" : " or else war", regard_role_key(ai, l), g_opinion[ai][l], power_of(ai),
                       side_power(l, ai), g_tr_share.pct[ai][l], g_tr_free.refused[ai], g_opinion[l][ai]);
    treaty_proposed(&t);
    return 1;
}
// whether vassal ai owes its lord the rebellion: its threat for its freedom refused, no bluff (diplo.c diplo_initiative)
internal int freedom_due(int ai) {
    int l = g_lord[ai];
    return l && g_tr_threat.until[ai][l] && !g_tr_threat.leave[ai][l] && !g_tr_made.bluff[ai][l];
}
// THE ULTIMATUM (diplo.c ALLIES OF ENEMIES): AI ai to its ally a, allied with the n players who[] the AI is at war
// with - a treaty of its own, a threat as the diplomacy screen's "or I leave our alliance": a leaves its alliances
// with them (not with its lord or its vassals: those are not its to leave), or the AI leaves a. Answered as any
// threat (an AI at once: treaty_score and A THREAT'S WEIGHT, lines give_in_to_threat, defy_threat; a human within
// THREAT_ANSWER_MS); refused, the AI leaves at its next minute (leave_due) unless it bluffed. Nothing a could leave:
// the same treaty is the alliance left at once (a declaration). Lines give_ultimatum, leave_ally_over_enemy ({enemy}: the first
// of them). 1 made, 0 not - *why (may be NULL)
internal int ultimatum_make(int ai, int a, const int *who, int n, uint32_t now, int bluff, const char **why);
internal void ultimatum_again(ee_player *pl, const int *arg, uint32_t now) {   // arg: the ally, the enemies (a bit each), a bluff
    int ai = pslot(player_get_index(pl)), a = arg[0], who[PLAYER_SLOTS], n = 0;
    for (int e = 1; e < PLAYER_SLOTS; e++) if (arg[1] >> e & 1 && player_at(e) && !is_out(player_at(e)) && at_war(ai, e) && allied_with(a, e)) who[n++] = e;
    if (n && !is_vassal(ai) && allied_with(ai, a)) ultimatum_make(ai, a, who, n, now, arg[2], NULL);
}
internal int ultimatum_make(int ai, int a, const int *who, int n, uint32_t now, int bluff, const char **why) {
    ee_player *pl = player_at(ai), *pa = a > 0 && a < PLAYER_SLOTS ? player_at(a) : NULL;
    const char *no = NULL, *bad;
    struct treaty t;
    char ask[80] = "";
    int o = 0;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)ai, t.to = (uint8_t)a, t.op = TR_PROPOSE;
    for (int i = 0; i < n && t.n < TREATY_ITEMS - 1; i++) {
        if (g_lord[pslot(a)] == who[i] || g_lord[pslot(who[i])] == a) continue;
        t.item[t.n].kind = TI_LEAVE, t.item[t.n].by = (uint8_t)a, t.item[t.n].third = (uint8_t)who[i];
        t.n++;
        if (o < (int)sizeof ask - 8) o += snprintf(ask + o, sizeof ask - (size_t)o, "%sP%d", o ? ", " : "", who[i]);
    }
    int asks = t.n;
    t.item[t.n].kind = TI_LEAVE, t.item[t.n].by = (uint8_t)ai, t.item[t.n].third = (uint8_t)a;
    t.n++;
    if (!pl || !pa || a == ai || is_out(pa) || n < 1) no = "no player in the game";
    else if (threat_open(ai, a)) no = "its threat to them stands";
    else if ((bad = treaty_check(&t)) != NULL) no = word(bad);
    if (why) *why = no;
    if (no) return 0;
    int all = 0;
    for (int i = 0; i < n; i++) all |= 1 << who[i];
    if (say_first(pl, asks ? L_GIVE_ULTIMATUM : L_LEAVE_ALLY_OVER_ENEMY, pa, player_at(asks ? t.item[0].third : who[0]), ultimatum_again, a, all, bluff)) return 1;
    g_tr_made.last[ai][a] = now ? now : 1;
    g_tr_made.bluff[ai][a] = (uint8_t)(asks && bluff);
    if (g_log && asks)
        fprintf(g_log, "# diplomacy: allies: P%d at %.1f min tells its ally P%d (%s): leave %s or it leaves%s - its %s, opinion %.0f, power "
                "%.0f vs %.0f\n", ai, now / 60000.0, a, mod_ai(a) ? "AI" : "human", ask, bluff ? " (a bluff)" : "", regard_role_key(ai, a),
                g_opinion[ai][a], power_of(ai), power_of(a));
    else if (g_log)
        fprintf(g_log, "# diplomacy: allies: P%d at %.1f min leaves its alliance with P%d, allied with its enemy P%d (not P%d's to leave; "
                "opinion %.0f, its %s)\n", ai, now / 60000.0, a, who[0], a, g_opinion[ai][a], regard_role_key(ai, a));
    treaty_proposed(&t);
    return 1;
}
// diplo threat A B: what B makes of a threat of A's, and A's own threats to B
internal void threat_dump(char *out, int a, int b) {
    ee_player *pa = a > 0 && a < PLAYER_SLOTS ? player_at(a) : NULL, *pb = b > 0 && b < PLAYER_SLOTS ? player_at(b) : NULL;
    if (!pa || !pb || a == b) { REPLY("error: diplo threat A B - two players in the game\n"); return; }
    int k = 0, e = 0;
    for (int x = 1; x < PLAYER_SLOTS; x++) if (x != b) k += g_tr_threat.kept[a][x], e += g_tr_threat.empty[a][x];
    REPLY("P%d's threats refused: to P%d kept %d, empty %d; to others kept %d, empty %d (count %.0f%%)\n", a, b, g_tr_threat.kept[a][b],
          g_tr_threat.empty[a][b], k, e, THREAT_HEARD * 100);
    if (mod_ai(b)) {
        float part[4], w = threat_weight(a, b, 0, part), part2[4], w2 = threat_weight(a, b, 1, part2);
        REPLY("P%d (AI) on a threat of P%d's: believed %.0f%%, yield %.0f%% (P%d its %s), power %.0f vs its %.0f\n", b, a, part[0] * 100,
              part[2] * 100, a, regard_role_key(b, a), power_of(a), power_of(b));
        REPLY("  of war: cost %.0f, weight %.1f - it gives up to %d resources for it (plain ones: of what it is short of fewer, of spare ones more); of leaving their alliance: cost %.0f, weight %.1f%s\n",
              part[1], w, (int)(w * tribute_worth(pb) / trade_margin(pb, pa)), part2[1], w2, part[3] != 0 ? " (it gave in lately: nothing weighs)" : "");
    } else REPLY("P%d is a human: it answers itself\n", b);
    if (mod_ai(a)) {
        double th = 0, bl = 0;
        int res = 5, amount = threat_demand(a, b, &res), share = share_asked(a, b, "attitude.threat_share");
        persona_value(pa, pb, "attitude.threaten", &th, NULL, 0);
        persona_value(pa, pb, "attitude.bluff", &bl, NULL, 0);
        REPLY("P%d (AI) towards P%d: threatens first %.0f%% of the peaces it ends, bluffs %.0f%%; would ask ", a, b, th * 100, bl * 100);
        if (share) REPLY("%d%% of what they gather (instead of %d of res %d)\n", share, amount, res);
        else REPLY("%d of res %d, once\n", amount, res);
        REPLY("  with a demand of vassalage it would ask %d%% of what they gather\n", vassal_share(a, b));
        if (g_tr_made.last[a][b]) REPLY("  its last threat at %.1f min%s%s\n", g_tr_made.last[a][b] / 60000.0, g_tr_made.bluff[a][b] ? " (a bluff)" : "",
                                        threat_may(a, b, game_time()) ? "" : " - the next not yet");
        if (threat_open(a, b)) REPLY("  it stands: %s\n", !g_tr_threat.until[a][b] ? "unanswered" : g_tr_threat.leave[a][b] ?
                                     "refused, the alliance still to leave" : "refused, the war still to declare");
    }
}

// A STANCE SET ALLIED BY ONE SIDE (game/neutral.c's asked; diplo_safe_point, every PC alike): the answer to the other's
// proposal or standing offer, else a proposal of peace (at war) or an alliance (neutral)
internal void treaty_requests(void) {
    uint32_t now = game_time();
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = 1; b < PLAYER_SLOTS; b++) {
            if (!g_neutral.asked[a][b]) continue;
            g_neutral.asked[a][b] = 0;
            ee_player *pa = player_at(a), *pb = player_at(b);
            int rel = relation_of(a, b);
            if (!pa || !pb || a == b || is_out(pa) || is_out(pb) || (rel == REL_ALLIED && relation_of(b, a) == REL_ALLIED)) continue;
            if (mod_ai(b) && g_offer_t[b][a]) {   // its standing offer: accepted
                if (g_log) fprintf(g_log, "# treaty: P%d sets allied towards P%d at %.1f min - accepts its offer\n", a, b, now / 60000.0);
                offer_accept(b, a, now);
                os_atomic_inc(&g_tr_pend_seq);
                continue;
            }
            if (g_tr_pend[a][b].at) {   // its proposal waiting for him: accepted as it stands
                struct treaty ans = g_tr_pend[a][b].t;
                ans.from = (uint8_t)a, ans.to = (uint8_t)b, ans.op = TR_ACCEPT;
                if (g_log) fprintf(g_log, "# treaty: P%d sets allied towards P%d at %.1f min - accepts its proposal\n", a, b, now / 60000.0);
                treaty_answer_seen(&ans);
                continue;
            }
            struct treaty t;
            memset(&t, 0, sizeof t);
            t.from = (uint8_t)a, t.to = (uint8_t)b, t.op = TR_PROPOSE, t.n = 1;
            t.item[0].kind = rel == REL_ENEMY || relation_of(b, a) == REL_ENEMY ? TI_PEACE : TI_ALLIANCE;
            t.item[0].by = (uint8_t)a;
            if (g_log) fprintf(g_log, "# treaty: P%d sets allied towards P%d at %.1f min - proposes %s\n", a, b, now / 60000.0,
                               t.item[0].kind == TI_PEACE ? "peace" : "an alliance");
            treaty_proposed(&t);
        }
}

// the message carried out (every PC): a proposal answered by the rules, or "what would it take" asked
internal void treaty_msg_seen(int from_slot, const uint8_t *data, int n) {
    struct treaty t;
    if (n != (int)sizeof t) return;
    memcpy(&t, data, sizeof t);
    ee_player *pf = player_at(t.from), *pt = player_at(t.to);
    if (!pf || !pt || t.from > PLAYERS_MAX || t.to > PLAYERS_MAX || t.n > TREATY_ITEMS) return;
    if (t.op == TR_PROPOSE || t.op == TR_ASK)   // (a mediator's terms sent back changed: what was for the other of the two is offered to it)
        for (int i = 0; i < t.n; i++) if (t.item[i].kind == TI_TRIBUTE) t.item[i].third = 0;
    if (g_mp && player_get_msg_id(pf) != from_slot) {   // a PC speaks for its own player only
        if (g_log) fprintf(g_log, "# treaty: from slot %d for P%d - not its player, dropped\n", from_slot, t.from);
        return;
    }
    char what[600], line[800];
    treaty_text(&t, what, sizeof what);
    const char *bad = treaty_check(&t);
    if (t.op >= TR_ACCEPT) { treaty_answer_seen(&t); return; }
    if (!bad && !mod_ai(t.to) && t.op == TR_ASK) bad = "ds_tr_r_human";
    if (t.op == TR_ASK) {
        const char *hard = NULL;
        float s = bad ? -1000 : treaty_score(&t, t.to, &hard);
        int price = 0, res = 5;
        char why[300] = "";
        if (!bad && !hard && s <= 0) haggle_why(&t, s, why, sizeof why, &price, &res);
        if (bad || hard) snprintf(line, sizeof line, "%s: %s", word("ds_tr_impossible"), word(bad ? bad : hard));
        else if (s > 0) snprintf(line, sizeof line, "%s", word("ds_tr_would_accept"));
        else snprintf(line, sizeof line, "%s", why);
        g_tr_answer[t.from][t.to].price = price, g_tr_answer[t.from][t.to].res = res;
        tr_answer(t.from, t.to, line, 0, 1);
        if (g_log) fprintf(g_log, "# treaty: P%d asks P%d what it would take for: %s - %s (score %.1f)\n", t.from, t.to, what, line, s);
        return;
    }
    treaty_proposed(&t);
}

// sent from this PC (the screen; its player is t->from): 0 not sent
internal int treaty_send(const struct treaty *t) { return mod_msg_send(MOD_MSG_TREATY, t, (int)sizeof *t); }

internal void treaty_new_game(void) {
    memset(g_tr_answer, 0, sizeof g_tr_answer);
    memset(g_tr_n, 0, sizeof g_tr_n);
    memset(g_tr_pend, 0, sizeof g_tr_pend);
    memset(g_tr_llm, 0, sizeof g_tr_llm);
    memset(g_tr_said, 0, sizeof g_tr_said);
    memset(g_threat_claims, 0, sizeof g_threat_claims);
    memset(&g_tr_threat, 0, sizeof g_tr_threat);
    memset(&g_tr_made, 0, sizeof g_tr_made);
    memset(&g_tr_free, 0, sizeof g_tr_free);
    memset(&g_tr_share, 0, sizeof g_tr_share);
    trade_new_game();
    supply_new_game();
    mining_new_game();
    haggle_new_game();
    mediate_new_game();
    os_atomic_inc(&g_tr_game);
}
internal void treaty_install(void) { mod_msg_on(MOD_MSG_TREATY, treaty_msg_seen); }

// treaty: counts, the income shares running, the players' incomes; treaty accept|reject
// H P: human H's answer to P's proposal waiting for it, as its screen sends it (a test's way without the screen;
// nothing waiting is no error: a script may ask every minute); treaty share A B PCT: A's income share for B set at
// once (a test's: no treaty, no answer); treaty vassal V L [PCT]: V is L's vassal from now on, allied, with that share, as
// little asked; treaty surrender A B [PCT] [ask]: A's proposal to AI B that it become A's
// vassal and give PCT of its income, as A's screen sends it - ask: only what it would take; treaty offer, treaty
// annoyed: ai/haggle.c
internal void cmd_treaty(char *out, const char *args) {
    char verb[16] = "";
    int h = 0, p = 0, pct = 0;
    if (haggle_cmd(out, args)) return;
    if (sscanf(args, "share %d %d %d", &h, &p, &pct) == 3) {
        int total = pct;
        for (int q = 1; q < PLAYER_SLOTS && h >= 1 && h <= PLAYERS_MAX; q++) if (q != p) total += g_tr_share.pct[h][q];
        if (h < 1 || h > PLAYERS_MAX || p < 1 || p > PLAYERS_MAX || h == p || !player_at(h) || !player_at(p) || pct < 0 || pct % SHARE_STEP || total > SHARE_MAX) {
            REPLY("error: treaty share A B PCT - two players in the game, PCT 0, 25, 50 or 75, A's shares together %d%% at most\n", SHARE_MAX);
            return;
        }
        share_set(h, p, pct);
        os_atomic_inc(&g_tr_pend_seq);
        REPLY("P%d gives P%d %d%% of what it gathers\n", h, p, pct);
        return;
    }
    if (sscanf(args, "vassal %d %d %d", &h, &p, &pct) >= 2) {
        if (h < 1 || h > PLAYERS_MAX || p < 1 || p > PLAYERS_MAX || h == p || !player_at(h) || !player_at(p) || pct < 0 || pct > SHARE_MAX || pct % SHARE_STEP) {
            REPLY("error: treaty vassal V L [0|25|50|75] - two players in the game\n");
            return;
        }
        uint32_t now = game_time();
        tr_relation(h, p, REL_ALLIED, now);
        vassal_make(h, p, now);
        share_set(h, p, pct);
        os_atomic_inc(&g_tr_pend_seq);
        REPLY("P%d is the vassal of P%d and gives it %d%% of what it gathers\n", h, p, pct);
        return;
    }
    if (sscanf(args, "surrender %d %d %d", &h, &p, &pct) >= 2) {
        if (h < 1 || h > PLAYERS_MAX || p < 1 || p > PLAYERS_MAX || h == p || !player_at(h) || !mod_ai(p) || pct < 0 || pct > SHARE_MAX || pct % SHARE_STEP) {
            REPLY("error: treaty surrender A B [0|25|50|75] [ask] - player A, AI B\n");
            return;
        }
        struct treaty t;
        memset(&t, 0, sizeof t);
        t.from = (uint8_t)h, t.to = (uint8_t)p, t.op = TR_PROPOSE, t.n = pct ? 2 : 1;
        t.item[0].kind = TI_VASSAL, t.item[0].by = (uint8_t)p;
        t.item[1].kind = pct ? TI_SHARE : TI_NONE, t.item[1].by = pct ? (uint8_t)p : 0, t.item[1].amount = pct;
        const char *hard = NULL, *bad = treaty_check(&t);
        if (bad) { REPLY("not possible: %s\n", bad); return; }
        float s = treaty_score(&t, p, &hard), edge = surrender_edge(p, h, 0);
        char why[300] = "would accept";
        int res, price;
        if (!hard && s <= 0) tr_short_text(&t, s, player_at(h), player_at(p), why, sizeof why, &price, &res);
        REPLY("P%d to P%d, vassal and %d%%: score %.1f - %s; power %.0f vs %.0f, %.2f times what it takes%s (gives in by itself from %.1f times, %d soldiers in its town, pressure %.0f, buildings %d of %d), keeps %.0f%% of its income of %d\n",
              h, p, pct, s, hard ? hard : why, g_ws.power[h], g_ws.power[p], edge, being_beaten(p, h) ? " - beaten" : "", capit_need(player_at(p), p, h), g_ws.close_by[p][h],
              g_pressure[p][h], g_ws.buildings[p], g_ws.peak[p], surrender_keeps(p, h) * 100, share_income(p));
        if (!strstr(args, "ask")) treaty_proposed(&t);
        return;
    }
    if (sscanf(args, "%15s %d %d", verb, &h, &p) == 3 && (!strcmp(verb, "accept") || !strcmp(verb, "reject"))) {
        if (h < 1 || h > PLAYERS_MAX || p < 1 || p > PLAYERS_MAX || (!g_tr_pend[h][p].at && !g_offer_t[p][h])) { REPLY("nothing of P%d's waits for P%d\n", p, h); return; }
        struct treaty ans = g_tr_pend[h][p].t;
        ans.from = (uint8_t)h, ans.to = (uint8_t)p, ans.op = verb[0] == 'a' ? TR_ACCEPT : TR_REJECT;
        if (!g_tr_pend[h][p].at) ans.n = 0, ans.op = verb[0] == 'a' ? TR_OFFER_ACCEPT : TR_OFFER_REJECT;   // (its standing offer)
        treaty_answer_seen(&ans);
        REPLY("P%d %ss P%d's proposal\n", h, verb, p);
        return;
    }
    REPLY("proposals %u: accepted %u, refused %u, not possible %u\n", g_tr_n[0], g_tr_n[1], g_tr_n[2], g_tr_n[3]);
    char what[600];
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = 1; b < PLAYER_SLOTS; b++)
            if (g_tr_pend[a][b].at) {
                treaty_text(&g_tr_pend[a][b].t, what, sizeof what);
                REPLY("  waiting for P%d since %.1f min, from P%d: %s\n", a, g_tr_pend[a][b].at / 60000.0, b, what);
            }
    mediate_dump(out);
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = 1; b < PLAYER_SLOTS; b++)
            if (g_tr_threat.until[a][b] || g_tr_threat.kept[a][b] || g_tr_threat.empty[a][b])
                REPLY("  threats P%d -> P%d: kept %d, empty %d%s\n", a, b, g_tr_threat.kept[a][b], g_tr_threat.empty[a][b],
                      g_tr_threat.until[a][b] ? (g_tr_threat.leave[a][b] ? " - one refused, the alliance still to leave" : " - one refused, the war still to declare") : "");
    for (int a = 1; a < PLAYER_SLOTS; a++)
        for (int b = 1; b < PLAYER_SLOTS; b++)
            if (g_tr_share.pct[a][b] || g_tr_share.paid[a][b])
                REPLY("  income share P%d -> P%d: %d%%, %u arrived\n", a, b, g_tr_share.pct[a][b], g_tr_share.paid[a][b]);
    REPLY("  gathered (a minute over the last %d):", g_tr_share.marks > 1 ? g_tr_share.marks - 1 : 0);
    for (int a = 1; a < PLAYER_SLOTS; a++) if (player_at(a)) REPLY(" P%d %u (%d)", a, g_tr_share.gathered[a], share_income(a));
    REPLY("\n");
}
