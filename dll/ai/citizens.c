// CITIZEN PRODUCTION (docs/economy.md "Citizen production"). Included by eeaimod.c after mines.c.
// The playtester: "Filling the mines is a task after ensuring enough food income that citizens can continuously be
// trained; not enough citizens should never be a real limit to filling a mine after the early game or in very low pop
// games."
// How the game trains citizens (unit manager update 0x490AD6, at 0x490B60): a request for citizens (type 0x20) only
// while the room (cap vf31 - in production um +0x13C - population 0x556E11) is above 0, the attention flag um +0x140 is
// set (0x42F912: per period only player +0xE20 + 1 of 9 activities), no citizen request waits in the 14 request lists
// (0x48E9D8) and no producer has a citizen in production (0x48EA2E: building +0x25C the tech in production, +0x4C/+0x50
// the queued techs) - and only for the citizens wanted (0x48EDDB: player +0xBDC x cap, 0.45) minus those there
// (0x48F819: citizens of both sexes and the epoch's type), at most 10 (5 on water maps). 0x49014F (hook_train_units)
// hands the request round-robin to every finished producer of the type (the citizen tech's data +0x10..+0x14 list of
// building types: Town Center, Capitol).
// "# cit:" once a minute (autotest): per producer and second of the minute whether it trained a citizen, something
// else or nothing, and for the idle seconds the reason, in the order the game checks: cap (no room), target (the
// citizens wanted are there), a request waits - pfood (the game's own check, vf32, refuses: under 50 food in the
// stock) or pbud (the mod's budget refused it: req / blocked count those, by food short, the epoch reserve, another
// reserve) -, batch (another producer still trains the last batch), att (um +0x140 off), rest. Then the stock's food,
// food gatherers / target, all workers and citizen_plan's goal.
struct cz_min { unsigned prod, cit, other, idle, cap, target, pfood, pbud, batch, att, rest; };
internal struct cz_st {
    uint32_t t, min;           // last sample, its minute
    struct cz_min m;           // this minute's producer-seconds
    unsigned calls, blocked, b_food, b_reserve, b_epoch, trained;   // citizen requests through the budget (this minute)
    int wanted, have, room, cap;
} g_cz[PLAYER_SLOTS];
internal int g_cz_tech[2] = { -1, -1 }, g_cz_ptypes[8], g_cz_np = -1;
internal struct { uint32_t t; int goal, game, feed, home, slots, extra; } g_czp[PLAYER_SLOTS];   // citizen_plan's last pass (cz_targets)


// a building is finished at [unit +0x30] +0x340 (unit +0x340 is something else)

// the producer types of citizens (once a game: the citizen tech's building list)
internal void cz_types(ee_player *pl) {
    if (g_cz_np >= 0) return;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt) return;
    g_cz_np = 0;
    for (int k = 0; k < 2; k++) {
        ee_unit_type *td = type_data(k ? UT(FEMALE_CITIZEN) : UT(CITIZEN));
        g_cz_tech[k] = td ? unit_type_get_tech(td) : -1;
        ee_tech *t = td ? tech_tree_lookup(tt, g_cz_tech[k]) : NULL;
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        int *b = d ? tech_data_get_makers_begin(d) : NULL, *e = d ? tech_data_get_makers_end(d) : NULL;
        for (int *p = b; b && e > b && e - b < 16 && p < e; p++) {
            int j;
            for (j = 0; j < g_cz_np && g_cz_ptypes[j] != *p; j++) ;
            if (j == g_cz_np && g_cz_np < 8) g_cz_ptypes[g_cz_np++] = *p;   // LIMIT: the kinds of buildings that train citizens
        }
    }
    if (!g_cz_np) { g_cz_ptypes[0] = UT(B_TOWN_CENTER); g_cz_ptypes[1] = UT(B_CAPITOL); g_cz_np = 2; }
}
internal int cz_is_cit_tech(int t) { return t >= 0 && (t == g_cz_tech[0] || t == g_cz_tech[1]); }

// a citizen request through the budget (econ.c hook_train_units): refused, and why
internal void cz_budget_note(ee_player *pl, unsigned idx, const int *req, const int *stock, const int *visibles, int blocked, int afford) {
    struct cz_st *z = &g_cz[pslot(idx)];
    z->calls++;
    if (!blocked) { z->trained += (unsigned)(afford > 0 ? afford : 0); return; }
    z->blocked++;
    int c = unit_cost(pl, req[0], 2);
    if (stock[2] < c) { z->b_food++; return; }
    int er[7] = { 0 };
    spend_reserve(pl, idx, er, NULL);
    if (stock[2] - er[2] < c) z->b_epoch++;
    else z->b_reserve++;
    (void)visibles;
}

// once a game second: every producer of the player
internal void cz_sample(ee_player *pl, unsigned idx) {
    struct cz_st *z = &g_cz[idx];
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    cz_types(pl);
    int idle = 0;
    for (int k = 0; k < g_cz_np; k++) {
        uint8_t *q = unit_mgr_type_list(um, g_cz_ptypes[k]);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, n = q ? deque_count(q) : 0; j < n && j < 64; j++) {
            ee_unit *b = deque_at(q, f + j);
            if (!b || !unit_alive(b) || !unit_is_built(b)) continue;
            z->m.prod++;
            int cur = unit_get_producing(b), *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b), cit = cz_is_cit_tech(cur);
            int busy = cur > 0 && cur != 100000;
            for (int *p = qb; qb && qe > qb && qe - qb < 64 && p < qe; p++) { busy = 1; if (cz_is_cit_tech(*p)) cit = 1; }
            if (cit) z->m.cit++;
            else if (busy) z->m.other++;
            else { z->m.idle++; idle++; }
        }
    }
    int cap = unit_limit(pl);
    int room = cap - unit_mgr_get_in_production(um) - player_population(pl, 1, 0);
    int wanted = unit_mgr_citizens_wanted(um), have = unit_mgr_citizens(um);
    z->wanted = wanted; z->have = have; z->room = room; z->cap = cap;
    if (!idle) return;
    unsigned *r;
    if (room <= 0) r = &z->m.cap;
    else if (wanted - have <= 0) r = &z->m.target;
    else if ((ut_has(UT(CITIZEN)) && unit_mgr_pending(um, UT(CITIZEN))) || (ut_has(UT(FEMALE_CITIZEN)) && unit_mgr_pending(um, UT(FEMALE_CITIZEN))))   // the game asks vf32 (can pay one) before 0x49014F: food short, else the budget
        r = player_get_stock(pl, 2) < unit_cost(pl, UT(CITIZEN), 2) ? &z->m.pfood : &z->m.pbud;
    else if ((ut_has(UT(CITIZEN)) && unit_mgr_in_production_of(um, UT(CITIZEN))) || (ut_has(UT(FEMALE_CITIZEN)) && unit_mgr_in_production_of(um, UT(FEMALE_CITIZEN)))) r = &z->m.batch;
    else if (!unit_mgr_get_att_140(um)) r = &z->m.att;
    else r = &z->m.rest;
    *r += (unsigned)idle;
}

