// THE AIR FORCE ([autotest] v_air_strike; AS_ON, on since 2026-11-04 - below). The player, 2026-11-04, on breaking through a
// held position: "if I have to go through I bombard it, airplanes are preferred if the AA is weak"; then: "we need take
// full control of aircraft training and deployment too, the ai trickles them in which is very inefficient ... a proper
// bombing run can take care of [AA], you notice I have 4 airfields side by side with bombers, so pairs of 4 arrive
// together, 4 bombers easily take out an AA gun and overwhelm defenses". The game's own AI flies its planes one by one
// in its air attack subgroups (EECPASGAir, a script state machine) at the commander's target. Every AS_EVERY per AI
// with the mod's force (armies.c), from the bombers' epochs:
// - HELD: every bomber (family bomber, class airplane; not the atomic ones) is the mod's from its first tick - held
//   the game's way (player hold_unit, as armies.c holds its soldiers; unheld, the game's air subgroup took 3-5 of 6
//   back to its patrols within 5 s, air_strike.eeai), none of the game's groups gets it.
// - TRAINED: while a position needs the wing (seen within AF_STRONG_MS), every AF_TRAIN_EVERY the wing wanted -
//   AF_WING (8), or what the last position needed if more, at most AF_WING_MAX - less the bombers it has and those
//   asked for and not out yet - is trained (a standing wing with every request for the whole shortfall again: one
//   AI asked for 33 Gothas in 34 minutes and had 9 - 6600 gold and iron in its airports' queues while its army was
//   refused for gold and iron hundreds of times a minute; head-to-head from WWI soldiers -31, razed -25), the newest bomber the player can (the request as the siege controller's, through the
//   budget), with an Airport queued while there are fewer than one per AF_PER_AIRPORT of the wing (up to
//   AF_AIRPORTS; AF_AIRPORT_TRIES queued without one more there, none until there is - queued every minute, the build
//   manager dropped them): the planes take off from all of them at once. The Airport at the force's home - its staging point
//   towards the front - when that is AF_FORWARD tiles or more from the base (the player: "a human player moves its
//   airfields forward to reach deeper into enemy territory, the home airfields become empty backup ... the ai's
//   airplanes are all stuck at home since the ai never extends their reach"), else where the build manager picks.
// - THE SHOOTERS first (the player, 2026-11-04, on his artillery that shelled the force from beyond its sight: "planes
//   are a great counter here"): where a land unit hit the AI's units from AF_SHOOT_D tiles or more (intel.c
//   reveal_attackers), spots within AF_SHOOT_JOIN joined, for AF_SHOOT_MS after its last hit - the one hit from most
//   often is the position, its long-range units (artillery, siege, AF_SHOOT_D+ range) known there and the first
//   targets after the anti-air; a spot with nothing left to hit is dropped. A field gun (intel.c sh_gun: the
//   ballista is the Middle Ages' group killer at range 6, the player) counts from AF_GUN_D. The spots are kept in every age and with
//   the air force off (the skirmishers, skirmish.c, go at them too - the player: "also consider the ages before
//   airplanes, most of the units exist in an earlier version": trebuchets and cannons hold a valley the same way).
// - THE WING: else the position - the breach's focus while the force stands off (g_ar_breach), else its push's target
//   while out, else for AF_STRONG_MS the target its last attack time found too strong (armies.c a->strong: "if I have
//   to go through I bombard it" - the bombs before the push; air_strike.eeai: the force waited at a position with two
//   AA guns, no push, no strike) -; the anti-air near it (AA buildings and land AA units seen or remembered within AS_AA_R) and what
//   holds it (defences with a ground attack, attack.c defence_stats, then artillery or siege seen within AS_R, the
//   nearest first). How many go, where and when: THE VALUE WING below (until 2026-11-27 also by count, its switch
//   off: a flight of AF_FLIGHT per anti-air and one more for the defences, launched when that many were ready). The
//   bombers ready - idle (no goal: landed and rearmed) with AF_READY_PCT of their hit points - go by the game's own
//   air order (0x442AD8: a plane in its airport takes it; the mod's unit_goal refuses a unit off the map). A bomber of the wing whose target still
//   stands is left alone while it has any goal and for AS_AGAIN after its order: a plane changes its goals by itself on
//   a run (the attack, moves to take off and back to its airport) - an order every 5 s cut the runs short; idle again
//   it goes again. A target down: its bombers back to the ready. A target not down AF_RUN_MS after the launch, or
//   off the map (garrisoned), is given up: the bomber back to the ready (one wing at a time - on the save "choke
//   wolf" the first wing of 4 went at 158 min and none after, 12 bombers held to 210: a target that never went down). What holds it, the soldiers seen there last (what the
//   force's judgement counts: with the bombs only on the buildings it judged the position too strong all the same,
//   air_strike.eeai). BOMB, THEN GO: a wing's targets all down, the force judges its push again at once (armies.c
//   g_ar_push_now), not at its next attack time.
// - THE LONE RUNS of 2026-11-21 ([ai_base] bomber_harass: while the wing gathered, the bombers ready in pairs at
//   targets with no anti-air it knew of near them or on the way) are gone since 2026-11-27 with their switch. Measured
//   then (tests/scenarios/air_rich.eeai, head-to-head, 20 games): within the noise and all on the wrong side, 2.5
//   bombers an AI flew them in an hour and 0.8 of those were lost - the AIs' anti-air leaves next to nothing
//   undefended; looser rules before lost 45-65% of the bombers sent. THE SMALL RUNS below took their place the same
//   day (damage weighed instead of "no anti-air"); what they looked at the anti-air with (ah_aa, ah_looked, ah_free,
//   ah_port, ah_watch) is the small runs' still.
// THE DOCTRINE (no switches since 2026-11-27: [ai_base] bomber_doctrine and its parts bomber_survive, bomber_come_home,
// bomber_value_wing, bomber_claim were its measurement's, on since 2026-11-21 - the player: "is there ever a reason to
// disable ... settings that just keep infirior behavior alive in the code taht nobody should use?"; the wing by count
// and the lone runs they stood beside went with them). The player, 2026-11-21, after the lone
// runs above: "undefended doesn't mean fully undefended here, just not enough to bring the bomber down on its own", "a
// damaged bomber isn't a loss at all as long as it can return", "the wings are meant to overwhelm in numbers so that
// even a few lost bombers still turn a net positive"; on counter-fire: "killing mortars and artillery behind lines is a
// good use for bombers, but it should be a deliberate task, not stolen from other running tasks".
// - THE PICTURE (every AS_EVERY, dct_scan): what of the enemy can hit its bombers by the game's own numbers (stats.c: a
//   shot of the unit's attack at the bomber type held most, by the hit table and armour, over its reload, x AD_HIT - the
//   share of it that lands, measured), with its reach (range, AD_PAD, a mover's AD_CHASE_S of its speed): the guns seen
//   (buildings remembered), with honest_vision the moving ones seen within AD_MEM_MOB where seen (their reach grown by
//   their drift, their fire fading), one of an enemy's strongest guns by each of its towns not looked at within
//   AH_LOOKED (and at a run's target), the strongest known where a bomber on a run was lost; an enemy's fighters (seen,
//   remembered, AD_FIGHTERS assumed with an Airport or carrier) as a cover AH_FIGHTER_R round its buildings - each a
//   fight of AD_FIGHT_S at most, its ammunition first. A way's damage: each gun's fire for the time the way is in its
//   reach at the bomber's speed, the fighters' for the time in their cover, all of it on the one bomber (as guns aim).
// - THE SMALL RUNS (bomber_survive; in place of the lone runs' no-anti-air rule): 1 to AD_FLIGHT from one Airport, as
//   many as the target's hit points take, the soundest first, at the target worth most for the way (buildings, working
//   citizens, counter-fire's shooters) whose damage there, over it and home x AD_MARGIN, with AD_RESERVE of a bomber's
//   hit points left, is below the weakest one's hit points now.
// - THE WAY HOME (bomber_come_home, dct_home, every second): above.
// - THE VALUE WING (bomber_value_wing): the positions - the force's, AD_PUSH_W more, and the
//   enemy's buildings by AD_CELL cell, the AD_CANDS best within reach - weighed for each number of the bombers ready: the worth
//   they destroy (prices; an AA gun one bomber more; a target they can't destroy AD_PARTIAL of the damage) less the
//   bombers expected lost (each gun firing as long as any of them is in its reach, so numbers share its fire; x
//   AD_MARGIN, one lost a hit point total); launched at once where the gain is highest, no more than AD_LOSS_MAX of them
//   expected lost, and the rest fly the small runs. Trained for: the fewest that would gain at the force's position.
// - NO THEFT (bomber_claim): a bomber on any task of the air force is claimed (claims.c CLW_BOMBERS at CLP_TASK) and
//   counter-fire takes no bombers as soldiers; it asks the air force about its shooters instead (af_request): AD_CF_W
//   their price as targets of the small runs for AD_CF_MS.
// "# bombers:" a minute (every player): the bombers lost by where (on the wing, a run, called
// home, otherwise in the air, in an Airport), the sorties (out of an Airport and back), back with damage, the damage
// taken and expected, repaired, the targets of its bombers destroyed (anti-air, buildings, units, worth), the guns'
// fire expected on bombers in the air each second against the hit points they lost (by what it knew), counter-fire's
// requests and the runs at them.
// MEASURED 2026-11-21, head-to-head, 4 AIs from World War I (start_epoch 9), 60 min, the air_rich money (3000 of each at
// 10, 25, 40 min), seeds 1-10 mirrored, 20 games a map, B with the doctrine (B - A, se):
//   Continental 101 map_size 1: alive +0.17 (0.10), soldiers +20.0 (7.7), kills +46.8 (30.1), losses -8.2 (13.8), razed
//   +11.8 (9.2), workers +22.1 (14.1); per AI B / A: bombers trained 16.9 / 16.6, lost 13.0 / 11.4 (+1.6, 1.7), back with
//   damage 3.3 / 1.2, anti-air destroyed by its bombers 0.90 / 0.05, buildings 1.68 / 0.10, worth 886 / 212 (+674, 159),
//   idle share of the bomber-minutes held 0.69 / 0.83 (-0.13, 0.05).
//   Large Islands 101 map_size 1: alive +0.00, soldiers +12.7 (4.8), kills +7.9 (8.0), losses +0.3 (8.5), razed +2.8
//   (3.0), workers -1.2 (2.1); bombers lost 10.0 / 11.7 (-1.7, 1.8), anti-air destroyed 0.68 / 0.00, buildings 1.70 /
//   0.75, worth 730 / 202 (+528, 94), idle share 0.62 / 0.79 (-0.18, 0.04); counter-fire's shooters destroyed 1.45 an AI.
//   One part out (Continental, seeds 1-5 mirrored, 10 games, A the whole): without the small runs the idle share +0.20
//   (0.06), the games within the noise; without the value wing anti-air destroyed -0.80 (0.36), buildings -0.9 (0.6);
//   without the claim and without the way home within the noise (the way home: above). ON: the player's doctrine, the
//   bombers busier and destroying more, the games no worse.
// The planes come back to their airports by themselves (the air traffic control). "# air force:" lines; a summary a
// minute (autotest) - with the bomber-minutes held and idle (no goal at the look), the bombers lost, the lone runs.
// First measured (2026-11-04, off then): tests/scenarios/air_strike.eeai (a WWI position of the idle human with two 88mm AA guns; P2 with
// three airports and twelve Gothas): the force found the position too strong, the wing of 12-13 went at 3.3-3.8 min,
// two flights of 4 took out both AA guns, the rest the towers; single runs of the scene go different ways at every
// step. Head-to-head from World War I (late.eeai, start_epoch 9, 75 min, 24 mirrored games, 4 AIs) with - without: a
// standing wing first (8 trained whatever the need, every request the whole shortfall again) alive -0.21 (se 0.08),
// soldiers -31.5 (7.3), kills -49.3 (17.4), razed -25.1 (6.7), workers -34.1 (12.3) - airports queued every minute,
// up to 33 bombers asked for and 9 out, the army refused for gold and iron; trained only for a position, the asked
// counted: soldiers -3.5 (9.7), kills -1.0 (19.8), losses +6.8 (9.9), razed -3.8 (7.2) - one AI of 48 flew a wing (2
// waves): the test AIs can't pay for bombers (200 gold, 200 iron), their metal is short already. Not measured yet: a
// rich late game. The plane's reach: THE BOMBER'S REACH below (2026-11-27).
// THE SHOOTERS (2026-11-04), the save "choke wolf" 153 -> 210 min (3 timings, P3 the variant), with - without: razed
// 86, 108, 93 / 56, 24, 80 (the last run ended at 180), units killed 459, 592, 582 / 462, 295, 491, units lost in
// gold + iron the same (44-45k / 28-50k); 1-3 wings, every one at the shooters' spot; the bombers came one at a time
// (the gold stock ~200: the soldiers take the rest). Head-to-head from WWI (Continental, 4 AIs, 36 mirrored games) with -
// without: alive +0.00 (0.10), soldiers -4.5 (8.4), kills -5.1 (18.7), losses -10.5 (9.2), razed -2.9 (6.9) - 49 wings
// flown in the first 12 (the AIs shell each other too). ON (2026-11-04): the gain where the player's kind of position
// holds the way, nothing lost elsewhere, and the player's call ("we need take full control of aircraft").

#ifndef AS_ON
#define AS_ON 1
#endif
#define AS_EVERY 5000
#define AS_R 14
#define AS_AA_R 14
#define AS_TARGETS 32
#define AS_BOMBERS 256
#define AS_AGAIN 20000
// THE AIR FORCE'S SIZE (airguard.c, [ai_base] air_force_share): the bombers its share keeps, the room its Airports
// leave them beside its fighters, the Airports it wants for all its aircraft - 0 with the share off (the wing's count
// below alone)
internal int g_afs_bombers[PLAYER_SLOTS], g_afs_room[PLAYER_SLOTS], g_afs_ports[PLAYER_SLOTS];
#define AF_FLIGHT 4
#define AF_WING 8
#define AF_WING_MAX 24
#define AF_PER_AIRPORT 4
#define AF_AIRPORTS 6
#define AF_READY_PCT 60
#define AF_TRAIN_EVERY 20000
#define AF_STRONG_MS 300000
#define AF_AIRPORT_TRIES 3
#define AF_FORWARD 15
#define AF_SHOOT_D 7
#define AF_GUN_D 5
#define AF_SHOOT_JOIN 5
#define AF_SHOOT_MS 180000
#define AF_SHOOTS 16
#define AF_RUN_MS 180000

#define AH_FLIGHT 2
#define AH_MARGIN 6
#define AH_AA_MIN 10
#define AH_FIGHTER_R 20
#define AH_MEM 300000
#define AH_RUN_MS 150000
#define AH_AA 256
#define AH_FLAK 16
#define AH_FLAK_R 12
#define AH_LOOKED 60000
#define AH_LOOK_R 12
#define AH_WAY_STEP 8
#define AH_STRAY 6
#define AH_CELL 8
#define AH_CELLS (600 / AH_CELL + 1)

