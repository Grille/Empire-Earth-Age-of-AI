// THE PRIORITY LIST (the player 2026-11-09: "we should really polish the priorethy system to handle such things"; 2026-11-08:
// "a lower tier only gets produced if the resources can pay for the higher tiers"). One row for each thing the AI saves
// for, the most important first. Something new to save for is a row here and nothing else: its function says what it
// still needs, skip / only say who has to leave that money alone. Every spender asks this list: a unit order through
// train_budget (econ.c), a building through prio_refuses, the army's plan (army.c am_reserve) for what lies unused.
// A refused building is the game's own failed placement: the round puts the entry at the back of its queue and ends.
// A PERSONALITY'S LIST (priorities = { ... }, voice/persona.c, with ai_style=1; the player 2026-11-09: customizable, by
// personality): a row's name with a condition switches that row on or off for now; a building's identifier with how many
// it wants is an entry of the row "wants", in the file's order, one at a time: its cost held back like the silos', the
// game asked to build it. Both worked out every 10 s. A file without the record: the list as it stands here.
#define S_MIL        1u     // a military unit
#define S_SHIP       2u     // a ship
#define S_REQ        4u     // a unit the next epoch requires
#define S_ORDER      8u     // a priority order: siege, a landing's fleet and transports, an outpost's transport
#define S_TR_ECON    16u    // transports_economy: the game's transport for its crossings
#define S_PLAN       32u    // army_plan's look at what lies unused
#define S_BUILD      64u    // a building
#define S_BUILD_ECON 128u   // ... that is the economy's own: a town, food, a house, a dock
#define S_WANTED     256u   // ... that is the wanted entry itself
#define S_AIR        512u   // anti-air while its air threat is real: an AA building or unit, the building that makes its AA units
#define S_FOOD       1024u  // ... that is its food base: a silo or a field (the row "air" leaves it alone)
#define S_RESEARCH   2048u  // ... that is a research building the row "research" itself asks for: a University, a Hospital, a Temple
#define S_CIT        4096u  // a citizen (the row "research" leaves its food alone: the economy first)
#define S_DEF        8192u  // ... a tower the defence code orders itself (the row "towers")
#define S_RIVAL      16384u // a soldier while a rival's town stands at its base (econ.c A RIVAL AT HOME): every row but "air" and "laid" passed
#define S_CLAIM      32768u // ... a claim's tower or Barracks (build.c A CLAIM, set by g_claim_ordering): the row "ring" passed
#define S_MINES      65536u // ... one that opens a mine while its mines are short (build.c MINES SHORT, g_mines_ordering): the rows "research", "ring" and "towers" passed
#define S_ARMS       131072u   // ... a soldier while its first group is to come (ARMS BEFORE THE UNIVERSITY)
// THE SAVINGS (savings.c): each pool's one saving - the soldiers', the warships', the air force's (atomic.c: its
// atomic bomber)
enum { SV_ARMY, SV_NAVY, SV_AIR, SV_N };
internal void sv_hold(ee_player *pl, unsigned spender, int r[7]);
internal int sv_want(unsigned idx, int g, int type, float have, int urgent);
internal void sv_held(ee_player *pl, unsigned idx, int g, int type, int held[7]);
internal int sv_gave(unsigned idx, int g, int type);
internal int sv_type(unsigned idx, int g);
internal void sv_bought(unsigned idx, int type);
internal void sv_log(unsigned idx, uint32_t now);
internal int g_sv_order = -1;   // the type being ordered now (econ.c train_budget): its own saving holds nothing from it

// THE ROW "air" (defence.c STRONG ANTI-AIR, aa_strong; the player 2026-11-11: AA far too weak - in the test the AA
// buildings waited for the farms while the town was bombed, "27 buildings held back ... type 145 for the farms"): while
// its air threat is real (aircraft seen over its towns, or an enemy airport it knows) the AA it still wants is the first
// row - its cost held from every other spender -, and its AA (S_AIR) waits for no row.
internal int g_aa_urgent[PLAYER_SLOTS];      // the threat is real now
internal int g_aa_hold[PLAYER_SLOTS][7];     // what its AA still wants (a block's buildings, a round of units)
internal int g_aa_maker[PLAYER_SLOTS];       // the building it asks for to make its AA units (0 none)
// ... and the shelter (bunker.c, [ai_base] shelter_first (gone 2026-11-27: always on); the player 2026-11-12: "the fortresses are a good protection
// against bombers, why is that off again?" - on, but under the massed raids it laid one in 3 of 32 games: its 350 wood
// waited behind the farms' 525): while its citizens are being hurt and it still wants a fortress, the fortress is of
// this row too - its wood held from every other spender, and it waits for no row
internal int g_shelter_urgent[PLAYER_SLOTS];  // the fortress it wants now
internal int g_shelter_wood[PLAYER_SLOTS];    // the wood it still lacks for it
internal int prio_air_type(unsigned idx, int type) {
    idx = pslot(idx);
    if (type <= 0) return 0;
    if (g_shelter_urgent[idx] && type == UT(B_FORTRESS)) return 1;
    if (!g_aa_urgent[idx]) return 0;
    ee_unit_type *td = type_data(type);
    int f = td ? unit_type_get_family(td) : -1;
    return f == KIND_LAND_AA || f == KIND_AA_BUILDING || type == g_aa_maker[idx];
}

