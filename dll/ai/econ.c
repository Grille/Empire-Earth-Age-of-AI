// Economy fixes. Included by eeaimod.c (after control.c, so g_players/player_of_unit_mgr-style helpers exist).
//
// BUDGET: the unit manager trains units through one function, 0x49014F(request{type, count, ...}), called
// from 5 places. It spends whatever is in the stockpile, so in the Prehistoric the AI turned ~70% of its
// food into Rock Throwers/Clubmen (army target = share of the pop cap, 60 from minute 0) and could never
// afford the next epoch (Stone Age: 850 food). We hide a reserve from the stockpile for the duration of
// the call - the AI only sees and spends the surplus - and put it back afterwards.
// Reserve = cost of the next epoch's tech (tech tree +8 + epoch*0x54, +8 -> data, costs at +0x24..+0x34).
//
// On top of the reserve, spending is split by purpose:
// - Military units may only spend from a military account: a share of the stock at the first purchase,
//   plus a share of every income (EEComputerPlayer::AddResource, vtable 0x8264C0 slot 18). This holds in
//   every epoch - farms don't make burning food on soldiers free.
// - Citizens are only trained while the existing ones have work: no new citizens while the idle ones plus
//   those beyond their resource's target (e.g. 36 on wood with a target of 3) exceed a small slack.

// per-difficulty switches and military shares: settings.c (cfg_of)
internal int g_citizen_slack = 9999;   // idle-citizen check: off by default (stalled growth in tests)
internal int g_hoard_cap = 3000;   // stock above reserve + this is free for military too, ageofai.ini [budget] hoard_cap
// stone, gold, iron: hardly any civilian use besides the epoch cost (reserved anyway) and a few techs - with the
// 3000 cap gold piled up (1000 in stock) while every soldier failed for gold; ageofai.ini hoard_cap_mineral. 200 (was
// 600): ~600 iron lay in stock for the whole late game while the army failed for iron hundreds of times every 5
// minutes (antiair save: Brann's iron failures 816 -> 64; late-start A/B, 3 maps x 6 seeds: alive 78% vs 75%)
internal int g_hoard_cap_mineral = 200;
// HEAD-TO-HEAD TESTS (autotest only): [autotest] variant_players = the player numbers playing variant B (e.g. 2+4);
// they use v_late_targets, v_hoard_cap_mineral, v_substitute_wait where set (the others the settings). AI-vs-AI
// suites with one variant for all measure how decisive the wars are, not which variant is stronger.
internal unsigned g_var_mask;
internal int g_v_late = -1, g_v_hoard_mineral = -1, g_v_sub_wait = -1;
#define PV(idx, v, g) ((g_var_mask >> pslot(idx) & 1) && (v) >= 0 ? (v) : (g))
internal struct { uint32_t last_t; int init; float mil[7]; int income[7], mil_spent[7], cit_blocked, mil_limited; } g_bud[PLAYER_SLOTS];
// EARLY GAME (dll/ai/early.c, docs/economy.md - the playtester's opening): [ai_base] early_towers (gone 2026-11-27: always on), tower_bait, early_militia,
// copper_plan=next_epoch (early_army: gone 2026-11-30). Head-to-head: v_early_towers ... v_copper_plan for the variant players.
internal int g_v_copper = -1;
internal int g_min_workforce = 40;          // [ai_base] min_workforce (COPPER PLAN below)
internal int food_fierce(int t);             // food.c
internal int g_food_floor = 18;             // [ai_base] food_floor: copper_plan=next_epoch, food workers wanted before farms (half the workers up to this)
internal int g_cit_queue = 0;                // [ai_base] citizen_queue: copper_plan=next_epoch, citizens paid ahead while saving (0 = any)
internal float g_epoch_share = 0.40f;        // [ai_base] epoch_share: copper_plan=next_epoch, of the income into the epoch account
internal float g_epoch_acc[PLAYER_SLOTS][7];           // copper_plan=next_epoch: the next epoch's money, out of the citizens' reach
internal int g_epoch_acc_ep[PLAYER_SLOTS];             // the epoch it was saved in (+1; 0 = none yet)
internal int copper_mode(ee_player *pl);          // below: copper_plan (per difficulty) or the variant's v_copper_plan
internal void early_tick(ee_player *pl, unsigned idx, uint32_t now);   // early.c
internal int early_tower_stone(ee_player *pl);
internal void food_plan_needs(ee_player *pl, ee_resource_mgr *rm, int *need, const int *stock, const int *reserve);   // food.c
internal void food_log(ee_player *pl, unsigned idx, uint32_t now);
internal int food_fields_wait(ee_player *pl, ee_resource_mgr *rm);
internal void mine_drops(ee_player *pl, unsigned idx, uint32_t now);   // mines.c
internal void wood_drops(ee_player *pl, unsigned idx, uint32_t now);   // mines.c
internal void mines_log(ee_player *pl, unsigned idx, uint32_t now);
internal int g_mine_fill, g_v_mine_fill;
internal int g_cit_plan, g_v_cit_plan;   // citizens.c: citizen_plan
internal int cz_visible_food(ee_player *pl, unsigned idx, const int *stock, int visible);
internal void cz_budget_note(ee_player *pl, unsigned idx, const int *req, const int *stock, const int *visibles, int blocked, int afford);   // citizens.c
internal int early_cover(ee_player *pl, int x, int y);
internal int early_core_spot(ee_player *pl, int type, int *ox, int *oy);
internal unsigned g_early_mil_refused[PLAYER_SLOTS];   // defence.c militia_answer: citizens kept out of a fight (early_militia)
// income rates per AI (rates_update): per minute and per worker-minute
internal struct { uint32_t t; int last[7]; float rate[7], per_worker[7]; } g_rate[PLAYER_SLOTS];
internal const float k_default_pw[7] = { 0, 0, 10, 10, 5, 8, 6 };
internal void rates_update(ee_player *pl, unsigned idx, uint32_t now);
internal int g_mineral_margin = 300;   // ageofai.ini [ai_base] mineral_worker_margin (econ_targets; -1 = off)

// Spending by caller (diagnostic): what EEComputerPlayer::vf45 (pay) took, summed per player, resource and return
// address, with the income so far; logged as "# spend:" every 5 minutes.
internal struct { uintptr_t site; int type; unsigned sum, n; } g_spend[PLAYER_SLOTS][24];
internal void spend_note(unsigned idx, int type, int amount, uintptr_t site) {
    int k = 0;
    while (k < 24 && g_spend[idx][k].n && (g_spend[idx][k].site != site || g_spend[idx][k].type != type)) k++;
    if (k == 24) return;
    g_spend[idx][k].site = site; g_spend[idx][k].type = type;
    g_spend[idx][k].sum += (unsigned)amount; g_spend[idx][k].n++;
}
internal void spend_log(unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (!g_log || now / 300000 == last[idx] / 300000) return;
    last[idx] = now;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# spend: P%u at %u min:", idx, now / 60000);
    for (int k = 0; k < 24 && g_spend[idx][k].n; k++)
        fprintf(g_log, " %06x/%c=%u(%u)", (unsigned)g_spend[idx][k].site, "..FWSGI"[g_spend[idx][k].type],
                g_spend[idx][k].sum, g_spend[idx][k].n);
    fprintf(g_log, "; income F%d W%d S%d G%d I%d\n", g_bud[idx].income[2], g_bud[idx].income[3], g_bud[idx].income[4],
            g_bud[idx].income[5], g_bud[idx].income[6]);
    fflush(g_log);
    os_lock_leave(&g_lock);
}

// BUILD QUEUE FIX: the build manager (0x468540, every 3 s) takes the first queue (one per epoch) whose front entry it
// can afford, places it with 0x46580A(type, x, y) - one call site, 0x468629 - and stops for this round; an entry that
// can't be placed goes back into its queue. The random-map build list starts with a "Single Player Settlement"
// (type 395) that can never be placed, alone in the epoch-0 queue: it failed ~1000 times a game and took every round,
// so nothing from the later queues was ever built - no Granary, Archery Range, Stable, Siege Factory, University...
// build_fix (no switch since 2026-11-27): 395 is placed as a normal Settlement (43, a drop site), and an entry that
// fails 3 times in a row is dropped (reported as placed; the planner 0x465A8E re-queues missing buildings every
// 2 minutes). Attempts and failures per player and type are logged as "# place:" every 5 minutes.
// RETRY (with build_fix): a dropped entry was gone for good - the planner never queued it again. Both AIs failed
// their AA gun (145) in the first minutes (refused with the resources there, 225 wood and 200 gold at minute 0.4)
// and had none for the rest of the game, against a player with aircraft. A dropped type (not the 395 settlement, not
// a decoration) is tried again every 2 minutes with the build manager's own placement (0x46580A, spot 0,0: the
// game's search) while the AI has none of it and can pay for it; given up after 5 failed retries.
internal int defence_spot(ee_player *pl, int type, int *ox, int *oy);   // defence.c
internal int can_place(ee_player *pl, int type, ivec2 p);   // defence.c: the game's placement test, every tile
internal void defence_tick(ee_player *pl, unsigned idx, uint32_t now);
internal int encl_stone(ee_player *pl);   // defence.c (enclose): the stone the open ring still needs
internal void anti_air(ee_player *pl, unsigned idx, uint32_t now);   // defence.c
internal void bunker_reserve(ee_player *pl, int *reserve);   // bunker.c
internal void prod_sync(ee_player *pl, unsigned idx, uint32_t now);   // below
internal void counter_siege(ee_player *pl, unsigned idx, uint32_t now);
internal void home_guard(ee_player *pl, unsigned idx, uint32_t now);
internal void muster(ee_player *pl, unsigned idx, uint32_t now);       // defence.c: gather, then strike
internal void diplo_tick(ee_player *pl, unsigned ai, uint32_t now);
internal struct { int type; unsigned tries, fails, dropped, streak; } g_place[PLAYER_SLOTS][64];   // every type the build lists hold
internal int field_place_ok(ee_build_mgr *bm, int x, int y, int lay_out);   // below, with the farm fields

// EVERY UNIT THE MOD'S ([ai_base] own_soldiers, own_ships, own_citizens, all three gone 2026-11-28: always on;
// the player 2026-11-13: "i want every unit under our control, do also do the citecens, it ok if things
// break at first, at least we see the holes"). WHO DECIDES above counted what the game still ordered: every citizen, a
// third of the soldiers (its groups' requests), the warships of a land map. own_soldiers: the game's request sites train
// no land soldier for its groups where the force has them (armies.c ar_on; the next epoch's required units still go)
// and the force takes the soldiers in its groups too (armies.c armies_tick); own_ships: the fleet on every map
// (fleet.c fleet_on); own_citizens: citizens.c cz_own orders them, the game's request finds none wanted. The first
// games' holes: no soldiers before the Middle Ages (army.c FILL from then only - now from the Copper Age under
// own_soldiers), the siege weapons in its groups (held out of them, their offers refused: armies.c). Measured
// (head-to-head, mirrored, 12 games a cell, 60 min, Continental, 4 AIs; off - on per game): all three from the start
// alive -0.08 (se 0.06), losses +18 (12), workers -7 (8); from epoch 9 soldiers +13 (9), kills +36 (23), razed +13 (7),
// workers +18 (14) - but soldiers and ships alone there kills +21 (21), losses +18 (12), workers +4 (22), citizens alone
// soldiers +4 (11), losses +21 (12), workers -10 (17). Again on seeds 7-12 from epoch 9: soldiers +26 (10), razed +19
// (9), alive +0.25 (0.13); with the citizens' orders leaving the army 300 food: soldiers +29 (10), workers +64 (14) -
// worse, not kept. The cause, read from those games' logs: the game counted citizens "in production" that it never
// queued (train_call THE COUNTER'S LEAK - the orders every 2 s ran it to 200-258 while the wood stood below zero, 6 of
// 24 AIs with over 30, and the army's orders found no room), and the garrison's spare check read the request's hook
// (garrison.c: every idle citizen spare, about 27 inside the towns by minute 50 against none). With both mended and
// the mod's own placements no longer paying wood they lack (can_pay), citizens on - off per game: from epoch 9
// soldiers +4 (12) and +4 (8), workers +8 (15) and +5 (15), alive +0.08 (0.12) twice (seeds 1-6, 7-12); from the
// start workers +19 (12), razed +8 (4), soldiers +6 (10), then level on seeds 7-12 (soldiers -6 (14), workers -1
// (14)). All three on (2026-11-13).
// own_ships: the warships' orders and requests too (fleet.c EVERY WARSHIP THE MOD'S) - not the transports (THE
// TRANSPORTS THE MOD'S, below: a test's); own_citizens: the fishing boats too (fleet.c THE FISHING BOATS THE MOD'S)
// THE GAME'S COMPUTER PLAYER ([ai_base] aoai_enabled = 0, [autotest] v_game_ai; eeaimod.c cp_update_own reads the setting): 0 = it
// does not run for this AI after its first update
internal int g_game_ai = 0, g_v_game_ai = -1;
// THE GAME'S COMPUTER PLAYER IN A SCENARIO ([ai_base] game_ai_scenarios; the player 2026-11-20: a campaign's computer
// players stood still - it hands them an economy at a trigger's time and leads them by its triggers' AI groups and AI
// variables, written for the game's own AI): decided at each game's start - a scenario by the setup's mode (1 a
// scenario, 3 the editor's test play, 4 a campaign's), a saved game by what it was when it began (persist.c: the
// game's own flags don't tell a saved scenario from a saved skirmish; a save without the mod's file: aoai_enabled alone)
internal uint8_t g_scen_game;
internal int scen_game(void) { return g_scen_game; }
internal void game_ai_new_game(int mode, int loading) {   // loading: before a saved game's file is read (its block sets it)
    if (loading) { g_scen_game = 0; return; }
    if (mode != 2) g_scen_game = mode == 1 || mode == 3 || mode == 4;
    g_game_ai = !g_set_ai[1].aoai_enabled || (g_scen_game && g_set_ai[1].game_ai_scenarios);
    log_line("# game ai: %s - the game's computer player %s for the mod's players (aoai_enabled %d, game_ai_scenarios %d)\n",
             g_scen_game ? "a scenario" : "no scenario", g_game_ai ? "runs" : "is OFF", g_set_ai[1].aoai_enabled, g_set_ai[1].game_ai_scenarios);
}
internal int g_pr_more[PLAYER_SLOTS];   // army.c BUILD -> produce.c: one more production building of this type, with the game's computer player off (its build manager's queue is worked by nobody)
#define GAME_AI(idx) PV(idx, g_v_game_ai, g_game_ai)
// THE TRANSPORTS THE MOD'S ([autotest] v_own_transports=1, own_ships' third level when it had levels): the game trains none for its transport manager, its subgroups
// give them no orders and take none in, and the manager's crossings (landing.c hook_unload_ctor) get none - the
// landing's and the outpost's own orders are all that moves them. For tests only (not on for
// anybody else): what the game's transports do is its island expansion - the transport manager ferries citizens
// to mines on other islands (0x48A382 -> 0x48CC10) - and whether that pays depends on the map. Measured (head-to-head,
// mirrored, 12 games a cell, 60 min, Small Islands from epoch 9, 4 AIs; level 3 - now per game). The standard map
// (every island somebody's home; the game had 16-20 citizens on 0.8-1.0 other islands at minute 55, 8-10 gathering):
// losses -16 (se 6) and -16 (7), kills +8 (4) and +7 (5), razed +2.3 (1.1) and +2.1 (1.2), workers +6 (4) and +3
// (14), soldiers -5 (10) and -13 (12) on seeds 1-6 and 7-12 - the citizens ferried over are lost there; from the
// start level (soldiers -4 (5), workers -1 (8)). map_scale=large (free islands; the game 30 citizens on 1.7 islands,
// 25 gathering, 5.6 drop sites): soldiers -20 (6), losses -13 (9), workers +6 (6) - its stone, gold and iron miners
// 11 / 18 / 20 against 7 / 13 / 14 at the end. With the mod's outposts in its place (v_expand_islands=57) on the
// large map soldiers +3 (6), kills +8 (5), workers -5 (5), epoch -0.12 (0.07): level; on the standard map soldiers
// -15 (6), razed -3.7 (1.0), epoch -0.21 (0.07), workers -6 (3): a loss. Then the outposts without EARLY
// (v_expand_islands=49): their transport never came behind the wood savings (311 "can't train" in 12 games) until it
// was paid as the economy's (g_expand_econ, train_budget), and an outpost was sent home when a rival's Settlement
// beside it grew into a Town Center (expand.c ex_enemy_home: not once its own drop site stands). With both: standard
// soldiers +2 (7), -11 (9), +7 (7) in three runs, kills 0, -3, +5 (2), losses -8, -5, 0; large soldiers -10 (10), -3
// (11), -17 (9) - the game's ferrying keeps 20-23 gatherers on 1.5 other islands there at minute 55, the outposts
// 7-9. Split by what became of the outpost (24 outpost players a cell): one that stands ends with 114-119 soldiers
// against the others' 89-91 on the standard map and 82-85 against 72-73 on the large one, one lost with 72-78 and
// 44-52 - and 9-13 of 15-17 ashore were lost on the standard map, 8-10 of 18-21 on the large one. From the Atomic
// Age - Modern (standard) soldiers -2 (11), kills -9 (10). So the transports stay the game's: its ferrying is the
// better island expansion until the outposts hold what they take (level 3 and expand_islands for the tests).
internal int g_v_own_transports = -1;
#define OWN_TRANSPORTS(idx) PV(idx, g_v_own_transports, 0)
// IDLE TRANSPORTS ([ai_base] idle_transports, default 2; 0 = off): the game's own order for one more transport trains
// none while that many of the player's transports stand empty with nothing to do. The player, 2026-11-14, of his
// game at minute 176: "purple blows all its wood into transport ships... why??" - purple had 40 transports of one
// type, every one of them empty with no goal, parked by one shore (the other AIs 3 each); the mod's outposts and
// landings had planned nothing for it: the game's own unit manager kept asking (its transport manager does not take
// the ones it has - why is not known), 250 wood and a place under the population cap each. The mod's own orders (a
// landing's, an outpost's) are not touched: they take an idle one first anyway.
internal int g_idle_transports = 2;
internal unsigned g_tr_idle_refused[PLAYER_SLOTS];
internal int tr_idle_empty(ee_player *pl, unsigned idx) {   // its transports on the map with nobody aboard and no goal (looked at every 2 s)
    static struct { uint32_t t; int n; ee_player *pl; } c[PLAYER_SLOTS];
    uint32_t now = game_time();
    if (c[idx].pl == pl && c[idx].t && now >= c[idx].t && now - c[idx].t < 2000) return c[idx].n;
    int n = 0;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (td && is_transport(unit_type_get_id(td)) && unit_alive(u) && unit_on_map(u) && !unit_get_goal(u) && unit_count_inside(u) <= 0) n++;
    }
    c[idx].pl = pl; c[idx].t = now ? now : 1; c[idx].n = n;
    return n;
}
internal int own_transport(ee_unit *u) {   // a transport ship of a player whose transports are the mod's
    ee_player *pl = u ? unit_get_owner(u) : NULL;
    ee_unit_type *td = pl ? unit_get_type_data(u) : NULL;
    return td && !is_vanilla(pl) && OWN_TRANSPORTS(pslot(player_get_index(pl))) && is_transport(unit_type_get_id(td));
}
internal int ar_on(ee_player *pl, unsigned idx);   // armies.c
internal void cz_own(ee_player *pl, unsigned idx, uint32_t now);   // citizens.c
internal int own_land_type(int type) {   // a land soldier's type (mass.c ms_land_soldier by the type alone)
    ee_unit_type *td = type_data(type);
    if (!td || !is_soldier(td)) return 0;
    int fam = unit_type_get_class_id(td);
    return fam != CLS_AIRPLANE && fam != CLS_NAVAL && fam != CLS_HELICOPTER && fam != CLS_SUBMERGED_NAVAL && fam != CLS_HELICOPTER_TRANSPORT &&
           fam != CLS_NAVAL_TRANSPORT && fam != CLS_NAVAL_BUILDING && fam != CLS_NAVAL_CITIZEN;
}

