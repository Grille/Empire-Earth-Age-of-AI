// THE TERRITORIES AS AN AI SEES THEM (game/territory.c splits the map; the player 2026-11-13: "the ai can than decide if
// it want an teretory, armies ... are stationed in one or send to move to one" - and, the split looked at: "the default
// 40 look good, we can continue"). The first part of the AI that decides by them: the citizens of a territory that is
// being lost ([ai_base] territory_shelter (gone 2026-11-28: always on)).
// What was wrong (expand.c THE OUTPOST, 2026-11-13): 57-347 citizens killed at the outposts a 12 games, 5-11 enemy land
// soldiers near each kill against the outpost's own 1-3. citizens_safety (attack.c) decides citizen by citizen and site
// by site - one whose site lies beside its drop site is "at home already" and works on, one sent back walks 5 tiles
// and is given the same mine again. Nobody says "this place is being lost".
// Every TV_EVERY per AI, honestly (what it sees now and the soldiers it saw there in the last TV_MEMORY - not
// territory.c's facts, which are the truth):
//   a territory's foes - enemy land soldiers in it or within TV_NEAR tiles of it (a fight knows no border: a drop
//             site 3 tiles across one was the first "refuge"); TV_FORCE of them and it is looked at closer (4 at
//             first: 3 soldiers killed two landings of 8 citizens with a guard of 1 each before it counted);
//   its guard - the AI's land soldiers in it and its defences standing in it;
//   UNSAFE  - the guard loses (stats.c st_ratio under TV_LOSING), until it wins (TV_HOLD) or the foes are gone, and
//             for TV_CALM after the last look that said so.
// While a territory is unsafe (level 1): every citizen in it goes into a Fortress with room on its land within TV_REACH
// tiles (bunker.c's shelter, let out when the territory is safe again), else to its nearest drop site on foot in a
// territory that is not, by a way the enemy doesn't reach (tv_refuge; none: out of its reach, or it stays); the site searches give no site in it
// (sites.c), so nobody is sent back in. Level 2 (measured below, its code gone 2026-11-28): an outpost with the fort option built a Fortress
// right after its drop site - without one an island's citizens have nowhere to go (after the
// second tower at first: laid 14 minutes after the landing; of 241 citizens killed at outposts 215 died before one stood).
// MEASURED 2026-11-14 (head-to-head, mirrored, 12 games a cell, 60 min, Small Islands from epoch 9, 4 AIs, the standard
// map and map_scale=large, with - without per game; citizens killed A -> B summed over the cells):
//   under 1.0, calm 20 s, level 2 (Fortress after the second tower; 4 cells, seeds 1-12): citizens 1305 -> 1053,
//     soldiers -3 (se 7), +8 (9), -7 (7), -8 (10), losses -1, -16 (6), +1, -4, workers +3, +3, +8, 0;
//   the same, level 1 (2 cells): citizens 775 -> 484, soldiers -3 (11), -7 (8), workers +4 (5), +4 (6);
//   under 1.5 and safe again from 3.0, calm 45 s (one outpost's trace: 12 soldiers against its 3 towers came out 1.9 -
//     each tower counted as if it covered the fight - the Fortress let 14 citizens out, dead 3 minutes later; the
//     state turned 8 times in 15 minutes), Fortress right after the drop site, level 2 (2 cells): citizens 739 -> 547,
//     soldiers -5 (6), -14 (13), workers -12 (6), -4 (7);
//   that with the Fortress's wood reserved (expand.c expand_hold: 8-9 built a 12 games instead of 2-4), level 2 (4
//     cells): citizens 1532 -> 1281, soldiers -7 (9), -11 (11), +2 (12), -5 (13), workers -14 (7), -7 (12), -5 (6), -7 (4);
//   that at level 1 (2 cells): citizens 634 -> 655, soldiers -4 (10), -1 (11), workers -2 (6), 0 (6).
// All 192 games: citizens killed 4985 -> 4020 (-19%), at the outposts up to -46% - and the army no larger for it: 11
// of 14 cells a few soldiers fewer (-5 on average, each within its noise). The outpost's Fortress costs workers and
// comes too late all the same: with the wood reserved 339 of 399 citizens killed at outposts still died before one
// stood, a quarter within a minute or two of the landing (soldiers already on the island: nothing is built yet).
// The holding-on saved no more citizens. So level 2 lost and is gone; level 1 is what plays.
// What the shelter can't mend is the landing itself - where to land and with what guard.
// THE SYSTEM, ON (2026-11-14, the player: "switch evrething on, including harbours and towers"): the shelter here,
// armies.c HELD GROUND and FRONT STATION, expand.c FRONT GUARDS, fleet.c FLEET STATION and HARBOURS, BORDER TOWERS
// below. He had asked of my part-by-part runs: "does it make sence to fully messure the single components before the
// full system is built? i wonder if our test run into evolutionary dead ends" - so it was built whole and measured as
// one (all on against all off, head-to-head, mirrored, 12 games a map, 90 min, 4 AIs; land territories held a player
// off -> on, citizens killed off -> on, the army):
//   the five without harbours and border towers: Small Islands from epoch 9 1.46 -> 1.75, 615 -> 473, soldiers -7 (se
//     9); map_scale=large 2.79 -> 3.08, 901 -> 711, soldiers -3 (14); Continental huge from epoch 5 6.29 -> 5.54, 1532
//     -> 733, kills +39 (28), losses -28 (16);
//   with harbours on the fleet's station sea only: 1.67 -> 1.58, 553 -> 440, soldiers +7 (10); 2.71 -> 2.71, 944 ->
//     837, soldiers +14 (11); 6.04 -> 6.21, 1678 -> 984, losses -39 (14);
//   with a harbour a sea territory (his rule, as shipped): 1.75 -> 1.46, 522 -> 326, losses -19 (13); 3.08 -> 2.58, 814
//     -> 1224, soldiers -13 (14), kills -28 (19); 6.25 -> 6.29, 1613 -> 960, kills +21 (20).
// Harbours and border towers are on by his call and not by these numbers: "stuff like that wont pay in the tests,
// since sneak attacks from behind arent really in the ai yet".
// ONE PART OUT (2026-11-14: the shipped system against the same without one part, head-to-head, mirrored, 12 games a
// map, 90 min; land territories held a player with -> without the part, Small Islands large from epoch 9 | Continental
// huge from epoch 5). A part that cannot act on a map (front guards on Continental) still moved 0.8 there: differences
// below that are noise at 12 games.
//   territory_shelter 2.79 -> 2.50 | 6.38 -> 6.17, Continental citizens killed 746 with, 1789 without: earns its place;
//   fleet_station 2.96 -> 2.58 | 6.17 -> 6.00, islands soldiers -17 (se 12) without; border_towers 2.75 -> 2.67 | 5.75
//   -> 5.75; force_at_front 2.75 -> 2.83 | 5.71 -> 5.83; raid_held_ground 2.54 -> 2.75 | 5.62 -> 6.29, Continental
//   citizens killed 1029 with, 669 without: none of the four told from noise;
//   front_guards 2.33 -> 3.12 | 6.54 -> 5.71, islands without: soldiers +16 (12), kills +32 (14): leans against it there;
//   harbours 2.50 -> 3.00 | 5.42 -> 6.12, islands without: soldiers +16 (9), kills +45 (15), Continental 4 of 24 AIs
//   with harbours dead, none without: the one part that costs on both maps. Islands: 6 docks a player either way, the
//   side with harbours lost 81 warships a player and sank 57 (without: 65 and 90). Continental: 4 docks a player
//   instead of 1, no warship and no fishing boat from them, the harbours' towers out of the stone of the town's (as
//   many towers in all). NOT the cause: the fleet's fallback bonus for its station's sea (fleet.c HB_RALLY) - cut to a
//   tie-break against the shipped 3 towers' worth, 12 island games: warships lost 71 against 73, sunk 69 against 74,
//   territories 2.42 against 2.62. Not looked into yet: warships trained at docks spread over several seas.
// THE VIEW ALWAYS RUNS (2026-11-14, the armies next - the player: "turn it on ... than continue with armies"): the
// counting and the judging above for every AI whatever the shelter's setting (tv_unsafe alone asks that), so that
// what comes next can read it. Read only so far: each territory it HOLDS (TV_HELD or more of its buildings) with the
// guard it has there and the guard it would want - the towns' and outposts' rule (a third of its citizens there, 3
// at least, 8 when enemy soldiers were seen there in the last TV_FOE_MEMORY, TV_GUARD at most) - in the log
// (# tview: ... holds) and on the overlay; armies.c and ai_overlay.c name the territory each army is in and bound
// for.
// FRONT AND BACKLAND (2026-11-14, read only so far). The player, asked how he splits his army between holding ground
// and the main force: "the backland is nerly undefended in my case, my focus is on not letting anething go so far in,
// that includes islands too, piece by piece they become backland too as i gain more map control, water for the ai:
// terretories can also be held and guarded". So each AI's territories get a ROLE: a land territory it holds, or a
// sea it claims (below), is a FRONT when it borders ground or water that neither it nor an ally holds - the open
// border (its own kind) and the shore (the other kind) counted in tiles - and BACKLAND when everything round it is
// held. A sea is a front until the shores and seas beyond are.
// THE SEAS' CLAIM (2026-11-20; until then a sea was held by TV_SHIPS = 2 of its warships there, more than twice the
// enemy's it saw - the player: "deciding ownership, backsea, front by ships is messy ... like land it should be simply
// claimed by who owns the neighboring land territories, as well as a new open sea flag (no neighboring land), which the
// ai may choose to explore and patrol with a fleet but never claim"): a sea is claimed by the land along it - TV_SHORE
// tiles of shore at least (a corner's touch claims nothing) of a land territory it holds; an ally's land makes it
// friendly. A BORDER SEA: its land and, on the same terms, land with an enemy's building it has seen (ebld) - claimed
// by both sides, a front for both, never friendly (his rule: "both should pay close attention to it"): the land along
// it a front too, the fleet's station and the squadrons' zones weigh it as a sea where enemy warships were seen. An
// OPEN SEA: no land along it - claimed by nobody, ever; for the squadrons' scouts an unheld one (squadrons.c: looked at
// twice as eagerly) and a front for the sea beside it. What warships stand where is the threat, not the claim: the
// harbour's second tower (tv_sea_threat), the station's weight
#define TV_SHORE 5
enum { TVR_NONE, TVR_FRONT, TVR_BACK };
#define TV_HELD 3
// a land territory is its own: TV_HELD of its buildings there (any but a wall's pieces: a field, a house, a tower),
// or - the game's computer player off - one defence of its (a tower, a fortress): build.c's CLAIM, the player
// 2026-11-15: "the ai also dosnt yet clam territoires that have no resources in it, they are still needed for map
// control"
// What holds, with the game's computer player off (the player, the same day: "unfinished buildings shouldnt count,
// also only building that can demage (tower) or prodcue, towncenter/capitol, barracks etc, just a settlemt or a stray
// house should not count as holding an territory"): one finished building of its that shoots (a tower) or
// trains (a Town Center, a Capitol, a Barracks and the other production buildings, a Dock; not a Fortress) - tv_terr.hold counts
// them. With the game's computer player on as it was measured: TV_HELD of any.
#define TV_HOLDS(idx, t) (GAME_AI(idx) ? (t)->bld >= TV_HELD : (t)->hold >= 1)
// AN ALLY'S GROUND, AN ALLY'S MINES (the player 2026-12-13: "an ai should respect an allys territory and mines,
// espacialy towrads human players it comes of as anyoing having the ai rush in trying to use the players mines"): work.c
// wk_cost asked of an ally's buildings in a territory only when the AI had none there - a Settlement or a tower of its
// own made the ally's land its to work, and its own land had no word for an ally's mine by its border. Now a territory
// where an ally holds what TV_HOLDS counts (ahold: a Town Center, Capitol, tower or production building of a trusted
// ally; an untrusted one's are an enemy's already) and the AI has no Town Center or Capitol of its own (town) is the
// ally's: not worked, nothing laid there for its citizens (wk_cost 0). And a mine or bush within TV_ADROP_R of an
// ally's Town Center, Capitol or Settlement (g_tv_adrop, trusted or not) is the ally's wherever it lies
// (work.c wk_site_cost), and no foundation of its goes there (build.c bd_spot: on a tiny map of 6 its farms stood 3
// tiles from the ally's Capitol) - unless one of its own is nearer (g_tv_odrop: two allied towns side by side share
// what lies between them, each the side nearer it). Round an ally's Town Center or Capitol only a Town Center or Capitol
// of its own is nearer, not a Settlement (g_tv_otown): a Settlement by a herd 11 tiles from the ally's Capitol made
// the land between its and the AI's, and from there four Settlements, a tower, a granary and its fields went up 5 to 9
// tiles from the Capitol (a tiny map of 6, seed 8). An ally's Settlement is a mine's: an own one nearer shares it.
// A vassal's Settlement by a mine its lord lets it work (ai/mining.c) makes nothing its: the mines round it stay the lord's.
// A NEIGHBOUR'S GROUND (the player 2026-12-25, diplo.c TRESPASS: soldiers and buildings of a player at peace on an
// AI's ground are an aggressive act - so an AI keeps off a neighbour's ground itself): a neighbour at peace (neutral:
// not allied, not at war) is an ally here - the mines round its Town Center, Capitol or Settlement are its (g_tv_adrop,
// tv_ally_site: no foundation, no work) -, and a territory where such neighbours hold more of what TV_HOLDS counts than
// the AI (nhold) and the AI has no Town Center or Capitol is theirs (TV_NEIGHBOURS): not held (FRONT AND BACKLAND below -
// no station of its soldiers there, nothing worked: work.c wk_cost, their buildings in ebld), and no foundation of its
// laid there (build.c bd_spot_on, tv_neighbours_at - its Houses and a Settlement went up on a neighbour's ground beside
// its own, 24 and 4 counts of trespass in 40 minutes, the neighbour's opinion at the cap). A Town Center or Capitol of a
// neighbour's there (ntown) makes the ground no AI's own (tv_own_ground): it may build round its own town.
// Ground both hold alike is neither's (tv_own_ground: no trespass counted there). Their towns had grown into each
// other in the player's game: Settlements and houses 1-5 tiles from the other's, two town walls winding between them.
#define TV_NEIGHBOURS(t) ((t)->nhold > (t)->hold && !(t)->town)
// THE WATCH (the player 2026-12-25, of TRESPASS: "the ai should also react strategicly to it, bringin in soilders ready
// to devend in case the trespasers arent just moving trough"): a neighbour's land soldiers at peace in a territory that is
// its own ground (tv_own_ground) for TV_LINGER in a row - not a march through - are watched: the most of them seen
// (watch) asks for a guard there as an attack does, their number and one (produce.c SHARES), held TV_WATCH_HOLD after
// they are gone or have stopped lingering, and the guard stands between them and its place there (stations.c ORDERS).
// No attack: they are no enemy until a war (then they are foes as any). watch.eeai: the player's 12 Macemen 10 tiles
// from an AI's Capitol - from 0 of its 8 soldiers within 15 tiles of them to 7 in 6 minutes, home again once they left.
#define TV_LINGER 90000
#define TV_WATCH_HOLD 60000
#define TV_ADROP 256
#define TV_ADROP_R 10
internal ivec2 g_tv_adrop[PLAYER_SLOTS][TV_ADROP], g_tv_odrop[PLAYER_SLOTS][TV_ADROP];
internal int g_tv_adrop_n[PLAYER_SLOTS], g_tv_odrop_n[PLAYER_SLOTS];
internal unsigned char g_tv_atown[PLAYER_SLOTS][TV_ADROP], g_tv_otown[PLAYER_SLOTS][TV_ADROP];   // 1: a Town Center or Capitol, 0: a Settlement
internal int tv_ally_site(unsigned idx, ivec2 p) {
    idx = pslot(idx);
    for (int k = 0; k < g_tv_adrop_n[idx]; k++) {
        int da = ivec2_dist2(g_tv_adrop[idx][k], p), mine = 0;
        if (da > TV_ADROP_R * TV_ADROP_R) continue;
        for (int j = 0; j < g_tv_odrop_n[idx] && !mine; j++) mine = (g_tv_otown[idx][j] || !g_tv_atown[idx][k]) && ivec2_dist2(g_tv_odrop[idx][j], p) <= da;
        if (!mine) return 1;
    }
    return 0;
}
internal int tv_holder(ee_unit *u, ee_unit_type *td) {
    int t = unit_type_get_id(td);
    float rng, att;
    if (!unit_is_built(u)) return 0;
    if (t == UT(B_FORTRESS)) return 0;   // the player, the same day: "carefull with the fortress, it only stores units, its not a devensive building"
    if (t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || defence_stats(u, &rng, &att)) return 1;
    for (int k = 0; k < AM_NK; k++) if (g_ut[k_am_bld[k]] >= 0 && g_ut[k_am_bld[k]] == t) return 1;
    return 0;
}
#define TV_GUARD 12
#define TV_FOE_MEMORY 300000
#define TV_EVERY 2000
#define TV_MEMORY 60000
#define TV_FORCE 2
#define TV_NEAR 8                 // an enemy soldier counts for every territory this near to it
#define TV_LOSING 1.0f            // the guard under this against the foes: being lost
#define TV_HOLD 1.0f              // ... and safe again from this on (the same: no holding on - MEASURED below)
#define TV_CALM 20000
#define TV_HOT 8                  // territories looked at closer a pass
enum { TV_QUIET, TV_FOES, TV_UNSAFE };
struct tv_terr { uint8_t state, role, friendly, open_sea, border; short foe, fin, sold, def, hold, cit, bld, want, ships, eships, abld, ebld, tbld, open, shore, coast, ahold, nhold, ntown, town, nsold, watch; int fish, etw; float ratio; uint32_t unsafe_t, foe_t, eship_t, nsold_t, watch_t; };   // nsold: a neighbour's soldiers at peace in it, since nsold_t; watch: THE WATCH   // bld: its buildings there; ebld: an enemy's it has seen there (work.c: no ground to settle) and those of an ally it doesn't trust yet; tbld: of them the enemies' alone, etw: those by what each counts (THE TARGETS, THE TARGETS BY ROLE below); coast, fish: THE SEAS (a water's shore along land it holds, the food in the fish it has seen there); want: the guard a held one would want; foe_t: enemy soldiers seen there last; fin: of the foes those in it, not only near (stations.c FOES AT THE BORDER)
internal struct tv_st {
    unsigned version; int n; struct tv_terr *t;
    uint32_t tick, log_t;
    unsigned turned, sheltered, refuge, refused, kept_in;   // the log's: territories turned unsafe, citizens into a fortress, sent to a refuge, sites refused, fortresses kept shut
    int hot0;                     // where the next pass starts looking for territories to judge, while more than TV_HOT qualify
    unsigned crowded, crowd_max;  // the log's: passes with more than TV_HOT to judge, the most at once
} g_tv[PLAYER_SLOTS];
internal struct st_side g_tv_own, g_tv_foe;
internal int sch_stands(unsigned idx, int r, ivec2 *p);
internal int sch_gathering(unsigned idx);
internal int sch_edge(unsigned idx, ivec2 p);   // scheme.c: a border place towards whom it schemes against
internal void tv_border_towers(ee_player *pl, unsigned idx, uint32_t now);   // BORDER TOWERS (below)
// THE SEAS (below): an AI's waters by sea
struct tv_sea { unsigned ocean; int waters, closed, area, shore, fish, need; };
internal struct tv_seas { int n; struct tv_sea *s; unsigned version; int land_front, held; } g_tvs[PLAYER_SLOTS];   // land_front: tiles of its held land's border with land nobody of its side holds; held: land territories it holds
internal int g_v_sea_island = -1;   // [autotest] v_sea_island=0: without THE SEAS' island rule (the variant players)
internal void tv_seas(unsigned idx);   // THE SEAS (below)
internal void tv_border_walls(ee_player *pl, unsigned idx, uint32_t now);   // BORDER WALLS (below)