// THE ROW "research" (research.c, the mod's own research while the game's computer player is off - the player 2026-11-14:
// "research first"): what its ranks 1 and 2 still wait for - the next techs of the Town Center, University and Hospital,
// the line upgrades of the units it fields - and the research building build.c wants next (a University, a Hospital, a Temple).
// Above the epoch, as his ranks have it; the food base and the research buildings pass - a Settlement or a tower waits
// (the first look: the University laid at 0.3 min came 8 minutes later, its wood gone into Settlements meanwhile).
internal int g_rs_hold[PLAYER_SLOTS][7];      // research.c: the price of what ranks 1 and 2 could not buy at its last look
internal int g_rs_want[PLAYER_SLOTS];         // build.c: the research building - or its first production building - it wants now and can't pay (its type + 1, 0 none)
// ARMS BEFORE THE UNIVERSITY (the player 2026-12-29: "university is nice to have, but a barracks and early archery as well
// as bowmen are higher priority"): from the Copper Age the Barracks and the Archery Range are laid before the University
// (build.c THE RESEARCH BUILDINGS, produce.c THE RANGE), and the price of the University, the Temple or the Hospital is
// not held from the soldiers while it has fewer than ARMS_FIRST_N of them, nor before its Range has had its first
// ARMS_FIRST_N shooters - nor the wood of the rows "temples" and "savings", and of the navy where an enemy comes by land
// (S_ARMS): with the Range standing the orders asked for a Bowman (40 wood) in most looks and might spend -196 wood of
// 123 on average, the navy's 240 held in 94% of them; 1 Bowman to 32 infantry at minute 50.
// The University is still laid out of the stock it starts with, before any wood is saved: with that wood kept for the
// Barracks a mine's Settlement and tower took it in the first minute, its citizens mined too soon, and the Barracks stood
// at minute 18 for 20 to 23 at 15 citizens of 130 less by minute 40 (the Barracks at once cost as much). While the
// Barracks or the Range is saved for, a claim is a tower only (build.c A CLAIM): up to four claims' Barracks went before
// the Range.
// 2 AIs of 4 with it, 90 min, 20 games a map, against the University, Temple and Hospital first: its Range laid at minute
// 41 for 66 (Continental large, from the Copper Age), 23 for 58 (Plains gigantic), 36 for 53 (Continental from the Middle
// Ages); soldiers at minute 40 13.6 for 8.8 (se of the difference 1.4), 21.2 for 13.1 (2.5), 12.1 for 6.6 (1.7); Bowmen
// trained by 60 12 for 1, 24 for 3, 12 for 1; citizens, food and what the fights came to the same, level at 90; on Plains
// 0.85 territories (0.3) fewer of 5.6 at 40, 0.5 (0.5) of 9.8 at 60. On Small Islands no gain (42 kills (19) fewer, 770 metal
// (770) less by 90): where no enemy comes by land the older order stays (produce.c arms_on).
// Against massed archers with a horse screen (tests/scenarios/rush_screen.eeai, 30 seeds, one AI): the Range laid in all 30
// games at minute 24 for 10 of 30 at 54, 2.8 soldiers (0.8) more at the fifth wave - the losses and the land the same.
// [autotest] v_arms=0 plays without it, for the variant players.
#define ARMS_FIRST_N 10   // LIMIT: the size of a first group, the soldiers work.c WK_BURST banks for
internal int g_v_arms = -1;
internal int arms_on(unsigned idx);           // produce.c: this AI plays it
internal int pr_first_group(unsigned idx);    // ... its first soldiers or shooters are still to come
internal int g_rs_econ_first[PLAYER_SLOTS];   // research.c: fewer citizens than min_workforce - no epoch is due or saved for (econ.c follow_held)
// THE ROW "laid" (build.c LAID, NOT PAID): the price of the buildings its own building code has laid whose foundation
// has not shown yet - taken when the builder gets there; nobody spends it meanwhile.
internal int g_bd_com[PLAYER_SLOTS][7];
// THE ROW "towers" (defence.c THE TOWERS DUE, the game's computer player off): the stone a tower of its defence layout,
// its coast or a fort's corner waits for while one is due and short of it - the towers by the mines and the borders
// spent it as it came (2026-11-30: one diagnostic game, 40 min, stone at 50-155 all game, one such tower an AI).
// Only that tower's own order (S_DEF) and the economy's buildings may use it; work.c gathers for it.
internal int g_tw_hold[PLAYER_SLOTS][7];
internal uint32_t g_tw_hold_t[PLAYER_SLOTS];    // when it was last asked for: held 60 s from then
internal int g_def_ordering;          // set by defence.c around its own order: the spender is S_DEF
internal int g_claim_ordering;        // set by build.c around a claim's lay: the spender is S_CLAIM
internal int g_mines_ordering;        // set by build.c around a lay that opens a mine while its mines are short: the spender is S_MINES
internal unsigned g_tw_asked[PLAYER_SLOTS];     // the log's: asks (econ.c place_log)
// THE ROW "ring" (ringfit.c COMMITTED): the price of the town ring's open pieces (and 100 stone
// it keeps back) - none is ordered before all of it is there, so a line is laid at once and not overtaken by the town
// half built. Above the towers: the economy's buildings and training may use it; work.c gathers for it.
internal int g_rg_hold[PLAYER_SLOTS][7];
internal uint32_t g_rg_hold_t[PLAYER_SLOTS];    // when defence.c last asked for it: held 60 s from then
internal int g_rs_epoch[PLAYER_SLOTS];        // research.c: the epoch it would buy now (due, its requirements there), 0 none - work.c's needs
internal int g_farm_hold[PLAYER_SLOTS];       // the wood the next silo and its fields still need (econ.c farm_plan)
// THE ROW "temples" (build.c TEMPLES OVER ITS BUILDINGS; the player 2026-11-29: "the ai still looses lots of buildings
// to earthquakes ... the issue is that temple covargae is still shit"): a Temple its buildings want that the bank can't
// pay - its price held from the soldiers and the buildings but the economy's own; the Temple itself (S_RESEARCH) passes
// (and a Hospital where the fighting is, build.c HOSPITALS WHERE THE FIGHTING IS)
internal int g_bd_temple_want[PLAYER_SLOTS], g_bd_hosp_want[PLAYER_SLOTS];
// THE ROW "hero" (heroes.c WITH AN ARMY; the player 2026-11-30: the strategist "can make existing units way more effective
// and durable"): its one hero's price while it has an army and no hero - held from the soldiers and the buildings but the
// economy's own; the hero's own order (S_ORDER) passes
internal int g_hr_want[PLAYER_SLOTS][7];
// THE ROW "wonder" (wonder_build.c; the player 2026-12-16: "start on the ai building its own wonders"): the price of the
// Wonders it builds now until it is paid - held from the soldiers, the warships, the towers, the walls and the claims:
// with the towers passing, the 270 stone a minute that came in went into them and a Wonder waited for 37 minutes. The
// economy's buildings, the research's and one that opens a mine pass
internal int g_wb_hold[PLAYER_SLOTS][7], g_wb_want[PLAYER_SLOTS][7];   // ... what is held from the spenders now, the whole price (the gatherers', the trades')
// THE ROW "scout" (balloon.c): its one balloon's price while one is due - an AI short of gold never had the 100 at the
// moment it asked (air_raid_grown: gold at 35-80 for half an hour). The economy's spenders pass
internal int g_bl_want[PLAYER_SLOTS];         // the balloon's type, 0 none
#define PRIO_WANTS 12
#define PRIO_WAIT 360000           // an entry without progress for this long (no room, no builders): the next one's turn
internal struct { int type, n; } g_prio_want[PLAYER_SLOTS][PRIO_WANTS];
internal int g_prio_nwant[PLAYER_SLOTS];
internal int g_prio_cur[PLAYER_SLOTS];        // the entry whose turn it is: its type + 1, 0 none
internal unsigned g_prio_off[PLAYER_SLOTS];   // the rows this AI's personality has off for now
internal void (*g_prio_refresh)(ee_player *pl, unsigned idx);   // voice/persona.c: the file's values, now

