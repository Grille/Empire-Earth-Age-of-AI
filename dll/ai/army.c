// ARMY SPENDING (docs/economy.md "Economy into army"). Included by eeaimod.c after citizens.c.
// The playtester: "later everything it can get hold of should be exploited and converted into better attack and
// defence capability". citizen_plan brought +15..+35 workers and +700..+2000 stone/gold/iron an hour, but no bigger
// army (Continental without the cheat 8 soldiers fewer).
// "# mil:" once a game minute (autotest; the mod's AIs and the vanilla players alike - nothing here acts): the stock
// F/W/S/G/I, the military account (g_bud, econ.c), the army (soldiers, siege, ships, aircraft: families as
// is_army_family, attack.c) and its value (the units' prices without the Cheat - the tech data's costs), the military
// production buildings finished by kind (Barracks, Archery Range, Stable, Siege Factory, Dock, Navy Yard, Airport,
// Tank Factory, Cyber Factory, Fortress) and the share of 5-second samples they were training, towers and wall pieces
// (finished), the techs researched (all / the line upgrades, category 7), the game's unit wishes (soldiers waiting in the
// unit manager's 14 request lists), population / cap / room, and this minute's military training requests through
// 0x49014F: calls, units asked, trained, and the refused calls by why - budget (the stock pays one, the budget's
// visible part doesn't), poor (the stock itself can't), room (no population room, or the fleet's / landing's room
// held), game (the game refused it: no building, not researched, queue full), substituted.
internal const enum ut_name k_am_bld[] = { UT_B_BARRACKS, UT_B_ARCHERY_RANGE, UT_B_STABLE, UT_B_SIEGE_FACTORY, UT_B_DOCK,
    UT_B_NAVY_YARD, UT_B_AIRPORT, UT_B_TANK_FACTORY, UT_B_CYBER_FACTORY, UT_B_FORTRESS };
#define AM_NK ((int)(sizeof k_am_bld / sizeof *k_am_bld))
struct am_min { unsigned calls, asked, trained, budget, poor, room, game, subs, short_[7]; };
internal struct am_st {
    uint32_t t, ts;            // last minute line, last busy sample
    unsigned min;
    struct am_min m;
    unsigned samples, busy, have;   // busy samples: building-samples training / all
    unsigned last_short[7];         // the last minute's budget shortages by resource (MIX)
} g_am[PLAYER_SLOTS];
internal void am_new_game(void) { memset(g_am, 0, sizeof g_am); }

