// RESEARCH BY RANK - the third piece of the mod's own economy, played while the game's computer player is off
// ([ai_base] aoai_enabled = 1; work.c the citizens' work, build.c the buildings). The game's research manager, its random
// planner and its epoch attempt don't run then: nothing was researched at all, no epoch reached.
// The player, 2026-11-14: "research first: prioretyes: 1. all resarch and upgrades (exept hero/unit upgrades) doable in
// capitol/towncenter, universtithy, and hospitals. 2. all unit upgrades of units that actualy exist curently 3. epoch
// (skiped based on mode and conditions) 4. all other available unit upgrades".
// Every RS_EVERY per AI, over every tech of its tree that is available, not researched, of its epoch or an earlier
// one, with a price (the data's "not used" techs have none), no object (a unit or building is no research) and a
// finished building of its that researches it (without one there is nothing to buy or to save for: the first look
// held the price of two line upgrades back for the rest of the game, with no Barracks to research them):
//   RANK 1  - what a Town Center, Capitol, University, Hospital or granary researches that is no unit's upgrade: the
//             gathering techs (first: they pay back), the hospital's and the university's, the granary's (the same kind
//             of thing, left out of his list only by its building), and the walls' and towers' line upgrades (a Town
//             Center's too). The cheapest first. And the temple's range techs (an effect on the Temple itself; the
//             player the same day: "the temple range upgrade is quite important to prevent enemy prophets
//             disasters, thats goe sinto rank 1").
//   RANK 2  - a line upgrade (category 7, an effect of kind 0x13: type -> new type) of a line it fields: RS_FIELDED
//             units of the line's types or more, or one of them on order with none there yet (a new unit comes out
//             as the old type until the upgrade is in). The line with the most units first. While one of them is still to
//             buy the epoch is neither bought nor saved for (THE LINES BEFORE THE EPOCH, below).
//   RANK 3  - the next epoch, when it is due - the game's own time for it (the civilization manager's, drawn anew
//             here when an epoch is reached: epoch_min .. epoch_max, the human players' epochs by epoch_pacing),
//             at once with rush, with follow once a human is ahead, before the farms with the copper plan; never
//             while follow holds it, never with fewer citizens than min_workforce (the economy first: nothing is
//             saved for it then either) - and when its "new things" are there (the 2 requirements an epoch asks for:
//             while they are missing the cheapest tech that counts is bought in its place).
//   RANK 4  - every other line upgrade (a line it doesn't field) and the temple's other techs (its priests' and
//             prophets': "other temple techs should go in rank 4 since at some point the ai should lern how to use
//             temple units aynways"), the cheapest first, with what no row of the priority list holds back.
// THE UNITS' IMPROVEMENTS ([ai_base] unit_improvements (gone 2026-11-27: always on); the player 2026-11-15: "the ai should buy them for the units it
// has, the two range upgrades per unit are a must, the others can be random but should be bought still"): the
// attack, hit points, range, speed and armours a player buys for a unit type (EEUnitClassUpgrade in the spec: a
// table per type, its max_level buys of an attribute, 10 points a type - an armour 1, the rest 2), for each type it
// fields (RS_FIELDED) while the setup allows them (game.improvements_allowed): what the player's button offers (its
// test, EEUIBUpgrade vf38: the table's step above 0, not maxed) - a unit's two of each, a tower's one range
// (dbupgrade.dat's "Tower" row: range alone, max_level 1; the player 2026-11-16: "towers only allow a single range
// upgrade (important)"; AoC's Space Turret and space Guard Tower the same row), the AA guns' two (the 88mm and the
// Missile Towers: the row "AA Gun WW2", range among 4 attributes, max_level 2 - the player: "2x range also most
// important there"), a building's none (max_level 0) - but never a citizen's (the player 2026-11-16: "as player i
// cant upgrade them": the game sells them, its panel shows no buttons for them). The range ones in rank 2
// (the most units first; before the epoch as the lines), the others in rank 4 in an order of its own (a hash of the
// player, the type and the attribute: the same on every PC, unlike rand) and only with the points the range ones
// still need left over. A frigate's speed (navy.c NR_FRIG) with the range ones while squadrons lead the warships
// (squadrons.c; the player 2026-11-17: "freggates get 2 speedupgrades to hunt fishers and transports, and galleys"):
// its scouts and raiders outrun what they don't beat. Bought as a player buys: EEPlayer.queue_improvement - paid now, in after its research time
// (24 to 90 s, one after another per type); the queued count as bought. Head-to-head 2026-11-15 (Continental large,
// 4 AIs from epoch 5, 60 min, seeds 1-5 mirrored; v_unit_improvements=1 against 0; still with the citizens' and
// without the towers'): about 50 bought an AI, its citizens' first (cheap: their own price); B - A soldiers -25 (se 12), kills +5 (10), losses -16 (16), razed -7.9
// (4.4), workers -13 (8.6), alive -0.05 - better trades, fewer soldiers. On by the player's call.
// AN IMPROVEMENT PAYS (the player 2026-12-19, "take a look why it dosnt build up army": 130 citizens and 9 soldiers at
// minute 40): a level costs its price factor times the level in units of the type - an infantryman's first attack 1.5 to 2
// soldiers, the second 3 to 4 - and gives every one of them a step (15% of one value). Bought for a type with one soldier,
// the improvements took 4100 of an AI's resources by minute 45 and its soldiers 2500, most of it the gold and iron both
// are short of. So a level is bought once the units of the type there times the step are worth its price, the range ones
// (a frigate's speed) counted RS_IMP_FIRST times: a rifleman's first range from 5 of them, the second from 10, his attack
// from 10 and 20, a tower's range from 4 towers. 2 AIs of 4 with it, large maps, seats swapped: Continental from epoch 8 (20 games)
// 29 soldiers for 19 at minute 50, 66 for 45 at 99, 4.9 territories for 3.8 (se of the difference 0.7);
// from epoch 4 (12) 81 soldiers for 31 and 4.7 for 3.0 (0.7); Small Islands (16) 34 for 24 at 50, the land the same. Half as many
// improvements (the units counted half) the same within chance - the player wants them bought.
// A hero's line upgrade (the "Hero 1/2 Upgrade" of each epoch, at a Town Center or Capitol: the next epoch's hero of
// the line, the one there turned into it) as a soldiers' line: rank 2 with one of the line there, else rank 4 - his
// list left them out while the AI used no heroes; heroes.c trains them since 2026-11-30.
// A rank buys only with what the ranks above it don't still wait for: the price of the next RS_HOLD1 of rank 1 and
// RS_HOLD2 of rank 2 it could not buy this look (no money, no free building) is held back - from its own lower
// ranks here, from everybody else by the row "research" of the priority list (priority.c; the epoch has its own
// row; work.c's needs count the due epoch's price: g_rs_epoch). Bought as a player buys: handed to a finished building that makes it (the building's own queue, 0x5E8908:
// the tech tree's checks, the price taken), the one with the least in its queue, none that holds a research already
// or more than RS_QUEUE entries (a Town Center trains citizens: the tech waits behind what is queued).
// A tech marked queued that no building holds at two looks running is set free again (econ.c LOST UPGRADES).
#define RS_EVERY 5000
#define RS_FIELDED 1
#define RS_IMP_FIRST 2.0f   // AN IMPROVEMENT PAYS: the range ones count this many times
#define RS_HOLD1 2
#define RS_HOLD2 4
#define RS_QUEUE 2
#define RS_IDS G_TECH_IDS   // world.c: AoC's Space Age techs are 15001-15038
// its finished buildings (not the fields: they research nothing): 128 left the late ones out - P4 in the player's game
// at 215 min, 193 fields and ~400 buildings, had its one Naval Yard past the list's end, no maker for a ship's line
// upgrade, its U-Boats unupgraded from epoch 11 to 13 (the player 2026-11-15: "the submarines of p4 are still the ww1
// version")
#define RS_BLD 4096
#define RS_CAND 256
enum { RS_ECON = 1, RS_LINE, RS_EPOCH, RS_REST };
internal struct rsr_st {
    uint32_t t, log_t;
    int ep;                  // its epoch at the last look, + 1 (0: no look yet)
    int left[5], next[5];    // by rank, the last look: techs still to buy; the first of them (-1 none)
    unsigned bought[5], refused, freed, improved;
    unsigned imp_cost;       // what its units' improvements cost so far, all resources
    int due, miss;           // the epoch: due now; its requirements still missing
} g_rsr[PLAYER_SLOTS];
internal uint8_t g_rs_lost[PLAYER_SLOTS][RS_IDS / 8 + 1];   // marked queued, in no building at the last look
struct rs_bld { ee_unit *u; int type, load, tech, stuck; };   // stuck: it can't place its unit (exits.c)
internal int exits_stuck(ee_unit *b);   // exits.c THE EXITS
struct rs_cand { int id, rank, score, cost[7], counts; ee_tech *t; short ut, attr; };   // ut: an improvement's type + 1 (0: a tech)
#define RS_IMP_IDS (RS_IDS + 1)   // an improvement's id in the log: RS_IMP_IDS + type x 16 + attribute
// a line upgrade's line: 0 no line (no effect of kind 0x13), 1 soldiers or ships, 2 walls and towers, 3 a hero;
// *units: how many of its types it has, *ordered: one of them on order and none there
internal int rs_line(unsigned idx, ee_tech_data *d, const short *cnt, int *units, int *ordered) {
    int ei = tech_data_get_effects(d), kind = 0;
    *units = *ordered = 0;
    if (ei < 0 || ei > 0x5DC) return 0;
    ee_epoch_techs *list = epoch_tech_list(ei);
    unsigned n = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
    for (unsigned k = 0; ids && k < n && k < 64; k++) {
        if (ids[k] >= 2000) continue;
        ee_effect *ef = tech_effect(ids[k]);
        if (effect_get_kind(ef) != 0x13) continue;
        int ab[2] = { effect_get_type(ef), effect_get_new_type(ef) };
        for (int j = 0; j < 2; j++) {
            ee_unit_type *td = type_data(ab[j]);
            if (!td) continue;
            int k2 = unit_type_get_family(td) == KIND_HERO ? 3 : is_wall(ab[j]) || is_tower_type(ab[j]) ? 2 : 1;
            if (k2 > kind) kind = k2;
            *units += cnt[ab[j]];
            if (!cnt[ab[j]] && g_apo[idx][ab[j]]) *ordered = 1;
        }
    }
    return kind;
}
// the building of its that would research d now: a finished one of the tech's makers, the least in its queue - none that
// can't place the unit it made (exits.c THE EXITS: the player's P5 had an upgrade wait 90 minutes behind such a one
// while three Docks of its stood idle)
internal struct rs_bld *rs_maker(ee_tech_data *d, struct rs_bld *bl, int nb) {
    int *mb = tech_data_get_makers_begin(d), *me = tech_data_get_makers_end(d);
    struct rs_bld *best = NULL;
    for (int *m = mb; mb && me > mb && me - mb < 64 && m < me; m++)
        for (int k = 0; k < nb; k++)
            if (bl[k].type == *m && !bl[k].tech && !bl[k].stuck && bl[k].load <= RS_QUEUE && (!best || bl[k].load < best->load)) best = &bl[k];
    return best;
}
internal int rs_has_maker(ee_tech_data *d, const struct rs_bld *bl, int nb) {
    int *mb = tech_data_get_makers_begin(d), *me = tech_data_get_makers_end(d);
    for (int *m = mb; mb && me > mb && me - mb < 64 && m < me; m++)
        for (int k = 0; k < nb; k++) if (bl[k].type == *m) return 1;
    return 0;
}
internal int rs_made_by(ee_tech_data *d, int type) {
    int *mb = tech_data_get_makers_begin(d), *me = tech_data_get_makers_end(d);
    for (int *m = mb; mb && me > mb && me - mb < 64 && m < me; m++) if (*m == type) return 1;
    return 0;
}
// one of the tech's effects is on that type itself (a temple's range tech: on the Temple)
internal int rs_effect_on(ee_tech_data *d, int type) {
    int ei = tech_data_get_effects(d);
    if (ei < 0 || ei > 0x5DC || type < 0) return 0;
    ee_epoch_techs *list = epoch_tech_list(ei);
    unsigned n = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
    for (unsigned k = 0; ids && k < n && k < 64; k++)
        if (ids[k] < 2000 && effect_get_type(tech_effect(ids[k])) == type) return 1;
    return 0;
}
// pl's stock read by index at each test (OpenEE64 keeps it as longs, which an int* can't walk there): a buy before it
// has paid already
internal int rs_pays(ee_player *pl, const int *hold, const int *cost) {
    for (int r = 2; r < 7; r++) if (cost[r] > 0 && player_get_stock(pl, r) - hold[r] < cost[r]) return 0;
    return 1;
}
// handed to the building: 1 when it took it (the node is marked queued then)
internal int rs_buy(struct rsr_st *z, struct rs_bld *m, struct rs_cand *c, int rank) {
    unit_enqueue(m->u, c->id, (char)(rank == RS_EPOCH));   // an epoch through the user-input message, as the game's own research manager sends it
    if (tech_get_queueable(c->t)) { z->refused++; return 0; }
    m->tech = 1; m->load++;
    z->bought[rank]++;
    return 1;
}
// an improvement handed to the player's queue: 1 when it took it (paid and queued)
internal int rs_buy_imp(ee_player *pl, struct rsr_st *z, struct rs_cand *c, int rank) {
    if (!player_can_buy_improvement(pl, c->ut - 1, c->attr, NULL)) { z->refused++; return 0; }
    player_queue_improvement(pl, c->ut - 1, c->attr, 0, 0);
    z->bought[rank]++; z->improved++;
    for (int r = 2; r < 7; r++) z->imp_cost += (unsigned)c->cost[r];
    return 1;
}
// the improvements of the types it fields (THE UNITS' IMPROVEMENTS), as candidates
internal int rs_improvements(ee_player *pl, unsigned idx, ee_tech_tree *tt, const short *cnt, struct rs_cand *cand, int nc) {
    ee_game_data *gd = game_data();
    int cap = gd ? game_data_get_improvement_points(gd) : 0;
    if (!*game_improvements_allowed_at() || cap <= 0) return nc;
    for (int t = 0; t < G_TYPES_N && nc < RS_CAND; t++) {
        if (cnt[t] < RS_FIELDED) continue;
        ee_unit_type *td = type_data(t);
        ee_upgrade_table *tab = td ? unit_type_get_upgrades(td) : NULL;
        if (is_citizen_type(t) || is_wall(t) || !tab || upgrade_table_get_max_level(tab) <= 0) continue;
        ee_tech *ut = tech_tree_lookup(tt, unit_type_get_tech(td));
        ee_tech_data *ud = ut ? tech_get_data(ut) : NULL;
        if (!ud) continue;
        int lv[16], used = 0, range_left = 0, max = upgrade_table_get_max_level(tab);
        for (int a = 0; a < 16; a++) {   // with the queued ones; 0 not offered, -1 no stats
            lv[a] = a == IMP_REPAIR || a == 13 || upgrade_table_step(tab, a) <= 0 ? 0 : player_improvement_level(pl, t, a);
            if (lv[a] > 1) used += (lv[a] - 1) * improvement_points(a);
        }
        if (lv[IMP_RANGE] > 0 && lv[IMP_RANGE] <= max) range_left = (max - lv[IMP_RANGE] + 1) * improvement_points(IMP_RANGE);
        int fast = squadrons_lead(idx) && nv_role(td) == NR_FRIG && lv[IMP_SPEED] > 0;   // a frigate's speed: as its range
        if (fast && lv[IMP_SPEED] <= max) range_left += (max - lv[IMP_SPEED] + 1) * improvement_points(IMP_SPEED);
        for (int a = 0; a < 16 && nc < RS_CAND; a++) {
            if (lv[a] <= 0 || lv[a] > max) continue;   // not offered, or all its buys made
            int pts = improvement_points(a);
            int first = a == IMP_RANGE || (fast && a == IMP_SPEED);
            if (used + pts + (first ? range_left - pts : range_left) > cap) continue;   // the range ones' points kept
            struct rs_cand c = { .id = RS_IMP_IDS + t * 16 + a, .ut = (short)(t + 1), .attr = (short)a };
            float f = upgrade_table_price(tab, a) * (float)lv[a];   // in units of the type
            if ((float)cnt[t] * upgrade_table_step(tab, a) * (first ? RS_IMP_FIRST : 1.0f) < f) continue;   // AN IMPROVEMENT PAYS
            for (int r = 2; r < 7; r++) { int base = tech_data_get_cost(ud, r); c.cost[r] = base > 0 ? (int)((float)base * f + 0.0001f) : 0; }
            if (first) { c.rank = RS_LINE; c.score = -cnt[t]; }
            else { c.rank = RS_REST; c.score = (int)(((idx * 7919u + (unsigned)t * 131u + (unsigned)a * 2654435761u) >> 8) & 0xFFFFFF); }
            cand[nc++] = c;
        }
    }
    return nc;
}
internal int rs_cmp(const void *a, const void *b) {
    const struct rs_cand *x = a, *y = b;
    return x->rank != y->rank ? x->rank - y->rank : x->score != y->score ? (x->score < y->score ? -1 : 1) : x->id - y->id;
}
internal void research_tick(ee_player *pl, uint32_t now) {
    static struct rs_bld bl[RS_BLD];
    static struct rs_cand cand[RS_CAND];
    static short cnt[G_TYPES_N];   // every slot of the types table (AoC's from 768 on too)
    static uint8_t held[RS_IDS / 8 + 1];
    unsigned idx = pslot(player_get_index(pl));
    struct rsr_st *z = &g_rsr[idx];
    if (now < z->t) { memset(z, 0, sizeof *z); memset(g_rs_lost[idx], 0, sizeof g_rs_lost[idx]); memset(g_rs_hold[idx], 0, sizeof g_rs_hold[idx]); }
    if (z->t && now - z->t < RS_EVERY) return;
    z->t = now ? now : 1;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    if (!tt || !cm) return;
    int ep = tech_tree_get_epoch(tt), nb = 0, nc = 0, ncit = 0;
    // the next epoch's time read by index each time (timer 0: OpenEE64 keeps it as an unsigned long)
    if (z->ep != ep + 1) {   // an epoch reached (or its first look): the next one's time, as the game draws it - its own draw is in its update
        if (z->ep && civ_mgr_get_timers(cm, 0) <= now) civ_mgr_set_epoch_time(cm, now, 0);
        if (g_log) log_locked("# research: P%u at %.1f min: epoch %d, the next one due at %.1f min\n",
                              idx, now / 60000.0, ep, civ_mgr_get_timers(cm, 0) / 60000.0);
        z->ep = ep + 1;
    }
    memset(cnt, 0, sizeof cnt);
    memset(held, 0, sizeof held);
    FOR_PLAYER_UNITS(u, pl) {   // what it has: units by type, its finished buildings and their queues
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u)) continue;
        int t = unit_type_get_id(td), fam = unit_type_get_class_id(td);
        if (t >= 0 && t < G_TYPES_N && cnt[t] < 0x7FFF) cnt[t]++;
        ncit += is_citizen_type(t);
        if ((!class_is_building(fam)) || is_wall(t)) continue;
        if (!unit_is_built(u) || is_field_type(t)) continue;
        int cur = unit_get_producing(u), *qb = unit_get_queue_begin(u), *qe = unit_get_queue_end(u), nq = qb && qe > qb && qe - qb < 4096 ? (int)(qe - qb) : 0;
        int load = cur > 0 && cur != 100000, tech = 0;
        for (int j = -1; j < nq; j++) {
            int id = j < 0 ? (load ? cur : -1) : qb[j];
            if (id < 0 || id >= RS_IDS) continue;
            held[id >> 3] |= (uint8_t)(1 << (id & 7));
            ee_tech *q = tech_tree_lookup(tt, id);
            ee_tech_data *qd = q ? tech_get_data(q) : NULL;
            if (qd && !tech_data_get_is_object(qd)) tech = 1;
        }
        if (nb < RS_BLD) { bl[nb].u = u; bl[nb].type = t; bl[nb].load = load + nq; bl[nb].stuck = exits_stuck(u); bl[nb++].tech = tech; }
    }
    ap_owned(pl, idx);   // army.c: g_apo - the types it has or has on order
    g_rs_econ_first[idx] = ep >= FARM_EPOCH && ncit < g_min_workforce;   // econ.c follow_held: no epoch due or saved for yet (before the farms the copper plan has its own rule)
    int next = ep + 1, miss = requirements_missing(pl);
    ee_tech_data *ed = epoch_tech(pl, next);
    int pacing = cfg_of(pl)->pacing;
    int due = ed && !follow_held(pl) && (now >= civ_mgr_get_timers(cm, 0) || pacing == PACE_RUSH ||
                                         (pacing == PACE_FOLLOW && human_count()) ||
                                         (copper_mode(pl) && ep < FARM_EPOCH));
    z->due = due; z->miss = miss;
    for (int id = 14; id < RS_IDS; id++) {   // the candidates (0 .. 13: the epochs)
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        int inq = held[id >> 3] >> (id & 7) & 1, was = g_rs_lost[idx][id >> 3] >> (id & 7) & 1;
        g_rs_lost[idx][id >> 3] &= (uint8_t)~(1 << (id & 7));
        if (!d || tech_get_researched(t) || !tech_get_available(t) || tech_get_disabled(t) || tech_get_epoch(t) > ep || tech_data_get_is_object(d) || inq) continue;
        int cat = tech_data_get_category(d);
        if (cat != 0 && cat != 7) continue;
        if (cat == 7 && build_is("aoc") && !tech_data_get_aoc_new(d)) continue;   // the civilization powers' and special units' own: as econ.c's upgrades_retry
        if (!tech_get_queueable(t)) {   // marked queued, in no building
            if (!was) { g_rs_lost[idx][id >> 3] |= (uint8_t)(1 << (id & 7)); continue; }
            tech_set_queueable(t, 1); z->freed++;
        }
        struct rs_cand c = { .id = id, .t = t, .counts = tech_data_get_counts(d) };
        int sum = 0, units = 0, ordered = 0;
        for (int r = 2; r < 7; r++) { c.cost[r] = tech_data_get_cost(d, r) > 0 ? tech_data_get_cost(d, r) : 0; sum += c.cost[r]; }
        if (!sum || !rs_has_maker(d, bl, nb)) continue;   // no price: the data's "not used"; no building of its researches it: nothing to save for
        int home = rs_made_by(d, UT(B_TOWN_CENTER)) || rs_made_by(d, UT(B_CAPITOL)) || rs_made_by(d, UT(B_UNIVERSITY)) || rs_made_by(d, UT(B_HOSPITAL)) ||
                   rs_made_by(d, UT(B_GRANARY)) || rs_made_by(d, UT(B_GRANARY_IMPROVED));
        if (cat == 0) {
            if (home || rs_effect_on(d, UT(B_TEMPLE))) { c.rank = RS_ECON; c.score = (is_gather_tech(t) ? 0 : 100000) + sum; }
            else { c.rank = RS_REST; c.score = sum; }   // a temple's other techs
        } else {
            int line = rs_line(idx, d, cnt, &units, &ordered);
            if (line == 3) line = 1;   // a hero's: as a soldiers' line (heroes.c trains them; the upgrade makes the next one)
            if (line == 2) { c.rank = RS_ECON; c.score = 100000 + sum; }
            else if (line == 1 && (units >= RS_FIELDED || ordered)) { c.rank = RS_LINE; c.score = -units; }
            else { c.rank = RS_REST; c.score = sum; }
        }
        if (nc < RS_CAND) cand[nc++] = c;
    }
    nc = rs_improvements(pl, idx, tt, cnt, cand, nc);
    sim_sort(cand, (size_t)nc, sizeof *cand, rs_cmp);   // rs_cmp ends on the id: one order on every PC
    int hold[7] = { 0 }, waits[5] = { 0 }, buys = 0;
    int bw = g_rs_want[idx] - 1;   // build.c: the University, Hospital or Temple it saves for comes first - the techs are researched there (not its first production building: research does not wait for that)
    if (bw >= 0 && pr_kind(bw) >= 0) bw = -1;
    for (int r = 2; r < 7; r++) hold[r] = g_bd_com[idx][r] + (bw >= 0 ? unit_cost(pl, bw, r) : 0);   // ... and what build.c has laid and not paid
    memset(z->left, 0, sizeof z->left);
    for (int k = 1; k < 5; k++) z->next[k] = -1;
    char told[200] = "";
    for (int k = 0; k < nc; k++) {   // ranks 1 and 2: what the ranks above don't wait for
        struct rs_cand *c = &cand[k];
        if (c->rank > RS_LINE) break;
        z->left[c->rank]++;
        if (z->next[c->rank] < 0) z->next[c->rank] = c->id;
        struct rs_bld *m = !c->ut && rs_pays(pl, hold, c->cost) ? rs_maker(tech_get_data(c->t), bl, nb) : NULL;
        if (buys < 4 && (c->ut ? rs_pays(pl, hold, c->cost) && rs_buy_imp(pl, z, c, c->rank)
                               : m && rs_buy(z, m, c, c->rank))) {
            size_t l = strlen(told);
            if (l < sizeof told - 20) snprintf(told + l, sizeof told - l, " %d(rank %d)", c->id, c->rank);
            buys++; c->rank = 0;
            continue;
        }
        if (waits[c->rank]++ < (c->rank == RS_ECON ? RS_HOLD1 : RS_HOLD2)) for (int r = 2; r < 7; r++) hold[r] += c->cost[r];
    }
    for (int r = 2; r < 7; r++) g_rs_hold[idx][r] = hold[r] - g_bd_com[idx][r] - (bw >= 0 ? unit_cost(pl, bw, r) : 0);   // the rows add those themselves
    // THE LINES BEFORE THE EPOCH (the player 2026-11-15: "the ai lags behind on unit line upgrades, by our tiers line
    // upgrades (tier2) for units the ai has should come before aging up (tier3)"): the epoch is neither bought nor
    // saved for while a line upgrade of rank 2 is still to buy. What rank 2 waits for was held back from the epoch
    // before too - but only of the resources it costs: with gold short and food and iron in the bank the epoch went
    // first and the lines fell an epoch behind.
    if (z->left[RS_LINE] > 0) due = 0;
    g_rs_epoch[idx] = due && miss <= 0 && epoch_home(pl) ? next : 0;   // econ.c NO EPOCH WITHOUT ITS BUILDING
    // rank 3: the epoch - or, while a requirement is missing, the cheapest tech that counts for it
    ee_tech *et = ed ? tech_tree_lookup(tt, tech_data_get_id(ed)) : NULL;
    int ein = ed && tech_data_get_id(ed) >= 0 && tech_data_get_id(ed) < RS_IDS && (held[tech_data_get_id(ed) >> 3] >> (tech_data_get_id(ed) & 7) & 1);
    if (due && et && !ein && !tech_get_researched(et)) {
        z->left[RS_EPOCH] = 1; z->next[RS_EPOCH] = tech_data_get_id(ed);
        if (miss > 0) {
            struct rs_cand *best = NULL;
            int bsum = 0x7FFFFFFF;
            for (int k = 0; k < nc; k++) {
                int sum = 0;
                for (int r = 2; r < 7; r++) sum += cand[k].cost[r];
                if (cand[k].rank && cand[k].counts && sum < bsum) { bsum = sum; best = &cand[k]; }
            }
            struct rs_bld *m = best && rs_pays(pl, hold, best->cost) ? rs_maker(tech_get_data(best->t), bl, nb) : NULL;
            if (m && rs_buy(z, m, best, RS_EPOCH)) {
                size_t l = strlen(told);
                if (l < sizeof told - 32) snprintf(told + l, sizeof told - l, " %d(for the epoch)", best->id);
                best->rank = 0;
            }
        } else {
            if (!tech_get_queueable(et)) tech_set_queueable(et, 1);   // nothing holds it (ein): lost on its way, as the others
            struct rs_cand c = { .id = tech_data_get_id(ed), .t = et };
            for (int r = 2; r < 7; r++) c.cost[r] = epoch_cost(pl, next, r);
            struct rs_bld *m = rs_pays(pl, hold, c.cost) ? rs_maker(ed, bl, nb) : NULL;
            if (m && rs_buy(z, m, &c, RS_EPOCH)) {
                size_t l = strlen(told);
                if (l < sizeof told - 24) snprintf(told + l, sizeof told - l, " epoch %d", next);
            }
        }
    }
    // rank 4: with what no row of the priority list holds back (the epoch's and this file's among them)
    int rows[7] = { 0 }, any4 = 0;
    for (int k = 0; k < nc; k++) {
        struct rs_cand *c = &cand[k];
        if (c->rank != RS_REST) continue;
        z->left[RS_REST]++;
        if (z->next[RS_REST] < 0) z->next[RS_REST] = c->id;
        if (buys >= 4) continue;
        if (!any4++) prio_hold(pl, S_PLAN, rows, NULL);
        if (c->ut) { if (!rs_pays(pl, rows, c->cost) || !rs_buy_imp(pl, z, c, RS_REST)) continue; }
        else {
            struct rs_bld *m = rs_pays(pl, rows, c->cost) ? rs_maker(tech_get_data(c->t), bl, nb) : NULL;
            if (!m || !rs_buy(z, m, c, RS_REST)) continue;
        }
        buys++;
        for (int r = 2; r < 7; r++) rows[r] += c->cost[r];   // the stock is read again at the next look
        size_t l = strlen(told);
        if (l < sizeof told - 20) snprintf(told + l, sizeof told - l, " %d(rank 4)", c->id);
    }
    if (g_log && told[0])
        log_locked("# research: P%u at %.1f min, epoch %d: handed to its buildings:%s\n", idx, now / 60000.0, ep, told);
    if (g_log && (!z->log_t || now - z->log_t >= 60000)) {
        z->log_t = now ? now : 1;
        log_locked("# research: P%u at %.1f min, epoch %d: to buy rank 1 %d (next %d), rank 2 %d (next %d), rank 4 %d (next %d) | epoch %d: %s, due at %.1f min, requirements missing %d | "
                   "held back F%d W%d S%d G%d I%d | bought so far %u / %u / %u epochs and for them / %u (%u of them units' improvements), %u not taken, %u set free; the improvements cost %u\n",
                   idx, now / 60000.0, ep, z->left[1], z->next[1], z->left[2], z->next[2], z->left[4], z->next[4], next, !ed ? "none" : due ? "due" : "not due",
                   civ_mgr_get_timers(cm, 0) / 60000.0, miss, hold[2], hold[3], hold[4], hold[5], hold[6], z->bought[1],
                   z->bought[2], z->bought[3], z->bought[4], z->improved, z->refused, z->freed, z->imp_cost);
    }
}
internal void research_install(void) {
}
internal void research_new_game(void) { memset(g_rs_epoch, 0, sizeof g_rs_epoch); memset(g_rs_econ_first, 0, sizeof g_rs_econ_first); memset(g_rsr, 0, sizeof g_rsr); memset(g_rs_lost, 0, sizeof g_rs_lost); memset(g_rs_hold, 0, sizeof g_rs_hold); }