// WHO DECIDES (tests only, the log; the player 2026-11-13: "where we replace the ai and where it still rains on our
// parade" - docs/game-ai-routines.md read it from the code, this counts it in play): per mod player, what came from the
// game's own routines and what from the mod's - units trained at the game's request sites (the unit manager's request
// walk) against the mod's own orders; buildings placed from the build lists (hook_place) for an entry the mod asked for
// (build_mgr_request_one, build_mgr_queue_add) or one of the game's (its plan, its requests, re-queues); orders the
// game's subgroups gave (land, air) and units its commander took into a group. "# who decides: P<n> at <m> min: ..."
// every 5 minutes, the counts since the start, the game's building types most placed; a second line the unit types the
// game's subgroups ordered most, the soldier types its requests trained and how many at each of its train sites (spec's
// calls_train_units order). Measured: docs/game-ai-routines.md "Who decides in play".
#define CEN_TYPES 2048
internal struct census { unsigned tr_game[3], tr_mod[3], pl_game, pl_mod, ord_land, ord_air, joins, refused, refused_ships, refused_tr, tr_crossings; uint16_t asked[CEN_TYPES], by_game[CEN_TYPES], ord_type[CEN_TYPES], tr_type[CEN_TYPES]; unsigned tr_site[8]; uint32_t log_t; } g_cen[PLAYER_SLOTS];
internal void census_build_ask(ee_build_mgr *bm, int type) {
    ee_player *pl = bm ? build_mgr_get_player(bm) : NULL;
    if (!g_autotest || !pl || is_vanilla(pl) || type <= 0 || type >= CEN_TYPES) return;
    struct census *c = &g_cen[pslot(player_get_index(pl))];
    if (c->asked[type] < 0xFFFF) c->asked[type]++;
}
internal void census_placed(ee_player *pl, int type) {
    if (!g_autotest || !pl || is_vanilla(pl) || type <= 0 || type >= CEN_TYPES) return;
    struct census *c = &g_cen[pslot(player_get_index(pl))];
    if (c->asked[type]) { c->asked[type]--; c->pl_mod++; }
    else { c->pl_game++; if (c->by_game[type] < 0xFFFF) c->by_game[type]++; }
}
internal void census_trained(ee_player *pl, int type, unsigned n, int game_site, int military, int ship, int site) {
    if (!g_autotest || !pl || is_vanilla(pl) || !n) return;
    struct census *c = &g_cen[pslot(player_get_index(pl))];
    int k = ship ? 2 : military ? 1 : 0;
    if (game_site) c->tr_game[k] += n; else c->tr_mod[k] += n;
    if (game_site && k && type > 0 && type < CEN_TYPES) { c->tr_type[type] = (uint16_t)(c->tr_type[type] + n); if (site >= 0 && site < 8) c->tr_site[site] += n; }
}
internal void census_order(ee_player *pl, int air, ee_unit *u) {
    if (!g_autotest || !pl || is_vanilla(pl)) return;
    ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
    int t = td ? unit_type_get_id(td) : 0;
    if (t > 0 && t < CEN_TYPES && g_cen[pslot(player_get_index(pl))].ord_type[t] < 0xFFFF) g_cen[pslot(player_get_index(pl))].ord_type[t]++;
    if (air) g_cen[pslot(player_get_index(pl))].ord_air++; else g_cen[pslot(player_get_index(pl))].ord_land++;
}
internal void census_join(ee_player *pl) { if (g_autotest && pl && !is_vanilla(pl)) g_cen[pslot(player_get_index(pl))].joins++; }
internal void census_top(const uint16_t *v, int top[5]) {
    for (int k = 0; k < 5; k++) top[k] = 0;
    for (int t = 1; t < CEN_TYPES; t++)
        for (int k = 0; k < 5; k++)
            if (v[t] && (!top[k] || v[t] > v[top[k]])) { memmove(top + k + 1, top + k, (4 - k) * sizeof *top); top[k] = t; break; }
}
internal void census_log(unsigned idx, uint32_t now) {
    struct census *c = &g_cen[idx];
    if (!g_autotest || !g_log || now / 300000 == c->log_t / 300000) return;
    c->log_t = now ? now : 1;
    int top[5] = { 0 };
    for (int t = 1; t < CEN_TYPES; t++)
        for (int k = 0; k < 5; k++)
            if (c->by_game[t] && (!top[k] || c->by_game[t] > c->by_game[top[k]])) { memmove(top + k + 1, top + k, (4 - k) * sizeof *top); top[k] = t; break; }
    log_locked("# who decides: P%u at %u min: trained at the game's requests citizens %u soldiers %u ships %u, by the mod's orders %u %u %u | "
               "buildings placed for the game's entries %u, the mod's %u (the game's: %d x%u %d x%u %d x%u %d x%u %d x%u) | the game's subgroups' orders land %u air %u, units into its groups %u, its soldier requests refused %u, its warship requests %u, its transport requests %u, its crossings %u\n",
               idx, now / 60000, c->tr_game[0], c->tr_game[1], c->tr_game[2], c->tr_mod[0], c->tr_mod[1], c->tr_mod[2], c->pl_game, c->pl_mod,
               top[0], top[0] ? c->by_game[top[0]] : 0, top[1], top[1] ? c->by_game[top[1]] : 0, top[2], top[2] ? c->by_game[top[2]] : 0,
               top[3], top[3] ? c->by_game[top[3]] : 0, top[4], top[4] ? c->by_game[top[4]] : 0, c->ord_land, c->ord_air, c->joins, c->refused, c->refused_ships, c->refused_tr, c->tr_crossings);
    int to[5], tt[5];
    census_top(c->ord_type, to); census_top(c->tr_type, tt);
    log_locked("# who decides: P%u at %u min: the game's orders to types %d x%u %d x%u %d x%u %d x%u %d x%u | its soldiers trained %d x%u %d x%u %d x%u %d x%u %d x%u, by site %u %u %u %u %u\n",
               idx, now / 60000, to[0], to[0] ? c->ord_type[to[0]] : 0, to[1], to[1] ? c->ord_type[to[1]] : 0, to[2], to[2] ? c->ord_type[to[2]] : 0, to[3], to[3] ? c->ord_type[to[3]] : 0,
               to[4], to[4] ? c->ord_type[to[4]] : 0, tt[0], tt[0] ? c->tr_type[tt[0]] : 0, tt[1], tt[1] ? c->tr_type[tt[1]] : 0, tt[2], tt[2] ? c->tr_type[tt[2]] : 0,
               tt[3], tt[3] ? c->tr_type[tt[3]] : 0, tt[4], tt[4] ? c->tr_type[tt[4]] : 0, c->tr_site[0], c->tr_site[1], c->tr_site[2], c->tr_site[3], c->tr_site[4]);
}
internal int upgraded_type(ee_player *pl, int type);   // defence.c: the type an upgrade put in place of this one
internal struct { int type; uint32_t next; uint8_t tries; } g_retry[PLAYER_SLOTS][16];   // dropped types, tried again
internal int is_decoration(int type) {   // the editor's "x ..." objects (name at object data +0x1C)
    ee_unit_type *od = type_data(type);
    const char *name = od ? unit_type_get_name(od) : NULL;
    return name && name[0] == 'x' && name[1] == ' ';
}
internal void retry_note(unsigned idx, int type, uint32_t now) {
    if (type == UT(X_SINGLE_PLAYER_SETTLEMENT) || type == UT(B_FARM) || is_decoration(type)) return;
    int f = -1;
    for (int k = 0; k < 16; k++) {
        if (g_retry[idx][k].type == type) return;
        if (!g_retry[idx][k].type && f < 0) f = k;
    }
    if (f < 0) return;
    g_retry[idx][f].type = type;
    g_retry[idx][f].next = now + 120000;
    g_retry[idx][f].tries = 0;
}
internal int g_place_asked;   // hook_place: the type its placement is laying out (0: none - a foundation of the mod's own)
internal int ground_unlevelled(int type);           // defence.c THE GROUND UNDER THE NEIGHBOURS
internal int ground_keeps(int x, int y, int s);
internal int can_pay(ee_player *pl, int type);   // below
internal char __thiscall hook_place(ee_build_mgr *bm, int type, int x, int y) {
    ee_player *owner = build_mgr_get_player(bm);
    if (!is_vanilla(owner) && prio_refuses(owner, type)) return 0;
    // a field without foundation would crash (see there) - the guard alone for a vanilla player (nothing laid out)
    if (type == UT(B_FARM) && !field_place_ok(bm, x, y, !is_vanilla(owner))) return 1;
    if (is_vanilla(owner)) return build_mgr_place(bm, type, x, y);   // LAY: vanilla - the game's own computer player, as it was
    int place_as = type == UT(X_SINGLE_PLAYER_SETTLEMENT) && ut_has(UT(B_SETTLEMENT)) ? UT(B_SETTLEMENT) : type;
    place_as = upgraded_type(((void *)build_mgr_get_player(bm)), place_as);   // queued before its upgrade: the new type
    // what this AI may not lay (world.c ai_may_lay: a scenario's disabled building, its AI toggle Build/Repair off ...) -
    // not laid out, reported as placed: the entry leaves the queue (asked again, it comes again)
    if (!ai_may_lay(owner, place_as)) {
        if (g_log) fprintf(g_log, "# place: P%d at %.1f min: %d not allowed (the game's own question, the scenario's Build/Repair) - its entry dropped\n", pslot(player_get_index(owner)), game_time() / 60000.0, place_as);
        return 1;
    }
    // what is laid out must be paid: the game looked at the entry's type, and the single-player Settlement its lists
    // hold is laid out as the real one - every overdraft left after can_pay's first uses was this (18 in 18 games, the
    // wood to -30..-130; with a stock below zero the game trains and researches nothing). Refused: the entry comes again
    if (!can_pay(owner, place_as)) return 0;
    if (g_log && (x || y) && place_as != UT(B_FARM) && !is_wall(place_as) && !ground_unlevelled(place_as)) {   // one that levels a neighbour's ground (log only)
        ee_unit_type *gtd = type_data(place_as);
        if (gtd && !ground_keeps(x, y, unit_type_get_size(gtd)))
            log_locked("# levelling: P%d at %.1f min: type %d at %d,%d levels ground a neighbour stands on\n", player_get_index(owner), game_time() / 60000.0, place_as, x, y);
    }
    // A tower queued with its spot (defence.c defence_tick) is laid there unchecked: with a position the placement
    // (0x46580A) only looks for a builder and makes the foundation (0x62EF8A). Another building put on that spot in
    // the meantime blocks it - the build manager's round (0x465C9F) finds the builder waiting at a foundation with
    // another unit in its footprint (0x60CDCF), deletes the foundation, refunds it and queues it again at the same
    // spot (0x468BA7): in a Small Islands Large game 127 times in 13 minutes, 175 stone each. Such a spot is given up:
    // the defence plan's next slot (defence_spot, below), else the game's own search. Every other building the same
    // (not a wall: its pieces' spots are its line): the player's save "standing crash" (2026-10-28) - P7's Settlement
    // foundations at 337,227 blocked each other, each round removed one and laid it again on the same tile, 249 stood
    // there unbuilt, and every builder sent there walked to the base (the round's last order, citizens_home).
    // A drop site is wanted where it was queued, never at the game's search's spot: the 250 foundations citizens_home
    // removed from that pile came back as re-queued entries (the planner), and each one placed by the search stood
    // somewhere near the base - 80 Settlements in 100 minutes, 8 of them within 10 tiles of each other, P7's wood
    // spent on them while its woodcutters walked 54 tiles. With one of its drop sites (standing or going up) within 10
    // tiles of the spot the entry is done; else the free spot nearest to it within 6 tiles, none: done too.
    if ((x || y) && UT_IN(place_as, UT_TOWNS, UT_X_SINGLE_PLAYER_SETTLEMENT) && !can_place(owner, place_as, iv2(x, y))) {
        unsigned pi = pslot(player_get_index(owner));
        int nx = 0, ny = 0;
        drops_cached(owner);
        if (drop_nearest(pi, iv2(x, y), 0, NULL) > 10 * 10)
            for (int r = 1; r <= 6 && !nx && !ny; r++)
                for (int ax = -r; ax <= r && !nx && !ny; ax++)
                    for (int ay = -r; ay <= r; ay++)
                        if ((abs(ax) == r || abs(ay) == r) && can_place(owner, place_as, iv2(x + ax, y + ay))) { nx = x + ax; ny = y + ay; break; }
        if (g_log) fprintf(g_log, "# place: P%u at %.1f min: drop site %d at %d,%d no longer fits - %s %d,%d\n", pi, game_time() / 60000.0,
                           place_as, x, y, nx || ny ? "laid at" : "given up, a drop site near or no room by", nx || ny ? nx : x, nx || ny ? ny : y);
        if (!nx && !ny) return 1;   // reported as placed: the entry leaves the queue
        x = nx; y = ny;
    }
    if ((x || y) && !is_wall(place_as) && !can_place(owner, place_as, iv2(x, y))) {
        if (g_log) fprintf(g_log, "# place: P%d at %.1f min: %s %d at %d,%d no longer fits - another spot\n",
                           pslot(player_get_index(owner)), game_time() / 60000.0, is_tower_type(type) ? "tower" : "building", place_as, x, y);
        x = y = 0;
    }
    if (!x && !y) defence_spot(((void *)build_mgr_get_player(bm)), type, &x, &y);   // towers: where the defence plan wants them
    if (!x && !y) tb_spot(bm, owner, place_as, &x, &y);   // packed with its own (packing.c)
    g_place_asked = type;
    char ok = lay_queued(bm, place_as, x, y);
    g_place_asked = 0;
    if (ok) census_placed(owner, type);
    ee_player *pl = build_mgr_get_player(bm);
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    int k = 0;
    while (k < 64 && g_place[idx][k].tries && g_place[idx][k].type != type) k++;
    if (k == 64) return ok;
    g_place[idx][k].type = type;
    g_place[idx][k].tries++;
    if (ok) { g_place[idx][k].streak = 0; return ok; }
    g_place[idx][k].fails++;
    if (++g_place[idx][k].streak >= 3) {
        g_place[idx][k].streak = 0;
        g_place[idx][k].dropped++;
        if (type != UT(X_SINGLE_PLAYER_SETTLEMENT)) retry_note(idx, place_as, game_time());   // the single player settlement arrives as a settlement: not retried
        return 1;
    }
    return ok;
}
// THE OWN ORDER (the player 2026-11-30: "yes, do the full pass"): a building the mod orders at a spot - into the build
// manager's queue of epoch e while the game's computer player plays it (its round lays the entries and finds the
// builder), else laid at once as fleet.c's harbour does (hb_lay): with it off nobody works that queue, and every entry
// put there stood for good (a tower queued kept tower_queued true: no tower of the defence layout, the coast, the
// forts, the first two by the Town Center, the gaps of the border walls or the fleet's sea was laid). Laid: paid beside
// what the building plan holds (g_bd_com), not refused by the priority list, a spot (0,0: the defence plan's for a
// tower, else packed with its own), OWN_BUILDERS of the nearest gathering citizens on it (bunker.c bk_builders).
// 0: not now - asked again on the caller's next look. Head-to-heads (10 games each, mirrored, B - A per game): Small
// Islands from epoch 5 soldiers +1.6 (3.4), units lost +1.5 (6.8), citizens -2.2 (2.1); Continental from the
// Prehistoric age citizens -27 (12.5), epoch -0.35 (0.13) - the first tower by the Town Center the only building it
// laid there (early.c: none with the game's computer player off since). Few orders got through in those games: a tower
// stood in the queue from the start, so tower_queued held the defence layout's, the forts' and the fleet's (ignored on
// the own orders since), and the stone they wait for went to the towers by the mines and the borders first (defence.c
// THE TOWERS DUE: a row of the priority list).
#define OWN_BUILDERS 3
internal unsigned g_own_laid[PLAYER_SLOTS], g_own_not[PLAYER_SLOTS];   // the minute line's counts (place_log)
internal int own_orders(unsigned idx) { return !GAME_AI(idx); }
internal int bk_builders(ee_player *pl, ee_unit *b, int n);   // bunker.c
internal int mod_order(ee_player *pl, ee_build_mgr *bm, int e, int type, int x, int y) {
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    if (!pl || !bm) return 0;
    if (!own_orders(idx)) {
        int entry[3] = { type, x, y };
        build_mgr_queue_add(bm, e, entry);
        return 1;
    }
    for (int r = 2; r < 7; r++)
        if (player_get_stock(pl, r) - g_bd_com[idx][r] < unit_cost(pl, type, r)) { g_own_not[idx]++; return 0; }
    if (prio_refuses(pl, type) || !ai_may_lay(pl, type)) { g_own_not[idx]++; return 0; }
    if ((x || y) && !can_place(pl, type, iv2(x, y))) x = y = 0;   // taken meanwhile: another spot
    if (!x && !y && is_tower_type(type)) defence_spot(pl, type, &x, &y);
    if (!x && !y) tb_spot(bm, pl, type, &x, &y);
    ee_unit *b = x || y ? lay_foundation(pl, type, x, y) : NULL;
    if (!b) { g_own_not[idx]++; return 0; }
    census_build_ask(bm, type); census_placed(pl, type);
    bk_builders(pl, b, OWN_BUILDERS);
    g_own_laid[idx]++;
    return 1;
}
internal void place_log(unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (!g_log || now / 300000 == last[idx] / 300000) return;
    last[idx] = now;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# place: P%u at %u min (type tries/failed/dropped):", idx, now / 60000);
    for (int k = 0; k < 64 && g_place[idx][k].tries; k++)
        fprintf(g_log, " %d %u/%u/%u", g_place[idx][k].type, g_place[idx][k].tries, g_place[idx][k].fails, g_place[idx][k].dropped);
    if (own_orders(idx)) fprintf(g_log, "; own orders laid %u, not now %u; towers due %u", g_own_laid[idx], g_own_not[idx], g_tw_asked[idx]);   // THE OWN ORDER
    fputc('\n', g_log);
    fflush(g_log);
    os_lock_leave(&g_lock);
}

// GATHERING RESEARCH (no switch since 2026-11-27; it was [ai_base] gather_research): the research manager (cm+0x40) researches what is
// scheduled in its per-epoch lists (+0x18 + e*0x10); new techs come from a pool (+8) through a random planner
// (0x4858D9) that prefers gathering upgrades - but only while its flag +0x11A is set, and the AI's "attention" pass
// (0x42F912) switches on just player+0xE20 + 1 activities per period, research rarely among them. In the Bronze
// Age the AIs still had Hafts, Hand Axe, Metal Working and Hardened Chisel (75-150 food, 50-100 wood, +15% each)
// unresearched. Every 15 s one available (tech +6), unresearched (+4) pool tech with a gathering effect is scheduled
// with the planner's 0x485F57 (requests the building if missing, adds the cost to the demand) and taken out of the
// pool. Gathering effect: type 2 (+0x20), attribute +0x2C 0x1A..0x21 (wood, gold, stone, iron, ...), applied to
// citizens (+0x14 = 32/480) or to all (-1) - the planner's own test misses the -1 ones, which most of these are.
internal int workforce(ee_player *pl);
internal unsigned g_researched[PLAYER_SLOTS];
internal int is_gather_tech(ee_tech *tech) {
    ee_tech_data *d = tech_get_data(tech);
    int ei = d ? tech_data_get_effects(d) : -1;
    if (ei < 0 || ei > 0x5DC) return 0;
    ee_epoch_techs *list = epoch_tech_list(ei);
    unsigned n = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
    for (unsigned k = 0; ids && k < n && k < 64; k++) {
        if (ids[k] >= 2000) continue;
        ee_effect *ef = tech_effect(ids[k]);
        int a = effect_get_attr(ef), on = effect_get_type(ef);
        if (effect_get_kind(ef) == 2 && (on == UT(CITIZEN) || on == UT(FEMALE_CITIZEN) || on == -1) && a >= 0x1A && a <= 0x21 && a != 0x1E) return 1;
    }
    return 0;
}
internal void gather_research(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (!GAME_AI(idx)) return;   // the game's research manager doesn't run: research.c buys them
    if ((now >= last[idx] && now - last[idx] < 15000)) return;
    last[idx] = now;
    void *cm = player_get_civ_mgr(pl);
    ee_research_mgr *rs = cm ? civ_mgr_get_research_mgr(cm) : NULL;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!rs || !tt || workforce(pl) < 10) return;
    // the pool by index (game/api research_mgr_pool_*): OpenEE64 keeps it as longs, which an int* can't walk there
    int n = research_mgr_pool_count(rs);
    for (int q = 0; q < n && n < 500; q++) {
        int id = research_mgr_pool_at(rs, q);
        ee_tech *t = tech_tree_lookup(tt, id);
        if (!t || tech_get_researched(t) || !tech_get_available(t) || !is_gather_tech(t)) continue;
        research_mgr_pool_remove(rs, q);   // out of the pool, as the planner does
        research_mgr_schedule(rs, id);
        g_researched[idx]++;
        if (g_log) fprintf(g_log, "# research: P%u schedules gathering tech %d at %.1f min\n", idx, id, now / 60000.0);
        return;
    }
}

// PAID UPGRADES (ageofai.ini [ai_base] paid_upgrades, default on). When a computer player reaches an epoch,
// EEComputerPlayer::vf41 (0x43DCBF -> 0x43D330) calls 0x5BDDBD(7) on the epoch's tech node: every child tech of
// category 7 (data +0x48) is researched on the spot through EETechTreeNode::vf6 (0x5BF335) - no cost, no building,
// no time. Those are the unit and building line upgrades (effect kind 0x13: Copper Age e.g. 3080 = 40 food, 40 iron:
// type 20 -> 21; 3051 = 50 stone: watch tower 47 -> 461). A human player researches each at its building and pays;
// EEPlayer::vf41 grants nothing. Here the call (0x43D365) schedules each one with the research manager instead
// (0x485F57, as gather_research does): researched at its building and paid like a player's.
// Art of Conquest rewrote 0x5BDDBD (0x5CE8C5): thiscall(node, category, standard only) - the computer player passes 1:
// only a tech with data +0x81 set is granted (the line upgrades; clear on the civ power and special unit upgrades) -
// and its children in a map (game/tech.c); its vf6 takes an argument (0).
internal int g_paid_upgrades = 1;
internal int ap_upgrade_later(ee_player *pl, ee_tech_data *data);   // army.c
internal void epoch_upgrades(ee_tech *node, int cat, int only_new);
internal void __thiscall hook_epoch_upgrades(ee_tech *node, int cat) {   // the 2017 update's
    epoch_upgrades(node, cat, 0);
}
internal void __thiscall hook_epoch_upgrades_aoc(ee_tech *node, int cat, int only_new) {
    epoch_upgrades(node, cat, only_new & 0xFF);
}
internal void epoch_upgrades(ee_tech *node, int cat, int only_new) {
    ee_tech_tree *tt = tech_get_tree(node);
    int pi = tt ? tech_tree_get_player_index(tt) : -1;
    // the game's own player array, not g_players: back in the scenario editor after a test run the editor sets the
    // computer players' epochs again (here) while g_players still held the test run's deleted players - the game
    // crashed reading one (ageofai.dll+5e188)
    ee_player *pl = pi > 0 ? game_player(pi) : NULL;
    if (pl && (int)pslot(player_get_index(pl)) != pi) pl = NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    ee_research_mgr *rs = cm ? civ_mgr_get_research_mgr(cm) : NULL;
    if (!g_paid_upgrades || !rs || cat != 7 || is_vanilla(pl)) {
        epoch_upgrades_grant(node, cat, only_new);
        return;
    }
    char ids[256] = "";
    int n = 0;
    ee_tech *c;
    for (struct tech_kids k = tech_kids(node); (c = tech_kid_next(&k)); ) {   // as the original walks them
        ee_tech_data *d = tech_get_data(c);
        if (!d || tech_data_get_category(d) != 7 || tech_get_researched(c) || (only_new && !tech_data_get_aoc_new(d))) continue;
        int id = tech_data_get_id(d);
        if (ap_upgrade_later(pl, d)) continue;   // army.c army_plan UPGRADE: a line it doesn't use yet
        research_mgr_schedule(rs, id);
        size_t l = strlen(ids);
        if (l < sizeof ids - 8) snprintf(ids + l, sizeof ids - l, " %d", id);
        n++;
    }
    if (g_log && n) fprintf(g_log, "# upgrades: P%d at %.1f min: %d epoch upgrades scheduled for research (not free):%s\n",
                            pi, game_time() / 60000.0, n, ids);
}
// LOST UPGRADES (paid_upgrades): the research manager works off its epoch lists one tech per tick (0x486A74 ->
// 0x4865D3) and erases an entry as soon as it has handed it to a building (0x5E8908) - whether the building took it
// or not; nothing asks again. The player's save "standing army" (2026-10-27): P6's line upgrades of its last three
// epochs, 18 of 36, were gone from the lists unresearched 40 minutes on, 14 barracks idle - its type 388, 152, 30, 153
// and 91 soldiers never upgraded. Two kinds: queueable (tech +0x1D) back at 1 - a building's queue was emptied
// (0x5E94C1, from EEComplexUnit::vf24: the building left the map; refunded) -, and queueable 0 with no building
// holding it - lost on a way not found yet; the flag stays 0, so 0x5E8908 would refuse it for good. Every 30 s each
// available, unresearched line upgrade in no list and no building's queue is scheduled again (the stuck flag set back
// to 1 first, as 0x5E94C1 does); army_plan UPGRADE's waiting ones (a line not in use) wait on, and so do the next
// epochs' (available before their epoch), and so does one its stock doesn't pay: the building would refuse it, and
// every schedule adds the price to the resource manager's demand, which nothing takes back on a refusal - a broke AI
// (that game's P3: 12 upgrades, 1788 schedules in 75 minutes) would have its workers pulled to gold and iron. The
// log names each upgrade once a game.
// UPGRADE RESERVE (no switch since 2026-11-27, it was [ai_base] upgrade_reserve - the player 2026-10-27: unit upgrades are worth far more
// than a few more units, not measured; [autotest] v_upgrade_reserve for the variant players): in that save P6's gold stood at 8-64 for 20 minutes - its army spends every coin as it comes in,
// and nearly every line upgrade costs gold or iron, so the retry found it spent each time. The price of up to 4
// pending line upgrades (oldest first) of lines it fields (ap_upg_line) is held back from the soldiers (train_budget,
// am_reserve) - not the ones a building has queued: those are paid.
internal int ap_upgrade_waits(ee_player *pl, ee_tech_data *d);   // army.c
internal int ap_upg_line(ee_player *pl, unsigned idx, ee_tech_data *d, int *used);
internal int ap_rs_has(ee_research_mgr *rs, int id);
internal unsigned g_upg_retry[PLAYER_SLOTS], g_upg_stuck[PLAYER_SLOTS];
internal uint8_t g_upg_told[PLAYER_SLOTS][G_TECH_IDS / 8 + 1];
internal int g_upg_hold[PLAYER_SLOTS][7];   // the reserve, set every 30 s
internal void upgrade_reserve(ee_player *pl, int reserve[7]) {
    unsigned idx = pslot(player_get_index(pl));
    if (!g_paid_upgrades) return;
    for (int r = 2; r < 7; r++) reserve[r] += g_upg_hold[idx][r];
}
// IDLE CITIZENS HOME (no switch since 2026-11-27; it was [ai_base] citizens_home). The game keeps one point per AI, the build manager's base
// (+0x12C), for its idle citizens, its overseas mine search (sites.c hook_find_mine: the home continent) and the
// ring of walls. EEComputerPlayer::vf7 (0x43D868 -> 0x46D745 -> 0x46831B) sets it to -10000 - on a load too - and
// the unit manager's add (0x4905DF) takes the tile of the first unit of a type new to its lists while it is -10000,
// if that type's data vf21 is 0: a land unit or a ship (EEUCLand, EEUCNavalTransport), never a building (EEUCBuilding
// returns 1). At a game's start that is a citizen by the Town Center; after a load whichever such unit comes first -
// the player's save "standing crash" (2026-10-28): P7's base was a transport's tile in the sea at 257,223, in the
// player's land, 150 tiles from its towns; its citizens walked from home across the continent to that shore (their
// move's goal the base's tile exactly), and with the base on no land every mine counted as overseas. Who sent them:
// the build manager's round for a builder blocked at its foundation (0x465C9F - another unit in the footprint,
// 0x60CDCF) removes the foundation (vf24 (0, 0, 0)), refunds it, queues it again at the same spot and gives the
// builder a move to the base (0x614C86) - P7's builders at its pile of Settlement foundations (hook_place). The
// player: one idle point for all of an AI's citizens is no way to keep them - an idle one goes to the nearest safe
// town. Every 3 s (a builder sent to the base turns early), the mod's AIs: (1) a base at sea or with none of the AI's
// finished towns (Town Center, Capitol, Settlement) within 20 tiles moves to the town with the most finished
// buildings within 20 tiles (finished: P7 had 249 Settlement foundations stacked on one tile) - for the mine search
// and the walls; (2) a citizen with no goal more than 15 tiles from its nearest finished town, or walking to within
// 3 tiles of the base while a town of its is 10 tiles nearer, is sent to the nearest finished town on its land with
// no enemy soldiers it sees within 12 tiles (none safe: it stays) - not one a landing, an outpost's ferry or a new
// town (towns.c) holds; (3) of the AI's unfinished buildings of one type on one tile all but one are taken up,
// their price back (world.c foundation_take_up). "# base:", "# home:" lines.
// THE BASE AT THE MAIN TOWN (the player 2026-11-30: "id like to get away from threating the starting point as special,
// games like a new world are expected to more or less abandon it" - "carry on until all systems that need to are moved
// over"): the base point was the start's until it had no town - and every system that asks it (the build manager's
// building, the packing, the defence layout, the home guard, the expansion, the tower creep, towns.c, the landings,
// the stations ...) the start's with it. Also (1): the base moves to the main town (defence.c TOWNS BY WORTH: its most
// valuable) once that is over 20 tiles away and worth half as much again as the town by the base - to its finished
// Town Center, Capitol or Settlement there (by the anchor: within 3 tiles of it; the base needs a town by it, above).
internal int ring_main_away(ee_player *pl, unsigned idx, ivec2 base, ivec2 *mt, int *mw, int *bw);   // defence.c
internal int landing_has_unit(ee_player *pl, ee_unit *u);   // landing.c
internal int expand_has(ee_player *pl, ee_unit *u);         // expand.c
internal int tn_has_cit(unsigned idx, ee_unit *u);          // towns.c
internal int unit_goal(ee_unit *u, ee_goal *goal, int append, unsigned state);   // attack.c
internal ee_goal *goal_move(float x, float y);
internal int raiders_near(ee_player *pl, ivec2 p, int r);   // attack.c: enemy soldiers it can see
internal void citizens_home(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (is_vanilla(pl) || (now >= last[idx] && now - last[idx] < 3000)) return;
    last[idx] = now;
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!bm) return;
    ivec2 base = build_mgr_get_base(bm), town[64];
    if (base.x == -10000) return;   // none yet: the game sets it
    int nt = 0, home = 0, count[64] = { 0 }, best = -1, safe[64];
    unsigned land[64];
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (nt == 64 || unit_get_owner(u) != pl || !unit_alive(u) || !UT_IN(unit_type_get_id(it.td), UT_TOWNS) || !unit_is_built(u)) continue;
        town[nt] = unit_get_tile(u);
        if (ivec2_dist2(town[nt], base) <= 20 * 20) home = 1;
        nt++;
    }
    if (!nt) return;   // no town left
    // (1) the base
    int sea = base.x < 0 || base.y < 0 || (map_area(base, 2) == 0 && map_area(base, 1) != 0);
    if (!home || sea) {
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            if (unit_get_owner(u) != pl || !unit_alive(u) || unit_type_get_class_id(it.td) != CLS_BUILDING ||
                is_wall(unit_type_get_id(it.td)) || !unit_is_built(u)) continue;
            ivec2 p = unit_get_tile(u);
            for (int i = 0; i < nt; i++) if (ivec2_dist2(town[i], p) <= 20 * 20) count[i]++;
        }
        for (int i = 0; i < nt; i++) if (best < 0 || count[i] > count[best]) best = i;
        build_mgr_set_base_x(bm, town[best].x);
        build_mgr_set_base_y(bm, town[best].y);
        if (g_log) fprintf(g_log, "# base: P%u at %.1f min: base %d,%d %s - moved to the town at %d,%d (%d finished buildings within 20 tiles)\n",
                           idx, now / 60000.0, base.x, base.y, sea ? "at sea" : "with no town within 20 tiles", town[best].x, town[best].y, count[best]);
    } else {   // THE BASE AT THE MAIN TOWN
        ivec2 mt;
        int mw = 0, bw = 0, at = -1;
        if (ring_main_away(pl, idx, base, &mt, &mw, &bw))
            for (int i = 0; i < nt; i++) if (ivec2_dist2(town[i], mt) <= 3 * 3 && (at < 0 || ivec2_dist2(town[i], mt) < ivec2_dist2(town[at], mt))) at = i;
        if (at >= 0) {
            build_mgr_set_base_x(bm, town[at].x);
            build_mgr_set_base_y(bm, town[at].y);
            if (g_log) fprintf(g_log, "# base: P%u at %.1f min: base %d,%d - moved to its main town at %d,%d (worth %d, the town by the base %d)\n",
                               idx, now / 60000.0, base.x, base.y, town[at].x, town[at].y, mw, bw);
        }
    }
    // (2) the citizens
    for (int i = 0; i < nt; i++) { land[i] = map_area(town[i], 2); safe[i] = -1; }
    // idle away at the last pass: idle twice in a row is sent (between two jobs is not) - by serial: a citizen dead
    // since can leave its address to a new one, which each PC's allocator decides differently (a lockstep game parts
    // ways)
    static int was_idle[PLAYER_SLOTS][64];
    static int nwas[PLAYER_SLOTS];
    int now_idle[64];
    int idle = 0, to_base = 0, stay = 0, nnow = 0;
    ivec2 ex_from = iv2(0, 0), ex_to = iv2(0, 0);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(it.td))) continue;
        ee_goal *g = unit_get_goal(u);
        ivec2 p = unit_get_tile(u), dest = p;
        int why = 0, nd = 0x7FFFFFFF;
        if (!g) why = 1;
        else if (goal_is_location(g)) {
            dest = iv2((int)location_goal_get_dest_x((ee_location_goal *)g), (int)location_goal_get_dest_y((ee_location_goal *)g));
            if (ivec2_dist2(dest, base) <= 3 * 3) why = 2;
        }
        if (!why) continue;
        for (int i = 0; i < nt; i++) { int d = ivec2_dist2(town[i], dest); if (d < nd) nd = d; }
        if ((why == 1 && nd <= 15 * 15) || landing_has_unit(pl, u) || expand_has(pl, u) || tn_has_cit(idx, u)) continue;
        if (why == 1) {
            int k = 0;
            if (nnow < 64) now_idle[nnow++] = unit_get_serial(u);   // LIMIT: the next ones at the next pass
            while (k < nwas[idx] && was_idle[idx][k] != unit_get_serial(u)) k++;
            if (k == nwas[idx]) continue;
        }
        unsigned c = map_area(p, 2);
        int t = -1, td = 0x7FFFFFFF;
        for (int i = 0; i < nt; i++) {
            if (land[i] != c) continue;
            if (safe[i] < 0) safe[i] = !raiders_near(pl, town[i], 12);
            int d = ivec2_dist2(town[i], p);
            if (safe[i] && d < td) { td = d; t = i; }
        }
        if (t < 0) { stay++; continue; }
        if (why == 2 && sqrtf((float)td) + 10.0f > sqrtf((float)ivec2_dist2(p, base))) continue;   // the base's town is as near
        // beside the town on the citizen's side: the building's own tile is taken
        float dx = (float)(p.x - town[t].x), dy = (float)(p.y - town[t].y), l = sqrtf(dx * dx + dy * dy);
        float x = (float)town[t].x + 0.5f + (l > 0 ? dx / l * 4.0f : 4.0f), y = (float)town[t].y + 0.5f + (l > 0 ? dy / l * 4.0f : 0.0f);
        if (!unit_goal(u, goal_move(x, y), 0, 0x1F40)) continue;
        if (why == 1) idle++; else to_base++;
        ex_from = p; ex_to = town[t];
    }
    memcpy(was_idle[idx], now_idle, (size_t)nnow * sizeof *now_idle);
    nwas[idx] = nnow;
    int removed = 0;
    {
        static struct { ivec2 p; int type; } seen[256];
        static ee_unit **extra;
        int ns = 0, ne = 0;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // collected first: removing one changes the grid
            ee_unit *u = it.u;
            if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || unit_type_get_class_id(it.td) != CLS_BUILDING ||
                is_wall(unit_type_get_id(it.td)) || unit_is_built(u)) continue;
            ivec2 p = unit_get_tile(u);
            int type = unit_type_get_id(it.td), k = 0;
            while (k < ns && (seen[k].type != type || seen[k].p.x != p.x || seen[k].p.y != p.y)) k++;
            if (k < ns) { list_add(extra, ne, u); continue; }
            if (ns < 256) { seen[ns].p = p; seen[ns].type = type; ns++; }
        }
        for (int k = 0; k < ne; k++) { foundation_take_up(extra[k]); removed++; }
        if (removed && g_log) fprintf(g_log, "# home: P%u at %.1f min: %d unfinished buildings stacked on another of their type removed\n", idx, now / 60000.0, removed);
    }
    if (g_log && (idle || to_base))
        fprintf(g_log, "# home: P%u at %.1f min: %d idle citizens away from its towns and %d on their way to the base %d,%d sent to their nearest "
                "safe town (one from %d,%d to the town at %d,%d)%s\n", idx, now / 60000.0, idle, to_base, base.x, base.y, ex_from.x, ex_from.y,
                ex_to.x, ex_to.y, stay ? " - some have none safe on their land" : "");
}
internal void upgrades_retry(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    static uint8_t held[G_TECH_IDS / 8 + 1];
    if (now < last[idx]) { last[idx] = 0; g_upg_retry[idx] = g_upg_stuck[idx] = 0; memset(g_upg_told[idx], 0, sizeof g_upg_told[idx]); }   // a new game
    if (!g_paid_upgrades || is_vanilla(pl) || (last[idx] && now - last[idx] < 30000)) return;
    last[idx] = now ? now : 1;
    if (!GAME_AI(idx)) { memset(g_upg_hold[idx], 0, sizeof g_upg_hold[idx]); return; }   // the game's research manager doesn't run: research.c buys them and holds their price (the row "research")
    void *cm = player_get_civ_mgr(pl);
    ee_research_mgr *rs = cm ? civ_mgr_get_research_mgr(cm) : NULL;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!rs || !tt) return;
    memset(held, 0, sizeof held);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // what pl's buildings make now and have queued
        ee_unit *b = it.u;
        if (unit_get_owner(b) != pl || !unit_alive(b)) continue;
        int *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b), nq = qb && qe > qb && qe - qb < 4096 ? (int)(qe - qb) : 0;
        for (int j = -1; j < nq; j++) {
            int id = j < 0 ? unit_get_producing(b) : qb[j];
            if (id >= 0 && id < G_TECH_IDS) held[id >> 3] |= (uint8_t)(1 << (id & 7));
        }
    }
    char ids[256] = "";
    int n = 0, nh = 0, ep = tech_tree_get_epoch(tt);
    memset(g_upg_hold[idx], 0, sizeof g_upg_hold[idx]);
    for (int id = 1000; id < G_TECH_IDS; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        if (!d || tech_data_get_category(d) != 7 || tech_get_researched(t) || !tech_get_available(t) || tech_get_epoch(t) > ep) continue;
        if (build_is("aoc") && !tech_data_get_aoc_new(d)) continue;   // AoC's computer player is granted only these
        if (held[id >> 3] >> (id & 7) & 1 || ap_upgrade_waits(pl, d)) continue;
        int used;
        if (nh < 4 && ap_upg_line(pl, idx, d, &used) && used) {
            for (int r = 2; r < 7; r++) g_upg_hold[idx][r] += tech_data_get_cost(d, r);
            nh++;
        }
        if (ap_rs_has(rs, id)) continue;
        int pay = 1;   // else the building refuses it again, and each schedule adds its price to the demand (0x48B9E9)
        for (int r = 2; r < 7; r++) if (player_get_stock(pl, r) < tech_data_get_cost(d, r)) pay = 0;
        if (!pay) continue;
        int stuck = !tech_get_queueable(t);
        if (stuck) { tech_set_queueable(t, 1); g_upg_stuck[idx]++; }
        research_mgr_schedule(rs, id);
        g_upg_retry[idx]++;
        if (g_upg_told[idx][id >> 3] >> (id & 7) & 1) continue;
        g_upg_told[idx][id >> 3] |= (uint8_t)(1 << (id & 7));
        size_t l = strlen(ids);
        if (l < sizeof ids - 10) snprintf(ids + l, sizeof ids - l, " %d%s", id, stuck ? "s" : "");
        n++;
    }
    if (g_log && n) fprintf(g_log, "# upgrades: P%u at %.1f min: %d line upgrades lost on the way, scheduled again (s: was"
                            " marked queued):%s - %u times in all, %u marked\n", idx, now / 60000.0, n, ids, g_upg_retry[idx], g_upg_stuck[idx]);
}