internal void wf_log(ee_player *pl, unsigned idx, unsigned min);   // below: workforce_plan's # wf line
internal void cz_tick(ee_player *pl, uint32_t now) {
    if (!g_autotest || !g_log || !pl) return;
    unsigned idx = pslot(player_get_index(pl));
    struct cz_st *z = &g_cz[idx];
    if (now < z->t) memset(z, 0, sizeof *z);
    if (z->t && now - z->t < 1000) return;
    z->t = now ? now : 1;
    if (now / 60000 != z->min) {
        if (z->m.prod || z->calls) {
            ee_civ_mgr *cm = player_get_civ_mgr(pl);
            ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
            int fw = rm ? rm_count(rm, 2) : 0, ft = rm ? ((int)resource_mgr_get_target(rm, 2)) : 0;
            os_lock_enter(&g_lock);
            fprintf(g_log, "# cit: P%u at %u min: prod %u cit %u other %u idle %u | cap %u target %u pfood %u pbud %u batch %u att %u rest %u | "
                    "req %u blocked %u (food %u epoch %u reserve %u) trained %u | wanted %d have %d room %d cap %d | food %d fw %d ft %d wf %d "
                    "goal %d feed %d slots %d home %d extra %d\n",
                    idx, z->min, z->m.prod, z->m.cit, z->m.other, z->m.idle, z->m.cap, z->m.target, z->m.pfood, z->m.pbud, z->m.batch,
                    z->m.att, z->m.rest, z->calls, z->blocked, z->b_food, z->b_epoch, z->b_reserve, z->trained, z->wanted, z->have, z->room,
                    z->cap, player_get_stock(pl, 2), fw, ft, workforce(pl), g_czp[idx].goal, g_czp[idx].feed, g_czp[idx].slots,
                    g_czp[idx].home, g_czp[idx].extra);
            os_lock_leave(&g_lock);
        }
        if (z->t > 60000) wf_log(pl, idx, z->min);   // workforce_plan's line (below)
        memset(&z->m, 0, sizeof z->m);
        z->calls = z->blocked = z->b_food = z->b_reserve = z->b_epoch = z->trained = 0;
        z->min = now / 60000;
    }
    cz_sample(pl, idx);
}