// the price of a type without the Cheat (unit_cost's tech data, no AdjustCost)
internal int am_raw_cost(ee_player *pl, int type) {
    ee_unit_type *obj = type_data(type);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!obj || !tt) return 0;
    ee_tech *tech = tech_tree_lookup(tt, unit_type_get_tech(obj));
    ee_tech_data *data = tech ? tech_get_data(tech) : NULL;
    int c = 0;
    for (int r = 2; data && r < 7; r++) c += tech_data_get_cost(data, r);
    return c;
}
// a military training request through hook_train_units (econ.c), after the call: n trained
internal void am_train_note(ee_player *pl, unsigned idx, const int *req, int blocked, int sub_type, unsigned n, const int *stock, const int *vis) {
    struct am_min *m = &g_am[pslot(idx)].m;
    m->calls++;
    m->asked += (unsigned)(req[1] > 0 ? req[1] : 1);
    m->trained += n;
    if (sub_type) m->subs++;
    if (n) return;
    if (blocked) {
        int poor = 0;
        for (int r = 2; stock && r < 7; r++) poor |= stock[r] < unit_cost(pl, req[0], r);
        if (poor) m->poor++; else m->budget++;
        for (int r = 2; vis && r < 7; r++) m->short_[r] += vis[r] < unit_cost(pl, req[0], r);   // the budget's short resources
    } else if (g_am_noroom) m->room++;
    else m->game++;
}
// the production buildings of kind k: finished ones, those training
internal void am_bld(void *um, int type, int *have, int *busy) {
    uint8_t *q = type_list(um, type);
    *have = *busy = 0;
    for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && j < 128; j++) {
        ee_unit *b = deque_at(q, f + j);
        if (!b || !unit_alive(b) || !unit_is_built(b)) continue;
        (*have)++;
        int cur = unit_get_producing(b), *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b);
        if ((cur > 0 && cur != 100000) || (qb && qe > qb)) (*busy)++;
    }
}
// soldiers the game wants: the unit manager's 14 request lists (um +0xC + i*0x14 deques of 16-byte {type, count, ..},
// 256 a block - 0x4910BD), every entry but citizens. Read by game/world.c's um_request on every build: OpenEE64 holds
// the entries as longs, which a raw 16-byte read gets wrong on Linux and macOS
internal int am_wishes(ee_unit_mgr *um) {
    int n = 0;
    for (int i = 0; i < 14; i++) {
        uint8_t *dq = unit_mgr_request_at(um, i);
        for (unsigned k = 0, cnt = um_request_count(dq); k < cnt && k < 512; k++) {
            int ev[4], *e = um_request(dq, k, ev);
            if (e && !is_citizen_type(e[0]) && e[1] > 0) n += e[1];
        }
    }
    return n;
}
// what a land soldier's request sees held back (econ.c train_budget): the epoch, the fields' wood, a landing's
// transports, a fortress's wood, the navy account
internal void am_reserve(ee_player *pl, unsigned idx, int reserve[7]) {
    prio_hold(pl, S_PLAN | (soldiers_first(pl, idx, game_time()) ? S_RIVAL : 0), reserve, NULL);   // econ.c: the savings passed there are passed here
}
// ---- army_plan ([ai_base], bits; [autotest] v_army_plan for the variant players; docs/economy.md "Economy into army") ----
// From the Copper Age (farms: food no longer runs out), what the economy brings in and nobody spends becomes army:
// 1 FLOAT: every 10 s the stock above everything held back (am_reserve: the epoch, fields, landing, fortress, navy) is
//   watched for 2 minutes; what never dropped below that (money lying unused - the citizens, buildings and techs had
//   their chance) less a little for them (army_float_keep: 300 food/wood, army_float_keep_mineral: 100 stone/gold/iron)
//   tops up the military account, so the budget lets the army spend it.
// 2 FILL: the game trains soldiers only for its requests (the next attack's group, the home guard) - with the money and
//   the population room the army stays as it is. Every 10 s while the account pays a soldier: the room under the cap
//   less the citizens still missing (citizen_plan's goal), the fleet's and landing's room and 2 -> up to 5 more through
//   the train hook (the budget applies): the type the game itself asks for (its request lists) when it can train it,
//   else the strongest it can (substitution).
// 4 BUILD: every 30 s: the land production buildings (Barracks, Archery Range, Stable, Tank / Cyber Factory) trained
//   in 70%+ of the samples since the last look and the account holds 600+ -> one more of the kind that trains the
//   soldier FILL picks, up to 2 + workers / 15 of them (the build manager's own queue and placement, 0x46802D).
// 64 KIND: BUILD's busy share is that kind's alone, and while food, wood, gold and iron each lie at shelve_stock the
//   limit is 2 + cap / 30 at least (the shelf takes workers out). The player's save "standing army": P6 with 100000+
//   of every resource ordered Imperial Cuirassiers only - its 12 stables flat out with 80 queued each, its barracks and
//   ranges idle, 18% busy in all - and never got another stable. Head-to-head (mirrored, 12 games a cell, 50 min,
//   Continental map_size 1, 4 AIs from epoch 5): tests/scenarios/richcap.eeai (unit_limit 750, 20000 of each at
//   minutes 1, 15 and 30) with - without soldiers +16.0 (se 6.5), razed +16.0 (8.0), workers +25.9 (8.5), kills +36
//   (27), losses +68 (21); the plain late start all within noise (soldiers -1.9 (4.2), razed -1.9 (1.7)). Default
//   103 (39 + KIND) since 2026-10-27.
// 8 MIX, 16 UPGRADE: below. Only with an enemy on the AI's own continent (navy_detect: land or mixed maps).
// 32 LATE: FLOAT, FILL and BUILD only from army_plan_epoch (5, the Middle Ages). Why (docs/economy.md "Mines and army on
//   the small maps"): in a game from the Stone Age both sides hold their towns with towers and the Copper and Bronze Age
//   armies have nothing that breaks a tower line - against the base AI 19 of the mod's 28 soldiers lost died under
//   enemy towers (Continental Large 4 of 104, e9 2 of 24); 7 came in with the Copper Age (minute 22-37), added 2-5
//   soldiers and 6 losses, 5 of them under towers (kills - losses -5.5 (1.8)); head-to-head there +18 lost per AI, 13
//   under towers, -16.8 (4.4); the same with a population cap of 500 - not the map's size: Continental e9 gains.
//   Stopping the top-up while half of the last 4+ soldiers lost died under towers changed nothing (-16.6 (4.9)): the
//   trickle starts before the first attack shows the towers. With LATE Continental e0 plays as without, Continental
//   Large and e9 as 7.
// Measured first (# mil, the base AI at hard, 60 min, 3 maps x cheat x 20 seeds x both seats): the mod's stock is spent -
// the military account holds 2000-11000 that the stock never has, the army's orders are refused by the budget 2600-5000
// times from minute 20, short of wood, gold and iron (the stock above the reserve under one soldier's price; the reserves
// are small, 0-560), the production buildings train 12-34% of the time, no room refusals; food and wood pile up only in
// the last 15 minutes. So the economy, not the budget, buildings or room, caps the army.
// Paired against the build without (40 games a cell): 7 on Continental e0 soldiers at 60 min +4.5 (1.6) / +5.3 (2.2) (no
// cheat / cheat), 22 / 11 more trained, kills - losses -0.8 (3.3) / +7.0 (4.6), wins unchanged; on the islands the first
// version (FILL and BUILD everywhere) cost Small Islands e5 soldiers (-5 at 45 min) - now off there. Head-to-head
// (Continental e0, 4 AIs, 24 games): soldiers +4.2 (2.1), kills +1.1 (4.6), losses +14.4 (5.8); lowpop (20 games):
// kills +22.6 (11.1), losses -22.4 (10.2), razed +8.1 (3.0). MIX acted rarely (food seldom lies 500 above the reserve
// for 2 minutes), UPGRADE changed nothing (the game researches the deferred upgrades anyway, up7 unchanged).
// With fall_back (2026-10-22, docs/experiments.md): Continental Large 80 games a cell kills - losses -8.0 (8.2) / +8.1
// (7.2) but the mod's wins 35 -> 61 of 80 without the cheat, the base AI's 66 -> 60 with it; Continental e9 +3.6 (3.0) /
// +6.2 (4.1), wins 55 -> 65, base AI 55 -> 43; head-to-head Continental Large +46.0 (17.5). Default 39 (7 + LATE).
internal int g_army_plan = 103, g_v_army_plan = -1;
internal unsigned g_fp_n[PLAYER_SLOTS][3];   // ... soldiers trained so: for a push (its base over the water, where it gathers), in a defended territory, in one short of its share
internal unsigned sn_train_region(ee_player *pl, unsigned idx, int type, int pass, int *kind);   // stations.c
internal unsigned sn_train_ter(ee_player *pl, unsigned idx, int type, int pass, int *kind);      // stations.c
internal int g_army_keep[7] = { 0, 0, 300, 300, 100, 100, 100 };
#define AP_PASSES 6
internal int g_army_epoch = 5;   // LATE: army_plan_epoch
#define ARMY_PLAN(idx) PV(idx, g_v_army_plan, g_army_plan)
internal const enum ut_name k_ap_land[] = { UT_B_BARRACKS, UT_B_ARCHERY_RANGE, UT_B_STABLE, UT_B_TANK_FACTORY, UT_B_CYBER_FACTORY };
internal struct ap_st {
    uint32_t t, tb, look;
    int fl[12][7], nf, kf;          // the last 12 samples of stock - reserve
    unsigned busy[5], have[5]; int more_ok;      // land production samples since the last BUILD look, per kind (k_ap_land)
    unsigned added[7], fill, bld, mixed;   // since the last # mil line
    int last_type;
} g_ap[PLAYER_SLOTS];
internal uint8_t g_apo[PLAYER_SLOTS][G_TYPES_N];   // types owned or wished (ap_owned)
internal uint32_t g_apo_t[PLAYER_SLOTS];
internal struct { int id[48], n; } g_apu[PLAYER_SLOTS];   // line upgrades scheduled (UPGRADE)
internal void ap_new_game(void) { memset(g_ap, 0, sizeof g_ap); memset(g_apo_t, 0, sizeof g_apo_t); memset(g_apu, 0, sizeof g_apu); }
internal void ap_upgrades(ee_player *pl, unsigned idx);
internal int navy_land(unsigned idx);   // navy.c
internal int ar_fill_type(ee_player *pl, unsigned idx, const int *vis, int own, uint32_t now);   // armies.c TRAINING BY NEED