// Attention (diagnostic): 0x42F912 switches on only player+0xE20 + 1 of these activities per period (strategy
// +0xA28 orders them): 0 cm+0x7A, 1 rm+0x188, 2 rs+0x11A (random research), 3 um+0x140, 4 cm+0x7B, 5 cm+0x7C,
// 6 [b8c+0x4C]+0x48, 7 b98+0x2D, 8 b8c+0x62. Share of AI ticks each was on, logged as "# attention:" every 10 min.
internal struct { unsigned ticks, on[9]; } g_att[PLAYER_SLOTS];
internal void attention_note(ee_player *pl, unsigned idx, uint32_t now) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_combat_mgr *b8c = player_get_combat_mgr(pl); ee_player_b98 *b98 = player_get_b98(pl);
    if (!cm || !b8c || !b98) return;
    ee_resource_mgr *rm = civ_mgr_get_resource_mgr(cm);
    ee_research_mgr *rs = civ_mgr_get_research_mgr(cm); ee_unit_mgr *um = civ_mgr_get_unit_mgr(cm);
    uint8_t f[9] = { civ_mgr_get_att_epoch_techs(cm), rm ? resource_mgr_get_att_188(rm) : 0, rs ? research_mgr_get_att_random(rs) : 0, um ? unit_mgr_get_att_140(um) : 0,
                     civ_mgr_get_att_build(cm), civ_mgr_get_att_7c(cm), combat_mgr_get_att_4c(b8c), player_b98_get_att(b98), combat_mgr_get_att_62(b8c) };
    g_att[idx].ticks++;
    for (int i = 0; i < 9; i++) g_att[idx].on[i] += f[i] != 0;
    static uint32_t last[PLAYER_SLOTS];
    if (!g_log || now / 600000 == last[idx] / 600000) return;
    last[idx] = now;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# attention: P%u at %u min, E20=%d A28=%d, on %%:", idx, now / 60000, player_get_attention(pl), player_get_strategy(pl));
    for (int i = 0; i < 9; i++) fprintf(g_log, " %d:%u", i, g_att[idx].ticks ? g_att[idx].on[i] * 100 / g_att[idx].ticks : 0);
    fputc('\n', g_log);
    fflush(g_log);
    os_lock_leave(&g_lock);
    memset(&g_att[idx], 0, sizeof g_att[idx]);
}

// Free research (diagnostic, with tech_log): EETechTreeNode::vf6 0x5BF335 (vtable slot 0x830874) marks a tech
// researched and applies it without any payment; logged with its caller.
internal int __thiscall hook_tech_grant(ee_tech *node) {
    uint8_t before = tech_get_researched(node);
    int r = tech_grant(node);
    if (g_log && !before && tech_get_researched(node)) {
        ee_tech_data *d = tech_get_data(node); ee_tech_tree *owner = tech_get_tree(node);
        uintptr_t *fp = (uintptr_t *)__builtin_frame_address(0);
        fprintf(g_log, "# techgrant: tech %d player %d at %.2f min, caller %08x, stack",
                d ? tech_data_get_id(d) : -1, owner ? tech_tree_get_player_index(owner) : -1, game_time() / 60000.0,
                (unsigned)(uintptr_t)__builtin_return_address(0));
        for (int k = 0; k < 64; k++) {   // return addresses into the exe on the stack
            uintptr_t v = fp[k];
            if (v >= g_code_lo && v < g_code_hi) fprintf(g_log, " %06x", (unsigned)v);
        }
        fputc(10, g_log);
    }
    return r;
}

// Tech log (autotest tech_log=1): once a second per AI, techs newly researched, with the stock before (last check)
// and now - whether research is paid shows in the stock.
internal int g_tech_log;
internal void tech_log_tick(ee_player *pl, unsigned idx, uint32_t now) {
    static uint8_t seen[PLAYER_SLOTS][16384];
    static int last_stock[PLAYER_SLOTS][7];
    static uint32_t last[PLAYER_SLOTS];
    if (!g_tech_log || !g_log || (now >= last[idx] && now - last[idx] < 1000)) return;
    last[idx] = now;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt) return;
    char buf[1024];
    int o = 0, n = 0, cost[7] = { 0 };
    for (int id = 0; id < 16384; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        int done = t && tech_get_researched(t);
        if (done && !seen[idx][id]) {
            ee_tech_data *d = tech_get_data(t);
            for (int r = 2; r < 7 && d; r++) cost[r] += tech_data_get_cost(d, r);
            if (o < 900) o += snprintf(buf + o, sizeof buf - o, " %d", id);
            n++;
        }
        seen[idx][id] = (uint8_t)done;
    }
    int stock[7];   // read by index: OpenEE64 keeps the stock as longs, which an int* can't walk there
    for (int r = 0; r < 7; r++) stock[r] = player_get_stock(pl, r);
    if (n && now > 2000)
        fprintf(g_log, "# techlog: P%u at %.2f min epoch %d: %d new:%s | cost %d/%d/%d/%d/%d | stock %d/%d/%d/%d/%d -> %d/%d/%d/%d/%d\n",
                idx, now / 60000.0, tech_tree_get_epoch(tt), n, buf, cost[2], cost[3], cost[4], cost[5], cost[6],
                last_stock[idx][2], last_stock[idx][3], last_stock[idx][4], last_stock[idx][5], last_stock[idx][6],
                stock[2], stock[3], stock[4], stock[5], stock[6]);
    memcpy(last_stock[idx], stock, sizeof last_stock[idx]);
}

// Gathering (diagnostic), every 5 minutes: per resource the workers, the mean distance from their gather site to the
// nearest drop site, and the income per worker-minute since the last line.
internal int g_gather_income[PLAYER_SLOTS][7];   // the income at the last line (econ_new_game: income counts start over)
internal void gather_log(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    int (*last_income)[7] = g_gather_income;
    if (!g_log || now / 300000 == last[idx] / 300000) return;
    last[idx] = now;
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!rm) return;
    static struct drop d[64];
    int nd = drop_sites(pl, d, 64), ndrop = 0;
    for (int i = 0; i < nd; i++) ndrop += !d[i].food;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# gather: P%u at %u min, drop sites %d (+%d granaries):", idx, now / 60000, ndrop, nd - ndrop);
    for (int r = 2; r < 7; r++) {
        uint8_t *dq = resource_mgr_list_at(rm, r);
        unsigned first = deque_front(dq), n = deque_count(dq), m = 0;
        int sum = 0;
        for (unsigned k = 0; k < n; k++) {
            ee_unit *u = deque_at(dq, first + k); ee_goal *goal = u ? unit_get_goal(u) : NULL;
            ee_unit *site = goal && !strcmp(rtti_name(goal), "EEUGGather@@") ? goal_get_site(goal) : NULL;
            if (!site) continue;
            sum += drop_dist(d, nd, unit_get_tile(site), r == 2);
            m++;
        }
        int inc = g_bud[idx].income[r] - last_income[idx][r];
        last_income[idx][r] = g_bud[idx].income[r];
        fprintf(g_log, " %c %u/%u dist %.0f rate %.1f;", "..FWSGI"[r], m, n, m ? (float)sum / m : 0.0f, n ? inc / (5.0f * n) : 0.0f);
    }
    fputc('\n', g_log);
    fflush(g_log);
    os_lock_leave(&g_lock);
}

internal void mt_paid(ee_player *pl, ee_tech *what, const int *before, const int *stock);   // metal.c: what the gold and iron buy
internal void mt_income(ee_player *pl, int type, int amount);
internal unsigned g_pays;   // the computer players' payments so far (train_call: the units a training really queued)
internal int g_pay_hooked;  // hook_pay sees them
internal int epoch_cost(ee_player *pl, int e, int r);
internal void __thiscall hook_pay(ee_player *pl, void *what, int b, int c) {
    int stock[7], before[7];   // read by index: OpenEE64 keeps the stock as longs, which an int* can't walk there
    for (int r = 0; r < 7; r++) before[r] = player_get_stock(pl, r);
    player_pay(pl, what, b, c);
    // THE EPOCHS ARE PAID (2026-12-19): the game's computer players get theirs for nothing - this function skips the techs
    // 0 .. 13 (AoC 14), the check before it (vf32 0x431502) lets them through whatever the stock is, and only its timer
    // holds them back. The mod's pay what a human does; research.c hands one over once the stock has its price. Not
    // where the game's computer player buys them (scenarios): that one looks at no stock
    int e = what ? tech_data_get_id(tech_get_data(what)) : -1;
    if (e >= 0 && e < epoch_lists() && !is_vanilla(pl) && !GAME_AI(pslot(player_get_index(pl))))
        for (int r = 2; r < 7; r++) { int p = epoch_cost(pl, e, r); player_stock_take(pl, r, p < before[r] ? p : before[r]); }
    for (int r = 0; r < 7; r++) stock[r] = player_get_stock(pl, r);
    g_pays++;
    uintptr_t site = (uintptr_t)__builtin_return_address(0);
    for (int r = 2; r < 7; r++) {
        if (before[r] > stock[r]) spend_note(pslot(player_get_index(pl)), r, before[r] - stock[r], site);
        // DIAG: a payment that takes a stock below zero - with one the game queues no unit and no research (its
        // check, 0x556FAA, wants cost <= stock of every resource: 0 <= -58 fails)
        if (g_autotest && g_log && stock[r] < 0 && before[r] > stock[r]) {
            char at[96];
            crash_addr(at, sizeof at, site - 5);
            ee_tech_data *wd = what ? tech_get_data(what) : NULL;
            log_locked("# overdraft: P%d at %.1f min: %c from %d to %d for type %d (the build list's entry: %d), paid from %s\n", player_get_index(pl), game_time() / 60000.0, "..FWSGI"[r], before[r], stock[r],
                       wd ? tech_data_get_unit_type(wd) : -1, g_place_asked, at);
        }
    }
    mt_paid(pl, what, before, stock);
}
// ... AND TAKE THEIR TIME (the player 2026-12-19: "yes, same research time"): the game gives a computer player half the
// research time of an epoch (EETechTreeEpoch's own vf4); the mod's get the data's, a human's. The game's own computer
// player keeps its half
internal int __thiscall hook_epoch_time(ee_tt_epoch *rec) {
    ee_tech *epoch = (ee_tech *)rec;
    ee_tech_tree *tt = tech_get_tree(epoch);
    ee_player *pl = tt ? tech_tree_get_player(tt) : NULL;
    if (!pl || player_is_human(pl) || is_vanilla(pl) || GAME_AI(pslot(player_get_index(pl)))) return tt_epoch_research_time(rec);
    return ee_tech_tree_node_research_time(epoch);
}
// navy.c (docs/navy.md stage 1): the navy account on water maps
internal void navy_income(unsigned idx, int type, int amount);
internal int navy_pays(unsigned idx, int type);
internal int navy_economy(int type, int landing_order);
internal int bl_type(int t);   // balloon.c: the balloon
internal int scout_type(int t);   // ... the Canine Scout and the balloon, the economy's
internal void navy_hold(ee_player *pl, unsigned idx, int reserve[7]);
internal int navy_account(unsigned idx, int r);
internal int navy_earmarked(unsigned idx);   // navy.c (stage 4): a warship spends the account through the reserve
internal void navy_paid(unsigned idx, int type, const int *spent, int got);
internal int navy_room_reserve(ee_player *pl);
internal int navy_pick(ee_player *pl, unsigned idx, int asked);
internal int fleet_own_type(ee_player *pl, int type);   // fleet.c EVERY WARSHIP THE MOD'S: a warship type the game's requests train none of
internal void navy_pick_done(ee_player *pl, unsigned idx, int pick, int asked, const int *before, const int *stock, int blocked);
#define FARM_EPOCH 2   // farms and granaries come with epoch 2, the Copper Age
internal int current_epoch(ee_player *pl);
internal int share_taken(ee_player *pl, int res, int amount, const void *ret);   // treaty.c INCOME SHARES
// what each player gathered, humans too, before its income shares (test/ecolog.c GATHERERS' TIME)
internal int g_gathered[PLAYER_SLOTS][7];
internal void gathered_add(ee_player *pl, int res, int amount, const void *ret) {
    if (res >= 2 && res < 7 && amount > 0 && stock_add_gathered(ret)) g_gathered[pslot(player_get_index(pl))][res] += amount;
}
// a human's stock add (EEPlayer's own; the computer players': hook_add_resource): what it gathered less its income
// shares
internal void __thiscall hook_stock_add(ee_player *pl, int res, int amount) {
    gathered_add(pl, res, amount, __builtin_return_address(0));
    ee_player_stock_add(pl, res, share_taken(pl, res, amount, __builtin_return_address(0)));
}
internal void __thiscall hook_add_resource(ee_player *pl, int type, int amount) {
    gathered_add(pl, type, amount, __builtin_return_address(0));
    amount = share_taken(pl, type, amount, __builtin_return_address(0));   // what it gathered less its income shares
    player_add_resource(pl, type, amount);
    unsigned idx = pslot(player_get_index(pl));
    mt_income(pl, type, amount);   // metal.c (every player)
    if (amount > 0 && type >= 2 && type < 7 && is_vanilla(pl)) g_bud[idx].income[type] += amount;   // only for the log's "# spend:" (scripts/results/income.py: what the enemy earns)
    if (amount > 0 && type >= 2 && type < 7 && g_bud[idx].init && !is_vanilla(pl)) {
        g_bud[idx].income[type] += amount;
        // from the Copper Age (farms: food no longer runs out) a player turns most of his income into army
        const struct ai_cfg *c = cfg_of(pl);
        int ep = current_epoch(pl);
        float sh = (ep >= FARM_EPOCH ? c->mil_income_share_farms : c->mil_income_share) * plan_f(idx, LN_PRESSURE);   // plans.c: its plan's army
        if (sh > 1.0f) sh = 1.0f;
        g_bud[idx].mil[type] += amount * sh;
        // copper_plan=next_epoch: epoch_share of the income goes into the epoch account until it holds the next epoch's cost
        // (the citizens train with the rest and never wait for the epoch; the plan's attempt comes once it is paid)
        if (copper_mode(pl) == 2 && ep < FARM_EPOCH && workforce(pl) >= g_min_workforce) {   // the economy first, as before
            if (g_epoch_acc_ep[idx] != ep + 1) { memset(g_epoch_acc[idx], 0, sizeof g_epoch_acc[idx]); g_epoch_acc_ep[idx] = ep + 1; }
            float miss = (float)epoch_cost(pl, ep + 1, type) - g_epoch_acc[idx][type], add = (float)amount * g_epoch_share;
            if (miss > 0) g_epoch_acc[idx][type] += add < miss ? add : miss;
        }
        navy_income(idx, type, amount);   // navy.c: the navy account on water maps
    }
}

// POPULATION LIMIT (ageofai.ini pop_follow_human per difficulty, default 0 = the game limit; the shipped ageofai.ini: 1
// for [ai_easy] - the playtester: the defaults should show the AI at its strongest without cheating). Every minute 0x42F7A5 sets the AI's
// cap (player +0xCCC, read through EEComputerPlayer vf31) to (2.4 x the largest human population + 0.6 x the game
// limit) / 3 (dbcpbehavior records 92/93), times the difficulty's factor (record 98: 70 / 90 / 140%) - so the AI grows
// with the human and doesn't flood him with units; Ignorieren (+0xF02) or game setting 0x9187FC = 4 give it the game
// limit. pop_follow_human=0: the game limit (EEPlayer vf31 0x556EBC, as for a player) for every AI.
internal void __thiscall hook_pop_cap(ee_player *pl) {
    player_update_pop_cap(pl);
    if (!cfg_of(pl)->pop_follow && !is_vanilla(pl)) player_set_pop_cap(pl, game_unit_limit(pl));
}

// THE CAP'S MINUTE WITHOUT THE GAME'S COMPUTER PLAYER (GitHub issue 17: easy AIs stopped at 8 citizens). The cap is
// recomputed in the game's update (0x43F91A: +next_pop_cap, every 60 s), which plays only its first update while it is
// off (eeaimod.c cp_update_own): the cap stayed what the humans had at the start, and a loaded game kept 0 - the
// player's init zeroes it (0x42F1C8) and the first update isn't played again. An AI with its own cap (Ignorieren off:
// classic pacing, easy's default) trained nothing after a load. Checked: Large Islands, 3 easy AIs, saved at 1.6 min
// with 143 each, loaded - 0 each in EE and AoC before. The game's own minute step, from the mod's update.
internal void pop_cap_tick(ee_player *pl, uint32_t now) {
    if (player_get_next_pop_cap(pl) > now + 60000u) player_set_next_pop_cap(pl, 0);   // a time from another game
    if (player_get_next_pop_cap(pl) > now) return;
    hook_pop_cap(pl);
    player_set_next_pop_cap(pl, now + 60000u);
}


// THE CITIZENS COUNTED TWICE AFTER A LOAD (2026-12-26, the player's save zz_temur2: P3 1326 at work of its 709
// citizens, P4 415 of 212, wearing off over many minutes): as a save's game starts every citizen is on the resource
// manager's list of those without work, and its step after the load (0x48C977) puts each that gathers on its resource's
// list too (0x48A4EC only adds; an order, 0x48C81C, takes it off all lists first). workforce() and idle_citizens() count
// the lists. Once a player at the game's first turn: a citizen on a resource's list goes off the list of the workless.
internal void work_lists_once(ee_player *pl) {
#ifdef EE_MOD_NATIVE
    (void)pl;   // OpenEE64: its containers are not written in place (game/world.c)
#else
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    uint8_t *idle = rm ? resource_mgr_list_at(rm, 0) : NULL;
    unsigned f0 = idle ? deque_front(idle) : 0, n = idle ? deque_count(idle) : 0, k = 0;
    for (unsigned j = 0; j < n; j++) {
        void *u = deque_at(idle, f0 + j);
        int on = 0;
        for (int r = 1; r < 7 && !on; r++) {
            uint8_t *q = resource_mgr_list_at(rm, r);
            for (unsigned i = 0, f = deque_front(q), c = deque_count(q); i < c && !on; i++) on = deque_at(q, f + i) == u;
        }
        if (!on) deque_put(idle, f0 + k++, u);
    }
    if (k == n) return;
    deque_cut(idle, k);
    if (g_log) log_locked("# work lists: P%u at %.1f min: %u citizens at work were on the list of the workless too - taken off it, %u left\n",
                          pslot(player_get_index(pl)), game_time() / 60000.0, n - k, k);
#endif
}

// Citizens without useful work: unassigned ones plus those beyond their resource's target.
internal int idle_citizens(ee_player *pl) {
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!rm) return 0;
    int idle = (int)deque_count(resource_mgr_list_at(rm, 0));   // list 0: not assigned to a resource
    for (int t = 2; t < 7; t++) {
        int n = (int)deque_count(resource_mgr_list_at(rm, t)), want = (int)resource_mgr_get_target(rm, t);
        if (n > want) idle += n - want;
    }
    return idle;
}


// Resources the AI must not spend on units: the next epoch's cost (types 2..6 = food..iron), faded in over
// the last g_reserve_window_ms before the AI's scheduled epoch attempt (civ manager +0x58) and held in
// full once the attempt is due. Before that window nothing is held back - early growth matters most.
// COPPER PLAN (ageofai.ini copper_plan, per difficulty - see settings.c): before farms (Farm/Granary come with epoch 2, Copper
// Age) food is a finite stock of berries and game, so the AI aims for the Copper Age: it reserves the full
// remaining cost of getting there (Stone 850 food; Copper 750 food, 400 gold, 400 iron) against military
// spending, and advances as soon as it can pay for the next epoch instead of waiting for its 50-70 minute
// timer. From the Copper Age on the normal timer and the faded-in reserve apply.
// copper_plan=next_epoch (docs/economy.md): the plan without its brake. Against the base game's AI the plan was the most harmful
// feature of the mod (eco_ablate: off alone, cheating hard Continental 0/12 -> 6 won / 4 lost): the 1600 food of both
// epochs held from minute 0 stopped the citizens at min_workforce (40) and left the army nothing at all (0 soldiers
// until minute 22, 9-10 on food against the base AI's 18-29). Now only the next epoch's cost is held, the citizens
// never wait for it: epoch_share (40%) of the income goes into an epoch account until it holds the next epoch's cost,
// the citizens spend the rest (with the full stock to them the Town Center trained as fast as food came in and the
// Stone Age never came: epoch 0 at minute 28), and before farms food gets at least half the workers (up to 18). The
// epoch comes as soon as it is paid (the attempt moved up, the requirements asked early).
// g_min_workforce (top): economy first - below it, citizens ignore the reserve and no early advance
internal int copper_mode(ee_player *pl) {
    return PV(pslot(player_get_index(pl)), g_v_copper, cfg_of(pl)->copper_plan);
}
// EPOCH PACING follow (settings.c): the AI never gets ahead of the highest human epoch and advances as soon as it can
// pay once a human is ahead; meanwhile it prepares (the next epoch's requirements are asked for) but holds no
// resources back for the advance - a human may stay in an epoch for an hour. In every epoch, the copper plan's too.
// Without a human in the game: the timer alone. 1 = the next epoch held now.
internal int follow_held(ee_player *pl) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    // ... and with the mod's own research (research.c, the game's computer player off): the economy first - no epoch
    // is due, none saved for, with fewer citizens than min_workforce (an epoch due at minute 13 held its 1650 food back
    // from the citizens: 12 of them from minute 3 to minute 25, the epoch 21 minutes late all the same)
    if (g_rs_econ_first[pslot(player_get_index(pl))]) return 1;
    if (cfg_of(pl)->pacing != PACE_FOLLOW || !tt || !human_count()) return 0;
    return highest_human_epoch() <= tech_tree_get_epoch(tt);
}
// The game's catch-up (player_epoch_catch_up, settings.c): a human reaching an epoch redraws the attempt of every computer
// player behind it to a few minutes from now. epoch_pacing=timer goes without it - the timer alone counts.
internal void __thiscall hook_epoch_catch_up(ee_player *pl, ee_player *human) {
    if (!is_vanilla(pl) && cfg_of(pl)->pacing == PACE_TIMER) {
        if (g_log) fprintf(g_log, "# epoch plan: P%u at %.1f min: no catch-up (timer)\n",
                           pslot(player_get_index(pl)), game_time() / 60000.0);
        return;
    }
    player_epoch_catch_up(pl, human);
}
// CATCH-UP AFTER AIS ([ai_base] catch_up_ais; the player 2026-10-27: an AI behind another AI never caught up - the
// game calls its catch-up only when a human reaches an epoch, EEPlayer::vf41): every 2 s per AI, another computer
// player that reached a new epoch this AI is behind in gets it the same catch-up (the attempt a few minutes from now:
// 0x431533 takes any player as the one ahead), through hook_epoch_catch_up - none with timer, as for a human.
internal int g_catch_ais = 1, g_v_catch_ais = -1;
#define CATCH_AIS(idx) PV(idx, g_v_catch_ais, g_catch_ais)
internal int8_t g_catch_seen[PLAYER_SLOTS][PLAYER_SLOTS];   // per AI the other players' epochs it has seen (-1 not yet)
internal unsigned g_catch_n[PLAYER_SLOTS];
internal void catch_up_ais(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (!CATCH_AIS(idx) || (last[idx] && now >= last[idx] && now - last[idx] < 2000)) return;
    last[idx] = now ? now : 1;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt) return;
    for (int i = 1; i < nplayers() && i < PLAYER_SLOTS; i++) {
        ee_player *q = player_at(i);
        ee_tech_tree *qt = q && q != pl ? player_get_tech_tree(q) : NULL;
        if (!qt) continue;
        int e = tech_tree_get_epoch(qt), seen = g_catch_seen[idx][i];
        g_catch_seen[idx][i] = (int8_t)e;
        if (seen < 0 || e <= seen || player_is_human(q) || tech_tree_get_epoch(tt) >= e) continue;   // humans: the game's own call
        g_catch_n[idx]++;
        if (g_log) fprintf(g_log, "# epoch plan: P%u at %.1f min: P%d reached epoch %d, this AI at %d - catch-up\n", idx, now / 60000.0, i, e,
                           tech_tree_get_epoch(tt));
        hook_epoch_catch_up(pl, q);
    }
}

internal int workforce(ee_player *pl) {
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    int n = 0;
    for (int t = 0; rm && t < 7; t++) n += (int)deque_count(resource_mgr_list_at(rm, t));
    return n;
}