// ---- citizen_plan ([ai_base], bits; [autotest] v_citizen_plan for the variant players; docs/economy.md) ----
// Measured first (# cit, the base AI at hard, 60 min, 3 maps x cheat x 20 seeds x both seats): from minute 30 the
// producers stood idle 77-85% of the time, mostly because the game's citizens wanted (+0xBDC x cap: 75 of a cap of
// 166) were there ("target", 42-58% of their time; the base AI's own share is the same, but with the cheat it has
// twice the workers by then); minutes 10-30 on Continental 31-37% the mod's budget (all of it the epoch reserve of
// copper_plan), on the islands 13-39% too little food in the stock (pfood; with the cheat 42-62% from minute 30).
// 1 GOAL: from the Copper Age the citizens wanted at the request (0x490BC2: the call of 0x48EDDB) are the plan's goal
//   when more: every mine slot within 12 tiles of a drop site (the home continent's and wherever the AI holds one;
//   mf_scan, mines.c) or the metal gatherers if more, the food and wood gatherers, the idle and 4 builders - within the
//   population cap less citizen_army_share (40%) for the army; the home mines' slots always fit (at most 80% of the
//   cap). Then the metals' targets go up to their slots near drop sites, from food beyond its floor (FEED's gatherers,
//   its fields + 2) and wood beyond its late target (late_targets bit 1) - never from a mine.
// 2 FEED: from the Copper Age food has at least the gatherers that pay the producers the missing citizens need - one
//   producer (Town Center, Capitol) per 10 citizens missing, ~28 s and 50 food a citizen (measured: producer-seconds
//   per citizen trained) - over the food per worker-minute (rates_update); taken from wood beyond its target and from
//   metal targets above their gatherers. The first try fed every producer nonstop and took from the largest target
//   (the mines): +19 workers on Continental, all on food, the mines no fuller.
// 4 DROP: mines.c's DROP (a Settlement at the home continent's unworked mine) with the plan.
// 8 FIRST: citizens below the goal pay their food before the epoch reserve while the food income (per minute) is at
//   least twice what the producers spend nonstop - the reserve still fills.
// Measured (paired with the build without, 40 games a cell): GOAL + FEED (3) workers at 60 min +15 to +35 (Small
// Islands with the cheat +8), mine gatherers +2 to +8, stone+gold+iron income +700 to +2000 an hour (Small Islands
// with the cheat -100: its mines' 30 slots were full), the base AI's wins with the cheat 45 -> 31 of 120; soldiers
// -8 on Continental without the cheat, kills - losses within the noise but Large Islands with the cheat -16 (7). 7 (+ DROP) 6-9 more on Continental's mines but 13 soldiers fewer; FIRST
// changed nothing. Head-to-head: workers +24, razed +6; lowpop (cap 30) workers +10, kills - losses +23. Default 3.
internal int g_cit_plan = 3, g_v_cit_plan = -1, g_cit_train_ms = 28000;
internal float g_cit_army = 0.40f;   // [ai_base] citizen_army_share
#define CIT_PLAN(idx) PV(idx, g_v_cit_plan, g_cit_plan)
internal int expand_cit_need(ee_player *pl, unsigned idx);   // expand.c: the citizens an outpost still needs (EXTRA)
internal int wf_cap_wanted(unsigned idx, int n);         // below: workforce_plan CAP
// MINE CAP ([ai_base] citizen_mine_cap (gone 2026-11-27: always on); [autotest] v_citizen_mine_cap; the player 2026-11-04 on his 4000-population
// game "choke wolf" on a small map: "the 2000 citizens (~50%) just have no useful work here ... 50% as a max pop limit,
// with the other limiter being all stone, gold, iron mines * 6 * 1.5 (for wood and food)"). There P3 had 643 citizens
// of the 1984 the game wanted (45% of its cap of 4410): 441 idle and 284 on 126000 wood at 153 min, food at 22-55
// all along - every citizen trained took the food the army lacked. From the Copper Age the citizens wanted (the
// game's, citizen_plan's goal and so FEED's food) are at most half the cap and the stone, gold and iron mines with
// something left in the AI's zones (what it knows; a computer player knows the whole map) x the gatherers a mine
// takes (the game's table 0x16: 6) x 3 / 2, counted every 30 s. "# citizens: ... mine cap" when it changes.
// Measured (2026-11-04): on "choke wolf" (28 mines: a cap of 252 against the game's 1984; P3 pushed every 4 minutes
// from 30, 45 and 90 s, 153 -> 180 min) with / without: razed 29 / 17, 41 / 12, 31 / 23, killed 329 / 285, 357 / 264,
// 339 / 301, lost 1435 / 1336, 1514 / 1416, 1381 / 1365, its buildings lost 7 / 7, 21 / 8, 7 / 6. Head-to-head
// (late.eeai, 75 min, 24 mirrored games, Continental map_size 1, 4 AIs), without - with: at unit_limit 13000 (36
// mines: 324 against the game's 1172) soldiers -16.0 (se 22.5), razed -3.7 (12.8), kills +3.9 (36.7), losses +5.0
// (18.4); at the default 300 a player (half the cap the limit) workers +11.2 (13.3), razed +8.4 (10.3), kills +26.5
// (28.4), losses +17.0 (15.0) - noise both. On: the player's rule, and his kind of game gains.
// THE CITIZENS WANTED (2026-11-30, the player: "its a crude rule ... the ai should be able to actualy figure out how much
// wood and food income it needs and the resonable amount of citezens to train for it on top of miners"): with work.c
// running (the game's computer player off) the cap is work.c's target - every place at the mines it works, the
// citizens food and wood need, the builders (work.c THE CITIZENS WANTED) -, half the cap at most (until AS MANY AS ARE USABLE, below); the mines x
// 6 x 1.5 only while the needs are not known yet (their first 3 minutes) or work.c doesn't run.
internal int wk_citizen_target(unsigned idx, int *mines, int *fw);   // work.c
// AS MANY AS ARE USABLE (the player 2026-12-19: "keep training citezens if they are usable, 50% is again a naive limit,
// if the ai is smart enough to stash its citezens to make space for army when it has the resources its fine, but the ai
// should consider if it has fortresses available (first two epochs or scenarios)"; "deleteing citezens could also be fine,
// but the ai should make the calculation that the 50 food are worth it for a temporary unit"): past the share of the cap
// - the game's 45% held them at 135 of 300, half the population unused and a third of the mines' places worked - as many
// as work.c has work for, within the room the others on the map and the training leave. With a Fortress to be had they
// make room for the army whenever it needs it (bunker.c ROOM FOR THE ARMY). Without one only while a citizen more earns
// its price CZ_PAYBACK times before the map is full, by the growth of the last 5 minutes - the first of them its
// training and its way; and none while the map was full in those 5 minutes: it would be let go at once. A citizen_share
// of the player's holds as it is. The soldiers' room and food wait for the share's citizens only (army.c), not for these.
// Measured (4 AIs on a gigantic map from the Prehistoric Age, 150 min, 24 AIs a map, the share - this), Continental /
// Plains: income by minute 120 72.6k - 103.4k / 65.5k - 85.3k, citizens 144 - 218 / 121 - 208, the second epoch after the
// Copper Age minute 115.9 (21 got there) - 112.4 (24) / 125.6 (12) - 109.8 (20), soldiers at 118 58 - 56 / 81 - 67. Head-to-head (2 AIs of 4
// with it, 6 other seeds mirrored, 12 games a map; with it - without): gigantic, 180 min, Continental soldiers +45 (se
// 18), workers +43 (14), razed +41 (19), Plains +25 (19), +50 (13), +14 (30); large, 150 min, Continental +11 (15), +62
// (18), +7 (23), Small Islands +29 (9), +39 (11), +19 (6); alive as many or more on each
#define CZ_PAYBACK 2
#define CZ_POPS 11   // the population every 30 s: 5 minutes
internal struct { uint32_t t; int mines, cap, logged, past, pop[CZ_POPS], np; } g_czm[PLAYER_SLOTS];
internal void cz_new_game(void) { memset(g_cz, 0, sizeof g_cz); memset(g_czp, 0, sizeof g_czp); memset(g_czm, 0, sizeof g_czm); g_cz_np = -1; }
internal float wk_brings(unsigned idx);   // work.c
internal int cz_past_share(ee_player *pl, unsigned idx) {   // 1: a Fortress takes them, 2: one more pays by then, 0: none
    if (cfg_of(pl)->citizen_share > 0.0f) return 0;
    if (bk_fortress(pl, idx)) return 1;
    int np = g_czm[idx].np, room = bk_room(pl);
    if (np < 2 || room <= 0) return 0;
    for (int k = 0; k < np; k++) if (g_czm[idx].pop[k] + BK_FULL >= unit_limit(pl)) return 0;
    float grow = (float)(g_czm[idx].pop[np - 1] - g_czm[idx].pop[0]) / ((float)(np - 1) * 0.5f);   // a minute
    float left = grow > 0.1f ? (float)room / grow : 1000.0f;
    return (left - 1.0f) * wk_brings(idx) >= (float)(CZ_PAYBACK * unit_cost(pl, UT(CITIZEN), 2)) ? 2 : 0;
}
internal int cz_mine_cap(ee_player *pl, unsigned idx, int n) {
    uint32_t now = game_time();
    if (!g_czm[idx].t || now < g_czm[idx].t || now - g_czm[idx].t >= 30000) {
        g_czm[idx].t = now ? now : 1;
        static ee_unit **seen;
        int ns = 0;
        ee_zone **tb = player_get_zones_begin(pl), **te = player_get_zones_end(pl);
        for (int t = 0; tb && tb + t < te && t < 256; t++) {
            void **sb = tb[t] ? zone_get_sites_begin(tb[t]) : NULL, **se = tb[t] ? zone_get_sites_end(tb[t]) : NULL;
            for (int k = 0; sb && sb + k < se && k < 4096; k++) {
                ee_unit *s = sb[k];
                int r = s ? unit_get_resource(s) : 0, j;
                if (r < 4 || r > 6 || unit_get_amount(s) <= 0) continue;
                for (j = 0; j < ns && seen[j] != s; j++) ;
                if (j == ns) list_add(seen, ns, s);
            }
        }
        int half = unit_limit(pl) / 2, cap = ns * (int)table_value(0x16) * 3 / 2, tm = 0, tfw = 0;
        int tg = wk_citizen_target(idx, &tm, &tfw);   // work.c THE CITIZENS WANTED: the miners and what food and wood need
        if (tg >= 0) cap = tg;
        if (g_czm[idx].np == CZ_POPS) memmove(g_czm[idx].pop, g_czm[idx].pop + 1, (CZ_POPS - 1) * sizeof *g_czm[idx].pop), g_czm[idx].np--;
        g_czm[idx].pop[g_czm[idx].np++] = unit_limit(pl) - bk_room(pl);
        int was = g_czm[idx].past;
        g_czm[idx].past = tg >= 0 ? cz_past_share(pl, idx) : 0;   // AS MANY AS ARE USABLE
        if (g_czm[idx].past) {
            int room = shelf_citizens_out(pl) + bk_room(pl) - g_res_claim[idx];   // what the others and the training leave
            if (room > half) half = room;
        }
        if (g_log && was != g_czm[idx].past)
            log_locked("# citizens: P%u at %.1f min: past the share of the cap: %s (population %d of %d, a citizen brings %.0f a minute)\n", idx, now / 60000.0,
                       g_czm[idx].past == 1 ? "a Fortress takes them when the army needs the room" : g_czm[idx].past ? "one more pays before the map is full" : "none",
                       unit_limit(pl) - bk_room(pl), unit_limit(pl), (double)wk_brings(idx));
        if (cap > half) cap = half;
        if (g_log && abs(cap - g_czm[idx].logged) >= 5) {
            if (tg >= 0) fprintf(g_log, "# citizens: P%u at %.1f min: wanted %d (%d at the mines, %d on food and wood, the builders; room for %d), citizens %d, the game wants %d\n", idx,
                                 now / 60000.0, cap, tm, tfw, half, workforce(pl), n);
            else fprintf(g_log, "# citizens: P%u at %.1f min: mine cap %d (%d mines x %u x 1.5, half the cap %d: the needs not known yet), citizens %d, the game wants %d\n", idx,
                         now / 60000.0, cap, ns, table_value(0x16), half, workforce(pl), n);
            g_czm[idx].logged = cap;
        }
        g_czm[idx].mines = ns; g_czm[idx].cap = cap;
    }
    if (current_epoch(pl) < FARM_EPOCH) return n;
    return n > g_czm[idx].cap ? g_czm[idx].cap : n;
}