// THE TARGETS (2026-12-14): where the force stands to attack from (produce.c's shares: a territory beside enemy
// buildings, by their number) and which territory a push goes into (stations.c: the neighbour with the most) read
// ebld - and since TRUST (diplo.c: an ally not trusted yet is no friendly land, its buildings in ebld so that the
// border beside it is a front) that held the buildings of players it is at peace or allied with. So it pushed into
// their land: 857 of 861 pushes in 7 games of 5 AIs over 70 minutes went into a territory with no enemy building in
// it ("judged 1000000 against 0 of the enemy"), over at once as cleared or claimed, started again at the next look -
// the soldiers walking between its own and its allies' land instead of standing at their stations, the pushes' count
// in the logs worth nothing. tbld is the enemies' buildings alone - what a push goes at and an attack share stands
// for; the border beside an untrusted ally is still guarded as a front (the shares' want).
//
// THE TARGETS BY ROLE (the player 2026-12-14 to the regard plan's last row, whom an AI
// attacks: "yes, go ahead"): shares and pushes asked only how many enemy buildings stand in a territory, whoever's.
// Now each counts as what its owner is to the AI - its personality's attitude.attack_<role> (ai/regard.c
// regard_attack: prey 150%, a ward 50% ...; 100% without a role) -, summed by territory in etw (percent). The shares weigh a territory's enemy buildings times their average (tv_target_pct), a
// push goes into the neighbour with the highest sum - and into none whose buildings all count 0: no push of its own
// into the land of one it sees so (what comes at it is fought as ever: the defence asks no role). By territory, not
// by building: a push into a territory two enemies share goes at whatever stands there. The territory of a mine it claims
// of an enemy (landclaim.c THE WAR FOR IT) counts LC_ATTACK times, and a push beside it goes there. Tests: diplo targets A.
internal int tv_target_pct(const struct tv_terr *t) { return t->tbld > 0 ? t->etw / t->tbld : 100; }
// the pipe's diplo targets A: what each enemy's buildings count as targets of AI ai's, and its view's territories with them
internal void tv_targets_dump(char *out, int ai) {
    ee_player *pl = ai > 0 && ai < PLAYER_SLOTS ? player_at(ai) : NULL;
    if (!pl || !mod_ai(ai)) { REPLY("error: P%d is no AI of the mod\n", ai); return; }
    const struct tv_st *s = &g_tv[ai];
    REPLY("P%d's targets (territories.c THE TARGETS BY ROLE):\n", ai);
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        ee_player *pj = player_at(j);
        if (j == ai || !pj || is_out(pj)) continue;
        if (is_enemy(pl, pj)) REPLY("  enemy P%d, its %s: a building counts %d%%\n", j, regard_role_key(ai, j), regard_attack(pl, ai, j));
        else if (ally_untrusted(pl, pj)) REPLY("  P%d, at peace or allied and not trusted yet: no target, its land no friendly land\n", j);
    }
    for (int r = 0; r < s->n; r++) {
        if (!s->t[r].ebld) continue;
        REPLY("  territory %d at %d,%d%s: %d enemy buildings known, as targets %d%% (sum %d)", r, g_ter.t[r].c.x, g_ter.t[r].c.y,
              s->t[r].role != TVR_NONE ? " (its own)" : "", s->t[r].tbld, tv_target_pct(&s->t[r]), s->t[r].etw);
        if (s->t[r].ebld > s->t[r].tbld) REPLY("; %d of players not trusted yet", s->t[r].ebld - s->t[r].tbld);
        REPLY("\n");
    }
}
// THE LAND OVERRUN (econ.c soldiers_first; the player 2026-12-26: "the ai dosnt know what to do" - Temur's 229 soldiers down
// to 4 in 20 minutes, 1700 gold in the bank and nine in ten orders for a soldier refused for gold): the enemy soldiers in
// or by one territory it has buildings in are more than all the soldiers it has, TV_OVERRUN_MIN at least (two scouts by a
// young town are no war lost) - and for TV_OVERRUN_KEEP after (they step in and out of sight). By territory, not round its base point (diplo.c
// base_threatened: 20 tiles of it): his was in the north, 0 there while the south burned.
#define TV_OVERRUN_KEEP 60000u
#define TV_OVERRUN_MIN 8
internal struct { uint32_t t; int on; } g_tv_over[PLAYER_SLOTS];
internal void tv_overrun_look(const struct tv_st *s, unsigned idx, uint32_t now) {
    int force = 0, most = 0, at = -1, was = g_tv_over[idx].on;
    for (int r = 0; r < s->n; r++) {
        if (g_ter.t[r].water) continue;
        force += s->t[r].sold;
        if (s->t[r].bld > 0 && s->t[r].foe > most) { most = s->t[r].foe; at = r; }
    }
    if (now < g_tv_over[idx].t) was = g_tv_over[idx].on = 0;   // a game before
    if (most >= TV_OVERRUN_MIN && most > force) { g_tv_over[idx].on = 1; g_tv_over[idx].t = now; }
    else if (was && now - g_tv_over[idx].t >= TV_OVERRUN_KEEP) g_tv_over[idx].on = 0;
    if (g_log && was != g_tv_over[idx].on)
        log_locked("# overrun: P%u at %.1f min: %s (%d enemy soldiers in territory %d, %d of its own in all)\n", idx, now / 60000.0,
                   was ? "over - the savings first again" : "its land is overrun - its soldiers pass the savings", most, at, force);
}
internal int tv_overrun(unsigned idx) { return g_tv_over[pslot(idx)].on; }
// work.c ARMS FIRST: its land overrun now or within the last `within` ms
internal int tv_overrun_within(unsigned idx, uint32_t now, uint32_t within) {
    uint32_t t = g_tv_over[pslot(idx)].t;
    return g_tv_over[pslot(idx)].on || (t && now >= t && now - t < within);
}
// an enemy land soldier of pl's that it sees
internal int tv_foe_unit(ee_player *pl, ee_unit *u, ee_unit_type *td) {
    ee_player *o = unit_get_owner(u);
    int fam = unit_type_get_class_id(td);
    return o && o != pl && (fam == CLS_LAND || fam == CLS_LAND_MILITARY_HERO) && unit_type_get_attack(td) > 0 && !is_citizen_type(unit_type_get_id(td)) &&
           player_get_index(o) > 0 && is_enemy(pl, o) && seen_by(u, pl);
}
// the territories a soldier at (x, y) counts for: its own and those within TV_NEAR tiles (the eight ways); the count
internal int tv_reach(int x, int y, unsigned *out) {
    int n = 0;
    for (int k = -1; k < 8; k++) {
        unsigned r = k < 0 ? ter_near(x, y) : territory_at(x + TV_NEAR * k_rm_dx[k], y + TV_NEAR * k_rm_dy[k]);
        int seen = r == TER_NONE || g_ter.t[r].water;
        for (int j = 0; j < n && !seen; j++) seen = out[j] == r;
        if (!seen) out[n++] = r;
    }
    return n;
}
internal int tv_reaches(int x, int y, unsigned terr) {
    unsigned r[9];
    int n = tv_reach(x, y, r);
    for (int j = 0; j < n; j++) if (r[j] == terr) return 1;
    return 0;
}
internal int tv_warship(ee_unit_type *td) {
    int fam = unit_type_get_class_id(td), ty = unit_type_get_id(td);
    return (fam == CLS_NAVAL || fam == CLS_SUBMERGED_NAVAL) && unit_type_get_attack(td) > 0 && !is_transport(ty) && !is_fishing_boat(ty);
}
internal int tv_own_soldier(ee_unit_type *td) { return is_soldier(td) && !is_ship_or_air(td) && !is_transport(unit_type_get_id(td)); }
internal struct { unsigned aside, stay, turned; } g_tv_ways[PLAYER_SLOTS];   // looks at a citizen: sent only out of the enemy's reach, left for want of a calm way; stopped or routed anew on their way
internal void wn_weigh(unsigned idx, struct tv_st *s, const int *aw);   // wonders.c
internal void tv_tick(ee_player *pl, unsigned idx, uint32_t now) {
    struct tv_st *s = &g_tv[idx];
    if (now < s->tick) { free(s->t); memset(s, 0, sizeof *s); }   // a new game
    if (s->tick && now - s->tick < TV_EVERY) return;
    s->tick = now ? now : 1;
    if (!ter_ready()) return;
    if (!s->t || s->version != g_ter.version || s->n != g_ter.n) {
        free(s->t);
        s->t = calloc((size_t)g_ter.n + 1, sizeof *s->t);
        s->version = g_ter.version; s->n = s->t ? g_ter.n : 0;
    }
    if (!s->n) return;
    for (int r = 0; r < s->n; r++) { s->t[r].foe = s->t[r].fin = s->t[r].sold = s->t[r].def = s->t[r].hold = s->t[r].cit = s->t[r].bld = s->t[r].ships = s->t[r].eships = s->t[r].abld = s->t[r].ebld = s->t[r].tbld = s->t[r].ahold = s->t[r].nhold = s->t[r].ntown = s->t[r].town = s->t[r].nsold = 0; s->t[r].fish = s->t[r].etw = 0; s->t[r].ratio = 0; }
    g_tv_adrop_n[idx] = g_tv_odrop_n[idx] = 0;
    int aw[PLAYER_SLOTS];   // THE TARGETS BY ROLE: what a building of each player counts
    for (int j = 0; j < PLAYER_SLOTS; j++) aw[j] = j > 0 && j != (int)idx && player_at(j) ? regard_attack(pl, (int)idx, j) : 100;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (!unit_alive(u) || !unit_on_map(u)) continue;
        float rng, att;
        if (unit_type_get_id(it.td) == UT(RES_FISH)) {   // THE SEAS: the fish it has seen, by sea territory
            unsigned rf = unit_get_amount(u) > 0 && explored_by(u, pl) ? ter_near(unit_get_x(u), unit_get_y(u)) : TER_NONE;
            if (rf < (unsigned)s->n && g_ter.t[rf].water) s->t[rf].fish += unit_get_amount(u);
            continue;
        }
        if (unit_get_owner(u) != pl) {
            unsigned reach[9];
            int nn = tv_foe_unit(pl, u, it.td) ? tv_reach(unit_get_x(u), unit_get_y(u), reach) : 0;
            for (int j = 0; j < nn; j++) if (reach[j] < (unsigned)s->n) s->t[reach[j]].foe++;
            unsigned fi = nn ? ter_near(unit_get_x(u), unit_get_y(u)) : TER_NONE;
            if (fi < (unsigned)s->n) s->t[fi].fin++;
            ee_player *o = unit_get_owner(u);   // the enemy's warships it sees, an ally's buildings
            unsigned ro = o && player_get_index(o) > 0 ? ter_near(unit_get_x(u), unit_get_y(u)) : TER_NONE;
            if (o && o != pl && player_get_index(o) > 0 && !is_enemy(pl, o) && g_tv_adrop_n[idx] < TV_ADROP) {   // AN ALLY'S MINES: its town buildings, trusted or not - and a neighbour's at peace (A NEIGHBOUR'S GROUND)
                int ot = unit_type_get_id(it.td);
                if (ot == UT(B_TOWN_CENTER) || ot == UT(B_CAPITOL) || (ot == UT(B_SETTLEMENT) && !mr_ground((unsigned)player_get_index(o), unit_get_tile(u), 0))) { g_tv_atown[idx][g_tv_adrop_n[idx]] = ot != UT(B_SETTLEMENT); g_tv_adrop[idx][g_tv_adrop_n[idx]++] = unit_get_tile(u); }
            }
            if (ro < (unsigned)s->n && o != pl && !is_enemy(pl, o) && !is_ally(pl, o) && tv_own_soldier(it.td) && unit_on_map(u) && s->t[ro].nsold < 0x7FFF) s->t[ro].nsold++;   // THE WATCH
            if (ro < (unsigned)s->n) {
                int ofam = unit_type_get_class_id(it.td);
                if (is_enemy(pl, o) || ally_untrusted(pl, o)) {   // diplo.c TRUST: an ally not trusted yet - its land no friendly land, the border beside it a front
                    if (!is_enemy(pl, o)) {
                        if ((class_is_building(ofam)) && !is_wall(unit_type_get_id(it.td)) && s->t[ro].ebld < 0x7FFF) s->t[ro].ebld++;
                        if ((class_is_building(ofam)) && !is_ally(pl, o)) {   // A NEIGHBOUR'S GROUND
                            int ot = unit_type_get_id(it.td);
                            s->t[ro].nhold = (short)(s->t[ro].nhold + tv_holder(u, it.td));
                            s->t[ro].ntown = (short)(s->t[ro].ntown + (ot == UT(B_TOWN_CENTER) || ot == UT(B_CAPITOL)));
                        }
                    }
                    else if (tv_warship(it.td) && seen_by(u, pl)) { s->t[ro].eships++; s->t[ro].eship_t = now ? now : 1; }
                    else if ((class_is_building(ofam)) && !is_wall(unit_type_get_id(it.td)) && seen_by(u, pl) && s->t[ro].ebld < 0x7FFF) { s->t[ro].ebld++; s->t[ro].tbld++; s->t[ro].etw += aw[pslot(player_get_index(o))]; }   // in sight or remembered (attack.c seen_by) - not every one on ground it ever explored (a computer player has the whole map explored from the start: it knew each enemy building as it was laid)
                }
                else if ((class_is_building(ofam)) && !is_wall(unit_type_get_id(it.td))) { s->t[ro].abld++; s->t[ro].ahold = (short)(s->t[ro].ahold + tv_holder(u, it.td)); }   // not a wall's pieces: see bld
            }
            continue;
        }
        unsigned r = ter_near(unit_get_x(u), unit_get_y(u));
        if (r >= (unsigned)s->n) continue;
        {
            int fam = unit_type_get_class_id(it.td);
            if (is_citizen_type(unit_type_get_id(it.td))) s->t[r].cit++;
            else if (is_wall(unit_type_get_id(it.td))) continue;   // a wall's pieces hold no territory (three of a front's wall across a border made the land behind "held") - by the role (walls, gates): the game's wall flag is on the towers too, which from 219186e1 to here counted neither as buildings nor as defences
            else if (class_is_building(fam)) {
                s->t[r].bld++; s->t[r].def += defence_stats(u, &rng, &att) != 0; s->t[r].hold = (short)(s->t[r].hold + tv_holder(u, it.td));
                int ot = unit_type_get_id(it.td);
                s->t[r].town = (short)(s->t[r].town + (ot == UT(B_TOWN_CENTER) || ot == UT(B_CAPITOL)));   // AN ALLY'S GROUND
                if ((ot == UT(B_TOWN_CENTER) || ot == UT(B_CAPITOL) || (ot == UT(B_SETTLEMENT) && !mr_ground(idx, unit_get_tile(u), 0))) && g_tv_odrop_n[idx] < TV_ADROP) { g_tv_otown[idx][g_tv_odrop_n[idx]] = ot != UT(B_SETTLEMENT); g_tv_odrop[idx][g_tv_odrop_n[idx]++] = unit_get_tile(u); }   // AN ALLY'S MINES
            }
            else if (tv_own_soldier(it.td)) s->t[r].sold++;
            else if (tv_warship(it.td)) s->t[r].ships++;
        }
    }
    struct intel *in = &g_intel[idx];
    for (int k = 0; k < in->n; k++) {   // an enemy building it remembers that is gone out of its sight: it still stands for it until it looks (intel.c)
        struct intel_rec *q = &in->r[k];
        ee_player *o = q->owner > 0 && q->owner < PLAYER_SLOTS ? player_at(q->owner) : NULL;
        if (q->kind != 0 || q->u || q->x < 0 || !o || !is_enemy(pl, o) || is_wall(q->type)) continue;
        unsigned ro = ter_near(q->x, q->y);
        if (ro < (unsigned)s->n && s->t[ro].ebld < 0x7FFF) { s->t[ro].ebld++; s->t[ro].tbld++; s->t[ro].etw += aw[pslot(q->owner)]; }
    }
    int lt = lc_target((int)idx);   // the mine it claims of an enemy (landclaim.c THE WAR FOR IT): the buildings there count LC_ATTACK times
    if (lt >= 0 && lt < s->n) s->t[lt].etw *= LC_ATTACK;
    wn_weigh(idx, s, aw);   // an enemy's Wonder counts more than another building, and is known to all
    for (int k = 0; k < in->n; k++) {   // the soldiers it saw there and doesn't see now
        struct intel_rec *q = &in->r[k];
        ee_player *o = q->owner > 0 && q->owner < PLAYER_SLOTS ? player_at(q->owner) : NULL;
        if (q->kind != 1 || q->x < 0 || !o || !is_enemy(pl, o) || q->t == in->last || now < q->t || now - q->t > TV_MEMORY) continue;
        unsigned reach[9];
        int nn = tv_reach(q->x, q->y, reach);
        for (int j = 0; j < nn; j++) if (reach[j] < (unsigned)s->n) s->t[reach[j]].foe++;
        unsigned fi = ter_near(q->x, q->y);
        if (fi < (unsigned)s->n) s->t[fi].fin++;
    }
    // The territories judged closer this pass: those with foes and something of its own there, at most TV_HOT. While
    // more qualify, each pass starts where the last stopped, so every one is judged within a few passes (the player
    // 2026-11-21, of the first 8 by index only: "do b") - past 8 a territory used to stay unjudged and never turn
    // unsafe however badly it was overrun. With 8 or fewer the pass starts at 0 as it always did: the same game.
    int hot[TV_HOT], nh = 0, nq = 0;
    for (int r = 0; r < s->n; r++) nq += s->t[r].foe >= TV_FORCE && (s->t[r].cit || s->t[r].def || s->t[r].sold);
    int r0 = nq > TV_HOT && s->hot0 > 0 && s->hot0 < s->n ? s->hot0 : 0;
    for (int k = 0; k < s->n && nh < TV_HOT; k++) {
        int r = (r0 + k) % s->n;
        if (s->t[r].foe >= TV_FORCE && (s->t[r].cit || s->t[r].def || s->t[r].sold)) hot[nh++] = r;
    }
    s->hot0 = nq > TV_HOT ? (hot[nh - 1] + 1) % s->n : 0;
    if (nq > TV_HOT) { s->crowded++; if ((unsigned)nq > s->crowd_max) s->crowd_max = (unsigned)nq; }
    for (int h = 0; h < nh; h++) {   // guard against foes, each such territory
        struct tv_terr *t = &s->t[hot[h]];
        st_side_clear(&g_tv_own); st_side_clear(&g_tv_foe);
        ivec2 c = g_ter.t[hot[h]].c;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            if (!unit_alive(u) || !unit_on_map(u) || abs(unit_get_x(u) - c.x) > 120 || abs(unit_get_y(u) - c.y) > 120) continue;
            float rng, att;
            if (unit_get_owner(u) != pl) {
                if (tv_foe_unit(pl, u, it.td) && tv_reaches(unit_get_x(u), unit_get_y(u), (unsigned)hot[h])) st_side_add(&g_tv_foe, u);
                continue;
            }
            if (ter_near(unit_get_x(u), unit_get_y(u)) != (unsigned)hot[h]) continue;
            {
                int fam = unit_type_get_class_id(it.td);
                if ((class_is_building(fam)) ? defence_stats(u, &rng, &att) != 0 : tv_own_soldier(it.td)) st_side_add(&g_tv_own, u);
            }
        }
        for (int k = 0; k < in->n; k++) {
            struct intel_rec *q = &in->r[k];
            ee_player *o = q->owner > 0 && q->owner < PLAYER_SLOTS ? player_at(q->owner) : NULL;
            if (q->kind != 1 || q->x < 0 || !o || !is_enemy(pl, o) || q->t == in->last || now < q->t || now - q->t > TV_MEMORY) continue;
            if (tv_reaches(q->x, q->y, (unsigned)hot[h])) st_side_add_rec(&g_tv_foe, q->type, q->owner, q->hp, q->x, q->y);
        }
        t->ratio = st_ratio(&g_tv_own, &g_tv_foe);
        if (t->ratio < (t->state == TV_UNSAFE ? TV_HOLD : TV_LOSING)) t->unsafe_t = now ? now : 1;
    }
    for (int r = 0; r < s->n; r++) {
        struct tv_terr *t = &s->t[r];
        int was = t->state;
        t->state = (uint8_t)(t->unsafe_t && now >= t->unsafe_t && now - t->unsafe_t < TV_CALM ? TV_UNSAFE : t->foe ? TV_FOES : TV_QUIET);
        if (t->state != TV_UNSAFE) t->unsafe_t = 0;
        if ((was == TV_UNSAFE) == (t->state == TV_UNSAFE)) continue;
        s->turned += t->state == TV_UNSAFE;
        if (g_log && g_autotest) {
            os_lock_enter(&g_lock);
            fprintf(g_log, "# tview: P%u at %.1f min: territory %d at %d,%d %s: %d enemy soldiers against %d soldiers and %d defences (ratio %.2f), %d citizens there\n", idx, now / 60000.0, r,
                    g_ter.t[r].c.x, g_ter.t[r].c.y, t->state == TV_UNSAFE ? "is being lost" : "safe again", t->foe, t->sold, t->def, (double)t->ratio, t->cit);
            os_lock_leave(&g_lock);
        }
    }
    tv_overrun_look(s, idx, now);
    for (int r = 0; r < s->n; r++) {   // the guard a held one would want (read only so far)
        struct tv_terr *t = &s->t[r];
        if (t->foe) t->foe_t = now ? now : 1;
        int w = t->cit / 3 > 3 ? t->cit / 3 : 3;
        if (t->foe_t && now >= t->foe_t && now - t->foe_t < TV_FOE_MEMORY && w < 8) w = 8;
        t->want = (short)(!g_ter.t[r].water && TV_HOLDS(idx, t) ? (w < TV_GUARD ? w : TV_GUARD) : 0);   // land: a sea's guard is the fleet's
    }
    for (int r = 0; r < s->n; r++) {   // FRONT AND BACKLAND: what it or an ally holds - land by its buildings ...
        struct tv_terr *t = &s->t[r];
        if (g_ter.t[r].water) continue;
        t->role = (uint8_t)(TV_HOLDS(idx, t) && !TV_NEIGHBOURS(t));   // its own (the role below) - not A NEIGHBOUR'S GROUND
        t->friendly = (uint8_t)(t->role || t->abld >= TV_HELD);
        // THE WATCH: lingering on its own ground (tv_own_ground's terms)
        int stay = t->nsold > 0 && t->role != TVR_NONE && t->nhold < t->hold && !t->ntown;
        if (!stay) t->nsold_t = 0;
        else if (!t->nsold_t || now < t->nsold_t) t->nsold_t = now ? now : 1;
        else if (now - t->nsold_t >= TV_LINGER) {
            if (!t->watch && g_log) log_locked("# tview: P%u at %.1f min: territory %d at %d,%d: %d soldiers of a player at peace stay on its ground - a guard for them\n", idx, now / 60000.0, r, g_ter.t[r].c.x, g_ter.t[r].c.y, t->nsold);
            if (t->nsold > t->watch) t->watch = t->nsold;
            t->watch_t = now ? now : 1;
        }
        if (t->watch && (now < t->watch_t || now - t->watch_t >= TV_WATCH_HOLD)) t->watch = 0;
    }
    for (int r = 0; r < s->n; r++) {   // ... a sea by the land along it (THE SEAS' CLAIM above)
        struct tv_terr *t = &s->t[r];
        if (!g_ter.t[r].water) continue;
        int land = 0, own = 0, side = 0, foe = 0;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            struct ter_nb *nb = &g_ter.nb[g_ter.t[r].nb0 + k];
            if (nb->to >= (unsigned)s->n || g_ter.t[nb->to].water || nb->len < TV_SHORE) continue;
            struct tv_terr *o = &s->t[nb->to];
            land = 1; own |= o->role != TVR_NONE; side |= o->friendly; foe |= o->ebld > 0;
        }
        t->open_sea = (uint8_t)!land;
        t->border = (uint8_t)(own && foe);
        t->role = (uint8_t)own;
        t->friendly = (uint8_t)(side && !foe);
    }
    for (int r = 0; r < s->n; r++) {   // ... and of its own, which border what nobody of its side holds
        struct tv_terr *t = &s->t[r];
        t->open = t->shore = 0;
        if (!t->role) continue;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            struct ter_nb *nb = &g_ter.nb[g_ter.t[r].nb0 + k];
            if (nb->to >= (unsigned)s->n || s->t[nb->to].friendly) continue;
            if (g_ter.t[nb->to].water == g_ter.t[r].water) t->open = (short)(t->open + nb->len); else t->shore = (short)(t->shore + nb->len);
        }
        t->role = (uint8_t)(t->open || t->shore || t->border ? TVR_FRONT : TVR_BACK);
    }
    tv_seas(idx);
    tv_border_towers(pl, idx, now);
    tv_border_walls(pl, idx, now);
    static int layer = -2;
    if (layer == -2) layer = overlay_layer("territory_labels");
    if (overlay_on(layer)) {   // the unsafe ones marked in the AI's colour, the held ones short of their guard named
        overlay_begin(layer, 0x100 + idx, now, 3 * TV_EVERY);
        for (int r = 0; r < s->n; r++) {
            if (s->t[r].state != TV_UNSAFE && s->t[r].role) {   // its role, its guard
                vec2 rc = v2((float)g_ter.t[r].c.x + 0.5f, (float)g_ter.t[r].c.y + 0.5f);
                uint32_t col = overlay_player_argb((int)idx, 255);
                overlay_level(s->t[r].role == TVR_BACK ? OVD_NEAR : OVD_MID, OVP_LOW);   // (base/overlay.c DETAIL BY ZOOM: backland close up only)
                if (s->t[r].role == TVR_BACK) overlay_text(rc, -1 - (int)(idx & 3), col, "P%u backland", idx);
                else if (g_ter.t[r].water) overlay_text(rc, -1 - (int)(idx & 3), col, "P%u %s %d+%d, %d ships", idx, s->t[r].border ? "border sea" : "sea front", s->t[r].open, s->t[r].shore, s->t[r].ships);
                else overlay_text(rc, -1 - (int)(idx & 3), col, "P%u front %d+%d, guard %d of %d", idx, s->t[r].open, s->t[r].shore, s->t[r].sold, s->t[r].want);
            }
            if (s->t[r].state != TV_UNSAFE) continue;
            vec2 c = v2((float)g_ter.t[r].c.x + 0.5f, (float)g_ter.t[r].c.y + 0.5f);
            overlay_level(OVD_ALWAYS, OVP_TOP);   // a territory being lost: at any zoom, before the others
            overlay_mark(c, OVM_TRIANGLE, 14.0f, overlay_player_argb((int)idx, 255));
            overlay_text(c, -1 - (int)(idx & 3), overlay_player_argb((int)idx, 255), "P%u: lost here, %d foes, %.1f", idx, s->t[r].foe, (double)s->t[r].ratio);
        }
        overlay_end();
    }
    if (g_log && g_autotest && (!s->log_t || now - s->log_t >= 300000)) {
        s->log_t = now ? now : 1;
        int unsafe = 0, foes = 0;
        for (int r = 0; r < s->n; r++) { unsafe += s->t[r].state == TV_UNSAFE; foes += s->t[r].state == TV_FOES; }
        os_lock_enter(&g_lock);
        fprintf(g_log, "# tview: P%u at %.1f min: %d territories, %d with enemy soldiers, %d being lost; so far %u turned unsafe, %u citizens into a fortress, %u sent to a refuge, %u sites refused, %u looks a fortress was kept shut, %u passes with more than %d to judge (%u at most); %u sent out of the enemy's reach only, %u looks at one with no calm way to a refuge, %u turned or stopped on their way\n",
                idx, now / 60000.0, s->n, foes, unsafe, s->turned, s->sheltered, s->refuge, s->refused, s->kept_in, s->crowded, TV_HOT, s->crowd_max, g_tv_ways[idx].aside, g_tv_ways[idx].stay, g_tv_ways[idx].turned);
        fprintf(g_log, "# tview: P%u at %.1f min: holds", idx, now / 60000.0);
        int held = 0, short_of = 0;
        for (int r = 0; r < s->n; r++) {
            if (!s->t[r].want) continue;
            held++; short_of += s->t[r].want > s->t[r].sold ? s->t[r].want - s->t[r].sold : 0;
            if (held <= 16) {
                fprintf(g_log, " | territory %d: %d buildings, %d citizens, guard %d of %d%s", r, s->t[r].bld, s->t[r].cit, s->t[r].sold, s->t[r].want, s->t[r].foe ? ", enemies there" : "");
                if (s->t[r].role == TVR_FRONT) fprintf(g_log, ", a front (open border %d, shore %d)", s->t[r].open, s->t[r].shore); else fprintf(g_log, ", backland");
            }
        }
        int seas = 0, sea_fronts = 0, borders = 0, opens = 0, lfronts = 0;
        for (int r = 0; r < s->n; r++) {
            lfronts += !g_ter.t[r].water && s->t[r].role == TVR_FRONT;
            opens += s->t[r].open_sea;
            if (g_ter.t[r].water && s->t[r].role) { seas++; sea_fronts += s->t[r].role == TVR_FRONT; borders += s->t[r].border; }
        }
        fprintf(g_log, " | %d of them fronts; seas claimed %d (%d fronts, %d border seas), %d open seas on the map", lfronts, seas, sea_fronts, borders, opens);
        {   // its warships by sea: where they stand - in its own seas, the border seas, the others
            int wsum = 0, wmost = 0, wn = 0, wown = 0, wbord = 0;
            for (int r = 0; r < s->n; r++) {
                if (!g_ter.t[r].water || !s->t[r].ships) continue;
                wsum += s->t[r].ships; wn++; if (s->t[r].ships > wmost) wmost = s->t[r].ships;
                wown += s->t[r].role ? s->t[r].ships : 0; wbord += s->t[r].border ? s->t[r].ships : 0;
            }
            fprintf(g_log, "; its %d warships stand in %d seas (most in one: %d), %d in seas it claims (%d in border seas)", wsum, wn, wmost, wown, wbord);
        }
        fprintf(g_log, " | %d territories held, %d soldiers short of the guards wanted\n", held, short_of);
        fprintf(g_log, "# tview: P%u at %.1f min: waters", idx, now / 60000.0);
        for (int k = 0; k < g_tvs[idx].n; k++) {
            struct tv_sea *e = &g_tvs[idx].s[k];
            fprintf(g_log, " | sea %u: %d sea territories along its land (%d closed), %d tiles open, shore %d, fish %d food, %d warships wanted", e->ocean, e->waters, e->closed, e->area, e->shore, e->fish, e->need);
            if (k == g_tvs[idx].n - 1) fprintf(g_log, " | its land's border with land of others %d tiles (%d land territories held)", g_tvs[idx].land_front, g_tvs[idx].held);
        }
        fprintf(g_log, "%s\n", g_tvs[idx].n ? "" : " none");
        os_lock_leave(&g_lock);
    }
}
// ---- THE SEAS ([ai_base] sea_fishing (gone 2026-11-27: always on), sea_fleet; [autotest] v_sea_fishing, v_sea_fleet; navy.c, fleet.c read them) ----
// The player, 2026-11-14, on the harbours whose docks trained no fishing boat and no warship on Continental: "yes, do
// fishing, once again lets drop map specific rules. they should look at the sea territory: has it fish? does it hvae
// wood but not enough food? build fishing boats. does it border other territories? unclaimed even? buidl a navy
// relative to its size (no need to fill a isolated puddle with 100 ships)".
// What was map specific: fishing boats only where the game calls the map a water map (its flag and 10 fish: player
// boats_for_food), the fleet's size and the navy's share of the income by how many enemies live across the water
// (navy.c navy_detect: 1 on islands, 0 on one continent - there no fleet but by need), and every ship order trained in
// the area that has the most docks (ee_unit_mgr::train), wherever the fish or the fleet is.
// Instead, each AI's WATERS: the sea territories it claims (THE SEAS' CLAIM; until 2026-11-20 any with a shore of a
// territory with TV_HELD of its buildings), every TV_EVERY with the view, by sea (the game's connected water, area_id 1):
//   fish  - the food in the fish it has seen in them: a sea with fish and a dock of its is fished (fleet.c boats_tick:
//           while its food workers are short and the wood is there, at a dock on the sea with the most);
//   open  - a water of its that is a front (borders land or water nobody of its side holds, a border sea): it leads
//           somewhere, somebody can come. A lake inside its own land is closed and wants nothing;
//   need  - a warship per sea_fleet tiles of its open waters there, 2 at least: a pond between it and a neighbour
//           two, a long coast more - and more with every shore it takes. And while none of the land it holds borders
//           land of others (the open border of FRONT AND BACKLAND: an island, a continent it has to itself) the sea
//           is its only front and wants all of the navy's share - his army rule on the water ("an island is a
//           front until the water round it is held"). The fleet stands in the sea that wants the most and is trained
//           at docks there, its size that need up to navy_fleet_pop of the limit; the navy's share of the income and
//           all that hung on navy_detect's strength follow it (navy.c navy_strength). One fleet, one sea so far:
//           another sea's need is in the log only.
// MEASURED 2026-11-14 (head-to-head, mirrored, 12 games a cell, 90 min, 4 AIs, the shipped system with - without per
// game; Small Islands large from epoch 9 | Continental huge from epoch 5; land territories held a player without ->
// with):
//   sea_fishing alone: Continental 4.33 -> 5.08, soldiers +12 (se 12), kills +40 (28), razed +6.6 (4.1), 9.7 fishing
//     boats a player where there were none, citizens killed 796 -> 801; islands 2.75 -> 2.50, soldiers -23 (12), kills
//     -35 (15) in this cell, -2 (13) and -4 (12), -2 (14) and -8 (17) in the two below that fish the same way: noise;
//   both, a warship per 120 tiles, no island rule yet (the fleet's whole share on both maps: 45 to 111 warships
//     wanted): islands 2.62 -> 2.58, soldiers -2 (13); Continental 4.38 -> 3.62, soldiers -28 (10), 4 of 24 AIs dead
//     against 1, citizens killed 1117 -> 1774, 24 warships afloat a player (55 built) against 5 - the fleet eats the army;
//   both, per 300 tiles: islands 2.67 -> 2.42, soldiers -4 (12), kills -8 (17), fleets as before (23 afloat against
//     27); Continental 4.33 -> 4.50, soldiers 0 (15), kills +25 (35), losses +41 (7), 10 warships afloat (31 built)
//     against 4 (17 built - by need, once the others' ships show);
//   both, per 300 tiles, without the island rule (v_sea_island=0), islands: fleets 17 afloat against 28, sunk 52
//     against 80, kills -30 (13), losses +20 (12), seas held 0.88 against 1.50 - the rule is what keeps an island's fleet;
//   both, per 600 tiles, Continental: 4.79 -> 4.92, soldiers -22 (11), citizens killed 823 -> 1132, 8 warships afloat.
// So: sea_fishing ON (no cost, Continental's sea used); sea_fleet built off - 300 plays level in what is held, but
// its 10 warships cost 40 units a game on Continental and nothing comes by sea there for them to stop: his call -
// and ON at 300 by it the same day, with the border walls ("enable the fleet and the border walls")
// (as he said of the border towers, "stuff like that wont pay in the tests").
internal void tv_seas(unsigned idx) {
    struct tv_st *s = &g_tv[idx];
    struct tv_seas *v = &g_tvs[idx];
    v->n = 0; v->version = s->version; v->land_front = v->held = 0;
    for (int r = 0; r < s->n; r++) if (!g_ter.t[r].water && s->t[r].role) { v->held++; v->land_front += s->t[r].open; }
    for (int w = 0; w < s->n; w++) {   // its waters: the shore along land it holds
        s->t[w].coast = 0;
        if (!g_ter.t[w].water) continue;
        int sh = 0;
        for (int k = 0; k < g_ter.t[w].nbn; k++) {
            struct ter_nb *nb = &g_ter.nb[g_ter.t[w].nb0 + k];
            if (nb->to < (unsigned)s->n && !g_ter.t[nb->to].water && s->t[nb->to].role != TVR_NONE) sh += nb->len;
        }
        s->t[w].coast = (short)(sh > 0x7FFF ? 0x7FFF : sh);
    }
    for (int w = 0; w < s->n; w++) {
        if (!g_ter.t[w].water || s->t[w].role == TVR_NONE) continue;
        unsigned oc = area_id(g_ter.t[w].c, 1);
        if (!oc) oc = ocean_near(g_ter.t[w].c, 6, NULL);
        if (!oc) continue;
        int open = s->t[w].role == TVR_FRONT, k = 0;
        while (k < v->n && v->s[k].ocean != oc) k++;
        if (k == v->n) { if (!list_room(v->s, v->n + 1)) continue; memset(&v->s[k], 0, sizeof v->s[k]); v->s[k].ocean = oc; v->n++; }
        struct tv_sea *e = &v->s[k];
        e->waters++; e->shore += s->t[w].coast; e->fish += s->t[w].fish;
        if (open) e->area += g_ter.t[w].area; else e->closed++;
    }
    int tiles = SEA_FLEET(idx), island = v->held && !v->land_front && PV(idx, g_v_sea_island, 1);
    for (int k = 0; k < v->n; k++) {
        int n = tiles > 0 ? (v->s[k].area + tiles / 2) / tiles : 0;
        v->s[k].need = !v->s[k].area || tiles <= 0 ? 0 : island ? 10000 : n < 2 ? 2 : n;   // an island's: all the navy's share (navy.c navy_strength cuts it to that)
    }
}
internal struct tv_sea *tv_sea_of(unsigned idx, unsigned ocean) {
    struct tv_seas *v = &g_tvs[pslot(idx)];
    if (!g_tv[pslot(idx)].n || v->version != g_ter.version) return NULL;
    for (int k = 0; k < v->n; k++) if (v->s[k].ocean == ocean) return &v->s[k];
    return NULL;
}
// the warships AI idx's waters in that sea want (0: none of its waters there, or all of them closed)
internal int tv_sea_need(unsigned idx, unsigned ocean) { struct tv_sea *e = tv_sea_of(idx, ocean); return e ? e->need : 0; }
// the food in the fish it has seen in its waters in that sea
internal int tv_sea_fish(unsigned idx, unsigned ocean) { struct tv_sea *e = tv_sea_of(idx, ocean); return e ? e->fish : 0; }
// the sea whose waters want the most warships, and how many (0: none)
internal int tv_sea_best(unsigned idx, unsigned *ocean) {
    struct tv_seas *v = &g_tvs[pslot(idx)];
    int best = 0;
    if (!g_tv[pslot(idx)].n || v->version != g_ter.version) return 0;
    for (int k = 0; k < v->n; k++) if (v->s[k].need > best) { best = v->s[k].need; if (ocean) *ocean = v->s[k].ocean; }
    return best;
}
// ---- BORDER TOWERS ([ai_base] border_towers (gone 2026-11-27: always on); [autotest] v_border_towers) ----
// The player, 2026-11-14: "placing towers and walls along outside borders, tousends of stone or wood in the bank are
// useless, player completly cover their shores with towers for example, a bit of peace of mind in case anyone tries to
// sneak in from behind. stuff like that wont pay in the tests, since sneak attacks from behind arent really in the ai
// yet". So this part is NOT judged by the AI-against-AI games.
// While BW_STONE of stone and BW_WOOD of wood lie in the bank (by the strategy plan's defences, plans.c: BW_EVERY
// divided by it, above 1 BW_SPACE too, below 1 both banks grown by it): every BW_EVERY one tower on the outside border of a
// territory it holds (3 of its citizens there, not being lost) - a tile of it within 2 of water or of land nobody of
// its side holds - where no tower of its stands within BW_SPACE tiles; the place nearest that territory's middle
// first, so the cover grows from the core outwards and ends as a tower every BW_SPACE tiles of shore and open border.
// Walls: BORDER WALLS, below.
// THE STONE SINK ([ai_base] stone_sink (gone 2026-11-27: always on); the player 2026-11-22: "we alredy have the wood sink, we also should add a stone
// sink beside it ... its mostly for towers, so that excess stone gets turned into border and coast towers" - his P2 at
// minute 210 with 18700 stone in the bank and 10 border towers laid in 188 minutes): while BW_SINK of stone lie in the
// bank the cover comes denser and faster - a tower every BW_SINK_SPACE tiles (the newest towers reach 7-8: they
// overlap), up to BW_SINK_OPEN going up at a time, a look every BW_SINK_EVERY, the wood not asked (a tower costs stone
// only). Its buildings' half: build.c THE WOOD SINK. On his save (minute 204 -> 230, 5 game_seeds off/on): border
// towers 22 an AI against 5.4, P3 down to the 5000 and holding, P2 still at 20000 (its border covered, 4 going up at
// a time); kills, losses, citizens, buildings lost the same. "# border: ... looks that laid none" every 5 minutes says
// what held it.
#define BW_EVERY 20000
#define BW_STONE 1500
#define BW_WOOD 1500
#define BW_SPACE 12
#define BW_TOWERS 512
#define BW_SINK 5000
#define BW_SINK_SPACE 7
#define BW_SINK_OPEN 4
#define BW_SINK_EVERY 10000
internal struct { uint32_t t, log_t; unsigned queued, no_place, why[6]; int ntw; ivec2 tw[BW_TOWERS]; struct { ivec2 p; uint32_t t; } bad[32]; int nbad; } g_bw[PLAYER_SLOTS];   // bad: places a tower was queued for or none could be put by, not tried again for 5 minutes
internal void tv_border_towers(ee_player *pl, unsigned idx, uint32_t now) {
    struct tv_st *s = &g_tv[idx];
    // the stock read by index where it is looked at (OpenEE64 keeps it as longs, which an int* can't walk there)
    int sink = !GAME_AI(idx) && player_get_stock(pl, 4) >= BW_SINK;   // THE STONE SINK
    int space = sink ? BW_SINK_SPACE : BW_SPACE;
    // plans.c: its plan's defences - the pace divided by it, and above 1 the spacing too (down to the sink's); below 1
    // the bank they start from grows by it, above 1 it stays: the surplus used faster and denser, not the stone the
    // claims' and the mines' towers want (plans.c MEASURED: from 750 the fortress plan's seats lost 22-32 workers)
    float df = plan_f(idx, LN_DEF);
    uint32_t every = (uint32_t)((float)(sink ? BW_SINK_EVERY : BW_EVERY) / df);
    int need_s = df < 1.0f ? (int)((float)BW_STONE / df) : BW_STONE, need_w = df < 1.0f ? (int)((float)BW_WOOD / df) : BW_WOOD;
    if (!sink && df > 1.0f) { space = (int)((float)BW_SPACE / df + 0.5f); if (space < BW_SINK_SPACE) space = BW_SINK_SPACE; }
    if (!s->n || (g_bw[idx].t && now >= g_bw[idx].t && now - g_bw[idx].t < every)) return;
    g_bw[idx].t = now ? now : 1;
    if (g_log && sink && (!g_bw[idx].log_t || now < g_bw[idx].log_t || now - g_bw[idx].log_t >= 300000)) {   // why its looks laid nothing, while the stone sink runs
        g_bw[idx].log_t = now ? now : 1;
        unsigned *w = g_bw[idx].why;
        log_locked("# border: P%u at %.1f min: the stone sink (stone %d): %u towers queued so far; looks that laid none: %u not in the epoch or the bank, %u with towers going up, %u no open border left, %u raiders by the place, %u not paid (held back), %u no spot by it\n",
                   idx, now / 60000.0, player_get_stock(pl, 4), g_bw[idx].queued, w[0], w[1], w[2], w[3], w[4], w[5]);
    }
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int e = current_epoch(pl), ttype = tower_newest(pl), size = g_ter.size;
    // with the game's computer player off nobody works the build manager's queue (build.c): the tower is laid through
    // the mod's placement as build.c's are (its builders come to the foundation), one going up at a time - before, one
    // entry was queued, never built, and its being queued (tower_queued) stopped every other for the rest of the game
    int own = !GAME_AI(idx), open_ = 0;
    if (!bm || !ttype || e < 0 || e >= epoch_lists() || player_get_stock(pl, 4) < need_s ||
        (!sink && player_get_stock(pl, 3) < need_w) || (!own && tower_queued(bm))) { g_bw[idx].why[0]++; return; }
    g_bw[idx].ntw = 0;   // its towers (and other defences) as they stand
    FOR_PLAYER_UNITS(u, pl) {
        if (g_bw[idx].ntw >= BW_TOWERS) break;
        float rng, att;
        ee_unit_type *td = unit_get_type_data(u);
        int fam = td ? unit_type_get_class_id(td) : 0;
        if ((class_is_building(fam)) && unit_alive(u) && unit_on_map(u) && defence_stats(u, &rng, &att)) g_bw[idx].tw[g_bw[idx].ntw++] = unit_get_tile(u);
        if (own && td && is_tower_type(unit_type_get_id(td)) && unit_alive(u) && unit_get_physics(u) && !unit_is_built(u)) open_++;
    }
    if (open_ >= (sink ? BW_SINK_OPEN : 1)) { g_bw[idx].why[1]++; return; }
    ivec2 best = iv2(-1, -1);
    long bd = 0x7FFFFFFF;
    for (int y = 3; y < size - 3; y += 3)
        for (int x = 3; x < size - 3; x += 3) {
            unsigned r = g_ter.lab[y * size + x];
            if (r >= (unsigned)s->n || g_ter.t[r].water || s->t[r].role == TVR_NONE || s->t[r].cit < 3 || s->t[r].state == TV_UNSAFE) continue;
            int edge = 0;
            for (int d = 0; d < 8 && !edge; d += 2) {
                unsigned o = g_ter.lab[(y + 2 * k_rm_dy[d]) * size + x + 2 * k_rm_dx[d]];
                edge = o != r && o < (unsigned)s->n && (g_ter.t[o].water || !s->t[o].friendly);
            }
            if (!edge) continue;
            long dc = ivec2_dist2(iv2(x, y), g_ter.t[r].c);
            if (sch_edge(idx, iv2(x, y))) dc -= 1000000;   // THE SCHEME: towards them first
            if (dc >= bd) continue;
            int covered = 0;
            for (int k = 0; k < g_bw[idx].ntw && !covered; k++) covered = ivec2_dist2(g_bw[idx].tw[k], iv2(x, y)) <= space * space;
            for (int k = 0; k < 32 && !covered; k++) covered = g_bw[idx].bad[k].t && now - g_bw[idx].bad[k].t < 300000 && ivec2_dist2(g_bw[idx].bad[k].p, iv2(x, y)) <= 16;
            if (!covered) { bd = dc; best = iv2(x, y); }
        }
    if (best.x < 0 || raiders_near(pl, best, 12)) { g_bw[idx].why[best.x < 0 ? 2 : 3]++; return; }
    for (int r = 0; r <= 3; r++)
        for (int ax = -r; ax <= r; ax++)
            for (int ay = -r; ay <= r; ay++) {
                ivec2 q = ivec2_add(best, iv2(ax, ay));
                if ((abs(ax) != r && abs(ay) != r) || !can_place(pl, ttype, q)) continue;
                int entry[3] = { ttype, q.x, q.y };
                if (own) { census_build_ask(bm, ttype); if (!hook_place(bm, ttype, q.x, q.y)) { g_bw[idx].why[4]++; return; } }   // not paid now (the priority list's savings): the next look
                else build_mgr_queue_add(bm, e, entry);
                g_bw[idx].queued++;
                g_bw[idx].bad[g_bw[idx].nbad++ & 31].p = best; g_bw[idx].bad[(g_bw[idx].nbad - 1) & 31].t = now ? now : 1;   // not standing yet: the same place was queued three times
                if (g_log && (g_autotest || !(g_bw[idx].queued % 10)))
                    fprintf(g_log, "# border: P%u at %.1f min: tower %d queued at %d,%d on the outside border of its"
                            " territory %u%s (stone %d, wood %d in the bank; %d towers standing, %u queued so far)\n",
                            idx, now / 60000.0, ttype, q.x, q.y, g_ter.lab[best.y * size + best.x],
                            sink ? " - the stone sink" : "", player_get_stock(pl, 4), player_get_stock(pl, 3),
                            g_bw[idx].ntw, g_bw[idx].queued);
                return;
            }
    g_bw[idx].bad[g_bw[idx].nbad++ & 31].p = best; g_bw[idx].bad[(g_bw[idx].nbad - 1) & 31].t = now ? now : 1;   // no place for a tower by it: the next one the next time
    g_bw[idx].no_place++; g_bw[idx].why[5]++;
    g_bw[idx].t = now - every + 2000;
}
// defence.c THE QUIET LAND'S RINGS: is the tile's land quiet in idx's view - its backland, or land no enemy came to: no
// enemy soldier seen in or by it in the last `memory`, no enemy building seen on it or on the land beside it. Held by
// it or not (a few houses over a territory's border), water or no territory: nothing against it. No view yet: -1;
// why not quiet into *why (defence.c's TVQ_ bits)
internal int tv_quiet(unsigned idx, int x, int y, uint32_t now, uint32_t memory, int *why) {
    const struct tv_st *s = &g_tv[pslot(idx)];
    unsigned r = ter_near(x, y);
    int w = 0;
    if (why) *why = 0;
    if (!s->t || !s->n || s->version != g_ter.version) return -1;
    if (r >= (unsigned)s->n || g_ter.t[r].water || s->t[r].role == TVR_BACK) return 1;
    if (s->t[r].ebld) w |= TVQ_BUILDINGS;
    if (s->t[r].foe_t && now >= s->t[r].foe_t && now - s->t[r].foe_t < memory) w |= TVQ_SOLDIERS;
    for (int k = 0; k < g_ter.t[r].nbn; k++) {
        unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
        if (o < (unsigned)s->n && !g_ter.t[o].water && s->t[o].ebld > 0) w |= TVQ_BUILDINGS;
    }
    if (why) *why = w;
    return !w;
}
// ---- BORDER WALLS (with [ai_base] base_ring, the AI's walls or none; a key of their own, border_walls, until 2026-11-27) ----
// The other half of the player's "placing towers and walls along outside borders" (BORDER TOWERS above), and like it not
// judged by the AI-against-AI games. The territories' land borders lie where the land is narrowest (game/territory.c
// splits at the necks), so a wall along one is the shortest wall that closes that side.
// While BWL_STONE of stone lies in the bank (BWL_EVERY divided by the plan's defences, below 1 the bank grown, as
// BORDER TOWERS'): the border between a land territory it holds (3 of its citizens, not being lost) and a land
// territory nobody of its side holds and it has nothing in itself - the SHORTEST such border with a tile still open first - gets a wall on the holder's side of the line: the tiles of its territory that touch the
// other, a gate in the middle (two from BWL_GATE2 tiles: a third in from each end), its five pieces first; trees,
// cliffs and water on the line close it where they stand. The laying is the town ring's (defence.c encl_lay): BWL_RUNS
// runs of up to 12 pieces a BWL_EVERY while fewer than BWL_FLIGHT stand unfinished, the stone above BWL_KEEP only, and never a
// piece that would shut something in. Where no gate can be (none it can build yet, no straight five tiles, a border
// shorter than five): THE GAP below. A border nothing was laid on for BWL_STUCK (no stone, no room, enemies by it) waits 10 minutes and the
// next one has its turn. When the land behind becomes its own the wall stays as an inner one, its gate in it.
// Shores: not here - defence.c ENCLOSE walls a coast (its docks left open), on its home island only so far.
#define BWL_EVERY 20000
#define BWL_STONE 1500
#define BWL_KEEP 1000
#define BWL_MIN 3
#define BWL_GATE2 48
#define BWL_FLIGHT 4
#define BWL_RUNS 2
#define BWL_STUCK 300000
#define BWL_CHAIN 1024
#define BORDER_WALLS(idx) PV(idx, g_v_ring, g_ring)   // defence.c: [ai_base] base_ring - does it build walls
internal struct encl g_bwl_ring[PLAYER_SLOTS];   // the border being walled: its tiles, gates, the runs ordered
internal struct {
    uint32_t t, progress_t; unsigned version; int on, r, o; unsigned done, parked_n, dropped;
    struct { int r, o; uint32_t t; } parked[16]; int np;
    struct { int16_t x, y; uint8_t tries; uint32_t q_t[2]; } gap[4]; int ngap, have_gates; unsigned gaps, gap_towers, no_opening;   // THE GAP: the openings of the border being walled where no gate can be (q_t: its towers queued); have_gates: gates standing on it already
    struct { int16_t x, y; } hole[64]; int nhole;   // every gap it ever left: not an open tile of a border again (bwl_next), the same one when the border is taken up again
} g_bwl[PLAYER_SLOTS];
internal int bwl_gate_near(ee_player *pl, int x, int y) {   // a gate of pl's on the tile or beside it
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int tx = x + dx, ty = y + dy;
            if (tx < 0 || ty < 0 || tx >= n || ty >= n) continue;
            ee_tile *tile = map_tile_at(tx, ty);
            for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
                ee_unit *o = tilenode_get_object(node);
                ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                if (td && unit_get_owner(o) == pl && ut_role(unit_type_get_id(td), UTR_GATE)) return 1;
            }
        }
    return 0;
}
internal int bwl_hole(unsigned idx, int x, int y) {   // THE GAP: a tile it left open on purpose
    for (int i = 0; i < g_bwl[idx].nhole; i++) if (g_bwl[idx].hole[i].x == x && g_bwl[idx].hole[i].y == y) return 1;
    return 0;
}
// may AI idx wall territory r against o: r land it holds, o land nobody of its side holds; start: to begin one - its
// citizens in r, r not being lost, no building of its own in o (its builders and passers-by there don't count: a
// wall begun was given up 20 s later, its own builders standing across the line)
internal int bwl_pair(struct tv_st *s, unsigned r, unsigned o, int start) {
    if (r >= (unsigned)s->n || o >= (unsigned)s->n || r == o || g_ter.t[r].water || g_ter.t[o].water) return 0;
    if (s->t[r].role == TVR_NONE || s->t[o].friendly) return 0;
    return !start || (s->t[r].cit >= 3 && s->t[r].state != TV_UNSAFE && !s->t[o].bld);
}
// the tiles of r that touch o (4 ways) into (cx, cy), at most max; their number
internal int bwl_chain(unsigned r, unsigned o, int16_t *cx, int16_t *cy, int max) {
    int size = g_ter.size, n = 0;
    for (int y = 3; y < size - 3; y++)
        for (int x = 3; x < size - 3; x++) {
            const uint16_t *l = &g_ter.lab[y * size + x];
            if (*l != r || (l[1] != o && l[-1] != o && l[size] != o && l[-size] != o)) continue;
            if (n < max) { cx[n] = (int16_t)x; cy[n] = (int16_t)y; }
            n++;
        }
    return n;
}
internal int bwl_wall_type(ee_player *pl) {   // the newest wall it can build, 0 none
    static const enum ut_name wline[] = { UT_WALL_LINE };   // oldest first
    for (int i = 5; i >= 0; i--) if (ut_has(g_ut[wline[i]]) && can_build(pl, g_ut[wline[i]])) return g_ut[wline[i]];
    return 0;
}
// the shortest border to wall next: 1 with *pr, *po
internal int bwl_next(ee_player *pl, unsigned idx, int wtype, uint32_t now, int *pr, int *po) {
    struct tv_st *s = &g_tv[idx];
    int size = g_ter.size, best = -1, blen = 0x7FFFFFFF;
    int *total = calloc((size_t)g_ter.nnb + 1, sizeof *total), *open = calloc((size_t)g_ter.nnb + 1, sizeof *open);
    for (int y = 3; total && open && y < size - 3; y++)
        for (int x = 3; x < size - 3; x++) {
            const uint16_t *l = &g_ter.lab[y * size + x];
            unsigned r = *l, seen[4];
            int ns = 0, walled = -1;
            if (r >= (unsigned)s->n || g_ter.t[r].water || s->t[r].role == TVR_NONE) continue;
            const int step[4] = { 1, -1, size, -size };
            for (int d = 0; d < 4; d++) {
                unsigned o = l[step[d]];
                int dup = 0;
                for (int j = 0; j < ns && !dup; j++) dup = seen[j] == o;
                if (dup || !bwl_pair(s, r, o, 1)) continue;
                seen[ns++] = o;
                for (int k = 0; k < g_ter.t[r].nbn; k++) {
                    if (g_ter.nb[g_ter.t[r].nb0 + k].to != o) continue;
                    if (walled < 0) walled = encl_walled(x, y) || bwl_hole(idx, x, y) || !can_place(pl, wtype, iv2(x, y));   // or nothing can stand there (a tree, a building), or its gap (THE GAP)
                    total[g_ter.t[r].nb0 + k]++;
                    open[g_ter.t[r].nb0 + k] += !walled;
                    break;
                }
            }
        }
    for (int r = 0; total && open && r < s->n; r++)
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            int i = g_ter.t[r].nb0 + k, o = g_ter.nb[i].to, parked = 0;
            if (!open[i] || total[i] < BWL_MIN || total[i] > BWL_CHAIN - 16 || total[i] >= blen) continue;
            for (int j = 0; j < 16 && !parked; j++) parked = g_bwl[idx].parked[j].t && now - g_bwl[idx].parked[j].t < 600000 && g_bwl[idx].parked[j].r == r && g_bwl[idx].parked[j].o == o;
            if (parked) continue;
            best = i; blen = total[i]; *pr = r; *po = o;
        }
    free(total); free(open);
    return best >= 0;
}
// the border r | o as a line: the holder's tiles that touch the other's, sorted along it (by x where it runs more
// along x, else by y) into cx, cy[BWL_CHAIN]; their number
internal int bwl_line(unsigned r, unsigned o, int16_t *cx, int16_t *cy) {
    int n = bwl_chain(r, o, cx, cy, BWL_CHAIN);
    if (n > BWL_CHAIN) n = BWL_CHAIN;
    int x0 = 0x7FFF, x1 = -1, y0 = 0x7FFF, y1 = -1;
    for (int i = 0; i < n; i++) {
        if (cx[i] < x0) x0 = cx[i];
        if (cx[i] > x1) x1 = cx[i];
        if (cy[i] < y0) y0 = cy[i];
        if (cy[i] > y1) y1 = cy[i];
    }
    int along_x = x1 - x0 >= y1 - y0;
    for (int i = 1; i < n; i++) {   // along the line: by x where it runs more along x, else by y
        int16_t kx = cx[i], ky = cy[i];
        int j = i - 1;
        while (j >= 0 && (along_x ? (cx[j] > kx || (cx[j] == kx && cy[j] > ky)) : (cy[j] > ky || (cy[j] == ky && cx[j] > kx)))) { cx[j + 1] = cx[j]; cy[j + 1] = cy[j]; j--; }
        cx[j + 1] = kx; cy[j + 1] = ky;
    }
    return n;
}
// THE GAP (the player 2026-11-14, told that a walled border can end without a gate: "thats a problem, maybe an one
// tile hole wint 2 towers as a fallback when no gate is possible?"). A border had no gate when it was shorter than a
// gate's five tiles, when no five of its tiles lie in a straight line that can be built on, and before the AI can
// build gates at all - the wall then closed wherever the land behind was reached another way. Now every border walled
// has its opening: where the gate can't be, one tile of the line - the nearest to the gate's place with open ground
// on both sides of it - is never walled (the ring's open list, as a piece taken down for a pocket), and two towers
// go beside it on the holder's side, one a BWL_EVERY, the second across the hole from the first (BWL_GAP_TRIES looks
// at most: then it is a hole without them, and the log says so). The wall is not called standing before. A border
// where neither can be - no gate fits, no tile of the line has open ground on both sides - is not walled at all.
// Its gaps are remembered: not an open tile of a border again, the same one when the border is taken up again.
// And a gate that was planned and cannot be laid (the wall all there for BWL_GATE_WAIT, its five tiles settled - built
// or blocked for good, bwl_gate_dead - and it does not fit: one of them taken since) gives its place to a gap, the
// piece standing there taken down; pieces only not built yet are waited for (5 of 27 gates were given up too early).
#define BWL_GAP_TRIES 15
internal int g_v_bwl_nogate = -1;   // [autotest] v_border_nogate=1: as if no gate could be built - every opening a gap (the variant players)
#define BWL_GATE_WAIT 120000       // a wall all laid whose planned gate is not there after this long: a gap instead
// the opening of border r | o by its tile `mid` of the line: 1 when one was found
internal int bwl_gap_pick(ee_player *pl, unsigned idx, struct encl *e, int wtype, unsigned r, unsigned o, const int16_t *cx, const int16_t *cy, int n, int mid) {
    static const int8_t nx4[4] = { 1, -1, 0, 0 }, ny4[4] = { 0, 0, 1, -1 };
    if (g_bwl[idx].ngap >= 4 || e->nopen >= 32) return 0;
    int known = -1;   // a gap it left on this border before: that one again
    for (int i = 0; i < n && known < 0; i++) {
        int taken = 0;
        for (int q = 0; q < g_bwl[idx].ngap && !taken; q++) taken = g_bwl[idx].gap[q].x == cx[i] && g_bwl[idx].gap[q].y == cy[i];
        if (!taken && bwl_hole(idx, cx[i], cy[i]) && !encl_walled(cx[i], cy[i])) known = i;
    }
    if (known >= 0) {
        e->open_x[e->nopen] = cx[known]; e->open_y[e->nopen++] = cy[known];
        memset(&g_bwl[idx].gap[g_bwl[idx].ngap], 0, sizeof g_bwl[idx].gap[0]);
        g_bwl[idx].gap[g_bwl[idx].ngap].x = cx[known]; g_bwl[idx].gap[g_bwl[idx].ngap++].y = cy[known];
        return 1;
    }
    for (int off = 0; off < 2 * n; off++) {   // from the wanted place outwards
        int i = mid + (off & 1 ? -(off + 1) / 2 : off / 2), inner = 0, outer = 0, close_by = 0;
        if (i < 0 || i >= n) continue;
        ee_unit *piece = encl_own_piece(pl, cx[i], cy[i]);
        if (piece && !is_wall(unit_type_id(piece))) continue;   // a tower on the line (the wall flag is its too): not taken down
        if (!piece && !can_place(pl, wtype, iv2(cx[i], cy[i]))) continue;
        for (int d = 0; d < 4; d++) {   // open ground on both sides: the holder's that is not the line's, the other's
            int x = cx[i] + nx4[d], y = cy[i] + ny4[d], line = 0;
            unsigned t = territory_at(x, y);
            if ((t != r && t != o) || !can_place(pl, wtype, iv2(x, y))) continue;
            for (int q = 0; q < n && !line; q++) line = cx[q] == x && cy[q] == y;
            if (t == o) outer = 1; else if (!line) inner = 1;
        }
        for (int q = 0; q < e->ngate && !close_by; q++) close_by = abs(e->gate[q].x - cx[i]) <= 8 && abs(e->gate[q].y - cy[i]) <= 8;
        for (int q = 0; q < g_bwl[idx].ngap && !close_by; q++) close_by = abs(g_bwl[idx].gap[q].x - cx[i]) <= 8 && abs(g_bwl[idx].gap[q].y - cy[i]) <= 8;
        if (!inner || !outer || close_by) continue;
        if (piece) unit_destroy(piece, 0, 0, 0);   // a wall taken up again whose piece stands on it
        e->open_x[e->nopen] = cx[i]; e->open_y[e->nopen++] = cy[i];
        memset(&g_bwl[idx].gap[g_bwl[idx].ngap], 0, sizeof g_bwl[idx].gap[0]);
        g_bwl[idx].gap[g_bwl[idx].ngap].x = cx[i]; g_bwl[idx].gap[g_bwl[idx].ngap++].y = cy[i];
        if (g_bwl[idx].nhole < 64) { g_bwl[idx].hole[g_bwl[idx].nhole].x = cx[i]; g_bwl[idx].hole[g_bwl[idx].nhole++].y = cy[i]; }
        g_bwl[idx].gaps++;
        return 1;
    }
    return 0;
}
// its defences within 5 tiles of a gap; *first: one of them
internal int bwl_gap_guard(ee_player *pl, int x, int y, ivec2 *first) {
    int n = 0;
    for (struct grid_it it = grid_it_box(x, y, 6, 1); grid_it_next(&it); ) {
        float rng, att;
        int fam = unit_type_get_class_id(it.td);
        if (unit_get_owner(it.u) != pl || !unit_alive(it.u) || (!class_is_building(fam)) || is_wall(unit_type_get_id(it.td))) continue;   // by the role: the game's wall flag is on towers too
        if (abs(unit_get_x(it.u) - x) > 5 || abs(unit_get_y(it.u) - y) > 5 || !defence_stats(it.u, &rng, &att)) continue;
        if (!n++ && first) *first = unit_get_tile(it.u);
    }
    return n;
}
// a planned gate that will never be laid: each of its five tiles settled - a finished piece of its own, or nothing of
// its and nothing can stand there any more - and the gate still does not fit (pieces not built yet: not settled, wait)
internal int bwl_gate_dead(ee_player *pl, struct encl *e, int wtype, int g, uint32_t now) {
    int dir = e->gate[g].dir;
    if (dir < 1 || dir > 4) return 1;
    for (int j = -2; j <= 2; j++) {
        int x = e->gate[g].x + k_gate_step[dir][0] * j, y = e->gate[g].y + k_gate_step[dir][1] * j;
        ee_unit *pc = encl_own_piece(pl, x, y);
        if (pc ? !(unit_is_built(pc)) : (encl_pending(e, x, y, now) || can_place(pl, wtype, iv2(x, y)))) return 0;
    }
    return !gate_fits(pl, e->gate[g].x, e->gate[g].y, dir);
}
// the gaps' towers: one queued a look; 1 while a gap still waits for its towers
internal int bwl_gap_towers(ee_player *pl, unsigned idx, struct encl *e, unsigned r, uint32_t now) {
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int ep = current_epoch(pl), ttype = tower_newest(pl), waits = 0;
    for (int g = 0; g < g_bwl[idx].ngap; g++) {
        int gx = g_bwl[idx].gap[g].x, gy = g_bwl[idx].gap[g].y;
        ivec2 first = iv2(gx, gy);
        int have = bwl_gap_guard(pl, gx, gy, &first), coming = 0;
        for (int q = 0; q < 2; q++) coming += g_bwl[idx].gap[g].q_t[q] && now >= g_bwl[idx].gap[g].q_t[q] && now - g_bwl[idx].gap[g].q_t[q] < 300000;   // queued, not standing yet: 6 were queued for one gap in 2 minutes
        if (have >= 2 || g_bwl[idx].gap[g].tries >= BWL_GAP_TRIES) continue;
        waits = 1;
        if (have + coming >= 2) continue;
        if (!bm || !ttype || ep < 0 || ep >= 14 || (!own_orders(idx) && tower_queued(bm)) || !can_build(pl, ttype) || raiders_near(pl, iv2(gx, gy), 10)) continue;
        g_bwl[idx].gap[g].tries++;
        ivec2 best = iv2(-1, -1);
        int bd = 0x7FFFFFFF;
        for (int ay = -4; ay <= 4; ay++)
            for (int ax = -4; ax <= 4; ax++) {   // on its side, clear of the hole and of the line, across the hole from the first
                ivec2 q = iv2(gx + ax, gy + ay);
                int d = ax * ax + ay * ay;
                if ((abs(ax) < 2 && abs(ay) < 2) || d >= bd || territory_at(q.x, q.y) != r || encl_ring_has(e, q.x, q.y)) continue;
                if (have && (first.x - gx) * ax + (first.y - gy) * ay > 0) continue;
                if (!can_place(pl, ttype, q)) continue;
                bd = d; best = q;
            }
        if (best.x < 0) continue;
        if (!mod_order(pl, bm, ep, ttype, best.x, best.y)) return 1;   // econ.c THE OWN ORDER (not now: waits)
        g_bwl[idx].gap_towers++;
        g_bwl[idx].progress_t = now;
        g_bwl[idx].gap[g].q_t[g_bwl[idx].gap[g].q_t[0] && now - g_bwl[idx].gap[g].q_t[0] < 300000 ? 1 : 0] = now ? now : 1;
        if (g_log) fprintf(g_log, "# border: P%u at %.1f min: tower %d queued at %d,%d by the gap %d,%d of its wall (%d of 2 stand there, %d more queued; %u gap towers so far)\n",
                           idx, now / 60000.0, ttype, best.x, best.y, gx, gy, have, coming, g_bwl[idx].gap_towers);
        return 1;
    }
    return waits;
}
// the ring of the border r | o: its tiles along the line, the gates and their five pieces - or the gaps
internal void bwl_ring(ee_player *pl, unsigned idx, struct encl *e, int wtype, unsigned r, unsigned o) {
    static int16_t cx[BWL_CHAIN], cy[BWL_CHAIN];
    int n = bwl_line(r, o, cx, cy);
    memset(e, 0, sizeof *e);
    e->pl = pl;
    g_bwl[idx].ngap = g_bwl[idx].have_gates = 0;
    for (int i = 0; i < n; i++) { e->rx[i] = cx[i]; e->ry[i] = cy[i]; }
    e->nring = n;
    int want = n < BWL_MIN ? 0 : n >= BWL_GATE2 ? 2 : 1, gates = n >= 5 && encl_gate_type(pl) && !PV(idx, g_v_bwl_nogate, 0);
    for (int g = 0; g < want; g++) {   // a gate: five tiles in a line through a tile of the border, as many of them on it as can be
        int mid = want == 1 ? n / 2 : g ? 2 * n / 3 : n / 3, placed = 0;
        for (int i = mid - 8; i <= mid + 8 && !placed; i++) placed = i >= 0 && i < n && bwl_gate_near(pl, cx[i], cy[i]);   // one stands there (a wall taken up again)
        g_bwl[idx].have_gates += placed;
        for (int off = 0; gates && off < n && !placed; off++) {   // from the wanted place outwards
            int i = mid + (off & 1 ? -(off + 1) / 2 : off / 2), bdir = 0, bon = -1;
            if (i < 0 || i >= n) continue;
            for (int dir = 1; dir <= 4; dir++) {
                int ok = 1, on = 0;
                for (int j = -2; j <= 2 && ok; j++) {
                    int x = cx[i] + k_gate_step[dir][0] * j, y = cy[i] + k_gate_step[dir][1] * j;
                    unsigned tr = territory_at(x, y);
                    ok = (tr == r || tr == o) && (can_place(pl, wtype, iv2(x, y)) || encl_own_piece(pl, x, y));
                    for (int q = 0; q < n && ok; q++) if (cx[q] == x && cy[q] == y) { on++; break; }
                }
                for (int q = 0; q < e->ngate && ok; q++) ok = abs(e->gate[q].x - cx[i]) > 8 || abs(e->gate[q].y - cy[i]) > 8;
                if (ok && on > bon) { bon = on; bdir = dir; }
            }
            if (!bdir) continue;
            e->gate[e->ngate].x = cx[i]; e->gate[e->ngate].y = cy[i]; e->gate[e->ngate].dir = (uint8_t)bdir; e->gate[e->ngate++].tries = 0;
            for (int j = -2; j <= 2; j++) {   // its five tiles are the ring's too
                int x = cx[i] + k_gate_step[bdir][0] * j, y = cy[i] + k_gate_step[bdir][1] * j;
                if (!encl_ring_has(e, x, y) && e->nring < ENCL_RING) { e->rx[e->nring] = (int16_t)x; e->ry[e->nring++] = (int16_t)y; }
            }
            placed = 1;
        }
        if (!placed) bwl_gap_pick(pl, idx, e, wtype, r, o, cx, cy, n, mid);   // THE GAP: no gate can be there
    }
}
internal void tv_border_walls(ee_player *pl, unsigned idx, uint32_t now) {
    struct tv_st *s = &g_tv[idx];
    struct encl *e = &g_bwl_ring[idx];
    float df = plan_f(idx, LN_DEF);   // plans.c: its plan's defences - the pace divided by it, the bank grown below 1 (BORDER TOWERS)
    if (!BORDER_WALLS(idx) || !s->n || (g_bwl[idx].t && now >= g_bwl[idx].t && now - g_bwl[idx].t < (uint32_t)((float)BWL_EVERY / df))) return;
    g_bwl[idx].t = now ? now : 1;
    void *cm = player_get_civ_mgr(pl), *wm = cm ? civ_mgr_get_wall_mgr(cm) : NULL;
    int wtype = bwl_wall_type(pl), stock[7];
    if (!wm || !wtype) return;
    for (int r = 0; r < 7; r++) stock[r] = player_get_stock(pl, r);   // by index: OpenEE64 keeps the stock as longs
    if (g_bwl[idx].on && (g_bwl[idx].version != g_ter.version || e->pl != pl)) g_bwl[idx].on = 0;   // the map split anew, a loaded game
    if (g_bwl[idx].on) {
        unsigned r = (unsigned)g_bwl[idx].r, o = (unsigned)g_bwl[idx].o;
        int open = 0, gates = 0, why = 0;
        for (int i = 0; i < e->nring; i++) open += encl_free(pl, e, wtype, e->rx[i], e->ry[i], now);
        for (int g = 0; g < e->ngate; g++) gates += e->gate[g].tries < 20;
        if (!open && gates && encl_gate_type(pl) && !encl_in_flight(e, now) && now - g_bwl[idx].progress_t >= BWL_GATE_WAIT && bwl_pair(s, r, o, 0)) {
            // THE GAP: all of it laid and a planned gate not there (one of its five tiles taken since: 24 tiles closed, 11 pieces,
            // the gate planned twice and never laid) - a gap by its place instead
            static int16_t cx[BWL_CHAIN], cy[BWL_CHAIN];
            int n = bwl_line(r, o, cx, cy);
            for (int g = e->ngate - 1; g >= 0; g--) {
                if (e->gate[g].tries >= 20 || bwl_gate_near(pl, e->gate[g].x, e->gate[g].y) || !bwl_gate_dead(pl, e, wtype, g, now)) continue;
                int gx = e->gate[g].x, gy = e->gate[g].y, mid = 0, bd = 0x7FFFFFFF;
                for (int i = 0; i < n; i++) { int d = (cx[i] - gx) * (cx[i] - gx) + (cy[i] - gy) * (cy[i] - gy); if (d < bd) { bd = d; mid = i; } }
                e->gate[g] = e->gate[--e->ngate];   // given up
                int got = bwl_gap_pick(pl, idx, e, wtype, r, o, cx, cy, n, mid);
                if (!got && g_bwl[idx].ngap < 4 && e->nopen < 32) {   // no tile of the line with open ground on both sides: the gate's own place then, its piece taken down
                    ee_unit *pc = encl_own_piece(pl, gx, gy);
                    if (pc && is_wall(unit_type_id(pc))) unit_destroy(pc, 0, 0, 0);
                    e->open_x[e->nopen] = (int16_t)gx; e->open_y[e->nopen++] = (int16_t)gy;
                    memset(&g_bwl[idx].gap[g_bwl[idx].ngap], 0, sizeof g_bwl[idx].gap[0]);
                    g_bwl[idx].gap[g_bwl[idx].ngap].x = (int16_t)gx; g_bwl[idx].gap[g_bwl[idx].ngap++].y = (int16_t)gy;
                    if (g_bwl[idx].nhole < 64) { g_bwl[idx].hole[g_bwl[idx].nhole].x = (int16_t)gx; g_bwl[idx].hole[g_bwl[idx].nhole++].y = (int16_t)gy; }
                    g_bwl[idx].gaps++;
                }
                g_bwl[idx].progress_t = now;
                if (g_log) fprintf(g_log, "# border: P%u at %.1f min: the gate planned at %d,%d of its wall between %u and %u cannot be laid - %s\n", idx, now / 60000.0, gx, gy, r, o,
                                   got ? "a gap of one tile with two towers instead" : "its own place left open instead (no tile of the line has open ground on both sides)");
            }
            gates = 0;
            for (int g = 0; g < e->ngate; g++) gates += e->gate[g].tries < 20;
        }
        int gap_waits = bwl_pair(s, r, o, 0) && s->t[r].state != TV_UNSAFE ? bwl_gap_towers(pl, idx, e, r, now) : 0;   // THE GAP: its two towers
        if (!bwl_pair(s, r, o, 0)) why = 1;   // no longer an outside border: the land behind taken, this side lost
        else if (!open && !encl_in_flight(e, now) && (!gates || !encl_gate_type(pl)) && !gap_waits) why = 2;   // it stands
        else if (now - g_bwl[idx].progress_t >= BWL_STUCK) why = 3;
        if (why) {
            if (why == 2) g_bwl[idx].done++; else if (why == 1) g_bwl[idx].dropped++; else g_bwl[idx].parked_n++;
            {   // not looked at again for 10 minutes, whatever ended it (one that stands has no open tile then anyway)
                int k = g_bwl[idx].np++ & 15;
                g_bwl[idx].parked[k].r = (int)r; g_bwl[idx].parked[k].o = (int)o; g_bwl[idx].parked[k].t = now ? now : 1;
            }
            int towerless = 0;
            for (int g = 0; g < g_bwl[idx].ngap; g++) towerless += bwl_gap_guard(pl, g_bwl[idx].gap[g].x, g_bwl[idx].gap[g].y, NULL) < 2;
            if (g_log) fprintf(g_log, "# border: P%u at %.1f min: the wall between its territory %u and %u %s - %u runs (%u pieces), %u gates, %d gaps (%d without their two towers), %d of its %d tiles still open (stone %d; %u borders walled so far)\n",
                               idx, now / 60000.0, r, o, why == 2 ? "stands" : why == 1 ? "left as it is (no outside border any more)" : "waits 10 minutes (nothing laid for 5)",
                               e->runs, e->pieces, e->gates, g_bwl[idx].ngap, towerless, open, e->nring, stock[4], g_bwl[idx].done);
            if (g_log && g_autotest) {   // the line tile by tile: W a wall's piece or a gate, O its gap, T a building of its (a tower), . open ground, x nothing can stand there (trees, cliffs, water)
                static int16_t lx[BWL_CHAIN], ly[BWL_CHAIN];
                int ln = bwl_line(r, o, lx, ly);
                fprintf(g_log, "# border: P%u line %d,%d-%d,%d ", idx, ln ? lx[0] : 0, ln ? ly[0] : 0, ln ? lx[ln - 1] : 0, ln ? ly[ln - 1] : 0);
                for (int i = 0; i < ln && i < 200; i++) {
                    ee_unit *pc = encl_own_piece(pl, lx[i], ly[i]);
                    fputc(bwl_hole(idx, lx[i], ly[i]) ? 'O' : pc ? (is_wall(unit_type_id(pc)) ? 'W' : 'T') : encl_walled(lx[i], ly[i]) ? 'W' : can_place(pl, wtype, iv2(lx[i], ly[i])) ? '.' : 'x', g_log);
                }
                fputc('\n', g_log);
            }
            g_bwl[idx].on = 0;
        }
    }
    if (!g_bwl[idx].on) {
        int r = 0, o = 0;
        if (stock[4] < (df < 1.0f ? (int)((float)BWL_STONE / df) : BWL_STONE) || !bwl_next(pl, idx, wtype, now, &r, &o)) return;
        bwl_ring(pl, idx, e, wtype, (unsigned)r, (unsigned)o);
        if (!e->nring) return;
        if (!(e->ngate + g_bwl[idx].ngap + g_bwl[idx].have_gates)) {   // THE GAP: no gate and no gap can be - not walled at all
            int k = g_bwl[idx].np++ & 15;
            g_bwl[idx].parked[k].r = r; g_bwl[idx].parked[k].o = o; g_bwl[idx].parked[k].t = now ? now : 1;
            g_bwl[idx].no_opening++;
            if (g_log) fprintf(g_log, "# border: P%u at %.1f min: the border of its territory %d with %d (%d tiles) is not walled - no gate fits and no tile of it has open ground on both sides for a gap (%u such so far)\n", idx, now / 60000.0, r, o, e->nring, g_bwl[idx].no_opening);
            return;
        }
        g_bwl[idx].on = 1; g_bwl[idx].r = r; g_bwl[idx].o = o; g_bwl[idx].version = g_ter.version; g_bwl[idx].progress_t = now;
        if (g_log) fprintf(g_log, "# border: P%u at %.1f min: a wall along the border of its territory %d with %d - %d tiles from %d,%d to %d,%d, %d gates to lay (%d stand), %d gaps of one tile with two towers where no gate can be (stone %d in the bank)\n",
                           idx, now / 60000.0, r, o, e->nring, e->rx[0], e->ry[0], e->rx[e->nring - 1], e->ry[e->nring - 1], e->ngate, g_bwl[idx].have_gates, g_bwl[idx].ngap, stock[4]);
    }
    if (s->t[g_bwl[idx].r].state == TV_UNSAFE) return;   // its builders stay away while the territory is being lost
    unsigned before = e->runs + e->gates;
    stock[4] -= BWL_KEEP;   // the surplus only (encl_lay keeps a tower's 100 more)
    encl_lay(pl, idx, e, g_ter.t[g_bwl[idx].r].c, wm, stock, now, BWL_FLIGHT, BWL_RUNS, "border");
    if (e->runs + e->gates != before) g_bwl[idx].progress_t = now;
}
// is the territory of tile (x, y) being lost for AI idx (0 too: the setting off, no look yet, no territory there)
internal int tv_unsafe(unsigned idx, int x, int y) {
    struct tv_st *s = &g_tv[pslot(idx)];
    if (!s->n || s->version != g_ter.version) return 0;
    unsigned r = ter_near(x, y);
    return r < (unsigned)s->n && s->t[r].state == TV_UNSAFE;
}
// where a citizen at p goes when its territory is being lost and no fortress takes it: its nearest drop site in a
// territory that is not, with no raiders by it - nearest by the way on foot, and only by a way the enemy doesn't reach.
// Until 2026-12-15 it was the nearest by the straight line, the way there never looked at (the player: "ai just
// suiceded its citezens into my archers"): P2's town was being lost to 40 archers, the drop site taken for all of its
// 120 citizens lay 5 to 45 tiles off behind a cliff, 95-167 on foot, and the shorter way round led those in the west
// through the archers: 54 killed in two minutes, each 4 s the same order again. Now (game/reachmap.c WAYS TO A PLACE,
// by the danger map): a calm way there - go; else, in the enemy's reach itself, only out of it, to the nearest spot
// beyond; else it stays where it is (its work is looked at as ever). The ways are worked out once for all its citizens
// of one look.
internal int tv_refuge(ee_player *pl, unsigned idx, ivec2 p, ivec2 *out) {
    static struct { ee_map *map; uint32_t t; unsigned idx; int ok, n; ivec2 d[512]; } w;
    uint32_t now = game_time();
    ee_map *map = game_map();
    if (!map) return TVF_NONE;
    const uint8_t *dm = danger_map(idx, DANGER_THREATS, (int)map_get_size(map));
    if (w.map != map || w.t != now || w.idx != idx) {
        w.map = map; w.t = now; w.idx = idx; w.n = 0;
        drops_cached(pl);
        for (int k = 0; k < g_drops[idx].n && w.n < 512; k++) {
            ivec2 d = g_drops[idx].d[k].p;
            if (!tv_unsafe(idx, d.x, d.y) && !raiders_known(pl, d, 12)) w.d[w.n++] = d;
        }
        w.ok = rm_ways((int)idx, w.d, w.n, dm);
    }
    int i = w.ok ? rm_node_near(p.x, p.y) : -1, way = 0, out_of = 0, size = (int)map_get_size(map);
    if (i < 0) return TVF_NONE;
    int k = rm_way(i, &way), here = dm && p.x >= 0 && p.y >= 0 && p.x < size && p.y < size ? dm[p.y * size + p.x] : 0;
    if (k >= 0 && !way) { *out = w.d[k]; return TVF_SITE; }
    if (!here) return k >= 0 ? TVF_STAY : TVF_NONE;
    if (!rm_calm_near((int)idx, i, dm, out, &out_of)) { if (k >= 0) *out = w.d[k]; return k >= 0 ? TVF_SITE : TVF_NONE; }
    if (k >= 0 && way <= out_of) { *out = w.d[k]; return TVF_SITE; }   // the way there is the way out
    return TVF_ASIDE;
}
internal void tv_count_way(unsigned idx, int what) {
    if (what == 0) g_tv_ways[pslot(idx)].aside++; else if (what == 1) g_tv_ways[pslot(idx)].stay++; else g_tv_ways[pslot(idx)].turned++;
}
// armies.c, ai_overlay.c: the territory of a tile for naming it (TER_NONE: none, or nothing built yet), and the enemy
// soldiers AI idx counts in or by a territory (-1: not known)
internal unsigned tv_terr_of(ivec2 p) { return g_ter.lab ? ter_near(p.x, p.y) : TER_NONE; }
internal int tv_foes(unsigned idx, unsigned terr) {
    struct tv_st *s = &g_tv[pslot(idx)];
    return s->n && s->version == g_ter.version && terr < (unsigned)s->n ? s->t[terr].foe : -1;
}
internal int tv_own_ground(unsigned idx, unsigned r) {   // diplo.c TRESPASS: a land territory AI idx holds, more of it than the neighbours at peace
    struct tv_st *s = &g_tv[pslot(idx)];
    return s->n && s->version == g_ter.version && r < (unsigned)s->n && !g_ter.t[r].water && s->t[r].role != TVR_NONE && s->t[r].nhold < s->t[r].hold && !s->t[r].ntown;
}
internal int tv_built_land(unsigned idx, ivec2 p) {   // diplo.c ITS LAND FULL OF THEM: a land territory AI idx holds and has buildings in
    struct tv_st *s = &g_tv[pslot(idx)];
    unsigned r = g_ter.lab && s->n && s->version == g_ter.version ? ter_near(p.x, p.y) : TER_NONE;
    return r < (unsigned)s->n && !g_ter.t[r].water && s->t[r].role != TVR_NONE && s->t[r].bld > 0;
}
internal int tv_neighbours_at(unsigned idx, ivec2 p) {   // build.c: the tile lies on A NEIGHBOUR'S GROUND for AI idx
    struct tv_st *s = &g_tv[pslot(idx)];
    unsigned r = g_ter.lab && s->n && s->version == g_ter.version ? ter_near(p.x, p.y) : TER_NONE;
    return r < (unsigned)s->n && !g_ter.t[r].water && TV_NEIGHBOURS(&s->t[r]);
}
internal int tv_holds(unsigned idx, ivec2 p) {   // armies.c HELD GROUND: AI idx holds the land territory of that tile
    struct tv_st *s = &g_tv[pslot(idx)];
    unsigned r = g_ter.lab && s->n && s->version == g_ter.version ? ter_near(p.x, p.y) : TER_NONE;
    return r < (unsigned)s->n && !g_ter.t[r].water && s->t[r].role != TVR_NONE;
}
// armies.c FRONT STATION: where the force stands - the land front on its base's land with the heaviest open border
// (each border's tiles x (1 + the enemy soldiers it knows beyond it), the front's sum x (1 + its buildings there / 8)),
// a third of the way from that territory's middle towards the neighbour the heaviest border is with; 0: no land front
// there (an island: its fronts are shores - the ships' matter)
internal int tv_front_station(ee_player *pl, unsigned idx, ivec2 *out) {
    struct tv_st *s = &g_tv[pslot(idx)];
    ivec2 base;
    if (!s->n || s->version != g_ter.version || !ms_base(pl, &base)) return 0;
    unsigned land = area_id(base, 2);
    int best = -1, bto = -1;
    float bw = 0;
    for (int r = 0; r < s->n; r++) {
        if (g_ter.t[r].water || s->t[r].role != TVR_FRONT || !s->t[r].open || area_id(g_ter.t[r].c, 2) != land) continue;
        float sum = 0, most = 0;
        int to = -1;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            struct ter_nb *nb = &g_ter.nb[g_ter.t[r].nb0 + k];
            if (nb->to >= (unsigned)s->n || g_ter.t[nb->to].water || s->t[nb->to].friendly) continue;
            float w = (float)nb->len * (1.0f + (float)s->t[nb->to].foe);
            sum += w;
            if (w > most) { most = w; to = nb->to; }
        }
        sum *= 1.0f + (float)s->t[r].bld / 8.0f;
        if (to >= 0 && sum > bw) { bw = sum; best = r; bto = to; }
    }
    if (best < 0) return 0;
    ivec2 c = g_ter.t[best].c, n = g_ter.t[bto].c;
    *out = c;
    for (int f = 35; f > 0; f -= 7) {
        ivec2 q = iv2(c.x + (n.x - c.x) * f / 100, c.y + (n.y - c.y) * f / 100);
        if (territory_at(q.x, q.y) == (unsigned)best) { *out = q; break; }
    }
    return 1;
}
// expand.c FRONT GUARDS: the land territory of tile p is a front of AI idx - its soldiers there and the guard wanted
internal int tv_front_guard(unsigned idx, ivec2 p, int *have, int *want) {
    struct tv_st *s = &g_tv[pslot(idx)];
    unsigned r = g_ter.lab && s->n && s->version == g_ter.version ? ter_near(p.x, p.y) : TER_NONE;
    if (r >= (unsigned)s->n || g_ter.t[r].water || s->t[r].role != TVR_FRONT) return 0;
    *have = s->t[r].sold; *want = s->t[r].want;
    return 1;
}
// fleet.c FLEET STATION: the water territory of sea `ocean` the fleet stands in - the one with the longest shore along
// land AI idx holds, x (1 + the enemy warships it sees there, + 2 when it saw any there in the last 5 minutes or it is
// a border sea); its
// middle into *out and its number into *terr; 0: no sea by held land. The one it stands in (*terr on entry, TER_NONE
// none) stays unless another weighs a third more: 17 changes of station a player in a game without (a sighting here,
// a sighting there)
internal int tv_sea_station(unsigned idx, unsigned ocean, ivec2 *out, unsigned *terr) {
    struct tv_st *s = &g_tv[pslot(idx)];
    if (!s->n || s->version != g_ter.version || !ocean) return 0;
    uint32_t now = game_time();
    int best = -1;
    float bw = 0;
    for (int r = 0; r < s->n; r++) {
        if (!g_ter.t[r].water || area_id(g_ter.t[r].c, 1) != ocean) continue;
        int shore = 0;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            struct ter_nb *nb = &g_ter.nb[g_ter.t[r].nb0 + k];
            if (nb->to < (unsigned)s->n && !g_ter.t[nb->to].water && s->t[nb->to].role != TVR_NONE) shore += nb->len;
        }
        if (!shore) continue;
        int recent = s->t[r].border || (s->t[r].eship_t && now >= s->t[r].eship_t && now - s->t[r].eship_t < TV_FOE_MEMORY);   // a border sea as one where enemy warships were seen
        float w = (float)shore * (1.0f + (float)s->t[r].eships + (recent ? 2.0f : 0.0f));
        if ((unsigned)r == *terr) w *= 1.34f;
        if (w > bw) { bw = w; best = r; }
    }
    if (best < 0) return 0;
    *out = g_ter.t[best].c; *terr = (unsigned)best;
    return 1;
}
// fleet.c HARBOURS: where the next harbour goes - a sea territory that borders land AI idx holds and has no dock of its
// on it yet (dock_seas[nd]: the sea territory each of its docks stands on), and the held land territory with the
// longest shore on that sea that has `cits` of its citizens and is not being lost. Of several such seas: the more so
// with enemy warships seen there, by a front, with the longer shore. *shore: the last tile of that land territory on
// the line from its middle to the sea's; 0: every sea by its land has a harbour
internal int tv_harbour_next(unsigned idx, const unsigned *dock_seas, int nd, int cits, ivec2 *shore, unsigned *land, unsigned *sea) {
    struct tv_st *s = &g_tv[pslot(idx)];
    if (!s->n || s->version != g_ter.version) return 0;
    uint32_t now = game_time();
    int bl = -1, bs = -1;
    float bw = 0;
    for (int w = 0; w < s->n; w++) {
        if (!g_ter.t[w].water) continue;
        int has = 0, to = -1, len = 0;
        for (int k = 0; k < nd && !has; k++) has = dock_seas[k] == (unsigned)w;
        if (has) continue;
        for (int k = 0; k < g_ter.t[w].nbn; k++) {   // the held land with the longest shore on it
            struct ter_nb *nb = &g_ter.nb[g_ter.t[w].nb0 + k];
            if (nb->to >= (unsigned)s->n || g_ter.t[nb->to].water) continue;
            struct tv_terr *t = &s->t[nb->to];
            if (t->role == TVR_NONE || t->cit < cits || t->state == TV_UNSAFE || nb->len <= len) continue;
            len = nb->len; to = nb->to;
        }
        if (to < 0) continue;
        float wt = (float)len * (s->t[to].role == TVR_FRONT ? 2.0f : 1.0f) * (s->t[w].eship_t && now >= s->t[w].eship_t && now - s->t[w].eship_t < 2 * TV_FOE_MEMORY ? 3.0f : 1.0f);
        if (wt > bw) { bw = wt; bl = to; bs = w; }
    }
    if (bl < 0) return 0;
    ivec2 c = g_ter.t[bl].c, wc = g_ter.t[bs].c, sp = c;
    float dx = (float)(wc.x - c.x), dy = (float)(wc.y - c.y), l = sqrtf(dx * dx + dy * dy);
    for (int i = 1; i < (int)l; i++) {
        ivec2 q = iv2(c.x + (int)(dx * (float)i / l), c.y + (int)(dy * (float)i / l));
        unsigned tq = territory_at(q.x, q.y);
        if (tq == (unsigned)bl) sp = q;
        else if (tq != TER_NONE && g_ter.t[tq].water) break;
    }
    *shore = sp; *land = (unsigned)bl; *sea = (unsigned)bs;
    return 1;
}
// ... enemy warships seen on that sea in the last 10 minutes: its harbour gets its second tower
internal int tv_sea_threat(unsigned idx, unsigned sea) {
    struct tv_st *s = &g_tv[pslot(idx)];
    uint32_t now = game_time();
    return s->n && s->version == g_ter.version && sea < (unsigned)s->n && s->t[sea].eship_t && now >= s->t[sea].eship_t && now - s->t[sea].eship_t < 2 * TV_FOE_MEMORY;
}
internal void tv_count(unsigned idx, int what) {   // the log's counters: 0 into a fortress, 1 to a refuge, 2 a site refused, 3 a fortress kept shut
    struct tv_st *s = &g_tv[pslot(idx)];
    if (what == 0) s->sheltered++; else if (what == 1) s->refuge++; else if (what == 2) s->refused++; else s->kept_in++;
}
internal void territories_install(const char *autotest_ini) {
    if (autotest_ini) g_v_sea_island = ini_int("autotest", "v_sea_island", -1, autotest_ini);
    if (autotest_ini) g_v_bwl_nogate = ini_int("autotest", "v_border_nogate", -1, autotest_ini);
}
internal void territories_new_game(void) {
    for (int i = 0; i < PLAYER_SLOTS; i++) { free(g_tv[i].t); memset(&g_tv[i], 0, sizeof g_tv[i]); }
    memset(g_bwl, 0, sizeof g_bwl); memset(g_bwl_ring, 0, sizeof g_bwl_ring); memset(g_bw, 0, sizeof g_bw);
    for (int i = 0; i < PLAYER_SLOTS; i++) list_free(g_tvs[i].s);
    memset(g_tvs, 0, sizeof g_tvs); memset(g_tv_ways, 0, sizeof g_tv_ways);
}