internal ee_tech_data *epoch_tech(ee_player *pl, int e) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt || e >= epoch_lists() || e > end_epoch()) return NULL;   // AoC: 15 epochs, its Space Age 14
    return tt_epoch_get_tech_data(tech_tree_epoch_rec_at(tt, e));
}
// what epoch e costs it: the price a human pays, with the game variant's factor and shares (until 2026-12-19 the data's
// list price: in a Standard game 750 food were saved for the first epoch's 990, 1000 for a later one's 2640)
internal int epoch_cost(ee_player *pl, int e, int r) {
    int c = epoch_tech(pl, e) ? player_adjust_cost(pl, epoch_price(player_get_tech_tree(pl), e, r)) : 0;
    return c > 0 ? c : 0;
}
internal int current_epoch(ee_player *pl) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    return tt ? tech_tree_get_epoch(tt) : 0;
}

// EPOCH REQUIREMENTS: an epoch also needs a number of new things of the current epoch (epoch record tt+8+e*0x54:
// +0x40 needed, +0x48 done - 0x5BD681; counted by EETechTree::vf4 0x5BC4B6 for techs with data +0x7D set): a unit
// type or building trained / built for the first time (data +0x7C set, type +0x6C; not Town Center, Capitol,
// Settlement, Granary) or a tech. AttemptEpochAdvance (0x46C966) asks for the missing ones (0x4860D6 thiscall(cm+0x40,
// count): buildings through the build manager 0x46802D, units through the unit manager 0x48FB70, techs 0x485F57) -
// only at the attempt, once the AI can already pay, and only while the attention pass has switched on cm+0x7A.
// Two fixes (no switch since 2026-11-27; it was [ai_base] early_requirements):
// - our budget refused those units (the military account is nearly empty before farms): a requested unit type
//   that would count for the next epoch is paid from the stock above the reserve like a priority request
//   (requirement_unit, in hook_train_units). In the suites an AI that could pay waited 4 minutes on average for
//   its Copper Age, some 10+ (0 of 2 for 7 minutes).
// - like a player, the AI asks early: before farms as soon as the epoch is reached, later within 10 minutes of the
//   planned attempt; again after 3 minutes without progress.
internal int requirements_missing(ee_player *pl) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt) return 0;
    int next = tech_tree_get_epoch(tt) + 1;
    if (next >= epoch_lists() || next > end_epoch()) return 0;
    ee_tt_epoch *rec = tech_tree_epoch_rec_at(tt, next);
    return tt_epoch_get_needed(rec) - tt_epoch_get_done(rec);
}
// unit type whose first training counts for the next epoch (its tech: object data 0x9418A0[type] +0x4E0)
internal int requirement_unit(ee_player *pl, int type) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_unit_type *od = type_data(type);
    if (!tt || !od || requirements_missing(pl) < 1) return 0;
    ee_tech *t = tech_tree_lookup(tt, unit_type_get_tech(od));
    ee_tech_data *d = t ? tech_get_data(t) : NULL;
    return d && !tech_get_researched(t) && tech_data_get_counts(d);
}
// Decoration (the editor's "x ..." objects: statues, houses, flags, ruins - name at object data +0x1C) counts as
// an epoch requirement too. When nothing else can be made right now (0x485C8F), the request falls back to every
// candidate and picks a statue (types 400, 402 in the suites), which the AI can never place: the build fix drops it
// after 3 failures, the request stays pending, and the epoch waits until something else happens to count. Their
// techs lose the "counts" flag (data +0x7D) - with no candidate left the request credits the requirement itself
// (0x4860D6's own fallback). Once per AI and game.
internal void *g_deco_done[PLAYER_SLOTS];   // the tech tree fixed (a new game's can reuse the address: econ_new_game)
internal void decoration_fix(ee_player *pl, unsigned ai) {
    void **done = g_deco_done;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt || done[ai] == tt) return;
    done[ai] = tt;
    int n = 0;
    for (int type = 0; type < 0x300; type++) {   // the table's size, as the game checks it (0x4B..: < 0x300)
        ee_unit_type *od = type_data(type);
        const char *name = od ? unit_type_get_name(od) : NULL;
        if (!name || name[0] != 'x' || name[1] != ' ') continue;
        ee_tech *t = tech_tree_lookup(tt, unit_type_get_tech(od));
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        if (d && tech_data_get_counts(d)) { tech_data_set_counts(d, 0); n++; }
    }
    if (g_log) fprintf(g_log, "# epoch plan: P%u: %d decoration objects no longer count as epoch requirements\n", ai, n);
}

// the epoch-requirement request out (cm+0x76) since: renewed by early_requirements (3 minutes without progress) or
// else re-armed by econ_tick after 5 minutes - one timer, so the two never renew the same request twice
internal uint32_t g_epoch_req_t[PLAYER_SLOTS];
internal void early_requirements(ee_player *pl, unsigned ai, uint32_t now, int prefarm) {
    static uint32_t asked[PLAYER_SLOTS];
    decoration_fix(pl, ai);
    static int asked_missing[PLAYER_SLOTS];
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!cm || !tt || !civ_mgr_get_research_mgr(cm)) return;
    int missing = requirements_missing(pl);
    if (missing < 1) { asked[ai] = 0; return; }
    if (civ_mgr_get_request_out(cm)) {   // a request is out: renew it after 3 minutes without progress
        if (asked[ai] && now >= asked[ai] && now - asked[ai] < 180000) return;
        if (asked[ai] && missing < asked_missing[ai]) { asked[ai] = g_epoch_req_t[ai] = now ? now : 1; asked_missing[ai] = missing; return; }
    }
    if (!prefarm && (int)(civ_mgr_get_timer(cm, 0) - now) > 10 * 60000) return;
    research_mgr_request_requirements(civ_mgr_get_research_mgr(cm), missing);
    civ_mgr_set_request_out(cm, 1);
    asked[ai] = g_epoch_req_t[ai] = now ? now : 1;
    asked_missing[ai] = missing;
    if (g_log) fprintf(g_log, "# epoch plan: P%u at %.1f min asks for %d new things for epoch %d\n", ai, now / 60000.0,
                       missing, tech_tree_get_epoch(tt) + 1);
}

// Per AI tick (from hook_rm_update): pull the epoch attempt forward in the pre-farm epochs once affordable.
internal int unit_cost(ee_player *pl, int type, int r);   // below
// the stock pays one of type: a foundation laid out (0x62EF8A) and the build manager's placement take the cost
// whatever the stock holds, and with a stock below zero the game queues no unit and no research (0x556FAA: cost <=
// stock of every resource) - the mod's own granary spot and its fields laid out again took the wood to -55..-130
// (34 of 55 overdrafts in 24 games, 60 min, Continental; 81 of 2700 player-minutes with the wood below zero, one AI
// for 8 minutes under siege with no wood cutter out)
internal int can_pay(ee_player *pl, int type) {
    for (int r = 2; r < 7; r++) if (unit_cost(pl, type, r) > player_get_stock(pl, r)) return 0;
    return 1;
}
internal void retry_dropped(ee_player *pl, unsigned idx, uint32_t now) {
    if (now < 30000) { memset(g_retry[idx], 0, sizeof g_retry[idx]); return; }   // new game
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!bm || !um) return;
    for (int k = 0; k < 16; k++) {
        int type = g_retry[idx][k].type;
        if (!type || now < g_retry[idx][k].next) continue;
        type = upgraded_type(pl, type);
        uint8_t *dq = unit_mgr_type_list(um, type);
        if (dq && deque_count(dq) > 0) { g_retry[idx][k].type = 0; continue; }   // it has one now
        int pay = 1;
        for (int r = 2; r < 7; r++) if (unit_cost(pl, type, r) > player_get_stock(pl, r)) pay = 0;
        if (!pay || prio_refuses(pl, type)) { g_retry[idx][k].next = now + 30000; continue; }
        char ok = lay_queued(bm, type, 0, 0);
        int give_up = !ok && ++g_retry[idx][k].tries >= 5;
        if (g_log) fprintf(g_log, "# place: P%u at %.1f min: dropped type %d tried again - %s\n", idx, now / 60000.0, type,
                           ok ? "placed" : give_up ? "failed, given up" : "failed");
        if (ok || give_up) g_retry[idx][k].type = 0;
        else g_retry[idx][k].next = now + 120000;
    }
}
internal uint32_t g_last_attack_time[PLAYER_SLOTS];   // +0xED8 at the last look (cover.c fall_back and mass.c move it on, not a launch)
// a vanilla player (game/players.c is_vanilla): econ_tick's log lines only - spending, gathering, the game's attack times
internal void econ_vanilla_log(ee_player *pl, uint32_t now) {
    unsigned ai = pslot(player_get_index(pl));
    spend_log(ai, now);
    gather_log(pl, ai, now);
    uint32_t t_attack = player_get_next_attack(pl);
    if (t_attack != g_last_attack_time[ai]) {
        if (g_last_attack_time[ai] && g_log)
            fprintf(g_log, "# attack: P%u at %.1f min, next at %.1f min\n", ai, now / 60000.0, t_attack / 60000.0);
        g_last_attack_time[ai] = t_attack;
    }
}
internal void econ_tick(ee_player *pl, uint32_t now) {
    const struct ai_cfg *c = cfg_of(pl);
    // attack log: the next-attack time (+0xED8) is redrawn whenever an attack starts
    unsigned ai = pslot(player_get_index(pl));
    spend_log(ai, now);
    gather_log(pl, ai, now);
    place_log(ai, now);
    census_log(ai, now);
    cz_own(pl, ai, now);   // citizens.c OWN CITIZENS
    tb_layout(pl, ai, now);
    retry_dropped(pl, ai, now);
    prod_sync(pl, ai, now);
    catch_up_ais(pl, ai, now);
    gather_research(pl, ai, now);
    upgrades_retry(pl, ai, now);
    citizens_home(pl, ai, now);
    attention_note(pl, ai, now);
    defence_tick(pl, ai, now);
    counter_siege(pl, ai, now);
    anti_air(pl, ai, now);
    tech_log_tick(pl, ai, now);
    home_guard(pl, ai, now);
    muster(pl, ai, now);
    {   // the base the AI plans around (build manager +0x12C/+0x130): log when it moves (a lost base, a new one?)
        static int bx[PLAYER_SLOTS] = { [0 ... PLAYER_SLOTS - 1] = -10000 }, by[PLAYER_SLOTS];
        void *cm = player_get_civ_mgr(pl);
        ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
        int x = bm ? build_mgr_get_base_x(bm) : -10000, y = bm ? build_mgr_get_base_y(bm) : -10000;
        if (bm && (x != bx[ai] || y != by[ai])) {
            if (g_log) fprintf(g_log, "# base: P%u at %.1f min: %d,%d -> %d,%d\n", ai, now / 60000.0, bx[ai], by[ai], x, y);
            bx[ai] = x;
            by[ai] = y;
        }
    }
    chat_tick(pl, ai, now);
    diplo_tick(pl, ai, now);
    rates_update(pl, ai, now);
    uint32_t t_attack = player_get_next_attack(pl);
    if (t_attack != g_last_attack_time[ai]) {
        if (g_last_attack_time[ai] && g_log)
            fprintf(g_log, "# attack: P%u at %.1f min, next at %.1f min\n", ai, now / 60000.0, t_attack / 60000.0);
        if (g_last_attack_time[ai]) persona_attack_launched(ai);
        if (g_last_attack_time[ai])
            ai_say(pl, CHAT_ATTACK, "[ai] attack launched, next one in %.0f min", ((float)t_attack - (float)now) / 60000.0f);
        g_last_attack_time[ai] = t_attack;
    }
    int ep = current_epoch(pl);
    early_tick(pl, ai, now);   // early.c: towers, the bait, the first army
    prio_wants_tick(pl, ai, now);   // priority.c: what its personality's list wants
    food_log(pl, ai, now);   // food.c
    mine_drops(pl, ai, now);   // mines.c
    wood_drops(pl, ai, now);
    mines_log(pl, ai, now);
    early_requirements(pl, ai, now, copper_mode(pl) && ep < FARM_EPOCH);
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    // epoch_pacing=follow, no human ahead: the attempt kept a minute off (as the game's own wait does) - the
    // requirements are asked for meanwhile (early_requirements: within 10 minutes of it), the cost isn't held
    static int8_t held_at[PLAYER_SLOTS];   // the epoch follow held at (logged once), -1 none
    int held = follow_held(pl);
    if (c->pacing == PACE_FOLLOW && held != (held_at[ai] == ep) && g_log)
        fprintf(g_log, "# epoch plan: P%u at %.1f min, epoch %d: %s (follow, the humans' highest %d of %d humans)\n", ai,
                now / 60000.0, ep, held ? "held" : "free to advance", highest_human_epoch(), human_count());
    held_at[ai] = held ? (int8_t)ep : -1;
    if (held) {
        // the timer read by index (timer 0): OpenEE64 keeps it as an unsigned long, which a uint32_t* can't point at
        if (cm && civ_mgr_get_timers(cm, 0) < now + 60000) civ_mgr_set_timers(cm, 0, now + 60000);
        return;
    }
    // pull the attempt forward: before farms with the copper plan, in every epoch with epoch_pacing=rush, and with
    // follow once a human is ahead
    if (!(copper_mode(pl) && ep < FARM_EPOCH) && c->pacing != PACE_RUSH && !(c->pacing == PACE_FOLLOW && human_count())) return;
    // AttemptEpochAdvance (0x46C966) asks the research manager once for the techs the next epoch requires
    // (record +0x40 needed, +0x48 done) and then waits while cm+0x76 is set; re-arm it after 5 minutes.
    uint32_t *pending_since = g_epoch_req_t;   // shared with early_requirements' renewal
    unsigned pi = pslot(player_get_index(pl));
    if (cm && civ_mgr_get_request_out(cm)) {
        if (!pending_since[pi] || now < pending_since[pi]) pending_since[pi] = now ? now : 1;
        else if (now - pending_since[pi] > 5 * 60000) {
            civ_mgr_set_request_out(cm, 0);
            pending_since[pi] = 0;
            if (g_log) fprintf(g_log, "# copper plan: P%u epoch requirement still pending after 5 min, re-requesting\n", pi);
        }
    } else pending_since[pi] = 0;
    if (!cm || !epoch_tech(pl, ep + 1)) return;
    for (int r = 2; r < 7; r++)
        if (player_get_stock(pl, r) < epoch_cost(pl, ep + 1, r)) return;
    uint32_t t_epoch = civ_mgr_get_timers(cm, 0);
    if (t_epoch > now + 5000) {
        if (g_log) fprintf(g_log, "# epoch plan: P%d can pay epoch %d at %.1f min, attempt moved up from %.1f min\n",
                           player_get_index(pl), ep + 1, now / 60000.0, t_epoch / 60000.0);
        civ_mgr_set_timers(cm, 0, now);
    }
    // diagnostic: while it can pay but hasn't advanced, every 30 s - requirement techs needed/done (epoch record
    // +0x40/+0x48), requirement request pending (cm+0x76), epoch research scheduled (cm+0x78), attention cm+0x7A
    static uint32_t last_wait[PLAYER_SLOTS];
    if (g_log && (now < last_wait[pi] || now - last_wait[pi] >= 30000)) {
        last_wait[pi] = now;
        ee_tech_tree *tt = player_get_tech_tree(pl);
        ee_tt_epoch *rec = tech_tree_epoch_rec_at(tt, ep + 1);
        fprintf(g_log, "# epoch wait: P%u at %.1f min, epoch %d: requirements %d/%d, pending %d, scheduled %d, attention %d;",
                pi, now / 60000.0, ep + 1, tt_epoch_get_done(rec), tt_epoch_get_needed(rec), civ_mgr_get_request_out(cm), civ_mgr_get_unknown_78(cm), civ_mgr_get_att_epoch_techs(cm));
        // the research manager's list of this epoch: tech id (* researched) building +0x6C, cost food..iron
        ee_research_mgr *rs = civ_mgr_get_research_mgr(cm);
        int ne = rs ? research_mgr_epoch_count(rs, ep) : 0;   // by index: OpenEE64 keeps the list as longs
        for (int q = 0; ne < 100 && q < ne; q++) {
            int id = research_mgr_epoch_id(rs, ep, q);
            ee_tech *t = tech_tree_lookup(tt, id);
            ee_tech_data *d = t ? tech_get_data(t) : NULL;
            if (d) fprintf(g_log, " %d%s@%d(%d/%d/%d/%d/%d)", id, tech_get_researched(t) ? "*" : "",
                           tech_data_get_unit_type(d), tech_data_get_cost(d, 2), tech_data_get_cost(d, 3),
                           tech_data_get_cost(d, 4), tech_data_get_cost(d, 5), tech_data_get_cost(d, 6));
        }
        fputc('\n', g_log);
    }
}

// The pre-farm food budget is what the map offers: wild food (forage sites) the AI has explored within safe
// reach of its base (g_site_max_dist), like a player counting the berry patches around his town. Only part
// of it will actually be gathered (competition, losses), hence g_wild_share. The animals to hunt there too (a
// planetfall start's planets have more herds than bushes, 2026-12-06), not the fierce ones: a look every 2 s at most
internal float g_wild_share = 0.6f;   // ageofai.ini [budget] wild_food_share
internal struct { uint32_t t; int food; } g_wild_herds[PLAYER_SLOTS];
internal int wild_herds(ee_player *pl, int bx, int by) {
    unsigned idx = pslot(player_get_index(pl));
    uint32_t now = game_time();
    if (g_wild_herds[idx].t && now >= g_wild_herds[idx].t && now - g_wild_herds[idx].t < 2000) return g_wild_herds[idx].food;
    int total = 0, lim = g_site_max_dist * g_site_max_dist;
    for (struct grid_it it = grid_it_box(bx, by, g_site_max_dist, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (unit_type_get_resource_type(it.td) != 2 || !unit_moves(u) || unit_owner_index(u) > 0 || food_fierce(unit_type_get_id(it.td)) ||
            !unit_on_map(u) || unit_get_amount(u) <= 0 || ivec2_dist2(unit_get_tile(u), iv2(bx, by)) >= lim || !explored_by(u, pl)) continue;
        total += unit_get_amount(u);
    }
    g_wild_herds[idx].t = now ? now : 1; g_wild_herds[idx].food = total;
    return total;
}
internal int wild_food(ee_player *pl) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!bm) return 0;
    int bx = build_mgr_get_base_x(bm), by = build_mgr_get_base_y(bm);
    if (bx == -10000) return 0;
    int lim = g_site_max_dist * g_site_max_dist, total = 0;
    ee_zone **zb = player_get_zones_begin(pl); ee_zone **ze = player_get_zones_end(pl);
    for (int z = 0; zb && zb + z < ze; z++) {
        ee_unit *s = zb[z] ? zone_site(zb[z], 2) : NULL;
        if (!s || unit_type_id(s) != UT(RES_FORAGE_BUSH)) continue;
        if (ivec2_dist2(unit_get_tile(s), iv2(bx, by)) >= lim) continue;
        if (!explored_by(s, pl)) continue;
        total += unit_get_amount(s);
    }
    return total + wild_herds(pl, bx, by);
}