internal int g_v_air_strike = -1;
// THE ATOMIC BOMBERS (atomic.c; ON since 2026-12-14, the player's call): the air force's too - none of the game's groups gets one (af_takes), and a target of
// theirs whose anti-air keeps them out is a position the value wing weighs (THE DOOR: dct_wing, AT_DOOR_W its worth
// there - what stands behind the guns is worth an atomic bomber's price and more)
#ifndef AT_ON
#define AT_ON 1
#endif
#define AT_DOOR_MS 30000
#define AT_DOOR_W 2.0f
internal int g_v_atomic = -1;
// THE MASS (atomic_mass.c; [autotest] v_atomic_mass): many atomic bombers in together at what stands behind guns -
// off until it is measured or the player's call
#ifndef ATM_ON
#define ATM_ON 0
#endif
internal int g_v_atomic_mass = -1;
#define AT_MASS(idx) PV(idx, g_v_atomic_mass, ATM_ON)
// THE FLEET (atomic_mass.c; [autotest] v_atomic_fleet: 1 the AIs whose plan plays the air ATF_AIR_F or more, 2 every
// one - a test's): a strike saved for and flown for what it ends, not for its targets' prices - off until measured
#ifndef ATF_ON
#define ATF_ON 0
#endif
internal int g_v_atomic_fleet = -1;
// THE BOMB GUARD (airguard.c; [autotest] v_bomb_guard): its fighters against an enemy's atomic bombers - on, MEASURED there
#ifndef AGB_ON
#define AGB_ON 1
#endif
internal int g_v_bomb_guard = -1;
#define BOMB_GUARD(idx) PV(idx, g_v_bomb_guard, AGB_ON)
internal struct { ivec2 at; uint32_t t; } g_at_door[PLAYER_SLOTS];
// THE WINGMEN (wingmen.c): a wing's escort - pure fighters over its position just behind its first bomber, at the
// enemy's aircraft there. g_wm_keep: the air fighters the guard keeps at home (airguard.c)
#ifndef WM_ON
#define WM_ON 1   // on since 2026-12-14, the player's call (wingmen.c MEASURED)
#endif
#define WM_GAIN 1.1f   // a wing takes them where its worth with them is this x the worth without (or that is none)
internal int g_v_wingmen = -1, g_wm_keep[PLAYER_SLOTS];
#define WINGMEN(idx) PV(idx, g_v_wingmen, WM_ON)
struct wm_fit; struct dct_st; struct as_st;
internal void wm_ready(ee_player *pl, unsigned idx, struct dct_st *d, uint32_t now);
internal int wm_fit_at(unsigned idx, struct dct_st *d, ivec2 pos, struct wm_fit **out);
internal int wm_pending(ee_player *pl, unsigned idx, struct dct_st *d, ivec2 *at, float *wt, int *push, int *nd, struct wm_fit **out);
internal float wm_reckon(struct dct_st *d, const struct wm_fit *f, int nd, int n, float *tk, const float *tin, float *esc);
internal int wm_begin(ee_player *pl, unsigned idx, struct dct_st *d, const struct wm_fit *f, ivec2 pos, float wt, int push, int nd, int must, ivec2 from, int in_port, uint32_t now);
internal void wm_launched(unsigned idx, uint32_t now);
internal void wm_cancel(ee_player *pl, unsigned idx, uint32_t now, const char *why);
internal float wm_esc(unsigned idx);
internal void wm_tick(ee_player *pl, unsigned idx, struct as_st *s, uint32_t now);
internal void wm_line(unsigned idx, char *b, size_t n);
internal void wingmen_new_game(void);
// counterfire.c's requests: shooters that shell its units from beyond their reach - a strike asked of the air force (THE
// SMALL RUNS weigh them as any target, at AD_CF_W their worth: the player, 2026-11-21: "killing mortars and artillery
// behind lines is a good use for bombers, but it should be a deliberate task, not stolen from other running tasks")
#define AD_CF_MS 30000
#define AD_CF_W 2.0f
internal struct as_st {
    uint32_t t, log_t, train_t, airport_t, wait_log;
    struct { int id, tgt; uint32_t t, t0; uint8_t har, back; ivec2 at, tat, from; int home;   // the bombers held, their targets (serials; 0 none), when ordered, when launched at it, on a lone run, where last seen flying, the lone run's target, start, Airport (serial) and whether it was called back
             short ttype; uint8_t out, home2, landed, nohome, cf; int hp0, hp_last, hp_sec; float pred, here_prev, here_k[5]; } held[AS_BOMBERS]; int nh;   // THE DOCTRINE's books: its target's type; out on a sortie (in the air since it last stood in an Airport), called home, in an Airport at the last look, told it can't make it home; its hit points when it went out and at the last look, the damage expected on the sortie
    unsigned lost_wing, lost_home, lost_air, lost_ground, sorties, dmg_back, called_home, doomed_on;   // bombers lost on the wing, called home, in the air otherwise, in an Airport; sorties flown, back with damage, called home, gone on (no way home)
    unsigned down_aa, down_bld, down_unit, down_val, ev_launch;
    unsigned cf_asked, cf_runs, cf_sent, cf_down, cf_val;           // counter-fire's requests (shooters asked about), the runs at them, bombers sent, shooters destroyed and their worth
    struct { ee_unit *u; int id; uint32_t t; } cf[16]; int cf_i;    // the shooters counter-fire asked the air force to strike, when     // targets of its bombers destroyed - anti-air, buildings, units - and their worth; wings launched by their worth
    float obs_by[7], obs_nopred, obs_raw;   // the fire taken by its last attacker's kind (fighter, building in the picture, not, land unit in it, not, other, none); taken where none was expected; expected before THE GUNS' FIRE AS TAKEN
    float dmg_taken, dmg_pred, repaired, obs_taken, obs_pred, obs_k[5]; float best_ev; int down_ids[64], down_i;   // damage taken on sorties and expected, hit points repaired in the Airports; the best worth of a wing at the last look; targets counted down
    ivec2 wing_pos; int wing_push; uint32_t home_t, ev_log;           // the value wing's position, whether it is the force's; the come-home look, the wing's wait line
    struct { ivec2 at; uint32_t t; } flak[AH_FLAK]; int flak_i;     // where bombers on lone runs were lost (and their targets), when
    unsigned held_looks, idle_looks, lost, lost_har;                // bombers held at each look and those of them with no goal; bombers lost, on a lone run
    unsigned har_runs, har_sent, har_down, har_none, har_back;                // lone runs flown, bombers sent on them, their targets down when they came back, looks with bombers free and nothing undefended, bombers called back
    int needed; uint32_t need_t;                                    // the last position's wing, when
    int asked, ap_seen, ap_tries; uint32_t asked_t;                                   // bombers asked for and not out yet; airports (and building) at the last queue, queued since without more
    unsigned waves, sent, trained, airports, waits, gave_up;        // waves launched, bombers sent, trained, airports queued, launches waited for more, targets given up
    int wing_out;                                                   // a wing launched whose targets aren't all down yet
    unsigned far_tg, far_looks, far_wing; ivec2 far_at, far_push; uint32_t far_t, far_push_t;   // THE BOMBER'S REACH: targets passed over as beyond it, looks with a flight free and only such, the wing's positions beyond it; the last of them (the worth most), when; the force's position beyond it, when
    struct { ivec2 at; uint32_t t; int hits; } sh[AF_SHOOTS];       // the shooters' spots (intel.c reveal_attackers): where, the last hit, hits seen
} g_as[PLAYER_SLOTS];
// the bombers to train, the newest first (epochs as the tech tree counts them: current_epoch + 1)
internal const struct { enum ut_name type; int epoch; } k_af_types[] = {
    { UT_A_BOMBER_13_B_122_WYVERN, 13 }, { UT_A_BOMBER_12_STEALTH_B_2, 12 }, { UT_A_BOMBER_11_B_17, 11 },
    { UT_A_BOMBER_11_HEINKEL_111, 11 }, { UT_A_BOMBER_10_GOTHA, 10 } };
internal short g_as_types[64]; internal int g_as_nt = -1;   // the bomber types in the data (once a game)

