// TREATIES (the diplomacy screen's, screens/diplomacy.c; the player 2026-12-10: "treaties built of items added and
// removed: tribute and trade, alliance, war on someone, betrayal"; 2026-12-11: peace is the neutral stance, an alliance
// a step on top). A treaty is a list of items, each given by one of its two players: a tribute (a resource, once - or
// each minute for TREATY_MINUTES minutes), peace, an alliance (both mutual, whoever gives them), war on a third player
// (on an ally of the giver's: a betrayal), vassalage (the giver, an AI, becomes the other's vassal). Included by
// eeaimod.c after diplo.c.
//
// A PROPOSAL IS THE MOD'S OWN MESSAGE (game/api/messages.c MOD_MSG_TREATY): sent by the proposer's PC, carried out on
// every PC at the step it is scheduled for - an AI's answer by the rules on every PC alike (the rules are the
// simulation's: deterministic), what an accepted treaty does inside the simulation, so every PC changes the same
// stances and stocks at the same step. Nothing is taken from anyone before a treaty is accepted (the game's own screen
// took a tribute at the click and gave it back on Cancel - and minted resources when the stock had changed meanwhile).
// "What would it take" is a message too (TR_ASK: the rules run on the simulation's thread, not the screen's), for a
// computer player only.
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
//   tribute to it: + total / tribute_worth (as a tribute raises its opinion: diplo_tribute); each minute: 0.7 x that of
//     the whole (it may stop); tribute from it: - 1.5 x that, and it must have it now (with the game's tribute fee);
//   peace while at war: its peace score (peace_offer's: its decide peace_score, its pride's time after a declaration);
//     an alliance: the same - 15, + 15 with a common enemy (its strongest enemy at war with the other too), from peace
//     (opinion - 20) / 2 instead of the peace score; an ally of its block that vetoes it: no (block_veto);
//   war on X by the other: + 10 (+ 10 when X is its strongest enemy) when it is at war with X, - 20 - its opinion of X /
//     2 when it is allied with X, else - its opinion of X / 4;
//   war on X by it: - 15 - its opinion of X / 2 (from 0), on an ally + 20 + loyalty / 2 more (a betrayal), - 30 when X
//     is stronger than the two of them; never on its lord;
//   becoming the other's vassal: - 80 + 40 x log2(his power / its power) (5.7 x its power: even);
//   a vassal decides no peace, alliance or war of its own (it asks its lord), fixed teams none at all.
// Refused for the score alone, the answer names the tribute that would tip it (rounded up to 50).
#define TREATY_ITEMS 8
#define TREATY_MINUTES 10   // a tribute each minute: for so many minutes
#define TREATY_PAYS 32
enum { TI_NONE, TI_TRIBUTE, TI_TRIBUTE_MIN, TI_PEACE, TI_ALLIANCE, TI_WAR, TI_VASSAL, TI_KINDS };
enum { TR_PROPOSE, TR_ASK, TR_ACCEPT, TR_REJECT, TR_OFFER_ACCEPT, TR_OFFER_REJECT, TR_WAR };   // TR_WAR: from declares war on to (no items)
struct treaty_item { uint8_t kind, by, res, third; int32_t amount; };   // by: the player who gives it; res 2..6 (food..iron)
struct treaty { uint8_t from, to, n, op; struct treaty_item item[TREATY_ITEMS]; };
// [to][from]: from's proposal waiting for human to's answer since at (0: none; saved with the game)
internal struct { struct treaty t; uint32_t at; } g_tr_pend[16][16];
internal volatile LONG g_tr_pend_seq;   // raised by every change of g_tr_pend and of an answer to an offer (the screen)
// a tribute each minute still to pay (saved with the game)
internal struct { uint8_t from, to, res, left; int32_t amount; uint32_t next; } g_tr_pay[TREATY_PAYS];
// the last answer to player from's treaty with to, for the screen: its text, raised seq; TR_ASK's tribute (0 none)
internal struct { LONG seq; char text[200]; int accepted, price, res; LONG ask_seq; } g_tr_answer[16][16];
internal unsigned g_tr_n[4];   // proposals, accepted, refused, not possible (the pipe)
internal volatile LONG g_tr_game;   // raised by a game's start: the screen forgets the treaties written
// [ai]: the local player's proposal the language model decides for AI ai since at (0: none)
internal struct { struct treaty t; uint32_t at; } g_tr_llm[16];