// Worker targets (after ComputeTargets), pre-farm epochs only: the original targets follow each resource's
// share of outstanding demand - which our budget inflates for food (blocked military requests stay on the
// books), so workers piled onto food while stone/gold starved and the epoch requirement techs never got
// paid. Redistribute the same number of workers by actual shortfall: food only up to the epoch reserve,
// others by demand beyond stock, stone/gold/iron at least what the Copper Age still costs.
// LATE WOOD ([ai_base] late_targets, bits, default 3): from the Copper Age on the game's targets stand - except wood. Its
// food demand never falls below ~75000 (every game, from minute 0), so food takes the lion's share and wood got 1-3
// workers: 92 wood, no barracks, tank factory, airport or anti-air rebuilt, only wolves from the Town Center; and the
// rebalance (below) moved surplus workers only to mines - 38 of Livia's on gold with a target of 0, 5587 gold.
// Bit 1: wood gets at least the workers that close its gap within about 2 minutes - the game's wood demand (what it
// wants built and trained: buildings, fields, ships and other wood units on water maps) beyond the stock, counted up
// to 2000 (refused requests stay on the books), at the measured rate per worker; 2..40% of the workers, changed in
// steps of 2+; with no gap no more than 2 - wood only pays when it's needed, a pile of it buys nothing. Taken from the
// largest other targets. Bit 2: the rebalance moves surplus gatherers to wood too. Late-start A/B, Continental and
// Mediterranean (water) x 6 seeds, off / a fifth of the workers under 400 wood / by need: military buildings and
// docks per AI 6.0/5.2/7.7 and 4.0/3.5/6.8, the largest wood stock 589/1475/1138 and 475/2214/610 (the fixed fifth
// piled wood up on water without building more), survival within the noise. (Tried first and dropped: food capped at
// its fields + 2, the rest by shortfall - late-start A/B, 3 maps x 4 seeds: alive 86% vs 98%, 15 workers fewer at
// the end; a late start has no fields yet, its food is hunted, gathered and fished.)
// Bit 4: the overflow to the metals. The game wants ~200 farmers for 64 fields; the leftover pass puts the rest on
// any free mine or on wood - 73 woodcutters (target 2) and 5475 wood, 3426 gold, 16000 food while the army failed
// for gold and iron. With 8+ fields and 2000 food beyond its reserve, food's target drops to its fields + 2 and the
// rest goes to stone/gold/iron by their demand; with a wood pile of 1000+ beyond its need, the metals' targets also
// grow by the woodcutters beyond target + 5 (farms full, food short all the same). The rebalance moves them.
// antiair save, 55 min (3 / 7): Brann's wood 5475 -> 860, soldiers 48 -> 69, army orders failed for gold/iron
// 688/563 -> 343/372, the idle player beaten at 52.6 min; late-start A/B, 3 maps x 6 seeds, 50 min: alive 77% vs
// 78%. Without the food condition: alive 68% vs 78% (late starts live on hunted food).
// Bit 8: the food pile. A farmer brings ~17 food a minute, a miner 4-6 gold or iron, and the units of the late ages
// cost about half food, half metal - 70 farmers against 108 miners: 10944 food, 16000 in the army's food account,
// while 1491 orders failed for gold and 1282 for iron in 5 minutes (Empire Earth has no market). While 4000+ food lie
// beyond the epoch reserve, the food target's ceiling drops by 2 every 10 s (to 6 at least; fields stand idle) and the
// farmers go to the metals; under 2000 it rises again (6 every 10 s; under 500 at once), up to the fields + 2, down
// to half the fields. Not in the default (7): antiair save at 55 min 100 soldiers vs 70, but late-start A/B, 3
// maps x 6 seeds, 50 min: alive 70% vs 75% (with the cut to 6 farmers also 70%) - idle fields cost income the AI
// misses when citizens or the epoch need food. The fields pass sends no farmers beyond food's target.
internal int rm_count(ee_resource_mgr *rm, int t);                 // below: citizens on resource t
internal int unit_cost(ee_player *pl, int type, int r);       // below
internal int g_late_targets = 7;
internal int g_wood_want[PLAYER_SLOTS];   // bit 1: the last wood target (steps of 2+)
internal int g_food_cap[PLAYER_SLOTS];          // bit 8: the food target's ceiling now (0 = not set)
internal uint32_t g_food_cap_t[PLAYER_SLOTS];   // its last step
// n more workers for stone, gold and iron: by their demand beyond stock (up to 3000 each, +100 so each gets some), the
// rounding rest to gold and iron
internal void to_metals(uint32_t *target, const int *demand, const int *stock, int n) {
    float lw[7] = { 0 }, ws = 0;
    int given = 0;
    if (n <= 0) return;
    for (int r = 4; r < 7; r++) {
        int d = demand[r] - stock[r];
        lw[r] = (float)(d < 0 ? 0 : d > 3000 ? 3000 : d) + 100.0f;
        ws += lw[r];
    }
    for (int r = 4; r < 7; r++) {
        int t = (int)((float)n * lw[r] / ws);
        target[r] += (uint32_t)t;
        given += t;
    }
    for (int r = 5; given < n; r = r == 6 ? 5 : r + 1) { target[r]++; given++; }
}
// Bit 16: METAL PULL. The game splits the workers by its demand, and its food demand is always ~77000 (phantom):
// gold (1000-5000) and iron (2000-5800) got 1-6% of them - P3 with 69 farmers, 15 on gold and 10 on iron at
// minute 29, P2 with 24/22/1+6+1 for 24 minutes; every late unit costs half gold or iron, so 10-20 soldiers each.
// Every 10 s: when the army's orders failed for stone/gold/iron (5+, more than twice those for food) and the food
// stock is above its reserve, 2 more of the food target go to the metals (by their demand); when food fails more,
// or the food stock falls under the reserve + 200, 4 come back. At most 60% of the food target, and not more while
// the mines can't take those already sent (metal workers 6+ under their targets).
internal int g_pull[PLAYER_SLOTS];
internal uint32_t g_pull_t[PLAYER_SLOTS];
internal unsigned g_pull_seen[PLAYER_SLOTS][7];
internal unsigned mil_short(unsigned idx, int r);   // below: the army's orders refused for resource r (counter)
// The game's own placement - its build manager's call (0x468629), where hook_place is patched in; the mod's code calls
// hook_place itself. With the game's computer player off (aoai_enabled = 1) it places nothing: its one update, the first,
// kept for the setups the mod reads, placed the first entry of its build list all the same - a Barracks with every
// AI (the player 2026-11-14, at his first look at the clean slate: "the ai's all build a single barracks at the
// start ... where does that come from?" - "yes, close that leak now"). Told as placed: the entry leaves its queue.
internal char __thiscall hook_place(ee_build_mgr *bm, int type, int x, int y);
internal char __thiscall hook_place_game(ee_build_mgr *bm, int type, int x, int y) {
    ee_player *owner = build_mgr_get_player(bm);
    unsigned idx = owner ? pslot(player_get_index(owner)) : 0;
    if (owner && !is_vanilla(owner) && !GAME_AI(idx)) {
        if (g_log) fprintf(g_log, "# game ai: P%u at %.1f min: the game's build list wants type %d placed - refused, its computer player is off for it\n", idx, game_time() / 60000.0, type);
        return 1;
    }
    return hook_place(bm, type, x, y);
}
internal void budget_reserve(ee_player *pl, int reserve[7]);
internal void special_reserve(ee_player *pl, int reserve[7]);   // below: SPECIAL ORDERS
internal void navy_mines(ee_player *pl, unsigned idx, ee_resource_mgr *rm, uint32_t *target, const int *stock, const int *reserve, const int *demand);
// RECOVERY (no switch since 2026-11-27, it was [ai_base] recover_economy; the player 2026-10-27 on the save "standing army": P7 with 2-3
// citizens, 17 food and 16 finished fields without a farmer, its Town Centers idle for food; the food the player gave
// it went to soldiers it can't use, no citizen came of it): after the Copper Age the economy had no floor - the
// game's targets put 2 of 11 workers on food (the field pass sends farmers only up to that target), the army account
// kept its share of every income and the soldiers spent it. While its workforce is under min_workforce (40) after the
// Copper Age: two thirds of its workers on food, its citizens may spend the whole stock (the reserve and the army's
// account too), and no soldiers are trained unless enemy soldiers are in its base - once it had min_workforce + 5
// (a start in a late epoch with 5 citizens is no collapse) or from minute 30. "# recovery:" when it starts and ends.
internal uint8_t g_recovering[PLAYER_SLOTS], g_had_economy[PLAYER_SLOTS];
internal int base_threatened(unsigned idx);   // diplo.c
internal int recovering(ee_player *pl) {
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    if (!pl || is_vanilla(pl) || current_epoch(pl) < FARM_EPOCH) return 0;
    int wf = workforce(pl), on = g_recovering[idx] ? wf < g_min_workforce + 5 : wf < g_min_workforce;   // 5 of slack: no flicker
    if (wf >= g_min_workforce + 5) g_had_economy[idx] = 1;
    if (!g_had_economy[idx] && game_time() < 1800000) on = 0;   // a start in a late epoch is no collapse: a lost economy, or from minute 30
    if (on != g_recovering[idx]) {
        g_recovering[idx] = (uint8_t)on;
        if (g_log) fprintf(g_log, "# recovery: P%u at %.1f min: %s (workforce %d, min_workforce %d)\n", idx, game_time() / 60000.0,
                           on ? "the economy first" : "over", wf, g_min_workforce);
    }
    return on;
}
internal void econ_targets(ee_resource_mgr *rm) {
    ee_player *pl = resource_mgr_player(rm);
    if (!pl || !copper_mode(pl)) return;
    int late = current_epoch(pl) >= FARM_EPOCH;
    int lt = PV(player_get_index(pl), g_v_late, g_late_targets);
    if (late && !(lt & 1)) return;
    // the stock, the demand and the targets copied in by index (OpenEE64 keeps them as longs, which an int* can't walk
    // there): nothing this pass calls reads or writes them in the game, so the targets go back at each return that
    // follows a change (TARGETS STORED)
    int stock[7], demand[7];
    uint32_t target[7];
    for (int r = 0; r < 7; r++) {
        stock[r] = player_get_stock(pl, r);
        demand[r] = resource_mgr_get_demand(rm, r);
        target[r] = resource_mgr_get_target(rm, r);
    }
    int reserve[7];
    budget_reserve(pl, reserve);
    special_reserve(pl, reserve);   // gathered for too
    int total = 0, need[7] = { 0 }, sum = 0;
    for (int r = 2; r < 7; r++) total += (int)target[r];
    unsigned idx = pslot(player_get_index(pl));
    if (late && recovering(pl)) {   // RECOVERY: two thirds on food, the fields filled
        int want = total * 2 / 3;
        while ((int)target[2] < want) {
            int from = -1;
            for (int r = 3; r < 7; r++) if ((int)target[r] > 1 && (from < 0 || target[r] > target[from])) from = r;
            if (from < 0) break;
            target[from]--;
            target[2]++;
        }
        for (int r = 0; r < 7; r++) resource_mgr_set_target(rm, r, target[r]);   // TARGETS STORED
        return;
    }
    if (late) {
        if (total < 6) return;
        // the game's wood demand, or the wood of the next 3 queued buildings up to its epoch if more: a building it
        // can't pay for is no demand at all (the queue's "can build", 0x555710, tests the cost too) - the airport
        // (425 wood) and tank factory waited with 115 wood in stock and a demand of 55, so no AA tank either
        void *cm = resource_mgr_get_owner(rm);
        ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
        int queued = 0, nq = 0;
        for (int e = 0; bm && e <= current_epoch(pl) && e < epoch_lists() && nq < 3; e++)
            for (unsigned i = 0; nq < 3; i++) {
                int ent_v[3], *ent = build_queue_entry(build_mgr_queue_at(bm, e), i, ent_v);   // by its own type
                if (!ent) break;
                int c = unit_cost(pl, ent[0], 3);
                if (c > 0) { queued += c; nq++; }
            }
        int wood_need = (demand[3] > queued ? demand[3] : queued) - stock[3];   // filled within about 2 minutes
        wood_need = wood_need < 0 ? 0 : wood_need > 2000 ? 2000 : wood_need;
        float pw = g_rate[idx].per_worker[3];
        int want = (int)((float)wood_need / (2.0f * (pw > 2.0f ? pw : 2.0f)) + 0.99f), most = total * 2 / 5;
        want = want < 2 ? 2 : want > most ? most : want;
        if (abs(want - g_wood_want[idx]) < 2 && g_wood_want[idx]) want = g_wood_want[idx];   // steps of 2+
        g_wood_want[idx] = want;
        while ((int)target[3] < want) {
            int from = -1;
            for (int r = 2; r < 7; r++)
                if (r != 3 && (int)target[r] > 2 && (from < 0 || target[r] > target[from])) from = r;
            if (from < 0) break;
            target[from]--;
            target[3]++;
        }
        void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
        uint8_t *fq = type_list(um, UT(B_FARM));
        int fields = fq ? deque_count(fq) : 0;
        if (lt & 4) {   // the overflow to the metals (see LATE WOOD, bit 4)
            int cap = fields + 2;
            if (fields >= 8 && (int)target[2] > cap && stock[2] >= reserve[2] + 2000) {   // food to spare
                to_metals(target, demand, stock, (int)target[2] - cap);
                target[2] = (uint32_t)cap;
            }
            // the farms full and food short all the same (Livia: 84 farmers, 122 food): the overflow still lands on
            // wood (118 woodcutters, target 2, 6855 wood). A wood pile of 1000+ beyond its need: the metals' targets
            // grow by the woodcutters beyond target + 5, and the rebalance moves them
            int pile = stock[3] - (demand[3] > queued ? demand[3] : queued), extra = rm_count(rm, 3) - (int)target[3] - 5;
            if (pile > 1000 && extra > 0) to_metals(target, demand, stock, extra);
        }
        if (lt & 8) {   // the food pile: farmers to the metals while 4000+ food lie beyond the reserve
            uint32_t now = game_time();
            if (now < g_food_cap_t[idx]) g_food_cap[idx] = 0;   // a new game
            int spare = stock[2] - reserve[2], cap = g_food_cap[idx] ? g_food_cap[idx] : (int)target[2];
            int top = fields + 2 > 6 ? fields + 2 : 6;
            // down slowly (2 every 10 s), up fast (6; under 500 all fields at once): with 2 both ways 69 farmers went
            // down to 19, and coming back as slowly the stock fell from 6000 to 18
            if (now < g_food_cap_t[idx] || now - g_food_cap_t[idx] >= 10000) {
                g_food_cap_t[idx] = now ? now : 1;
                cap += spare > 4000 ? -2 : spare < 2000 ? 6 : 0;
            }
            if (spare < 500) cap = top;
            int low = fields / 2 > 6 ? fields / 2 : 6;   // at most half the fields idle
            cap = cap < low ? low : cap > top ? top : cap;
            g_food_cap[idx] = cap;
            if ((int)target[2] > cap) {
                to_metals(target, demand, stock, (int)target[2] - cap);
                target[2] = (uint32_t)cap;
            }
        }
        if (lt & 16) {   // the metal pull
            uint32_t now = game_time();
            if (now < g_pull_t[idx]) { g_pull[idx] = 0; memset(g_pull_seen[idx], 0, sizeof g_pull_seen[idx]); }   // new game
            if (!g_pull_t[idx] || now < g_pull_t[idx] || now - g_pull_t[idx] >= 10000) {
                g_pull_t[idx] = now ? now : 1;
                unsigned d[7] = { 0 };
                for (int r = 2; r < 7; r++) {   // refusals since the last look (the counter restarts with the army log)
                    unsigned c = mil_short(idx, r);
                    d[r] = c >= g_pull_seen[idx][r] ? c - g_pull_seen[idx][r] : c;
                    g_pull_seen[idx][r] = c;
                }
                unsigned metal = d[4] + d[5] + d[6];
                int spare = stock[2] - reserve[2];
                int unplaced = rm_count(rm, 4) + rm_count(rm, 5) + rm_count(rm, 6) < (int)(target[4] + target[5] + target[6]) - 6;
                if (d[2] > metal || spare < 200) g_pull[idx] -= 4;
                else if (metal >= 5 && metal > 2 * d[2] && spare > 300 && !unplaced) g_pull[idx] += 2;
            }
            int pull_most = (int)target[2] * 3 / 5;
            g_pull[idx] = g_pull[idx] < 0 ? 0 : g_pull[idx] > pull_most ? pull_most : g_pull[idx];
            if (g_pull[idx] > 0) {
                to_metals(target, demand, stock, g_pull[idx]);
                target[2] -= (uint32_t)g_pull[idx];
            }
        }
        navy_mines(pl, idx, rm, target, stock, reserve, demand);   // navy.c: the mines on a water map (the navy's and all reachable)
        // enclose (defence.c): the ring's open walls and its repairs are no demand of the game's - stone workers that pay
        // for them within about 3 minutes (at most a fifth of the workers), from the largest other targets
        int ring = encl_stone(pl) + 100 - stock[4];
        if (ring > 0) {
            float ps = g_rate[idx].per_worker[4];
            int stone_want = (int)((float)ring / (3.0f * (ps > 2.0f ? ps : 2.0f)) + 0.99f), stone_most = total / 5;
            stone_want = stone_want > stone_most ? stone_most : stone_want;
            while ((int)target[4] < stone_want) {
                int from = -1;
                for (int r = 2; r < 7; r++)
                    if (r != 4 && (int)target[r] > 2 && (from < 0 || target[r] > target[from])) from = r;
                if (from < 0) break;
                target[from]--;
                target[4]++;
            }
        }
        for (int r = 0; r < 7; r++) resource_mgr_set_target(rm, r, target[r]);   // TARGETS STORED
        return;
    }
    need[2] = reserve[2] + 300 - stock[2];
    for (int r = 3; r < 7; r++) {
        int d = demand[r];
        // stone/gold/iron: the military's demand only up to mineral_worker_margin beyond the reserve (a human game: 12-19 citizens
        // on iron with 1000 in stock and 400 needed, while the Stone Age waited 15 minutes for food)
        if (r >= 4 && g_mineral_margin >= 0 && d > reserve[r] + g_mineral_margin) d = reserve[r] + g_mineral_margin;
        need[r] = d - stock[r];
        if (r >= 4 && reserve[r] - stock[r] > need[r]) need[r] = reserve[r] - stock[r];
    }
    need[4] += early_tower_stone(pl);   // early.c: the stone of the town's first towers
    food_plan_needs(pl, rm, need, stock, reserve);   // food.c (food_plan PLAN): the citizens' food, the real wood need
    // reserve plan: by worker-minutes (shortfall / measured rate per worker), so all arrive at about the same time
    float w[7] = { 0 }, wsum = 0;
    for (int r = 2; r < 7; r++) {
        if (need[r] < 0) need[r] = 0;
        sum += need[r];
        float pw = g_rate[idx].per_worker[r];
        w[r] = (float)need[r] / (pw > 1.0f ? pw : 1.0f);
        wsum += w[r];
    }
    if (sum <= 0 || wsum <= 0 || total < 6) return;
    int floor_[7] = { 0, 0, 2, 2, 0, 0, 0 };   // keep a few on food (growth) and wood (building)
    int rest = total - 4, given = 0;
    for (int r = 2; r < 7; r++) {
        int t = floor_[r] + (int)((float)rest * w[r] / wsum);
        target[r] = (uint32_t)t;
        given += t;
    }
    for (int r = 2; given < total; r = r == 6 ? 2 : r + 1)   // rounding leftovers to the largest needs
        if (need[r] > 0) { target[r]++; given++; }
    if (copper_mode(pl) == 2) {   // the citizens' own food: half the workers on food, up to 18 (the base AI: 18-29)
        int fl = total / 2 > g_food_floor ? g_food_floor : total / 2;
        while ((int)target[2] < fl) {
            int from = -1;
            for (int r = 3; r < 7; r++)
                if ((int)target[r] > 2 && (from < 0 || target[r] > target[from])) from = r;
            if (from < 0) break;
            target[from]--;
            target[2]++;
        }
    }
    for (int r = 0; r < 7; r++) resource_mgr_set_target(rm, r, target[r]);   // TARGETS STORED
}

// WORKER REBALANCE (after every AssignCitizens pass, 10 s): AssignCitizens only hands out idle citizens and never
// takes a gatherer back, so workers stay wherever an old target sent them - 21 on iron with a target of 9 and
// 1300 iron unused, while gold (target 17) had 5 and every soldier failed for gold. Move gathering citizens from
// the resource with the largest surplus to a stone/gold/iron mine that is short, with the game's own site search
// (0x48C204: free slot, explored, no enemy near, the citizen's continent) and assignment (0x48C81C: new gather
// target, moves the citizen between the resource lists). Hysteresis: the targets jump with demand every 5 s.
internal unsigned g_moved[PLAYER_SLOTS][7];
internal int rm_count(ee_resource_mgr *rm, int t) { return (int)deque_count(resource_mgr_list_at(rm, t)); }
internal ee_unit *movable_gatherer(ee_resource_mgr *rm, int t) {
    uint8_t *dq = resource_mgr_list_at(rm, t);
    unsigned first = deque_front(dq), n = deque_count(dq);
    for (unsigned k = n; k-- > 0; ) {   // the newest first
        ee_unit *u = deque_at(dq, first + k);
        if (!u || !unit_alive(u) || unit_get_frozen(u) || unit_get_ai_held(u) || unit_get_busy(u))
            continue;
        ee_goal *goal = unit_get_goal(u);
        if (goal && !strcmp(rtti_name(goal), "EEUGGather@@")) return u;
    }
    return NULL;
}
// FARM FIELDS (no switch since 2026-11-27; it was [ai_base] build_fields). A granary comes with 8 fields (type 0x2A) as foundations
// ([field+0x30]+0x340 = finished). The game's citizen assignment (0x48A554) sends citizens to finished fields
// (0x48BFD0) and builders to unfinished ones (0x48BF4F, orders at 0x48B118) only for a food shortfall left after
// wild food, with citizens left over - and builders only while player +0xEFA is 0: on a map with water and 10+ fish
// (0x4307A7 counts type 0x13B) the byte is set and the shortfall goes to fishing boats (0x48FB05, 0x48C424). A field
// also takes 50 wood when its construction starts (the builder stops without it, as for a player), and the AIs keep
// their wood near 0. So the fields stayed foundations - on island maps always, in late-epoch starts on land too -
// and the spare citizens went to gold (19 on gold, target 1). And nothing replaces a destroyed field: the building
// plan (cm+8, 0x46CD18) holds only houses, the build list's re-queue only buildings missing entirely.
// - unit training leaves 50 wood per unfinished field (up to 2) in the stock;
// - at each assignment (10 s) unfinished fields without a builder get one each, as far as the wood in stock pays -
//   an idle citizen, else the nearest on food, else on stone, gold or iron, never one on wood - with the game's own
//   order; the builder farms the field when it is done;
// - a finished field nobody farms gets an idle citizen, else the nearest from stone, gold or iron above its target
//   (the game's gather order 0x48C81C moves it to the food list);
// - lost fields are laid out again (fields_rebuild). Fishing goes on as before.
// None of it with enemy soldiers within 6 tiles (raiders_near, attack.c): a few bowmen next to a raided field got
// every citizen the passes sent to rebuild or farm it, one by one.
internal int g_fields_open[PLAYER_SLOTS];   // unfinished fields per player (econ_fields), for the wood reserve
internal int field_wood(unsigned idx) {
    int w = 50 * (g_fields_open[idx] < 2 ? g_fields_open[idx] : 2);
    return g_farm_hold[idx] > w ? g_farm_hold[idx] : w;
}
internal ee_unit *field_site(ee_unit *f) {   // what a BuildRepair goal holds (+0x3C) for this field (0x60BAD0)
    ee_unit *p = unit_get_physics(f), *last = f;
    while (p) { last = p; p = unit_get_chain(p); }
    return last;
}
internal int citizen_free(ee_unit *u, int idle) {   // idle, or (idle=0) gathering
    if (!u || !unit_alive(u) || unit_get_frozen(u) || unit_get_ai_held(u) || unit_get_busy(u) ||
        !unit_on_map(u) || pc_held(u))   // the player's (THE PLAYER'S ORDERS FIRST, messages.c)
        return 0;
    ee_goal *goal = unit_get_goal(u);
    return idle ? !goal : goal && !strcmp(rtti_name(goal), "EEUGGather@@");
}
// plan P: the building plan's entries (cm+8: list head, node +0 next, +0xC type, +0x10 wanted count), as 0x46CD18
// walks them (0x2F = the epoch's tower)
internal void cmd_plan(char *out, const char *args) {
    int p = atoi(args), t = 0;
    if (sscanf(args, "%d retry %d", &p, &t) == 2 && p > 0 && p < PLAYER_SLOTS) {   // plan P retry T: T counts as dropped, tried now
        retry_note((unsigned)p, t, game_time());
        for (int k = 0; k < 16; k++) if (g_retry[p][k].type == t) g_retry[p][k].next = game_time();
        REPLY("P%d: type %d queued for a retry\n", p, t);
        return;
    }
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_civ_mgr *cm = pl ? player_get_civ_mgr(pl) : NULL; ee_plan_node *head = cm ? civ_mgr_get_plan(cm) : NULL;
    if (!head) { REPLY("error: no AI player %d\n", p); return; }
    REPLY("P%d plan (build flag %d, attention %d):", p, player_get_build(pl), civ_mgr_get_att_build(cm));
    int n = 0;
    for (ee_plan_node *nd = plan_node_get_next(head); nd && nd != head && n < 200; nd = plan_node_get_next(nd), n++)
        REPLY(" %d:%d", plan_node_get_unknown_c(nd), plan_node_get_unknown_10(nd));
    REPLY("\n");
}
internal int field_worked(ee_resource_mgr *rm, ee_unit *f) {   // a citizen of this AI farms it or is on its way
    // (0x52E5F7 counts only those at the field - one carrying food to the granary left it "free")
    for (int r = 0; r < 7; r++) {
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt; k++) {
            ee_unit *u = deque_at(list, first + k); ee_goal *goal = u ? unit_get_goal(u) : NULL;
            if (goal && !strcmp(rtti_name(goal), "EEUGGather@@") && goal_get_site(goal) == f) return 1;   // the kind first: a smaller goal ends before the site
        }
    }
    return 0;
}
// Lost fields: nothing in the game replaces a destroyed field - the building plan (cm+8) holds only houses, the
// build list's re-queue (0x465A8E) only buildings missing entirely, and the granary still stands. The tiles of every
// field an AI had are kept; a field gone from its tile while a granary of the player stands within 4 tiles gets a
// new foundation there, made the way the build manager makes buildings (0x62EF8A cdecl(player, type, x, y); a field
// pays nothing there - its 50 wood go when the construction starts), if the game's placement test allows it; the
// passes above build and farm it. Again after 2 minutes if it is still missing. Not through the build queue: the
// placement's field case (0x46580A) only orders builders to an existing foundation and crashes without one
// (0x60BAD0 with a null building).
internal struct { int16_t x, y; uint32_t queued; } g_field_at[PLAYER_SLOTS][32];
internal int g_field_n[PLAYER_SLOTS];
internal int can_place(ee_player *pl, int type, ivec2 p);   // defence.c
internal void fields_rebuild(ee_player *pl, unsigned idx, void *um, uint8_t *dq, uint32_t now) {
    if (now < 60000) g_field_n[idx] = 0;   // new game
    unsigned first = dq ? deque_front(dq) : 0, cnt = dq ? deque_count(dq) : 0;
    for (unsigned k = 0; k < cnt; k++) {   // remember every field's tile
        ee_unit *f = deque_at(dq, first + k);
        if (!f || !unit_alive(f)) continue;
        int x = unit_get_x(f), y = unit_get_y(f), j = 0;
        while (j < g_field_n[idx] && (g_field_at[idx][j].x != x || g_field_at[idx][j].y != y)) j++;
        if (j == g_field_n[idx] && j < 32) { g_field_at[idx][j].x = (int16_t)x; g_field_at[idx][j].y = (int16_t)y;
                                            g_field_at[idx][j].queued = 0; g_field_n[idx]++; }
    }
    uint8_t *gq = type_list(um, UT(B_GRANARY));
    int queued = 0;
    if (!gq) return;
    for (int j = 0; j < g_field_n[idx]; j++) {
        int x = g_field_at[idx][j].x, y = g_field_at[idx][j].y, there = 0, granary = 0;
        for (unsigned k = 0; k < cnt && !there; k++) {
            ee_unit *f = deque_at(dq, first + k);
            there = f && unit_alive(f) && unit_get_x(f) == x && unit_get_y(f) == y;
        }
        if (there || (g_field_at[idx][j].queued && now - g_field_at[idx][j].queued < 120000)) continue;
        for (unsigned k = 0, gf = deque_front(gq), gc = deque_count(gq); k < gc && !granary; k++) {
            ee_unit *g = deque_at(gq, gf + k);
            granary = g && unit_alive(g) && abs(unit_get_x(g) - x) <= 4 && abs(unit_get_y(g) - y) <= 4;
        }
        if (!granary) continue;
        if (raiders_near(pl, iv2(x, y), 8) || prio_refuses(pl, UT(B_FARM)) || !can_pay(pl, UT(B_FARM))) continue;   // raided: later (builders: 8 tiles, as citizens_safety); no wood: at the next look
        g_field_at[idx][j].queued = now;
        if (!ut_has(UT(B_FARM)) || !can_place(pl, UT(B_FARM), iv2(x, y))) continue;
        lay_foundation(pl, UT(B_FARM), x, y);
        queued++;
    }
    if (queued && g_log) fprintf(g_log, "# fields: P%u at %.1f min: %d lost fields laid out again\n", idx, now / 60000.0, queued);
}
// MORE GRANARIES (no switch since 2026-11-27; it was [ai_base] more_granaries): a granary feeds 8 fields, and the AI builds one -
// its build list places it once; the building plan's farm entry (0x46CD18: fields wanted > fields -> a granary) is
// not in the random-map plans. Food targets of 50-100 workers then had 17-23 on food (8 farming, the rest hunting
// far away) and the citizens the assignment couldn't place went to gold (34 on gold, target 4; 4000+ gold unused,
// food 0, no army). Once a minute: food target >= food workers + 6, every field finished and farmed, no granary
// queued (0x465640) or unfinished, fewer than 1 + target/8 granaries (at most 8) -> the build manager is asked
// for one (0x46802D(bm, Granary, 1, 0), as that plan entry does); it comes with 8 fields, which the passes above build
// and farm.
// The game's spot can be one its builders never manage to lay out: P2's main Town Center hemmed in by walls, towers,
// a tank factory and both granaries' fields - every minute a request, "placed", the builders stood at 95,97 with no
// foundation until the next request moved them, idle; 16 fields for a food target of 107 from minute 14 to the end
// (88 on wood, food 10). A request without a new granary 50 s later: the next goes to our own spot - near a Town
// Center, Capitol or Settlement, 4-12 tiles out, placeable, no enemy soldiers within 12, room for 6+ of the 8 fields
// around it (2 tiles apart, as the game lays them out).
internal int granary_spot(ee_player *pl, void *um, int *ox, int *oy) {
    static const enum ut_name centers[] = { UT_B_TOWN_CENTER, UT_B_CAPITOL, UT_B_SETTLEMENT };
    for (int c = 0; c < 3; c++) {
        uint8_t *q = type_list(um, g_ut[centers[c]]);
        for (unsigned k = 0, f = q ? deque_front(q) : 0, n = q ? deque_count(q) : 0; k < n; k++) {
            ee_unit *b = deque_at(q, f + k);
            if (!b || !unit_alive(b)) continue;
            int cx = unit_get_x(b), cy = unit_get_y(b);
            for (int r = 4; r <= 12; r++)
                for (int ax = -r; ax <= r; ax++)
                    for (int ay = -r; ay <= r; ay++) {
                        if (abs(ax) != r && abs(ay) != r) continue;
                        int x = cx + ax, y = cy + ay, room = 0;
                        if (!can_place(pl, UT(B_GRANARY), iv2(x, y)) || raiders_near(pl, iv2(x, y), 12)) continue;
                        for (int fx = -2; fx <= 2; fx += 2)
                            for (int fy = -2; fy <= 2; fy += 2)
                                if ((fx || fy) && can_place(pl, UT(B_FARM), iv2(x + fx, y + fy))) room++;
                        if (room < 6) continue;
                        *ox = x; *oy = y;
                        return 1;
                    }
        }
    }
    return 0;
}
// THE SILOS' ROW of the priority list (no switch since 2026-11-27, it was [ai_base] farm_first; the player 2026-11-09: "the second
// copper age starts researching the silo with its 525 wood should be put in the priorethy list and good is", "a second
// should follow soon after"). 525 wood: a Granary's 125 and 8 fields of 50. Due from the moment the game orders the Copper
// Age's research (AttemptEpochAdvance sets the civilization manager's +0x78 when it schedules the epoch's tech), one silo
// at a time, the second when the first's fields are built and worked, whatever the food target says. What is still due
// stays held; a field under raiders isn't counted (econ_fields' list). No progress for 6 minutes (no room for a silo, no
// builders): nothing held until there is some. Both silos' fields done: over for the game.
#define FARM_HOLD_MS 360000
internal int farm_first_on(ee_player *pl) { return !is_vanilla(pl); }
internal void farm_plan(ee_player *pl, unsigned idx, void *um, uint8_t *dq, int open_safe, uint32_t now) {
    static struct { int key, over; uint32_t t; } st[PLAYER_SLOTS];
    if (now < st[idx].t) memset(&st[idx], 0, sizeof st[idx]);   // a new game
    int types[2] = { UT(B_GRANARY), UT(B_GRANARY_IMPROVED) }, silos = 0, done = 0, open = 0;
    for (int i = 0; i < 2; i++) {
        uint8_t *q = type_list(um, types[i]);
        for (unsigned k = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; k < c; k++) {
            ee_unit *g = deque_at(q, f + k);
            if (g && unit_alive(g)) silos++;
        }
    }
    for (unsigned k = 0, f = dq ? deque_front(dq) : 0, c = dq ? deque_count(dq) : 0; k < c; k++) {
        ee_unit *u = deque_at(dq, f + k), *s = u ? unit_get_physics(u) : NULL;
        if (s && unit_alive(u)) { if (unit_is_built(u)) done++; else open++; }
    }
    int key = silos << 16 | done << 8 | open, hold = 0, ep = current_epoch(pl);
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    int due = farm_first_on(pl) && !st[idx].over && (ep >= FARM_EPOCH || (ep == FARM_EPOCH - 1 && cm && civ_mgr_get_unknown_78(cm)));
    if (due) {
        int cg = unit_cost(pl, UT(B_GRANARY), 3), cf = unit_cost(pl, UT(B_FARM), 3);
        int n = silos < 2 ? silos : 2, unlaid = 8 * n - done - open;   // a silo's fields come as foundations when it stands
        if (unlaid < 0) unlaid = 0;
        hold = cf * (unlaid + open_safe);
        if (silos < 2 && !open && !unlaid) hold += cg + 8 * cf;
        if (hold > cg + 8 * cf) hold = cg + 8 * cf;
        if (silos >= 2 && done >= 16) { st[idx].over = 1; hold = 0; }
    }
    if (!due || (key >> 8) != (st[idx].key >> 8) || !st[idx].t) st[idx].t = now ? now : 1;   // the wait starts when due; progress: a silo or a finished field
    if (hold && now - st[idx].t > FARM_HOLD_MS) hold = 0;
    if (key != st[idx].key && silos <= 3 && g_log)
        log_locked("# farms: P%u at %.1f min: %d silos, %d fields finished, %d open, wood %d, held %d\n", idx, now / 60000.0,
                   silos, done, open, player_get_stock(pl, 3), hold);
    st[idx].key = key;
    g_farm_hold[idx] = hold;
}
internal void more_granaries(ee_player *pl, unsigned idx, ee_resource_mgr *rm, void *cm, void *um, int open_fields, uint32_t now) {
    static uint32_t next[PLAYER_SLOTS];
    if (open_fields || current_epoch(pl) < FARM_EPOCH) return;
    if (now < next[idx] && next[idx] - now <= 60000) return;
    next[idx] = now + 60000;
    int want = (int)resource_mgr_get_target(rm, 2), have = rm_count(rm, 2);
    ee_build_mgr *bm = civ_mgr_get_build_mgr(cm);
    uint8_t *gq = type_list(um, UT(B_GRANARY));
    int granaries = 0;
    for (unsigned k = 0, f = gq ? deque_front(gq) : 0, c = gq ? deque_count(gq) : 0; k < c; k++) {
        ee_unit *g = deque_at(gq, f + k);
        if (!g || !unit_alive(g)) continue;
        if (!unit_is_built(g)) return;   // one is being built
        granaries++;
    }
    // the first granary as soon as food lacks 2 citizens (farms are the food base, fish only a bonus - the
    // playtester: "fish is very useful but a limited resource; the boats have to go further and further out"): on
    // water maps (+0xEFA) the game's build list and plan bring none (0x46CD18 counts the fields as wanted there)
    int farm2 = farm_first_on(pl) && granaries < 2;   // farm_first: the first two by the plan, not by the food target
    if (!farm2 && want < have + (granaries ? 6 : 2)) return;
    int cap = 1 + want / 8;
    if (farm2 && cap < 2) cap = 2;
    if (!bm || !ut_has(UT(B_GRANARY)) || granaries >= (cap < 8 ? cap : 8) || build_mgr_queued(bm, UT(B_GRANARY))) return;
    static struct { uint32_t t; int n; } req[PLAYER_SLOTS];
    int x, y;
    if (now < req[idx].t) req[idx].t = 0;   // a new game
    if (req[idx].t && granaries <= req[idx].n && now - req[idx].t >= 50000 && can_pay(pl, UT(B_GRANARY)) && !prio_refuses(pl, UT(B_GRANARY)) && granary_spot(pl, um, &x, &y)) {
        char ok = lay_queued(bm, UT(B_GRANARY), x, y);
        if (g_log) fprintf(g_log, "# fields: P%u at %.1f min: the last granary request brought none - our spot %d,%d: %s\n",
                           idx, now / 60000.0, x, y, ok ? "placed" : "refused");
        req[idx].t = now ? now : 1;
        req[idx].n = granaries;
        if (ok) return;
    }
    req[idx].t = now ? now : 1;
    req[idx].n = granaries;
    build_mgr_request_one(bm, UT(B_GRANARY));
    if (g_log) fprintf(g_log, "# fields: P%u at %.1f min: food target %d, %d on food, %d granaries - one more requested\n",
                       idx, now / 60000.0, want, have, granaries);
}
// CRASH GUARD: the build list can hold a field (0x2A) too - its re-queue asks for a destroyed one again - and the
// placement's field case (0x46580A) only orders builders to the foundation on that tile: with none there it makes
// EEUGBuildRepair for a null building and crashes (0x60BB19, seen once fields got built and then lost in battle).
// hook_place lets a field through only with a foundation on its tile - laid out first if the tile is free - and
// reports the others as placed (dropped).
internal int field_place_ok(ee_build_mgr *bm, int x, int y, int lay_out) {
    ee_player *pl = build_mgr_get_player(bm);
    void *cm = build_mgr_get_owner(bm);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!pl || !um || (!x && !y)) return 0;
    uint8_t *dq = type_list(um, UT(B_FARM));
    for (unsigned k = 0, first = dq ? deque_front(dq) : 0, cnt = dq ? deque_count(dq) : 0; k < cnt; k++) {
        ee_unit *f = deque_at(dq, first + k);
        if (f && unit_alive(f) && unit_get_x(f) == x && unit_get_y(f) == y) return 1;
    }
    if (!lay_out || !ut_has(UT(B_FARM)) || !can_pay(pl, UT(B_FARM)) || !can_place(pl, UT(B_FARM), iv2(x, y))) return 0;
    lay_foundation(pl, UT(B_FARM), x, y);
    if (g_log) fprintf(g_log, "# fields: P%d: build list field at %d,%d - foundation laid out first\n", player_get_index(pl), x, y);
    return 1;
}
internal int site_danger(ee_player *pl, ee_unit *site, int food);   // attack.c: known enemy towers on the way
internal void econ_fields(ee_resource_mgr *rm) {   // before the citizen assignment
    ee_player *pl = resource_mgr_player(rm);
    if (!pl) return;
    unsigned idx = pslot(player_get_index(pl));
    static uint32_t next[PLAYER_SLOTS];
    uint32_t now = game_time();
    if (now < next[idx] && next[idx] - now <= 5000) return;
    next[idx] = now + 5000;
    void *cm = resource_mgr_get_owner(rm);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;   // unit manager: per-type lists (0x48F8AF)
    uint8_t *dq = type_list(um, UT(B_FARM));
    if (um) fields_rebuild(pl, idx, um, dq, now);
    if (!dq) {   // no field yet (no list of fields): only the granary pass - it brings the first one (water maps)
        g_fields_open[idx] = 0;
        if (um) farm_plan(pl, idx, um, NULL, 0, now);
        if (um && cm) more_granaries(pl, idx, rm, cm, um, 0, now);
        return;
    }
    ee_unit *todo[16], *done[16];
    int nt = 0, nd = 0, ordered = 0, farmers = 0;
    for (unsigned k = 0, first = deque_front(dq), cnt = deque_count(dq); k < cnt && nt < 16; k++) {
        ee_unit *f = deque_at(dq, first + k), *st = f ? unit_get_physics(f) : NULL;
        if (!st || !unit_alive(f)) continue;
        if (site_danger(pl, f, 1)) continue;   // under known enemy towers: no builders, no farmers (attack.c)
        // raided: a player doesn't send his citizens one by one into the raiders - the same distances as
        // citizens_safety (attack.c: 8 for builders, 6 for farmers): with 6 here a builder went every 10 s to a
        // field with bowmen 7 tiles away, was sent back 4 s later, and the next one went (the player's army shot
        // them on the way)
        if (raiders_near(pl, unit_get_tile(f), unit_is_built(f) ? 6 : 8))
            continue;
        if (!unit_is_built(f)) todo[nt++] = f;
        else if (nd < 16 && !field_worked(rm, f)) done[nd++] = f;   // LIMIT: the next ones at the next pass
    }
    g_fields_open[idx] = nt;
    farm_plan(pl, idx, um, dq, nt, now);
    more_granaries(pl, idx, rm, cm, um, nt + nd, now);
    int wood = player_get_stock(pl, 3);
    int wild = nt && food_fields_wait(pl, rm);   // food.c (food_plan WILD): wild food first
    for (int i = 0; i < nt && wood >= 50 && !wild; i++) {
        ee_unit *site = field_site(todo[i]), *best = NULL;
        int fx = unit_get_x(todo[i]), fy = unit_get_y(todo[i]), bd = 0x7FFFFFFF, busy = 0;
        for (int r = 0; r < 7 && !busy; r++) {   // a builder already on it?
            uint8_t *list = resource_mgr_list_at(rm, r);
            for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt; k++) {
                ee_unit *u = deque_at(list, first + k); ee_goal *goal = u ? unit_get_goal(u) : NULL;
                if (goal && !strcmp(rtti_name(goal), "EEUGBuildRepair@@") && goal_get_building(goal) == site) { busy = 1; break; }
            }
        }
        if (busy) continue;
        for (int pass = 0; pass < 3 && !best; pass++)   // idle, on food, on stone/gold/iron - never on wood
            for (int r = 0; r < 7; r++) {
                if (pass == 1 ? r != 2 : pass == 2 ? r < 4 : 0) continue;
                uint8_t *list = resource_mgr_list_at(rm, r);
                for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt; k++) {
                    ee_unit *u = deque_at(list, first + k);
                    if (!citizen_free(u, pass == 0)) continue;
                    int d = ivec2_dist2(unit_get_tile(u), iv2(fx, fy));
                    if (d < bd) { bd = d; best = u; }
                }
            }
        if (!best) break;
        void *mem = goal_build_alloc();
        if (!mem) break;
        ee_goal *goal = build_goal_init(mem, pl, todo[i], 1);
        unit_assign_goal(best, goal, 0, 0);
        unit_set_state(best, 0x1F51);
        ee_unit_type *td = unit_get_type_data(best);
