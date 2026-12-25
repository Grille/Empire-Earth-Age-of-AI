// THE ATOMIC BOMBERS ([autotest] v_atomic; AT_ON, airstrike.c - ON since 2026-12-14, the player's call after the decoys:
// "Turn it on"; MEASURED below - the rules hold, no gain to show against AIs). The player, 2026-12-13: "the ai
// dosnt use atomic bomber at all for now, any ideas? they are height coast and are esialy shot down, and can cause
// severe friendly fire if used stupidly" - the air force left them out (airstrike.c HELD: "not the atomic ones") and
// nothing trained one. One bomb (tests/probes/atomic_blast.eeai, a B-29: 700 gold and 700 iron, 750 hit points) takes
// everything whose middle lies within its type's area of its target's middle - 3 tiles: the enemy's Houses at 0 and 3
// tiles gone, the one at 6 whole; its owner's own House at 3 tiles and Marine at 2 gone too, the Marine at 4 whole (the
// game's 0x61DAE6: every unit there but projectiles, its owner's own by the type's share, anybody else's in full; an
// aircraft in the air takes nothing of it - 2026-12-14: stats vs a P-51 factor 0, eight of them circling over a
// target, one half a tile from its middle, whole after the bomb) - and the bomber flies home and is armed again: at its
// next take-off, not in its Airport (2026-12-14, a B-29 back from its bomb: ammunition 0 for the 3 minutes it stood in
// its Airport, 1 on the map when it was sent out again, the second bomb dropped - until then at_ready asked for a bomb
// aboard and a bomber flew one in its life). So not a wing's bomber but one planned strike a sortie:
// - THE TARGET (every AT_EVERY, at_scan): what the bomb takes of the enemy's worth it sees (the doctrine's prices,
//   dct_worth: a building 100 more, a citizen 120; what it only damages AD_PARTIAL of the share; no walls, nothing in
//   the air) summed by AT_CELL cell, and in the AT_CANDS cells worth most with their neighbours every unit there tried
//   as the target: the blast's worth round it, and its own side in it - any unit or building of its own or of a
//   player it is not at war with within the blast and AT_SAFE tiles more (a building AT_SAFE_BLD; no aircraft: the
//   bomb takes none): no target. A building before a unit as the blast's middle (a unit's blast counts AT_STILL when
//   the middle is picked: it walks, and the bomber after it), never a citizen (2026-12-14: 7 of 9 sorties at a walking
//   citizen turned home, the blast gone from round it) nor what belongs to nobody (an eagle). ARMIES AND FLEETS are
//   targets as buildings are, by their prices (tests/probes/atomic_field.eeai, 2026-12-14, twice: four Bismarck
//   Battleships on a lake 59 tiles from the Airport - stats vs: 8800 a shot at one, 2200 at a Cruiser of 2300 hit
//   points, 1040 at a Sherman Tank - gone with one bomb, 2000 of 2000, the bomber home whole; twelve Sherman Tanks
//   35 tiles from their Capitol, the blast worth 2400: ordered at once, their AI walked them home under its guns in
//   the bomber's minute on the way, and it turned home with its bomb, its hit points) - the minute's line says of the
//   best blast that is mostly soldiers or ships what keeps a bomber from it.
// - WORTH IT: a bomber it has flies at a blast worth AT_GO_X its price or more (it comes back: the price is no cost of
//   the sortie, but below that the wing's bombs do it cheaper); one is BOUGHT only for a blast worth AT_BUY_X its
//   price, in an Airport's reach, that it would survive now: as many as there are such targets, at most AT_MAX,
//   never kept in stock for none; the wish for one lasts AT_WANT_MS while a target worth a sortie is left. (Three
//   prices, as first planned, no blast is worth: 3.5 tiles hold few buildings - 2026-12-13, 3 games of 4 AIs from the
//   Atomic Age, 60 min, what one AI knew of the others' land a minute: the best blast 850 to 3500 against a B-29's
//   1400, mostly 1500 to 2500; at two prices one was wanted at 3 looks of 180 and none bought - the worth was below
//   it again a minute later. And none is bought for a target behind guns the wing might open: in those games every
//   blast worth a sortie lay in a gun's reach from minute 26 on, the one bomber bought so - at 40 min, 6 bombers in
//   the wing - stood 20 minutes, THE DOOR asked for at 164 looks: the wing found no gain at those guns either.)
//   Its price is saved for as the army's dear units are (savings.c, the pool SV_AIR: held from the soldiers' and the
//   warships' orders), the order the air force's own (priority.c S_ORDER); an Airport asked for when it has none.
// - IT GETS THERE (the bombers' rule, airstrike.c THE DOCTRINE: THE PICTURE's guns and fighters reckoned at the
//   atomic bomber's type, speed and hit points - at_picture - and at a gun's whole fire: the wing's AD_HIT is a gun's
//   fire shared among many bombers, the one bomber takes every shot - 2026-12-13, a B-29 on its run at a House with
//   one gun 3 tiles from it, twice each: an 88mm AA Gun (the game's numbers, stats vs: 60 a shot, every second) 60
//   hit points every second from 7 tiles out (9 with its range improved), the bomber down 3 s after its bomb; a Flak
//   Halftrack (100 a shot every 2 s) 100 every 2 s - AT_HIT 1; and it turns home within 2 tiles of its target, 12 s
//   near it: AT_OVER_S): the
//   damage on the way there, over the target and home x
//   AD_MARGIN with AD_RESERVE of its hit points left must stay below its hit points, a gun assumed where the target's
//   ground wasn't looked at. The way: straight, or round by one of 8 points AT_WP_R tiles off the target where that
//   takes AT_WP_GAIN less damage, within its flight's reach - out by it and home by it. A gun AT_BLAST_IN inside the
//   blast is gone with the bomb: its fire counts on the way in and AT_BLAST_S after, not on the way out (2026-12-14, a
//   House with one 88mm gun 2 tiles from it: the plan 425, the lone B-29 took 400 of its 750, the bomb 1780 of 1780).
//   It can't: it waits, and the target is THE DOOR the value wing weighs (airstrike.c dct_wing) - the bombers at the
//   guns first, where that is a gain for them, the atomic bomber through once the picture lets it.
// - THE DECOYS (the player, 2026-12-14: "sending some cheap figters before it too draw fire is a good tactic"). What
//   a gun does (the game's code): without a target it looks for one every few seconds (the unit's scan_ms: up to 4.3 s
//   seen between two looks; find_target 0x62EBD2 -> the scorer 0x6399CA with dbaiunittargeting.dat's row of its weapon
//   - Long Range: in its range 50, attacking it 10, slower 4, of shorter range 4, good enough 15) and takes the first
//   enemy aircraft it comes upon in its range - any one there is good enough, no weighing of bomber against fighter -,
//   stays on it until it is down or gone, and looks again at once then. So a fighter in a gun's range at its look,
//   the bomber not yet, has that gun as long as it lives: an 88mm gun does 25 a shot (30 improved) every second to a
//   P-51 of 550 to 714 hit points - about 20 s a gun and fighter, half that under two guns (MEASURED: 4 P-51s over a
//   House with one gun, the bomber in after them: bombed, home with 750 of 750; the bomber in first or with them: the
//   gun on the bomber; 3 guns: all on one fighter, down in 7 s, then on the bomber). The plan (at_fit): the fewest of
//   its ready fighters in an Airport (one type's, at most AT_DECOYS, whole, within their flight of the target) with
//   which the bombers' rule holds - a gun that reaches AT_DECOY_ORBIT round the target is theirs (at_covered): on a
//   decoy until it is down (AT_DECOY_LIFE of its hit points by those guns' fire at it, AT_DECOY_SHOT of it before the
//   bomber is there), after j of n down the bomber one of the n - j + 1 it may find (at_reckon) - and the blast is
//   worth AT_DECOY_X the fighters it expects to lose; such a sortie flies straight. The timing is by where the planes
//   are and head, not by reckoned take-offs (an Airport sends up one plane at a time, a bomber flies along its runway
//   and turns - 9 to 18 s -, a fighter at its point circles: the bomber ordered 7 s after its 3 decoys by a plan was
//   42 s to 7 tiles from its target, the decoys down before it was there - three games of three): the decoys gather
//   at a point AT_STAGE beyond their guns' reach on the bomber's way in (at_stage; nearer where its way is short),
//   the bomber waits in its Airport until they are in the air where its way is no longer than theirs, and each decoy
//   goes in over the target when the bomber, heading for its target (at_turn_s), is as far from those guns' reach as
//   it - its turn counted - and AT_DECOY_LEAD more: a look of every gun (at_decoys, every AT_WATCH). THE LAST LOOK's
//   own: a decoy lost before the bomber is in, none under the guns when it is AT_EDGE from their reach, a gun whose
//   reach it comes into on no decoy (at_drawn: the gun's own attack - it would take the bomber at its next look; with
//   4 s of lead and no such look one bomber of seven went in beside its decoy and was lost), or all down while its
//   bomb is aboard - it turns home ("its decoys not over the target") and flies again; they fly home when it is out
//   of those guns' reach.
// - THE ESCORT: enemy fighters known at the target's owner - up to AT_ESCORT of its ready air fighters go with it to a
//   point AT_ESCORT_OFF tiles short of the target (airguard.c sw_escort: against fighters on its way, not the guns'
//   decoys).
// - THE LAST LOOK (every AT_WATCH while one is out): its target gone or taken into a building, the plane after
//   something else than its target (a plane picks its next by itself), its own side within the blast and
//   AT_SAFE_LAST from AT_LAST_D tiles out, the blast no longer worth AT_KEEP_X its price, or its hit points no longer
//   enough for the rest of the sortie (airstrike.c THE WAY HOME's rule) - it turns home with its bomb (EEMReturnToBase)
//   and flies again. Out AT_RUN_MS: home. A game loaded with one in the air and no record of it: home.
// "# atomic:" at each order, drop, turn and loss, and a line a minute: the bombers it has, the best target and what
// keeps a bomber from it, sorties, bombs dropped with the worth they took (the blast's worth before less AT_TALLY_MS
// after), turned home by why, lost (with the bomb), and its own side's units in a blast when the bomb fell - none, if
// the rules hold.
// MEASURED 2026-12-13. The rules, tests/probes/atomic_strike.eeai (an outpost of nine Houses beyond the guns, a
// House of its own 7 tiles off, a second one put 4 tiles off while the bomber flies in): the target picked leaves
// its House out, the bomber turns home with its bomb for the second House 10 tiles out, the next sortie's bomb takes
// the nine Houses (1710 of 1710), none of its own side's units in a blast, the bomber back unhurt both times. What
// comes of it in a game - Continental, 4 AIs from the Atomic Age, air_rich.eeai (3000 of each at 10, 25 and 40 min),
// 60 min, one AI with it, 3 seeds a round: round 1 (the bar at 3 prices) and 2 (2 prices) no bomber; round 3 (1.5
// prices, the wish lasting, bought for a target behind guns too) 1 bomber in 3 games, at 40 min, no sortie in the 20
// minutes left. A blast worth a sortie it could reach unharmed was known between minutes 14 and 28 of 2 of the 3
// games (1450 to 2345: buildings at the edge of a young base) - its money was not there then (savings begun 3 and 4
// times, out of reach or stalled) -, from then on every such blast lay in a gun's reach: an AI rings what it owns
// with anti-air once aircraft fly (8 to 11 guns known of each), one gun is 160 and the bomber 1400. With the others'
// anti-air taken out by a script every 20 s (about 330 units a game) the same: the guns it remembers and the fighters'
// cover keep it out. So no gain to show against AIs, and none bought to lose: what it is for is a player who leaves
// land worth a blast without a gun - on when that is wanted, or when the bombers' wing or the army opens the guns
// (THE DOOR asked at 164 looks of that one game, the wing found no gain there).
// MEASURED 2026-12-14, THE DECOYS, tests/probes/atomic_decoys.eeai (an outpost of seven Houses with two 88mm guns in
// the blast, 24 tiles from an Airport with the bomber and 3 to 6 P-51s; alone the plan says 1566 of its 750 hit
// points: "the guns on the way"). The decoys in 4 s ahead of the bomber, 7 games: the bomb took the outpost with both
// guns in six (1850 of 1850), the bomber home whole in four and 84 short in two, 2 decoys lost of 16 - and in the
// seventh a gun's look came with bomber and decoy both in its range: 60 a second from 9 tiles out, the bomber lost
// after its bomb. Then a gun's look ahead (AT_DECOY_LEAD) and each gun asked before the bomber is in its reach, 6
// games: the bomb took the outpost in five, the bomber home in all six - whole in two, 290 to 300 short in three (a
// decoy down 3 s before the bomb, one gun on the bomber until it fell; the plan expected 320 to 410), 60 short in
// the one that turned home 0.8 tiles from a gun on nothing -, 4 decoys lost of 17. What decoys do not open: a ring
// of 8 to 11 guns as the AIs build it - under their fire a fighter lasts seconds, and the blast is not worth the
// fighters. ON the same day by the player's call ("Turn it on"): what it adds in whole games was not measured then.
#define AT_EVERY 5000
#define AT_WATCH 250
#define AT_N 32          // bombers it keeps track of (THE MASS: ATM_MAX of them a strike's)
#define AT_MAX 2
#define AT_BUY_X 1.5f
#define AT_WANT_MS 180000
#define AT_GO_X 1.0f
#define AT_KEEP_X 0.5f
#define AT_SAFE 8.0f
#define AT_SAFE_BLD 1.0f
#define AT_SAFE_LAST 3.0f
#define AT_LAST_D 10.0f
#define AT_RUN_MS 300000
#define AT_CELL 4
#define AT_CELLS (600 / AT_CELL + 1)
#define AT_CANDS 12
#define AT_STILL 0.85f
#define AT_WP_R 18
#define AT_WP_GAIN 0.8f
#define AT_WP_NEAR 5.0f
#define AT_ESCORT 4
#define AT_ESCORT_OFF 9.0f
#define AT_ESCORT_MS 20000
#define AT_TALLY_MS 8000
#define AT_HIT 1.0f      // of a gun's shot a reload what lands on the one bomber: all of it (the wing's AD_HIT shares a gun's fire among many)
#define AT_OVER_S 12.0f  // seconds over its target: the run in, the bomb, its turn within 2 tiles of it
#define AT_BLAST_IN 0.5f  // a gun this far inside the blast is gone with the bomb: no fire from it after
#define AT_BLAST_S 2.0f   // ... but for these seconds past the bomber's target: the bomb falls
#define AT_DECOYS 6           // THE DECOYS: fighters a sortie at most
#define AT_SCAN_S 5.0f        // a gun without a target looks for one this often (the longest seen between two looks: 4.3 s)
#define AT_DECOY_LEAD (AT_SCAN_S + 1.5f)   // seconds they are in the guns' reach before the bomber: a look of each gun, and THE LAST LOOK's AT_EDGE
#define AT_DECOY_SHOT (AT_DECOY_LEAD - AT_SCAN_S / 2)   // ... of them shot at (a gun's look comes half its wait after they are there)
#define AT_COURSE_S 2.0f      // the bomber is on its course when its turn towards its target takes no longer
#define AT_EDGE 1.0f          // THE LAST LOOK's: this far from the reach of the guns they draw it goes in, or turns
#define AT_STAGE 10.0f        // they gather this far beyond their guns' reach, on the bomber's way in ...
#define AT_STAGE_WAY 0.4f      // ... no further than this share of its way to that reach (a short way: the bomber is on its course late)
#define AT_STAGE_CLEAR 6.0f   // ... and beyond every known gun's
#define AT_STAGE_R 6.0f       // ... kept within this of that point (a plane at its point flies on, 8 tiles and more)
#define AT_STAGE_S 10.0f      // ... and are there this long before they are due in
#define AT_WAIT_S 30.0f       // the bomber waits for them in its Airport their way's time and this
#define AT_DECOY_UP 6.0f      // ... and their take-off: the first's, and each further one's after it (an Airport sends up one plane at a time)
#define AT_DECOY_NEXT 4.0f
#define AT_UP_S 8.0f          // the bomber's take-off: along its runway, then its turn (MEASURED: 9 s before it closed in)
#define AT_DECOY_X 2.0f       // the blast is worth this x the decoys it expects to lose
#define AT_DECOY_LIFE 0.8f    // of a decoy's reckoned life under the guns what the plan counts on
#define AT_DECOY_ORBIT 4.0f   // they circle this far round the target: a gun is theirs when it reaches that far
#define AT_DECOY_IN 8.0f      // a decoy is in place within this of the target
#define AT_DECOY_STAY_S 45.0f // their flight's reach: there, this long over it, and home
#define AT_FREE 32
#define AT_TYPES 8
enum { ATS_IDLE, ATS_OUT, ATS_ATTACK, ATS_BACK, ATS_HOME, ATS_WAIT, ATS_MASS };   // (ATS_MASS: gathering for THE MASS, atomic_mass.c's to watch)
enum { ATW_NONE, ATW_WORTH, ATW_FRIENDS, ATW_REACH, ATW_GUNS, ATW_BUSY, ATW_GO, ATW_N };
internal const char *const k_atw[ATW_N] = { "no target seen", "none worth it", "its own side in the blast", "beyond its reach", "the guns on the way", "no bomber ready", "flown" };
enum { ATA_GONE, ATA_OTHER, ATA_FRIENDS, ATA_WORTH, ATA_HP, ATA_LATE, ATA_LOAD, ATA_DECOYS, ATA_MASS, ATA_N };
internal const char *const k_ata[ATA_N] = { "its target gone", "it went after something else", "its own side in the blast", "the blast no longer worth it", "its hit points",
                                            "out too long", "no record of its sortie", "its decoys not over the target", "its strike called off" };