internal void spend_reserve(ee_player *pl, unsigned idx, int reserve[7], float *horizon);   // econ.c, its parts below
internal int field_wood(unsigned idx);
internal void upgrade_reserve(ee_player *pl, int reserve[7]);
internal void special_reserve(ee_player *pl, int reserve[7]);
internal int unit_cost(ee_player *pl, int type, int r);
internal void landing_reserve(ee_player *pl, int reserve[7]);   // landing.c
internal void expand_reserve(ee_player *pl, int reserve[7]);    // expand.c
internal void expand_hold(ee_player *pl, int hold[7]);
internal void expand_transport_hold(ee_player *pl, int hold[7]);
internal void bunker_reserve(ee_player *pl, int *reserve);      // bunker.c
internal void wood_reserve(ee_player *pl, int reserve[7]);      // mines.c
internal void navy_hold(ee_player *pl, unsigned idx, int reserve[7]);   // navy.c

#define PRIO_IDX (pslot(player_get_index(pl)))
internal void prio_air(ee_player *pl, unsigned s, int r[7]) {
    (void)s;
    if (g_aa_urgent[PRIO_IDX]) for (int k = 2; k < 7; k++) r[k] += g_aa_hold[PRIO_IDX][k];
    if (g_shelter_urgent[PRIO_IDX]) r[3] += g_shelter_wood[PRIO_IDX];
}
internal void creep_hold(ee_player *pl, int r[7]);   // creep.c THE STONE: in a stalemate, the next tower's price (a Temple's too)
internal void prio_creep(ee_player *pl, unsigned s, int r[7]) { (void)s; creep_hold(pl, r); }
internal void prio_laid(ee_player *pl, unsigned s, int r[7]) { (void)s; for (int k = 2; k < 7; k++) r[k] += g_bd_com[PRIO_IDX][k]; }
internal int prio_towers_any(unsigned idx) { uint32_t now = game_time(); return g_tw_hold_t[idx] && now >= g_tw_hold_t[idx] && now - g_tw_hold_t[idx] < 60000; }
internal int prio_ring_any(unsigned idx) { uint32_t now = game_time(); return g_rg_hold_t[idx] && now >= g_rg_hold_t[idx] && now - g_rg_hold_t[idx] < 60000; }
internal void prio_ring(ee_player *pl, unsigned s, int r[7]) { (void)s; if (prio_ring_any(PRIO_IDX)) for (int k = 2; k < 7; k++) r[k] += g_rg_hold[PRIO_IDX][k]; }
internal void prio_towers(ee_player *pl, unsigned s, int r[7]) { (void)s; if (prio_towers_any(PRIO_IDX)) for (int k = 2; k < 7; k++) r[k] += g_tw_hold[PRIO_IDX][k]; }
internal void prio_research(ee_player *pl, unsigned s, int r[7]) {
    int t = g_rs_want[PRIO_IDX] - 1;
    if ((s & S_ARMS) && UT_IN(t, UT_B_UNIVERSITY, UT_B_TEMPLE, UT_B_HOSPITAL)) t = -1;   // ARMS BEFORE THE UNIVERSITY
    for (int k = 2; k < 7; k++) r[k] += g_rs_hold[PRIO_IDX][k] + (t >= 0 ? unit_cost(pl, t, k) : 0);
}
internal int prio_research_any(unsigned idx) {
    for (int k = 2; k < 7; k++) if (g_rs_hold[idx][k] || g_bd_com[idx][k]) return 1;
    return g_rs_want[idx] != 0;
}
internal void prio_epoch(ee_player *pl, unsigned s, int r[7]) { (void)s; spend_reserve(pl, PRIO_IDX, r, NULL); }
// units: the next fields' wood, or the silo's whole sum while it has its turn; a building only yields to the silo
internal void prio_farms(ee_player *pl, unsigned s, int r[7]) { r[3] += s & S_BUILD ? g_farm_hold[PRIO_IDX] : field_wood(PRIO_IDX); }
internal void prio_wants(ee_player *pl, unsigned s, int r[7]) {
    (void)s;
    int t = g_prio_cur[PRIO_IDX] - 1;
    for (int k = 2; k < 7 && t >= 0; k++) r[k] += unit_cost(pl, t, k);
}
internal void prio_temples(ee_player *pl, unsigned s, int r[7]) {
    (void)s;
    for (int k = 2; k < 7 && g_bd_temple_want[PRIO_IDX]; k++) r[k] += unit_cost(pl, UT(B_TEMPLE), k);
    for (int k = 2; k < 7 && g_bd_hosp_want[PRIO_IDX]; k++) r[k] += unit_cost(pl, UT(B_HOSPITAL), k);
}
internal void prio_hero(ee_player *pl, unsigned s, int r[7]) { (void)s; for (int k = 2; k < 7; k++) r[k] += g_hr_want[PRIO_IDX][k]; }
internal int prio_hero_any(unsigned idx) { for (int k = 2; k < 7; k++) if (g_hr_want[idx][k]) return 1; return 0; }
internal void prio_scout(ee_player *pl, unsigned s, int r[7]) { (void)s; for (int k = 2; k < 7 && g_bl_want[PRIO_IDX]; k++) r[k] += unit_cost(pl, g_bl_want[PRIO_IDX], k); }
internal void prio_wonder(ee_player *pl, unsigned s, int r[7]) { for (int k = 2; k < 7; k++) r[k] += (s ? g_wb_hold : g_wb_want)[PRIO_IDX][k]; }
internal int prio_wonder_any(unsigned idx) { for (int k = 2; k < 7; k++) if (g_wb_hold[idx][k]) return 1; return 0; }
internal void prio_landing(ee_player *pl, unsigned s, int r[7]) { (void)s; landing_reserve(pl, r); }
internal void prio_outpost(ee_player *pl, unsigned s, int r[7]) {
    if (!(s & S_BUILD)) expand_reserve(pl, r);
    else expand_transport_hold(pl, r);   // the game's computer player off: its ferry's transport (expand.c)
}
internal void prio_fortress(ee_player *pl, unsigned s, int r[7]) { (void)s; bunker_reserve(pl, r); }
internal void prio_forest(ee_player *pl, unsigned s, int r[7]) { (void)s; wood_reserve(pl, r); }
internal void prio_upgrades(ee_player *pl, unsigned s, int r[7]) { (void)s; upgrade_reserve(pl, r); }
internal int navy_land(unsigned idx);   // navy.c
internal void prio_navy(ee_player *pl, unsigned s, int r[7]) { if (!(s & S_ARMS) || !navy_land(PRIO_IDX)) navy_hold(pl, PRIO_IDX, r); }   // the first group first where an enemy comes by land
internal void prio_special(ee_player *pl, unsigned s, int r[7]) { (void)s; special_reserve(pl, r); }