// finished producers of citizens (Town Center, Capitol)
internal int cz_producers(ee_player *pl) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    int n = 0;
    if (!um) return 0;
    cz_types(pl);
    for (int k = 0; k < g_cz_np; k++) {
        uint8_t *q = unit_mgr_type_list(um, g_cz_ptypes[k]);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && j < 64; j++) {
            ee_unit *b = deque_at(q, f + j);
            if (b && unit_alive(b) && unit_is_built(b)) n++;
        }
    }
    return n;
}
// food gatherers that pay the producers the missing citizens need: one producer per 10 citizens still missing (a
// producer makes ~10 in 5 minutes), all of them at most
internal int cz_feed(ee_player *pl, unsigned idx, int missing) {
    if (missing <= 0) return 0;
    float pw = g_rate[idx].per_worker[2];
    if (pw < 5.0f) pw = 5.0f;
    int np = cz_producers(pl), need = (missing + 9) / 10;
    if (np > need) np = need;
    float per_min = (float)np * (float)unit_cost(pl, UT(CITIZEN), 2) * 60000.0f / (float)g_cit_train_ms;
    return (int)(per_min / pw + 0.99f);
}
// one worker from the largest of the targets in [lo, hi] that stays above its floor; -1: none
internal int cz_take(uint32_t *target, const int *floor_, int lo, int hi) {
    int from = -1;
    for (int r = lo; r <= hi; r++)
        if ((int)target[r] > floor_[r] && (from < 0 || (int)target[r] - floor_[r] > (int)target[from] - floor_[from])) from = r;
    if (from >= 0) target[from]--;
    return from;
}
// after the worker targets (hook_compute_targets, after mine_fill): the goal, FEED and the mines' slots
internal void cz_targets(ee_resource_mgr *rm) {
    ee_player *pl = resource_mgr_player(rm);
    if (!pl) return;
    unsigned idx = pslot(player_get_index(pl));
    int plan = CIT_PLAN(idx);
    uint32_t now = game_time();
    if (now < g_czp[idx].t) memset(&g_czp[idx], 0, sizeof g_czp[idx]);
    g_czp[idx].t = now ? now : 1;
    g_czp[idx].goal = g_czp[idx].feed = g_czp[idx].extra = 0;
    if (!(plan & 3) || current_epoch(pl) < FARM_EPOCH) return;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    // the targets copied in by index (OpenEE64 keeps them as longs, which a uint32_t* can't walk there): nothing this
    // pass calls reads or writes them in the game, so they go back at each return that follows a change
    uint32_t target[7];
    for (int r = 0; r < 7; r++) target[r] = resource_mgr_get_target(rm, r);
    int wf = workforce(pl), game = unit_mgr_citizens_wanted(um);
    g_czp[idx].game = game;
    struct mf_st *m = &g_mf[idx];
    mf_scan(pl, idx, now);
    int slots = 0, home = 0;
    for (int r = 4; r < 7; r++) {
        int g = rm_count(rm, r);
        slots += m->slots[r] > g ? m->slots[r] : g;
        home += m->home_slots[r];
    }
    // the goal: the mines' slots (or their gatherers, if more), food, wood, the idle and 4 builders - within the cap
    // less the army's share, the home mines always in
    int cap = unit_limit(pl);
    int goal = slots + rm_count(rm, 2) + rm_count(rm, 3) + rm_count(rm, 0) + 4 + expand_cit_need(pl, idx);   // expand.c EXTRA
    int lim = cap - (int)((float)cap * g_cit_army), hl = home + rm_count(rm, 2) / 2 + 4;
    if (hl > cap * 4 / 5) hl = cap * 4 / 5;
    if (lim < hl) lim = hl;
    if (goal > lim) goal = lim;
    if (goal < game) goal = game;
    goal = cz_mine_cap(pl, idx, goal);   // MINE CAP
    g_czp[idx].goal = plan & 1 ? goal : 0;
    g_czp[idx].home = home; g_czp[idx].slots = slots;
    // floors: food keeps FEED's gatherers and its fields + 2 (farmers), wood its late target (late_targets bit 1),
    // a metal its gatherers (nobody is pulled off a mine for food)
    int fields = field_count(um);   // THE FIELD LINE
    int feed = plan & 2 ? cz_feed(pl, idx, goal - wf) : 0;
    g_czp[idx].feed = feed;
    int fl[7] = { 0, 0, 0, g_wood_want[idx] > 4 ? g_wood_want[idx] : 4, 0, 0, 0 };
    for (int r = 4; r < 7; r++) fl[r] = rm_count(rm, r) > 2 ? rm_count(rm, r) : 2;
    while ((int)target[2] < feed && cz_take(target, fl, 3, 6) >= 0) target[2]++;   // FEED: the citizens' food first
    for (int r = 0; r < 7; r++) resource_mgr_set_target(rm, r, target[r]);
    if (!(plan & 1)) return;
    // the mines' slots near drop sites: from food beyond its floor and wood beyond its need
    fl[2] = feed > fields + 2 ? feed : fields + 2;
    fl[4] = fl[5] = fl[6] = 0x7FFFFFFF;
    int moved = 0;
    for (int r = 4; r < 7; r++)
        while ((int)target[r] < m->slots[r] && cz_take(target, fl, 2, 3) >= 0) { target[r]++; moved++; }
    for (int r = 0; r < 7; r++) resource_mgr_set_target(rm, r, target[r]);
    g_czp[idx].extra = moved;
}
// the citizens wanted at the request (0x490BC2: call 0x48EDDB thiscall(um))
// the citizens the mod wants: citizen_plan's goal, the game's share of the cap (n) as its floor, then the shelf, CAP and
// MINE CAP
internal int cz_wanted(ee_player *pl, unsigned idx, ee_unit_mgr *um, int n) {
    int fresh = game_time() >= g_czp[idx].t && game_time() - g_czp[idx].t <= 15000;
    int r = (CIT_PLAN(idx) & 1) && fresh && g_czp[idx].goal > n ? g_czp[idx].goal : n;
    if (g_czm[idx].past && g_czm[idx].cap > r) r = g_czm[idx].cap;   // AS MANY AS ARE USABLE
    r = shelf_wanted(pl, r, unit_mgr_citizens(um));   // bunker.c: none while citizens go onto the shelf or wait there
    return cz_mine_cap(pl, idx, wf_cap_wanted(idx, r));   // workforce_plan CAP: no more than the economy uses; MINE CAP
}
internal int __thiscall hook_cit_wanted(ee_unit_mgr *um) {
    int n = unit_mgr_citizens_wanted(um);
    ee_player *pl = ((void *)unit_mgr_get_player(um));
    if (!pl || is_vanilla(pl)) return n;
    return unit_mgr_citizens(um);   // econ.c EVERY UNIT THE MOD'S: cz_own orders them, the request finds none wanted
}
// OWN CITIZENS (own_citizens, econ.c EVERY UNIT THE MOD'S): every 2 s the citizens wanted (cz_wanted) less those there
// and those queued at the producers, at most 2 queued a producer and the room, ordered through hook_train_units (its
// budget, the train gate) - the game's request (attention flag, one batch of at most 10 at a time) never asks
#define CZO_IDLE 5   // idle citizens the orders allow (and a tenth of the workforce)
internal struct { uint32_t t; unsigned orders, ordered, by_work; } g_czo[PLAYER_SLOTS];   // by_work: trained by the free work places (TRAINED WHERE WANTED)
internal int work_idle(unsigned idx);   // work.c: its idle citizens, -1 while it does not run
internal int work_free_places(unsigned idx, int *ter);   // work.c: the territory with the most free work places
internal void cz_own(ee_player *pl, unsigned idx, uint32_t now) {
    if (!pl || is_vanilla(pl)) return;
    if (now < g_czo[idx].t) memset(&g_czo[idx], 0, sizeof g_czo[idx]);
    if (g_czo[idx].t && now - g_czo[idx].t < 2000) return;
    g_czo[idx].t = now ? now : 1;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    cz_types(pl);
    int nprod = 0, queued = 0;
    for (int k = 0; k < g_cz_np; k++) {
        uint8_t *q = unit_mgr_type_list(um, g_cz_ptypes[k]);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && j < 64; j++) {
            ee_unit *b = deque_at(q, f + j);
            if (!b || !unit_alive(b) || !unit_is_built(b)) continue;
            nprod++;
            int *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b);
            if (cz_is_cit_tech(unit_get_producing(b))) queued++;
            for (int *p = qb; qb && qe > qb && qe - qb < 64 && p < qe; p++) if (cz_is_cit_tech(*p)) queued++;
        }
    }
    if (!nprod) return;
    // none while citizens stand without work (more than CZO_IDLE and a tenth of the workforce): the orders went on up
    // to the game's share of the cap - 29 idle at minute 40, 40 at 55 against 18 and 20 with the game's request (it asks
    // only now and then), the army's food and room in them (head-to-head from epoch 9, all on against citizens off:
    // soldiers -20 (se 10), workers level)
    ee_resource_mgr *rm = civ_mgr_get_resource_mgr(cm);
    int idle = rm ? rm_count(rm, 0) : 0;
    if (work_idle(idx) >= 0) idle = work_idle(idx);   // work.c, the game's computer player off: its own count (the game's idle list kept 19 of 19 working citizens - nobody takes them out of it then - and not one more was ordered)
    if (idle > CZO_IDLE && idle * 10 > workforce(pl)) return;
    int room = unit_limit(pl) - unit_mgr_get_in_production(um) - player_population(pl, 1, 0);
    int n = cz_wanted(pl, idx, um, unit_mgr_citizens_wanted(um)) - unit_mgr_citizens(um) - queued;
    if (n > 2 * nprod - queued) n = 2 * nprod - queued;
    if (n > room) n = room;
    if (n <= 0) return;
    unsigned got = 0;
    // TRAINED WHERE WANTED (econ.c): as many as the territory with the most free work places has (work.c) at the
    // producers nearest it, 2 queued a producer there at most; the rest the game's pick (it shares an order out over the
    // producers of the region with the most of them). MEASURED 2026-12-08 (head-to-head, [autotest] v_train_ter=0 for
    // the old places' side, mirrored, 12 seeds, 4 AIs from epoch 5, 60 min; the soldiers' TRAINED WHERE WANTED with
    // it, from seed 7 a push's own territory too): 70-85% of the citizens trained so; old - new per game, Continental
    // large soldiers +0.7, kills +1.8, losses +0.4, razed +1.7, workers 0.0; Small Islands large soldiers -0.7, kills
    // +3.8, losses -2.5, razed -0.3, workers +0.8 (each half's se 1.3-9.9) - no difference beyond the noise
    int wt = -1, wf = TA_ON(idx) ? work_free_places(idx, &wt) : 0;
    unsigned pt = wf > 0 && wt < g_ter.n ? train_ter_for(pl, um, UT(CITIZEN), g_ter.t[wt].c, NULL) : TER_NONE;
    int k = pt != TER_NONE ? train_room_at(um, UT(CITIZEN), pt, 2) : 0;
    if (k > wf) k = wf;
    if (k > n) k = n;
    if (k > 0) {
        int req[4] = { UT(CITIZEN), k, 0, 0 };
        int there = train_at(um, req, pt, NULL);
        if (there > 0) { got += (unsigned)there; n -= there; g_czo[idx].by_work += (unsigned)there; }
    }
    if (n > 0) {
        int req[4] = { UT(CITIZEN), n, 0, 0 };
        unsigned g = 0;
        hook_train_units(um, req, (uintptr_t)&g);
        got += g;
    }
    g_czo[idx].orders++; g_czo[idx].ordered += got;
    static uint32_t log_t[PLAYER_SLOTS];
    if (g_log && (!log_t[idx] || now < log_t[idx] || now - log_t[idx] >= 60000)) {
        log_t[idx] = now ? now : 1;
        log_locked("# citizens: P%u at %.1f min: ordered %u, %u of them by the most free work places (now territory %d, %d places)\n",
                   idx, now / 60000.0, g_czo[idx].ordered, g_czo[idx].by_work, wt, wf);
    }
}
// the food a minute that keeps every finished producer training citizens without a pause
internal float cz_nonstop_food(ee_player *pl) { return (float)cz_producers(pl) * (float)unit_cost(pl, UT(CITIZEN), 2) * 60000.0f / (float)g_cit_train_ms; }
// ... the food a minute the citizens still wanted take: the producers they keep busy (one for each 10 missing, as
// FEED counts them), none once it has them all. The player 2026-11-30, his game ("the ai clearly want to produce units
// (and has the resources) but it only ever build one baracks"): P2 at its mine cap (108 citizens from minute 44) had
// 12 producers - every Settlement trains citizens - and cz_nonstop_food's 1285 food a minute was the floor of its food
// need: 62-87 of its 110 citizens on food while its wood stood at 2-85 (the fields waited for it 204 times), its food
// bank grew to 12000, and produce.c's FED (that rate coming in) never held - 2 production buildings for 60 minutes
internal float cz_feed_food(ee_player *pl) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return cz_nonstop_food(pl);
    unsigned idx = pslot(player_get_index(pl));
    int missing = cz_wanted(pl, idx, um, unit_mgr_citizens_wanted(um)) - unit_mgr_citizens(um);
    if (missing <= 0) return 0.0f;
    int np = cz_producers(pl), need = (missing + 9) / 10;
    if (np > need) np = need;
    return (float)np * (float)unit_cost(pl, UT(CITIZEN), 2) * 60000.0f / (float)g_cit_train_ms;
}
// FIRST (train_budget, a citizen's food): the stock without the epoch reserve while the income pays both
internal int cz_visible_food(ee_player *pl, unsigned idx, const int *stock, int visible) {
    if (!(CIT_PLAN(idx) & 8) || current_epoch(pl) < 1) return visible;
    int goal = g_czp[idx].goal ? g_czp[idx].goal : g_czp[idx].game;
    if (goal && workforce(pl) >= goal) return visible;
    if (g_rate[idx].rate[2] < 2.0f * cz_nonstop_food(pl)) return visible;
    return stock[2] > visible ? stock[2] : visible;
}
// ---- workforce_plan ([ai_base], bits; [autotest] v_workforce_plan for the variant players; docs/economy.md "Workforce
// into army") ----
// The playtester: citizens are needed to fill every mine, a lack of them should not be the limit - nor should an
// oversized, wood-heavy workforce starve the army; workers on wood beyond what is spent are waste.
// Measured first (the shipped build against the base AI at hard, unit limit 1500 = a cap of 505 each, 75 min, Small
// Islands Large / Tournament Islands Huge / Large Islands Huge, 40 games a cell; scripts/results/workforce.py): at minute 60
// the mod's AI had 170-227 citizens (the base AI 122), 31-63 of them idle (3-14), 68-107 on wood (61-68) with
// 8400-14900 wood in stock (3400-7600) - 22000-29000 wood came in over minutes 30-60, 14000-17000 were spent - and
// 35-62 soldiers (70-81); it had trained 116-148 soldiers by then (238-279), with 3.5-4.5 land production buildings
// (10). Why so many citizens: citizen_plan's goal counts the citizens there - the woodcutters and the idle - so
// whoever is trained and finds no mine raises it, up to the cap less citizen_army_share (303 of 505); the game's
// own 45% of the cap (227) is a floor on top. Why so many on wood: LATE WOOD's target closes the game's wood
// "demand" (refused requests stay on its books, ~80000) - the 2000 it counts at most ask for 40% of the workers. The
// island's mines near drop sites were full (the slots elsewhere are other islands', out of a walking citizen's reach),
// its forest cut back: the extra citizens stood idle or cut wood nobody spent. Why so few soldiers: every soldier
// costs gold or iron (Middle Ages: Long Sword / Pikeman 30 iron, Long Bow 30 gold, Knight 60 gold, the warships
// 125-250) - the gold and iron stock stayed at ~200 the whole game, the army's orders refused 10000-12000 times
// from minute 20 for gold and iron while food and wood piled up.
// 1 CAP: from the Copper Age the citizens wanted (the game's share of the cap and citizen_plan's goal alike) are at
//   most what the economy uses: the mines' slots near drop sites (or the miners, if more), the food gatherers (at
//   least the fields + 2 and FEED's), the wood workers the wood actually spent needs (wood spent over the last 5
//   minutes - income less the stock's growth - at the measured rate per worker, + 25% and 3), the outpost's
//   (expand.c EXTRA), 4 builders and a margin of cap / 40 (at least 4); never the idle or woodcutters beyond the
//   need. After 5 minutes of samples, never under 30.
// 2 WOOD: while the wood stock holds 3 minutes of its spending + 1000, the wood target is at most that need: the rest
//   goes to the metals' targets up to their slots near drop sites, then to food up to its fields + 2
//   (econ_rebalance moves the gatherers); what has nowhere to go stays on wood.
// 4 ARMY: army_plan's FILL and BUILD (army.c) on every map, the islands too, from a population cap of
//   workforce_army_cap (250): soldiers into the room the capped goal leaves while the account and the stock pay, one
//   more land production building when they train 70%+ of the time (up to 2 + workers / 15).
// 8 THRIFT: from the Copper Age, while food or wood lie at 800+, a soldier refused for gold or iron is replaced at once
//   (no saving first, econ.c substitute_wait) by the soldier with the most score (hit points x attack) per gold +
//   iron that the budget pays: Long Bows (30 gold, 40 wood) and Pikemen (30 iron, 30 food) for the Knights (60 gold)
//   the game asks for - the metal is the army's limit, the food and wood are there.
internal int g_wf_plan = 0, g_v_wf_plan = -1, g_wf_army_cap = 250;
#define WF_PLAN(idx) PV(idx, g_v_wf_plan, g_wf_plan)
#define WF_N 31   // 10-s samples: 5 minutes
internal struct wf_st {
    uint32_t t, tc;                   // last sample, CAP's last pass
    int inc[WF_N], stk[WF_N], k, n;   // wood income so far (g_bud) and the wood stock, oldest at k once full
    int spent, need;                  // wood spent a minute (5-minute mean), the wood workers it needs
    int cap, metal, food;             // CAP's goal and its parts
    int asked, given;                 // the last citizens wanted: asked (the game's / citizen_plan's), given
    int rs0;                          // # wf: the techs' gold + iron at the first line (the start epoch's)
    unsigned held, moved, thrift;     // this minute: wanted calls held back, wood targets moved, THRIFT's soldiers
} g_wf[PLAYER_SLOTS];
internal void wf_new_game(void) { memset(g_wf, 0, sizeof g_wf); }