struct at_bomber {
    int id, tgt, home;                 // its serial, its target's, its Airport's (0 none)
    uint8_t state, out, loaded, wpd;   // ATS_*; seen in the air on this sortie; its bomb aboard at the last look; a way round
    uint8_t mass;                      // one of THE MASS's (atomic_mass.c) until it is back: no rule of the lone sortie's worth or hit points turns it
    uint32_t t0, drop_t, back_t;       // ordered, the bomb gone, turned for the way round home
    ivec2 from, wp;                    // where the sortie starts, the point of the way round
    float tx, ty, worth, last_w;       // its target's middle at the last look, the blast's worth at the order and at the last look
    float dmg0, past; int hp0, hp_seen;       // the damage its plan expected, how far past its target it went after its bomb, its hit points at the order
    int dec[AT_DECOYS]; uint8_t din[AT_DECOYS], ndec, dec_need, dec_sent, in;   // THE DECOYS: their serials, each sent in over the target; those its plan needs, off to their point, the bomber within their guns' reach
    uint32_t go_t, dec_o;              // ATS_WAIT: when it gives up waiting for them; their last order
    ivec2 stage;                       // the point they gather at
    float ein, lb, td;                 // tiles from its target where the reach of the decoys' guns begins, the bomber's way to there from its start, the decoys' seconds from their Airports until in place
};
struct at_plan { ivec2 wp; float ein, lost; };   // a way: round by wp (x -1: straight); with decoys where their guns' reach begins, and the decoys it expects to lose
internal struct at_st {
    uint32_t t, watch_t, log_t;
    struct at_bomber b[AT_N]; int nb;
    int asked; uint32_t asked_t;
    int want_n; uint32_t want_t;         // THE WISH: bombers wanted at the last look that had a target worth buying one for, and when
    int type;                            // the type reckoned with at the last look (-1 none)
    float area, best_w, price; ivec2 best_at; int best_why, ncand;
    float mob_w; ivec2 mob_at; int mob_why; unsigned mob_whys[ATW_N], mob_looks;   // the best blast that is mostly soldiers or ships: an army, a fleet
    unsigned trained, sorties, dropped, back, lost, lost_loaded, escorts, doors, turned[ATA_N], worth_hit, friends_hit, whys[ATW_N];
    unsigned dec_runs, dec_sent, dec_lost;   // sorties with decoys, decoys ordered off, lost
} g_at[PLAYER_SLOTS];
internal struct dct_st g_atd[PLAYER_SLOTS];   // THE PICTURE (airstrike.c) reckoned at its atomic bomber
internal struct { ivec2 at; uint32_t t; int want; } g_at_escort[PLAYER_SLOTS];   // airguard.c sw_escort
internal short g_at_types[AT_TYPES]; internal int g_at_nt = -1;
struct at_cand { ee_unit *u; int id, owner, friends; float x, y, w, mob; };   // (mob: of its worth the soldiers' and ships')
internal void ag_types(void);     // airguard.c: the fighters' types
// THE MASS (atomic_mass.c)
enum { ATMN_BOMB, ATMN_LOST };
internal void atm_watch(ee_player *pl, unsigned idx, struct at_st *s, uint32_t now);
internal int atm_retarget(ee_player *pl, unsigned idx, struct at_st *s, struct at_bomber *b, ee_unit *u, uint32_t now);
internal void atm_note(unsigned idx, int what);
internal int atm_tick(ee_player *pl, unsigned idx, struct at_st *s, struct dct_st *a, ee_unit_type *atd, ee_unit_stats *ast, const struct at_cand *cand, int nc, const uint8_t *cwhy, ee_unit **bomb, int nb, uint32_t now);
internal void atm_train(ee_player *pl, unsigned idx, struct at_st *s, int type, int have, uint32_t now);
internal int ag_fighter(int t);