internal void as_types(void) {
    if (g_as_nt >= 0) return;
    g_as_nt = 0;
    for (int t = 0; t < G_TYPES_N && g_as_nt < 64; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || unit_type_get_id(td) != t) continue;
        if (unit_type_get_family(td) == KIND_BOMBER && unit_type_get_class_id(td) == CLS_AIRPLANE) g_as_types[g_as_nt++] = (short)t;
    }
    if (g_log) {
        fprintf(g_log, "# air force: bomber types");
        for (int k = 0; k < g_as_nt; k++) fprintf(g_log, " %d", g_as_types[k]);
        fprintf(g_log, "\n");
    }
}
// the game's air order (attack.c's unit_goal refuses a plane in its airport): 1 given; the goal freed if not
internal int as_order(ee_unit *u, ee_goal *goal) {
    if (!goal) return 0;
    if (attack_subgroup_air_give_goal(NULL, u, goal, 0, 0x1F40)) return 1;   // its `this` is not read (0x442AD8)
    OBJ_DELETE(goal);
    return 0;
}
// a bomber of a player whose air force is on: the game's groups don't get it (armies.c armies_refuses_offer) nor
// order it (landing.c hook_asg_air_give_goal) - held, the game's air subgroup it was in still ordered it about
// (air_strike.eeai: none of 11 held bombers ever idle)
internal int afs_owns_fighters(unsigned idx);   // airguard.c THE AIR FORCE'S SIZE
internal int af_takes(ee_unit *u) {
    ee_player *pl = u ? unit_get_owner(u) : NULL;
    ee_unit_type *td = pl ? unit_get_type_data(u) : NULL;
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    // ... and with the air force's share on, every fighter of a player the game's computer player doesn't play: the game's
    // air subgroups ordered them still (13-19 orders a game), into the enemy's anti-air buildings - all of an AI's
    // fighters lost within the hour, none on an order of the mod's (airguard.c)
    if (td && unit_type_get_class_id(td) == CLS_AIRPLANE && unit_type_get_family(td) == KIND_AIRCRAFT && !is_vanilla(pl) && !GAME_AI(idx) && afs_owns_fighters(idx)) return 1;
    if (td && unit_type_get_family(td) == KIND_ATOMIC_BOMBER && !PV(idx, g_v_atomic, AT_ON)) return 0;   // atomic.c: its, or nobody's (as before)
    return td && (unit_type_get_family(td) == KIND_BOMBER || unit_type_get_family(td) == KIND_ATOMIC_BOMBER) && unit_type_get_class_id(td) == CLS_AIRPLANE && PV(idx, g_v_air_strike, AS_ON) &&
           (ar_on(pl, idx) || !GAME_AI(idx)) && current_epoch(pl) + 1 >= 10;   // the game's computer player off: the territories' pushes are its positions (below)
}
internal int as_held_at(struct as_st *s, int id) {
    for (int k = 0; k < s->nh; k++) if (s->held[k].id == id) return k;
    return -1;
}
// the finished Airports and those still building
internal int af_airports(void *um, int *building) {
    uint8_t *q = type_list(um, UT(B_AIRPORT));
    int n = 0;
    *building = 0;
    for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && j < 64; j++) {
        ee_unit *b = deque_at(q, f + j);
        if (!b || !unit_alive(b)) continue;
        if (unit_is_built(b)) n++; else (*building)++;
    }
    return n;
}
// TRAINED: the wing wanted, the airports for it
internal float as_reach_held(unsigned idx, struct as_st *s);
internal void af_train(ee_player *pl, unsigned idx, struct as_st *s, int have, uint32_t now) {
    // THE AIRPORTS MOVE UP (build.c): a flight of bombers and the force's position beyond their reach at the last looks
    // (the shooters' spot too: where its force is shelled) - towards where the force meets the enemy next, when
    // stations.c names it: the place the air bases move to
    if (have >= AF_FLIGHT && s->far_push_t && now >= s->far_push_t && now - s->far_push_t < 30000) { g_bd_ap_fwd[idx].at = s->far_push; { ivec2 p; if (!GAME_AI(idx) && sn_need_at(idx, &p)) g_bd_ap_fwd[idx].at = p; } g_bd_ap_fwd[idx].reach = as_reach_held(idx, s); g_bd_ap_fwd[idx].t = now ? now : 1; }
    if (s->train_t && now - s->train_t < AF_TRAIN_EVERY) return;
    s->train_t = now ? now : 1;
    int size = g_afs_bombers[idx], needed = s->need_t && now - s->need_t < AF_STRONG_MS;
    if (!needed && !size) return;   // no position needs it, no air force's share keeps it
    if (s->asked && now - s->asked_t >= AF_STRONG_MS) s->asked = 0;   // asked long ago and none came: the queue is gone
    int want = !needed ? 0 : s->needed > AF_WING ? s->needed : AF_WING;
    if (want > AF_WING_MAX) want = AF_WING_MAX;
    if (size) {   // THE AIR FORCE'S SIZE: its share, as far as its Airports have room beside the fighters
        int sz = size < g_afs_room[idx] ? size : g_afs_room[idx];
        if (sz > want) want = sz;
    }
    if (have + s->asked >= want) return;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!um) return;
    int building, ap = af_airports(um, &building), ap_want = (want + AF_PER_AIRPORT - 1) / AF_PER_AIRPORT, e = current_epoch(pl);
    if (ap_want > AF_AIRPORTS) ap_want = AF_AIRPORTS;
    if (g_afs_ports[idx] > ap_want) ap_want = g_afs_ports[idx];   // THE AIR FORCE'S SIZE: room for all its aircraft
    if (ap + building > s->ap_seen) s->ap_tries = 0;   // one more came of it
    s->ap_seen = ap + building;
    // the game's computer player off (the player 2026-11-15: "the navel port and airports arent build yet"): nobody works
    // the build manager's queue - build.c lays it (g_bd_airport: asked when), no count of tries
    if (!GAME_AI(idx)) { if (ap + building < ap_want && ut_has(UT(B_AIRPORT))) { g_bd_airport[idx] = now ? now : 1; g_bd_airport_n[idx] = ap_want; } }
    else
    if (bm && ap + building < ap_want && ut_has(UT(B_AIRPORT)) && !bq_has(bm, UT(B_AIRPORT)) && e >= 0 && e < 14 &&
        s->ap_tries < AF_AIRPORT_TRIES && (!s->airport_t || now - s->airport_t >= 60000)) {
        s->airport_t = now ? now : 1;
        s->ap_tries++;
        ivec2 h = g_armies[idx].home, base = build_mgr_get_base(bm);
        int fwd = base.x != -10000 && (h.x || h.y) && ivec2_dist2(h, base) >= AF_FORWARD * AF_FORWARD;
        int entry[3] = { UT(B_AIRPORT), fwd ? h.x : 0, fwd ? h.y : 0 };
        build_mgr_queue_add(bm, e, entry);
        s->airports++;
        ar_log(idx, now, "air force: an Airport queued %s%d,%d (%d of %d for a wing of %d, %d building)", fwd ? "forward at " : "by the build manager, the base at ",
               fwd ? h.x : base.x, fwd ? h.y : base.y, ap, ap_want, want, building);
    }
    if (!ap) return;
    for (size_t k = 0; k < sizeof k_af_types / sizeof *k_af_types; k++) {
        if (k_af_types[k].epoch > e + 1 || !ut_has(g_ut[k_af_types[k].type])) continue;
        int n = want - have - s->asked < 4 ? want - have - s->asked : 4;
        int req[4] = { g_ut[k_af_types[k].type], n, 0, 0 };
        unsigned got = 0;
        g_priority_mil = 1;
        hook_train_units(um, req, (uintptr_t)&got);
        g_priority_mil = 0;
        if (got) {
            s->trained += got; s->asked += (int)got; s->asked_t = now ? now : 1;
            ar_log(idx, now, "air force: %u x type %d trained (has %d, a wing of %d, %d airports)", got, req[0], have, want, ap);
            return;
        }
    }
}
// the shooters: what hit its units from afar at intel.c's last scan, joined into spots; the one hit from most often
// (-1 none)
internal int as_shooters(unsigned idx, struct as_st *s, uint32_t now) {
    for (int k = 0; k < g_rev[idx].nsh; k++) {
        if (g_rev[idx].sh[k].bld || g_rev[idx].sh[k].d < (g_rev[idx].sh[k].gun ? AF_GUN_D : AF_SHOOT_D)) continue;
        ivec2 at = g_rev[idx].sh[k].at;
        int j, old = 0;
        for (j = 0; j < AF_SHOOTS; j++) {
            if (s->sh[j].t && now - s->sh[j].t < AF_SHOOT_MS && ivec2_dist2(s->sh[j].at, at) <= AF_SHOOT_JOIN * AF_SHOOT_JOIN) break;
            if (s->sh[j].t < s->sh[old].t) old = j;
        }
        if (j == AF_SHOOTS) { j = old; s->sh[j].at = at; s->sh[j].hits = 0; }
        s->sh[j].hits++; s->sh[j].t = now ? now : 1;
    }
    int shoot = -1;
    for (int j = 0; j < AF_SHOOTS; j++)
        if (s->sh[j].t && now - s->sh[j].t < AF_SHOOT_MS && (shoot < 0 || s->sh[j].hits > s->sh[shoot].hits)) shoot = j;
    return shoot;
}
// THE LONE RUNS: what shoots at aircraft - AA buildings and units, cruisers (navy.c NR_AA), carriers, fighters (the
// carriers' and Art of Conquest's space fighters too: the Space Fighter, the Planetary Fighter), the Space Corvettes
// (their weapon hits the fighters' category 57 x1.25)
internal int ah_aa(ee_unit_type *td) {
    int f = unit_type_get_family(td), c = unit_type_get_class_id(td);
    return f == KIND_AA_BUILDING || f == KIND_LAND_AA || f == KIND_AIRCRAFT_CARRIER || f == KIND_SPACE_CORVETTE ||
           ((c == CLS_AIRPLANE || c == CLS_PLANET_SPACESHIP) && (f == KIND_AIRCRAFT || f == KIND_AIRCRAFT_CARRIER_FIGHTER || f == KIND_SPACE_FIGHTER) && unit_type_get_attack(td) > 0) ||
           ((c == CLS_NAVAL || c == CLS_SUBMERGED_NAVAL) && nv_role(td) == NR_AA);
}
internal float ah_aa_reach(ee_unit_type *td) {   // its reach over the way: its range and AH_MARGIN; a fighter's AH_FIGHTER_R
    if (unit_type_get_class_id(td) == CLS_AIRPLANE || unit_type_get_class_id(td) == CLS_PLANET_SPACESHIP) return (float)AH_FIGHTER_R;
    float r = unit_type_get_range(td) + (float)AH_MARGIN;
    return r < (float)AH_AA_MIN ? (float)AH_AA_MIN : r;
}
// the ground within AH_LOOK_R of at looked at within AH_LOOKED (its middle and 8 points round it): what stands there is
// known; always with honest_vision off (the game's view)
internal int ah_looked(ee_player *pl, ivec2 at) {
    static const signed char k_ring[9][2] = { { 0, 0 }, { 10, 0 }, { 7, 7 }, { 0, 10 }, { -7, 7 }, { -10, 0 }, { -7, -7 }, { 0, -10 }, { 7, -7 } };
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    for (int k = 0; k < 9; k++) {
        int x = at.x + k_ring[k][0] * AH_LOOK_R / 10, y = at.y + k_ring[k][1] * AH_LOOK_R / 10;
        if (x < 0 || y < 0 || x >= size || y >= size) continue;   // off the map: nothing stands there
        if (intel_looked_ago(pl, x, y) > AH_LOOKED) return 0;
    }
    return 1;
}
// THE DOCTRINE's books: a target of its bombers gone while they were on it - counted once (anti-air, buildings, units
// and their worth)
internal void dct_down(struct as_st *s, ee_player *pl, int id, int type) {
    for (int k = 0; k < 64; k++) if (s->down_ids[k] == id) return;
    s->down_ids[s->down_i] = id; s->down_i = (s->down_i + 1) & 63;
    ee_unit_type *td = (unsigned)type < G_TYPES_N ? type_data(type) : NULL;
    if (!td) return;
    int f = unit_type_get_family(td), c = unit_type_get_class_id(td), v = 0;
    if (f == KIND_AA_BUILDING || f == KIND_LAND_AA) s->down_aa++; else if (class_is_building(c)) s->down_bld++; else s->down_unit++;
    for (int r = 2; r < 7; r++) v += unit_cost(pl, type, r);
    s->down_val += (unsigned)(v > 0 ? v : 0);
}
// a held bomber free for a run: not on a lone run any more (one back on the ground ends it), no wing target standing, no
// goal - 1 with AF_READY_PCT of its hit points, 2 with less (THE DOCTRINE's runs weigh its hit points), 0 not free
internal int ah_free(struct as_st *s, int e, ee_unit *u, uint32_t now, int *har_out) {
    ee_goal *g = unit_get_goal(u);
    if (s->held[e].har) {
        if (g && now - s->held[e].t0 < AH_RUN_MS) { (*har_out)++; return 0; }
        ee_unit *t = s->held[e].tgt ? unit_by_id((unsigned)s->held[e].tgt) : NULL;
        if (!unit_same(t, s->held[e].tgt) || !unit_alive(t)) {
            s->har_down++; dct_down(s, unit_get_owner(u), s->held[e].tgt, s->held[e].ttype);
            if (s->held[e].cf) {   // a shooter counter-fire asked for: counted once (the others of its run no more)
                int v = 0;
                for (int r = 2; r < 7; r++) v += unit_cost(unit_get_owner(u), s->held[e].ttype, r);
                s->cf_down++; s->cf_val += (unsigned)(v > 0 ? v : 0);
                for (int j = 0; j < s->nh; j++) if (s->held[j].har && s->held[j].tgt == s->held[e].tgt) s->held[j].cf = 0;
            }
        }
        s->held[e].har = 0; s->held[e].tgt = 0; s->held[e].cf = 0;
        cl_end(u, CLW_BOMBERS);
    }
    if (s->held[e].tgt) {
        ee_unit *t = unit_by_id((unsigned)s->held[e].tgt);
        if (unit_same(t, s->held[e].tgt) && unit_alive(t)) return 0;   // the wing's, its target stands
        if (!unit_same(t, s->held[e].tgt) || !unit_alive(t))
            dct_down(s, unit_get_owner(u), s->held[e].tgt, s->held[e].ttype);
        s->held[e].tgt = 0;
    }
    if (g) return 0;
    return unit_get_hp(u) * 100 >= unit_type_get_hp(unit_get_type_data(u)) * AF_READY_PCT ? 1 : 2;
}
// THE BOMBER'S REACH (the player, 2026-11-27: "the ai dosnt take the planes range into acount when planing a strike with
// them yet right?" - the fighters' sweeps did, airguard.c SW_REACH; for a bomber a long way only made a target worth
// less). A bomber flies its flight time (its player's stats: the improvements and its civilization's bonus are in
// them) at its speed, and one whose time runs out short of its target turns for home with its bombs:
// tests/probes/bomber_reach.eeai, 2026-11-27, a huge map (320 tiles a side) - Gothas of 98 s at 1.08 tiles a second
// (106 tiles) bombed a House 80, 90, 96, 100, 104 and 108 tiles from where they started, each time; at 114 one of the
// two turned 4 tiles short of it. After its bombs its flight time is cleared (the data's "Clear flight time after bomb
// drop"): the way out alone counts. AS_REACH of time x speed, the rest for the take-off and the turn towards the
// target (a bomber turns 20 degrees a second); one in the air has what is left of its time, from where it is. No
// lone run, small run or wing at what is beyond that - counted in the air force's line, the last such place kept
// ([autotest] v_bomber_reach = 0: the variant players as before, for a measurement).
// MEASURED 2026-11-27, head-to-head mirrored, Continental huge from World War I, air_rich.eeai (the AIs can pay for
// bombers), 4 AIs, 60 min, 8 games, an AI an hour with it / as before (Gothas: a reach of 72 to 98 tiles on a map of
// 320): runs 44.1 / 61.9 with 57.6 / 70.6 bombers, their targets down 19.4 / 18.6; the wing's waves 7.1 / 13.6 with
// 20.7 / 31.6 bombers; bombers lost 5.2 / 7.2; buildings razed 16.9 / 11.9 (as before - with it -5.1, se 4.7), soldiers
// +6.6 (5.5), kills and losses level. The wing's position was beyond every Airport's reach at 1873 looks an AI, a
// flight free with only targets beyond it at 469: on a map of that size the Airports have to move up (build.c lays
// them by its towns, the backland first).
#define AS_REACH 0.85f
#define AS_REACH_PAD (AS_R / 2)   // the wing's position: its targets lie round it
internal int g_v_as_reach = -1;
internal int as_flying(ee_unit *u) { return unit_on_map(u) && unit_get_flight_ms(u) > 0; }
internal float as_reach(unsigned idx, ee_unit *u, int whole) {   // tiles from where it starts (whole: a full flight time's, from an Airport)
    ee_unit_stats *st = unit_get_stats(u);
    float sp = unit_speed(u);
    int ms = st ? unit_stats_get_flight_ms(st) : 0;
    if (!PV(idx, g_v_as_reach, 1) || sp <= 0 || ms <= 0) return 1.0e9f;   // (a type without a flight time: no bound)
    if (!whole && as_flying(u) && unit_get_flight_ms(u) < ms) ms = unit_get_flight_ms(u);
    return (float)ms / 1000.0f * sp * AS_REACH;
}
internal void as_far(struct as_st *s, ivec2 at, uint32_t now) { s->far_at = at; s->far_t = now ? now : 1; }
internal void as_far_push(struct as_st *s, ivec2 at, uint32_t now) { as_far(s, at, now); s->far_push = at; s->far_push_t = now ? now : 1; }   // the force's position: THE AIRPORTS MOVE UP for it
internal float as_reach_held(unsigned idx, struct as_st *s) {   // (the line's: a full flight time's of its first bomber)
    for (int k = 0; k < s->nh; k++) {
        ee_unit *u = unit_by_id((unsigned)s->held[k].id);
        if (unit_same(u, s->held[k].id)) return as_reach(idx, u, 1);
    }
    return 0.0f;
}
// a bomber on a lone run that went after something else (the plane picks its next target by itself - they went on
// past theirs into the anti-air: of 30 lost, most 10-30 tiles beyond their target or off the way, by anti-air it had
// seen), whose target is down, or AH_STRAY off the way: called back to its Airport, as a player does (the game's
// EEMReturnToBase, airguard.c THE AIR BASES), once
internal void as_rebase(ee_player *pl, int id, unsigned home) {   // the bomber back to its Airport home, at once (EEMReturnToBase)
    static __attribute__((aligned(8))) uint8_t mem[0x40];
    uint32_t id1 = (uint32_t)id, *sel[3] = { NULL, &id1, &id1 + 1 };
    msg_as_select(pl, sel);
    memset(mem, 0, sizeof mem);
    rebase_msg_make((ee_rebase_msg *)mem, msg_as_begin(pl), home);
    rebase_msg_set_keep((ee_rebase_msg *)mem, 0);   // turns for it at once
    msg_execute((ee_msg *)mem);
    msg_as_end(pl);
}
internal void ah_watch(ee_player *pl, struct as_st *s) {
    for (int k = 0; k < s->nh; k++) {
        if (!s->held[k].har || s->held[k].back || !s->held[k].home) continue;
        ee_unit *u = unit_by_id((unsigned)s->held[k].id);
        if (!unit_same(u, s->held[k].id) || !unit_on_map(u) || unit_get_flight_ms(u) <= 0) continue;
        ee_unit *t = unit_by_id((unsigned)s->held[k].tgt), *at = fl_target_of(u);
        int down = !unit_same(t, s->held[k].tgt) || !unit_alive(t);
        int other = at && at != t, stray = (long)ivec2_seg_dist2(unit_get_tile(u), s->held[k].from, s->held[k].tat) > (long)AH_STRAY * AH_STRAY;
        if (!down && !other && !stray) continue;
        as_rebase(pl, s->held[k].id, (unsigned)s->held[k].home);
        s->held[k].back = 1; s->har_back++;
        ee_unit_type *atd = at ? unit_get_type_data(at) : NULL;
        ar_log(pslot(player_get_index(pl)), game_time(), "air force: a bomber on a lone run called back at %d,%d (%s; its target at %d,%d, its own attack type %d at %d,%d)", unit_get_tile(u).x, unit_get_tile(u).y,
               down ? "its target down" : other ? "it went after something else" : "off the way", s->held[k].tat.x, s->held[k].tat.y, atd ? unit_type_get_id(atd) : -1,
               at ? unit_get_tile(at).x : -1, at ? unit_get_tile(at).y : -1);
    }
}
// ---- THE DOCTRINE -----------------------------------------------------------------------------------------------------
#define AD_THREATS 384
#define AD_MARGIN 1.5f        // the damage expected x this: what isn't seen (guns out of sight, fighters, shots that turn)
#define AD_RESERVE 0.10f      // ... and this share of its hit points left when it lands
#define AD_OVER_S 8.0f        // seconds over the target: the run in, its bombs, the turn away
#define AD_PAD 0.5f           // tiles beyond a gun's range it still hits (the plane's size)
#define AD_HIT 0.35f          // of a gun's shot a reload what lands on a bomber in its range (measured: 2026-11-21, 4 air_rich games,
                              // guns seen with the bombers in their range 58.6k expected at the full rate, 20.0k taken in all)
#define AD_CHASE_S 3.0f       // a gun that moves (land AA, ships) closes in for this long: its speed x this more reach
#define AD_DRIFT 6.0f         // a moving gun remembered: its reach grows by its speed x the time since, at most this
#define AD_MEM_MOB 90000      // ... and its fire fades to none over this long (it has moved on: remembered guns counted in full
                              // expected 5 times the damage the bombers took)