#ifdef EE_MOD_NATIVE
        unit_type_goal_assigned(td, best);   // OPENEE64: the same slot by its name (the API's)
#else
        (*(void (__thiscall **)(void *, void *))(unit_type_get_vtable(td) + 0x74))(td, best);
#endif
        ordered++;
        wood -= 50;
    }
    // no more farmers than food's target: with the food pile's ceiling (late_targets bit 8) fields stand idle on
    // purpose - filled again from the mines here, the farmers the rebalance had moved came straight back
    int room = (int)resource_mgr_get_target(rm, 2) - rm_count(rm, 2);
    for (int i = 0; i < nd && farmers < room; i++) {   // farmers for finished fields
        ee_unit *best = NULL;
        int fx = unit_get_x(done[i]), fy = unit_get_y(done[i]), bd = 0x7FFFFFFF;
        for (int pass = 0; pass < 2 && !best; pass++)
            for (int r = pass ? 4 : 0; r < 7; r++) {
                if (pass && rm_count(rm, r) <= (int)resource_mgr_get_target(rm, r)) continue;   // only a surplus
                uint8_t *list = resource_mgr_list_at(rm, r);
                for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt; k++) {
                    ee_unit *u = deque_at(list, first + k);
                    if (!citizen_free(u, pass == 0)) continue;
                    int d = ivec2_dist2(unit_get_tile(u), iv2(fx, fy));
                    if (d < bd) { bd = d; best = u; }
                }
            }
        if (!best) break;
        resource_mgr_assign(rm, best, done[i]);
        farmers++;
    }
    if (farmers && g_log)
        fprintf(g_log, "# fields: P%u at %.1f min: %d finished fields without a farmer, %d farmers sent\n", idx, now / 60000.0,
                nd, farmers);
    if (ordered && g_log)
        fprintf(g_log, "# fields: P%u at %.1f min: %d unfinished fields, %d builders sent\n", idx, now / 60000.0,
                nt, ordered);
}
internal void econ_rebalance(ee_resource_mgr *rm) {
    ee_player *pl = resource_mgr_player(rm);
    mine_crowds(rm);   // sites.c: the citizens beyond a mine's cap to free mines
    if (!pl) return;
    unsigned idx = pslot(player_get_index(pl));
    int moves = 0, dry = 0, most = (PV(idx, g_v_mine_fill, g_mine_fill) & 1) || (PV(idx, g_v_cit_plan, g_cit_plan) & 1) ? 4 : 2;   // dry: donor lists without a movable citizen; mine_fill, citizen_plan: 4
    // wood too with late_targets (the game's own wood search, 0x48C060(1, unit), sites.c's danger check): 38 on gold
    // above their target stayed there for good while wood had 3
    int first = (PV(idx, g_v_late, g_late_targets) & 2) && current_epoch(pl) >= FARM_EPOCH ? 3 : 4;
    for (int r = first; r < 7 && moves < most; r++) {
        while (moves < most && (int)resource_mgr_get_target(rm, r) - rm_count(rm, r) >= 2) {
            int d = -1, best = 2;
            for (int t = 2; t < 7; t++) {
                int s = rm_count(rm, t) - (int)resource_mgr_get_target(rm, t);
                if (t != r && !(dry >> t & 1) && s > best) { best = s; d = t; }
            }
            if (d < 0) break;
            ee_unit *u = movable_gatherer(rm, d);
            if (!u) { dry |= 1 << d; continue; }
            ee_unit *site = r == 3 ? hook_find_wood(rm, 1, u)
                                : hook_find_mine(rm, r, u, 1);   // with mine_choice: nearest to a drop site
            if (!site) break;   // no free, safe mine of this resource
            int before = rm_count(rm, r);
            resource_mgr_assign(rm, u, site);
            if (rm_count(rm, r) == before) { dry |= 1 << d; continue; }
            g_moved[idx][r]++;
            moves++;
        }
    }
}

// INCOME RATES per AI and resource (every 30 s, smoothed over ~2 minutes): per minute in total and per worker-minute
// (only with 2+ workers on it; defaults from the suites until then). For the reserve plan and the worker plan.
internal void rates_update(ee_player *pl, unsigned idx, uint32_t now) {
    if (g_rate[idx].t && now >= g_rate[idx].t && now - g_rate[idx].t < 30000) return;
    if (!g_rate[idx].t || now < g_rate[idx].t) {   // first look / new game
        memset(&g_rate[idx], 0, sizeof g_rate[idx]);
        memcpy(g_rate[idx].per_worker, k_default_pw, sizeof k_default_pw);
        memcpy(g_rate[idx].last, g_bud[idx].income, sizeof g_rate[idx].last);
        g_rate[idx].t = now ? now : 1;
        return;
    }
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    float min = (float)(now - g_rate[idx].t) / 60000.0f;
    for (int r = 2; r < 7; r++) {
        float inc = (float)(g_bud[idx].income[r] - g_rate[idx].last[r]);
        g_rate[idx].last[r] = g_bud[idx].income[r];
        g_rate[idx].rate[r] = g_rate[idx].rate[r] * 0.75f + 0.25f * inc / min;
        int n = rm ? rm_count(rm, r) : 0;
        if (n >= 2) g_rate[idx].per_worker[r] = g_rate[idx].per_worker[r] * 0.75f + 0.25f * inc / (min * (float)n);
    }
    g_rate[idx].t = now;
}

internal int g_reserve_window_ms = 5 * 60000;   // ageofai.ini [budget] reserve_window_min
#define CIT_FOOD_MARGIN 500   // FOOD TO THE COPPER AGE: food past the epochs' the citizens leave
// NO EPOCH WITHOUT ITS BUILDING (the player 2026-12-26, "the ai dosnt know what to do"): the next epoch is researched in a
// finished Town Center or Capitol - with neither its price is not saved for. Temur, its last town lost by minute 175, still
// held the epoch's gold and iron from its soldiers with nowhere to research it.
internal int epoch_home(ee_player *pl) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return 1;
    for (int k = 0; k < 2; k++) {
        uint8_t *q = type_list(um, k ? UT(B_CAPITOL) : UT(B_TOWN_CENTER));
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c; j++) {
            ee_unit *b = deque_at(q, f + j);
            if (b && unit_alive(b) && unit_is_built(b)) return 1;
        }
    }
    return 0;
}
internal void budget_reserve(ee_player *pl, int reserve[7]) {
    memset(reserve, 0, 7 * sizeof *reserve);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    if (!tt || !cm) return;
    int next = tech_tree_get_epoch(tt) + 1;
    if (next > 13 || next > end_epoch()) return;   // end epoch of this game
    // epoch_pacing=follow: nothing held while it may not advance - but the next epoch's food before the farms (FINITE
    // FOOD, the player's Stone Age game of 2026-11-18 on an islands map: following him, his AIs held nothing and trained
    // citizens with all the food the island's herds gave; when he advanced at minute 23 the herds were eaten, the epoch
    // cost food it never had again - no Stone Age, so no dock and no fishing boat, 155 of 215 citizens idle at minute 89)
    // (the citizens pay past it while the food the AI has and finds still pays the epochs: FOOD TO THE COPPER AGE, the
    // citizens' check in the budget)
    if (follow_held(pl)) {
        if (copper_mode(pl) && next <= FARM_EPOCH && !g_rs_econ_first[pslot(player_get_index(pl))]) reserve[2] = epoch_cost(pl, next, 2);
        return;
    }
    if (!epoch_tech(pl, next)) return;
    if (copper_mode(pl) && next <= FARM_EPOCH) {   // copper_plan=next_epoch: only the next epoch's
        for (int r = 2; r < 7; r++)
            for (int e = next; e <= (copper_mode(pl) == 2 ? next : FARM_EPOCH); e++) reserve[r] += epoch_cost(pl, e, r);
        return;
    }
    if (!epoch_home(pl)) return;
    int remaining = (int)(civ_mgr_get_timer(cm, 0) - game_time());
    float f = remaining <= 0 ? 1.0f : remaining >= g_reserve_window_ms ? 0.0f
            : 1.0f - (float)remaining / (float)g_reserve_window_ms;
    for (int r = 2; r < 7; r++) {
        reserve[r] = (int)((float)epoch_cost(pl, next, r) * f);
    }
}

// RESERVE PLAN (no switch since 2026-11-27; it was [ai_base] reserve_plan) - what spending sees instead of budget_reserve: like a
// player waiting for the slowest resource of the next epoch, the AI holds back only what it can't gather again in
// time - from the Copper Age on, when farms make food renewable. Requirement N: the next epoch's cost within 10
// minutes of the planned attempt (cm+0x58; nothing before). Horizon H = the time until the attempt or until the
// slowest missing resource is in (shortfall / income, at most 10 min), whichever is later. Each resource keeps
// N - 80% of what its income brings in within H: food spent on citizens while gold and iron are still missing
// grows back by the time they are ready; the bottleneck stays reserved. Before farms the full copper-plan reserve
// stays: wild food is finite (suites: releasing it there delayed the Copper Age by 1.5-3 minutes).
// THE SOLDIERS THROUGH IT, tried 2026-12-20 and left out (the savings hold gold and iron from them about a sixth of minutes
// 90-145 on gigantic Continental, half the population free): from the Copper Age on, land soldiers see only a share of
// the income held for the epoch. Every AI alike (seeds 811-816, 150 min) nothing held gives 40-80% more soldiers at minute
// 145 and 1.7 epochs less. Head-to-head (2 of 4 AIs, seeds 871-876, seats swapped, 12 games a map; with - without), nothing
// held, gigantic Continental / gigantic Plains / large Continental: kills -70 (se 49) / -132 (38) / -60 (28), losses +105
// (25) / +76 (58) / +61 (48), epochs -1.5 / -1.3 / -0.6, soldiers at the end +8 (13) / -1 (21) / +15 (16), razed level:
// more soldiers trained, an epoch behind, and killed. Half the income held: level (kills -12 (42) / -46 (26) / +19 (37))
internal void spend_reserve(ee_player *pl, unsigned idx, int reserve[7], float *horizon) {
    if (horizon) *horizon = -1;
    memset(reserve, 0, 7 * sizeof *reserve);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    if (!tt || !cm) return;
    int ep = tech_tree_get_epoch(tt), next = ep + 1;
    if (next >= epoch_lists() || next > end_epoch() || !epoch_tech(pl, next)) return;
    if (copper_mode(pl) && next <= FARM_EPOCH) { budget_reserve(pl, reserve); return; }   // following too: its FINITE FOOD
    if (follow_held(pl) || !epoch_home(pl)) return;
    int remaining = (int)(civ_mgr_get_timer(cm, 0) - game_time());
    // epoch_pacing=follow with a human ahead: the attempt is now (econ_tick pulls it up the moment the cost is in). The
    // game's own attempt - 20-50 minutes after the last advance, redrawn only when someone reaches a new epoch - held
    // nothing back meanwhile: the player's aitest6 of 2026-11-14 (he at Nano from the start), P3 at epoch 10 for the
    // game's last 15 minutes with 34000 food and 71000 wood, its gold and iron spent on soldiers as they came in, the
    // next epoch's 1175 of each never saved. His autosave of 152 minutes played on 20 minutes (2 games each): P3's iron
    // 40 / 95 before, 796 / 390 with it (P4's 46 / 175 and 1216 / 57); no AI advanced in either - its iron comes in at
    // 80 a minute (one mine it can work, 200 citizens on wood). rush the same (research.c buys it the moment it is in):
    // with the game's attempt 30 minutes off nothing was held, a handover's stand-in (rush) due at minute 20 still at
    // its epoch at 35, the food out on citizens as it came in (3790 in 10 minutes, 3746 in)
    if ((cfg_of(pl)->pacing == PACE_FOLLOW && human_count()) || cfg_of(pl)->pacing == PACE_RUSH) remaining = 0;
    if (remaining > 10 * 60000) return;
    float until = remaining > 0 ? (float)remaining / 60000.0f : 0;   // minutes until the attempt
    for (int r = 2; r < 7; r++) reserve[r] = epoch_cost(pl, next, r);
    float t = 0;
    for (int r = 2; r < 7; r++) {
        int miss = reserve[r] - player_get_stock(pl, r);
        if (miss <= 0) continue;
        float tr = g_rate[idx].rate[r] > 1.0f ? (float)miss / g_rate[idx].rate[r] : 10.0f;
        if (tr > t) t = tr;
    }
    if (t > 10) t = 10;
    float h = until > t ? until : t;
    if (horizon) *horizon = h;
    for (int r = 2; r < 7; r++) {
        float more = 0.8f * g_rate[idx].rate[r] * h;
        int keep = reserve[r] - (int)more;
        reserve[r] = keep < 0 ? 0 : keep;
    }
}

internal void trace_train(ee_player *pl, int *req, uintptr_t r, const int *before, const int *reserve);

internal int unit_cost(ee_player *pl, int type, int r);

// Military request statistics, logged every 5 minutes: how often the AI asks for soldiers, how many it gets
// and which resource was short when a request failed (unit cost = object data 0x9418A0[type] +0x24..).
internal struct { unsigned req, trained, short_of[7], subs, saving; uint32_t last_log; int ftype[4]; unsigned fcount[4]; } g_mil[PLAYER_SLOTS];
internal unsigned mil_short(unsigned idx, int r) { return g_mil[pslot(idx)].short_of[r]; }
internal void mil_note(ee_player *pl, unsigned idx, const int *req, const int *visible, int spent, uintptr_t site) {
    g_mil[idx].req++;
    if (spent) { g_mil[idx].trained += req[1] > 0 ? (unsigned)req[1] : 1; return; }
    int k = 0;   // most requested failing types (4 slots, the rarest one is replaced)
    int key = (int)((site & 0xFFFFF) << 11) | (req[0] & 0x7FF);   // call site + unit type
    while (k < 4 && g_mil[idx].fcount[k] && g_mil[idx].ftype[k] != key) k++;
    if (k == 4) { k = 0; for (int j = 1; j < 4; j++) if (g_mil[idx].fcount[j] < g_mil[idx].fcount[k]) k = j; g_mil[idx].fcount[k] = 0; }
    g_mil[idx].ftype[k] = key;
    g_mil[idx].fcount[k]++;
    for (int r = 2; r < 7; r++)
        if (visible[r] < unit_cost(pl, req[0], r)) g_mil[idx].short_of[r]++;
}

// Price of a unit for this player: the unit's tech (object data 0x9418A0[type] +0x4E0 = tech id, looked up with
// 0x4019A1 on the player's tech tree +0x9D4; tech +8 = data, costs +0x24.. food..iron, like the epoch techs)
// x the AdjustCost percentage (vtable slot 27 0x430FBD: only while the Cheat toggle is on; easy +0xD48 int,
// medium +0xBB4 float, hard +0xD4C int). The tech's price is the game's own method (0x5BE8B4), not the data's number: a
// civilization's price factor of the type and a Wonder's 20% more an epoch are in it (2026-12-16: the first Wonders the AI
// built, reckoned at 500 of each resource, took 1400 - the stock at -869 stone, no unit trained until it was back).
#define UNIT_COST_MAKER 0x20   // a building site's maker, as the game pays it (0x62F06B); a queue pays with its building's class instead, which matters only to a unit with prices by maker in the data
internal int unit_cost(ee_player *pl, int type, int r) {
    ee_unit_type *obj = type_data(type);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!obj || !tt || r < 2 || r > 6) return 0;
    ee_tech *tech = tech_tree_lookup(tt, unit_type_get_tech(obj));
    if (!tech || !tech_get_data(tech)) return 0;
    float c = (float)tech_price(tech, r, UNIT_COST_MAKER, 1.0f);
    if (!player_is_human(pl) && player_get_cheat(pl)) {   // the cheat and its prices are the computer player's alone: a human's object ends before them (read past it, a crash where the next page is free: a human's dead unit priced, 2026-12-19)
        int d = player_get_difficulty(pl);
        float pct = d == 0 ? (float)player_get_cost_easy(pl) : d == 2 ? (float)player_get_cost_hard(pl) : player_get_cost_medium(pl);
        c = c * pct * 0.01f;
    }
    return (int)c;
}

// UNIT SUBSTITUTION (no switch since 2026-11-27; it was [ai_base] unit_substitution): the AI's unit choice ignores what it can pay
// for and what it can still train - in the Copper Age P3 asked for the Golden Hind (a hero ship, 300 wood), Sampson
// (a hero, 65 gold), Incan Warriors and Simple Bowmen (gold), Clubmen and Rock Throwers (upgraded away) - hundreds
// of failed requests every 5 minutes, 10-12 soldiers at minute 45 with 2900 food and 400-600 iron in the military
// account. A military request (no ship, siege, ram) the budget refuses or the game can't train (0x555710) trains
// the strongest land soldier (CLS_LAND, no siege/ram/citizen/priest) (hit points x attack) that the budget pays for and the game can
// train right now instead - a player builds what his resources allow. Candidates: researched land soldiers, per
// player, refreshed every 30 s. Counted in the 5-minute army line ("substituted"). Never one without an attack: the
// Domestic Wolf (615, a leftover of the game's data: attack 0, food only) was the last candidate and so the one
// left whenever iron ran short - in the World War I age an army of 45 wolves that did no damage.
// SAVING FIRST ([ai_base] substitute_wait, seconds, default 90; 0 = at once): a unit the game can train but the budget
// can't pay yet is saved for - substituting at once spent what was being saved on something weaker, and the better
// unit never came. Only once the AI has saved for that long without training a requested soldier (no iron coming
// in at all), or with enemy soldiers in its base (it needs soldiers now), does it train the substitute. A unit the
// game can't train (not researched, no building) is substituted at once - waiting doesn't bring it.
internal int g_sub_wait = 90;
internal uint32_t g_save_since[PLAYER_SLOTS];   // game time it started saving (a request refused by the budget), 0 = not saving
internal int base_threatened(unsigned idx);   // diplo.c: enemy soldiers in its base
internal struct { ee_player *pl; uint32_t t; int n; int type[48]; } g_cand[PLAYER_SLOTS];
internal int land_soldier(int type) {
    ee_unit_type *td = type_data(type);
    if (!td || unit_type_get_id(td) != type || unit_type_get_class_id(td) != CLS_LAND) return 0;   // a real record of this type
    if (ut_role(type, UTR_SIEGE | UTR_RAM | UTR_CITIZEN) || type == UT(PRIEST) || type == UT(PROPHET)) return 0;
    if (scout_type(type)) return 0;   // the Canine Scout and the balloon (attack 0): explore.c's, balloon.c's, no soldiers
    return 1;
}
// Requests that may be replaced: every military unit but ships (navies on water maps), siege and rams (the siege
// controller's business) - heroes, priests and the like included. Ships are every water class (+0x4B4, docs/navy.md):
// 4 warships, 10 submarines, 18 transports, 21 carriers, 22 fishing boats. Only 4 was excluded before: a fishing boat
// the budget refused (wood short: 109 failed 72 times in the island baseline) was saved for 90 s and then trained as
// a land soldier, and so could a transport, a submarine or a carrier.
internal int substitutable(int type) {
    ee_unit_type *td = type_data(type);
    if (!td || unit_type_get_id(td) != type) return 0;
    int fam = unit_type_get_class_id(td);
    if (fam == CLS_NAVAL || fam == CLS_SUBMERGED_NAVAL || fam == CLS_NAVAL_TRANSPORT || fam == CLS_NAVAL_BUILDING || fam == CLS_NAVAL_CITIZEN) return 0;
    // ... nor a spaceship (AoC: the space fleet's - its Capital Ship orders the stock couldn't pay were trained as land
    // soldiers out of the navy's money, 200 wood and 200 iron an order: Small Planets 2026-11-24, 50 of 160 orders)
    if (fam == CLS_SPACESHIP || fam == CLS_SPACE_BUILDING || fam == CLS_SPACE_TRANSPORT || fam == CLS_PLANET_SPACESHIP) return 0;
    if (ut_role(type, UTR_SIEGE | UTR_RAM | UTR_CITIZEN)) return 0;
    return 1;
}
internal int soldier_score(int type) {
    ee_unit_type *td = type_data(type);
    return unit_type_get_hp(td) * unit_type_get_attack(td);
}
internal int g_sub_thrift;       // train_budget's workforce_plan THRIFT substitution: the most score per gold + iron
internal int wf_thrift(ee_player *pl, unsigned idx, int type, const int *vis);   // citizens.c
internal void wf_thrift_note(unsigned idx, int type, int n);
internal int mt_choose(ee_player *pl, unsigned idx, int asked, const int *vis, const int *stock, const int *reserve, int want,
                     int blocked, int trainable, int *got);   // metal.c metal_plan VALUE
internal int mt_nowait(ee_player *pl, unsigned idx, int type, const int *vis, int wait);   // NOWAIT
internal void mt_saving(unsigned idx);
internal int substitute_soldier(ee_player *pl, unsigned idx, const int *vis, int want, int *got) {
    uint32_t now = game_time();
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (!tt) return 0;
    if (g_cand[idx].pl != pl || now < g_cand[idx].t || now - g_cand[idx].t > 30000) {
        g_cand[idx].pl = pl; g_cand[idx].t = now; g_cand[idx].n = 0;
        for (int t = 0; t < G_TYPES_N; t++) {   // every slot of the build's table (world.c G_TYPES_N: AoC's types from 768 on too)
            if (!land_soldier(t) || soldier_score(t) <= 0) continue;   // no attack: never a soldier
            ee_tech *tech = tech_tree_lookup(tt, unit_type_get_tech(type_data(t)));
            if (!tech || !tech_get_researched(tech)) continue;
            int n = g_cand[idx].n, k = n < 48 ? n : 47;   // insert sorted by score, strongest first
            while (k > 0 && soldier_score(g_cand[idx].type[k - 1]) < soldier_score(t)) {
                if (k < 48) g_cand[idx].type[k] = g_cand[idx].type[k - 1];
                k--;
            }
            if (k < 48) g_cand[idx].type[k] = t;
            if (n < 48) g_cand[idx].n++;
        }
    }
    int best = 0, bn = 0;
    float bs = 0;
    for (int i = 0; i < g_cand[idx].n; i++) {
        int t = g_cand[idx].type[i], n = want, paid = 0;
        for (int r = 2; r < 7; r++) {
            int c = unit_cost(pl, t, r);
            if (c > 0) { paid = 1; if (vis[r] / c < n) n = vis[r] / c; }
        }
        if (!paid || n <= 0 || !can_build(pl, t)) continue;
        if (g_sub_thrift) {   // THRIFT: score per gold + iron (at least 10), the pile pays the rest
            float s = (float)soldier_score(t) / (float)(unit_cost(pl, t, 5) + unit_cost(pl, t, 6) > 10 ? unit_cost(pl, t, 5) + unit_cost(pl, t, 6) : 10);
            if (s > bs) { bs = s; best = t; bn = n; }
            continue;
        }
        *got = n; return t;
    }
    if (best) *got = bn;
    return best;
}

