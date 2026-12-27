// THE CLAIM ON ANOTHER'S MINE (the player 2026-12-16: "this is maybe something for the new diplomacy system? 'you have a
// territory/mine we want' or something like this, causing natural friction once no free territories are left"; on the
// design below: "yes"). Until now an AI without a mine left to settle just went short: its opinions and its wars knew
// deeds and strengths only, nobody's land. Now it CLAIMS a mine another player holds:
// - STARTS when its shares have wanted LC_SHORT citizens more at a resource's mines than all its mines have places
//   (work.c MINES SHORT, by resource; LC_SHORT_NONE with none at all) for LC_MIN minutes, and no mine of it is left to
//   settle: none in a territory its citizens may work (work.c wk_cost), and none it could reach by claims of its own
//   over land from what it holds (territories nobody holds or lives in - lc_reach).
// - WHICH: of the mines of that resource it has explored, one another player holds - a Town Center, Capitol or
//   Settlement of theirs that it has seen within TV_ADROP_R tiles, else a building of theirs that holds the mine's
//   territory (territories.c TV_HOLDS) - beside its reach or across the water from what it holds; the one nearest to a
//   drop site of its, an ally's counted twice as far. Not its lord's nor a vassal's, not one it hasn't met. A claim
//   stands as long as its mine does: no jumping from one to the next.
// - ENDS when it hasn't been short for LC_CALM minutes, those it was counted against (short_min: a minute short one up,
//   else one down - what an AI needs of a resource comes and goes: counted in a row, with the same few minutes both ways,
//   half of 75 claims in 6 games of 140 minutes were over within 8); when it has had a mine left to settle or the holder
//   has had the mine no longer for LC_GONE minutes; at once with the holder out, its lord or its vassal.
// What it does with it, once a minute (lc_pass, lc_demand - diplo.c's minute, alike on every PC):
// - SPEAKS ONLY WHERE IT CAN BE ANSWERED (the player 2026-12-16: "the ai now spams the mine messages, and the flare also
//   gets a bit anyoing. its probably usless for alredy enemies. for peace, maybe always combine it with a demand?"; on
//   the rules here: "yes, go ahead"). Until then it said so every 15 minutes with a flare, whatever the two were to each
//   other: 54 times in one player's game, never with a demand, one AI complaining of iron while its trades asked for
//   gold. Now its words come with an offer or a demand, one of each a claim (lc_st.told), and only while it is short of
//   the resource in the bank too (lc_bank: the citizens without a place alone are no need). An enemy hears nothing: there
//   the claim only aims its attacks. An ally and one too strong to threaten get the offer alone.
// - TRADES: its own trade offers are for the claimed resource and go to the holder first (trade.c trade_offer,
//   trade_pass). The first to the holder names the mine (line claim_mine, {claim} the resource); a human holder gets
//   no other offer for that resource from it until a deal and its rest are over (lc_open).
// - DEMANDS: at peace with the holder and the claim LC_DEMAND_MS old - with a human it hasn't offered a trade yet,
//   having nothing to spare or disliking them, twice that -, it threatens (treaty.c AN AI THREATENS): the
//   claimed resource, or war (line threaten_over_mine; a human's minimap flares at the mine, the claim's only flare) - not
//   while the peace is paid for or held by anything else that keeps
//   one (diplo.c peace_kept), not while at war with someone no weaker than itself. The chance a minute is a broken
//   peace's, (100 - loyalty) x aggression / 100000, times its personality's attitude.claim_<role>, and its patience wears
//   thin: twice that once the claim is twice LC_DEMAND_MS old, three times at three times. Refused and meant,
//   the war follows as from any threat.
// - ONE AFTER THE OTHER: a human hears no offer and no demand of a claim within LC_APART_MS of another's.
// - THE WAR FOR IT (the player 2026-12-16, to the second step: "go ahead with the second step"): the claim LC_DEMAND_MS old
//   and no deal holding it, the share of its peaces with the holder it ends grows by the personality's attitude.claim_<role>
//   x attitude.claim_war (mod/computer.eeai end_peace, by me.claim_minutes: lc_minutes; its threat first as before any such war).
//   At war with the holder, however it began, its force goes for the mine: the enemy buildings in the mine's territory count
//   LC_ATTACK times where the shares are dealt (territories.c etw), and a push from beside it goes there before any richer
//   neighbour (stations.c; across the water too, with no enemy beside it by land). Never with attitude.attack_<role> 0.
//   Why none goes there most minutes of such a war (560 looked at): under SN_PUSH_MIN soldiers beside it (30%), no territory
//   of its beside it (18%), enemy soldiers in its own (25%), too weak (the mine often lies in their town) - as for any push.
//   Tried and left out: calling the others from beside it with fewer soldiers (2 calls in 20 games), a mine in a town of
//   theirs counted three times as far (no more pushes, no more mines won).
//   The ground cleared, the push holds it until a building of its stands there, as after any push, and the claim ends as
//   the holder has the mine no more.
// - SETTLED for LC_EASE_MS by any treaty in which the holder gives it some of that resource, while the holder gives it a
//   share of its income, and after it gave in to a demand: no word and no demand meanwhile; then it may offer and demand once again.
// HEMMED IN (the player 2026-12-27: "the ai's once again archived world peace"; to rivals that fight over land once none is
// free: "yes"): whose land lies round an AI's, once a minute (lc_hem_look). Of the land territories beside what it holds or
// could still come to - over land from there, or across the water from what it holds - the share each other player holds,
// by the buildings of theirs it knows; the free ones count in the whole. So the share is small while land is left and
// grows as it runs out, without a number at which it begins. What it makes of it is its personality's:
// me.hemmed_by(p), mod/computer.eeai's hunger(p) - in its peaces, its wars and the alliances it seeks. Saved.
// It is no part of its opinion (the player: deeds count there, ai/memory.c): the diplomacy screen shows it beside its
// role for you, the texts ask me.claim(them).
// What it costs (2026-12-16, docs/testing.md): with every AI claiming, more wars and a quarter fewer mines at minute 140 on
// Continental - for all alike; two claiming AIs of four do no worse than the two others. The friction wanted, not a weaker AI.
// Tests: diplo claim A (its shortages, what it could still settle, its claim and why it demands nothing), diplo
// claim A B RES (a claim on B's nearest mine of it at once, without the shortage); "# claim:" lines.
#define LC_SHORT 4            // citizens wanted at a resource's mines beyond their places
#define LC_SHORT_NONE 2       // ... with no place at one at all
#define LC_MIN 4              // the minutes short of it before a claim
#define LC_CALM 10            // ... at most: not short for that long the claim ends
#define LC_GONE 3             // minutes in a row without the claim's other reasons before it ends
#define LC_APART_MS 300000u   // between two claims' words to one human
#define LC_DEMAND_MS 600000u  // a claim this old may become a demand
#define LC_EASE_MS 1800000u   // a deal for the resource holds it this long
#define LC_TEST 1             // lc_st.test: made by the pipe, its reasons not asked
#define LC_OFFERED 1          // lc_st.told: its trade offer that names the mine made
#define LC_DEMANDED 2         // ... its demand

