// THE FORCE BY TERRITORY - who stands where, played while the game's computer player is off ([ai_base] aoai_enabled = 1);
// the one force of armies.c does not run then. The player, 2026-11-14: "the single main force isnt the way anymore",
// then the territories' shares (produce.c SHARES: "100% is the full military force and the terriotories distribute
// that under each other"), then the pools: "we should also split the force into subcategories that are requested and
// asigned semiindependently, 1. main-force: unit vs unit 2. siege: building killers, distributed betwen territoris
// planing attacks ... 3. anti air ... 4, explorers a few fast moving units that scout unexplored lland", explorers
// "a temporary role before they are disbaned into the main army share again", and of the attack: "make it push on
// its own, no more attack timers, either its a good idea to attack or its not".
// Every SN_EVERY per AI, on the territory view and produce.c's shares:
//   STATIONS  - every land soldier of its has a station: a territory (where it stands, when it is new). THE MAIN
//               FORCE (soldiers that are no siege, ram or anti-air): a territory's share of them in soldiers; a
//               share worth fewer than SN_MIN goes to the neighbour with the largest (single soldiers hold nothing)
//               unless it is under attack. SIEGE (siege weapons, rams): among the territories planning an attack
//               (beside enemy buildings it knows, by their number) that have a share of the main force - never
//               alone; with no attack planned they stay where they are.
//               A share holds until the new one is off by a quarter, 2 at least (STEADY).
//   GIVING    - a territory with fewer stationed than its share (by a quarter, 2 at least, or by any under attack - those first)
//               is given soldiers of the nearest territories with more than theirs, territory by territory over
//               land: their station changes, they march. SN_MOVES a look.
//   ORDERS    - a soldier away from its station's place goes there (attack-move: it fights what it meets): the
//               middle of the enemy soldiers seen in the territory when there are any (an attack: its share is
//               there to meet it), else a Town Center, Capitol, Settlement or other building of its there, else
//               the territory's middle - with a neighbour's soldiers at peace staying there (territories.c THE
//               WATCH) a third of the way from their middle back to that place. Asked again when it stands idle elsewhere.
//   A PUSH    - no attack time: a territory it holds with SN_PUSH_MIN of the main force stationed, three quarters
//               of them there, beside a territory with enemy buildings: its soldiers and siege against what it
//               knows of the enemy at the nearest of those buildings (stage.c stage_foe: soldiers seen, defences,
//               the remembered) - from the bar (BUILD-UP: SN_PUSH to SN_BU_TOP) they go, attack-move at the building, on to the next when it is
//               down; under SN_BACK they come back to their station and SN_PUSH_WAIT passes before the next look.
//               No building left there: the push is over, the shares say where they stand next.
//   SCOUTS    - while it has land territories no unit of its ever stood in (on the land the scout stands on) up
//               to SN_SCOUTS of the main force, the fastest (of equally fast ones the one that sees furthest), go to the nearest of them one after the other (one
//               not reached in SN_SCOUT_GIVE_UP is given up); none left: they are the main force's again,
//               stationed where they stand, and none is taken for SN_SCOUT_REST.
//               A LOOK AGAIN (the player 2026-11-16: "the ai does it only at the start to uncover the map, but it should
//               after regularly scout neutral and enemy territory for changes"): a land territory it doesn't hold that
//               no unit of its has stood in for SN_RESCOUT is due again, as one never stood in (those first); one
//               given up is tried again after SN_RESCOUT too. What a scout sees there is what the AI knows of it: the
//               enemy buildings by territory are those in sight or remembered (attack.c seen_by), no longer every one
//               on ground it ever explored - a computer player has the whole map explored from the start.
//   PATROLS   - single soldiers of the main force at the patches of its own ground it has long had out of sight
//               (watch.c), patch after patch; the main force's again when none is left (below, [ai_base] fog_patrols (gone 2026-11-27: always on)).
//   A SCENARIO'S AI TOGGLES (the player 2026-11-16: "respecting the ai flags (aktiv, cheat, angreifen, etc)"; the
//               editor's player dialog and the trigger Set AI Toggle, player_ai_toggle): Attack off - no push, the
//               ones on are over; Explore off - no scouts, the ones out the main force's again. Active off: the game
//               calls no update of its at all (nor the mod's); Build/Repair and Gather: eeaimod.c rm_tick.
//   DEMOLITION - a territory it has taken (its own, no enemy building but walls left, no enemy soldier there, no push
//               from it) has the enemy's wall pieces and gates in it brought down, a low task: SN_DEMO of its idle
//               main force and siege stationed there at the piece nearest its place, one after the other (the player
//               2026-11-15: "after taking a territory the ai should "deconstruct" enemy walls in it as a low priorethy
//               task"). A fight there or a push from there takes them first.
//   COAST BATTERIES - its siege at rest at posts along the coasts of its front seas (below).
// Not here yet: anti-air, aircraft and ships by role (the player: "do it by role").
// "# stations:" a minute.
#define SN_EVERY 5000
// THE LIST HAS NO LIMIT (the player's stalemate save 2026-12-04: yellow's 1,450 land soldiers, its list held 1,024 - the
// other ~430 had no station, no push, no call: one followed stood on its tile at home for 16 minutes). The list and the
// scratch sized by it grow with the largest army (sn_room); a failed allocation keeps the list as long as it was.
internal void *sn_room(void *p, int *cap, int need, size_t sz) {
    if (need <= *cap) return p;
    int c = *cap ? *cap : 256;
    while (c < need) c *= 2;
    void *q = realloc(p, (size_t)c * sz);
    if (!q) return NULL;
    *cap = c;
    return q;
}
// the scratch p (a static pointer, its capacity p_cap beside it) at least need long: 0 when it can't be had
#define SN_SCRATCH(p, need) sn_scratch_((void **)&(p), &p##_cap, (need), sizeof *(p))
internal int sn_scratch_(void **p, int *cap, int need, size_t sz) { void *q = sn_room(*p, cap, need > 0 ? need : 1, sz); if (!q) return 0; *p = q; return 1; }
#define SN_MIN 3
#define SN_BAND 1 / 4             // STEADY: a share moves, a territory is short, from this much of it
#define SN_BAND_MIN 2            // ... soldiers at least
#define SN_MOVES 16
#define SN_NEAR 10
#define SN_REORDER 30000
#define SN_STILL 180000          // A STUCK ORDER: this long within SN_STILL_D tiles since its order
#define SN_STILL_D 4
#define SN_PUSH_MIN 6
#define SN_GIVE_STEPS 3          // territories a soldier is sent at most
#define SN_GIVE_STEPS_ATTACK 5   // ... to one under attack
#define SN_GROUP 4               // AS A GROUP: soldiers that march together at least
#define SN_GROUP_WAIT 45000      // ... or the first of them has waited this long
#define SN_GROUPS 64
#define SN_DEMO 3                // DEMOLITION: soldiers a territory sets at the enemy's walls in it at most
#define SN_STAY 180000           // a soldier given a station keeps it this long, but for an attack
#define SN_GROUP_MAX 160
#define SN_AA_BLD 20
#define SN_AA_SEEN 30
#define SN_AA_PER 10             // WITH THE PUSH'S SKY: an anti-air unit for this many soldiers gathering or pushing ...
#define SN_AA_MIN 2              // ... SN_AA_MIN at least (one alone is picked off) ...
#define SN_AA_OUT 1 / 2          // ... all of them together this much of its anti-air at most
#define SN_PUSH 1.5f
#define SN_BU_N 6                // BUILD-UP: its army and the enemy's known, a minute apart (the oldest SN_BU_SPAN ago)
#define SN_BACK 0.8f
#define SN_PUSH_LIGHT 2.5f       // THE LIGHT PUSH: in a stalemate (creep.c THE MODE) a push of the soldiers without a food price starts at this
#define SN_BACK_LIGHT 1.2f       // ... and is over below this
#define SN_GUARD_FREE 180000     // THE GUARD SET FREE: no enemy soldier seen this long
internal uint32_t g_sn_foe_t[PLAYER_SLOTS];   // ... the last look that saw one
internal uint8_t g_sn_alone[PLAYER_SLOTS];    // ... none seen so long now: pushes by the rules of before the mode too
internal int creep_mode(unsigned idx);   // creep.c
internal int sn_stale(unsigned idx) { return creep_mode(idx) && !g_sn_alone[pslot(idx)]; }   // THE MODE's limits on pushes
#define SN_PUSH_WAIT 120000
#define SN_CALL 240000           // THE CALL: how long the called gather before another call
#define SN_PUSHES 6
#define SN_SCOUTS 3
#define SN_SCOUT_GIVE_UP 180000
#define SN_SCOUT_REST 300000
#define SN_RESCOUT 600000       // A LOOK AGAIN: a territory it doesn't hold, this long after a unit of its last stood in it
#define SN_FORM_IN 16            // A STANDING FORMATION: a soldier within this of its patch is the formation's (farther: the march there)
#define SN_FORM_LOOK 60000       // ... looked for again after this
#define SN_FORM_AGAIN 20000      // ... laid out again at most this often
#define SN_FC 256                // ... territories a player remembers a patch for
enum { SNP_MAIN, SNP_SIEGE, SNP_AA, SNP_N };
struct sn_unit { ee_unit *u; int id; short ter; uint8_t pool, scout, post; int8_t stance0; uint32_t order_t, since, wait_t, moved_t, stash_t, still_t, run_t; ivec2 to, still, look; };   // run_t: THE RIDE, at the Wonder since then   // look: a patrol's patch (PATROLS; scout 3), since: taken then   // still: where it stood since still_t (A STUCK ORDER)   // stash_t: sent into a fortress then (THE RESERVE)   // wait_t: it waits for a group to march with since then (AS A GROUP)   // since: a scout's territory is its goal since then
#define SN_CITS 6                // THE BRIDGEHEAD: the citizens a push across takes along at most
#define SN_BH 8                  // ... the buildings it lays by the beach (A BASE OVER THERE)
#define SN_BH_JOIN 12            // ... a soldier new this near a production building of it joins the push
#define SN_BH_EVERY 10000        // ... one laid this often at most
#define SN_BH_PAY 180000         // ... one it can't build or pay this long: dropped
#define SN_LAST 1.0f             // THE LAST WORD: what is aboard, its losses planned for, judged at least this against the beach and the target
#define SN_LAST_WEAK 20000       // ... judged less this long: called off
#define SN_CALLED_OFF 600000     // ... then no push from that territory this long
struct sn_bh { int kind, type, state, bid; ee_unit *b; ivec2 p; uint32_t t; };   // kind 0 a tower, 1 a Hospital, 2 a Temple, 3 a production building, 4 a Town Center (else a Settlement); state 0 to lay (t: since), 1 going up, 2 standing, 3 dropped or destroyed
struct sn_push { short from, into; int on; int aid; uint32_t aid_t;   // aid: A VASSAL'S AID - the vassal it goes to help (0: none), its enemies seen there last at aid_t
                 uint32_t end_t; ivec2 at, mmid; int mn, mnear, start_n; uint32_t rg_t, rg_end, wc_t; ivec2 wc_at; int wc_n;   // REGROUP: gathering since rg_t (0: not), the last one ended at rg_end; HOLD AND CALL: held back at wc_at since wc_t (0: not), wc_n times so far;   // start_n: its soldiers when it set out (BEATEN); mn: its soldiers (no siege); mmid, mnear: the middle of their main body, how many there (THE SIEGE'S ESCORT, WITH THE MAIN BODY)
                 int esc, hands;   // A BREACH this look: its piece escorted (THE SIEGE'S ESCORT), its soldiers hitting it (HANDS AT THE WALL)
                 int aa_want, aa_go;   // WITH THE PUSH'S SKY: the anti-air it takes along, those sent with it this look
                 int across, left, over, waves, ships; unsigned from_land, to_land; ivec2 beach; uint32_t start_t, wave_t;   // ships: the transports of the wave setting out; waves: set out so far, wave_t: the next one waits for transports since then (ferry.c ONE WAVE AT A TIME); ACROSS: over the water - its lands, the beach; soldiers of it still on the land it left, and over on the other
                 uint32_t way_t; int breach, round_, straight; ivec2 wall; uint32_t near_t, force_t, wait, hold_t; int near_d; uint32_t ride_t, ride_go; ivec2 ride_at, near_at, near_mm;   // THE RIDE: called at ride_t, off at ride_go (0: gathering at ride_at); near_mm: THE COUNTDOWN's STUCK: where its body was then; hold_t: THE CLEARED GROUND is held since then   // STUCK: near_d the nearest its middle came to near_at (squared), at near_t; force_t: a breach THE WAY did not find, since then; wait: before the next push from there (0: SN_PUSH_WAIT)   // THE WAY: looked at way_t; breach: a wall to bring down at `wall`; the walk round and through, in cells
                 struct ex_unit cit[SN_CITS]; int ncit, cits_want, nbh, sup_oc, recruits; struct sn_bh bh[SN_BH]; uint32_t bh_t, weak_t, judge_t; float judge_r; ivec2 sup_at; };   // THE BRIDGEHEAD: its citizens ashore, how many it takes along, its buildings, the last laid; THE LAST WORD: judged too weak since weak_t, last at judge_t (judge_r); THE SQUADRON AHEAD: the water off its beach, that sea
// ACROSS (push_across, OFF): a push into a territory across the water - the ferry (ferry.c) carries its soldiers.
// MEASURED 2026-11-18 (head-to-head, mirrored, 12 seeds, both sides expand_across without the outposts): soldiers -21.6
// (se 4.2), kills -17.5 (7.8) - 159 pushes, 109 not carried over in 8 minutes; every one judged against nothing (an
// enemy home island it had never looked at: its towers and army unknown), 6 to 24 soldiers, the transports few and
// trained one by one (trips of 1 to 3). Then (the player: "the territory system has scouts, they should be able to use
// ferrys too"; "landings into hostile situations should be coordinated to arrive in parallel"): only into a territory a
// unit of its stood in lately (SCOUTS ACROSS bring them over), its transports gathered first and meeting off the beach
// (ferry.c GATHERED FIRST, TOGETHER) - soldiers -14.3 (3.8), kills +0.1 (9.2), losses +9.3 (6.9), razed +0.7 (0.65);
// 83 pushes: 35 not carried over in time, 23 losing, 5 claimed. Still more cost than gain: OFF. Why worse than
// landing.c's landings (the player: "look why its still worse than the old landings"): the push's soldiers went over one
// by one as they were trained (504 trips for 53 pushes, 196 with one soldier, 5.5 minutes from the first to the last),
// each late transport alone at the meeting point, which waited for trips still loading at home - and landing.c took the
// same soldiers and transports meanwhile. Now as a landing (ferry.c ONE WAVE AT A TIME, BOARD TOGETHER, the meeting
// point by crossing.c cx_meet), measured in the landings' place (v_landing=0 v_push_across=1 against the defaults, same
// test): trips of 8-12 mostly, but still soldiers -10.1 (4.2), kills -1.4 (7.3), losses +9.5 (7.4), razed -0.3 (0.4);
// 67 pushes, 39 not carried over in time, 2 claimed; of 248 trips 106 put off, 57 put on a beach under fire, 74 sunk.
// The landings themselves, against none (v_landing=0): soldiers +7.0 (4.4), kills +4.5 (6.4), razed -0.6 (0.3), and
// more held across the water without them (citizens off the home island 17.2 -> 24.6, buildings there 5.6 -> 8.0).
// Then what landing.c did and the pushes didn't (the player: "yes do that"): PLANNED FOR LOSSES, THE LAST WORD, THE
// SQUADRON AHEAD (squadrons.c), THE BRIDGEHEAD and A BASE OVER THERE (its citizens), and in ferry.c THE WHOLE PUSH FIRST
// (in places: IN PLACES) and THE TRANSPORTS HELD - the same test, 24 games: soldiers +8.9 (se 5.1), kills +9.7 (7.9),
// losses -7.6 (8.0), razed +0.0 (0.4); held at the end, the pushes against the landings: islands 1.33 against 1.15,
// citizens off the home island 25.2 against 16.2, miners there 8.8 against 6.4, drop sites 4.8 against 3.5, buildings 8.9
// against 6.1; territories cleared and claimed 11 against 4. 45 pushes, 24 still called off by THE LAST WORD (the first
// waves 17.4 of 24.7 soldiers on 2.1 transports, none on one), 11 not carried over in time, 9 losing; the bridgehead
// laid 12 towers, 8 production buildings, 4 Hospitals, 2 Temples, a town building - 16 of them standing at the end, 7
// destroyed. Better than landing.c in its place - the switch (landings off, pushes across on, the game's computer
// player off) the player's call; OFF until then. Aboard a
// unit is on no tile and leaves the look's list; put off it is new to it - so the ferry hands its passengers back here
// (sn_ferried) and a new one of them takes the push's territory as its station again
#define SN_JOIN 128
internal struct { int id; short ter; uint8_t scout; uint32_t t; } g_sn_join[PLAYER_SLOTS][SN_JOIN];
internal void sn_ferried(unsigned idx, ee_unit *u, int ter, int scout) {
    int k = 0;
    uint32_t now = game_time();
    for (int j = 1; j < SN_JOIN; j++) if (g_sn_join[pslot(idx)][j].t < g_sn_join[pslot(idx)][k].t) k = j;
    g_sn_join[pslot(idx)][k].id = unit_get_serial(u); g_sn_join[pslot(idx)][k].ter = (short)ter; g_sn_join[pslot(idx)][k].scout = (uint8_t)scout; g_sn_join[pslot(idx)][k].t = now ? now : 1;
}
// SCOUTS ACROSS (expand_across): a scout whose next territory lies across the water asks the ferry (trip kind 4) - one
// transport for it, a crossing that is no important one (ferry_safety: it waits for a safe sea)
#define SN_SX 4
internal struct { ee_unit *u; int id; unsigned from, to; ivec2 at; int ter; uint32_t t; } g_sn_sx[PLAYER_SLOTS][SN_SX];
struct sn_unit;
internal void sn_rejoin(unsigned idx, struct sn_unit *m);
internal int fy_push_transit(unsigned idx, int k);   // ferry.c: push k's soldiers the ferry has taken (to the shore, aboard)
internal int fy_scouts_out(unsigned idx, short *ter, int max);   // ferry.c: the territories its scouts are under way to with a trip
// A VASSAL'S AID (the player 2026-12-23, of taking a vassal others are fighting: "the ai taking on a vassal should be
// aware that it has to devend its vassal"): the force knew its own land and the enemy's only - a vassal was drawn into its
// lord's wars and stood in them alone (what helped allies before, ALLY AID, was the one force's and never measured). Every
// look of a lord: the enemy soldiers in the territories its vassals have buildings in, as either of the two sees them
// (a vassal tells its lord), against the vassal's own soldiers and defences there. More than the vassal can deal with
// (under SN_AID to one): the territory of its own with the shortest way there - soldiers for a push, quiet, no push from
// it, on the same land - sends them, as a push at the enemy soldiers there, judged together with the vassal's at SN_AID to
// one (less than a push's own bar: the vassal's buildings are on its side, and waiting for more loses them), THE CALL with it.
// What its own land needs stays: none is sent while a territory of its is being lost, and one with enemy soldiers in
// it sends nobody (sn_calm). There they follow the enemy about the vassal's land. Over: no enemy there for
// SN_AID_CLEAR, losing (SN_BACK), its own land being lost, no vassal of its any more. Over land only.
// A lord that sends nobody is thought less of: diplo.c THE UNEQUAL BURDEN counts for a vassal's lord as for an ally.
// "# stations: ... to the aid of" in the log.
#define SN_AID 1.2f
#define SN_AID_CLEAR 20000
#define SN_AID_MOVED 8   // the enemy there this far from where they were: the push's place moves with it
internal struct sn_aid { int foes, ter; ivec2 at; } g_sn_aid[PLAYER_SLOTS];   // this look's: by vassal
internal int g_sn_aid_v;   // sn_judge: for a push to this vassal's aid (0: any other)
internal unsigned g_sn_aids[PLAYER_SLOTS], g_sn_aided[PLAYER_SLOTS];   // pushes to a vassal's aid so far, over with the land clear
internal struct sn_st {
    uint32_t t, log_t, scout_off, step_t;   // scout_off: no scouts before then; step_t: THE NEXT GOAL AT ONCE
    int n;
    struct sn_unit *m;   // g_sn_list[idx]'s, set at every look (THE LIST HAS NO LIMIT)
    struct sn_push push[SN_PUSHES];
    short tc[PR_T];   // STEADY: the territories' shares in soldiers as of the last look
    uint32_t calm_t[PR_T];   // no push from that territory before then (its last push's end + wait) - its own: kept in the push's slot, the wait was lost when a later push took the slot over
    uint32_t res_t, res_out_t, res_in_t; unsigned res_in, res_out; ee_unit *res_last; int res_last_n, res_room, res_claim;   // THE RESERVE: its last look, the last fortress let out, the last load; soldiers in, out; the room spare and the training's claim at the last look
    int res_last_id;   // THE RESERVE: res_last's serial
    unsigned regroups, guarded, nbjoins;   // REGROUP: so far; ON GUARD: set to guard so far; THE NEIGHBOURS JOIN: of the joins those
    float bu_own[SN_BU_N], bu_foe[SN_BU_N], bar, bu_room, bu_grow, bu_bal; uint32_t bu_t, bu_look, bu_wait; int bu_n; unsigned bu_holds;   // BUILD-UP: the samples (0 the newest), the last bar and what made it; sampled last at bu_t; PATIENCE: the last look, the time the bar held pushes back since the last one started; bu_holds: looks a territory was so held, so far
    unsigned wc_holds, wc_on, wc_vain, wc_called;   // HOLD AND CALL so far: pushes held back, gone on, over all the same; soldiers called
    uint8_t agw[PR_T];   // THE ANTI-AIR'S GROUPS: the units each territory is to have, as of the last look
    unsigned aa_sent;   // WITH THE PUSH'S SKY so far: orders to anti-air units to go with a push
    unsigned pk_lost, pk_air, air_lost;   // ... its pushes' soldiers killed, by aircraft; all its soldiers killed by aircraft
    int aa_fr;   // ... this look: its anti-air given to the territories gathering for a push or pushing
    unsigned joins, held;   // TOGETHER: pushes joined by another territory's soldiers; groups held back from a fight for more
    unsigned moved, orders, pushes, won, lost, scouted, looks, breaches, groups, grouped, demos, stale, formed, gates; int due;   // looks: scouts' goals inside their territory (THROUGH THE TERRITORY)   // gates: siege set at an enemy gate (SIEGE AT THE GATES)   // formed: formations laid out at rest (A STANDING FORMATION)   // due: territories a scout goes to (A LOOK AGAIN)   // stale: orders taken for dead (A STUCK ORDER)   // demos: soldiers set at an enemy wall (DEMOLITION)   // groups: orders to several at once, grouped: the soldiers in them
    int need_on; ivec2 need_at;   // where the force meets the enemy next (sn_need_at)
    ivec2 esc_at; uint32_t esc_t; int esc_n, esc_fight; unsigned escorts, quarantined, cured;   // quarantined, cured: QUARANTINE's so far   // AN ESCORT: whom it follows (where), asked last then, how many; soldiers given so far
    uint32_t wg_t;    // THE COUNTDOWN: the force gathers since
    int wout;         // ... ALL OUT: 1 + the Wonder's territory (0: not)
    int wcount;       // ... the one whose countdown it has begun to gather for (1 + its territory)
    int call_there;   // TOGETHER, A CALL WHILE THEY COME: the most of the call's territory's soldiers there so far
    int call_r; uint32_t call_t; unsigned calls;   // THE CALL: the territory the others' soldiers gather in for a push, since then; calls so far
    uint8_t recall[PR_T]; unsigned recalls, opened;   // opened: ITS OWN WALL IN THE WAY's pieces taken down;   // THE CALL AFTER A LOST PUSH: that territory's push was lost, its next look calls first; calls so made
} g_sn[PLAYER_SLOTS];
internal struct sn_unit *g_sn_list[PLAYER_SLOTS]; internal int g_sn_lcap[PLAYER_SLOTS];   // THE LIST HAS NO LIMIT: each player's list, kept over a new game (its n 0)
// NO PUSH, AND WHY (the player 2026-12-02, at minute 210 of a stalemate: "yellow could clearly win if it actually
// comitted, why is nobody making a move?" - 1,011 soldiers in its home territory, the last push 35 minutes before, and
// the log said nothing): the last look's reason for each territory with SN_PUSH_MIN of the main force that did not
// push, logged with the minute's "# stations:" line.
internal struct { char s[768]; int o; } g_sn_np[PLAYER_SLOTS];
#define SN_NOPUSH(fmt, ...) do { if (g_sn_np[idx].o < (int)sizeof g_sn_np[idx].s - 80) \
    g_sn_np[idx].o += snprintf(g_sn_np[idx].s + g_sn_np[idx].o, sizeof g_sn_np[idx].s - (size_t)g_sn_np[idx].o, " | %d (%d soldiers): " fmt, r, ac[r], __VA_ARGS__); } while (0)
internal uint8_t g_sn_seen[PLAYER_SLOTS][PR_T];
internal uint32_t g_sn_look[PLAYER_SLOTS][PR_T];   // A LOOK AGAIN: when a unit of its last stood in each territory (or a scout gave it up)
internal uint32_t g_sn_dark_t[PLAYER_SLOTS][PR_T];   // A LOOK INSIDE: when a scout in it last found no ground there to explore
// a territory a scout goes to: never stood in, or with ground it hasn't explored (A LOOK INSIDE: explore.c - unless a
// scout in it found none to reach in the last SN_RESCOUT) (2: those first), or one it doesn't hold not stood in for
// SN_RESCOUT (1)
internal int sn_due(unsigned idx, int r, const struct tv_st *s, uint32_t now) {
    if (g_ter.t[r].water) return 0;
    if (!g_sn_seen[idx][r]) return 2;
    if (xp_ter_dark(idx, r) && (!g_sn_dark_t[idx][r] || now < g_sn_dark_t[idx][r] || now - g_sn_dark_t[idx][r] >= SN_RESCOUT)) return 2;
    return s->t[r].role == TVR_NONE && (now < g_sn_look[idx][r] || now - g_sn_look[idx][r] >= SN_RESCOUT);
}
internal struct st_side g_sn_own;
// TRAINING BY NEED's place with the game's computer player off (armies.c ar_need_pick: what to train is what adds most
// against the enemy there): a push's building, else the middle of the enemy soldiers in the territory of its with the
// most of them, else the enemy building it knows nearest the territory with the largest share. 0: none known.
internal int sn_need_at(unsigned idx, ivec2 *at) { *at = g_sn[pslot(idx)].need_at; return g_sn[pslot(idx)].need_on; }
// AN ESCORT (the player 2026-11-16, agreeing to it: a prophet's strike, holy.c, with soldiers beside it): asked again
// every look while it is wanted - n soldiers of the main force follow at (the prophet where it stands now), the
// nearest of territories not pushing and with no enemy soldiers in them, marked as scouts (scout 2: no share, no push
// takes them); SN_ESC_KEEP after the last ask they are the main force's again, stationed where they stand. They walk
// (a plain move) and stand their ground (stance 1) - the player 2026-11-16: "the escort also shoudlnt attack, except to
// defend the prophet": fight set (enemy soldiers by the prophet) they attack-move to it; let go, their stance is
// what it was. sn_escort_near: how many it has, how many of them within r of at (holy.c: the prophet waits for them)
#define SN_ESC_KEEP 10000
// IN THE REACH: a Hospital's area effect is a square, 2 tiles each way from its middle without upgrades (dbareaeffect.dat,
// EEAreaEffectTemplate::IsWithin in the AoC decompilation), the building 2 x 2 in it: the 12 tiles round its walls. Each
// of the sick has one of them by its number (all at one point 2.5 tiles out before: crowded, and out of the reach)
#define SN_HOSP_REACH 2.0f
#define SN_HOSP_K (AR_JIT / 2 * (AR_JIT + 1))   // ar_goal_at's order at the tile itself
// the sick are claimed at CLP_SURVIVE (claims.c): at the routine's the fights kept them - on a test every second sick
// soldier was refused its walk for 30 to 50 s, till it died, held by a strike
#define SN_QUAR_T 8000
internal int sn_quar_order(struct sn_st *z, struct sn_unit *m, int k, ivec2 d, uint32_t now) {
    ee_goal *g = ar_goal_at(d, k, 0);
    if (!g || !unit_goal(m->u, g, 0, 0x1F40)) return 0;
    m->order_t = now ? now : 1; m->to = d;
    z->orders++;
    return 1;
}
internal ivec2 sn_hosp_tile(ivec2 h, int n) {
    static const signed char o[12][2] = { { -2, -1 }, { 1, 0 }, { 0, -2 }, { -1, 1 }, { -2, 0 }, { 1, -1 }, { -1, -2 }, { 0, 1 }, { -2, -2 }, { 1, 1 }, { 1, -2 }, { -2, 1 } };
    n = (int)((unsigned)n % 12);
    return iv2(h.x + o[n][0], h.y + o[n][1]);
}
// A HOSPITAL FOR THE SICK: the plague takes 4 hit points a second of game time (measured) - a sick soldier reaches a cure place
// when its way there (SN_SICK_WAY longer than the straight line) takes no longer than it lives; SN_SICK_MIN that reach no
// finished Hospital ask build.c for one, by the middle of those near the first of them (SN_SICK_R)
#define SN_SICK_DMG 4.0f
#define SN_SICK_WAY 1.25f
#define SN_SICK_MIN 3
#define SN_SICK_R 20
#define SN_TEMPLE_R 9        // ... a Temple's reach from its middle (8 from its edge, without upgrades)
internal void sn_escort(unsigned idx, ivec2 at, int n, int fight, uint32_t now) { struct sn_st *z = &g_sn[pslot(idx)]; z->esc_at = at; z->esc_n = n; z->esc_fight = fight; z->esc_t = now ? now : 1; }
internal int sn_escort_near(unsigned idx, ivec2 at, int r, int *given) {
    struct sn_st *z = &g_sn[pslot(idx)];
    int nr = 0, n = 0;
    for (int i = 0; i < z->n; i++) {
        if (z->m[i].scout != 2 || !unit_same(z->m[i].u, z->m[i].id)) continue;   // by serial: holy.c asks between looks
        if (!unit_alive(z->m[i].u)) continue;
        n++; nr += ivec2_dist2(unit_get_tile(z->m[i].u), at) <= r * r;
    }
    *given = n;
    return nr;
}
internal int sn_prophet_escorted(unsigned idx) { int n = 0; sn_escort_near(idx, iv2(0, 0), 0, &n); return n > 0; }
// PROPHETS ACROSS (ferry.c): the escort on land (area_id's), up to max - aboard the prophet's transport with it; and the
// escort kept while the prophet is aboard (holy.c asks nothing of it meanwhile)
internal int sn_escort_units(unsigned idx, unsigned land, ee_unit **out, int max) {
    struct sn_st *z = &g_sn[pslot(idx)];
    int n = 0;
    for (int i = 0; i < z->n && n < max; i++) {
        struct sn_unit *m = &z->m[i];   // by serial first: ferry.c asks between looks
        if (m->scout == 2 && unit_same(m->u, m->id) && unit_alive(m->u) && unit_on_map(m->u) &&
            area_id(unit_get_tile(m->u), 2) == land) out[n++] = m->u;
    }
    return n;
}
internal void sn_escort_keep(unsigned idx, uint32_t now) { struct sn_st *z = &g_sn[pslot(idx)]; if (z->esc_t) z->esc_t = now ? now : 1; }
internal int sn_cmp(const void *a, const void *b);
// what the stations have u for as of their last look (defence.c MUSTER): 0 a station or none, 1 a scout, 2 an escort,
// 3 a patrol, 4 quarantined, 5 the creep's guard - z->m is sorted by serial at each look
internal int sn_scout_of(unsigned idx, ee_unit *u) {
    struct sn_st *z = &g_sn[pslot(idx)];
    struct sn_unit key = { .id = unit_get_serial(u) };
    struct sn_unit *o = z->n > 0 ? sim_bsearch(&key, z->m, (size_t)z->n, sizeof *z->m, sn_cmp) : NULL;
    return o && o->id == unit_get_serial(u) ? o->scout : 0;
}
internal int holy_prophets(unsigned idx);   // holy.c: its prophets (TEMPLE FIRST)
// THE WAY (the player 2026-11-15: "ai attacks dont cope well with walls yet. the attack should actual try to pathfind to
// the target. maybe 2 paths? on with walls and one ignoring them, if the path with wall is a larger detour the ai bring
// siege to destroy walls"): from a push's soldiers to its building two ways over the cells of armies.c's route search -
// one as if no enemy wall stood, one with every cell of a wall or gate it has seen shut. No wall on the first: nothing
// to do. The second no more than SN_ROUND times the first (and SN_ROUND_MORE cells): the walk round, which the game's
// own pathfinding takes by itself. Longer, or none: A BREACH - the first wall on the way through is what the push
// goes at: its siege (the soldiers too when it has none) attacks the piece, the rest stands by it; looked at again
// every SN_WAY_EVERY, so the next piece follows and the push goes on once the way is open.
// 1 a breach (*wall the piece's tile), 0 none; *round_, *straight the two ways in cells (0 none)
#define SN_ROUND 2
#define SN_ROUND_MORE 10
#define SN_WAY_EVERY 15000
#define SN_BREACH_KEEP 12       // THE SAME PIECE: a breach keeps its piece while it stands this near the new look's
#define SN_BREACH_HANDS 24      // HANDS AT THE WALL: of a push's soldiers at most this many hit its breach's piece
#define SN_HANDS_NEAR 10        // ... those within this of it
#define SN_RES_EVERY 10000      // THE RESERVE: a look
#define SN_RES_ROOM 5           // ... soldiers go in with this many places left on the map
#define SN_RES_BATCH 20         // ... this many a look
#define SN_RES_FOE 4            // ... or with this many enemy soldiers in a territory of its
// THE SIEGE'S ESCORT (the player 2026-11-16: "sometimes siege attacks completly alone, huge waste of resources, for
// pushes it should only funtionas attachment to a force"): in a push the siege goes to the middle of the push's
// soldiers (the main force), never to the building itself; at a breach it attacks the wall piece only with them within
// SN_SIEGE_NEAR of it; a push with fewer than SN_SIEGE_ESCORT soldiers left is over (siege counted as somebody before:
// the soldiers dead, the catapults went on alone); enemies in a territory of its: the siege goes at them only with
// SN_SIEGE_ESCORT soldiers stationed there, else it stands at the station's place
#define SN_SIEGE_ESCORT 3
#define SN_SIEGE_NEAR 12
// WITH THE MAIN BODY (the player 2026-12-07, his game at minute 99, P3's Basilisk Cannons selected: "the curently
// selected siege is not part of the push??"): the middle the siege went to was that of all the push's soldiers - 14 of
// them fighting at 149,131, the others stationed with it still at home round 187,102 (new ones, those on their way) -
// and the two cannons stood between, at 172,112, 25 tiles behind the fight with nobody about them. The middle is now
// that of its main body: of its soldiers, the one with the most others within SN_BODY_R (SN_BODY_TRY of them looked
// at, evenly; between equals the one nearer its building) and those within SN_BODY_R of it. Its other soldiers are
// "away" from there (NOT IN PARCELS: they come in groups), the escort at a gate those of the body.
// MEASURED 2026-12-07 on his save (zz_siege, minute 99.5 to 131, 12 runs: both AIs with it, both without, each alone;
// P2 has 7 to 50 soldiers, P3 the army): P3 with it 5 runs, without 6 - losses 239 against 324, kills 206 against 217,
// soldiers at the end 443 against 369, buildings razed 32 against 18, pushes won 2.6 / lost 0 against 1.8 / 1.0. In a
// replay its cannons stood with the fighting soldiers (minute 102: at 153,133 beside 46 fighting at 161,144).
#define SN_BODY_R 12
#define SN_BODY_TRY 48
internal int g_sn_body = 1, g_v_sn_body = -1;   // [autotest] v_siege_body: 0 the variant players' siege with the middle of all
#define SIEGE_BODY(idx) PV(idx, g_v_sn_body, g_sn_body)
// WITH THE PUSH'S SKY (the player 2026-12-07, his game at minute 81, P3's fighter/bombers strafing P2's push of 100 and
// more while its 22 anti-air units stood at home: "pushes dont take anti air awith them as support yet right? i noticed
// the ais pushes are helpless againt airplanes"): the anti-air stood at its stations whatever went on (ANTI-AIR below),
// and the fighters guard only its own ground (airguard.c INTERCEPT). Now, while it has seen enemy aircraft anywhere in
// the last 10 minutes (defence.c STRONG ANTI-AIR's sightings), its anti-air goes where its soldiers gather for a push:
// first the territories pushing over land and the one a call gathers in (THE CALL), then those planning an attack over
// land (the siege's: the next push starts there) - an anti-air unit for every SN_AA_PER soldiers stationed there,
// SN_AA_MIN at least, all together SN_AA_OUT of its anti-air at most (each tier its part of what is left), the rest
// shared out by its territories as before. There they stand at the rally with the soldiers; a push takes its
// territory's along, walking with its main body as its siege does (WITH THE MAIN BODY), to its point while it holds
// back (HOLD AND CALL). Once the push is over they are its stations' again. Every move of its anti-air is an
// attack-move, and it is on guard (ON GUARD, which left the anti-air out before): too slow to hunt aircraft down, it is
// to stay by its soldiers and shoot what comes at them (the player: "its not quick enough to hunt down airplanes, its
// job is tho stay near its army and protect").
// Not a strong escort (the player: "it dosnt need a strong ani air in the begining, just enough so it cant get picked
// off by airplanes over many minutes"). The first form gave it to a push only once it had started: of 15 wanted 2 were
// by its main body after 5 minutes, 14 after 10 - the push over by then; 6 games of his save with and 6 without, no
// difference. Also (the same variant): SN_AA_SEEN's territory - where enemy aircraft were last seen near its towns -
// came from defence.c g_aa_st, filled only while the game's computer player plays: with it off never, so no anti-air
// went there; now from strong anti-air's sighting too (g_aas seen_x/y), the newer of the two.
// MEASURED 2026-12-07 on his save (zz_air, minute 81 to 141, P3's fighter/bombers sweeping P2's land; 12 games with it,
// 12 without - both AIs either way): P2's push soldiers killed by aircraft 3.6 a game against 60, all its soldiers
// killed by aircraft 58 against 136, its soldiers at the end 353 against 289; P3's fighters lost on their sweeps 10.9
// against 4.5, the targets they brought down 26 against 53. P2 started fewer pushes (2.6 a game against 4.4; the two
// sets without differ as much, 5.3 and 3.5 - the gathering and the reasons for no push alike), won 74% of them against
// 68%.
internal int g_sn_aa = 1, g_v_sn_aa = -1;   // [autotest] v_push_aa: 0 the variant players' anti-air stays home
#define PUSH_AA(idx) PV(idx, g_v_sn_aa, g_sn_aa)
// REGROUP (the player 2026-12-07, the same game: "also the soilders didnt group properly, the units should try to stay
// together and regroup regularly, that makes them much more effective than spreading over the whole territory"): each
// soldier of a push went at its building on its own, attack-moving, and took on whatever it met - those who fought fell
// behind, those who didn't ran on, the new ones came after: one push strung out over the territory. Now a push whose
// main body (WITH THE MAIN BODY) holds fewer than SN_RG_START of its soldiers gathers: every soldier of it goes to the
// body's middle (attack-moving still, in formation as a group) until the body holds SN_RG_DONE of them, or SN_RG_MAX has
// passed (some can't come: in a fight, a long way off); then it goes on at its building, and gathers again no sooner
// than SN_RG_GAP later. Not across the water, not at a breach, not while it holds cleared ground; its STUCK clock stands
// meanwhile.
// MEASURED 2026-12-07 on his save (zz_siege, minute 99.5 to 131, 12 runs: both AIs with it, both without, each alone;
// P3 the army, P2 7 to 85 soldiers): P3 with it 6 runs, without 6 - losses 276 against 307, kills 217 against 220,
// soldiers at the end 377 against 368, buildings razed 12.2 against 8.5, pushes won 10 of 16 against 7 of 18 (lost 1
// against 3); of the soldiers that died, alone 36% against 40% (both AIs). 4 to 35 gatherings a run.
#define SN_RG_START 3 / 4
#define SN_RG_DONE 9 / 10
#define SN_RG_MAX 60000
#define SN_RG_GAP 30000
#define SN_RG_AT 6               // ... at the body's middle within this
internal int g_sn_rg = 1, g_v_sn_rg = -1;   // [autotest] v_push_regroup: 0 the variant players' pushes never gather
#define PUSH_REGROUP(idx) PV(idx, g_v_sn_rg, g_sn_rg)
// ON GUARD (the player 2026-12-07, with REGROUP: "probably also a good idea to make the ai's units default stance guard
// instead of agressive. that should stop the units from spreading out like that a bit"): a soldier or siege weapon new to
// the list in the game's default stance, aggressive (5: it runs after what it sees as far as it goes), is set to guard
// (2) - its orders take it where the stations want it, and it doesn't chase away from there. A stance another routine
// gives it (a scout's, a coast battery's post, a claim's) is set and given back by that routine as before.
// MEASURED 2026-12-07 on his save (zz_siege, minute 99.5 to 131, 12 runs: both AIs on guard, both not, each alone; P2
// defends with some 40 soldiers by its towers, P3 attacks with 400): the side defending killed far more on guard - P2
// 299 a run against 220 with P3 aggressive, 303 against 188 with P3 on guard, for 240 losses against 206 - the side
// attacking razed fewer buildings (P3 17.5 against 39.5) for about the same losses (270 against 263). With its pushes
// aggressive while they went on (guard at rest and while gathering) P3 razed 14.3 against 23.3 and lost 291 against
// 277: no better. Kept for its holding together (the player: "do 2").
#define SN_STANCE_AGGRESSIVE 5
#define SN_STANCE_GUARD 2
internal int g_sn_guard = 1, g_v_sn_guard = -1;   // [autotest] v_guard_stance: 0 the variant players' soldiers stay aggressive
#define ON_GUARD(idx) PV(idx, g_v_sn_guard, g_sn_guard)
// THE NEIGHBOURS JOIN (the player 2026-12-07, on ON GUARD's fewer buildings razed: "its maybe a hint that nerby devending
// forces should become part of pushes?"): a territory joined a push only through ONE PUSH A TARGET - when the building
// it would go at itself was the push's, and not during the wait after a push of its own; one beside the push's target
// with its own target elsewhere kept its soldiers home (aggressive, they had run at the enemy's buildings in sight; on
// guard they stand). Now a calm territory of its (no enemy soldiers in it, SN_PUSH_MIN of the main force at least) that
// borders the territory a push of its goes into over land, on the same land as the push's, joins it - its wait or
// target no matter - as ONE PUSH A TARGET's do: its soldiers stationed in the push's territory.
// MEASURED 2026-12-07 on his save (zz_siege, minute 99.5 to 131, 12 runs, ON GUARD and REGROUP on): P3, attacking, with
// it (6 runs) against without (5, one run the same as another) - razed 24 against 19, kills 222 against 236, losses 279
// against 270, soldiers at the end 408 against 397: within the noise (a loaded save's runs part by timing only). It
// joined in 3 of the 6; the runs with 42 and 6 joins were its best (razed some 50, losses some 210), one with 10 among
// its worst (losses 389). On without a clear gain - the player's call ("commit it as it is").
internal int g_sn_nbj = 1, g_v_sn_nbj = -1;   // [autotest] v_push_neighbours: 0 the variant players' neighbours stay home
#define PUSH_NEIGHBOURS(idx) PV(idx, g_v_sn_nbj, g_sn_nbj)
// BUILD-UP (the player 2026-12-07: "1.5 is mostly fine, it it leaves the ais pushes weak, depending on its econemy, free
// population limit, and an estimate if time is on its side, it would be good if the ai would try to buildup an
// overwelming force (2.0 or maybe even 4.0) instead of using the force imediatly"; 4.0 the top, his call): a push over
// land started at SN_PUSH judged against what it knew at its target - by the square law the measure is rooted from, a
// fight won at 1.5 costs the winner a quarter of its force, at 2 an eighth, at 4 three in a hundred, and the enemy near
// the target is not all it meets. Now the bar is SN_PUSH + (SN_BU_TOP - SN_PUSH) x w, w from 0 to 1 the least of what
// says waiting pays: ROOM (the share of its population limit still free: nothing from SN_BU_ROOM0 down, all from
// SN_BU_ROOM1 - a full army waiting builds nothing more), GROWTH (its land army's power, hit points x attack, against
// SN_BU_SPAN before: nothing if no more, all from SN_BU_GROW more - its economy turned into soldiers) and THE BALANCE
// (its army over the strongest enemy army it knows - intel.c's, seen in the last 10 minutes, as mass.c's wait weighs it:
// not the enemy's economy, which the AI does not see - against SN_BU_SPAN before: nothing from SN_BU_BAL worse, half the
// same, all from SN_BU_BAL better). PATIENCE: once the bar has held its pushes back SN_BU_PATIENT (looks where a
// territory was judged SN_PUSH or more, with its call, and under the bar - summed since its last push started) w falls to
// nothing at SN_BU_GIVEUP - no army sits for good (the player's stalemate of 2026-12-02). The first try counted from its
// last push started whatever held it: pushes come seldom (no enemy building beside, still gathering), so in a mirrored
// head-to-head (Continental, 4 AIs from epoch 2, 150 min, 12 games) the bar stood at 1.5 in 80% of the minutes, 86% of
// those by patience, and held back 9 pushes in all. Until SN_BU_SPAN has been looked at (a new game, a loaded save)
// growth and balance count half.
// MEASURED 2026-12-07 (the same head-to-head, mirrored, 12 seeds, 24 games, B v_push_buildup=0): even - B - A soldiers
// +1.6 (se 6.6), kills -10.5 (32.7), losses -8.4 (19.4), razed -2.4 (13.1), alive 0.00 (0.08). The bar stood above 1.5
// in 62% of the minutes (4.0 in 20%), at 1.5 mostly for an army not growing; it held pushes back in 515 looks of 48 AIs,
// most of them a few AIs' (median 1, the most 72): what starts a push is mostly decided before it (no enemy building
// beside, still gathering), and the judgement of one is mostly far over 4 or under 1.5. On the replays of his saves
// (zz_siege, zz_drip) it held back 4 in 24 runs. On without a shown gain - the player's call ("1 and 3": with judging
// pushes by the enemy that can reach the target in time next). Across the water the bar stays SN_PUSH (PLANNED FOR LOSSES and
// THE LAST WORD size those pushes); a push ends as before (SN_BACK). The minute's "# stations:" lines: the bar and why.
#define SN_BU_TOP 4.0f
#define SN_BU_ROOM0 0.05f
#define SN_BU_ROOM1 0.20f
#define SN_BU_GROW 0.15f
#define SN_BU_BAL 0.10f
#define SN_BU_SPAN 300000        // (SN_BU_N samples a minute apart)
#define SN_BU_PATIENT 480000
#define SN_BU_GIVEUP 720000
internal int g_sn_bu = 1, g_v_sn_bu = -1;   // [autotest] v_push_buildup: 0 the variant players push at SN_PUSH
#define PUSH_BUILDUP(idx) PV(idx, g_v_sn_bu, g_sn_bu)
internal float sn_lin(float x, float x0, float x1) { return x <= x0 ? 0.0f : x >= x1 ? 1.0f : (x - x0) / (x1 - x0); }
internal float sn_bar(ee_player *pl, unsigned idx, struct sn_st *z, int nn, uint32_t now) {
    float own = 0, foe[PLAYER_SLOTS] = { 0 }, top = 0;
    for (int i = 0; i < nn; i++) if (z->m[i].pool != SNP_AA) own += unit_power(z->m[i].u);
    struct intel *in = &g_intel[pslot(idx)];
    for (int k = 0; k < in->n; k++)
        if (in->r[k].kind == 1 && in->now - in->r[k].t <= 600000 && in->r[k].owner > 0 && in->r[k].owner < PLAYER_SLOTS)
            foe[in->r[k].owner] += (float)in->r[k].hp * in->r[k].att;
    for (int j = 1; j < PLAYER_SLOTS; j++) {
        void *pj = game_player(j);
        if (pj && is_enemy(pl, pj) && foe[j] > top) top = foe[j];
    }
    if (!z->bu_t || now < z->bu_t || now - z->bu_t >= 60000) {
        memmove(z->bu_own + 1, z->bu_own, (SN_BU_N - 1) * sizeof *z->bu_own);
        memmove(z->bu_foe + 1, z->bu_foe, (SN_BU_N - 1) * sizeof *z->bu_foe);
        z->bu_own[0] = own; z->bu_foe[0] = top;
        if (z->bu_n < SN_BU_N) z->bu_n++;
        z->bu_t = now ? now : 1;
    }
    int lim = unit_limit(pl), pop = player_population(pl, 1, 0), o = z->bu_n - 1;
    z->bu_room = lim > 0 ? (float)(lim - pop) / (float)lim : 0.0f;
    float w = sn_lin(z->bu_room, SN_BU_ROOM0, SN_BU_ROOM1), fg = 0.5f, fb = 0.5f;
    z->bu_grow = z->bu_bal = 0;
    if (z->bu_n == SN_BU_N && z->bu_own[o] > 0) {
        z->bu_grow = own / z->bu_own[o];
        fg = sn_lin(z->bu_grow, 1.0f, 1.0f + SN_BU_GROW);
        if (top > 0 && z->bu_foe[o] > 0) {
            z->bu_bal = (own / top) / (z->bu_own[o] / z->bu_foe[o]);
            fb = z->bu_bal <= 1.0f ? 0.5f * sn_lin(z->bu_bal, 1.0f - SN_BU_BAL, 1.0f) : 0.5f + 0.5f * sn_lin(z->bu_bal, 1.0f, 1.0f + SN_BU_BAL);
        }
    }
    if (fg < w) w = fg;
    if (fb < w) w = fb;
    w *= 1.0f - sn_lin((float)z->bu_wait, (float)SN_BU_PATIENT, (float)SN_BU_GIVEUP);
    return SN_PUSH + (SN_BU_TOP - SN_PUSH) * w;
}
// THE WHOLE TERRITORY (the player 2026-12-07, after BUILD-UP's measurement showed the bar seldom decides: "1 and 3" -
// judging pushes by the enemy that can reach the target in time - then, shown why pushes fail, "yes, go ahead"): a push
// over land was judged against the enemy within SG_FOE (20 tiles) of its first building (stage.c stage_foe: soldiers,
// the defences whose reach takes the building in), mostly one at the territory's edge - then it went on building by
// building and met the rest. In a mirrored head-to-head (Continental, 4 AIs from epoch 2, 150 min) 176 of 219 pushes
// ended "losing", a median 2.4 minutes after they started, 10 soldiers set out and 9 still there: judged at the start
// against a median 2 of the enemy (the building looked at under a minute before in 36 of 63 - not old knowledge), at
// the end against 8, a defence among them in 43 of 63 (6 soldiers judged 5.4, then 0.75 against one tower). IN TIME
// alone (the first try: stage_foe and the soldiers that walk to the first building within SN_REACH_T) counted more in 24
// of 117 pushes and changed nothing (24 games: kills -31, se 47; razed -11, se 17). Now the judgement before a push over
// land starts (alone and with THE CALL) is against what it knows of the whole territory it goes into - every defence
// there it has seen (seen_by: remembered buildings too), the defences elsewhere whose reach takes its first building in,
// the enemy's soldiers there (seen; with honest_vision remembered from cover.c's CV_MEMORY), and those on its land that
// walk to its first building within SN_REACH_T at their own speed (the straight line SN_REACH_WAY longer: the way
// round), up to SN_REACH_R tiles - sn_terr_foe. Pushes are sized to take the territory, not its first building. A push
// on its way is judged as before, and one across the water too (THE LAST WORD). The push's start line: the enemy
// counted, its defences, those coming in time; its end line: the enemy judged against at the end, its defences.
// MEASURED 2026-12-07 (the same head-to-head, 12 seeds mirrored, 24 games; B v_push_territory=0): fewer, bigger pushes
// that take more - A 57 pushes of 17 soldiers, B 184 of 13; claimed 26% against 9%, "losing" 72% against 82% - and
// the game even: B - A soldiers +4.7 (se 7.4), kills +0.3 (47.8), losses +16.9 (28.3), razed +10.5 (11.8). Its losing
// pushes still turned back about 3 minutes in, nearly whole (13 soldiers, then 11), against 10 of the enemy where 3
// were known: soldiers it had not seen come as it arrives. On - the player's call ("yes, commit it").
#define SN_REACH_T 45.0f         // seconds
#define SN_REACH_WAY 1.25f
#define SN_REACH_R 72
internal int g_sn_reach_n, g_sn_def_n;   // sn_terr_foe's last count of those coming in time, of the defences
internal int g_sn_whole = 1, g_v_sn_whole = -1;   // [autotest] v_push_territory: 0 the variant players judge by stage_foe
#define PUSH_WHOLE(idx) PV(idx, g_v_sn_whole, g_sn_whole)
// HOLD AND CALL (the player 2026-12-07, "yes, commit it and do the wait-and-call"): with THE WHOLE TERRITORY its losing
// pushes still turned back about 3 minutes in, nearly whole, against soldiers it had not seen - walked home, and THE
// CALL AFTER A LOST PUSH called the others to go again from there. Now a push over land judged under SN_BACK at its
// building (or a scenario's target) while it still has SN_WC_WHOLE of the most soldiers it had holds back instead - at
// the first point from its soldiers' middle toward its home's rally SN_WC_BACK tiles farther from the building and out
// of every enemy defence's reach it knows (work.c wk_danger; none: the rally) - and calls its quiet territories'
// soldiers there as THE CALL does (on its land, each keeping half its share): stationed in the push's territory, they
// are the push's. It goes on at the building once three quarters of its soldiers stand within SN_WC_AT of that point and
// it judges SN_PUSH or more there; it is over ("losing", the lost push's call as before) after SN_WC_MAX, or cut under
// SN_WC_BEATEN of the most it had. With nobody to call it is over at once, as before; SN_WC_TIMES holds a push at most.
// While it holds, its soldiers walk (no attack-move) to the point, it neither regroups nor counts as stuck.
// MEASURED 2026-12-07 (the same head-to-head, 12 seeds mirrored, 24 games; B v_push_wait_call=0): it held back 4 times
// (13 soldiers called), 3 went on - a push's start calls the quiet territories already (THE CALL ALWAYS), so there is
// seldom anybody left to call; the game within the noise (B - A kills +28.5, se 39.4; losses +25.8, 23.3; razed +6.5,
// 12.8; alive +0.10, 0.10). On for the right rule where it can - the player's call ("1, commit it").
#define SN_WC_WHOLE 0.7f
#define SN_WC_BACK 12
#define SN_WC_AT 10
#define SN_WC_MAX 180000
#define SN_WC_TIMES 2
#define SN_WC_BEATEN 0.5f       // ... over, cut under this share of the most it had (as BEATEN)
internal int g_sn_wc = 1, g_v_sn_wc = -1;   // [autotest] v_push_wait_call: 0 the variant players' losing pushes go home
#define PUSH_WAIT_CALL(idx) PV(idx, g_v_sn_wc, g_sn_wc)
// HOLD AND CALL's point: from mid toward home, SN_WC_BACK farther from b than mid is, on mid's land, out of reach
internal ivec2 sn_wc_point(unsigned idx, ivec2 mid, ivec2 b, ivec2 home) {
    float dx = (float)(home.x - mid.x), dy = (float)(home.y - mid.y), len = sqrtf(dx * dx + dy * dy), d0 = sqrtf((float)ivec2_dist2(mid, b));
    unsigned land = area_id(mid, 2);
    for (int t = 1; len > 0 && t <= (int)len; t++) {
        ivec2 q = iv2(mid.x + (int)(dx * (float)t / len), mid.y + (int)(dy * (float)t / len));
        if (sqrtf((float)ivec2_dist2(q, b)) < d0 + (float)SN_WC_BACK || (land && area_id(q, 2) != land) || wk_danger(idx, q)) continue;
        return q;
    }
    return home;
}
// HOLD AND CALL's call: the main force of its quiet territories on land (none pushing, no enemy soldiers in them), each
// keeping half its share, stationed in territory from (as THE CALL); how many
internal int sn_calm(const struct tv_terr *t);
internal int sn_wc_call(struct sn_st *z, const struct tv_st *s, int n, int nn, int *ac, int from, unsigned land, uint32_t now) {
    static short left[PR_T];
    for (int o = 0; o < n; o++) {
        int po = 0;
        for (int k = 0; k < SN_PUSHES; k++) po |= z->push[k].on && z->push[k].from == o;
        left[o] = (short)(o == from || po || g_ter.t[o].water || !sn_calm(&s->t[o]) ? 0 : ac[o] - (z->tc[o] + 1) / 2);
    }
    int nj = 0;
    for (int i = 0; i < nn; i++) {
        struct sn_unit *m = &z->m[i];
        if (m->pool != SNP_MAIN || m->scout || m->ter < 0 || m->ter >= n || left[m->ter] <= 0) continue;
        if (land && area_id(unit_get_tile(m->u), 2) != land) continue;
        left[m->ter]--; ac[m->ter]--; m->ter = (short)from; m->order_t = 0; m->moved_t = now ? now : 1; ac[from]++; z->moved++; nj++;
    }
    return nj;
}
// HOLD AND CALL at a push's look, judged ratio at its building b (its soldiers' middle mid, cn of them on the map): 1
// while it holds back (no end this look); 0 else - *end set when a hold is over in vain, else as before
internal int sn_wc(unsigned idx, struct sn_st *z, const struct tv_st *s, int n, int nn, int *ac, const ivec2 *rally, struct sn_push *p,
                   int cn, ivec2 mid, ivec2 b, float ratio, uint32_t now, const char **end) {
    int have = cn + p->left;
    if (p->wc_t) {
        int all = 0, there = 0;
        for (int i = 0; i < nn; i++) {
            if (z->m[i].ter != p->from || z->m[i].scout || z->m[i].pool == SNP_AA) continue;
            all++; there += ivec2_dist2(unit_get_tile(z->m[i].u), p->wc_at) <= SN_WC_AT * SN_WC_AT;
        }
        int on = ratio >= SN_PUSH && there * 4 >= all * 3;
        if (on || (float)have < SN_WC_BEATEN * (float)p->start_n || now < p->wc_t || now - p->wc_t >= SN_WC_MAX) {
            if (on) z->wc_on++;
            else { z->wc_vain++; *end = (float)have < SN_WC_BEATEN * (float)p->start_n ? "losing (beaten while it held back for more)" : "losing (held back for more in vain)"; }
            if (g_log) log_locked("# stations: P%u at %.1f min: the push from territory %d into %d %s after %.1f min held back - %d soldiers, %d of them there, judged %.2f\n",
                                  idx, now / 60000.0, p->from, p->into, on ? "goes on" : "is over", (now - p->wc_t) / 60000.0, all, there, (double)ratio);
            p->wc_t = 0;
            for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
            return 0;
        }
        return 1;
    }
    if (ratio >= SN_BACK || !PUSH_WAIT_CALL(idx) || p->across || p->wc_n >= SN_WC_TIMES || (float)have < SN_WC_WHOLE * (float)p->start_n || p->from < 0 || p->from >= n) return 0;
    int called = sn_wc_call(z, s, n, nn, ac, p->from, p->from_land, now);
    if (!called) return 0;
    p->wc_t = now ? now : 1; p->wc_n++; p->wc_at = sn_wc_point(idx, mid, b, rally[p->from]); p->rg_t = 0; p->breach = 0;
    z->wc_holds++; z->wc_called += (unsigned)called;
    for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
    if (g_log) log_locked("# stations: P%u at %.1f min: the push from territory %d into %d holds back at %d,%d - judged %.2f with %d of the %d it had - and calls %d soldiers\n",
                          idx, now / 60000.0, p->from, p->into, p->wc_at.x, p->wc_at.y, (double)ratio, have, p->start_n, called);
    return 1;
}
// SIEGE AT THE GATES (the player 2026-11-17: gates as the force's targets did nothing - "gates arent attacked by units
// automaticly (good, it would bind them for to long) ... ignored like other walls, but siege shoulkd take intrest in them
// and attack them directly"): a siege weapon in a push, or in a territory of its with enemies, attacks the nearest enemy
// gate it knows (seen or remembered, attack.c seen_by) within SN_GATE_R of it - escorted as THE SIEGE'S ESCORT has it:
// the push's soldiers within SN_SIEGE_NEAR, SN_SIEGE_ESCORT stationed in the territory. The soldiers leave gates alone.
#define SN_GATE_R 12
// RAMS AT THE TOWERS ([autotest] v_ram_towers 1, 0 none; the player 2026-11-19, his game: "the ai isnt using the samsons
// effectivly, clearing towers is one of its best use. both player have some samsons on p2 homeisland, but both stand
// just around"): outside a push the siege had nothing to do but gates and walls, and stood in its formation however near
// an enemy tower stood. The rams (UTR_RAM: the Sampson too) of a territory not pushing - SN_RAM_MIN of them at least -
// go together at the enemy building nearest their middle within SN_RAM_R on their land that it knows (seen_by): a
// defence first, else any but a wall, where no enemy soldier it knows stands within SN_RAM_SAFE (a ram can't hit one:
// the soldiers' business); they stay on it until it is down, then the next. Measured with armies.c's SIEGE WITH A
// PURPOSE (its note): no cost shown, never 3 rams together in those test games; on.
// RAMS WITH THE SOLDIERS (v_ram_towers 2; the player 2026-11-19, his game again: "the ai is still to conservative with
// its rams ... they stay mostly in the back when they should clear towers and building with the other soilders, they
// also look somewhat undecided"): at 109 min 15 of P2's rams stood idle or walking 5-9 tiles from a P3 tower its
// soldiers were hitting, and at one building they were sent again 8 times in 40 s (15, 6, 2, 3, 2, 3, 1, 1). Three
// causes: a building was left alone with any enemy soldier known near it - the citizens' raiders_known, one seen or
// remembered from the last 3 minutes whose reach takes the building in, the enemy's own rams too (P3 had 80) - which in
// a fight is always; a pushing territory's rams walked behind its soldiers (THE SIEGE'S ESCORT) and never hit one; a
// look that found no building let the formation or the enemy soldiers' middle take back the rams already on one. Now
// a building is the rams' with SN_SIEGE_ESCORT soldiers of the player within SN_RAM_ESC of it - they fight what stands
// there, the rams are their attachment - pushing or not, a single ram too; without them, as before, only SN_RAM_MIN
// rams together and with no enemy that can hurt a ram (a ram can't) in sight within SN_RAM_SAFE, and not in a push. A
// ram at an enemy building stays on it whatever the look finds; a defence first, then the one rams of its are on.
// Siege Towers and Trojan Horses (rams without an attack) are no rams here. MEASURED 2026-11-19 (head-to-head,
// Continental, 4 AIs from epoch 2 - the Sampson's -, 120 min, seeds 2-14 mirrored, 24 games; the island test from
// epoch 5 gives no ram an order; B as before, v_ram_towers=1): even - B - A alive -0.10 then +0.00 (se 0.19, 0.17),
// soldiers -9.1 then +10.8 (18.0, 12.1), razed -7.8 then +18.3 (30.4, 21.0) over 10 and 14 games; the games where A's
// rams were sent 5 times or more: A 6 won, 1 lost, 4 neither (a side ahead pushes, and its rams with it - no proof).
// The old way's rams got an order in 3 of the 24 games. On: the player's call ("to conservative").
#define SN_RAM_MIN 3
#define SN_RAM_R 30
#define SN_RAM_SAFE 8
#define SN_RAM_ESC 10
internal int g_sn_rams = 2, g_v_sn_rams = -1;
// FOES AT THE BORDER and THE CALL AFTER A LOST PUSH (the player 2026-12-02, his stalemate at minute 210: "yellow
// could clearly win if it actually comitted, why is nobody making a move?"). The save of it (zz_stalemate, minutes
// 234-260): yellow's home territory, 580-770 of its 1,300 soldiers, was "enemy soldiers in it" at every look but one,
// counted from magenta's soldiers in magenta's own land within TV_NEAR of yellow's (territories.c counts an enemy
// soldier for every territory that near, for the defence: a fight knows no border), so it never pushed; magenta's two
// territories the same. The one push that started (minute 238, ~600 soldiers alone, judged 1.5 against what it saw)
// ended "losing" (0.78) after 13 minutes, with ~500 of yellow's soldiers in its other territories.
// FOES AT THE BORDER: only enemy soldiers inside a territory (territories.c fin) hold a push from it, or its call's
// soldiers back; being lost (TV_UNSAFE) still does. THE CALL AFTER A LOST PUSH: a push over by "losing" has its
// territory's next look call its quiet territories' soldiers (THE CALL) however it judges alone - at once, its push's
// wait running meanwhile -, and push again only with them, judged anew. AHEAD: a soldier nearer the push's target than
// its home's rally counts as there (the first try: "still gathering" for 15 minutes with 500 of 750 not counted there).
// Measured on that save (minutes 235-260, 2 runs each): yellow pushed at once instead of never, and lost about as
// many soldiers for more kills (on one HEAD 173-214 lost for 30-35 kills); why its pushes there go badly is not known
// yet - a search over the walkable tiles (2026-12-04) found an open way to magenta's buildings, no wall on it. THE
// CALL AFTER A LOST PUSH did not fire in those runs: untested. The player: "1 and 2 sound like the more corect
// behavior, that the pushes themself ended in disasdter here is a difrent problem" - on.
internal int sn_calm(const struct tv_terr *t) { return t->state == TV_QUIET || (t->state == TV_FOES && !t->fin); }
#define RAM_TOWERS(idx) PV(idx, g_v_sn_rams, g_sn_rams)
// TOGETHER (the player 2026-12-06, watching his game at minute 134: "the ai isnt building up an army but instead drip
// feeds its units into the fight again"): P2 had 189 soldiers in ten territories and three pushes of 13, 22 and 21 into
// the same territory, P3 two more there; each push weighed only its own territory's soldiers (THE CALL only when they
// were judged too few), sized by what it saw at the target, and new soldiers went to the fights as they came, in
// groups of 3 and 7. Three rules (one switch for the measurement, [autotest] v_push_together):
// - ONE PUSH A TARGET: a calm territory whose target has a push of its on (over land) starts none of its own - its
//   soldiers join that one (stationed in the push's territory, they go at its building as one group);
// - THE CALL ALWAYS: a push calls the main force of its quiet territories (each keeping half its share) whatever its
//   own soldiers are judged - the whole force of the region goes, not what looks just enough; a call gathering for
//   another territory still lets one strong enough alone go;
// - NOT IN PARCELS: soldiers on their way to a fight from another territory (enemy soldiers in their station's
//   territory, or a push more than SN_JOIN_FAR tiles from its soldiers' middle) go in groups of SN_FIGHT_GROUP, or
//   after SN_FIGHT_WAIT - not at once one by one.
// MEASURED 2026-12-07 on the player's game (zz_drip, minute 134, P2 and P3 at war, his P1 idle), minutes 134-171,
// 3 seeds each of both with, both without, and each alone with: an AI with - without, kills 261 / 337 and losses 267 /
// 341 from minute 150 to 170, soldiers at the end 451 / 384, pushes 0.5 / 1.5 (won 0.2 / 0, lost 0.1 / 1.0), its
// soldiers dead alone 25% / 24%; one with against one without in the same game about even (kills 1697 / 1706,
// losses 1746 / 1725 over the six). A head-to-head from epoch 5 (Continental 101, 4 AIs, 60 min, 12 games mirrored)
// had armies of about 14 and nothing to tell: soldiers -1.3 (se 1.8), kills +1.9 (8.5), losses -3.6 (11.2).
#define SN_FIGHT_GROUP 8
#define SN_FIGHT_WAIT 60000
#define SN_JOIN_FAR 20
// A CALL WHILE THEY COME (the first runs of TOGETHER on the player's save: territory 13 called 92 soldiers, 18 of 120
// were there when the call's SN_CALL ran out, the shares took them back, and no push started in 25 minutes - a call
// on every push only gathered and scattered): with TOGETHER a call lasts while more of them arrive - each look with
// more there than ever before starts its SN_CALL afresh - and ends as its push starts.
internal int g_sn_tog = 1, g_v_sn_tog = -1;
#define PUSH_TOGETHER(idx) PV(idx, g_v_sn_tog, g_sn_tog)
internal int sn_is_ram(ee_unit *u) { ee_unit_type *td = unit_get_type_data(u); return td && ut_role(unit_type_get_id(td), UTR_RAM) && unit_type_get_attack(td) > 0; }   // not a Siege Tower, a Trojan Horse (no attack)
// an enemy of pl that can hurt a ram in sight within r of p (soldiers, ships by the shore; no rams, no citizens)
internal int sn_ram_foes(ee_player *pl, ivec2 p, int r) {
    for (struct grid_it it = grid_it_box(p.x, p.y, r, 1); grid_it_next(&it); ) {
        int fam = unit_type_get_class_id(it.td), t = unit_type_get_id(it.td);
        if ((fam != CLS_LAND && fam != CLS_NAVAL) || is_citizen_type(t) || ut_role(t, UTR_RAM) || unit_type_get_attack(it.td) <= 0 || !unit_alive(it.u)) continue;
        ee_player *o = unit_get_owner(it.u);
        if (o && player_get_index(o) > 0 && is_enemy(pl, o) && seen_by(it.u, pl)) return 1;
    }
    return 0;
}
// the enemy building u is a ram's target already
internal int sn_ram_at(ee_player *pl, ee_unit *u) {
    ee_goal *cg = unit_get_goal(u);
    ee_unit *tg = cg && goal_is_attack(cg) ? goal_get_target(cg) : NULL;
    if (!tg || !unit_alive(tg) || !unit_get_owner(tg) || !is_enemy(pl, unit_get_owner(tg))) return 0;
    ee_unit_type *td = unit_get_type_data(tg);
    int f = td ? unit_type_get_class_id(td) : 0;
    return class_is_building(f);
}
// the rams of territory r at the building nearest their middle: how many sent; done[] marks those it orders and those
// at a building already (RAMS WITH THE SOLDIERS: the stations leave them there). pushing: r's push is on. wu: the Wonder
// that push goes for (NULL none) - with its soldiers at it the rams' before any tower, those at another building too
internal int sn_way_piece(ee_player *pl, ivec2 from, ivec2 to, ee_unit **first_, ivec2 *at);   // ITS OWN WALL IN THE WAY
internal int sn_attack_piece(ee_player *pl, ee_unit *u, ee_unit *target);   // below
internal int sn_rams(ee_player *pl, unsigned idx, struct sn_st *z, int nn, int r, int pushing, ee_unit *wu, uint8_t *done, uint32_t now) {
    static int *ri, ri_cap;
    static ivec2 *sp; static int sp_cap;   // RAMS WITH THE SOLDIERS: the soldiers' tiles
    static ee_unit **on; static int on_cap;
    if (!SN_SCRATCH(ri, nn) || !SN_SCRATCH(sp, nn) || !SN_SCRATCH(on, nn)) return 0;
    int nr = 0, ns = 0, non = 0, with = RAM_TOWERS(idx) == 2;
    long sx = 0, sy = 0;
    for (int i = 0; i < nn; i++) {
        struct sn_unit *m = &z->m[i];
        if (with && m->pool == SNP_MAIN && !m->scout && unit_on_map(m->u) && unit_alive(m->u)) sp[ns++] = unit_get_tile(m->u);
        if (m->ter != r || m->scout || m->pool != SNP_SIEGE || !sn_is_ram(m->u) || !unit_on_map(m->u) || !unit_alive(m->u) || !cl_may(m->u, CLP_ROUTINE, CLW_STATION)) continue;
        if (with && sn_ram_at(pl, m->u)) {   // at a building: on it till it is down
            done[i] = 1;
            ee_goal *cg = unit_get_goal(m->u);
            on[non++] = goal_get_target(cg);
        }
        ri[nr++] = i; sx += unit_get_x(m->u); sy += unit_get_y(m->u);
    }
    if (nr < 1 || (!with && (nr < SN_RAM_MIN || pushing))) return 0;
    ivec2 c = iv2((int)(sx / nr), (int)(sy / nr));
    ee_unit *best = NULL;
    int bd = 0x7FFFFFFF, besc = 0;
    for (struct grid_it it = grid_it_box(c.x, c.y, SN_RAM_R, 1); grid_it_next(&it); ) {
        ee_player *o = unit_get_owner(it.u);
        int fam = unit_type_get_class_id(it.td), t = unit_type_get_id(it.td);
        if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || (!class_is_building(fam)) || is_wall(t) || !unit_alive(it.u) || !seen_by(it.u, pl)) continue;
        ivec2 q = unit_get_tile(it.u);
        if (ivec2_dist2(q, c) > SN_RAM_R * SN_RAM_R) continue;
        unsigned land = area_id(q, 2);
        int nl = 0;   // its rams on the building's land
        for (int k = 0; k < nr; k++) nl += area_id(unit_get_tile(z->m[ri[k]].u), 2) == land;
        if (!nl) continue;
        float rg, at;
        int dfc = defence_stats(it.u, &rg, &at), d = ivec2_dist2(q, c) - (dfc ? 1 << 22 : 0), esc = 0;   // a defence first
        for (int k = 0; k < non; k++) if (on[k] == it.u) { d -= 1 << 20; break; }   // ... then the one rams are on
        if (it.u == wu) d -= 1 << 24;   // the Wonder
        if (d >= bd) continue;
        if (with) for (int k = 0; k < ns && esc < SN_SIEGE_ESCORT; k++) esc += ivec2_dist2(sp[k], q) <= SN_RAM_ESC * SN_RAM_ESC;
        if (esc < SN_SIEGE_ESCORT) {   // alone: as RAMS AT THE TOWERS
            if (it.u == wu) continue;
            if (pushing || nl < SN_RAM_MIN) continue;
            if (with ? sn_ram_foes(pl, q, SN_RAM_SAFE) : raiders_known(pl, q, SN_RAM_SAFE)) continue;
        }
        bd = d; best = it.u; besc = esc >= SN_SIEGE_ESCORT;
    }
    if (!best) return 0;
    unsigned land = area_id(unit_get_tile(best), 2);
    // BEHIND A WALL (2026-12-17, the Wonder walled in): twelve rams sent every 6 s for a minute at a tower inside the ring,
    // none of them ever there - they go at an enemy's wall in their way first
    ee_unit *piece = NULL;
    ivec2 pat = iv2(0, 0), lead = c;
    for (int k = 0, ld = 0x7FFFFFFF; k < nr; k++) {
        ivec2 q = unit_get_tile(z->m[ri[k]].u);
        if (area_id(q, 2) == land && ivec2_dist2(q, unit_get_tile(best)) < ld) { ld = ivec2_dist2(q, unit_get_tile(best)); lead = q; }
    }
    if (sn_way_piece(pl, lead, unit_get_tile(best), &piece, &pat) != 1 || unit_get_owner(piece) == pl || !seen_by(piece, pl)) piece = NULL;
    int sent = 0;
    for (int k = 0; k < nr; k++) {
        struct sn_unit *m = &z->m[ri[k]];
        if (area_id(unit_get_tile(m->u), 2) != land) continue;
        done[ri[k]] = 1;
        ee_goal *cg = unit_get_goal(m->u);
        if (piece) {
            ee_unit *tg = cg && goal_is_attack(cg) ? goal_get_target(cg) : NULL;
            int at = tg && unit_alive(tg) && unit_get_type_data(tg) && is_wall(unit_type_id(tg)) && ivec2_dist2(unit_get_tile(tg), pat) <= 6 * 6;   // at a piece by it: till it is down
            if (!at && sn_attack_piece(pl, m->u, piece)) { m->order_t = now ? now : 1; m->to = pat; m->wait_t = 0; z->orders++; sent++; }
            continue;
        }
        if (best == wu ? cg && goal_is_attack(cg) && goal_get_target(cg) == wu : sn_ram_at(pl, m->u)) continue;   // at a building already
        ee_goal *g = goal_attack(m->u, best);
        if (g && unit_goal(m->u, g, 0, 0x1F40)) { m->order_t = now ? now : 1; m->to = unit_get_tile(best); m->wait_t = 0; z->orders++; sent++; }
    }
    if (sent && g_log) log_locked("# stations: P%u at %.1f min: %d rams of territory %d at the enemy's %s (type %d) at %d,%d%s%s%s\n", idx, now / 60000.0, sent, r,
                                  best == wu ? "Wonder" : bd < -(1 << 21) ? "defence" : "building", unit_type_id(best), unit_get_x(best), unit_get_y(best),
                                  besc ? ", with its soldiers" : "", pushing ? " (pushing)" : "", piece ? " - the wall in their way first" : "");
    return sent;
}
#define SN_RES_ODDS 3           // ... unless its soldiers stationed there are this many times as many
#define SN_RES_LOOK 120         // ... at most this many a look (several Fortresses)
#define SN_RES_AHEAD 2          // ... Fortress room wanted ahead: this many units per production building
#define SN_RES_AGAIN 60000      // ... and nobody goes in for this long after
#define SN_RES_TER_MIN 20       // BY TERRITORY: a territory's stash worth fewer than this goes to its neighbour with the most
#define SN_RES_WALK 180000      // THE LOADS: one not inside this long after its order never arrived
#define SN_RES_HP 60            // BY TERRITORY: a soldier under this share of its hit points (percent) goes in no Fortress
#define SN_RES_OUT_R 4          // ... a soldier new this near a Fortress of the reserve came out of it: that territory's
#define SN_HOLD 600000          // THE CLEARED GROUND: held this long at most
#define SN_STUCK 120000        // STUCK: no nearer to its building for this long
#define SN_STUCK_AT 14          // ... and further from it than this (tiles): at it, it fights
#define SN_STUCK_WALL 12        // the enemy wall to breach then: within this of its soldiers
#define SN_STUCK_WAIT 600000    // none: before that territory pushes again
#define SN_BEATEN 0.5f          // BEATEN: stuck with fewer than this share of the most soldiers it had
// A SCENARIO'S TARGETS (scen_targets.c: the trigger Modify AI Military Target's lists): an attack target's territory is where
// a push goes first, at the target (a unit's tile, an area's point; an area reached - SN_TARGET_AT - is pushed as any
// other: its buildings, or the ground held), and of the neighbours of a territory that may push the one nearest an
// attack target is taken when none holds one - the way there; a defend target's territory has at least SN_DEFEND
// percent of the main force (shared by the defend targets), from the territories with the largest shares
#define SN_TARGETS 32
#define SN_TARGET_AT 8
#define SN_DEFEND 40
// THE COUNTDOWN (wonders.c: an enemy side's Wonders win in so many seconds): every push goes straight into the territory of
// the Wonder picked - over whatever lies between, across the water without a look first -, those elsewhere on its land are
// called off, and what a push needs at its start and while it fights falls with the time left (wn_bar): wbar below 1 no
// holding back for more (HOLD AND CALL), at 0 the territories with enemies beside them send theirs too. Within
// SN_WONDER_AT of it the soldiers go at the Wonder itself, those fighting a unit aside.
// TOGETHER: until wbar is 0 one push at a time, the whole force: all its quiet territories give theirs (THE CALL, no
// half kept) to the one with the shortest way to the Wonder, and the push starts from there once half of them are there,
// enemies beside it or not, and they are a third of its main force on that land - the first try, each from where it
// stood, went strung out over 100 tiles of the enemy's towns and was worn down in pieces, 59 tiles short of it. They
// gather for SN_WONDER_CALL at most (a territory 80 tiles away from most of them: 4 minutes let the shares take them back).
// Its way can lead far round: STUCK is a push whose main body has not moved SN_WONDER_MOVE tiles, however far it is, and
// it isn't called off for it (a body of 200 held by the enemy's army was, and that territory waited 10 minutes): every
// order is given again. Regrouping SN_WONDER_GAP apart. ALL OUT: while it runs its soldiers are committed (stage.c
// stage_committed: the wounded fight on, nothing holds them back).
#define SN_WONDER_AT 14
#define SN_WONDER_CALL 480000
#define SN_WONDER_MOVE 8
#define SN_WONDER_GAP 150000
// THE RIDE (the player 2026-12-16, "yes, work on the answer to enemy wonders"): the push at the Wonder fights its way
// there and wears out on the towns before it - it never touched one. With the way open to its body (an enemy's wall in it:
// a breach first) its fast soldiers (cavalry) leave it together while the others keep the enemy busy: they gather at
// its body, ride past everything (a walk, over every other order: claims.c, else counter-fire took them off it 25-60
// tiles short), and hit the Wonder alone - 30 heavy cavalry bring one of 3500 hit points down in 45 s. Another ride
// with the fresh ones every SN_RIDE_EVERY.
// MEASURED 2026-12-16 (zz_drip, the 30 minutes given: tests/scenarios/wonders.eeai, countdowns broken): without it 0 of 6;
// with it 9 of 16 (5 of 6, then 4 of 10), between minute 10 and 20 of the countdown. The whole force walking past everything 0 of 6 (worse losses), rides of 30 that
// set out as they were, no claim 0 of 6. The weaker side against the stronger one's Wonders (wonders_far.eeai): 0 of 6
// all ways - the towers there kill the riders 20 tiles before it; foot soldiers along (90) and breaking the walls the
// ride met helped neither (3 of 6 near, 0 of 6 far).
#define SN_RIDE_SPEED 0.7f     // its soldiers at least this fast
#define SN_RIDE_N 60           // ... this many of them
#define SN_RIDE_LATE 30        // ... in the last SN_RIDE_HURRY s, or within SN_RIDE_NEAR of the Wonder; in the last SN_RIDE_LAST SN_RIDE_FEW
#define SN_RIDE_FEW 5
#define SN_RIDE_HURRY 300
#define SN_RIDE_LAST 120
#define SN_RIDE_NEAR 40
#define SN_RIDE_FROM 90        // no farther than this from the Wonder
#define SN_RIDE_BODY 30        // the riders within this of the push's body
#define SN_RIDE_HP 50          // ... with this percent of their hit points
#define SN_RIDE_FIGHT 14       // enemies this near the body: it is in its fight
#define SN_RIDE_GATHER 10      // 7 of 10 riders this near the start, or SN_RIDE_MUSTER: off
#define SN_RIDE_MUSTER 40000
#define SN_RIDE_EVERY 90000
#define SN_RIDE_END 360000     // a rider is the push's again after this
// the way from territory to over the land's territories to each (their middles' distances added up; 1e9: none)
internal void sn_ways(int to, int n, float *d) {
    static uint8_t done[PR_T];
    for (int i = 0; i < n; i++) { d[i] = 1e9f; done[i] = 0; }
    if (to >= 0 && to < n) d[to] = 0;
    for (;;) {
        int b = -1;
        for (int i = 0; i < n; i++) if (!done[i] && d[i] < 1e9f && (b < 0 || d[i] < d[b])) b = i;
        if (b < 0) return;
        done[b] = 1;
        for (int k = 0; k < g_ter.t[b].nbn; k++) {
            unsigned o = g_ter.nb[g_ter.t[b].nb0 + k].to;
            if (o >= (unsigned)n || g_ter.t[o].water) continue;
            float w = d[b] + sqrtf((float)ivec2_dist2(g_ter.t[b].c, g_ter.t[o].c));
            if (w < d[o]) d[o] = w;
        }
    }
}
// the first attack target in territory r (-1 none)
internal int sn_target_in(const struct scen_target *st, int nst, int r) {
    for (int i = 0; i < nst; i++) if (!st[i].defend && ter_near(st[i].at.x, st[i].at.y) == (unsigned)r) return i;
    return -1;
}
internal int sn_way(ee_player *pl, unsigned idx, ivec2 from, ivec2 to, ivec2 *wall, int *round_, int *straight, uint32_t now) {
    static int path[65536];
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, d = 0, w = 0;
    *round_ = *straight = 0; (void)pl;
    int n = size > 0 ? ar_route_cells(idx, size, (unsigned short)map_area(from, 2), &g_armies[idx], now) : 0;
    if (!n) return 0;
    g_arr_walls = 2;
    int len = ar_route_find(n, from, to, path, 65536, &d, &w), first = -1;
    for (int j = len - 1; j >= 0 && first < 0; j--) if (g_arr.wall[path[j]]) first = path[j];   // from the start: path runs from the building back
    *straight = len;
    if (len && first >= 0) { g_arr_walls = 1; *round_ = ar_route_find(n, from, to, path, 65536, &d, &w); }
    g_arr_walls = 0;
    if (g_log && g_autotest) {   // tests: every look
        int wc = 0;
        for (int c = 0; c < n * n; c++) wc += g_arr.wall[c];
        log_locked("# way: P%u at %.1f min: %d,%d -> %d,%d: the way through %d cells%s, the walk round %d; wall cells it knows %d\n", idx, now / 60000.0, from.x, from.y, to.x, to.y, len, first >= 0 ? " over a wall" : "", *round_, wc);
    }
    if (!len || first < 0 || (*round_ && *round_ <= len * SN_ROUND + SN_ROUND_MORE)) return 0;
    ivec2 c = iv2((first % n) * AR_CELL + AR_CELL / 2, (first / n) * AR_CELL + AR_CELL / 2);
    *wall = c;
    return 1;
}
// ITS OWN WALL IN THE WAY (the player's stalemate save 2026-12-05, "yes, do both"): yellow's push of 800 stood 15
// minutes on its shore across a lake from magenta's building, none of them ever on the 3-tile strip along the map's
// edge that is the only land way there - two pieces of its own forward base's front wall (towns.c) closed it corner to
// corner, the game's routes stopped short of them, and THE WAY's breach looked for an enemy wall only. When THE WAY
// finds the route over a wall (or no walk round), the tiles from its soldiers to its building are searched (the reach
// map's: walkable ground, a gate open to it, a diagonal step only past two such corners, as a unit squeezes through;
// any wall piece or gate, its own or an enemy's, passable at SN_OPEN_COST tiles more - it has to come down or open):
// the first piece on that way from the soldiers its own - a gate over it where five of its finished pieces in a row
// take one (as defence.c NOTHING SHUT IN frees a pocket), else the piece taken down, and its tile kept open for good
// (territories.c's gaps: the border walls and spentwalls.c's mending leave it, kept over a load). An enemy's: the
// breach as before. One piece a look.
// AN ENEMY'S GATE (2026-12-17, the Wonders walled in): the reach map has every gate's tiles walkable, whoever it opens to,
// and the search took that for an open way - a ring with a gate in it had no piece to breach from any side.
#define SN_OPEN_COST 60
#define SN_OPEN_PAD 48
// the search: -1 no way found (the reach map not ready, the box too small), 0 a way with no piece on it, 1 one - the
// first from the soldiers in *first, its tile in *at
internal int sn_way_piece(ee_player *pl, ivec2 from, ivec2 to, ee_unit **first_, ivec2 *at) {
    if (!rm_ready()) return -1;
    int size = g_reach.size;
    if (size <= 0 || from.x < 0 || from.y < 0 || from.x >= size || from.y >= size) return -1;
    int x0 = (from.x < to.x ? from.x : to.x) - SN_OPEN_PAD, y0 = (from.y < to.y ? from.y : to.y) - SN_OPEN_PAD;
    int x1 = (from.x > to.x ? from.x : to.x) + SN_OPEN_PAD, y1 = (from.y > to.y ? from.y : to.y) + SN_OPEN_PAD;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= size) x1 = size - 1;
    if (y1 >= size) y1 = size - 1;
    int w = x1 - x0 + 1, h = y1 - y0 + 1, nt = w * h;
    static int *dist, dist_cap, *prev, prev_cap, *heap, heap_cap, *hkey, hkey_cap;
    static ee_unit **piece; static int piece_cap;
    if (!SN_SCRATCH(dist, nt) || !SN_SCRATCH(prev, nt) || !SN_SCRATCH(piece, nt) || !SN_SCRATCH(heap, nt * 4) || !SN_SCRATCH(hkey, nt * 4)) return -1;
    memset(piece, 0, (size_t)nt * sizeof *piece);
    for (struct grid_it it = grid_it_box((x0 + x1) / 2, (y0 + y1) / 2, (w > h ? w : h) / 2 + 1, 1); grid_it_next(&it); ) {   // the pieces standing
        int t = unit_type_get_id(it.td);
        if (!unit_alive(it.u) || !(is_wall(t) || unit_type_get_class_id(it.td) == CLS_GATE)) continue;
        ee_player *o = unit_get_owner(it.u);
        if (!o || player_get_index(o) <= 0) continue;
        if (o != pl && !is_enemy(pl, o)) continue;   // an ally's: as the ground counts it
        if (o == pl && unit_type_get_class_id(it.td) == CLS_GATE) continue;   // its own gate opens to its soldiers
        ivec2 q = unit_get_tile(it.u);
        if (q.x >= x0 && q.x <= x1 && q.y >= y0 && q.y <= y1 && (g_reach.walk[q.y * size + q.x] != 1 || unit_type_get_class_id(it.td) == CLS_GATE)) piece[(q.y - y0) * w + q.x - x0] = it.u;
    }
#define SN_OK(x, y) ((x) >= x0 && (x) <= x1 && (y) >= y0 && (y) <= y1 && g_reach.walk[(y) * size + (x)] && !piece[((y) - y0) * w + (x) - x0])
    for (int i = 0; i < nt; i++) dist[i] = 0x7FFFFFFF;
    int nh = 0, s0 = (from.y - y0) * w + from.x - x0, goal = -1;
    dist[s0] = 0; prev[s0] = -1; hkey[nh] = 0; heap[nh++] = s0;
    while (nh) {
        int c = heap[0], ck = hkey[0], last = heap[--nh], lk = hkey[nh], j = 0;
        while (2 * j + 1 < nh) { int ch = 2 * j + 1; if (ch + 1 < nh && hkey[ch + 1] < hkey[ch]) ch++; if (hkey[ch] >= lk) break; heap[j] = heap[ch]; hkey[j] = hkey[ch]; j = ch; }
        if (nh) { heap[j] = last; hkey[j] = lk; }
        if (ck > dist[c]) continue;   // a stale entry
        int cx = c % w + x0, cy = c / w + y0;
        if ((cx - to.x) * (cx - to.x) + (cy - to.y) * (cy - to.y) <= 9) { goal = c; break; }   // by the building (its own tiles block)
        for (int d = 0; d < 8; d++) {
            int x = cx + k_rm_dx[d], y = cy + k_rm_dy[d];
            if (x < x0 || y < y0 || x > x1 || y > y1) continue;
            int i = (y - y0) * w + x - x0, step = (d & 1) ? 14 : 10;
            if (piece[i]) step += SN_OPEN_COST * 10;
            else if (!SN_OK(x, y)) continue;
            if ((d & 1) && (!SN_OK(x, cy) || !SN_OK(cx, y))) continue;   // a diagonal only past two open corners
            int nd = dist[c] + step;
            if (nd >= dist[i] || nh >= nt * 4) continue;
            dist[i] = nd; prev[i] = c;
            int q = nh++;
            while (q > 0 && hkey[(q - 1) / 2] > nd) { heap[q] = heap[(q - 1) / 2]; hkey[q] = hkey[(q - 1) / 2]; q = (q - 1) / 2; }
            heap[q] = i; hkey[q] = nd;
        }
    }
#undef SN_OK
    if (goal < 0) return -1;
    ee_unit *first = NULL;
    for (int c = goal; c >= 0; c = prev[c]) if (piece[c]) { first = piece[c]; *at = iv2(c % w + x0, c / w + y0); }   // walking back: the last met is the first from the soldiers
    *first_ = first;
    return first != NULL;
}
// the first piece on the way its own: opened (1); an enemy's in *foe (when the caller asks), the search's answer in *res
internal int sn_own_open(ee_player *pl, unsigned idx, int k, ivec2 from, ivec2 to, uint32_t now, ee_unit **foe, int *res) {
    ee_unit *first = NULL;
    ivec2 at = iv2(0, 0);
    int r = sn_way_piece(pl, from, to, &first, &at);
    if (res) *res = r;
    if (foe) *foe = NULL;
    if (r <= 0) return 0;
    if (unit_get_owner(first) != pl) { if (foe) *foe = first; return 0; }
    int fx = at.x, fy = at.y;
    int gtype = encl_gate_type(pl);
    for (int dir = 1; gtype && dir <= 4; dir++)
        for (int off = -2; off <= 2; off++) {
            int gx = fx + k_gate_step[dir][0] * off, gy = fy + k_gate_step[dir][1] * off;
            if (!gate_fits(pl, gx, gy, dir)) continue;
            int tile[2] = { gx, gy };
            build_gate(tile, player_get_index(pl), unit_type_get_tech(type_data(gtype)), dir);
            if (g_log) log_locked("# stations: P%u at %.1f min: push %d - its own wall at %d,%d shuts its way: a gate over it at %d,%d\n", idx, now / 60000.0, k, fx, fy, gx, gy);
            return 1;
        }
    unit_destroy(first, 0, 0, 0);
    if (g_bwl[idx].nhole < 64) { g_bwl[idx].hole[g_bwl[idx].nhole].x = (int16_t)fx; g_bwl[idx].hole[g_bwl[idx].nhole++].y = (int16_t)fy; }   // kept open: border walls, mending
    if (g_sw_keep[idx].nhole < SW_HOLES) { g_sw_keep[idx].hole[g_sw_keep[idx].nhole].x = (int16_t)fx; g_sw_keep[idx].hole[g_sw_keep[idx].nhole++].y = (int16_t)fy; }
    g_sn[idx].opened++;
    if (g_log) log_locked("# stations: P%u at %.1f min: push %d - its own wall at %d,%d shuts its way, no gate fits: taken down\n", idx, now / 60000.0, k, fx, fy);
    return 1;
}
// the enemy wall piece or gate it has seen nearest p, within 4 tiles
internal ee_unit *sn_wall_near(ee_player *pl, ivec2 p, int reach) {
    ee_unit *best = NULL;
    int bd = 0;
    for (struct grid_it it = grid_it_box(p.x, p.y, reach, 1); grid_it_next(&it); ) {
        ee_player *o = unit_get_owner(it.u);
        if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(it.u) || !(is_wall(unit_type_get_id(it.td)) || unit_type_get_class_id(it.td) == CLS_GATE) || !seen_by(it.u, pl)) continue;
        int d = ivec2_dist2(unit_get_tile(it.u), p);
        if (!best || d < bd) { best = it.u; bd = d; }
    }
    return best;
}
internal ee_unit *sn_wall_at(ee_player *pl, ivec2 p) { return sn_wall_near(pl, p, 4); }
// the soldiers' list in serial order: every walk of z->m (the share's first soldiers, the escorts, the nearest-first
// picks' ties) goes the same way on every PC - by address it went the way each PC's heap laid the units out
internal int sn_cmp(const void *a, const void *b) {
    const struct sn_unit *x = a, *y = b;
    return x->id < y->id ? -1 : x->id > y->id;
}
// a soldier the look no longer has (aboard a ferry - PROPHETS ACROSS takes the escort along -, inside a fortress): the
// stance AN ESCORT or a coast post gave it goes back to what it was - it comes back as a new entry, its stance0 lost
// with the old one, and stood its ground for good
internal void sn_stance_back(const struct sn_unit *old, int on, ee_unit *u) {
    struct sn_unit key = { .id = unit_get_serial(u) };
    const struct sn_unit *o = on ? sim_bsearch(&key, old, (size_t)on, sizeof *old, sn_cmp) : NULL;
    if (o && o->id == unit_get_serial(u) && (o->scout == 2 || o->post) && o->stance0 >= 0) unit_set_stance(u, o->stance0);
}
// A STUCK ORDER (the player 2026-11-16, of yellow in "aistuck": "the yellow ai seemed genuinly dead, no reinforcments
// or moves, as if something got stuck completly" - from minute 84 to 101 not one order, 34 of its 53 soldiers on an
// attack and 19 on a move the game never ended; a soldier is ordered again only when it stands idle, and a load, which
// forgets the orders given, set it going at once): a soldier that has not come SN_STILL_D tiles from where it stood
// for SN_STILL since its last order counts as idle - its order is taken for dead.
internal int sn_idle(struct sn_st *z, struct sn_unit *m, uint32_t now) {
    if (ar_idle(m->u)) return 1;
    if (!unit_on_map(m->u)) return 0;   // inside
    ivec2 p = unit_get_tile(m->u);
    if (!m->still_t || now < m->still_t || ivec2_dist2(p, m->still) >= SN_STILL_D * SN_STILL_D) { m->still = p; m->still_t = now ? now : 1; return 0; }
    if (now - m->still_t < SN_STILL || !m->order_t || now < m->order_t || now - m->order_t < SN_STILL) return 0;
    m->still_t = now ? now : 1; z->stale++;
    return 1;
}
internal int sn_order(struct sn_st *z, struct sn_unit *m, int k, ivec2 d, int fight, uint32_t now) {
    if (!cl_may(m->u, CLP_ROUTINE, CLW_STATION)) return 0;   // ORDERS BY PRIORITY (claims.c): healing, under cover, in a strike
    ee_goal *g = ar_goal_at(d, k, fight);
    if (!g || !unit_goal(m->u, g, 0, 0x1F40)) return 0;
    m->order_t = now ? now : 1; m->to = d;
    z->orders++;
    return 1;
}
// THE ANTI-AIR'S GROUPS (defence.c APART AND ON WHEELS, bit 2; the player 2026-12-19). What no push takes stood by ones
// and twos in every territory it has buildings in, at the soldiers' rally, whatever was bombed. Now it stands in groups
// of SN_AG_N, each where the most buildings within SN_AG_REACH of it have no group yet, round the town's middle, its
// units apart as the guns are (a bomb's reach 1.5 tiles, an atomic one's 3.5). Aircraft over one of its places (its drop
// sites: defence.c aa_raids, up to 45 s after the last was seen) call the nearest units within SN_AG_REACH on that land,
// by how much flies there - SN_AG_N and one for each 2 fighters' worth -, round that place; then back to their stations.
// Not into a territory being lost. A bomber is faster than they are: the raid's first run meets the guns and the group
// that stands there, the next ones the groups called.
#define SN_AG_N 4
#define SN_AG_REACH 45
#define SN_AG_MAX 256
internal ivec2 sn_ag_spot(ivec2 c, int k) {   // the k-th place round c: a sunflower's, 4 tiles and more apart, the first 5 from it
    float a = (float)k * 2.39996f, r = 5.0f + 2.4f * sqrtf((float)k);
    return iv2(c.x + (int)lroundf(r * cosf(a)), c.y + (int)lroundf(r * sinf(a)));
}
internal int sn_ag_go(struct sn_st *z, struct sn_unit *m, ivec2 c, int k, int call, uint32_t now) {   // to its place there, if it isn't on its way or standing by it
    ivec2 raw = sn_ag_spot(c, k), p = unit_get_tile(m->u);
    if (m->order_t && ivec2_dist2(m->to, raw) <= 4 * 4) {
        if (ivec2_dist2(p, m->to) <= 4 * 4) return 0;
        if (now - m->order_t <= SN_REORDER || !sn_idle(z, m, now)) return 0;
    } else if (call && m->order_t && now - m->order_t < 3000) return 0;
    unsigned land = area_id(p, 2);
    ivec2 to = c;
    int ok = 0;
    for (int r = 0; r <= 3 && !ok; r++)
        for (int x = -r; x <= r && !ok; x++)
            for (int y = -r; y <= r && !ok; y++) {
                ivec2 q = iv2(raw.x + x, raw.y + y);
                if ((abs(x) != r && abs(y) != r) || area_id(q, 2) != land || !ld_tile_free(q)) continue;
                to = q; ok = 1;
            }
    if (!sn_order(z, m, AR_JIT / 2 * AR_JIT + AR_JIT / 2, to, 1, now)) return 0;
    m->to = ok ? to : raw;   // (no free tile by it: not asked again for this place)
    return 1;
}
internal unsigned g_sn_agc[PLAYER_SLOTS], g_sn_ago[PLAYER_SLOTS];   // so far: units called, orders
// the groups' stations: tca for free units
internal void sn_ag_share(const struct sn_st *z, const struct tv_st *s, int n, int nfree, const ivec2 *rally, int *tca) {
    static short h[PR_T]; static float w[PR_T]; static unsigned land[PR_T]; static int have[PR_T];
    int nh = 0, ng = (nfree + SN_AG_N / 2) / SN_AG_N;
    if (ng < 1) ng = 1;
    memset(tca, 0, (size_t)n * sizeof *tca);
    memset(have, 0, (size_t)n * sizeof *have);
    for (int i = 0; i < z->n; i++) if (z->m[i].pool == SNP_AA && !z->m[i].scout && z->m[i].ter >= 0 && z->m[i].ter < n) have[z->m[i].ter]++;
    for (int r = 0; r < n; r++) {
        if (g_ter.t[r].water || s->t[r].role == TVR_NONE || s->t[r].state == TV_UNSAFE || !s->t[r].bld) continue;
        h[nh] = (short)r; land[nh] = area_id(rally[r], 2); w[nh++] = (float)(s->t[r].bld < SN_AA_BLD ? s->t[r].bld : SN_AA_BLD);
    }
    if (!nh) return;
    for (int g = 0; g < ng; g++) {
        int b = -1; float bs = 0;
        for (int i = 0; i < nh; i++) {
            float sc = 0;
            for (int j = 0; j < nh; j++) {
                if (land[i] != land[j]) continue;
                float d = sqrtf((float)ivec2_dist2(rally[h[i]], rally[h[j]]));
                if (d < SN_AG_REACH) sc += w[j] * (1.0f - d / SN_AG_REACH);
            }
            if (have[h[i]] >= SN_AG_N / 2) sc *= 1.8f;   // a group stands there: it stays but for a place much better
            if (b < 0 || sc > bs) { b = i; bs = sc; }
        }
        int k = nfree / ng + (g < nfree % ng);
        tca[h[b]] += k;
        for (int j = 0; j < nh; j++) {
            float d = sqrtf((float)ivec2_dist2(rally[h[b]], rally[h[j]]));
            if (land[j] == land[b] && d < SN_AG_REACH) w[j] *= 0.3f + 0.7f * d / SN_AG_REACH;
        }
    }
}
// the calls: at[] the place round which the unit in[] (an index in z->m) goes, its number there; how many
internal int sn_ag_calls(unsigned idx, struct sn_st *z, int n, short *in, ivec2 *at, short *no, uint32_t now) {
    int nc = 0;
    if (!AA_WHEELS(idx)) return 0;
    static uint8_t took[SN_AG_MAX]; static int au[SN_AG_MAX];
    int na = 0;
    for (int i = 0; i < z->n && na < SN_AG_MAX; i++) {
        const struct sn_unit *m = &z->m[i];
        if (m->pool != SNP_AA || m->scout || m->ter < 0 || m->ter >= n) continue;
        int pushing = 0;
        for (int k = 0; k < SN_PUSHES; k++) pushing |= z->push[k].on && z->push[k].from == m->ter;
        if (!pushing) { took[na] = 0; au[na++] = i; }
    }
    for (int q = 0; q < g_aa_rd[idx].n; q++) {
        const struct aa_raid *r = &g_aa_rd[idx].rd[q];
        if (now < r->t || now - r->t > AA_RAID_KEEP || tv_unsafe(idx, r->p.x, r->p.y)) continue;
        int want = SN_AG_N + (int)(r->w / 2);
        unsigned land = area_id(r->p, 2);
        for (int k = 0; k < want && nc < SN_AG_MAX; k++) {
            int b = -1, bd = SN_AG_REACH * SN_AG_REACH;
            for (int j = 0; j < na; j++) {
                if (took[j]) continue;
                ivec2 p = unit_get_tile(z->m[au[j]].u);
                int d = ivec2_dist2(p, r->p);
                if (d < bd && area_id(p, 2) == land) { b = j; bd = d; }
            }
            if (b < 0) break;
            took[b] = 1; in[nc] = (short)au[b]; at[nc] = r->p; no[nc++] = (short)k;
        }
    }
    return nc;
}
// COAST BATTERIES ([ai_base] coast_siege until 2026-11-29, on since - a head-to-head on Small Islands level, the player's
// call; the player 2026-11-20: "front
// sea giving territoeries bordering it an coast modifer? (slightly incresed demand for siege, and siege gets placed on
// the coats if idle, idealy behind a wall if it can shot over one)", and "Frigates are still vulnurble, a group can take
// out a single siege, but 5 haubitze for example will cost any fleet greatly to clear"). A siege weapon of the AI's
// epoch outreaches the battleship of it by a tile or two (Catapult 7 / Bronze 6, Trebuchet 8 / Middle Ages 7, Howitzer
// 9 / Dreadnought 8, Paladin 10 / Leviathan 8) - from a few tiles inland it hits what shells the shore first.
//   THE COASTS - the land territories it holds with SN_SIEGE_ESCORT of the main force's share at least along a sea that
//     is a front of its (territories.c THE SEAS) or an open one: a coast's worth 1, 2 more with enemy warships seen in
//     that sea in the last SN_COAST_SEEN, 1 more for a border sea; the SN_COAST_MAX most worth (their buildings decide
//     between equals) are its batteries.
//   THE POST - on the line from the sea's middle to the territory's, the first tile of its land and SN_COAST_IN tiles
//     further inland (behind a wall along the water's edge: siege shoots over one), else nearer the shore. A battery's
//     coast counts SN_COAST_KEEP more while it still is one (STEADY: they changed every minute or two).
//   THE SIEGE - with no attack planned (the pushes' siege comes first), its siege goes to the batteries, SN_COAST_N
//     each, the most worth first, the rest to that one; at its post a siege weapon stands its ground (stance 1: it
//     shoots what comes within its reach and doesn't walk to the water after it), its old stance back when it leaves.
//     Enemies on the land of its territory take it as before (with soldiers of its there).
//   THE DEMAND - the batteries with enemy warships seen or on a border sea want SN_COAST_N siege each: short of them
//     (the queued counted) every SN_COAST_EVERY up to 5 of the siege type it trains now that threatens ships (fleet.c
//     fl_danger_r) and reaches furthest - an order of its own beside the army's (armies.c SIEGE WITH SOLDIERS caps the
//     need's siege at one for every 3 soldiers; this one at the batteries' want).
//     Nothing that makes it (the sea opponent's games: no Siege Factory, no siege all game): the building laid out by
//     itself by its base, 3 builders kept on it, 5 minutes at most - as the strong anti-air's maker (defence.c).
// "# stations: ... coast" in the minute's line; "# stations: P<n> ... battery" lines.
#define SN_COAST_N 5
#define SN_COAST_MAX 2
#define SN_COAST_IN 3
#define SN_COAST_SEEN 300000u
#define SN_COAST_EVERY 20000u
#define SN_COAST_KEEP 1.5f   // STEADY: a battery's coast this much more worth while it still is one
struct sn_battery { short ter, sea; uint8_t hot; ivec2 post; };
struct sn_maker { uint32_t train_t, fnd_t, fnd_b_t; unsigned trained, makers; ee_unit *fnd; int fnd_id; };   // siege ordered beside the army's: the last order, fnd: the Siege Factory it laid
internal struct { int n, n0; struct sn_battery b[SN_COAST_MAX], b0[SN_COAST_MAX]; uint32_t log_t; unsigned posted; struct sn_maker mk; } g_snc[PLAYER_SLOTS];   // b0: the last look's
internal int sn_coast_at(unsigned idx, int r, ivec2 *post) {   // territory r is a battery: its post
    for (int k = 0; k < g_snc[pslot(idx)].n; k++) if (g_snc[pslot(idx)].b[k].ter == r) { *post = g_snc[pslot(idx)].b[k].post; return 1; }
    return 0;
}
internal unsigned sn_land_of(int r, ivec2 rally);   // below
internal ivec2 sn_coast_post(int r, int w, unsigned land) {
    ivec2 a = g_ter.t[w].c, b = g_ter.t[r].c;
    float dx = (float)(b.x - a.x), dy = (float)(b.y - a.y), len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f || !land) return iv2(-1, -1);
    dx /= len; dy /= len;
    for (float k = 0; k <= len; k += 0.5f) {
        ivec2 shore = iv2(a.x + (int)(dx * k), a.y + (int)(dy * k));
        if (area_id(shore, 2) != land) continue;
        for (int in = SN_COAST_IN; in >= 0; in--) {
            ivec2 p = iv2(shore.x + (int)(dx * (float)in + (dx < 0 ? -0.5f : 0.5f)), shore.y + (int)(dy * (float)in + (dy < 0 ? -0.5f : 0.5f)));
            if (area_id(p, 2) == land && (int)ter_near(p.x, p.y) == r) return p;
        }
        return shore;
    }
    return iv2(-1, -1);
}
internal void sn_coast_plan(unsigned idx, const struct tv_st *s, int n, const int *tc, const ivec2 *rally, uint32_t now) {
    typeof(&g_snc[0]) C = &g_snc[idx];
    float sc[SN_COAST_MAX];
    int sea[SN_COAST_MAX];
    C->n0 = C->n; memcpy(C->b0, C->b, sizeof C->b);
    C->n = 0;
    for (int r = 0; r < n; r++) {
        if (g_ter.t[r].water || s->t[r].role == TVR_NONE || tc[r] < SN_SIEGE_ESCORT) continue;
        int bw = -1, hot = 0;
        float bs = 0;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            unsigned w = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (w >= (unsigned)n || !g_ter.t[w].water || (s->t[w].role != TVR_FRONT && !s->t[w].open_sea)) continue;
            int seen = s->t[w].eship_t && now >= s->t[w].eship_t && now - s->t[w].eship_t < SN_COAST_SEEN;
            float v = 1.0f + (seen ? 2.0f : 0.0f) + (s->t[w].border ? 1.0f : 0.0f);
            for (int j = 0; j < C->n0; j++) v += C->b0[j].ter == r && C->b0[j].sea == (short)w ? SN_COAST_KEEP : 0.0f;   // STEADY: a battery keeps its coast
            if (v > bs) { bs = v; bw = (int)w; hot = seen || s->t[w].border; }
        }
        if (bw < 0) continue;
        bs += (float)s->t[r].bld * 0.001f;
        int k = C->n;   // into the SN_COAST_MAX most worth, in order
        if (k == SN_COAST_MAX) { if (sc[k - 1] >= bs) continue; k--; } else C->n++;
        while (k > 0 && sc[k - 1] < bs) { sc[k] = sc[k - 1]; sea[k] = sea[k - 1]; C->b[k] = C->b[k - 1]; k--; }
        sc[k] = bs; sea[k] = bw; C->b[k].ter = (short)r; C->b[k].sea = (short)bw; C->b[k].hot = (uint8_t)hot;
    }
    int m = 0;
    for (int k = 0; k < C->n; k++) {
        ivec2 p = sn_coast_post(C->b[k].ter, sea[k], sn_land_of(C->b[k].ter, rally[C->b[k].ter]));
        if (p.x < 0) continue;
        C->b[m] = C->b[k]; C->b[m++].post = p;
    }
    C->n = m;
    if (g_log && (!C->log_t || now < C->log_t || now - C->log_t >= 60000)) {
        C->log_t = now ? now : 1;
        char b[200] = "";
        for (int k = 0; k < C->n; k++) { size_t l = strlen(b); snprintf(b + l, sizeof b - l, " | territory %d, post %d,%d (sea %d%s)", C->b[k].ter, C->b[k].post.x, C->b[k].post.y, C->b[k].sea, C->b[k].hot ? ", threatened" : ""); }
        log_locked("# stations: P%u at %.1f min: coast batteries %d%s; so far siege ordered for them %u, posted %u, makers laid %u\n", idx, now / 60000.0, C->n, b, C->mk.trained, C->posted, C->mk.makers);
    }
}
// n siege of type best (0: no building makes it now) ordered by at; any: the one it could train with a building that
// makes it - that building laid then. what: for the log, "have of want"
internal void sn_siege_order(ee_player *pl, unsigned idx, struct sn_maker *K, int best, int any, int have, int want, ivec2 at, const char *what, uint32_t now) {
    void *cm = player_get_civ_mgr(pl), *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    // nothing makes it (the sea opponent's games: no Siege Factory in any, no siege all game): the building laid by
    // itself, builders kept on it, as the strong anti-air's maker (defence.c)
    ee_unit *f = unit_same(K->fnd, K->fnd_id) && unit_get_owner(K->fnd) == pl ? K->fnd : NULL;
    if (f && (unit_is_built(f) || now - K->fnd_t > 300000)) f = NULL;
    if (f && now - K->fnd_b_t >= 15000) { K->fnd_b_t = now ? now : 1; bk_builders(pl, f, 3); }
    K->fnd = f;
    if (!best && any && !f && bm && um) {
        int prod = aa_producer(pl, any), have_b = 0, busy = 0;
        if (prod) am_bld(um, prod, &have_b, &busy);
        int pay = prod && !have_b && prio_buildable(pl, prod) && !prio_refuses(pl, prod);
        for (int r = 2; pay && r < 7; r++) pay &= unit_cost(pl, prod, r) <= player_get_stock(pl, r);
        ivec2 spot[1];
        if (pay && aa_block_at(pl, prod, build_mgr_get_base(bm), 1, spot, 16)) {
            ee_unit *nf = lay_foundation(pl, prod, spot[0].x, spot[0].y);
            if (nf) {
                K->fnd = nf; K->fnd_id = unit_get_serial(nf); K->fnd_t = K->fnd_b_t = now ? now : 1; K->makers++;
                bk_builders(pl, nf, 3);
                if (g_log) log_locked("# stations: P%u at %.1f min: %s - a type %d laid out at %d,%d to make type %d\n", idx, now / 60000.0, what, prod, spot[0].x, spot[0].y, any);
            }
        }
    }
    if (!best || !um) return;
    int req[4] = { best, want - have < 5 ? want - have : 5, 0, 0 };
    unsigned got = 0;
    g_priority_mil = 1;
    train_near(um, req, at, &got);   // TRAINED WHERE WANTED (econ.c)
    g_priority_mil = 0;
    K->trained += got;
    if (g_log && got) log_locked("# stations: P%u at %.1f min: %s - %u of type %d ordered (%d of %d there and queued)\n", idx, now / 60000.0, what, got, best, have, want);
}
internal void sn_coast_train(ee_player *pl, unsigned idx, int have, uint32_t now) {
    typeof(&g_snc[0]) C = &g_snc[idx];
    int want = 0;
    for (int k = 0; k < C->n; k++) want += C->b[k].hot ? SN_COAST_N : 0;
    if (!want || (C->mk.train_t && now >= C->mk.train_t && now - C->mk.train_t < SN_COAST_EVERY)) return;
    have += ar_queued(pl, UTR_SIEGE);
    if (have >= want) return;
    C->mk.train_t = now ? now : 1;
    int best = 0, any = 0;   // any: the one it could train with a building that makes it
    float bs = 0, ba = 0;
    for (int t = 0; t < G_TYPES_N; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || unit_type_get_id(td) != t || unit_type_get_class_id(td) != CLS_LAND || !ut_role(t, UTR_SIEGE) || ut_role(t, UTR_RAM)) continue;
        float r = fl_danger_r(NULL, td, 0);   // coastal guns: against ships (no land unit reaches space)
        if (r <= 0 || !can_build(pl, t)) continue;
        float v = r * 1000.0f + (float)unit_type_get_attack(td);
        if (v > ba) { ba = v; any = t; }
        if (ap_trains_now(pl, t) && v > bs) { bs = v; best = t; }
    }
    ivec2 at = iv2(-1, -1);   // by the first threatened battery's post
    for (int k = 0; k < C->n && at.x < 0; k++) if (C->b[k].hot) at = C->b[k].post;
    sn_siege_order(pl, idx, &C->mk, best, any, have, want, at, "battery siege", now);
}
// THE RING ROUND A WONDER: the ground within SN_RING_BOX of it with an open way to it - no wall, no enemy's gate it has seen
// between; out: that ground goes on past the box, wall: a wall bounds it. Walled in: not out and a wall
#define SN_RING_BOX 60
internal struct { ivec2 o; int out, wall; uint8_t in[(2 * SN_RING_BOX + 1) * (2 * SN_RING_BOX + 1)]; } g_wring;
internal void sn_ring_fill(ee_player *pl, ivec2 wat) {
    enum { W = 2 * SN_RING_BOX + 1 };
    static int q[W * W];
    int size = g_reach.size, n = 0, ox = wat.x - SN_RING_BOX, oy = wat.y - SN_RING_BOX;
    memset(&g_wring, 0, sizeof g_wring);   // in: 1 open, 2 a wall or gate
    g_wring.o = iv2(ox, oy);
    if (!rm_ready() || size <= 0) { g_wring.out = 1; return; }
    for (struct grid_it it = grid_it_box(wat.x, wat.y, SN_RING_BOX, 1); grid_it_next(&it); ) {
        ee_player *o = unit_get_owner(it.u);
        int gate = unit_type_get_class_id(it.td) == CLS_GATE;
        if (!unit_alive(it.u) || !(gate || is_wall(unit_type_get_id(it.td))) || !o || player_get_index(o) <= 0 || (gate && !is_enemy(pl, o)) || !seen_by(it.u, pl)) continue;
        ivec2 t = unit_get_tile(it.u);
        int x = t.x - ox, y = t.y - oy;
        if (x >= 0 && y >= 0 && x < W && y < W) g_wring.in[y * W + x] = 2;
    }
#define RING_FREE(c, r) ((c) >= 0 && (r) >= 0 && (c) < W && (r) < W && g_wring.in[(r) * W + (c)] != 2 && (c) + ox >= 0 && (r) + oy >= 0 && (c) + ox < size && (r) + oy < size && g_reach.walk[((r) + oy) * size + (c) + ox])
    for (int y = SN_RING_BOX - 3; y <= SN_RING_BOX + 3; y++)
        for (int x = SN_RING_BOX - 3; x <= SN_RING_BOX + 3; x++)
            if ((x - SN_RING_BOX) * (x - SN_RING_BOX) + (y - SN_RING_BOX) * (y - SN_RING_BOX) <= 13 && RING_FREE(x, y)) { g_wring.in[y * W + x] = 1; q[n++] = y * W + x; }
    for (int i = 0; i < n; i++) {
        int cx = q[i] % W, cy = q[i] / W;
        g_wring.out |= cx == 0 || cy == 0 || cx == W - 1 || cy == W - 1;
        for (int d = 0; d < 8; d++) {
            int x = cx + k_rm_dx[d], y = cy + k_rm_dy[d];
            if (x >= 0 && y >= 0 && x < W && y < W && g_wring.in[y * W + x] == 2) g_wring.wall = 1;
            if (!RING_FREE(x, y) || g_wring.in[y * W + x] || ((d & 1) && (!RING_FREE(x, cy) || !RING_FREE(cx, y)))) continue;
            g_wring.in[y * W + x] = 1; q[n++] = y * W + x;
        }
    }
#undef RING_FREE
}
// an open way from p to the Wonder, however long: from outside that ground where it goes on past its edge
internal int sn_ring_open(ivec2 p) {
    int x = p.x - g_wring.o.x, y = p.y - g_wring.o.y, w = 2 * SN_RING_BOX + 1;
    return x >= 0 && y >= 0 && x < w && y < w ? g_wring.in[y * w + x] == 1 : g_wring.out;
}
// THE WONDER'S SIEGE (the player 2026-12-17, of the AI's answer to an enemy about to win by its Wonders: "it should
// certanly bring siege, that includes rams ... they usualy aare heavaly walled in and protected"): the need's rams are
// one for every AR_RAM_PER land soldiers and only where it finds them best (SIEGE WITH A PURPOSE) - none in the games on
// zz_drip, while ten Heavy Rams bring a Wonder down in 12 s, 30 cavalry in 45 s, and a Medieval wall piece has three
// times its hit points. From one Wonder short of winning on, with one of that side's picked (wonders.c wn_target), it
// wants SN_WS_RAMS rams where it has seen that Wonder walled in (above), SN_WS_FEW at one that stands open, looked at
// every SN_WS_EVERY; walled in and no rams to be had any more (after the Middle Ages), SN_WS_GUNS other siege beside the
// batteries' (not played yet). The type whose shots at that Wonder do most a second, trained as near to it as it trains
// any; they go with the push (THE COUNTDOWN's call takes them along) and at the Wonder before any tower. Not both: gold
// is what its soldiers are short of, and a Trebuchet costs two rams.
// MEASURED 2026-12-17 (zz_drip, countdowns stopped): a closed Medieval wall with gates and eight towers round the
// Wonders and 200 more soldiers for the attacker (wonders_walled.eeai) 12 of 14, most after 10 minutes - before 17 of 24,
// most after 12 to 14; without the 200 its army is outnumbered at the wall and 1 of 6 was stopped before, 1 of 8 now, 10 of 112 with the
// rams and all that was tried here. Wonders that stand open (wonders.eeai) 13 of 20, before 10 of 20 the same hour
// and 43 of 70 in all. Twelve rams at open ones too: 9 of 20. Tried and left out: the wall found from its soldiers
// nearest the Wonder instead of the push's middle, all of them at one piece of it, those inside sent on by themselves -
// 44 of 64 walled in, 44 of 92 open.
#define SN_WS_RAMS 12
#define SN_WS_FEW 4
#define SN_WS_GUNS 12
#define SN_WS_EVERY 15000u
internal struct { uint32_t t; struct sn_maker rams, guns; } g_snw[PLAYER_SLOTS];
internal void sn_wonder_train(ee_player *pl, unsigned idx, struct sn_st *z, ee_unit *wu, ivec2 wat, uint32_t now) {
    typeof(&g_snw[0]) W = &g_snw[idx];
    if (W->t && now >= W->t && now - W->t < SN_WS_EVERY) return;
    W->t = now ? now : 1;
    int ring = !g_wring.out && g_wring.wall;   // walled in
    int best[2] = { 0, 0 }, any[2] = { 0, 0 }, have[2] = { ar_queued(pl, UTR_SIEGE), ar_queued(pl, UTR_RAM) }, want[2] = { ring ? SN_WS_GUNS : 0, ring ? SN_WS_RAMS : SN_WS_FEW };   // 0 the guns, 1 the rams
    float bs[2] = { 0, 0 }, ba[2] = { 0, 0 };
    for (int i = 0; i < z->n; i++) if (z->m[i].pool == SNP_SIEGE) have[sn_is_ram(z->m[i].u) != 0]++;
    for (int k = 0; ring && k < g_snc[idx].n; k++) want[0] += SN_COAST_N;
    for (int t = 0; t < G_TYPES_N; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || unit_type_get_id(td) != t || unit_type_get_class_id(td) != CLS_LAND || !ut_role(t, UTR_SIEGE | UTR_RAM) || !can_build(pl, t)) continue;
        int ram = ut_role(t, UTR_RAM) != 0;
        ee_unit_stats *st = st_rec(pl, t);
        float v = (float)st_shot_t(td, st, (int)idx, unit_get_type_data(wu), unit_get_stats(wu), st_pidx(wu)) / (st_reload_t(td, st) + ST_SHOT_OVERHEAD);
        if (v > ba[ram]) { ba[ram] = v; any[ram] = t; }
        if (v > bs[ram] && ap_trains_now(pl, t)) { bs[ram] = v; best[ram] = t; }
    }
    want[any[1] ? 0 : 1] = 0;
    if (have[1] < want[1]) sn_siege_order(pl, idx, &W->rams, best[1], any[1], have[1], want[1], wat, "the Wonder's rams", now);
    if (have[0] < want[0] && any[0]) sn_siege_order(pl, idx, &W->guns, best[0], any[0], have[0], want[0], wat, "the Wonder's siege", now);
}
// AS A GROUP (the player 2026-11-15: "also armies should properly form/muster in territories and move in a group in
// formation attack move"): the soldiers that are to go from one territory to the same place get one order - the game's
// own move on a selection of them, as a click of the player's would be (armies.c ar_group_move's recipe), together
// (the group's speed: the fast wait for the slow, the mod's formations lay them out) and as an attack-move unless the
// siege moves alone. Fewer than SN_GROUP of them wait where they stand for more, SN_GROUP_WAIT at most - a push and
// an attack on their territory wait for nobody.
internal int sn_group_move(ee_player *pl, uint32_t *ids, int n, ivec2 from, ivec2 d, int fight) {
    static __attribute__((aligned(8))) uint8_t mem[0x40];
    if (n <= 0) return 0;
    uint32_t *sel[3] = { NULL, ids, ids + n };
    msg_as_select(pl, sel);
    memset(mem, 0, sizeof mem);
    float x = (float)d.x + 0.5f, y = (float)d.y + 0.5f;
    path_msg_make((ee_path_msg *)mem, msg_as_begin(pl), x, y, 1, 0);
    path_msg_set_forced((ee_path_msg *)mem, !fight);
    // the facing sets the formation's slots: sim_atan2f gives the same bits on every PC
    path_msg_set_facing((ee_path_msg *)mem, sim_atan2f(-(x - (float)from.x), y - (float)from.y));
    msg_execute((ee_msg *)mem);
    msg_as_end(pl);
    return n;
}
// A STANDING FORMATION (the player 2026-11-17: "the unit holding a territory should stand in formation at the center,
// its not just looks, being spread in the formation is saver and allows the builders to reach their foundation. right
// now they all deathball to the same spot, blocking builders and make an easy target for area demage"; and, of a grid
// of spots tried first: "i ment that the units in the territory should reform with the alredy existing formations
// (the ones alredy used for moving by players) onto a somewhat free space, not spread tile for tile"): a station at
// rest (no push from there, no enemy soldiers in its territory) stands on a patch near its point - the first, from the
// point outwards, of a box its number needs (2 + its root, 3 to 12 tiles each way) on its land with no building, field,
// wall, gate, tree or mine in it; where the point is the territory's empty middle (a claim lays its tower there) the
// box leaves it free. The march there is the group's as before (AS A GROUP); once there, whenever soldiers have joined
// or one stands idle well off the block (back from a fight), all its idle soldiers there get one group move to the
// patch - the game's own move on a selection, so the mod's formations lay them out as a player's click would, the
// ranged behind -, facing where the force meets the enemy next (THE NEED'S PLACE). Not more often than SN_FORM_AGAIN.
// Before: one point for all, each soldier sent alone within 5 x 5 tiles of it - a clump on the claim's foundation.
struct sn_fc { short r; ivec2 spot, at; uint32_t spot_t, form_t; int form_n, box, want; };   // box: the patch's size each way; want: the size looked for (THE OPEN GROUND: a smaller patch than wanted is kept SN_FORM_LOOK too)
internal struct sn_fc g_snfc[PLAYER_SLOTS][SN_FC];
internal struct sn_fc *sn_fc_at(unsigned idx, int r) {   // territory r's entry (a new one takes the oldest place)
    struct sn_fc *c = g_snfc[pslot(idx)], *old = &c[0];
    for (int k = 0; k < SN_FC; k++) {
        if (c[k].spot_t && c[k].r == r) return &c[k];
        if (!c[k].spot_t || (old->spot_t && c[k].spot_t < old->spot_t)) old = &c[k];
    }
    memset(old, 0, sizeof *old); old->r = (short)r;
    return old;
}
internal int sn_box_free(ivec2 q, int rr, unsigned land) {   // a box of rr each way round q: open ground of land
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    if (q.x - rr < 2 || q.y - rr < 2 || q.x + rr >= size - 2 || q.y + rr >= size - 2) return 0;
    for (int dy = -rr; dy <= rr; dy += rr > 4 ? 2 : 1)
        for (int dx = -rr; dx <= rr; dx += rr > 4 ? 2 : 1) {
            ivec2 t = iv2(q.x + dx, q.y + dy);
            if (area_id(t, 2) != land || area_id(t, 1)) return 0;
        }
    for (struct grid_it it = grid_it_box(q.x, q.y, rr + 1, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (abs(unit_get_x(u) - q.x) > rr || abs(unit_get_y(u) - q.y) > rr || !unit_alive(u)) continue;
        int fam = unit_type_get_class_id(it.td);
        ee_player *o = unit_get_owner(u);
        if (class_is_structure(fam) || (o && player_get_index(o) == 0 && unit_type_get_attack(it.td) <= 0)) return 0;   // nature's trees and mines, not its animals
    }
    return 1;
}
// territory r's patch round its point at, for n soldiers (open: the point is its empty middle - kept free); none
// found: the point itself.
// THE OPEN GROUND ([ai_base] rest_open_ground (gone 2026-11-27: always on); the player 2026-11-22, of his P2's soldiers wedged between its
// factories: "it sounds quite bad"): a box for them all asks 2 + sqrt(n) tiles each way of open ground - 12 for 290
// soldiers, which a built-up town has nowhere within 18 tiles, and the fallback, the point itself, sent the whole
// resting army to one spot between a Cyber Factory, a Tank Factory and a tower (25 soldiers on 2 tiles; the ferry's
// passengers could not get out of the crowd: 42% of them aboard). With it the patch is looked for within
// SN_FORM_FAR_OPEN in its own territory, not being lost, the full box first, then half of it, then SN_FORM_BOX_MIN
// (the formation closer packed, but in the open) - the point itself only when none of them is there. g_sn_rest: the
// looks by what they found (the full box, a smaller one, none). On since 2026-11-22 by the player's call; on his save
// (minute 204 -> 230, 5 game_seeds) the point itself 66 times against 126 (P2), 41 against 279 (P3), kills, losses,
// buildings lost level - but P2's soldiers across by the ferry 232 (se 15) against 349 (50), its soldier trips 298
// against 373.
// ITS OWN GROUND (the player 2026-12-09, his game at minute 99, P2 at his ford: "i created a chokepoint again the ai cant
// cope with, losing lots of units peeking at it" - "it comes and runs away again, wich means it forgets that it didnt
// like what it saw in seconds"): within 18 tiles of the point the patch could lie anywhere on the land. P2's
// territory by his ford is narrow and built up; its 34-39 soldiers wanted a box of 4 each way, the first one free lay
// 14 tiles off in his iron territory across the ford (P2's own map: not its, being lost), the smaller box of 3 in its
// own. Whenever its count came to the bigger box the whole guard marched through the ford under his tower and army
// for the patch, lost a dozen, fell back to the smaller box with fewer soldiers, and went again with the next ones
// trained - on a replay of his save 17 of its 56 gone in the first minute. Now the patch is in the station's own
// territory at every distance, its middle in no lost fight (cover.c's zones: the enemy army it sees or remembers there
// beats what it has near), and out of the reach of every enemy defence it has seen (work.c wk_danger) at its middle
// and its corners. (Its own territory being lost - with enemies near its border - no longer rules it all out: before,
// beyond 18 tiles, it did, and a station whose ground is all "being lost" by an enemy army at the border stood on its
// point itself, one crowd.)
#define SN_FORM_FAR_OPEN 40
#define SN_FORM_BOX_MIN 3
internal unsigned g_sn_rest[PLAYER_SLOTS][3];
internal void sn_fc_spot(unsigned idx, struct sn_fc *c, ivec2 at, int open, int n, uint32_t now) {
    int rr = 2 + (int)sqrtf((float)(n > 0 ? n : 1));
    if (rr > 12) rr = 12;
    if (c->spot_t && now >= c->spot_t && now - c->spot_t < SN_FORM_LOOK && ivec2_eq(c->at, at) && rr <= c->want + 1) return;
    c->spot_t = now ? now : 1; c->at = at; c->box = rr; c->want = rr; c->spot = at;
    unsigned land = area_id(at, 2);
    int far_ = SN_FORM_FAR_OPEN;
    int sizes[3] = { rr, rr / 2 > SN_FORM_BOX_MIN ? rr / 2 : SN_FORM_BOX_MIN, SN_FORM_BOX_MIN }, ns = 3;
    for (int k = 0; land && k < ns; k++) {
        int b = sizes[k];
        if (k && b >= sizes[k - 1]) continue;   // the same size again
        for (int d = 0; d <= far_; d += 2)
            for (int dx = -d; dx <= d; dx += 2)
                for (int dy = -d; dy <= d; dy += (abs(dx) == d || !d ? 2 : 2 * d)) {
                    ivec2 q = iv2(at.x + dx, at.y + dy);
                    if (open && abs(q.x - at.x) <= rr + 2 && abs(q.y - at.y) <= rr + 2) continue;   // the claim's foundation left free
                    if (ter_near(q.x, q.y) != (unsigned)c->r) continue;   // ITS OWN GROUND: in its own territory only, at every distance (in the next one its soldiers stood there for the stations and the ferry's pick: P2's soldier trips 373 -> 102)
                    if (cv_danger(idx, DANGER_LOST, q) || wk_danger(idx, q) || wk_danger(idx, iv2(q.x - b, q.y - b)) || wk_danger(idx, iv2(q.x + b, q.y - b)) ||
                        wk_danger(idx, iv2(q.x - b, q.y + b)) || wk_danger(idx, iv2(q.x + b, q.y + b))) continue;   // ITS OWN GROUND: out of the enemy towers' reach
                    if (!sn_box_free(q, b, land)) continue;
                    c->spot = q; c->box = b;
                    g_sn_rest[pslot(idx)][k ? 1 : 0]++;
                    return;
                }
    }
    g_sn_rest[pslot(idx)][2]++;
}
internal void sn_rejoin(unsigned idx, struct sn_unit *m) {
    uint32_t now = game_time();
    for (int j = 0; j < SN_JOIN; j++)
        if (g_sn_join[pslot(idx)][j].t && g_sn_join[pslot(idx)][j].id == m->id && now - g_sn_join[pslot(idx)][j].t < 120000) {
            m->ter = g_sn_join[pslot(idx)][j].ter; g_sn_join[pslot(idx)][j].t = 0;
            if (g_sn_join[pslot(idx)][j].scout) { m->scout = 1; m->since = now ? now : 1; }   // SCOUTS ACROSS: on with its look
            return;
        }
}
// ACROSS: the beach for a push into land `land` aimed at `aim` - its tile nearest the aim with a sea within 2 tiles and
// no enemy defence it has seen in reach (work.c wk_danger), within SN_BEACH_R; 0: none
#define SN_BEACH_R 40
#define SN_ISLE_GUARD 5          // ISLAND GUARD: the least of the main force a territory of its across the water holds
#define SN_CROSS_T 480000        // ACROSS: a push with none of it over this long is given up
internal int sn_beach(unsigned idx, unsigned land, ivec2 aim, ivec2 *out) {
    for (int r = 0; r <= SN_BEACH_R; r++)
        for (int dx = -r; dx <= r; dx++)
            for (int dy = -r; dy <= r; dy += (abs(dx) == r || !r ? 1 : 2 * r)) {
                ivec2 q = iv2(aim.x + dx, aim.y + dy);
                if (area_id(q, 2) != land || !ocean_near(q, 2, NULL) || wk_danger(idx, q)) continue;
                *out = q;
                return 1;
            }
    return 0;
}
// PLANNED FOR LOSSES (the player 2026-11-18, of the sea round an enemy's land: "a landing will always be dangerus, it also
// should plan it push strength with the asumption that 1-2 transport be lost"): a push over the water is judged without
// the soldiers of its lost transports - one, two from 4 transports on, full loads of its transport type - and against
// the enemy at its beach as well as at its target (the weaker of the two). All of it lost: judged 0, whatever stands
// there (a push across has a second transport's worth at least). No wait for a safe sea (landing.c waited 3 minutes for
// one, then called it off): round an enemy's land there is none - the losses are planned for instead.
internal int sn_loss(ee_player *pl, int n) {
    int tt = ld_transport_type(pl), cap = tt ? ld_cap(tt) : 10;
    if (cap < 1) cap = 10;
    int ships = (n + cap - 1) / cap, lost = (ships > 3 ? 2 : 1) * cap;
    return lost < n ? lost : n;
}
// a soldier of the enemy at p (speed v) that walks to aim within SN_REACH_T, on aim's land (THE WHOLE TERRITORY)
internal int sn_in_time(ivec2 p, ivec2 aim, unsigned land, float v) {
    return v > 0 && sqrtf((float)ivec2_dist2(p, aim)) * SN_REACH_WAY <= v * SN_REACH_T && (!land || area_id(p, 2) == land);
}
// THE WHOLE TERRITORY: g_sgs_foe the enemy pl knows of in territory into (its defences, its soldiers), the defences
// whose reach takes aim in, the soldiers within SG_FOE of aim or coming in time (sn_in_time); g_sn_def_n, g_sn_reach_n
// how many of them are defences, coming in time
internal void sn_terr_foe(ee_player *pl, int into, ivec2 aim, int moved) {   // moved: those that moved on from there too (DEFEND TOGETHER)
    unsigned land = area_id(aim, 2);
    int nd = 0, nr = 0;
    st_side_clear(&g_sgs_foe);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (!o || player_get_index(o) <= 0 || !cv_alive(u) || !is_enemy(pl, o)) continue;
        int bld = class_is_building(unit_type_get_class_id(it.td));
        if (!bld && !cv_mil(it.td)) continue;
        if (!seen_by(u, pl)) continue;
        ivec2 p = unit_get_tile(u);
        int d2 = ivec2_dist2(p, aim), there = ter_near(p.x, p.y) == (unsigned)into;
        if (bld) {
            float rg, at;
            if (!defence_stats(u, &rg, &at) || at <= 0 || !unit_is_built(u) || (!there && (float)d2 > (rg + 1.0f) * (rg + 1.0f))) continue;
            nd += st_side_add(&g_sgs_foe, u);
            continue;
        }
        int coming = 0;
        if (!there && d2 > SG_FOE * SG_FOE) {
            ee_unit_stats *st = unit_get_stats(u);
            if (!sn_in_time(p, aim, land, st ? unit_stats_get_speed(st) : 0.0f)) continue;
            coming = 1;
        }
        if (st_side_add(&g_sgs_foe, u)) nr += coming;
    }
    struct intel *in = &g_intel[pslot(player_get_index(pl))];
    for (int k = 0; g_honest_vision && k < in->n; k++) {   // remembered soldiers, as cv_foe_mem: not those seen at its last look (above)
        struct intel_rec *e = &in->r[k];
        if (e->kind != 1 || (e->x < 0 && (!moved || e->x == -1)) || e->t == in->last || in->now - e->t > CV_MEMORY || e->owner <= 0) continue;
        void *o = game_player(e->owner);
        ee_unit_type *td = type_data(e->type);
        if (!o || !td || class_is_building(unit_type_get_class_id(td)) || !is_enemy(pl, o) || !cv_mil(td)) continue;
        ivec2 p = iv2(e->x < 0 ? INTEL_MOVED(e->x) : e->x, e->y);
        int coming = 0;
        if (ter_near(p.x, p.y) != (unsigned)into && ivec2_dist2(p, aim) > SG_FOE * SG_FOE) {
            ee_unit_stats *st = st_rec(o, e->type);
            if (!sn_in_time(p, aim, land, st ? unit_stats_get_speed(st) : 0.0f)) continue;
            coming = 1;
        }
        if (st_side_add_rec(&g_sgs_foe, e->type, e->owner, e->hp, e->x, e->y)) nr += coming;
    }
    g_sn_def_n = nd; g_sn_reach_n = nr;
}
// the soldiers u (n) against the enemy at aim - over the water (across) their losses planned for, and the beach too;
// into >= 0: against what it knows of that territory (THE WHOLE TERRITORY)
internal void sn_aid_sides(ee_player *pl, int v, ivec2 at) {   // A VASSAL'S AID: g_sgs_foe the enemies by at, v's soldiers and defences there added to g_sn_own
    ee_player *pv = player_at(v);
    st_side_clear(&g_sgs_foe);
    if (!pv) return;
    for (struct grid_it it = grid_it_box(at.x, at.y, SG_FOE, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (!o || player_get_index(o) <= 0 || !cv_alive(u)) continue;
        int foe = is_enemy(pl, o), d2 = ivec2_dist2(unit_get_tile(u), at);
        float rg, dmg;
        if (!foe && o != pv) continue;
        if (class_is_building(unit_type_get_class_id(it.td))) {
            if (!defence_stats(u, &rg, &dmg) || dmg <= 0 || !unit_is_built(u) || (float)d2 > (rg + 1.0f) * (rg + 1.0f)) continue;
        } else if (!cv_mil(it.td) || d2 > SG_FOE * SG_FOE) continue;
        if (foe && !seen_by(u, pl) && !seen_by(u, pv)) continue;
        st_side_add(foe ? &g_sgs_foe : &g_sn_own, u);
    }
}
// A VASSAL'S AID: g_sn_aid, and the vassal to help next (0 none) with the territory *from that sends its soldiers
internal int sn_aid_look(ee_player *pl, unsigned idx, const struct tv_st *s, int n, const int *ac, const ivec2 *rally, uint32_t now, int *from) {
    static short bld[PR_T], cnt[PR_T];
    static int sx[PR_T], sy[PR_T];
    static float d[PR_T];
    struct sn_st *z = &g_sn[idx];
    int who = 0, lost = 0;
    float bd = 0;
    *from = -1;
    memset(g_sn_aid, 0, sizeof g_sn_aid);
    for (int r = 0; r < n; r++) lost |= s->t[r].role != TVR_NONE && s->t[r].state == TV_UNSAFE;
    for (int v = 1; v < nplayers() && v < PLAYER_SLOTS; v++) {
        ee_player *pv = player_at(v);
        if (!pv || !lord_above(v, (int)idx) || is_out(pv)) continue;   // (its vassal's vassal too: diplo.c A VASSAL'S VASSAL)
        memset(bld, 0, (size_t)n * sizeof *bld); memset(cnt, 0, (size_t)n * sizeof *cnt);
        memset(sx, 0, (size_t)n * sizeof *sx); memset(sy, 0, (size_t)n * sizeof *sy);
        FOR_PLAYER_UNITS(u, pv) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !cv_alive(u) || !class_is_building(unit_type_get_class_id(td)) || is_wall(unit_type_get_id(td))) continue;
            ivec2 p = unit_get_tile(u);
            unsigned r = ter_near(p.x, p.y);
            if (r < (unsigned)n) bld[r]++;
        }
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_player *o = unit_get_owner(it.u);
            if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !cv_alive(it.u) || !ms_land_soldier(it.u, it.td)) continue;
            ivec2 p = unit_get_tile(it.u);
            unsigned r = ter_near(p.x, p.y);
            if (r >= (unsigned)n || !bld[r] || (!seen_by(it.u, pl) && !seen_by(it.u, pv))) continue;
            cnt[r]++; sx[r] += p.x; sy[r] += p.y;
        }
        struct sn_aid *a = &g_sn_aid[v];
        for (int r = 0; r < n; r++) if (cnt[r] > a->foes) { a->foes = cnt[r]; a->ter = r; }
        if (!a->foes) continue;
        ivec2 mid = iv2(sx[a->ter] / cnt[a->ter], sy[a->ter] / cnt[a->ter]);
        int best = 0x7FFFFFFF;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // the place: the one of them nearest their middle
            ee_player *o = unit_get_owner(it.u);
            if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !cv_alive(it.u) || !ms_land_soldier(it.u, it.td)) continue;
            ivec2 p = unit_get_tile(it.u);
            if (ter_near(p.x, p.y) != (unsigned)a->ter || (!seen_by(it.u, pl) && !seen_by(it.u, pv)) || ivec2_dist2(p, mid) >= best) continue;
            best = ivec2_dist2(p, mid); a->at = p;
        }
        int on = lost;
        for (int k = 0; k < SN_PUSHES; k++) on |= z->push[k].on && z->push[k].aid == v;
        if (on) continue;
        st_side_clear(&g_sn_own);
        sn_aid_sides(pl, v, a->at);
        if (st_ratio(&g_sn_own, &g_sgs_foe) >= SN_AID) continue;   // it deals with them alone
        sn_ways(a->ter, n, d);
        for (int r = 0; r < n; r++) {
            if (g_ter.t[r].water || s->t[r].role == TVR_NONE || ac[r] < SN_PUSH_MIN || !sn_calm(&s->t[r]) || d[r] >= 1e9f || now < z->calm_t[r]) continue;
            if (area_id(rally[r], 2) != area_id(a->at, 2)) continue;
            int busy = 0;
            for (int k = 0; k < SN_PUSHES; k++) busy |= z->push[k].on && z->push[k].from == r;
            if (!busy && (!who || d[r] < bd)) { who = v; bd = d[r]; *from = r; }
        }
    }
    return who;
}
internal float sn_judge(ee_player *pl, ee_unit *const *u, int n, int across, ivec2 aim, ivec2 beach, int into) {
    if (g_sn_aid_v) {
        st_side_clear(&g_sn_own);
        for (int k = 0; k < n; k++) st_side_add(&g_sn_own, u[k]);
        sn_aid_sides(pl, g_sn_aid_v, aim);
        g_sn_reach_n = g_sn_def_n = 0;
        return st_ratio(&g_sn_own, &g_sgs_foe);
    }
    int skip = across ? sn_loss(pl, n) : 0;
    if (across && skip >= n) return 0.0f;
    st_side_clear(&g_sn_own);
    for (int k = skip; k < n; k++) st_side_add(&g_sn_own, u[k]);
    if (into >= 0) sn_terr_foe(pl, into, aim, 0);
    else { stage_foe(pl, aim); g_sn_reach_n = g_sn_def_n = 0; }
    float r = st_ratio(&g_sn_own, &g_sgs_foe);
    if (across && ivec2_dist2(aim, beach) > SG_FOE * SG_FOE) {
        stage_foe(pl, beach);
        float rb = st_ratio(&g_sn_own, &g_sgs_foe);
        if (rb < r) r = rb;
    }
    return r;
}
// THE BRIDGEHEAD (the player 2026-11-18: "part of a push should be defensive infrastructure like towers, hospitals and
// temples"): the citizens a push across takes along (its first wave, 2 a transport, SN_CITS at most - ferry.c) build by
// its beach on the land it pushes into, in this order: a tower, a Hospital (the wounded heal there), a second tower, a
// Temple (the enemy's prophets' disasters, the plague's spread kept off) - the newest tower it can build, each when it
// can pay it, at the spot nearest the citizens' middle out of every enemy defence's reach it knows (work.c wk_danger),
// 3 tiles from the others; one laid every SN_BH_EVERY, all of them on the one going up; one it can't build or pay for
// SN_BH_PAY is dropped. A finished tower holds the ground (territories.c TV_HOLDS). All done, or the push over: the
// citizens are work.c's again where they stand (build.c's claim, the mines over there). Before, a push took no citizens:
// what it cleared got its tower once build.c's claim found a builder - one the ferry brought when none stood there.
// A BASE OVER THERE (the player, the same day: "the push citezens should start building up a full base when they have
// nothing better to do, production buildings are extremly valuable on enemy land since they can supply the fight directly
// and cut out the dangerus crossing"): after the first tower a production building, after the Temple a second one of
// another kind, a Town Center (a Settlement when it can't pay one: a drop site for those who work there after), a third
// tower - SN_BH in all. The production building: the first of produce.c's kinds the game offers that the bridgehead
// hasn't got. A soldier new within SN_BH_JOIN of a standing one (the game trains at the building it picks) is the push's
// (sn_bh_recruit): over there already, no crossing.
internal int sn_bh_has(ee_player *pl, ee_unit *u) {   // a citizen of a push's bridgehead (expand_has: work.c leaves it alone)
    struct sn_st *z = &g_sn[pslot(player_get_index(pl))];
    for (int k = 0; k < SN_PUSHES; k++)
        for (int j = 0; z->push[k].on && j < z->push[k].ncit; j++)   // the serial too: a dead one's address reused
            if (z->push[k].cit[j].u == u && z->push[k].cit[j].id == unit_get_serial(u)) return 1;
    return 0;
}
internal int sn_push_cits(unsigned idx, int k) {   // ferry.c: the citizens push k still wants taken along (its first wave)
    if (k < 0 || k >= SN_PUSHES) return 0;
    struct sn_push *p = &g_sn[pslot(idx)].push[k];
    return p->on && p->across && !p->waves ? p->cits_want - p->ncit : 0;
}
internal void sn_bh_land(unsigned idx, int k, ee_unit *u) {   // ferry.c: a citizen of push k put off by its beach
    if (k < 0 || k >= SN_PUSHES) return;
    struct sn_push *p = &g_sn[pslot(idx)].push[k];
    if (!p->on || p->ncit >= SN_CITS) return;
    p->cit[p->ncit].u = u; p->cit[p->ncit++].id = unit_get_serial(u);
}
internal int sn_bh_type(ee_player *pl, const struct sn_push *p, int kind) {
    static const int none[7];
    int t = kind == 0 ? tower_newest(pl) : kind == 1 ? UT(B_HOSPITAL) : kind == 2 ? UT(B_TEMPLE) : 0;
    if (kind == 3)   // A BASE OVER THERE: the first production kind it can build and hasn't got here
        for (int k = 0; k < PR_NK && !t; k++) {
            int c = g_ut[PR_KINDS[k]], had = 0;
            for (int j = 0; j < p->nbh; j++) had |= (p->bh[j].state == 1 || p->bh[j].state == 2) && p->bh[j].type == c;
            if (!had && ld_can_build(pl, c)) t = c;
        }
    if (kind == 4) t = ld_can_build(pl, UT(B_TOWN_CENTER)) && bd_pays(pl, UT(B_TOWN_CENTER), none) ? UT(B_TOWN_CENTER) : UT(B_SETTLEMENT);
    return t && ld_can_build(pl, t) ? t : 0;
}
// A BASE OVER THERE: a soldier new to the stations (m: its territory where it stands) by a production building of a
// push's bridgehead joins that push
internal void sn_bh_recruit(unsigned idx, struct sn_unit *m, uint32_t now) {
    ivec2 q = unit_get_tile(m->u);
    for (int k = 0; k < SN_PUSHES; k++) {
        struct sn_push *p = &g_sn[pslot(idx)].push[k];
        if (!p->on || !p->across || area_id(q, 2) != p->to_land) continue;
        for (int j = 0; j < p->nbh; j++) {
            if (p->bh[j].state != 2 || p->bh[j].kind != 3 || ivec2_dist2(q, p->bh[j].p) > SN_BH_JOIN * SN_BH_JOIN) continue;
            m->ter = p->from; p->recruits++;
            if (g_log) log_locked("# stations: P%u at %.1f min: the push into %d - a soldier trained at its bridgehead joins it (%d so far)\n", idx, now / 60000.0, p->into, p->recruits);
            return;
        }
    }
}
internal int sn_bh_spot(ee_player *pl, unsigned idx, struct sn_push *p, int type, ivec2 c, ivec2 *out) {
    ee_unit_type *td = type_data(type);
    int sz = td ? unit_type_get_size(td) : 1;
    if (sz < 1) sz = 1;
    for (int d = 2; d <= 12; d++)
        for (int dx = -d; dx <= d; dx++)
            for (int dy = -d; dy <= d; dy += (abs(dx) == d ? 1 : 2 * d)) {
                ivec2 q = iv2(c.x + dx, c.y + dy);
                int ok = area_id(q, 2) == p->to_land && !area_id(q, 1);
                for (int j = 0; j < p->nbh && ok; j++)   // room between them: a way through
                    if ((p->bh[j].state == 1 || p->bh[j].state == 2) && abs(p->bh[j].p.x - q.x) < sz + 3 && abs(p->bh[j].p.y - q.y) < sz + 3) ok = 0;
                if (!ok || !can_place_open(pl, type, q) || wk_danger(idx, q)) continue;
                *out = q;
                return 1;
            }
    return 0;
}
internal void sn_bridgehead(ee_player *pl, unsigned idx, struct sn_push *p, uint32_t now) {
    static const char *const nm[5] = { "tower", "Hospital", "Temple", "production building", "town building" };
    long sx = 0, sy = 0;
    int n = 0;
    for (int k = 0; k < p->ncit; k++) {
        if (!ex_alive(&p->cit[k], pl)) { p->cit[k--] = p->cit[--p->ncit]; continue; }
        if (unit_on_map(p->cit[k].u) && area_id(unit_get_tile(p->cit[k].u), 2) == p->to_land) { sx += unit_get_x(p->cit[k].u); sy += unit_get_y(p->cit[k].u); n++; }
    }
    if (!n) return;
    if (!p->nbh) {
        static const int plan[SN_BH] = { 0, 3, 1, 0, 2, 3, 4, 0 };
        for (int j = 0; j < SN_BH; j++) { memset(&p->bh[j], 0, sizeof p->bh[j]); p->bh[j].kind = plan[j]; }
        p->nbh = SN_BH;
    }
    ivec2 c = iv2((int)(sx / n), (int)(sy / n));
    int going = -1, left = 0;
    for (int j = 0; j < p->nbh; j++) {   // going up: finished or destroyed
        struct sn_bh *h = &p->bh[j];
        if (h->state != 1) continue;
        if (!unit_same(h->b, h->bid) || !unit_alive(h->b)) { h->state = 3; h->b = NULL; }
        else if (unit_get_physics(h->b) && unit_is_built(h->b)) h->state = 2;
        else { going = j; continue; }
        if (g_log) log_locked("# stations: P%u at %.1f min: the push into %d - the bridgehead's %s at %d,%d %s\n", idx, now / 60000.0, p->into, nm[h->kind], h->p.x, h->p.y, h->state == 2 ? "stands" : "is destroyed");
    }
    for (int j = 0; j < p->nbh && going < 0 && (!p->bh_t || now - p->bh_t >= SN_BH_EVERY); j++) {   // the next, in order
        struct sn_bh *h = &p->bh[j];
        if (h->state) continue;
        if (!h->t) h->t = now ? now : 1;
        static const int none[7];
        int t = sn_bh_type(pl, p, h->kind);
        if (!t || !bd_pays(pl, t, none)) {
            if (now - h->t < SN_BH_PAY) break;
            h->state = 3;
            if (g_log) log_locked("# stations: P%u at %.1f min: the push into %d - no %s for the bridgehead it can build and pay in %d s, dropped\n", idx, now / 60000.0, p->into, nm[h->kind], SN_BH_PAY / 1000);
            continue;
        }
        ivec2 at;
        ee_unit *b = sn_bh_spot(pl, idx, p, t, c, &at) ? lay_foundation(pl, t, at.x, at.y) : NULL;
        p->bh_t = now ? now : 1;
        if (g_log) log_locked("# stations: P%u at %.1f min: the push into %d - the bridgehead's %s (type %d) %s, %d citizens ashore\n", idx, now / 60000.0, p->into, nm[h->kind], t,
                              b ? "laid" : "has no room", n);
        if (!b) { h->state = 3; continue; }
        h->b = b; h->bid = unit_get_serial(b); h->type = t; h->p = at; h->state = 1; going = j;
    }
    for (int j = 0; j < p->nbh; j++) left += p->bh[j].state < 2;
    if (!left) {
        if (g_log) log_locked("# stations: P%u at %.1f min: the push into %d - the bridgehead done, %d citizens back to work\n", idx, now / 60000.0, p->into, p->ncit);
        p->ncit = 0;
        return;
    }
    if (going < 0) return;
    ee_unit *b = p->bh[going].b;
    for (int k = 0; k < p->ncit; k++) {   // all of them on the one going up
        ee_unit *u = p->cit[k].u;
        ee_goal *g = unit_get_goal(u);
        if (!unit_on_map(u) || (g && !strcmp(rtti_name(g), "EEUGBuildRepair@@") && goal_get_building(g) == b)) continue;
        bd_send(pl, u, b);
    }
}
// PRODUCTION WHERE THE FIGHT IS ([ai_base] fight_production (gone 2026-11-27: always on); army.c FILL, produce.c; the player 2026-11-19, of the
// soldiers a push's base over the water was to train: "its alredy decided by territory needs right? prioretising
// production buildings in fough in territories (invading or devending) would be a logical extension"). Where production
// stands followed the territories' needs (produce.c) - in quiet territories only - but not where a soldier was trained:
// the game hands an order to the producers of one region (ee_unit_mgr::train), the one the request's fourth value
// names, else the one with the most of them - home, whatever the order was for, and the bridgehead's Barracks trained
// none. So the order names (pass 0) a push's base over the water with a standing building that trains the type, else
// (and pass 1) the region of a territory of its under attack, holding (not TV_UNSAFE) and shortest of its share, with
// one in it; 0: none, the game's pick (and when nothing trains it there now). *kind: 0 the push's base, 1 defended
// MEASURED 2026-11-19 (head-to-head, Small Islands large, 4 AIs from epoch 5, 60 min, seeds 1-12 mirrored, 24 games, both
// sides with push_across): soldiers -0.5 (se 3.7), kills +6.8 (11.0), losses -0.7 (8.5), razed +0.8 (0.5), workers +1.2
// (0.7); held across the water about the same (citizens off the home island 21.4 against 19.7, buildings 8.1 against
// 7.2). Trained so: 644 soldiers for defended territories' regions, 23 at a push's base (few stand while their push is
// on: 12 production buildings laid by the B seats' bridgeheads in 82 pushes). No clear gain - ON all the same by the
// player's call (2026-11-19: "the gain sems small but there, and could make a bigger diffrence in a situation like we
// have here" - his game's island both AIs settled, where P2's soldiers took down P3's tower going up).
// A SHORT QUEUE (the player 2026-11-20: "why does p2 barely fill its pop limit even tough it has the resources for
// units?" - his P2 at minute 225, population 1043 of 1520 with 472 queued: one Tank Factory at the front 153 deep, a
// Siege Factory 29, five Barracks 37 each, 11 Barracks and every other building idle - queued units count against the
// cap, and every order went to the fight's few buildings): only a building whose queue holds fewer than SN_FP_QUEUE
// (the one in the making counted) is named; all of them busy, the game's pick.
#define SN_FP_QUEUE 3
internal int sn_fp_short(ee_unit *b) {
    int *qb = unit_get_queue_begin(b), *qe = unit_get_queue_end(b), cur = unit_get_producing(b);
    int nq = qb && qe > qb ? (int)(qe - qb) : 0;
    return nq + (cur > 0 && cur != 100000) < SN_FP_QUEUE;
}
internal unsigned sn_train_region(ee_player *pl, unsigned idx, int type, int pass, int *kind) {
    int pt = ap_producer(pl, type);
    if (!pt || pass > 1) return 0;
    struct sn_st *z = &g_sn[pslot(idx)];
    for (int k = 0; !pass && k < SN_PUSHES; k++) {
        struct sn_push *p = &z->push[k];
        if (!p->on || !p->across || !p->over) continue;
        for (int j = 0; j < p->nbh; j++) {
            struct sn_bh *h = &p->bh[j];
            if (h->state != 2 || h->type != pt || !unit_same(h->b, h->bid) || !unit_alive(h->b) || !sn_fp_short(h->b))
                continue;   // A SHORT QUEUE
            unsigned a = unit_region(h->b);
            if (a) { *kind = 0; return a; }
        }
    }
    struct tv_st *s = &g_tv[pslot(idx)];
    int n = s->n < PR_T ? s->n : PR_T, best = 0;
    unsigned area = 0;
    if (!n || s->version != g_ter.version) return 0;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || unit_type_get_id(td) != pt || !unit_alive(u) || !unit_on_map(u) || !unit_is_built(u) || !sn_fp_short(u)) continue;   // A SHORT QUEUE
        unsigned r = ter_near(unit_get_x(u), unit_get_y(u));
        if (r >= (unsigned)n || s->t[r].state == TV_UNSAFE || !g_pr_foe[pslot(idx)][r]) continue;
        int miss = (int)g_pr_share[pslot(idx)][r] - (int)g_pr_has[pslot(idx)][r];
        unsigned a = miss > best ? unit_region(u) : 0;
        if (a) { best = miss; area = a; }
    }
    if (area) *kind = 1;
    return area;
}
// ... BY TERRITORY (econ.c TRAINED WHERE WANTED, 2026-12-08): the territory itself, the order held to its producers -
// a region held a far building too (in the player's save the hero's region named held a Town Center 20 tiles from the
// front and one 170 off, the far one trained it). As sn_train_region, a push over land's own territory (where it
// gathers; since the same day, 0-9 soldiers an AI an hour in the tests below) as a push's base over the water (kind
// 0), and with no defended territory one short of its
// share where it stands (kind 2: a quiet one's soldiers trained there instead of at home and walked over); TER_NONE
// none, the game's pick. MEASURED 2026-12-08 against the region (head-to-head, [autotest] v_train_ter=0 for the
// region's side, mirrored, 6 seeds, 4 AIs from epoch 5, 60 min, the battery siege's TRAINED WHERE WANTED with it),
// territory - region per game: Continental large soldiers -2.4 (se 3.6), kills +2.8 (6.1), losses +5.1 (5.0); Small
// Islands large soldiers +0.7 (2.0), kills +3.8 (6.2), losses -1.3 (8.1), razed +1.2 (2.0) - no difference beyond the
// noise (8-23 soldiers an AI an hour go through it). ON: the place is the right one (the region's held 3 of 45 heroes)
internal unsigned sn_train_ter(ee_player *pl, unsigned idx, int type, int pass, int *kind) {
    int pt = ap_producer(pl, type);
    if (!pt || pass > 1) return TER_NONE;
    struct sn_st *z = &g_sn[pslot(idx)];
    for (int k = 0; !pass && k < SN_PUSHES; k++) {
        struct sn_push *p = &z->push[k];
        if (!p->on || !p->across || !p->over) continue;
        for (int j = 0; j < p->nbh; j++) {
            struct sn_bh *h = &p->bh[j];
            if (h->state != 2 || h->type != pt || !unit_same(h->b, h->bid) || !unit_alive(h->b) || !sn_fp_short(h->b))
                continue;   // A SHORT QUEUE
            unsigned r = ter_near(unit_get_x(h->b), unit_get_y(h->b));
            if (r != TER_NONE) { *kind = 0; return r; }
        }
    }
    struct tv_st *s = &g_tv[pslot(idx)];
    int n = s->n < PR_T ? s->n : PR_T, best[2] = { 0, 0 }, npf = 0;
    unsigned at[2] = { TER_NONE, TER_NONE }, pf[SN_PUSHES];
    if (!n || s->version != g_ter.version) return TER_NONE;
    for (int k = 0; !pass && k < SN_PUSHES; k++)   // a push over land: where it gathers, the territory it sets out from
        if (z->push[k].on && !z->push[k].across && z->push[k].from >= 0) pf[npf++] = (unsigned)z->push[k].from;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || unit_type_get_id(td) != pt || !unit_alive(u) || !unit_on_map(u) || !unit_is_built(u) || !sn_fp_short(u)) continue;   // A SHORT QUEUE
        unsigned r = ter_near(unit_get_x(u), unit_get_y(u));
        for (int j = 0; j < npf; j++) if (r == pf[j]) { *kind = 0; return r; }
        if (r >= (unsigned)n || s->t[r].state == TV_UNSAFE) continue;
        int miss = (int)g_pr_share[pslot(idx)][r] - (int)g_pr_has[pslot(idx)][r], c = g_pr_foe[pslot(idx)][r] ? 0 : 1;
        if (miss > best[c]) { best[c] = miss; at[c] = r; }
    }
    *kind = at[0] != TER_NONE ? 1 : 2;
    return at[0] != TER_NONE ? at[0] : at[1];
}
// THE COUNTDOWN, across the water (the player's game 2026-12-16: 500 soldiers, none over in 30 minutes - two transports
// just under the crossing's limit sailed, the rest were held, and loaded waves of 15 unloaded at home again by THE LAST
// WORD): what push k is still held to of its usual measures (1: all, 0: none) - wn_bar's with the time it takes to get
// there, SN_RUSH_SEA, off what is left; 1 for any push not at the Wonder
// MEASURED 2026-12-16 (his save at minute 323, his side idle, 65 warships; the ferry's FY_TRIPS 48 with it): the countdown
// broken in 6 of 14 games, before in 0 of 3 - all 442 soldiers set out at once on 37 transports; with 16 trips at most
// 0 of 4, the 15 transports of a wave nearly all sunk
#define SN_RUSH_SEA 600
internal float sn_rush(unsigned idx, int k) {
    const struct sn_st *z = &g_sn[pslot(idx)];
    ivec2 at;
    int left = -1;
    if (k < 0 || k >= SN_PUSHES || !z->push[k].on || z->wout != z->push[k].into + 1 || !wn_target((int)pslot(idx), &at, &left) || left < 0) return 1.0f;
    return wn_bar(left > SN_RUSH_SEA ? left - SN_RUSH_SEA : 0);
}
// THE LAST WORD (ferry.c, as landing.c's before it sails): push k's first wave aboard, soldiers u (n) - judged at once
// against the beach and the target, its losses planned for; under SN_LAST for SN_LAST_WEAK it is called off (unloaded at
// home): 1 go, 0 wait, -1 called off
internal int sn_last_word(ee_player *pl, unsigned idx, int k, ee_unit *const *u, int n, uint32_t now) {
    if (k < 0 || k >= SN_PUSHES) return 1;
    struct sn_push *p = &g_sn[pslot(idx)].push[k];
    if (!p->on || p->over || p->waves > 1) return 1;   // a later wave goes to those over
    if (!p->judge_t || now - p->judge_t >= 2000) { p->judge_r = sn_judge(pl, u, n, 1, p->at, p->beach, -1); p->judge_t = now ? now : 1; }
    if (p->judge_r >= SN_LAST * sn_rush(idx, k)) { p->weak_t = 0; return 1; }   // (THE COUNTDOWN: less asked as it runs)
    if (!p->weak_t) {
        p->weak_t = now ? now : 1;
        if (g_log) log_locked("# stations: P%u at %.1f min: the push into %d - %d soldiers aboard judged %.2f at the beach and the target, their losses planned for (enemy there: %d)\n",
                              idx, now / 60000.0, p->into, n, (double)p->judge_r, g_sgs_foe.n);
    }
    if (now - p->weak_t < SN_LAST_WEAK) return 0;
    return -1;
}
internal void sn_push_off(unsigned idx, int k, const char *why, uint32_t now) {   // ferry.c: push k called off
    struct sn_st *z = &g_sn[pslot(idx)];
    struct sn_push *p = &z->push[k];
    p->on = 0; p->end_t = now ? now : 1; p->wait = SN_CALLED_OFF; p->ncit = 0;
    for (int i = 0; i < z->n; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;   // back to their station
    if (p->from >= 0 && p->from < PR_T) z->calm_t[p->from] = p->end_t + p->wait;
    if (g_log) log_locked("# stations: P%u at %.1f min: the push from territory %d into %d is over - %s (judged %.2f)\n", idx, now / 60000.0, p->from, p->into, why, (double)p->judge_r);
}
// ACROSS: the soldiers of push k still on the land it left (siege too), nearest `toward` first, into out (max): how many
internal int expand_has(ee_player *pl, ee_unit *u);
internal int sn_push_pick(ee_player *pl, int k, ivec2 toward, ee_unit **out, int max) {
    unsigned idx = pslot(player_get_index(pl));
    struct sn_st *z = &g_sn[idx];
    static int *d, d_cap;
    int got = 0;
    if (k < 0 || k >= SN_PUSHES || !SN_SCRATCH(d, z->n)) return 0;
    struct sn_push *p = &z->push[k];
    if (!p->on || !p->across) return 0;
    for (int i = 0; i < z->n; i++) {
        struct sn_unit *m = &z->m[i];
        d[i] = -1;
        if (m->ter != p->from || m->scout || m->pool == SNP_AA) continue;
        if (!unit_same(m->u, m->id) || !unit_alive(m->u) || !unit_on_map(m->u)) continue;   // by serial: ferry.c asks
        if (area_id(unit_get_tile(m->u), 2) != p->from_land || expand_has(pl, m->u)) continue;
        d[i] = ivec2_dist2(unit_get_tile(m->u), toward);
    }
    while (got < max) {
        int b = -1;
        for (int i = 0; i < z->n; i++) if (d[i] >= 0 && (b < 0 || d[i] < d[b])) b = i;
        if (b < 0) break;
        out[got++] = z->m[b].u; d[b] = -1;
    }
    return got;
}
// THE FERRY SERVICE (expand.c): the main force's share and those stationed, by land - sn_give walks the land only, so a
// territory across the water keeps short of its share, however many stand spare at home. at: the place of the land's
// territory shortest of its share; gap: what its territories are short of as GIVING counts it, less what they have
// beyond their shares (> 0 short, < 0 spare). Each look; sn_ferry_pick takes the spare ones of a land for the transport.
#define SN_LANDS 16
struct sn_land { unsigned land; int want, have, gap, hot; ivec2 at; };   // hot: a territory of its under attack (the crossing: an important delivery)
internal short g_sn_ptc[PLAYER_SLOTS][SNP_N][PR_T];   // each pool's shares by territory, the last look (sn_ferry_pick)
internal struct sn_lands { uint32_t t; int n; struct sn_land l[SN_LANDS]; } g_snl[PLAYER_SLOTS][SNP_N];   // by pool (main force, siege, anti-air)
// EVERY POOL BY THE FERRY (the player 2026-11-20, of the anti-air - "anti air never gets redistributed via ferrys right?,
// there a 100 or so mobile aa in one place" - then "why do we need to add this as a special case for evrething? there is
// no reason why anething should be disalowed from using ferries when it would distribute over land", and "siege also
// seems stuck on one island"): the lands table and the ferry's pick were the main force's alone; now every pool's
// shares are counted by land the same way (sn_lands) and the ferry serves each (ferry.c, trip kind 1 with its pool).
internal void sn_lands(unsigned idx, int pool, int n, const int *tc, const struct tv_st *s, const ivec2 *rally, uint32_t now) {
    struct sn_lands *L = &g_snl[pslot(idx)][pool];
    struct sn_st *z = &g_sn[pslot(idx)];
    static int ac[PR_T];
    int worst[SN_LANDS];
    memset(ac, 0, (size_t)n * sizeof *ac);
    for (int i = 0; i < z->n; i++) if (z->m[i].pool == pool && !z->m[i].scout && z->m[i].ter >= 0 && z->m[i].ter < n) ac[z->m[i].ter]++;
    L->n = 0; L->t = now ? now : 1;
    for (int r = 0; r < n; r++) {
        g_sn_ptc[pslot(idx)][pool][r] = (short)tc[r];
        if (g_ter.t[r].water || (!tc[r] && !ac[r])) continue;
        unsigned a = sn_land_of(r, rally[r]);
        if (!a) continue;
        int k = 0;
        while (k < L->n && L->l[k].land != a) k++;
        if (k == L->n) { if (k == SN_LANDS) continue; L->l[k].land = a; L->l[k].want = L->l[k].have = 0; L->l[k].gap = L->l[k].hot = 0; L->l[k].at = rally[r]; worst[k] = -0x7FFFFFFF; L->n++; }
        L->l[k].want += tc[r]; L->l[k].have += ac[r];
        // short as GIVING has it over land (sn_give: by SN_BAND of its share, SN_BAND_MIN at least, or by any under
        // attack) - a land short by a soldier or two at every change of the shares sent 2.5 trips an AI back the
        // way one had come within 10 minutes (Small Islands large, 10 seeds); spare: any beyond the share
        int df = tc[r] - ac[r], hard = s->t[r].foe > 0 && s->t[r].role != TVR_NONE;
        L->l[k].hot |= hard;
        if (df < 0) L->l[k].gap += df;
        else if (hard || df >= (tc[r] * SN_BAND > SN_BAND_MIN ? tc[r] * SN_BAND : SN_BAND_MIN)) L->l[k].gap += df;
        if (df > worst[k]) { worst[k] = df; L->l[k].at = rally[r]; }
    }
}
internal unsigned sn_land_of(int r, ivec2 rally) {
    unsigned a = area_id(rally, 2);
    return a ? a : area_id(g_ter.t[r].c, 2);
}
// the units of pool `pool` on land `land` beyond their territories' shares (not a push's, not where the enemy is),
// nearest to `toward` first, into out (at most max): how many
internal int expand_has(ee_player *pl, ee_unit *u);   // expand.c: a passenger of one of its ferries
internal int sn_ferry_pick(ee_player *pl, int pool, unsigned land, ivec2 toward, ee_unit **out, int max) {   // EVERY POOL BY THE FERRY: pool's
    unsigned idx = pslot(player_get_index(pl));
    struct sn_st *z = &g_sn[idx];
    struct tv_st *s = &g_tv[idx];
    static short cnt[PR_T];
    static int *dist, dist_cap;
    int n = s->n < PR_T ? s->n : PR_T, got = 0;
    if (!SN_SCRATCH(dist, z->n)) return 0;
    memset(cnt, 0, (size_t)n * sizeof *cnt);
    for (int i = 0; i < z->n; i++) if (z->m[i].pool == pool && !z->m[i].scout && z->m[i].ter >= 0 && z->m[i].ter < n) cnt[z->m[i].ter]++;
    for (int i = 0; i < z->n; i++) {
        struct sn_unit *m = &z->m[i];
        dist[i] = -1;
        if (m->pool != pool || m->scout || m->ter < 0 || m->ter >= n || cnt[m->ter] <= g_sn_ptc[idx][pool][m->ter] || s->t[m->ter].foe > 0) continue;
        if (!unit_same(m->u, m->id) || !unit_alive(m->u) || !unit_on_map(m->u)) continue;   // by serial: ferry.c asks
        if (area_id(unit_get_tile(m->u), 2) != land || expand_has(pl, m->u)) continue;
        if (m->stash_t && bk_walking_into(m->u)) continue;   // THE RESERVE's: on its way into a Fortress (the ferry took a tenth of the loads off the way, THE LOADS)
        int pushing = 0;
        for (int k = 0; k < SN_PUSHES; k++) pushing |= z->push[k].on && z->push[k].from == m->ter;
        if (!pushing) dist[i] = ivec2_dist2(unit_get_tile(m->u), toward);
    }
    while (got < max) {
        int b = -1;
        for (int i = 0; i < z->n; i++) if (dist[i] >= 0 && cnt[z->m[i].ter] > g_sn_ptc[idx][pool][z->m[i].ter] && (b < 0 || dist[i] < dist[b])) b = i;
        if (b < 0) break;
        out[got++] = z->m[b].u; cnt[z->m[b].ter]--; dist[b] = -1;
    }
    return got;
}
// SIEGE AT THE GATES: unit id attacks target, by the player's attack message on a selection of it (engine/editor_orders.c's way)
internal void sn_attack_msg(ee_player *pl, uint32_t id, ee_unit *target) {
    static __attribute__((aligned(8))) uint8_t mem[0x40];
    uint32_t ids[1] = { id };
    uint32_t *sel[3] = { NULL, ids, ids + 1 };
    msg_as_select(pl, sel);
    memset(mem, 0, sizeof mem);
    attack_msg_make((ee_attack_msg *)mem, msg_as_begin(pl), (unsigned)unit_get_serial(target), 0);
    msg_execute((ee_msg *)mem);
    msg_as_end(pl);
}
// DEMOLITION, A BREACH: u attacks an enemy wall piece or gate - a gate by the player's attack message as SIEGE AT THE
// GATES does (an attack goal made on a gate crashed the game), a piece by the goal: 1 ordered
internal int sn_attack_piece(ee_player *pl, ee_unit *u, ee_unit *target) {
    ee_unit_type *td = unit_get_type_data(target);
    if (td && unit_type_get_class_id(td) == CLS_GATE) { sn_attack_msg(pl, (uint32_t)unit_get_serial(u), target); return 1; }
    ee_goal *g = goal_attack(u, target);
    return g && unit_goal(u, g, 0, 0x1F40);
}
// SIEGE AT THE GATES: the nearest enemy gate pl knows within r of p
internal ee_unit *sn_gate_near(ee_player *pl, ivec2 p, int r) {
    ee_unit *best = NULL;
    int bd = 0x7FFFFFFF;
    for (struct grid_it it = grid_it_box(p.x, p.y, r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (unit_type_get_class_id(it.td) != CLS_GATE || !unit_alive(u) || !o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !seen_by(u, pl)) continue;
        int d = ivec2_dist2(unit_get_tile(u), p);
        if (d <= r * r && d < bd) { bd = d; best = u; }
    }
    return best;
}
// THE GATE FIRST (the player 2026-12-06, his game's P2 at P3's gate, a push of 290 with ten siege engines beside it:
// "does the breaching logic alredy prefer gates of wall pieces? the ai should also be more agressive about puning holes
// into walls and gates"): the piece a breach goes at is an enemy gate within SN_GATE_PREFER tiles of the wall piece
// on its way where there is one - twice a piece's hit points (Medieval: 20000 and 10000), but its fall opens the
// gate's width, not a gap a unit wide the push trickles through
#define SN_GATE_PREFER 6
internal ee_unit *sn_breach_pick(ee_player *pl, ee_unit *piece) {
    ee_unit_type *td = piece ? unit_get_type_data(piece) : NULL;
    if (!td || unit_type_get_class_id(td) == CLS_GATE) return piece;
    ee_unit *g = sn_gate_near(pl, unit_get_tile(piece), SN_GATE_PREFER);
    return g ? g : piece;
}
internal int raiders_near(ee_player *pl, ivec2 p, int r);   // attack.c
// THE RIDE: a soldier of push p that may go along
internal int sn_rides(struct sn_unit *m, struct sn_push *p) {
    return m->ter == p->from && m->pool == SNP_MAIN && !m->scout && !m->run_t && unit_speed(m->u) >= SN_RIDE_SPEED &&
           unit_get_hp(m->u) * 100 >= unit_hp_max(m->u) * SN_RIDE_HP && ivec2_dist2(unit_get_tile(m->u), p->mmid) <= SN_RIDE_BODY * SN_RIDE_BODY;
}
// push p's ride on the Wonder at wat, left s before its side wins: the one gathering sent off, a new one
internal void sn_ride(ee_player *pl, unsigned idx, struct sn_st *z, struct sn_push *p, int nn, ivec2 lead, ivec2 wat, int left, uint32_t now) {
    if (p->ride_t && !p->ride_go) {
        int on = 0, at = 0;
        for (int i = 0; i < nn; i++) if (z->m[i].run_t && z->m[i].ter == p->from) { on++; at += ivec2_dist2(unit_get_tile(z->m[i].u), p->ride_at) <= SN_RIDE_GATHER * SN_RIDE_GATHER; }
        if (at * 10 >= on * 7 || now - p->ride_t >= SN_RIDE_MUSTER) {
            p->ride_go = now ? now : 1;
            for (int i = 0; i < nn; i++) if (z->m[i].run_t && z->m[i].ter == p->from) z->m[i].order_t = 0;
        }
    }
    int d2 = ivec2_dist2(p->mmid, wat), near_ = d2 < SN_RIDE_NEAR * SN_RIDE_NEAR, c = 0;
    int need = left < SN_RIDE_LAST ? SN_RIDE_FEW : left < SN_RIDE_HURRY || near_ ? SN_RIDE_LATE : SN_RIDE_N;
    if (p->breach || p->across || d2 > SN_RIDE_FROM * SN_RIDE_FROM || (p->ride_t && now - p->ride_t < SN_RIDE_EVERY)) return;
    for (int i = 0; i < nn; i++) c += sn_rides(&z->m[i], p);
    if (c < need || (!near_ && left >= SN_RIDE_LAST && !raiders_near(pl, p->mmid, SN_RIDE_FIGHT))) return;
    ee_unit *piece = NULL;
    ivec2 pat = iv2(0, 0);
    if (!sn_ring_open(lead) && sn_way_piece(pl, lead, wat, &piece, &pat) == 1 && unit_get_owner(piece) != pl && seen_by(piece, pl) && (piece = sn_breach_pick(pl, piece)) != NULL) {   // not open: the push at that piece first
        p->breach = 1; p->wall = unit_get_tile(piece); p->force_t = p->way_t = now ? now : 1; z->breaches++;
        for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from && !z->m[i].run_t) z->m[i].order_t = 0;
        if (g_log) log_locked("# stations: P%u at %.1f min: the ride for the Wonder waits - a wall in its way at %d,%d: a breach\n", idx, now / 60000.0, p->wall.x, p->wall.y);
        return;
    }
    p->ride_t = now ? now : 1; p->ride_go = 0; p->ride_at = p->mmid;
    for (int i = 0; i < nn; i++) if (sn_rides(&z->m[i], p)) { z->m[i].run_t = p->ride_t; z->m[i].order_t = 0; }
    if (g_log) log_locked("# stations: P%u at %.1f min: THE RIDE - %d of the push's %d soldiers at %d,%d ride for the Wonder at %d,%d (%d tiles, %d s left)\n", idx, now / 60000.0, c, p->mn, p->mmid.x, p->mmid.y, wat.x, wat.y, (int)sqrtf((float)d2), left);
}
// THE SIEGE'S ESCORT at p: SN_SIEGE_ESCORT of pl's soldiers within SN_SIEGE_NEAR (until 2026-12-06 the push's middle
// there - a push of 290 spread over 40 tiles had it far behind its front, and its siege stood beside the gate unused)
internal int sn_escorted(ee_player *pl, ivec2 p) {
    int n = 0;
    for (struct grid_it it = grid_it_box(p.x, p.y, SN_SIEGE_NEAR, 1); grid_it_next(&it); )
        if (unit_get_owner(it.u) == pl && unit_alive(it.u) && is_soldier(it.td) && ivec2_dist2(unit_get_tile(it.u), p) <= SN_SIEGE_NEAR * SN_SIEGE_NEAR && ++n >= SN_SIEGE_ESCORT) return 1;
    return 0;
}
internal void sn_count(const struct sn_st *z, int pool, int n, int *ac) {   // the stationed of a pool counted by territory into ac
    memset(ac, 0, (size_t)n * sizeof *ac);
    for (int i = 0; i < z->n; i++) if (z->m[i].pool == pool && !z->m[i].scout && z->m[i].ter >= 0 && z->m[i].ter < n) ac[z->m[i].ter]++;
}
// the stationed of a pool counted by territory into ac; then the territories short of tc are given those of the
// nearest with more: 1 where anything moved
internal int sn_give(struct sn_st *z, int pool, int n, const int *tc, int *ac, const struct tv_st *s, int *budget) {
    static uint8_t vis[PR_T], done[PR_T], dep[PR_T];
    static short q[PR_T];
    int any = 0;
    uint32_t tnow = game_time();
    sn_count(z, pool, n, ac);
    memset(done, 0, (size_t)n);
    while (*budget > 0) {
        int r = -1, best = 0;
        for (int k = 0; k < n; k++) {
            int df = tc[k] - ac[k], hard = s->t[k].foe > 0 && s->t[k].role != TVR_NONE;
            if (done[k] || df <= 0 || (!hard && df < (tc[k] * SN_BAND > SN_BAND_MIN ? tc[k] * SN_BAND : SN_BAND_MIN))) continue;
            int pr = df + (hard ? 100000 : 0);
            if (pr > best) { best = pr; r = k; }
        }
        if (r < 0) break;
        done[r] = 1;
        memset(vis, 0, (size_t)n);
        int qh = 0, qt = 0;
        q[qt++] = (short)r; vis[r] = 1; dep[r] = 0;
        ivec2 border;
        int secret = sch_stands((unsigned)(z - g_sn), r, &border);   // scheme.c: where its army gathers by a neighbour's border
        int hard_r = s->t[r].foe > 0 && s->t[r].role != TVR_NONE, far_ = hard_r || secret ? SN_GIVE_STEPS_ATTACK : SN_GIVE_STEPS;
        while (qh < qt && tc[r] > ac[r] && *budget > 0) {
            int o = q[qh++];
            // BY STEPS (the player 2026-11-15: "units still get send over half the map, they should do a simple pathfind how
            // many territores they are away, with incresing cost, neasrt first, very far might not be worth the move at all
            // and its better to produce locally"): the nearest territory with more than its share first, as before; one
            // step further keeps one more of its surplus for each step beyond the first, and beyond SN_GIVE_STEPS
            // territories (SN_GIVE_STEPS_ATTACK for one under attack) nobody is sent - what stays missing there is
            // produce.c's claim: it builds its own production.
            int give = o != r ? ac[o] - tc[o] - (hard_r ? 0 : dep[o] - 1) : 0;
            for (int i = 0; i < z->n && give > 0 && tc[r] > ac[r] && *budget > 0; i++) {
                struct sn_unit *m = &z->m[i];
                if (m->pool != pool || m->scout || m->ter != o) continue;
                if (!hard_r && m->moved_t && tnow >= m->moved_t && tnow - m->moved_t < SN_STAY) continue;   // it has just been sent somewhere: it stays (the shares shift with every look - 400 to 680 changes of station a player in 75 minutes)
                int pushing = 0;
                for (int p = 0; p < SN_PUSHES; p++) {
                    if (!z->push[p].on || z->push[p].from != o) continue;
                    if (secret && !z->push[p].across && z->push[p].judge_r >= SN_PUSH && ivec2_dist2(unit_get_tile(m->u), border) < ivec2_dist2(unit_get_tile(m->u), z->push[p].mmid)) continue;   // strong enough without those nearer the border
                    pushing = 1;
                }
                pushing |= z->call_t && z->call_r == o && tnow >= z->call_t && tnow - z->call_t < SN_CALL;   // THE CALL: gathering for one
                if (pushing && !secret) break;   // a territory that is pushing gives none
                if (pushing) continue;
                m->ter = (short)r; m->order_t = 0; m->moved_t = tnow ? tnow : 1;
                ac[o]--; ac[r]++; give--; (*budget)--; z->moved++; any = 1;
            }
            for (int k = 0; k < g_ter.t[o].nbn; k++) {
                unsigned w = g_ter.nb[g_ter.t[o].nb0 + k].to;
                if (w < (unsigned)n && !vis[w] && !g_ter.t[w].water && qt < PR_T && dep[o] < far_) { vis[w] = 1; dep[w] = (uint8_t)(dep[o] + 1); q[qt++] = (short)w; }
            }
        }
    }
    return any;
}
// build.c's claim: a push of its holds the territory it cleared
internal int sn_holding(unsigned idx, int r, ivec2 *at) {   // *at: where its soldiers stand
    for (int k = 0; k < SN_PUSHES; k++) if (g_sn[pslot(idx)].push[k].on && g_sn[pslot(idx)].push[k].hold_t && g_sn[pslot(idx)].push[k].into == r) { *at = g_sn[pslot(idx)].push[k].at; return 1; }
    return 0;
}
// THE NEXT GOAL AT ONCE (explore.c; the player 2026-11-20: "exploring is very slow, with much idle time, scouts should
// get a new order the moment they reached their goal"): between the looks, every XP_STEP, a scout walking through its
// territory whose goal is done (uncovered, looked at) or that stands idle gets the next one there; none left: the
// next look moves it on
internal void sn_scouts_step(ee_player *pl, struct sn_st *z, unsigned idx, uint32_t now) {
    if (!g_honest_map || (z->step_t && now >= z->step_t && now - z->step_t < XP_STEP)) return;
    z->step_t = now ? now : 1;
    for (int i = 0; i < z->n; i++) {
        struct sn_unit *m = &z->m[i];
        if (m->scout != 1 || m->look.x < 0 || m->ter < 0 || m->ter >= PR_T || (unsigned)m->ter >= (unsigned)g_ter.n) continue;
        if (!unit_same(m->u, m->id) || !unit_alive(m->u) || !unit_on_map(m->u)) continue;
        if (!xp_done(idx, pl, m->look) && !ar_idle(m->u)) continue;   // on its way
        ivec2 p = unit_get_tile(m->u), lk;
        if (!xp_goal(idx, pl, p, g_ter.t[m->ter].c, 0, m->ter, NULL, &lk) && !xp_stale(idx, pl, p, m->ter, &lk)) continue;
        if (lk.x == m->look.x && lk.y == m->look.y) continue;
        m->look = lk; m->since = now ? now : 1;
        if (sn_order(z, m, 0, lk, 0, now)) z->looks++;
    }
}
// THE LOADS (THE RESERVE, both ways): every soldier sent into a Fortress is followed until it is inside (its holder that
// Fortress), dead, its load order gone (another order took it: not walking in, not inside) or SN_RES_WALK on its way -
// the player's game of 2026-11-22 logged "3957 in" with its Fortresses holding 0 and nothing said so. Counted by the
// Fortress's territory; "# reserve:" a minute.
#define SN_STASH 512
struct sn_stash { ee_unit *u, *fo; int id, fo_id; short ter; uint32_t t; };   // fo_id: the Fortress's serial
enum { SNL_ORDERED, SNL_IN, SNL_FAILED, SNL_N };
internal struct { int n, walking, walking_long; unsigned ordered, in, died, dropped, walked, gone; struct sn_stash e[SN_STASH]; } g_sns[PLAYER_SLOTS];
internal uint16_t g_sn_rt[PLAYER_SLOTS][SNL_N][PR_T];   // by territory: loads ordered, inside, failed
internal void sn_stash_add(unsigned idx, ee_unit *u, ee_unit *fo, int ter, uint32_t now) {
    typeof(&g_sns[0]) S = &g_sns[pslot(idx)];
    g_sns[pslot(idx)].ordered++;
    if (ter >= 0 && ter < PR_T && g_sn_rt[pslot(idx)][SNL_ORDERED][ter] < 65535) g_sn_rt[pslot(idx)][SNL_ORDERED][ter]++;
    if (S->n >= SN_STASH) return;   // full: counted, not followed
    struct sn_stash *e = &S->e[S->n++];
    e->u = u; e->fo = fo; e->id = unit_get_serial(u); e->fo_id = unit_get_serial(fo); e->ter = (short)ter;
    e->t = now ? now : 1;
}
internal int sn_holds(ee_unit *f, void *h) { return h && (h == (void *)f || h == (void *)unit_get_physics(f)); }
internal void sn_stash_look(unsigned idx, uint32_t now) {
    typeof(&g_sns[0]) S = &g_sns[pslot(idx)];
    int w = 0;
    S->walking = S->walking_long = 0;
    for (int i = 0; i < S->n; i++) {
        struct sn_stash *e = &S->e[i];
        int fk = -1, res = 0;   // 1 inside, 2 died, 3 another order took it (healing, a muster, a strike: neither walking in nor inside), 4 walked too long, 5 its Fortress gone
        // its Fortress still that unit, and still in bunker.c's list (by serial too: a new one may have its address)
        int fo_ok = unit_same(e->fo, e->fo_id);
        for (int k = 0; fo_ok && k < g_bk[idx].nf && fk < 0; k++)
            if (bk_fo_ok(idx, k) && g_bk[idx].f[k] == e->fo && g_bk[idx].fid[k] == e->fo_id) fk = k;
        if (!unit_same(e->u, e->id) || !unit_alive(e->u)) res = 2;
        else if (!unit_on_map(e->u)) {
            void *h = unit_get_holder(e->u);
            // in a Fortress of its (its own, or one it was put in instead)
            for (int k = 0; k < g_bk[idx].nf && !res; k++)
                if (bk_fo_ok(idx, k) && sn_holds(g_bk[idx].f[k], h)) res = 1;
        }
        else if (fk < 0) res = 5;
        else if (!sn_holds(e->fo, bk_walking_into(e->u))) res = now - e->t >= 3000 ? 3 : 0;
        else if (now - e->t >= SN_RES_WALK) res = 4;
        if (!res) { S->walking++; S->walking_long += now - e->t >= 60000; S->e[w++] = *e; continue; }
        if (res == 1) S->in++; else if (res == 2) S->died++; else if (res == 3) S->dropped++; else if (res == 4) S->walked++; else S->gone++;
        int b = res == 1 ? SNL_IN : SNL_FAILED;
        if (e->ter >= 0 && e->ter < PR_T && g_sn_rt[pslot(idx)][b][e->ter] < 65535) g_sn_rt[pslot(idx)][b][e->ter]++;
        if (res == 4 && g_log) log_locked("# reserve: P%u at %.1f min: a soldier at %d,%d sent into the fortress at %d,%d %d s ago is not inside - given up\n", idx, now / 60000.0,
                                          unit_get_x(e->u), unit_get_y(e->u), unit_get_x(e->fo), unit_get_y(e->fo), (int)((now - e->t) / 1000));
    }
    S->n = w;
}
// THE RESERVE BY TERRITORY ([ai_base] stash_by_territory (gone 2026-11-27: always on); [autotest] v_stash_by_territory; the player 2026-11-22: "let's
// do it properly, fortresses belong to territory, and in turn territories have a stash capacity, that also causes
// fortresses to be built where they are needed etc", and before it "we already have a system to distribute and move
// soldiers, are fortresses and stash outside of that?" - the reserve had loaded the soldiers nearest any Fortress by
// plain distance, its station, its territory and its land aside: soldiers on the island beside P3's 14 Fortresses got
// the load again and again and walked in circles on the beach, the game waiting for a transport nobody sent).
//   A FORTRESS is its territory's: the one it stands in (ter_near), on that territory's land.
//   THE CAPACITY - how many of the reserve's soldiers a territory holds: the reserve's whole (what is inside and on the
//     way, and what the population cap sends in this look - room, claim, FULL STEAM as before) by the territories'
//     shares of the force (the stations' main force and siege in soldiers: a front's guard, its attacks, its
//     exploration - the backland none); a territory with enemy soldiers in it or being lost none. A capacity worth
//     fewer than SN_RES_TER_MIN goes to the neighbour on its land with the most, else to the most on its land (a
//     Fortress holds 40: soldiers' worth of a few in each of 12 territories would be 12 Fortresses half used).
//   IN - only its own: a territory with room (capacity less what is inside and walking in) sends soldiers stationed
//     there into its Fortresses, the nearest first, of its land only, by the stations' order (claims.c: routine, it asks
//     first - healing, cover, a strike keep theirs), none fighting or under SN_RES_HP; a territory with too few for its capacity is short of its share
//     and the stations' giving brings it soldiers (SN_GIVE_STEPS over land, across water by the ferry), who go in at the
//     next look. Never one that pushes or gathers for one.
//   OUT - for a territory under attack (SN_RES_FOE) its own Fortresses first, then those nearest it on its land - none
//     from across the water; for room the territory most over its capacity first, the fullest among equals. A soldier
//     out (within SN_RES_OUT_R of one of its Fortresses) is that territory's again: stationed where it stood stashed.
//   FORTRESSES WHERE THEY ARE NEEDED - FORTRESSES AHEAD by territory: the room wanted ahead (SN_RES_AHEAD a production
//     building) joins the reserve's whole and is divided as the capacity; the territory whose Fortresses (foundations at
//     40) fall shortest of its part by SN_RES_TER_MIN or more gets the next Fortress (bunker.c bk_build: its drop sites,
//     its town building, its middle, every spot inside it - can_place, its open ring as before); one with no place is
//     left out 5 minutes (bunker.c bk_ter_refused).
// MEASURED 2026-11-22 (head-to-head mirrored, richcap.eeai's 20,000 of everything at 1, 15 and 30 min, 4 AIs from epoch
// 5, unit_limit 750 - a cap of about 220 an AI -, 60 min, seeds 1-5 mirrored, 10 games a map; B by territory, A the old
// way with its land check): Small Islands map_scale large - loads failed 6% of 181 a game per AI against 18% of 278,
// inside 169 against 225 (-56, se 30), held over the game 57 against 62 (-4.9, se 16.5), Fortresses 8.8 in 2.8
// territories against 7.7 in 2.3; soldiers +4.2 (4.3), kills +31 (29), losses +6.7 (26), razed +2.2 (4.1), workers -1.2
// (3.6). Continental map_size 1 - loads failed 27% of 82 against 47% of 142 (the rest: soldiers cover pulled into a
// fight that came after the load), held 3.5 against 12.0 (-8.5, se 6.4); alive +0.10 (0.15), soldiers +7.8 (8.7), kills
// +0.5 (62), losses +9.8 (51), razed -4.9 (8.9), workers +4.1 (11.7). Against the old way as in the player's game (no
// land check, the ferry taking loaded soldiers): islands 58% of 374 failed against 12% of 176, as many inside (154 /
// 152). No worse, the loads arrive: on by default (the player asked for the design).
struct sn_rv { int cap[PR_T], wsp[PR_T], held[PR_T], fcap[PR_T], walk[PR_T], nfo[PR_T], up[PR_T], w[PR_T]; short fter[BK_MAX]; unsigned fland[BK_MAX]; int held_all, walk_all, n, big, free_all; };
internal struct sn_rv g_snrv;
internal int sn_res_usable(unsigned idx, int k) {   // a finished Fortress the reserve may fill: no shelf's, no shelter, none with others' units inside
    if (!bk_fo_ok(idx, k)) return 0;   // destroyed since bunker.c's last bk_refresh
    if (BK_SHARED(idx)) return !g_bk[idx].shelter[k];   // bunker.c SHARED: any but a shelter
    return g_bk[idx].store[k] != 1 && !g_bk[idx].shelter[k] && !(!g_bk[idx].store[k] && bk_held(g_bk[idx].f[k]) > 0);
}
// the view: its Fortresses by territory, what each holds, the capacities for a reserve of `total` with `ahead` more
// wanted ahead (into g_snrv)
internal void sn_res_view(unsigned idx, const struct tv_st *s, int n, const int *tc, const int *tcs, const int *fn, int want, int ahead) {
    struct sn_rv *v = &g_snrv;
    static uint8_t done[PR_T];
    int cap1 = 40;
    v->n = n; v->held_all = v->walk_all = v->free_all = 0;
    memset(v->held, 0, (size_t)n * sizeof *v->held); memset(v->fcap, 0, (size_t)n * sizeof *v->fcap); memset(v->walk, 0, (size_t)n * sizeof *v->walk);
    memset(v->nfo, 0, (size_t)n * sizeof *v->nfo); memset(v->up, 0, (size_t)n * sizeof *v->up);
    for (int k = 0; k < g_bk[idx].nf; k++) {
        if (!bk_fo_ok(idx, k)) { v->fter[k] = -1; v->fland[k] = 0; continue; }   // destroyed since bk_refresh: none's
        ee_unit *f = g_bk[idx].f[k];
        ivec2 p = unit_get_tile(f);
        unsigned r = ter_near(p.x, p.y);
        v->fter[k] = (short)(r < (unsigned)n ? (int)r : -1); v->fland[k] = bk_land_of(p);
        if (bk_capacity(f) > 0) cap1 = bk_capacity(f);
        if (r >= (unsigned)n || !sn_res_usable(idx, k)) continue;
        if (BK_SHARED(idx)) {   // SHARED: its soldiers are the reserve's, the places its citizens take are not
            int so = bk_held_kind(f, 0), fr = bk_space(f) - g_bk[idx].walk[k];
            v->nfo[r]++; v->fcap[r] += bk_capacity(f) - bk_held_kind(f, 1);
            v->held[r] += so; v->held_all += so; v->free_all += fr > 0 ? fr : 0;
        } else {
            v->nfo[r]++; v->fcap[r] += bk_capacity(f);
            if (g_bk[idx].store[k] == 2) { v->held[r] += bk_held(f); v->held_all += bk_held(f); }
        }
        v->walk[r] += g_bk[idx].walk[k]; v->walk_all += g_bk[idx].walk[k];
    }
    for (int k = 0; k < g_bk[idx].nall; k++) {   // foundations: as empty
        if (!bk_all_ok(idx, k)) continue;   // destroyed since bunker.c's last bk_refresh
        unsigned r = ter_near(unit_get_x(g_bk[idx].all[k]), unit_get_y(g_bk[idx].all[k]));
        if ((!unit_is_built(g_bk[idx].all[k])) && r < (unsigned)n) { v->nfo[r]++; v->up[r]++; v->fcap[r] += cap1; v->free_all += cap1; }
    }
    long wsum = 0;
    for (int r = 0; r < n; r++) {
        v->w[r] = g_ter.t[r].water || s->t[r].role == TVR_NONE || s->t[r].state == TV_UNSAFE || fn[r] > 0 ? 0 : tc[r] + tcs[r];
        wsum += v->w[r];
    }
    int total = v->held_all + v->walk_all + want, big = v->held_all + v->walk_all + ahead;   // big: the Fortresses' room wanted - as FORTRESSES AHEAD, ahead of what is in, not of this look's
    if (big < total) big = total;
    v->big = big;
    memset(done, 0, (size_t)n);
    for (int guard = 0; wsum > 0 && guard < n; guard++) {   // the small ones to a neighbour, the smallest first
        int r = -1;
        for (int q = 0; q < n; q++) if (!done[q] && v->w[q] > 0 && (long)big * v->w[q] / wsum < SN_RES_TER_MIN && (r < 0 || v->w[q] < v->w[r])) r = q;
        if (r < 0) break;
        done[r] = 1;
        unsigned land = area_id(g_ter.t[r].c, 2);
        int b = -1;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (o < (unsigned)n && (int)o != r && v->w[o] > 0 && (b < 0 || v->w[o] > v->w[b])) b = (int)o;
        }
        int nb_ = b >= 0;   // no neighbour with a share: the most on its land
        for (int o = 0; !nb_ && o < n; o++) if (o != r && v->w[o] > 0 && area_id(g_ter.t[o].c, 2) == land && (b < 0 || v->w[o] > v->w[b])) b = o;
        if (b < 0) continue;   // alone on its land: it keeps what it has
        v->w[b] += v->w[r]; v->w[r] = 0;
    }
    for (int r = 0; r < n; r++) {
        v->cap[r] = wsum > 0 ? (int)(((long)total * v->w[r] + wsum / 2) / wsum) : 0;
        v->wsp[r] = wsum > 0 ? (int)(((long)big * v->w[r] + wsum / 2) / wsum) : 0;
    }
}
// IN: a look's loads, territory by territory - the one with the most room first; what was sent in
internal int sn_res_in(unsigned idx, struct sn_st *z, int n, const int *fn, int want, int room, int claim, uint32_t now) {
    struct sn_rv *v = &g_snrv;
    static int rr[PR_T];
    static uint8_t used[BK_MAX], tdone[PR_T];
    int sent = 0;
    memset(used, 0, sizeof used); memset(tdone, 0, (size_t)n);
    for (int r = 0; r < n; r++) rr[r] = v->cap[r] - v->held[r] - v->walk[r];
    while (want > 0) {
        int r = -1;
        for (int q = 0; q < n; q++) if (!tdone[q] && rr[q] > 0 && v->nfo[q] > v->up[q] && (r < 0 || rr[q] > rr[r])) r = q;
        if (r < 0) break;
        tdone[r] = 1;
        int pushing = z->call_t && z->call_r == r && now >= z->call_t && now - z->call_t < SN_CALL;   // THE CALL: gathering there for one
        for (int h = 0; h < SN_PUSHES; h++) pushing |= z->push[h].on && z->push[h].from == r;
        if (pushing || fn[r] > 0) continue;
        for (int pass = 0; pass < BK_MAX && rr[r] > 0 && want > 0; pass++) {   // its Fortresses, the most space first
            int best = -1, space = 0;
            for (int j = 0; j < g_bk[idx].nf; j++) {
                if (!bk_fo_ok(idx, j)) continue;   // destroyed since bunker.c's last bk_refresh
                int sp = bk_space(g_bk[idx].f[j]);
                if (used[j] || v->fter[j] != r || !sn_res_usable(idx, j) || g_bk[idx].walk[j] > 0) continue;   // one load order a Fortress at a time: a new one replaces the one before
                if (sp > space) { space = sp; best = j; }
            }
            if (best < 0 || space < 5) break;
            used[best] = 1;
            ee_unit *fo = g_bk[idx].f[best], *pick[64];
            ivec2 fp = unit_get_tile(fo);
            unsigned fland = v->fland[best];
            int pi_[64], npk = 0, left = space, lim = rr[r] < want ? rr[r] : want;
            while (npk < 64 && npk < lim && left > 0) {
                int ci = -1, cdist = 0;
                for (int i = 0; i < z->n; i++) {
                    struct sn_unit *m = &z->m[i];
                    if (m->ter != r || m->scout || m->pool == SNP_AA || (m->stash_t && now >= m->stash_t && now - m->stash_t < SN_RES_AGAIN) || unit_transport_size(m->u) > left) continue;
                    ivec2 q = unit_get_tile(m->u);
                    if (!fland || area_id(q, 2) != fland) continue;   // of its land only: across the water the game waits for a transport nobody sends
                    int dup = 0;
                    for (int j = 0; j < npk; j++) dup |= pi_[j] == i;
                    if (dup || !cl_may(m->u, CLP_ROUTINE, CLW_STATION)) continue;   // ORDERS BY PRIORITY: the stations' routine
                    // not one fighting, nor one hurt (under SN_RES_HP): cover took them off the way - to the Hospital, out of a
                    // lost fight (the first land games: 4 of 10 loads, 9 of 10 of those fighting or claimed by cover); inside
                    // nothing heals
                    ee_goal *cg = unit_get_goal(m->u);
                    ee_unit_type *mtd = unit_get_type_data(m->u);
                    if ((cg && goal_is_attack(cg)) || !mtd || unit_get_hp(m->u) * 100 < unit_type_get_hp(mtd) * SN_RES_HP) continue;
                    int d = ivec2_dist2(q, fp);
                    if (ci < 0 || d < cdist) { ci = i; cdist = d; }
                }
                if (ci < 0) break;
                pi_[npk] = ci; pick[npk++] = z->m[ci].u;
                left -= unit_transport_size(z->m[ci].u);
            }
            if (!npk || !bk_load(fo, pick, npk)) continue;
            g_bk[idx].store[best] = 2; g_bk[idx].walk[best] += npk;
            for (int j = 0; j < npk; j++) { z->m[pi_[j]].stash_t = now ? now : 1; sn_stash_add(idx, pick[j], fo, r, now); }
            z->res_in += (unsigned)npk; z->res_in_t = now ? now : 1;
            want -= npk; rr[r] -= npk; sent += npk;
            if (g_log) log_locked("# reserve: P%u at %.1f min: room %d (claim %d) - %d soldiers of territory %d into its fortress at %d,%d (capacity %d, holds %d, %d walking in before; %u in, %u out so far)\n",
                                  idx, now / 60000.0, room, claim, npk, r, fp.x, fp.y, v->cap[r], v->held[r], v->walk[r], z->res_in, z->res_out);
        }
    }
    return sent;
}
// FORTRESSES WHERE THEY ARE NEEDED: the Fortresses wanted, the territory for the next (bunker.c g_bk_more, g_bk_ter)
internal void sn_res_build(unsigned idx, int n, const ivec2 *rally, uint32_t now) {
    struct sn_rv *v = &g_snrv;
    int more = 0, b = -1, bd = 0, cap1 = 40;
    for (int k = 0; k < g_bk[idx].nf; k++)   // (none destroyed since bunker.c's last bk_refresh)
        if (bk_fo_ok(idx, k) && bk_capacity(g_bk[idx].f[k]) > 0) cap1 = bk_capacity(g_bk[idx].f[k]);
    for (int r = 0; r < n; r++) {
        int d = v->wsp[r] - v->fcap[r];
        if (d < SN_RES_TER_MIN) continue;
        more += (d + cap1 - 1) / cap1;
        if (!bk_ter_refused(idx, r, now) && (b < 0 || d > bd)) { b = r; bd = d; }
    }
    // SHARED (bunker.c): the free places of all its Fortresses one number - none built while they hold what the reserve
    // still wants (its room ahead less what is in and walking in), wherever its parts lie
    if (BK_SHARED(idx) && v->free_all >= v->big - v->held_all - v->walk_all) { more = 0; b = -1; }
    g_bk_more[idx] = b >= 0 ? more : 0;
    g_bk_ter[idx] = b;
    if (b >= 0) g_bk_ter_at[idx] = rally[b];
}
// a soldier new to the look by a Fortress of the reserve: out of it - that territory's (OUT)
internal void sn_res_rejoin(unsigned idx, struct sn_unit *m, ivec2 p, int n) {
    for (int k = 0; k < g_bk[idx].nf; k++) {
        if ((BK_SHARED(idx) ? g_bk[idx].shelter[k] != 0 : g_bk[idx].store[k] != 2) || !bk_fo_ok(idx, k) ||
            ivec2_dist2(unit_get_tile(g_bk[idx].f[k]), p) > SN_RES_OUT_R * SN_RES_OUT_R) continue;
        ivec2 q = unit_get_tile(g_bk[idx].f[k]);
        unsigned r = ter_near(q.x, q.y);
        if (r < (unsigned)n && !g_ter.t[r].water) m->ter = (short)r;
        return;
    }
}
// "# reserve:" a minute: the loads, and by territory its capacity, what it holds, its Fortresses
internal void sn_res_log(unsigned idx, const struct sn_st *z, int n, uint32_t now) {
    struct sn_rv *v = &g_snrv;
    typeof(&g_sns[0]) S = &g_sns[pslot(idx)];
    int fail = (int)(S->died + S->dropped + S->walked + S->gone);
    log_locked("# reserve: P%u at %.1f min: %d held in %d fortresses (%d walking in) | loads so far %u ordered, %u inside, %d failed (%u died on the way, %u taken by another order, %u walked %d s without arriving, %u their fortress gone), %d on the way now (%d over a minute)\n",
               idx, now / 60000.0, v->held_all, g_bk[idx].nf, v->walk_all, S->ordered, S->in, fail, S->died, S->dropped, S->walked, SN_RES_WALK / 1000, S->gone, S->walking, S->walking_long);
    for (int r = 0; r < n; r++) {
        if (!v->cap[r] && !v->nfo[r] && !v->held[r] && !g_sn_rt[idx][SNL_ORDERED][r]) continue;
        log_locked("# reserve: P%u at %.1f min: territory %d (%s): capacity %d, wanted ahead %d, held %d in %d fortresses (%d places, %d going up), walking in %d - so far %u loads ordered, %u inside, %u failed\n",
                   idx, now / 60000.0, r, g_tv[idx].t[r].role == TVR_FRONT ? "front" : g_tv[idx].t[r].role == TVR_BACK ? "backland" : "not held",
                   v->cap[r], v->wsp[r], v->held[r], v->nfo[r], v->fcap[r], v->up[r], v->walk[r], g_sn_rt[idx][SNL_ORDERED][r], g_sn_rt[idx][SNL_IN][r], g_sn_rt[idx][SNL_FAILED][r]);
    }
    (void)z;
}
// the quick step at a simulation step's end (eeaimod.c ai_step_end), for a player whose look ran in this game lately
internal int creep_mode(unsigned idx);                 // creep.c THE MODE: a stalemate - no push
internal int creep_guard(unsigned idx, ivec2 *at);     // ... and a creep on: its crew's place
internal int creep_wood(unsigned idx);                 // ... and wood to train soldiers with
internal void stations_step(ee_player *pl, uint32_t now) {
    if (!pl || is_vanilla(pl)) return;
    unsigned idx = pslot(player_get_index(pl));
    struct sn_st *z = &g_sn[idx];
    if (!z->n || !z->t || now < z->t || now - z->t > 3 * SN_EVERY) return;
    sn_scouts_step(pl, z, idx, now);
}
// DEFEND TOGETHER (2026-12-31; the player of his own early army: "i mass them up, and than use them tacticly"): a push
// is weighed before it goes, the defence was not - a soldier stationed in a territory with enemy soldiers went at their
// middle, however many they were, as it came out of the Barracks. Against the player's archers and horsemen
// (tests/scenarios/rush_screen.eeai) 95% of the AI's soldiers died with twice their number of enemies about them, nine in
// ten with four times it, half of them out of its towers' reach.
// At every look its soldiers on the land of the territory with the most enemy soldiers (no push's, no scout, no
// anti-air), with the towers that reach the enemy's middle, are weighed against what it knows of the enemy there
// (sn_terr_foe). Under DT_BACK of the bar they are held back: all of them on that land gather at the middle of its closest
// group of defences (dt_place), and fight there what comes. Once no look for DT_KEEP was under the bar (a part of the
// enemy in sight for a moment is not all of them: they went out at 7 of 45 and back again), they go out, all at once; nobody seen
// for DT_KEEP: back to the stations.
// THE LEASH (tactics.c): held back, none goes for an enemy further than DT_LEASH from the place, and one drawn out
// further comes back unless a melee unit is at it: without it half of those lost died 6 to 12 tiles off, out after
// Bowmen, three in four of them out of the towers' reach.
// MEASURED (rush_screen.eeai, 60 min, with - without, both with food put by for the soldiers): seeds 17-46, no leash, soldiers left
// 29.2, +15.0 (se 3.8), lost 97.8, -16.3 (6.3), destroyed 78.8, -5.9 (5.6), citizens and buildings level; a bar of 100
// +5.9 (3.7), -15.3 (6.5). Seeds 47-66, the leash - none: soldiers left 34.0, +16.6 (5.1), lost 89.0, -20.2 (7.5),
// destroyed +0.3 (7.8); of 8 tiles +7.2 (4.9), -16.3 (8.4).
// Seeds 67-96, as it is (with army.c ap_mix_type's fix): soldiers left 28.6, +22.3 (3.8), lost 92.6, -30.6 (8.7), citizens
// 124.5, +8.6 (6.8), buildings and income level - and destroyed 78.0, -15.4 (4.3): held back it kills fewer, about one for
// each it loses, before 0.84. Food put by for the soldiers while the land is overrun, on top: +5.4 (3.9), -8.5 (7.0), -7.8
// (7.6), no more of them trained (-0.9, 4.7) - left out; without this it trained 19 more, who died as the others did.
// AI against AI, 10 games a map: soldiers, kills, losses, epochs and workers level; so is zz_drip played on to minute 180.
// THE SIEGE REMEMBERED (2026-12-31): it went out 134 times in 30 of those games and was back within the minute 128 times -
// it saw 12 of them as it went, the siege had been 43: a remembered soldier no longer on the spot he was last seen on
// counted nowhere (intel.c INTEL_MOVED), and a besieger's archers move about all the time. Here he counts at that spot for
// CV_MEMORY after he was seen. With armies.c SAVED FOR, rush_screen.eeai to minute 90, 36 seeds (101-112, 201-224),
// with - without: mistaken sallies 5.3 a game, -2.6; at minute 58 lost 80.1, -18.2 (6.5), destroyed 68.3, +2.0 (6.7),
// soldiers left 53.9, +5.0 (3.7); won by minute 90 26 games against 21 (10 of 12 against 6 on the first seeds, 16 of 24
// against 15 on the others: no more wins shown). A bar of 120 with it: the same. AI against AI, 10 mirrored games on each of three maps: level.
// What it lacks to break the siege is size (tests/scenarios/screen_fight.eeai: at the same price most armies win, at two
// thirds none does). [autotest] v_siege_mem 0: without it.
// [autotest] v_defend: the bar in percent, 0 without it.
#define DT_BAR 150           // percent: they go out this much stronger (st_ratio)
#define DT_BACK 2 / 3        // held back under this much of the bar
#define DT_KEEP 30000u
#define DT_NEAR 8            // defences this near each other cover one place
#define DT_LEASH 5
internal int g_v_defend = -1, g_v_siege_mem = -1;
internal struct { int on; uint32_t foe_t, log_t, low_t; ivec2 at; unsigned land; float ratio; int own, foe; unsigned held, out, moved; } g_dt[PLAYER_SLOTS];
internal ivec2 dt_place(unsigned idx, unsigned land, ivec2 aim) {   // the middle of its closest group of defences on land, a step to its base's side
    struct cv_pl *c = &g_cv[idx];
    int best = -1, bn = 0, bd = 0;
    for (int k = 0; k < c->ncv; k++) {
        ivec2 q = c->cv[k];
        if (area_id(q, 2) != land) continue;
        int cnt = 0, d = c->base ? ivec2_dist2(q, c->b) : ivec2_dist2(q, aim);
        for (int j = 0; j < c->ncv; j++) cnt += ivec2_dist2(c->cv[j], q) <= DT_NEAR * DT_NEAR;
        if (best < 0 || cnt > bn || (cnt == bn && d < bd)) { best = k; bn = cnt; bd = d; }
    }
    if (best < 0) return c->base && area_id(c->b, 2) == land ? c->b : iv2(-1, -1);
    ivec2 q = c->cv[best];
    float dx = (float)(c->b.x - q.x), dy = (float)(c->b.y - q.y), l = sqrtf(dx * dx + dy * dy);
    ivec2 t = c->base && l >= 3.0f ? iv2(q.x + (int)lroundf(2.0f * dx / l), q.y + (int)lroundf(2.0f * dy / l)) : iv2(q.x, q.y + 2);
    return area_id(t, 2) == land ? t : q;
}
internal void dt_look(ee_player *pl, unsigned idx, struct sn_st *z, int nn, struct tv_st *s, const int *fn, const int *fx, const int *fy, int n, uint32_t now) {
    int bar = PV(idx, g_v_defend, DT_BAR), rw = -1, was = g_dt[idx].on;
    for (int r = 0; r < n; r++) if (fn[r] > 0 && s->t[r].role != TVR_NONE && !g_ter.t[r].water && (rw < 0 || fn[r] > fn[rw])) rw = r;
    if (bar <= 0) return;
    if (rw < 0) {
        if (was && now - g_dt[idx].foe_t >= DT_KEEP) g_dt[idx].on = 0;
    } else {
        ivec2 aim = iv2(fx[rw] / fn[rw], fy[rw] / fn[rw]);
        unsigned land = g_ter.t[rw].c.x >= 0 ? area_id(g_ter.t[rw].c, 2) : 0;
        g_dt[idx].foe_t = now ? now : 1;
        sn_terr_foe(pl, rw, aim, PV(idx, g_v_siege_mem, 1));
        st_side_clear(&g_sn_own);
        int no = 0;
        for (int i = 0; i < nn; i++) {
            struct sn_unit *m = &z->m[i];
            if (m->scout || m->pool == SNP_AA || area_id(unit_get_tile(m->u), 2) != land) continue;
            int push = 0;
            for (int k = 0; k < SN_PUSHES; k++) push |= z->push[k].on && z->push[k].from == m->ter;
            if (!push) no += st_side_add(&g_sn_own, m->u);
        }
        for (struct grid_it it = grid_it_box(aim.x, aim.y, 14, 1); grid_it_next(&it); ) {
            float rg, at;
            if (unit_get_owner(it.u) == pl && unit_alive(it.u) && class_is_building(unit_type_get_class_id(it.td)) && unit_is_built(it.u) && defence_stats(it.u, &rg, &at) && at > 0 &&
                (float)ivec2_dist2(unit_get_tile(it.u), aim) <= (rg + 1.0f) * (rg + 1.0f)) st_side_add(&g_sn_own, it.u);
        }
        float r = no ? st_ratio(&g_sn_own, &g_sgs_foe) : 0.0f;
        g_dt[idx].ratio = r; g_dt[idx].own = no; g_dt[idx].foe = g_sgs_foe.n;
        if (!was && no && r * 100.0f < (float)(bar * DT_BACK)) { g_dt[idx].on = 1; g_dt[idx].held++; g_dt[idx].land = land; g_dt[idx].at = dt_place(idx, land, aim); }
        if (r * 100.0f < (float)bar) g_dt[idx].low_t = now;
        else if (was && now - g_dt[idx].low_t >= DT_KEEP) { g_dt[idx].on = 0; g_dt[idx].out++; }   // a part of them in sight for a moment is not all of them
        if (g_dt[idx].on) {
            int stands = 0;
            for (int k = 0; k < g_cv[idx].ncv; k++) stands |= ivec2_dist2(g_cv[idx].cv[k], g_dt[idx].at) <= 4 * 4;
            if (!stands) g_dt[idx].at = dt_place(idx, g_dt[idx].land, aim);
            if (g_dt[idx].at.x < 0) g_dt[idx].on = 0;
        }
    }
    if (g_log && (was != g_dt[idx].on || (g_dt[idx].on && now - g_dt[idx].log_t >= 60000))) {
        g_dt[idx].log_t = now;
        log_locked("# defend: P%u at %.1f min: %s - %d soldiers against %d, %.2f of the bar %d%% | gather at %d,%d | so far held back %u times, went out %u\n", idx, now / 60000.0,
                   g_dt[idx].on ? was ? "still held back" : "held back" : rw < 0 ? "nobody there any more" : "out together", g_dt[idx].own, g_dt[idx].foe, (double)g_dt[idx].ratio, bar, g_dt[idx].at.x, g_dt[idx].at.y, g_dt[idx].held, g_dt[idx].out);
    }
}
internal void stations_tick(ee_player *pl, uint32_t now) {
    static struct sn_unit *old; static int old_cap;
    static int tc[PR_T], ac[PR_T], tcs[PR_T], acs[PR_T], fx[PR_T], fy[PR_T], fn[PR_T], wx[PR_T], wy[PR_T], wn[PR_T];
    static ivec2 rally[PR_T];
    static uint8_t anc[PR_T];
    static struct { ivec2 p; short ter; uint8_t temple, owner; } *eb;   // temple: TEMPLE FIRST; owner: whose (the log's)
    unsigned idx = pslot(player_get_index(pl));
    struct sn_st *z = &g_sn[idx];
    struct tv_st *s = &g_tv[idx];
    if (now < z->t) { memset(z, 0, sizeof *z); memset(g_sn_seen[idx], 0, sizeof g_sn_seen[idx]); memset(g_sn_look[idx], 0, sizeof g_sn_look[idx]); memset(g_sn_dark_t[idx], 0, sizeof g_sn_dark_t[idx]); }
    z->m = g_sn_list[idx];   // (a reset above, a new game clear it)
    if (z->t && now - z->t < SN_EVERY) { sn_scouts_step(pl, z, idx, now); return; }
    z->t = now ? now : 1;
    int n = s->n < PR_T ? s->n : PR_T;
    if (!n || s->version != g_ter.version) return;
    static struct scen_target stg[SN_TARGETS];
    int nst = scen_targets(pl, stg, SN_TARGETS), nat = 0;
    ivec2 wat = iv2(-1, -1);   // THE COUNTDOWN: the Wonder, its territory (-1: no countdown), its land
    int wleft = -1, wter = -1;
    unsigned wland = 0;
    ee_unit *wu = wn_target((int)idx, &wat, &wleft);   // the Wonder to bring down (one short of winning too)
    if (wu && wleft >= 0 && ter_near(wat.x, wat.y) < (unsigned)n && !g_ter.t[ter_near(wat.x, wat.y)].water) { wter = (int)ter_near(wat.x, wat.y); wland = area_id(wat, 2); }
    float wbar = wn_bar(wter >= 0 ? wleft : -1);
    z->wout = wter >= 0 ? wter + 1 : 0;
    if (z->wcount != wter + 1) { z->wcount = wter + 1; z->call_t = z->wg_t = 0; }   // a call for another target is none for this (its 140 soldiers went alone, 150 more at home)
    for (int i = 0; i < nst; i++) nat += !stg[i].defend;
    // its units: the soldiers with their stations, a place to stand in each territory, the territories it has stood in
    int on = z->n, nn = 0, neb = 0;
    if (!SN_SCRATCH(old, on)) on = 0;   // no room: every soldier as new
    if (on) memcpy(old, z->m, (size_t)on * sizeof *old);
    memset(anc, 0, (size_t)n);
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u)) continue;
        if (!unit_on_map(u)) { sn_stance_back(old, on, u); continue; }
        int t = unit_type_get_id(td), fam = unit_type_get_class_id(td);
        ivec2 p = unit_get_tile(u);
        unsigned r = ter_near(p.x, p.y);
        if (r >= (unsigned)n) continue;
        g_sn_seen[idx][r] = 1;
        g_sn_look[idx][r] = now ? now : 1;   // A LOOK AGAIN: a unit of its stands there
        if (class_is_building(fam)) {
            int town = is_wall(t) ? 0 : t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) ? 3 : t == UT(B_SETTLEMENT) ? 2 : 1;
            if (unit_is_built(u) && town > anc[r]) { anc[r] = (uint8_t)town; rally[r] = p; }
            continue;
        }
        // the class Land only: a wall piece is of the army's families too (the first look: 252 "soldiers" with 131 there, the walls stationed with them)
        if (expand_has(pl, u)) { sn_stance_back(old, on, u); continue; }   // a ferry's passenger (expand.c): the ferry's until it is put off
        int pool = fam != CLS_LAND ? -1 : is_aa(u) ? SNP_AA : is_siege(t) || is_ram(t) ? SNP_SIEGE : land_soldier(t) ? SNP_MAIN : -1;
        if (pool < 0) continue;
        if (nn >= g_sn_lcap[idx]) { void *q = sn_room(g_sn_list[idx], &g_sn_lcap[idx], nn + 1, sizeof *z->m); if (!q) continue; g_sn_list[idx] = z->m = q; }
        struct sn_unit key = { .id = unit_get_serial(u) };
        struct sn_unit *o = on ? sim_bsearch(&key, old, (size_t)on, sizeof *old, sn_cmp) : NULL;
        struct sn_unit *m = &z->m[nn++];
        if (o && o->id == unit_get_serial(u)) *m = *o;
        else {
            memset(m, 0, sizeof *m); m->u = u; m->id = unit_get_serial(u); m->ter = (short)r; sn_rejoin(idx, m);
            if (m->ter == (short)r) sn_res_rejoin(idx, m, p, n);   // THE RESERVE BY TERRITORY: out of a Fortress - its territory's
            if (m->ter == (short)r) sn_bh_recruit(idx, m, now);
            if (ON_GUARD(idx) && (pool != SNP_AA || PUSH_AA(idx)) && unit_stance(u) == SN_STANCE_AGGRESSIVE && unit_set_stance(u, SN_STANCE_GUARD)) z->guarded++;   // ON GUARD
        }
        m->pool = (uint8_t)pool;
        if (!m->scout && (m->ter < 0 || m->ter >= n || g_ter.t[m->ter].water)) m->ter = (short)r;
    }
    z->n = nn;
    sim_sort(z->m, (size_t)nn, sizeof *z->m, sn_cmp);
    {   // THE CREEP'S LAST SOLDIERS (creep.c ITS SOLDIERS; the player 2026-11-28: "their job is to protects the citezens (and
        // towers against rams), and sicne they are ireplacable attacking with them becomes to great a risk"): in the
        // stalemate its land soldiers with a food price - none can be trained in their place - are its guard (scout 5): no
        // share, no push takes them; at the crew's place while a creep is on, else at its base. The mode over, they are
        // the force's again. Those without a food price stay the force's (THE LIGHT PUSH below).
        ivec2 at = iv2(-1, -1);
        // THE GUARD SET FREE (the player 2026-11-29: "yes, the guard should join once the enemy has no soldiers" - a
        // stalemate left undecided: 45 soldiers, most of them the guard, against 2 citizens and their towers, its pushes
        // of 6-9 Slingers turned back by the towers): no enemy soldier seen for SN_GUARD_FREE - what it sees, not what
        // there is - and the guard is the force's again, pushes take it, and pushes go by the rules of before the mode
        // (no wood needed, judged as any: freed, the guard of a side without wood never pushed); one seen, the guard again
        if (!g_sn_foe_t[idx] || now < g_sn_foe_t[idx]) g_sn_foe_t[idx] = now ? now : 1;   // a new game: from now
        int alone = now - g_sn_foe_t[idx] >= SN_GUARD_FREE;
        static uint8_t was_alone[PLAYER_SLOTS];
        if (creep_mode(idx) && alone != was_alone[idx] && g_log)
            log_locked("# stations: P%u at %.1f min: a stalemate - %s\n", idx, now / 60000.0, alone ? "no enemy soldier seen for 3 minutes: its guard joins the force" : "an enemy soldier seen: the soldiers with a food price guard again");
        was_alone[idx] = (uint8_t)alone; g_sn_alone[idx] = (uint8_t)alone;
        int mode = creep_mode(idx) && !alone, crew = mode && creep_guard(idx, &at), ng = 0;
        if (mode && !crew) {
            ee_civ_mgr *cm = player_get_civ_mgr(pl);
            ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
            if (build_mgr_has_base(bm)) at = iv2(build_mgr_get_base_x(bm), build_mgr_get_base_y(bm));
        }
        for (int i = 0; i < nn; i++) {
            struct sn_unit *m = &z->m[i];
            ivec2 q = unit_get_tile(m->u);
            if (m->scout == 5 && !mode) { unsigned r = ter_near(q.x, q.y); m->scout = 0; m->ter = (short)(r < (unsigned)n ? (int)r : 0); m->order_t = 0; continue; }
            if (!mode) continue;
            if (!m->scout && m->pool == SNP_MAIN && unit_cost(pl, unit_type_id(m->u), 2) > 0) { m->scout = 5; m->ter = -1; m->order_t = 0; }
            if (m->scout != 5) continue;
            ng++;
            if (at.x >= 0 && ivec2_dist2(q, at) > SN_NEAR * SN_NEAR && (!m->order_t || ivec2_dist2(m->to, at) > 3 * 3 || (now - m->order_t > SN_REORDER && sn_idle(z, m, now)))) sn_order(z, m, i, at, 1, now);
        }
        static uint32_t said[PLAYER_SLOTS];
        if (g_log && ng && (!said[idx] || now < said[idx] || now - said[idx] >= 300000)) {
            said[idx] = now ? now : 1;
            log_locked("# stations: P%u at %.1f min: a stalemate - %d soldiers with a food price guard %s at %d,%d\n", idx, now / 60000.0, ng, crew ? "the creep's crew" : "its base", at.x, at.y);
        }
    }
    for (int r = 0; r < n; r++) if (!anc[r]) rally[r] = g_ter.t[r].c;
    for (int r = 0; r < n; r++) sch_stands(idx, r, &rally[r]);   // scheme.c THE SCHEME: by the border towards them
    // the enemy it knows: the soldiers it sees by territory (their middle), the buildings to push at
    memset(fn, 0, (size_t)n * sizeof *fn); memset(fx, 0, (size_t)n * sizeof *fx); memset(fy, 0, (size_t)n * sizeof *fy);
    memset(wn, 0, (size_t)n * sizeof *wn); memset(wx, 0, (size_t)n * sizeof *wx); memset(wy, 0, (size_t)n * sizeof *wy);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (o && o != pl && player_get_index(o) > 0 && !is_enemy(pl, o) && !is_ally(pl, o) && cv_alive(u) && ms_land_soldier(u, it.td)) {   // THE WATCH's soldiers (territories.c)
            ivec2 p = unit_get_tile(u);
            unsigned r = ter_near(p.x, p.y);
            if (r < (unsigned)n && s->t[r].watch > 0) { wx[r] += p.x; wy[r] += p.y; wn[r]++; }
            continue;
        }
        if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !cv_alive(u) || !seen_by(u, pl)) continue;
        ivec2 p = unit_get_tile(u);
        unsigned r = ter_near(p.x, p.y);
        if (r >= (unsigned)n) continue;
        if (fr_building(it.td)) { if (fr_target(it.td) && list_room(eb, neb + 1)) { eb[neb].p = p; eb[neb].temple = unit_type_get_id(it.td) == UT(B_TEMPLE); eb[neb].owner = (uint8_t)(pslot(player_get_index(o))); eb[neb++].ter = (short)r; } }   // fronts.c fr_target: no wall piece, no gate
        else if (ms_land_soldier(u, it.td)) { fx[r] += p.x; fy[r] += p.y; fn[r]++; g_sn_foe_t[idx] = now ? now : 1; }   // THE GUARD SET FREE
    }
    // STATIONS: the shares in soldiers
    int np[SNP_N] = { 0, 0, 0 }, scouts = 0, wsum = 0;
    for (int i = 0; i < nn; i++) { if (z->m[i].scout) scouts += z->m[i].scout == 1; else np[z->m[i].pool]++; }   // escorts (scout 2) are neither
    // SCOUTS WITH THE FERRY: a scout the ferry has (to its pick-up, aboard) or has put off and the look has not found
    // again is on no tile and in no list here - still a scout, its territory taken. Uncounted, every look took the next
    // soldier of the main force as the scout for the same territory across the water, a transport each: 13 one-scout
    // trips an AI an hour, 27% of all its trips (Small Islands from epoch 12, 2026-11-24; three within 70 s to one
    // point - one sunk, one put off under fire, one given up at the pick-up - with the main force at 0)
    short fsc[24];
    int nfsc = fy_scouts_out(idx, fsc, 16);
    for (int j = 0; j < SN_JOIN && nfsc < 24; j++)
        if (g_sn_join[pslot(idx)][j].t && g_sn_join[pslot(idx)][j].scout && now >= g_sn_join[pslot(idx)][j].t && now - g_sn_join[pslot(idx)][j].t < 120000) fsc[nfsc++] = g_sn_join[pslot(idx)][j].ter;
    scouts += nfsc;
    // TEMPLE FIRST (the player 2026-11-16, agreeing to it: an enemy Temple's protection keeps its prophets' powers off
    // everything in its reach): with prophets of its own a push goes at the Temple in the territory first
    int pro = holy_prophets(idx) > 0;
    // STEADY (the player 2026-11-15, on the soldiers reshuffled with every look: "yes, continue with steading the
    // shares"): a territory's share in soldiers stays what it was until the new one is off by SN_BAND of it (SN_BAND_MIN
    // soldiers at least) - a soldier trained or lost, a citizen more in a front's guard moved every share by one and a
    // soldier with it, there and back (420 to 860 changes of station a player in 75 minutes). Not one under attack, not
    // one that loses its share altogether: those at once.
    for (int r = 0; r < n; r++) {
        int v = (g_pr_share[idx][r] * np[SNP_MAIN] + 500) / 1000, was = z->tc[r], band = was * SN_BAND > SN_BAND_MIN ? was * SN_BAND : SN_BAND_MIN;
        if (v && was && abs(v - was) < band && !(s->t[r].foe > 0 && s->t[r].role != TVR_NONE)) v = was;
        tc[r] = v; z->tc[r] = (short)(v > 32767 ? 32767 : v);
    }
    {   // ISLAND GUARD (work.c ACROSS THE WATER): a territory off its home land with a building of its there
        // (a foundation too) holds SN_ISLE_GUARD of the main force at least, taken from the home territory with the most -
        // without, its first settlements across the water stood alone: 33 citizens of it killed a game against the
        // outposts' 10 (their guard and towers), 17 of them by enemy soldiers, 13 by ships (head-to-head, 12 seeds)
        unsigned home = (unsigned)ex_home(pl);
        for (int r = 0; r < n && home; r++) {
            // THE ESCORT (the player 2026-11-18: "both on land and now across water a small escort for assumed unclaimed land
            // expansion is reasonable"): one it settles over land without holding it yet too
            if (g_ter.t[r].water || s->t[r].bld < 1 || tc[r] >= SN_ISLE_GUARD || (area_id(g_ter.t[r].c, 2) == home && s->t[r].role != TVR_NONE) || s->t[r].state == TV_UNSAFE) continue;
            int h = -1;
            for (int o = 0; o < n; o++) if (!g_ter.t[o].water && area_id(g_ter.t[o].c, 2) == home && (h < 0 || tc[o] > tc[h])) h = o;
            int give = h >= 0 ? SN_ISLE_GUARD - tc[r] : 0;
            if (h >= 0 && tc[h] - give < SN_MIN) give = tc[h] - SN_MIN;
            if (give <= 0) continue;
            tc[h] -= give; tc[r] += give; z->tc[h] = (short)tc[h]; z->tc[r] = (short)tc[r];
        }
    }
    if (nst > nat) {   // A SCENARIO'S TARGETS: a defend target's share
        static uint8_t dfl[PR_T];
        memset(dfl, 0, (size_t)n);
        for (int i = 0; i < nst; i++) { unsigned dr = ter_near(stg[i].at.x, stg[i].at.y); if (stg[i].defend && dr < (unsigned)n) dfl[dr] = 1; }
        for (int i = 0; i < nst; i++) {
            unsigned dr = ter_near(stg[i].at.x, stg[i].at.y);
            if (!stg[i].defend || dr >= (unsigned)n || g_ter.t[dr].water) continue;
            int want = np[SNP_MAIN] * SN_DEFEND / 100 / (nst - nat), guard = 0;
            while (tc[dr] < want && guard++ < 4096) {
                int b = -1;
                for (int r = 0; r < n; r++) if (!dfl[r] && tc[r] > 0 && (b < 0 || tc[r] > tc[b])) b = r;
                if (b < 0) break;
                tc[b]--; tc[dr]++;
            }
        }
    }
    for (int r = 0; r < n; r++) {
        if (tc[r] <= 0 || tc[r] >= SN_MIN || (s->t[r].foe > 0 && s->t[r].role != TVR_NONE)) continue;
        int b = -1;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (o < (unsigned)n && !g_ter.t[o].water && tc[o] >= SN_MIN && (b < 0 || tc[o] > tc[b])) b = (int)o;
        }
        if (b >= 0) { tc[b] += tc[r]; tc[r] = 0; }
    }
    {   // THE CREEP'S GUARD (creep.c ITS SOLDIERS): in a stalemate with a creep on, the main force of the creep's land is
        // stationed at its crew's place - the last soldiers are there for the citizens and their towers (rams)
        ivec2 at;
        unsigned cr = creep_guard(idx, &at) ? ter_near(at.x, at.y) : (unsigned)n;
        if (cr < (unsigned)n && !g_ter.t[cr].water) {
            unsigned land = area_id(at, 2);
            for (int r = 0; r < n; r++) if ((unsigned)r != cr && tc[r] > 0 && !g_ter.t[r].water && area_id(g_ter.t[r].c, 2) == land) { tc[cr] += tc[r]; tc[r] = 0; }
            rally[cr] = at;
            static uint32_t said[PLAYER_SLOTS];
            if (g_log && tc[cr] > 0 && (now < said[pslot(idx)] || now - said[pslot(idx)] >= 300000)) {
                said[pslot(idx)] = now ? now : 1;
                log_locked("# stations: P%u at %.1f min: the creep's guard - %d soldiers stationed at its crew's place %d,%d (territory %u)\n", idx, now / 60000.0, tc[cr], at.x, at.y, cr);
            }
        }
    }
    static uint8_t afront[PR_T];   // WITH THE PUSH'S SKY: planning an attack over land
    for (int r = 0; r < n; r++) {   // siege: the territories planning an attack that have a share of the main force
        int a = 0;
        tcs[r] = 0; afront[r] = 0;
        if (g_ter.t[r].water || s->t[r].role == TVR_NONE || tc[r] <= 0) continue;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (o < (unsigned)n && !g_ter.t[o].water && s->t[o].tbld && pr_attack_w(&s->t[o], 0) > a) a = pr_attack_w(&s->t[o], 0);
        }
        afront[r] = a > 0;
        // ... and across the water where pushes go across (ACROSS; the player 2026-11-20: "siege also seems stuck on one
        // island" - its share went beside enemy buildings over land only, so a push across had none stationed to take)
        {
            wk_across_build();
            for (int q = 0; r < g_wkx.n && q < g_wkx.no[r]; q++) {
                unsigned o = g_wkx.o[r][q];
                if (o < (unsigned)n && s->t[o].tbld && pr_attack_w(&s->t[o], 0) > a) a = pr_attack_w(&s->t[o], 0);
            }
        }
        tcs[r] = a; wsum += a;
    }
    int budget = SN_MOVES;
    sn_give(z, SNP_MAIN, n, tc, ac, s, &budget);
    sn_lands(idx, SNP_MAIN, n, tc, s, rally, now);   // THE FERRY SERVICE: by land
    sn_coast_plan(idx, s, n, tc, rally, now);   // COAST BATTERIES
    if (wsum > 0) {
        for (int r = 0; r < n; r++) tcs[r] = (tcs[r] * np[SNP_SIEGE] + wsum / 2) / wsum;
        sn_give(z, SNP_SIEGE, n, tcs, acs, s, &budget);
    } else if (g_snc[idx].n) {   // COAST BATTERIES: no attack planned - the siege to the batteries, SN_COAST_N each, the rest to the first
        int left = np[SNP_SIEGE];
        for (int r = 0; r < n; r++) tcs[r] = 0;
        for (int k = 0; k < g_snc[idx].n; k++) { int take = left < SN_COAST_N ? left : SN_COAST_N; tcs[g_snc[idx].b[k].ter] += take; left -= take; }
        tcs[g_snc[idx].b[0].ter] += left;
        sn_give(z, SNP_SIEGE, n, tcs, acs, s, &budget);
    }
    if (wsum <= 0 && !g_snc[idx].n) {   // no attack planned, no battery: no siege wanted anywhere
        memset(tcs, 0, (size_t)n * sizeof *tcs);
        sn_count(z, SNP_SIEGE, n, acs);   // its siege still counted: acs is shared by all AIs and held another's (the formations' box, a breach)
    }
    sn_lands(idx, SNP_SIEGE, n, tcs, s, rally, now);   // THE FERRY SERVICE: its siege by land too
    if (g_snc[idx].n) {   // COAST BATTERIES: THE DEMAND (its siege that is no ram)
        int have = 0;
        for (int i = 0; i < z->n; i++) have += z->m[i].pool == SNP_SIEGE && !sn_is_ram(z->m[i].u);
        sn_coast_train(pl, idx, have, now);
    }
    if (wu) { sn_ring_fill(pl, wat); sn_wonder_train(pl, idx, z, wu, wat, now); }   // THE WONDER'S SIEGE
    // ANTI-AIR (the player 2026-11-14: "3. anti air, pure devensive role, might also get a small share in the
    // backlands"): its anti-air units among the territories it holds by what stands there to protect - its buildings
    // there (SN_AA_BLD at most; a backland's count half) and SN_AA_SEEN more where enemy aircraft were last seen near its
    // towns (the last 5 minutes). They go to their station and stay - but for those that go where its soldiers gather
    // for a push and with the push (WITH THE PUSH'S SKY).
    {
        static int tca[PR_T], aca[PR_T], aww[PR_T], tw_r[PR_T];
        int asum = 0, at = -1, aw = 0, aout = np[SNP_AA] * SN_AA_OUT;
        int air = PUSH_AA(idx) && (g_aas[idx].w_near > 0 || g_aas[idx].w_all > 0);   // enemy aircraft seen in the last 10 minutes (defence.c STRONG ANTI-AIR)
        int calling = z->call_t && now >= z->call_t && now - z->call_t < SN_CALL;
        memset(aww, 0, (size_t)n * sizeof *aww);
        for (int tier = 0; air && tier < 2; tier++) {   // WITH THE PUSH'S SKY: pushing or called first, then planning an attack
            int tw = 0, left = aout - aw;
            for (int r = 0; r < n; r++) {
                int k = ac[r], gathering = calling && z->call_r == r;
                for (int q = 0; q < SN_PUSHES; q++)
                    if (z->push[q].on && !z->push[q].across && z->push[q].from == r) { gathering = 1; if (z->push[q].mn > k) k = z->push[q].mn; }
                tw_r[r] = 0;
                if (aww[r] || g_ter.t[r].water || k <= 0 || (tier == 0 ? !gathering : !afront[r])) continue;
                tw_r[r] = (k + SN_AA_PER - 1) / SN_AA_PER;
                if (tw_r[r] < SN_AA_MIN) tw_r[r] = SN_AA_MIN;
                tw += tw_r[r];
            }
            while (AA_WHEELS(idx) && tw > left) {   // THE ANTI-AIR'S GROUPS: not one for each - the escorts whole, the largest first, while they last
                int b = -1;
                for (int r = 0; r < n; r++) if (tw_r[r] && (b < 0 || tw_r[r] > tw_r[b])) b = r;
                if (b < 0 || left < SN_AA_MIN) { left = 0; break; }
                aww[b] = tw_r[b] < left ? tw_r[b] : left;
                left -= aww[b]; aw += aww[b]; tw_r[b] = 0;
            }
            for (int r = 0; r < n && left > 0; r++)
                if (tw_r[r]) { aww[r] = tw <= left ? tw_r[r] : tw_r[r] * left / tw; aw += aww[r]; }
        }
        for (int k = 0; k < SN_PUSHES; k++) {
            struct sn_push *p = &z->push[k];
            p->aa_want = p->on && !p->across && p->from >= 0 && p->from < n ? aww[p->from] : 0;
        }
        z->aa_fr = aw;
        {   // SN_AA_SEEN: where enemy aircraft were last seen near its towns - the old anti-air's sighting or strong anti-air's, the newer
            uint32_t st = g_aa_st[idx].seen_t;
            ivec2 sp = iv2(g_aa_st[idx].ax, g_aa_st[idx].ay);
            if (PUSH_AA(idx) && g_aas[idx].seen_t && (!st || g_aas[idx].seen_t > st)) { st = g_aas[idx].seen_t; sp = iv2(g_aas[idx].seen_x, g_aas[idx].seen_y); }
            if (st && now >= st && now - st < 300000) at = (int)ter_near(sp.x, sp.y);
        }
        for (int r = 0; r < n; r++) {
            int w = 0;
            if (!g_ter.t[r].water && s->t[r].role != TVR_NONE && s->t[r].state != TV_UNSAFE) {
                w = s->t[r].bld < SN_AA_BLD ? s->t[r].bld : SN_AA_BLD;
                if (s->t[r].role == TVR_BACK) w = (w + 1) / 2;
                if (r == at) w += SN_AA_SEEN;
            }
            tca[r] = w; asum += w;
        }
        if ((asum > 0 || aw > 0) && np[SNP_AA]) {
            if (AA_WHEELS(idx)) sn_ag_share(z, s, n, np[SNP_AA] - aw, rally, tca);   // THE ANTI-AIR'S GROUPS
            else for (int r = 0; r < n; r++) tca[r] = asum > 0 ? (tca[r] * (np[SNP_AA] - aw) + asum / 2) / asum : 0;
            for (int r = 0; r < n; r++) tca[r] += aww[r];   // WITH THE PUSH'S SKY
            for (int r = 0; r < n; r++) z->agw[r] = (uint8_t)(tca[r] > 255 ? 255 : tca[r]);
            sn_give(z, SNP_AA, n, tca, aca, s, &budget);
        } else memset(tca, 0, (size_t)n * sizeof *tca);
        sn_lands(idx, SNP_AA, n, tca, s, rally, now);   // THE FERRY SERVICE: its anti-air by land too
    }
    int aid_from = -1, aid_v = 0;   // A VASSAL'S AID
    memset(g_sn_aid, 0, sizeof g_sn_aid);
    if (wter < 0 && !sn_stale(idx)) aid_v = sn_aid_look(pl, idx, s, n, ac, rally, now, &aid_from);
    // A PUSH: those on, then a new one
    for (int k = 0; k < SN_PUSHES; k++) {
        struct sn_push *p = &z->push[k];
        if (!p->on) continue;
        if (p->across && p->ncit) sn_bridgehead(pl, idx, p, now);   // THE BRIDGEHEAD
        long sx = 0, sy = 0, msx = 0, msy = 0;
        int cn = 0, bi = -1, bd = 0, front = 0x7FFFFFFF;   // front: its soldier nearest its building (squared; STUCK)
        st_side_clear(&g_sn_own);
        p->mn = 0;
        // those the ferry has taken (walking to its shore, aboard) are left out of the look (expand_has) but still of
        // the push: counted as still to cross - without, a push whose every soldier was with the ferry was "nobody
        // left", 130 of 190 pushes across, and those put off came back to a push that was over
        p->left = p->across ? fy_push_transit(idx, k) : 0; p->over = 0;
        for (int i = 0; i < nn; i++) {
            if (z->m[i].ter != p->from || z->m[i].scout || z->m[i].pool == SNP_AA) continue;
            ivec2 q = unit_get_tile(z->m[i].u);
            if (p->across) { unsigned ql = area_id(q, 2); if (ql == p->to_land) p->over++; else { p->left++; continue; } }   // ACROSS: the middle and the strength of those over
            sx += q.x; sy += q.y; cn++;
            if (ivec2_dist2(q, p->at) < front) front = ivec2_dist2(q, p->at);
            if (z->m[i].pool == SNP_MAIN) { msx += q.x; msy += q.y; p->mn++; }
            st_side_add(&g_sn_own, z->m[i].u);
        }
        p->mmid = p->mn ? iv2((int)(msx / p->mn), (int)(msy / p->mn)) : p->at;   // THE SIEGE'S ESCORT: where its soldiers are
        p->mnear = p->mn;
        if (p->mn > 1 && SIEGE_BODY(idx)) {   // WITH THE MAIN BODY
            static ivec2 *mq; static int mq_cap;
            if (SN_SCRATCH(mq, p->mn)) {
                int nq = 0;
                for (int i = 0; i < nn && nq < p->mn; i++) {
                    if (z->m[i].ter != p->from || z->m[i].scout || z->m[i].pool != SNP_MAIN) continue;
                    ivec2 q = unit_get_tile(z->m[i].u);
                    if (p->across && area_id(q, 2) != p->to_land) continue;
                    mq[nq++] = q;
                }
                int best = -1, bn = 0, bdist = 0, step = nq > SN_BODY_TRY ? nq / SN_BODY_TRY : 1;
                for (int a = 0; a < nq; a += step) {
                    int c = 0;
                    for (int b = 0; b < nq; b++) c += ivec2_dist2(mq[a], mq[b]) <= SN_BODY_R * SN_BODY_R;
                    int dd = ivec2_dist2(mq[a], p->at);
                    if (best < 0 || c > bn || (c == bn && dd < bdist)) { best = a; bn = c; bdist = dd; }
                }
                if (best >= 0) {
                    long bx = 0, by = 0;
                    for (int b = 0; b < nq; b++) if (ivec2_dist2(mq[best], mq[b]) <= SN_BODY_R * SN_BODY_R) { bx += mq[b].x; by += mq[b].y; }
                    p->mmid = iv2((int)(bx / bn), (int)(by / bn)); p->mnear = bn;
                }
            }
        }
        if (p->rg_t && (!PUSH_REGROUP(idx) || p->across || p->breach || p->hold_t || p->mnear >= p->mn * SN_RG_DONE || now < p->rg_t || now - p->rg_t >= SN_RG_MAX)) {   // REGROUP: done
            p->rg_t = 0; p->rg_end = now ? now : 1;
            for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
        } else if (!p->rg_t && !p->wc_t && PUSH_REGROUP(idx) && !p->across && !p->breach && !p->hold_t && p->mn >= SN_SIEGE_ESCORT &&
                   (p->into == wter ? wbar > 0 && p->mnear * 3 < p->mn : p->mnear < p->mn * SN_RG_START) &&   // (THE COUNTDOWN: it waits for no more than a third - those that come after it are a march away)
                   (!p->rg_end || now < p->rg_end || now - p->rg_end >= (p->into == wter ? SN_WONDER_GAP : SN_RG_GAP))) {   // REGROUP: spread out
            p->rg_t = now ? now : 1; z->regroups++;
            for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
            if (g_log) log_locked("# stations: P%u at %.1f min: the push from territory %d into %d regroups at %d,%d - %d of its %d soldiers there\n", idx, now / 60000.0, p->from, p->into, p->mmid.x, p->mmid.y, p->mnear, p->mn);
        }
        ivec2 mid = cn ? iv2((int)(sx / cn), (int)(sy / cn)) : p->at;
        ivec2 lead = mid;   // THE WAY's start: the soldier nearest their middle (the middle itself can lie in a wood or on water)
        for (int i = 0, ld = 0x7FFFFFFF; i < nn; i++) {
            if (z->m[i].ter != p->from || z->m[i].scout) continue;
            ivec2 q = unit_get_tile(z->m[i].u);
            if (ivec2_dist2(q, mid) < ld) { ld = ivec2_dist2(q, mid); lead = q; }
        }
        for (int e = 0; e < neb; e++) {
            if (eb[e].ter != p->into) continue;
            int d = ivec2_dist2(eb[e].p, mid) - (eb[e].temple && pro ? 1 << 24 : 0);   // TEMPLE FIRST
            if (bi < 0 || d < bd) { bi = e; bd = d; }
        }
        int ti = p->aid ? -1 : sn_target_in(stg, nst, p->into);   // A SCENARIO'S TARGET there: what it goes at first
        if (ti >= 0 && !stg[ti].u && ivec2_dist2(mid, stg[ti].at) <= SN_TARGET_AT * SN_TARGET_AT) ti = -1;   // an area reached
        const char *end = NULL;
        float ratio = 0;
        if (p->across && p->left && (!p->over || p->left * 4 > p->left + p->over)) {   // ACROSS: the ferry still at it - the beach held meanwhile
            if (now - p->start_t < SN_CROSS_T || (p->into == wter && fy_push_transit(idx, k))) continue;   // (THE COUNTDOWN: as long as a wave is on its way)
            if (!p->over) end = "not carried over in time";
        }
        if (end) { }
        else if (!cn && !p->left) end = "nobody left";
        else if (p->mn < SN_SIEGE_ESCORT) end = "too few soldiers left for its siege";   // siege alone is no push (the player 2026-11-16: "sometimes siege attacks completly alone")
        else if (p->aid) {   // A VASSAL'S AID
            const struct sn_aid *a = &g_sn_aid[pslot(p->aid)];
            int lost = 0;
            for (int r = 0; r < n; r++) lost |= s->t[r].role != TVR_NONE && s->t[r].state == TV_UNSAFE;
            p->wc_t = 0;
            if (!lord_above(p->aid, (int)idx)) { end = "no vassal of its any more"; p->wait = 1; }
            else if (lost) { end = "its own land is being lost"; p->wait = 1; }
            else if (a->foes && area_id(a->at, 2) == p->from_land) {
                p->aid_t = now;
                if (p->into != a->ter || ivec2_dist2(a->at, p->at) > SN_AID_MOVED * SN_AID_MOVED) { p->into = (short)a->ter; p->at = a->at; }
                sn_aid_sides(pl, p->aid, p->at);
                ratio = st_ratio(&g_sn_own, &g_sgs_foe);
                if (ratio < SN_BACK) { end = "losing (beside its vassal)"; z->lost++; }
            }
            else if (now - p->aid_t >= SN_AID_CLEAR) { end = "its vassal's land is clear of enemies"; p->wait = 1; g_sn_aided[idx]++; }
        }
        else if (ti >= 0) {
            stage_foe(pl, stg[ti].at);
            ratio = st_ratio(&g_sn_own, &g_sgs_foe);
            int wc = 0;   // HOLD AND CALL: holding back
            if (p->into == wter && wbar < 1) p->wc_t = 0;   // THE COUNTDOWN: no time to wait for more
            else wc = sn_wc(idx, z, s, n, nn, ac, rally, p, cn, mid, stg[ti].at, ratio, now, &end);
            if (wc) { }
            else if (end || ratio < SN_BACK * (p->into == wter ? wbar : 1.0f)) { if (!end) end = stg[ti].u == wu ? "losing (at the Wonder)" : "losing (at the scenario's target)"; z->lost++; if (p->from >= 0 && p->from < PR_T) z->recall[p->from] = 1; }
            else { p->at = stg[ti].at; p->hold_t = 0; }
        }
        else if (bi < 0) {
            // THE CLEARED GROUND (the player 2026-11-15: "the claiming proccess needs some work, right now the army comes,
            // clears evrething and than leaves. leaving the citezens alone to build their tower"): with no building left
            // there the push is won, not over - its soldiers stand where its last building stood until a
            // building of its holds it (territories.c TV_HOLDS: build.c's claim lays the tower there first, at once),
            // SN_HOLD at most, or until they are losing against what comes.
            p->wc_t = 0;   // HOLD AND CALL: nothing left to hold back from
            if (!p->hold_t) {
                p->hold_t = now ? now : 1; z->won++;
                p->breach = 0;   // where the last building stood: they are there (the territory's middle may lie in a wood, behind a wall - 2 of the first 3 holds ended "stuck" on the way to it)
                for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
                if (g_log) log_locked("# stations: P%u at %.1f min: the push from territory %d into %d has cleared it - %d soldiers hold it until a building of its stands there\n", idx, now / 60000.0, p->from, p->into, cn);
            }
            stage_foe(pl, p->at);
            ratio = st_ratio(&g_sn_own, &g_sgs_foe);
            if (TV_HOLDS(idx, &s->t[p->into])) end = "claimed: a building of its holds the territory";
            else if (now < p->hold_t || now - p->hold_t >= SN_HOLD) end = "cleared, and not claimed in time";
            else if (ratio < SN_BACK) end = "losing the ground it cleared";
        }
        else {
            stage_foe(pl, eb[bi].p);
            ratio = st_ratio(&g_sn_own, &g_sgs_foe);
            if (sn_wc(idx, z, s, n, nn, ac, rally, p, cn, mid, eb[bi].p, ratio, now, &end)) { }   // HOLD AND CALL: holding back
            else if (end || ratio < SN_BACK) { if (!end) end = "losing"; z->lost++; if (p->from >= 0 && p->from < PR_T) z->recall[p->from] = 1; }
            else { p->at = eb[bi].p; p->hold_t = 0; }   // TO LOOK: one seen while it held the ground - the push goes on
        }
        // STUCK (the player 2026-11-15, his game's P2 from minute 183 to 222: 137 soldiers packed against a wall, "red is
        // stuck on an attack that never ends" - the cells of the route search are coarser than a wall is thick, the way
        // was "open" by a walk round that did not exist): a push whose soldiers have come no nearer to its building
        // for SN_STUCK - by a tenth of the way, and not standing at it - goes at the enemy wall or gate it has seen
        // nearest them (SN_STUCK_WALL tiles), THE WAY's breach without asking the route; with none there the push is
        // over, and SN_STUCK_WAIT passes before that territory pushes again.
        // THE WALL ON THE WAY (the player's stalemate save 2026-12-05, "yes, do both"): the wall nearest its soldiers
        // was not the one in their way - yellow's push, thrown back over the lake, was sent at magenta's walls at 96,90
        // across the water from them. The piece to breach is the first on the way to its building (ITS OWN WALL IN THE
        // WAY's search, an enemy's piece seen); the nearest one only where that search found no way at all.
        // BEATEN (the same push: about 560 of its soldiers lost on the far shore, the rest back where they set out,
        // over as "stuck" - not a lost push, so THE CALL AFTER A LOST PUSH did not come): stuck with fewer than
        // SN_BEATEN of the most it had, the push is lost, "losing" as by the judgement.
        if (cn + p->left > p->start_n) p->start_n = cn + p->left;   // the most it had (some join on the way)
        // ITS FRONT (the same save, the next look: with both changes on yellow's push was over "stuck" at 239.3 just as
        // its first soldiers stood 6 tiles from magenta's building - strung out round the lake, their middle lay on the
        // water and came no nearer): how near it has come is its soldier nearest the building, not their middle.
        if (!end && !p->hold_t && (p->rg_t || p->wc_t)) p->near_t = now ? now : 1;   // REGROUP, HOLD AND CALL: no nearer meanwhile, and not stuck
        else if (!end && !p->hold_t) {
            int d = cn ? front : 0;
            if (p->into == wter && ivec2_dist2(p->near_mm, p->mmid) > SN_WONDER_MOVE * SN_WONDER_MOVE) { p->near_t = 0; p->near_mm = p->mmid; }   // THE COUNTDOWN: on its way
            if (!p->near_t || now < p->near_t || p->near_at.x != p->at.x || p->near_at.y != p->at.y || d * 10 < p->near_d * 8) { p->near_t = now ? now : 1; p->near_d = d; p->near_at = p->at; }
            else if (now - p->near_t >= SN_STUCK && d > SN_STUCK_AT * SN_STUCK_AT) {
                p->near_t = now ? now : 1;
                ee_unit *piece = NULL;
                int res = -1;
                if (p->into == wter && wbar < 1) {   // THE COUNTDOWN: on, all of them sent again
                    p->way_t = 0;
                    for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
                }
                else if ((float)(cn + p->left) < SN_BEATEN * (float)p->start_n) {
                    end = "losing (beaten: stuck with few of its soldiers left)"; z->lost++; if (p->from >= 0 && p->from < PR_T) z->recall[p->from] = 1;
                    if (g_log) log_locked("# stations: P%u at %.1f min: push %d beaten - %d of the %d it had, %d tiles from its building\n", idx, now / 60000.0, k, cn + p->left, p->start_n, (int)sqrtf((float)d));
                }
                else if (sn_own_open(pl, idx, k, lead, p->at, now, &piece, &res)) p->way_t = 0;   // ITS OWN WALL IN THE WAY: opened - stuck no more
                else {
                    if (piece && !seen_by(piece, pl)) piece = NULL;
                    if (res < 0) piece = sn_wall_near(pl, lead, SN_STUCK_WALL);   // no way found at all: the nearest, as before
                    piece = sn_breach_pick(pl, piece);   // THE GATE FIRST
                    if (piece) {
                        p->breach = 1; p->wall = unit_get_tile(piece); p->force_t = now ? now : 1; p->way_t = now ? now : 1;
                        z->breaches++;
                        for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
                        if (g_log) log_locked("# stations: P%u at %.1f min: the push from territory %d into %d is stuck (%d tiles from its building for %d s) - a breach at the wall at %d,%d (%s)\n",
                                              idx, now / 60000.0, p->from, p->into, (int)sqrtf((float)d), SN_STUCK / 1000, p->wall.x, p->wall.y, res < 0 ? "the nearest, no way found" : "the first on the way");
                    } else { end = res == 0 ? "stuck, its way open" : "stuck, no way there"; z->lost++; p->wait = SN_STUCK_WAIT; }
                }
            }
        }
        if (!end && p->force_t && now >= p->force_t && now - p->force_t < SN_STUCK && sn_wall_at(pl, p->wall)) {   // the forced breach holds while a piece stands there
            ee_unit *piece = sn_wall_at(pl, p->wall);
            ivec2 w = unit_get_tile(piece);
            if (w.x != p->wall.x || w.y != p->wall.y) { p->wall = w; for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0; }
            p->way_t = now ? now : 1;
        }
        if (!end && (!p->way_t || now < p->way_t || now - p->way_t >= SN_WAY_EVERY)) {   // THE WAY
            int was = p->breach;
            ivec2 wall = p->wall;
            p->way_t = now ? now : 1;
            p->breach = sn_way(pl, idx, lead, p->at, &wall, &p->round_, &p->straight, now);
            if (p->breach && sn_own_open(pl, idx, k, lead, p->at, now, NULL, NULL)) { p->breach = 0; p->way_t = 0; was = 0; }   // ITS OWN WALL IN THE WAY: opened, looked at again next time
            ee_unit *piece = p->breach ? sn_breach_pick(pl, sn_wall_at(pl, wall)) : NULL;   // THE GATE FIRST
            // THE SAME PIECE (the player's game 2026-12-06: P2's breach went to 7 pieces in 2 minutes, each look's route
            // from where its soldiers had got to - every order given again, a trebuchet packed up before it fired): a
            // piece still standing near the new one stays the breach's
            ee_unit *held = was && piece ? sn_wall_at(pl, p->wall) : NULL;
            if (held && ivec2_dist2(unit_get_tile(held), unit_get_tile(piece)) <= SN_BREACH_KEEP * SN_BREACH_KEEP) piece = held;
            if (!piece) p->breach = 0; else wall = unit_get_tile(piece);
            if (p->breach != was || (p->breach && (wall.x != p->wall.x || wall.y != p->wall.y))) {
                for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;
                if (p->breach) z->breaches++;
                if (g_log) log_locked("# stations: P%u at %.1f min: the push from territory %d into %d - %s (the way through %d cells, the walk round %d)\n", idx, now / 60000.0, p->from, p->into,
                                      p->breach ? "a wall in the way: a breach" : "the way is open", p->straight, p->round_);
            }
            p->wall = wall;
        }
        p->esc = p->hands = 0;
        if (!end && p->into == wter) sn_ride(pl, idx, z, p, nn, lead, wat, wleft, now);
        if (!end && p->breach) {   // THE SIEGE'S ESCORT, HANDS AT THE WALL: for the orders below
            ee_unit *piece = sn_wall_at(pl, p->wall);
            p->esc = piece && sn_escorted(pl, unit_get_tile(piece));
            for (int i = 0; piece && i < nn; i++) {
                if (z->m[i].ter != p->from) continue;
                ee_goal *g = unit_get_goal(z->m[i].u);
                p->hands += g && goal_is_attack(g) && goal_get_target(g) == piece && z->m[i].pool == SNP_MAIN;
            }
        }
        if (!end && !player_ai_toggle(pl, SM_AIT_ATTACK)) end = "the scenario's AI toggle Attack is off";
        if (!end && wter >= 0 && p->into != wter && !p->across && p->from_land == wland) { end = "an enemy's Wonders are about to win: the whole force for one of them"; p->wait = 1; }   // THE COUNTDOWN
        // THE LIGHT PUSH (creep.c ITS SOLDIERS; the player 2026-11-28: "as long as the ai has access to wood it should be
        // conservative with them still"): in the stalemate only its soldiers without a food price push (its guard is
        // in none), only while it has wood to train more, judged SN_PUSH_LIGHT to one at the start, over below SN_BACK_LIGHT
        if (!end && sn_stale(idx) && !creep_wood(idx)) end = "a stalemate and no wood: no soldier lost could be trained again (creep.c THE MODE)";
        if (!end && sn_stale(idx) && ratio > 0 && ratio < SN_BACK_LIGHT) { end = "a stalemate: losing by a light push's measure"; z->lost++; }
        if (!p->across) p->judge_r = ratio > 0 ? ratio : 1e3f;   // (0: nobody there to judge it against)
        if (!end) continue;
        p->on = 0; p->end_t = now ? now : 1; p->ncit = 0;   // THE BRIDGEHEAD's citizens work.c's again
        if (p->from >= 0 && p->from < PR_T) z->calm_t[p->from] = p->end_t + (p->wait ? p->wait : SN_PUSH_WAIT);
        for (int i = 0; i < nn; i++) if (z->m[i].ter == p->from) z->m[i].order_t = 0;   // back to their station
        if (g_log) {
            int def = 0;   // the enemy judged against: its defences of them
            for (int g = 0; g < g_sgs_foe.ng; g++) if (class_is_building(unit_type_get_class_id(g_sgs_foe.g[g].td))) def += g_sgs_foe.g[g].count;
            log_locked("# stations: P%u at %.1f min: the push from territory %d into %d is over - %s (%d soldiers of the %d it set out with, judged %.2f against %d of the enemy, %d of them defences)\n",
                       idx, now / 60000.0, p->from, p->into, end, cn, p->start_n, (double)ratio, ratio > 0 ? g_sgs_foe.n : 0, ratio > 0 ? def : 0);
        }
    }
    g_sn_np[idx].o = 0; g_sn_np[idx].s[0] = 0;
    z->bar = sn_bar(pl, idx, z, nn, now);   // BUILD-UP (looked at, logged, for the variant players too)
    float bar = PUSH_BUILDUP(idx) ? z->bar : SN_PUSH;
    int bar_held = 0;   // ... PATIENCE: a push held back by the bar alone this look
    int wst = -1, won = 0, wmain = 0;   // THE COUNTDOWN, TOGETHER: the territory the force gathers in; a push at the Wonder on; its main force on that land
    if (wter >= 0 && wbar > 0) {
        static float wd[PR_T];
        for (int k = 0; k < SN_PUSHES; k++) won |= z->push[k].on && z->push[k].into == wter;
        int calling = z->call_t && now >= z->call_t && now - z->call_t < SN_CALL && z->call_r >= 0 && z->call_r < n;
        if (calling) {
            wst = z->call_r;
            if (!z->wg_t || now < z->wg_t) z->wg_t = now ? now : 1;
            if (!won && now - z->wg_t < SN_WONDER_CALL) z->call_t = now ? now : 1;
        } else z->wg_t = 0;
        sn_ways(wter, n, wd);
        for (int i = 0; i < nn; i++) wmain += z->m[i].pool == SNP_MAIN && !z->m[i].scout && area_id(unit_get_tile(z->m[i].u), 2) == wland;
        for (int r = 0; r < n && !calling; r++)
            if (!g_ter.t[r].water && s->t[r].role != TVR_NONE && ac[r] >= SN_PUSH_MIN && sn_calm(&s->t[r]) && wd[r] < 1e9f && (wst < 0 || wd[r] < wd[wst])) wst = r;
    }
    for (int r = 0; r < n; r++) {
        struct tv_terr *t = &s->t[r];
        if (g_ter.t[r].water || t->role == TVR_NONE || ac[r] < SN_PUSH_MIN) continue;
        if (!sn_calm(t) && wbar > 0 && !(z->wg_t && r == z->call_r)) { SN_NOPUSH("%s", t->state == TV_UNSAFE ? "being lost" : "enemy soldiers in it"); continue; }
        if (!player_ai_toggle(pl, SM_AIT_ATTACK)) { SN_NOPUSH("%s", "the scenario's Attack toggle off"); continue; }
        if (wbar <= 0 && r != aid_from && sch_gathering(idx)) { SN_NOPUSH("%s", "its army gathers by a neighbour's border in secret"); continue; }   // scheme.c
        if (sn_stale(idx) && !creep_wood(idx)) { SN_NOPUSH("%s", "a stalemate with no wood"); continue; }
        int slot = -1, busy = 0, into = -1, there = 0, cn = 0, bi = -1, bd = 0, spared = 0;
        for (int k = 0; k < SN_PUSHES; k++) {
            struct sn_push *p = &z->push[k];
            if (p->on && p->from == r) busy = 1;
            if (!p->on && (slot < 0 || p->end_t < z->push[slot].end_t)) slot = k;   // the one that ended longest ago
        }
        if (busy) continue;   // its push is on: the push's own lines
        if (won) { SN_NOPUSH("%s", "a push at the Wonder on, the next one after it"); continue; }   // THE COUNTDOWN, TOGETHER
        if (wst >= 0 && r != wst) { SN_NOPUSH("the force gathers in %d to go at the Wonder", wst); continue; }
        int aid = r == aid_from ? aid_v : 0;   // A VASSAL'S AID
        if (!aid && PUSH_TOGETHER(idx) && PUSH_NEIGHBOURS(idx)) {   // THE NEIGHBOURS JOIN
            int jp = -1;
            unsigned land = area_id(rally[r], 2);
            for (int k = 0; k < SN_PUSHES && jp < 0; k++) {
                struct sn_push *q = &z->push[k];
                if (!q->on || q->across || q->aid || q->from < 0 || q->from >= n || q->from == r || q->into == r || q->from_land != land) continue;
                for (int b = 0; b < g_ter.t[r].nbn && jp < 0; b++) if ((int)g_ter.nb[g_ter.t[r].nb0 + b].to == q->into) jp = k;
            }
            if (jp >= 0) {
                struct sn_push *q = &z->push[jp];
                int nj = 0;
                for (int i = 0; i < nn; i++) {
                    struct sn_unit *m = &z->m[i];
                    if (m->ter != r || m->scout || m->pool == SNP_AA) continue;
                    m->ter = (short)q->from; m->order_t = 0; m->moved_t = now ? now : 1; ac[r]--; ac[q->from]++; z->moved++; nj++;
                }
                if (nj) {
                    z->joins++; z->nbjoins++;
                    if (g_log) log_locked("# stations: P%u at %.1f min: territory %d beside %d joins the push from %d with %d soldiers\n", idx, now / 60000.0, r, q->into, q->from, nj);
                }
                SN_NOPUSH("beside %d: joined the push from %d", q->into, q->from);
                continue;
            }
        }
        int recall = z->recall[r], calm = now < z->calm_t[r];   // THE CALL AFTER A LOST PUSH: the call during the wait
        if (calm && !recall) { SN_NOPUSH("the wait after its last push, %u s left", (z->calm_t[r] - now) / 1000); continue; }
        if (slot < 0) { SN_NOPUSH("%s", "all push slots taken"); continue; }
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (o >= (unsigned)n || g_ter.t[o].water || !s->t[o].tbld) continue;   // (territories.c THE TARGETS: an enemy's buildings, not those of an ally it doesn't trust yet)
            if (s->t[o].etw <= 0) { spared++; continue; }   // THE TARGETS BY ROLE: the most as targets, none that count 0
            if (into < 0 || s->t[o].etw > s->t[into].etw) into = (int)o;
        }
        int lt = lc_target((int)idx);   // THE WAR FOR IT (landclaim.c): the mine it claims of an enemy beside it - there first
        for (int k = 0; k < g_ter.t[r].nbn && lt >= 0; k++)
            if (g_ter.nb[g_ter.t[r].nb0 + k].to == (unsigned)lt && lt < n && !g_ter.t[lt].water && s->t[lt].tbld && s->t[lt].etw > 0) into = lt;
        int across = 0;
        if (into < 0) {   // ACROSS: no enemy beside it over land - one across the water
            wk_across_build();
            for (int q = 0; r < g_wkx.n && q < g_wkx.no[r]; q++) {
                unsigned o = g_wkx.o[r][q];
                // LOOKED AT FIRST (the player 2026-11-18: "the territory system has scouts, they should be able to use
                // ferrys too for these jobs"): only one a unit of its stood in lately - what it knows there is then
                // what holds it, and the judging below sizes the push by it (blind, every push went at an enemy home
                // island never looked at: soldiers -21.6 a game)
                if (!g_sn_seen[idx][o] || now < g_sn_look[idx][o] || now - g_sn_look[idx][o] >= SN_RESCOUT) continue;
                if (o >= (unsigned)n || !s->t[o].tbld) continue;
                if (s->t[o].etw <= 0) { spared++; continue; }
                if (into < 0 || (into != lt && ((int)o == lt || s->t[o].etw > s->t[into].etw))) { into = (int)o; across = 1; }
            }
        }
        if (wter >= 0) { into = wter; across = area_id(rally[r], 2) != wland; }   // THE COUNTDOWN
        int ti = wter >= 0 ? sn_target_in(stg, nst, wter) : -1;   // A SCENARIO'S TARGETS: a neighbour with an attack target first, else the enemy's nearest one
        for (int k = 0; k < g_ter.t[r].nbn && nat && ti < 0; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (o < (unsigned)n && !g_ter.t[o].water && (ti = sn_target_in(stg, nst, (int)o)) >= 0) into = (int)o;
        }
        if (nat && ti < 0 && into >= 0) {
            long best = -1;
            for (int k = 0; k < g_ter.t[r].nbn; k++) {
                unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
                if (o >= (unsigned)n || g_ter.t[o].water || !s->t[o].tbld) continue;
                for (int i = 0; i < nst; i++) {
                    long d = stg[i].defend ? -1 : ivec2_dist2(g_ter.t[o].c, stg[i].at);
                    if (d >= 0 && (best < 0 || d < best)) { best = d; into = (int)o; }
                }
            }
        }
        if (aid) { into = g_sn_aid[aid].ter; across = 0; ti = -1; }   // A VASSAL'S AID: before any enemy's land
        if (into < 0) { SN_NOPUSH("%s", spared ? "beside it only buildings of enemies it starts no push at (how it sees them: attitude.attack 0)" : "no enemy building known beside it, nor across the water lately looked at"); continue; }
        if (PUSH_TOGETHER(idx) && !across && !aid) {   // ONE PUSH A TARGET
            int jp = -1;
            unsigned land = area_id(rally[r], 2);
            for (int k = 0; k < SN_PUSHES; k++) {
                struct sn_push *q = &z->push[k];
                if (q->on && q->into == into && !q->across && !q->aid && q->from >= 0 && q->from < n && q->from_land == land) jp = k;
            }
            if (jp >= 0) {
                struct sn_push *q = &z->push[jp];
                int nj = 0;
                for (int i = 0; i < nn; i++) {
                    struct sn_unit *m = &z->m[i];
                    if (m->ter != r || m->scout || m->pool == SNP_AA) continue;
                    m->ter = (short)q->from; m->order_t = 0; m->moved_t = now ? now : 1; ac[r]--; ac[q->from]++; z->moved++; nj++;
                }
                if (nj) {
                    z->joins++;
                    if (g_log) log_locked("# stations: P%u at %.1f min: territory %d joins the push from %d into %d with %d soldiers\n", idx, now / 60000.0, r, q->from, into, nj);
                }
                SN_NOPUSH("into %d: joined the push from %d", into, q->from);
                continue;
            }
        }
        for (int e = 0; e < neb && !aid; e++) {
            if (eb[e].ter != into) continue;
            int d = ivec2_dist2(eb[e].p, rally[r]) - (eb[e].temple && pro ? 1 << 24 : 0);   // TEMPLE FIRST
            if (bi < 0 || d < bd) { bi = e; bd = d; }
        }
        // TO LOOK (the player's game of 2026-11-16, "aistuck": yellow's push into red's territory 7 ended "cleared" at
        // minute 82 with a production building of red's still there - built out of its sight on ground it had explored,
        // which the view counts (territories.c ebld) and a push does not know; no push started again in 20 minutes):
        // an enemy territory with no building it sees or remembers is pushed into all the same, at its middle - there
        // its soldiers see what stands, and the push goes on at that, or holds the ground as cleared.
        ivec2 aim = aid ? g_sn_aid[aid].at : ti >= 0 ? stg[ti].at : bi >= 0 ? eb[bi].p : g_ter.t[into].c, beach = aim;
        if (across && !sn_beach(idx, area_id(g_ter.t[into].c, 2), aim, &beach)) { SN_NOPUSH("across into %d: no beach out of its towers' reach", into); continue; }
        static ee_unit **cand; static int cand_cap;   // its soldiers, then THE CALL's: judged together (PLANNED FOR LOSSES)
        if (!SN_SCRATCH(cand, nn)) break;
        for (int i = 0; i < nn; i++) {
            if (z->m[i].ter != r || z->m[i].scout || z->m[i].pool == SNP_AA) continue;
            ivec2 q = unit_get_tile(z->m[i].u);
            cand[cn++] = z->m[i].u;
            there += ter_near(q.x, q.y) == (unsigned)r || ivec2_dist2(q, rally[r]) <= 15 * 15
                     || (wter < 0 && ivec2_dist2(q, aim) <= ivec2_dist2(rally[r], aim));   // AHEAD: nearer the target than home - at the front already (THE COUNTDOWN: its way can lead round a sea, nearer as the crow flies says nothing)
        }
        if (PUSH_TOGETHER(idx) && z->call_t && z->call_r == r && now >= z->call_t && now - z->call_t < SN_CALL && there > z->call_there) { z->call_there = there; z->call_t = now ? now : 1; }   // A CALL WHILE THEY COME
        if (there * 4 < cn * (wter >= 0 ? 2 : 3) && !recall) { SN_NOPUSH("into %d: still gathering, %d of %d there", into, there, cn); continue; }   // THE CALL AFTER A LOST PUSH calls at once; its push waits for them below
        g_sn_aid_v = aid;
        float ratio = sn_judge(pl, cand, cn, across, aim, beach, !across && PUSH_WHOLE(idx) ? into : -1);
        g_sn_aid_v = 0;
        if (sn_stale(idx) && ratio < SN_PUSH_LIGHT && wbar >= 1) { SN_NOPUSH("into %d: a stalemate's light push judged %.2f", into, (double)ratio); continue; }   // THE LIGHT PUSH: far stronger or not at all, no call (THE GUARD SET FREE: as before the mode)
        // THE CALL (the player 2026-11-16: "yellow just sits there, it has enough soilders to finish red or atleast take
        // the food source it desperratly needs, instead it seems completly dead" - 53 soldiers over 4 territories, 9 to 16
        // each, its enemy beside one of them with 2 soldiers and its buildings; a push weighs only the territory's own,
        // and none started for 25 minutes): too few there, the main force of its quiet territories - no enemy soldiers
        // there, none pushing, on the same land - is weighed with them, each keeping half its share. Enough together:
        // they are stationed in this territory (it gives none for SN_CALL meanwhile) and the push starts when three
        // quarters of them are there and it is still judged to win. One call at a time.
        int calling = z->call_t && now >= z->call_t && now - z->call_t < SN_CALL, always = PUSH_TOGETHER(idx) && !aid && !(calling && z->call_r == r);   // THE CALL ALWAYS (not again for its own call)
        float need = aid ? SN_AID : wter >= 0 ? SN_PUSH * wbar : across ? SN_PUSH : bar;   // BUILD-UP
        if (ratio < need || recall || always) {
            if (calling && (ratio < need || recall || !always)) { SN_NOPUSH("into %d: %d judged %.2f, a call is gathering (territory %d)", into, cn, (double)ratio, z->call_r); continue; }
            if (calling) goto alone;   // another's call gathering: strong enough alone, it goes as before
            static short left[PR_T];
            static int *joiner, joiner_cap;
            if (!SN_SCRATCH(joiner, nn)) break;
            unsigned land = area_id(rally[r], 2);
            for (int o = 0; o < n; o++) {
                int po = 0;
                for (int k = 0; k < SN_PUSHES; k++) po |= z->push[k].on && z->push[k].from == o;
                left[o] = (short)(o == r || po || g_ter.t[o].water || !sn_calm(&s->t[o]) ? 0 : ac[o] - (wter >= 0 ? 0 : (z->tc[o] + 1) / 2));   // THE COUNTDOWN: all of them
            }
            int nj = 0;
            for (int i = 0; i < nn; i++) {
                struct sn_unit *m = &z->m[i];
                if ((m->pool != SNP_MAIN && !(wter >= 0 && m->pool == SNP_SIEGE)) || m->scout || m->ter < 0 || m->ter >= n || left[m->ter] <= 0) continue;
                if (land && area_id(unit_get_tile(m->u), 2) != land) continue;
                left[m->ter]--; joiner[nj] = i; cand[cn + nj++] = m->u;
            }
            g_sn_aid_v = aid;
            float all = nj ? sn_judge(pl, cand, cn + nj, across, aim, beach, !across && PUSH_WHOLE(idx) ? into : -1) : ratio;
            g_sn_aid_v = 0;
            if (recall) z->recall[r] = 0;   // one call for a lost push
            if (all < need) { bar_held |= !aid && all >= SN_PUSH; z->bu_holds += !aid && all >= SN_PUSH; SN_NOPUSH("into %d at %d,%d: %d judged %.2f, with %d called %.2f - under %.2f", into, aim.x, aim.y, cn, (double)ratio, nj, (double)all, (double)need); continue; }
            if (nj) {
                for (int j = 0; j < nj; j++) { struct sn_unit *m = &z->m[joiner[j]]; ac[m->ter]--; m->ter = (short)r; m->order_t = 0; m->moved_t = now ? now : 1; ac[r]++; z->moved++; }
                z->call_r = r; z->call_t = now ? now : 1; z->call_there = 0; z->calls++; z->recalls += (unsigned)recall;
                if (g_log) log_locked("# stations: P%u at %.1f min: territory %d calls %d soldiers from its quiet territories to push into %d (the building at %d,%d)%s - %d of its own judged %.2f, together %.2f (enemy there: %d)\n",
                                      idx, now / 60000.0, r, nj, into, aim.x, aim.y, recall ? " after its lost push" : "", cn, (double)ratio, (double)all, g_sgs_foe.n);
                continue;
            }
            // nobody to call (after a lost push) and strong enough alone: it pushes as before, once its wait is over
        }
        alone:
        if (calm) { SN_NOPUSH("the wait after its last push, %u s left", (z->calm_t[r] - now) / 1000); continue; }
        if (wter >= 0 && wbar > 0 && cn * 3 < wmain && !across) { SN_NOPUSH("at the Wonder: %d of the %d on its land, under a third", cn, wmain); continue; }   // TOGETHER
        if (there * 4 < cn * (wter >= 0 ? 2 : 3)) { SN_NOPUSH("into %d: still gathering, %d of %d there", into, there, cn); continue; }   // (after a lost push's call)
        struct sn_push *p = &z->push[slot];
        if (PUSH_TOGETHER(idx) && z->call_t && z->call_r == r) z->call_t = 0;   // A CALL WHILE THEY COME: over as its push starts
        p->aid = aid; p->aid_t = now;
        p->on = 1; p->from = (short)r; p->into = (short)into; p->at = aim; p->end_t = 0; p->way_t = 0; p->breach = 0; p->near_t = p->force_t = p->wait = p->hold_t = 0; p->rg_t = p->rg_end = 0; p->wc_t = 0; p->wc_n = 0; p->ride_t = p->ride_go = 0;
        p->across = across; p->from_land = area_id(rally[r], 2); p->to_land = area_id(g_ter.t[into].c, 2); p->beach = beach; p->left = cn; p->start_n = cn; p->over = 0; p->start_t = now ? now : 1; p->waves = p->ships = 0; p->wave_t = 0;
        p->ncit = p->cits_want = p->nbh = p->sup_oc = p->recruits = 0; p->bh_t = p->weak_t = p->judge_t = 0; p->judge_r = ratio;
        z->pushes++; z->bu_wait = 0;   // BUILD-UP's PATIENCE
        if (g_log) log_locked("# stations: P%u at %.1f min: territory %d pushes into %d%s - %d soldiers and siege at the %s at %d,%d, judged %.2f (enemy there: %d - %d defences, %d coming in time; its building looked at %.1f min ago)%s\n",
                              idx, now / 60000.0, r, into, across ? " across the water" : "", cn, ti >= 0 && stg[ti].u && stg[ti].u == wu ? "Wonder" : ti >= 0 ? "scenario's target" : aid ? "enemy" : "building", p->at.x, p->at.y, (double)ratio, g_sgs_foe.n, g_sn_def_n, g_sn_reach_n,
                              intel_looked_ago(pl, aim.x, aim.y) == 0xFFFFFFFFu ? -1.0 : intel_looked_ago(pl, aim.x, aim.y) / 60000.0,
                              across ? " - the ferry carries them to the beach" : "");
        if (aid) {
            g_sn_aids[idx]++;
            if (g_log) log_locked("# stations: P%u at %.1f min: the push into %d goes to the aid of P%d, its vassal - %d enemy soldiers there, judged %.2f together\n", idx, now / 60000.0, into, aid, g_sn_aid[aid].foes, (double)ratio);
        }
        if (g_log && bi >= 0)   // THE TARGETS BY ROLE (territories.c): whose land it is
            log_locked("# stations: P%u at %.1f min: the push into %d goes at P%d's building, its %s - the %d enemy buildings there count %d%% as targets%s\n", idx, now / 60000.0, into, eb[bi].owner,
                       regard_role_key((int)idx, eb[bi].owner), s->t[into].tbld, tv_target_pct(&s->t[into]), into == lt ? " - for the mine it claims there" : "");
    }
    if (bar_held && z->bu_look && now > z->bu_look) z->bu_wait += now - z->bu_look;   // BUILD-UP's PATIENCE
    z->bu_look = now;
    // SCOUTS
    int unseen = 0, due = 0;
    for (int r = 0; r < n; r++) { unseen += !g_ter.t[r].water && !g_sn_seen[idx][r]; due += sn_due(idx, r, s, now) != 0; }   // A LOOK AGAIN
    z->due = due;
    int want_sc = due && np[SNP_MAIN] + scouts >= 3 && now >= z->scout_off && player_ai_toggle(pl, SM_AIT_EXPLORE) ? 1 + due / 8 : 0;
    if (want_sc > SN_SCOUTS) want_sc = SN_SCOUTS;
    while (scouts < want_sc) {
        int b = -1; float bf = -1.0f;
        for (int i = 0; i < nn; i++) {
            struct sn_unit *m = &z->m[i];
            // the fastest, among those the one that sees furthest (the player 2026-11-15: "samson is probbably the worst
            // chioce for a scout possible? they are slow and have low view range" - the pick went by armies.c's raid
            // families, 0 for everything on foot, so the first soldier of the list was taken)
            ee_unit_type *mtd = unit_get_type_data(m->u);
            int pushing = 0;
            ee_unit_stats *mst = mtd ? unit_get_stats(m->u) : NULL;
            float f = mst ? unit_stats_get_speed(mst) * 100.0f + unit_stats_get_sight(mst) : 0.0f;
            for (int p = 0; p < SN_PUSHES; p++) pushing |= z->push[p].on && z->push[p].from == m->ter;
            if (m->pool == SNP_MAIN && !m->scout && !pushing && f > bf) { bf = f; b = i; }
        }
        if (b < 0) break;
        z->m[b].scout = 1; z->m[b].ter = -1; z->m[b].order_t = 0; z->m[b].since = 0; z->m[b].look = iv2(-1, -1);
        scouts++;
    }
    // QUARANTINE (the player 2026-11-16: "i take it the a ai never heard of quarantine yet? xD to plaque spreads
    // extremly good, because the ai mixes infected soilders with uninfected ones witout care, it loses whole armies to
    // that. infected forced need to go to a hospital survive undr a temples influece to prevent spreading"): a soldier
    // with the plague (unit_plagued) leaves whatever it does - its station, a push, a scout's or an escort's walk -
    // marked scout 4 (no share, no push takes it), and walks (no attack-move, nothing on the way) to its cure place,
    // and stands there; the plague gone, it is the main force's again where it stands. THE CURE PLACE (the player:
    // "the hospital keeps them alive until the plaque times out, if they not in a hospitals influence tehy die. the
    // temple dosnt heal, but it prevents new infections so they are no danger to othe runits anymore. thats why the
    // combination is important"): the game's data (dbareaeffect.dat) gives a Hospital a square round its middle
    // ("Hospital Rate 2": 2 to 9 tiles each way with its upgrades) and a Temple SN_TEMPLE_R ("Temple Range 8" to 12) - beside a finished
    // Hospital with a finished Temple of its within the Temple's reach, on the Temple's side, first; else beside a
    // Hospital; else by a Temple; none: it stands where it is, away from the others' moves. (A test: clubmen 3 tiles
    // from a Hospital without upgrades died as fast as ones 21 tiles off.)
    {
        int nq = 0;
        for (int i = 0; i < nn; i++) nq += z->m[i].scout == 4 || unit_plagued(z->m[i].u);
        static ivec2 *hosp, *tmpl, *cure;
        static int *cure_rank;
        int nh = 0, nt = 0, ncure = 0;
        FOR_PLAYER_UNITS(u, nq ? pl : NULL) {
            ee_unit_type *td = unit_get_type_data(u);
            int t = td ? unit_type_get_id(td) : -1;
            if ((t != UT(B_HOSPITAL) && t != UT(B_TEMPLE)) || !unit_alive(u) || !unit_on_map(u) || !unit_is_built(u)) continue;
            if (t == UT(B_HOSPITAL)) list_add(hosp, nh, unit_get_tile(u));
            else if (t == UT(B_TEMPLE)) list_add(tmpl, nt, unit_get_tile(u));
        }
        for (int k = 0; k < nh; k++) {   // beside each Hospital: toward its nearest Temple when that one reaches there (rank 2), else on its own (1)
            int bt = -1, btd = 0;
            for (int j = 0; j < nt; j++) { int d = ivec2_dist2(tmpl[j], hosp[k]); if (bt < 0 || d < btd) { bt = j; btd = d; } }
            ivec2 at = hosp[k];
            int rank = bt >= 0 && btd <= (SN_TEMPLE_R - 2) * (SN_TEMPLE_R - 2) ? 2 : 1;   // the whole square under the Temple's
            if (list_room(cure, ncure + 1) && list_room(cure_rank, ncure + 1)) { cure[ncure] = at; cure_rank[ncure++] = rank; }   // (64 in all before, unchecked: past 64 Hospitals and Temples it wrote over what lay behind)
        }
        for (int j = 0; j < nt && list_room(cure, ncure + 1) && list_room(cure_rank, ncure + 1); j++) { cure[ncure] = tmpl[j]; cure_rank[ncure++] = 0; }
        static ivec2 *sickp;
        int nsick = 0;
        ee_unit *qsite = bd_quar_site(idx);   // A HOSPITAL FOR THE SICK
        ivec2 qat = qsite ? unit_get_tile(qsite) : iv2(0, 0);
        for (int i = 0; i < nn && nq; i++) {
            struct sn_unit *m = &z->m[i];
            ivec2 q = unit_get_tile(m->u);
            int sick = unit_plagued(m->u);
            if (m->scout == 4 && !sick) {   // cured
                unsigned r = ter_near(q.x, q.y); m->scout = 0; m->ter = (short)(r < (unsigned)n ? (int)r : 0); m->order_t = 0; z->cured++; cl_end(m->u, CLW_QUAR);
                if (g_log) log_locked("# stations: P%u at %.1f min: a soldier at %d,%d cured - the force's again (%u quarantined, %u cured so far)\n", idx, now / 60000.0, q.x, q.y, z->quarantined, z->cured);
                continue;
            }
            if (!sick) continue;
            if (m->scout != 4) {
                if (m->scout == 2 && m->stance0 >= 0) unit_set_stance(m->u, m->stance0);
                m->scout = 4; m->ter = -1; m->order_t = 0; z->quarantined++;
                if (g_log) log_locked("# stations: P%u at %.1f min: a soldier at %d,%d has the plague - quarantined (%d Hospitals and Temples to go to; %u so far)\n", idx, now / 60000.0, q.x, q.y, ncure, z->quarantined);
            }
            // first what it reaches alive, a Hospital there before a Temple; else the Hospital going up for it (A HOSPITAL
            // FOR THE SICK), else the nearest (the best of all before, however far: 50 soldiers died on 50 tiles' way past an
            // outpost)
            ivec2 to = q;
            int bd = -1, br = -1, athosp = 0;
            float sp = unit_speed(m->u), lives = (float)unit_get_hp(m->u) / SN_SICK_DMG, goes = sp * lives / SN_SICK_WAY;
            unsigned ql = area_id(q, 2);
            for (int k = 0; k < ncure; k++) {
                int d = ivec2_dist2(cure[k], q), rk = cure_rank[k] + (cure_rank[k] > 0 && (float)d <= goes * goes && (!ql || area_id(cure[k], 2) == ql) ? 4 : 0);
                if (rk < 4) rk = 0;   // too far: the nearest
                if (rk > br || (rk == br && d < bd)) { bd = d; br = rk; to = cure[k]; athosp = cure_rank[k] > 0; }
            }
            if (br < 4) {   // no finished Hospital in time
                list_add(sickp, nsick, q);
                if (qsite) { to = qat; bd = ivec2_dist2(qat, q); athosp = 1; }
            }
            if (!cl_take(m->u, CLP_SURVIVE, CLW_QUAR, SN_QUAR_T)) continue;
            if (!m->order_t || now - m->order_t >= 5000) {
                if (athosp) {
                    vec3 up = unit_get_pos(m->u);
                    if (fabsf(up.x - (float)to.x) > SN_HOSP_REACH || fabsf(up.y - (float)to.y) > SN_HOSP_REACH) sn_quar_order(z, m, SN_HOSP_K, sn_hosp_tile(to, unit_get_serial(m->u) + (m->order_t ? (int)(now / 15000) : 0)), now);   // another tile every 15 s while it isn't in
                } else if (bd >= 0 && bd > 1) sn_quar_order(z, m, SN_HOSP_K, to, now);
                else if (bd < 0) { ee_goal *g = unit_get_goal(m->u); if (!m->order_t && g) sn_quar_order(z, m, SN_HOSP_K, q, now); else m->order_t = now ? now : 1; }   // nowhere to go: it stops where it is
            }
        }
        if (nsick >= SN_SICK_MIN) {   // the ask: the place with the most of them
            int bk = 0, bn = -1;
            for (int k = 0; k < nsick; k += nsick > 256 ? nsick / 128 : 1) { int c = 0; for (int j = 0; j < nsick; j++) c += ivec2_dist2(sickp[j], sickp[k]) <= SN_SICK_R * SN_SICK_R; if (c > bn) { bn = c; bk = k; } }
            if (bn >= SN_SICK_MIN) { g_bd_quar[idx].t = now ? now : 1; g_bd_quar[idx].at = sickp[bk]; g_bd_quar[idx].n = bn; }
        }
    }
    // AN ESCORT: given, followed, let go
    {
        int esc_on = z->esc_t && now >= z->esc_t && now - z->esc_t < SN_ESC_KEEP, ne = 0;
        for (int i = 0; i < nn; i++) {
            struct sn_unit *m = &z->m[i];
            if (m->scout != 2) continue;
            ivec2 q = unit_get_tile(m->u);
            if (!esc_on || ne >= z->esc_n) {
                unsigned r = ter_near(q.x, q.y); m->scout = 0; m->ter = (short)(r < (unsigned)n ? (int)r : 0); m->order_t = 0;
                if (m->stance0 >= 0) unit_set_stance(m->u, m->stance0);
                continue;
            }
            ne++;
            if ((ivec2_dist2(q, z->esc_at) > 3 * 3 || z->esc_fight) && (!m->order_t || now - m->order_t >= 3000)) sn_order(z, m, 0, z->esc_at, z->esc_fight, now);
        }
        unsigned esc_land = area_id(z->esc_at, 2);   // its land's soldiers only (another land's walked to the shore and stood there)
        while (esc_on && ne < z->esc_n && esc_land) {
            int b = -1, bd = 0;
            for (int i = 0; i < nn; i++) {
                struct sn_unit *m = &z->m[i];
                if (m->pool != SNP_MAIN || m->scout || m->ter < 0 || m->ter >= n || s->t[m->ter].foe > 0) continue;
                int pushing = 0;
                for (int k = 0; k < SN_PUSHES; k++) pushing |= z->push[k].on && z->push[k].from == m->ter;
                int d = ivec2_dist2(unit_get_tile(m->u), z->esc_at);
                if (area_id(unit_get_tile(m->u), 2) != esc_land) continue;
                if (!pushing && (b < 0 || d < bd)) { b = i; bd = d; }
            }
            if (b < 0) break;
            z->m[b].scout = 2; z->m[b].ter = -1; z->m[b].order_t = 0; z->escorts++; ne++;
            z->m[b].stance0 = (int8_t)unit_stance(z->m[b].u);
            unit_set_stance(z->m[b].u, 1);
            sn_order(z, &z->m[b], 0, z->esc_at, z->esc_fight, now);
            if (g_log && ne == z->esc_n) log_locked("# stations: P%u at %.1f min: an escort of %d for the prophet at %d,%d (so far %u soldiers given)\n", idx, now / 60000.0, ne, z->esc_at.x, z->esc_at.y, z->escorts);
        }
    }
    for (int i = 0; i < nn; i++) {
        struct sn_unit *m = &z->m[i];
        if (m->scout != 1) continue;
        ivec2 p = unit_get_tile(m->u);
        if (m->ter >= 0 && m->ter < n && sn_due(idx, m->ter, s, now) && m->since && now - m->since > SN_SCOUT_GIVE_UP) {   // not reached in that time: given up (walled off, held against it) - till SN_RESCOUT
            if (!g_sn_seen[idx][m->ter]) g_sn_seen[idx][m->ter] = 2;
            g_sn_look[idx][m->ter] = now ? now : 1;
        }
        // THROUGH THE TERRITORY (explore.c; the player 2026-11-20: "the scouts just walk toward the center of each
        // territory, missing evrething around it, they also should be more systematic"): while its territory has
        // unexplored ground at its edge on the scout's land, or a part looked at long ago, the scout stays and walks
        // there, goal after goal (a goal not reached in SN_SCOUT_GIVE_UP gives the territory up, as before). With
        // honest_map only: with the map handed over the scouts go as they did (their looks again unmeasured otherwise)
        ivec2 lk = iv2(-1, -1);
        int inside = m->ter >= 0 && m->ter < n && g_honest_map && area_id(g_ter.t[m->ter].c, 2) == area_id(p, 2) &&
                     (!m->since || now - m->since <= SN_SCOUT_GIVE_UP) &&
                     (xp_goal(idx, pl, p, g_ter.t[m->ter].c, 0, m->ter, NULL, &lk) || xp_stale(idx, pl, p, m->ter, &lk));
        if (inside) {
            if (m->look.x < 0 || !m->order_t || xp_done(idx, pl, m->look) || sn_idle(z, m, now)) {   // THE NEXT GOAL AT ONCE
                if (lk.x != m->look.x || lk.y != m->look.y) m->since = now ? now : 1;
                m->look = lk;
                if (sn_order(z, m, 0, lk, 0, now)) z->looks++;
            }
            continue;
        }
        m->look = iv2(-1, -1);
        if (m->ter >= 0 && m->ter < n && ter_near(p.x, p.y) == (unsigned)m->ter) g_sn_dark_t[idx][m->ter] = now ? now : 1;   // in it, nothing there to explore it can reach: not due for that a while
        if (m->ter < 0 || m->ter >= n || !sn_due(idx, m->ter, s, now)) {   // the next one: the nearest due (never stood in first), on its land, no other scout's
            unsigned land = area_id(p, 2);
            int b = -1, bd = 0;
            for (int pass = 0; pass < 2 && b < 0; pass++)   // SCOUTS ACROSS: none left on its land - one across the water (the ferry takes it)
                for (int r = 0; r < n; r++) {
                    int du = sn_due(idx, r, s, now);
                    if (!du || (land && (area_id(g_ter.t[r].c, 2) == land) != !pass)) continue;
                    int taken = 0, d = ivec2_dist2(g_ter.t[r].c, p) / (du == 2 ? 4 : 1);
                    for (int j = 0; j < nn; j++) taken |= j != i && z->m[j].scout == 1 && z->m[j].ter == r;
                    for (int j = 0; j < nfsc; j++) taken |= fsc[j] == r;   // SCOUTS WITH THE FERRY
                    if (!taken && (b < 0 || d < bd)) { b = r; bd = d; }
                }
            if (b < 0 || !player_ai_toggle(pl, SM_AIT_EXPLORE)) {   // none left (or the scenario's Explore off): the main force's again
                unsigned r = ter_near(p.x, p.y);
                m->scout = 0; m->ter = (short)(r < (unsigned)n ? (int)r : 0); m->order_t = 0;
                z->scouted++;
                z->scout_off = now + SN_SCOUT_REST;   // what is left lies on other land: no scout is taken for it again at once (372 taken and sent back in an hour for 2 territories across the water)
                continue;
            }
            m->ter = (short)b; m->order_t = 0; m->since = now ? now : 1;
        }
        unsigned tl = area_id(g_ter.t[m->ter].c, 2), pl_ = area_id(p, 2);
        if (tl && pl_ && tl != pl_) {   // SCOUTS ACROSS: the ferry's (asked each look; its give-up time from when it is over)
            int k = 0, f = -1;
            while (k < SN_SX && !(g_sn_sx[idx][k].u == m->u && g_sn_sx[idx][k].id == m->id)) { if (f < 0 && (!g_sn_sx[idx][k].t || now - g_sn_sx[idx][k].t > 15000)) f = k; k++; }
            if (k == SN_SX) k = f;
            if (k >= 0) { g_sn_sx[idx][k].u = m->u; g_sn_sx[idx][k].id = m->id; g_sn_sx[idx][k].from = pl_; g_sn_sx[idx][k].to = tl; g_sn_sx[idx][k].at = g_ter.t[m->ter].c; g_sn_sx[idx][k].ter = m->ter; g_sn_sx[idx][k].t = now ? now : 1; }
            m->since = now ? now : 1;
            continue;
        }
        if (!m->order_t || (now - m->order_t > SN_REORDER && sn_idle(z, m, now))) sn_order(z, m, 0, g_ter.t[m->ter].c, 0, now);
    }
    // PATROLS (watch.c: the player 2026-11-16, "it should regulary patrol these alrger unknows patches with single
    // units"): as many of the main force as watch.c wants (by the army's size, no more than there are dark patches; the
    // scenario's Explore off: none), each the fastest (of those the one that sees furthest) of a territory with no
    // enemy soldiers in it and not pushing - marked scout 3: no share, no push takes it. Each walks (no attack-move:
    // what it finds the view and the pushes answer) to the nearest dark patch no other patrol has, the next one as
    // soon as that patch's middle is in sight; one not seen WT_GIVE_UP after it was taken is given up (watch_skip).
    // None left for it, or fewer wanted: the main force's again, stationed where it stands.
    {
        watch_tick(pl, idx, now);
        int want_pt = player_ai_toggle(pl, SM_AIT_EXPLORE) ? watch_patrols_wanted(idx, np[SNP_MAIN]) : 0, npt = 0;
        for (int i = 0; i < nn; i++) if (z->m[i].scout == 3) npt++;
        while (npt < want_pt) {
            int b = -1; float bf = -1.0f;
            for (int i = 0; i < nn; i++) {
                struct sn_unit *m = &z->m[i];
                if (m->pool != SNP_MAIN || m->scout || m->ter < 0 || m->ter >= n || s->t[m->ter].foe > 0) continue;
                int pushing = 0;
                for (int p = 0; p < SN_PUSHES; p++) pushing |= z->push[p].on && z->push[p].from == m->ter;
                ee_unit_stats *mst = unit_get_type_data(m->u) ? unit_get_stats(m->u) : NULL;
                float f = mst ? unit_stats_get_speed(mst) * 100.0f + unit_stats_get_sight(mst) : 0.0f;
                if (!pushing && f > bf) { bf = f; b = i; }
            }
            if (b < 0) break;
            struct sn_unit *m = &z->m[b];
            m->scout = 3; m->ter = -1; m->order_t = 0; m->since = 0; m->look = iv2(-1, -1);
            npt++; watch_count(idx, 0);
        }
        for (int i = 0; i < nn; i++) {
            struct sn_unit *m = &z->m[i];
            if (m->scout != 3) continue;
            ivec2 p = unit_get_tile(m->u);
            if (!want_pt) m->look = iv2(-1, -1);   // switched off, the scenario's Explore off, too few soldiers: all back
            if (m->look.x >= 0 && wt_in_sight(pl, m->look)) { m->look = iv2(-1, -1); watch_count(idx, 1); }   // seen: the next one
            else if (m->look.x >= 0 && m->since && now - m->since > WT_GIVE_UP) { watch_skip(idx, m->look, now); m->look = iv2(-1, -1); watch_count(idx, 2); }
            if (m->look.x < 0 && npt <= want_pt) {
                ivec2 others[2 * WT_PATROLS];
                int no = 0;
                for (int j = 0; j < nn && no < 2 * WT_PATROLS; j++) if (j != i && z->m[j].scout == 3 && z->m[j].look.x >= 0) others[no++] = z->m[j].look;
                if (watch_patrol_target(idx, p, area_id(p, 2), others, no, &m->look)) { m->since = now ? now : 1; m->order_t = 0; }
            }
            if (m->look.x < 0) {   // nothing left for it (or one too many): the main force's again
                unsigned r = ter_near(p.x, p.y);
                m->scout = 0; m->ter = (short)(r < (unsigned)n ? (int)r : 0); m->order_t = 0;
                npt--;
                continue;
            }
            if (!m->order_t || (now - m->order_t > SN_REORDER && sn_idle(z, m, now))) sn_order(z, m, 0, m->look, 0, now);
        }
    }
    // THE RESERVE (the player 2026-11-15: "the ai should never stop training units if it can help it, if its at its pop
    // limit it should train straight into the stash"): units inside a Fortress do not count toward the population.
    // Every SN_RES_EVERY: with no room left for the training (SN_RES_ROOM places: the population and the units its
    // buildings have queued - bunker.c bk_room_free) and no territory of its under attack (SN_RES_ODDS), up to
    // (and no citizens the shelf would take first: bunker.c shelf_first) SN_RES_BATCH soldiers of the main force and the siege - not of a territory that pushes - go into a Fortress of
    // the reserve, the nearest to it first; the training fills the map again. While the bank pays the training
    // claims a place for each production building (FULL STEAM), a look loads several Fortresses, and more are built
    // ahead (FORTRESSES AHEAD; bunker.c bk_build, BK_MAX). Out again, a Fortress a look: the nearest to a territory of its with enemy
    // soldiers in it (SN_RES_FOE of them), or the fullest that fits into the room on the map (SN_RES_ROOM kept) - and nobody in for
    // SN_RES_AGAIN after that. The way in, out and where the Fortresses go by territory: THE RESERVE BY TERRITORY (above,
    // stash_by_territory); every load followed until it is inside: THE LOADS.
    if (!z->res_t || now < z->res_t || now - z->res_t >= SN_RES_EVERY) {
        z->res_t = now ? now : 1;
        // FULL STEAM (the player 2026-11-16: "idealy the ai keeps always training on full steam just filling up
        // reserves"): while the bank pays for training (army.c ap_training_pays) the room the training claims is a place
        // for each of its production buildings (produce.c), else what they have queued (bunker.c bk_room_free) - with 5
        // places kept, 28-43 buildings had 20-30 units in production between them, 3-6 soldiers a minute where they
        // make about 50. room: what is spare beyond that claim
        int nb = ap_training_pays(pl, idx) ? g_pr[idx].buildings : 0, q = units_queued(pl), claim = q > nb ? q : nb;
        int room = bk_room(pl) - claim, hard_r = -1, ob = -1, od = 0;
        z->res_room = room; z->res_claim = claim; g_res_claim[idx] = nb;
        sn_stash_look(idx, now);   // THE LOADS: who arrived
        g_bk_ter[idx] = -1;
        // a scout or two let nobody out (the first game: 37 of 44 looks let a fortress out); nor a few raiders where its
        // soldiers stand SN_RES_ODDS to one (the player's game of 2026-11-16: P2's 1000 soldiers at the cap, 4+ enemies
        // in one of its 7 territories most minutes - 140 of its own there - and nobody stashed)
        for (int r = 0; r < n && hard_r < 0; r++) if (!g_ter.t[r].water && s->t[r].role != TVR_NONE && fn[r] >= SN_RES_FOE && fn[r] * SN_RES_ODDS > ac[r]) hard_r = r;
        g_bk_more[idx] = 0;
        // out for room only with SN_RES_BATCH to spare beyond the Fortress's soldiers and not within SN_RES_AGAIN of a
        // load: the room a load makes is the training's until its units come out (they were let out again before)
        int quiet_in = !z->res_in_t || now < z->res_in_t || now - z->res_in_t >= SN_RES_AGAIN;
        static int rank[BK_MAX];   // BY TERRITORY's OUT: the Fortresses' order (bunker.c bk_let_out_ranked)
        if (hard_r >= 0 || room > SN_RES_ROOM) {
            sn_res_view(idx, s, n, tc, tcs, fn, 0, 0);
            unsigned hl = hard_r >= 0 ? area_id(g_ter.t[hard_r].c, 2) : 0;
            for (int k = 0; k < g_bk[idx].nf; k++) {
                if (!bk_fo_ok(idx, k)) { rank[k] = -1; continue; }   // destroyed since bunker.c's last bk_refresh
                int r = g_snrv.fter[k], h = bk_held(g_bk[idx].f[k]);
                if (hard_r >= 0) rank[k] = !hl || g_snrv.fland[k] != hl ? -1 : (r == hard_r ? 1 << 28 : 0) + (1 << 27) - ivec2_dist2(unit_get_tile(g_bk[idx].f[k]), g_ter.t[hard_r].c);   // its own, then the nearest on its land: none across the water
                else rank[k] = (1 << 22) + (r >= 0 ? (g_snrv.held[r] - g_snrv.cap[r]) * 64 : 0) + h;   // the most over its capacity, the fullest among equals
            }
        }
        if (hard_r >= 0 || (room > SN_RES_ROOM && quiet_in))
            for (int k = 0; k < g_bk[idx].nf; k++) {
                if (!bk_fo_ok(idx, k)) continue;   // destroyed since bunker.c's last bk_refresh
                ee_unit *fo = g_bk[idx].f[k];
                if ((BK_SHARED(idx) ? g_bk[idx].shelter[k] || bk_held_kind(fo, 0) <= 0 : g_bk[idx].store[k] != 2 || bk_held(fo) <= 0) || rank[k] < 0) continue;
                if (hard_r < 0 && bk_held(fo) + SN_RES_ROOM + SN_RES_BATCH > room) continue;   // ONLY FOR ROOM (the player 2026-11-15: "if the pop limit has space again the units should go out and do tasks"): whoever fits into the room on the map comes out
                int d = -rank[k];
                if (ob < 0 || d < od) { ob = k; od = d; }
            }
        if ((hard_r >= 0 || (room > SN_RES_ROOM + SN_RES_BATCH && quiet_in))) {
            // LET OUT FEW (bunker.c): as many as are wanted, one at a time - for a territory under attack what its soldiers
            // lack to SN_RES_ODDS to one (SN_RES_BATCH at least), the nearest Fortress first; for room what the map
            // holds beyond SN_RES_ROOM + SN_RES_BATCH, the fullest first
            int want = hard_r >= 0 ? fn[hard_r] * SN_RES_ODDS - ac[hard_r] : room - SN_RES_ROOM - SN_RES_BATCH;
            if (hard_r >= 0 && want < SN_RES_BATCH) want = SN_RES_BATCH;
            if (want > SN_RES_LOOK) want = SN_RES_LOOK;
            ee_unit *fo = NULL;
            int got = bk_let_out_ranked(pl, idx, 2, want, rank, &fo);
            if (got > 0) {
                z->res_out += (unsigned)got;
                z->res_out_t = now ? now : 1;
                if (g_log) log_locked("# reserve: P%u at %.1f min: room %d%s - %d soldiers out, one at a time (%d wanted; the last from the fortress at %d,%d; %u in, %u out so far)\n", idx, now / 60000.0, room,
                                      hard_r >= 0 ? ", enemy soldiers in a territory of its" : "", got, want, unit_get_x(fo), unit_get_y(fo), z->res_in, z->res_out);
            }
        } else if (ob >= 0) {
            ee_unit *fo = g_bk[idx].f[ob];   // (checked above: bk_fo_ok)
            int held = bk_held(fo), fo_sn = g_bk[idx].fid[ob];
            if (bk_unload(fo)) {
                // told again: the game took the first order and did nothing (bunker.c bk_unload tries the next side) -
                // the same fortress by its serial too (one destroyed since may have left a new one its address)
                int again = z->res_last == fo && z->res_last_id == fo_sn && z->res_last_n == held;
                z->res_last = fo; z->res_last_id = fo_sn; z->res_last_n = held;
                if (!again) z->res_out += (unsigned)held;
                z->res_out_t = now ? now : 1;
                if (g_log && !again) log_locked("# reserve: P%u at %.1f min: room %d%s - the fortress at %d,%d lets its %d soldiers out (%u in, %u out so far)\n", idx, now / 60000.0, room,
                                      hard_r >= 0 ? ", enemy soldiers in a territory of its" : "", unit_get_x(fo), unit_get_y(fo), held, z->res_in, z->res_out);
            }
        } else if (hard_r < 0 && room <= SN_RES_ROOM && (nb > 0 || !shelf_first(pl, idx)) && !shelf_for_army(pl, idx) &&   /* FULL STEAM: beside the shelf - alone it kept up 20 a look (cap 500, 61 buildings, 32-42 in production) */ (!z->res_out_t || now < z->res_out_t || now - z->res_out_t >= SN_RES_AGAIN)) {
            // a look loads SN_RES_BATCH and what the map holds beyond the claim, into as many Fortresses as that takes
            // (one load order a Fortress at a time: a new one replaces the one before)
            int want = SN_RES_BATCH + (room < 0 ? -room : 0);
            if (want > SN_RES_LOOK) want = SN_RES_LOOK;
            // THE RESERVE BY TERRITORY: IN through each territory's own, FORTRESSES WHERE THEY ARE NEEDED (room in them
            // for SN_RES_AHEAD units a production building - a minute of full steam, a unit about every 30 s each -,
            // SN_RES_BATCH at least). Until 2026-11-27 beside the way before it, the Fortresses in no particular order
            // and the soldiers nearest each, on its land only (the player's game of 2026-11-22: P3's 14 Fortresses all
            // on its home island, the soldiers nearest them on the island beside it - 70 stood boarding a transport
            // nobody sent: the game turns a load across the water into a wait for a transport)
            int ahead = SN_RES_AHEAD * g_pr[idx].buildings;
            if (ahead < SN_RES_BATCH) ahead = SN_RES_BATCH;
            sn_res_view(idx, s, n, tc, tcs, fn, want, ahead);
            sn_res_in(idx, z, n, fn, want, room, claim, now);
            sn_res_build(idx, n, rally, now);
        }
    }
    // DEMOLITION: each territory's enemy wall piece or gate nearest its place, and who is at one already
    static ee_unit *demo[PR_T];
    static int dn[PR_T];
    for (int r = 0; r < n; r++) { demo[r] = NULL; dn[r] = 0; }
    {
        static int dd[PR_T];
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_player *o = unit_get_owner(it.u);
            if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(it.u) || !unit_on_map(it.u) ||
                !(is_wall(unit_type_get_id(it.td)) || unit_type_get_class_id(it.td) == CLS_GATE) || !seen_by(it.u, pl)) continue;
            ivec2 q = unit_get_tile(it.u);
            unsigned r = ter_near(q.x, q.y);
            if (r >= (unsigned)n || s->t[r].role == TVR_NONE || s->t[r].ebld || fn[r] > 0) continue;
            int d = ivec2_dist2(q, rally[r]);
            if (!demo[r] || d < dd[r]) { demo[r] = it.u; dd[r] = d; }
        }
        for (int i = 0; i < nn; i++) {   // at a piece already
            ee_goal *g = unit_get_goal(z->m[i].u);
            ee_unit *tg = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
            ee_unit_type *td = tg ? unit_get_type_data(tg) : NULL;
            if (td && z->m[i].ter >= 0 && z->m[i].ter < n && (is_wall(unit_type_get_id(td)) || unit_type_get_class_id(td) == CLS_GATE)) dn[z->m[i].ter]++;
        }
    }
    // ORDERS
    static uint8_t *rammed; static int rammed_cap;   // RAMS AT THE TOWERS: the rams it gave a building
    if (!SN_SCRATCH(rammed, nn)) return;
    memset(rammed, 0, (size_t)nn);
    static short nram[PR_T];
    memset(nram, 0, (size_t)n * sizeof *nram);
    for (int i = 0; RAM_TOWERS(idx) && i < nn; i++) if (z->m[i].pool == SNP_SIEGE && z->m[i].ter >= 0 && z->m[i].ter < n && sn_is_ram(z->m[i].u)) nram[z->m[i].ter]++;
    for (int r = 0; RAM_TOWERS(idx) && r < n && player_ai_toggle(pl, SM_AIT_ATTACK); r++) {
        if (nram[r] < 1 || g_ter.t[r].water) continue;
        struct sn_push *pu = NULL;
        for (int k = 0; k < SN_PUSHES; k++) if (z->push[k].on && z->push[k].from == r) pu = &z->push[k];
        if (pu && pu->breach) continue;   // A BREACH: its rams at the wall's piece with the other siege (below)
        sn_rams(pl, idx, z, nn, r, pu != NULL, pu && pu->into == wter ? wu : NULL, rammed, now);
    }
    for (int k = 0; k < SN_PUSHES; k++) z->push[k].aa_go = 0;   // WITH THE PUSH'S SKY: none sent with it yet this look
    static short ag_in[SN_AG_MAX], ag_no[SN_AG_MAX], ag_k[PR_T]; static ivec2 ag_at[SN_AG_MAX];   // THE ANTI-AIR'S GROUPS: the called; a territory's units numbered
    int nag = sn_ag_calls(idx, z, n, ag_in, ag_at, ag_no, now);
    memset(ag_k, 0, (size_t)n * sizeof *ag_k);
    dt_look(pl, idx, z, nn, s, fn, fx, fy, n, now);   // DEFEND TOGETHER
    static struct { short r; uint8_t hold; int i; } *fm;   // A STANDING FORMATION: the idle at rest on their patch (hold: THE HOLD IN FORMATION's, r the territory held)
    int nf = 0;
    static struct { short r, cur; uint8_t fight, urgent, away; ivec2 d; int n; long sx, sy; uint32_t oldest; uint32_t ids[SN_GROUP_MAX]; int mi[SN_GROUP_MAX]; } grp[SN_GROUPS];
    int ngrp = 0;
    for (int i = 0; i < nn; i++) {
        struct sn_unit *m = &z->m[i];
        if (m->scout || m->ter < 0 || m->ter >= n || rammed[i]) continue;
        if (!cl_may(m->u, CLP_ROUTINE, CLW_STATION)) { m->wait_t = 0; continue; }   // ORDERS BY PRIORITY (claims.c): another's for now
        // THE RESERVE: on its way into a fortress - as long as its load order lasts, not only SN_RES_AGAIN (a walk
        // longer than that was called back to its station on the way)
        if ((m->stash_t && now >= m->stash_t && now - m->stash_t < SN_RES_AGAIN) || (m->stash_t && bk_walking_into(m->u))) continue;
        int r = m->ter, reach = SN_NEAR, fight = 1;
        ivec2 d = rally[r], p = unit_get_tile(m->u);
        // THE WATCH (territories.c: a neighbour's soldiers at peace who stay on its ground): its station's soldiers stand
        // between them and its own place, a third of the way back from their middle - in their way, ready, not on them
        if (!fn[r] && wn[r] && s->t[r].watch > 0) { ivec2 w = iv2(wx[r] / wn[r], wy[r] / wn[r]); d = iv2(w.x + (d.x - w.x) / 3, w.y + (d.y - w.y) / 3); }
        struct sn_push *pu = NULL;
        for (int k = 0; k < SN_PUSHES; k++) if (z->push[k].on && z->push[k].from == r) pu = &z->push[k];
        if (m->pool == SNP_AA && pu && pu->aa_go < pu->aa_want) {   // WITH THE PUSH'S SKY: with its main body (its point while it holds back)
            pu->aa_go++;
            d = pu->wc_t ? pu->wc_at : pu->mmid;
            if (ivec2_dist2(p, d) <= 4 * 4) { m->wait_t = 0; continue; }
            int moved = m->order_t && ivec2_dist2(m->to, d) > 6 * 6;
            if (!m->order_t || (moved && now - m->order_t >= 10000) || (now - m->order_t > SN_REORDER && sn_idle(z, m, now))) { sn_order(z, m, i, d, 1, now); z->aa_sent++; }
            continue;
        }
        if (m->pool == SNP_AA && AA_WHEELS(idx)) {   // THE ANTI-AIR'S GROUPS
            int c = 0, k = ag_k[r]++;
            while (c < nag && ag_in[c] != i) c++;
            if (sn_ag_go(z, m, c < nag ? ag_at[c] : d, c < nag ? ag_no[c] : k, c < nag, now)) { g_sn_ago[idx]++; g_sn_agc[idx] += c < nag; }
            continue;
        }
        if (m->pool == SNP_AA) {   // ANTI-AIR: at its station's place, whatever goes on
            if (ivec2_dist2(p, d) > SN_NEAR * SN_NEAR && (!m->order_t || (now - m->order_t > SN_REORDER && sn_idle(z, m, now)))) sn_order(z, m, i, d, PUSH_AA(idx), now);   // (WITH THE PUSH'S SKY: attack-moving)
            continue;
        }
        if (!pu && demo[r] && (m->pool == SNP_MAIN || (m->pool == SNP_SIEGE && ac[r] >= SN_SIEGE_ESCORT))) {   // DEMOLITION (the siege with soldiers of its there: THE SIEGE'S ESCORT)
            ee_goal *cg = unit_get_goal(m->u);
            ee_unit *tg = cg && goal_is_attack(cg) ? goal_get_target(cg) : NULL;
            ee_unit_type *td = tg ? unit_get_type_data(tg) : NULL;
            if (td && unit_alive(tg) && (is_wall(unit_type_get_id(td)) || unit_type_get_class_id(td) == CLS_GATE)) { m->wait_t = 0; continue; }   // at it
            if (dn[r] < SN_DEMO && ar_idle(m->u)) {
                if (sn_attack_piece(pl, m->u, demo[r])) { m->order_t = now ? now : 1; m->to = unit_get_tile(demo[r]); m->wait_t = 0; dn[r]++; z->orders++; z->demos++; continue; }
            }
        }
        if (g_dt[idx].on && !pu && (m->pool == SNP_MAIN || m->pool == SNP_SIEGE) && area_id(p, 2) == g_dt[idx].land) {   // DEFEND TOGETHER: held back
            ivec2 at = g_dt[idx].at;
            m->wait_t = 0;
            if (ivec2_dist2(p, at) <= 4 * 4) continue;   // there: it fights what comes
            if (!m->order_t || ivec2_dist2(m->to, at) > 2 * 2 || (now - m->order_t > 8000 && !goal_near(m->u, (float)at.x + 0.5f, (float)at.y + 0.5f, 3.0f))) { sn_order(z, m, i, at, 0, now); g_dt[idx].moved++; }
            continue;
        }
        {   // COAST BATTERIES: THE POST - its siege at rest stands its ground there; leaving it, its stance back
            ivec2 cp;
            if (m->pool == SNP_SIEGE && !m->scout && !pu && !(fn[r] > 0 && s->t[r].role != TVR_NONE) && sn_coast_at(idx, r, &cp)) {
                if (ivec2_dist2(p, cp) <= 3 * 3) {
                    m->wait_t = 0;
                    if (!m->post) { m->post = 1; m->stance0 = (int8_t)unit_stance(m->u); unit_set_stance(m->u, 1); g_snc[idx].posted++; }
                    continue;
                }
                if (!m->order_t || ivec2_dist2(m->to, cp) > 3 * 3 || (now - m->order_t > SN_REORDER && sn_idle(z, m, now))) sn_order(z, m, i, cp, 0, now);
                m->wait_t = 0;
                continue;
            }
            if (m->post) { m->post = 0; if (m->stance0 >= 0) unit_set_stance(m->u, m->stance0); m->stance0 = -1; }
        }
        if (!pu && !(fn[r] > 0 && s->t[r].role != TVR_NONE) && (m->pool == SNP_MAIN || m->pool == SNP_SIEGE)) {   // A STANDING FORMATION: at rest
            struct sn_fc *fc = sn_fc_at(idx, r);
            sn_fc_spot(idx, fc, d, !anc[r], ac[r] + acs[r], now);
            d = fc->spot;
            if (ivec2_dist2(p, d) <= SN_FORM_IN * SN_FORM_IN) {   // there: the formation's (below)
                m->wait_t = 0;
                if (ar_idle(m->u) && list_room(fm, nf + 1)) { fm[nf].r = (short)r; fm[nf].hold = 0; fm[nf++].i = i; }
                continue;
            }
        }
        // THE HOLD IN FORMATION (the player 2026-12-07, his game at minute 154: P3's push from territory 40 had cleared 41,
        // "its 700 unit push waits for a tower but blocks citezens from reaching it. they are suposed to stand a formation
        // and not all cram toward sthe same point for this exact rerason, this was alredy fixed!"): A STANDING FORMATION
        // was for soldiers at rest - a push holding THE CLEARED GROUND sent all of its soldiers to its point, attack-move
        // in groups of up to SN_GROUP_MAX each laid out round that one point, those not within 5 tiles sent again - and
        // that point is where build.c lays the claim's tower (sn_holding). Now its soldiers stand as a station's at rest:
        // one formation, laid out whenever soldiers have joined or one stands well off it - on the point itself (the
        // player, shown a first try that put it on open ground away from the claim: "you can place the formation over the
        // construction site, its lose enough that citezens can pass and soilders will move out of the way once citezens
        // reach the site"), facing on from the territory the push came from.
        int held = 0;
        if (pu && pu->hold_t && !pu->across && m->pool == SNP_MAIN && pu->into >= 0 && pu->into < n) {
            struct sn_fc *fc = sn_fc_at(idx, pu->into);
            int rr = 2 + (int)sqrtf((float)(pu->mn > 0 ? pu->mn : 1));
            fc->spot_t = now ? now : 1; fc->at = fc->spot = pu->at; fc->box = fc->want = rr > 12 ? 12 : rr;   // the box: as A STANDING FORMATION's (off the block: well off it)
            held = 1; d = pu->at; reach = SN_FORM_IN;
            if (ivec2_dist2(p, d) <= SN_FORM_IN * SN_FORM_IN) {
                m->wait_t = 0;
                if (ar_idle(m->u) && list_room(fm, nf + 1)) { fm[nf].r = pu->into; fm[nf].hold = 1; fm[nf++].i = i; }
                continue;
            }
        }
        if (m->pool == SNP_SIEGE && (pu ? pu->mnear >= SN_SIEGE_ESCORT && (ivec2_dist2(pu->mmid, p) <= SN_SIEGE_NEAR * SN_SIEGE_NEAR || sn_escorted(pl, p)) :
                                     fn[r] > 0 && s->t[r].role != TVR_NONE && ac[r] >= SN_SIEGE_ESCORT)) {   // SIEGE AT THE GATES
            ee_goal *cg = unit_get_goal(m->u);
            ee_unit *tg = cg && goal_is_attack(cg) ? goal_get_target(cg) : NULL;
            if (tg && unit_alive(tg) && unit_type_get_class_id(unit_get_type_data(tg)) == CLS_GATE) { m->wait_t = 0; continue; }   // at one
            ee_unit *gate = sn_gate_near(pl, p, SN_GATE_R);
            if (gate && (!m->order_t || now - m->order_t >= 3000)) {   // as a player's right-click: an attack goal made on a gate here crashed the game (its walls-family piece lookup, 0x6311A8, has none for a gate)
                sn_attack_msg(pl, (uint32_t)unit_get_serial(m->u), gate);
                m->order_t = now ? now : 1; m->to = unit_get_tile(gate); m->wait_t = 0; z->orders++; z->gates++;
                continue;
            }
        }
        if (m->run_t && !(pu && wu && pu->into == wter && now - m->run_t < SN_RIDE_END)) { m->run_t = 0; cl_end(m->u, CLW_STATION); }
        if (m->run_t) {   // THE RIDE
            ee_goal *cg = unit_get_goal(m->u);
            m->wait_t = 0;
            cl_take(m->u, CLP_SURVIVE, CLW_STATION, 15000);
            if (ivec2_dist2(p, wat) <= SN_WONDER_AT * SN_WONDER_AT) {
                if (!(cg && goal_is_attack(cg) && goal_get_target(cg) == wu) && sn_attack_piece(pl, m->u, wu)) { m->order_t = now ? now : 1; m->to = wat; z->orders++; }
            } else if (!pu->ride_go && m->run_t == pu->ride_t) {   // mustering
                if (!m->order_t && ivec2_dist2(p, pu->ride_at) > 5 * 5) sn_quar_order(z, m, i, pu->ride_at, now);
            } else if (!m->order_t || ar_idle(m->u) || (cg && goal_is_attack(cg))) sn_quar_order(z, m, i, wat, now);
            continue;
        }
        if (pu && wu && !pu->breach && !pu->rg_t && !pu->wc_t && pu->into == (int)ter_near(wat.x, wat.y) && ivec2_dist2(p, wat) <= SN_WONDER_AT * SN_WONDER_AT && area_id(p, 2) == area_id(wat, 2)) {   // AT THE WONDER
            ee_goal *cg = unit_get_goal(m->u);
            ee_unit *tg = cg && goal_is_attack(cg) ? goal_get_target(cg) : NULL;
            if (tg == wu || (tg && unit_alive(tg) && !class_is_building(unit_type_get_class_id(unit_get_type_data(tg))))) { m->wait_t = 0; continue; }
            if ((!m->order_t || now - m->order_t >= 3000) && sn_attack_piece(pl, m->u, wu)) { m->order_t = now ? now : 1; m->to = wat; m->wait_t = 0; z->orders++; continue; }
        }
        if (pu && pu->across && area_id(p, 2) != pu->to_land) {   // ACROSS: not over yet - at its station till the ferry takes it
            if (ivec2_dist2(p, d) <= SN_NEAR * SN_NEAR || (m->order_t && ivec2_dist2(m->to, d) <= 36 && now - m->order_t < SN_REORDER)) { m->wait_t = 0; continue; }
            sn_order(z, m, i, d, 1, now); m->wait_t = 0; continue;
        }
        if (pu && pu->across && pu->left * 4 > pu->left + pu->over) {   // ACROSS: over, three quarters of them not yet - the beach held
            d = pu->beach;
            if (ivec2_dist2(p, d) <= 6 * 6 || (m->order_t && ivec2_dist2(m->to, d) <= 36 && now - m->order_t < SN_REORDER)) { m->wait_t = 0; continue; }
            sn_order(z, m, i, d, 1, now); m->wait_t = 0; continue;
        }
        if (pu && pu->wc_t) { d = pu->wc_at; reach = m->pool == SNP_SIEGE ? 4 : SN_RG_AT; fight = 0; }   // HOLD AND CALL: all walk to its point
        else if (pu && pu->breach) {   // A BREACH: the siege (everybody when it has none there) at the piece, the rest by it
            ee_unit *piece = sn_wall_at(pl, pu->wall);
            if (piece && ((m->pool == SNP_SIEGE && pu->esc) || !acs[r])) {   // THE SIEGE'S ESCORT: its soldiers by the wall
                if ((!m->order_t || (now - m->order_t >= 3000 && sn_idle(z, m, now))) && sn_attack_piece(pl, m->u, piece)) { m->order_t = now ? now : 1; m->to = pu->wall; z->orders++; }
                continue;
            }
            // HANDS AT THE WALL (the player 2026-12-06: "more agressive about puning holes into walls and gates"): with
            // siege along its soldiers stood by the wall and waited for it - up to SN_BREACH_HANDS of those by the piece
            // hit it too
            if (piece && m->pool == SNP_MAIN) {
                ee_goal *cg = unit_get_goal(m->u);
                if (cg && goal_is_attack(cg) && goal_get_target(cg) == piece) { m->wait_t = 0; continue; }   // at it
                if (pu->hands < SN_BREACH_HANDS && ivec2_dist2(p, unit_get_tile(piece)) <= SN_HANDS_NEAR * SN_HANDS_NEAR && sn_attack_piece(pl, m->u, piece)) {
                    m->order_t = now ? now : 1; m->to = pu->wall; m->wait_t = 0; pu->hands++; z->orders++;
                    continue;
                }
            }
            d = pu->wall; reach = 6;
            if (m->pool == SNP_SIEGE) { d = pu->mmid; reach = 4; }   // ... else with them
        } else
        if (pu && pu->rg_t) { d = pu->mmid; reach = m->pool == SNP_SIEGE ? 4 : SN_RG_AT; }   // REGROUP: all at the body's middle
        else if (held) { }   // THE HOLD IN FORMATION: on the way to it
        else if (pu) { d = m->pool == SNP_SIEGE ? pu->mmid : pu->at; reach = m->pool == SNP_SIEGE ? 4 : 5; }   // THE SIEGE'S ESCORT: in a push the siege goes where its soldiers are, never ahead to the building
        else if (fn[r] > 0 && s->t[r].role != TVR_NONE && (m->pool != SNP_SIEGE || ac[r] >= SN_SIEGE_ESCORT)) { d = iv2(fx[r] / fn[r], fy[r] / fn[r]); reach = 5; }   // enemies there: the siege only with soldiers of its there
        else if (m->pool == SNP_SIEGE && !(fn[r] > 0 && s->t[r].role != TVR_NONE)) fight = 0;
        if (ivec2_dist2(p, d) <= reach * reach) { m->wait_t = 0; continue; }
        int moved = m->order_t && ivec2_dist2(m->to, d) > 6 * 6;   // its place has moved: the enemy, the push's next building
        if (!(!m->order_t || (moved && now - m->order_t >= 10000) || (now - m->order_t > SN_REORDER && sn_idle(z, m, now)))) continue;
        // AS A GROUP: with the others that stand in its territory and go to the same place
        int cur = (int)ter_near(p.x, p.y), urgent = pu || (fn[r] > 0 && s->t[r].role != TVR_NONE), k = 0;
        int away = PUSH_TOGETHER(idx) && urgent && (pu ? ivec2_dist2(p, pu->mmid) > SN_JOIN_FAR * SN_JOIN_FAR : cur != r);   // NOT IN PARCELS
        if (away) urgent = 0;
        while (k < ngrp && (grp[k].r != r || grp[k].cur != cur || grp[k].fight != fight || grp[k].away != away)) k++;
        if (k == ngrp) {
            if (ngrp == SN_GROUPS) { sn_order(z, m, i, d, fight, now); m->wait_t = 0; continue; }
            grp[k].r = (short)r; grp[k].cur = (short)cur; grp[k].fight = (uint8_t)fight; grp[k].away = (uint8_t)away; grp[k].urgent = 0; grp[k].d = d; grp[k].n = 0; grp[k].sx = grp[k].sy = 0; grp[k].oldest = now; ngrp++;
        }
        if (grp[k].n == SN_GROUP_MAX) { sn_order(z, m, i, d, fight, now); m->wait_t = 0; continue; }
        if (!m->wait_t) m->wait_t = now ? now : 1;
        if (m->wait_t < grp[k].oldest) grp[k].oldest = m->wait_t;
        grp[k].urgent |= (uint8_t)urgent;
        grp[k].ids[grp[k].n] = (uint32_t)unit_get_serial(m->u); grp[k].mi[grp[k].n++] = i;
        grp[k].sx += p.x; grp[k].sy += p.y;
    }
    for (int k = 0; k < ngrp; k++) {
        if (grp[k].n < SN_GROUP && !grp[k].urgent && now - grp[k].oldest < SN_GROUP_WAIT) continue;   // they wait for more
        if (grp[k].away && grp[k].n < SN_FIGHT_GROUP && now - grp[k].oldest < SN_FIGHT_WAIT) { z->held++; continue; }   // NOT IN PARCELS
        ivec2 from = iv2((int)(grp[k].sx / grp[k].n), (int)(grp[k].sy / grp[k].n));
        if (grp[k].n == 1) { struct sn_unit *m = &z->m[grp[k].mi[0]]; sn_order(z, m, 0, grp[k].d, grp[k].fight, now); m->wait_t = 0; continue; }
        sn_group_move(pl, grp[k].ids, grp[k].n, from, grp[k].d, grp[k].fight);
        z->orders++; z->groups++; z->grouped += (unsigned)grp[k].n;
        for (int j = 0; j < grp[k].n; j++) { struct sn_unit *m = &z->m[grp[k].mi[j]]; m->order_t = now ? now : 1; m->to = grp[k].d; m->wait_t = 0; }
    }
    for (int a = 0; a < nf; a++) {   // A STANDING FORMATION: each territory's idle at rest, laid out again when due
        if (fm[a].r < 0) continue;
        int r = fm[a].r, hold = fm[a].hold, cnt = 0, off = 0;
        struct sn_fc *fc = sn_fc_at(idx, r);
        static uint32_t *ids;
        static int *mi;
        if (!list_room(ids, nf) || !list_room(mi, nf)) break;
        int tight = 3 + 2 * fc->box;   // off the block: farther than this from the patch
        for (int b = a; b < nf; b++) {
            if (fm[b].r != r || fm[b].hold != hold) continue;
            struct sn_unit *m = &z->m[fm[b].i];
            ids[cnt] = (uint32_t)unit_get_serial(m->u); mi[cnt++] = fm[b].i;
            off |= ivec2_dist2(unit_get_tile(m->u), fc->spot) > tight * tight;
            fm[b].r = -1;
        }
        if (cnt < fc->form_n) fc->form_n = cnt;   // some left or fell: the rest stands
        if (!(cnt > fc->form_n || off) || (fc->form_t && now >= fc->form_t && now - fc->form_t < SN_FORM_AGAIN)) continue;
        ivec2 from = rally[r];   // facing: the enemy's way (THE NEED'S PLACE, the last look's), else out from the point
        if (z->need_on) from = iv2(2 * fc->spot.x - z->need_at.x, 2 * fc->spot.y - z->need_at.y);
        if (hold) {   // THE HOLD IN FORMATION: facing on from where the push came
            for (int k = 0; k < SN_PUSHES; k++)
                if (z->push[k].on && z->push[k].hold_t && z->push[k].into == r && z->push[k].from >= 0 && z->push[k].from < n && !ivec2_eq(rally[z->push[k].from], fc->spot)) from = rally[z->push[k].from];
            if (g_log) log_locked("# stations: P%u at %.1f min: the hold of territory %d stands in formation - %d soldiers round %d,%d, its claim's point\n",
                                  idx, now / 60000.0, r, cnt, fc->spot.x, fc->spot.y);
        }
        if (cnt == 1) sn_order(z, &z->m[mi[0]], 0, fc->spot, 1, now);
        else {
            sn_group_move(pl, ids, cnt, from, fc->spot, 1);
            z->orders++;
            for (int k = 0; k < cnt; k++) { struct sn_unit *m = &z->m[mi[k]]; m->order_t = now ? now : 1; m->to = fc->spot; }
        }
        fc->form_t = now ? now : 1; fc->form_n = cnt; z->formed++;
    }
    z->need_on = 0;   // THE NEED'S PLACE
    for (int k = 0; k < SN_PUSHES && !z->need_on; k++) if (z->push[k].on) { z->need_at = z->push[k].at; z->need_on = 1; }
    if (!z->need_on) {
        int b = -1, big = -1, bd = 0;
        for (int r = 0; r < n; r++) {
            if (fn[r] > 0 && s->t[r].role != TVR_NONE && (b < 0 || fn[r] > fn[b])) b = r;
            if (tc[r] > 0 && (big < 0 || tc[r] > tc[big])) big = r;
        }
        if (b >= 0) { z->need_at = iv2(fx[b] / fn[b], fy[b] / fn[b]); z->need_on = 1; }
        for (int e = 0; b < 0 && big >= 0 && e < neb; e++) {
            int d = ivec2_dist2(eb[e].p, rally[big]);
            if (!z->need_on || d < bd) { z->need_at = eb[e].p; z->need_on = 1; bd = d; }
        }
    }
    if (g_log && (!z->log_t || now - z->log_t >= 60000)) {
        z->log_t = now ? now : 1;
        char buf[400] = "";
        int o = 0, pushing = 0;
        for (int r = 0; r < n && o < 330; r++)
            if (tc[r] || ac[r]) o += snprintf(buf + o, sizeof buf - (size_t)o, " %d:%d/%d%s", r, ac[r], tc[r], fn[r] && s->t[r].role != TVR_NONE ? "!" : "");
        for (int k = 0; k < SN_PUSHES; k++) pushing += z->push[k].on;
        int rh = 0, rf = 0;   // THE RESERVE: soldiers inside its Fortresses
        for (int k = 0; k < g_bk[idx].nf; k++)   // (none destroyed since bunker.c's last bk_refresh)
            if ((BK_SHARED(idx) ? !g_bk[idx].shelter[k] : g_bk[idx].store[k] == 2) && bk_fo_ok(idx, k)) {
                rh += BK_SHARED(idx) ? bk_held_kind(g_bk[idx].f[k], 0) : bk_held(g_bk[idx].f[k]); rf++;
            }
        log_locked("# stations: P%u at %.1f min: the main force %d, siege %d, anti-air %d, scouts %d (%d of them with the ferry; territories never stood in: %d, due a look again: %d) | pushes on %d, so far %u started, %u won, %u lost, %u joined by another territory (%u beside its target), %u groups held back for more, %u regroups, %u set to guard | "
                   "the reserve %d soldiers in %d fortresses (so far %u in, %u out), room spare %d beyond the training's %d, %d more fortresses wanted | "
                   "so far %u changes of station, %u orders (%u to groups, %u soldiers in them, %u formations laid at rest), %u scouts back, %u scouts' goals inside their territory, %u set at enemy walls, %u siege at enemy gates, %u orders taken for dead | territory:stationed/share (! enemy soldiers there):%s\n",
                   idx, now / 60000.0, np[SNP_MAIN], np[SNP_SIEGE], np[SNP_AA], scouts, nfsc, unseen, z->due, pushing, z->pushes, z->won, z->lost, z->joins, z->nbjoins, z->held, z->regroups, z->guarded, rh, rf, z->res_in, z->res_out, z->res_room, z->res_claim, g_bk_more[idx],
                   z->moved, z->orders, z->groups, z->grouped, z->formed, z->scouted, z->looks, z->demos, z->gates, z->stale, buf);
        log_locked("# stations: P%u at %.1f min: the bar to push %.2f%s - room %.0f%%, its army x%.2f and against the strongest enemy army known x%.2f in %d min, pushes held back by it %.1f min since its last push started (so far %u held)\n",
                   idx, now / 60000.0, (double)z->bar, PUSH_BUILDUP(idx) ? "" : " (not used: v_push_buildup=0)", 100.0 * z->bu_room, (double)z->bu_grow, (double)z->bu_bal, z->bu_n - 1,
                   z->bu_wait / 60000.0, z->bu_holds);   // BUILD-UP
        log_locked("# stations: P%u at %.1f min: losing pushes held back for more so far %u (%u soldiers called), %u went on, %u over all the same%s\n",
                   idx, now / 60000.0, z->wc_holds, z->wc_called, z->wc_on, z->wc_vain, PUSH_WAIT_CALL(idx) ? "" : " (off: v_push_wait_call=0)");   // HOLD AND CALL
        if (AA_WHEELS(idx) && np[SNP_AA]) {   // THE ANTI-AIR'S GROUPS
            static ivec2 *ap;
            int na = 0, places = 0, close = 0, moving = 0;
            for (int i = 0; i < nn; i++) if (z->m[i].pool == SNP_AA && !z->m[i].scout) { list_add(ap, na, unit_get_tile(z->m[i].u)); moving += !ar_idle(z->m[i].u); }
            for (int i = 0; i < na; i++) {
                int one = 1, near_ = 0;
                for (int j = 0; j < na; j++) if (j != i) { int dd = ivec2_dist2(ap[i], ap[j]); near_ |= dd < 3 * 3; one &= j > i || dd > 15 * 15; }
                close += near_; places += one;
            }
            char st[240] = "";
            int so = 0;
            for (int r = 0; r < n && so < 200; r++) {
                int h = 0;
                for (int i = 0; i < nn; i++) h += z->m[i].pool == SNP_AA && !z->m[i].scout && z->m[i].ter == r;
                if (h || z->agw[r]) so += snprintf(st + so, sizeof st - (size_t)so, " %d@%d,%d:%d/%d", r, rally[r].x, rally[r].y, h, z->agw[r]);
            }
            log_locked("# anti-air groups: P%u at %.1f min: %d units in %d places, %d under way, %d with another within 3 tiles; %d called now to %d places; so far %u orders, %u of them calls; stations (there / wanted)%s\n",
                       idx, now / 60000.0, na, places, moving, close, nag, g_aa_rd[idx].n, g_sn_ago[idx], g_sn_agc[idx], st);
        }
        {   // WITH THE PUSH'S SKY
            int want = 0, with = 0, by = 0;
            for (int k = 0; k < SN_PUSHES; k++) {
                const struct sn_push *pk = &z->push[k];
                if (!pk->on) continue;
                want += pk->aa_want; with += pk->aa_go;
                for (int i = 0; i < z->n; i++)
                    by += z->m[i].pool == SNP_AA && z->m[i].ter == pk->from && unit_on_map(z->m[i].u) && ivec2_dist2(unit_get_tile(z->m[i].u), pk->mmid) <= SN_BODY_R * SN_BODY_R;
            }
            log_locked("# stations: P%u at %.1f min: anti-air with its pushes %d of %d wanted, %d by their main bodies, %d given to territories gathering or pushing; enemy aircraft seen (fighters' worth) near its towns %.1f, anywhere %.1f; "
                       "so far %u orders, its pushes' soldiers killed %u (by aircraft %u), all its soldiers killed by aircraft %u%s\n",
                       idx, now / 60000.0, with, want, by, z->aa_fr, (double)g_aas[idx].w_near, (double)g_aas[idx].w_all, z->aa_sent, z->pk_lost, z->pk_air, z->air_lost, PUSH_AA(idx) ? "" : " (off: v_push_aa=0)");
        }
        if (g_sn_np[idx].o) log_locked("# stations: P%u at %.1f min: no push from%s\n", idx, now / 60000.0, g_sn_np[idx].s);
        log_locked("# stations: P%u at %.1f min: rest spots so far: %u with room for all, %u closer packed, %u with none (the station's point itself)\n",
                   idx, now / 60000.0, g_sn_rest[idx][0], g_sn_rest[idx][1], g_sn_rest[idx][2]);
        if (g_bk[idx].nall || g_bk[idx].nf || g_sns[idx].ordered) { sn_res_view(idx, s, n, tc, tcs, fn, 0, 0); sn_res_log(idx, z, n, now); }   // THE LOADS, THE RESERVE BY TERRITORY
    }
}
// WITH THE PUSH'S SKY's measure: a unit killed (diplo.c hook_kill_stat, n 3) - one of its soldiers? in a push? by an
// aircraft (the unit that last hit it)? Counted for the log only.
internal void sn_death(ee_unit *dead) {
    ee_player *o = dead && g_log ? unit_get_owner(dead) : NULL;
    int v = o ? player_get_index(o) : 0;
    if (v <= 0 || v > PLAYERS_MAX) return;
    struct sn_st *z = &g_sn[v];
    for (int i = 0; i < z->n; i++) {
        if (z->m[i].u != dead) continue;
        ee_unit *e = unit_get_attacker(dead);
        ee_unit_type *et = e ? unit_get_type_data(e) : NULL;
        int c = et ? unit_type_get_class_id(et) : -1, by_air = c == CLS_AIRPLANE || c == CLS_HELICOPTER, in_push = 0;
        for (int k = 0; k < SN_PUSHES && !z->m[i].scout; k++) in_push |= z->push[k].on && !z->push[k].across && z->push[k].from == z->m[i].ter;
        z->air_lost += (unsigned)by_air;
        if (in_push) { z->pk_lost++; z->pk_air += (unsigned)by_air; }
        return;
    }
}
// holy.c THE WONDER: the push at the Wonder for its prophets - 0 none, 1 on, its body at *body, 2 they go now: its ride off
// within SN_PRO_RIDE or the body within SN_PRO_NEAR of the Wonder
#define SN_PRO_RIDE 120000
#define SN_PRO_NEAR 30
internal int sn_wonder_push(unsigned idx, uint32_t now, ivec2 *body) {
    struct sn_st *z = &g_sn[pslot(idx)];
    for (int k = 0; k < SN_PUSHES; k++) {
        struct sn_push *p = &z->push[k];
        if (!p->on || !z->wout || p->into != z->wout - 1) continue;
        *body = p->mmid;
        int near_ = ivec2_dist2(p->mmid, g_ter.t[p->into].c) <= SN_PRO_NEAR * SN_PRO_NEAR;
        return (p->ride_go && now - p->ride_go < SN_PRO_RIDE) || near_ ? 2 : 1;
    }
    return 0;
}
// stage.c stage_committed: u goes all out at a Wonder (THE COUNTDOWN)
internal int sn_all_out(ee_player *pl, ee_unit *u) {
    struct sn_st *z = &g_sn[pslot(player_get_index(pl))];
    if (!z->wout || !z->n) return 0;
    struct sn_unit key = { .id = unit_get_serial(u) };
    struct sn_unit *m = sim_bsearch(&key, z->m, (size_t)z->n, sizeof *z->m, sn_cmp);
    for (int k = 0; m && !m->scout && k < SN_PUSHES; k++) if (z->push[k].on && z->push[k].into == z->wout - 1 && z->push[k].from == m->ter) return 1;
    return 0;
}
// what u is doing for the stations (returns.c THE GOLD AND IRON): 0 none of theirs, 1 at a station, 2 in a push, 3 a scout
internal int sn_situation(ee_unit *u) {
    ee_player *o = u ? unit_get_owner(u) : NULL;
    int v = o ? player_get_index(o) : 0;
    if (v <= 0 || v > PLAYERS_MAX) return 0;
    struct sn_st *z = &g_sn[v];
    for (int i = 0; i < z->n; i++) {
        if (z->m[i].u != u) continue;
        if (z->m[i].scout) return 3;
        for (int k = 0; k < SN_PUSHES; k++) if (z->push[k].on && !z->push[k].across && z->push[k].from == z->m[i].ter) return 2;
        return 1;
    }
    return 0;
}
// DEFEND TOGETHER for tactics.c: u, on land, is held back at *at - the tiles it may go from there, 0 it is not
internal int dt_held(unsigned idx, ee_unit *u, unsigned land, ivec2 *at) {
    idx = pslot(idx);
    struct sn_st *z = &g_sn[idx];
    if (!g_dt[idx].on || g_dt[idx].land != land || !z->n) return 0;
    struct sn_unit key = { .id = unit_get_serial(u) };
    struct sn_unit *m = sim_bsearch(&key, z->m, (size_t)z->n, sizeof *z->m, sn_cmp);
    if (!m || m->scout || m->pool == SNP_AA) return 0;
    for (int k = 0; k < SN_PUSHES; k++) if (z->push[k].on && z->push[k].from == m->ter) return 0;
    *at = g_dt[idx].at;
    return DT_LEASH;
}
internal void stations_install(const char *autotest_ini) {
    if (autotest_ini) g_v_defend = ini_int("autotest", "v_defend", -1, autotest_ini);   // DEFEND TOGETHER
    if (autotest_ini) g_v_siege_mem = ini_int("autotest", "v_siege_mem", -1, autotest_ini);
    if (autotest_ini) g_v_sn_bu = ini_int("autotest", "v_push_buildup", -1, autotest_ini);   // BUILD-UP
    if (autotest_ini) g_v_sn_whole = ini_int("autotest", "v_push_territory", -1, autotest_ini);   // THE WHOLE TERRITORY
    if (autotest_ini) g_v_sn_wc = ini_int("autotest", "v_push_wait_call", -1, autotest_ini);   // HOLD AND CALL
    if (autotest_ini) g_v_sn_aa = ini_int("autotest", "v_push_aa", -1, autotest_ini);   // WITH THE PUSH'S SKY
    if (autotest_ini) g_v_sn_rams = ini_int("autotest", "v_ram_towers", -1, autotest_ini);   // RAMS AT THE TOWERS
    if (autotest_ini) g_v_sn_tog = ini_int("autotest", "v_push_together", -1, autotest_ini);   // TOGETHER
    if (autotest_ini) g_v_sn_body = ini_int("autotest", "v_siege_body", -1, autotest_ini);   // WITH THE MAIN BODY
    if (autotest_ini) g_v_sn_rg = ini_int("autotest", "v_push_regroup", -1, autotest_ini);   // REGROUP
    if (autotest_ini) g_v_sn_guard = ini_int("autotest", "v_guard_stance", -1, autotest_ini);   // ON GUARD
    if (autotest_ini) g_v_sn_nbj = ini_int("autotest", "v_push_neighbours", -1, autotest_ini);   // THE NEIGHBOURS JOIN
    if (autotest_ini) g_v_cl = ini_int("autotest", "v_claims", -1, autotest_ini);   // claims.c ORDERS BY PRIORITY
    if (autotest_ini) g_v_fight_first = ini_int("autotest", "v_fight_first", -1, autotest_ini);   // claims.c A FIGHT FIRST
}
internal void stations_new_game(void) { memset(g_dt, 0, sizeof g_dt); memset(g_sn_aids, 0, sizeof g_sn_aids); memset(g_sn_aided, 0, sizeof g_sn_aided); memset(g_sns, 0, sizeof g_sns); memset(g_sn_rt, 0, sizeof g_sn_rt); memset(g_snc, 0, sizeof g_snc); memset(g_snw, 0, sizeof g_snw); memset(g_sn, 0, sizeof g_sn); memset(g_sn_seen, 0, sizeof g_sn_seen); memset(g_sn_look, 0, sizeof g_sn_look); memset(g_sn_dark_t, 0, sizeof g_sn_dark_t); memset(g_sn_sx, 0, sizeof g_sn_sx); memset(g_sn_rest, 0, sizeof g_sn_rest); }
