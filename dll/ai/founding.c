// THE FOUNDING (the player 2026-12-06: "make it a unefied system to handle founding the ais civilization. coudl also be
// usefull in rare cases when the ai loses its town but has citezens left"): an AI with no town at all - no Town Center,
// Capitol or Settlement, standing or laid - and citizens: at the start (off the coast, from space, nomads) or with every
// town lost. Its first town has to stand where it can live: one laid on a rock with three trees, its 100 wood spent, can
// never make another (priority.c THE FIRST TOWN). Its citizens aboard transports: THE SEA START (the player 2026-12-05,
// after expand.c's LANDFALL had put a nomad start's citizens ashore beside their own island: "next make it work if far
// away from land, the ai has to explore with its boat, and also must explore land its find to enure its a viable
// start") - they sail, land and explore. ON FOOT, on a land: they explore it as a party ashore does, the sailing left
// out (before, build.c laid a nomad start's Town Center by the mine nearest it, wherever the citizens stood: none of
// the places' levels, the others' towns, no room).
//   THE PARTIES - every transport with citizens aboard at the start (FOUND_SHIPS at most) is a party of its own: it sails,
//     lands and explores a land by itself (the player 2026-12-06, 30 citizens on three transports, two of them idle at
//     sea for the whole search: "it also cant deal with multiple ships (they should explore independently, to try find
//     a good spot quickly)"). What they see is one AI's: the places, the lands given up. No two land on the same land;
//     their goals at sea FOUND_APART apart. The first to find a place settles it for all. ON FOOT: the citizens on
//     each land a party of their own (found_find_parties: the transports' first), exploring it from the start - a
//     nomad start's spread over all their land, the citizens left of a town lost. Explored to its ends with no place
//     at the level open, no transport to board: the best there at any level, as a party ashore whose transport is lost
//     - none of level 3: its place of the most food and wood ("level 4" in the log: found_best_any THE LAND IT HAS).
//   THE LAND AS SEEN - every look, the map in cells of XP_CELL tiles (explore.c's): per cell its land (the first land
//     tile it has explored there), the trees, the ground (that land's other tiles), the food (a forage bush FOUND_BUSH, an
//     animal or a fish 1) and the mines it has explored on that land. A place is a cell with the 8 round it of the same
//     land (24 x 24 tiles), its spot a bush there (its own cell's first), else the gold mine, else a stone or iron
//     mine, else the cell's own land: build.c lays the Town Center 2 to BD_SEA_R tiles from it. A place with another
//     player's building on a tile it has explored is taken, and so is one whose spot's own cell is (another cell's place
//     may name the same mine). A place lives (found_viable) at level 0 with FOUND_TREES trees and FOUND_FOOD food - no mine
//     asked for (the player 2026-12-06: "the ai should also not be so greedy with mines, getting food going and starting
//     to produce citezens is most important (as long as it dosnt softlock itself out of wood), after thats going the ai
//     still can explore and expand for mines and better spots for a real town"; a mine at level 0 kept parties at sea
//     and ashore past places with wood and food, the Town Center by the mine rather than the food); at level 1
//     with half the trees and half the food; at level 2 with FOUND_TREES_L2 trees and some food (a Town Center with no
//     food in reach trains nobody: one settled on 18 trees and an iron mine after 10 minutes at sea); at level 3 with
//     FOUND_TREES_MIN trees. Level 1 opens after FOUND_LEVEL_T at sea, level 2 after twice that, level 3 only when no sea is
//     left to explore - or each level with a land explored to its ends with no place (A POOR MAP: found_level; the land
//     explored counts for its own look, the second settles at level 2); the strictest level with a place comes first,
//     the nearest place of that level. The edges: every
//     tile of a land (its ground or its trees) explored beside one not explored - the land goes on in the dark.
//   SAILING - the transport (claimed, CLP_TASK) sweeps the sea (found_sweep): of 16 headings the one whose ray of FOUND_RAY
//     tiles crosses the most it hasn't explored before a land it knows or the map's edge, the way it holds kept while it
//     is as good, a heading that ends by another party's goal counting less; the ray's end its goal - a new one there,
//     when it stops short (land in the dark) or after FOUND_GOAL_T - when THE DARK BY THE WAY (found_far_way: the cell
//     with the most dark round it for the way there by sea, THE WAY BY SEA) has none. No ray into the dark:
//     explore.c's goals on its sea (the
//     explored water beside the dark nearest it; the other parties' goals noted in g_xp_other). explore.c's goals alone,
//     the nearest to where it set out first, put the dark's edge a few tiles ahead each time: 300 goals in 25 minutes
//     round the middle of the sea, some 50 cells of land seen. Each look, a place known on a land with a shore on that
//     sea, no other party on it: one that lives at level 0 has the citizens put off there to settle; else the nearest
//     that lives at a level open, else the nearest land with an edge not given up, is landed on to be explored (the
//     player 2026-12-06, watching: "it should land on the first land it can find and send all its citezens to explore
//     deep into the land and only return to the ship if its shure the found land is a bust. right now it gives up on
//     abselutly viable islands to ship around for 10 mor eminutes" - before, two scouts 24 tiles round the shore for 2.5
//     minutes, and only a land with 6 trees or 48 tiles of ground seen). A land seen to its ends from the sea is known:
//     it lives at a level or not, never landed on to look.
//   LANDING - the unload at the shore nearest the place (found_shore: no cliff top), again every FOUND_REISSUE; not empty
//     FOUND_UNLOAD_T after the transport came within FOUND_CLOSE tiles of the shore, or not there FOUND_TRIP_T and
//     FOUND_TRIP_TILE a tile after it set off, or no nearer to it for FOUND_STUCK_T: that shore given up (none within
//     FOUND_BAD_R landed on again). The place
//     taken meanwhile: on to another.
//   EXPLORING THE LAND - every citizen of the party ashore explores it (FOUND_CREW at most): the edge of that land nearest
//     it, none within XP_SPREAD of another's goal - else within half that, else any (nobody stands about while an edge
//     is left: explore.c's goals gave 1 citizen of 10 a goal on a small land, or none, and the land was given up 6 s
//     after landing, 2026-12-06 his game); an edge not reached in XP_GIVE_UP, or still one when reached, avoided for
//     XP_FORGET. All of them claimed: the work and the food search leave them alone. A place on it that lives at
//     level 0: settled at once. Nobody with an edge to go to two looks running, FOUND_LOOK_MIN ashore at least (the land
//     explored to its ends, as far as it can be walked), or FOUND_LOOK_MAX gone: the best place of the strictest level
//     open, level 1 at least (the lands explored before and this one at least), is settled; none - the land is given up
//     whole (its places, and their shores, still counted once a level opens) and the citizens board again (the load
//     every FOUND_REISSUE, FOUND_LOAD_T at most: those not aboard then stay).
//     Nobody aboard, no transport left to board: settled where they are, the best place there at any level - when no
//     other party is out.
//   SETTLED - the town held until then (priority.c THE FIRST TOWN refuses every building while a party sails, lands,
//     looks or boards) goes up at the place: build.c's first Town Center by its spot, no Town Center or Settlement
//     elsewhere meanwhile (a herd's Settlement laid at its old home across the water took the 100 wood, 4 citizens left
//     for its 5) but A TOWN OF ITS OWN's (found_take: a big start's parties found towns of their own, each Town Center
//     trains citizens). The other parties come (GATHER): those on another land board again, each transport puts its citizens
//     off at the shore of the place's land nearest its spot, FOUND_GATHER_T at most. The place taken before its town is
//     laid, or its foundation built on (two AIs found the same island): the nearest other place on that land at any level, none - the party that
//     settled it aboard again, and the search goes on. The sea start ends with a town laid and the parties ashore.
//   THE PACE - a look every FOUND_EVERY, and one early (FOUND_QUICK after the last at least) when something stands waiting for
//     it (found_due): a transport at its goal or empty by the shore, a citizen at its edge, a party's next phase. A party
//     ashore goes out in the look it lands in; a place settled on has build.c look at once (else up to BD_EVERY). The
//     player 2026-12-06: "every second counts to get a god start that early" - a land with nothing on it held its
//     citizens 25 s (20 s ashore at least, then two looks), a citizen at its edge stood up to 3 s for the next.
// LANDFALL (expand.c) leaves its transports alone. "# seastart:" lines, once a minute at sea what it knows.
// MEASURED 2026-12-06, tests/probes/start_sea.eeai (Small Islands large, 3 AIs, reveal_map=0, seeds 1-3; 5 citizens
// aboard 14-17 tiles from the nearest land, 100 wood): with the whole land explored by all its citizens, 9 of 9 settled
// on a place of level 0 - 8 of them 1.3 to 4.2 minutes after setting out (one land landed on), the ninth 13.5 and 14.5
// (two lands explored to their ends first, 129 to 405 s each). With two scouts 24 tiles round the shore: level 0 or 1,
// 1.3 to 9.7 minutes for 8, 23.6 for the ninth. Before the sea start: the citizens stayed aboard (LANDFALL reaches 10
// tiles). start_boat.eeai (off its own shore, the map unexplored), two scouts: 9 of 9, 0.9 to 8.7 minutes. Continental
// seeds 1-3: never started. Age of AI donut (map_start=off_the_coast, map_start_citizens=30: three transports each,
// map_scale=large, 2 AIs, reveal_map=0, seeds 1-3): one transport, explore.c's goals ashore - 6 of 6 settled 5.6 to
// 12.2 minutes after the start, 3 on a place of level 1, the other 20 citizens at sea all along; three parties, every
// citizen ashore out, shores without cliffs - 6 of 6 on a place of level 0, 2.0 to 5.4 minutes, every transport by the
// place 0.3 to 4.6 minutes after (with ex_shore's shores: 1.6 to 5.2, 10 shores not unloaded at, 46 s each). THE PACE:
// 1.5 to 4.5 minutes, 3.3 on average (4.3 before); a land with nothing on it left after 20 s (25). No mine asked for, the
// Town Center by the food: 1.5 to 4.0, 2.9 on average, food gatherers at minute 11 in all 6 (4 to 15; one had none,
// its place's food fish and animals). The citizens trained by minute 11 in either: 0 to 4 an AI - the epoch's reserve
// refused nearly every one (citizens.c), with 800 food in the bank. With econ.c CITIZENS FIRST (15 minutes, seeds 1-3):
// 30 aboard - trained by minute 14 11 to 16 an AI (0 to 10 before), population at minute 12 42-45 (21-40), the epoch
// handed to its buildings at 11.6-14.8 for 4 of 6 (6.4-10.5 for 5 of 6). 100 aboard (10 transports; workforce above
// min_workforce, the epoch's reserve as before): A TOWN OF ITS OWN sought by one party an AI (the bank's 213 wood pays
// two Town Centers), found by 2 of 6 (the others none within FOUND_TOWN_T), its Town Center laid at once and training
// from minutes 8-10 - laid only at 7.7, 9.5, 13.6 minutes and never paid before priority.c held its price.
// THE LAND THEY STAND ON, a planetfall start (AoC, map_layout=planets, 4 AIs, 20 citizens, 12 minutes, seeds 1-3):
// citizens ashore on another land than the one landed for 4 times, that land explored at once (13 of 13 out); citizens
// trained 62 (67 before) - the ones before settled 2 parties more, on places of level 3 by "nobody aboard" (5 trees,
// no food: they trained nobody). The planets offer few places: 0 of level 0-1 known to most AIs in 12 minutes.
// A POOR MAP and NO ROOM (planetfall as above, 15 minutes, seeds 1-5, 20 AIs): settled 16 (12 before), citizens trained
// 258 (186); Small Islands large (start_sea.eeai, seeds 1-3, 9 AIs) the same games to the tick. Of the 4 never settled
// 3 lost their citizens by another's town on the lands they explored (17 of 18 killed beside its buildings - by its
// citizens as militia, aimod-31: a Town Center has no attack, and a "# death" line names the killer's nearest unit that
// is no citizen). With OUT OF REACH (the same 5 seeds against ba52d181): citizens killed in the first 15 minutes 3
// (46; beside a building 1, 18), settled 17 of 20 in both, citizens trained 274 (267), population at minute 12 632
// (595); the 3 never settled kept their 20 - 21 (4 - 19).
// ON FOOT (2026-12-06, 15 minutes, against build.c's first Town Center by the nearest mine): Age of AI archipelago
// nomads (20 citizens, 3 AIs, seeds 1-5) - a Town Center by 15 of 15 AIs, 0.1 - 1.8 minutes (8 of 15; 7 never laid
// one, their citizens idle), citizens trained 246 (163), the Tool Age by 15 (9); one continent (4 AIs) - the first
// Town Center at 0.8 minutes on average (0.4), 18 of 20 on places of level 0, citizens trained 359 (349), population
// at minute 12 426 (435). Every place "taken" by the others' citizens alone before (by_sea): one continent's AIs
// settled at levels 2 - 3 after 2 - 3 minutes, or never. A town lost (Continental, start_nomad.eeai: the Capitols
// removed at 6 s; 3 AIs, seeds 1-3): settled on a place of level 0 by 9 of 9 in 0.4 - 0.9 minutes, the Town Center
// 0.5 - 1.1, citizens trained 253 (245; one of 9 with no Town Center for 3.2 minutes, one laid 12 running). The sea
// start (donut off the coast, planetfall, seeds 1-2) the same; a Capitol start never begins one.
#define FOUND_EVERY 3000
#define FOUND_QUICK 500         // a look early, this long after the last at least, when one is due (found_due)
#define FOUND_START_T 100
#define FOUND_START_ALL 30000   // THE START asked every FOUND_START_T this long into the game, then every FOUND_RETRY_T
#define FOUND_RETRY_T 2000
#define FOUND_AGAIN_T 120000    // a founding ended without a town: the next this long after at least
#define FOUND_GOAL_T 90000
#define FOUND_RAY 40
#define FOUND_HEADINGS 16
#define FOUND_REISSUE 20000
#define FOUND_UNLOAD_T 60000
#define FOUND_TRIP_T 60000      // and FOUND_TRIP_TILE a tile from the transport to the shore
#define FOUND_TRIP_TILE 2500
#define FOUND_CLOSE 8
#define FOUND_STUCK_T 45000    // FOUNDP_LAND's transport no nearer the shore this long: that shore given up
#define FOUND_LOAD_T 120000
#define FOUND_SHIPS XP_OTHERS   // the parties: a transport each (its goal at sea noted in explore.c's g_xp_other)
#define FOUND_CREW 32           // the citizens of a party exploring a land at once (a transport of 20: 4 stood by at 16)
#define FOUND_ASHORE_R 12       // THE LAND THEY STAND ON: its citizens this near the transport
#define FOUND_LOOK_MIN 5000     // ashore this long at least before a land counts as explored (the sight of those just off)
#define FOUND_LOOK_MAX 900000   // a land looked at this long: done (an explorer that never runs out of goals)
#define FOUND_EDGES 16384       // the lands' edge tiles known at once
#define FOUND_GBAD 64           // edge tiles given up as goals
#define FOUND_APART 24          // the parties' goals at sea: a heading ending this near another's counts less
#define FOUND_GATHER_T 300000   // the other parties brought to the place settled on: this long at most
#define FOUND_TOWNS 8           // A TOWN OF ITS OWN: the towns its parties founded, known at once
#define FOUND_TOWN_MIN 8        // ... a party with this many citizens at least
#define FOUND_TOWN_KEEP 25      // ... while every town has this many of its citizens besides (100 aboard: 3 towns; 30: one)
#define FOUND_TOWN_APART 40     // ... this far from every town of its
#define FOUND_TOWN_T 180000     // ... sought this long after the first was settled on, then the party gathers
#define FOUND_TOWN_LIFE 600000  // ... its Town Center laid (build.c) this long after at most
#define FOUND_LANDS 256
#define FOUND_SHORE_R 24        // the shore found for a place: this far from its spot at most
#define FOUND_LEVEL_T 300000
#define FOUND_TREES 20
#define FOUND_FOOD 6
#define FOUND_TREES_L2 6
#define FOUND_TREES_MIN 4
#define FOUND_ANY 3   // every level
#define FOUND_BUSH 3
#define FOUND_BAD 64            // (16 were full on a planetfall map by minute 16, each one more put into the first: THE OTHER LAND's shore lost again at once)
#define FOUND_NOROOM 6          // NO ROOM: build.c's looks for the first Town Center that found no spot for it, then the place given up
#define FOUND_NOROOMS 8
#define FOUND_BAD_R 16          // a shore not landed on: none within this landed on again
#define FOUND_SPOT_R 4          // a shore that put the citizens off on another land (a gathering party's: one with no water to unload from): none within this landed on again for its land
#define FOUND_DRY_TRIES 6       // NO WATER TO UNLOAD FROM: shores tried at one look
enum { FOUND_GU_SHORE, FOUND_GU_EXPLORED, FOUND_GU_TAKEN, FOUND_GU_SPOT };   // found_give_up's kinds (bad[].whole)
enum { FOUND_NONE, FOUND_SEEK, FOUND_SETTLED };   // the AI's
enum { FOUNDP_NONE, FOUNDP_SAIL, FOUNDP_LAND, FOUNDP_LOOK, FOUNDP_BOARD, FOUNDP_GATHER, FOUNDP_DONE };   // a party's
// ground: its land's tiles explored
struct found_cell { unsigned land; uint16_t trees; uint8_t food, stone, gold, iron, mine_res, taken, ground; ivec2 at, mine, bush; };
struct found_place { unsigned land; int trees, food, stone, gold, iron, cell, taken, ground; ivec2 spot; };
struct found_party {
    uint8_t phase, look_first, own;   // look_first: FOUNDP_LAND lands to look at the land (else to settle); own: on for A TOWN OF ITS OWN
    uint32_t since, reissue, goal_t, close_t, trip, log_t, near_t;   // close_t: FOUNDP_LAND's transport by the shore since; trip: its time to get there; near_t: since it came nearest
    ee_unit *ship; int ship_id;
    ivec2 goal, shore, spot;
    unsigned land; int heading, sweep, idle, closest;   // closest: FOUNDP_LAND's nearest to the shore so far (tiles); sweep: the goal a sweep's (else explore.c's); idle: FOUNDP_LOOK's looks running with nobody exploring
    struct { ee_unit *u; int id; ivec2 g; uint32_t t; } sc[FOUND_CREW];
    unsigned lands, boards, goals, fled, dry;   // fled: OUT OF REACH, looks a scout turned back; dry: NO WATER TO UNLOAD FROM, spots given up
};
internal struct found_st {
    uint8_t phase, due;   // due: a party's phase changed at the last look (found_due)
    uint32_t t, t0, start, since, log_t, sail_log_t, ended;   // t0: THE START's last check; ended: the last founding over without a town
    ivec2 spot; unsigned land; int level, settler;      // settler: the party that settled (-1 none)
    int np; struct found_party pa[FOUND_SHIPS];
    int nbad, bad_next; struct { unsigned land; ivec2 at; int whole; } bad[FOUND_BAD];   // given up (whole: FOUND_GU_): a shore not landed on, a land explored, a land taken, a spot that put them off on another; bad_next: the oldest, once full
    int nexplored;   // lands explored to their ends with no place at the level open then (found_level)
    int noroom, nnoroom; ivec2 noroom_at[FOUND_NOROOMS];   // NO ROOM: build.c's looks without a spot since settling; the places given up so
    int ngbad; struct { ivec2 g; uint32_t t; } gbad[FOUND_GBAD];             // edge tiles given up as goals
    int nopen; unsigned open[FOUND_LANDS];   // the lands with an edge (found_scan): more of them to see
    struct found_cell *cell; int n, size; ee_map *map;
} g_found[PLAYER_SLOTS];
internal struct { ivec2 spot; uint32_t t; } g_found_town[PLAYER_SLOTS][FOUND_TOWNS];   // A TOWN OF ITS OWN: the places, when (kept past the sea start: build.c)
internal int g_found_ntown[PLAYER_SLOTS];
internal player_set g_found_load;   // A LOADED GAME: the players whose parties' units are still to be found again (founding_loaded)
// a place this near one of its towns (the first's spot, a party's own): no town of its own there
internal int found_near_town(const struct found_st *s, ivec2 p) {
    unsigned idx = pslot((int)(s - g_found));
    if (s->phase == FOUND_SETTLED && ivec2_dist2(p, s->spot) < FOUND_TOWN_APART * FOUND_TOWN_APART) return 1;
    for (int k = 0; k < g_found_ntown[idx]; k++) if (ivec2_dist2(p, g_found_town[idx][k].spot) < FOUND_TOWN_APART * FOUND_TOWN_APART) return 1;
    return 0;
}
internal struct found_place *g_found_pl;   // the places of the AI whose cells were counted last (found_scan: each look before its picks)
internal int g_found_npl;
// THE OTHERS AT A PLACE (the player 2026-12-06, after planetfall tests: three AIs settled one place at once and fought
// it out, 4 of 20 resigned by minute 6 - 12): what found_scan saw of the other players - their buildings on tiles it has
// explored (the cells' taken flag before alone: the Town Center goes up to BD_SEA_R from the spot, in another cell
// than the spot's) and their citizens it sees now (two parties landing together have no building yet). A place is
// taken with a building within FOUND_TAKEN_R of its spot, or FOUND_TAKEN_CITS citizens of one player there - a scout
// passing is no settler; an AI settled already yields to buildings only (two settled on one place left it both).
#define FOUND_TAKEN_R (BD_SEA_R + 4)
#define FOUND_TAKEN_CITS 3
#define FOUND_OTHERS 1024
internal struct { ivec2 at; uint8_t owner, building; } g_found_other[FOUND_OTHERS];
internal int g_found_nother;
internal int found_others_at(ivec2 spot, int citizens) {
    int cits[PLAYER_SLOTS] = { 0 };
    for (int i = 0; i < g_found_nother; i++) {
        if (ivec2_dist2(g_found_other[i].at, spot) > FOUND_TAKEN_R * FOUND_TAKEN_R) continue;
        if (g_found_other[i].building) return 1;
        if (citizens && ++cits[pslot(g_found_other[i].owner)] >= FOUND_TAKEN_CITS) return 1;
    }
    return 0;
}
// AN ALLY'S PLACE (the player 2026-12-13: "when having multiple allied ais with a explorer start, they all share
// vision, and as such all get pulled in (over the whole map) by the first resource patch that is found. they shoudl
// try to find their own, not comperte all for the first found food"): allies see what each other's explorers see, and
// each AI's search took the nearest place of the strictest level it knew - the first one anybody found, for all of
// them, across the continent. Now a place on a land where an allied AI still seeking has a party ashore (its anchor:
// the citizen nearest its citizens' middle on foot, the shore it landed at by sea) is that ally's when its party is
// nearer the place than every party of this AI's ashore there - each looks round its own start first -, the place
// an allied AI has settled on (its spot, FOUND_TAKEN_R round it) is its before its Town Center stands, and so is
// every place with an ally's Town Center, Capitol or Settlement within FOUND_TAKEN_R, explored or not (an ally tells
// where its town is: with the building rule's explored tile alone the first test's allies laid 4 Town Centers within
// 6 tiles of each other, one after the other once the first's founding was over). Bit 4 of a place's taken: the
// picks pass it over; found_settled (bit 1 alone: a building it has seen) never gives a settled place up for it.
#define FOUND_ALLY_TOWNS 64
internal void found_allies(ee_player *pl, unsigned idx, const struct found_st *s, int nc) {
    for (unsigned j = 1; j < PLAYER_SLOTS; j++) {
        const struct found_st *o = &g_found[j];
        ee_player *po = j != idx ? game_player((int)j) : NULL;
        if (!po || !is_ally(pl, po) || !is_ally(po, pl)) continue;
        ivec2 towns[FOUND_ALLY_TOWNS];
        int nt = 0;
        FOR_PLAYER_UNITS(u, po) {
            int t = unit_type_id(u);
            if ((t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || t == UT(B_SETTLEMENT)) && unit_alive(u) && nt < FOUND_ALLY_TOWNS) towns[nt++] = unit_get_tile(u);
        }
        int founding = o->phase == FOUND_SEEK || o->phase == FOUND_SETTLED;
        if (!nt && !founding) continue;
        for (int k = 0; k < nc; k++) {
            struct found_place *p = &g_found_pl[k];
            if (!p->land || (p->taken & 4)) continue;
            int by_town = 0;
            for (int m = 0; m < nt && !by_town; m++) by_town = ivec2_dist2(p->spot, towns[m]) <= FOUND_TAKEN_R * FOUND_TAKEN_R;
            if (by_town) { p->taken |= 4; continue; }
            if (!founding) continue;
            if (o->phase == FOUND_SETTLED) {
                if (ivec2_dist2(p->spot, o->spot) <= FOUND_TAKEN_R * FOUND_TAKEN_R) p->taken |= 4;
                continue;
            }
            int da = -1, dm = -1;
            for (int m = 0; m < o->np; m++) {
                const struct found_party *a = &o->pa[m];
                if (a->phase < FOUNDP_LAND || a->phase > FOUNDP_BOARD || a->land != p->land || a->shore.x < 0) continue;
                int d = ivec2_dist2(a->shore, p->spot);
                if (da < 0 || d < da) da = d;
            }
            if (da < 0) continue;
            for (int m = 0; m < s->np; m++) {
                const struct found_party *a = &s->pa[m];
                if (a->phase < FOUNDP_LAND || a->phase > FOUNDP_BOARD || a->land != p->land || a->shore.x < 0) continue;
                int d = ivec2_dist2(a->shore, p->spot);
                if (dm < 0 || d < dm) dm = d;
            }
            if (dm < 0 || da < dm) p->taken |= 4;
        }
    }
}
internal struct { ivec2 at; unsigned land; } g_found_edge[FOUND_EDGES];   // the edges of the lands (found_scan: the same AI's)
internal int g_found_nedge;