// every 10 s (the mod's AIs): the wood spent over the last 5 minutes and the woodcutters it needs
internal void wf_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    struct wf_st *w = &g_wf[idx];
    if (now < w->t) memset(w, 0, sizeof *w);
    if (!WF_PLAN(idx) && !g_autotest) return;
    if (w->t && now - w->t < 10000) return;
    w->t = now ? now : 1;
    w->inc[w->k] = g_bud[idx].income[3];
    w->stk[w->k] = player_get_stock(pl, 3);
    w->k = (w->k + 1) % WF_N;
    if (w->n < WF_N) w->n++;
    if (w->n < WF_N) return;
    int nw = (w->k + WF_N - 1) % WF_N, sp = (w->inc[nw] - w->inc[w->k]) - (w->stk[nw] - w->stk[w->k]);
    w->spent = sp > 0 ? sp / 5 : 0;
    float pw = g_rate[idx].per_worker[3];
    if (pw < 5.0f) pw = 5.0f;
    w->need = (int)((float)w->spent * 1.25f / pw + 0.99f) + 3;
}
// after the worker targets (hook_compute_targets, after cz_targets): CAP's goal, WOOD's targets
internal void wf_targets(ee_resource_mgr *rm) {
    ee_player *pl = resource_mgr_player(rm);
    if (!pl) return;
    unsigned idx = pslot(player_get_index(pl));
    struct wf_st *w = &g_wf[idx];
    int plan = WF_PLAN(idx);
    w->cap = 0;
    if (!(plan & 3) || current_epoch(pl) < FARM_EPOCH || w->n < WF_N) return;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    uint32_t now = game_time();
    // the targets copied in by index (OpenEE64 keeps them as longs): nothing below reads or writes them in the game
    // before they go back
    uint32_t target[7];
    for (int r = 0; r < 7; r++) target[r] = resource_mgr_get_target(rm, r);
    struct mf_st *m = &g_mf[idx];
    mf_scan(pl, idx, now);
    int fields = field_count(um), metal = 0, food = rm_count(rm, 2);
    for (int r = 4; r < 7; r++) metal += m->slots[r] > rm_count(rm, r) ? m->slots[r] : rm_count(rm, r);
    if (food < fields + 2) food = fields + 2;
    if (food < g_czp[idx].feed) food = g_czp[idx].feed;
    if (plan & 1) {
        int cap = unit_limit(pl), margin = cap / 40 > 4 ? cap / 40 : 4;
        int c = metal + food + w->need + 4 + margin + expand_cit_need(pl, idx);
        w->cap = c > 30 ? c : 30;
        w->metal = metal; w->food = food; w->tc = now ? now : 1;
        if (g_czp[idx].goal > w->cap) g_czp[idx].goal = w->cap;   // army_plan FILL's room counts the capped goal
    }
    if ((plan & 2) && player_get_stock(pl, 3) >= 3 * w->spent + 1000 && (int)target[3] > w->need) {
        int extra = (int)target[3] - w->need;
        for (int r = 4; r < 7; r++)
            for (; extra > 0 && (int)target[r] < m->slots[r]; extra--) { target[r]++; target[3]--; w->moved++; }
        for (; extra > 0 && (int)target[2] < fields + 2; extra--) { target[2]++; target[3]--; w->moved++; }
        for (int r = 0; r < 7; r++) resource_mgr_set_target(rm, r, target[r]);
    }
}
// the citizens wanted at the request (hook_cit_wanted): CAP's goal at most
internal int wf_cap_wanted(unsigned idx, int n) {
    struct wf_st *w = &g_wf[pslot(idx)];
    uint32_t now = game_time();
    w->asked = n;
    if ((WF_PLAN(idx) & 1) && w->cap && now >= w->tc && now - w->tc <= 60000 && n > w->cap) { w->held++; n = w->cap; }
    w->given = n;
    return n;
}
// ARMY: army_plan's FILL + BUILD on every map at a high population cap (army.c army_plan_tick)
internal int wf_army(ee_player *pl, unsigned idx) {
    if (!(WF_PLAN(idx) & 4) || current_epoch(pl) < FARM_EPOCH) return 0;
    int cap = unit_limit(pl);
    return cap >= g_wf_army_cap ? 6 : 0;
}
// THRIFT (econ.c train_budget, a refused soldier): food or wood pile and the soldier lacks gold or iron
internal int wf_thrift(ee_player *pl, unsigned idx, int type, const int *vis) {
    if (!(WF_PLAN(idx) & 8) || current_epoch(pl) < FARM_EPOCH) return 0;
    if (player_get_stock(pl, 2) < 800 && player_get_stock(pl, 3) < 800) return 0;
    for (int r = 5; r < 7; r++) if (vis[r] < unit_cost(pl, type, r)) return 1;
    return 0;
}
internal void wf_thrift_note(unsigned idx, int type, int n) { (void)type; g_wf[pslot(idx)].thrift += (unsigned)(n > 0 ? n : 0); }
// "# wf:" once a minute (autotest, both sides): the wood spent a minute and the woodcutters it needs, wood workers,
// target, stock; CAP's goal and parts, the citizens wanted asked / given, calls held, wood targets moved; the idle; the
// gold + iron paid for the techs researched so far (their prices, all techs with the researched flag)
internal void wf_log(ee_player *pl, unsigned idx, unsigned min) {
    struct wf_st *w = &g_wf[pslot(idx)];
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!rm) return;
    int rs = 0;
    for (int id = 1000; tt && id < G_TECH_IDS; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        if (d && tech_get_researched(t)) rs += tech_data_get_cost(d, 5) + tech_data_get_cost(d, 6);
    }
    if (!w->rs0) w->rs0 = rs ? rs : 1;
    rs -= w->rs0;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# wf: P%u at %u min: spent %d need %d have %d target %d stock %d | cap %d metal %d food %d asked %d given %d held %u "
            "moved %u thrift %u | idle %d | rsch %d\n", idx, min, w->spent, w->need, rm_count(rm, 3), ((int)resource_mgr_get_target(rm, 3)),
            player_get_stock(pl, 3), w->cap, w->metal, w->food, w->asked, w->given, w->held, w->moved, w->thrift, rm_count(rm, 0), rs);
    os_lock_leave(&g_lock);
    w->held = w->moved = w->thrift = 0;
}