// the land soldier type to train with what vis pays: the first the game asks for (its request lists) that it can train
// now and vis pays, else the strongest trainable that vis pays (substitute_soldier)
internal int ap_type(ee_player *pl, unsigned idx, ee_unit_mgr *um, const int *vis) {
    for (int i = 0; i < 14; i++) {
        uint8_t *dq = unit_mgr_request_at(um, i);
        for (unsigned k = 0, cnt = um_request_count(dq); k < cnt && k < 512; k++) {
            int ev[4], *e = um_request(dq, k, ev), ok = 1;   // the entry as its own type (am_wishes)
            if (!e || e[1] <= 0 || !land_soldier(e[0]) || soldier_score(e[0]) <= 0) continue;
            for (int r = 2; r < 7; r++) if (vis[r] < unit_cost(pl, e[0], r)) ok = 0;
            if (ok && can_build(pl, e[0])) return e[0];
        }
    }
    int got = 0;
    return substitute_soldier(pl, idx, vis, 1, &got);
}
internal int towns_production(ee_player *pl, unsigned idx, int type);   // towns.c
// a finished building of its that stands idle trains the type (its tech's makers)
internal int ap_trains_now(ee_player *pl, int type) {
    ee_unit_type *td = type_data(type);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *t = td && tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    ee_tech_data *d = t ? tech_get_data(t) : NULL;
    int *b = d ? tech_data_get_makers_begin(d) : NULL, *e = d ? tech_data_get_makers_end(d) : NULL;
    ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    for (int *p = b; um && b && e > b && e - b < 16 && p < e; p++) {
        int h = 0, busy = 0;
        am_bld(um, *p, &h, &busy);
        if (h > busy) return 1;
    }
    return 0;
}
// the bank above what is held back pays AP_MORE_UNITS of the type: its production, not its money, is what holds the army back
#define AP_MORE_UNITS 10
#define AP_CIT_FOOD 4   // CITIZENS FIRST: the missing citizens whose food the soldiers' orders leave
internal int ap_pays_more(ee_player *pl, unsigned idx, int type) {
    int res[7] = { 0 };
    am_reserve(pl, idx, res);
    for (int r = 2; r < 7; r++) {
        int c = unit_cost(pl, type, r);
        if (c > 0 && player_get_stock(pl, r) - res[r] < c * AP_MORE_UNITS) return 0;
    }
    return 1;
}
// stations.c THE RESERVE's FULL STEAM: the bank pays for training on - AP_MORE_UNITS of FILL's last type above the reserves
internal int ap_training_pays(ee_player *pl, unsigned idx) {
    int t = g_ap[idx].last_type;
    return t > 0 && can_build(pl, t) && ap_pays_more(pl, idx, t);
}
// the game's computer player off - FILL's own type: A BALANCED ARMY's, a type an idle building of its trains (the
// strongest of all came from the Barracks every time: it trained without a pause, the Archery Range and the Stable
// beside it stood idle and 3 of 4 orders trained nothing). No AA units: how many it has is defence.c's anti-air (the
// player 2026-11-20, half of its AA wanted - with it halved the factory it lays for them stood idle and was filled with
// them here: 14 standing of 7 wanted)
internal int ap_no_aa(int t) { ee_unit_type *td = type_data(t); return td && unit_type_get_family(td) != KIND_LAND_AA; }
// A BALANCED ARMY (the player 2026-11-30, P2 at minute 127
// with 9197 wood, 8399 food, 2437 gold and 258 iron training Macemen (30 food, 30 iron) - 334 of them beside 80 Simple
// Bowmen: "i would expect it to go for bowmen", "the 'strongest' units is a trap anayways, since its all rock paper
// sicors... maceman arent automaticly better or even the savest bet rather than spearman or bowman. against spearman or
// horses the ais army would be a bust", "the ai not knowing the enemy yet is fine, but than it shoudl default to a
// balanced army"). hp x attack knows no range nor counter: the Simple Bowman (855) lost to every other kind, the
// Maceman (1950) to the Horseman (4080). The counters to the enemy it knows are armies.c's TRAINING BY NEED, which
// overrides this; without one FILL trains the family of soldiers (the data's: sword, spear, archer, lancer ...) it has
// the fewest of among those it can train now - first among the types the bank pays AP_MORE_UNITS of (a nearly empty
// resource no longer decides: the iron's 258 bought the Macemen while 9000 wood lay idle), the strongest of a family
// only between its own (the newest of a line). Not a soldier: a hero (heroes.c), a priest, a family of citizens (the
// Diplomat, 250 food and 100 gold: picked as the strongest in tests).
// Measured against the strongest (h2h mirrored, Continental 4 AIs from the Copper Age, 60 minutes, seeds 1-5): B (the
// strongest) - A (this) kills +0.25 (se 10.8), losses +2.45 (7.7), soldiers +2.15 (2.6), all alive - even; on by the
// player's call. The strongest's armies there: Macemen and Diplomats; this: Macemen, Spearmen, Bowmen ... by turns.
#define AP_FAMS 64
internal int ap_mix_ok(int t) {
    ee_unit_type *td = type_data(t);
    if (!td || !land_soldier(t) || !ap_no_aa(t) || unit_type_get_attack(td) <= 0) return 0;
    int f = unit_type_get_family(td);
    return f != KIND_HERO && f != KIND_PRIEST && f != KIND_CITIZEN && f > 0 && f < AP_FAMS;
}
// its land soldiers by family, counted once a look (a game time)
internal const int *ap_family_counts(ee_player *pl, unsigned idx) {
    static int n[PLAYER_SLOTS][AP_FAMS];
    static uint32_t t[PLAYER_SLOTS];
    idx = pslot(idx);
    uint32_t now = game_time();
    if (t[idx] == now + 1) return n[idx];
    t[idx] = now + 1;
    memset(n[idx], 0, sizeof n[idx]);
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !ap_mix_ok(unit_type_get_id(td))) continue;
        n[idx][unit_type_get_family(td)]++;
    }
    return n[idx];
}
// is t a better pick than b for A BALANCED ARMY: the bank's tier first, then the family it has fewer of, then the stronger
internal int ap_mix_better(ee_player *pl, unsigned idx, const int *fn, int t, int b) {
    if (!b) return 1;
    int pt = ap_pays_more(pl, idx, t), pb = ap_pays_more(pl, idx, b);
    if (pt != pb) return pt > pb;
    int nt = fn[unit_type_get_family(type_data(t))], nb = fn[unit_type_get_family(type_data(b))];
    if (nt != nb) return nt < nb;
    return soldier_score(t) > soldier_score(b);
}
// FILL's own type: vis pays it (NULL: anything), idle: an idle building of its trains it now
internal int ap_mix_type(ee_player *pl, unsigned idx, const int *vis, int idle) {
    const int *fn = ap_family_counts(pl, idx);
    int best = 0;
    for (int t = 0; t < G_TYPES_N; t++) {
        // offered, not can_build: that asks for the price too, and under 30 food no soldier was found at all - nothing
        // ordered, so nothing saved for (ap_idle_type), though the caller asked what it lacks: against the player's early
        // attack (tests/scenarios/rush_screen.eeai) the army never saved once in 18 of 28 games of 60 minutes (2026-12-31)
        if (!ap_mix_ok(t) || !prio_buildable(pl, t)) continue;
        int pays = 1, paid = 0;
        for (int r = 2; r < 7; r++) { int c = unit_cost(pl, t, r); paid |= c > 0; if (vis && vis[r] < c) pays = 0; }
        if (!pays || !paid || (idle && !ap_trains_now(pl, t)) || !ap_mix_better(pl, idx, fn, t, best)) continue;
        best = t;
    }
    return best;
}
// nothing it pays (the citizens' orders take the food as it comes in): the family it lacks all the same - the order is
// refused and saved for (econ.c train_budget), which is what gets the army its turn
internal int ap_idle_type(ee_player *pl, unsigned idx, const int *vis) {
    int t = ap_mix_type(pl, idx, vis, 1);
    return t ? t : ap_mix_type(pl, idx, NULL, 1);
}
// the production building of a unit type (its tech's building list, data +0x10..+0x14) among the land kinds
internal int ap_producer(ee_player *pl, int type) {
    ee_unit_type *td = type_data(type);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *t = td && tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    ee_tech_data *d = t ? tech_get_data(t) : NULL;
    int *b = d ? tech_data_get_makers_begin(d) : NULL, *e = d ? tech_data_get_makers_end(d) : NULL;
    for (int *p = b; b && e > b && e - b < 16 && p < e; p++)
        for (size_t k = 0; k < sizeof k_ap_land / sizeof *k_ap_land; k++) if (*p == g_ut[k_ap_land[k]]) return *p;
    return 0;
}
// OUTDATED UNITS ATTACK (no switch since 2026-11-27, it was [ai_base] outdated_attack - the player 2026-10-28, not measured: a large part of
// P6's population cap filled with units no upgrade reaches any more; better they do some damage before they are
// completely outclassed). A unit type's tech has a last epoch (tech +0x18; the game offers it up to there - Imperial
// Cuirassier 312: epoch 8 only); a line upgrade turns the units of a line into the new type, so units of a type whose
// last epoch is behind the AI's are ones nothing upgrades again - on the player's save P6 in epoch 11 had 98 Imperial
// Cuirassiers, Partisans, Knights, Pilums, Vikings. Every 5 minutes, at least 8 such land units (class Land: soldiers
// and siege; not heroes, priests, citizens) in none of its attack subgroups (ou_members) and free for the combat
// manager form an attack group of the game's own
// (attack.c ag_launch) against the enemy building nearest their middle - a tower or fortress only when no other is
// left. They fight to the end (the player: they only lose worth from here on - this is a way to be rid of them while
// doing damage): no staging point (stage.c), no falling back or healing (cover.c), no rally (mass.c) - ou_sortie /
// ou_sortie_sg. "# outdated:" lines.
internal ee_attack_group *ag_launch(ee_player *pl, const int *serials, int n, ee_unit *target, int *ok, int *nsg);   // attack.c
internal int defence_stats(ee_unit *u, float *range, float *attack);   // attack.c
// the units in pl's attack subgroups (attack commander player +0xB8C +0x48: its groups a deque, a group's subgroups
// +8..+0xC, a subgroup's members' records) - the combat manager's free test (0x4707D8) doesn't see them: right after
// the sortie its units were all "free" again, and every 5 minutes a new group took them from the last one
// the units sent (by pointer and id: a dead one's memory is used again), per AI
internal struct { ee_unit *u; int id; } g_ou_sent[PLAYER_SLOTS][256];
internal int g_ou_nsent[PLAYER_SLOTS];
internal int ou_sortie(ee_player *pl, ee_unit *u) {
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    if (!pl || !u || !g_ou_nsent[idx]) return 0;
    // pointer and serial together: a dead unit's entry at a reused address must not hide the new unit's later one (the
    // heap reuses addresses differently on each PC)
    int id = unit_get_serial(u);
    for (int k = 0; k < g_ou_nsent[idx]; k++) if (g_ou_sent[idx][k].u == u && g_ou_sent[idx][k].id == id) return 1;
    return 0;
}
// a subgroup of a sortie: one of its members sent
internal int ou_sortie_sg(ee_attack_subgroup *sg) {
    ee_player *pl = sg ? attack_subgroup_get_player(sg) : NULL;
    if (!pl || !g_ou_nsent[pslot(player_get_index(pl))]) return 0;
    for (ee_asg_unit **r = attack_subgroup_get_units_begin(sg); r && r < attack_subgroup_get_units_end(sg); r++)
        if (*r && ou_sortie(pl, asg_unit_get_unit(*r))) return 1;
    return 0;
}
internal int ou_members(ee_player *pl, ee_unit **out, int max) {
    ee_combat_mgr *cbm = player_get_combat_mgr(pl); ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    if (!cmd) return 0;
    uint8_t *dq = attack_cmd_groups_at(cmd);
    int n = 0;
    for (unsigned k = 0, first = deque_front(dq), cnt = deque_count(dq); k < cnt && k < 64; k++) {
        ee_attack_group *g = deque_at(dq, first + k);
        for (ee_attack_subgroup **sp = g ? attack_group_get_subgroups_begin(g) : NULL; sp && sp < attack_group_get_subgroups_end(g); sp++)
            for (ee_asg_unit **r = *sp ? attack_subgroup_get_units_begin(*sp) : NULL; r && r < attack_subgroup_get_units_end(*sp) && n < max; r++)
                if (*r && asg_unit_get_unit(*r)) out[n++] = asg_unit_get_unit(*r);
    }
    return n;
}
internal int ou_outdated(ee_player *pl, ee_tech_tree *tt, ee_unit_type *td, int epoch) {
    if (unit_type_get_class_id(td) != CLS_LAND || is_citizen_type(unit_type_get_id(td))) return 0;
    ee_tech *t = tech_tree_lookup(tt, unit_type_get_tech(td));
    (void)pl;
    return t && tech_get_last_epoch(t) < epoch;
}
internal void outdated_attack(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (is_vanilla(pl)) return;
    if (now < last[idx]) { last[idx] = 0; g_ou_nsent[idx] = 0; }   // a new game
    if (last[idx] && now - last[idx] < 300000) return;
    ee_combat_mgr *cm = player_get_combat_mgr(pl);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    int epoch = current_epoch(pl);
    if (!cm || !tt || epoch < 0) return;
    last[idx] = now ? now : 1;
    static int ids[256];
    static ee_unit *sent[256];
    static ee_unit *mem[4096];
    int nm = ou_members(pl, mem, 4096);
    int n = 0, busy = 0, types[8] = { 0 }, tn[8] = { 0 }, nt = 0;
    long sx = 0, sy = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !ou_outdated(pl, tt, it.td, epoch)) continue;
        int k0 = 0;
        while (k0 < nm && mem[k0] != u) k0++;
        if (k0 < nm || !combat_mgr_unit_free(cm, unit_get_physics(u))) { busy++; continue; }
        if (n == 256) continue;
        sent[n] = u; ids[n++] = unit_get_serial(u); sx += unit_get_x(u); sy += unit_get_y(u);
        int ty = unit_type_get_id(it.td), k = 0;
        while (k < nt && types[k] != ty) k++;
        if (k == nt && nt < 8) types[nt++] = ty;   // LIMIT: for the log
        if (k < 8) tn[k]++;
    }
    if (n < 8) return;
    ivec2 mid = iv2((int)(sx / n), (int)(sy / n));
    ee_unit *best = NULL, *best_def = NULL;
    long bd = 0, bdd = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        int fam = unit_type_get_class_id(it.td);
        if (!unit_alive(u) || !is_enemy(pl, o) || is_out(o) || (!class_is_building(fam)) || is_wall(unit_type_get_id(it.td)))
            continue;
        float r, a;
        long d = ivec2_dist2(unit_get_tile(u), mid);
        if (fam == CLS_FORTRESS || defence_stats(u, &r, &a)) { if (!best_def || d < bdd) { best_def = u; bdd = d; } }
        else if (!best || d < bd) { best = u; bd = d; }
    }
    if (!best) best = best_def;
    if (!best) return;
    int ok = 0, nsg = 0;
    ee_attack_group *g = ag_launch(pl, ids, n, best, &ok, &nsg);
    if (g) {   // the sent: the living ones of earlier sorties, then these
        int m = 0;
        for (int k = 0; k < g_ou_nsent[idx]; k++) {
            ee_unit *v = g_ou_sent[idx][k].u;
            if (unit_same(v, g_ou_sent[idx][k].id) && unit_get_owner(v) == pl && unit_alive(v))
                g_ou_sent[idx][m++] = g_ou_sent[idx][k];
        }
        for (int k = 0; k < n && m < 256; k++) { g_ou_sent[idx][m].u = sent[k]; g_ou_sent[idx][m].id = unit_get_serial(sent[k]); m++; }
        g_ou_nsent[idx] = m;
    }
    if (!g_log) return;
    char tl[120] = "";
    for (int k = 0; k < nt; k++) { size_t l = strlen(tl); snprintf(tl + l, sizeof tl - l, " %dx%d", tn[k], types[k]); }
    fprintf(g_log, "# outdated: P%u at %.1f min (epoch %d): %d outdated land units (%s; %d more in groups) at %d,%d -> type %d of P%d at %d,%d: %s, %d subgroups\n",
            idx, now / 60000.0, epoch, n, tl + (tl[0] == ' '), busy, mid.x, mid.y, unit_type_id(best),
            unit_owner_index(best), unit_get_x(best), unit_get_y(best), g ? "attacking" : ok ? "no group made" : "refused", nsg);
}
internal void army_plan_tick(ee_player *pl, unsigned idx, uint32_t now) {
    outdated_attack(pl, idx, now);
    int wfa = wf_army(pl, idx), plan = ARMY_PLAN(idx) | wfa;   // citizens.c workforce_plan ARMY: FILL + BUILD at a high cap
    struct ap_st *a = &g_ap[idx];
    if (now < a->t) memset(a, 0, sizeof *a);
    if (!plan || (a->t && now - a->t < 10000)) return;
    a->t = now ? now : 1;
    if ((plan & 16) && (now < a->tb || now - a->tb >= 30000)) { a->tb = now ? now : 1; ap_upgrades(pl, idx); }   // UPGRADE
    // only with an enemy on its own continent (navy.c navy_detect, 10 s in): on the islands (every enemy across the water)
    // the money is the navy's and the landings' - the first plan there (all of it) cost soldiers on Small Islands
    // own_soldiers (econ.c EVERY UNIT THE MOD'S): the game's requests no longer train the force's soldiers - FILL is
    // their training wherever the force has them, every epoch from the Copper Age (before it the game's groups trained
    // them all: none at all in the first smoke games, 2026-11-13)
    // the game's computer player off: FILL is the one trainer of the land soldiers (no request of the game's, no home
    // guard - defence.c), from the first epoch
    int off = !GAME_AI(idx), own = off || (ar_on(pl, idx));
    if ((current_epoch(pl) < FARM_EPOCH && !off) || (!navy_land(idx) && !wfa && !own)) return;
    if ((plan & 32) && current_epoch(pl) < g_army_epoch && !own) return;   // LATE
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!um || !bm) return;
    if (plan & 9) {   // FLOAT (the 2-minute watch MIX reads too)
        int res[7] = { 0 };
        am_reserve(pl, idx, res);
        for (int r = 2; r < 7; r++) a->fl[a->kf][r] = player_get_stock(pl, r) - res[r];
        a->kf = (a->kf + 1) % 12;
        if (a->nf < 12) a->nf++;
        if (a->nf == 12 && (plan & 1))
            for (int r = 2; r < 7; r++) {
                int mn = a->fl[0][r];
                for (int k = 1; k < 12; k++) if (a->fl[k][r] < mn) mn = a->fl[k][r];
                float top = (float)(mn - g_army_keep[r]);
                if (top > g_bud[idx].mil[r]) { a->added[r] += (unsigned)(top - g_bud[idx].mil[r]); g_bud[idx].mil[r] = top; }
            }
    }
    static const int big[7] = { 0, 0, 1 << 20, 1 << 20, 1 << 20, 1 << 20, 1 << 20 };
    int type = (plan & 4) ? ap_type(pl, idx, um, big) : 0;   // BUILD: what the game would train
    if (type) a->last_type = type;
    int filled = 0;
    // the game's computer player off: up to AP_PASSES orders a look, each into another idle building (one order, one
    // type, one building every 10 s left the others idle beside a full bank)
    for (int pass = 0; (plan & 2) && pass < (off ? AP_PASSES : 1); pass++) {   // FILL: what the account and the stock above the reserves pay
        int res[7] = { 0 }, vis[7] = { 0 };
        am_reserve(pl, idx, res);
        for (int r = 2; r < 7; r++) {
            vis[r] = player_get_stock(pl, r) - res[r];   // read each pass: the last pass's orders spent
            if (vis[r] > (int)g_bud[idx].mil[r]) vis[r] = (int)g_bud[idx].mil[r];
        }
        int cap = unit_limit(pl);
        int room = cap - unit_mgr_get_in_production(um) - player_population(pl, 1, 0);
        int goal = g_czp[idx].goal ? g_czp[idx].goal : unit_mgr_citizens_wanted(um);
        int miss = shelf_held(idx) > 0 ? 0 : goal - workforce(pl);   // bunker.c: citizens on the shelf are not missing - their room is the army's
        // THE CITIZENS' ROOM (the player's game of 2026-11-15, P4 at minute 139: "lots of food gold and irons, but it dosnt
        // produce more units" - 64,000 food, 7,200 gold, 8,400 iron, 64 production buildings, its population 920 to 943 of
        // 1015 for 20 minutes and its soldiers down from 428 to 346): the room was held for the citizens the game's share of
        // the limit wants (45%: 456) less those at work (about 370 - the ones inside its Town Centers not counted), 70
        // to 90, while its own orders for citizens asked for none (cz_wanted: no more than the economy uses). With the
        // game's computer player off the room held is for the citizens its orders still ask for, those inside counted.
        if (off && miss > 0) { int m2 = cz_wanted(pl, idx, um, unit_mgr_citizens_wanted(um)) - unit_mgr_citizens(um); if (m2 < miss) miss = m2; }
        // CITIZENS FIRST (the player 2026-11-16: "red has a single citecens left that gathers food, but instead of training
        // citecens to recover its econemy it produces soilders" - 1 citizen bringing 15 food a minute, every 30 of it a
        // soldier's, the bank never at a citizen's 50): with the game's computer player off, while citizens are missing
        // the food of the next AP_CIT_FOOD of them is held from the soldiers' orders.
        if (off && miss > 0) {
            int hold = (miss < AP_CIT_FOOD ? miss : AP_CIT_FOOD) * unit_cost(pl, UT(CITIZEN), 2);
            int food = player_get_stock(pl, 2);
            if (vis[2] > food - hold) vis[2] = food - hold > 0 ? food - hold : 0;
        }
        int free = room - (miss > 0 ? miss : 0) - landing_room_reserve(pl) - navy_room_reserve(pl) - 2;
        int ft = free <= 0 ? 0 : off ? ap_idle_type(pl, idx, vis) : ap_type(pl, idx, um, vis);
        if (free > 0) ft = ar_fill_type(pl, idx, vis, ft, now);   // armies.c TRAINING BY NEED
        {   // the room once a minute: what holds its orders back
            static uint32_t room_t[PLAYER_SLOTS];
            if (off && !pass && g_log && (!room_t[idx] || now < room_t[idx] || now - room_t[idx] >= 60000)) {
                room_t[idx] = now ? now : 1;
                log_locked("# army: P%u at %.1f min: the room %d of %d (in production %d), held for citizens %d (wanted %d, there %d, at work %d), a landing %d, the fleet %d - free for soldiers %d, the type %d\n",
                           idx, now / 60000.0, room, cap, unit_mgr_get_in_production(um), miss > 0 ? miss : 0, goal, unit_mgr_citizens(um), workforce(pl), landing_room_reserve(pl), navy_room_reserve(pl), free, ft);
                char held[240];
                prio_say(pl, S_MIL | (soldiers_first(pl, idx, now) ? S_RIVAL : 0), held, sizeof held);   // as its order is judged (econ.c train_budget)
                log_locked("# army: P%u at %.1f min: for soldiers %d food, %d wood, %d gold, %d iron of %d, %d, %d, %d - wood/gold/iron held back by:%s%s\n", idx, now / 60000.0, vis[2], vis[3], vis[5], vis[6],
                           player_get_stock(pl, 2), player_get_stock(pl, 3), player_get_stock(pl, 5), player_get_stock(pl, 6), held[0] ? held : " nothing", recovering(pl) ? " | recovering: citizens first" : "");
                log_locked("# army: P%u at %.1f min: where the fight is - trained for a push (its base over the water, where it gathers) %u, in a defended territory %u, in one short of its share %u\n", idx, now / 60000.0, g_fp_n[idx][0], g_fp_n[idx][1], g_fp_n[idx][2]);
            }
        }
        filled = ft;
        if (ft) {
            int req[4] = { ft, free < 5 ? free : 5, 0, 0 }, kind = 0, there = -1;
            unsigned n = 0, ter = TER_NONE;
            if (off && TA_ON(idx)) ter = sn_train_ter(pl, idx, ft, pass, &kind);   // PRODUCTION WHERE THE FIGHT IS (stations.c), by territory (econ.c TRAINED WHERE WANTED)
            else if (off) req[3] = (int)sn_train_region(pl, idx, ft, pass, &kind);   // ... by region
            if (ter != TER_NONE) there = train_at(um, req, ter, NULL);
            if (there > 0) { n = (unsigned)there; g_fp_n[idx][kind] += n; }
            else hook_train_units(um, req, (uintptr_t)&n);   // none named, or none trains it there now: the game's pick
            if (req[3] && n) g_fp_n[idx][kind] += n;
            else if (req[3]) { req[3] = 0; hook_train_units(um, req, (uintptr_t)&n); }   // none trains it there now: the game's pick
            a->fill += n;
            if (!n) break;
        } else break;
    }
    if (plan & 4) {   // BUILD: the samples come with the 10-s tick, a look every 30 s
        int nb = 0, kb = -1;
        for (int k = 0; k < 5; k++) {
            int h, b;
            am_bld(um, g_ut[k_ap_land[k]], &h, &b);
            a->have[k] += (unsigned)h; a->busy[k] += (unsigned)b; nb += h;
        }
        unsigned have = 0, busy = 0, kh = 0;
        if (off && filled) a->last_type = filled;   // the game's computer player off: the kind FILL's type comes from
        // THE BANK'S KIND (the player's game of 2026-11-15, P4 at minute 140: "50k food, 1.5k gold, 22k iron, any no army
        // for it???" - 100,000 wood too, 369 citizens, 160 soldiers and 7 land production buildings: its one Tank
        // Factory and its 2 Barracks trained what food and iron pay (Gladiators, Sentinels: no gold) one order at a time,
        // and one more was asked for the type FILL picked last - a mech, for gold it had none of - or not at all):
        // with the game's computer player off the building asked for is the kind of A BALANCED ARMY's pick among the
        // soldiers the bank pays AP_MORE_UNITS of whose kinds are busy (the strongest of them before: the Horseman's
        // Stables, 8 of them beside 2 Archery Ranges).
        if (off && now - a->look >= 30000) {
            int mt = 0;
            const int *fn = ap_family_counts(pl, idx);
            for (int t = 0; t < G_TYPES_N; t++) {
                if (!ap_mix_ok(t) || !can_build(pl, t) || !ap_pays_more(pl, idx, t)) continue;
                int pb = ap_producer(pl, t), k = 0;
                while (k < 5 && g_ut[k_ap_land[k]] != pb) k++;
                if (!pb || k == 5 || !a->have[k] || a->busy[k] * 10 < a->have[k] * 7) continue;
                if (ap_mix_better(pl, idx, fn, t, mt)) mt = t;
            }
            a->last_type = mt ? mt : a->last_type;
            a->more_ok = mt != 0;
        }
        int bt = a->last_type ? ap_producer(pl, a->last_type) : 0;
        for (int k = 0; k < 5; k++) if (bt && g_ut[k_ap_land[k]] == bt) kb = k;
        for (int k = 0; k < 5; k++) { have += a->have[k]; busy += a->busy[k]; }
        kh = have;
        if ((plan & 64) || off) { busy = kb >= 0 ? a->busy[kb] : 0; kh = kb >= 0 ? a->have[kb] : 0; }   // KIND: that kind's share
        if (now < a->look) a->look = 0;
        if (now - a->look >= 30000 && have >= 3) {
            a->look = now ? now : 1;
            float acc = 0;
            for (int r = 2; r < 7; r++) acc += g_bud[idx].mil[r] > 0 ? g_bud[idx].mil[r] : 0;
            int lim = off ? 2 + unit_limit(pl) / 30 : 2 + workforce(pl) / 15;   // off: by the population it may have (citizens on the shelf are no measure)
            if ((plan & 64) && shelf_rich(pl, g_shelve_stock) && lim < 2 + unit_limit(pl) / 30)
                lim = 2 + unit_limit(pl) / 30;
            if (bt && kh > 0 && busy * 10 >= kh * 7 && acc >= 600 && nb < lim &&
                (!off || (a->more_ok && ap_pays_more(pl, idx, a->last_type))) &&   // off: not when money is what its buildings wait for (the player's game of 2026-11-15: twenty Tank Factories in a row beside 650 gold and 137 iron - each "busy" with an order it could not pay)
                (off ? !g_pr_more[idx] : !build_mgr_queued(bm, bt)) &&   // off: what its build manager still lists nobody builds
                can_build(pl, bt)) {
                int fwd = GAME_AI(idx) ? towns_production(pl, idx, bt) : 0;   // towns.c FORWARD: in the town nearest the enemy
                if (!GAME_AI(idx)) g_pr_more[idx] = bt;   // produce.c: in the hub that wants the most (the build manager's queue is worked by nobody then)
                else if (!fwd) build_mgr_request_one(bm, bt);
                a->bld++;
                if (g_log) fprintf(g_log, "# army: P%u at %.1f min: production busy %u/%u, %d buildings, account %.0f - one more %d (for type %d)%s\n",
                                   idx, now / 60000.0, busy, kh, nb, acc, bt, a->last_type, fwd ? " in a town" : "");
            }
            memset(a->busy, 0, sizeof a->busy); memset(a->have, 0, sizeof a->have);
        }
    }
}
// MIX (8): after the worker targets (hook_compute_targets, after cz_targets): the army's orders are refused for wood,
// gold and iron (soldiers cost food and one of those: knights 60 food 60 gold, long bows 40 wood 30 gold) while food
// piles up. While food lies unused (FLOAT's 2-minute low of food above the reserve at least army_mix_food, 500) and
// the army's orders were refused for wood, gold or iron (10+ times in the last minute or so), up to 8 workers of the
// food target go to the most refused of them with room (wood always, a metal up to its mine slots near drop sites) -
// food keeps two thirds of its target and citizen_plan's FEED; econ_rebalance then moves the gatherers
internal int g_army_mix_food = 500;
internal void ap_targets(ee_resource_mgr *rm) {
    ee_player *pl = resource_mgr_player(rm);
    if (!pl) return;
    unsigned idx = pslot(player_get_index(pl));
    struct ap_st *a = &g_ap[idx];
    if (!(ARMY_PLAN(idx) & 8) || current_epoch(pl) < FARM_EPOCH || a->nf < 12) return;
    int mn = a->fl[0][2];
    for (int k = 1; k < 12; k++) if (a->fl[k][2] < mn) mn = a->fl[k][2];
    if (mn < g_army_mix_food) return;
    // the targets by their accessors (OpenEE64 holds them as unsigned longs: no int* reaches them on Linux and macOS)
    int floor_ = (int)resource_mgr_get_target(rm, 2) * 2 / 3;
    if (g_czp[idx].feed > floor_) floor_ = g_czp[idx].feed;
    int moves = (int)resource_mgr_get_target(rm, 2) - floor_;
    if (moves > 8) moves = 8;
    struct am_st *z = &g_am[idx];
    unsigned done = 0;   // resources tried
    while (moves > 0) {
        int best = 0;
        unsigned bs = 9;
        for (int r = 3; r < 7; r++) {
            unsigned sh = z->last_short[r] + z->m.short_[r];
            if (r != 4 && !(done >> r & 1) && sh > bs) { bs = sh; best = r; }
        }
        if (!best) return;
        done |= 1u << best;
        int lim = best == 3 ? 0x7FFFFFFF : (g_mf[idx].slots[best] > rm_count(rm, best) ? g_mf[idx].slots[best] : rm_count(rm, best));
        for (; moves > 0 && (int)resource_mgr_get_target(rm, best) < lim; moves--) {
            resource_mgr_set_target(rm, 2, resource_mgr_get_target(rm, 2) - 1);
            resource_mgr_set_target(rm, best, resource_mgr_get_target(rm, best) + 1);
            a->mixed++;
        }
    }
}
// UPGRADE (16): paid_upgrades (econ.c) schedules every line upgrade of an epoch (category 7) at the epoch - each paid at
// its building (Copper Age 3080: 40 food 40 iron), whether the AI has the line or not (the base AI gets them free). Here
// a line upgrade (an effect of kind 0x13: type +0x14 -> +0x18, 0x5BA59D) waits until the AI has a unit or building of
// the old or the new type, or the game asks for one of them (its request lists); every 30 s the waiting ones (available
// +6, not researched +4) whose line is in use are scheduled (0x485F57), each once
internal void ap_owned(ee_player *pl, unsigned idx) {
    uint32_t now = game_time();
    if (g_apo_t[idx] && now >= g_apo_t[idx] && now - g_apo_t[idx] < 5000) return;
    g_apo_t[idx] = now ? now : 1;
    memset(g_apo[idx], 0, sizeof g_apo[idx]);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        int t = unit_type_get_id(it.td);
        if (unit_get_owner(it.u) == pl && unit_alive(it.u) && t >= 0 && t < G_TYPES_N) g_apo[idx][t] = 1;
    }
    ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    for (int i = 0; um && i < 14; i++) {
        uint8_t *dq = unit_mgr_request_at(um, i);
        for (unsigned k = 0, cnt = um_request_count(dq); k < cnt && k < 512; k++) {
            int ev[4], *e = um_request(dq, k, ev);   // the entry as its own type (am_wishes)
            if (e && e[0] >= 0 && e[0] < G_TYPES_N && e[1] > 0) g_apo[idx][e[0]] = 1;
        }
    }
}
// a line upgrade's types (effects of kind 0x13): 0 = none, else 1 when one of them is in use
internal int ap_upg_line(ee_player *pl, unsigned idx, ee_tech_data *d, int *used) {
    int ei = tech_data_get_effects(d), n = 0;
    *used = 0;
    if (ei < 0 || ei > 0x5DC) return 0;
    ee_epoch_techs *list = epoch_tech_list(ei);
    unsigned cnt = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
    for (unsigned k = 0; ids && k < cnt && k < 64; k++) {
        if (ids[k] >= 2000) continue;
        ee_effect *ef = tech_effect(ids[k]);
        if (effect_get_kind(ef) != 0x13) continue;
        if (!n++) ap_owned(pl, idx);
        int a = effect_get_type(ef), b = effect_get_new_type(ef);
        if ((a >= 0 && a < G_TYPES_N && g_apo[idx][a]) || (b >= 0 && b < G_TYPES_N && g_apo[idx][b])) *used = 1;
    }
    return n;
}
internal int ap_upgrade_later(ee_player *pl, ee_tech_data *d) {
    unsigned idx = pslot(player_get_index(pl));
    int used;
    if (!(ARMY_PLAN(idx) & 16) || !ap_upg_line(pl, idx, d, &used)) return 0;
    if (used && g_apu[idx].n < 48) g_apu[idx].id[g_apu[idx].n++] = tech_data_get_id(d);   // scheduled now (econ.c)
    return !used;
}
internal int ap_upgrade_waits(ee_player *pl, ee_tech_data *d) {   // econ.c upgrades_retry: UPGRADE holds it back
    unsigned idx = pslot(player_get_index(pl));
    int used;
    return (ARMY_PLAN(idx) & 16) && ap_upg_line(pl, idx, d, &used) && !used;
}
// in one of the research manager's epoch lists (rs +0x18 + e*0x10), read by index (a list of 512 or more is skipped)
internal int ap_rs_has(ee_research_mgr *rs, int id) {
    for (int e = 0; e < 14; e++) {
        int n = research_mgr_epoch_count(rs, e);
        for (int i = 0; n < 512 && i < n; i++) if (research_mgr_epoch_id(rs, e, i) == id) return 1;
    }
    return 0;
}
internal void ap_upgrades(ee_player *pl, unsigned idx) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_research_mgr *rs = cm ? civ_mgr_get_research_mgr(cm) : NULL;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!rs || !tt) return;
    for (int id = 1000; id < G_TECH_IDS; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        if (!d || tech_get_researched(t) || !tech_get_available(t) || tech_data_get_category(d) != 7) continue;
        int used, k;
        if (!ap_upg_line(pl, idx, d, &used) || !used) continue;
        for (k = 0; k < g_apu[idx].n && g_apu[idx].id[k] != id; k++) ;
        if (k < g_apu[idx].n || g_apu[idx].n >= 48 || ap_rs_has(rs, id)) continue;   // scheduled once
        g_apu[idx].id[g_apu[idx].n++] = id;
        research_mgr_schedule(rs, id);
        if (g_log) fprintf(g_log, "# upgrades: P%u at %.1f min: line upgrade %d scheduled - the line is in use now\n", idx, game_time() / 60000.0, id);
    }
}
internal void ap_install(const char *autotest_ini) {
    g_army_plan = SETTING_BITS(g_set_ai[1].army_plan);
    g_army_keep[2] = g_army_keep[3] = g_set_ai[1].army_float_keep;
    g_army_keep[4] = g_army_keep[5] = g_army_keep[6] = g_set_ai[1].army_float_keep_mineral;
    g_army_mix_food = g_set_ai[1].army_mix_food;
    g_army_epoch = g_set_ai[1].army_plan_epoch;
    if (autotest_ini) g_v_army_plan = ini_int("autotest", "v_army_plan", -1, autotest_ini);    if (g_log) fprintf(g_log, "# army plan: %d (variant %d), keep %d/%d\n", g_army_plan, g_v_army_plan, g_army_keep[2], g_army_keep[4]);
}