internal const char *const k_tr_res[7] = { "", "", "res_food", "res_wood", "res_stone", "res_gold", "res_iron" };
// an item in words: "500 Gold", "50 Gold each minute (10 min)", "Peace", "War on Khan Temur", "Becomes vassal"
internal void treaty_item_text(const struct treaty_item *it, char *out, int cap) {
    ee_player *px = it->third ? player_at(it->third) : NULL;
    switch (it->kind) {
    case TI_TRIBUTE: snprintf(out, (size_t)cap, "%d %s", it->amount, word(k_tr_res[it->res & 7])); break;
    case TI_TRIBUTE_MIN: snprintf(out, (size_t)cap, "%d %s %s (%d min)", it->amount, word(k_tr_res[it->res & 7]), word("ds_ti_each_minute"), TREATY_MINUTES); break;
    case TI_PEACE: snprintf(out, (size_t)cap, "%s", word("ds_ti_peace")); break;
    case TI_ALLIANCE: snprintf(out, (size_t)cap, "%s", word("ds_ti_alliance")); break;
    case TI_WAR: snprintf(out, (size_t)cap, "%s %s", word("ds_ti_war_on"), px ? player_name(px) : "?"); break;
    case TI_VASSAL: snprintf(out, (size_t)cap, "%s", word("ds_ti_vassal")); break;
    default: snprintf(out, (size_t)cap, "?"); break;
    }
}
// the whole treaty: "Mensch: 500 Gold; Hedda: Peace"
internal void treaty_text(const struct treaty *t, char *out, int cap) {
    int o = 0;
    out[0] = 0;
    for (int i = 0; i < t->n && o < cap - 8; i++) {
        char s[120];
        treaty_item_text(&t->item[i], s, sizeof s);
        ee_player *pb = player_at(t->item[i].by);
        o += snprintf(out + o, (size_t)(cap - o), "%s%s: %s", i ? "; " : "", pb ? player_name(pb) : "?", s);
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
// reads it; accepted: the word alone, the treaty is on the screen), into the talk of the two too
internal void tr_answer(int from, int to, const char *text, int accepted, int ask) {
    if (from < 0 || from > 15 || to < 0 || to > 15) return;
    os_strcpyn(g_tr_answer[from][to].text, accepted ? word("ds_tr_accepted") : text, sizeof g_tr_answer[from][to].text);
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
    int cost[16][7];
    memset(cost, 0, sizeof cost);
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        int by = it->by, other = by == t->from ? t->to : t->from;
        if (by != t->from && by != t->to) return "ds_tr_r_player";
        switch (it->kind) {
        case TI_TRIBUTE: case TI_TRIBUTE_MIN:
            if (it->res < 2 || it->res > 6 || it->amount <= 0 || it->amount > 1000000) return "ds_tr_r_amount";
            cost[by][it->res] += tr_cost(player_at(by), it->amount);
            if (player_get_stock(player_at(by), it->res) < cost[by][it->res]) return "ds_tr_r_pay";
            break;
        case TI_PEACE:
            if (relation_of(t->from, t->to) != REL_ENEMY && relation_of(t->to, t->from) != REL_ENEMY) return "ds_tr_r_peace";
            break;
        case TI_ALLIANCE:
            if (relation_of(t->from, t->to) == REL_ALLIED && relation_of(t->to, t->from) == REL_ALLIED) return "ds_tr_r_allied";
            break;
        case TI_WAR: {
            ee_player *px = player_at(it->third);
            if (!px || is_out(px) || it->third == t->from || it->third == t->to) return "ds_tr_r_player";
            if (relation_of(by, it->third) == REL_ENEMY) return "ds_tr_r_at_war";
            break;
        }
        case TI_VASSAL:
            if (!mod_ai(by) || is_vassal(by) || g_lord[other] == by) return "ds_tr_r_vassal";
            break;
        default: return "ds_tr_r_empty";
        }
    }
    return NULL;
}

// the rules' answer of AI ai (one side of the treaty) to it: the sum in the opinion's points (above 0: yes); *hard a
// word's key when no price would do (NULL: the score alone)
internal float treaty_score(const struct treaty *t, int ai, const char **hard) {
    ee_player *pl = player_at(ai);
    int h = ai == t->from ? t->to : t->from;
    uint32_t now = game_time();
    float s = 0, worth = tribute_worth(pl);
    int war = relation_of(ai, h) == REL_ENEMY || relation_of(h, ai) == REL_ENEMY, peace = 0, ally = 0, lead = strongest_enemy(pl, ai);
    *hard = NULL;
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        int mine = it->by == ai;
        float total = (float)it->amount * (it->kind == TI_TRIBUTE_MIN ? TREATY_MINUTES : 1);
        switch (it->kind) {
        case TI_TRIBUTE: case TI_TRIBUTE_MIN:
            s += mine ? -1.5f * total / worth : (it->kind == TI_TRIBUTE_MIN ? 0.7f : 1.0f) * total / worth;
            break;
        case TI_PEACE: peace = 1; break;
        case TI_ALLIANCE: ally = 1; break;
        case TI_WAR: {
            int x = it->third, rx = relation_of(ai, x);
            float op = g_opinion[ai][x];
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
            if (mine) s += -80 + 40 * det_log2f((g_ws.power[h] + 1) / (g_ws.power[ai] + 1));
            break;
        }
    }
    if (peace || ally) {
        if (is_vassal(ai)) { *hard = "ds_tr_r_lord"; return -1000; }
        int own = 0;
        if (block_veto(ai, h, now, &own)) { *hard = "ds_tr_r_block"; return -1000; }
        float p = war ? peace_score(pl, ai, h, now) : 0;
        if (p <= -1000) { *hard = "ds_tr_r_soon"; return -1000; }
        if (ally) {
            if (!war) p = (g_opinion[ai][h] - 20) / 2;
            p -= 15;
            if (lead && lead != h && relation_of(h, lead) == REL_ENEMY) p += 15;
        }
        s += p;
    }
    return s;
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
// an accepted treaty carried out (every PC, the simulation's thread): stances first, then the tributes
internal void treaty_carry_out(const struct treaty *t) {
    uint32_t now = game_time();
    int ally = 0, peace = 0;
    for (int i = 0; i < t->n; i++) ally |= t->item[i].kind == TI_ALLIANCE, peace |= t->item[i].kind == TI_PEACE;
    if (ally || peace) tr_relation(t->from, t->to, ally ? REL_ALLIED : REL_NEUTRAL, now);
    for (int i = 0; i < t->n; i++) {
        const struct treaty_item *it = &t->item[i];
        int other = it->by == t->from ? t->to : t->from;
        switch (it->kind) {
        case TI_WAR:
            if (mod_ai(it->by)) declare_war(it->by, it->third, now);   // diplo.c's: its bookkeeping, its line
            else relation_war(it->by, it->third);
            break;
        case TI_VASSAL:
            tr_relation(it->by, other, REL_ALLIED, now);
            g_lord[it->by] = other;
            g_lord_since[it->by] = now ? now : 1;
            break;
        case TI_TRIBUTE: tr_pay(it->by, other, it->res, it->amount); break;
        case TI_TRIBUTE_MIN:
            if (!tr_pay(it->by, other, it->res, it->amount)) break;
            for (int k = 0; k < TREATY_PAYS; k++) {
                if (g_tr_pay[k].left) continue;
                g_tr_pay[k].from = it->by, g_tr_pay[k].to = (uint8_t)other, g_tr_pay[k].res = it->res;
                g_tr_pay[k].amount = it->amount, g_tr_pay[k].left = TREATY_MINUTES - 1, g_tr_pay[k].next = now + 60000;
                break;
            }
            break;
        }
    }
    for (int s = 0; s < 2; s++) {   // a deal made: goodwill
        int a = s ? t->to : t->from, b = s ? t->from : t->to;
        if (mod_ai(a)) opinion_add(a, b, 5);
    }
}

// the tributes each minute (diplo_safe_point: every PC, by game time): paid while both are in, not at war with each
// other and the giver has it - else ended, a line for those at this PC
internal void treaty_pays(void) {
    uint32_t now = game_time();
    for (int k = 0; k < TREATY_PAYS; k++) {
        if (!g_tr_pay[k].left || now < g_tr_pay[k].next) continue;
        int f = g_tr_pay[k].from, to = g_tr_pay[k].to;
        ee_player *pf = player_at(f), *pt = player_at(to);
        int ok = pf && pt && !is_out(pf) && !is_out(pt) && relation_of(f, to) != REL_ENEMY && relation_of(to, f) != REL_ENEMY
                 && tr_pay(f, to, g_tr_pay[k].res, g_tr_pay[k].amount);
        if (!ok) {
            g_tr_pay[k].left = 0;
            char line[200];
            struct treaty_item it = { TI_TRIBUTE_MIN, (uint8_t)f, g_tr_pay[k].res, 0, g_tr_pay[k].amount };
            char what[120];
            treaty_item_text(&it, what, sizeof what);
            snprintf(line, sizeof line, "%s: %s (%s)", word("ds_tr_pay_ended"), what, pf ? player_name(pf) : "?");
            int me = own_player();
            if (me == f) talk_note(to, line); else if (me == to) talk_note(f, line);
            if (g_log) fprintf(g_log, "# treaty: P%d's tribute each minute to P%d ended at %.1f min\n", f, to, now / 60000.0);
            continue;
        }
        g_tr_pay[k].left--;
        g_tr_pay[k].next += 60000;
    }
}

// the tribute that would tip a refusal by the score alone: the points missing (and one more) at the AI's worth of a
// tribute, rounded up to 50, in the resource the proposer has most of (gold when alike)
internal int tr_price(float s, ee_player *pf, ee_player *pt, int *res) {
    *res = 5;
    for (int r = 2; r < 7; r++) if (player_get_stock(pf, r) > player_get_stock(pf, *res)) *res = r;
    return ((int)((1.0f - s) * tribute_worth(pt)) + 49) / 50 * 50;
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
        int capit = g_offer_kind[p][h] == 1;
        if (t->op == TR_OFFER_ACCEPT) {
            offer_accept(p, h, now);
            if (g_log) fprintf(g_log, "# treaty: P%d accepts P%d's %s at %.1f min\n", h, p, capit ? "capitulation" : "offer", now / 60000.0);
        } else {
            g_offer_t[p][h] = 0;
            if (capit) memset(g_promise[p], 0, sizeof g_promise[p]);
            else g_offer_ignored[p][h]++;   // (the next offer later, as for one left unanswered)
            hist_refused(h, p);
            opinion_add(p, h, -3);
            snprintf(line, sizeof line, "%s", word("ds_tr_rejected"));
            talk_note_for(h, p, line);
            if (g_log) fprintf(g_log, "# treaty: P%d rejects P%d's %s at %.1f min\n", h, p, capit ? "capitulation" : "offer", now / 60000.0);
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
    g_tr_pend[h][p].at = 0;
    os_atomic_inc(&g_tr_pend_seq);
    treaty_text(&pend, what, sizeof what);
    char ev[900];
    if (mod_ai(p) && h == own_player()) {   // the AI's memory of its exchange with him (the language model)
        tsub(ev, sizeof ev, t->op == TR_REJECT ? "ev_treaty_they_rejected" : "ev_treaty_they_accepted", pp, ph, "treaty", what, NULL);
        llm_happened(p, "%s", ev);
    }
    if (t->op == TR_REJECT) {
        g_tr_n[2]++;
        tr_answer(p, h, word("ds_tr_refused"), 0, 0);
        for (int i = 0; i < pend.n; i++)
            if (pend.item[i].kind == TI_PEACE || pend.item[i].kind == TI_ALLIANCE) { hist_refused(h, p); break; }
        if (mod_ai(p)) opinion_add(p, h, -3);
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
    treaty_carry_out(&pend);
    snprintf(line, sizeof line, "%s: %s", word("ds_tr_accepted"), what);
    tr_answer(p, h, line, 1, 0);
    if (g_log) fprintf(g_log, "# treaty: P%d accepts P%d's at %.1f min: %s\n", h, p, now / 60000.0, what);
}

// an AI's answer carried out (yes: accepted; words: the language model's are its answer, else its personality's line)
internal void tr_decided(const struct treaty *t, int yes, int words, const char *refusal, const char *what) {
    ee_player *pf = player_at(t->from), *pt = player_at(t->to);
    char line[800];
    int ally = 0, peace = 0;
    for (int i = 0; i < t->n; i++) ally |= t->item[i].kind == TI_ALLIANCE, peace |= t->item[i].kind == TI_PEACE;
    if (yes) {
        g_tr_n[1]++;
        treaty_carry_out(t);
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_accepted"), what);
        tr_answer(t->from, t->to, line, 1, 0);
        if (ally && !words) persona_say(pt, L_OFFER_ACCEPTED, pf, NULL);
        else if (peace && !words) persona_say(pt, L_PEACE_ACCEPT, pf, NULL);
        return;
    }
    g_tr_n[2]++;
    tr_answer(t->from, t->to, refusal, 0, 0);
    if ((ally || peace) && !words) persona_say(pt, L_PEACE_REFUSE, pf, NULL);
    if (ally || peace) hist_refused(t->to, t->from);
}
// the rules' answer to a proposal to an AI (every PC alike)
internal void treaty_rules_answer(const struct treaty *t, const char *what) {
    ee_player *pf = player_at(t->from), *pt = player_at(t->to);
    const char *hard = NULL;
    float s = treaty_score(t, t->to, &hard);
    char line[800] = "";
    if (hard) snprintf(line, sizeof line, "%s: %s", word("ds_tr_refused"), word(hard));
    else if (s <= 0) {
        int res = 5, price = tr_price(s, pf, pt, &res);
        snprintf(line, sizeof line, "%s (%s: %d %s)", word("ds_tr_refused"), word("ds_tr_price"), price, word(k_tr_res[res]));
    }
    tr_decided(t, s > 0, 0, line, what);
    if (g_log) fprintf(g_log, "# treaty: P%d to P%d at %.1f min: %s - score %.1f%s%s: %s\n", t->from, t->to, game_time() / 60000.0, what, s,
                       hard ? ", " : "", hard ? hard : "", s > 0 ? "accepted" : "refused");
}
// the local player's proposal to AI t->to put to its language model (llm_treaty), the rules' verdict as advice: 1 it
// decides (g_tr_llm[t->to] waits for its answer), 0 the rules decide - no model deciding, or a refusal the rules call
// hard while the model is bound by them
internal int treaty_to_model(const struct treaty *t, const char *what) {
    ee_player *pf = player_at(t->from), *pt = player_at(t->to);
    const char *hard = NULL;
    float s = treaty_score(t, t->to, &hard);
    char verdict[300], price[64];
    if (hard && !llm_unbound()) return 0;
    if (hard) tsub(verdict, sizeof verdict, "treaty_never", pt, pf, "reason", word(hard), NULL);
    else if (s > 0) tsub(verdict, sizeof verdict, "treaty_good", pt, pf, NULL);
    else {
        int res = 5, n = tr_price(s, pf, pt, &res);
        snprintf(price, sizeof price, "%d %s", n, word(k_tr_res[res]));
        tsub(verdict, sizeof verdict, "treaty_short", pt, pf, "price", price, NULL);
    }
    if (!llm_treaty(t->to, t->from, what, verdict)) return 0;
    g_tr_llm[t->to].t = *t;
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
    if (ai < 1 || ai > 15 || !g_tr_llm[ai].at) return -1;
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
    tr_decided(&t, yes, words, word("ds_tr_refused"), what);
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
    g_tr_n[0]++;
    if (own_player() == t->from) {   // the proposer's own line in the talk: the answer follows it
        snprintf(line, sizeof line, "%s %s", word("ds_tr_you_propose"), what);
        talk_note(t->to, line);
    }
    if (bad) {
        g_tr_n[3]++;
        snprintf(line, sizeof line, "%s: %s", word("ds_tr_impossible"), word(bad));
        tr_answer(t->from, t->to, line, 0, 0);
        if (g_log) fprintf(g_log, "# treaty: P%d to P%d: %s - not possible (%s)\n", t->from, t->to, what, bad);
        return;
    }
    if (!mod_ai(t->to)) {   // a human answers himself: it waits for him
        g_tr_pend[t->to][t->from].t = *t;
        g_tr_pend[t->to][t->from].at = game_time() ? game_time() : 1;
        os_atomic_inc(&g_tr_pend_seq);
        if (own_player() == t->to) {
            snprintf(line, sizeof line, "%s %s %s", player_name(pf), word("ds_in_proposes"), what);
            talk_note(t->from, line);
            // the game's own diplomacy screen: his stance set allied accepts it (treaty_requests) - while it can be set
            int stance = !g_set.diplomacy_screen && relation_of(t->to, t->from) != REL_ALLIED;
            snprintf(line, sizeof line, "%s %s%s%s", player_name(pf), word(stance ? "ds_in_proposes_stance" : "ds_in_proposes_see"),
                     stance ? " " : "", stance ? what : "");
            block_line(t->to, line);
        }
        if (g_log) fprintf(g_log, "# treaty: P%d to P%d (human) at %.1f min: %s - waits for the answer\n", t->from, t->to, game_time() / 60000.0, what);
        return;
    }
    if (t->from == own_player() && !g_tr_llm[t->to].at && treaty_to_model(t, what)) return;
    treaty_rules_answer(t, what);
}

// A STANCE SET ALLIED BY ONE SIDE (game/neutral.c's asked; diplo_safe_point, every PC alike): the answer to the other's
// proposal or standing offer, else a proposal of peace (at war) or an alliance (neutral)
internal void treaty_requests(void) {
    uint32_t now = game_time();
    for (int a = 1; a < 16; a++)
        for (int b = 1; b < 16; b++) {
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

// A WAR DECLARED (the screen's Declare war, every PC): one-sided, no answer - at war both ways, begun by t->from
// (game/neutral.c; one way in a scenario, as the game's own stance); diplo.c's diplo_tick sees an AI attacked as ever
internal void treaty_war_seen(const struct treaty *t) {
    int a = t->from, b = t->to;
    if (TEAMS_LOCKED || a == b || is_out(player_at(a)) || is_out(player_at(b)) || relation_of(a, b) == REL_ENEMY) return;
    if (g_rel_two_sided) relation_war(a, b); else relation_set(a, b, REL_ENEMY);
    char line[200];
    snprintf(line, sizeof line, "%s %s", player_name(player_at(a)), word("ds_declares_war"));
    talk_note_for(a, b, line);
    if (g_log) fprintf(g_log, "# treaty: P%d declares war on P%d at %.1f min\n", a, b, game_time() / 60000.0);
}

// the message carried out (every PC): a proposal answered by the rules, or "what would it take" asked
internal void treaty_msg_seen(int from_slot, const uint8_t *data, int n) {
    struct treaty t;
    if (n != (int)sizeof t) return;
    memcpy(&t, data, sizeof t);
    ee_player *pf = player_at(t.from), *pt = player_at(t.to);
    if (!pf || !pt || t.from > 15 || t.to > 15 || t.n > TREATY_ITEMS) return;
    if (g_mp && player_get_msg_id(pf) != from_slot) {   // a PC speaks for its own player only
        if (g_log) fprintf(g_log, "# treaty: from slot %d for P%d - not its player, dropped\n", from_slot, t.from);
        return;
    }
    char what[600], line[800];
    if (t.op == TR_WAR) { treaty_war_seen(&t); return; }
    treaty_text(&t, what, sizeof what);
    const char *bad = treaty_check(&t);
    if (t.op >= TR_ACCEPT) { treaty_answer_seen(&t); return; }
    if (!bad && !mod_ai(t.to) && t.op == TR_ASK) bad = "ds_tr_r_human";
    if (t.op == TR_ASK) {
        const char *hard = NULL;
        float s = bad ? -1000 : treaty_score(&t, t.to, &hard);
        int price = 0, res = 5;
        if (!bad && !hard && s <= 0) price = tr_price(s, pf, pt, &res);
        if (bad || hard) snprintf(line, sizeof line, "%s: %s", word("ds_tr_impossible"), word(bad ? bad : hard));
        else if (s > 0) snprintf(line, sizeof line, "%s", word("ds_tr_would_accept"));
        else snprintf(line, sizeof line, "%s: %d %s", word("ds_tr_price"), price, word(k_tr_res[res]));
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
    memset(g_tr_pay, 0, sizeof g_tr_pay);
    memset(g_tr_answer, 0, sizeof g_tr_answer);
    memset(g_tr_n, 0, sizeof g_tr_n);
    memset(g_tr_pend, 0, sizeof g_tr_pend);
    memset(g_tr_llm, 0, sizeof g_tr_llm);
    os_atomic_inc(&g_tr_game);
}
internal void treaty_install(void) { mod_msg_on(MOD_MSG_TREATY, treaty_msg_seen); }

// treaty: counts and the tributes each minute running
internal void cmd_treaty(char *out, const char *args) {
    (void)args;
    REPLY("proposals %u: accepted %u, refused %u, not possible %u\n", g_tr_n[0], g_tr_n[1], g_tr_n[2], g_tr_n[3]);
    char what[600];
    for (int a = 1; a < 16; a++)
        for (int b = 1; b < 16; b++)
            if (g_tr_pend[a][b].at) {
                treaty_text(&g_tr_pend[a][b].t, what, sizeof what);
                REPLY("  waiting for P%d since %.1f min, from P%d: %s\n", a, g_tr_pend[a][b].at / 60000.0, b, what);
            }
    for (int k = 0; k < TREATY_PAYS; k++)
        if (g_tr_pay[k].left) REPLY("  P%d -> P%d: %d of res %d each minute, %d left, next at %.1f min\n", g_tr_pay[k].from, g_tr_pay[k].to,
                                    g_tr_pay[k].amount, g_tr_pay[k].res, g_tr_pay[k].left, g_tr_pay[k].next / 60000.0);
}