internal const struct prio_row {
    const char *name;
    void (*hold)(ee_player *pl, unsigned spender, int r[7]);
    unsigned skip, only;   // skip: these spenders may use it; only: if set, no others have to leave it alone
    int apart;             // a warship with a target sees the stock but this (train_budget)
} g_prio[] = {
    { "air",       prio_air,      S_AIR | S_FOOD,                                0,              0 },
    { "laid",      prio_laid,     S_AIR,                                         0,              0 },
    // the tower creep's next tower in a stalemate (creep.c THE STONE): what work.c sends citizens to stone for; buildings may use it
    { "creep",     prio_creep,    S_TR_ECON | S_BUILD | S_RIVAL,                 0,              0 },
    // MINES SHORT (build.c; the player 2026-12-09: "the ai is still starving for resoucess, so waiting on walls or soilders
    // when it needs more mines is self defeating"): with every place at its mines taken and its citizens wanting more, what
    // opens the next mine - its Settlement, the claim of its territory, the tower first across the water - passes the rows
    // that save for what that income pays: the research, the ring, the towers due
    { "research",  prio_research, S_TR_ECON | S_FOOD | S_RESEARCH | S_CIT | S_RIVAL | S_MINES, 0,              0 },
    // apart: a warship with a target sees the stock but the rows marked so - the epoch is one (the player 2026-11-16: "p2 spends
    // all its iron it would need for aging up on ships right now": Islands from epoch 1, P2 due the Copper Age from minute
    // 108, its food and gold in, iron 2-140 for 50 minutes - 17875 of its 18999 iron paid for 141 warships)
    { "epoch",     prio_epoch,    S_BUILD | S_RIVAL,                             0,              1 },
    { "farms",     prio_farms,    S_TR_ECON | S_BUILD_ECON | S_RIVAL,            0,              0 },
    { "wants",     prio_wants,    S_TR_ECON | S_BUILD_ECON | S_WANTED | S_RIVAL, 0,              0 },
    { "temples",   prio_temples,  S_TR_ECON | S_BUILD_ECON | S_RESEARCH | S_CIT | S_RIVAL | S_ARMS, 0,     0 },
    { "hero",      prio_hero,     S_ORDER | S_TR_ECON | S_BUILD_ECON | S_RESEARCH | S_CIT | S_RIVAL, 0,    0 },
    { "scout",     prio_scout,    S_TR_ECON | S_BUILD_ECON | S_RESEARCH | S_CIT | S_RIVAL | S_MINES, 0,  0 },
    { "wonder",    prio_wonder,   S_ORDER | S_TR_ECON | S_BUILD_ECON | S_RESEARCH | S_CIT | S_RIVAL | S_MINES, 0, 0 },
    { "landing",   prio_landing,  S_TR_ECON | S_BUILD | S_RIVAL,                 0,              0 },
    // what "research" above it saves for and what opens a mine pass the ferry's ship and its dock, as they pass the rows
    // below: each held the other's wood and both waited for the sum (Continental 2026-12-29: the Archery Range and the
    // dock, one AI with every building refused from minute 5 to 29, three soldiers wanting to cross)
    { "outpost",   prio_outpost,  S_TR_ECON | S_PLAN | S_RIVAL | S_RESEARCH | S_MINES, 0,        0 },
    { "fortress",  prio_fortress, S_TR_ECON | S_BUILD | S_RIVAL,                 0,              0 },
    // the rows "research" and "temples" stand above the ring and the towers: what they save for passes those two (a Hospital
    // or Temple in the bank was refused for minutes while the ring held every stone, seeds 1-3 of 2026-12-02). A claim
    // passes it too - the ground first, the wall round the town with the stone left (the player 2026-12-09, "the ai
    // needs to expand more agressevly": his P5 held 5 of its continent's 20 territories at minute 65, its ring saving
    // 1320 - 1370 stone from minute 44 with no piece of it laid, every claim's tower refused meanwhile; asked, he chose
    // expansion over the ring - Continental large, 60 minutes: 4.2 territories an AI against 2.8, a fifth of the
    // rings' pieces walled by then)
    { "ring",      prio_ring,     S_TR_ECON | S_BUILD_ECON | S_RESEARCH | S_RIVAL | S_CLAIM | S_MINES, 0,    0 },
    { "towers",    prio_towers,   S_TR_ECON | S_BUILD_ECON | S_DEF | S_RESEARCH | S_RIVAL | S_MINES, 0,              0 },
    { "forest",    prio_forest,   S_TR_ECON | S_PLAN | S_BUILD | S_RIVAL,        0,              0 },
    { "upgrades",  prio_upgrades, S_BUILD | S_RIVAL,                             S_MIL | S_PLAN, 0 },
    { "navy",      prio_navy,     S_SHIP | S_REQ | S_ORDER | S_TR_ECON | S_BUILD | S_RIVAL, 0,             0 },
    { "special",   prio_special,  S_REQ | S_ORDER | S_BUILD | S_RIVAL,           S_MIL,          1 },
    // a soldier's or warship's order leaves its pool's saving alone (savings.c; apart: the warships that see the stock past
    // the rows see it too)
    { "savings",   sv_hold,       S_REQ | S_ORDER | S_BUILD | S_RIVAL | S_ARMS,  S_MIL | S_SHIP, 1 },
};
#define PRIO_N ((int)(sizeof g_prio / sizeof g_prio[0]))