// The budget decides before the game does: a request it doesn't allow is refused here and the original is not
// called. (Hiding stock during the call leaked: 0x49014F counts the unit as "in production" (unit manager
// +0x13C) even when the building queue 0x5E8908 then refuses it for lack of resources, and that counter is
// subtracted from the population cap - after a while the AI could train nothing at all.)
internal int g_priority_mil;   // set by the siege controller around its own requests
// SPECIAL ORDERS (special_orders until 2026-11-30, on since; the player 2026-11-07: "in the game you should
// never have resources just laying around, but sometimes you have special orders that need saving up - right now
// common soldiers and special requests like siege share the same budget, what can be afforded first gets built").
// The special orders (anti-air, the attack's siege; the shore guns until 2026-11-30) spend the stock above the reserve, but nothing was
// held for them: the game's soldier orders come many a second, theirs once a minute or half, so the soldiers took
// each coin as it came (shore guns against the cheating game AI: 1.4 held of 6-8 wanted, the stock at wood 0-110 and
// iron 15-130 against a Bombard's 200 / 200). Now a part that wants one names it (special_want: the type, how many
// short); while it asks (within SP_KEEP) the cost of one of it - the next, not all: nothing piles up - is held from
// the ordinary orders (soldiers, warships) and counts in the gathering's reserve, so the stock grows to it; the special
// order itself (g_priority_mil) spends it. A head-to-head (Continental map_size 3 from epoch 5, 4 AIs, 60 min, 10
// games, mirrored): soldiers +13.4 (10.5), citizens +16.8 (13.4), alive +0.10 (0.07) - leaning better, on.
#define SP_KEEP 120000
enum { SP_AA, SP_SIEGE, SP_N };   // (SP_SHORE, the shore guns: gone 2026-11-30)
internal struct { int type, n; uint32_t t; } g_sp_want[PLAYER_SLOTS][SP_N];
internal void special_want(unsigned idx, int slot, int type, int n) {
    uint32_t now = game_time();
    g_sp_want[pslot(idx)][slot].type = type; g_sp_want[pslot(idx)][slot].n = type ? n : 0; g_sp_want[pslot(idx)][slot].t = now ? now : 1;
}
internal void special_reserve(ee_player *pl, int reserve[7]) {
    if (!pl) return;
    unsigned idx = pslot(player_get_index(pl));
    uint32_t now = game_time();
    for (int s = 0; s < SP_N; s++) {
        if (g_sp_want[idx][s].n <= 0 || now < g_sp_want[idx][s].t || now - g_sp_want[idx][s].t > SP_KEEP) continue;   // none, a game before, or no longer asked
        for (int r = 2; r < 7; r++) reserve[r] += unit_cost(pl, g_sp_want[idx][s].type, r);
    }
}
internal int g_landing_order;   // set by the landing around its transport order (its reserve is not held from it)
internal int g_expand_econ;     // expand.c: the outpost's transport where the transports are the mod's - paid as the economy's (train_budget)
internal int g_expand_order;    // expand.c EARLY: the outpost's transport before every reserve (250 wood; the reserves held it 6 minutes)
internal void landing_reserve(ee_player *pl, int reserve[7]);   // landing.c
internal void expand_reserve(ee_player *pl, int reserve[7]);    // expand.c
internal void wood_reserve(ee_player *pl, int reserve[7]);      // mines.c
internal int landing_room_reserve(ee_player *pl);   // landing.c: population room held for a bombardment's fleet
// ROOM: the game's own callers ask the unit manager for room first (cap - in production - population, the start check
// of the buildings 0x624DF8 the same); the mod's own orders (AA units, siege, home guard, transports) didn't. At the cap
// they were queued and paid for and could never come out: lowpop (cap 30) - P3's "in production" ran to 56 after it
// got resources, 63 units of AA tanks (146) and siege (105) ordered with no room. Now cut to the room (none: refused).
// [ai_base] train_room: a mask of players (default all; tests: 8 = P3 only). lowpop, 20 seeds, P3 without vs with (P2
// without): P3 kills 23.4 vs 28.2, losses 32.2 vs 28.9 (P2's losses 22.3 vs 28.6). The AI's cap follows the human's
// population: at the cap is common in normal games too.
internal int g_train_room = -1;   // (every player)
internal int g_am_noroom;   // army.c: the last request was cut to no room
internal void am_train_note(ee_player *pl, unsigned idx, const int *req, int blocked, int sub_type, unsigned n, const int *stock, const int *vis);
internal unsigned g_noroom[PLAYER_SLOTS][6];   // units ordered with no room (cap - in production - population <= 0), by call site
// the units pl's buildings really have queued: what each makes now and its queue, the techs that make a unit (the
// unit manager's in_production should be this - 0x490866 takes them off it as a building dies)
internal int units_queued(ee_player *pl) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    int n = 0;
    if (!tt) return 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *b = it.u;
        if (unit_get_owner(b) != pl || !unit_alive(b)) continue;   // every unit has the fields (0x490866 reads them)
        int *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b), nq = qb && qe > qb ? (int)(qe - qb) : 0;
        for (int j = -1; j < nq; j++) {
            int id = j < 0 ? unit_get_producing(b) : qb[j];   // the one in the making, then the queue
            ee_tech *t = id > 13 && id != 100000 ? tech_tree_lookup(tt, id) : NULL;
            ee_tech_data *d = t ? tech_get_data(t) : NULL;
            n += d && tech_data_get_is_object(d);
        }
    }
    return n;
}
// IN PRODUCTION ([ai_base] production_sync until 2026-11-28, now always): a loaded game starts its AIs' units in production (unit manager +0x13C,
// what the room for training leaves out: cap - population - in production) at nearly 0 - the save doesn't keep it -
// while the buildings' queues are full, so the AI orders on as if it had room: the player's save "standing army",
// P6 at 9 in production with 491 units queued, by minute 592 12 stables with about 80 Imperial Cuirassiers each - paid
// for, and more than its cap of 1156 lets out. Every 10 s it is set to the units the buildings have queued
// (units_queued) when the two differ.
// The game's computer player off: always (the player's game of 2026-11-16, both AIs at the cap of 1500 with 60,000+
// food for 20 minutes, nothing trained: P3's count drifted from 1 against 22 queued at minute 38 to 51 against 31 at
// minute 99 and stood at 21-27 against 6-13 at minute 125 - the room its orders saw was 0 with 25 places free on the
// map, so it trained nothing and the reserve, which saw those places, stashed nothing either). Nobody but the mod
// trains then. production_sync's one measurement (worse: 101 units lost against 82 in 15 minutes of one save) was of
// the game's own computer player; the count is wrong there all the same, so it is set for it too (the player
// 2026-11-28).
internal unsigned g_prod_synced[PLAYER_SLOTS];
internal void prod_sync(ee_player *pl, unsigned idx, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (last[idx] && now >= last[idx] && now - last[idx] < 10000) return;
    last[idx] = now ? now : 1;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    int was = unit_mgr_get_in_production(um), q = units_queued(pl);
    if (q == was) return;
    unit_mgr_set_in_production(um, q);
    if (g_log && (abs(q - was) > 5 || !g_prod_synced[idx])) fprintf(g_log, "# production: P%u at %.1f min: in production %d, queued %d - set\n", idx, now / 60000.0, was, q);
    g_prod_synced[idx]++;
}
// A RIVAL AT HOME (the player 2026-12-06, after planetfall tests in which three AIs settled one place: "its ok if the
// ais fight for a start and one drops out early, but they have to put effort into competing, towers, temples, barracks
// etc"): the one of them whose barracks stood from minute 5 trained no soldier in the 10 minutes after - every Clubman
// and Rock Thrower asked for refused, their 30 iron or gold held for the next epoch (400 of each, 200 in stock, no mine
// on that land). While an enemy's home it has seen (a Town Center or Capitol, standing or going up) stands within RV_R
// tiles of its base on the base's land - one place, as the sea start's SST_TAKEN_R (the three there 4 - 7 tiles apart) -
// its soldiers pass every row of the priority list but "air" and
// "laid" (priority.c S_RIVAL), and their account's cap on all but food (the citizens' food stays theirs; a start's
// gold and iron came in with the map, never as income the account had a share of): the place is fought for, not saved
// through. Looked at every RV_EVERY; "# rival:" when it begins and ends. Not wider: at 24 tiles, with Settlements
// counted, 7 of 8 AIs on one_continent from the start (4 AIs, seeds 1, 3) had a rival - the neighbours' Settlements by
// the mines between, and two home towns 18 tiles apart on a cramped map.
#define RV_R 14
#define RV_EVERY 5000u
internal int seen_by(ee_unit *u, ee_player *pl);   // attack.c
internal struct { uint32_t t; int on; ivec2 at; } g_rv[PLAYER_SLOTS];
internal int rival_at_home(ee_player *pl, unsigned idx, uint32_t now) {
    if (g_rv[idx].t && now >= g_rv[idx].t && now - g_rv[idx].t < RV_EVERY) return g_rv[idx].on;
    if (now < g_rv[idx].t) g_rv[idx].on = 0;   // a new game
    g_rv[idx].t = now ? now : 1;
    int was = g_rv[idx].on;
    g_rv[idx].on = 0;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    ivec2 base = bm ? build_mgr_get_base(bm) : iv2(-1, -1);
    unsigned land = build_mgr_has_base(bm) && base.x >= 0 && base.y >= 0 ? area_id(base, 2) : 0;
    for (struct grid_it it = grid_it_box(base.x, base.y, RV_R, 1); land && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ivec2 p = unit_get_tile(u);
        if (!UT_IN(unit_type_get_id(it.td), UT_B_TOWN_CENTER, UT_B_CAPITOL) || !unit_alive(u) || !is_enemy(pl, unit_get_owner(u)) || !seen_by(u, pl) ||
            ivec2_dist2(p, base) > RV_R * RV_R || area_id(p, 2) != land) continue;
        g_rv[idx].on = 1 + unit_owner_index(u);
        g_rv[idx].at = p;
        break;
    }
    if (!g_rv[idx].on != !was && g_log) {
        if (g_rv[idx].on) log_locked("# rival: P%u at %.1f min: P%d's town at %d,%d, within %d tiles of its base at %d,%d - its soldiers pass the savings\n",
                                     idx, now / 60000.0, g_rv[idx].on - 1, g_rv[idx].at.x, g_rv[idx].at.y, RV_R, base.x, base.y);
        else log_locked("# rival: P%u at %.1f min: no enemy town within %d tiles of its base any more\n", idx, now / 60000.0, RV_R);
    }
    return g_rv[idx].on;
}
// its land soldiers pass the savings: a rival's town at its base, or its land overrun (territories.c)
internal int tv_overrun(unsigned idx);
internal int sch_few(unsigned idx);   // scheme.c
internal int soldiers_first(ee_player *pl, unsigned idx, uint32_t now) { return rival_at_home(pl, idx, now) || tv_overrun(idx) || sch_few(idx); }
// the budget's part of a training request: what the AI may spend on it (visibles), how many it pays for (afford,
// blocked when none), a substitute soldier (sub_type) - reserve gets the stock held back
internal void train_budget(ee_player *pl, unsigned idx, const struct ai_cfg *cfg, const int *req, int military, int req_unit, int ship,
                         int *stock, int *reserve, int *visibles, int *blocked, int *afford, int *sub_type) {
    uint32_t now = game_time();
    if (now < g_bud[idx].last_t) g_bud[idx].init = 0;   // new game
    g_bud[idx].last_t = now;
    // transports_economy: the game's transport for its crossings sees the stock above the epoch's reserve only, as the
    // outpost's transport does (g_expand_order) - the other savings held it back for good: a fortress's 350 wood, the
    // landing's own transports' 250, the navy account's 130-600 (1530 of 1652 orders refused with 400+ wood in stock)
    // The mod's fishing boats the same (fleet.c THE FISHING BOATS THE MOD'S): a food worker paid in wood, and every wood
    // saving stood above it - the fields', the landing's transports', the fortress's, the navy's (reserve W258-1171 at
    // a stock of 35-300): the game's standing request, tried every tick, got a boat through only when the stock topped
    // them all (4008 tries for 50 boats in a 40-minute island game from epoch 9, the first at minute 28.7)
    int tr_econ = (!military && is_fishing_boat(req[0])) ||
                  (g_expand_econ && !military && is_transport(req[0]));   // the outpost's (expand.c ex_ferry_ship)
    int sp[7] = { 0 };   // a special order saving up: held from warships too (they see the whole stock otherwise - an epoch 9
                         // start: wood at 50-220 all game, the navy taking half the income, no artillery ever paid)
    g_sv_order = req[0];   // THE SAVINGS (savings.c): its own saving holds nothing from it
    sv_log(idx, now);
    int rival = military && !req_unit && !ship && !g_priority_mil && soldiers_first(pl, idx, now);   // A RIVAL AT HOME, THE LAND OVERRUN
    prio_hold(pl, (rival ? S_RIVAL : 0) | (military ? S_MIL : 0) | (ship ? S_SHIP : 0) | (req_unit ? S_REQ : 0) | (g_priority_mil || g_landing_order ? S_ORDER : 0) |
                  (tr_econ ? S_TR_ECON : 0) | (prio_air_type(idx, req[0]) ? S_AIR : 0) | (!military && (is_citizen_type(req[0]) || scout_type(req[0])) ? S_CIT : 0), reserve, sp);   // what's above this order (priority.c)
    g_sv_order = -1;
    for (int r = 2; r < 7; r++) reserve[r] += sp[r];
    int svh[7] = { 0 };   // THE SAVINGS: its pool's saving's cost, held from the pool's account too (not from the saved type itself)
    if (military && !g_priority_mil && !req_unit) sv_held(pl, idx, ship ? SV_NAVY : SV_ARMY, req[0], svh);
    if (!g_bud[idx].init) {
        memset(&g_bud[idx], 0, sizeof g_bud[idx]);
        g_bud[idx].init = 1;
        g_bud[idx].last_t = now;
        for (int r = 2; r < 7; r++)
            g_bud[idx].mil[r] = stock[r] > reserve[r] ? (stock[r] - reserve[r]) * cfg->mil_start_share * plan_f(idx, LN_PRESSURE) : 0;
    }
    int no_work = 0;
    if (!military) {
        void *cm = player_get_civ_mgr(pl);
        ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
        int total = 0;
        for (int t = 0; rm && t < 7; t++) total += (int)deque_count(resource_mgr_list_at(rm, t));
        int idle = idle_citizens(pl);
        // never starve a small population; the first assignment pass runs only every 10 s
        // only matters while food is scarce: idle citizens are cheap (and builders) when it is plentiful
        int scarce = stock[2] < 2 * reserve[2] + 500;
        no_work = scarce && total >= 10 && idle > g_citizen_slack && idle * 100 > total * 15;
    }
    // the Canine Scout paid as a citizen is (explore.c: the start's search for food - behind the epoch's reserve its
    // orders were refused 24-37 times in a row, 1 of 12 AIs had one by minute 20)
    int ep = current_epoch(pl), cmode = copper_mode(pl), cit = is_citizen_type(req[0]) || scout_type(req[0]);
    int recover = recovering(pl);
    for (int r = 2; r < 7; r++) {
        int visible = req_unit ? stock[r] : ship && navy_earmarked(idx) ? stock[r] - sp[r] : stock[r] - reserve[r];   // a requirement unit: the epoch waits for it
        // FOOD TO THE COPPER AGE (the player 2026-12-06: "a hardcoded 40 citecen limits isnt the right way to go. but the ai
        // should still ensure that the available food is enough to age up to copper witout getting stuck"): citizens
        // before farms pay only food, the whole stock while
        // - its workers together cost less than the epochs' food to the Copper Age (reserve[2]: 32 citizens for 1600):
        //   saving that food takes (epochs' food) / (food income) seconds, in which a new citizen brings its share of
        //   the food work, (food gatherers) / (workforce) of a gatherer - (epochs' food) / (workforce), more than it
        //   costs below that. Past it the epoch waits for no more citizens: the full reserve. Not the food gatherers
        //   alone: the new ones went to wood and the mines (Continental: 11 on food of 130, the Tool Age at minute 53
        //   instead of 30); not the food still to save after the bank's (the epoch sooner by the stock): a start with
        //   food in the bank trained none - planetfall 31 citizens in 15 minutes instead of 174, the player's sea start
        // - and the food it has and finds still pays them: the stock and wild_food_share of the wild food in reach
        //   (wild_food: bushes and herds) cover the epochs' food and CIT_FOOD_MARGIN, else saved (FINITE FOOD, budget_reserve)
        // Before, a fixed min_workforce (40): past it none (a sea start of 100 trained none), below it the map's food
        // the only gate - alone, without the 40, it grew citizens while the herds lasted: the Tool Age at minute 55
        // instead of 30 (Continental, 2026-12-06). A tiny workforce always grows.
        // MEASURED against min_workforce's 40 (Continental 80 minutes, seeds 1-6, 18 AIs): the Tool Age at minute 24.4
        // (30.1), the Copper Age at 39.6 (41.4), all 18 both; population at minute 75 2747 (2751). Planetfall (seeds 1-3,
        // 12 AIs): 109 citizens trained in 15 minutes (174), the Tool Age by 4 (none); a sea start of 100 the same.
        // THE STONE AGE SOONER, tried 2026-12-19: since the epochs are paid (hook_pay) it is 54 citizens for 2706 food and
        // the Stone Age at minute 33 on Continental, 37 on Plains (22 free). Fewer citizens first - the next epoch's food
        // alone (22), one and a half times that, 60% of both epochs' (32) - 24 AIs a cell, 120 minutes: there by 29 - 33,
        // the Copper Age 4 - 10 minutes later on Continental and within 3.4 sooner on Plains, 2 - 48 fewer citizens at
        // minute 60, 10 - 42% less income by then, 3 - 30% by 120 and fewer kills, on both maps: left as it is
        if (cit && cmode == 1 && ep < FARM_EPOCH) {
            if (r != 2 || workforce(pl) < 10) visible = stock[r];
            else if (workforce(pl) * unit_cost(pl, req[0], 2) < reserve[2] && stock[2] + (int)((float)wild_food(pl) * g_wild_share) >= reserve[2] + CIT_FOOD_MARGIN)
                visible = stock[2];
        }
        if (cit && cmode == 2 && ep < FARM_EPOCH) {   // never stopped by the reserve: all but the epoch account
            int acc = g_epoch_acc_ep[idx] == ep + 1 ? (int)g_epoch_acc[idx][r] : 0;
            visible = stock[r] - acc;
            // unless the map's food runs out: wild food is all there is before farms (a Continental start with every
            // berry bush and animal gone at minute 12, 26 citizens, 252 food in the account for 45 minutes) - then the
            // epoch's food first, as the plan always did
            if (r == 2 && (int)(wild_food(pl) * g_wild_share) < epoch_cost(pl, ep + 1, 2) - acc + 500)
                visible = stock[2] - epoch_cost(pl, ep + 1, 2);
        }
        if (cit && r == 2) visible = cz_visible_food(pl, idx, stock, visible);   // citizen_plan FIRST (citizens.c)
        if (military && !g_priority_mil && !req_unit) {   // priority requests (siege) and requirement units spend
                                                           // the stock above the reserve
            int allowed = ship ? navy_account(idx, r) : (int)g_bud[idx].mil[r];   // a warship: the navy account
            allowed -= ship ? svh[3] + svh[5] + svh[6] : svh[r];   // THE SAVINGS (the navy's account is one pool)
            int excess = stock[r] - reserve[r] - (r >= 4 ? PV(idx, g_v_hoard_mineral, g_hoard_cap_mineral) : g_hoard_cap);   // never hoard beyond the cap
            if (excess > allowed) allowed = excess;
            if (rival && r != 2) allowed = stock[r];   // A RIVAL AT HOME: all but food
            if (visible > allowed) visible = allowed;
        }
        if (g_expand_order || bl_type(req[0])) visible = stock[r];   // ... the balloon: the row "scout" holds its price
        if (recover && cit) visible = stock[r];   // RECOVERY: the whole stock for citizens
        if (recover && military && !req_unit && !g_priority_mil && !base_threatened(idx) && !rival) visible = 0;   // and no soldiers
        if (no_work) visible = 0;
        if (visible < 0) visible = 0;
        if (visible > stock[r]) visible = stock[r];
        visibles[r] = visible;
    }
    if (no_work) g_bud[idx].cit_blocked++;
    // as many of the requested units as the budget pays for (citizens come in batches of 10)
    int want = req[1] > 0 ? req[1] : 1;
    *afford = want;
    for (int r = 2; r < 7; r++) {
        int c = unit_cost(pl, req[0], r);
        if (c > 0 && visibles[r] / c < *afford) *afford = visibles[r] / c;
    }
    // copper_plan=next_epoch: while the epoch's cost is still being saved, only citizen_queue citizens paid ahead (the game asks
    // for 10 at a time and pays them all at once) - what the Town Center can't train yet stays in the stock
    if (cit && cmode == 2 && g_cit_queue > 0 && ep < FARM_EPOCH && stock[2] < reserve[2]) {
        void *cm = player_get_civ_mgr(pl), *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
        int room = g_cit_queue - (um ? unit_mgr_get_in_production(um) : 0);
        if (*afford > room) *afford = room < 0 ? 0 : room;
    }
    *blocked = *afford <= 0;
    int trainable = military && !g_priority_mil && substitutable(req[0]) &&
                    can_build(pl, req[0]);
    int sub = military && !g_priority_mil && substitutable(req[0]) && (*blocked || !trainable);
    // workforce_plan THRIFT (citizens.c): food and wood pile while the refused soldier waits for gold or iron - the
    // soldier that does most per gold and iron at once, no saving (the gold went to the warships and techs meanwhile)
    g_sub_thrift = sub == 1 && *blocked && !ship && !req_unit && wf_thrift(pl, idx, req[0], visibles);
    // metal_plan VALUE (metal.c): a land soldier the budget pays is trained as the one that does most against the
    // enemy it knows per gold + iron, when that one is 25% better
    int value = !g_sub_thrift && military && !ship && !req_unit && !g_priority_mil && land_soldier(req[0]);
    if (value && !sub) {
        int got = 0, alt = mt_choose(pl, idx, req[0], visibles, stock, reserve, want, 0, trainable, &got);
        if (alt) { *sub_type = alt; *afford = got; g_mil[idx].subs++; return; }
    }
    if (sub == 1 && trainable && !g_sub_thrift && !ship) {   // THE SAVINGS (savings.c): saved for while the money for it grows
        float have = 1.0f;
        for (int r = 2; r < 7; r++) { int c = unit_cost(pl, req[0], r); if (c > 0 && (float)visibles[r] / (float)c < have) have = (float)visibles[r] / (float)c; }
        sub = !sv_want(idx, SV_ARMY, req[0], have, base_threatened(idx));
        if (!sub) g_mil[idx].saving++;
    } else if (sub == 1 && trainable && !g_sub_thrift) {   // the budget refused a unit it can train: save for it first
        if (!g_save_since[idx] || now < g_save_since[idx]) g_save_since[idx] = now ? now : 1;
        int sw = PV(idx, g_v_sub_wait, g_sub_wait);
        // metal_plan NOWAIT: not for a unit whose gold or iron won't come within the wait
        sub = !sw || now - g_save_since[idx] >= (uint32_t)sw * 1000u || base_threatened(idx) || mt_nowait(pl, idx, req[0], visibles, sw);
        if (!sub) { g_mil[idx].saving++; mt_saving(idx); }
    }
    if (sub) {
        int got = 0, alt = value ? mt_choose(pl, idx, req[0], visibles, stock, reserve, want, 1, 0, &got) : 0;
        if (!alt) alt = substitute_soldier(pl, idx, visibles, want, &got);
        if (alt) { *sub_type = alt; *afford = got; *blocked = 0; g_mil[idx].subs++; if (g_sub_thrift) wf_thrift_note(idx, alt, got); }
    }
    g_sub_thrift = 0;
}
// QUEUE DEPTH ([ai_base] train_queue; the player 2026-10-27: 80 queued is resources committed for 40 minutes - a long
// queue is a convenience for a human, for the AI it only ties up what it has): the game hands a request round-robin
// to every finished producer of the type (0x49014F) and queues all of it, however deep the queues already are -
// richcap's AIs queued about 115 units into a few buildings after the first gift, P6 on the player's save 80
// Cuirassiers into each of its 12 stables. A request is cut to what keeps each finished producer of the type at
// train_queue units (the one in the making and its queue); none: refused, the request stays the game's and comes again. Head-to-head 3 against none (mirrored, 12 games a
// cell, 50 min, Continental map_size 1, 4 AIs from epoch 5), without - with: richcap (unit_limit 1500) alive -0.27
// (se 0.05), soldiers -29.7 (7.8), razed -27.4 (4.6), workers -57.9 (9.6), losses -138 (22: more of its army
// fights), production buildings added (army_plan BUILD) 988 against 1873 - the account no longer sunk in queues;
// plain epoch 5: soldiers -3.3 (5.7), workers -10.6 (14.1), the same way within noise. On (3).
internal int g_train_queue = 3, g_v_train_queue = -1;
#define TRAIN_QUEUE(idx) PV(idx, g_v_train_queue, g_train_queue)
#define TRAIN_SAME 2   // transports, fishing boats: so many of their kind a building (train_call THE SAME KIND ONLY)
internal unsigned g_queue_cut[PLAYER_SLOTS];   // units cut off requests by it
internal unsigned g_train_leak[PLAYER_SLOTS];  // units a training counted and never queued (train_call THE COUNTER'S LEAK)
// TRAINED WHERE WANTED (the player 2026-12-08: "training units where they are actualy wanted is a general point", and
// of the place: "instead of using the games town, shoudlnt we go wit territories?"): the game holds a request to
// producers by place only through its zone - ee_unit_mgr::train asks each producer for its town (EEComplexUnit.town,
// the call train_town) and keeps those whose town's id the request's req[2] names -, else by region (req[3]), else the
// region with the most producers: home, wherever the unit is wanted. A request of the mod's names a territory instead
// (train_at): while its training runs, the call answers a stand-in town of the id TA_ZONE for a producer in that
// territory and none for the others, so the game trains there alone - with its own accounting (in production, the
// demand, the queues' order) and the mod's (hook_train_units: the budget, the room, the queues' depth) as any request.
// A request of the game's (a town's id of its own, or none) finds the call as it was.
// MEASURED and left out: the mobile anti-air pinned to the territory a push over land gathers in (defence.c, both
// paths; stations.c WITH THE PUSH'S SKY's aa_want) - the player's save zz_air, minute 81 to 141, 12 games each way
// (2026-12-08): pinned 2.8 a game of 25.4, with the pushes 7.7 against 7.2, but fewer trained in all (25.4 against
// 33.0: one territory's producers have less room than all) and more soldiers killed by aircraft (pushes' 23.8
// against 16.2, all 67.8 against 56.2). The anti-air goes with a push from wherever it was trained anyway.
#define TA_ZONE (-0x7A11)        // no town's id: the game counts them up from 1
internal uint8_t g_ta_town[0x9C];   // the stand-in: an EETown's size, only its id read
internal struct { int on; unsigned ter; ee_unit *b; } g_ta;   // the pin while train_at's training runs: territory ter, or building b alone
internal int g_ta_hooked;
internal int ta_takes(ee_unit *b) {
    if (g_ta.b) return b == g_ta.b;
    return ter_near(unit_get_x(b), unit_get_y(b)) == g_ta.ter;
}
internal ee_town *__thiscall hook_train_town(ee_unit *u) {
    if (!g_ta.on) return unit_town(u);
    return u && ta_takes(u) ? (ee_town *)g_ta_town : NULL;
}
// the units pl's finished producers of type in region (0: anywhere; while a pin is on, the pinned ones) take before
// each holds depth - same: counting only that type's in their queues -, none at one that can't place what it made
// (exits.c THE EXITS); -1: none known (the game decides). *roomiest: the region of the producer with the most room (0:
// none has any)
internal int exits_stuck(ee_unit *b);   // exits.c
internal int queue_room_of(ee_player *pl, void *um, int type, int depth, unsigned region, unsigned *roomiest, int same) {
    ee_unit_type *td = type_data(type);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *t = td && tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    ee_tech_data *d = t ? tech_get_data(t) : NULL;
    int *mb = d ? tech_data_get_makers_begin(d) : NULL, *me = d ? tech_data_get_makers_end(d) : NULL, room = 0, any = 0, most = 0;
    if (roomiest) *roomiest = 0;
    for (int *p = mb; mb && me > mb && me - mb < 16 && p < me; p++) {
        if (p > mb && p[-1] == *p) continue;
        uint8_t *q = type_list(um, *p);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && j < 256; j++) {
            ee_unit *b = deque_at(q, f + j);
            if (!b || !unit_alive(b) || !unit_is_built(b) || (g_ta.on && !ta_takes(b))) continue;
            unsigned reg = region || roomiest ? unit_region(b) : 0;
            if (region && reg != region) continue;
            int cur = unit_get_producing(b), *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b), tech = same && td ? unit_type_get_tech(td) : 0;
            int n = (cur > 13 && cur != 100000) + (qb && qe > qb ? (int)(qe - qb) : 0);
            if (same) { n = cur == tech; for (int *e = qb; qb && qe > qb && qe - qb < 4096 && e < qe; e++) n += *e == tech; }
            any = 1;
            if (exits_stuck(b)) continue;
            if (n < depth) room += depth - n;
            if (roomiest && reg && depth - n > most) { most = depth - n; *roomiest = reg; }
        }
    }
    return any ? room : -1;
}
internal int queue_room(ee_player *pl, void *um, int type, int depth, unsigned region, unsigned *roomiest) {
    return queue_room_of(pl, um, type, depth, region, roomiest, 0);
}
// the request as the budget allows it (blocked: none) through the game's own training, cut to the room under the
// population cap for the mod's own orders; ra = the call site (a game's or the mod's); the game's result
internal uintptr_t train_call(void *um, ee_player *pl, unsigned idx, int *req, uintptr_t b, int blocked, int afford, int sub_type,
                            uintptr_t ra, int military, int ship) {
    uintptr_t res = 0;
    g_am_noroom = 0;
    if (blocked) { if (b) *(unsigned *)b = 0; }
    else {
        int saved_count = req[1], saved_type = req[0];
        if (sub_type) req[0] = sub_type;
        if (afford > 0 && (afford < req[1] || sub_type)) req[1] = afford;   // the caller reads back how many via *b
        int room0 = pl ? unit_limit(pl) - unit_mgr_get_in_production(um) -
                         player_population(pl, 1, 0) : 1;
        int game_site = train_site(ra) >= 0;
        unsigned got0 = 0;
        if (!b) b = (uintptr_t)&got0;
        if (!game_site && (g_train_room >> idx & 1) && room0 < (req[1] > 0 ? req[1] : 1)) {   // the mod's own order: no more than the room
            if (room0 <= 0) { *(unsigned *)b = 0; req[1] = saved_count; req[0] = saved_type; g_am_noroom = 1; return 0; }
            req[1] = room0;
        }
        int hold = military && !g_priority_mil && !g_landing_order && pl ? landing_room_reserve(pl) : 0;
        if (military && !ship && !g_priority_mil && !g_landing_order && pl) hold += navy_room_reserve(pl);   // the fleet's (navy.c)
        if (hold > 0 && room0 - hold < (req[1] > 0 ? req[1] : 1)) {   // the fleet's room: other soldiers only beyond it
            if (room0 - hold <= 0) { *(unsigned *)b = 0; req[1] = saved_count; req[0] = saved_type; g_am_noroom = 1; return 0; }
            req[1] = room0 - hold;
        }
        // ... and a transport or a fishing boat, the economy's as a citizen is, by THE SAME KIND ONLY: counted over the
        // whole queue, a Dock's queue full of the fleet's warships refused them for good (Small Islands, P2 with 340-680
        // wood: "can't train a transport" 24 times, the ferry given up; the player 2026-11-16: "no transports or fishing
        // ships got orderd"), and not counted at all, a Dock of P5's held 25 transports behind a Fishing Boat it couldn't
        // place (the player 2026-12-09: "so many orders shoudlnt be able to stack up" - the ferry orders one more each
        // time those it ordered didn't come within FY_ORDER): TRAIN_SAME of their kind a building
        int same = pl && (is_transport(req[0]) || is_fishing_boat(req[0]));
        int depth = same ? TRAIN_SAME : pl && !is_citizen_type(req[0]) && !scout_type(req[0]) ? TRAIN_QUEUE(idx) : 0;   // the scouts too: a Town Center's queue is its citizens' (explore.c)
        // ONE REGION: the game hands a request to the producers of one region only (ee_unit_mgr::train: the one its
        // fourth value names, else the one with the most producers), so the room is counted there - counted over every
        // producer, the idle ones elsewhere let a request through into one building already full (the player
        // 2026-12-05: an Archery Range of P3's 55 deep, its two others at home idle). Unnamed, the order goes to the
        // region of the producer with the most room: the orders spread over the buildings. Held to a territory
        // (train_at) the game reads no region: the room is the territory's producers' (queue_room)
        int saved_region = req[3];
        if (depth > 0 && !req[3] && !g_ta.on) { unsigned r = 0; queue_room_of(pl, um, req[0], depth, 0, &r, same); if (r) req[3] = (int)r; }
        int qroom = depth > 0 ? queue_room_of(pl, um, req[0], depth, (unsigned)req[3], NULL, same) : -1;
        if (qroom >= 0 && qroom < (req[1] > 0 ? req[1] : 1)) {   // the queues are deep enough
            g_queue_cut[idx] += (unsigned)((req[1] > 0 ? req[1] : 1) - qroom);
            if (qroom <= 0) { *(unsigned *)b = 0; req[1] = saved_count; req[0] = saved_type; req[3] = saved_region; return 0; }
            req[1] = qroom;
        }
        unsigned pays0 = g_pays;
        res = unit_mgr_train(um, req, b);
        // THE COUNTER'S LEAK: the game's training (0x49014F) hands each unit to a producer (0x5E8908), which queues
        // and pays it only if the player can pay - cost <= stock of every resource (0x556FAA), so with any stock
        // below zero none at all - and then adds the whole count to "in production" (+0x13C) whatever was queued.
        // Only a new unit takes one off again. The game's own request asks once per batch; the mod's citizen orders
        // (own_citizens: every 2 s) ran it to 200-258 with a population of 51 while the wood stood at -58, and the
        // room the army's orders count (cap - in production - population) was 0 for 20 minutes (head-to-head from
        // epoch 9, 12 games: 69 of 1338 player-minutes with over 30 "in production", 6 of 24 AIs; none of 1384 with
        // the game's request). The count is what was paid (hook_pay: one payment a unit queued), the rest taken off.
        unsigned queued = g_pays - pays0, got = *(unsigned *)b;
        if (g_pay_hooked && queued < got) {
            int ip = unit_mgr_get_in_production(um) - (int)(got - queued);
            unit_mgr_set_in_production(um, ip > 0 ? ip : 0);
            g_train_leak[idx] += got - queued;
            *(unsigned *)b = queued;
        }
        if (room0 <= 0 && !*(unsigned *)b) g_am_noroom = 1;   // the game's own call at the cap
        if (room0 <= 0 && *(unsigned *)b) {
            int site = train_site(ra) >= 0 ? train_site(ra) : 5;
            g_noroom[idx][site] += *(unsigned *)b;
            if (site == 5 && g_log) fprintf(g_log, "# noroom: P%u %u x type %d from the mod's call at %p (room %d)\n", idx, *(unsigned *)b, req[0], (void *)ra, room0);
        }
        req[1] = saved_count;
        req[0] = saved_type;
        req[3] = saved_region;
    }
    return res;
}
// after the request: the military account pays what was spent, the notes and the budget line (once a minute)
internal void train_account(ee_player *pl, unsigned idx, int *req, uintptr_t res, int military, int ship,
                          int sub_type, int *stock, int *before, int *reserve, int *visibles, uintptr_t ra) {
    if (stock) {
        int any = 0, spent[7] = { 0 };
        for (int r = 2; r < 7; r++) {
            spent[r] = before[r] - stock[r];
            any |= spent[r] > 0;
            if (military && !ship && spent[r] > 0) { g_bud[idx].mil[r] -= spent[r]; g_bud[idx].mil_spent[r] += spent[r]; }
        }
        if (ship) navy_paid(idx, req[0], spent, any);
        if (military && any && !sub_type) g_save_since[idx] = 0;   // a requested soldier trained: saved enough
        if (military) mil_note(pl, idx, req, visibles, any, ra);
        trace_train(pl, req, res, before, reserve);
        static uint32_t last_log[PLAYER_SLOTS];
        uint32_t now = game_time();
        if (g_log && (now < last_log[idx] || now - last_log[idx] >= 60000)) {
            last_log[idx] = now;
            os_lock_enter(&g_lock);
            fprintf(g_log, "# B %u P%u food=%d reserve=%d mil_account=%.0f income=%d mil_spent=%d idle=%d cit_blocked=%d moved S%u G%u I%u\n",
                    now, idx, stock[2], reserve[2], g_bud[idx].mil[2], g_bud[idx].income[2], g_bud[idx].mil_spent[2],
                    idle_citizens(pl), g_bud[idx].cit_blocked, g_moved[idx][4], g_moved[idx][5], g_moved[idx][6]);
            fflush(g_log);
            os_lock_leave(&g_lock);
        }
    }
}
// noinline: it reads its own return address (the call site) - also when the mod calls it
__attribute__((noinline)) internal uintptr_t __thiscall hook_train_units(ee_unit_mgr *um, int *req, uintptr_t b) {
    ee_player *pl = player_of_unit_mgr(um);
    if (g_vanilla_mask) {   // a vanilla player's unit manager (before its first update too: the game's player array)
        void *own = pl;
        for (unsigned i = 1, n = game_player_count(); !own && i < n && i < PLAYER_SLOTS; i++) {
            void *p = is_vanilla_idx((int)i) ? game_players()[i] : NULL, *cm = p ? player_get_civ_mgr(p) : NULL;
            if (cm && civ_mgr_get_unit_mgr(cm) == um) own = p;
        }
        if (is_vanilla(own)) {
            unsigned vn = 0;
            uintptr_t vb = b ? b : (uintptr_t)&vn;
            int vreq0 = req[0], vreq1 = req[1];
            uintptr_t r = unit_mgr_train(um, req, vb);
            if (own && !is_citizen_type(vreq0)) {   // army.c: the vanilla side's requests too (blocked: never)
                int q[2] = { vreq0, vreq1 };
                g_am_noroom = 0;
                am_train_note(own, pslot(player_get_index(own)), q, 0, 0, *(unsigned *)vb, NULL, NULL);
            }
            return r;
        }
    }
    // the stock read by index into stock_v (OpenEE64 keeps it as longs, which an int* can't walk there): read again
    // right before each part that looks at it - the budget, the citizens' note, and after the training, which pays
    // (hook_pay); the parts between pay nothing, so each sees what the game's stock holds then
    int stock_v[7], *stock = pl ? stock_v : NULL;
    int before[7] = { 0 }, reserve[7] = { 0 }, visibles[7] = { 0 }, blocked = 0, afford = 0, sub_type = 0;
    if (stock) for (int r = 0; r < 7; r++) before[r] = player_get_stock(pl, r);
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    uintptr_t ra = (uintptr_t)__builtin_return_address(0) - 5;   // the call site: read here, in the hook
    // the fleet mix (navy.c): a warship the game asks for at its own sites is trained as the type the mix wants; the
    // request entry (req points into the unit manager's list) gets its own type back afterwards
    int asked = req[0], pick = 0, game_site = train_site(ra) >= 0;
    int own_ship = pl && game_site && !g_priority_mil && !g_landing_order && fleet_own_type(pl, asked) && !requirement_unit(pl, asked);   // fleet.c EVERY WARSHIP THE MOD'S: none for the game's request
    if (pl && game_site && !own_ship && !g_priority_mil && !g_landing_order) pick = navy_pick(pl, idx, asked);
    if (pick) req[0] = pick;
    // fishing boats and the landing's transports: economy (navy.c); warships on a water map: the navy account; the Canine
    // Scout economy too (explore.c: the start's search, before the army has money), and the balloon (balloon.c)
    int military = !is_citizen_type(req[0]) && !scout_type(req[0]) && !(pl && navy_economy(req[0], g_landing_order));
    int ship = military && pl && navy_pays(idx, req[0]);
    int req_unit = military && pl && requirement_unit(pl, req[0]);   // counts for the next epoch
    const struct ai_cfg *cfg = pl ? cfg_of(pl) : NULL;
    if (stock) for (int r = 0; r < 7; r++) stock_v[r] = player_get_stock(pl, r);
    if (stock) train_budget(pl, idx, cfg, req, military, req_unit, ship, stock, reserve, visibles, &blocked, &afford, &sub_type);
    else if (stock) memcpy(visibles, stock, sizeof visibles);
    // own_soldiers: a land soldier for one of the game's groups is the force's to order (EVERY UNIT THE MOD'S)
    if (pl && game_site && military && !ship && !req_unit && !g_priority_mil && !g_landing_order && own_land_type(req[0]) && ar_on(pl, idx)) {
        blocked = 1; g_cen[idx].refused++;
    }
    if (own_ship) { blocked = 1; g_cen[idx].refused_ships++; }
    if (pl && game_site && !blocked && g_idle_transports > 0 && !g_priority_mil && !g_landing_order && !g_expand_order && is_transport(req[0]) && tr_idle_empty(pl, idx) >= g_idle_transports) {   // IDLE TRANSPORTS
        blocked = 1;
        if (!(g_tr_idle_refused[idx]++ % 200) && g_log) fprintf(g_log, "# transports: P%u at %.1f min: no transport for the game's order - %d of its transports stand empty with nothing to do (refused %u times so far)\n", idx, game_time() / 60000.0, tr_idle_empty(pl, idx), g_tr_idle_refused[idx]);
    }
    if (pl && game_site && !g_priority_mil && !g_landing_order && !g_expand_order && OWN_TRANSPORTS(idx) && is_transport(req[0])) { blocked = 1; g_cen[idx].refused_tr++; }   // THE TRANSPORTS THE MOD'S
    if (stock) for (int r = 0; r < 7; r++) stock_v[r] = player_get_stock(pl, r);
    if (stock && !military && is_citizen_type(req[0])) cz_budget_note(pl, idx, req, stock, visibles, blocked, afford);
    unsigned got_local = 0;
    if (!b) b = (uintptr_t)&got_local;   // train_call did the same; army.c reads the count
    int req0 = req[0], req1 = req[1];
    uintptr_t res = train_call(um, pl, idx, req, b, blocked, afford, sub_type, ra, military, ship);
    if (stock) for (int r = 0; r < 7; r++) stock_v[r] = player_get_stock(pl, r);   // after what it paid
    if (g_autotest && g_log && pl && is_transport(req0)) {   // DIAG: the transport orders - who asks, what is paid
        char at[96];
        crash_addr(at, sizeof at, ra);
        if (blocked) {   // DIAG: the reserve's parts in wood
            int e[7] = { 0 }, l[7] = { 0 }, x[7] = { 0 }, k[7] = { 0 }, w[7] = { 0 }, n[7] = { 0 };
            spend_reserve(pl, idx, e, NULL); landing_reserve(pl, l); expand_reserve(pl, x); bunker_reserve(pl, k); wood_reserve(pl, w); navy_hold(pl, idx, n);
            log_locked("# transport reserve: P%u at %.1f min: epoch W%d fields W%d landing W%d outpost W%d fortress W%d forest W%d navy W%d\n",
                       idx, game_time() / 60000.0, e[3], field_wood(idx), l[3], x[3], k[3], w[3], n[3]);
        }
        log_locked("# transport ask: P%u at %.1f min: type %d x%d from %s%s - military %d, blocked %d, afford %d, got %u (stock W%d G%d I%d, reserve W%d, visible W%d)\n",
                   idx, game_time() / 60000.0, req0, req1, at, g_landing_order ? " (landing)" : g_expand_order ? " (outpost)" : "", military, blocked, afford,
                   *(unsigned *)b, stock ? stock[3] : -1, stock ? stock[5] : -1, stock ? stock[6] : -1, reserve[3], visibles[3]);
    }
    census_trained(pl, req0, *(unsigned *)b, game_site && !g_priority_mil && !g_landing_order, military, ship, train_site(ra));
    if (pl && military) { int q[2] = { req0, req1 }; am_train_note(pl, idx, q, blocked, sub_type, *(unsigned *)b, stock, visibles); }
    train_account(pl, idx, req, res, military, ship, sub_type, stock, before, reserve, visibles, ra);
    if (pick) { navy_pick_done(pl, idx, pick, asked, before, stock, blocked); req[0] = asked; }
    if (pl && *(unsigned *)b > 0) sv_bought(idx, req0);   // THE SAVINGS: its saving done
    return res;
}
// TRAINED WHERE WANTED: request req (type, count; its zone and region not read) held to territory ter's producers, or
// to building b alone (ter not read then), through hook_train_units as any of the mod's own; -1 when none of them
// trains the type (nothing asked: the caller's pick), else how many were ordered
internal int train_at(ee_unit_mgr *um, int *req, unsigned ter, ee_unit *b) {
    ee_player *pl = um ? player_of_unit_mgr(um) : NULL;
    if (!pl || !g_ta_hooked || (!b && (ter == TER_NONE || !ter_ready()))) return -1;
    g_ta.on = 1; g_ta.ter = ter; g_ta.b = b;
    if (queue_room(pl, um, req[0], 1, 0, NULL) < 0) { g_ta.on = 0; return -1; }   // none stands there
    int zone = req[2], region = req[3];
    unsigned got = 0;
    req[2] = TA_ZONE; req[3] = 0;
    hook_train_units(um, req, (uintptr_t)&got);
    req[2] = zone; req[3] = region;
    g_ta.on = 0;
    return (int)got;
}
// the territory to train type in for place at: that of its finished producer nearest at, one on at's land first;
// TER_NONE none. *which: that producer
internal unsigned bk_land_of(ivec2 p);   // bunker.c
internal unsigned train_ter_for(ee_player *pl, void *um, int type, ivec2 at, ee_unit **which) {
    ee_unit_type *td = type_data(type);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *t = td && tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    ee_tech_data *d = t ? tech_get_data(t) : NULL;
    int *mb = d ? tech_data_get_makers_begin(d) : NULL, *me = d ? tech_data_get_makers_end(d) : NULL, bd = -1, bs = 0;
    unsigned land = bk_land_of(at), ter = TER_NONE;
    if (which) *which = NULL;
    if (!ter_ready()) return TER_NONE;
    for (int *p = mb; mb && me > mb && me - mb < 16 && p < me; p++) {
        if (p > mb && p[-1] == *p) continue;
        uint8_t *q = type_list(um, *p);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && j < 256; j++) {
            ee_unit *b = deque_at(q, f + j);
            if (!b || !unit_alive(b) || !unit_is_built(b)) continue;
            ivec2 bp = unit_get_tile(b);
            int dd = ivec2_dist2(bp, at), same = land && bk_land_of(bp) == land;
            unsigned r = ter_near(bp.x, bp.y);
            if (r == TER_NONE || (bd >= 0 && (same < bs || (same == bs && dd >= bd)))) continue;
            bd = dd; bs = same; ter = r;
            if (which) *which = b;
        }
    }
    return ter;
}
// ... the units territory ter's finished producers of type take before each holds depth (queue_room); 0 none there
internal int train_room_at(ee_unit_mgr *um, int type, unsigned ter, int depth) {
    ee_player *pl = um ? player_of_unit_mgr(um) : NULL;
    if (!pl || !g_ta_hooked || ter == TER_NONE) return 0;
    g_ta.on = 1; g_ta.ter = ter; g_ta.b = NULL;
    int room = queue_room(pl, um, type, depth, 0, NULL);
    g_ta.on = 0;
    return room > 0 ? room : 0;
}
// ... v_train_ter 0 (a test's variant): the places as before - the soldiers' (army.c FILL) by region, the others the
// game's pick
internal int g_v_ta = -1;
#define TA_ON(idx) PV(idx, g_v_ta, 1)
// ... for place at: held to the territory of the type's producer nearest it (one on its land first); none there
// trains it now, or none known: the game's pick. *got: how many were ordered; the territory held to, TER_NONE none
internal unsigned train_near(ee_unit_mgr *um, int *req, ivec2 at, unsigned *got) {
    ee_player *pl = um ? player_of_unit_mgr(um) : NULL;
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    unsigned ter = pl && at.x >= 0 && TA_ON(idx) ? train_ter_for(pl, um, req[0], at, NULL) : TER_NONE;
    int n = ter != TER_NONE ? train_at(um, req, ter, NULL) : -1;
    *got = 0;
    if (n > 0) { *got = (unsigned)n; return ter; }
    hook_train_units(um, req, (uintptr_t)got);
    return TER_NONE;
}