internal void cz_install(const char *autotest_ini) {
    g_cit_plan = SETTING_BITS(g_set_ai[1].citizen_plan);
    g_cit_army = g_set_ai[1].citizen_army_share;
    g_cit_train_ms = g_set.citizen_train_ms;
    if (g_cit_train_ms < 5000) g_cit_train_ms = 5000;
    if (autotest_ini) g_v_cit_plan = ini_int("autotest", "v_citizen_plan", -1, autotest_ini);
    g_wf_plan = SETTING_BITS(g_set_ai[1].workforce_plan);
    g_wf_army_cap = g_set_ai[1].workforce_army_cap;
    if (autotest_ini) g_v_wf_plan = ini_int("autotest", "v_workforce_plan", -1, autotest_ini);
    g_shelve_stock = g_set_ai[1].shelve_stock;   // bunker.c's shelf
    if (g_log) fprintf(g_log, "# workforce plan: %d (variant %d), army from a cap of %d\n", g_wf_plan, g_v_wf_plan, g_wf_army_cap);
    BOOL ok = patch_citizens_wanted(hook_cit_wanted);
    if (g_log) fprintf(g_log, "# citizens: citizen_plan %d (variant %d), army share %.0f%%, hook %s\n", g_cit_plan, g_v_cit_plan,
                       g_cit_army * 100.0f, ok ? "ok" : "FAILED");
}