internal int at_on(ee_player *pl, unsigned idx) {
    return pl && !is_vanilla(pl) && PV(idx, g_v_atomic, AT_ON) && PV(idx, g_v_air_strike, AS_ON) && (ar_on(pl, idx) || !GAME_AI(idx));
}
internal void at_types(void) {
    if (g_at_nt >= 0) return;
    g_at_nt = 0;
    for (int t = 0; t < G_TYPES_N && g_at_nt < AT_TYPES; t++) {
        ee_unit_type *td = type_data(t);
        if (td && unit_type_get_id(td) == t && unit_type_get_family(td) == KIND_ATOMIC_BOMBER && unit_type_get_class_id(td) == CLS_AIRPLANE) g_at_types[g_at_nt++] = (short)t;
    }
}
internal float at_price(ee_player *pl, int type) {
    int c = 0;
    for (int r = 2; r < 7; r++) c += unit_cost(pl, type, r);
    return (float)c;
}
// THE BLAST round x, y: the enemy's worth it takes; *friends its own side's units in it and the margins beyond (self:
// the bomber, not counted)
internal float at_blast(ee_player *pl, unsigned idx, ee_unit_type *atd, ee_unit_stats *ast, ee_unit *self, float x, float y, float r, float safe, int *friends, float *mob) {
    float w = 0, wm = 0;
    int fr = 0;
    for (struct grid_it it = grid_it_box((int)x, (int)y, (int)(r + safe) + 2, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *o = td ? unit_get_owner(u) : NULL;
        int oi = o ? pslot(player_get_index(o)) : 0;
        if (!oi || u == self || !unit_alive(u) || !unit_on_map(u)) continue;
        int c = unit_type_get_class_id(td), t = unit_type_get_id(td);
        if (c == CLS_PROJECTILE || c == CLS_BOMB || c == CLS_MISSILE || c == CLS_TORPEDO || is_air_class(c)) continue;   // (nothing in the air: the bomb takes none - MEASURED)
        vec3 p = unit_get_pos(u);
        float d2 = (p.x - x) * (p.x - x) + (p.y - y) * (p.y - y);
        if (o == pl || !is_enemy(pl, o)) {   // its own, and whoever it is not at war with
            float s = r + (class_is_building(c) ? AT_SAFE_BLD : safe);
            fr += d2 <= s * s;
            continue;
        }
        if (d2 > r * r || is_wall(t) || !seen_by(u, pl)) continue;
        int shot = st_shot_t(atd, ast, (int)idx, td, unit_get_stats(u), oi), hp = unit_get_hp(u);
        if (shot <= 0 || hp <= 0) continue;
        float v = is_citizen_type(t) ? 120.0f : dct_worth(pl, t) + (class_is_building(c) ? 100.0f : 0.0f);
        v = shot >= hp ? v : v * AD_PARTIAL * (float)shot / (float)hp;
        w += v;
        if (!class_is_building(c) && !is_citizen_type(t)) wm += v;
    }
    *friends = fr;
    if (mob) *mob = wm;
    return w;
}
// THE TARGET: the units whose blast takes most, the best first (at most max); *seen whether it sees anything to bomb
internal int at_scan(ee_player *pl, unsigned idx, ee_unit_type *atd, ee_unit_stats *ast, float r, float floor_w, struct at_cand *out, int max, int *seen) {
    static float cw[AT_CELLS][AT_CELLS], cn[AT_CELLS][AT_CELLS];
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, nc = size / AT_CELL + 1, n = 0;
    if (nc > AT_CELLS) nc = AT_CELLS;
    *seen = 0;
    for (int x = 0; x < nc; x++) memset(cw[x], 0, (size_t)nc * sizeof **cw);
    for (int o = 1; o < nplayers(); o++) {
        ee_player *op = player_at(o);
        if (!op || !is_enemy(pl, op)) continue;
        int oi = pslot(player_get_index(op));
        FOR_PLAYER_UNITS(u, op) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !unit_alive(u) || !unit_on_map(u) || !seen_by(u, pl)) continue;
            int c = unit_type_get_class_id(td), t = unit_type_get_id(td);
            if (is_air_class(c) || is_wall(t) || c == CLS_PROJECTILE || c == CLS_BOMB || c == CLS_MISSILE || c == CLS_TORPEDO) continue;
            ivec2 p = unit_get_tile(u);
            int x = p.x / AT_CELL, y = p.y / AT_CELL, hp = unit_get_hp(u);
            int shot = st_shot_t(atd, ast, (int)idx, td, unit_get_stats(u), oi);
            if (x < 0 || y < 0 || x >= nc || y >= nc || shot <= 0 || hp <= 0) continue;
            float v = is_citizen_type(t) ? 120.0f : dct_worth(pl, t) + (class_is_building(c) ? 100.0f : 0.0f);
            cw[x][y] += shot >= hp ? v : v * AD_PARTIAL * (float)shot / (float)hp;
            *seen = 1;
        }
    }
    if (!*seen) return 0;
    for (int x = 0; x < nc; x++)   // a cell with its neighbours: what a blast in it may reach
        for (int y = 0; y < nc; y++) {
            float s = 0;
            for (int i = x > 0 ? x - 1 : 0; i <= x + 1 && i < nc; i++)
                for (int j = y > 0 ? y - 1 : 0; j <= y + 1 && j < nc; j++) s += cw[i][j];
            cn[x][y] = cw[x][y] > 0 ? s : 0.0f;
        }
    for (int k = 0; k < AT_CANDS && n < max; k++) {
        int bx = -1, by = -1;
        for (int x = 0; x < nc; x++)
            for (int y = 0; y < nc; y++) if (cn[x][y] > 0 && (bx < 0 || cn[x][y] > cn[bx][by])) { bx = x; by = y; }
        if (bx < 0 || cn[bx][by] < floor_w) break;   // nothing left that could be worth it
        cn[bx][by] = 0;
        struct at_cand best = { 0 }, clean = { 0 };   // the cell's best blast, and its best with none of its own side in it
        float bw = 0, cw1 = 0;   // (a building before a unit that walks: AT_STILL of a unit's blast counts when the middle is picked)
        for (struct grid_it it = grid_it_box(bx * AT_CELL + AT_CELL / 2, by * AT_CELL + AT_CELL / 2, AT_CELL / 2, 1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            ee_player *o = it.td ? unit_get_owner(u) : NULL;
            ivec2 p = unit_get_tile(u);
            if (!o || !(pslot(player_get_index(o))) || !is_enemy(pl, o) || p.x / AT_CELL != bx || p.y / AT_CELL != by || !unit_alive(u) || !unit_on_map(u) || !seen_by(u, pl)) continue;
            int c = unit_type_get_class_id(it.td);
            if (is_air_class(c) || is_wall(unit_type_get_id(it.td)) || c == CLS_PROJECTILE || c == CLS_BOMB || c == CLS_MISSILE || c == CLS_TORPEDO) continue;
            if (is_citizen_type(unit_type_get_id(it.td))) continue;   // (no blast's middle: it walks off with it - MEASURED)
            vec3 q = unit_get_pos(u);
            int fr = 0;
            float wm = 0, w = at_blast(pl, idx, atd, ast, NULL, q.x, q.y, r, AT_SAFE, &fr, &wm);
            struct at_cand e = { u, unit_get_serial(u), pslot(player_get_index(o)), fr, q.x, q.y, w, wm };
            float pick = class_is_building(c) ? w : w * AT_STILL;
            if (pick > bw) { best = e; bw = pick; }
            if (!fr && pick > cw1) { clean = e; cw1 = pick; }
        }
        if (clean.u) best = clean;
        if (!best.u) continue;
        int i = n++;   // the most worth first, a clean one before one with its own side in it
        while (i > 0 && ((!best.friends && out[i - 1].friends) || (!best.friends == !out[i - 1].friends && best.w > out[i - 1].w))) { out[i] = out[i - 1]; i--; }
        out[i] = best;
    }
    return n;
}
// THE PICTURE reckoned at type: each gun's fire at it (the game's numbers), the fighters', its speed and hit points
internal struct dct_st *at_picture(ee_player *pl, unsigned idx, int type) {
    struct dct_st *d = &g_dct[idx], *a = &g_atd[idx];
    ee_unit_type *atd = type_data(type), *btd = d->ref >= 0 ? type_data(d->ref) : NULL;
    if (!atd || !btd) return NULL;
    ee_unit_stats *ast = st_rec(pl, type), *bst = st_rec(pl, d->ref);
    *a = *d;
    a->tg = NULL; a->ntg = 0;   // (the list is the bombers' own: it grows)
    for (int k = 0; k < a->n; k++) {
        int o = a->t[k].owner, t = a->t[k].type > 0 ? a->t[k].type : d->aatype[o];
        ee_unit_type *td = t > 0 ? type_data(t) : NULL;
        float was = td ? dct_dps(td, o, btd, bst, (int)idx, NULL) : 0.0f;
        if (was > 0) a->t[k].dps *= dct_dps(td, o, atd, ast, (int)idx, NULL) / was;
        a->t[k].dps *= AT_HIT / AD_HIT;
    }
    for (int o = 0; o < PLAYER_SLOTS; o++) {
        ee_unit_type *gtd = d->aatype[o] > 0 ? type_data(d->aatype[o]) : NULL, *ftd = d->ftype[o] > 0 ? type_data(d->ftype[o]) : NULL;
        if (gtd) a->aadps[o] = dct_dps(gtd, o, atd, ast, (int)idx, &a->aar[o]) * (AT_HIT / AD_HIT) * d->fire_k;   // (airstrike.c THE GUNS' FIRE AS TAKEN)
        if (ftd) { a->fsortie[o] = dct_fighter(ftd, o, atd, ast, (int)idx, &a->fdps[o]) * (AT_HIT / AD_HIT); a->fdps[o] *= AT_HIT / AD_HIT; }
    }
    a->ref = (short)type;
    a->speed = ast ? unit_stats_get_speed(ast) : 0.0f;
    if (a->speed < 0.2f) a->speed = 1.0f;
    a->maxhp = (float)unit_type_hp_max(atd, ast);
    a->cost = (int)at_price(pl, type);
    return a;
}
// a gun the decoys over at draw: it reaches where they circle
internal int at_covered(const struct dct_threat *e, ivec2 at) { return sqrtf((float)ivec2_dist2(e->at, at)) + AT_DECOY_ORBIT <= e->r; }
// a flight's damage - in by the points pi to its target at, over it (over) and out by the points po - with n decoys
// over the target (fd: each gun's fire at a decoy a second, fhp a decoy's hit points; gone: guns not counted): a gun in
// the blast fires until the bomb (blast 0: no bomb); a gun the decoys draw (THE DECOYS) is on one of them until it is
// down - AT_DECOY_LIFE of its reckoned life -, then on whatever it finds, the bomber one of those left; *ein where
// those guns' reach begins, *lost the decoys expected down
internal float at_reckon(struct dct_st *a, const ivec2 *pi, int ni, const ivec2 *po, int no, ivec2 at, int over, float blast, int n, float fhp, const float *fd, const uint8_t *gone, float *ein, float *lost) {
    static float tin[AD_THREATS], tout[AD_THREATS];
    struct dct_acc acc;
    memset(&acc, 0, sizeof acc);
    memset(tin, 0, (size_t)a->n * sizeof *tin); memset(tout, 0, (size_t)a->n * sizeof *tout);
    for (int k = 0; k + 1 < ni; k++) dct_leg(a, pi[k], pi[k + 1], tin, acc.tin);
    if (over) dct_stay(a, at, AT_OVER_S, tout, acc.tin);
    for (int k = 0; k + 1 < no; k++) dct_leg(a, po[k], po[k + 1], tout, acc.tin);
    float all = 0, wb = 0, rf = 0, e = 0;
    for (int k = 0; k < a->n; k++) {
        struct dct_threat *g = &a->t[k];
        float dk = sqrtf((float)ivec2_dist2(g->at, at));
        float t = tin[k] + (blast > 0 && g->kind <= 1 && dk <= blast - AT_BLAST_IN && tout[k] > AT_BLAST_S ? AT_BLAST_S : tout[k]);
        if (t <= 0 || (gone && gone[k])) continue;
        if (!n || !at_covered(g, at)) { acc.dmg += g->dps * t; continue; }
        wb += g->dps * t; rf += fd[k];
        if (t > all) all = t;
        if (dk + g->r > e) e = dk + g->r;
    }
    if (ein) *ein = e;
    if (lost) *lost = 0;
    if (all > 0) {
        float ph = rf > 0 ? AT_DECOY_LIFE * fhp / rf : 1.0e9f, part = 0;   // a decoy's life under all of them
        for (int j = 1; j <= n; j++) {   // j decoys down: the bomber one of the n - j + 1 a gun may find
            float lo = (float)j * ph - AT_DECOY_SHOT, hi = j < n ? lo + ph : all;
            if (lo < 0) lo = 0;
            if (hi > all) hi = all;
            if (hi > lo) part += (hi - lo) / (float)(n - j + 1);
        }
        acc.dmg += wb * part / all;
        if (lost) { *lost = (all + AT_DECOY_SHOT) / ph; if (*lost > (float)n) *lost = (float)n; }
    }
    return dct_total(a, &acc);
}
// THE WAY from -> at -> from with n decoys: its damage straight, or round by one of 8 points AT_WP_R off the target
// (p->wp; x -1: straight) where that takes AT_WP_GAIN of it or less and the way out stays within reach; -1: no way
// within reach
internal float at_way(struct dct_st *a, ee_player *pl, ivec2 from, ivec2 at, int owner, float reach, float blast, int n, float fhp, const float *fd, struct at_plan *p) {
    static const signed char k_dir[8][2] = { { 10, 0 }, { 7, 7 }, { 0, 10 }, { -7, 7 }, { -10, 0 }, { -7, -7 }, { 0, -10 }, { 7, -7 } };
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    float direct = sqrtf((float)ivec2_dist2(from, at)), best = -1.0f, ein, lost;
    p->wp = iv2(-1, -1); p->ein = p->lost = 0;
    ivec2 pd[2] = { from, at }, qd[2] = { at, from };
    if (direct <= reach) best = at_reckon(a, pd, 2, qd, 2, at, 1, blast, n, fhp, fd, NULL, &p->ein, &p->lost);
    for (int k = 0; k < 8 && best != 0.0f && !n; k++) {   // (with decoys straight: they and the bomber come into the guns' reach by one way, timed)
        ivec2 w = iv2(at.x + k_dir[k][0] * AT_WP_R / 10, at.y + k_dir[k][1] * AT_WP_R / 10);
        if (w.x < 2 || w.y < 2 || w.x >= size - 2 || w.y >= size - 2) continue;
        if (sqrtf((float)ivec2_dist2(from, w)) + (float)AT_WP_R > reach) continue;
        ivec2 pw[3] = { from, w, at }, qw[3] = { at, w, from };
        float dmg = at_reckon(a, pw, 3, qw, 3, at, 1, blast, n, fhp, fd, NULL, &ein, &lost);
        if (best < 0 || dmg < (p->wp.x < 0 ? best * AT_WP_GAIN : best)) { best = dmg; p->wp = w; p->ein = ein; p->lost = lost; }
    }
    if (best >= 0 && a->has_aa[pslot(owner)] && !ah_looked(pl, at)) best += a->aadps[pslot(owner)] * (2.0f * a->aar[pslot(owner)] / a->speed + AT_OVER_S);
    return best;
}
// the fewest decoys (0 .. nmax) with which a bomber of hp hit points gets from -> at and home (the bombers' rule), the
// blast's worth w AT_DECOY_X the decoys it expects to lose: its way in *p, its damage in *dmg; -1 none (*dmg < 0:
// beyond its reach)
internal int at_fit(struct dct_st *a, ee_player *pl, struct at_st *s, ivec2 from, ivec2 at, int owner, float reach, float hp, float w, int nmax, float fhp, float fprice, const float *fd, struct at_plan *p, float *dmg) {
    for (int n = 0; n <= nmax; n++) {
        *dmg = at_way(a, pl, from, at, owner, reach, s->area, n, fhp, fd, p);
        if (*dmg < 0) return -1;
        if (*dmg * AD_MARGIN + AD_RESERVE * a->maxhp < hp && w >= AT_DECOY_X * p->lost * fprice) return n;
        if (n && p->ein <= 0) break;   // no gun there is the decoys': more of them change nothing
    }
    return -1;
}
// what is left of a sortie, reckoned as its plan (at_reckon): from p to its target (to_target; else the bomb is gone
// or given up) and home - by the point of its way round where it has one (out: not passed yet on the way in); blast:
// the bomb's while it will fall or has fallen (0: it turns home with it); gone: the guns its decoys draw
internal float at_rest(struct dct_st *a, const struct at_bomber *b, ivec2 p, int to_target, ivec2 home, int out, float blast, const uint8_t *gone) {
    ivec2 at = iv2((int)b->tx, (int)b->ty), pi[3], po[3];
    int ni = 0, no = 0;
    if (to_target) {
        pi[ni++] = p;
        if (b->wpd && out) pi[ni++] = b->wp;
        pi[ni++] = at;
        p = at;
    }
    po[no++] = p;
    if (b->wpd && (float)ivec2_dist2(p, b->wp) > AT_WP_NEAR * AT_WP_NEAR) po[no++] = b->wp;
    po[no++] = home;
    return at_reckon(a, pi, ni, po, no, at, to_target, blast, 0, 1.0f, NULL, gone, NULL, NULL);
}
// an order to a plane, in its Airport (the game's air order) or in the air
internal int at_order(ee_unit *u, ee_unit *target, ivec2 to) {
    if (as_order(u, target ? goal_attack(u, target) : goal_move((float)to.x + 0.5f, (float)to.y + 0.5f))) return 1;
    return unit_on_map(u) && unit_goal(u, target ? goal_attack(u, target) : goal_move((float)to.x + 0.5f, (float)to.y + 0.5f), 0, 0x1F40);
}
// (its bomb: aboard in the air; in its Airport it gets one when it is launched - the header)
internal int at_armed(ee_unit *u) { return unit_get_ammo(u) > 0 || !unit_on_map(u); }
internal int at_ready(ee_unit *u, struct at_bomber *b) {
    ee_unit_type *td = unit_get_type_data(u);
    return b->state == ATS_IDLE && !unit_get_goal(u) && at_armed(u) && unit_get_hp(u) * 100 >= unit_type_hp_max(td, unit_get_stats(u)) * AF_READY_PCT;
}
// the seconds a plane in the air takes to turn towards x, y (its type's turn rate; a plane at its point circles, one
// off its runway flies on along it: where it heads is half of when it is there)
internal float at_turn_s(ee_unit *u, float x, float y) {
    if (!unit_on_map(u)) return 0.0f;
    vec3 p = unit_get_pos(u), f = unit_get_facing(u);
    ee_unit_stats *st = unit_get_stats(u);
    float dx = x - p.x, dy = y - p.y, l = sqrtf(dx * dx + dy * dy), fl = sqrtf(f.x * f.x + f.y * f.y), tr = st ? unit_stats_get_turn_rate(st) : 0.0f;
    if (l < 0.5f || fl < 0.01f) return 0.0f;
    float c = (f.x * dx + f.y * dy) / (l * fl);
    if (tr < 0.1f) tr = 0.35f;   // (none in its stats: a bomber's 20 degrees a second)
    return acosf(c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c) / tr;
}
// the guns a sortie's decoys draw that it sees (live in the picture) and whose reach the bomber at x, y is within
// AT_EDGE of: how many, and of them those on another aircraft than it now - a decoy (a gun takes its target at a look
// and keeps it until it is down or gone: what it is on when the bomber comes into its reach it stays on; one on
// nothing takes at its next look the first aircraft it finds in its range, the bomber as soon as a decoy); line: each
// of them told (tests)
internal int at_drawn(struct dct_st *a, const struct at_bomber *b, ivec2 at, ee_unit *bomber, float x, float y, int *on, int line) {
    int live = 0;
    *on = 0;
    for (int j = 0; a && j < a->n; j++) {
        ee_unit *gun = a->t[j].u;
        if (!at_covered(&a->t[j], at) || !unit_same(gun, a->tid[j]) || !unit_alive(gun)) continue;
        float e = sqrtf((x - (float)a->t[j].at.x) * (x - (float)a->t[j].at.x) + (y - (float)a->t[j].at.y) * (y - (float)a->t[j].at.y)) - a->t[j].r;
        if (e > AT_EDGE) continue;
        ee_unit *gt = fl_target_of(gun);
        int ours = 0;
        for (int i = 0; gt && i < b->ndec; i++) ours |= unit_get_serial(gt) == b->dec[i];
        live++; *on += gt && gt != bomber;
        if (line && g_log) log_locked("# atomic:     the gun at %d,%d, the bomber %.1f tiles from its reach: on %s (type %d, %d hit points), %d ms to its next look\n", a->t[j].at.x, a->t[j].at.y, e,
                                      !gt ? "nothing" : ours ? "a decoy" : gt == bomber ? "THE BOMBER" : "something else", gt ? unit_type_id(gt) : -1, gt ? unit_get_hp(gt) : 0, unit_get_scan_ms(gun));
    }
    return live;
}
// THE DECOYS of a sortie (every look): the lost out of its list; up: all off to their point (b->stage); remb >= 0: the
// bomber on its course, remb seconds from their guns' reach - each in over the target when it is as far from that
// reach as the bomber less AT_DECOY_LEAD; kept at their point and over the target (a plane at its point flies on: a
// gun whose target leaves its sight looks for another); release: home, each to its Airport
internal void at_decoys(ee_player *pl, unsigned idx, struct at_st *s, struct at_bomber *b, uint32_t now, int up, float remb, int release) {
    struct dct_st *d = &g_dct[idx];
    int m = 0, again = !release && b->dec_sent && now - b->dec_o >= 2000, off = 0, hp = 0;
    float sx = (float)b->stage.x + 0.5f, sy = (float)b->stage.y + 0.5f;
    for (int i = 0; i < b->ndec; i++) {
        ee_unit *f = unit_by_id((unsigned)b->dec[i]);
        if (!unit_same(f, b->dec[i]) || !unit_alive(f) || unit_get_owner(f) != pl) { s->dec_lost += b->dec_sent; continue; }
        int pk = dct_port(d, f), in = b->din[i], air = unit_on_map(f);
        if (release) {
            if (air && pk >= 0) as_rebase(pl, b->dec[i], (unsigned)d->port_id[pk]);
            cl_end(f, CLW_BOMBERS);
            continue;
        }
        if (up && !as_order(f, goal_move(sx, sy))) { cl_end(f, CLW_BOMBERS); continue; }   // (not in its Airport any more: not its decoy)
        off += up; hp += up ? unit_get_hp(f) : 0;
        float qx = pk >= 0 ? (float)d->port[pk].x : sx, qy = pk >= 0 ? (float)d->port[pk].y : sy, fs = unit_speed(f);
        if (air) { vec3 q = unit_get_pos(f); qx = q.x; qy = q.y; }
        float dt = sqrtf((qx - b->tx) * (qx - b->tx) + (qy - b->ty) * (qy - b->ty)), ti = (dt > b->ein ? dt - b->ein : 0.0f) / (fs > 0.2f ? fs : 1.0f) + (air ? at_turn_s(f, b->tx, b->ty) : AT_DECOY_UP);
        if (!in && (b->dec_sent || up) && remb >= 0 && remb <= ti + AT_DECOY_LEAD) {
            in = air ? unit_goal(f, goal_move(b->tx, b->ty), 0, 0x1F40) != 0 : as_order(f, goal_move(b->tx, b->ty)) != 0;
            if (in && g_log && g_autotest) log_locked("# atomic:   a decoy in over %.0f,%.0f: it %.1f s from the guns' reach (%.1f of them its turn)%s, the bomber %.1f s\n", b->tx, b->ty, ti, at_turn_s(f, b->tx, b->ty), air ? "" : " (in its Airport)", remb);
        } else if (again && air) {
            float px = in ? b->tx : sx, py = in ? b->ty : sy, r = in ? AT_DECOY_ORBIT : AT_STAGE_R;
            if ((qx - px) * (qx - px) + (qy - py) * (qy - py) > r * r) unit_goal(f, goal_move(px, py), 0, 0x1F40);
        }
        cl_take(f, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY);
        b->dec[m] = b->dec[i]; b->din[m++] = (uint8_t)in;
    }
    b->ndec = release ? 0 : (uint8_t)m;
    if (again) b->dec_o = now;
    if (!up) return;
    b->dec_sent = 1; b->dec_o = now; s->dec_sent += (unsigned)off;
    if (g_log) log_locked("# atomic: P%u at %.1f min: %d fighters off as decoys to %d,%d, short of the guns at %.0f,%.0f (%d its plan needs; %d hit points together)\n", idx, now / 60000.0, off, b->stage.x, b->stage.y, b->tx, b->ty,
                          b->dec_need, hp);
}
// where a sortie's decoys gather: on the line from its target to where the bomber starts, AT_STAGE tiles beyond the
// reach of the guns they draw (ein) and AT_STAGE_CLEAR beyond every known gun's; no such point short of the start:
// over it
internal ivec2 at_stage(struct dct_st *a, ivec2 from, ivec2 at, float ein) {
    float dx = (float)(from.x - at.x), dy = (float)(from.y - at.y), l = sqrtf(dx * dx + dy * dy), off = (l - ein) * AT_STAGE_WAY;
    for (float r = ein + (off > AT_STAGE ? AT_STAGE : off < AT_STAGE_CLEAR ? AT_STAGE_CLEAR : off); r < l; r += 2.0f) {
        ivec2 p = iv2(at.x + (int)(dx / l * r), at.y + (int)(dy / l * r));
        int clear = 1;
        for (int k = 0; clear && k < a->n; k++) clear = sqrtf((float)ivec2_dist2(a->t[k].at, p)) > a->t[k].r + AT_STAGE_CLEAR;
        if (clear) return p;
    }
    return from;
}
// it turns home with its bomb - round the point of its way where it came by one (d: a picture with its Airports)
internal void at_turn(ee_player *pl, unsigned idx, struct at_st *s, struct dct_st *d, struct at_bomber *b, ee_unit *u, int why, uint32_t now) {
    int pk = dct_port(d, u), home = b->home ? b->home : pk >= 0 ? d->port_id[pk] : 0;
    b->state = ATS_HOME; b->tgt = 0; b->out = 1; b->back_t = now;
    if (!b->in) at_decoys(pl, idx, s, b, now, 0, -1.0f, 1);   // (within their guns' reach: they stay until it is out)
    if (b->wpd && unit_on_map(u) && (float)ivec2_dist2(unit_get_tile(u), b->wp) > AT_WP_NEAR * AT_WP_NEAR && at_order(u, NULL, b->wp)) { b->state = ATS_BACK; b->back_t = now; }
    else if (home && unit_on_map(u)) as_rebase(pl, b->id, (unsigned)home);
    s->turned[why]++;
    if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber turns home with its bomb at %d,%d - %s (its target at %.0f,%.0f, the blast worth %.0f there)\n", idx, now / 60000.0,
                          unit_get_tile(u).x, unit_get_tile(u).y, k_ata[why], b->tx, b->ty, b->last_w);
}
// THE LAST LOOK: the bombers out
internal void at_watch(ee_player *pl, unsigned idx, struct at_st *s, uint32_t now) {
    struct dct_st *a = s->type >= 0 && g_atd[idx].ref == s->type ? &g_atd[idx] : NULL;
    atm_watch(pl, idx, s, now);   // THE MASS: those gathering, each off at its target
    for (int k = 0; k < s->nb; k++) {
        struct at_bomber *b = &s->b[k];
        ee_unit *u = unit_by_id((unsigned)b->id);
        if (b->state == ATS_IDLE || b->state == ATS_MASS || !unit_same(u, b->id) || !unit_alive(u)) continue;   // (lost: the look's)
        ee_unit_type *atd = unit_get_type_data(u);
        ee_unit_stats *ast = unit_get_stats(u);
        if (b->ndec) {   // THE DECOYS: off to their point when the bomber is as far from their guns' reach as they and AT_STAGE_S more, each in by where it and the bomber are
            float sp = unit_speed(u), remb;
            int course = 0;
            if (sp < 0.2f) sp = a && a->speed > 0.2f ? a->speed : 1.0f;
            if (!unit_on_map(u)) remb = b->lb / sp + AT_UP_S;
            else {
                vec3 bp = unit_get_pos(u);
                float dd = sqrtf((bp.x - b->tx) * (bp.x - b->tx) + (bp.y - b->ty) * (bp.y - b->ty));
                float turn = at_turn_s(u, b->tx, b->ty);   // (its take-off: along its runway, then its turn - on its course once it heads for its target)
                course = turn <= AT_COURSE_S && b->state == ATS_ATTACK;
                remb = (dd > b->ein ? dd - b->ein : 0.0f) / sp + turn;
            }
            at_decoys(pl, idx, s, b, now, !b->dec_sent && remb <= b->td + AT_STAGE_S, course ? remb : -1.0f, 0);
        }
        if (b->state == ATS_WAIT) {   // its decoys first: off when all are in the air and as near their guns' reach as it will be after its take-off
            ee_unit *t = unit_by_id((unsigned)b->tgt);
            cl_take(u, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY);
            int ok = unit_same(t, b->tgt) && unit_alive(t) && unit_on_map(t) && b->ndec >= b->dec_need && !unit_on_map(u), nigh = ok;
            float sp = a && a->speed > 0.2f ? a->speed : 1.0f;
            for (int i = 0; nigh && i < b->ndec; i++) {
                ee_unit *f = unit_by_id((unsigned)b->dec[i]);
                if (!f || !unit_on_map(f)) { nigh = 0; break; }
                vec3 q = unit_get_pos(f);
                float fs = unit_speed(f), dt = sqrtf((q.x - b->tx) * (q.x - b->tx) + (q.y - b->ty) * (q.y - b->ty));
                nigh = (dt > b->ein ? dt - b->ein : 0.0f) / (fs > 0.2f ? fs : 1.0f) + AT_DECOY_LEAD <= b->lb / sp + AT_UP_S;
            }
            if (ok && !nigh && now < b->go_t) continue;
            if (ok && nigh && at_order(u, t, b->wp)) {
                if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber off after its %d decoys, %u s after them\n", idx, now / 60000.0, b->ndec, (now - b->t0) / 1000);
                b->state = ATS_ATTACK; b->t0 = now ? now : 1; b->out = 0;
                continue;
            }
            int why = ok && nigh ? ATA_LATE : ok || b->ndec < b->dec_need ? ATA_DECOYS : ATA_GONE;
            if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber stays in its Airport, its decoys called back - %s (its target at %.0f,%.0f; %d of its %d decoys)\n", idx, now / 60000.0,
                                  ok && nigh ? "its order failed" : k_ata[why], b->tx, b->ty, b->ndec, b->dec_need);
            at_decoys(pl, idx, s, b, now, 0, -1.0f, 1);
            b->state = ATS_IDLE; b->tgt = 0; s->turned[why]++;
            cl_end(u, CLW_BOMBERS);
            continue;
        }
        if (!unit_on_map(u)) {   // in its Airport: not off yet, or back
            if (b->out || now - b->t0 >= 30000) {
                if (b->out) {
                    s->back++;
                    if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber back in its Airport after %u s, %d of its %d hit points left (its plan expected %.0f damage, it took %d), %s, %.0f tiles past its target after it\n",
                                          idx, now / 60000.0, (now - b->t0) / 1000, unit_get_hp(u), unit_type_hp_max(atd, ast), b->dmg0, b->hp0 - unit_get_hp(u), b->loaded ? "its bomb aboard" : "its bomb gone", b->past);
                }
                b->state = ATS_IDLE; b->tgt = 0; b->out = 0; b->drop_t = 0; b->mass = 0;
                at_decoys(pl, idx, s, b, now, 0, -1.0f, 1);
                cl_end(u, CLW_BOMBERS);
            }
            continue;
        }
        b->out = 1;
        cl_take(u, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY);
        vec3 p = unit_get_pos(u);
        if (!unit_get_ammo(u) && (b->state == ATS_BACK || b->state == ATS_HOME)) {
            float pd = sqrtf((p.x - b->tx) * (p.x - b->tx) + (p.y - b->ty) * (p.y - b->ty));
            if (pd > b->past && pd < 40.0f && unit_get_hp(u) != b->hp_seen) b->past = pd;   // (where it was still shot at)
        }
        b->hp_seen = unit_get_hp(u);
        ivec2 pt = unit_get_tile(u);
        static uint8_t gone[AD_THREATS];   // the guns its decoys draw, while it has those its plan needs (THE DECOYS' own look: whether they are there)
        int ndraw = 0;
        for (int j = 0; a && j < a->n; j++) ndraw += gone[j] = b->dec_need && b->ndec >= b->dec_need && at_covered(&a->t[j], iv2((int)b->tx, (int)b->ty));
        if (b->ndec && (b->state == ATS_BACK || b->state == ATS_HOME) && (p.x - b->tx) * (p.x - b->tx) + (p.y - b->ty) * (p.y - b->ty) > (b->ein + 2.0f) * (b->ein + 2.0f))
            at_decoys(pl, idx, s, b, now, 0, -1.0f, 1);   // out of their guns' reach: its decoys home
        ee_unit *t = b->tgt ? unit_by_id((unsigned)b->tgt) : NULL, *cur = fl_target_of(u);
        int loaded = unit_get_ammo(u) > 0, tok = b->tgt && unit_same(t, b->tgt) && unit_alive(t) && unit_on_map(t);
        if (b->drop_t && now - b->drop_t >= AT_TALLY_MS) {   // what the bomb took: the blast's worth before less what stands
            int fr = 0;
            float left = at_blast(pl, idx, atd, ast, u, b->tx, b->ty, s->area, 0.0f, &fr, NULL), took = b->last_w > left ? b->last_w - left : 0.0f;
            if (!b->mass) s->worth_hit += (unsigned)took;   // (THE MASS: two bombs on one target - its own count)
            b->drop_t = 0;
            if (g_log) log_locked("# atomic: P%u at %.1f min: the bomb at %.0f,%.0f took %.0f of the %.0f worth in its blast\n", idx, now / 60000.0, b->tx, b->ty, took, b->last_w);
        }
        if (b->state == ATS_OUT || b->state == ATS_ATTACK) {
            if (!loaded) {   // the bomb is gone
                int fr = 0;
                at_blast(pl, idx, atd, ast, u, b->tx, b->ty, s->area, 0.0f, &fr, NULL);
                s->dropped++; s->friends_hit += (unsigned)fr;
                if (b->mass) atm_note(idx, ATMN_BOMB);
                b->drop_t = now ? now : 1;
                b->state = b->wpd ? ATS_BACK : ATS_HOME; b->back_t = now;
                if (b->wpd) at_order(u, NULL, b->wp);
                if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber's bomb gone at %.0f,%.0f (the bomber at %d,%d, %d hit points) - the blast worth %.0f at its last look, %d of its own side's units in it%s\n",
                                      idx, now / 60000.0, b->tx, b->ty, pt.x, pt.y, unit_get_hp(u), b->last_w, fr, fr ? " - FRIENDLY FIRE" : "");
                continue;
            }
            int why = -1;
            if (!tok) why = ATA_GONE;
            else if (cur && cur != t) why = ATA_OTHER;
            else if (now - b->t0 >= AT_RUN_MS) why = ATA_LATE;
            if (why == ATA_GONE && b->mass && atm_retarget(pl, idx, s, b, u, now)) continue;   // THE MASS: at the next of its strike's targets that stands
            if (why < 0) {
                vec3 q = unit_get_pos(t);
                b->tx = q.x; b->ty = q.y;
                float d2 = (p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y);
                if (b->state == ATS_OUT && ((float)ivec2_dist2(pt, b->wp) <= AT_WP_NEAR * AT_WP_NEAR || !unit_get_goal(u))) {   // round the point: at its target now
                    if (at_order(u, t, pt)) b->state = ATS_ATTACK;
                } else if (d2 <= AT_LAST_D * AT_LAST_D) {
                    int fr = 0;
                    b->last_w = at_blast(pl, idx, atd, ast, u, q.x, q.y, s->area, AT_SAFE_LAST, &fr, NULL);
                    if (fr) why = ATA_FRIENDS;
                    else if (!b->mass && b->last_w < AT_KEEP_X * s->price) why = ATA_WORTH;   // (THE MASS: a gun's blast is worth its strike's)
                }
                if (why < 0 && b->dec_need) {   // THE DECOYS: over its target before it is in their guns' reach, and while its bomb is aboard
                    int over = 0, drawn = 0, sent = 0;
                    float edge = 1.0e9f;   // the bomber's way to the reach of the nearest gun they draw
                    ivec2 qt = iv2((int)q.x, (int)q.y);
                    for (int j = 0; a && j < a->n; j++) {
                        if (!at_covered(&a->t[j], qt)) continue;
                        float e = sqrtf((p.x - (float)a->t[j].at.x) * (p.x - (float)a->t[j].at.x) + (p.y - (float)a->t[j].at.y) * (p.y - (float)a->t[j].at.y)) - a->t[j].r;
                        if (e < edge) edge = e;
                        drawn++;
                    }
                    if (!drawn) edge = sqrtf(d2) - b->ein;
                    for (int i = 0; i < b->ndec; i++) {   // a decoy in place: in the reach of a gun it draws (none known: by the target)
                        ee_unit *f = unit_by_id((unsigned)b->dec[i]);
                        if (!unit_same(f, b->dec[i]) || !unit_alive(f) || !unit_on_map(f)) continue;
                        sent += b->din[i];
                        vec3 fp = unit_get_pos(f);
                        int in = !drawn && (fp.x - q.x) * (fp.x - q.x) + (fp.y - q.y) * (fp.y - q.y) <= AT_DECOY_IN * AT_DECOY_IN;
                        for (int j = 0; a && !in && j < a->n; j++)
                            in = at_covered(&a->t[j], qt) && (fp.x - (float)a->t[j].at.x) * (fp.x - (float)a->t[j].at.x) + (fp.y - (float)a->t[j].at.y) * (fp.y - (float)a->t[j].at.y) <= a->t[j].r * a->t[j].r;
                        over += in;
                    }
                    int on = 0, live = edge <= AT_EDGE ? at_drawn(a, b, qt, u, p.x, p.y, &on, 0) : 0;
                    if (on < live && d2 > 16.0f && g_autotest) at_drawn(a, b, qt, u, p.x, p.y, &on, 1);
                    if (!b->in && b->ndec < b->dec_need) why = ATA_DECOYS;
                    else if (on < live && d2 > 16.0f) why = ATA_DECOYS;   // a gun whose reach it comes into is on no decoy: it would take the bomber at its next look
                    else if (edge <= AT_EDGE) {
                        if (!b->in && (!over || sent < b->dec_need)) why = ATA_DECOYS;   // (one under the guns and every other decoy on its way in)
                        else if (b->in && !over && d2 > 16.0f) why = ATA_DECOYS;   // (all down, its bomb not away: the guns are free)
                        else b->in = 1;
                    }
                }
                if (why < 0 && a && !b->mass) {   // THE WAY HOME's rule: what is left of its sortie against its hit points (THE MASS: its strike reckoned with bombers lost - under the guns none turns)
                    int pk = dct_port(a, u);
                    ivec2 home = pk >= 0 ? a->port[pk] : b->from;
                    float hp = (float)unit_get_hp(u), way_home = at_rest(a, b, pt, 0, home, 0, 0.0f, ndraw ? gone : NULL);
                    float need = at_rest(a, b, pt, 1, home, b->state == ATS_OUT, s->area, ndraw ? gone : NULL) * AD_MARGIN_HOME + AD_RESERVE * a->maxhp;
                    if (hp < need && hp >= way_home) why = ATA_HP;   // (it can't make it home either way: its bomb first)
                    if (why == ATA_HP && g_log && g_autotest) {   // what its plan did not know
                        static float tk[AD_THREATS];
                        float tf[PLAYER_SLOTS] = { 0 };
                        memset(tk, 0, (size_t)a->n * sizeof *tk);
                        if (b->wpd && b->state == ATS_OUT) { dct_leg(a, pt, b->wp, tk, tf); dct_leg(a, b->wp, unit_get_tile(t), tk, tf); } else dct_leg(a, pt, unit_get_tile(t), tk, tf);
                        dct_stay(a, unit_get_tile(t), AT_OVER_S, tk, tf);
                        log_locked("# atomic:   its hit points %.0f, the rest of its sortie reckoned at %.0f (x %.1f + %.0f), the way home from here %.0f; anti-air known %d\n", hp, (need - AD_RESERVE * a->maxhp) / AD_MARGIN_HOME, AD_MARGIN_HOME,
                                   AD_RESERVE * a->maxhp, way_home, a->n);
                        for (int j = 0; j < a->n; j++)
                            if (tk[j] > 0) log_locked("# atomic:     a gun on its way in: type %d of P%d at %d,%d (kind %d), reach %.1f, %.1f a second, %.1f s in its reach\n", a->t[j].type, a->t[j].owner, a->t[j].at.x, a->t[j].at.y,
                                                      a->t[j].kind, a->t[j].r, a->t[j].dps, tk[j]);
                        for (int o = 0; o < PLAYER_SLOTS; o++)
                            if (tf[o] > 0 && a->nf[o] > 0) log_locked("# atomic:     P%d's fighters' cover on its way in: %.1f s, %.1f fighters known, %.1f a second each, %.0f a fight at most\n", o, tf[o], a->nf[o], a->fdps[o], a->fsortie[o]);
                    }
                }
            }
            if (why >= 0) at_turn(pl, idx, s, &g_dct[idx], b, u, why, now);
        } else if (b->state == ATS_BACK) {   // round the point home (with its bomb and after something on the way: home at once)
            if ((float)ivec2_dist2(pt, b->wp) <= AT_WP_NEAR * AT_WP_NEAR || !unit_get_goal(u) || now - b->back_t >= 60000 || (loaded && cur)) {
                int pk = dct_port(&g_dct[idx], u), home = b->home ? b->home : pk >= 0 ? g_dct[idx].port_id[pk] : 0;
                if (home) as_rebase(pl, b->id, (unsigned)home);
                b->state = ATS_HOME;
            }
        } else if (loaded && cur && now - b->back_t >= 3000) { b->wpd = 0; at_turn(pl, idx, s, &g_dct[idx], b, u, ATA_OTHER, now); }   // on its way home with its bomb and after something: home
        b->loaded = (uint8_t)loaded;
    }
}
// BOUGHT: saved for, ordered when the stock holds its price; an Airport asked for when it has none
internal void at_train(ee_player *pl, unsigned idx, struct at_st *s, int type, int have, uint32_t now) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    int building, ap = af_airports(um, &building);
    if (ap + building < 1) {
        if (!GAME_AI(idx) && ut_has(UT(B_AIRPORT))) { g_bd_airport[idx] = now ? now : 1; if (g_bd_airport_n[idx] < 1) g_bd_airport_n[idx] = 1; }
        return;
    }
    if (!ap) return;
    float share = 1.0f;
    for (int r = 2; r < 7; r++) {
        int c = unit_cost(pl, type, r);
        if (c > 0 && (float)player_get_stock(pl, r) / (float)c < share) share = (float)player_get_stock(pl, r) / (float)c;
    }
    if (share < 1.0f) { sv_want(idx, SV_AIR, type, share, base_threatened(idx)); return; }
    int req[4] = { type, 1, 0, 0 };
    unsigned got = 0;
    g_priority_mil = 1;
    hook_train_units(um, req, (uintptr_t)&got);
    g_priority_mil = 0;
    if (!got) { sv_want(idx, SV_AIR, type, 1.0f, base_threatened(idx)); return; }   // (the rows above the order: its price stays held)
    s->trained += got; s->asked += (int)got; s->asked_t = now ? now : 1;
    if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber (type %d) ordered - it has %d, a blast worth %.0f known at %d,%d (its price %.0f)\n", idx, now / 60000.0, type, have,
                          s->best_w, s->best_at.x, s->best_at.y, s->price);
}
internal void atomic_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    struct at_st *s = &g_at[idx];
    if (!at_on(pl, idx)) return;
    if (now < s->t) { memset(s, 0, sizeof *s); s->type = -1; }
    if (s->nb && (now < s->watch_t || now - s->watch_t >= AT_WATCH)) { s->watch_t = now; at_watch(pl, idx, s, now); }
    if (s->t && now - s->t < AT_EVERY) return;
    s->t = now ? now : 1;
    at_types();
    struct dct_st *d = &g_dct[idx];
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!g_at_nt || !um || current_epoch(pl) + 1 < 10) return;
    // its atomic bombers: held the game's way, as the wing's; the lost out of the list
    static ee_unit *bomb[AT_N];
    int nb = 0, m = 0, type = -1;
    for (int k = 0; k < g_at_nt; k++) {
        uint8_t *q = type_list(um, g_at_types[k]);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && nb < AT_N; j++) {
            ee_unit *u = deque_at(q, f + j);
            if (u && unit_alive(u) && unit_get_owner(u) == pl) bomb[nb++] = u;
        }
    }
    for (int k = 0; k < s->nb; k++) {
        ee_unit *u = unit_by_id((unsigned)s->b[k].id);
        if (unit_same(u, s->b[k].id) && unit_alive(u) && unit_get_owner(u) == pl) { s->b[m++] = s->b[k]; continue; }
        at_decoys(pl, idx, s, &s->b[k], now, 0, -1.0f, 1);
        s->lost++; s->lost_loaded += s->b[k].loaded && s->b[k].state != ATS_IDLE;
        if (s->b[k].mass) atm_note(idx, ATMN_LOST);
        if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber lost%s (its target at %.0f,%.0f; its plan expected %.0f damage of its %d hit points; last shot at %.0f tiles past its target)\n", idx, now / 60000.0,
                              s->b[k].state == ATS_IDLE ? " at home" : s->b[k].loaded ? " with its bomb" : " after its bomb", s->b[k].tx, s->b[k].ty, s->b[k].dmg0, s->b[k].hp0, s->b[k].past);
    }
    s->nb = m;
    for (int i = 0; i < nb; i++) {
        int id = unit_get_serial(bomb[i]), k = 0;
        while (k < s->nb && s->b[k].id != id) k++;
        if (k < s->nb || s->nb >= AT_N) continue;
        if (!unit_get_ai_held(bomb[i])) player_hold_unit(pl, bomb[i]);
        struct at_bomber *b = &s->b[s->nb++];
        memset(b, 0, sizeof *b);
        b->id = id; b->loaded = unit_get_ammo(bomb[i]) > 0;
        if (s->asked > 0) s->asked--;
        if (as_flying(bomb[i]) && unit_get_goal(bomb[i])) { b->t0 = now; at_turn(pl, idx, s, d, b, bomb[i], ATA_LOAD, now); }   // out on an order it has no record of
    }
    if (s->asked && now - s->asked_t >= AF_STRONG_MS) s->asked = 0;   // asked long ago and none came
    // the type reckoned with: its bombers', else the strongest it may train (world.c may_build: its price aside - it is saved for)
    if (nb) type = unit_type_id(bomb[0]);
    for (int k = 0; !nb && k < g_at_nt; k++) {
        int t = g_at_types[k];
        if (may_build(pl, t) && (type < 0 || unit_type_get_attack(type_data(t)) > unit_type_get_attack(type_data(type)))) type = t;
    }
    s->type = type; s->best_w = 0; s->best_why = ATW_NONE; s->ncand = 0;
    if (type < 0 || d->ref < 0) return;   // none to fly or buy; no picture (airstrike.c)
    ee_unit_type *atd = type_data(type);
    ee_unit_stats *ast = st_rec(pl, type);
    struct dct_st *a = at_picture(pl, idx, type);
    if (!a) return;
    s->area = ast && unit_stats_get_area(ast) > 0 ? unit_stats_get_area(ast) : unit_type_get_area(atd);
    s->price = at_price(pl, type);
    static struct at_cand cand[AT_CANDS];
    int seen = 0, nc = s->area > 0 ? at_scan(pl, idx, atd, ast, s->area, AT_KEEP_X * s->price, cand, AT_CANDS, &seen) : 0;
    s->ncand = nc;
    float type_reach = 1.0e9f;
    if (ast && unit_stats_get_flight_ms(ast) > 0 && a->speed > 0 && PV(idx, g_v_as_reach, 1)) type_reach = (float)unit_stats_get_flight_ms(ast) / 1000.0f * a->speed * AS_REACH;
    // THE DECOYS it could send: its fighters ready in their Airports (one type's, the first's), each gun's fire at one
    static ee_unit *fr[AT_FREE];
    static uint8_t fused[AT_FREE];
    static float fd[AD_THREATS];
    int nfr = 0, ftype = -1;
    float fhp = 1.0f, fsp = 1.0f, fprice = 0, freach = 0;
    ag_types();
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        int t = td ? unit_type_get_id(td) : -1, mine = 0;
        if (nfr >= AT_FREE || !td || !unit_alive(u) || unit_on_map(u) || unit_get_goal(u) || !ag_fighter(t) || (ftype >= 0 && t != ftype)) continue;
        if (unit_get_hp(u) * 10 < unit_type_hp_max(td, unit_get_stats(u)) * 9 || dct_port(a, u) < 0) continue;
        for (int k = 0; k < s->nb && !mine; k++) for (int j = 0; j < s->b[k].ndec && !mine; j++) mine = s->b[k].dec[j] == unit_get_serial(u);
        if (mine || !cl_may(u, CLP_TASK, CLW_BOMBERS)) continue;
        if (ftype < 0) {
            ftype = t; fhp = (float)unit_type_hp_max(td, unit_get_stats(u)); fsp = unit_speed(u); fprice = at_price(pl, t); freach = as_reach(idx, u, 1);
            if (fsp < 0.2f) fsp = 1.0f;
        }
        fr[nfr++] = u;
    }
    memset(fused, 0, sizeof fused);
    for (int k = 0; k < a->n; k++) {
        int o = a->t[k].owner, t = a->t[k].type > 0 ? a->t[k].type : a->aatype[o];
        ee_unit_type *gtd = t > 0 ? type_data(t) : NULL;
        fd[k] = gtd && ftype >= 0 ? dct_dps(gtd, o, type_data(ftype), st_rec(pl, ftype), (int)idx, NULL) / AD_HIT : 0.0f;
    }
    // each target, the best first: the bomber ready that gets there, with the fewest decoys; else what keeps one from it
    int ready = 0, wanted = 0, still = 0, why_best = seen ? ATW_WORTH : ATW_NONE, door = -1;
    static uint8_t cwhy[AT_CANDS], cndl[AT_CANDS];
    memset(cwhy, ATW_BUSY, sizeof cwhy);   // (one bomb a blast: a bomber out at it)
    s->mob_w = 0; s->mob_why = ATW_NONE;
    for (int i = 0; i < nb; i++) { int k = 0; while (k < s->nb && s->b[k].id != unit_get_serial(bomb[i])) k++; ready += k < s->nb && at_ready(bomb[i], &s->b[k]); }
    for (int c = 0; c < nc; c++) {
        struct at_cand *g = &cand[c];
        ivec2 at = iv2((int)g->x, (int)g->y);
        int why = ATW_GO, busy = 0;
        if (!c) { s->best_w = g->w; s->best_at = at; }
        for (int k = 0; k < s->nb && !busy; k++)   // one bomb a blast
            busy = s->b[k].state != ATS_IDLE && s->b[k].state != ATS_HOME && (s->b[k].tx - g->x) * (s->b[k].tx - g->x) + (s->b[k].ty - g->y) * (s->b[k].ty - g->y) <= 4.0f * s->area * s->area;
        if (busy) continue;
        if (g->w < AT_GO_X * s->price) why = ATW_WORTH;
        else if (g->friends) why = ATW_FRIENDS;
        ee_unit *go = NULL;
        struct at_plan gp = { iv2(-1, -1), 0, 0 }, pn;
        ivec2 gfrom = at;
        float gdmg = 0, dmg;
        int in_reach = 0, guns = 0, gnd = 0, dl[AT_DECOYS], ndl = 0;
        for (int i = 0; why == ATW_GO && i < nfr && ndl < AT_DECOYS; i++) {   // the decoys for it: there, over it and home within their flight
            int pk = dct_port(a, fr[i]);
            if (!fused[i] && pk >= 0 && 2.0f * sqrtf((float)ivec2_dist2(a->port[pk], at)) + AT_DECOY_STAY_S * fsp <= freach) dl[ndl++] = i;
        }
        if (why == ATW_GO) {
            for (int i = 0; i < nb; i++) {   // the bombers ready, the first that gets there and home
                int k = 0;
                while (k < s->nb && s->b[k].id != unit_get_serial(bomb[i])) k++;
                if (k >= s->nb || !at_ready(bomb[i], &s->b[k])) continue;
                ivec2 from = dct_start(a, bomb[i]);
                int nd = at_fit(a, pl, s, from, at, g->owner, as_reach(idx, bomb[i], 0), (float)unit_get_hp(bomb[i]), g->w, ndl, fhp, fprice, fd, &pn, &dmg);
                if (dmg < 0) continue;
                in_reach = 1;
                if (nd < 0) { guns = 1; continue; }
                go = bomb[i]; gp = pn; gnd = nd; gfrom = from; gdmg = dmg;
                break;
            }
            for (int k = 0; !go && !in_reach && k < a->nport; k++) {   // none ready: one bought would fly from an Airport
                int nd = at_fit(a, pl, s, a->port[k], at, g->owner, type_reach, a->maxhp, g->w, ndl, fhp, fprice, fd, &pn, &dmg);
                if (dmg < 0) continue;
                in_reach = 1;
                guns |= nd < 0;
                if (!guns) break;
            }
            if (!a->nport && !nb) in_reach = 1;   // no Airport yet: one is asked for with the first bomber
            why = go ? ATW_GO : !in_reach ? ATW_REACH : guns ? ATW_GUNS : ATW_BUSY;
        }
        if (!c || (why_best != ATW_GO && why > why_best)) why_best = why;
        cwhy[c] = (uint8_t)why; cndl[c] = (uint8_t)ndl;
        if (g->mob * 2.0f >= g->w && (s->mob_w <= 0 || (s->mob_why != ATW_GO && why > s->mob_why))) { s->mob_w = g->w; s->mob_at = at; s->mob_why = why; }
        if (why == ATW_GUNS && door < 0) door = c;
        // WORTH IT: one more wanted for it - it gets there now
        if (!g->friends && (why == ATW_BUSY || why == ATW_GO)) { wanted += g->w >= AT_BUY_X * s->price; still++; }
        if (!go) continue;
        int k = 0;
        while (k < s->nb && s->b[k].id != unit_get_serial(go)) k++;
        struct at_bomber *b = &s->b[k];
        if (!cl_take(go, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY)) continue;
        // THE DECOYS: taken now. They gather at a point short of their guns' reach and go in by where the bomber is (the
        // watch: no reckoned take-off holds - 2026-12-14, bomber and decoys of one Airport, the decoys first and the bomber
        // 7 s after them by its plan: it was 42 s to 7 tiles from its target, behind the planes the Airport sent up before
        // it, its 3 decoys down before it was there). The bomber waits in its Airport until they are in the air where its
        // way is no longer than theirs (one out of its Airport cannot wait: no sortie then)
        float tfm = 0;
        b->ndec = 0;
        for (int j = 0; j < ndl && b->ndec < gnd; j++) {
            ee_unit *f = fr[dl[j]];
            float t = sqrtf((float)ivec2_dist2(a->port[dct_port(a, f)], at));
            t = (t > gp.ein ? t - gp.ein : 0.0f) / fsp;
            if (!cl_take(f, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY)) continue;
            fused[dl[j]] = 1; b->din[b->ndec] = 0; b->dec[b->ndec++] = unit_get_serial(f);
            if (t > tfm) tfm = t;
        }
        int up = unit_on_map(go);
        float lall = sqrtf((float)ivec2_dist2(gfrom, at)), lb = lall > gp.ein ? lall - gp.ein : 0.0f;
        float tb = lb / a->speed + (up ? 0.0f : AT_UP_S), td = gnd ? tfm + AT_DECOY_UP + AT_DECOY_NEXT * (float)(gnd - 1) + AT_DECOY_LEAD : 0.0f;
        int wait = gnd && !up && td + AT_STAGE_S >= tb;
        b->tx = g->x; b->ty = g->y;
        if (b->ndec < gnd || (gnd && up && td > tb) || (!wait && !at_order(go, gp.wp.x >= 0 ? NULL : g->u, gp.wp))) { at_decoys(pl, idx, s, b, now, 0, -1.0f, 1); cl_end(go, CLW_BOMBERS); cwhy[c] = ATW_BUSY; continue; }
        int pk = dct_port(a, go);
        b->state = wait ? ATS_WAIT : gp.wp.x >= 0 ? ATS_OUT : ATS_ATTACK; b->wpd = gp.wp.x >= 0; b->wp = gp.wp; b->from = gfrom;
        b->tgt = g->id; b->home = pk >= 0 ? a->port_id[pk] : 0; b->t0 = now ? now : 1; b->out = 0; b->drop_t = 0;
        b->worth = b->last_w = g->w; b->loaded = 1;
        b->dmg0 = gdmg; b->past = 0; b->hp0 = b->hp_seen = unit_get_hp(go);
        b->dec_need = (uint8_t)gnd; b->dec_sent = 0; b->in = 0; b->ein = gp.ein; b->dec_o = 0; b->lb = lb; b->td = td;
        b->stage = gnd ? at_stage(a, gfrom, at, gp.ein) : at;
        b->go_t = now + (uint32_t)((td + AT_WAIT_S) * 1000.0f);
        s->sorties++; s->dec_runs += gnd > 0; ready--;
        int esc = 0;
        if (a->nf[pslot(g->owner)] > 0) {   // THE ESCORT: short of the target on its way in
            ivec2 f0 = gp.wp.x >= 0 ? gp.wp : gfrom;
            float dx = (float)(f0.x - at.x), dy = (float)(f0.y - at.y), l = sqrtf(dx * dx + dy * dy);
            if (l > AT_ESCORT_OFF) {
                g_at_escort[idx].at = iv2(at.x + (int)(dx / l * AT_ESCORT_OFF), at.y + (int)(dy / l * AT_ESCORT_OFF));
                g_at_escort[idx].t = now ? now : 1; g_at_escort[idx].want = esc = AT_ESCORT;
            }
        }
        if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber at type %d of P%d at %.0f,%.0f - the blast (%.1f tiles) worth %.0f (%.0f of it soldiers and ships), its price %.0f; from %d,%d, %d tiles, %s %d,%d; damage expected %.0f of its %d hit points, "
                              "anti-air known %d%s\n", idx, now / 60000.0, unit_type_id(g->u), g->owner, g->x, g->y, s->area, g->w, g->mob, s->price, gfrom.x, gfrom.y, (int)sqrtf((float)ivec2_dist2(gfrom, at)),
                              gp.wp.x >= 0 ? "round by" : "straight at", gp.wp.x >= 0 ? gp.wp.x : at.x, gp.wp.x >= 0 ? gp.wp.y : at.y, gdmg, unit_get_hp(go), a->n, esc ? ", an escort asked for" : "");
        if (g_log && gnd) log_locked("# atomic:   %d decoys (type %d, %.0f hit points, %.0f each) draw the guns that reach its target from %.1f tiles out: %.1f of them expected lost; they gather at %d,%d, %s\n", gnd, ftype, fhp, fprice, gp.ein,
                                     gp.lost, b->stage.x, b->stage.y, wait ? "the bomber waits in its Airport until they are in the air" : "the bomber goes first");
        for (int j = 0; g_log && g_autotest && j < a->n; j++)
            if (ivec2_dist2(a->t[j].at, at) <= 30 * 30)
                log_locked("# atomic:   a gun known: type %d of P%d at %d,%d (%d tiles from the target), reach %.1f, %.1f a second at it, %.1f at a decoy%s\n", a->t[j].type, a->t[j].owner, a->t[j].at.x, a->t[j].at.y,
                           (int)sqrtf((float)ivec2_dist2(a->t[j].at, at)), a->t[j].r, a->t[j].dps, fd[j], gnd && at_covered(&a->t[j], at) ? " - the decoys'" : "");
    }
    if (s->mob_w > 0) { s->mob_looks++; s->mob_whys[s->mob_why]++; }
    s->best_why = why_best; s->whys[why_best]++;
    // THE DOOR: a bomber ready and the guns in its way - the value wing's position
    if (door >= 0 && ready > 0) { g_at_door[idx].at = iv2((int)cand[door].x, (int)cand[door].y); g_at_door[idx].t = now ? now : 1; s->doors++; }
    // BOUGHT: as many as there are targets worth one, at most AT_MAX; THE WISH lasts AT_WANT_MS while a target worth a
    // sortie is left (a blast's worth comes and goes with the units in it: a saving begun at a look and dropped at the
    // next never bought one)
    if (wanted > AT_MAX) wanted = AT_MAX;
    if (wanted) { if (wanted > s->want_n || !s->want_t || now - s->want_t >= AT_WANT_MS) s->want_n = wanted; s->want_t = now ? now : 1; }
    else if (s->want_t && now - s->want_t < AT_WANT_MS && still) wanted = s->want_n < still ? s->want_n : still;
    int mass = AT_MASS(idx) ? atm_tick(pl, idx, s, a, atd, ast, cand, nc, cwhy, bomb, nb, now) : 0;   // THE MASS: its strike flown where it has the bombers ...
    if (nb + s->asked < wanted && may_build(pl, type)) at_train(pl, idx, s, type, nb, now);
    else if (nb + s->asked < mass && may_build(pl, type)) atm_train(pl, idx, s, type, nb, now);   // ... one more bought where it has not
    if (g_log && g_autotest && (!s->log_t || now - s->log_t >= 60000)) {
        s->log_t = now ? now : 1;
        log_locked("# atomic: P%u at %.1f min: %d atomic bombers (%d ready, %d asked for; type %d, its blast %.1f tiles, its price %.0f), wanted %d | the best blast worth %.0f at %d,%d of %d weighed: %s | "
                   "so far %u ordered, %u sorties, %u bombs dropped (worth taken %u), %u back, lost %u (%u with the bomb), its own side's units in a blast %u | turned home %u: %u target gone, %u after something else, "
                   "%u its own side in the blast, %u no longer worth it, %u its hit points, %u out too long, %u no record, %u its decoys | the wing asked to open the guns %u looks, escorts %u fighters | decoys: %d fighters ready, %u sorties with them, "
                   "%u sent, %u lost | an army or a fleet (a blast mostly soldiers or ships): now worth %.0f at %d,%d: %s; at %u looks so far one was known: %u flown, %u no bomber, %u the guns, %u beyond reach, %u its own side, %u not worth it\n",
                   idx, now / 60000.0, nb, ready, s->asked, type, s->area, s->price, wanted, s->best_w, s->best_at.x, s->best_at.y, nc, k_atw[why_best],
                   s->trained, s->sorties, s->dropped, s->worth_hit, s->back, s->lost, s->lost_loaded, s->friends_hit,
                   s->turned[0] + s->turned[1] + s->turned[2] + s->turned[3] + s->turned[4] + s->turned[5] + s->turned[6] + s->turned[7], s->turned[ATA_GONE], s->turned[ATA_OTHER], s->turned[ATA_FRIENDS], s->turned[ATA_WORTH],
                   s->turned[ATA_HP], s->turned[ATA_LATE], s->turned[ATA_LOAD], s->turned[ATA_DECOYS], s->doors, s->escorts, nfr, s->dec_runs, s->dec_sent, s->dec_lost,
                   s->mob_w, s->mob_at.x, s->mob_at.y, k_atw[s->mob_why], s->mob_looks, s->mob_whys[ATW_GO], s->mob_whys[ATW_BUSY], s->mob_whys[ATW_GUNS], s->mob_whys[ATW_REACH], s->mob_whys[ATW_FRIENDS], s->mob_whys[ATW_WORTH]);
        for (int c = 0; c < nc && c < 6; c++) {
            log_locked("# atomic:   weighed: a blast worth %.0f (%.0f of it soldiers and ships) at %.0f,%.0f of P%d, %d of its own side's units by it: %s\n", cand[c].w, cand[c].mob, cand[c].x, cand[c].y, cand[c].owner, cand[c].friends, k_atw[cwhy[c]]);
            if (cwhy[c] != ATW_GUNS || !a->nport) continue;   // behind guns: what its way takes alone and with every decoy there is
            struct at_plan p0, pn;
            ivec2 at = iv2((int)cand[c].x, (int)cand[c].y);
            int cov = 0;
            for (int j = 0; j < a->n; j++) cov += at_covered(&a->t[j], at);
            float d0 = at_way(a, pl, a->port[0], at, cand[c].owner, type_reach, s->area, 0, fhp, fd, &p0), dn = at_way(a, pl, a->port[0], at, cand[c].owner, type_reach, s->area, cndl[c], fhp, fd, &pn);
            log_locked("# atomic:     behind the guns (%d of them the decoys'): from its Airport at %d,%d the way takes %.0f of its %.0f hit points alone, %.0f with the %d fighters it could send (%.1f of them expected lost, each %.0f); "
                       "a gun assumed where it hasn't looked %d\n", cov, a->port[0].x, a->port[0].y, d0, a->maxhp, dn, cndl[c], pn.lost, fprice, a->has_aa[pslot(cand[c].owner)] && !ah_looked(pl, at));
        }
    }
}
internal void atomic_mass_new_game(void);
internal void atomic_new_game(void) { memset(g_at, 0, sizeof g_at); memset(g_at_escort, 0, sizeof g_at_escort); g_at_nt = -1; atomic_mass_new_game(); }