internal void econ_install(const char *autotest_ini) {
    settings_load();
    if (autotest_ini) g_on_build_ask = census_build_ask;   // WHO DECIDES (tests)
    sites_install();
    // finer tuning, same for all difficulties ([ai_base] section; autotest may override)
    g_citizen_slack = g_set_ai[1].idle_citizen_slack;
    g_hoard_cap = g_set_ai[1].hoard_cap;
    g_hoard_cap_mineral = g_set_ai[1].hoard_cap_mineral;
    g_min_workforce = g_set_ai[1].min_workforce;
    g_wild_share = g_set_ai[1].wild_food_share;
    g_reserve_window_ms = g_set_ai[1].reserve_window_min * 60000;
    g_late_targets = SETTING_BITS(g_set_ai[1].late_targets);
    g_mineral_margin = g_set_ai[1].mineral_worker_margin;
    g_train_room = g_set_ai[1].train_room;
    g_idle_transports = g_set_ai[1].idle_transports;
    if (autotest_ini) {
        g_v_own_transports = ini_int("autotest", "v_own_transports", -1, autotest_ini);
    }
    g_train_queue = g_set_ai[1].train_queue;
    if (autotest_ini) g_v_train_queue = ini_int("autotest", "v_train_queue", -1, autotest_ini);
    if (autotest_ini) g_v_ta = ini_int("autotest", "v_train_ter", -1, autotest_ini);
    g_catch_ais = g_set_ai[1].catch_up_ais;
    if (autotest_ini) g_v_catch_ais = ini_int("autotest", "v_catch_up_ais", -1, autotest_ini);
    g_paid_upgrades = g_set_ai[1].paid_upgrades;
    if (autotest_ini) g_tech_log = ini_int("autotest", "tech_log", 0, autotest_ini);
    if (g_tech_log && build_is("aoc")) {   // AoC's vf6 takes an argument: the hook is the 2017 update's only yet
        if (g_log) fprintf(g_log, "# tech_log: free research not logged in this build\n");
    } else if (g_tech_log) {
        patch_tech_grant(hook_tech_grant);
    }
    g_sub_wait = g_set_ai[1].substitute_wait;
    g_cit_queue = g_set.citizen_queue;
    g_epoch_share = g_set_ai[1].epoch_share;
    g_food_floor = g_set_ai[1].food_floor;
    if (autotest_ini) {
        char vp[32];
        os_ini_get("autotest", "variant_players", "", vp, sizeof vp, autotest_ini);
        const char *bad;
        g_var_mask |= player_list(vp, &bad);
        if (bad && g_log) fprintf(g_log, "# variant: variant_players=%s - \"%s\" is no player number (players apart by +: 2+4)\n", vp, bad);
        g_v_copper = ini_int("autotest", "v_copper_plan", -1, autotest_ini);
        g_v_late = ini_int("autotest", "v_late_targets", -1, autotest_ini);
        g_v_hoard_mineral = ini_int("autotest", "v_hoard_cap_mineral", -1, autotest_ini);
        g_v_sub_wait = ini_int("autotest", "v_substitute_wait", -1, autotest_ini);
        if (g_var_mask && g_log)
            fprintf(g_log, "# variant: players %s play B: late_targets %d hoard_cap_mineral %d substitute_wait %d "
                    "(A: %d %d %d)\n", vp, g_v_late >= 0 ? g_v_late : g_late_targets, g_v_hoard_mineral >= 0 ? g_v_hoard_mineral :
                    g_hoard_cap_mineral, g_v_sub_wait >= 0 ? g_v_sub_wait : g_sub_wait, g_late_targets, g_hoard_cap_mineral,
                    g_sub_wait);
    }
    g_pay_hooked = patch_cp_pay(hook_pay);
    int timed = patch_epoch_time(hook_epoch_time);
    if (g_log) fprintf(g_log, "# epochs: the computer players' price %s, their research time %s\n", g_pay_hooked ? "a human's" : "NOT hooked", timed ? "a human's" : "NOT hooked");
    int ok = patch_cp_add_resource(hook_add_resource), of = 1;
    int human_ok = patch_human_stock_add(hook_stock_add);
    if (g_log) fprintf(g_log, "# income shares: the stock add hooked - computer players %d, humans %d\n", ok, human_ok);
    patch_place(hook_place_game);
    int up_ok = patch_epoch_upgrades(hook_epoch_upgrades, hook_epoch_upgrades_aoc);
    if (g_log) fprintf(g_log, "# paid upgrades: %d (hook %d)\n", g_paid_upgrades, up_ok);
    int catch_ok = patch_epoch_catch_up(hook_epoch_catch_up);
    if (g_log) fprintf(g_log, "# epoch catch-up hook: %d\n", catch_ok);
    int pop_ok = patch_pop_cap(hook_pop_cap, NULL);
    if (g_log) fprintf(g_log, "# population limit (easy/medium/hard): %s/%s/%s (hooks %d/3)\n", g_cfg[0].pop_follow ? "follows the humans" : "game limit",
                       g_cfg[1].pop_follow ? "follows the humans" : "game limit", g_cfg[2].pop_follow ? "follows the humans" : "game limit", pop_ok);
    ok += patch_train_units(hook_train_units, &of);
    town_set_id((ee_town *)g_ta_town, TA_ZONE);
    g_ta_hooked = patch_train_town(hook_train_town);   // TRAINED WHERE WANTED
    if (g_log) fprintf(g_log, "# economy hooks: %d/%d, trained where wanted %d\n", ok, of, g_ta_hooked);
}

// a new game (the game start hook, before persist_load restores g_bud): the last game's counts, times and slots go -
// the build fix's type slots filled up over a session, g_last_attack_time made a fake "# attack:" (and the chat line)
// at every game start, the income baselines of rates_update and gather_log came out negative
internal void econ_new_game(void) {
    memset(g_bud, 0, sizeof g_bud);
    memset(g_catch_seen, -1, sizeof g_catch_seen);
    memset(g_catch_n, 0, sizeof g_catch_n);
    memset(g_recovering, 0, sizeof g_recovering);
    memset(g_had_economy, 0, sizeof g_had_economy);
    memset(g_epoch_acc, 0, sizeof g_epoch_acc);
    memset(g_epoch_acc_ep, 0, sizeof g_epoch_acc_ep);
    memset(g_rate, 0, sizeof g_rate);
    memset(g_spend, 0, sizeof g_spend);
    memset(g_place, 0, sizeof g_place);
    memset(g_cen, 0, sizeof g_cen);
    memset(g_retry, 0, sizeof g_retry);
    memset(g_researched, 0, sizeof g_researched);
    memset(g_att, 0, sizeof g_att);
    memset(g_last_attack_time, 0, sizeof g_last_attack_time);
    memset(g_deco_done, 0, sizeof g_deco_done);
    memset(g_gather_income, 0, sizeof g_gather_income);
    memset(g_wood_want, 0, sizeof g_wood_want);
    memset(g_food_cap, 0, sizeof g_food_cap);
    memset(g_food_cap_t, 0, sizeof g_food_cap_t);
    memset(g_pull, 0, sizeof g_pull);
    memset(g_pull_t, 0, sizeof g_pull_t);
    memset(g_pull_seen, 0, sizeof g_pull_seen);
    memset(g_moved, 0, sizeof g_moved);
    memset(g_fields_open, 0, sizeof g_fields_open);
    memset(g_farm_hold, 0, sizeof g_farm_hold);
    prio_new_game();
    memset(g_field_at, 0, sizeof g_field_at);
    memset(g_field_n, 0, sizeof g_field_n);
    memset(g_mil, 0, sizeof g_mil);
    memset(g_save_since, 0, sizeof g_save_since);
    memset(g_cand, 0, sizeof g_cand);
    memset(g_noroom, 0, sizeof g_noroom);
    memset(g_queue_cut, 0, sizeof g_queue_cut);
    memset(g_train_leak, 0, sizeof g_train_leak);
}