internal struct lc_st {
    uint32_t since, said, eased;        // the claim's start; its last offer or demand; the last deal for it (0: none)
    short x, y;                         // the mine
    uint8_t res, j, gone, test;         // the resource (0: no claim), its holder; minutes without its reason
    uint8_t short_min[7], told;         // the minutes short of places at each resource's mines, those it wasn't taken off (LC_CALM at most); LC_OFFERED, LC_DEMANDED
    uint16_t claims, demands, deals;    // the pipe's counts
    uint16_t ripe, pad2;                // the minutes a demand was possible, this claim's (the log's)
} g_lc[PLAYER_SLOTS];   // (saved with the game)

struct lc_hold { ivec2 p; uint16_t terr; uint8_t j, drop; };   // a building another player holds ground with: drop 1 a Town Center, Capitol or Settlement
#define LC_HOLDS 2048
internal struct lc_hold g_lc_hold[LC_HOLDS];
internal int g_lc_nhold;
internal uint8_t g_lc_reach[WK_T];
// the other players' buildings that hold land and the AI knows of: an enemy's in sight or remembered; its memory
// (intel.c) keeps enemies' alone, so of one it is at peace with what it has explored, as territories.c's view does; by
// the mine it claims all of the holder's: known since the claim - a peace ended would make it forget what it knew in it
internal void lc_holders(ee_player *pl) {
    const struct lc_st *c = &g_lc[pslot(player_get_index(pl))];
    g_lc_nhold = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && g_lc_nhold < LC_HOLDS; ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        int j = o ? player_get_index(o) : 0, t = unit_type_get_id(it.td);
        if (j <= 0 || j > PLAYERS_MAX || o == pl || !unit_alive(u) || !unit_on_map(u) || is_wall(t) || !class_is_building(unit_type_get_class_id(it.td))) continue;
        int drop = t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || t == UT(B_SETTLEMENT);
        if (!drop && !tv_holder(u, it.td)) continue;
        ivec2 p = unit_get_tile(u);
        int known = c->res && c->j == j && (drop ? ivec2_dist2(p, iv2(c->x, c->y)) <= TV_ADROP_R * TV_ADROP_R : ter_near(p.x, p.y) == ter_near(c->x, c->y));
        if (!known && (is_enemy(pl, o) ? !seen_by(u, pl) : !is_ally(pl, o) && !explored_by(u, pl))) continue;
        struct lc_hold *h = &g_lc_hold[g_lc_nhold++];
        h->p = p, h->terr = (uint16_t)ter_near(p.x, p.y), h->j = (uint8_t)j, h->drop = (uint8_t)drop;
    }
}
// the land territories it holds and those its claims could come to from there over land: nobody's, no enemy seen in them
internal int lc_reach(struct tv_st *s) {
    static uint16_t q[WK_T];
    int n = s->n < WK_T ? s->n : WK_T, nq = 0;
    memset(g_lc_reach, 0, sizeof g_lc_reach);
    for (int r = 0; r < n; r++) if (!g_ter.t[r].water && s->t[r].role != TVR_NONE) g_lc_reach[r] = 1, q[nq++] = (uint16_t)r;
    for (int i = 0; i < nq; i++)
        for (int k = 0; k < g_ter.t[q[i]].nbn; k++) {
            unsigned o = g_ter.nb[g_ter.t[q[i]].nb0 + k].to;
            if (o >= (unsigned)n || g_lc_reach[o] || g_ter.t[o].water || s->t[o].ebld || s->t[o].abld || s->t[o].state != TV_QUIET) continue;
            g_lc_reach[o] = 2, q[nq++] = (uint16_t)o;
        }
    return nq;
}
internal int lc_near_own(unsigned idx, ivec2 p) {   // the squared distance to its nearest drop site
    int d = 0x7FFFFFFF;
    for (int k = 0; k < g_tv_odrop_n[idx]; k++) { int e = ivec2_dist2(g_tv_odrop[idx][k], p); if (e < d) d = e; }
    return d;
}
// who holds the mine at p but AI idx (0: nobody it knows of): the nearest drop site in reach of it, else the nearest
// building that holds its territory
internal int lc_holder(unsigned idx, ivec2 p) {
    int best = 0, bd = TV_ADROP_R * TV_ADROP_R + 1;
    if (lc_near_own(idx, p) < bd) return 0;   // a mine of its own, or one it shares
    for (int k = 0; k < g_lc_nhold; k++) { int d = ivec2_dist2(g_lc_hold[k].p, p); if (g_lc_hold[k].drop && d < bd) bd = d, best = g_lc_hold[k].j; }
    if (best) return best;
    unsigned t = ter_near(p.x, p.y);
    bd = 0x7FFFFFFF;
    for (int k = 0; k < g_lc_nhold; k++) { int d = ivec2_dist2(g_lc_hold[k].p, p); if (g_lc_hold[k].terr == t && d < bd) bd = d, best = g_lc_hold[k].j; }
    return best;
}
// HEMMED IN: [ai][j] the percent of the land round AI ai's that j holds
internal uint8_t g_lc_hem[PLAYER_SLOTS][PLAYER_SLOTS];
internal void lc_hem_look(ee_player *pl, int ai, uint32_t now) {
    static uint8_t by[WK_T];
    struct tv_st *s = &g_tv[ai];
    int n = s->n < WK_T ? s->n : WK_T, held[PLAYER_SLOTS] = { 0 }, all = 0, open = 0;
    memset(g_lc_hem[ai], 0, sizeof g_lc_hem[ai]);
    memset(by, 0, sizeof by);
    lc_holders(pl);
    lc_reach(s);
    for (int drop = 1; drop >= 0; drop--)   // (a territory of two: the one with a Town Center, Capitol or Settlement in it)
        for (int k = 0; k < g_lc_nhold; k++) {
            const struct lc_hold *h = &g_lc_hold[k];
            if (h->drop == drop && h->terr < n && !by[h->terr]) by[h->terr] = h->j;
        }
    for (int r = 0; r < n; r++) {
        if (g_ter.t[r].water || g_lc_reach[r] == 1) continue;
        int beside = g_lc_reach[r] || wk_across_held(s, (unsigned)r);
        for (int k = 0; k < g_ter.t[r].nbn && !beside; k++) { unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to; beside = o < (unsigned)n && g_lc_reach[o]; }
        if (!beside) continue;
        if (by[r]) held[pslot(by[r])]++, all++;
        else if (s->t[r].state == TV_QUIET) open++, all++;
    }
    for (int j = 1; j < PLAYER_SLOTS && all; j++) g_lc_hem[ai][j] = (uint8_t)(held[j] * 100 / all);
    if (!g_log || now / 60000u % 10) return;
    fprintf(g_log, "# land: P%d at %.1f min: %d territories beside its own, %d free; held by", ai, now / 60000.0, all, open);
    for (int j = 1; j < PLAYER_SLOTS; j++) if (held[j]) fprintf(g_log, " P%d %d%%", j, g_lc_hem[ai][j]);
    fprintf(g_log, "\n");
}
internal int lc_hemmed(int ai, int j) { return g_lc_hem[pslot(ai)][pslot(j)]; }
// may AI ai claim anything of player j (not of its lord or vassal, nor of one above or below it: A VASSAL'S VASSAL)
internal int lc_may(int ai, int j) {
    ee_player *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    return pj && j != ai && !is_out(pj) && have_met(ai, j) && g_lord[ai] != j && g_lord[j] != ai && !lord_and_vassal(ai, j);
}
// the mines of resource res AI ai has explored: how many it could still settle (*left), and the one to claim (its
// place and holder; 0 none) - only: of that holder alone (0: anyone's). lc_holders and lc_reach before it
internal int lc_look(ee_player *pl, int ai, int res, int only, int *left, ivec2 *at) {
    struct tv_st *s = &g_tv[ai];
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, best = 0;
    float bd = 0;
    *left = 0;
    for (int k = 0; k < g_ter.nsite && size; k++) {
        if (g_ter.site[k].res != res) continue;
        ivec2 p = iv2(g_ter.site[k].x, g_ter.site[k].y);
        unsigned t = ter_near(p.x, p.y);
        ee_unit *u = t < (unsigned)s->n && t < WK_T ? wk_tile_site(map, size, p.x, p.y, res) : NULL;
        if (!u || !explored_by(u, pl)) continue;
        int dn = lc_near_own((unsigned)ai, p);
        if (dn <= TV_ADROP_R * TV_ADROP_R) continue;   // it has a drop site there
        int j = lc_holder((unsigned)ai, p);
        if (!j) {
            if ((g_lc_reach[t] || wk_cost(s, t)) && !wk_danger((unsigned)ai, p)) ++*left;
            continue;
        }
        if (!lc_may(ai, j) || (only && j != only)) continue;
        int near_it = g_lc_reach[t] || wk_across_held(s, t);
        for (int q = 0; q < g_ter.t[t].nbn && !near_it; q++) { unsigned o = g_ter.nb[g_ter.t[t].nb0 + q].to; near_it = o < WK_T && g_lc_reach[o]; }
        if (!near_it && !only) continue;
        float d = sqrtf((float)dn) * (is_ally(pl, player_at(j)) ? 2 : 1);
        if (!best || d < bd) best = j, bd = d, *at = p;
    }
    return best;
}
internal int lc_eased_now(const struct lc_st *c, int ai, uint32_t now) {
    return (c->eased && now >= c->eased && now - c->eased < LC_EASE_MS) || treaty_share_of(c->j, ai) || threat_paid(ai, c->j, now);
}
// the resource AI ai claims a mine of from player j (0: no claim on them), for the trades, the threats, the texts
internal int lc_res(int ai, int j) { return ai > 0 && ai < PLAYER_SLOTS && g_lc[ai].res && g_lc[ai].j == j ? g_lc[ai].res : 0; }
internal int lc_of(int ai, int *res) { *res = ai > 0 && ai < PLAYER_SLOTS ? g_lc[ai].res : 0; return *res ? g_lc[ai].j : 0; }   // its holder and the resource
// is AI ai short of resource res in the bank, as its trades see it (a test's claim: taken to be)
internal int lc_bank(int ai, int res) { return g_trade.short_min[pslot(ai)][res] >= TRADE_SHORT_MIN || (g_lc[pslot(ai)].test && g_lc[pslot(ai)].res == res); }
// human h heard a claim's offer or demand, from whomever, within LC_APART_MS (an AI: never too much)
internal int lc_apart(int h, uint32_t now) {
    if (mod_ai(h)) return 0;
    for (int a = 1; a < PLAYER_SLOTS; a++) if (g_lc[a].res && g_lc[a].j == h && g_lc[a].said && now >= g_lc[a].said && now - g_lc[a].said < LC_APART_MS) return 1;
    return 0;
}
// may AI ai's trade offer to player j name the mine it claims of them now
internal int lc_open(int ai, int j, uint32_t now) {
    return lc_res(ai, j) && !(g_lc[ai].told & LC_OFFERED) && !lc_eased_now(&g_lc[ai], ai, now) && !lc_apart(j, now);
}
internal void lc_offered(int ai, uint32_t now) { g_lc[pslot(ai)].told |= LC_OFFERED, g_lc[pslot(ai)].said = now ? now : 1; }
// the resource a threat of AI ai's to player j may ask for its claim (0: none, or asked already, or it has enough of it)
internal int lc_ask(int ai, int j) {
    int r = lc_res(ai, j);
    return r && !(g_lc[ai].told & LC_DEMANDED) && lc_bank(ai, r) ? r : 0;
}
// ... it does: a human's minimap flares at the mine (the flare's own message comes with it on every PC alike)
internal void lc_asked(int ai, uint32_t now) {
    struct lc_st *c = &g_lc[pslot(ai)];
    ee_player *pj = player_at(c->j);
    int at[2] = { c->x, c->y };
    c->told |= LC_DEMANDED, c->said = now ? now : 1;
    if (pj && !mod_ai(c->j)) flare_add(player_flares_at(pj), at, 3, pj, -1, 1);
}
// a treaty carried out brings AI ai amount of resource res from j
internal void lc_deal(int ai, int j, int res) {
    if (!res || lc_res(ai, j) != res) return;
    uint32_t now = game_time();
    g_lc[ai].eased = now ? now : 1, g_lc[ai].told = 0;
    if (g_lc[ai].deals < 60000) g_lc[ai].deals++;
    if (g_log) fprintf(g_log, "# claim: P%d at %.1f min: a deal with P%d brings it %s - its claim rests\n", ai, now / 60000.0, j, k_trade_res[res]);
}
internal void lc_end(int ai, uint32_t now, const char *why) {
    struct lc_st *c = &g_lc[ai];
    if (g_log) fprintf(g_log, "# claim: P%d at %.1f min: its claim on P%d's %s mine at %d,%d is over after %.0f min (a demand possible for %d): %s\n", ai, now / 60000.0, c->j,
                       k_trade_res[c->res], c->x, c->y, (now - c->since) / 60000.0, c->ripe, why);
    c->res = c->j = c->gone = c->test = c->told = 0, c->since = c->said = c->eased = 0, c->ripe = 0;
}
internal void lc_begin(int ai, int j, int res, ivec2 at, uint32_t now, int test) {
    struct lc_st *c = &g_lc[ai];
    c->res = (uint8_t)res, c->j = (uint8_t)j, c->x = (short)at.x, c->y = (short)at.y, c->since = now ? now : 1;
    c->said = c->eased = 0, c->gone = c->told = 0, c->test = (uint8_t)test;
    if (c->claims < 60000) c->claims++;
    if (g_log) fprintf(g_log, "# claim: P%d at %.1f min claims P%d's %s mine at %d,%d (%s, its %s, opinion %.0f): short of places at %s mines for %d min (%d citizens beyond %d places)\n",
                       ai, now / 60000.0, j, k_trade_res[res], at.x, at.y, relation_of(ai, j) == REL_ENEMY ? "at war" : relation_of(ai, j) == REL_ALLIED ? "allied" : "at peace",
                       regard_role_key(ai, j), g_opinion[ai][j], k_trade_res[res], c->short_min[res], g_wk[ai].mine_short_of[res], g_wk[ai].places[res]);
}
// each AI's minute
internal void lc_pass(ee_player *pl, int ai, uint32_t now) {
    struct lc_st *c = &g_lc[pslot(ai)];
    struct tv_st *s = &g_tv[pslot(ai)];
    if (!pl || !mod_ai(ai) || !g_ai_diplomacy || TEAMS_LOCKED || scenario_game() || GAME_AI(ai) || !ter_ready() || !s->n || s->version != g_ter.version) return;
    lc_hem_look(pl, ai, now);
    int res = 0;
    for (int r = 4; r < 7; r++) {
        int n = g_wk[ai].mine_short_of[r];
        uint8_t *m = &c->short_min[r];
        *m = n >= LC_SHORT || (n >= LC_SHORT_NONE && !g_wk[ai].places[r]) ? (uint8_t)(*m < LC_CALM ? *m + 1 : LC_CALM) : (uint8_t)(*m ? *m - 1 : 0);
        int b = lc_bank(ai, r), bb = res && lc_bank(ai, res);   // (what it lacks in the bank too before what only its citizens want)
        if (*m >= LC_MIN && (!res || b > bb || (b == bb && n > g_wk[ai].mine_short_of[res]))) res = r;
    }
    if (!c->res && !res) return;
    int left = 0;
    ivec2 at = iv2(0, 0);
    lc_holders(pl);
    lc_reach(s);
    if (c->res) {
        ee_map *map = game_map();
        int size = map ? (int)map_get_size(map) : 0;
        if (!lc_may(ai, c->j)) { lc_end(ai, now, "its holder is out, its lord or its vassal"); return; }
        lc_look(pl, ai, c->res, 0, &left, &at);
        const char *no = !size || !wk_tile_site(map, size, c->x, c->y, c->res) ? "the mine is empty" :
                         lc_near_own((unsigned)ai, iv2(c->x, c->y)) <= TV_ADROP_R * TV_ADROP_R ? "it works there itself now" : lc_holder((unsigned)ai, iv2(c->x, c->y)) != c->j ? "they hold it no longer" :
                         left && !c->test ? "a mine is left to settle" : NULL;
        c->gone = no ? (uint8_t)(c->gone + 1) : 0;
        if (!no && !c->short_min[c->res] && !c->test) { lc_end(ai, now, "it has places enough"); return; }
        if (c->gone >= LC_GONE) { lc_end(ai, now, no); return; }
        return;
    }
    int j = lc_look(pl, ai, res, 0, &left, &at);
    if (left || !j) return;
    lc_begin(ai, j, res, at, now, 0);
    c->short_min[res] = LC_CALM;
}
// why AI ai makes no demand of its claim's holder now (NULL: it would, *chance per 100000 a minute)
internal const char *lc_demand_why(ee_player *pl, int ai, uint32_t now, double *chance) {
    struct lc_st *c = &g_lc[ai];
    double share;
    const char *why;
    *chance = 0;
    if (!c->res) return "no claim";
    if (c->gone) return "the claim's reason is gone";
    if (c->told & LC_DEMANDED) return "it demanded it already";
    if (!lc_bank(ai, c->res)) return "enough of it in the bank";
    if (now - c->since < LC_DEMAND_MS * (mod_ai(c->j) || (c->told & LC_OFFERED) ? 1 : 2)) return "the claim is too young";
    if (g_tr_pend[c->j][ai].at || g_tr_pend[ai][c->j].at) return "a proposal between the two waits for an answer";
    if (lc_apart(c->j, now)) return "they heard a claim lately";
    if ((why = peace_kept(ai, c->j, now)) != NULL) return why;
    if (lc_eased_now(c, ai, now)) return "a deal holds it";
    if (!threat_may(ai, c->j, now)) return "it threatened them lately";
    if (!regard_attitude(pl, ai, c->j, "claim", &share) || share <= 0) return "not one it sees so (attitude.claim 0)";
    if ((why = peace_front(pl, ai)) != NULL) return why;
    uint32_t age = (now - c->since) / LC_DEMAND_MS;
    *chance = (100 - trait(pl, T_LOYALTY)) * trait(pl, T_AGGRESSION) * share * (age < 1 ? 1 : age > 3 ? 3 : (double)age);
    return NULL;
}
// how long it has claimed a mine of j's that no deal holds and that it hasn't demanded some of yet (-1: none) - the texts'
// me.claim_minutes(p)
internal int lc_minutes(int ai, int j, uint32_t now) {
    const struct lc_st *c = &g_lc[pslot(ai)];
    return !lc_ask(ai, j) || c->gone || lc_eased_now(c, ai, now) ? -1 : (int)((now - c->since) / 60000u);
}
// the territory of the mine it claims of an enemy (-1: none)
internal int lc_target(int ai) {
    const struct lc_st *c = &g_lc[pslot(ai)];
    if (!c->res || relation_of(ai, c->j) != REL_ENEMY) return -1;
    unsigned t = ter_near(c->x, c->y);
    return t < (unsigned)g_ter.n ? (int)t : -1;
}
// its claim on j has become a demand (ai/treaty.c threat_make)
internal void lc_demanded(int ai, int j, uint32_t now) {
    if (g_lc[ai].demands < 60000) g_lc[ai].demands++;
    if (g_lc[ai].eased != (now ? now : 1)) g_lc[ai].told |= LC_DEMANDED;   // (also one for another resource: they had none of it)
    if (g_log) fprintf(g_log, "# claim: P%d at %.1f min: its claim on P%d's %s mine becomes a demand (%d)\n", ai, now / 60000.0, j, k_trade_res[g_lc[ai].res], g_lc[ai].demands);
}
// its move of the minute (1: a demand made) - what it owes by a threat refused goes first
internal int lc_demand(ee_player *pl, int ai, uint32_t now) {
    double chance, bl = 0;
    if (!g_lc[pslot(ai)].res || !mod_ai(ai) || !g_ai_diplomacy || TEAMS_LOCKED || scenario_game() || threat_due(ai) || leave_due(ai)) return 0;
    int j = g_lc[ai].j;
    if (lc_demand_why(pl, ai, now, &chance)) return 0;
    if (g_lc[ai].ripe < 60000) g_lc[ai].ripe++;
    if ((double)(rnd_game32() % 100000u) >= chance) return 0;
    if (persona_value(pl, player_at(j), "attitude.bluff", &bl, NULL, 0) != 1) bl = 0;
    int made = threat_make(ai, j, now, (double)(rnd_game32() % 1000u) < bl * 1000, NULL);
    if (!made) return 0;
    if (made == 2) g_threat_claims[ai] = 1;   // (as its words are written)
    else lc_demanded(ai, j, now);
    return 1;
}
internal void lc_new_game(void) { memset(g_lc, 0, sizeof g_lc), memset(g_lc_hem, 0, sizeof g_lc_hem); }
// the diplomacy screen's word for AI ai's claim on player j: "" none
internal void lc_why(char *out, int cap, int ai, int j) {
    int r = lc_res(ai, j);
    if (r) snprintf(out, (size_t)cap, "%s: %s", word("ds_claims"), word(k_tr_res[r])); else out[0] = 0;
}
// diplo claim A; diplo claim A B RES (4 stone, 5 gold, 6 iron; 0: its claim off)
internal int lc_cmd(char *out, const char *args) {
    int a = 0, b = 0, r = 0, n = sscanf(args, "claim %d %d %d", &a, &b, &r), left = 0;
    uint32_t now = game_time();
    ivec2 at = iv2(0, 0);
    if (n < 1) return 0;
    ee_player *pl = a > 0 && a < PLAYER_SLOTS ? player_at(a) : NULL;
    if (!pl || !mod_ai(a)) { REPLY("error: diplo claim A [B RES] - A an AI of the mod\n"); return 1; }
    if (!ter_ready() || !g_tv[a].n || g_tv[a].version != g_ter.version) { REPLY("P%d: no view of the territories yet\n", a); return 1; }
    struct lc_st *c = &g_lc[a];
    lc_holders(pl);
    int reach = lc_reach(&g_tv[a]);
    if (n == 3) {
        if (c->res) lc_end(a, now, "a test's");
        if (!r) { REPLY("P%d's claim is off\n", a); return 1; }
        if (r < 4 || r > 6 || !lc_may(a, b) || !lc_look(pl, a, r, b, &left, &at)) { REPLY("P%d knows no mine of that kind it could claim of P%d\n", a, b); return 1; }
        lc_begin(a, b, r, at, now, LC_TEST);
    }
    REPLY("P%d's claim (ai/landclaim.c): %d claims, %d demands, %d deals so far; %d territories in its reach, %d buildings of others' that hold land\n", a, c->claims, c->demands, c->deals, reach, g_lc_nhold);
    for (r = 4; r < 7; r++) {
        int j = lc_look(pl, a, r, 0, &left, &at);
        REPLY("  %-5s %3d citizens beyond %3d places, short for %d min; %d mines left to settle; ", k_trade_res[r], g_wk[a].mine_short_of[r], g_wk[a].places[r], c->short_min[r], left);
        if (j) REPLY("another's nearest: P%d's at %d,%d\n", j, at.x, at.y); else REPLY("none of another's beside it\n");
    }
    if (!c->res) { REPLY("  no claim\n"); return 1; }
    double ch;
    const char *why = lc_demand_why(pl, a, now, &ch);
    REPLY("  claims P%d's %s mine at %d,%d for %.1f min%s%s; %s in the bank%s%s\n", c->j, k_trade_res[c->res], c->x, c->y, (now - c->since) / 60000.0, c->test ? " (a test's)" : "",
          lc_eased_now(c, a, now) ? ", at rest: a deal" : "", lc_bank(a, c->res) ? "short of it" : "enough of it", c->told & LC_OFFERED ? ", its offer made" : "", c->told & LC_DEMANDED ? ", its demand made" : "");
    int lt = lc_target(a);
    if (lt >= 0) REPLY("  at war with them: its pushes beside territory %d go there first\n", lt);
    if (why) REPLY("  no demand: %s\n", why); else REPLY("  a demand with %.1f%% a minute\n", ch / 1000.0);
    return 1;
}