// "# pool:" (autotest, minutes 30 and 50): the research manager's candidate techs (rs +8 vector) - id, researched /
// available, category (+0x48), price, and the first effects (kind +0x20 / unit type +0x14 / attribute +0x2C)
internal void am_pool_log(ee_player *pl, unsigned idx) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_research_mgr *rs = cm ? civ_mgr_get_research_mgr(cm) : NULL;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!rs || !tt) return;
    int np = research_mgr_pool_count(rs);
    os_lock_enter(&g_lock);
    fprintf(g_log, "# pool: P%u %d techs:", idx, np);
    for (int q = 0; q < np && q < 300; q++) {
        int id = research_mgr_pool_at(rs, q);
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        if (!d) continue;
        int c = 0;
        for (int r = 2; r < 7; r++) c += tech_data_get_cost(d, r);
        fprintf(g_log, " %d(%d%d c%d $%d", id, tech_get_researched(t), tech_get_available(t),
                tech_data_get_category(d), c);
        int ei = tech_data_get_effects(d);
        if (ei >= 0 && ei <= 0x5DC) {
            ee_epoch_techs *list = epoch_tech_list(ei);
            unsigned n = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
            for (unsigned k = 0; ids && k < n && k < 3; k++) {
                if (ids[k] >= 2000) continue;
                ee_effect *ef = tech_effect(ids[k]);
                fprintf(g_log, " %d/%d/%d", effect_get_kind(ef), effect_get_type(ef), effect_get_attr(ef));
            }
        }
        fputc(')', g_log);
    }
    fputc('\n', g_log);
    os_lock_leave(&g_lock);
}
internal void am_tick(ee_player *pl, uint32_t now) {
    if (!g_autotest || !g_log || !pl) return;
    unsigned idx = pslot(player_get_index(pl));
    struct am_st *a = &g_am[idx];
    if (now < a->ts) memset(a, 0, sizeof *a);
    ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    if (!a->ts || now - a->ts >= 5000) {   // the busy share: a sample every 5 s
        a->ts = now ? now : 1;
        for (int k = 0; k < AM_NK; k++) {
            int h, b;
            am_bld(um, g_ut[k_am_bld[k]], &h, &b);
            a->have += (unsigned)h; a->busy += (unsigned)b;
        }
        a->samples++;
    }
    if (a->t && now / 60000 == a->min) return;
    if (!a->t) { a->t = now ? now : 1; a->min = now / 60000; return; }
    a->t = now ? now : 1;
    int nb[AM_NK], sold = 0, siege = 0, ships = 0, air = 0, towers = 0, walls = 0;
    long value = 0;
    for (int k = 0; k < AM_NK; k++) { int b; am_bld(um, g_ut[k_am_bld[k]], &nb[k], &b); }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (unit_get_owner(u) != pl || !unit_alive(u)) continue;
        int t = unit_type_get_id(td), fam = unit_type_get_class_id(td);
        if (ut_role(t, UTR_TOWER)) { towers += unit_is_built(u); continue; }
        if (ut_role(t, UTR_WALL) && !ut_role(t, UTR_GATE)) { walls += unit_is_built(u); continue; }
        if (!is_army_family(fam) || is_citizen_type(t) || fam == CLS_NAVAL_TRANSPORT) continue;   // transports aside
        if (fam == CLS_NAVAL || fam == CLS_SUBMERGED_NAVAL || fam == CLS_NAVAL_BUILDING) ships++;
        else if (fam == CLS_AIRPLANE || fam == CLS_HELICOPTER || fam == CLS_HELICOPTER_TRANSPORT) air++;
        else if (is_siege(t) || is_ram(t)) siege++;
        else sold++;
        value += am_raw_cost(pl, t);
    }
    int tech = 0, up7 = 0, up7c = 0;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    for (int id = 1000; tt && id < G_TECH_IDS; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        if (!t || !tech_get_researched(t)) continue;
        ee_tech_data *d = tech_get_data(t);
        tech++;
        if (d && tech_data_get_category(d) == 7) { up7++; for (int r = 2; r < 7; r++) up7c += tech_data_get_cost(d, r); }
    }
    int st[7];   // the stock read through its accessor (OpenEE64 holds it as longs)
    for (int r = 0; r < 7; r++) st[r] = player_get_stock(pl, r);
    int cap = unit_limit(pl);
    int pop = player_population(pl, 1, 0), inprod = unit_mgr_get_in_production(um);
    struct am_min *m = &a->m;
    int res[7] = { 0 };
    if (!is_vanilla(pl)) am_reserve(pl, idx, res);
    os_lock_enter(&g_lock);
    fprintf(g_log, "# mil: P%u at %u min: stock %d %d %d %d %d | acc %.0f %.0f %.0f %.0f %.0f | sold %d siege %d ships %d air %d value %ld | "
            "bld %d %d %d %d %d %d %d %d %d %d busy %u/%u | towers %d walls %d | tech %d up7 %d cost %d | wish %d pop %d cap %d room %d | "
            "calls %u asked %u trained %u budget %u poor %u room %u game %u subs %u | short %u %u %u %u %u | res %d %d %d %d %d | "
            "plan float %u %u %u %u %u fill %u bld %u mix %u\n",
            idx, a->min, st[2], st[3], st[4], st[5], st[6], g_bud[idx].mil[2], g_bud[idx].mil[3], g_bud[idx].mil[4], g_bud[idx].mil[5],
            g_bud[idx].mil[6], sold, siege, ships, air, value, nb[0], nb[1], nb[2], nb[3], nb[4], nb[5], nb[6], nb[7], nb[8], nb[9],
            a->busy, a->have, towers, walls, tech, up7, up7c, am_wishes(um), pop, cap, cap - inprod - pop,
            m->calls, m->asked, m->trained, m->budget, m->poor, m->room, m->game, m->subs, m->short_[2], m->short_[3], m->short_[4],
            m->short_[5], m->short_[6], res[2], res[3], res[4], res[5], res[6],
            g_ap[idx].added[2], g_ap[idx].added[3], g_ap[idx].added[4], g_ap[idx].added[5], g_ap[idx].added[6], g_ap[idx].fill, g_ap[idx].bld, g_ap[idx].mixed);
    os_lock_leave(&g_lock);
    memset(g_ap[idx].added, 0, sizeof g_ap[idx].added);
    g_ap[idx].fill = g_ap[idx].bld = g_ap[idx].mixed = 0;
    memcpy(a->last_short, m->short_, sizeof a->last_short);
    memset(m, 0, sizeof *m);
    a->busy = a->have = a->samples = 0;
    if (a->min == 30 || a->min == 50) am_pool_log(pl, idx);
    a->min = now / 60000;
}