internal unsigned prio_arms(unsigned idx, unsigned s) { return (s & (S_MIL | S_PLAN)) && !(s & S_SHIP) && pr_first_group(idx) ? s | S_ARMS : s; }
internal int prio_applies(unsigned idx, int row, unsigned s) {
    const struct prio_row *w = &g_prio[row];
    if (s & S_AIR) return 0;   // anti-air under a real threat waits for nothing
    return !(g_prio_off[idx] >> row & 1) && !(w->skip & s) && (!w->only || (w->only & s));
}
// what the rows ask this spender to leave alone, added up in reserve (the rows marked apart in apart instead, if given)
internal void prio_hold(ee_player *pl, unsigned spender, int reserve[7], int apart[7]) {
    spender = prio_arms(PRIO_IDX, spender);
    for (int n = 0; n < PRIO_N; n++)
        if (prio_applies(PRIO_IDX, n, spender)) g_prio[n].hold(pl, spender, g_prio[n].apart && apart ? apart : reserve);
}
// (the log) which rows hold how much wood, gold and iron from this spender: " epoch 0/725/725 upgrades 0/300/0"
internal void prio_say(ee_player *pl, unsigned spender, char *out, size_t n) {
    size_t l = 0;
    out[0] = 0;
    spender = prio_arms(PRIO_IDX, spender);
    for (int k = 0; k < PRIO_N; k++) {
        int r[7] = { 0 };
        if (!prio_applies(PRIO_IDX, k, spender)) continue;
        g_prio[k].hold(pl, spender, r);
        if ((r[3] > 0 || r[5] > 0 || r[6] > 0) && l + 40 < n) l += (size_t)snprintf(out + l, n - l, " %s %d/%d/%d", g_prio[k].name, r[3], r[5], r[6]);
    }
}
// what every row that is on holds, whoever spends, added up in reserve: all the AI's plans want kept of each resource
// now (ai/trade.c: under it the AI is short of that resource, well over it the rest is spare)
internal void prio_hold_all(ee_player *pl, int reserve[7]) {
    for (int n = 0; n < PRIO_N; n++)
        if (!(g_prio_off[PRIO_IDX] >> n & 1)) g_prio[n].hold(pl, 0, reserve);
}
// BUILDINGS (spend_tiers for the outpost's row, default 0 until measured): the savings only ever held back units - a
// building is paid the moment the build manager's round (every 3 s) places it, so an outpost's transport (250 wood)
// waited 7-11 minutes for wood the buildings spent as it came in, with the whole stock open to it. A building that would
// dip into what a row above it needs waits. Per resource: a tower of stone goes up while wood is held.
internal int cz_producers(ee_player *pl);   // citizens.c
// THE FIRST TOWN (the player 2026-12-05, of a nomad start at sea with 100 wood: "im sure you see how easily the ai can
// softlook itself if its not carefull"): with no Town Center or Capitol nothing trains a citizen, and only a Settlement
// filled with 5 (garrison.c NO PRODUCER) makes one - so nothing holds a Settlement or Town Center back, and while
// none is standing or laid no other building takes what a Settlement costs. start_boat.eeai: the Settlement's wood was
// held for the research's 225 from minute 1.4 to 5, the citizens building towers meanwhile. Nor any other building at
// all once a founding settled on the town's place (found_spot): what it costs is the citizens' time (planetfall with 3
// citizens, 2026-12-16: a tower at the shore took all three for 85 s, the next ones two of them across the enemy's town,
// the town itself not laid until they were dead). 1: type waits
// pl's Town Centers and Capitols, standing or laid (the unit manager's lists hold the foundations too); + Settlements
// with settle
internal int towns_laid(ee_player *pl, int settle) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    int n = 0;
    for (int k = 0; k < 3 && um; k++) {
        int t = k == 0 ? UT(B_TOWN_CENTER) : k == 1 ? UT(B_CAPITOL) : UT(B_SETTLEMENT);
        uint8_t *q = (k < 2 || settle) && ut_has(t) ? unit_mgr_type_list(um, t) : NULL;
        n += q ? (int)deque_count(q) : 0;
    }
    return n;
}
// the first town's building: a Capitol, as the game gives a player with no town (mapgen.c THE FIRST CAPITOL; one, for a
// Settlement's 100 wood) - more hit points and room than the Town Center the AI laid until 2026-12-16, which no
// player's citizen can -, a Town Center where it can't be built or one is laid
internal int first_town_type(ee_player *pl) {
    return player_get_citizen_buildings(pl) == 0 && ut_has(UT(B_CAPITOL)) && can_build(pl, UT(B_CAPITOL)) ? UT(B_CAPITOL) : UT(B_TOWN_CENTER);
}
internal int found_hold(unsigned idx);   // founding.c
internal int found_spot(unsigned idx, ivec2 *p);   // ... the place it settled on
internal int found_town_due(ee_player *pl, unsigned idx, uint32_t now, ivec2 *p);   // founding.c A TOWN OF ITS OWN
internal int prio_first_town(ee_player *pl, int type, int *first) {
    *first = 0;
    if (!ut_has(UT(B_SETTLEMENT)) || cz_producers(pl) > 0) return 0;
    *first = 1;
    if (found_hold(pslot(player_get_index(pl)))) return 1;   // THE FOUNDING (founding.c): no town before it settles on a place
    if (type == UT(B_SETTLEMENT) || type == UT(B_TOWN_CENTER) || type == UT(B_CAPITOL)) return 0;
    if (towns_laid(pl, 1) > 0) return 0;   // one stands or is laid
    ivec2 at;
    if (found_spot(pslot(player_get_index(pl)), &at)) return 1;
    for (int r = 2; r < 7; r++) {
        int c = unit_cost(pl, type, r), need = unit_cost(pl, UT(B_SETTLEMENT), r);
        if (c > 0 && need > 0 && player_get_stock(pl, r) - c < need) return 1;
    }
    return 0;
}
internal int prio_refuses(ee_player *pl, int type) {
    static unsigned refused[PLAYER_SLOTS];
    static uint32_t log_t[PLAYER_SLOTS];
    unsigned idx = PRIO_IDX, s = S_BUILD;
    int first = 0;
    if (prio_first_town(pl, type, &first)) return 1;
    if (first && (type == UT(B_SETTLEMENT) || type == UT(B_TOWN_CENTER) || type == UT(B_CAPITOL))) return 0;
    // A TOWN OF ITS OWN (founding.c): a founding's party settled on a place of its own - its Town Center waits for no
    // row, and no other building takes its price meanwhile (the first test: laid at 7.7, 9.5 and 13.6 minutes, its wood
    // spent on the first town's buildings each time)
    ivec2 own;
    if (found_town_due(pl, idx, game_time(), &own)) {
        if (type == UT(B_TOWN_CENTER)) return 0;
        const int *stock = player_stock_at(pl);
        for (int r = 2; r < 7; r++) {
            int c = unit_cost(pl, type, r), need = unit_cost(pl, UT(B_TOWN_CENTER), r);
            if (c > 0 && need > 0 && stock[r] - c < need) return 1;
        }
    }
    int ferry[7] = { 0 };
    expand_transport_hold(pl, ferry);   // a ferry's transport waited for (the game's computer player off)
    if (!g_farm_hold[idx] && !g_prio_cur[idx] && !g_bd_temple_want[idx] && !g_bd_hosp_want[idx] && !prio_hero_any(idx) && !prio_wonder_any(idx) && !g_bl_want[idx] && !g_aa_urgent[idx] && !g_shelter_urgent[idx] && !prio_research_any(idx) && !prio_towers_any(idx) && !prio_ring_any(idx) && !ferry[3] && !ferry[5] && !ferry[6]) return 0;
    if (type == g_prio_cur[idx] - 1) s |= S_WANTED;
    if (g_def_ordering) s |= S_DEF;
    if (g_claim_ordering) s |= S_CLAIM;
    if (g_mines_ordering) s |= S_MINES;
    if (prio_air_type(idx, type)) s |= S_AIR;
    if (UT_IN(type, UT_TOWNS, UT_B_GRANARY, UT_B_GRANARY_IMPROVED, UT_B_FARM, UT_B_HOUSE, UT_B_DOCK)) s |= S_BUILD_ECON;
    // the food base passes the row "air": bombed, a town lost its silo and fields and what the row held (the fortress's
    // wood, the AA's) kept them from being rebuilt for the rest of the game (the massed B-17s, 2026-11-13: fields refused
    // 173 times by minute 29, no food, no citizens trained, the town dead) - without food nothing gets built, a fortress
    // or AA neither. Measured (air_raid.eeai, 8 games, the fortress alone): citizens at minute 30 / 40 / 50 30 / 25 / 25
    // against 17 / 14 / 15 before; the nuclear bombers' 6 / 3 / 0 as before
    if (UT_IN(type, UT_B_GRANARY, UT_B_GRANARY_IMPROVED, UT_B_FARM)) s |= S_FOOD;
    if (UT_IN(type, UT_B_UNIVERSITY, UT_B_HOSPITAL, UT_B_TEMPLE) || type == g_rs_want[idx] - 1) s |= S_RESEARCH;   // ... or the building the row saves for itself (build.c: its first production building)
    int hold[7] = { 0 }, held = -1, row = 0;
    for (; row < PRIO_N && held < 0; row++) {
        if (!prio_applies(idx, row, s)) continue;
        g_prio[row].hold(pl, s, hold);
        for (int r = 2; r < 7 && held < 0; r++) {
            int c = unit_cost(pl, type, r);
            if (c > 0 && hold[r] > 0 && player_get_stock(pl, r) - c < hold[r]) held = r;
        }
    }
    if (held < 0) return 0;
    uint32_t now = game_time();
    if (now < log_t[idx]) { log_t[idx] = 0; refused[idx] = 0; }   // a new game
    refused[idx]++;
    if (g_log && now - log_t[idx] >= 60000) {
        os_lock_enter(&g_lock);
        fprintf(g_log, "# priority: P%u at %.1f min: %u buildings held back so far, now type %d for the %s - resource %d: stock %d, held %d\n", idx, now / 60000.0,
                refused[idx], type, g_prio[row - 1].name, held, player_get_stock(pl, held), hold[held]);
        os_lock_leave(&g_lock);
        log_t[idx] = now ? now : 1;
    }
    return 1;
}
// the file's names, for voice/persona.c: a row's number by its name (-1: none)
internal int prio_row(const char *name) {
    for (int n = 0; n < PRIO_N; n++) if (!os_strcmpi(name, g_prio[n].name)) return n;
    return -1;
}
internal void prio_row_set(unsigned idx, int row, int on) { if (on) g_prio_off[idx] &= ~(1u << row); else g_prio_off[idx] |= 1u << row; }
internal void prio_want_add(unsigned idx, int type, int n) {
    if (type >= 0 && n > 0 && g_prio_nwant[idx] < PRIO_WANTS) { g_prio_want[idx][g_prio_nwant[idx]].type = type; g_prio_want[idx][g_prio_nwant[idx]++].n = n; }
}
internal int current_epoch(ee_player *pl);   // econ.c
// UNITS NOBODY HAS (engine/game_rules.c: the rules without priests or prophets; a scenario that switches them off for
// all): a Temple keeps nothing out but the prophets' calamities and trains nothing but the two - without prophets only
// the first one is of use, without both none
internal int type_in_game(int t) {   // a player's tree has it, not switched off
    ee_unit_type *td = type_data(t);
    for (int i = 1; td && i < PLAYER_SLOTS; i++) {
        ee_player *pl = game_player(i);
        ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
        ee_tech *x = tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
        if (x && !tech_get_disabled(x)) return 1;
    }
    return 0;
}
internal int temples_protect(void) { return type_in_game(UT(PROPHET)); }
internal int prio_buildable(ee_player *pl, int t) {   // the game offers it to this player now
    if (t == UT(B_TEMPLE) && !temples_protect() && !type_in_game(UT(PRIEST))) return 0;
    ee_unit_type *td = type_data(t);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *x = td && tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    return x && tech_available(x) && tech_get_epoch(x) <= current_epoch(pl);   // not can_build: it tests the cost too, nothing would be saved for
}
internal void air_wants(ee_player *pl, unsigned idx);   // landing.c
internal int mod_order(ee_player *pl, ee_build_mgr *bm, int e, int type, int x, int y);   // econ.c THE OWN ORDER
internal int own_orders(unsigned idx);
internal void prio_wants_tick(ee_player *pl, unsigned idx, uint32_t now) {
    static struct { uint32_t next, asked; int cur; struct { int have, type; uint32_t since; } w[PRIO_WANTS]; } st[PLAYER_SLOTS];
    if (now < st[idx].next && st[idx].next - now <= 10000) return;
    if (now + 10000 < st[idx].next) memset(&st[idx], 0, sizeof st[idx]);   // a new game
    st[idx].next = now + 10000;
    g_prio_off[idx] = 0;
    g_prio_nwant[idx] = 0;
    if (g_prio_refresh) g_prio_refresh(pl, idx);
    air_wants(pl, idx);   // landing.c AIR TRANSPORT: an Airport for a landing's or an outpost's transport helicopters
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int cur = -1, cur_have = 0, cur_n = 0;
    for (int k = 0; um && k < g_prio_nwant[idx]; k++) {
        int t = g_prio_want[idx][k].type, have = 0;
        // another entry in this place (or one back after it was gone): its wait starts anew - an entry that comes and
        // goes (landing.c air_wants: an Airport while a landing waits for transports) was skipped for good 6 minutes
        // after its first turn, with 8700 wood in stock at minute 40
        if (st[idx].w[k].type != t + 1) { st[idx].w[k].type = t + 1; st[idx].w[k].since = 0; }
        uint8_t *q = type_list(um, t);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c; j++) {
            ee_unit *u = deque_at(q, f + j);
            have += u && unit_alive(u);
        }
        // the wait runs only while it is this entry's turn: one further down waits for those above it first
        if (cur >= 0 || have != st[idx].w[k].have || !st[idx].w[k].since || now < st[idx].w[k].since) { st[idx].w[k].have = have; st[idx].w[k].since = now ? now : 1; }
        if (cur >= 0 || have >= g_prio_want[idx][k].n || now - st[idx].w[k].since > PRIO_WAIT || !prio_buildable(pl, t)) continue;
        cur = t; cur_have = have; cur_n = g_prio_want[idx][k].n;
    }
    for (int k = g_prio_nwant[idx]; k < PRIO_WANTS; k++) st[idx].w[k].type = 0;
    g_prio_cur[idx] = cur + 1;
    if (cur != st[idx].cur - 1 && g_log) log_locked("# priority: P%u at %.1f min: its list wants %s (%d of %d)\n", idx, now / 60000.0, cur >= 0 ? unit_ident(cur) : "nothing now", cur_have, cur_n);
    st[idx].cur = cur + 1;
    if (cur >= 0 && bm && !build_mgr_queued(bm, cur) && (!st[idx].asked || now < st[idx].asked || now - st[idx].asked >= 30000)) {
        st[idx].asked = now ? now : 1;
        if (own_orders(idx)) mod_order(pl, bm, current_epoch(pl), cur, 0, 0);   // econ.c THE OWN ORDER: packed with its own
        else build_mgr_request_one(bm, cur);
    }
}
internal void prio_new_game(void) {
    memset(g_prio_cur, 0, sizeof g_prio_cur);
    memset(g_prio_off, 0, sizeof g_prio_off);
    memset(g_prio_nwant, 0, sizeof g_prio_nwant);
    memset(g_rs_hold, 0, sizeof g_rs_hold);
    memset(g_rs_want, 0, sizeof g_rs_want);
    memset(g_rs_epoch, 0, sizeof g_rs_epoch);
    memset(g_rs_econ_first, 0, sizeof g_rs_econ_first);
    memset(g_bd_com, 0, sizeof g_bd_com);
}