// THE GUNS' FIRE AS TAKEN (the player 2026-12-14: "fix the damage reckoning first"): measured over 40 AIs in 60-minute
// games, its bombers took 9089 where the picture expected 5139 - a gun's fire was shared by all the wing's bombers in
// the air, though a gun stays on one aircraft and only those in its reach are there (6423 shared that way), and a
// quarter came from what it never knew: anti-air it had not seen (1573, most of it land units) and fighters (555,
// reckoned apart). So THE WAY HOME shares a gun's fire by the bombers in its reach, and every gun of the picture is
// reckoned at fire_k: the fire its bombers took (not the fighters') over what the picture expected for them, from
// AD_FIRE_PRIOR of each (1 before any is taken), within AD_FIRE_K_LO .. AD_FIRE_K_HI - the anti-air this enemy has
// unseen counted where it is: on the bombers. Against the old reckoning (air_rich, Continental seed 101, 4 AIs, 10
// mirrored 60-minute games, 20 AIs each): bombers lost 5.7 / 9.6 an AI, sorties 37.6 / 17.7, targets down worth 456 /
// 340, fire taken 7610 / 10954 against 6246 / 5507 expected (the factor 1.32 at the end); the whole game B - A (B the
// old): losses +18 (se 11), kills -19 (se 12).
#define AD_FIRE_PRIOR 3000.0f
#define AD_FIRE_K_LO 0.7f
#define AD_FIRE_K_HI 3.0f
#define AD_FIGHT_S 20.0f      // a fighter at a bomber at most this long (its ammunition first)
#define AD_FIGHTERS 2         // fighters assumed of an enemy with an Airport (or carrier) and none seen
#define AD_FLIGHT 4           // a small run: at most this many from one Airport
#define AD_PUSH_W 1.5f        // the force's position is worth this much more: it opens the push's way
#define AD_CANDS 6            // other positions weighed for the wing: the enemy's buildings by AD_CELL cell, the most worth
#define AD_CELL 16
#define AD_CELLS (600 / AD_CELL + 1)
#define AD_HOME_EVERY 1000
#define AD_MARGIN_HOME 1.2f   // the way home's margin: below the launch's, a bomber breaks off when it fares worse than reckoned
#define AD_VAL_MAX 1500
// WHAT IT KNOWS OF THE ENEMY'S BUILDINGS, USED (the player 2026-12-25: "go ahead with the bombing runs", for the Library of
// Alexandria, which shows all of them). Until then a Library made its bombers do less - zz_air, an hour of World War I,
// one AI of two with a free one: sorties 75 against 113, targets down worth 913 against 1704. Its list of 512 targets was
// full of buildings, with no room for working citizens and counter-fire's shooters; the six places weighed for the wing
// were the richest known, beyond its reach; and an enemy with one Airport was taken to have all its fighters over every
// building of its known: 88641 expected of them in one game, 4914 taken. So:
// - the wing's places are those within its bombers' reach, by their worth less the bombers the way there costs;
// - THE FIGHTERS BY THEIR AIRPORTS: of an enemy whose Airports it knows, those that can be at one place in time - its
//   fighters by the share of its Airports within AD_PORT_R of one of them - over its buildings within AD_PORT_R of one;
// - THE FIGHTERS' FIRE AS TAKEN, as the guns' is: what they did to its bombers over what was expected, from
//   AD_FIGHT_PRIOR of each, within AD_FIGHT_K_LO .. AD_FIGHT_K_HI;
// - THE STRATEGIC WORTH (strat_worth): Airports, production buildings and towns at mines beyond their price.
// MEASURED 2026-12-25 (zz_air 81 -> 141 min, one AI of two with it, both seats, 8 games each; what its bombers destroyed less
// those lost, thousands, "# returns:"): with a free Library +0.5 (se 0.4) before, +3.4 (0.7) with it - buildings down 0.1
// / 12.2, wings 7.8 / 20.5, bombers lost 2.0 / 3.9; without one +0.5 (0.6) / +1.7 (0.8). Without the strategic worth +2.5
// (1.2), without the fire as taken either +1.9 (0.7). The whole game: within the noise.
#define AD_PORT_R 40          // an Airport's fighters are at a bomber in time within this many tiles of it
#define AD_FIGHT_PRIOR 1500.0f
#define AD_FIGHT_K_LO 0.1f
#define AD_FIGHT_K_HI 2.0f
#define AD_BRINGS 400.0f      // the most a bomber's bombs destroy: a place's worth beyond that for each ready is out of their hands
internal struct { float raw, taken; } g_fight_obs[PLAYER_SLOTS];   // the enemies' fighters' fire at its bombers: expected (before the factor), taken (saved: persist.c)
internal int g_ports_known[PLAYER_SLOTS][PLAYER_SLOTS];            // by AI, by enemy: its Airports (carriers) in the picture
#define AD_PARTIAL 0.5f       // a target damaged, not destroyed: this share of the damage's worth
#define AD_LOSS_MAX 0.4f      // a wing expected to lose more than this share of its bombers doesn't go
#define AD_NOAMMO 4           // a bomber type without ammunition: its shots a sortie
internal struct dct_st {
    int tid[AD_THREATS];   // t[k].u's serial (0 none): the picture is up to AS_EVERY old, an address may be reused
    struct dct_threat { ee_unit *u; ivec2 at; float r, dps; short type; uint8_t owner, kind; } t[AD_THREATS]; int n;   // kind 0 seen, 1 remembered, 2 assumed by a town not looked at, 3 where a bomber on a run was lost
    player_set cover[AH_CELLS][AH_CELLS];                            // the fighters' cover: a bit an enemy
    float nf[PLAYER_SLOTS], fsortie[PLAYER_SLOTS], fdps[PLAYER_SLOTS], aadps[PLAYER_SLOTS], aar[PLAYER_SLOTS];        // by enemy: fighters known (or assumed), one fighter's damage at a bomber and a second, its gun assumed where unseen (damage a second, reach)
    uint8_t has_aa[PLAYER_SLOTS], airport[PLAYER_SLOTS];
    short ftype[PLAYER_SLOTS], aatype[PLAYER_SLOTS]; float ftype_v[PLAYER_SLOTS], aatype_v[PLAYER_SLOTS];    // the strongest fighter and gun seen of each enemy, kept over the game
    float fight_k, nall[PLAYER_SLOTS];   // the fighters' fire as taken; each enemy's fighters in all (nf: those at one place in time)
    float fire_k;   // THE GUNS' FIRE AS TAKEN: what the picture's guns are reckoned at, x this
    short ref; float speed, maxhp; int cost, ammo;                  // the bomber type it is for (the most held): speed (tiles a second), hit points, price, shots a sortie
    struct dct_tgt { ee_unit *u; ivec2 at; float v; short type; uint8_t owner, cf; } *tg; int ntg;   // targets known: buildings (not walls), citizens at work
    ivec2 port[16]; void *port_u[16][2]; int port_id[16], nport;     // its Airports (the unit, its physics), serials
    uint8_t logged[G_TYPES_N / 8];
} g_dct[PLAYER_SLOTS];
struct dct_acc { float dmg, tin[PLAYER_SLOTS]; };   // a sortie's damage from the guns, its time in each enemy's fighters' cover
struct as_tg { ee_unit *u; long d; };
// a gun's damage a second at the bomber type btd and its reach - 0 when it cannot hit it (the game's own numbers: stats.c)
internal float dct_dps(ee_unit_type *td, int oi, ee_unit_type *btd, ee_unit_stats *bst, int bi, float *reach) {
    ee_player *op = game_player(oi);
    int t = unit_type_get_id(td);
    ee_unit_stats *ast = op ? st_rec(op, t) : NULL;
    if (reach) *reach = 0;
    if (unit_type_get_attack(td) <= 0) return 0;
    int shot = st_shot_t(td, ast, oi, btd, bst, bi);
    if (shot <= 0) return 0;
    float sp = ast ? unit_stats_get_speed(ast) : 0.0f;
    if (reach) *reach = (ast ? unit_stats_get_range(ast) : unit_type_get_range(td)) + AD_PAD + (unit_type_get_class_id(td) != CLS_AIRPLANE && sp > 0 ? sp * AD_CHASE_S : 0.0f);
    return AD_HIT * (float)shot / st_reload_t(td, ast);
}
internal float dct_fighter(ee_unit_type *td, int oi, ee_unit_type *btd, ee_unit_stats *bst, int bi, float *dps) {   // a fighter's damage at a bomber in one fight
    *dps = dct_dps(td, oi, btd, bst, bi, NULL);
    ee_player *op = game_player(oi);
    ee_unit_stats *ast = op ? st_rec(op, unit_type_get_id(td)) : NULL;
    float most = *dps * AD_FIGHT_S;
    if (unit_type_get_uses_ammo(td) && unit_type_get_ammo(td) > 0) {
        float a = (float)st_shot_t(td, ast, oi, btd, bst, bi) * (float)unit_type_get_ammo(td);
        if (a < most) most = a;
    }
    return most;
}
internal float dct_worth(ee_player *pl, int t) {
    int c = 0;
    for (int r = 2; r < 7; r++) c += unit_cost(pl, t, r);
    return (float)(c < AD_VAL_MAX ? c : AD_VAL_MAX);
}
internal float dct_port_holds(unsigned idx, int oi) {   // an enemy's fighters known by each of its Airports known
    int n = g_ports_known[pslot(idx)][pslot(oi)];
    return g_dct[idx].nall[pslot(oi)] / (float)(n > 0 ? n : 1);
}
// THE STRATEGIC WORTH: what a building is worth to its owner beyond its price: an Airport the fighters it holds (its share of those known),
// a production building half its price more, a town at a mine the metal its miners bring until it stands again
#define SW_MINE 300.0f        // a mine (gold, iron, stone) within 8 tiles of the town, three at most
#define SW_FIGHTER 200.0f
internal float strat_worth(ee_player *pl, unsigned idx, ee_unit *u) {
    int t = unit_type_id(u), oi = unit_owner_index(u);
    if (t == UT(B_AIRPORT)) return 0.5f * dct_worth(pl, t) + SW_FIGHTER * dct_port_holds(idx, oi);
    if (UT_IN(t, UT_B_BARRACKS, UT_B_ARCHERY_RANGE, UT_B_STABLE, UT_B_SIEGE_FACTORY, UT_B_TANK_FACTORY, UT_B_CYBER_FACTORY, UT_B_DOCK, UT_B_NAVY_YARD)) return 0.5f * dct_worth(pl, t);
    if (!UT_IN(t, UT_TOWNS)) return 0;
    ivec2 p = unit_get_tile(u);
    float w = 0;
    for (struct grid_it it = grid_it_box(p.x, p.y, 8, 1); grid_it_next(&it); ) {
        int r = unit_get_resource(it.u);
        if (r >= 4 && r <= 6 && unit_get_amount(it.u) > 0) w += SW_MINE;
    }
    return w < 3 * SW_MINE ? w : 3 * SW_MINE;
}
internal float dct_bombs(struct dct_st *d, ee_player *pl, unsigned idx, ee_unit *u) {   // what one bomber's load does to u
    int shot = st_shot_t(type_data(d->ref), st_rec(pl, d->ref), (int)idx, unit_get_type_data(u), unit_get_stats(u), st_pidx(u));
    return (float)shot * (float)d->ammo;
}
internal void dct_add(struct dct_st *d, ee_unit *u, ivec2 at, float r, float dps, int t, int oi, int kind) {
    if (d->n >= AD_THREATS || dps <= 0 || r <= 0) return;
    struct dct_threat *e = &d->t[d->n++];
    e->u = u; e->at = at; e->r = r; e->dps = dps * (d->fire_k > 0 ? d->fire_k : 1.0f); e->type = (short)t; e->owner = (uint8_t)oi; e->kind = (uint8_t)kind;
    d->tid[e - d->t] = u ? unit_get_serial(u) : 0;   // u is seen now (a live unit) or NULL
}
// THE PICTURE: what of the enemy shoots at its bombers, as far as it knows - every AS_EVERY
internal void dct_scan(ee_player *pl, unsigned idx, struct as_st *s, ee_unit **bomb, int nb, uint32_t now) {
    struct dct_st *d = &g_dct[idx];
    static float dc[PLAYER_SLOTS][G_TYPES_N], dr[PLAYER_SLOTS][G_TYPES_N]; static uint32_t dg[PLAYER_SLOTS][G_TYPES_N], gen;
    static ee_unit **towns, **cit; static struct { ivec2 at; int8_t o; } *bld;
    int ntown = 0, ncit = 0, nbld = 0;
    gen++;
    d->n = d->ntg = d->nport = 0;
    static struct { ivec2 at; int o; } *ap; int nap = 0;   // the enemies' Airports known
    float share[PLAYER_SLOTS] = { 0 };
    int *nport = g_ports_known[idx];
    d->fight_k = (g_fight_obs[idx].taken + AD_FIGHT_PRIOR) / (g_fight_obs[idx].raw + AD_FIGHT_PRIOR);
    d->fight_k = d->fight_k < AD_FIGHT_K_LO ? AD_FIGHT_K_LO : d->fight_k > AD_FIGHT_K_HI ? AD_FIGHT_K_HI : d->fight_k;
    {   // THE GUNS' FIRE AS TAKEN
        d->fire_k = (s->obs_taken - s->obs_by[0] + AD_FIRE_PRIOR) / (s->obs_raw + AD_FIRE_PRIOR);
        d->fire_k = d->fire_k < AD_FIRE_K_LO ? AD_FIRE_K_LO : d->fire_k > AD_FIRE_K_HI ? AD_FIRE_K_HI : d->fire_k;
    }
    // the bomber type: the most held, else the newest it can train
    int best = -1, bn = 0, e = current_epoch(pl);
    for (int i = 0; i < nb; i++) {
        int t = unit_type_id(bomb[i]), n = 0;
        for (int j = 0; j < nb; j++) n += unit_type_id(bomb[j]) == t;
        if (n > bn) { bn = n; best = t; }
    }
    for (size_t k = 0; best < 0 && k < sizeof k_af_types / sizeof *k_af_types; k++)
        if (k_af_types[k].epoch <= e + 1 && ut_has(g_ut[k_af_types[k].type])) best = g_ut[k_af_types[k].type];
    d->ref = (short)best;
    if (best < 0 || (unsigned)best >= G_TYPES_N) { d->ref = -1; return; }
    ee_unit_type *btd = type_data(best);
    ee_unit_stats *bst = st_rec(pl, best);
    d->speed = bst ? unit_stats_get_speed(bst) : 0.0f;
    if (d->speed < 0.2f) d->speed = 1.0f;
    d->maxhp = (float)unit_type_hp_max(btd, bst);
    d->ammo = unit_type_get_uses_ammo(btd) ? (unit_type_get_ammo(btd) > 0 ? unit_type_get_ammo(btd) : 1) : AD_NOAMMO;
    d->cost = 0;
    for (int r = 2; r < 7; r++) d->cost += unit_cost(pl, best, r);
    memset(d->nf, 0, sizeof d->nf); memset(d->has_aa, 0, sizeof d->has_aa); memset(d->airport, 0, sizeof d->airport);
    // what it sees (buildings remembered), and with honest_vision what it saw within AH_MEM where it saw it
    for (int o = 1; o < nplayers(); o++) {
        ee_player *op = player_at(o);
        if (!op || !is_enemy(pl, op)) continue;
        int oi = pslot(player_get_index(op));
        FOR_PLAYER_UNITS(u, op) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !unit_alive(u) || !unit_on_map(u) || !seen_by(u, pl)) continue;
            int c = unit_type_get_class_id(td), t = unit_type_get_id(td);
            if ((unsigned)t >= G_TYPES_N) continue;
            if (dg[oi][t] != gen) { dg[oi][t] = gen; dc[oi][t] = dct_dps(td, oi, btd, bst, (int)idx, &dr[oi][t]); }
            if (dc[oi][t] > 0) {
                d->has_aa[oi] = 1;
                if (!(d->logged[t / 8] >> (t % 8) & 1) && g_log) {   // the model once a type: what the game's numbers make of it
                    d->logged[t / 8] |= (uint8_t)(1 << (t % 8));
                    ar_log(idx, now, "air force: the anti-air of type %d (P%d) - %.0f a second at type %d, reach %.1f (bomber hp %.0f, speed %.2f, %d shots a sortie, price %d)",
                           t, oi, dc[oi][t], best, dr[oi][t], d->maxhp, d->speed, d->ammo, d->cost);
                }
                if (c == CLS_AIRPLANE || c == CLS_PLANET_SPACESHIP) {
                    float fd, fs = dct_fighter(td, oi, btd, bst, (int)idx, &fd);
                    d->nf[oi] += 1.0f;
                    if (fs > d->ftype_v[oi]) { d->ftype_v[oi] = fs; d->ftype[oi] = (short)t; }
                    continue;
                }
                if (dc[oi][t] * dr[oi][t] > d->aatype_v[oi]) { d->aatype_v[oi] = dc[oi][t] * dr[oi][t]; d->aatype[oi] = (short)t; }
                dct_add(d, u, unit_get_tile(u), dr[oi][t], dc[oi][t], t, oi, 0);
                continue;
            }
            if (t == UT(B_AIRPORT) || unit_type_get_family(td) == KIND_AIRCRAFT_CARRIER || c == CLS_SPACE_BUILDING) {
                if (list_room(ap, nap + 1)) { ap[nap].at = unit_get_tile(u); ap[nap++].o = oi; }
                d->airport[oi] = 1;   // it has or can have fighters: they rise at what comes near (airguard.c INTERCEPT)
            }
            if (t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || t == UT(B_SETTLEMENT)) list_add(towns, ntown, u);
            if (class_is_building(c) || unit_type_get_family(td) == KIND_AIRCRAFT_CARRIER) {
                if (list_room(bld, nbld + 1)) { bld[nbld].at = unit_get_tile(u); bld[nbld++].o = (int8_t)oi; }
                if (c == CLS_NAVAL || is_wall(t) || !list_room(d->tg, d->ntg + 1)) continue;
                struct dct_tgt *g = &d->tg[d->ntg++];
                g->u = u; g->at = unit_get_tile(u); g->v = (dct_worth(pl, t) + 100.0f + strat_worth(pl, idx, u)) * wn_air((int)idx, u); g->type = (short)t; g->owner = (uint8_t)oi; g->cf = 0;
            } else if (is_citizen_type(t)) list_add(cit, ncit, u);
        }
    }
    struct intel *in = &g_intel[idx];
    for (int k = 0; g_honest_vision && k < in->n; k++) {
        struct intel_rec *r = &in->r[k];
        ee_unit_type *td = r->kind ? type_data(r->type) : NULL;
        if (!td || in->now - r->t > AH_MEM || r->t == in->last || r->owner <= 0 || r->owner >= PLAYER_SLOTS || (unsigned)r->type >= G_TYPES_N) continue;   // (seen at the last look: above)
        int t = r->type, oi = r->owner;
        if (dg[oi][t] != gen) { dg[oi][t] = gen; dc[oi][t] = dct_dps(td, oi, btd, bst, (int)idx, &dr[oi][t]); }
        if (dc[oi][t] <= 0) continue;
        d->has_aa[oi] = 1;
        if (unit_type_get_class_id(td) == CLS_AIRPLANE || unit_type_get_class_id(td) == CLS_PLANET_SPACESHIP) { d->nf[oi] += 1.0f; continue; }
        if (r->x < 0) continue;
        ee_player *op = game_player(oi);
        ee_unit_stats *ast = op ? st_rec(op, t) : NULL;
        float drift = (ast ? unit_stats_get_speed(ast) : 0.0f) * (float)(in->now - r->t) / 1000.0f;
        if (in->now - r->t < AD_MEM_MOB) dct_add(d, NULL, iv2(r->x, r->y), dr[oi][t] + (drift < AD_DRIFT ? drift : AD_DRIFT), dc[oi][t] * (1.0f - (float)(in->now - r->t) / (float)AD_MEM_MOB), t, oi, 1);
    }
    // each enemy's gun and fighter where it isn't seen: the strongest seen of it, else of anyone, else the first of them
    int gun = UT(B_AA10_GUN_88MM), fig = UT(A_FIGHTER10_SOPWITH_CAMEL_F_1), gun_v = 0, fig_v = 0;
    for (int o = 0; o < PLAYER_SLOTS; o++) {
        if (d->aatype_v[o] > (float)gun_v && d->aatype[o] > 0) { gun_v = (int)d->aatype_v[o]; gun = d->aatype[o]; }
        if (d->ftype_v[o] > (float)fig_v && d->ftype[o] > 0) { fig_v = (int)d->ftype_v[o]; fig = d->ftype[o]; }
    }
    float best_aa = 0;
    for (int o = 0; o < PLAYER_SLOTS; o++) {
        int gt = d->aatype[o] > 0 ? d->aatype[o] : gun, ft = d->ftype[o] > 0 ? d->ftype[o] : fig;
        ee_unit_type *gtd = gt >= 0 ? type_data(gt) : NULL, *ftd = ft >= 0 ? type_data(ft) : NULL;
        d->aadps[o] = gtd ? dct_dps(gtd, o, btd, bst, (int)idx, &d->aar[o]) : 0.0f;
        d->fsortie[o] = ftd ? dct_fighter(ftd, o, btd, bst, (int)idx, &d->fdps[o]) : 0.0f;
        if (d->has_aa[o] && d->aadps[o] > best_aa) best_aa = d->aadps[o];
        if (d->airport[o] && d->nf[o] < (float)AD_FIGHTERS) d->nf[o] = (float)AD_FIGHTERS;
    }
    for (int k = 0; k < ntown; k++) {   // an enemy that has anti-air has it by its towns: assumed there unless looked at lately
        ee_player *o = unit_get_owner(towns[k]);
        int oi = o ? pslot(player_get_index(o)) : 0;
        ivec2 p = unit_get_tile(towns[k]);
        if (oi && d->has_aa[oi] && intel_looked_ago(pl, p.x, p.y) > AH_LOOKED) dct_add(d, NULL, p, d->aar[oi], d->aadps[oi], 0, oi, 2);
    }
    for (int k = 0; k < AH_FLAK; k++)   // where bombers on runs were lost: the strongest gun known there
        if (s->flak[k].t && now - s->flak[k].t < AH_MEM) dct_add(d, NULL, s->flak[k].at, (float)AH_FLAK_R, best_aa > 0 ? best_aa : d->aadps[0], 0, 0, 3);
    for (int o = 0; o < PLAYER_SLOTS; o++) d->aadps[o] *= d->fire_k;   // (dct_add has scaled the guns: the assumed one's fire for the others who read it)
    // the fighters' cover: within AH_FIGHTER_R of a building of an enemy with fighters (or an Airport)
    memset(d->cover, 0, sizeof d->cover);
    // THE FIGHTERS BY THEIR AIRPORTS: how many of them can be at one place in time
    memset(nport, 0, sizeof g_ports_known[idx]);
    for (int k = 0; k < nap; k++) {
        nport[ap[k].o]++;
        for (int j = 0; j < nap; j++) share[ap[k].o] += (float)(ap[j].o == ap[k].o && ivec2_dist2(ap[j].at, ap[k].at) <= AD_PORT_R * AD_PORT_R);
    }
    memcpy(d->nall, d->nf, sizeof d->nall);
    for (int o = 0; o < PLAYER_SLOTS; o++) if (nport[o]) d->nf[o] *= share[o] / (float)(nport[o] * nport[o]);
    for (int k = 0; k < nbld; k++) {
        int o = (int)pslot(bld[k].o);
        if (d->nf[o] <= 0) continue;
        int cov = !nport[o];
        for (int j = 0; j < nap && !cov; j++) cov = ap[j].o == o && ivec2_dist2(ap[j].at, bld[k].at) <= AD_PORT_R * AD_PORT_R;
        if (!cov) continue;
        int r = (AH_FIGHTER_R + AH_CELL) / AH_CELL, cx = bld[k].at.x / AH_CELL, cy = bld[k].at.y / AH_CELL;
        for (int x = cx - r; x <= cx + r; x++)
            for (int y = cy - r; y <= cy + r; y++)
                if (x >= 0 && y >= 0 && x < AH_CELLS && y < AH_CELLS && ivec2_dist2(iv2(x * AH_CELL + AH_CELL / 2, y * AH_CELL + AH_CELL / 2), bld[k].at) <= AH_FIGHTER_R * AH_FIGHTER_R)
                    d->cover[x][y] |= 1u << o;
    }
    // citizens at work: two or more of an owner within 4 tiles, the one with the most beside it
    for (int i = 0; i < ncit; i++) {
        ivec2 p = unit_get_tile(cit[i]);
        int n = 0;
        for (int j = 0; j < ncit; j++) if (unit_get_owner(cit[j]) == unit_get_owner(cit[i]) && ivec2_dist2(unit_get_tile(cit[j]), p) <= 16) n++;
        if (n < 2 || !list_room(d->tg, d->ntg + 1)) continue;
        struct dct_tgt *g = &d->tg[d->ntg++];
        ee_player *o = unit_get_owner(cit[i]);
        g->u = cit[i]; g->at = p; g->v = 120.0f * (float)n; g->type = (short)unit_type_id(cit[i]); g->owner = (uint8_t)(o ? pslot(player_get_index(o)) : 0); g->cf = 0;
    }
    // counter-fire's requests: the shooters it asked about within AD_CF_MS, still there and seen - worth AD_CF_W their price
    for (int k = 0; k < 16 && list_room(d->tg, d->ntg + 1); k++) {
        ee_unit *u = s->cf[k].u;
        if (!s->cf[k].t || now - s->cf[k].t >= AD_CF_MS || !unit_same(u, s->cf[k].id) || !unit_alive(u) ||
            !unit_on_map(u) || !seen_by(u, pl)) continue;
        ee_player *o = unit_get_owner(u);
        struct dct_tgt *g = &d->tg[d->ntg++];
        g->u = u; g->at = unit_get_tile(u); g->type = (short)unit_type_id(u); g->owner = (uint8_t)(o ? pslot(player_get_index(o)) : 0); g->cf = 1;
        g->v = (dct_worth(pl, g->type) + 100.0f) * AD_CF_W;
    }
    // its Airports: where a sortie starts and ends
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    uint8_t *q = um ? type_list(um, UT(B_AIRPORT)) : NULL;
    for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && d->nport < 16; j++) {
        ee_unit *b = deque_at(q, f + j);
        if (!b || !unit_alive(b) || !unit_on_map(b)) continue;
        d->port[d->nport] = unit_get_tile(b); d->port_id[d->nport] = unit_get_serial(b);
        d->port_u[d->nport][0] = b; d->port_u[d->nport][1] = unit_get_physics(b); d->nport++;
    }
}
// the damage on the way a -> b from the guns (gone: those knocked out, not counted), and the time in the fighters' cover
internal void dct_way(struct dct_st *d, struct dct_acc *acc, ivec2 a, ivec2 b, const uint8_t *gone) {
    float dx = (float)(b.x - a.x), dy = (float)(b.y - a.y), l = sqrtf(dx * dx + dy * dy);
    for (int k = 0; k < d->n; k++) {
        if (gone && gone[k]) continue;
        struct dct_threat *e = &d->t[k];
        float px = (float)(e->at.x - a.x), py = (float)(e->at.y - a.y), along = l > 0 ? (px * dx + py * dy) / l : 0.0f, h2 = px * px + py * py - along * along;
        if (h2 < 0) h2 = 0;
        if (h2 >= e->r * e->r) continue;
        float half = sqrtf(e->r * e->r - h2), lo = along - half, hi = along + half;
        if (lo < 0) lo = 0;
        if (hi > l) hi = l;
        if (hi > lo) acc->dmg += e->dps * (hi - lo) / d->speed;
    }
    float step = (float)AH_CELL / 2;
    for (float t = 0; t <= l; t += step) {
        int x = (a.x + (l > 0 ? (int)(dx * t / l) : 0)) / AH_CELL, y = (a.y + (l > 0 ? (int)(dy * t / l) : 0)) / AH_CELL;
        if (x < 0 || y < 0 || x >= AH_CELLS || y >= AH_CELLS || !d->cover[x][y]) continue;
        for (int o = 0; o < PLAYER_SLOTS; o++) if (d->cover[x][y] >> o & 1) acc->tin[o] += (t + step <= l ? step : l - t) / d->speed;
    }
}
// ... over p for secs: the guns that reach it, the fighters' cover there
internal void dct_over(struct dct_st *d, struct dct_acc *acc, ivec2 p, float secs, const uint8_t *gone) {
    for (int k = 0; k < d->n; k++)
        if ((!gone || !gone[k]) && (float)ivec2_dist2(d->t[k].at, p) <= d->t[k].r * d->t[k].r) acc->dmg += d->t[k].dps * secs;
    int x = p.x / AH_CELL, y = p.y / AH_CELL;
    if (x >= 0 && y >= 0 && x < AH_CELLS && y < AH_CELLS)
        for (int o = 0; o < PLAYER_SLOTS; o++) if (d->cover[x][y] >> o & 1) acc->tin[o] += secs;
}
// the same as times: each gun's seconds in reach on the way a -> b, each enemy's in its fighters' cover (tk, tf added to)
internal void dct_leg(struct dct_st *d, ivec2 a, ivec2 b, float *tk, float *tf) {
    float dx = (float)(b.x - a.x), dy = (float)(b.y - a.y), l = sqrtf(dx * dx + dy * dy);
    for (int k = 0; k < d->n; k++) {
        struct dct_threat *e = &d->t[k];
        float px = (float)(e->at.x - a.x), py = (float)(e->at.y - a.y), along = l > 0 ? (px * dx + py * dy) / l : 0.0f, h2 = px * px + py * py - along * along;
        if (h2 < 0) h2 = 0;
        if (h2 >= e->r * e->r) continue;
        float half = sqrtf(e->r * e->r - h2), lo = along - half, hi = along + half;
        if (lo < 0) lo = 0;
        if (hi > l) hi = l;
        if (hi > lo) tk[k] += (hi - lo) / d->speed;
    }
    float step = (float)AH_CELL / 2;
    for (float t = 0; t <= l; t += step) {
        int x = (a.x + (l > 0 ? (int)(dx * t / l) : 0)) / AH_CELL, y = (a.y + (l > 0 ? (int)(dy * t / l) : 0)) / AH_CELL;
        if (x < 0 || y < 0 || x >= AH_CELLS || y >= AH_CELLS || !d->cover[x][y]) continue;
        for (int o = 0; o < PLAYER_SLOTS; o++) if (d->cover[x][y] >> o & 1) tf[o] += (t + step <= l ? step : l - t) / d->speed;
    }
}
internal void dct_stay(struct dct_st *d, ivec2 p, float secs, float *tk, float *tf) {
    for (int k = 0; k < d->n; k++) if ((float)ivec2_dist2(d->t[k].at, p) <= d->t[k].r * d->t[k].r) tk[k] += secs;
    int x = p.x / AH_CELL, y = p.y / AH_CELL;
    if (x >= 0 && y >= 0 && x < AH_CELLS && y < AH_CELLS)
        for (int o = 0; o < PLAYER_SLOTS; o++) if (d->cover[x][y] >> o & 1) tf[o] += secs;
}
internal float dct_total_esc(struct dct_st *d, const struct dct_acc *acc, float esc) {   // the guns' and the fighters' (each fighter one fight, the most it does; esc of each enemy's kept off: THE WINGMEN)
    float t = acc->dmg;
    for (int o = 0; o < PLAYER_SLOTS; o++) {
        if (acc->tin[o] <= 0 || d->nf[o] <= esc) continue;
        float f = d->fdps[o] * (acc->tin[o] < AD_FIGHT_S ? acc->tin[o] : AD_FIGHT_S);
        t += (d->nf[o] - esc) * (f < d->fsortie[o] ? f : d->fsortie[o]) * (d->fight_k > 0 ? d->fight_k : 1.0f);
    }
    return t;
}
internal float dct_total(struct dct_st *d, const struct dct_acc *acc) { return dct_total_esc(d, acc, 0.0f); }
// a sortie from -> at -> back: the damage a bomber takes (all of it on the one, as guns aim)
internal float dct_sortie(struct dct_st *d, ivec2 from, ivec2 at, ivec2 back, float over) {
    struct dct_acc acc;
    memset(&acc, 0, sizeof acc);
    dct_way(d, &acc, from, at, NULL);
    dct_over(d, &acc, at, over, NULL);
    dct_way(d, &acc, at, back, NULL);
    return dct_total(d, &acc);
}
// Airport k of the picture while it stands: the picture is up to AS_EVERY old (THE WAY HOME and the sweeps read it
// between looks), and the address of an Airport freed since may be another unit's - only its serial tells
internal ee_unit *dct_port_unit(struct dct_st *d, int k) {
    return unit_same((ee_unit *)d->port_u[k][0], d->port_id[k]) ? (ee_unit *)d->port_u[k][0] : NULL;
}
// the Airport a bomber is based at or stands in (as airguard.c THE AIR BASES reads it): its index in d's, -1 none
internal int ah_port(ee_unit *u, struct dct_st *d) {
    void *h = unit_get_air_traffic(u), *h2 = !unit_on_map(u) ? unit_get_holder(u) : NULL;
    for (int k = 0; k < d->nport; k++) {
        void *a = d->port_u[k][0], *b = d->port_u[k][1];
        if (((h && (h == a || h == b)) || (h2 && (h2 == a || h2 == b))) && dct_port_unit(d, k)) return k;
    }
    return -1;
}
internal int dct_port(struct dct_st *d, ee_unit *u) {   // its Airport (ah_port), else the nearest; -1 none
    int pk = ah_port(u, d);
    if (pk >= 0 || !d->nport) return pk;
    ivec2 p = unit_get_tile(u);
    for (int k = 0; k < d->nport; k++) if (pk < 0 || ivec2_dist2(d->port[k], p) < ivec2_dist2(d->port[pk], p)) pk = k;
    return pk;
}
// THE SMALL RUNS: the bombers free go in flights of up to AD_FLIGHT from one Airport (as many as the target's hit points
// take, the soundest first) at the target known worth most for the way that they come back from alive - the damage
// expected there, over it and home, x AD_MARGIN and AD_RESERVE of a bomber's hit points left, below the hit points of the
// weakest of the flight (all of the fire on the one); the ground round a target of an enemy with anti-air not looked at
// lately has one of its guns assumed there. One flight a target at a time.
internal void dct_runs(ee_player *pl, unsigned idx, struct as_st *s, ee_unit **ready, int nr, uint32_t now) {
    struct dct_st *d = &g_dct[idx];
    static uint8_t *taken, used[AS_BOMBERS];
    static int gi[AS_BOMBERS];
    if (nr <= 0 || d->ref < 0 || !d->ntg || !d->nport) return;
    if (!list_room(taken, d->ntg)) return;
    memset(taken, 0, (size_t)d->ntg);
    memset(used, 0, (size_t)nr);
    for (int k = 0; k < d->ntg; k++)
        for (int j = 0; j < s->nh && !taken[k]; j++) taken[k] = s->held[j].har && s->held[j].tgt == unit_get_serial(d->tg[k].u);
    int runs = 0, none = 0;
    for (int i = 0; i < nr; i++) {
        int e0 = as_held_at(s, unit_get_serial(ready[i]));
        if (used[i] || e0 < 0 || s->held[e0].tgt) { used[i] = 1; continue; }   // (the wing's: launched at this look)
        int pk = ah_port(ready[i], d);
        ivec2 from = pk >= 0 ? d->port[pk] : !unit_on_map(ready[i]) ? d->port[0] : unit_get_tile(ready[i]);
        int ng = 0;   // the flight: those free at the same Airport, the soundest first
        for (int j = i; j < nr && ng < AS_BOMBERS; j++) {
            int ej = as_held_at(s, unit_get_serial(ready[j]));
            if (used[j] || ej < 0 || s->held[ej].tgt || (j != i && (pk < 0 || ah_port(ready[j], d) != pk))) continue;
            int k = ng++;
            while (k > 0 && unit_get_hp(ready[gi[k - 1]]) < unit_get_hp(ready[j])) { gi[k] = gi[k - 1]; k--; }
            gi[k] = j;
        }
        int best = -1, bn = 0, beyond = -1;
        float bv = 0, bdmg = 0, reach = 1.0e9f;
        for (int m = 0; m < ng; m++) { float r = as_reach(idx, ready[gi[m]], 0); if (r < reach) reach = r; }
        for (int k = 0; k < d->ntg; k++) {
            if (taken[k]) continue;
            struct dct_tgt *g = &d->tg[k];
            float dist = sqrtf((float)ivec2_dist2(from, g->at)), bombs = dct_bombs(d, pl, idx, g->u), hp = (float)unit_get_hp(g->u);
            if (bombs <= 0 || hp <= 0) continue;
            if (dist > reach) { s->far_tg++; if (beyond < 0 || g->v > d->tg[beyond].v) beyond = k; continue; }   // THE BOMBER'S REACH
            int need = (int)ceilf(hp / bombs);
            if (need < 1) need = 1;
            if (need > AD_FLIGHT) need = AD_FLIGHT;
            int n = need < ng ? need : ng;
            float frac = (float)n * bombs / hp, v = g->v * (frac < 1 ? frac : 1.0f) / (30.0f + dist);
            if (best >= 0 && v <= bv) continue;
            float dmg = dct_sortie(d, from, g->at, from, AD_OVER_S);
            if (d->has_aa[g->owner] && !ah_looked(pl, g->at)) dmg += d->aadps[g->owner] * (2.0f * d->aar[g->owner] / d->speed + AD_OVER_S);
            if (dmg * AD_MARGIN + AD_RESERVE * d->maxhp >= (float)unit_get_hp(ready[gi[n - 1]])) continue;
            best = k; bv = v; bn = n; bdmg = dmg;
        }
        if (best < 0 && beyond >= 0) { s->far_looks++; as_far(s, d->tg[beyond].at, now); }
        if (best < 0) { none = 1; for (int m = 0; m < ng; m++) used[gi[m]] = 1; continue; }   // the soundest of them find none: the rest neither
        taken[best] = 1;
        struct dct_tgt *g = &d->tg[best];
        int sent = 0, hpmin = 0;
        for (int m = 0; m < bn; m++) {
            ee_unit *u = ready[gi[m]];
            int e = as_held_at(s, unit_get_serial(u));
            used[gi[m]] = 1;
            if (e < 0 || !cl_take(u, CLP_TASK, CLW_BOMBERS, AH_RUN_MS)) continue;   // ORDERS BY PRIORITY (claims.c): nobody else's on the run
            if (!as_order(u, goal_attack(u, g->u))) { cl_end(u, CLW_BOMBERS); continue; }
            s->held[e].tgt = unit_get_serial(g->u); s->held[e].t = s->held[e].t0 = now ? now : 1; s->held[e].har = 1; s->held[e].tat = g->at;
            s->held[e].from = from; s->held[e].home = pk >= 0 ? d->port_id[pk] : 0; s->held[e].back = 0;
            s->held[e].ttype = g->type; s->held[e].pred = bdmg; s->held[e].cf = g->cf;
            hpmin = unit_get_hp(u);
            sent++;
        }
        if (!sent) continue;
        runs++; s->har_runs++; s->har_sent += (unsigned)sent;
        if (g->cf) { s->cf_runs++; s->cf_sent += (unsigned)sent; }
        ar_log(idx, now, "air force: a run of %d%s at type %d at %d,%d (from %d,%d, %d tiles) - damage expected %.0f a bomber, the weakest has %d (anti-air known %d, targets %d)", sent, g->cf ? " (counter-fire's)" : "", g->type,
               g->at.x, g->at.y, from.x, from.y, (int)sqrtf((float)ivec2_dist2(from, g->at)), bdmg, hpmin, d->n, d->ntg);
    }
    if (none && !runs) s->har_none++;
}
// THE WAY HOME (every AD_HOME_EVERY): a bomber in the air whose hit points no longer take it through what is left of
// its sortie - a small run's: to its target, over it and home; the wing's: to its target and half the time over it, the
// fire shared by the wing's bombers (the wing reckoned with losses: its bombs first) - with AD_MARGIN_HOME and
// AD_RESERVE is called back to its Airport while they still take it home (the way home's damage as expected, no
// margin); one that can't make it home either way goes on with its bombs. In its Airport it is repaired (the game's)
// and flies again. AD_MARGIN_HOME is below the launch's AD_MARGIN: with the same margin a bomber launched was called
// back a second later at the next sighting (47 of 49 sorties in a pilot). Most of those called back are still sound
// (454 of 560 at 90% of their hit points or more, 20 games): new guns seen on the rest of the way. Calling back only
// the hit ones, and the sound ones when their hit points just take them home, measured worse (air_rich 20 games,
// the whole doctrine against none: losses +31, se 10, against -8, se 14; bombers lost after the call 8.0 an AI
// against 2.9 - called too late); without the way home at all within the noise (20 games: seeds 1-5 soldiers +32,
// se 13, seeds 6-10 -11, se 8).
internal void dct_home(ee_player *pl, unsigned idx, struct as_st *s, uint32_t now) {
    struct dct_st *d = &g_dct[idx];
    if (d->ref < 0 || !d->nport) return;
    static uint8_t inr[AD_THREATS];   // THE GUNS' FIRE AS TAKEN: each gun's fire is shared by the bombers in its reach, not by the wing's
    static ivec2 hp_at[AS_BOMBERS];
    int nup = 0;
    for (int k = 0; k < s->nh; k++) {
        ee_unit *u = unit_by_id((unsigned)s->held[k].id);
        if (unit_same(u, s->held[k].id) && unit_alive(u) && unit_on_map(u) && unit_get_flight_ms(u) > 0) hp_at[nup++] = unit_get_tile(u);
    }
    for (int j = 0; j < d->n; j++) {
        int c = 0;
        for (int i = 0; i < nup; i++) c += (float)ivec2_dist2(d->t[j].at, hp_at[i]) <= d->t[j].r * d->t[j].r;
        inr[j] = (uint8_t)(c > 255 ? 255 : c);
    }
    for (int k = 0; k < s->nh; k++) {
        __typeof__(s->held[0]) *h = &s->held[k];
        ee_unit *u = unit_by_id((unsigned)h->id);
        if (!unit_same(u, h->id) || !unit_alive(u) || !unit_on_map(u)) { h->hp_sec = 0; continue; }
        ivec2 p = unit_get_tile(u);
        float here = 0;
        float hk[5] = { 0 };   // by the kind of what it knows (seen, remembered, assumed by a town, where a bomber was lost), and the guns seen within their own range
        for (int j = 0; j < d->n; j++) {
            float d2 = (float)ivec2_dist2(d->t[j].at, p);
            if (d2 > d->t[j].r * d->t[j].r) continue;
            float f = inr[j] > 1 ? d->t[j].dps / (float)inr[j] : d->t[j].dps;
            here += f; hk[d->t[j].kind & 3] += f;
            if (unit_same(d->t[j].u, d->tid[j]) && unit_alive(d->t[j].u)) {   // (the picture is up to AS_EVERY old)
                float rg = unit_range(d->t[j].u) + 0.5f;
                if (d2 <= rg * rg) hk[4] += f;
            }
        }
        // the guns' model against what they do: the fire expected on it since the last look, the hit points it lost
        if (h->hp_sec > 0 && h->hp_sec >= unit_get_hp(u)) {
            s->obs_taken += (float)(h->hp_sec - unit_get_hp(u)); s->obs_pred += h->here_prev;
            {   // who hit it
                float tk = (float)(h->hp_sec - unit_get_hp(u));
                ee_unit *e = tk > 0 ? unit_get_attacker(u) : NULL;
                ee_unit_type *et = e ? unit_get_type_data(e) : NULL;
                int c = et ? unit_type_get_class_id(et) : -1, known = 0, kb;
                for (int j = 0; e && j < d->n && !known; j++) known = unit_same(d->t[j].u, d->tid[j]) && d->t[j].u == e;
                kb = !et ? 6 : is_air_class(c) ? 0 : class_is_structure(c) ? (known ? 1 : 2) : is_soldier(et) || cv_mil(et) ? (known ? 3 : 4) : 5;
                if (tk > 0) s->obs_by[kb] += tk;
                if (kb == 0) g_fight_obs[idx].taken += tk;
                if (tk > 0 && h->here_prev <= 0) s->obs_nopred += tk;
                s->obs_raw += h->here_prev / (d->fire_k > 0 ? d->fire_k : 1.0f);
            }
            for (int j = 0; j < 5; j++) s->obs_k[j] += h->here_k[j];
        }
        {   // the fighters' fire expected on it this second: each enemy's in whose cover it is, shared by the bombers there
            int cx = p.x / AH_CELL, cy = p.y / AH_CELL;
            for (int o = 0; o < PLAYER_SLOTS; o++) {
                if (cx < 0 || cy < 0 || cx >= AH_CELLS || cy >= AH_CELLS || !(d->cover[cx][cy] >> o & 1)) continue;
                int c = 0;
                for (int i = 0; i < nup; i++) { int x = hp_at[i].x / AH_CELL, y = hp_at[i].y / AH_CELL; c += x >= 0 && y >= 0 && x < AH_CELLS && y < AH_CELLS && (d->cover[x][y] >> o & 1); }
                g_fight_obs[idx].raw += d->nf[o] * d->fdps[o] / (float)(c > 0 ? c : 1) * (float)AD_HOME_EVERY / 1000.0f;
            }
        }
        h->hp_sec = unit_get_hp(u); h->here_prev = here * (float)AD_HOME_EVERY / 1000.0f;
        for (int j = 0; j < 5; j++) h->here_k[j] = hk[j] * (float)AD_HOME_EVERY / 1000.0f;
        if (h->home2 || !unit_get_goal(u)) continue;
        int pk = dct_port(d, u);
        if (pk < 0) continue;
        ivec2 home = d->port[pk];
        ee_unit_type *td = unit_get_type_data(u);
        float hp = (float)unit_get_hp(u), res = AD_RESERVE * (float)unit_type_hp_max(td, unit_get_stats(u));
        struct dct_acc acc;
        memset(&acc, 0, sizeof acc);
        dct_way(d, &acc, p, home, NULL);
        float way_home = dct_total(d, &acc), need = way_home * AD_MARGIN_HOME + res;
        ee_unit *t = h->tgt ? unit_by_id((unsigned)h->tgt) : NULL;
        if (!unit_same(t, h->tgt) || !unit_alive(t)) t = NULL;
        if (!t) t = fl_target_of(u);
        if (t && (!unit_type_get_uses_ammo(td) || unit_get_ammo(u) > 0)) {
            if (h->tgt && !h->har) {   // the wing's: its bombs first (the wing reckoned with losses) - home only when it can't get them there
                memset(&acc, 0, sizeof acc);
                dct_way(d, &acc, p, unit_get_tile(t), NULL);
                dct_over(d, &acc, unit_get_tile(t), AD_OVER_S / 2, NULL);
                need = dct_total_esc(d, &acc, wm_esc(idx)) * AD_MARGIN_HOME;   // (its escort out: the enemy's fighters those keep off)
            } else need = dct_sortie(d, p, unit_get_tile(t), home, AD_OVER_S) * AD_MARGIN_HOME + res;
        }
        if (hp >= need) continue;
        if ((float)unit_get_hp(u) < way_home) {   // it can't make it home either way: its bombs first
            if (!h->nohome) { h->nohome = 1; s->doomed_on++; }
            continue;
        }
        as_rebase(pl, h->id, (unsigned)d->port_id[pk]);   // (the picture's Airport may be gone since: its serial kept)
        h->home2 = 1; h->tgt = 0; h->har = 0; s->called_home++;
        ar_log(idx, now, "air force: a bomber called home at %d,%d - %d hit points, the rest of its sortie takes %.0f (home %.0f, %d tiles)", p.x, p.y, unit_get_hp(u), need, way_home,
               (int)sqrtf((float)ivec2_dist2(p, home)));
    }
}
// the bombers at a look: those of the wing whose target stands keep at it (out); the free ones - ready with AF_READY_PCT
// of their hit points, idle with any - for the next wing or run
internal int as_wing_look(ee_player *pl, unsigned idx, struct as_st *s, ee_unit **bomb, int nb, uint32_t now, ee_unit **ready, int *nr, ee_unit **idle, int *ni, int *har_out) {
    int out = 0;
    for (int i = 0; i < nb; i++) {
        ee_unit *u = bomb[i];
        int e = as_held_at(s, unit_get_serial(u));
        if (e < 0) continue;
        if (s->held[e].har) {   // a lone run's: free once back (not the wing's out)
            int f = ah_free(s, e, u, now, har_out);
            if (!f) continue;
            if (f == 1) ready[(*nr)++] = u;
            idle[(*ni)++] = u;
            continue;
        }
        ee_unit *t = s->held[e].tgt ? unit_by_id((unsigned)s->held[e].tgt) : NULL;
        int stands = unit_same(t, s->held[e].tgt) && unit_alive(t);
        ee_goal *g = unit_get_goal(u);
        if (stands && (!unit_on_map(t) || now - s->held[e].t0 >= AF_RUN_MS)) {   // given up: the bomber to the next wing
            ee_unit_type *ttd = unit_get_type_data(t);
            ar_log(idx, now, "air force: a bomber gives up type %d at %d,%d (%s; seen %d, hp %d, the bomber's goal %d)", ttd ? unit_type_get_id(ttd) : -1,
                   unit_get_tile(t).x, unit_get_tile(t).y, !unit_on_map(t) ? "off the map" : "not down in time", seen_by(t, pl), unit_get_hp(t), g != NULL);
            s->gave_up++; stands = 0;
        } else if (!stands && s->held[e].tgt) dct_down(s, pl, s->held[e].tgt, s->held[e].ttype);
        if (stands) {
            out++;
            if (g || now - s->held[e].t < AS_AGAIN) continue;
            if (as_order(u, goal_attack(u, t))) s->held[e].t = now;
            continue;
        }
        s->held[e].tgt = 0;
        if (g) continue;
        if (unit_get_hp(u) * 100 >= unit_type_get_hp(unit_get_type_data(u)) * AF_READY_PCT) ready[(*nr)++] = u;
        idle[(*ni)++] = u;
    }
    return out;
}
// the anti-air near pos and what holds it - the nearest first (bld, THE VALUE WING: every building but walls too, after
// the siege)
internal void as_targets(ee_player *pl, ivec2 pos, int shoot, int bld, struct as_tg *aa, int *pna, struct as_tg *tg, int *pnt) {
    int na = 0, nt = 0;
    int r = AS_R > AS_AA_R ? AS_R : AS_AA_R;
    for (struct grid_it it = grid_it_box(pos.x, pos.y, r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(u)) continue;
        long d = ivec2_dist2(unit_get_tile(u), pos);
        int fam = unit_type_get_class_id(it.td), f = unit_type_get_family(it.td);
        ee_unit_stats *ust = unit_get_stats(u);
        float rg = ust ? unit_stats_get_range(ust) : unit_type_get_range(it.td), at;
        int lr = fam == CLS_LAND && (sh_gun(it.td) || rg >= (float)AF_SHOOT_D);
        if (!seen_by(u, pl) && !(shoot >= 0 && lr && d <= AF_SHOOT_JOIN * AF_SHOOT_JOIN)) continue;   // the shooters' spot: known there
        if (f == KIND_AA_BUILDING || f == KIND_LAND_AA) {
            if (d > AS_AA_R * AS_AA_R || na == AS_TARGETS) continue;
            int k = na++;
            while (k > 0 && aa[k - 1].d > d) { aa[k] = aa[k - 1]; k--; }
            aa[k].u = u; aa[k].d = d;
            continue;
        }
        if (d > AS_R * AS_R) continue;
        if (shoot < 0 || !lr) {   // (at the shooters' spot they come first, by their distance)
            if (class_is_building(fam)) {
                if (!defence_stats(u, &rg, &at) || at <= 0) { if (!bld || is_wall(unit_type_get_id(it.td))) continue; d += 3L * AS_R * AS_R / 2; }
                else if (shoot >= 0) d += (long)AS_R * AS_R;
            }
            else if (fam == CLS_LAND && (is_siege(unit_type_get_id(it.td)) || f == KIND_ARTILLERY)) d += (long)AS_R * AS_R;   // after the defences
            else if (fam == CLS_LAND && is_soldier(it.td)) d += 2L * AS_R * AS_R;   // the soldiers last: what the force's judgement counts
            else continue;
        }
        if (nt == AS_TARGETS && tg[nt - 1].d <= d) continue;
        int k = nt < AS_TARGETS ? nt++ : AS_TARGETS - 1;
        while (k > 0 && tg[k - 1].d > d) { tg[k] = tg[k - 1]; k--; }
        tg[k].u = u; tg[k].d = d;
    }
    *pna = na; *pnt = nt;
}
// THE VALUE WING: what n bombers (hp each) from `from` do at pos - the worth they destroy (all the load a target's hit
// points take, the anti-air first and in the order of as_targets; an AA gun knocked out fires no more on the way back,
// and is worth a bomber more: what it would shoot down next) less the bombers expected lost: the damage of the guns
// and fighters on the way in, half the time over the target, the other half and the way out without the guns knocked
// out - the guns' fire is the same for 1 or 20 (numbers share it: the wing overwhelms), x AD_MARGIN, a bomber lost for
// every hp of it; half of those lost drop no bombs. alloc: how many at each target
#define AD_TGTS (2 * AS_TARGETS)
internal float g_dct_tin[AD_TGTS][AD_THREATS], g_dct_tout[AD_TGTS][AD_THREATS], g_dct_fin[AD_TGTS][PLAYER_SLOTS], g_dct_fout[AD_TGTS][PLAYER_SLOTS];   // dct_prep: each target's way in (and half the time over it), out (the other half, the way back)
internal float dct_ev(struct dct_st *d, int na, int nt, const float *bombs, const float *hps, const float *worth, const int *gk,
                     int n, float hp, float w, int *alloc, float *lost, float *dmg, const struct wm_fit *wf, int nd) {
    static uint8_t gone[AD_THREATS];
    static float tk[AD_THREATS];
    memset(gone, 0, (size_t)d->n);
    int left = n;
    float val = 0;
    for (int j = 0; j < na + nt; j++) {
        alloc[j] = 0;
        if (bombs[j] <= 0 || left <= 0) continue;
        int need = (int)ceilf(hps[j] / bombs[j]);
        if (need < 1) need = 1;
        if (need > left) {   // more than are left: the damage they do, at AD_PARTIAL its share of the worth (it is repaired)
            alloc[j] = left; val += worth[j] * (float)left * bombs[j] / hps[j] * AD_PARTIAL; left = 0;
            continue;
        }
        alloc[j] = need; left -= need;
        val += worth[j];
        if (j < na && gk[j] >= 0) gone[gk[j]] = 1;
    }
    if (val <= 0) return -1.0e9f;
    // each gun fires as long as any bomber of the wing is in its reach (the longest of their ways), each enemy's fighters
    // as long as any is in their cover
    struct dct_acc acc;
    memset(&acc, 0, sizeof acc);
    memset(tk, 0, (size_t)d->n * sizeof *tk);
    for (int j = 0; j < na + nt; j++) {
        if (!alloc[j]) continue;
        for (int k = 0; k < d->n; k++) { float t = g_dct_tin[j][k] + (gone[k] ? 0.0f : g_dct_tout[j][k]); if (t > tk[k]) tk[k] = t; }
        for (int o = 0; o < PLAYER_SLOTS; o++) { float t = g_dct_fin[j][o] + g_dct_fout[j][o]; if (t > acc.tin[o]) acc.tin[o] = t; }
    }
    float esc = 0, wcost = wf && nd > 0 ? wm_reckon(d, wf, nd, n, tk, acc.tin, &esc) : 0.0f;   // THE WINGMEN: the enemy's fighters its escort keeps off, the guns' looks that find one of them - and what they cost
    for (int k = 0; k < d->n; k++) acc.dmg += d->t[k].dps * tk[k];
    float D = dct_total_esc(d, &acc, esc), L = D * AD_MARGIN / (hp > 1 ? hp : 1.0f);
    if (L > (float)n) L = (float)n;
    *lost = L; *dmg = D;
    if (L > AD_LOSS_MAX * (float)n) return -1.0e9f;   // a wing overwhelms: a few lost, not most of it
    return val * w * (1.0f - 0.5f * L / (float)n) - L * (float)d->cost - wcost;
}
struct dct_cand { ivec2 at; float w; int push; };
// a position's targets, their load, hit points and worth
internal int dct_prep(ee_player *pl, unsigned idx, struct dct_cand *c, int shoot, ivec2 from, struct as_tg *aa, int *na, struct as_tg *tg, int *nt, float *bombs, float *hps, float *worth, int *gk) {
    struct dct_st *d = &g_dct[idx];
    as_targets(pl, c->at, c->push ? shoot : -1, 1, aa, na, tg, nt);
    for (int j = 0; j < *na + *nt; j++) {
        ee_unit *u = j < *na ? aa[j].u : tg[j - *na].u;
        ivec2 at = unit_get_tile(u);
        memset(g_dct_tin[j], 0, (size_t)d->n * sizeof **g_dct_tin); memset(g_dct_tout[j], 0, (size_t)d->n * sizeof **g_dct_tout);
        memset(g_dct_fin[j], 0, sizeof g_dct_fin[j]); memset(g_dct_fout[j], 0, sizeof g_dct_fout[j]);
        dct_leg(d, from, at, g_dct_tin[j], g_dct_fin[j]); dct_stay(d, at, AD_OVER_S / 2, g_dct_tin[j], g_dct_fin[j]);
        dct_stay(d, at, AD_OVER_S / 2, g_dct_tout[j], g_dct_fout[j]); dct_leg(d, at, from, g_dct_tout[j], g_dct_fout[j]);
        bombs[j] = dct_bombs(d, pl, idx, u); hps[j] = (float)unit_get_hp(u);
        worth[j] = (dct_worth(pl, unit_type_id(u)) + (class_is_building(unit_type_get_class_id(unit_get_type_data(u))) ? strat_worth(pl, idx, u) : 0.0f)) * wn_air((int)idx, u) + (j < *na ? (float)d->cost : 0.0f);
        gk[j] = -1;
        for (int k = 0; j < *na && k < d->n; k++)   // its unit is this one by address and serial
            if (d->t[k].u == u && d->tid[k] == unit_get_serial(u)) { gk[j] = k; break; }
    }
    return *na + *nt;
}
internal ivec2 dct_start(struct dct_st *d, ee_unit *u) { int pk = as_flying(u) ? -1 : dct_port(d, u); return pk >= 0 ? d->port[pk] : unit_get_tile(u); }
internal int dct_within(struct dct_st *d, unsigned idx, ee_unit **ready, int nr, ee_unit *one, ivec2 at, ee_unit **rc, ivec2 *from, int *any) {
    int n = 0; ivec2 f = iv2(0, 0);
    for (int i = 0; i < nr; i++) {
        ivec2 p = dct_start(d, ready[i]);
        if (sqrtf((float)ivec2_dist2(p, at)) + (float)AS_REACH_PAD > as_reach(idx, ready[i], 0)) continue;
        rc[n++] = ready[i]; f.x += p.x; f.y += p.y;
    }
    if (n) { from->x = f.x / n; from->y = f.y / n; }
    *any = n > 0 || !one;
    for (int k = 0; k < d->nport && !*any; k++) {
        if (sqrtf((float)ivec2_dist2(d->port[k], at)) + (float)AS_REACH_PAD > as_reach(idx, one, 1)) continue;
        *any = 1; *from = d->port[k];
    }
    return n;
}
internal void dct_wing(ee_player *pl, unsigned idx, struct as_st *s, ee_unit **bomb, int nb, int shoot, uint32_t now) {
    struct dct_st *d = &g_dct[idx];
    struct armies_st *a = &g_armies[idx];
    static ee_unit *ready[AS_BOMBERS], *idle[AS_BOMBERS], *rc[AS_BOMBERS];
    static struct as_tg aa[AS_TARGETS], tg[AS_TARGETS];
    static float bombs[2 * AS_TARGETS], hps[2 * AS_TARGETS], worth[2 * AS_TARGETS];
    static int gk[2 * AS_TARGETS], alloc[2 * AS_TARGETS], best_alloc[2 * AS_TARGETS];
    static float cv[AD_CELLS][AD_CELLS]; static short ci[AD_CELLS][AD_CELLS];
    int nr = 0, ni = 0, har_out = 0, na = 0, nt = 0;
    int out = as_wing_look(pl, idx, s, bomb, nb, now, ready, &nr, idle, &ni, &har_out);
    if (out) { dct_runs(pl, idx, s, idle, ni, now); return; }   // one wing at a time (the small runs meanwhile)
    if (s->wing_out) {
        s->wing_out = 0;
        if (s->wing_push) {   // its targets down: the force judges its push again now, not at its next attack time
            g_ar_push_now |= 1u << idx;
            ar_price_clear(a, s->wing_pos);
            ar_log(idx, now, "air force: the wing's targets at %d,%d are down - the force judges its push again", s->wing_pos.x, s->wing_pos.y);
        }
    }
    if (d->ref < 0) return;
    // THE WINGMEN (wingmen.c): a wing that waits for them has its look when they are in the air and near - its position
    // alone, with those there; no other wing or run meanwhile (its bombers stay)
    struct wm_fit *pf = NULL;
    ivec2 pat = iv2(0, 0);
    float pw = 0;
    int ppush = 0, pnd = 0, pend = wm_pending(pl, idx, d, &pat, &pw, &ppush, &pnd, &pf);
    if (pend == 1) return;
    if (pend != 2) wm_ready(pl, idx, d, now);
    struct dct_cand cand[AD_CANDS + 1];
    int nc = 0;
    ivec2 fpos;
    if (pend == 2) fpos = iv2(-1000, -1000);
    else
    if (shoot >= 0) fpos = s->sh[shoot].at;
    else if (g_ar_breach[idx].on) fpos = g_ar_breach[idx].focus;
    else if (a->out == 1 && a->target) fpos = a->dest;
    else if (a->strong_t && now - a->strong_t < AF_STRONG_MS) fpos = a->strong;
    else if (!GAME_AI(idx) && sn_need_at(idx, &fpos)) { }
    else fpos = iv2(-1000, -1000);
    if (fpos.x > -1000) { cand[0].at = fpos; cand[0].w = AD_PUSH_W; cand[0].push = 1; nc = 1; }
    if (g_at_door[idx].t && now >= g_at_door[idx].t && now - g_at_door[idx].t < AT_DOOR_MS && !(nc && ivec2_dist2(g_at_door[idx].at, cand[0].at) <= AS_R * AS_R)) {   // THE DOOR (atomic.c)
        cand[nc].at = g_at_door[idx].at; cand[nc].w = AT_DOOR_W; cand[nc].push = 0; nc++;
    }
    memset(cv, 0, sizeof cv);
    if (pend == 2) { cand[0].at = pat; cand[0].w = pw; cand[0].push = ppush; nc = 1; }
    for (int k = 0; pend != 2 && k < d->ntg; k++) {
        ee_unit_type *td = unit_get_type_data(d->tg[k].u);
        int c = td ? unit_type_get_class_id(td) : -1, x = d->tg[k].at.x / AD_CELL, y = d->tg[k].at.y / AD_CELL;
        if ((!class_is_building(c)) || x < 0 || y < 0 || x >= AD_CELLS || y >= AD_CELLS) continue;
        if (cv[x][y] <= 0 || d->tg[k].v > d->tg[ci[x][y]].v) ci[x][y] = (short)k;
        cv[x][y] += d->tg[k].v;
    }
    if (pend != 2 && nr) {   // a place beyond its bombers' reach none, the others less the danger there
        ivec2 f0 = iv2(0, 0); float rmax = 0;
        for (int i = 0; i < nr; i++) { ivec2 p = dct_start(d, ready[i]); f0.x += p.x; f0.y += p.y; float r = as_reach(idx, ready[i], 0); if (r > rmax) rmax = r; }
        f0.x /= nr; f0.y /= nr;
        for (int x = 0; x < AD_CELLS; x++)
            for (int y = 0; y < AD_CELLS; y++) {
                if (cv[x][y] <= 0) continue;
                ivec2 at = d->tg[ci[x][y]].at;
                int in = 0;
                for (int i = 0; i < nr && !in; i++) in = sqrtf((float)ivec2_dist2(dct_start(d, ready[i]), at)) + (float)AS_REACH_PAD <= rmax;
                if (!in) { cv[x][y] = 0; continue; }
                float L = dct_sortie(d, f0, at, f0, AD_OVER_S) * AD_MARGIN / (d->maxhp > 1 ? d->maxhp : 1.0f), cap = AD_LOSS_MAX * (float)nr;
                if (cv[x][y] > AD_BRINGS * (float)nr) cv[x][y] = AD_BRINGS * (float)nr;
                cv[x][y] = L > cap ? cv[x][y] * 0.001f : cv[x][y] - L * (float)d->cost;
                if (cv[x][y] <= 0) cv[x][y] = 0.001f;   // (weighed last: dct_ev knows it better)
            }
    }
    while (pend != 2 && nc < AD_CANDS + 1) {
        int bx = -1, by = -1;
        for (int x = 0; x < AD_CELLS; x++)
            for (int y = 0; y < AD_CELLS; y++) if (cv[x][y] > 0 && (bx < 0 || cv[x][y] > cv[bx][by])) { bx = x; by = y; }
        if (bx < 0) break;
        cv[bx][by] = 0;
        ivec2 at = d->tg[ci[bx][by]].at;
        int own = 0;   // the force's own, the door
        for (int k = 0; k < nc && !own; k++) own = (cand[k].push || cand[k].w == AT_DOOR_W) && ivec2_dist2(at, cand[k].at) <= AS_R * AS_R;
        if (own) continue;
        cand[nc].at = at; cand[nc].w = 1.0f; cand[nc].push = 0; nc++;
    }
    // the bombers ready, the soundest first, and where they fly from
    for (int i = 1; i < nr; i++)
        for (int j = i; j > 0 && unit_get_hp(ready[j]) > unit_get_hp(ready[j - 1]); j--) { ee_unit *t = ready[j]; ready[j] = ready[j - 1]; ready[j - 1] = t; }
    ivec2 from = iv2(0, 0);
    for (int i = 0; i < nr; i++) { int pk = dct_port(d, ready[i]); ivec2 p = pk >= 0 ? d->port[pk] : unit_get_tile(ready[i]); from.x += p.x; from.y += p.y; }
    if (nr) { from.x /= nr; from.y /= nr; }
    else if (d->nport) from = d->port[0];
    int bc = -1, bn = 0, nmin = 0, bnd = 0, bmust = 0, bwk = 0, bwmax = 0;
    float bev = 0, blost = 0, bdmg = 0, bval_ev = -1.0e9f, bwe = 0, bw0 = 0;   // (bw..: the chosen wing's best with an escort, for the log)
    int push_far = 0;
    for (int c = 0; c < nc; c++) {
        ivec2 fc = from; int any, nrc = dct_within(d, idx, ready, nr, nb ? bomb[0] : NULL, cand[c].at, rc, &fc, &any);
        if (!any) { s->far_wing++; if (cand[c].push) as_far_push(s, cand[c].at, now); else if (!push_far) as_far(s, cand[c].at, now); push_far |= cand[c].push; continue; }   // THE BOMBER'S REACH: from none of its Airports
        int nj = dct_prep(pl, idx, &cand[c], shoot, fc, aa, &na, tg, &nt, bombs, hps, worth, gk);
        if (!nj) { if (cand[c].push && shoot >= 0) s->sh[shoot].t = 0; continue; }   // nothing left at the shooters' spot: the next
        float lost = 0, dmg = 0, hsum = 0;
        struct wm_fit *wf = pf;
        int ndmax = pend == 2 ? pnd : wm_fit_at(idx, d, cand[c].at, &wf);   // THE WINGMEN it could take here
        if (cand[c].push && pend != 2)   // the training: the fewest sound ones that would be a gain here
            for (int n = 1; n <= AF_WING_MAX && !nmin; n++) if (dct_ev(d, na, nt, bombs, hps, worth, gk, n, d->maxhp, cand[c].w, alloc, &lost, &dmg, NULL, 0) > 0) nmin = n;
        for (int n = 1; n <= nrc; n++) {
            hsum += (float)unit_get_hp(rc[n - 1]);
            if (n > 6 && n < nrc && n % (n > 16 ? 4 : 2)) continue;   // (every count up to 6, then every second, every fourth, and all of them)
            float ev = pend == 2 ? -1.0e9f : dct_ev(d, na, nt, bombs, hps, worth, gk, n, hsum / (float)n, cand[c].w, alloc, &lost, &dmg, NULL, 0), ev0 = ev;
            int nd = 0, wk = 0;
            float we = -1.0e9f;
            for (int k = pend == 2 ? ndmax : 1; k <= ndmax; k++) {   // with an escort: the fewest with the highest worth (those there, for a wing that waited for them)
                float l2, d2, e2 = dct_ev(d, na, nt, bombs, hps, worth, gk, n, hsum / (float)n, cand[c].w, alloc, &l2, &d2, wf, k);
                if (e2 > we) { we = e2; wk = k; }
                if (e2 > ev && e2 > ev0 * WM_GAIN) { ev = e2; nd = k; lost = l2; dmg = d2; }
            }
            if (ev > bval_ev) bval_ev = ev;
            if (ev <= bev) continue;
            bev = ev; bc = c; bn = n; blost = lost; bdmg = dmg; bnd = nd; bmust = ev0 <= 0; bwk = wk; bwmax = ndmax; bwe = we; bw0 = ev0;
        }
    }
    s->best_ev = bval_ev;
    if (pend != 2 && nc && cand[0].push && !push_far) { s->needed = nmin ? nmin : AF_WING; s->need_t = now ? now : 1; }   // (beyond its Airports' reach: no wing trained for it)
    if (bc < 0 && pend == 2) { wm_cancel(pl, idx, now, "the wing no gain any more"); return; }
    if (bc < 0) {
        s->waits++;
        if (!s->ev_log || now - s->ev_log >= 60000) {
            s->ev_log = now ? now : 1;
            ar_log(idx, now, "air force: no wing - no position a gain for the %d bombers ready (best %.0f; %d positions, the force's %s; %d bombers in all, %d on runs, anti-air known %d)", nr, bval_ev, nc,
                   nc && cand[0].push ? "weighed" : "none", nb, har_out, d->n);
        }
        dct_runs(pl, idx, s, idle, ni, now);
        return;
    }
    // the launch: each target its share, the rest spread over them, the anti-air first
    int any; dct_within(d, idx, ready, nr, NULL, cand[bc].at, rc, &from, &any);
    struct wm_fit *wf = pf;
    if (bnd && pend != 2) {   // THE WINGMEN: its escort taken now - the wing waits for them in its Airports, or goes first where its way is the longer one
        int r = wm_fit_at(idx, d, cand[bc].at, &wf) >= bnd ? wm_begin(pl, idx, d, wf, cand[bc].at, cand[bc].w, cand[bc].push, bnd, bmust, from, !as_flying(rc[0]), now) : -1;
        if (r == 1) {
            ar_log(idx, now, "air force: a wing of %d at %d,%d waits for its %d escorts (%.0f gain with them, %s)", bn, cand[bc].at.x, cand[bc].at.y, bnd, bev, bmust ? "none without" : "less without");
            return;
        }
        if (r < 0) { bnd = 0; wf = NULL; if (bmust) return; }   // (none taken: the wing as it is without them, where that is a gain)
    }
    int nj = dct_prep(pl, idx, &cand[bc], shoot, from, aa, &na, tg, &nt, bombs, hps, worth, gk);
    float lost, dmg, hsum = 0;
    for (int i = 0; i < bn; i++) hsum += (float)unit_get_hp(rc[i]);
    dct_ev(d, na, nt, bombs, hps, worth, gk, bn, hsum / (float)bn, cand[bc].w, best_alloc, &lost, &dmg, bnd ? wf : NULL, bnd);
    int sent = 0, ntgt = 0, naa = 0, i = 0, given = 0;
    for (int j = 0; j < nj; j++) { given += best_alloc[j]; ntgt += best_alloc[j] > 0; naa += j < na && best_alloc[j] > 0; }
    for (int j = 0; given < bn && ntgt; j = (j + 1) % nj) if (best_alloc[j] > 0) { best_alloc[j]++; given++; }
    for (int j = 0; j < nj; j++)
        for (int m = 0; m < best_alloc[j] && i < bn; m++, i++) {
            ee_unit *u = rc[i], *t = j < na ? aa[j].u : tg[j - na].u;
            int e = as_held_at(s, unit_get_serial(u));
            if (e < 0) continue;
            if (sqrtf((float)ivec2_dist2(dct_start(d, u), unit_get_tile(t))) > as_reach(idx, u, 0)) { s->far_tg++; continue; }   // THE BOMBER'S REACH: this one of the position's
            if (!cl_take(u, CLP_TASK, CLW_BOMBERS, AF_RUN_MS)) continue;
            if (!as_order(u, goal_attack(u, t))) { cl_end(u, CLW_BOMBERS); continue; }
            s->held[e].tgt = unit_get_serial(t); s->held[e].t = s->held[e].t0 = now ? now : 1;
            s->held[e].ttype = (short)unit_type_id(t); s->held[e].pred = dmg / (float)bn;
            sent++;
        }
    if (!sent) { if (bnd) wm_cancel(pl, idx, now, "none of the wing's bombers took its order"); return; }
    if (pend == 2) wm_launched(idx, now);
    s->waves++; s->sent += (unsigned)sent; s->wing_out = 1; s->ev_launch++;
    s->wing_pos = cand[bc].at; s->wing_push = cand[bc].push;
    ar_log(idx, now, "air force: a wing of %d at %d,%d by its worth (%s) - %.0f gain, %.1f bombers lost expected (damage %.0f in all, %.0f hp each) - %d targets, %d of them anti-air (%d bombers in all), %d escorts (%d ready for here; the worth with %d: %.0f, without %.0f)",
           sent, cand[bc].at.x, cand[bc].at.y, cand[bc].push ? pend != 2 && shoot >= 0 ? "the shooters" : "the force's position" : "enemy buildings", bev, blost, bdmg, hsum / (float)bn, ntgt, naa, nb, bnd, bwmax, bwe > -1.0e8f ? bwk : 0, bwe > -1.0e8f ? bwe : 0.0f, bw0);
    // the rest to the small runs
    int nr2 = 0, ni2 = 0;
    for (int k = 0; k < nr; k++) { int e = as_held_at(s, unit_get_serial(ready[k])); if (e >= 0 && !s->held[e].tgt) ready[nr2++] = ready[k]; }
    for (int k = 0; k < ni; k++) { int e = as_held_at(s, unit_get_serial(idle[k])); if (e >= 0 && !s->held[e].tgt) idle[ni2++] = idle[k]; }
    dct_runs(pl, idx, s, idle, ni2, now);
}
internal void airstrike_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    struct as_st *s = &g_as[idx];
    if (!ar_on(pl, idx) && (!pl || is_vanilla(pl) || GAME_AI(idx))) return;
    if (s->t && now >= s->t && now - s->t < AS_EVERY) {
        if (PV(idx, g_v_air_strike, AS_ON) && (now < s->home_t || now - s->home_t >= AD_HOME_EVERY)) { s->home_t = now; dct_home(pl, idx, s, now); }   // THE WAY HOME
        if (PV(idx, g_v_air_strike, AS_ON)) wm_tick(pl, idx, s, now);   // THE WINGMEN
        return;
    }
    if (now < s->t) memset(s, 0, sizeof *s);
    s->t = now ? now : 1;
    int shoot = as_shooters(idx, s, now);
    if (!PV(idx, g_v_air_strike, AS_ON) || current_epoch(pl) + 1 < 10) return;   // no bombers before World War I
    if (g_log && g_autotest && (!s->log_t || now - s->log_t >= 60000)) {
        s->log_t = now ? now : 1;
        fprintf(g_log, "# air force: P%u at %.1f min: %d bombers held, %u trained, %u airports queued, %u waves (%u bombers sent), %u launches waited for more, %u targets given up | "
                "idle %.1f of %.1f bomber-minutes held, %u lost (%u on lone runs), lone runs %u (%u bombers, %u targets down), %u looks with none undefended, %u called back | "
                "beyond the bombers' reach (%d; of %.0f tiles): %u targets passed over, %u looks with a flight free and only such, %u of the wing's positions, the last at %d,%d %.1f min ago; Airports moved up for it (%d) %u, %u looks with no centre of its nearer (%u: a nearer one's territory has its Airport)\n",
                idx, now / 60000.0, s->nh, s->trained, s->airports, s->waves, s->sent, s->waits, s->gave_up,
                s->idle_looks * (AS_EVERY / 60000.0), s->held_looks * (AS_EVERY / 60000.0), s->lost, s->lost_har, s->har_runs, s->har_sent, s->har_down, s->har_none, s->har_back,
                PV(idx, g_v_as_reach, 1), as_reach_held(idx, s), s->far_tg, s->far_looks, s->far_wing, s->far_at.x, s->far_at.y, s->far_t ? (now - s->far_t) / 60000.0 : -1.0, PV(idx, g_v_bd_ap_fwd, g_bd_ap_fwd_on), g_bd[idx].ap_fwds, g_bd[idx].ap_fwd_none, g_bd[idx].ap_fwd_taken);
        {
            const struct dct_st *d = &g_dct[idx];
            int np = 0; float at1 = 0, all = 0;
            for (int o = 0; o < PLAYER_SLOTS; o++) { np += g_ports_known[idx][o]; at1 += d->nf[o]; all += d->nall[o]; }
            fprintf(g_log, "# bomb targets: P%u at %.1f min: %d targets, %d guns, %d Airports known; fighters known %.0f, at one place %.1f, their fire expected %.0f, taken %.0f, reckoned x%.2f\n",
                    idx, now / 60000.0, d->ntg, d->n, np, all, at1, g_fight_obs[idx].raw, g_fight_obs[idx].taken, d->fight_k);
        }
        fprintf(g_log, "# bombers: P%u at %.1f min: lost %u: wing %u, lone runs %u, called home %u, in the air otherwise %u, in an Airport %u | "
                "sorties %u, back with damage %u, damage taken %.0f (expected %.0f), repaired %.0f | called home %u, went on with no way home %u | targets down %u anti-air, %u buildings, %u units, worth %u | "
                "wings by worth %u, the best worth now %.0f | the guns' fire on bombers in the air: expected %.0f, taken %.0f (expected of guns seen %.0f - in their own range %.0f -, remembered %.0f, assumed %.0f, where lost %.0f) | counter-fire asked %u, runs %u (%u bombers), shooters down %u, worth %u\n",
                idx, now / 60000.0,
                s->lost, s->lost_wing, s->lost_har, s->lost_home, s->lost_air, s->lost_ground, s->sorties, s->dmg_back, s->dmg_taken, s->dmg_pred, s->repaired,
                s->called_home, s->doomed_on, s->down_aa, s->down_bld, s->down_unit, s->down_val, s->ev_launch, s->best_ev, s->obs_pred, s->obs_taken, s->obs_k[0], s->obs_k[4], s->obs_k[1], s->obs_k[2], s->obs_k[3], s->cf_asked, s->cf_runs, s->cf_sent, s->cf_down, s->cf_val);
        fprintf(g_log, "# bomber fire: P%u at %.1f min: taken %.0f, expected %.0f (before the factor %.0f, the factor now %.2f), taken where none expected %.0f | by fighters %.0f, buildings known %.0f, not %.0f, land units known %.0f, not %.0f, other %.0f, none %.0f\n", idx, now / 60000.0,
                s->obs_taken, s->obs_pred, s->obs_raw, g_dct[idx].fire_k, s->obs_nopred, s->obs_by[0], s->obs_by[1], s->obs_by[2], s->obs_by[3], s->obs_by[4], s->obs_by[5], s->obs_by[6]);
        char wl[200];
        wm_line(idx, wl, sizeof wl);
        fprintf(g_log, "# wingmen: P%u at %.1f min: %s\n", idx, now / 60000.0, wl);
    }
    as_types();
    // HELD: every bomber the mod's; the dead out of the list
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    static ee_unit *bomb[AS_BOMBERS];
    int nb = 0, m = 0;
    for (int k = 0; k < g_as_nt; k++) {
        uint8_t *q = type_list(um, g_as_types[k]);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && nb < AS_BOMBERS; j++) {
            ee_unit *u = deque_at(q, f + j);
            if (u && unit_alive(u) && unit_get_owner(u) == pl) bomb[nb++] = u;
        }
    }
    for (int k = 0; k < s->nh; k++) {
        ee_unit *u = unit_by_id((unsigned)s->held[k].id);
        if (unit_same(u, s->held[k].id) && unit_alive(u) && unit_get_owner(u) == pl) {
            if (unit_on_map(u)) s->held[k].at = unit_get_tile(u);
            s->held[m++] = s->held[k];
            s->held_looks++; s->idle_looks += !unit_get_goal(u);   // idle: no goal at the look (landed - rearmed, repaired or waiting)
            // THE DOCTRINE's books (every player): a sortie from the look it is out of its Airport to the look it is back in
            // one - the damage it took and was expected to, back with damage; the hit points repaired while it stands there
            __typeof__(s->held[0]) *h = &s->held[m - 1];
            int hp = unit_get_hp(u), in = !unit_on_map(u), mx = unit_type_hp_max(unit_get_type_data(u), unit_get_stats(u));
            if (!in && !h->out) { h->out = 1; h->hp0 = h->hp_last > 0 ? h->hp_last : hp; s->sorties++; }
            else if (in && h->out) {
                h->out = 0; h->nohome = 0;
                if (hp < h->hp0) { s->dmg_taken += (float)(h->hp0 - hp); if (hp * 20 < mx * 19) s->dmg_back++; }
                s->dmg_pred += h->pred; h->pred = 0;
            } else if (in && h->hp_last > 0 && hp > h->hp_last) s->repaired += (float)(hp - h->hp_last);
            if (in || !unit_get_goal(u)) h->home2 = 0;
            h->landed = (uint8_t)in; h->hp_last = hp;
            // NO MORE THEFT: a bomber on any task of the air force's is its own (claims.c)
            if (h->tgt || h->har || h->home2 || (h->out && unit_get_goal(u))) cl_take(u, CLP_TASK, CLW_BOMBERS, 3 * AS_EVERY);
            else cl_end(u, CLW_BOMBERS);
        } else {
            s->lost++; s->lost_har += s->held[k].har;
            if (s->held[k].landed) s->lost_ground++;
            else if (s->held[k].home2) s->lost_home++;
            else if (!s->held[k].har) { if (s->held[k].tgt) s->lost_wing++; else s->lost_air++; }
            if (s->held[k].har) {   // and the nearest anti-air there (what it knew of it: seen)
                int ad = -1, at = -1, as = 0;
                for (struct grid_it it = grid_it_box(s->held[k].at.x, s->held[k].at.y, 16, 1); grid_it_next(&it); ) {
                    ee_player *o = unit_get_owner(it.u);
                    if (!o || !is_enemy(pl, o) || !unit_alive(it.u) || !ah_aa(it.td)) continue;
                    int d = (int)ivec2_dist2(unit_get_tile(it.u), s->held[k].at);
                    if (ad < 0 || d < ad) { ad = d; at = unit_type_get_id(it.td); as = seen_by(it.u, pl); }
                }
                ar_log(idx, now, "air force: a bomber on a lone run lost - last seen at %d,%d, its target at %d,%d, %.1f min after it went; the nearest anti-air there type %d at %d tiles (seen %d)",
                       s->held[k].at.x, s->held[k].at.y, s->held[k].tat.x, s->held[k].tat.y, (now - s->held[k].t0) / 60000.0, at, ad < 0 ? -1 : (int)sqrtf((float)ad), as);
            }
            for (int j = 0; s->held[k].har && j < 2; j++) {   // THE LONE RUNS: shot down by something it didn't know of - kept clear of for AH_MEM
                s->flak[s->flak_i].at = j ? s->held[k].tat : s->held[k].at; s->flak[s->flak_i].t = now ? now : 1;
                s->flak_i = (s->flak_i + 1) % AH_FLAK;
            }
        }
    }
    s->nh = m;
    for (int i = 0; i < nb; i++) {
        int id = unit_get_serial(bomb[i]);
        if (as_held_at(s, id) >= 0 || s->nh >= AS_BOMBERS) continue;
        if (!unit_get_ai_held(bomb[i])) player_hold_unit(pl, bomb[i]);
        memset(&s->held[s->nh], 0, sizeof s->held[0]);
        s->held[s->nh].id = id; s->held[s->nh].at = unit_get_tile(bomb[i]); s->held[s->nh].hp_last = unit_get_hp(bomb[i]); s->held[s->nh].landed = !unit_on_map(bomb[i]); s->nh++;
        if (s->asked > 0) s->asked--;   // one of those asked for is out
    }
    dct_scan(pl, idx, s, bomb, nb, now);   // THE DOCTRINE's picture of the anti-air
    af_train(pl, idx, s, nb, now);
    ah_watch(pl, s);
    dct_wing(pl, idx, s, bomb, nb, shoot, now);   // THE VALUE WING
}
internal void af_request(ee_player *pl, ee_unit *u, uint32_t now) {   // counterfire.c: a shooter to strike, if the air force finds a run at it worth it
    unsigned idx = pslot(player_get_index(pl));
    struct as_st *s = &g_as[idx];
    if (!u || !PV(idx, g_v_air_strike, AS_ON)) return;
    int id = unit_get_serial(u);
    for (int k = 0; k < 16; k++) if (s->cf[k].u == u && s->cf[k].id == id) { s->cf[k].t = now ? now : 1; return; }
    s->cf[s->cf_i].u = u; s->cf[s->cf_i].id = id; s->cf[s->cf_i].t = now ? now : 1; s->cf_i = (s->cf_i + 1) & 15;
    s->cf_asked++;
}
internal void airstrike_new_game(void) { memset(g_as, 0, sizeof g_as); for (int i = 0; i < PLAYER_SLOTS; i++) list_free(g_dct[i].tg); memset(g_dct, 0, sizeof g_dct); memset(g_fight_obs, 0, sizeof g_fight_obs); memset(g_ports_known, 0, sizeof g_ports_known); memset(g_at_door, 0, sizeof g_at_door); g_as_nt = -1; wingmen_new_game(); }
internal void airstrike_install(const char *autotest_ini) {
    g_bd_ap_fwd_on = g_set_ai[1].airport_forward;   // build.c THE AIRPORTS MOVE UP
    if (autotest_ini) {
        g_v_air_strike = ini_int("autotest", "v_air_strike", -1, autotest_ini);
        g_v_as_reach = ini_int("autotest", "v_bomber_reach", -1, autotest_ini);
        g_v_atomic = ini_int("autotest", "v_atomic", -1, autotest_ini);
        g_v_atomic_mass = ini_int("autotest", "v_atomic_mass", -1, autotest_ini);
        g_v_atomic_fleet = ini_int("autotest", "v_atomic_fleet", -1, autotest_ini);
        g_v_bomb_guard = ini_int("autotest", "v_bomb_guard", -1, autotest_ini);
        g_v_wingmen = ini_int("autotest", "v_wingmen", -1, autotest_ini);
        g_v_bd_ap_fwd = ini_int("autotest", "v_airport_forward", -1, autotest_ini);
    }
    if (g_log) fprintf(g_log, "# air force: %d (variant %d)\n", AS_ON, g_v_air_strike);
}
