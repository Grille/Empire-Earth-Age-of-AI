// SETTLEMENT UPGRADES (no switch since 2026-11-27, it was [ai_base] garrison_upgrades - the player 2026-11-04: "as long as it only pulls from
// excess wood its a nobrainer"; head-to-head level; [autotest] v_garrison_upgrades). Included
// by eeaimod.c after armies.c (econ.c citizen_free, attack.c raiders_near and unit_goal, cover.c unit_is_built, landing.c,
// expand.c, towns.c: their citizens are theirs).
// The player (2026-11-04): "the ai has huge amounts of useless citizens right now, it should focus on upgrading its
// settlements with them, since that gives resource and defence boni" - on his save P3 had 427 citizens, 284 of them
// on wood with 43000 wood in stock. The game's garrison (spec EEUGLoadGarrison): a citizen that enters a Settlement,
// Town Center or Capitol is used up and counts inside it; a Settlement with 5 becomes a Town Center, a Town Center with
// 15 a Capitol (each step once its build tech is open: a new unit, the hit points' fraction kept), a Capitol takes 50.
// What it gives: stone, gold and iron dropped there from a mine within 4.5 tiles of the building count 5% more per
// citizen inside up to 5, 2.5% up to 15, 1.5% beyond (0x62F4D3) - a Town Center by its mines +25..50%, a full Capitol
// +102%; nothing for wood, hunting or foraging. And the hit points (2000, 4000, 5000), a Town Center's citizens and
// research, the morale of the soldiers near it. The game's own AI garrisons only idle citizens on a 5 / 60 minute
// timer (0x46E51E, 0x46E817), and the mod keeps its citizens at work, so it hardly ever does.
// Every GU_EVERY: the holder with the most metal mines in the bonus's reach (their gatherers counting) that has room and
// no enemy near - a Settlement before the rest (5 make a Town Center: a second citizen producer too) - gets up to
// GU_BATCH spare citizens on its land, the nearest first: idle ones, then wood cutters and farmers as far as THE FOOD
// THAT REPLACES THEM goes. A holder ordered waits GU_WAIT (they walk there) before it is ordered again.
// An idle citizen is spare only when the AI trains no more of them or the food income keeps every producer training
// without a pause (the player 2026-11-09: citizens went in during the Stone Age "while it has clearly not enough food" to
// keep one Capitol training). The game's own two rounds wait for the same: they fill a Settlement with no look at the
// food (a Town Center at minute 6 in a game where the mod sent none), so otherwise their timers (the civilization
// manager's 3: Settlement to Town Center, 4: Town Center to Capitol) are kept from running out. Waiting for all the
// citizens wanted alone was too much: a Town Center is a producer too, none stood by minute 60 and the workers at minute
// 40 fell from 105 to 75 (10 games).
// "# garrison:" at every order, and once a game minute (autotest) the towns by kind and what was sent.
#define GU_EVERY 20000
#define GU_WOOD 5000               // wood in the bank from which wood cutters are spare, with the game's computer player on only
#define GU_BATCH 10
#define GU_WAIT 60000
#define GU_STALE 180000            // an order still waiting for citizens by then is taken for dead
internal int wk_workable(unsigned idx, ivec2 p);   // work.c
internal int wk_pool(unsigned idx, int sp[7]);     // work.c THE POOL
#define GU_KICK 1.2f
// A GRANARY BEFORE THE NEXT (the player, the same day: "before building hundert silos upgrading the ones they alredy have
// should alsdo be prefered"): build.c, about to lay another granary while one of its has room inside, asks here
// instead (g_gu_gran: when) - the fullest granary with room where its citizens may work gets up to GU_BATCH citizens
// from its territory or one beside it: idle ones and wood cutters (those wanted on food that found no field cut wood).
internal uint32_t g_gu_gran[PLAYER_SLOTS];
#define GU_GRAN_MS 60000
internal int gu_granary(ee_unit_type *td) { int t = unit_type_get_id(td); return t == UT(B_GRANARY) || t == UT(B_GRANARY_IMPROVED); }
#define GU_HOLD (2 * GU_EVERY)     // how far ahead the game's rounds are kept: beyond the next pass here
#define GU_REACH2 20.0f            // the bonus: a mine within this squared distance of the building (0x833AB4)
#define GU_MINES_R 5
#define GU_SAFE_R 12               // no enemy soldiers within this of the holder
internal struct gu_st {
    uint32_t t, log_t, np_t, np_wait;                    // NO PRODUCER: its last "none sent" line, since when a laid Town Center is waited for
    struct { int id; uint32_t t; } sent[32]; int nsent;   // holders ordered lately (gu_key: their tile - a building's id is no key here, and the upgrade is a new unit on it), when
    unsigned rounds, citizens, idle, wood;               // orders, citizens sent (of them idle, from wood)
} g_gu[PLAYER_SLOTS];
internal int expand_has(ee_player *pl, ee_unit *u);   // expand.c
internal int tn_has_cit(unsigned idx, ee_unit *u);    // towns.c
internal int gu_town(ee_unit_type *td) {   // 1 a Settlement, 2 a Town Center, 3 a Capitol, else 0
    int t = unit_type_get_id(td);
    return t == UT(B_SETTLEMENT) ? 1 : t == UT(B_TOWN_CENTER) ? 2 : t == UT(B_CAPITOL) ? 3 : 0;
}
// the mine at the map's site k if it lies within the bonus's reach of the holder h: stone, gold or iron, something left -
// *d2 its squared distance as the game measures it for the bonus (0x489D06: from the mine's own tile, it has no position
// of its own). THE MINES LIE ON THE TILES, not in the unit grid (work.c wk_tile_site): looked for there until
// 2026-12-19, the "mines" found were the citizens carrying stone, gold or iron past the holder, none of them with a
// gatherer - so every holder with 5 inside was passed over as "by mines nobody works", however busy its mine, and no
// Town Center got citizens on towards a Capitol (gigantic Continental, seed 812: 406 looks of 406). Measured: gigantic
// maps, 4 AIs, seeds 811-816, 150 min: Capitols 1 to 9 on Continental, 1 to 6 on Plains, the army worth 12% and 3%
// more, food in the bank 7000 to 2000 and 3600 to 2000; head-to-head (seeds 851-856, seats swapped, 12 games each):
// soldiers +26 (se 9) and +5 (9), large Continental +15 (14), citizens at work -25 (7), -16 (13), -11 (21)
internal ee_unit *wk_tile_site(ee_map *map, int size, int x, int y, int res);   // work.c
internal ee_unit *gu_mine(int k, ee_unit *h, float *d2) {
    int r = g_ter.site[k].res, x = g_ter.site[k].x, y = g_ter.site[k].y;
    ivec2 t = unit_get_tile(h);
    if (r < 4 || r > 6 || abs(x - t.x) > GU_MINES_R + 1 || abs(y - t.y) > GU_MINES_R + 1) return NULL;
    ee_map *map = game_map();
    ee_unit *s = wk_tile_site(map, map ? (int)map_get_size(map) : 0, x, y, r);
    if (!s) return NULL;
    vec3 hp = unit_get_pos(h);
    float dx = (float)unit_get_x(s) - hp.x, dy = (float)unit_get_y(s) - hp.y;
    *d2 = dx * dx + dy * dy;
    return *d2 <= GU_REACH2 ? s : NULL;
}
// the metal mines whose drops the holder would raise: each mine counted once and once more for each of its gatherers
internal int gu_mines(ee_unit *h) {
    int score = 0;
    float d2;
    for (int k = 0; k < g_ter.nsite; k++) {
        ee_unit *s = gu_mine(k, h, &d2);
        if (s) score += 1 + (int)site_gatherers(s);
    }
    return score;
}
// THE MINES' HOLDERS (the game's computer player off; the player 2026-11-15: "the settlement upgrade priorethy, its a big
// reason the ai is short on gold and iron. right now it just dumps excess citezens into towncenters wher ever.... it
// upgrade effort should focus on settlments beside mines for golf iron or stone, never tree stlments, they dont
// profit. before upgrading a settlment not beside a mine it should upgrade one near a mine to a capitol, and after keep
// going to an 50 capitol even. resouce nodes must be upgraded in this game"): only a holder with a stone, gold or iron
// mine in the bonus's reach gets citizens - the second producer's Settlement too -, the one where the next citizen
// raises the income most: the mines' gatherers there (gold and iron count double) times what a citizen inside adds at
// its level (5% up to 5, 2.5% up to 15, 1.5% up to 50). So a busy mine's Settlement becomes a Town Center first, then
// a Capitol, then fills to 50, before a holder by a mine nobody works. The citizens come from its own territory or one
// beside it (work.c ITS TERRITORY: nobody marches across the map to go inside).
internal int wk_beside(ivec2 a, ivec2 b);   // work.c: the same territory, or two side by side
internal int gu_gain(ee_unit *h) {
    int w = 0, in = unit_get_garrisoned(h), at = 0;
    for (int k = 0; k < g_ter.nsite; k++) {
        float d2;
        ee_unit *s = gu_mine(k, h, &d2);
        if (!s) continue;
        // the mine's own holder only: the nearest of its Settlements, Town Centers and Capitols to it - that is where its
        // gatherers drop (the player 2026-11-15: "by near enough it picked the settlment behind the woodline here")
        int nearer = 0, n = (int)site_gatherers(s);
        ivec2 st = unit_get_tile(s);
        for (struct grid_it o = grid_it_box(st.x, st.y, GU_MINES_R + 1, 1); !nearer && grid_it_next(&o); ) {
            if (o.u == h || !gu_town(o.td) || unit_get_owner(o.u) != unit_get_owner(h) || !unit_alive(o.u)) continue;
            vec3 op = unit_get_pos(o.u);
            float ox = (float)st.x - op.x, oy = (float)st.y - op.y;
            nearer = ox * ox + oy * oy < d2;
        }
        if (nearer) continue;
        w += 1 + n * (g_ter.site[k].res == 4 ? 2 : 4); at += n;
    }
    if (in >= 5 && !at) return 0;   // a Town Center or Capitol by mines nobody works: nothing to raise yet
    return w * (in < 5 ? 50 : in < 15 ? 25 : 15);
}
internal int gu_key(ee_unit *u) { ivec2 t = unit_get_tile(u); return t.x * 4096 + t.y; }
internal int gu_recent(struct gu_st *g, int id, uint32_t now) {
    for (int k = 0; k < g->nsent; k++) if (g->sent[k].id == id && now - g->sent[k].t < GU_WAIT) return 1;
    return 0;
}
internal int gu_within(struct gu_st *g, int id, uint32_t now, uint32_t ms) {
    for (int k = 0; k < g->nsent; k++) if (g->sent[k].id == id && now - g->sent[k].t < ms) return 1;
    return 0;
}
// the holder's garrison order hg still holds it: citizens still to come, and given within GU_STALE
internal int gu_held(struct gu_st *g, ee_unit *u, ee_goal *hg, uint32_t now) { return goal_garrison_waits(hg) && gu_within(g, gu_key(u), now, GU_STALE); }
internal void gu_note(struct gu_st *g, int id, uint32_t now) {
    int k = 0, old = 0;
    while (k < g->nsent && g->sent[k].id != id) k++;
    if (k == g->nsent) {
        if (g->nsent < 32) g->nsent++;
        else { for (int j = 1; j < 32; j++) if (g->sent[j].t < g->sent[old].t) old = j; k = old; }
    }
    g->sent[k].id = id; g->sent[k].t = now;
}
// holder's garrison order to the n citizens in pick (the game's load goal, as its own AI gives it); 0: not given
internal int gu_order(ee_unit *holder, ee_unit **pick, int n) {
    uint8_t *vec[4] = { 0, (uint8_t *)pick, (uint8_t *)(pick + n), (uint8_t *)(pick + n) };
    void *mem = goal_garrison_alloc();
    ee_goal *gg = mem ? goal_garrison_init(mem, holder, vec) : NULL;
    if (!gg || !unit_goal(holder, gg, 0, 0x2EE8)) return 0;   // the game's own AI's state for the holder (0x46CA7E)
    for (int k = 0; k < n; k++) unit_goal(pick[k], goal_part(gg), 0, 0x1F40);
    return 1;
}
// NO PRODUCER (a player's report 2026-12-05, a start with a Settlement in place of the Capitol: "the enemy AI citizens
// never garrison their settlements to create town centers. They just keep gathering indefinetly"): with no finished
// Town Center or Capitol nothing trains a citizen, so filling a Settlement - it becomes a Town Center - comes before any
// work: the citizens it lacks, the nearest on its land whatever they do (builders last), into the safe Settlement with
// the most inside. All of them or none: a citizen inside is used up, and a Settlement short of its last one is a dead
// end for good. A SECOND PRODUCER sent the idle and the wood cutters only - tests/probes/start_settlement.eeai and
// start_nomad.eeai, Continental, 3 AIs, 5 citizens: 2 or 4 of 5 went in and the rest stayed on food, none of 18 AIs
// had a Town Center at minute 25, one with 4 inside and 1 citizen left. 1: the case is this one's (the rest of the
// round not run). A Town Center laid (build.c THE FIRST TOWN: as cheap as a Settlement, a producer without a citizen used
// up) is waited for, GU_STALE at most - one nobody finishes is no dead end either. THE LAST OF THEM: the citizens it
// lacks all it has on that land, they wait until the bank pays a citizen (its food) - a Town Center with nobody to work
// and no food to train one is the end (tests/probes/start_sea.eeai seed 2: 5 citizens, 0 food, a Settlement filled at
// minute 6, resigned at 7.5); meanwhile they gather, the Settlement their drop site
internal int towns_laid(ee_player *pl, int settle);   // priority.c
internal int gu_no_producer(ee_player *pl, unsigned idx, struct gu_st *g, uint32_t now) {
    if (cz_producers(pl) > 0 || !ut_has(UT(B_TOWN_CENTER)) || !prio_buildable(pl, UT(B_TOWN_CENTER))) { g->np_wait = 0; return 0; }
    if (towns_laid(pl, 0) > 0) {
        if (!g->np_wait) g->np_wait = now ? now : 1;
        if (now - g->np_wait < GU_STALE) return 1;
    } else g->np_wait = 0;
    ee_unit *best = NULL;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (gu_town(it.td) != 1 || unit_get_owner(u) != pl || !unit_is_built(u) || !unit_alive(u)) continue;
        ee_goal *hg = unit_get_goal(u);
        if (hg && gu_held(g, u, hg, now)) return 1;   // its citizens on their way
        if (raiders_near(pl, unit_get_tile(u), GU_SAFE_R)) continue;
        if (!best || unit_get_garrisoned(u) > unit_get_garrisoned(best)) best = u;
    }
    if (!best) return 1;   // none yet (build.c lays one: a drop site by territory)
    int need = unit_type_get_garrison_capacity(unit_get_type_data(best)) - unit_get_garrisoned(best);
    if (need <= 0) return 1;   // full: the Town Center comes
    if (need > GU_BATCH) need = GU_BATCH;
    ivec2 bp = unit_get_tile(best);
    unsigned land = map_area(bp, 2);
    static ee_unit **cand;
    static int *cd;
    int nc = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && list_room(cand, nc + 1) && list_room(cd, nc + 1); ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !is_citizen_type(unit_type_get_id(it.td)) || !unit_alive(u) || !unit_on_map(u) ||
            unit_get_frozen(u) || unit_get_ai_held(u) || pc_held(u)) continue;
        ivec2 p = unit_get_tile(u);
        if (map_area(p, 2) != land || landing_has_unit(pl, u) || expand_has(pl, u) || tn_has_cit(idx, u)) continue;
        cand[nc] = u; cd[nc] = ivec2_dist2(p, bp) + (unit_get_busy(u) ? 1000000 : 0); nc++;
    }
    if (nc < need) {
        if (g_log && (!g->np_t || now - g->np_t >= 60000)) {
            g->np_t = now ? now : 1;
            fprintf(g_log, "# garrison: P%u at %.1f min: no producer - the Settlement at %d,%d lacks %d, %d citizens to send: none sent\n",
                    idx, now / 60000.0, bp.x, bp.y, need, nc);
        }
        return 1;
    }
    int food = player_get_stock(pl, 2), cit = unit_cost(pl, UT(CITIZEN), 2);
    if (nc <= need && cit > 0 && food < cit) {   // THE LAST OF THEM
        if (g_log && (!g->np_t || now - g->np_t >= 60000)) {
            g->np_t = now ? now : 1;
            fprintf(g_log, "# garrison: P%u at %.1f min: no producer - the Settlement at %d,%d lacks %d, its last %d citizens: they gather first (food %d, a citizen %d)\n",
                    idx, now / 60000.0, bp.x, bp.y, need, nc, food, cit);
        }
        return 1;   // nor the rest of the round (A SECOND PRODUCER would send some in): work.c has them gather
    }
    ee_unit *pick[GU_BATCH];
    for (int n = 0; n < need; n++) {   // the nearest need of them (a partial selection)
        int b = n;
        for (int k = n + 1; k < nc; k++) if (cd[k] < cd[b]) b = k;
        ee_unit *tu = cand[n]; cand[n] = cand[b]; cand[b] = tu;
        int td = cd[n]; cd[n] = cd[b]; cd[b] = td;
        pick[n] = cand[n];
    }
    if (!gu_order(best, pick, need)) return 1;
    gu_note(g, gu_key(best), now);
    g->rounds++; g->citizens += (unsigned)need;
    if (g_log) fprintf(g_log, "# garrison: P%u at %.1f min: no producer - %d citizens (of %d) into the Settlement at %d,%d (%d inside of %d)\n",
                       idx, now / 60000.0, need, nc, bp.x, bp.y, unit_get_garrisoned(best), unit_get_garrisoned(best) + need);
    return 1;
}
internal int wk_plenty(unsigned idx, int r);   // work.c
// THE FOOD THAT REPLACES THEM (the player 2026-12-19: "hard limits that result in "wait for 10000 food to act" are always
// a bad idea in the long run"): a citizen that goes into a Town Center or Capitol costs the food of the one trained in
// its place. So many may go in as the bank pays for beyond what is held back or what work.c takes for plenty (the
// larger: below it the farmers come back, off the mines), and beyond the citizens still wanted - short of those nobody
// goes in. Before: from 10000 food in the bank on, and wood cutters from 5000 wood, however many citizens were missing:
// 2 AIs of 4 with each rule, large maps, seats swapped, 120 min: Small Islands from epoch 8 (20 games) 110 citizens
// for 84 at minute 90 (se of the difference 6), 103 for 91 at 119; Continental from epoch 8 (20) and 3 (16) level;
// army and land level on all. Tried and left out: all the food beyond the citizens wanted into them - 270 more inside
// by minute 89 raised what a miner brings by 15% on Continental, and the farmers for it left the mines: a tenth to a
// quarter less gold and iron at minute 60
internal int gu_replaced(ee_player *pl, unsigned idx, ee_unit_mgr *um) {
    int rows[7] = { 0 }, price = unit_cost(pl, UT(CITIZEN), 2), plenty = wk_plenty(idx, 2);
    prio_hold(pl, S_PLAN, rows, NULL);
    int missing = cz_wanted(pl, idx, um, unit_mgr_citizens_wanted(um)) - unit_mgr_citizens(um);
    int n = (player_get_stock(pl, 2) - (plenty > rows[2] ? plenty : rows[2])) / (price > 0 ? price : 1) - (missing > 0 ? missing : 0);
    return n > 0 ? n : 0;
}
internal void garrison_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    struct gu_st *g = &g_gu[idx];
    if (now < g->t) memset(g, 0, sizeof *g);   // a new game
    if (!pl || (g->t && now - g->t < GU_EVERY)) return;
    g->t = now ? now : 1;
    if (!GAME_AI(idx) && gu_no_producer(pl, idx, g, now)) return;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    // the citizens wanted are cz_wanted's, not the request's hook: with own_citizens the hook answers "those there" (so
    // the game's request asks for none) and every idle citizen read as spare from the first minute - one into the
    // Capitol at minute 4.8, the game's two rounds never held (head-to-head from epoch 9, 12 games: 24.8 citizens sent
    // by minute 50 against 15.9, about 27 inside the towns against none, 80 at work against 94)
    int idle_spare = um && (unit_mgr_citizens(um) >= cz_wanted(pl, idx, um, unit_mgr_citizens_wanted(um)) || g_rate[idx].rate[2] >= cz_nonstop_food(pl));
    for (int k = 3; cm && !idle_spare && k <= 4; k++) {
        uint32_t t = civ_mgr_get_timer(cm, k);
        if (t && (int)(t - now) < GU_HOLD) civ_mgr_set_timer(cm, k, now + GU_HOLD);   // 0: the game hasn't set it yet
    }
    // A SECOND PRODUCER (the game's computer player off; the player 2026-11-14: "if it gets more food than a single capitol
    // can produce citezens, it should upgrade one of its settlemst to a town center so it can produce with 2 in parralel,
    // that should kickstart it"): the food income a minute over GU_KICK of what its producers turn into citizens
    // without a pause, the Town Center open to it - a Settlement (the fullest, any: no mine needed) gets the citizens it
    // lacks to 5, the nearest that work wood, then stone, gold or iron. With each Town Center the bar rises by one
    // producer's food.
    int kick = !GAME_AI(idx) && um && g_rate[idx].rate[2] >= GU_KICK * cz_nonstop_food(pl) && ut_has(UT(B_TOWN_CENTER)) && prio_buildable(pl, UT(B_TOWN_CENTER));
    // A DRAIN, NOT A COST (the player 2026-11-16: "the ai wastes the limited food in prehistoric and stoneage to
    // upgrade settlemnts to full 50 capitols, this was menat as a drain for exxcess food an citecens, both clearly not
    // the case here" - his P2 by minute 31 filled Town Centers towards Capitols with whoever stood idle that moment,
    // 465 food in the bank; and: "upgrading to towncenters (5) is fine, but 50 was deadly"): with the game's computer
    // player off a Settlement still gets its 5 as before (it becomes a Town Center), but a Town Center or Capitol gets
    // citizens only while the food is in excess: THE FOOD THAT REPLACES THEM. The granaries keep their own rule.
    int repl = !GAME_AI(idx) && um ? gu_replaced(pl, idx, um) : 0, rich = GAME_AI(idx) || repl > 0;
    // the holder: the most metal mines in reach, a Settlement first
    ee_unit *best = NULL;
    int best_score = 0, best_kind = 0, towns[4] = { 0 };
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        int kind = gu_town(it.td);
        if (!kind || unit_get_owner(u) != pl || !unit_is_built(u) || !unit_alive(u)) continue;
        towns[kind]++;
        int room = unit_type_get_garrison_capacity(it.td) - unit_get_garrisoned(u);
        ee_goal *hg = unit_get_goal(u);
        // A DONE ORDER (the player's game of 2026-11-15, P4 at minute 139: "agains dosnt upgrade its mines" - 13 of its 19
        // Town Centers and Capitols carried the order to take citizens in, 3 citizens in all on their way to one, and a
        // holder with one was passed over for good): the order stays on the holder when its last citizen is in, unless
        // that filled it - at minute 208, 28 of its 30 orders had nobody left to come (Settlements at 4 of 5, Town Centers
        // at 14 of 15), and in three test games every order that did not fill its holder stayed (318 of 318; of about
        // 2000 citizens sent 20 were sent elsewhere on the way). With the game's computer player off an order with
        // nobody to come is done; one still waiting counts for GU_STALE (a citizen it waits for can be inside a
        // transport or a fortress meanwhile, or idle: the game's load goals wait for those for ever - engine-notes.md
        // "Transports"), then the holder gets a new one.
        if (room <= 0 || (hg && goal_is_garrison(hg) && (GAME_AI(idx) || gu_held(g, u, hg, now))) || gu_recent(g, gu_key(u), now)) continue;
        if (!rich && kind != 1) continue;   // A DRAIN, NOT A COST
        int off = !GAME_AI(idx), score = off ? gu_gain(u) : gu_mines(u);   // off: THE MINES' HOLDERS
        if (!off && kick && kind == 1) score = 1000 + unit_get_garrisoned(u) * 10 + score;
        if (!score || raiders_near(pl, unit_get_tile(u), GU_SAFE_R)) continue;
        // the game's computer player off: only where the citizens work (work.c wk_cost: a territory it holds or one
        // beside it, quiet, no enemy building) - the fullest Settlement was any, one under an enemy's towers too, and
        // it sent five after five (139 times in the player's game of 2026-11-15)
        if (!GAME_AI(idx) && (!wk_workable(idx, unit_get_tile(u)) || mr_ground(idx, unit_get_tile(u), 0))) continue;   // (nor a Town Center made on its lord's ground: ai/mining.c)
        if (!best || (off ? score > best_score : (kind == 1) > (best_kind == 1) || ((kind == 1) == (best_kind == 1) && score > best_score))) { best = u; best_score = score; best_kind = kind; }
    }
    int gran = 0;
    if (!GAME_AI(idx) && g_gu_gran[idx] && now >= g_gu_gran[idx] && now - g_gu_gran[idx] < GU_GRAN_MS) {   // A GRANARY BEFORE THE NEXT
        ee_unit *gb = NULL;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            if (!gu_granary(it.td) || unit_get_owner(u) != pl || !unit_is_built(u) || !unit_alive(u)) continue;
            int room = unit_type_get_garrison_capacity(it.td) - unit_get_garrisoned(u);
            ee_goal *hg = unit_get_goal(u);
            if (room <= 0 || (hg && goal_is_garrison(hg) && gu_held(g, u, hg, now)) || gu_recent(g, gu_key(u), now) || raiders_near(pl, unit_get_tile(u), GU_SAFE_R) || !wk_workable(idx, unit_get_tile(u))) continue;
            if (!gb || unit_get_garrisoned(u) > unit_get_garrisoned(gb)) gb = u;
        }
        if (gb) { best = gb; best_kind = 4; best_score = 0; gran = 1; }
    }
    if (g_log && g_autotest && (!g->log_t || now - g->log_t >= 60000)) {
        g->log_t = now ? now : 1;
        ee_unit_type *g0 = type_data(UT(B_GRANARY)), *g1 = type_data(UT(B_GRANARY_IMPROVED));
        fprintf(g_log, "# garrison: P%u at %.1f min: settlements %d, town centers %d, capitols %d; %u orders, %u citizens sent (%u idle, %u from wood), food to replace %d more; a granary takes %d, an improved one %d\n",
                idx, now / 60000.0, towns[1], towns[2], towns[3], g->rounds, g->citizens, g->idle, g->wood, repl, g0 ? unit_type_get_garrison_capacity(g0) : -1, g1 ? unit_type_get_garrison_capacity(g1) : -1);
    }
    if (!best) return;
    ee_unit_type *btd = unit_get_type_data(best);
    int room = unit_type_get_garrison_capacity(btd) - unit_get_garrisoned(best), want = room < GU_BATCH ? room : GU_BATCH;
    kick = kick && best_kind == 1;
    // THE POOL (the player 2026-11-15: "populate mines" is the pool's second job, and of his P3 at minute 118 - 354
    // citizens, 212 on wood with 117,000 of it, 7 mines, an order every 2 to 4 minutes: "it dosnt us the citecens
    // working there to upgrade the mines"): with the game's computer player off the farmers and wood cutters beyond
    // what food and wood need (work.c wk_pool) are spare whatever the bank says, as many as the pool has, and they
    // come from anywhere on the holder's land, the nearest first - sending them is this routine's decision (before:
    // from the holder's territory or one beside it only; the mines' holders had nobody near, and the best holder
    // without a citizen in reach was asked again every look while the others waited).
    int sp[7] = { 0 }, pool = !GAME_AI(idx) ? wk_pool(idx, sp) : 0;
    int paid = repl > 0 && !gran && !kick;   // THE FOOD THAT REPLACES THEM: wood cutters and farmers
    int food_spare = paid || (pool > 0 && !gran && sp[2] > 0);
    if (pool > 0 && !gran && want > pool) want = pool;
    if (!GAME_AI(idx) && !gran && (best_kind != 1 || (paid && pool <= 0)) && want > repl) want = repl;   // a Settlement from THE POOL its 5 at once: another producer
    if (kick) want = 5 - unit_get_garrisoned(best) > 0 ? 5 - unit_get_garrisoned(best) : 1;
    // the citizens: the nearest spare ones on its land
    ivec2 bp = unit_get_tile(best);
    unsigned land = map_area(bp, 2);
    int wood_spare = paid || (GAME_AI(idx) && player_get_stock(pl, 3) > GU_WOOD) || (pool > 0 && sp[3] > 0);
    if (!idle_spare && !wood_spare && !kick && !gran && !food_spare) return;
    static ee_unit **cand;
    static int *cd;
    int nc = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && list_room(cand, nc + 1) && list_room(cd, nc + 1); ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !is_citizen_type(unit_type_get_id(it.td))) continue;
        int idle = idle_spare && citizen_free(u, 1);
        int other = 0;
        if (!idle) {
            if ((!wood_spare && !kick && !gran && !food_spare) || !citizen_free(u, 0)) continue;
            ee_unit *site = goal_get_site(unit_get_goal(u));
            int res = site ? unit_get_resource(site) : 0;
            if (res == 3 ? !(wood_spare || kick || gran) : res == 2 ? !food_spare || gran : !(kick && res >= 4 && res <= 6)) continue;
            other = res >= 4;
        }
        ivec2 p = unit_get_tile(u);
        if (map_area(p, 2) != land || landing_has_unit(pl, u) || expand_has(pl, u) || tn_has_cit(idx, u)) continue;
        if (!GAME_AI(idx) && pool <= 0 && !paid && !wk_beside(p, bp)) continue;   // THE MINES' HOLDERS: from its territory or one beside it; THE POOL, those the food replaces: from anywhere
        cand[nc] = u; cd[nc] = ivec2_dist2(p, bp) - (idle ? 1000000 : 0) + (other ? 500000 : 0); nc++;   // the idle first, the miners last
    }
    int n = 0;
    ee_unit *pick[GU_BATCH];
    while (n < want && n < nc) {   // the nearest want of them (a partial selection)
        int b = n;
        for (int k = n + 1; k < nc; k++) if (cd[k] < cd[b]) b = k;
        ee_unit *tu = cand[n]; cand[n] = cand[b]; cand[b] = tu;
        int td = cd[n]; cd[n] = cd[b]; cd[b] = td;
        pick[n] = cand[n]; n++;
    }
    if (!n) { if (!GAME_AI(idx)) gu_note(g, gu_key(best), now); return; }   // nobody for it: the next holder's turn
    int idle_n = 0;
    for (int k = 0; k < n; k++) idle_n += cd[k] < 0;
    if (!gu_order(best, pick, n)) return;
    gu_note(g, gu_key(best), now);
    g->rounds++; g->citizens += (unsigned)n; g->idle += (unsigned)idle_n; g->wood += (unsigned)(n - idle_n);
    if (g_log) fprintf(g_log, "# garrison: P%u at %.1f min: %d citizens (%d idle, %d from wood; wood %d) into the %s at %d,%d (%d inside of %d, metal mines near: %d)\n",
                       idx, now / 60000.0, n, idle_n, n - idle_n, player_get_stock(pl, 3), best_kind == 1 ? "Settlement" : best_kind == 2 ? "Town Center" : best_kind == 4 ? "Granary" : "Capitol",
                       bp.x, bp.y, unit_get_garrisoned(best), unit_type_get_garrison_capacity(btd), best_score);
}
internal void garrison_new_game(void) { memset(g_gu, 0, sizeof g_gu); }
internal void garrison_install(void) {
}