internal PRINTF_LIKE(3, 4) void found_say(unsigned idx, uint32_t now, const char *fmt, ...) {
    if (!g_log) return;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    os_lock_enter(&g_lock);
    fprintf(g_log, "# founding: P%u at %.1f min: %s\n", idx, now / 60000.0, buf);
    os_lock_leave(&g_lock);
}
// party k in the log: "ship 2" (it set out aboard a transport), "on foot 3" (on its land from the start)
internal const char *found_who(const struct found_st *s, int k) {
    static char buf[4][24];
    static int next;
    char *b = buf[next++ & 3];
    snprintf(b, sizeof buf[0], "%s %d", k >= 0 && k < s->np && s->pa[k].ship_id ? "ship" : "on foot", k + 1);
    return b;
}
// the land at x, y: its own, else of a tile beside it (a tree's or a mine's tile can't be walked)
internal unsigned found_land_at(int x, int y, int r) {
    unsigned l = area_id(iv2(x, y), 2);
    for (int d = 1; d <= r && !l; d++)
        for (int dy = -d; dy <= d && !l; dy++)
            for (int dx = -d; dx <= d && !l; dx++) if (dx == -d || dx == d || dy == -d || dy == d) l = area_id(iv2(x + dx, y + dy), 2);
    return l;
}
internal void found_place_of(const struct found_st *s, int k, struct found_place *p);
// THE LAND AS SEEN: the cells anew, the places round them and the lands' edges
internal int found_scan(struct found_st *s, ee_player *pl, unsigned idx) {
    ee_map *map = game_map();
    ee_tile **tiles = map_tile_table();
    int size = map ? (int)map_get_size(map) : 0;
    if (!tiles || size < XP_CELL) return 0;
    if (map != s->map || size != s->size || !s->cell) {
        free(s->cell);
        s->n = (size + XP_CELL - 1) / XP_CELL; s->size = size; s->map = map;
        s->cell = malloc((size_t)s->n * (size_t)s->n * sizeof *s->cell);
        if (!s->cell) { s->map = NULL; return 0; }
    }
    memset(s->cell, 0, (size_t)s->n * (size_t)s->n * sizeof *s->cell);
    g_found_nedge = 0; s->nopen = 0;
    for (int y = 0; y < size; y++)   // the lands first: a tree is counted for the cell's land alone
        for (int x = 0; x < size; x++) {
            ee_tile *t = tiles[y * size + x];
            if (!t || !xp_known(t, idx)) continue;
            struct found_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
            ivec2 q = iv2(x, y);
            unsigned l = area_id(q, 2);
            if (!c->land && l && !area_id(q, 1)) { c->land = l; c->at = q; }
            if (!xp_edge(tiles, size, idx, x, y)) continue;   // THE EDGES: a land's ground or its tree beside the dark
            if (!l && !area_id(q, 1) && wk_tile_site(map, size, x, y, 3)) l = found_land_at(x, y, 1);
            if (!l) continue;
            if (g_found_nedge < FOUND_EDGES) { g_found_edge[g_found_nedge].at = q; g_found_edge[g_found_nedge].land = l; g_found_nedge++; }
            int j = s->nopen - 1;   // (a land's edges come in runs: the last one first)
            while (j >= 0 && s->open[j] != l) j--;
            if (j < 0 && s->nopen < FOUND_LANDS) s->open[s->nopen++] = l;
        }
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            struct found_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
            ee_tile *t = tiles[y * size + x];
            if (!c->land || !t || !xp_known(t, idx)) continue;
            if (!wk_tile_site(map, size, x, y, 3)) { if (area_id(iv2(x, y), 2) == c->land) c->ground += c->ground < 255; }
            else if (wk_tree_on(x, y, c->land) && c->trees < 0xFFFF) c->trees++;
        }
    for (int k = 0; k < g_ter.nsite; k++) {
        int r = g_ter.site[k].res, x = g_ter.site[k].x, y = g_ter.site[k].y;
        if (r != 2 && (r < 4 || r > 6)) continue;
        struct found_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
        ee_tile *t = x < size && y < size ? tiles[y * size + x] : NULL;
        if (!c->land || !t || !xp_known(t, idx)) continue;
        ee_unit *o = wk_tile_site(map, size, x, y, r);
        if (r == 2 && !o && area_id(iv2(x, y), 1)) { if (c->food < 250) c->food++; continue; }   // a fish (wk_tile_site takes bushes alone)
        if (!o || found_land_at(x, y, 3) != c->land) continue;
        if (r == 2) { if (c->food < 250 - FOUND_BUSH) c->food += FOUND_BUSH; if (!c->bush.x && !c->bush.y) c->bush = iv2(x, y); continue; }
        if (r == 4 && c->stone < 250) c->stone++;
        if (r == 5 && c->gold < 250) c->gold++;
        if (r == 6 && c->iron < 250) c->iron++;
        int rank = r == 5 ? 3 : r == 4 ? 2 : 1;   // the gold first, then the stone
        if (rank > c->mine_res) { c->mine_res = (uint8_t)rank; c->mine = iv2(x, y); }
    }
    g_found_nother = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // the animals: they walk, no site; another's buildings
        ee_unit *u = it.u;
        if (unit_owner_index(u) > 0 && unit_get_owner(u) != pl && class_is_building(unit_type_get_class_id(it.td))) {   // its tile explored
            int x = unit_get_x(u), y = unit_get_y(u);   // (explored_by said no of a Town Center beside which one settled: start_sea.eeai seed 1)
            if (x >= 0 && y >= 0 && x < size && y < size && tiles[y * size + x] && xp_known(tiles[y * size + x], idx)) {
                s->cell[y / XP_CELL * s->n + x / XP_CELL].taken = 1;
                if (g_found_nother < FOUND_OTHERS) { g_found_other[g_found_nother].at = iv2(x, y); g_found_other[g_found_nother].owner = (uint8_t)unit_owner_index(u); g_found_other[g_found_nother++].building = 1; }
            }
            continue;
        }
        if (unit_owner_index(u) > 0 && unit_get_owner(u) != pl && is_citizen_type(unit_type_get_id(it.td)) && unit_on_map(u) && seen_by(u, pl)) {   // THE OTHERS AT A PLACE
            if (g_found_nother < FOUND_OTHERS) { g_found_other[g_found_nother].at = unit_get_tile(u); g_found_other[g_found_nother].owner = (uint8_t)unit_owner_index(u); g_found_other[g_found_nother++].building = 0; }
            continue;
        }
        if (unit_type_get_resource_type(it.td) != 2 || !unit_moves(u) || unit_get_amount(u) <= 0 || food_fierce(unit_type_get_id(it.td)) ||
            !unit_on_map(u) || !explored_by(u, pl)) continue;
        int x = unit_get_x(u), y = unit_get_y(u);
        if (x < 0 || y < 0 || x >= size || y >= size) continue;
        struct found_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
        if (c->land && area_id(iv2(x, y), 2) == c->land && c->food < 250) c->food++;
    }
    int nc = s->n * s->n;
    if (nc > g_found_npl) {
        struct found_place *np = realloc(g_found_pl, (size_t)nc * sizeof *np);
        if (!np) return 0;
        g_found_pl = np; g_found_npl = nc;
    }
    // THE OTHERS AT A PLACE (2: their citizens alone - only with a party of its at sea: parties landing together. ON
    // FOOT a nomad start's citizens stand all over each other's land, every place "taken": one continent, 4 AIs, an AI
    // with no place at any level after 2.3 minutes)
    int by_sea = 0;
    for (int k = 0; k < s->np; k++) by_sea |= s->pa[k].ship_id != 0;
    for (int k = 0; k < nc; k++) {
        found_place_of(s, k, &g_found_pl[k]);
        if (g_found_pl[k].land) g_found_pl[k].taken |= found_others_at(g_found_pl[k].spot, 0) ? 1 : by_sea && found_others_at(g_found_pl[k].spot, 1) ? 2 : 0;
    }
    found_allies(pl, idx, s, nc);   // AN ALLY'S PLACE
    return 1;
}
// the place round cell k: it and the 8 round it of its land
internal void found_place_of(const struct found_st *s, int k, struct found_place *p) {
    memset(p, 0, sizeof *p);
    const struct found_cell *c0 = &s->cell[k];
    p->land = c0->land; p->cell = k;
    int cx = k % s->n, cy = k / s->n, mine = c0->mine_res, bush = c0->bush.x || c0->bush.y;
    p->spot = bush ? c0->bush : mine ? c0->mine : c0->at;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int x = cx + dx, y = cy + dy;
            if (x < 0 || y < 0 || x >= s->n || y >= s->n) continue;
            const struct found_cell *c = &s->cell[y * s->n + x];
            p->taken |= c->taken;
            if (c->land != p->land) continue;
            p->trees += c->trees; p->food += c->food; p->ground += c->ground; p->stone += c->stone; p->gold += c->gold; p->iron += c->iron;
            if (bush) continue;   // THE FOOD FIRST: a bush the spot, else the best mine
            if (c->bush.x || c->bush.y) { bush = 1; p->spot = c->bush; }
            else if (c->mine_res > mine) { mine = c->mine_res; p->spot = c->mine; }
        }
}
// the place's spot taken: the window of its own cell (another cell's place may name the same mine as its spot - one
// taken came back as "the one instead", start_boat.eeai seed 3)
internal int found_spot_taken(const struct found_st *s, ivec2 spot) {
    if (spot.x < 0 || spot.y < 0 || spot.x >= s->size || spot.y >= s->size) return 1;
    for (int k = 0; k < s->nnoroom; k++) if (ivec2_dist2(spot, s->noroom_at[k]) <= 4) return 2;   // NO ROOM (found_settled)
    return g_found_pl[spot.y / XP_CELL * s->n + spot.x / XP_CELL].taken;
}
// A SHORE to put citizens off at: a tile of `land` nearest p within r, no cliff, with room (ld_tile_free) and the sea
// `ocean` on a tile beside it (no cliff either). ex_shore's sea within 2 tiles took cliff tops - another land, the
// lowland's plateau: the transport, its unload goal kept, sailed off to the game's own spot 25 tiles away (2026-12-06,
// the donut's cliff coasts; 1 of 10 put off onto the plateau, 9 below it). A STRAIT: not one with another land
// FOUND_STRAIT tiles or nearer across the water - the transport stops in the strait and the game puts its citizens off
// on the nearer bank (the player's game 2026-12-07, planetfall: a shore of land 134 on a strait 1 - 2 tiles wide, its
// citizens put off on land 112 across it 72 times in 10 minutes). Not a spot that put them off on another land
// (found_spot_bad: s, NULL none) - the next nearest of that land instead. (Also past a shore not landed on: tried
// 2026-12-07, a shore 27 tiles off the place next, not landed on either, a minute lost - the place passed over instead.)
#define FOUND_STRAIT 3
internal int found_spot_bad(const struct found_st *s, unsigned land, ivec2 o);
internal int found_strait(unsigned land, ivec2 q) {
    for (int ay = -1; ay <= 1; ay++)
        for (int ax = -1; ax <= 1; ax++) {
            if (!ax && !ay) continue;
            for (int j = 1; j <= FOUND_STRAIT + 1; j++) {   // over the water from q: the first tile not of the sea
                ivec2 w = iv2(q.x + ax * j, q.y + ay * j);
                if (area_id(w, 1)) continue;
                unsigned l = area_id(w, 2);
                if (j > 1 && l && l != land) return 1;
                break;
            }
        }
    return 0;
}
internal int found_shore(const struct found_st *s, unsigned land, int ocean, ivec2 p, int r, ivec2 *o) {
    for (int d = 0; d <= r; d++)
        for (int dx = -d; dx <= d; dx++)
            for (int dy = -d; dy <= d; dy += (abs(dx) == d || !d ? 1 : 2 * d)) {
                ivec2 q = iv2(p.x + dx, p.y + dy);
                if (area_id(q, 2) != land || area_id(q, 1)) continue;
                ee_tile *t = map_tile_at(q.x, q.y);
                if (!t || tile_is_cliff(t)) continue;
                int wet = 0;
                for (int ay = -1; ay <= 1 && !wet; ay++)
                    for (int ax = -1; ax <= 1 && !wet; ax++) {
                        ee_tile *w = (ax || ay) ? map_tile_at(q.x + ax, q.y + ay) : NULL;
                        wet = w && !tile_is_cliff(w) && (int)area_id(iv2(q.x + ax, q.y + ay), 1) == ocean;
                    }
                if (!wet || !ld_tile_free(q) || found_strait(land, q) || (s && found_spot_bad(s, land, q))) continue;
                *o = q;
                return 1;
            }
    return 0;
}
internal int found_viable(const struct found_place *p, int level) {
    if (p->taken) return 0;
    if (level <= 0) return p->trees >= FOUND_TREES && p->food >= FOUND_FOOD;
    if (level == 1) return p->trees >= FOUND_TREES / 2 && p->food >= FOUND_FOOD / 2;
    if (level == 2) return p->trees >= FOUND_TREES_L2 && p->food > 0;
    return p->trees >= FOUND_TREES_MIN;
}
// THE LAND IT HAS (ON FOOT, no transport to board): no place of any level on it - the place of that land with the most
// food, then wood, then mines (not taken, no room found there). A founding that ended there left it to build.c's first
// Town Center by a mine (archipelago nomads: an island with no cell of 4 trees, no mine - no town in 15 minutes, its
// 15 citizens idle; another explored again every FOUND_AGAIN_T with every building held). 1 and *out
internal int found_best_any(const struct found_st *s, unsigned land, struct found_place *out) {
    int best = -1, bs = 0;
    for (int c = 0; c < s->n * s->n && c < g_found_npl; c++) {
        const struct found_place *p = &g_found_pl[c];
        if (!p->land || p->land != land || found_spot_taken(s, p->spot)) continue;
        int score = p->food * 64 + p->trees * 4 + (p->gold + p->stone + p->iron > 0 ? 32 : 0) + (p->ground > 8 ? 8 : p->ground);
        if (best < 0 || score > bs) { best = c; bs = score; }
    }
    if (best < 0) return 0;
    *out = g_found_pl[best];
    return 1;
}
// a given-up entry's reach round its point: a shore not landed on FOUND_BAD_R, a shore that put them off on another land
// FOUND_SPOT_R (THE OTHER LAND: the next tile of that land's shore may do), else the whole land (0)
internal int found_bad_r(int whole) { return whole == FOUND_GU_SHORE ? FOUND_BAD_R : whole == FOUND_GU_SPOT ? FOUND_SPOT_R : 0; }
internal int found_bad(const struct found_st *s, unsigned land, ivec2 p) {   // p on land: the land given up, or a shore by p (not a spot: its land is reached by another)
    for (int k = 0; k < s->nbad; k++)
        if (s->bad[k].land == land && s->bad[k].whole != FOUND_GU_SPOT && (s->bad[k].whole || ivec2_dist2(s->bad[k].at, p) <= FOUND_BAD_R * FOUND_BAD_R)) return 1;
    return 0;
}
// a shore o on land given up: one not landed on by it, one that put them off on another, or the land taken - not a land
// explored (its places live once a level opens: A POOR MAP in found_level)
internal int found_shore_bad(const struct found_st *s, unsigned land, ivec2 o) {
    for (int k = 0; k < s->nbad; k++) {
        int r = found_bad_r(s->bad[k].whole);
        if (s->bad[k].land == land && (s->bad[k].whole == FOUND_GU_TAKEN || (r && ivec2_dist2(s->bad[k].at, o) <= r * r))) return 1;
    }
    return 0;
}
internal int found_spot_bad(const struct found_st *s, unsigned land, ivec2 o) {   // THE OTHER LAND: o by a spot given up for land
    for (int k = 0; k < s->nbad; k++)
        if (s->bad[k].land == land && s->bad[k].whole == FOUND_GU_SPOT && ivec2_dist2(s->bad[k].at, o) <= FOUND_SPOT_R * FOUND_SPOT_R) return 1;
    return 0;
}
internal int found_open(const struct found_st *s, unsigned land) {
    for (int k = 0; k < s->nopen; k++) if (s->open[k] == land) return 1;
    return 0;
}
// another party than k lands on the land, looks at it or boards there
internal int found_busy(const struct found_st *s, unsigned land, int k) {
    for (int m = 0; m < s->np; m++)
        if (m != k && s->pa[m].land == land && s->pa[m].phase >= FOUNDP_LAND && s->pa[m].phase <= FOUNDP_BOARD) return 1;
    return 0;
}
// the parties out (sailing, landing, looking, boarding, gathering) but k
internal int found_active(const struct found_st *s, int k) {
    int n = 0;
    for (int m = 0; m < s->np; m++) n += m != k && s->pa[m].phase >= FOUNDP_SAIL && s->pa[m].phase <= FOUNDP_GATHER;
    return n;
}
// worth landing on to look at: a land with more of it in the dark, not given up (one explored to its ends is known: it
// lives at a level or not - the 3 tiles of a rock seen whole from the sea not landed on)
internal int found_lookable(const struct found_st *s, const struct found_place *p) {
    return !p->taken && !found_bad(s, p->land, p->spot) && found_open(s, p->land);
}
// a place: of the strictest level up to `level` with one (*lv), the nearest to `from`; only on `land` (0: any) within
// rmax of `around` (0: anywhere); with a shore on the sea `ocean` (0: none asked - *shore not set); for party k (-1:
// none) on no land another party is busy with. look: else a land not given up worth looking at (found_lookable; *lv -1).
// 1 found
internal int found_ways(ivec2 at, int ocean);
internal int found_way_to(ivec2 p);
internal int found_pick(struct found_st *s, ivec2 from, int level, unsigned land, ivec2 around, int rmax, int ocean, int look, int k,
                      struct found_place *out, ivec2 *shore, int *lv) {
    static uint8_t tried[65536];
    int nc = s->n * s->n;
    if (!s->cell || nc > 65536 || nc > g_found_npl) return 0;
    int ways = ocean && found_ways(from, ocean);   // THE WAY BY SEA: the nearest by the way there (by sea, then over its land)
    for (int l = 0; l <= level + (look ? 1 : 0); l++) {
        int as_look = l > level;
        memset(tried, 0, (size_t)nc);
        for (int round = 0; round < 24; round++) {   // the nearest first, a shore on the sea asked of it
            int best = -1, bd = 0;
            for (int c = 0; c < nc; c++) {
                const struct found_place *p = &g_found_pl[c];
                if (tried[c] || !p->land || (land && p->land != land)) continue;
                if ((as_look ? !found_lookable(s, p) : !found_viable(p, l)) || found_spot_taken(s, p->spot) || (k >= 0 && found_busy(s, p->land, k)) ||
                    (k >= 0 && s->pa[k].own && found_near_town(s, p->spot))) { tried[c] = 1; continue; }
                if (rmax > 0 && ivec2_dist2(p->spot, around) > rmax * rmax) { tried[c] = 1; continue; }
                int d = ways ? found_way_to(p->spot) : ivec2_dist2(p->spot, from);
                if (best < 0 || d < bd) { best = c; bd = d; }
            }
            if (best < 0) break;
            tried[best] = 1;
            struct found_place bp = g_found_pl[best];
            ivec2 o;
            if (ocean && !found_shore(s, bp.land, ocean, bp.spot, FOUND_SHORE_R, &o)) continue;
            if (ocean && found_shore_bad(s, bp.land, o)) continue;   // (its shore given up: a place 24 tiles inland from it had the same one again for 12 minutes, 2026-12-06)
            if (ocean) *shore = o;
            *out = bp; *lv = as_look ? -1 : l;
            return 1;
        }
    }
    return 0;
}
// A POOR MAP (the player 2026-12-06: "not having an overabundance of food is something the ai must be able to deal
// with"): a level opens with each land explored to its ends with no place, not only with the time at sea - on the
// planets of a planetfall start 9 of 24 AIs knew no place of level 0 - 2 after 12 minutes at sea and never settled,
// level 3 waiting for a sea explored that space never is
internal int found_level(const struct found_st *s, uint32_t now) {
    int l = (int)((now - s->start) / FOUND_LEVEL_T);
    if (l > 2) l = 2;
    if (s->nexplored > l) l = s->nexplored < FOUND_ANY ? s->nexplored : FOUND_ANY;
    return l > s->level ? l : s->level;   // s->level: FOUND_ANY once the sea is explored
}
// an edge tile given up as a goal (not reached, or still an edge when reached): avoided for XP_FORGET
internal void found_gbad(struct found_st *s, ivec2 g, uint32_t now) {
    int b = -1;
    for (int j = 0; j < s->ngbad && b < 0; j++) if (now - s->gbad[j].t >= XP_FORGET) b = j;
    if (b < 0) b = s->ngbad < FOUND_GBAD ? s->ngbad++ : (int)(now / FOUND_EVERY % FOUND_GBAD);
    s->gbad[b].g = g; s->gbad[b].t = now ? now : 1;
}
internal int found_gbad_near(const struct found_st *s, ivec2 q, uint32_t now) {
    for (int j = 0; j < s->ngbad; j++) if (now - s->gbad[j].t < XP_FORGET && ivec2_dist2(q, s->gbad[j].g) <= 4) return 1;
    return 0;
}
// OUT OF REACH (2026-12-06 planetfall: 17 of 18 citizens of an AI that never settled killed beside another's town on
// the lands its scouts explored - its citizens as militia, its towers; the goals out of their reach but not the ways
// there): the way p - q in the reach of an enemy defence it has seen (work.c wk_danger), or FOUND_ARMED_R of another's
// building it has explored - a town's citizens turn on a scout there (a Town Center has no attack: aimod-31, the
// killers of builders 1 - 5 tiles from one were its citizens), a tower going up shoots once finished, wk_danger knows
// it from then; every second tile looked at from the first step on
#define FOUND_ARMED_R 10
internal int found_armed(unsigned idx, ivec2 q) {
    if (wk_danger(idx, q)) return 1;
    for (int i = 0; i < g_found_nother; i++)
        if (g_found_other[i].building && ivec2_dist2(g_found_other[i].at, q) <= FOUND_ARMED_R * FOUND_ARMED_R) return 1;
    return 0;
}
internal int found_way_danger(unsigned idx, ivec2 p, ivec2 q) {
    int dx = q.x - p.x, dy = q.y - p.y, d = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    for (int i = 1; i < d; i += 2)
        if (found_armed(idx, iv2(p.x + dx * i / d, p.y + dy * i / d))) return 1;
    return found_armed(idx, q);
}
// A SCOUT'S GOAL: the edge of `land` nearest p, none within XP_SPREAD of another scout's goal - else within half that,
// else any (nobody idle while an edge is left); not given up, not in danger on the way (OUT OF REACH). Scout j of
// party k asks. 1 and *out
internal const int k_found_spread[3] = { XP_SPREAD, XP_SPREAD / 2, 0 };
internal int found_edge_goal(const struct found_st *s, unsigned idx, unsigned land, ivec2 p, int k, int j, uint32_t now, ivec2 *out) {
    for (int r = 0; r < 3; r++) {
        int best = -1, bd = 0, sp = k_found_spread[r];
        for (int i = 0; i < g_found_nedge; i++) {
            if (g_found_edge[i].land != land) continue;
            ivec2 q = g_found_edge[i].at;
            int d = ivec2_dist2(q, p), close = 0;
            if (best >= 0 && d >= bd) continue;
            for (int m = 0; m < s->np && sp && !close; m++)
                for (int i2 = 0; i2 < FOUND_CREW && !close; i2++)
                    close = (m != k || i2 != j) && s->pa[m].sc[i2].u && s->pa[m].sc[i2].g.x >= 0 && ivec2_dist2(q, s->pa[m].sc[i2].g) < sp * sp;
            if (close || found_gbad_near(s, q, now) || found_way_danger(idx, p, q)) continue;
            best = i; bd = d;
        }
        if (best >= 0) { *out = g_found_edge[best].at; return 1; }
    }
    return 0;
}
internal int found_edges_of(unsigned land) {
    int n = 0;
    for (int i = 0; i < g_found_nedge; i++) n += g_found_edge[i].land == land;
    return n;
}
internal int found_alive(ee_unit *u, int id, ee_player *pl) { return unit_same(u, id) && unit_alive(u) && unit_get_owner(u) == pl; }
internal const char *const k_found_phase[] = { "-", "sailing", "landing", "exploring", "boarding", "gathering", "done" };
// what it knows, once a minute at sea: the places of each level (the cells' - neighbours count the same ground again),
// the lands it may land on to look at, the lands given up, the explored cells; each party
internal void found_census(struct found_st *s, unsigned idx, uint32_t now, ee_player *pl) {
    int lv[4] = { 0 }, looks = 0, known = 0, taken = 0;
    for (int k = 0; k < s->n * s->n; k++) {
        const struct found_place *p = &g_found_pl[k];
        if (!p->land) continue;
        known++; taken += p->taken;
        for (int l = 0; l < 4; l++) if (found_viable(p, l)) { lv[l]++; break; }
        looks += found_lookable(s, p);
    }
    char ships[600];
    int o = 0;
    ships[0] = 0;
    for (int k = 0; k < s->np && o < (int)sizeof ships - 80; k++) {
        const struct found_party *a = &s->pa[k];
        ivec2 at = a->ship && found_alive(a->ship, a->ship_id, pl) ? unit_get_tile(a->ship) : iv2(-1, -1);
        o += snprintf(ships + o, sizeof ships - (size_t)o, "%s %s %s at %d,%d (goal %d,%d, %u goals)", k ? "," : "", found_who(s, k), k_found_phase[a->phase], at.x, at.y,
                      a->phase == FOUNDP_SAIL ? a->goal.x : a->shore.x, a->phase == FOUNDP_SAIL ? a->goal.y : a->shore.y, a->goals);
    }
    found_say(idx, now, "seeking, level %d open: cells with land %d (%d taken), places of level 0 %d, 1 %d, 2 %d, 3 %d, to look at %d, lands and shores given up %d |%s",
            found_level(s, now), known, taken, lv[0], lv[1], lv[2], lv[3], looks, s->nbad, ships);
}
// THE SWEEP (see above) for party k: 1 and *out the goal
internal int found_sweep(struct found_st *s, int k, unsigned idx, ivec2 at, ivec2 *out) {
    ee_tile **tiles = map_tile_table();
    struct found_party *a = &s->pa[k];
    int size = s->size, best = -1, bscore = 0;
    if (!tiles || size <= 2) return 0;
    for (int h = 0; h < FOUND_HEADINGS; h++) {
        float an = (float)h * 6.2831853f / FOUND_HEADINGS, dx = sim_cosf(an), dy = sim_sinf(an);
        int dark = 0;
        ivec2 end = at;
        for (int d = 2; d <= FOUND_RAY; d += 2) {
            int x = at.x + (int)lroundf(dx * (float)d), y = at.y + (int)lroundf(dy * (float)d);
            if (x < 1 || y < 1 || x >= size - 1 || y >= size - 1) break;
            ee_tile *t = tiles[y * size + x];
            ivec2 q = iv2(x, y);
            if (!t || (!area_id(q, 1) && !area_id(q, 2))) break;   // the map's edge (its corners: nothing that can be walked or sailed)
            if (xp_known(t, idx)) { if (!area_id(q, 1)) break; }  // a land it knows
            else dark++;
            end = q;
        }
        int turn = abs(h - a->heading) % FOUND_HEADINGS;
        if (turn > FOUND_HEADINGS / 2) turn = FOUND_HEADINGS - turn;
        int score = dark * 8 - turn;
        for (int m = 0; m < s->np; m++)   // another party's way: the others' first
            if (m != k && s->pa[m].phase == FOUNDP_SAIL && s->pa[m].goal.x >= 0 && ivec2_dist2(end, s->pa[m].goal) < FOUND_APART * FOUND_APART) score -= 16 * FOUND_RAY;
        if (dark >= 3 && ivec2_dist2(end, at) >= 36 && (best < 0 || score > bscore)) { best = h; bscore = score; *out = end; }
    }
    if (best < 0) return 0;
    a->heading = best;
    return 1;
}
// THE WAY BY SEA (the player 2026-12-08: "maybe use actual pathfinding? you could use the territories for heap pathing
// to see how distant know bu unexplored lands are, or where still unexplored waters/space are"): the steps from a
// transport at `at` over its sea (space is a sea's), then onto a land beside it and on over that land, never back to
// sea - a search of the tiles, breadth first (8 ways a step), the last one kept for the same place, sea and look.
// A straight line from it crossed lands: the sweep's rays stopped at the first land it knew - a planetfall's transport
// (seed 4) explored the east 17 minutes, the west 30 tiles off its start never, the place found there by a transport
// the game had sent off that way by chance; passed over any land, the goals lay across the donut's ring, 40 tiles round
// by sea (citizens at minute 15 17.4 an AI, 20.8). The territories' ways (middle to middle) were tried first: on a
// large donut 12 water territories of some 1000 tiles each, the ways off by tens of tiles - a transport chose a land
// 37 tiles off over nearer ones (5 donut seeds: 7 AIs of 20 settled, 18 without).
#define FOUND_FAR 0x3FFFFFFF
#define FOUND_FAR_W 2           // THE DARK BY THE WAY: the dark round a cell this many cells each way
#define FOUND_WAY_D 24          // ... dark / (its way + this)
#define FOUND_WAY_MIN 12        // ... a cell this near by sea none (in sight, more or less)
internal uint16_t *g_found_way;   // per tile: its steps from the last found_ways, 0xFFFF none
internal int *g_found_wq, g_found_wn;
internal struct { ee_map *map; ivec2 at; int ocean; uint32_t t; } g_found_wkey;
internal int found_way_land(ivec2 q) { return area_id(q, 2) && !area_id(q, 1); }
internal int found_ways(ivec2 at, int ocean) {
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    uint32_t now = game_time();
    if (size <= 0 || !ocean || at.x < 0 || at.y < 0 || at.x >= size || at.y >= size) return 0;
    if (g_found_wn == size * size && g_found_wkey.map == map && g_found_wkey.t == now && g_found_wkey.ocean == ocean &&
        g_found_wkey.at.x == at.x && g_found_wkey.at.y == at.y) return 1;
    if (g_found_wn != size * size) {
        free(g_found_way); free(g_found_wq);
        g_found_way = malloc((size_t)size * size * sizeof *g_found_way);
        g_found_wq = malloc((size_t)size * size * sizeof *g_found_wq);
        g_found_wn = g_found_way && g_found_wq ? size * size : 0;
        if (!g_found_wn) return 0;
    }
    memset(g_found_way, 0xFF, (size_t)g_found_wn * sizeof *g_found_way);
    static const int dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    int head = 0, tail = 0, start = at.y * size + at.x;
    g_found_way[start] = 0; g_found_wq[tail++] = start;
    while (head < tail) {
        int i = g_found_wq[head++], x = i % size, y = i / size, wet = i == start || (int)area_id(iv2(x, y), 1) == ocean;
        if (g_found_way[i] >= 0xFFFE) continue;
        for (int d = 0; d < 8; d++) {
            int nx = x + dx[d], ny = y + dy[d], j = ny * size + nx;
            if (nx < 0 || ny < 0 || nx >= size || ny >= size || g_found_way[j] != 0xFFFF) continue;
            ivec2 q = iv2(nx, ny);
            if (!(wet && (int)area_id(q, 1) == ocean) && !found_way_land(q)) continue;   // its sea from the sea, a land from either
            g_found_way[j] = (uint16_t)(g_found_way[i] + 1);
            g_found_wq[tail++] = j;
        }
    }
    g_found_wkey.map = map; g_found_wkey.at = at; g_found_wkey.ocean = ocean; g_found_wkey.t = now;
    return 1;
}
// the steps to p by the last found_ways, FOUND_FAR none
internal int found_way_to(ivec2 p) {
    int size = g_found_wkey.map ? (int)map_get_size(g_found_wkey.map) : 0;
    if (p.x < 0 || p.y < 0 || p.x >= size || p.y >= size || size * size != g_found_wn) return FOUND_FAR;
    uint16_t w = g_found_way[p.y * size + p.x];
    return w == 0xFFFF ? FOUND_FAR : w;
}
// THE DARK BY THE WAY, for party k's transport at `at`: the cell of its sea with the most dark round it (FOUND_FAR_W
// cells each way, explore.c's counts) for the way there by sea, a cell by another party's goal a quarter; the goal its
// tile of that sea nearest its middle. explore.c's goals (the explored water beside the dark nearest it) took the
// dark's pockets one after the other, a few tiles each: the seed 4 transport above went from 81,56 to 111,56, 83,80,
// 93,38, 59,4, 61,61, 47,17, 57,64 and 48,79 in 8 minutes, a land beside it every time already known. 1 and *out
internal int found_far_way(struct found_st *s, int k, unsigned idx, ivec2 at, int ocean, ivec2 *out) {
    struct xp_st *e = &g_xp[pslot(idx)];
    int n = e->n, size = e->size, best = -1;
    float bscore = 0;
    if (!e->left || e->map != game_map() || !e->dark || n <= 0 || !found_ways(at, ocean) || size * size != g_found_wn) return 0;
    for (int c = 0; c < n * n; c++) {
        int cx = c % n, cy = c / n, mass = 0;
        for (int dy = -FOUND_FAR_W; dy <= FOUND_FAR_W; dy++)
            for (int dx = -FOUND_FAR_W; dx <= FOUND_FAR_W; dx++) {
                int x = cx + dx, y = cy + dy;
                if (x < 0 || y < 0 || x >= n || y >= n) continue;
                int left = e->left[y * n + x];
                mass += left > XP_CELL * XP_CELL ? XP_CELL * XP_CELL : left;   // (0xFFFF: not counted yet - all of it)
            }
        if (mass < XP_CELL * XP_CELL || (best >= 0 && (float)mass / (float)(FOUND_WAY_MIN + FOUND_WAY_D) <= bscore)) continue;
        ivec2 mid = iv2(cx * XP_CELL + XP_CELL / 2, cy * XP_CELL + XP_CELL / 2), g = iv2(-1, -1);
        int gd = 0, gw = 0;
        for (int y = cy * XP_CELL; y < cy * XP_CELL + XP_CELL && y < size; y++)   // its sea in the cell, nearest the middle
            for (int x = cx * XP_CELL; x < cx * XP_CELL + XP_CELL && x < size; x++) {
                int w = g_found_way[y * size + x];
                if (w == 0xFFFF || (int)area_id(iv2(x, y), 1) != ocean) continue;
                int d = ivec2_dist2(iv2(x, y), mid);
                if (g.x < 0 || d < gd) { g = iv2(x, y); gd = d; gw = w; }
            }
        if (g.x < 0 || gw < FOUND_WAY_MIN) continue;
        float score = (float)mass / (float)(gw + FOUND_WAY_D);
        for (int m = 0; m < s->np; m++)
            if (m != k && s->pa[m].phase == FOUNDP_SAIL && s->pa[m].goal.x >= 0 && ivec2_dist2(mid, s->pa[m].goal) < FOUND_APART * FOUND_APART) score *= 0.25f;
        if (best >= 0 && score <= bscore) continue;
        best = c; bscore = score; *out = g;
    }
    return best >= 0;
}
// THE PARTIES: its transports with citizens aboard (on the map, nothing else's: a landing's, the ferry's, a rescue's),
// then ON FOOT its citizens on each land, the most first (FOUND_SHIPS in all) - exploring that land from the start,
// its "shore" the citizen nearest the middle of them (the scouts' way back from an enemy's reach, the place nearest it
// first). A citizen on no land (made on its transport's tile at sea or in space, aboard at the first safe point) none
internal int found_find_parties(ee_player *pl, struct found_st *s, uint32_t now) {
    s->np = 0;
    struct { unsigned land; int n; long sx, sy; ivec2 at; int bd; } g[FOUND_SHIPS];
    int ng = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        int t = unit_type_get_id(it.td);
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u)) continue;
        if (is_transport(t)) {
            if (s->np >= FOUND_SHIPS || landing_has_unit(pl, u) || expand_ship(u) || ex_cargo_citizens(u) <= 0) continue;
            struct found_party *a = &s->pa[s->np++];
            memset(a, 0, sizeof *a);
            a->phase = FOUNDP_SAIL; a->since = now ? now : 1; a->ship = u; a->ship_id = unit_get_serial(u);
            a->goal = iv2(-1, -1); a->shore = iv2(-1, -1);
            continue;
        }
        if (!is_citizen_type(t)) continue;
        unsigned l = found_land_at(unit_get_x(u), unit_get_y(u), 1);
        if (!l) continue;
        int j = 0;
        while (j < ng && g[j].land != l) j++;
        if (j == ng) { if (ng == FOUND_SHIPS) continue; memset(&g[ng], 0, sizeof g[ng]); g[ng++].land = l; }
        g[j].n++; g[j].sx += unit_get_x(u); g[j].sy += unit_get_y(u);
    }
    for (int j = 0; j < ng; j++) { g[j].bd = -1; g[j].sx /= g[j].n; g[j].sy /= g[j].n; }
    for (struct grid_it it = grid_it_all(1); ng && grid_it_next(&it); ) {   // the citizen nearest the middle of each land's
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(it.td))) continue;
        unsigned l = found_land_at(unit_get_x(u), unit_get_y(u), 1);
        for (int j = 0; j < ng; j++) {
            if (g[j].land != l) continue;
            ivec2 p = unit_get_tile(u);
            int d = ivec2_dist2(p, iv2((int)g[j].sx, (int)g[j].sy));
            if (g[j].bd < 0 || d < g[j].bd) { g[j].bd = d; g[j].at = p; }
        }
    }
    while (s->np < FOUND_SHIPS) {
        int b = -1;
        for (int j = 0; j < ng; j++) if (g[j].n > 0 && (b < 0 || g[j].n > g[b].n)) b = j;
        if (b < 0) break;
        struct found_party *a = &s->pa[s->np++];
        memset(a, 0, sizeof *a);
        a->phase = FOUNDP_LOOK; a->since = now ? now : 1; a->land = g[b].land; a->shore = g[b].at; a->look_first = 1;
        a->goal = iv2(-1, -1); a->spot = iv2(-1, -1);
        for (int j = 0; j < FOUND_CREW; j++) a->sc[j].g = iv2(-1, -1);
        g[b].n = 0;
    }
    // THE TRANSPORT IT HAS: a party on foot takes an empty transport of its, the nearest by sea (THE WAY BY SEA) of
    // those that reach its land - boarded once its land is explored with no place. Without it a town lost, or a
    // game loaded before A LOADED GAME (its parties ashore), left its citizens on foot "with no transport" beside one:
    // the player's planetfall save (29 minutes, no town): 16 on a land with no place stayed there, 4 settled on a
    // place with no tree and no food, found no room for a Town Center, the founding over and begun again every 5
    // minutes
    for (int k = 0; k < s->np; k++) {
        struct found_party *a = &s->pa[k];
        if (a->ship) continue;
        ee_unit *best = NULL;
        int bw = FOUND_FAR;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !is_transport(unit_type_get_id(it.td))) continue;
            if (landing_has_unit(pl, u) || expand_ship(u) || ex_cargo(u) > 0) continue;
            int taken = 0;
            for (int m = 0; m < s->np && !taken; m++) taken = s->pa[m].ship == u;
            ivec2 at = unit_get_tile(u);
            int ocean = (int)area_id(at, 1);
            if (!ocean) ocean = (int)ocean_near(at, 2, NULL);
            if (taken || !found_ways(at, ocean)) continue;
            int w = found_way_to(a->shore);
            if (w < bw) { bw = w; best = u; }
        }
        if (best) { a->ship = best; a->ship_id = unit_get_serial(best); }
    }
    return s->np;
}
// the citizens of its on the land (0: any), on the map, into list (max)
internal int found_crew(ee_player *pl, unsigned land, ee_unit **list, int max) {
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && n < max; ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(it.td))) continue;
        if (land && found_land_at(unit_get_x(u), unit_get_y(u), 1) != land) continue;
        list[n++] = u;
    }
    return n;
}
// THE LAND THEY STAND ON (the player 2026-12-06, a space start: "p3 unloaded on a mountain side and locked itself, it can
// neither move nor tries it to pack it citezens again" - its unload at the first shore, given up as not done, went through
// as the transport set off for the next: 20 citizens on land 35, the party looking for them on land 54 found nobody and
// the sea start ended, the citizens with no order for good; a planet is many lands apart by its cliffs): the land with
// most of its citizens within FOUND_ASHORE_R of the transport at `at` (0: none)
internal unsigned found_ashore_land(ee_player *pl, ivec2 at) {
    unsigned land[8] = { 0 };
    int cnt[8] = { 0 }, nl = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(it.td))) continue;
        if (ivec2_dist2(unit_get_tile(u), at) > FOUND_ASHORE_R * FOUND_ASHORE_R) continue;
        unsigned l = found_land_at(unit_get_x(u), unit_get_y(u), 1);
        if (!l) continue;
        int j = 0;
        while (j < nl && land[j] != l) j++;
        if (j == nl) { if (nl == 8) continue; land[nl++] = l; }   // LIMIT: lands round one transport
        cnt[j]++;
    }
    int b = -1;
    for (int j = 0; j < nl; j++) if (b < 0 || cnt[j] > cnt[b]) b = j;
    return b < 0 ? 0 : land[b];
}
internal void found_free_crew(struct found_st *s, ee_player *pl, int k) {   // party k's claims on its crew ended (on its land)
    struct found_party *a = &s->pa[k];
    ee_unit *crew[64];
    int n = a->land ? found_crew(pl, a->land, crew, 64) : 0;
    for (int j = 0; j < n; j++) cl_end(crew[j], CLW_EXPLORE);
    for (int j = 0; j < FOUND_CREW; j++) { a->sc[j].u = NULL; a->sc[j].g = iv2(-1, -1); }
}
// party k done: its crew and its transport free
internal void found_done(ee_player *pl, unsigned idx, struct found_st *s, int k, uint32_t now, const char *why) {
    struct found_party *a = &s->pa[k];
    if (a->phase == FOUNDP_LOOK || a->phase == FOUNDP_BOARD) found_free_crew(s, pl, k);
    if (a->ship && found_alive(a->ship, a->ship_id, pl)) cl_end(a->ship, CLW_EXPLORE);
    g_xp_other[idx][k].who = 0;
    if (why) found_say(idx, now, "%s: done (%s): %u lands looked at, %u boardings, %u goals at sea", found_who(s, k), why, a->lands, a->boards, a->goals);
    a->phase = FOUNDP_DONE;
}
internal void found_end(ee_player *pl, unsigned idx, struct found_st *s, uint32_t now, const char *why) {
    unsigned lands = 0, boards = 0, goals = 0, fled = 0, dry = 0;
    for (int k = 0; k < s->np; k++) {
        lands += s->pa[k].lands; boards += s->pa[k].boards; goals += s->pa[k].goals; fled += s->pa[k].fled; dry += s->pa[k].dry;
        if (s->pa[k].phase != FOUNDP_DONE) found_done(pl, idx, s, k, now, NULL);
    }
    found_say(idx, now, "over (%s) after %.1f min, %d parties: %u lands looked at, %u boardings, %u goals at sea, %u scouts' looks out of an enemy's reach, %u spots with no water to unload from",
            why, (now - s->start) / 60000.0, s->np, lands, boards, goals, fled, dry);
    struct found_cell *cell = s->cell;
    int n = s->n, size = s->size;
    ee_map *map = s->map;
    memset(s, 0, sizeof *s);
    s->cell = cell; s->n = n; s->size = size; s->map = map;
    s->t = s->t0 = now ? now : 1;
    if (!towns_laid(pl, 1)) s->ended = s->t;   // (THE START: FOUND_AGAIN_T)
}
internal void found_gather(struct found_party *a, uint32_t now) {
    a->phase = FOUNDP_GATHER; a->since = now ? now : 1; a->reissue = 0; a->close_t = 0; a->shore = iv2(-1, -1);
}
// party k's citizens: aboard its transport, or ashore on its land while it explores it
internal int found_party_cits(ee_player *pl, const struct found_party *a) {
    ee_unit *crew[64];
    if (a->phase == FOUNDP_LOOK) return found_crew(pl, a->land, crew, 64);
    return a->ship && found_alive(a->ship, a->ship_id, pl) ? ex_cargo_citizens(a->ship) : 0;
}
// its citizens: on the map, aboard its parties' transports
internal int found_cits(ee_player *pl, const struct found_st *s) {
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); )
        n += unit_get_owner(it.u) == pl && unit_alive(it.u) && unit_on_map(it.u) && is_citizen_type(unit_type_get_id(it.td));
    for (int k = 0; k < s->np; k++)
        if (s->pa[k].phase != FOUNDP_LOOK && s->pa[k].phase != FOUNDP_NONE && s->pa[k].ship && found_alive(s->pa[k].ship, s->pa[k].ship_id, pl)) n += ex_cargo_citizens(s->pa[k].ship);
    return n;
}
// A TOWN OF ITS OWN (the player 2026-12-06: "the ai dosnt has to focus its citezens first, with a 100 citezens start
// it might settle multiple spots it finds viable" - every Town Center trains citizens): once the first place is settled
// on, a party at sea, landing or exploring another land with FOUND_TOWN_MIN citizens or more goes on for a place of
// level 0 of its own - FOUND_TOWN_APART from every town of its - while every town keeps FOUND_TOWN_KEEP of the citizens
// besides and the bank pays a Town Center more for each; the first parties first. Found: the place listed for build.c
// (its Town Center there, found_town_due), the party done. None in FOUND_TOWN_T: it gathers as the others.
internal int found_own_ok(ee_player *pl, int towns, int cits, int mine) {
    if (mine < FOUND_TOWN_MIN || cits - mine < FOUND_TOWN_KEEP * towns) return 0;
    const int *stock = player_stock_at(pl);
    for (int r = 2; r < 7 && stock; r++) if (stock[r] < unit_cost(pl, UT(B_TOWN_CENTER), r) * (towns + 1)) return 0;
    return stock != NULL;
}
internal void found_settle(ee_player *pl, unsigned idx, struct found_st *s, uint32_t now, int k, const struct found_place *p, int lv, const char *how);
// party k found place p: the first settled on (found_settle), or a town of its own
internal void found_take(ee_player *pl, unsigned idx, struct found_st *s, uint32_t now, int k, const struct found_place *p, int lv, const char *how) {
    struct found_party *a = &s->pa[k];
    if (s->phase != FOUND_SETTLED || !a->own) { found_settle(pl, idx, s, now, k, p, lv, how); return; }
    if (g_found_ntown[idx] < FOUND_TOWNS) { g_found_town[idx][g_found_ntown[idx]].spot = p->spot; g_found_town[idx][g_found_ntown[idx]].t = now ? now : 1; g_found_ntown[idx]++; }
    bd_look_now(idx);
    found_say(idx, now, "%s: a town of its own (%s): the place at %d,%d, level %d - %d trees, food %d, stone %d, gold %d, iron %d", found_who(s, k), how,
            p->spot.x, p->spot.y, lv, p->trees, p->food, p->stone, p->gold, p->iron);
    a->land = p->land; a->own = 0;
    found_free_crew(s, pl, k);
    if (a->ship && found_alive(a->ship, a->ship_id, pl)) cl_end(a->ship, CLW_EXPLORE);
    g_xp_other[idx][k].who = 0;
    a->phase = FOUNDP_DONE;
}
// the place p settled on (party k's, -1 none): the party there done, those on another land aboard again, the
// transports at sea to its land - or on for A TOWN OF ITS OWN
internal void found_settle(ee_player *pl, unsigned idx, struct found_st *s, uint32_t now, int k, const struct found_place *p, int lv, const char *how) {
    s->phase = FOUND_SETTLED; s->since = now ? now : 1; s->spot = p->spot; s->land = p->land; s->settler = k;
    bd_look_now(idx);
    const char *who = k >= 0 ? found_who(s, k) : "its citizens ashore";
    found_say(idx, now, "%s settled (%s): the place at %d,%d, level %d - %d trees, food %d, stone %d, gold %d, iron %d", who, how,
            p->spot.x, p->spot.y, lv, p->trees, p->food, p->stone, p->gold, p->iron);
    int towns = 1, cits = found_cits(pl, s);
    for (int m = 0; m < s->np; m++) {
        struct found_party *a = &s->pa[m];
        if (a->phase < FOUNDP_SAIL || a->phase > FOUNDP_GATHER) continue;
        if (m == k || ((a->phase == FOUNDP_LOOK || a->phase == FOUNDP_BOARD) && a->land == p->land)) {
            found_free_crew(s, pl, m);
            if (a->ship && found_alive(a->ship, a->ship_id, pl)) cl_end(a->ship, CLW_EXPLORE);
            a->phase = FOUNDP_DONE;
            g_xp_other[idx][m].who = 0;
            continue;
        }
        int mine = found_party_cits(pl, a);
        if (a->phase <= FOUNDP_LOOK && found_own_ok(pl, towns, cits, mine)) {
            a->own = 1; towns++; cits -= mine;
            found_say(idx, now, "%s: on for a town of its own (%d citizens, %d with the towns before it)", found_who(s, m), mine, cits);
        } else if (a->phase == FOUNDP_LOOK) {
            found_free_crew(s, pl, m);
            if (a->ship && found_alive(a->ship, a->ship_id, pl)) { a->phase = FOUNDP_BOARD; a->since = now ? now : 1; a->reissue = 0; }
            else a->phase = FOUNDP_DONE;   // no transport: they stay
        } else if (a->phase != FOUNDP_BOARD) found_gather(a, now);
    }
}
internal void found_land(unsigned idx, struct found_st *s, int k, uint32_t now, const struct found_place *p, ivec2 shore, int lv, ivec2 at) {
    struct found_party *a = &s->pa[k];
    a->phase = FOUNDP_LAND; a->since = now ? now : 1; a->reissue = 0; a->close_t = 0;
    a->trip = FOUND_TRIP_T + FOUND_TRIP_TILE * (uint32_t)sqrtf((float)ivec2_dist2(at, shore));
    a->closest = (int)sqrtf((float)ivec2_dist2(at, shore)); a->near_t = now;
    a->land = p->land; a->spot = p->spot; a->shore = shore; a->look_first = lv != 0;   // a place of level 0 alone settled as seen from the sea
    a->goal = iv2(-1, -1);
    if (lv != 0) a->lands++;
    found_say(idx, now, "%s: landing at %d,%d (%u s allowed) - %s the place at %d,%d, level %d (%d trees, food %d, stone %d, gold %d, iron %d, %d tiles of ground seen)",
            found_who(s, k), shore.x, shore.y, a->trip / 1000, lv != 0 ? "to explore the land of" : "to settle", p->spot.x, p->spot.y, lv, p->trees, p->food, p->stone, p->gold,
            p->iron, p->ground);
}
// the land, or its shore: once (a land explored again and again filled the list), the oldest given way to once full
internal void found_give_up(struct found_st *s, unsigned land, ivec2 shore, int whole) {
    int r = found_bad_r(whole);
    for (int k = 0; k < s->nbad; k++)
        if (s->bad[k].land == land && s->bad[k].whole == whole && (!r || ivec2_dist2(s->bad[k].at, shore) <= r * r)) return;
    int b = s->nbad < FOUND_BAD ? s->nbad++ : s->bad_next++ % FOUND_BAD;
    s->bad[b].land = land; s->bad[b].at = shore; s->bad[b].whole = whole;
}
// NO WATER TO UNLOAD FROM: the transport's unload goal has no water point (+0x24 / +0x2C both 0,0 - its class found
// none to put off from beside the tile; a space transport goes by the game's space sectors, not the mod's sea): it
// sails off and never unloads, 46 s lost before FOUND_STUCK_T gave the shore up (planetfall 2026-12-07, 3 games:
// 10 of 10 landings with none not unloaded, 35 of 36 with one put off). Given up as a shore not landed on, FOUND_BAD_R
// round it: whole coasts have none - only the spot given up (FOUND_SPOT_R), the same place was tried 6 - 11 times
// along its coast, 327 spots in 12 games, and fewer settled (42 of 48, 43 before)
internal int found_dry(ee_unit *sh) {
    ee_goal *g = unit_get_goal(sh);
    return g && goal_is_unload(g) && !goal_get_water_x(g) && !goal_get_water_y(g) && !goal_get_water2_x(g) && !goal_get_water2_y(g);
}
// the unload at the shore, again every FOUND_REISSUE while the transport has no unload goal; 1: the one given has no
// water to unload from (found_dry)
internal int found_unload(struct found_party *a, ee_unit *sh, uint32_t now) {
    ee_goal *cur = unit_get_goal(sh);
    if ((!cur || !goal_is_unload(cur)) && (!a->reissue || now - a->reissue >= FOUND_REISSUE)) {
        a->reissue = now ? now : 1;
        unit_goal(sh, ld_unload(sh, a->shore), 0, 0x1F40);
        return found_dry(sh);
    }
    return 0;
}
// EVERY CITIZEN ASHORE EXPLORES (FOUND_CREW at most): the scouts of party k on its land - those on their way
internal int found_scouts(ee_player *pl, unsigned idx, struct found_st *s, int k, ee_unit **crew, int n, uint32_t now) {
    struct found_party *a = &s->pa[k];
    ee_tile **tiles = map_tile_table();
    int going = 0;
    wk_defences(pl, idx, now);   // (work.c's look waits for a territory view: none before the town)
    for (int j = 0; j < FOUND_CREW; j++) {
        if (a->sc[j].u && (!found_alive(a->sc[j].u, a->sc[j].id, pl) || !unit_on_map(a->sc[j].u))) a->sc[j].u = NULL;
        if (!a->sc[j].u) {   // a citizen ashore that explores nothing yet
            for (int c = 0; c < n && !a->sc[j].u; c++) {
                int has = 0;
                for (int i = 0; i < FOUND_CREW && !has; i++) has = a->sc[i].u == crew[c] && a->sc[i].id == unit_get_serial(crew[c]);   // (the serial too: crew[c] is live, the other may be gone)
                if (!has) { a->sc[j].u = crew[c]; a->sc[j].id = unit_get_serial(crew[c]); a->sc[j].g = iv2(-1, -1); }
            }
            if (!a->sc[j].u) continue;
        }
        ee_unit *u = a->sc[j].u;
        ivec2 p = unit_get_tile(u), g = a->sc[j].g;
        if (found_armed(idx, p) || (g.x >= 0 && found_way_danger(idx, p, g))) {   // OUT OF REACH: back to the shore
            if (g.x >= 0) found_gbad(s, g, now);
            a->sc[j].g = iv2(-1, -1);
            if (g.x >= 0 || !unit_get_goal(u)) unit_goal(u, goal_move((float)a->shore.x + 0.5f, (float)a->shore.y + 0.5f), 0, 0x1F40);
            a->fled++;
            continue;
        }
        int edge = g.x >= 0 && tiles && xp_edge(tiles, s->size, idx, g.x, g.y);
        if (g.x >= 0 && edge && ivec2_dist2(p, g) > 4 && now - a->sc[j].t < XP_GIVE_UP) {
            if (!unit_get_goal(u)) unit_goal(u, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40);
            going++;
            continue;
        }
        if (g.x >= 0 && edge) found_gbad(s, g, now);   // not reached in time, or still the dark's edge when there
        a->sc[j].g = iv2(-1, -1);
        if (found_edge_goal(s, idx, a->land, p, k, j, now, &g)) {
            a->sc[j].g = g; a->sc[j].t = now ? now : 1;
            unit_goal(u, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40);
            going++;
        }
    }
    return going;
}
internal void found_party(ee_player *pl, unsigned idx, struct found_st *s, int k, uint32_t now) {
    struct found_party *a = &s->pa[k];
    if (a->phase < FOUNDP_SAIL || a->phase > FOUNDP_GATHER) return;
    ee_unit *sh = a->ship && found_alive(a->ship, a->ship_id, pl) ? a->ship : NULL;
    if (a->own && s->phase == FOUND_SETTLED && now - s->since >= FOUND_TOWN_T) {   // A TOWN OF ITS OWN not found in time: it gathers
        a->own = 0;
        found_say(idx, now, "%s: no place of its own in %u s - to the place settled on", found_who(s, k), FOUND_TOWN_T / 1000);
        if (a->phase == FOUNDP_LOOK) {
            found_free_crew(s, pl, k);
            if (sh) { a->phase = FOUNDP_BOARD; a->since = now ? now : 1; a->reissue = 0; }
            else a->phase = FOUNDP_DONE;
        } else if (a->phase != FOUNDP_BOARD) found_gather(a, now);
        return;
    }
    if (!sh) {   // the transport lost: a party ashore explores on, the others are done
        a->ship = NULL;
        if (a->phase != FOUNDP_LOOK) { found_done(pl, idx, s, k, now, "its transport lost"); return; }
    } else if (!cl_take(sh, CLP_TASK, CLW_EXPLORE, FOUND_EVERY * 3)) return;   // the player's order, a storm: its turn later
    ivec2 at = sh ? unit_get_tile(sh) : iv2(-1, -1);
    int ocean = sh ? (int)area_id(at, 1) : 0;
    if (sh && !ocean) ocean = (int)ocean_near(at, 2, NULL);
    struct xp_st *e = &g_xp[idx];
    ee_tile **tiles = map_tile_table();
    struct found_place p;
    ivec2 o;
    int lv;
    if (a->phase == FOUNDP_SAIL) {
        if (ex_cargo_citizens(sh) <= 0 && unit_on_map(sh)) {   // nobody aboard any more (unloaded by another hand)
            unsigned on = found_ashore_land(pl, at);
            if (on && !found_busy(s, on, k)) {   // THE LAND THEY STAND ON: they explore it (the sea start ended here, 20 citizens left standing for good)
                found_say(idx, now, "%s: nobody aboard, its citizens ashore by it on land %u - that land explored", found_who(s, k), on);
                a->phase = FOUNDP_LOOK; a->since = now ? now : 1; a->log_t = 0; a->idle = 0; a->land = on; a->shore = at;
                for (int j = 0; j < FOUND_CREW; j++) { a->sc[j].u = NULL; a->sc[j].g = iv2(-1, -1); }
                return;
            }
            if (found_active(s, k)) found_done(pl, idx, s, k, now, "nobody aboard");
            else if (s->phase == FOUND_SEEK && found_pick(s, at, FOUND_ANY, 0, iv2(0, 0), 0, 0, 0, -1, &p, &o, &lv)) found_settle(pl, idx, s, now, k, &p, lv, "nobody aboard");   // those ashore settle
            else found_end(pl, idx, s, now, "nobody aboard");
            return;
        }
        ivec2 shore;
        for (int tries = 0; ocean && tries < FOUND_DRY_TRIES && found_pick(s, at, a->own ? 0 : found_level(s, now), 0, iv2(0, 0), 0, ocean, 1, k, &p, &shore, &lv); tries++) {
            unit_goal(sh, ld_unload(sh, shore), 0, 0x1F40);
            if (found_dry(sh)) {   // NO WATER TO UNLOAD FROM: that shore given up (as one not landed on), the next at once
                found_give_up(s, p.land, shore, FOUND_GU_SHORE);
                a->dry++;
                found_say(idx, now, "%s: no water to unload from at %d,%d (the game's unload goal) for the place at %d,%d - that shore given up", found_who(s, k), shore.x, shore.y, p.spot.x, p.spot.y);
                continue;
            }
            found_land(idx, s, k, now, &p, shore, lv, at);
            g_xp_other[idx][k].who = 0;
            a->reissue = now ? now : 1;
            return;
        }
        // THE SEA: the next goal - this one reached, stopped short of (a sweep's), no longer at the dark's edge
        // (explore.c's), or given up
        if (a->goal.x >= 0) {
            int edge = !a->sweep && tiles && e->map == game_map() && xp_edge(tiles, e->size, idx, a->goal.x, a->goal.y);
            if ((!a->sweep && !edge) || ivec2_dist2(at, a->goal) <= (a->sweep ? 16 : 9) || (a->sweep && !unit_get_goal(sh) && now - a->goal_t >= FOUND_EVERY))
                a->goal = iv2(-1, -1);
            else if (now - a->goal_t >= FOUND_GOAL_T) { if (!a->sweep) xp_bad(e, a->goal, now); a->goal = iv2(-1, -1); }
        }
        if (a->goal.x < 0) {
            ivec2 g;
            int sweep = found_far_way(s, k, idx, at, ocean, &g) || found_sweep(s, k, idx, at, &g);
            if (sweep || (ocean && xp_goal_on(idx, pl, at, at, 0, -1, xp_who(sh), 1, (unsigned)ocean, &g))) {
                a->goal = g; a->goal_t = now ? now : 1; a->goals++; a->sweep = sweep;
                unit_goal(sh, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40);
            } else if (s->level < FOUND_ANY) {   // the sea explored (as far as it goes): every level open
                s->level = FOUND_ANY;
                found_say(idx, now, "%s: nothing left to explore on its sea (%d) - any land with %d trees will do", found_who(s, k), ocean, FOUND_TREES_MIN);
            } else if (!a->log_t || now - a->log_t >= 60000) {
                a->log_t = now ? now : 1;
                found_say(idx, now, "%s: the sea explored, no land with %d trees seen - the transport waits at %d,%d", found_who(s, k), FOUND_TREES_MIN, at.x, at.y);
            }
        } else if (!unit_get_goal(sh) || found_dry(sh)) unit_goal(sh, goal_move((float)a->goal.x + 0.5f, (float)a->goal.y + 0.5f), 0, 0x1F40);
        if (a->goal.x >= 0) { g_xp_other[idx][k].who = xp_who(sh); g_xp_other[idx][k].g = a->goal; g_xp_other[idx][k].t = now; }   // the other parties keep away
        return;
    }
    if (a->phase == FOUNDP_LAND && ex_cargo(sh) <= 0) {   // all ashore
        unsigned on = found_ashore_land(pl, at);
        if (on && on != a->land) {   // THE LAND THEY STAND ON: not the one landed for - that one looked at
            found_say(idx, now, "%s: its citizens ashore on another land than the one landed for at %d,%d (%u, not %u) - that one explored, the spot given up for %u", found_who(s, k), a->shore.x, a->shore.y, on, a->land, a->land);
            // THE OTHER LAND: the spot given up for the land landed for (FOUND_SPOT_R round it; the land's next shore
            // tile instead) - what A STRAIT in found_shore doesn't foresee (the player's game 2026-12-07, planetfall: a
            // transport landed for one place 72 times in 10 minutes, its citizens each time on the land across a strait,
            // that one explored in 10 s and all aboard again)
            found_give_up(s, a->land, a->shore, FOUND_GU_SPOT);
            a->land = on; a->look_first = 1;
        }
        if (!a->look_first && found_pick(s, a->spot, 0, a->land, iv2(0, 0), 0, 0, 0, k, &p, &o, &lv)) found_take(pl, idx, s, now, k, &p, lv, "seen from the sea");
        else {
            a->phase = FOUNDP_LOOK; a->since = now ? now : 1; a->log_t = 0; a->idle = 0;
            for (int j = 0; j < FOUND_CREW; j++) { a->sc[j].u = NULL; a->sc[j].g = iv2(-1, -1); }
            found_say(idx, now, "%s: ashore at %d,%d: the land explored", found_who(s, k), a->shore.x, a->shore.y);
        }
        if (a->phase != FOUNDP_LOOK) return;   // (else out at once, below: not on the beach till the next look)
    }
    if (a->phase == FOUNDP_LAND) {
        int cell = a->spot.y / XP_CELL * s->n + a->spot.x / XP_CELL;
        if (cell >= 0 && cell < s->n * s->n && g_found_pl[cell].taken) {   // THE PLACE TAKEN meanwhile: on to another
            a->phase = FOUNDP_SAIL; a->since = now ? now : 1;
            found_say(idx, now, "%s: the place at %d,%d taken by another before it landed - on", found_who(s, k), a->spot.x, a->spot.y);
            return;
        }
        int d = (int)sqrtf((float)ivec2_dist2(at, a->shore));
        if (d > FOUND_CLOSE) a->close_t = 0;
        else if (!a->close_t) a->close_t = now ? now : 1;
        if (d < a->closest - 1) { a->closest = d; a->near_t = now; }
        // (a shore it can't get to - up a river, past a ford: the transport went to and fro by it 3.7 minutes, 2026-12-06)
        if ((a->close_t && now - a->close_t >= FOUND_UNLOAD_T) || (!a->close_t && (now - a->since >= a->trip || now - a->near_t >= FOUND_STUCK_T))) {
            found_give_up(s, a->land, a->shore, FOUND_GU_SHORE);
            found_say(idx, now, "%s: not unloaded at %d,%d (%.0f s by the shore, %.0f s since it set off, %.0f s since it came nearest, %d tiles; now at %d,%d) - that shore given up",
                    found_who(s, k), a->shore.x, a->shore.y, a->close_t ? (now - a->close_t) / 1000.0 : 0.0, (now - a->since) / 1000.0, (now - a->near_t) / 1000.0, a->closest, at.x, at.y);
            a->phase = FOUNDP_SAIL; a->since = now ? now : 1;
            return;
        }
        if (found_unload(a, sh, now)) {   // NO WATER TO UNLOAD FROM (again): that shore given up, on
            found_give_up(s, a->land, a->shore, FOUND_GU_SHORE);
            a->dry++;
            found_say(idx, now, "%s: no water to unload from at %d,%d (the game's unload goal, given again) - that shore given up", found_who(s, k), a->shore.x, a->shore.y);
            a->phase = FOUNDP_SAIL; a->since = now ? now : 1;
        }
        return;
    }
    if (a->phase == FOUNDP_LOOK) {
        ee_unit *crew[64];
        int n = found_crew(pl, a->land, crew, 64);
        unsigned on = n || !sh ? 0 : found_ashore_land(pl, at);
        if (on) { a->land = on; n = found_crew(pl, a->land, crew, 64); }   // THE LAND THEY STAND ON
        if (!n) {   // nobody ashore (back aboard, lost): on
            if (sh) { a->phase = FOUNDP_SAIL; a->since = now ? now : 1; }
            else found_done(pl, idx, s, k, now, "nobody left ashore, no transport");
            return;
        }
        // a place of level 0 first: ON FOOT knows one at its first look as often as not - its citizens not sent off first
        if (found_pick(s, a->shore, 0, a->land, iv2(0, 0), 0, 0, 0, k, &p, &o, &lv)) { found_take(pl, idx, s, now, k, &p, lv, "found exploring the land"); return; }
        for (int j = 0; j < n; j++) cl_take(crew[j], CLP_TASK, CLW_EXPLORE, FOUND_EVERY * 3);
        int going = found_scouts(pl, idx, s, k, crew, n, now);
        if (!a->log_t || now - a->log_t >= 60000) {
            a->log_t = now ? now : 1;
            int lv1 = found_pick(s, a->shore, 1, a->land, iv2(0, 0), 0, 0, 0, -1, &p, &o, &lv);
            found_say(idx, now, "%s: exploring the land of %d,%d: %d of %d citizens out, %d tiles of it beside the dark, %s", found_who(s, k), a->shore.x, a->shore.y, going, n > going ? n : going,
                    found_edges_of(a->land), lv1 ? "a place of level 1 found" : "no place to live yet");
        }
        // EXPLORED: nobody has an edge to go to, two looks running (FOUND_LOOK_MIN ashore at least; or FOUND_LOOK_MAX): the
        // best place of the strictest level open settled, level 1 at least - the whole land known, a place that lives is
        // no reason to sail on
        if (going && now - a->since < FOUND_LOOK_MAX) { a->idle = 0; return; }
        if (now - a->since < FOUND_LOOK_MIN) return;
        if (going == 0 && !a->idle++ && now - a->since < FOUND_LOOK_MAX) return;
        int level = found_level(s, now), here = s->nexplored + 1;   // this land counts (A POOR MAP): the second explored settles at level 2
        if (here > level) level = here < FOUND_ANY ? here : FOUND_ANY;
        if (!a->own && found_pick(s, a->shore, level, a->land, iv2(0, 0), 0, 0, 0, -1, &p, &o, &lv)) { found_settle(pl, idx, s, now, k, &p, lv, "the land explored"); return; }
        found_give_up(s, a->land, a->shore, FOUND_GU_EXPLORED);
        if (!a->own) s->nexplored++;
        found_say(idx, now, "%s: the land of %d,%d explored in %.0f s (%d tiles of it beside the dark left, none to be walked to): no place to live (level %d open) - %s",
                found_who(s, k), a->shore.x, a->shore.y, (now - a->since) / 1000.0, found_edges_of(a->land), level, sh ? "aboard again" : "no transport");
        if (!sh) {   // nothing to board: the best there at any level, when no other party is out
            if (s->phase == FOUND_SEEK && !found_active(s, k) && (found_pick(s, a->shore, FOUND_ANY, a->land, iv2(0, 0), 0, 0, 0, -1, &p, &o, &lv) ||
                                                                (lv = FOUND_ANY + 1, found_best_any(s, a->land, &p))))   // THE LAND IT HAS
                found_settle(pl, idx, s, now, k, &p, lv, "no transport to board");
            else found_done(pl, idx, s, k, now, "no transport to board: they stay");
            return;
        }
        found_free_crew(s, pl, k);
        a->phase = FOUNDP_BOARD; a->since = now ? now : 1; a->reissue = 0;
        return;
    }
    if (a->phase == FOUNDP_BOARD) {
        ee_unit *crew[16];
        int n = found_crew(pl, a->land, crew, 16), aboard = ex_cargo_citizens(sh);
        if (!n || now - a->since >= FOUND_LOAD_T) {
            if (!aboard) {   // nobody came aboard: they stay - the best place on their land, when no other party is out
                if (s->phase == FOUND_SEEK && !found_active(s, k)) {
                    if (n && found_pick(s, a->shore, FOUND_ANY, a->land, iv2(0, 0), 0, 0, 0, -1, &p, &o, &lv)) found_settle(pl, idx, s, now, k, &p, lv, "nobody boarded");
                    else found_end(pl, idx, s, now, "nobody boarded");
                } else found_done(pl, idx, s, k, now, "nobody boarded");
                return;
            }
            a->boards++;
            found_say(idx, now, "%s: %d aboard (%d left ashore) - %s", found_who(s, k), aboard, n, s->phase == FOUND_SETTLED ? "to the place settled on" : "on");
            if (s->phase == FOUND_SETTLED && !a->own) found_gather(a, now);
            else { a->phase = FOUNDP_SAIL; a->since = now ? now : 1; a->goal = iv2(-1, -1); }
            return;
        }
        if (a->reissue && now - a->reissue < FOUND_REISSUE) return;
        a->reissue = now ? now : 1;
        ee_goal *g = goal_load(sh, crew, n);
        if (!g || unit_get_goal(sh) != g) return;   // as the rescue: a load goal the transport didn't keep is deleted - no parts from it
        for (int j = 0; j < n; j++) { cl_take(crew[j], CLP_TASK, CLW_EXPLORE, FOUND_REISSUE + FOUND_EVERY); unit_goal(crew[j], goal_load_part(g), 0, 0x1F40); }
        return;
    }
    if (a->phase == FOUNDP_GATHER) {   // THE OTHERS COME: put off at the shore of the land settled on nearest its spot
        if (ex_cargo(sh) <= 0) { found_done(pl, idx, s, k, now, "its citizens put off by the place settled on"); return; }
        if (now - a->since >= FOUND_GATHER_T) { found_done(pl, idx, s, k, now, "not put off by the place settled on in time"); return; }
        if (a->shore.x < 0) {
            if (!ocean || !(found_shore(s, s->land, ocean, s->spot, FOUND_SHORE_R, &o) || found_shore(s, s->land, ocean, s->spot, 3 * FOUND_SHORE_R, &o))) {
                found_done(pl, idx, s, k, now, "no shore of the land settled on by its sea");
                return;
            }
            a->shore = o;
            found_say(idx, now, "%s: %d aboard to the place settled on at %d,%d - put off at %d,%d", found_who(s, k), ex_cargo_citizens(sh), s->spot.x, s->spot.y, o.x, o.y);
        }
        if (found_unload(a, sh, now)) {   // NO WATER TO UNLOAD FROM: another shore of that land next look
            found_give_up(s, s->land, a->shore, FOUND_GU_SPOT);
            a->dry++;
            found_say(idx, now, "%s: no water to unload from at %d,%d (the game's unload goal) by the place settled on - that spot given up", found_who(s, k), a->shore.x, a->shore.y);
            a->shore = iv2(-1, -1);
        }
    }
}
// SETTLED, no town laid yet: the place taken by another - the nearest other on that land, else the settling party
// aboard again and the search on. NO ROOM the same: build.c found no spot for the Town Center FOUND_NOROOM looks running
// with its price in the bank (a planet's place of 9 trees and 9 food, cramped by cliffs: 162 looks without a spot in 6
// minutes, its 20 citizens idle, 2026-12-06 planetfall)
// NOT STARTED YET: laid, its builders on their way, the place taken the same - the foundation taken up, else the town goes
// up beside the other's, whom it saw only on the way there (planetfall seed 2, 2026-12-16: P4's town 2 tiles off). Only
// what wins a place over a foundation (build.c bd_covers): another's building it sees that is built on, no foundation -
// two AIs laying at one place would both leave it
internal ee_unit *found_unstarted(ee_player *pl) {   // its one town's foundation nobody has built on yet (NULL: none, or a town started)
    ee_unit *f = NULL;
    FOR_PLAYER_UNITS(u, pl) {
        int t = unit_type_id(u);
        if ((t != UT(B_TOWN_CENTER) && t != UT(B_CAPITOL) && t != UT(B_SETTLEMENT)) || !unit_alive(u)) continue;
        if (f || unit_is_built(u) || unit_get_hp(u) > 1) return NULL;
        f = u;
    }
    return f;
}
internal int found_spot_lost(const struct found_st *s, ee_player *pl) {
    int cx = s->spot.x / XP_CELL, cy = s->spot.y / XP_CELL;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        if (unit_owner_index(u) <= 0 || unit_get_owner(u) == pl || !class_is_building(unit_type_get_class_id(it.td)) || unit_get_hp(u) <= 1 || !seen_by(u, pl)) continue;
        if (abs(unit_get_x(u) / XP_CELL - cx) <= 1 && abs(unit_get_y(u) / XP_CELL - cy) <= 1) return 1;
    }
    return 0;
}
internal void found_no_room(unsigned idx) {
    struct found_st *s = &g_found[pslot(idx)];
    if (s->phase == FOUND_SETTLED) s->noroom++;
}
internal void found_settled(ee_player *pl, unsigned idx, struct found_st *s, uint32_t now) {
    if (now - s->since >= 120000 && (!s->log_t || now - s->log_t >= 60000)) {
        s->log_t = now ? now : 1;
        found_say(idx, now, "settled at %d,%d %.1f min ago, no town laid yet (wood %d)", s->spot.x, s->spot.y, (now - s->since) / 60000.0, player_get_stock(pl, 3));
    }
    int noroom = s->noroom >= FOUND_NOROOM;
    if (noroom) {
        s->noroom = 0;
        int b = s->nnoroom < FOUND_NOROOMS ? s->nnoroom++ : FOUND_NOROOMS - 1;
        s->noroom_at[b] = s->spot;
    } else if (s->spot.x < 0 || s->spot.y < 0 || s->spot.x >= s->size || s->spot.y >= s->size || !(found_spot_taken(s, s->spot) & 1)) return;   // (by a building: THE OTHERS AT A PLACE)
    const char *why = noroom ? "no room for its Town Center" : "taken by another";
    struct found_place p;
    ivec2 o;
    int lv;
    int foot = s->settler < 0 || !found_alive(s->pa[s->settler].ship, s->pa[s->settler].ship_id, pl);   // THE LAND IT HAS: nowhere else to go
    if (found_pick(s, s->spot, FOUND_ANY, s->land, iv2(0, 0), 0, 0, 0, -1, &p, &o, &lv) || (foot && found_best_any(s, s->land, &p))) {
        found_say(idx, now, "the place at %d,%d %s - the one at %d,%d instead", s->spot.x, s->spot.y, why, p.spot.x, p.spot.y);
        s->spot = p.spot;
        bd_look_now(idx);
        return;
    }
    struct found_party *a = s->settler >= 0 ? &s->pa[s->settler] : NULL;
    if (!a || !found_alive(a->ship, a->ship_id, pl)) {   // no transport to take them on (ON FOOT): the other parties seek on, else
        int on = found_active(s, -1);                     // over - build.c's first Town Center by a mine (before: held for good)
        found_give_up(s, s->land, s->spot, FOUND_GU_TAKEN);
        found_say(idx, now, "the place at %d,%d %s, no other on its land, no transport - %s", s->spot.x, s->spot.y, why, on ? "the other parties seek on" : "the founding over");
        if (on) { s->phase = FOUND_SEEK; s->since = now ? now : 1; }
        else found_end(pl, idx, s, now, "no place left on its land");
        return;
    }
    found_give_up(s, s->land, a->shore, FOUND_GU_TAKEN);   // (taken: no place on it at any level)
    found_say(idx, now, "the place at %d,%d %s, no other on its land - %s aboard again", s->spot.x, s->spot.y, why, found_who(s, s->settler));
    s->phase = FOUND_SEEK; s->since = now ? now : 1;
    a->phase = FOUNDP_BOARD; a->land = s->land; a->since = now ? now : 1; a->reissue = 0;
    ee_unit *crew[64];   // ITS CLAIMS again: found_settle ended them
    for (int j = 0, n = found_crew(pl, s->land, crew, 64); j < n; j++) cl_take(crew[j], CLP_TASK, CLW_EXPLORE, FOUND_EVERY * 3);
    for (int m = 0; m < s->np; m++)   // those on their way there: on
        if (s->pa[m].phase == FOUNDP_GATHER) { s->pa[m].phase = FOUNDP_SAIL; s->pa[m].since = now ? now : 1; s->pa[m].goal = iv2(-1, -1); }
}
// A LOOK DUE before FOUND_EVERY: what waited for a look would stand meanwhile - a party that changed its phase at the last
// (the next step at once), a transport at its goal at sea or empty by the shore, a citizen at the edge it went to or
// whose edge others have explored meanwhile, everyone aboard. Not: a citizen or a transport the last look found no
// goal for (no look early for nothing; FOUND_EVERY's looks try again)
internal int found_due(const struct found_st *s, ee_player *pl, unsigned idx, uint32_t now) {
    if (s->due) return 1;
    ee_tile **tiles = map_tile_table();
    const struct xp_st *e = &g_xp[idx];
    for (int k = 0; k < s->np; k++) {
        const struct found_party *a = &s->pa[k];
        ee_unit *sh = a->ship && found_alive(a->ship, a->ship_id, pl) ? a->ship : NULL;
        if (a->phase == FOUNDP_SAIL && sh && a->goal.x >= 0) {   // (found_party's THE SEA: the next goal)
            if (ivec2_dist2(unit_get_tile(sh), a->goal) <= (a->sweep ? 16 : 9)) return 1;
            if (a->sweep ? !unit_get_goal(sh) && now - a->goal_t >= FOUND_EVERY : tiles && e->map == game_map() && !xp_edge(tiles, e->size, idx, a->goal.x, a->goal.y)) return 1;
        }
        if ((a->phase == FOUNDP_LAND || a->phase == FOUNDP_GATHER) && sh && ex_cargo(sh) <= 0) return 1;
        if (a->phase == FOUNDP_BOARD) {
            ee_unit *crew[1];
            if (!found_crew(pl, a->land, crew, 1)) return 1;
        }
        if (a->phase != FOUNDP_LOOK || !tiles) continue;
        for (int j = 0; j < FOUND_CREW; j++) {
            ivec2 g = a->sc[j].g;
            if (!a->sc[j].u || g.x < 0 || !found_alive(a->sc[j].u, a->sc[j].id, pl)) continue;
            if (ivec2_dist2(unit_get_tile(a->sc[j].u), g) <= 4 || !xp_edge(tiles, s->size, idx, g.x, g.y)) return 1;
        }
    }
    return 0;
}
internal void found_tick(ee_player *pl, unsigned idx, uint32_t now) {
    struct found_st *s = &g_found[pslot(idx)];
    idx = pslot(idx);
    if (g_found_load & (1u << idx)) {   // A LOADED GAME: its parties' units found again (founding_loaded)
        g_found_load &= ~(1u << idx);
        for (int k = 0; k < s->np && k < FOUND_SHIPS; k++) {
            struct found_party *a = &s->pa[k];
            a->ship = a->ship_id ? unit_by_id((unsigned)a->ship_id) : NULL;
            for (int j = 0; j < FOUND_CREW; j++) a->sc[j].u = a->sc[j].id ? unit_by_id((unsigned)a->sc[j].id) : NULL;
        }
        if (s->phase) found_say(idx, now, "the search goes on from the save: %d parties", s->np);
    }
    if (now < s->t || now < s->t0 || now < s->ended) { free(s->cell); memset(s, 0, sizeof *s); }   // a new game
    // THE START: citizens aboard, no town - asked every FOUND_START_T, not at the looks' pace: build.c's look (every 5 s)
    // must not come first, its first Town Center by the mine nearest it knows (start_sea.eeai, 2 of 9 AIs: one laid at
    // their old home's mine, out of sight, before the sea start's first look)
    // - and a town lost (the player 2026-12-06: "coudl also be usefull in rare cases when the ai loses its town but has
    // citezens left"): every FOUND_RETRY_T once the game's first FOUND_START_ALL is over. One that ended without a town
    // (no place on any land it could reach) not again for FOUND_AGAIN_T: build.c's first Town Center by a mine meanwhile,
    // not the same land explored over again with every building held (priority.c THE FIRST TOWN)
    if (!s->phase) {
        if (s->t0 && now - s->t0 < (now < FOUND_START_ALL ? FOUND_START_T : FOUND_RETRY_T)) return;
        if (s->ended && now - s->ended < FOUND_AGAIN_T) return;
        s->t0 = now ? now : 1;
        if (towns_laid(pl, 1) > 0 || !g_xp[idx].left || !found_find_parties(pl, s, now)) return;
        s->phase = FOUND_SEEK; s->start = s->since = now ? now : 1; s->t = 0; s->settler = -1;
        for (int k = 0; k < s->np; k++) {
            const struct found_party *a = &s->pa[k];
            ee_unit *crew[128];
            ivec2 at = a->ship ? unit_get_tile(a->ship) : iv2(-1, -1);
            if (a->phase == FOUNDP_SAIL)
                found_say(idx, now, "no town, %d citizens aboard transport %d of %d at %d,%d: a place to settle sought", ex_cargo_citizens(a->ship), k + 1, s->np, at.x, at.y);
            else found_say(idx, now, "no town, %d citizens on foot on land %u (party %d of %d, round %d,%d): a place to settle sought on it%s", found_crew(pl, a->land, crew, 128),
                           a->land, k + 1, s->np, a->shore.x, a->shore.y, a->ship ? ", its empty transport to board after" : "");
            if (a->ship) found_say(idx, now, "%s: its transport at %d,%d", found_who(s, k), at.x, at.y);
        }
    }
    if (s->t && now - s->t < FOUND_EVERY && (now - s->t < FOUND_QUICK || !found_due(s, pl, idx, now))) return;
    s->t = now ? now : 1;
    s->due = 0;
    int town = towns_laid(pl, 1) > 0;
    ee_unit *unstarted = town && s->phase == FOUND_SETTLED && now - s->since < FOUND_GATHER_T ? found_unstarted(pl) : NULL;
    if (town && !unstarted) {   // a town stands or goes up: over once the others are ashore by it
        if (s->phase != FOUND_SETTLED) { found_end(pl, idx, s, now, "a town laid meanwhile"); return; }
        if (!found_active(s, -1) || now - s->since >= FOUND_GATHER_T) { found_end(pl, idx, s, now, "its town laid"); return; }
    }
    if (!found_scan(s, pl, idx)) return;
    if (unstarted && (found_spot_taken(s, s->spot) & 1) && found_spot_lost(s, pl)) {   // NOT STARTED YET: taken up, its price back
        found_say(idx, now, "its town's foundation at %d,%d taken up, not started yet", unit_get_x(unstarted), unit_get_y(unstarted));
        foundation_take_up(unstarted);
        town = 0;
    }
    if (s->phase == FOUND_SETTLED && !town) found_settled(pl, idx, s, now);
    uint8_t was[FOUND_SHIPS], phase = s->phase;
    for (int k = 0; k < s->np; k++) was[k] = s->pa[k].phase;
    for (int k = 0; k < s->np && s->phase; k++) found_party(pl, idx, s, k, now);
    s->due = s->phase != phase;
    for (int k = 0; k < s->np && !s->due; k++) s->due = s->pa[k].phase != was[k];
    if (s->phase != FOUND_SEEK) return;
    if (!s->sail_log_t || now - s->sail_log_t >= 60000) { s->sail_log_t = now ? now : 1; found_census(s, idx, now, pl); }
    if (found_active(s, -1)) return;
    struct found_place p;   // NO PARTY OUT: those ashore settle where they are
    ivec2 o;
    int lv;
    ee_unit *crew[1];
    unsigned on = found_crew(pl, 0, crew, 1) ? found_land_at(unit_get_x(crew[0]), unit_get_y(crew[0]), 1) : 0;
    if (on && (found_pick(s, unit_get_tile(crew[0]), FOUND_ANY, on, iv2(0, 0), 0, 0, 0, -1, &p, &o, &lv) || (lv = FOUND_ANY + 1, found_best_any(s, on, &p))))   // THE LAND IT HAS
        found_settle(pl, idx, s, now, -1, &p, lv, "no party out");
    else found_end(pl, idx, s, now, "no party out");
}
// priority.c THE FIRST TOWN: no town laid while it seeks a place
internal int found_hold(unsigned idx) { return g_found[pslot(idx)].phase == FOUND_SEEK; }
// build.c: the place it settled on (1 and *p), none 0
internal int found_spot(unsigned idx, ivec2 *p) {
    if (g_found[pslot(idx)].phase != FOUND_SETTLED) return 0;
    *p = g_found[pslot(idx)].spot;
    return 1;
}
// expand.c LANDFALL: a transport of a party out (the serial too: a lost transport's address may be another's)
internal int found_ship(unsigned idx, ee_unit *u) {
    const struct found_st *s = &g_found[pslot(idx)];
    for (int k = 0; s->phase && k < s->np; k++)
        if (u && s->pa[k].ship == u && s->pa[k].ship_id == unit_get_serial(u) && s->pa[k].phase >= FOUNDP_SAIL && s->pa[k].phase <= FOUNDP_GATHER) return 1;
    return 0;
}
internal void founding_tick(ee_player *pl, uint32_t now) {
    if (!pl || is_vanilla(pl)) return;
    found_tick(pl, pslot(player_get_index(pl)), now);
}
// build.c: a town of its own (A TOWN OF ITS OWN) whose Town Center is still to be laid - none of its, standing or
// going up, within BD_SEA_R + 4 of the place (1 and *p)
internal int found_town_due(ee_player *pl, unsigned idx, uint32_t now, ivec2 *p) {
    idx = pslot(idx);
    for (int k = 0; k < g_found_ntown[idx]; k++) {
        if (now < g_found_town[idx][k].t || now - g_found_town[idx][k].t >= FOUND_TOWN_LIFE) continue;
        ivec2 q = g_found_town[idx][k].spot;
        int has = 0, r = BD_SEA_R + 4;
        FOR_PLAYER_UNITS(u, pl) {
            int t = unit_type_id(u);
            if ((t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL)) && ivec2_rings(unit_get_tile(u), q) <= r) { has = 1; break; }
        }
        if (!has) { *p = q; return 1; }
    }
    return 0;
}
// build.c: at lies by a town of its own (a Town Center may go up there while the sea start holds its town elsewhere)
internal int found_town_at(unsigned idx, ivec2 at) {
    idx = pslot(idx);
    for (int k = 0; k < g_found_ntown[idx]; k++) if (ivec2_rings(at, g_found_town[idx][k].spot) <= BD_SEA_R + 2) return 1;
    return 0;
}
// A LOADED GAME (persist.c, after a save's blocks were read): the search for the first town goes on where it was. Not
// saved before: a game loaded during a sea start began it anew from what stood there - its parties ashore on foot,
// "no transport" (the player's planetfall save, 2026-12-07). The pointers are the old session's: the cells counted
// anew at the next look, the units found again by their serials at the player's first look (unit_by_id: armies.c
// finds its force at the first tick too)
internal void founding_loaded(void) {
    g_found_load = 0;
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        struct found_st *s = &g_found[i];
        s->cell = NULL; s->map = NULL; s->n = s->size = 0;
        if (s->np < 0 || s->np > FOUND_SHIPS) s->np = 0;
        for (int k = 0; k < FOUND_SHIPS; k++) {
            s->pa[k].ship = NULL;
            for (int j = 0; j < FOUND_CREW; j++) s->pa[k].sc[j].u = NULL;
        }
        if (s->phase) g_found_load |= 1u << i;
    }
}
internal void founding_new_game(void) {
    g_found_load = 0;
    for (int i = 0; i < PLAYER_SLOTS; i++) free(g_found[i].cell);
    memset(g_found, 0, sizeof g_found);
    memset(g_found_town, 0, sizeof g_found_town); memset(g_found_ntown, 0, sizeof g_found_ntown);
    free(g_found_pl); g_found_pl = NULL; g_found_npl = 0; g_found_nedge = 0;
}
