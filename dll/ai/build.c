// BUILDING BY TERRITORY - the second piece of the mod's own economy, played while the game's computer player is off
// ([ai_base] aoai_enabled = 1; work.c is the first: the citizens' work). The game's build manager, its plan and its
// repair rounds don't run then: nothing was built at all.
// The player, 2026-11-14: "should we handle citezens and buildings over territors too maybe? ... farming and
// woodworks is reserved for save backside territories where possible", and on what to build first: "yes do that, a
// settlment and a tower for every mine".
// Every BD_EVERY per AI, on the territory view (territories.c) and work.c's worked territories (wk_cost):
//   BUILDERS    - a foundation of its nobody builds (a field, a Settlement, a tower, a granary, whatever stands
//                 unfinished: the game's round for them is off too) gets the nearest free citizen on its land,
//                 BD_SENDS a look; none where enemy soldiers stand within 8 tiles or the territory is being lost.
//   FIELDS      - the 8 places round each finished granary (2 tiles apart, as the game lays them out) that hold no
//                 field: a foundation (place_foundation: a field pays its 50 wood when its building starts), 2 a
//                 look, 4 unfinished at most.
//   A GRANARY   - from the Copper Age, none going up, every field laid: the first one at once, the next when
//                 citizens wanted on food found no site (work.c food_short). By a Town Center, Capitol or Settlement
//                 in the territory work.c likes best - backland first, his "farming ... reserved for save backside
//                 territories" -, 4 to 12 tiles out with room for 6 of its 8 fields; BD_GRANARIES at most.
//   FOOD FIRST  - before farms every berry patch and herd on its own side of the map gets a Settlement, the nearest to
//                 its base first, before the Temple, the Barracks and the mines' (bd_food_first).
//   THE RESEARCH BUILDINGS - one University, one Hospital and one Temple (research.c's rank 1 is researched there;
//                 the Hospital holds the population techs too, the Temple keeps the enemy's prophets' disasters
//                 off the town and its range techs are of rank 1), each as soon as the game offers it: by a Town Center or Capitol
//                 in the territory work.c likes best, 4 to 10 tiles out. Before the mines' buildings; one it can't
//                 pay is what the row "research" of the priority list saves for (g_rs_want: Settlements and
//                 towers wait, the granary and the fields go on). THE TEMPLE FIRST: the University, its first
//                 production building, the Temple, then the Hospital (the player 2026-11-30: "the ai is still to
//                 reluctant with its temples ... all lost alredy to save on the small price of a temple" - behind the
//                 Hospital, 350 wood and stone saved for 10-20 minutes, 4 of 6 AIs had no Temple at minute 60 from
//                 epoch 3, and TEMPLES OVER ITS BUILDINGS begins with the first).
//   PRODUCTION  - the building produce.c asks for (a territory's first production, a hub's next kind, one more of a
//                 busy kind), 3 to 10 tiles from a Town Center, Capitol or Settlement of its in that territory;
//                 after the research buildings, before the mines' (one it can't pay yet waits, the mines' go on).
//                 Its very first production building comes right after the University and is saved for as a
//                 research building is (the first look: behind the Hospital and the Temple it stood at minute 17
//                 to 25, no soldier until then; the player 2026-11-08: one production building until 2 farms). From the
//                 Copper Age it and the first Archery Range come before a University that has to be saved for, and
//                 before the Temple and the Hospital (priority.c ARMS BEFORE THE UNIVERSITY).
//   A MINE'S SETTLEMENT - every mine of a worked territory, and of a territory beside one (the cheapest by work.c's
//                 cost first, then the nearest to the base: so the home's mines, then the fronts', then the
//                 neighbours' - that is how it takes ground) with no drop site of its within BD_DROP tiles gets a
//                 Settlement 2 to 6 tiles from it; one going up at a time.
//   A MINE'S TOWER - a mine with its drop site and no defence of its within BD_GUARD tiles gets the best tower it can
//                 build, 2 to 5 tiles from it; one going up at a time.
//   A WATCH TOWER - with nothing else to lay, the largest place of a territory it holds that it rarely has in sight
//                 (watch.c) gets a tower; one every BD_WATCH_EVERY ([ai_base] watch_towers (gone 2026-11-27: always on)).
// One new building a look, through the mod's placement (econ.c hook_place: the priority list's savings, the price in
// the bank, a builder, the foundation). None of them under raiders (12 tiles), in the reach of an enemy tower it has
// explored (work.c wk_danger), or in a territory being lost - nor a builder sent there.
// Not here yet: houses, docks - and the old economy's
// placements (defence.c's towers, towns.c, expand.c's outposts) still go through the build manager's queue, which
// nobody empties now.
#define BD_EVERY 5000
#define BD_SENDS 4
#define BD_WALL_SENDS 10   // builders sent to unfinished wall pieces a look (WALLS)
#define BD_WALL_RUN 1     // a builder on a piece within this many tiles: the stretch has one
#define BD_WALL_SHARE 5   // wall builders at most one in this many of its citizens (BD_WALL_MIN at least)
#define BD_WALL_MIN 4
#define BD_PILE 5   // unfinished buildings from which each gets a second builder
#define BD_GRANARIES 96   // no limit of its own (8 fed 64 farmers: the player's game of 2026-11-15, 55 citizens on food, 215 on wood with no field to go to, 25 food in the bank): one more whenever citizens wanted on food find no site
#define BD_DROP 8
#define BD_DROP_METAL 3   // a gold or iron mine's: the Settlement's middle this near (its half, a tile's gap, the mine)
#define BD_SEA_R 10       // THE FOUNDING's Town Center: this near the place it settled on (founding.c)
internal int tele_saving(unsigned idx, uint32_t now);   // teleporter.c SAVED FOR
internal int found_spot(unsigned idx, ivec2 *p);   // founding.c
internal int found_town_due(ee_player *pl, unsigned idx, uint32_t now, ivec2 *p);   // founding.c A TOWN OF ITS OWN
internal int found_town_at(unsigned idx, ivec2 at);
internal unsigned found_land_at(int x, int y, int r);   // founding.c: the land at x, y or within r of it
internal void found_no_room(unsigned idx);   // founding.c NO ROOM
#define BD_AP_SAVE 300000
#define BD_GUARD 7
#define BD_CLAIM_EVERY 120000   // between two claims
#define BD_HOUSE_REACH 9        // THE MORALE'S HOUSES: a House's tile within this of the building's, each way (the square is 10)
#define BD_HOUSE_EVERY 60000
#define BD_HERD_EVERY 120000   // A HERD'S SETTLEMENT: between two
#define BD_FOOD_DROP 6         // FOOD FIRST: a berry patch has its drop site this near
#define BD_FOOD_HDROP 12       // ... a herd (it walks)
#define BD_FOOD_HUNT 4         // ... the hunters counted on a herd
#define BD_FOOD_AHEAD 12       // ... places laid for beyond the citizens wanted on food
#define BD_FOOD_PLACES 36      // ... the wood is kept for them until its patches have this many
#define BD_FOOD_FAR 110        // ... the farthest from its base
#define BD_FOOD_OPEN 2         // ... Settlements going up at a time
#define BD_FOOD_EVERY 10000    // ... between two
#define BD_FOOD_HEVERY 60000   // ... between two by herds
#define BD_FISH_EVERY 120000   // A FISHING DOCK: between two
#define BD_FISH_DOCKS 4        // ... while it has fewer docks (going up too)
#define BD_FISH_NEAR 30        // ... the fish this near a drop site of its
#define BD_FISH_R 16           // ... and no dock of its this near the fish
#define BD_HOUSE_PEND 180000
#define BD_PAIR_R 5             // THE PAIR: its first Hospital and Temple this far apart at most (each way, corner to corner)
#define BD_SINK 10000           // wood in the bank from which it builds unasked
#define BD_SINK_EVERY 20000
#define BD_STONE_SINK 5000      // stone in the bank from which THE STONE SINK lays the wood sink's kinds that cost stone (territories.c BW_SINK)
#define BD_SINK_MAX 3           // of a kind in one territory (not the Temples: TEMPLES OVER ITS BUILDINGS)
#define BD_TEMPLE_EVERY 20000   // TEMPLES OVER ITS BUILDINGS: a look this often
#define BD_TEMPLE_OPEN 2        // ... Temples going up at a time
#define BD_TB 8192              // ... its buildings looked at (wall pieces each one)
#define BD_SINK_OPEN 4          // unfinished buildings
#define BD_SINK_T 4096
#define BD_AOE 3                // the wood sink's kinds with an area of effect: Hospital, Temple, University (its first three)
#define BD_CLAIM_GUARD 3        // its soldiers in the held territory a claim starts from
#define BD_CLAIM_MINE 2         // a territory with a mine counts as this many times nearer to the base
#define BD_CLAIM_OPEN 2         // its claims not holding yet that hold the next back
#define BD_CLAIM_LONE 360000  // a claim's Settlement still missing holds the next claim back this long at most
#define BD_MINES_SHORT 6        // MINES SHORT: citizens wanted at the mines beyond their places (a mine's) that open the claims
#define BD_FIRST_MINES 3        // THE FIRST MINES: so many mines' drop sites pass the savings
#define BD_FIRST_MINES_CITS 15  // ... from this many citizens on
#define BD_CLAIM_CITS 20        // the citizens A CLAIM waits for
#define BD_CLAIM_TRY 6          // territories to claim tried a look, the nearest first, until one has a spot (THE NEXT ONE)
#define BD_WATCH_EVERY 120000   // A WATCH TOWER: between two
#define BD_WATCH_NEAR 8         // ... none within this many tiles of a defence of its
#define BD_HOLD_R 12      // HOLDING THE GROUND: enemy soldiers or buildings this near an idle citizen of its
#define BD_HOLD_TOWER 8   // ... a tower of its this near the idle ones' middle: none laid
#define BD_HOLD_PROD 16   // ... a production building of its this near: none laid
#define BD_HOLD_EVERY 20000
#define BD_HOLD_N 8       // ... builders sent to it at most
#define BD_HOLD_KEEP 180000   // ... its builders kept at it this long since they were sent (attack.c citizens_safety: bd_hold_site)
#define BD_HOLD_SITES 16
internal struct { ee_unit *b; int id; uint32_t t; } g_bd_holds[PLAYER_SLOTS][BD_HOLD_SITES];
internal void bd_hold_mark(unsigned idx, ee_unit *b, uint32_t now) {
    int k = 0;
    for (int j = 0; j < BD_HOLD_SITES; j++) {
        if (g_bd_holds[pslot(idx)][j].b == b && g_bd_holds[pslot(idx)][j].id == unit_get_serial(b)) { k = j; break; }
        if (g_bd_holds[pslot(idx)][j].t < g_bd_holds[pslot(idx)][k].t) k = j;
    }
    g_bd_holds[pslot(idx)][k].b = b; g_bd_holds[pslot(idx)][k].id = unit_get_serial(b); g_bd_holds[pslot(idx)][k].t = now ? now : 1;
}
// attack.c citizens_safety: a building HOLDING THE GROUND sent its builders to lately - they stay at it, raiders near or
// not (sent back from it each look, they went to and fro between it and the drop site, the player 2026-11-19: "the
// selected citecens (and it grou) get send forth and back betwehen construction sites, never getting done either")
internal int bd_hold_site(ee_player *pl, ee_unit *b) {
    unsigned idx = pslot(player_get_index(pl));
    uint32_t now = game_time();
    for (int j = 0; b && j < BD_HOLD_SITES; j++)
        if (g_bd_holds[idx][j].b == b && g_bd_holds[idx][j].id == unit_get_serial(b) && g_bd_holds[idx][j].t && now >= g_bd_holds[idx][j].t && now - g_bd_holds[idx][j].t < BD_HOLD_KEEP) return 1;
    return 0;
}
enum { BD_PICK_AIRPORT = 1, BD_PICK_HERD, BD_PICK_FOREST, BD_PICK_AIRPORT_FWD };   // build_tick's pick
#define BD_WAIT 60000   // after one is laid no other of its kind until its foundation shows (the builder walks there first: one Settlement was laid three times in 25 s)
// ACROSS THE WATER (work.c): the lands where a foundation of its found no free citizen on its land to build it - the
// ferry (ferry.c) brings citizens there as to free places at mines, with no drop site of its there yet
#define BD_WAIT_LANDS 8
#define BD_FOREST_IDLE 8        // TO THE TREES ACROSS: idle citizens for a Settlement by trees across the water
#define BD_FOREST_EVERY 60000
internal struct { uint32_t t; int n; unsigned land[BD_WAIT_LANDS]; ivec2 at[BD_WAIT_LANDS]; } g_bd_wait[PLAYER_SLOTS];
internal int bd_waits(unsigned idx, unsigned land, ivec2 *at) {
    uint32_t now = game_time();
    if (!g_bd_wait[pslot(idx)].t || now < g_bd_wait[pslot(idx)].t || now - g_bd_wait[pslot(idx)].t > 3 * BD_EVERY) return 0;
    for (int k = 0; k < g_bd_wait[pslot(idx)].n; k++) if (g_bd_wait[pslot(idx)].land[k] == land) { if (at) *at = g_bd_wait[pslot(idx)].at[k]; return 1; }
    return 0;
}
internal int bd_citizen_on(ee_player *pl, unsigned land) {   // a citizen of its stands on that land
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (td && unit_alive(u) && unit_on_map(u) && is_citizen_type(unit_type_get_id(td)) && area_id(unit_get_tile(u), 2) == land) return 1;
    }
    return 0;
}
internal int bd_builder_free(ee_player *pl, unsigned land) {   // a citizen on that land the game's placement may take (hook_pick_builder's)
    FOR_PLAYER_UNITS(u, pl)
        if (is_citizen_type(unit_type_id(u)) && (citizen_free(u, 0) || citizen_free(u, 1)) && cl_may(u, CLP_ROUTINE, CLW_BUILD) && area_id(unit_get_tile(u), 2) == land) return 1;
    return 0;
}
internal struct bd_st {
    uint32_t claim_t; unsigned claims;   // A CLAIM: the last one, how many
    unsigned mines_short_laid;   // MINES SHORT: buildings laid past the savings so
    const char *claim_why; int claim_n[4];   // ... the last look: what held it back; territories nobody holds, quiet, beside a guarded one of its, safe
    struct { int r; uint32_t t; } claim_open[8]; unsigned nclaim_open;   // ... the last claims: territory, when (CLAIMS GOING UP)
    uint32_t watch_t;                    // A WATCH TOWER: the last one
    uint32_t hold_t; unsigned holds, hold_sent;   // HOLDING THE GROUND: the last laid, how many, builders sent
    uint32_t ap_save_t;                  // AN AIRPORT SAVED FOR: since
    unsigned ap_fwds, ap_fwd_none, ap_fwd_taken;   // THE AIRPORTS MOVE UP: laid; looks with the ask and no centre of its nearer; of those: a nearer one's territory has its Airport
    uint32_t gran_ask_t; int gran_room;  // A GRANARY BEFORE THE NEXT: asked since, the granaries with room then
    uint32_t sink_t; unsigned sinks;     // THE WOOD SINK: the same
    uint32_t temple_t; unsigned temples; // TEMPLES OVER ITS BUILDINGS: the last look, how many laid
    uint32_t house_t; unsigned houses; ivec2 house_at;   // THE MORALE'S HOUSES: the same, and where the last was laid
    uint32_t herd_t; unsigned herds;     // A HERD'S SETTLEMENT: the last laid, how many
    uint32_t food_t; unsigned foods; int patches, patches_drop, fherds, fherds_drop;   // FOOD FIRST: the last laid, how many; the last look's patches and herds, those with a drop site
    uint32_t forest_t; unsigned forests; int forest_n[3]; unsigned forest_nospot;   // TO THE TREES ACROSS: the last look, how many laid; the last look's territories on a land with no drop site of its, with a tree, out of danger; no spot found
    uint32_t fdock_t; unsigned fdocks;   // A FISHING DOCK: the same
    uint32_t t, log_t, laid_t[6];   // laid_t: the last granary, Settlement, tower, research building, production building, Airport laid (BD_WAIT)
    int laid_type[6];               // ... and its type
    unsigned sent, fields, granaries, settlements, towers, research, production, refused, no_spot, walls, across, buried;   // buried: A FOUNDATION UNDER A BUILDING taken down   // walls: builders sent to unfinished wall pieces
    unsigned farm_wait, farm_nowood, farm_extra;   // FARMS PAID FIRST: builders not sent for want of the wood, let go for it, let go as a field's second
    int open, lost_ground, mines, mines_drop, mines_guard;   // the last look: unfinished buildings, those of them LEFT ON LOST GROUND; mines in reach, those with a drop site, with a defence
} g_bd[PLAYER_SLOTS];
// founding.c: a place settled on - its Town Center laid at the next tick, not up to BD_EVERY later
internal void bd_look_now(unsigned idx) { g_bd[pslot(idx)].t = 0; }
// a herd's living grown animals (A HERD'S SETTLEMENT: more than HERDS KEPT leaves, one to hunt)
internal int bd_herd_grown(ee_herd *h) {
    ee_unit **b = herd_get_members_begin(h), **e = herd_get_members_end(h);
    int n = 0;
    for (ee_unit **m = b; b && m < e && m - b < 256; m++) n += *m && unit_alive(*m) && unit_on_map(*m) && unit_get_scale(*m) >= 1.0f;
    return n;
}
// an animal worth a Settlement: grown, to eat, of a herd with one to hunt beyond what HERDS KEPT leaves
internal int bd_game(ee_unit *a, ee_unit_type *td) {
    ee_player *o = unit_get_owner(a);
    if (!o || player_get_index(o) != 0 || unit_type_get_family(td) != KIND_ANIMAL || unit_get_resource(a) != 2 ||
        !unit_alive(a) || unit_get_scale(a) < 1.0f || food_fierce(unit_type_get_id(td))) return 0;
    ee_herd *h = unit_get_herd(a);
    return h && bd_herd_grown(h) > g_herd_keep;
}
// FOOD FIRST (the player 2026-12-19, asked whether the AI should get at more food before the Copper Age: "yes, im very
// agresses with food expansion across the map that early"): a bush feeds 6 citizens, and the AI worked the 2 to 5
// patches in and beside the territories it held - 22 citizens on food of 40 wanted at minute 30 on Continental, 12 of
// 33 on Plains, while its first 800 wood went to a Temple, a Barracks, a tower and the mines' Settlements. Before farms
// every berry patch on its own side of the map gets a Settlement, the nearest to its base first, then every herd with
// an animal to hunt. Its own side: 1.3 times nearer to its base than to any other player's Town Center or Capitol -
// a drop site beside theirs cost 10 to 25 citizens an AI, killed by the citizens there. On its base's land, quiet,
// with nobody else's building, BD_FOOD_FAR at most; its citizens may work there then (work.c THE FIRST AGES' GROUND).
// As many as the citizens wanted on food fill and BD_FOOD_AHEAD more.
// Returns 1: one is due at *at (*herd: by a herd), 2: none now, but the wood stays for the patches left, else 0.
// MEASURED (4 AIs on large maps from epoch 0, 120 minutes, seeds 709-726 not used while it was tuned, 72 AIs a map, with
// it against without): on Plains the Copper Age at minute 48.8 (50.2), the Bronze Age reached by 58 (44), 78 citizens at
// minute 60 (74), 7% more income by 90; on Continental no difference (47.1 and 46.7, 64 and 61, 101 and 100); on Small
// Islands (12 AIs only) the Copper Age at 49.3 (52.6). 2 to 4 more dead an AI by minute 60. With room (the player, the
// same day: "you only testing on packed maps? ... tuning expanmsion only makes sence for situation where the ai can
// expand"; Gigantic, seeds 801-806, 24 AIs a map): the Copper Age at 42.4 (45.5) on Continental and 47.2 (51.2) on
// Plains, at minute 60 119 citizens (106) and 85 (75) and 8 - 10% more income, no more dead. Not for more berries: the
// game's scripts lay as many on every size (2 a start, on Continental a third and 2 between them). While tuning (few games each):
// the berries alone gained nothing (2 or 3 patches a side), nor did morale Houses kept back until the farms.
internal int bd_food_ground(struct tv_st *s, unsigned idx, ivec2 p, ivec2 home, const ivec2 *rival, int nriv) {
    for (int j = 0; j < nriv; j++) if (ivec2_dist2(p, rival[j]) * 10 < ivec2_dist2(p, home) * 17) return 0;
    if (wk_site_cost(s, idx, p)) return 1;
    unsigned r = ter_near(p.x, p.y);
    return !tv_ally_site(idx, p) && area_id(p, 2) == area_id(home, 2) && ivec2_dist2(p, home) <= BD_FOOD_FAR * BD_FOOD_FAR &&
           r < (unsigned)s->n && !g_ter.t[r].water && s->t[r].state == TV_QUIET && !s->t[r].ebld && !s->t[r].abld;
}
internal int bd_noroom(unsigned idx, ivec2 p, uint32_t now);
internal int bd_food_first(ee_player *pl, unsigned idx, struct tv_st *s, uint32_t now, ivec2 home, const ivec2 *dsite, int nds, ivec2 *at, int *herd) {
    struct bd_st *b = &g_bd[pslot(idx)];
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, nriv = 0, best = 0x7FFFFFFF;
    static ivec2 *rival;
    for (int i = 1; i <= PLAYERS_MAX; i++) {
        ee_player *o = i == (int)idx ? NULL : game_player(i);
        FOR_PLAYER_UNITS(u, o) {
            int t = unit_type_id(u);
            if ((t == UT(B_CAPITOL) || t == UT(B_TOWN_CENTER)) && unit_alive(u)) list_add(rival, nriv, unit_get_tile(u));
        }
    }
    *herd = 0;
    b->patches = b->patches_drop = b->fherds = b->fherds_drop = 0;
    for (int k = 0; size && k < g_ter.nsite; k++) {
        if (g_ter.site[k].res != 2) continue;
        ivec2 p = iv2(g_ter.site[k].x, g_ter.site[k].y);
        ee_unit *u = bd_food_ground(s, idx, p, home, rival, nriv) ? wk_tile_site(map, size, p.x, p.y, 2) : NULL;
        if (!u || !explored_by(u, pl)) continue;
        int drop = 0, d = ivec2_dist2(p, home);
        for (int j = 0; j < nds && !drop; j++) drop = ivec2_dist2(dsite[j], p) <= BD_FOOD_DROP * BD_FOOD_DROP;
        b->patches++; b->patches_drop += drop;
        if (drop || d >= best || raiders_near(pl, p, 12) || tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p) || bd_noroom(idx, p, now)) continue;
        best = d; *at = p;
    }
    if (best == 0x7FFFFFFF) {   // its patches served: the herds
        static ee_herd **seen;
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            if (!bd_game(it.u, it.td) || !explored_by(it.u, pl)) continue;
            ee_herd *h = unit_get_herd(it.u);
            int k = 0;
            while (k < b->fherds && seen[k] != h) k++;
            if (k < b->fherds) continue;
            ivec2 p = unit_get_tile(it.u);
            if (!bd_food_ground(s, idx, p, home, rival, nriv)) continue;
            int drop = 0, d = ivec2_dist2(p, home);
            for (int j = 0; j < nds && !drop; j++) drop = ivec2_dist2(dsite[j], p) <= BD_FOOD_HDROP * BD_FOOD_HDROP;
            list_add(seen, b->fherds, h); b->fherds_drop += drop;
            if (drop || d >= best || raiders_near(pl, p, 12) || tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p) || bd_noroom(idx, p, now)) continue;
            best = d; *at = p; *herd = 1;
        }
        if (*herd && b->herd_t && now >= b->herd_t && now - b->herd_t < BD_FOOD_HEVERY) return 0;
    }
    if (best == 0x7FFFFFFF) return 0;
    if (b->patches_drop * WK_PATCH + b->fherds_drop * BD_FOOD_HUNT < g_wk[idx].want[2] + BD_FOOD_AHEAD) return 1;
    return b->patches_drop * WK_PATCH < BD_FOOD_PLACES ? 2 : 0;
}
// a citizen sent to build (as econ.c's field pass does it: a BuildRepair goal, the builder's state, its script told)
internal int sn_holding(unsigned idx, int r, ivec2 *at);   // stations.c: a push of its holds the territory it cleared
internal int bd_send(ee_player *pl, ee_unit *cit, ee_unit *building) {
    if (pc_held(cit)) return 0;   // the player's (THE PLAYER'S ORDERS FIRST, messages.c)
    struct rm_round way;   // A WAY TO IT
    rm_round_unit(&way, player_get_index(pl), building);
    if (!rm_round_walks(&way, unit_get_tile(cit))) return 0;
    void *mem = goal_build_alloc();
    if (!mem) return 0;
    ee_goal *goal = build_goal_init(mem, pl, building, 1);
    unit_assign_goal(cit, goal, 0, 0);
    unit_set_state(cit, 0x1F51);
    ee_unit_type *td = unit_get_type_data(cit);
#ifdef EE_MOD_NATIVE
    unit_type_goal_assigned(td, cit);   // OPENEE64: the same slot by its name (the API's)
#else
    (*(void (__thiscall **)(void *, void *))(unit_type_get_vtable(td) + 0x74))(td, cit);
#endif
    return 1;
}
// WHO BUILDS (no switch. It had one for its measurement, [ai_base] builders_by_work; the player the same day: "is there
// ever a reason to disable builders_by_work ? it seems we colected lots of setting that just keep infirior behavior
// alive in the code taht nobody should use?" - none, so the nearest citizen whatever it does is gone). The player
// 2026-11-27, of the workers the town ring cost: "the ai is very basic when it comes to pulling construction workers,
// it pulls them from mines and fields, wich espacialy early game can cost it dearly"). Two pickers took the citizen
// nearest the place whatever it did: the game's own (unit_mgr_pick_builder: its placement's first builder of every
// building, and build_wall's for each builder of a run) and BUILDERS / WALLS below, which looked at gatherers only -
// a citizen standing with no order beside the foundation was not asked. With this both take the citizen least
// missed: its way to the place in tiles and what it leaves - nothing for one with no order, BDW_WOOD for a
// woodcutter (the pool's work, work.c THE POOL), BDW_FOOD for one on bushes, animals or fish, BDW_STONE for a stone
// miner, BDW_FIELD for a farmer (a field has one: it stands still) and BDW_MINE for a gold or iron miner (a mine's
// six places, the way back) - BDW_SPARE for wood or food off the fields while more citizens are on it than work.c
// wants there (not for mines and fields: the pool fills the mines' places first, so they always have "more than
// wanted" - the first games with the rule for all took as many miners as without, 13.7 against 14.7 an AI in 45
// minutes). A miner or a farmer builds only when nobody else is within 40 tiles' way. Docks and Navy Yards stay the game's pick (its rule
// for the land beside the water); nobody on the place's land: the game's pick too.
// MEASURED 2026-11-27, head-to-head mirrored, `late` Continental map_size 3, 4 AIs from the Stone Age, 45 min, the
// town ring on, 10 games (all ended well), with - without: builders the mod sent, an AI: from fields 0.1 / 12.6, from
// gold and iron 2.4 / 14.6, from stone 0.1 / 4.2, from wood 46.1 / 14.3, with no order 9.2 / 0 (the game's asking
// with it: 40.1 from wood, 6.9 with no order, 0.7 from fields, 0.1 from mines); workers +14.3 (se 12.6), soldiers
// +4.3 (4.1), kills +11.3 (8.6), losses -0.9 (8.1), razed +2.5 (3.9), alive +0.05 (0.05).
#define BDW_WOOD 4
#define BDW_FOOD 14
#define BDW_STONE 20
#define BDW_FIELD 40
#define BDW_MINE 40
#define BDW_SPARE 2
internal struct { unsigned by[2][6], game; } g_bd_whos[PLAYER_SLOTS];   // builders taken, [the game's asking / the mod's own sends][no order, wood, food, stone, a field, gold or iron]; game: left to the game's pick
// what taking citizen u off its work costs, in tiles of way; *kind: g_bd_whos' column
internal int bd_leaves(unsigned idx, ee_unit *u, int *kind) {
    ee_goal *g = unit_get_goal(u);
    ee_unit *site = g && !strcmp(rtti_name(g), "EEUGGather@@") ? goal_get_site(g) : NULL;
    ee_unit_type *sd = site ? unit_get_type_data(site) : NULL;
    int r = 2, k = 2, w = BDW_FOOD;
    if (!g) { *kind = 0; return 0; }
    if (sd && is_field_type(unit_type_get_id(sd))) { k = 4; w = BDW_FIELD; }
    else if (sd && unit_type_get_class_id(sd) == CLS_RESOURCE) {
        int rt = unit_type_get_resource_type(sd);
        if (rt == 3) { r = 3; k = 1; w = BDW_WOOD; } else if (rt == 4) { r = 4; k = 3; w = BDW_STONE; } else if (rt == 5 || rt == 6) { r = rt; k = 5; w = BDW_MINE; }
    }
    if (k <= 2 && g_wk[idx].t && g_wk[idx].have[r] > g_wk[idx].want[r] && w > BDW_SPARE) w = BDW_SPARE;   // wood, food off the fields
    *kind = k;
    return w;
}
// the citizen least missed for a place at p (on `land`: 0 any) of a[] and b[] (b: citizens with no order, asked whether
// the routine may take them) that can walk to the building; its index, *second: it is b's. -1 none - *second -1 then:
// some on the land, all shut off from it by walls or shut gates
internal int bd_who(unsigned idx, ee_unit **a, int na, ee_unit **b, int nb, ee_unit *site, ivec2 p, unsigned land, int *second) {
    int best = -1, kind, shut = 0;
    float bs = 1.0e9f;
    struct rm_round way;
    rm_round_unit(&way, (int)idx, site);
    *second = 0;
    for (int pass = 0; pass < 2; pass++) {
        ee_unit **c = pass ? b : a;
        for (int k = 0, n = pass ? nb : na; k < n; k++) {
            ivec2 q = unit_get_tile(c[k]);
            if ((land && area_id(q, 2) && area_id(q, 2) != land) || (pass && !cl_may(c[k], CLP_ROUTINE, CLW_BUILD))) continue;
            if (!rm_round_walks(&way, q)) { shut = 1; continue; }
            float sc = sqrtf((float)ivec2_dist2(p, q)) + (float)bd_leaves(idx, c[k], &kind);
            if (sc < bs) { bs = sc; best = k; *second = pass; }
        }
    }
    if (best < 0 && shut) *second = -1;
    return best;
}
// IN ITS OWN GROUND: a foundation is begun once no other unit stands on its tiles - its builders wait there for that
// (their script's state BD_STATE_SITE_WAIT), the game asking idle ones to step aside. Builders arriving together push
// each other over the edge, and one of them waiting on those tiles is never asked: all wait for good (planetfall seed 6,
// 2026-12-16: three citizens at their first town from minute 2.5 to the end, one 0.1 tiles in). The game's round that
// takes such a foundation away (0x465C9F) is its computer player's, off for these AIs: the one inside goes to the
// nearest free tile BD_STEP_OFF off it, the others begin, and BUILDERS or the crew sends it back
#define BD_STATE_SITE_WAIT 4012
#define BD_STEP_OFF 2
internal void bd_step_off(unsigned idx, ee_unit **builder, ee_unit **built, int n, uint32_t now) {
    for (int k = 0; k < n; k++) {
        ivec2 lo, hi, p = unit_get_tile(builder[k]), to = iv2(-1, -1);
        if (!built[k] || unit_get_hp(built[k]) > 1 || unit_ai_state_id(builder[k]) != BD_STATE_SITE_WAIT || pc_held(builder[k]) || !unit_footprint(built[k], &lo, &hi) ||
            p.x < lo.x || p.x > hi.x || p.y < lo.y || p.y > hi.y) continue;
        int bd = 0x7FFFFFFF;
        for (int y = lo.y - BD_STEP_OFF; y <= hi.y + BD_STEP_OFF; y++)
            for (int x = lo.x - BD_STEP_OFF; x <= hi.x + BD_STEP_OFF; x++) {
                if (x != lo.x - BD_STEP_OFF && x != hi.x + BD_STEP_OFF && y != lo.y - BD_STEP_OFF && y != hi.y + BD_STEP_OFF) continue;   // the ring
                int d = ivec2_dist2(iv2(x, y), p);
                if (d < bd && area_id(iv2(x, y), 2) == area_id(p, 2) && ld_tile_free(iv2(x, y))) { bd = d; to = iv2(x, y); }
            }
        if (to.x < 0 || !unit_goal(builder[k], goal_move((float)to.x + 0.5f, (float)to.y + 0.5f), 0, 0x1F40)) continue;
        if (g_log) log_locked("# build: P%u at %.1f min: a builder in the ground of its foundation (type %d at %d,%d) steps off to %d,%d\n", idx, now / 60000.0,
                              unit_type_id(built[k]), unit_get_x(built[k]), unit_get_y(built[k]), to.x, to.y);
    }
}
// THE FIRST TOWN'S CREW: with no citizen producer standing, up to BD_FIRST_CREW of the nearest citizens on the first
// town's foundation (the one furthest along) - not one a building as BUILDERS sends, and those at another building of
// its too: nothing else it builds is worth anything before it can train a citizen (the player 2026-12-16: a start with
// under 5 citizens "nearly impossible"). Not where raiders or an enemy tower are by it: HOLDING THE GROUND's
#define BD_FIRST_CREW 5
internal void bd_first_crew(ee_player *pl, unsigned idx, ee_unit **openb, int no, ee_unit **freec, int *nf, ee_unit **idlec, int *nidle) {
    ee_unit *town = NULL;
    for (int i = 0; i < no; i++) {
        int t = unit_type_id(openb[i]);
        if ((t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL)) && (!town || unit_get_hp(openb[i]) > unit_get_hp(town))) town = openb[i];
    }
    if (!town) return;
    ivec2 p = unit_get_tile(town);
    unsigned land = area_id(p, 2);
    if (raiders_known(pl, p, 8) || wk_danger(idx, p)) return;
    for (int has = 0, sent = 0; has + sent < BD_FIRST_CREW; sent++) {
        ee_unit *best = NULL;
        int bd = 0x7FFFFFFF;
        has = -sent;   // those on it, without the ones just sent
        FOR_PLAYER_UNITS(u, pl) {
            if (!is_citizen_type(unit_type_id(u)) || !unit_alive(u) || !unit_on_map(u) || pc_held(u)) continue;
            ee_goal *g = unit_get_goal(u);
            int at_work = g && !strcmp(rtti_name(g), "EEUGBuildRepair@@");
            if (at_work && goal_get_building(g) == town) { has++; continue; }
            if (!at_work && !citizen_free(u, 0) && !citizen_free(u, 1)) continue;
            ivec2 q = unit_get_tile(u);
            int d = ivec2_dist2(q, p);
            if (d < bd && area_id(q, 2) == land && !path_raided(pl, q.x, q.y, p.x, p.y) && cl_may(u, CLP_HOLD, CLW_HOLD)) { bd = d; best = u; }
        }
        if (!best || has + sent >= BD_FIRST_CREW || !cl_take(best, CLP_HOLD, CLW_HOLD, CL_CIT_T) || !bd_send(pl, best, town)) return;
        for (int k = 0; k < *nf; k++) if (freec[k] == best) { freec[k] = freec[--*nf]; break; }
        for (int k = 0; k < *nidle; k++) if (idlec[k] == best) { idlec[k] = idlec[--*nidle]; break; }
    }
}
// A CROWD AT ONE FOUNDATION let go (the player's save of 2026-12-23: 1063 of P5's 1187 citizens on one tower, from before
// engine/foundation_check.c NO BUILDER FOR EACH ONE THAT STOPS): more than BD_CROWD citizens on one unfinished building
// or wall piece stand in each other's way - all but BD_CROWD_KEEP get a move to where they stand, idle there at once,
// and work.c gives them work. The largest crews sent on purpose are a Hospital's
// for the sick (BD_QUAR_CREW 14) and a Wonder's (WB_CREW 12).
internal unsigned g_bd_shut[PLAYER_SLOTS];   // the game's askings for a builder nobody could walk for (the log's)
#define BD_CROWD 20
#define BD_CROWD_KEEP 3
internal void bd_crowd(unsigned idx, ee_unit **open, int n, ee_unit **builder, ee_unit **built, int nb, uint32_t now) {
    if (nb <= BD_CROWD) return;
    for (int i = 0; i < n; i++) {
        int on = 0, kept = 0, freed = 0;
        for (int k = 0; k < nb; k++) on += built[k] == open[i];
        if (on <= BD_CROWD) continue;
        for (int k = 0; k < nb; k++) {
            if (built[k] != open[i] || pc_held(builder[k]) || kept++ < BD_CROWD_KEEP) continue;
            cl_end(builder[k], CLW_HOLD);
            if (!unit_goal(builder[k], goal_move((float)unit_get_x(builder[k]) + 0.5f, (float)unit_get_y(builder[k]) + 0.5f), 0, 0x1F40)) continue;
            built[k] = NULL; freed++;
        }
        if (g_log) log_locked("# build: P%u at %.1f min: %d citizens on one foundation (type %d at %d,%d) - %d let go\n", idx, now / 60000.0, on,
                              unit_type_id(open[i]), unit_get_x(open[i]), unit_get_y(open[i]), freed);
    }
}
internal ee_unit *__thiscall hook_pick_builder(ee_unit_mgr *um, float *pos, int type) {
    ee_player *pl = um ? unit_mgr_get_player(um) : NULL;
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    if (!pl || !pos || is_vanilla(pl) || type == UT(B_DOCK) || type == UT(B_NAVY_YARD)) return unit_mgr_pick_builder(um, pos, type);
    ivec2 p = iv2((int)pos[0], (int)pos[1]);
    unsigned land = area_id(p, 2);
    ee_unit *best = NULL;
    float bs = 1.0e9f;
    int bkind = 0, kind, shut = 0;
    struct rm_round way;   // A WAY TO IT: none sent where it cannot walk
    int half = type_data(type) ? unit_type_get_size(type_data(type)) / 2 : 0;
    rm_round_box(&way, (int)idx, iv2(p.x - half, p.y - half), iv2(p.x + half, p.y + half));
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !is_citizen_type(unit_type_get_id(td)) || !unit_alive(u) || !unit_on_map(u)) continue;
        if (!(citizen_free(u, 0) || citizen_free(u, 1)) || !cl_may(u, CLP_ROUTINE, CLW_BUILD)) continue;   // gathering or with no order, nobody's claim above the routine's
        ivec2 q = unit_get_tile(u);
        if (land && area_id(q, 2) != land) continue;
        if (!rm_round_walks(&way, q)) { shut = 1; continue; }
        float sc = sqrtf((float)ivec2_dist2(p, q)) + (float)bd_leaves(idx, u, &kind);
        if (sc < bs) { bs = sc; best = u; bkind = kind; }
    }
    g_bd_picks[idx]++;
    if (!best && shut) {   // its citizens there are all shut off from it: nobody goes, nothing is laid
        g_bd_nopick[idx]++;
        if (g_log && !(g_bd_shut[idx]++ % 50)) log_locked("# build: P%u at %.1f min: type %d at %d,%d - none of its citizens on that land can walk there (%u such so far)\n",
                                                          idx, game_time() / 60000.0, type, p.x, p.y, g_bd_shut[idx]);
        return NULL;
    }
    if (!best) {
        g_bd_whos[idx].game++;
        best = unit_mgr_pick_builder(um, pos, type);
        g_bd_nopick[idx] += !best;
        return best;
    }
    g_bd_whos[idx].by[0][bkind]++;
    return best;
}
internal void build_install(void) {
    int ok = patch_pick_builder(hook_pick_builder, NULL);
    if (g_log) fprintf(g_log, "# builders: who builds by the work it leaves (the game's pick hooked at %d of 3 calls)\n", ok);
}
// AREA OF EFFECT (the player 2026-11-16: "placement of hospitals and temples is a bit wastefull right now ... overlapp
// does nothing. they should have a minimum distance of their current area of affect"): the reach of its Hospital,
// Temple or University now, in tiles from the middle - the game's circles for them (dbareaeffect's graphics: Hospital
// Range 3 to 7, Temple Range 8 to 16, University Range 8 to 18) by the range upgrades it has researched: the techs
// with an effect on the building itself of kind 2, attribute 0x28 (its area effect swapped for the next one; Temple
// 2051 4060 6061 9060, Hospital 4008 7002 9010 12051, University 4006 6002 8012 10000 13005). 0: none of those.
#define BD_AOE_ATTR 0x28
internal int bd_reach(ee_player *pl, int type) {
    int base = 0, step = 0;
    if (type == UT(B_HOSPITAL)) { base = 3; step = 1; }
    else if (type == UT(B_TEMPLE) || type == UT(B_UNIVERSITY)) { base = 8; step = 2; }
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (!base || !tt) return base;
    int level = 0;
    for (int id = 14; id < G_TECH_IDS; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t && tech_get_researched(t) ? tech_get_data(t) : NULL;
        int ei = d ? tech_data_get_effects(d) : -1;
        if (ei < 0 || ei > 0x5DC) continue;
        ee_epoch_techs *list = epoch_tech_list(ei);
        unsigned n = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
        for (unsigned k = 0; ids && k < n && k < 64; k++) {
            if (ids[k] >= 2000) continue;
            ee_effect *ef = tech_effect(ids[k]);
            if (effect_get_type(ef) == type && effect_get_kind(ef) == 2 && effect_get_attr(ef) == BD_AOE_ATTR) { level++; break; }
        }
    }
    return base + step * level;
}
// the bank pays one of type with what is laid and not paid yet (com) left alone
// A GRANARY BEFORE THE NEXT (garrison.c): 1 lay the next granary; 0 one of its has room inside - garrison.c is asked to
// fill it instead. Asked for BD_GRAN_ASK without the room going (nobody near to send): laid all the same.
#define BD_GRAN_ASK 180000
#define BD_GRAN_PLAIN 3   // its first granaries are laid without it: 8 citizens inside one at minute 15 were a quarter of its workforce
internal int bd_gran_first(struct bd_st *b, unsigned idx, int gran_room, uint32_t now) {
    if (!gran_room) { b->gran_ask_t = 0; return 1; }
    if (!b->gran_ask_t || now < b->gran_ask_t || gran_room != b->gran_room) { b->gran_ask_t = now ? now : 1; b->gran_room = gran_room; }
    if (now - b->gran_ask_t >= BD_GRAN_ASK) { b->gran_ask_t = 0; return 1; }
    g_gu_gran[idx] = now ? now : 1;
    return 0;
}
internal uint32_t g_bd_airport[PLAYER_SLOTS];   // airstrike.c: an Airport asked for, when (AN AIRPORT)
internal int g_bd_airport_n[PLAYER_SLOTS];      // ... how many it wants in all
// THE AIRPORTS MOVE UP ([ai_base] airport_forward, on by the player's call of 2026-11-27 - "yes, turn it on", on the
// measurement below; [autotest] v_airport_forward for the variant players; airstrike.c THE BOMBER'S REACH
// asks: the position of its force that the wing would strike lies beyond its bombers' reach from every Airport of
// its - the place where its force meets the enemy next and the reach given, the place its aircraft's bases move
// towards, airguard.c THE AIR BASES. The player: "a human player moves its airfields forward to reach deeper into
// enemy territory ... the ai's airplanes are all stuck at home since the ai never extends their reach"; AN AIRPORT
// below lays them by its towns, the backland first): while no Airport of its is within that reach of the place, one
// more by the Town Center, Capitol or Settlement of its that is nearest the place, in a territory it holds (the
// backland or a front) and in one that has no Airport of its yet - when that is BD_AP_FWD_GAIN tiles nearer than its
// nearest Airport; none while one goes up. One a territory, as THE SINK's (8 Airports in all at most at first; the
// player 2026-11-27: "make it per territory, elsewhere it stop the ai unnecessarily" - an AI of many towns has 8 by
// them before its front is far, and the sides of the measurement below never came near 8).
// Its aircraft move there by themselves (airguard.c THE AIR BASES).
// MEASURED 2026-11-27, head-to-head mirrored, Continental huge (320 tiles a side) from World War I, air_rich.eeai, 4
// AIs, 90 min, 12 games (all ended well), with it - without: 1.2 Airports moved up an AI (7 looks with no centre
// nearer); the bombers' runs 110.2 / 83.8 with their targets down 47.3 / 36.6, the wing's waves 15.0 / 15.8, bombers
// lost 35.2 / 33.2, the forward Airport's way to the front at its longest tenth 88 / 101 tiles - and the game level:
// soldiers -9.0 (se 9.1), kills -16.8 (22.6), losses +13.3 (14.7), razed -2.1 (10.3), epoch -0.12 (0.09), workers +2.4
// (3.3). Two tries before it: asked for the worth-most target beyond the reach anywhere (60 min, 8 games) 2.4 an AI,
// razed +6.6 (5.5), kills +16.3 (19.4), workers -5.8 (4.0) - Airports towards enemies its force was not at, where no
// aircraft moved; without the shooters' spots (90 min, 12 games) 0.2 an AI - the wing's position in a fight is mostly
// theirs - and soldiers +13.5 (8.7) all the same: what two like sides differ by on this map. More bombing, no gain
// in the game shown: the player's call - on.
// ONE A TERRITORY, measured the same way the same day (8 games, with - without): 0.7 Airports moved up an AI (11 by
// 16 AIs - the "1.2" above counted the picks, those the bank did not pay too; the count is of the laid since), the
// most Airports one AI laid 8 / 7; the runs 102.1 / 109.6 with their targets down 41.9 / 50.6, bombers held at the
// end 9.7 / 15.1; soldiers +11.7 (se 13.0), workers +12.2 (9.5), kills -6.4 (40.1), razed +1.7 (13.1). Both batches,
// 20 games, game by game: targets down +3.0 (se 6.1), runs +12.9 (12.7), bombers lost -0.5 (4.7), bombers held at
// the end -3.1 (1.3) - the first batch's "more bombing" was this map's noise as well. Nothing shown either way.
internal struct { ivec2 at; float reach; uint32_t t; } g_bd_ap_fwd[PLAYER_SLOTS];
internal int g_bd_ap_fwd_on = 0, g_v_bd_ap_fwd = -1;
#define BD_AP_FWD_GAIN 20
internal int bd_pays(ee_player *pl, int type, const int *com) {
    for (int r = 2; r < 7; r++) {
        int c = unit_cost(pl, type, r);
        if (c > 0 && player_get_stock(pl, r) - com[r] < c) return 0;
    }
    return 1;
}
// SCARCE GROUND ([ai_base] compact_build, on for good and the key gone 2026-11-28 (stats.c); the player 2026-11-23: "on larger maps it doesnt matter, there is always more
// space, but one some its a genuine resource the ai shouldnt waste"): on a land of BD_SMALL_LAND open tiles or fewer
// (territory.c's areas of its territories: an AoC planet some 600, an islet) bd_spot takes of its first BD_COMPACT_N
// spots from the nearest ring out the one whose ring of tiles round the footprint has the most that can't be walked -
// buildings, the land's edge, trees, cliffs, a mine - the nearest of equals: the open ground stays in one piece, where
// a granary's 6 x 6 of fields still fits. Before, the nearest spot: houses, Hospitals and towers dotted over a planet's
// middle.
// THE SILO'S FIELDS KEPT (the player 2026-12-09: "the ai also wastes a bit of resources with its silos, it should try
// to build it in places where all nine fields are free, so that the silo and the 8 citezens feed into it are utelized
// fully"): no building of its own onto a place round a granary of its that could still take a field (a Farm the mod
// lays there, the game's Robotic Farms in the Space Age) - on every land now, not only a small one (can_place_open);
// test games, Continental large and the player's save: 6.35 fields a granary of its 8
#define BD_SMALL_LAND 2500
#define BD_COMPACT_N 16
internal struct { ivec2 g[BD_GRANARIES + 8]; int n; } g_bd_gr[PLAYER_SLOTS];   // build_tick: its granaries, going up too
internal int bd_small_land(ivec2 p) {
    unsigned land = area_id(p, 2);
    int open = 0;
    if (!land) return 0;
    for (int r = 0; r < g_ter.n && open <= BD_SMALL_LAND; r++) if (!g_ter.t[r].water && area_id(g_ter.t[r].c, 2) == land) open += g_ter.t[r].area;
    return open <= BD_SMALL_LAND;
}
internal int bd_hug(ee_map *map, int size, ivec2 q, int s) {   // the ring round the footprint q .. q + s - 1: its tiles not to be walked
    int n = 0;
    for (int ty = q.y - 1; ty <= q.y + s; ty++)
        for (int tx = q.x - 1; tx <= q.x + s; tx++)
            if ((tx < q.x || ty < q.y || tx >= q.x + s || ty >= q.y + s) && !rm_tile_ok(map, size, tx, ty)) n++;
    return n;
}
internal int bd_on_field_place(unsigned idx, ivec2 q, int s) {   // the footprint over a place round one of its granaries (a field there already: can_place says no)
    for (int k = 0; k < g_bd_gr[idx].n; k++)
        for (int fx = -2; fx <= 2; fx += 2)
            for (int fy = -2; fy <= 2; fy += 2) {
                int x0 = g_bd_gr[idx].g[k].x + fx, y0 = g_bd_gr[idx].g[k].y + fy;
                if ((fx || fy) && q.x < x0 + 2 && x0 < q.x + s && q.y < y0 + 2 && y0 < q.y + s) return 1;
            }
    return 0;
}
// a spot for a building of `type` r0..r1 tiles from p, nearest first: placeable, on land that is not being lost
// A FOUNDATION UNDER A BUILDING (the player 2026-12-04: "it also has a settlment foundation inside a town center??"):
// the game lays a foundation where an unfinished one stands, and a Settlement filled to a Town Center is a new unit on
// it - P2's Settlement by a mine was laid again on its own Town Center as that one came up (minute 107.7), and another
// AI's on the foundation of a third: both stood at 1 hit point for 20 to 40 minutes, 22 citizens sent to build one
// round the Town Center (the builders' round, HOLDING THE GROUND's idle ones). Its foundation whose footprint
// overlaps another building's - finished, or further along - is taken down: one of its own, or another player's it
// sees standing there. Another's foundation counts for nothing (the player, the same day: "i cant see foundations of
// other players, and thats on purpose, if two player lay a foundation on the same spot tahts fine, the one that start
// building first wins"): only once that one is built on and in sight has it won. Taken up, not destroyed (the
// player 2026-12-08, his Dock over P2's Dock foundation: "the foundation should be gracefully removed in this case, not
// destroyed"): it vanishes and what it was paid comes back (world.c foundation_take_up).
// Under another player's building that is the rule above at work, a log line; under its own it is a fault of its
// planning, a notice.
// The footprints are the game's own record (map.c unit_footprint, the tiles' object lists): exact for any size and
// however a building's position lies on its tiles - a Capitol stands half a tile off its middle, and the footprint
// taken round its position put the fields beside it under it: P2's and P3's two fields by their Capitols were laid
// and taken down 195 times in 54 minutes (the player 2026-12-04: "the selected silo repetatly add and removes field
// foundations"); a wall piece's type size, no footprint, had taken Settlements beside walls down too.
// o on a tile counts against a foundation of pl: a building or fortress standing, pl's own, or
// another's it sees that is built on
internal int bd_covers(ee_player *pl, ee_unit *o) {
    ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
    int fam = td ? unit_type_get_class_id(td) : -1;
    if ((!class_is_building(fam)) || !unit_alive(o)) return 0;
    return unit_get_owner(o) == pl || (unit_get_hp(o) > 1 && seen_by(o, pl));   // another's foundation, or out of its sight: no
}
internal int bd_buried(ee_player *pl, ee_unit *u, ee_unit **over) {
    ivec2 lo, hi;
    int hp = unit_get_hp(u);
    if (!unit_footprint(u, &lo, &hi)) return 0;
    for (int y = lo.y; y <= hi.y; y++)
        for (int x = lo.x; x <= hi.x; x++) {
            ee_tile *t = map_tile_at(x, y);
            for (void *m = t ? tile_get_objects(t) : NULL; m; m = tilenode_get_next(m)) {
                ee_unit *o = tilenode_get_object(m);
                if (o == u || !bd_covers(pl, o)) continue;
                if ((unit_is_built(o)) || unit_get_hp(o) > hp) { *over = o; return 1; }   // finished, or further along
            }
        }
    return 0;
}
// ... and none laid there in the first place: a spot whose tiles hold a building or foundation of its own, or a
// building of another's it sees that is built on (the game's own test passed one on a Town Center's tiles: they lay
// empty for a moment as the Settlement became it; another's foundation is no hindrance - above). q is the corner tile
// lay_foundation takes, the footprint q .. q + size - 1.
internal int bd_overlaps(ee_player *pl, int type, ivec2 q) {
    ee_unit_type *td = type_data(type);
    int s = td && unit_type_get_size(td) > 0 ? unit_type_get_size(td) : 1;
    for (int y = q.y; y < q.y + s; y++)
        for (int x = q.x; x < q.x + s; x++) {
            ee_tile *t = map_tile_at(x, y);
            for (void *m = t ? tile_get_objects(t) : NULL; m; m = tilenode_get_next(m))
                if (bd_covers(pl, tilenode_get_object(m))) return 1;
        }
    return 0;
}
// THE DROP SITES REMEMBERED: a Settlement, Town Center or Capitol of its seen within BD_DMEM_T still counts as a mine's
// drop site - a Settlement filled to a Town Center was gone from its list for a look, and its mine got a new Settlement
// on the same spot (the player's game of 2026-12-04, minute 107.7)
#define BD_DMEM_T 60000
internal struct { int n; struct { ivec2 p; uint32_t t; } *e; } g_bd_dmem[PLAYER_SLOTS];
internal void bd_dmem_update(unsigned idx, const ivec2 *ds, int nds, uint32_t now) {
    typeof(g_bd_dmem[0]) *m = &g_bd_dmem[pslot(idx)];
    int n = 0;
    for (int k = 0; k < m->n; k++) {   // those gone from its list, not yet too old
        if (now < m->e[k].t || now - m->e[k].t >= BD_DMEM_T) continue;
        int there = 0;
        for (int j = 0; j < nds && !there; j++) there = ivec2_eq(ds[j], m->e[k].p);
        if (!there) m->e[n++] = m->e[k];
    }
    for (int j = 0; j < nds && list_room(m->e, n + 1); j++) { m->e[n].p = ds[j]; m->e[n++].t = now; }
    m->n = n;
}
// NO ROOM BY THE MINE: a mine whose Settlement found no spot is passed over for BD_NOROOM_T - the next mine gets its
// turn. Before, the nearest was tried again every look and no other ever was (the player's game of 2026-12-08: P2's
// only metal beyond its home's two mines lay on a hilly island whose ground the game refuses for a building within 3
// tiles of all four - 13 looks "without a spot", the stone and the rest of the island never tried, 50 minutes on
// 13000 food and 8000 wood with nothing to buy them for).
#define BD_NOROOM 16
#define BD_NOROOM_T 300000
internal struct { ivec2 p[BD_NOROOM]; uint32_t t[BD_NOROOM]; } g_bd_noroom[PLAYER_SLOTS];
internal int bd_noroom(unsigned idx, ivec2 p, uint32_t now) {
    for (int k = 0; k < BD_NOROOM; k++)
        if (g_bd_noroom[pslot(idx)].t[k] && now >= g_bd_noroom[pslot(idx)].t[k] && now - g_bd_noroom[pslot(idx)].t[k] < BD_NOROOM_T &&
            g_bd_noroom[pslot(idx)].p[k].x == p.x && g_bd_noroom[pslot(idx)].p[k].y == p.y) return 1;
    return 0;
}
internal void bd_noroom_add(unsigned idx, ivec2 p, uint32_t now) {
    int o = 0;   // the oldest place, or an empty one
    for (int k = 1; k < BD_NOROOM; k++) if (g_bd_noroom[pslot(idx)].t[k] < g_bd_noroom[pslot(idx)].t[o]) o = k;
    g_bd_noroom[pslot(idx)].p[o] = p; g_bd_noroom[pslot(idx)].t[o] = now ? now : 1;
}
internal int bd_spot_on(ee_player *pl, unsigned idx, int type, ivec2 p, int r0, int r1, unsigned land, ivec2 *out) {   // land: on that one only (0: any)
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, sz = type_data(type) ? unit_type_get_size(type_data(type)) : 1;
    int compact = map && !is_field_type(type) && bd_small_land(p), found = 0, best = -1;   // SCARCE GROUND
    if (sz < 1) sz = 1;
    for (int r = r0; r <= r1; r++)
        for (int ax = -r; ax <= r; ax++)
            for (int ay = -r; ay <= r; ay++) {
                ivec2 q = iv2(p.x + ax, p.y + ay);
                if ((abs(ax) != r && abs(ay) != r) || (land && area_id(q, 2) != land) || !can_place_open(pl, type, q) || tv_unsafe(idx, q.x, q.y) || wk_danger(idx, q)) continue;
                if (tv_ally_site(idx, q) && !(type == UT(B_SETTLEMENT) && mr_ground(idx, q, 1))) continue;   // territories.c AN ALLY'S MINES (but by a mine its lord lets it work: ai/mining.c): not by an ally's town (an AI's farms 3 tiles from the ally's Capitol, a Settlement 7 off)
                if (tv_neighbours_at(idx, q)) continue;   // ... A NEIGHBOUR'S GROUND: not on a neighbour's at peace
                if (is_tower_type(type) && tower_crowds(pl, q.x, q.y)) continue;   // defence.c ONE RING AN AREA: towers apart
                if (!is_field_type(type) && bd_overlaps(pl, type, q)) continue;   // A FOUNDATION UNDER A BUILDING: none laid there
                // the town ring's line stays free, as for the packing (the player 2026-12-02: P3's Barracks of minute 80.7
                // on the line planned at 80.1 - the wall "leans on a barracks")
                if (!is_tower_type(type) && ring_blocks(pl, q.x, q.y, sz)) continue;
                if (!compact) { *out = q; return 1; }
                int h = bd_hug(map, size, q, sz);
                if (h > best) { best = h; *out = q; }
                if (++found >= BD_COMPACT_N) return 1;
            }
    return found > 0;
}
internal int bd_spot(ee_player *pl, unsigned idx, int type, ivec2 p, int r0, int r1, ivec2 *out) { return bd_spot_on(pl, idx, type, p, r0, r1, 0, out); }
// THE FIELD LINE's type to lay: the newest the game offers this player now - in Art of Conquest's Space Age the Robotic
// Farm, which farms itself (the player 2026-11-24: Farms were laid where the game no longer let him order one -
// lay_foundation skips the build menu's test); 0: none
internal int bd_field_type(ee_player *pl) {
    for (int k = UT_FIELDS_N - 1; k >= 0; k--) { int t = field_type(k); if (ut_has(t) && prio_buildable(pl, t)) return t; }
    return 0;
}
// TEMPLES OVER ITS BUILDINGS (the player 2026-11-29: "the ai dosnt cover its building in its territories with temples
// properly, it sems stuck with max one temple per territory" - a Temple that reached the territory's place covered the
// territory, however many of its buildings stood outside its reach): a territory wants a Temple while what stands
// where none of its Temples (going up too) reaches is worth a Temple - by the one of them with the most of that worth
// within a Temple's reach (each Temple covers what it can, and stands a reach from the others). No cap a territory,
// the backland too. A Temple's protection keeps the enemy prophets' powers off what it reaches (holy.c THE REFUSED:
// the game drops a cast there). Returns the territory with the most left out (not one being lost; -1 none) and in *at
// the building to lay its Temple by; *out_w the worth left out in it.
// BY THEIR WORTH (the player 2026-11-30: "the ai is still to reluctant with its temples, a single tower is alredy 3
// temples worth of stone, a towncenter 100 wood and 250 food, a full farm hounderd's of wood. all lost alredy to save
// on the small price of a temple"): each building weighs its price to this player now (unit_cost: F+W+S+G+I), a field
// its farmer's too (the player 2026-11-29: "fields should be coverd, alone to secure the citezens on it"), a wall piece
// or a gate its own small price ("wall should get a very low weight but still be considerd (large streches of wall can
// be worth securing)"); a Temple is due from a Temple's own price left out. (Until then every building weighed the
// same, 3 of them wanted: a tower, or a Town Center and a field, left out for good.)
internal int bd_worth(ee_player *pl, int type) {
    static int cache[1024];
    static ee_player *cpl;
    static uint32_t ct;
    if (cpl != pl || ct != game_time()) { memset(cache, 0xFF, sizeof cache); cpl = pl; ct = game_time(); }   // a look's prices
    if (type >= 0 && type < 1024 && cache[type] >= 0) return cache[type];
    int w = 0;
    for (int r = 2; r < 7; r++) w += unit_cost(pl, type, r);
    if (type >= 0 && type < 1024) cache[type] = w;
    return w;
}
// HOSPITALS WHERE THE FIGHTING IS (the player 2026-12-02: "generaly would hospitals on territories that see much fighting
// a good idea i think"): until then a second Hospital came only by THE WOOD SINK, in a quiet territory, never in one
// fought over. Where each player's land soldiers were killed is kept (bd_fight_death, the last BD_HF_N); a held land
// territory counts those of the last BD_HF_WINDOW inside it 2, those in a territory it doesn't hold beside it 1 (its
// border's fights). From BD_HF_MIN it wants a Hospital, by its building nearest the middle of them - not one being
// lost, none with a Hospital (going up too) within BD_HF_NEAR of that building. Returns the territory (-1 none), in
// *at the building, in *lost the count.
#define BD_HF_N 512
#define BD_HF_WINDOW 600000
#define BD_HF_MIN 20          // 10 soldiers lost in it
#define BD_HF_NEAR 16
#define BD_HF_EVERY 10000
#define BD_HF_OPEN 2          // Hospitals going up at a time
internal struct bd_hf { struct { uint32_t t; short x, y; } d[BD_HF_N]; unsigned n; uint32_t look_t; unsigned laid; } g_bd_hf[PLAYER_SLOTS];
internal void bd_fight_death(ee_unit *dead, int v) {
    ee_unit_type *td = dead ? unit_get_type_data(dead) : NULL;
    if (!td || v <= 0 || v >= PLAYER_SLOTS || !unit_on_map(dead) || !tv_own_soldier(td)) return;
    struct bd_hf *h = &g_bd_hf[v];
    unsigned k = h->n++ % BD_HF_N;
    h->d[k].t = game_time(); h->d[k].x = (short)unit_get_x(dead); h->d[k].y = (short)unit_get_y(dead);
}
internal int bd_fought(ee_player *pl, unsigned idx, const struct tv_st *s, uint32_t now, ivec2 *at, int *lost, int *open) {
    static int w[BD_SINK_T], sx[BD_SINK_T], sy[BD_SINK_T], bd[BD_SINK_T];
    static ivec2 b[BD_SINK_T], *hosp;
    struct bd_hf *h = &g_bd_hf[idx];
    int tn = s->n < BD_SINK_T ? s->n : BD_SINK_T, nh = 0, any = 0, br = -1;
    *open = 0;
    for (int r = 0; r < tn; r++) { w[r] = sx[r] = sy[r] = 0; bd[r] = 0x7FFFFFFF; }
    for (unsigned k = 0; k < h->n && k < BD_HF_N; k++) {
        if (now < h->d[k].t || now - h->d[k].t >= BD_HF_WINDOW) continue;
        unsigned r = ter_near(h->d[k].x, h->d[k].y);
        if (r >= (unsigned)tn || g_ter.t[r].water) continue;
        if (s->t[r].role != TVR_NONE) { w[r] += 2; sx[r] += 2 * h->d[k].x; sy[r] += 2 * h->d[k].y; any = 1; continue; }
        for (int j = 0; j < g_ter.t[r].nbn; j++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + j].to;
            if (o < (unsigned)tn && !g_ter.t[o].water && s->t[o].role != TVR_NONE) { w[o]++; sx[o] += h->d[k].x; sy[o] += h->d[k].y; any = 1; }
        }
    }
    if (!any) return -1;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
        int ty = unit_type_get_id(td), cl = unit_type_get_class_id(td);
        if (!class_is_building(cl)) continue;
        int done = unit_is_built(u);
        ivec2 p = unit_get_tile(u);
        if (ty == UT(B_HOSPITAL)) { list_add(hosp, nh, p); *open += !done; }
        unsigned r = ter_near(p.x, p.y);
        if (!done || is_wall(ty) || is_field_type(ty) || r >= (unsigned)tn || w[r] < BD_HF_MIN) continue;
        int d = ivec2_dist2(p, iv2(sx[r] / w[r], sy[r] / w[r]));
        if (d < bd[r]) { bd[r] = d; b[r] = p; }
    }
    for (int r = 0; r < tn; r++) {
        if (w[r] < BD_HF_MIN || bd[r] == 0x7FFFFFFF || s->t[r].state == TV_UNSAFE || (br >= 0 && w[r] <= w[br])) continue;
        int by = 0;
        for (int k = 0; k < nh && !by; k++) by = ivec2_dist2(hosp[k], b[r]) <= BD_HF_NEAR * BD_HF_NEAR;
        if (by || raiders_near(pl, b[r], 12)) continue;   // not under their arms: at the next pause of the fights
        br = r;
    }
    if (br >= 0) { *at = b[br]; *lost = w[br]; }
    return br;
}
internal int bd_temples(ee_player *pl, unsigned idx, const struct tv_st *s, uint32_t now, ivec2 *at, int *out_w) {
    static ivec2 tb_p[BD_TB], *tat;   // its buildings' middles, its Temples'
    static short tb_r[BD_TB];
    static uint8_t tb_out[BD_TB];
    static int tb_w[BD_TB], tb_ord[BD_TB], tb_start[BD_SINK_T + 1], tgt[BD_SINK_T], tgt_n[BD_SINK_T];
    int ntb = 0, nt = 0, tn = s->n < BD_SINK_T ? s->n : BD_SINK_T, reach = bd_reach(pl, UT(B_TEMPLE)), trc = reach * reach;
    int due = bd_worth(pl, UT(B_TEMPLE)), farmer = bd_worth(pl, UT(CITIZEN));
    if (due < 1) due = 1;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
        int ucl = unit_type_get_class_id(td), usz = unit_type_get_size(td), ut = unit_type_get_id(td);
        if (ut == UT(B_TEMPLE)) list_add(tat, nt, iv2(unit_get_x(u) + usz / 2, unit_get_y(u) + usz / 2));
        unsigned r = ter_near(unit_get_x(u), unit_get_y(u));
        if ((class_is_structure(ucl)) && r < (unsigned)tn && ntb < BD_TB) {
            int w = bd_worth(pl, ut) + (is_field_type(ut) ? farmer : 0);
            tb_p[ntb] = iv2(unit_get_x(u) + usz / 2, unit_get_y(u) + usz / 2); tb_r[ntb] = (short)r;
            tb_w[ntb++] = w > 0 ? w : 1;   // BY THEIR WORTH
        }
    }
    for (int i = 0; i < ntb; i++) {
        tb_out[i] = 1;
        for (int j = 0; j < nt && tb_out[i]; j++) tb_out[i] = ivec2_dist2(tat[j], tb_p[i]) >= trc;
    }
    memset(tb_start, 0, (size_t)(tn + 1) * sizeof *tb_start);   // by territory: the pairs only within one
    for (int i = 0; i < ntb; i++) tb_start[tb_r[i] + 1]++;
    for (int r = 0; r < tn; r++) tb_start[r + 1] += tb_start[r];
    for (int r = 0; r < tn; r++) { tgt[r] = -1; tgt_n[r] = 0; }
    for (int i = 0; i < ntb; i++) tb_ord[tb_start[tb_r[i]] + tgt_n[tb_r[i]]++] = i;   // tgt_n as the fill count for now
    for (int r = 0; r < tn; r++) tgt_n[r] = 0;
    for (int r = 0; r < tn; r++)
        for (int a = tb_start[r]; a < tb_start[r + 1]; a++) {
            int i = tb_ord[a];
            if (!tb_out[i]) continue;
            int c = 0;
            for (int b2 = tb_start[r]; b2 < tb_start[r + 1]; b2++) { int j = tb_ord[b2]; if (tb_out[j] && ivec2_dist2(tb_p[i], tb_p[j]) < trc) c += tb_w[j]; }
            if (c > tgt_n[r]) { tgt_n[r] = c; tgt[r] = i; }
        }
    static uint32_t tlog_t[PLAYER_SLOTS];
    if (g_log && g_autotest && (!tlog_t[idx] || now < tlog_t[idx] || now - tlog_t[idx] >= 300000)) {
        tlog_t[idx] = now ? now : 1;
        int ow = 0, all_w = 0, terr = 0;
        for (int i = 0; i < ntb; i++) { all_w += tb_w[i]; ow += tb_out[i] ? tb_w[i] : 0; }
        for (int r = 0; r < tn; r++) terr += tgt_n[r] >= due;
        log_locked("# temples: P%u at %.1f min: %d Temples (reach %d), %d of its buildings' worth %d out of their reach (%d pieces), %d territories with a Temple's price (%d) or more of it\n",
                   idx, now / 60000.0, nt, reach, ow, all_w, ntb, terr, due);
    }
    int br = -1;
    for (int r = 0; r < tn; r++)
        if (tgt[r] >= 0 && tgt_n[r] >= due && !g_ter.t[r].water && s->t[r].state != TV_UNSAFE && (br < 0 || tgt_n[r] > tgt_n[br])) br = r;
    if (br >= 0) { *at = tb_p[tgt[br]]; *out_w = tgt_n[br]; }
    return br;
}
// A HOSPITAL FOR THE SICK (the player 2026-12-02: "the ai just lost a whole army to the plague on its way to a hospital,
// when this happens the ai should request a qurantine center (temple and hospital, usual only hospital is missing) from a
// nerby territory that gets build quickly to be ready once the infected units arive" - his P3: 442 soldiers sick by minute
// 148 around 178,50, its one Hospital 70 tiles off, none cured). stations.c QUARANTINE asks (g_bd_quar: where the soldiers
// stand that no finished Hospital can save in time, how many); here, every look: the Hospital by its nearest finished
// Temple, Settlement, Town Center or Capitol on their land (a Temple up to BD_QUAR_TEMPLE tiles further first: only both
// together do the whole job), not where enemies are, with BD_QUAR_MIN citizens within BD_QUAR_FAR tiles - laid at once,
// whatever else is saved for, and built by the BD_QUAR_CREW nearest of them; then a Temple beside it when none reaches it
// (BD_QUAR_REACH). One the bank can't pay is saved for (the row "research"). The site is where stations.c sends the sick.
#define BD_QUAR_FRESH 15000
#define BD_QUAR_FAR 25
#define BD_QUAR_MIN 2
#define BD_QUAR_CREW 14
#define BD_QUAR_TEMPLE 12
#define BD_QUAR_REACH 9
#define BD_QUAR_ANCHOR 45   // an anchor no further from the sick than this
#define BD_QUAR_NEAR 12     // a Hospital going up this near a wanted one is it
internal struct { uint32_t t, log_t; ivec2 at; int n; ee_unit *site; int id; unsigned laid; int unpaid; } g_bd_quar[PLAYER_SLOTS];
internal int bd_quar_on(unsigned idx, uint32_t now) { return g_bd_quar[idx].t && now >= g_bd_quar[idx].t && now - g_bd_quar[idx].t < BD_QUAR_FRESH; }
// the Hospital going up for them, NULL none (stations.c: where they go)
internal ee_unit *bd_quar_site(unsigned idx) {
    ee_unit *u = g_bd_quar[idx].site;
    return unit_same(u, g_bd_quar[idx].id) && unit_alive(u) && unit_on_map(u) ? u : NULL;
}
internal int bd_quar_crew(unsigned idx, ee_player *pl, ee_unit *site, int want, ee_unit **c, int *n) {   // the nearest free citizens sent, as many as want
    ivec2 p = unit_get_tile(site);
    unsigned land = area_id(p, 2);
    int sent = 0;
    while (sent < want) {
        int b = -1, bd = BD_QUAR_FAR * BD_QUAR_FAR + 1;
        for (int k = 0; k < *n; k++) { ivec2 q = unit_get_tile(c[k]); int d = ivec2_dist2(p, q); if (d < bd && (!land || area_id(q, 2) == land) && !unit_plagued(c[k])) { bd = d; b = k; } }
        if (b < 0) break;
        if (bd_send(pl, c[b], site)) { sent++; g_bd[idx].sent++; }
        c[b] = c[--*n];
    }
    return sent;
}
internal void bd_quarantine(ee_player *pl, unsigned idx, uint32_t now, ee_unit **freec, int *nf, ee_unit **idlec, int *nidle, ee_unit **built, int nbuilt, ee_unit **openb, int no) {
    static const int none[7];
    typeof(&g_bd_quar[0]) q = &g_bd_quar[idx];
    if (now < q->t) memset(q, 0, sizeof *q);
    q->unpaid = 0;
    if (!bd_quar_on(idx, now)) { q->site = NULL; return; }
    int hosp = UT(B_HOSPITAL), tmpl = UT(B_TEMPLE), na = 0, nt = 0;
    unsigned land = area_id(q->at, 2);
    static struct { ivec2 p; int temple; } *a;
    static ivec2 *t;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        int ty = td ? unit_type_get_id(td) : -1;
        if (ty != tmpl && ty != UT(B_SETTLEMENT) && ty != UT(B_TOWN_CENTER) && ty != UT(B_CAPITOL)) continue;
        if (!unit_alive(u) || !unit_on_map(u)) continue;
        ivec2 p = unit_get_tile(u);
        if (ty == tmpl) list_add(t, nt, p);   // going up too
        if (unit_is_built(u) && list_room(a, na + 1) && area_id(q->at, 2) == area_id(p, 2)) { a[na].p = p; a[na++].temple = ty == tmpl; }
    }
    ee_unit *site = bd_quar_site(idx);
    if (site && unit_is_built(site)) site = q->site = NULL;
    for (int i = 0; !site && i < no; i++) {   // one going up there already
        ivec2 p = unit_get_tile(openb[i]);
        if (unit_type_id(openb[i]) == hosp && area_id(p, 2) == land && ivec2_dist2(p, q->at) <= BD_QUAR_ANCHOR * BD_QUAR_ANCHOR) { site = q->site = openb[i]; q->id = unit_get_serial(site); }
    }
    if (!site && ut_has(hosp) && prio_buildable(pl, hosp)) {
        if (!bd_pays(pl, hosp, none)) q->unpaid = hosp + 1;
        for (int tries = 0; !q->unpaid && !site && tries < 8 && na; tries++) {
            int b = -1;
            float bs = 1.0e9f;
            for (int k = 0; k < na; k++) {
                float d = sqrtf((float)ivec2_dist2(a[k].p, q->at)) - (a[k].temple ? (float)BD_QUAR_TEMPLE : 0.0f);
                if (d < bs) { bs = d; b = k; }
            }
            ivec2 p = a[b].p, at;
            a[b] = a[--na];
            if (ivec2_dist2(p, q->at) > BD_QUAR_ANCHOR * BD_QUAR_ANCHOR || raiders_known(pl, p, 8)) continue;
            int hands = 0;
            for (int k = 0; k < *nf; k++) hands += ivec2_dist2(unit_get_tile(freec[k]), p) <= BD_QUAR_FAR * BD_QUAR_FAR;
            for (int k = 0; k < *nidle; k++) hands += ivec2_dist2(unit_get_tile(idlec[k]), p) <= BD_QUAR_FAR * BD_QUAR_FAR;
            if (hands < BD_QUAR_MIN || !bd_spot(pl, idx, hosp, p, 3, BD_PAIR_R + 2, &at)) continue;
            site = lay_foundation(pl, hosp, at.x, at.y);
            if (!site) continue;
            q->site = site; q->id = unit_get_serial(site); q->laid++;
            if (g_log) log_locked("# quarantine: P%u at %.1f min: a Hospital for %d sick soldiers at %d,%d laid at %d,%d (%d citizens near, %u so far)\n", idx, now / 60000.0, q->n, q->at.x, q->at.y, at.x, at.y, hands, q->laid);
        }
        if (!site && g_log && (!q->log_t || now < q->log_t || now - q->log_t >= 60000)) {
            q->log_t = now ? now : 1;
            log_locked("# quarantine: P%u at %.1f min: %d sick soldiers at %d,%d, no Hospital for them - %s\n", idx, now / 60000.0, q->n, q->at.x, q->at.y, q->unpaid ? "not the price" : "no place with citizens near");
        }
    }
    if (!site) return;
    int has = 0;
    for (int k = 0; k < nbuilt; k++) has += built[k] == site;
    if (has < BD_QUAR_CREW && !raiders_known(pl, unit_get_tile(site), 8)) {
        has += bd_quar_crew(idx, pl, site, BD_QUAR_CREW - has, idlec, nidle);
        if (has < BD_QUAR_CREW) bd_quar_crew(idx, pl, site, BD_QUAR_CREW - has, freec, nf);
    }
    // the Temple's half
    ivec2 sp = unit_get_tile(site), at;
    int cov = 0;
    for (int k = 0; k < nt && !cov; k++) cov = ivec2_dist2(t[k], sp) <= BD_QUAR_REACH * BD_QUAR_REACH;
    if (!cov && ut_has(tmpl) && prio_buildable(pl, tmpl) && unit_get_hp(site) > 1 && bd_pays(pl, tmpl, none) && bd_spot(pl, idx, tmpl, sp, 3, BD_PAIR_R, &at)) {
        ee_unit *tu = lay_foundation(pl, tmpl, at.x, at.y);
        if (tu) {
            bd_quar_crew(idx, pl, tu, BD_QUAR_CREW / 2, freec, nf);
            if (g_log) log_locked("# quarantine: P%u at %.1f min: a Temple beside it laid at %d,%d\n", idx, now / 60000.0, at.x, at.y);
        }
    }
}
// REPAIRS (the player 2026-12-02: "i noticed that the ai dosnt repair building at all, i guess thats still missing" - the
// game's repair round does not run with its computer player off): its finished buildings, walls, gates and towers under
// BD_REP_BELOW of their hit points get citizens, the one that lost the most worth first (its price times the share
// lost) - a citizen for each BD_REP_EACH hit points missing, BD_REP_CREW at most, the least missed (bd_who) within
// BD_REP_FAR; all repairs together BD_REP_SHARE of its citizens. Not with enemy soldiers it knows within 8 tiles (the
// game's round neither: attack.c REPAIRS UNDER ATTACK), in an enemy tower's reach, on ground where its citizens don't
// work, or along a way with enemy soldiers on it; a wall
// piece gets one citizen. One where a citizen got nothing done is left alone BD_REP_AGAIN.
// Some repairs cost wood (measured: 93 for 1400 hit points of one building of 2000, two others nothing); with none in the
// bank the citizens stop and go. No look at the bank before: it kept the free ones from being repaired too (early wood 0-40).
// The fields not: their
// farmers.
#define BD_REP_N 256
#define BD_REP_BELOW 0.85f
#define BD_REP_EACH 250
#define BD_REP_CREW 5
#define BD_REP_FAR 45
#define BD_REP_SHARE 1 / 15
#define BD_REP_MIN 2          // ... this many citizens at least
#define BD_REP_SENDS 6        // sent a look
#define BD_REP_AGAIN 60000
internal struct bd_rep { struct { ee_unit *u; int id, hp; uint32_t t; } tried[BD_REP_N]; uint32_t log_t; unsigned sent, danger, nobody, vain; int due; } g_bd_rep[PLAYER_SLOTS];
internal void bd_repairs(ee_player *pl, unsigned idx, const struct tv_st *s, uint32_t now, ee_unit **freec, int *nf, ee_unit **idlec, int *nidle, ee_unit **built, int nbuilt) {
    static struct { ee_unit *u; float w; int miss, wall; } d[BD_REP_N];
    struct bd_rep *z = &g_bd_rep[idx];
    int nd = 0, busy = 0, sends = 0;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
        int cl = unit_type_get_class_id(td), ty = unit_type_get_id(td);
        if ((!class_is_structure(cl)) || is_field_type(ty)) continue;
        if (!unit_is_built(u)) continue;
        int mx = unit_hp_max(u), hp = unit_get_hp(u);
        if (mx <= 0 || hp >= mx) continue;
        for (int k = 0; k < nbuilt; k++) busy += built[k] == u;
        if ((float)hp >= BD_REP_BELOW * (float)mx) continue;
        float w = (float)(bd_worth(pl, ty) + 1) * (float)(mx - hp) / (float)mx;
        int at = nd;
        if (nd == BD_REP_N) {   // full: the least of them goes
            at = 0;
            for (int k = 1; k < nd; k++) if (d[k].w < d[at].w) at = k;
            if (d[at].w >= w) continue;
        } else nd++;
        d[at].u = u; d[at].w = w; d[at].miss = mx - hp; d[at].wall = is_wall(ty);
    }
    z->due = nd;
    int room = workforce(pl) * BD_REP_SHARE;
    if (room < BD_REP_MIN) room = BD_REP_MIN;
    while (nd && sends < BD_REP_SENDS && busy < room && (*nf || *nidle)) {
        int b = 0;
        for (int k = 1; k < nd; k++) if (d[k].w > d[b].w) b = k;
        ee_unit *u = d[b].u;
        int want = d[b].wall ? 1 : 1 + d[b].miss / BD_REP_EACH, has = 0, hp = unit_get_hp(u);
        d[b] = d[--nd];
        if (want > BD_REP_CREW) want = BD_REP_CREW;
        for (int k = 0; k < nbuilt; k++) has += built[k] == u;
        if (has >= want) continue;
        ivec2 p = unit_get_tile(u);
        unsigned pt = ter_near(p.x, p.y);
        if (UT_IN(unit_type_id(u), UT_B_DOCK, UT_B_NAVY_YARD) || (pt != TER_NONE && g_ter.t[pt].water)) {   // a Dock: from the shore beside it
            ivec2 w = p;
            int got = 0;
            for (int r = 1; r <= 6 && !got; r++)
                for (int ax = -r; ax <= r && !got; ax++)
                    for (int ay = -r; ay <= r && !got; ay++) {
                        ivec2 q = iv2(w.x + ax, w.y + ay);
                        unsigned t = ter_near(q.x, q.y);
                        if ((abs(ax) == r || abs(ay) == r) && area_id(q, 2) && t != TER_NONE && !g_ter.t[t].water) { p = q; got = 1; }
                    }
        }
        if (raiders_known(pl, p, 8) || wk_danger(idx, p) || (!wk_cost((struct tv_st *)s, ter_near(p.x, p.y)) && !mr_ground(idx, p, 1))) { z->danger++; continue; }
        int id = unit_get_serial(u), slot = (int)((unsigned)id % BD_REP_N), mine = z->tried[slot].u == u && z->tried[slot].id == id && now >= z->tried[slot].t;
        if (!has && mine && hp <= z->tried[slot].hp && now - z->tried[slot].t < BD_REP_AGAIN) { z->vain++; continue; }
        unsigned land = area_id(p, 2);
        for (; has < want && sends < BD_REP_SENDS && busy < room; has++) {
            int idle_one = 0, bk = bd_who(idx, freec, *nf, idlec, *nidle, u, p, land, &idle_one);
            ee_unit *cit = bk < 0 ? NULL : idle_one ? idlec[bk] : freec[bk];
            if (!cit || ivec2_dist2(unit_get_tile(cit), p) > BD_REP_FAR * BD_REP_FAR || path_raided(pl, unit_get_x(cit), unit_get_y(cit), p.x, p.y)) { z->nobody++; break; }
            if (idle_one) idlec[bk] = idlec[--*nidle]; else freec[bk] = freec[--*nf];
            if (!bd_send(pl, cit, u)) continue;
            z->tried[slot].u = u; z->tried[slot].id = id; z->tried[slot].hp = hp; z->tried[slot].t = now;
            sends++; busy++; z->sent++;
        }
    }
    if (g_log && (!z->log_t || now < z->log_t || now - z->log_t >= 60000)) {
        z->log_t = now ? now : 1;
        log_locked("# repairs: P%u at %.1f min: %d buildings under %.0f%%, %d citizens at repairs (%d at most), %u sent so far | looks at one not repaired: %u in danger, %u nobody near, %u left alone after nothing got done\n",
                   idx, now / 60000.0, z->due, 100.0 * (double)BD_REP_BELOW, busy, room, z->sent, z->danger, z->nobody, z->vain);
    }
}
// THE BASE AT ITS FIRST TOWN (econ.c THE BASE AT THE MAIN TOWN moves it to a finished town only): a Town Center or
// Capitol laid with no other town of its, standing or going up, within BD_BASE_R tiles of the base takes the base at
// once. A sea start's base is where its transports set out, at sea or out in space, and until its Town Center stood
// the defence laid its towers there while the citizens built 40 tiles off (2026-12-06, planetfall: P3's first towers
// at 55,27 and 61,28, its town at 27,61 - their stone spent, no builder ever there), and the build manager's buildings
// went by it.
#define BD_BASE_R 20
internal void bd_base_first(ee_player *pl, ee_build_mgr *bm, unsigned idx, ivec2 at, uint32_t now) {
    ivec2 base = build_mgr_get_base(bm);
    if (build_mgr_has_base(bm) && ivec2_dist2(base, at) <= 3 * 3) return;   // there already (a foundation laid again)
    if (build_mgr_has_base(bm) && base.x >= 0 && base.y >= 0)
        for (struct grid_it it = grid_it_box(base.x, base.y, BD_BASE_R, 1); grid_it_next(&it); ) {
            ivec2 p = unit_get_tile(it.u);
            if (unit_get_owner(it.u) == pl && unit_alive(it.u) && UT_IN(unit_type_get_id(it.td), UT_TOWNS) &&
                ivec2_dist2(p, at) > 3 * 3 && ivec2_dist2(p, base) <= BD_BASE_R * BD_BASE_R) return;   // (not the one just laid)
        }
    build_mgr_set_base_x(bm, at.x);
    build_mgr_set_base_y(bm, at.y);
    if (g_log) log_locked("# base: P%u at %.1f min: base %d,%d with no town within %d tiles - moved to the Town Center laid at %d,%d\n",
                          idx, now / 60000.0, base.x, base.y, BD_BASE_R, at.x, at.y);
}
// SHUT OFF: a foundation not begun that none of its citizens on that land can walk to for BD_SHUT_MS (another's wall
// across the way, a town's ring closed before it) is taken up, its price back - Zheng's tower by its dock at 212,126
// stood at 1 hit point for 25 minutes behind P2's wall, a tile from its builders (the player's save of 2026-12-23).
// A gate shut while enemies are by it opens again within that time
#define BD_SHUT_MS 180000
internal int bd_shut_off(ee_player *pl, unsigned idx, ee_unit *b, uint32_t now) {
    static struct { ee_unit *u; int id; uint32_t t, seen; } *l[PLAYER_SLOTS];
    static int n[PLAYER_SLOTS];
    if (unit_get_hp(b) > 1) return 0;
    struct rm_round way;
    rm_round_unit(&way, (int)idx, b);
    if (!rm_round_shut(&way, pl, unit_get_tile(b))) return 0;
    int k = 0;
    while (k < n[idx] && (l[idx][k].u != b || l[idx][k].id != unit_get_serial(b))) {
        if (now < l[idx][k].seen || now - l[idx][k].seen > 4 * BD_EVERY) l[idx][k] = l[idx][--n[idx]]; else k++;   // gone, or a way since
    }
    if (k == n[idx]) {
        if (!list_room(l[idx], n[idx] + 1)) return 0;
        l[idx][k].u = b; l[idx][k].id = unit_get_serial(b); l[idx][k].t = l[idx][k].seen = now; n[idx]++;
        return 0;
    }
    if (now < l[idx][k].seen || now - l[idx][k].seen > 4 * BD_EVERY) l[idx][k].t = now;
    l[idx][k].seen = now;
    if (now - l[idx][k].t < BD_SHUT_MS) return 0;
    l[idx][k] = l[idx][--n[idx]];
    if (g_log) log_locked("# build: P%u at %.1f min: type %d at %d,%d taken up - none of its citizens on that land could walk to it for %d min\n", idx, now / 60000.0,
                          unit_type_id(b), unit_get_x(b), unit_get_y(b), BD_SHUT_MS / 60000);
    return 1;
}
// a Town Center or Capitol stands, or is laid in land not being lost (A TOWN LOST, below)
internal int bd_town_laid(ee_player *pl, const struct tv_st *s) {
    FOR_PLAYER_UNITS(u, pl) {
        if (!UT_IN(unit_type_id(u), UT_B_TOWN_CENTER, UT_B_CAPITOL) || !unit_alive(u)) continue;
        ivec2 p = unit_get_tile(u);
        unsigned r = ter_near(p.x, p.y);
        if (unit_is_built(u) || r >= (unsigned)s->n || s->t[r].state != TV_UNSAFE) return 1;
    }
    return 0;
}
internal void build_tick(ee_player *pl, ee_resource_mgr *rm, uint32_t now) {
    static ee_unit **freec, **built, **builder, **openb, **openw, **idlec;   // builder: built[]'s citizen   // idlec: citizens with no order (HOLDING THE GROUND - freec has gatherers only)
    static ivec2 *fld, gran[BD_GRANARIES + 8], gres[BD_GRANARIES + 8], *def;   // gres: its granaries, going up too (THE SILO'S FIELDS KEPT)
    static struct { ivec2 p; int cost, town; } *centre;
    static ivec2 *dsite;   // every Settlement, Town Center and Capitol of its, going up too: a mine's drop site (below)
    int nds = 0;
    unsigned idx = pslot(player_get_index(pl));
    struct bd_st *b = &g_bd[idx];
    struct tv_st *s = &g_tv[idx];
    (void)rm;
    if (now < b->t) memset(b, 0, sizeof *b);
    if (b->t && now - b->t < BD_EVERY) return;
    b->t = now ? now : 1;
    if (!s->n || s->version != g_ter.version) return;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    if (!bm || !size) return;
    int ncit = 0, nf = 0, nbuilt = 0, no = 0, nw = 0, nfld = 0, ngran = 0, ngres = 0, ndef = 0, ncen = 0, nidle = 0;
    int nairport = 0, open_airport = 0, nap = 0;
    static ivec2 *app;
    static ivec2 *dock;
    int ndock = 0;
    int gran_room = 0;   // its finished granaries with room inside (A GRANARY BEFORE THE NEXT)
    static ivec2 *house, *prodp;
    int nprod = 0;
    static struct { ivec2 p; int max; } *town;
    int nhouse = 0, ntown = 0, open_house = 0;
    int open_fields = 0, open_gran = 0, open_settle = 0, open_tower = 0, open_prod = 0, open_sink = 0, open_temple = 0, have_rb[3] = { 0, 0, 0 }, lost_ground = 0;
    ivec2 rb_at[3] = { { 0, 0 }, { 0, 0 }, { 0, 0 } };   // where one of each research building is (THE PAIR)
    const int rb[3] = { UT(B_UNIVERSITY), UT(B_HOSPITAL), UT(B_TEMPLE) };
    FOR_PLAYER_UNITS(u, pl) {   // what it has: citizens, foundations, granaries, fields, defences, centres
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
        int t = unit_type_get_id(td), fam = unit_type_get_class_id(td);
        if (is_citizen_type(t)) {
            ncit++;
            ee_goal *g = unit_get_goal(u);
            if (g && !strcmp(rtti_name(g), "EEUGBuildRepair@@")) { if (list_room(built, nbuilt + 1) && list_room(builder, nbuilt + 1)) { builder[nbuilt] = u; built[nbuilt++] = goal_get_building(g); } }
            else if (citizen_free(u, 0) && (!g || !strcmp(rtti_name(g), "EEUGGather@@")) && cl_may(u, CLP_ROUTINE, CLW_BUILD)) list_add(freec, nf, u);
            else if (!g && citizen_free(u, 1) && cl_may(u, CLP_HOLD, CLW_HOLD)) list_add(idlec, nidle, u);   // ORDERS BY PRIORITY (claims.c): none another holds
            continue;
        }
        if (!class_is_building(fam)) continue;
        if (is_wall(t)) {   // its wall pieces going up: WALLS below
            ee_unit *ws = unit_get_physics(u);
            if (ws && !unit_is_built(u)) list_add(openw, nw, u);
            continue;
        }
        ee_unit *st = unit_get_physics(u);
        int done = unit_is_built(u);
        ivec2 p = unit_get_tile(u);
        // LEFT ON LOST GROUND (the player's game 2026-11-18: "p2 never expanded" - its Settlement by a herd and a mine's
        // tower laid across the water in a territory the other AI then settled stood at 1 hp from minute 10 and 31 to the
        // end, and one of each going up at a time held every later Settlement and tower back: none laid for 55 minutes,
        // across the water or at home, 236 citizens idle): a foundation where its citizens don't work (work.c wk_cost 0:
        // another's buildings there, a territory being lost or out of reach) no longer counts as going up. It stays laid,
        // built once the ground is workable again (the builders' care below keeps them off it meanwhile).
        int going = !done && (wk_cost(s, ter_near(p.x, p.y)) || mr_ground(idx, p, 1));   // (a Settlement by its lord's mine: ai/mining.c)
        lost_ground += !done && !going;
        if (t == UT(B_DOCK)) list_add(dock, ndock, p);   // A FISHING DOCK: its docks, going up too
        float rng, att;
        if (is_field_type(t)) { list_add(fld, nfld, p); open_fields += !done; if (done) cg_track_field(idx, u, now); }   // THE FIELD LINE: the game's Robotic Farms too; CLEARING GROUND: its last farmer
        else if (t == UT(B_GRANARY) || t == UT(B_GRANARY_IMPROVED)) { if (done && ngran < BD_GRANARIES + 8) gran[ngran++] = p; if (ngres < BD_GRANARIES + 8) gres[ngres++] = p; open_gran += going; gran_room += done && unit_type_get_garrison_capacity(td) > unit_get_garrisoned(u) && wk_cost(s, ter_near(p.x, p.y)); }
        else if (t == UT(B_SETTLEMENT)) open_settle += going;
        else if (pr_kind(t) >= 0) { open_prod += going; list_add(prodp, nprod, p); }
        open_sink += going && (pr_kind(t) >= 0 || t == rb[0] || t == rb[1] || t == rb[2] || t == UT(B_AIRPORT));
        open_temple += going && t == rb[2];
        if (done && pr_kind(t) >= 0) cg_track(idx, u, now);   // CLEARING GROUND (clearing.c): its last training
        for (int k = 0; k < 3; k++) if (t == rb[k]) { if (!have_rb[k]) rb_at[k] = p; have_rb[k]++; }   // going up counts
        if (t == UT(B_HOUSE)) { list_add(house, nhouse, p); open_house += going; }
        if (done && (t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL)) && list_room(town, ntown + 1)) { town[ntown].p = p; town[ntown++].max = morale_houses(game_variant_index(), t == UT(B_CAPITOL)); }
        if (t == UT(B_AIRPORT)) list_add(app, nap, p);
        nairport += t == UT(B_AIRPORT);   // going up too (29 laid in an hour by the asker's count, which sees the finished ones)
        open_airport += t == UT(B_AIRPORT) && !done;   // LAID, NOT PAID: its foundation shows
        if (is_tower_type(t)) open_tower += going;
        if (is_tower_type(t) || defence_stats(u, &rng, &att)) list_add(def, ndef, p);
        if ((t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || t == UT(B_SETTLEMENT)) && (done || going)) list_add(dsite, nds, p);
        if (done && (t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || t == UT(B_SETTLEMENT)) && list_room(centre, ncen + 1)) {
            centre[ncen].p = p; centre[ncen].town = t != UT(B_SETTLEMENT); centre[ncen++].cost = wk_cost(s, ter_near(p.x, p.y));
        }
        if (!done && st) list_add(openb, no, u);
    }
    bd_dmem_update(idx, dsite, nds, now);   // THE DROP SITES REMEMBERED (their positions: the list stays this look's)
    for (int k = no - 1; k >= 0; k--) {   // A FOUNDATION UNDER A BUILDING
        ee_unit *ov = NULL;
        if (!bd_buried(pl, openb[k], &ov)) continue;
        ee_unit_type *a = unit_get_type_data(openb[k]), *o = unit_get_type_data(ov);
        ivec2 p = unit_get_tile(openb[k]);
        if (unit_get_owner(ov) == pl)
            notice("a foundation under a building", "P%u's %s at %d,%d lies under its own %s - taken up (ai/build.c bd_buried)", idx, a ? unit_type_get_name(a) : "?", p.x, p.y,
                   o ? unit_type_get_name(o) : "?");
        else if (g_log)
            log_locked("# build: P%u's %s foundation at %d,%d taken up: P%d's %s stands there (built on first)\n", idx, a ? unit_type_get_name(a) : "?", p.x, p.y,
                       unit_owner_index(ov), o ? unit_type_get_name(o) : "?");
        foundation_take_up(openb[k]);
        openb[k] = openb[--no]; b->buried++;
    }
    for (int k = no - 1; k >= 0; k--) if (bd_shut_off(pl, idx, openb[k], now)) { foundation_take_up(openb[k]); openb[k] = openb[--no]; }   // SHUT OFF
    b->open = no; b->lost_ground = lost_ground;
    g_bd_gr[idx].n = ngres; memcpy(g_bd_gr[idx].g, gres, (size_t)ngres * sizeof gres[0]);   // THE SILO'S FIELDS KEPT: the places round them
    int sends = 0, pile = no - open_fields;   // the unfinished that are no fields (a row of new fields is no pile)
    // FARMS PAID FIRST ([ai_base] farm_builders_paid (gone 2026-11-27: always on); the player 2026-11-23: "lots of p3 citezens where bogged down trying
    // to build up a farm witout having the wood. the ai should only send citecens to build a farm once it has the needed
    // wood, and not more than 1 per farm lot"). A field takes its wood when its building starts - laid it has 1 hit
    // point, and its builder stands at it until the wood is there. A granary's 8 came as foundations at once, each got a
    // builder with 28 wood in the bank, and HOLDING THE GROUND sent its idle citizens to the nearest unfinished
    // building, a field: on Plains (seed 3, 50 min) 20-45 citizen-minutes an AI stood at unstarted fields, up to 23 at
    // one. Now a field not started gets its builder only while the wood in stock pays it after those not started that
    // have one, a field has one builder at most whoever sent them (the others let go: a move to where it stands, so it
    // is idle there at once and work.c gives it work - not a halt, which in the middle of a fight crashed the game's
    // land movement, defence.c NO CHASE), one not started whose wood is not there is let go too, and HOLDING THE
    // GROUND sends nobody to a field.
    int fwood = player_get_stock(pl, 3);
    for (int pass = 0; pass < 2; pass++)   // the started first (their wood is paid), then those not started, in order
        for (int i = 0; i < no; i++) {
            int ft = unit_type_id(openb[i]), fcost = unit_cost(pl, ft, 3);   // its own: a Robotic Farm's is another's
            if (!is_field_type(ft) || (unit_get_hp(openb[i]) > 1) != !pass) continue;
            ee_unit *site = field_site(openb[i]);
            int kept = 0;
            for (int k = 0; k < nbuilt; k++) {
                if (built[k] != site && built[k] != openb[i]) continue;
                int go = kept || (pass && fwood < fcost && fcost > 0);
                if (!go) { kept = 1; if (pass) fwood -= fcost; continue; }
                if (pc_held(builder[k])) continue;   // the player's (THE PLAYER'S ORDERS FIRST)
                cl_end(builder[k], CLW_HOLD);
                if (!unit_goal(builder[k], goal_move((float)unit_get_x(builder[k]) + 0.5f, (float)unit_get_y(builder[k]) + 0.5f), 0, 0x1F40)) continue;
                if (kept) b->farm_extra++; else b->farm_nowood++;
                built[k] = NULL;
            }
        }
    bd_crowd(idx, openb, no, builder, built, nbuilt, now);   // A CROWD AT ONE FOUNDATION
    bd_crowd(idx, openw, nw, builder, built, nbuilt, now);
    bd_quarantine(pl, idx, now, freec, &nf, idlec, &nidle, built, nbuilt, openb, no);   // A HOSPITAL FOR THE SICK: before the others' builders
    bd_step_off(idx, builder, built, nbuilt, now);   // IN ITS OWN GROUND
    if (no && !cz_producers(pl)) bd_first_crew(pl, idx, openb, no, freec, &nf, idlec, &nidle);   // THE FIRST TOWN'S CREW
    bd_repairs(pl, idx, s, now, freec, &nf, idlec, &nidle, built, nbuilt);   // REPAIRS
    g_bd_wait[idx].n = 0; g_bd_wait[idx].t = now ? now : 1;
    for (int i = 0; i < no && sends < (pile >= BD_PILE ? 2 * BD_SENDS : BD_SENDS) && (nf || nidle); i++) {   // BUILDERS
        ee_unit *site = field_site(openb[i]);
        // MORE BUILDERS WHEN THEY PILE UP: one citizen a building, as before, while few stand unfinished; 2 a building
        // from BD_PILE of them, 3 from twice that (a field always one) - the player's P4 had 13 to 23 buildings
        // unfinished all through its game with 369 citizens. (3 a building always: twice the builders in the first
        // half hour, 6 soldiers fewer at minute 28 for one of four.)
        int has = 0;
        for (int k = 0; k < nbuilt; k++) has += built[k] == site || built[k] == openb[i];
        ivec2 p = unit_get_tile(openb[i]);
        int ot = unit_type_id(openb[i]), field = is_field_type(ot), fcost = field ? unit_cost(pl, ot, 3) : 0;
        has = has >= (field ? 1 : pile >= 2 * BD_PILE ? 3 : pile >= BD_PILE ? 2 : 1);
        if (has || raiders_known(pl, p, 8) || tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p)) continue;   // remembered raiders too: the site may lie in the fog
        int unpaid = field && unit_get_hp(openb[i]) <= 1;   // FARMS PAID FIRST
        if (unpaid && fcost > 0 && fwood < fcost) { b->farm_wait++; continue; }
        unsigned land = area_id(p, 2);
        int idle_one = 0, wkind = 0, bk = bd_who(idx, freec, nf, idlec, nidle, openb[i], p, land, &idle_one);   // WHO BUILDS: the least missed
        ee_unit *cit = bk < 0 ? NULL : idle_one ? idlec[bk] : freec[bk];
        if (cit) bd_leaves(idx, cit, &wkind);
        // nor along a way with enemy soldiers on it (P2's builders walked through P4's army to a foundation behind
        // it, 36 dead: attack.c citizens_safety)
        if (bk < 0 && !idle_one && land && g_bd_wait[idx].n < BD_WAIT_LANDS) {   // ACROSS THE WATER: nobody of its on that land to build it
            int k = 0;
            while (k < g_bd_wait[idx].n && g_bd_wait[idx].land[k] != land) k++;
            if (k == g_bd_wait[idx].n) { g_bd_wait[idx].land[k] = land; g_bd_wait[idx].at[k] = p; g_bd_wait[idx].n++; }
        }
        if (!cit || path_raided(pl, unit_get_x(cit), unit_get_y(cit), p.x, p.y) || !bd_send(pl, cit, openb[i])) continue;
        if (idle_one) idlec[bk] = idlec[--nidle]; else freec[bk] = freec[--nf];
        g_bd_whos[idx].by[1][wkind]++;
        sends++; b->sent++;
        if (unpaid) fwood -= fcost;
    }
    // HOLDING THE GROUND ([ai_base] hold_ground (gone 2026-11-27: always on); the player 2026-11-19, his game: "both player landed and build
    // settlments, p2 managed to build a tower first, the citezens of p3 just gave up instead of continuing building their
    // outpost, they should try to build their own towers and production buildings, anething is better than stanting
    // around waiting to be cleared off" - P2's soldiers brought down P3's tower going up and went for its Settlement, 4 of
    // its citizens stood idle beside them: BUILDERS sends none where enemy soldiers are within 8 tiles or the territory is
    // being lost, which at home waits for the soldiers' help, and over the water waits to be cleared off). Its idle
    // citizens (no order) with enemy soldiers it knows within BD_HOLD_R, or in a territory where it has seen enemy
    // buildings or soldiers: those of the land with most of them lay, by their middle, a tower if none of its stands or
    // goes up within BD_HOLD_TOWER, else a production building (produce.c's first kind it can build) if none within
    // BD_HOLD_PROD - the nearest spot out of every enemy tower's reach it knows (work.c wk_danger), one every
    // BD_HOLD_EVERY - and build it, BD_HOLD_N of them; nothing to lay: the nearest unfinished building of its there.
    // MEASURED 2026-11-19 (head-to-head, Small Islands large, 4 AIs from epoch 5, 60 min, seeds 1-12 mirrored, 24 games,
    // both sides push_across and fight_production): 203 towers and 107 production buildings laid by the B seats; held
    // at the end islands 1.35 against 1.06, miners off the home island 11.3 against 5.1, drop sites there 5.1 against
    // 3.0, buildings there 10.8 against 6.4, idle citizens 0 against 0.3; soldiers -6.8 (se 5.3), kills +10.4 (9.8),
    // losses +12.0 (9.9), razed +0.2 (0.5). More ground held for more fighting: ON. (Its first run took the idle ones
    // from freec, which holds gatherers only: it never fired, and its numbers - soldiers +4.6, citizens off the home
    // island 23.9 against 17.6 - are what the noise of these 24 games looks like.)
    // ENEMIES ONLY (the player 2026-12-25: "temur is coming in my territory and is building towers, we are at peace"):
    // the territory's buildings are those of players it is at war with (tbld), not a neighbour's at peace (ebld has them
    // too: one idle citizen beside them was enough, five towers in 47 minutes) - and nothing is laid on such a
    // neighbour's ground, an enemy near or not (territories.c A NEIGHBOUR'S GROUND)
    if (nidle) {
        static ee_unit **hc;
        static unsigned *hl;
        int nh = 0;
        for (int k = 0; k < nidle; k++) {   // idle only: those gathering are at work
            ee_unit *u = idlec[k];
            ivec2 q = unit_get_tile(u);
            unsigned r = ter_near(q.x, q.y);
            int hot = raiders_known(pl, q, BD_HOLD_R) || (r < (unsigned)s->n && !g_ter.t[r].water && (s->t[r].tbld > 0 || s->t[r].foe > 0));
            if (hot && area_id(q, 2) && list_room(hc, nh + 1) && list_room(hl, nh + 1)) { hl[nh] = area_id(q, 2); hc[nh++] = u; }
        }
        unsigned land = 0;
        for (int k = 0, bn = 0; k < nh; k++) {   // the land with most of them
            int c = 0;
            for (int j = 0; j < nh; j++) c += hl[j] == hl[k];
            if (c > bn) { bn = c; land = hl[k]; }
        }
        long sx = 0, sy = 0;
        int nl = 0;
        for (int k = 0; k < nh; k++) if (hl[k] == land) { hc[nl] = hc[k]; sx += unit_get_x(hc[k]); sy += unit_get_y(hc[k]); nl++; }
        ee_unit *job = NULL;
        const char *what = NULL;
        if (nl) {
            ivec2 m = iv2((int)(sx / nl), (int)(sy / nl));
            static const int none[7];
            int near_def = 0, near_prod = 0, type = 0;
            for (int j = 0; j < ndef && !near_def; j++) near_def = area_id(def[j], 2) == land && ivec2_dist2(def[j], m) <= BD_HOLD_TOWER * BD_HOLD_TOWER;
            for (int j = 0; j < nprod && !near_prod; j++) near_prod = area_id(prodp[j], 2) == land && ivec2_dist2(prodp[j], m) <= BD_HOLD_PROD * BD_HOLD_PROD;
            int ttype = tower_newest(pl), first = 0, town_first = prio_first_town(pl, ttype, &first);   // THE FIRST TOWN: no tower before it (priority.c)
            if (!town_first && !near_def && ttype && can_build(pl, ttype) && bd_pays(pl, ttype, g_wb_hold[idx])) { type = ttype; what = "a tower"; }   // not from a Wonder's stone (wonder_build.c: 12 such towers took half of 25 minutes' stone)
            else if (!town_first && near_def && !near_prod)
                for (int k = 0; k < PR_NK && !type; k++) {
                    int c = g_ut[PR_KINDS[k]];
                    if (ut_has(c) && can_build(pl, c) && bd_pays(pl, c, none)) { type = c; what = "a production building"; }
                }
            if (type && (!b->hold_t || now < b->hold_t || now - b->hold_t >= BD_HOLD_EVERY)) {
                ivec2 at = iv2(-1, -1);
                for (int d = 2; d <= 10 && at.x < 0; d++)
                    for (int dx = -d; dx <= d && at.x < 0; dx++)
                        for (int dy = -d; dy <= d; dy += (abs(dx) == d ? 1 : 2 * d)) {
                            ivec2 q = iv2(m.x + dx, m.y + dy);
                            if (area_id(q, 2) != land || area_id(q, 1) || wk_danger(idx, q) || tv_ally_site(idx, q) || tv_neighbours_at(idx, q) || !can_place_open(pl, type, q)) continue;   // territories.c AN ALLY'S MINES, A NEIGHBOUR'S GROUND
                            at = q;
                            break;
                        }
                job = at.x >= 0 ? lay_foundation(pl, type, at.x, at.y) : NULL;
                b->hold_t = now ? now : 1;
                if (job) b->holds++;
                if (g_log) log_locked("# build: P%u at %.1f min: holding the ground on land %u - %s (type %d) %s at %d,%d, %d idle citizens there with the enemy near\n", idx, now / 60000.0, land, what, type,
                                      job ? "laid" : "has no spot", at.x, at.y, nl);
            }
            if (!job) {   // nothing to lay: the nearest unfinished building of its on that land, out of enemy towers' reach
                int bd = BD_HOLD_PROD * BD_HOLD_PROD + 1;
                for (int i = 0; i < no; i++) {
                    ivec2 p = unit_get_tile(openb[i]);
                    int d = ivec2_dist2(p, m);
                    if (is_field_type(unit_type_id(openb[i]))) continue;   // FARMS PAID FIRST: no field
                    if (d < bd && area_id(p, 2) == land && !wk_danger(idx, p)) { bd = d; job = openb[i]; }
                }
            }
            if (job) bd_hold_mark(idx, job, now);   // its builders stay at it (attack.c citizens_safety)
            int on = 0;   // BD_HOLD_N on it in all, not a look (the player's save of 2026-12-23: from 3 to 22 on one tower in a minute)
            for (int k = 0; job && k < nbuilt; k++) on += built[k] == job;
            for (int k = 0, sent = on; job && k < nl && sent < BD_HOLD_N; k++)
                if (cl_take(hc[k], CLP_HOLD, CLW_HOLD, CL_CIT_T) && bd_send(pl, hc[k], job)) { sent++; b->hold_sent++; }
        }
    }
    // WALLS: a piece is given its builders by the order that lays its run (the wall manager's build-wall, as a player
    // drags one); a builder who died or was called back left it a foundation for good - the game's round for unfinished
    // foundations is off with its computer player, and the pieces counted as wall (the player 2026-11-15: "red and
    // yellow have holes in their wall with foundations laid, but they never get build"). A builder a stretch: none
    // where a builder works on a piece within BD_WALL_RUN tiles (he goes on along the run: defence.c ALONG THE WALL),
    // BD_WALL_SENDS a look, wall builders at most one in BD_WALL_SHARE of its citizens, the buildings' care (raiders, a
    // territory being lost, enemy towers, a raided way). MORE BUILDERS (the player 2026-12-06, of a wall going up piece
    // by piece: "this slows down construction works in general"): with 4 tiles a stretch and 2 a look a piece waited
    // more than half its time for its first builder. Measured 2026-12-06, Continental huge, 3 AIs from epoch 3, 90 min,
    // 5 seeds each, every piece followed from foundation to finished (a test-only tracker), 4 tiles / 2 a look / no cap
    // - 2 / 6 / one in 8 - 1 / 10 / one in 5: a piece's age 93 / 90 / 85 s, of it waiting for a builder 53 / 45 / 34 s,
    // pieces unfinished at 90 min 244 / 196 / 106; income at 85 min 61191 / 59382 / 60471, soldiers 356 / 328 / 330.
    int wall_builders = 0;
    for (int k = 0; k < nbuilt; k++) { ee_unit_type *kd = built[k] ? unit_get_type_data(built[k]) : NULL; wall_builders += kd && is_wall(unit_type_get_id(kd)); }
    int wall_cap = ncit / BD_WALL_SHARE > BD_WALL_MIN ? ncit / BD_WALL_SHARE : BD_WALL_MIN;
    for (int i = 0, ws = 0; i < nw && ws < BD_WALL_SENDS && wall_builders + ws < wall_cap && (nf || nidle); i++) {
        ivec2 p = unit_get_tile(openw[i]);
        int near_b = 0;
        for (int k = 0; k < nbuilt && !near_b; k++) {
            ee_unit_type *kd = built[k] ? unit_get_type_data(built[k]) : NULL;
            ivec2 q = built[k] ? unit_get_tile(built[k]) : iv2(-1000, -1000);
            near_b = kd && is_wall(unit_type_get_id(kd)) && abs(q.x - p.x) <= BD_WALL_RUN && abs(q.y - p.y) <= BD_WALL_RUN;
        }
        if (near_b || raiders_known(pl, p, 8) || tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p)) continue;
        unsigned land = area_id(p, 2);
        int idle_one = 0, wkind = 0, bk = bd_who(idx, freec, nf, idlec, nidle, openw[i], p, land, &idle_one);   // WHO BUILDS: the least missed
        ee_unit *cit = bk < 0 ? NULL : idle_one ? idlec[bk] : freec[bk];
        if (cit) bd_leaves(idx, cit, &wkind);
        if (!cit || path_raided(pl, unit_get_x(cit), unit_get_y(cit), p.x, p.y) || !bd_send(pl, cit, openw[i])) continue;
        if (idle_one) idlec[bk] = idlec[--nidle]; else freec[bk] = freec[--nf];
        g_bd_whos[idx].by[1][wkind]++;
        if (list_room(built, nbuilt + 1) && list_room(builder, nbuilt + 1)) { builder[nbuilt] = cit; built[nbuilt++] = openw[i]; }   // the stretch has its builder now
        ws++; b->sent++; b->walls++;
    }
    // LAID, NOT PAID: a building laid through the placement is paid when its builder gets there and the foundation
    // shows, a field when its building starts - until then (BD_WAIT at most) the price is this file's to keep: no
    // other building of its takes it, and the row "laid" of the priority list holds it from everybody else (the first
    // look at the research buildings: the University laid at 0.3 min, its 175 wood gone into fields and a tech before
    // the builder arrived - it came 5 to 8 minutes later, with every AI)
    // the Airport has its own slot (5): booked as a tower (2) it held every tower back BD_WAIT, and its price stayed held
    // after its foundation showed, the towers' going-up count not seeing it; wait[5] holds nothing back but its price
    int wait[6], shown[6] = { open_gran, open_settle, open_tower, 0, open_prod, open_airport }, com[7] = { 0 };
    for (int k = 0; k < 6; k++) wait[k] = b->laid_t[k] && now >= b->laid_t[k] && now - b->laid_t[k] < BD_WAIT;
    for (int k = 0; k < 3; k++) if (b->laid_type[3] == rb[k]) shown[3] = have_rb[k];
    for (int k = 0; k < 6; k++)
        if (wait[k] && !shown[k] && b->laid_type[k] > 0) for (int r = 2; r < 7; r++) com[r] += unit_cost(pl, b->laid_type[k], r);
    int fty = bd_field_type(pl);   // the field it lays (THE FIELD LINE); the room for one: a Farm's footprint (the line's are alike)
    for (int r = 2; r < 7 && fty; r++) com[r] += open_fields * unit_cost(pl, fty, r);
    memcpy(g_bd_com[idx], com, sizeof com);
    // AN AIRPORT SAVED FOR (below): asked for and not paid - nothing but fields, research and production buildings is laid
    // meanwhile, BD_AP_SAVE at a stretch and then as long not (from the World War an AI's wood stood between 9 and 369 for
    // 19 minutes, a granary or a Settlement taking each 125 as it came: the wing wanted from minute 18, its first
    // Airport at minute 37)
    int ap_ask = g_bd_airport[idx] && now >= g_bd_airport[idx] && now - g_bd_airport[idx] < 120000 && nairport < g_bd_airport_n[idx] && ut_has(UT(B_AIRPORT)) && prio_buildable(pl, UT(B_AIRPORT));
    int ap_save = 0, ap_norm = ap_ask, ap_fwd = -1;
    if (PV(idx, g_v_bd_ap_fwd, g_bd_ap_fwd_on) && g_bd_ap_fwd[idx].t && now >= g_bd_ap_fwd[idx].t && now - g_bd_ap_fwd[idx].t < 120000 && nap && nap == nairport &&
        !open_airport && ut_has(UT(B_AIRPORT)) && prio_buildable(pl, UT(B_AIRPORT))) {   // THE AIRPORTS MOVE UP
        float nearest = 1.0e9f;
        int taken = 0;
        for (int k = 0; k < nap; k++) { float d = sqrtf((float)ivec2_dist2(app[k], g_bd_ap_fwd[idx].at)); if (d < nearest) nearest = d; }
        if (nearest > g_bd_ap_fwd[idx].reach) {
            static unsigned *apt;   // its Airports' territories: one a territory
            int na = list_room(apt, nap) ? nap : 0;
            for (int k = 0; k < na; k++) apt[k] = ter_near(app[k].x, app[k].y);
            nearest -= (float)BD_AP_FWD_GAIN;
            for (int c = 0; c < ncen; c++) {
                float d = sqrtf((float)ivec2_dist2(centre[c].p, g_bd_ap_fwd[idx].at));
                if ((centre[c].cost != 1 && centre[c].cost != 2) || d >= nearest) continue;
                unsigned r = ter_near(centre[c].p.x, centre[c].p.y);
                int has = 0;
                for (int k = 0; k < na && !has; k++) has = apt[k] == r;
                if (has) { taken++; continue; }
                nearest = d; ap_fwd = c;
            }
            if (ap_fwd < 0 && taken) b->ap_fwd_taken++;
            if (ap_fwd >= 0) ap_ask = 1; else b->ap_fwd_none++;
        }
    }
    if (ap_ask && !bd_pays(pl, UT(B_AIRPORT), com) && workforce(pl) >= g_min_workforce) {
        if (!b->ap_save_t || now < b->ap_save_t || now - b->ap_save_t >= 2 * BD_AP_SAVE) b->ap_save_t = now ? now : 1;
        ap_save = now - b->ap_save_t < BD_AP_SAVE;
    }
    int placed = 0;
    if (fty)   // FIELDS
        for (int g = 0; g < ngran && placed < 2 && open_fields < 4; g++)
            for (int fx = -2; fx <= 2 && placed < 2 && open_fields < 4; fx += 2)
                for (int fy = -2; fy <= 2 && placed < 2 && open_fields < 4; fy += 2) {
                    ivec2 q = iv2(gran[g].x + fx, gran[g].y + fy);
                    int there = !fx && !fy;
                    for (int k = 0; k < nfld && !there; k++) there = fld[k].x == q.x && fld[k].y == q.y;
                    if (there || !can_place(pl, fty, q) || !bd_pays(pl, fty, com) || raiders_near(pl, q, 8) || tv_unsafe(idx, q.x, q.y) || wk_danger(idx, q) || tv_neighbours_at(idx, q)) continue;   // (territories.c A NEIGHBOUR'S GROUND)
                    if (!lay_foundation(pl, fty, q.x, q.y)) continue;
                    list_add(fld, nfld, q);
                    placed++; open_fields++; b->fields++;
                    for (int r = 2; r < 7; r++) com[r] += unit_cost(pl, fty, r);
                }
    int fields_due = 0;   // places round its granaries still without a field that could hold one
    for (int g = 0; g < ngran; g++)
        for (int fx = -2; fx <= 2; fx += 2)
            for (int fy = -2; fy <= 2; fy += 2) {
                ivec2 q = iv2(gran[g].x + fx, gran[g].y + fy);
                int there = !fx && !fy;
                for (int k = 0; k < nfld && !there; k++) there = fld[k].x == q.x && fld[k].y == q.y;
                fields_due += !there && can_place(pl, UT(B_FARM), q) && !tv_neighbours_at(idx, q);
            }
    const char *what = NULL;
    int type = 0, ok = 0;
    // the step that chose type, where that step books its choice (BD_PICK_*): booked once the choice reaches the lay
    // below - A CLAIM takes over a look's choice, and its Airport ask cleared, its herd's clock started, counted the
    // Settlement it never laid
    int pick = 0, claim_r = -1;   // claim_r: a claim's territory, its claim open once its foundation is laid
    // MINES SHORT (work.c; the player 2026-12-09: "the ai is still starving for resoucess, so waiting on walls or
    // soilders when it needs more mines is self defeating"): while its citizens want more places at the mines than all
    // its mines have, a mine's Settlement, the tower a mine across the water gets first and a claim pass the savings
    // for the ring, the towers due and the research (priority.c S_MINES), and the claims go on further below
    // THE FIRST MINES (the expansion's slow start, 2026-12-19: 80 AIs' first mine's Settlement came at minute 24 to 29,
    // its 100 wood held for the gathering research most of the time; Continental's land is all taken by minute 40): so do
    // its first BD_FIRST_MINES drop sites at mines, short of places there or not. With A CLAIM from BD_CLAIM_CITS citizens
    // on instead of min_workforce (40, minute 17), 4 AIs from epoch 8, large maps, the same seeds: Continental (10 games)
    // 79 citizens at minute 25 for 71, 5806 of all resources gathered in the ten minutes to 30 for 5224, 10460 to 40 for
    // 9668, 3.7 territories an AI at 30 for 3.2, the same from 50 on; Small Islands (8 games) 6513 for 6172 to minute 30,
    // later the same; one soldier fewer at 25. From epoch 1 (8 games) no difference but 0.5 territories more at 40. More wood cutters on top (their need times 2): 4 citizens fewer at 50, left out
    int mshort = g_wk[pslot(idx)].mine_short >= BD_MINES_SHORT || (b->mines_drop < BD_FIRST_MINES && workforce(pl) >= BD_FIRST_MINES_CITS), mine_lay = 0;   // mine_lay: what is laid now opens a mine
    ivec2 at = iv2(0, 0);
    // THE GRANARY OF ITS LINE: the Granary, or the Improved Granary once that is the one it may build - in Art of
    // Conquest's Space Age the plain one is no longer to be had (Small Planets 2026-11-23: no granary, no field, every
    // AI with 30-60 citizens idle and none on food from minute 25)
    int gtype = ut_has(UT(B_GRANARY)) && can_build(pl, UT(B_GRANARY)) ? UT(B_GRANARY) : ut_has(UT(B_GRANARY_IMPROVED)) && can_build(pl, UT(B_GRANARY_IMPROVED)) ? UT(B_GRANARY_IMPROVED) : 0;
    ivec2 cen_p = iv2(-1, -1), town_p = iv2(-1, -1);   // CLEARING GROUND (clearing.c): the best centre, the best town - where a want is
    for (int pass = 1; pass <= 3; pass++)
        for (int c = 0; c < ncen; c++)
            if (centre[c].cost == pass) { if (cen_p.x < 0) cen_p = centre[c].p; if (centre[c].town && town_p.x < 0) town_p = centre[c].p; }
    if (!placed && !ap_save && current_epoch(pl) >= FARM_EPOCH && gtype && bd_pays(pl, gtype, com) && !open_gran && !open_fields && !fields_due &&
        ngran < BD_GRANARIES && (!ngran || g_wk[idx].food_short > 0) && !wait[0] && bd_gran_first(b, idx, ngran >= BD_GRAN_PLAIN ? gran_room : 0, now)) {   // A GRANARY: by its centre in the best territory
        // ROOM AS THERE IS: a place for 6 of its 8 fields first; with none while it has no granary at all (a planet of 20
        // x 20 tiles round its town - Small Planets: 1283 looks without a spot by minute 30, food from the bushes only,
        // then none) the one with the most room, 2 fields at least - fewer fields are food, no granary is none
        // ALL EIGHT FIRST (THE SILO'S FIELDS KEPT above): of the places of a territory's price the nearest with room for
        // all 8, the nearest for 6 or 7 only with none - the granary and the 8 farmers it feeds are paid either way
        int broom = 1;
        ivec2 bq = iv2(0, 0);
        for (int pass = 1; pass <= 3 && !type; pass++) {
            int room6 = 0;
            ivec2 q6 = iv2(0, 0);
            for (int c = 0; c < ncen && !type; c++) {
                if (centre[c].cost != pass) continue;
                for (int r = 4; r <= 12 && !type; r++)
                    for (int ax = -r; ax <= r && !type; ax++)
                        for (int ay = -r; ay <= r && !type; ay++) {
                            ivec2 q = iv2(centre[c].p.x + ax, centre[c].p.y + ay);
                            int room = 0;
                            if ((abs(ax) != r && abs(ay) != r) || tv_ally_site(idx, q) || !can_place_open(pl, gtype, q) || raiders_near(pl, q, 12) || tv_unsafe(idx, q.x, q.y) || wk_danger(idx, q)) continue;   // territories.c AN ALLY'S MINES
                            for (int fx = -2; fx <= 2; fx += 2)
                                for (int fy = -2; fy <= 2; fy += 2)
                                    if ((fx || fy) && can_place(pl, UT(B_FARM), iv2(q.x + fx, q.y + fy))) room++;
                            if (room > broom && pass == 1) { broom = room; bq = q; }   // ROOM AS THERE IS: in its best territories
                            if (room >= 6 && !room6) { room6 = room; q6 = q; }
                            if (room < 8) continue;
                            type = gtype; at = q; what = "a granary for the fields";
                        }
            }
            if (!type && room6) { type = gtype; at = q6; what = "a granary for the fields, room for 6 or 7"; }
        }
        if (!type && broom >= 2 && !ngran) { type = gtype; at = bq; what = "a granary for the fields there is room for"; }
        if (!type) { b->no_spot++; if (cen_p.x >= 0) cg_want(idx, gtype, cen_p, 4, 12, 2, 0, now); }   // its 8 fields' places with it
    }
    g_rs_want[idx] = g_bd_quar[idx].unpaid;   // A HOSPITAL FOR THE SICK
    produce_look(pl, idx, now);   // produce.c: the production building its territories ask for
    int saving = 0;   // one it can't pay is saved for (the row "research"): nothing after it in this order meanwhile
    int food_lay = 0, food_herd = 0, farmless = current_epoch(pl) < FARM_EPOCH || end_epoch() < FARM_EPOCH;
    if (farmless && !found_spot(idx, &at) && towns_laid(pl, 0) && ut_has(UT(B_SETTLEMENT)) && prio_buildable(pl, UT(B_SETTLEMENT))) {   // FOOD FIRST
        ivec2 fp = iv2(0, 0);
        int due = bd_food_first(pl, idx, (struct tv_st *)s, now, build_mgr_get_base(bm), dsite, nds, &fp, &food_herd);
        if (due == 2) saving = placed = 1;
        else if (due && !type && !placed && open_settle < BD_FOOD_OPEN && (!b->food_t || now < b->food_t || now - b->food_t >= BD_FOOD_EVERY)) {
            if (!bd_pays(pl, UT(B_SETTLEMENT), com)) { g_rs_want[idx] = UT(B_SETTLEMENT) + 1; saving = placed = 1; }
            else if (bd_spot(pl, idx, UT(B_SETTLEMENT), fp, 2, 5, &at)) { type = UT(B_SETTLEMENT); what = food_herd ? "food first: a Settlement by a herd" : "food first: a Settlement by berries"; food_lay = 1; }
            else { b->no_spot++; bd_noroom_add(idx, fp, now); }
        }
    }
    int arms = arms_on(idx) && current_epoch(pl) >= FARM_EPOCH;   // ARMS BEFORE THE UNIVERSITY (priority.c)
    int uni_now = arms && !g_pr[idx].uni_late;   // the University out of the stock it starts with: first while no look found the stock short of it
    if (uni_now && !type && !placed && !saving && !wait[3] && !bd_pays(pl, rb[0], com)) uni_now = 0, g_pr[idx].uni_late = 1;
    for (int o = 0; o < 4 && !type && !placed && !saving; o++) {   // THE RESEARCH BUILDINGS - and its first production buildings, before the University from the Copper Age, after it earlier
        int k = arms && !uni_now && o < 2 ? 1 - o : o;
        if (k == 1) {
            if (wait[4] || open_prod) { saving = arms && g_pr[idx].range_due; continue; }   // the Barracks going up: the Archery Range is next
            if (!g_pr[idx].type || !g_pr[idx].first) { saving = arms && g_pr[idx].range_due; continue; }   // no place for the first one yet: the University waits all the same
            if (!bd_pays(pl, g_pr[idx].type, com)) { g_rs_want[idx] = g_pr[idx].type + 1; saving = 1; continue; }
            if (bd_spot(pl, idx, g_pr[idx].type, g_pr[idx].at, 3, 10, &at)) { type = g_pr[idx].type; what = g_pr[idx].why; } else { b->no_spot++; cg_want(idx, g_pr[idx].type, g_pr[idx].at, 3, 10, 0, 1, now); }
            continue;
        }
        int j = k == 0 ? 0 : k == 2 ? 2 : 1;   // the Temple before the Hospital (THE TEMPLE FIRST)
        if (wait[3] || have_rb[j] || !ut_has(rb[j]) || !prio_buildable(pl, rb[j])) continue;
        if (!bd_pays(pl, rb[j], com)) { g_rs_want[idx] = rb[j] + 1; saving = 1; continue; }
        // THE PAIR (the player 2026-11-16: "some asurance that atleast one hospital overlaps with a temple would be
        // good"): a Hospital keeps the plague's sick alive, a Temple keeps them from infecting others - stations.c's
        // QUARANTINE stands them beside a Hospital on the side of a Temple that reaches there. Its first Hospital goes
        // beside a Temple of its, its first Temple beside a Hospital (whichever comes second), BD_PAIR_R tiles at most:
        // the Temple's reach (8 from its edge) then covers the Hospital's side toward it. The wood sink's others keep
        // their reach apart (AREA OF EFFECT); no spot there: by a town as before.
        int other = j == 1 ? 2 : j == 2 ? 1 : -1;
        if (other > 0 && have_rb[other] && bd_spot(pl, idx, rb[j], rb_at[other], 3, BD_PAIR_R, &at)) { type = rb[j]; what = j == 2 ? "a Temple beside its Hospital" : "a Hospital beside its Temple"; }
        for (int pass = 1; pass <= 3 && !type; pass++)
            for (int c = 0; c < ncen && !type; c++)
                if (centre[c].town && centre[c].cost == pass && bd_spot(pl, idx, rb[j], centre[c].p, 4, 10, &at)) { type = rb[j]; what = j == 2 ? "a Temple" : j ? "a Hospital" : "a University"; }
        if (!type) { b->no_spot++; if (town_p.x >= 0) cg_want(idx, rb[j], town_p, 4, 10, 0, 1, now); }
    }
    if (!type && !placed && g_pr[idx].type && !g_pr[idx].first && !wait[4] && !open_prod && bd_pays(pl, g_pr[idx].type, com)) {   // PRODUCTION
        if (bd_spot(pl, idx, g_pr[idx].type, g_pr[idx].at, 3, 10, &at)) { type = g_pr[idx].type; what = g_pr[idx].why; } else { b->no_spot++; cg_want(idx, g_pr[idx].type, g_pr[idx].at, 3, 10, 0, 1, now); }
    }
    // AN AIRPORT (airstrike.c af_train asks: the wing it wants has too few): by a Town Center or Capitol in a territory it
    // holds, backland first
    if (!type && !placed && ap_ask && !wait[4] && !open_prod && bd_pays(pl, UT(B_AIRPORT), com)) {
        if (ap_fwd >= 0 && bd_spot(pl, idx, UT(B_AIRPORT), centre[ap_fwd].p, 5, 16, &at)) { type = UT(B_AIRPORT); what = "an Airport nearer where its force meets the enemy"; pick = BD_PICK_AIRPORT_FWD; }   // THE AIRPORTS MOVE UP
        for (int pass = 1; pass <= 2 && !type && ap_norm; pass++)
            for (int c = 0; c < ncen && !type; c++)
                if (centre[c].town && centre[c].cost == pass && bd_spot(pl, idx, UT(B_AIRPORT), centre[c].p, 5, 16, &at)) { type = UT(B_AIRPORT); what = "an Airport for the bombers' wing"; pick = BD_PICK_AIRPORT; }
        if (!type) { b->no_spot++; if (town_p.x >= 0) cg_want(idx, UT(B_AIRPORT), town_p, 5, 16, 0, 1, now); }
    }
    cg_clear(pl, idx, now);   // CLEARING GROUND (clearing.c): a want unmet long enough gets its ground
    if (ap_save && !type) placed = 1;   // AN AIRPORT SAVED FOR: nothing after it
    if (ap_save && !type && !g_rs_want[idx]) g_rs_want[idx] = UT(B_AIRPORT) + 1;   // ... and its price held from every other spender (priority.c's row "research": the docks' towers, the training)
    if (!type && !placed && !g_rs_want[idx] && tele_saving(idx, now)) { g_rs_want[idx] = UT(B_TELEPORTER) + 1; placed = 1; }   // THE TELEPORTER SAVED FOR (teleporter.c): as the Airport
    b->mines = b->mines_drop = b->mines_guard = 0;
    {   // A MINE'S SETTLEMENT, A MINE'S TOWER: the cheapest territory's first, then the nearest to the base
        ivec2 base = build_mgr_get_base(bm), sp = iv2(0, 0), tp = iv2(0, 0);
        int sbest = 0x7FFFFFFF, tbest = 0x7FFFFFFF, ttype = tower_newest(pl), smetal = 0, snear = 0, tfirst = 0;   // tfirst: the tower is its mine's first (TOWER FIRST), no Settlement before it
        // A TOWER IN REACH: one the game lets it build now (its price in the bank: can_build), or stone coming in - the
        // game's towers are paid in stone alone. P2 of the player's game of 2026-12-08 had neither from minute 16 to 130
        // (no stone mine at home): every mine across the water waited for its tower, none got a Settlement.
        int treach = ttype || !g_wk[pslot(idx)].t || g_wk[pslot(idx)].have[4] > 0;
        drops_cached(pl);
        for (int k = 0; k < g_ter.nsite; k++) {
            int r = g_ter.site[k].res;
            ivec2 p = iv2(g_ter.site[k].x, g_ter.site[k].y);
            if (r < 4 || r > 6) continue;
            int c = wk_site_cost((struct tv_st *)s, idx, p);   // territories.c AN ALLY'S MINES
            ee_unit *m = c ? wk_tile_site(map, size, p.x, p.y, r) : NULL;
            if (!m || !explored_by(m, pl)) continue;
            b->mines++;
            // its own count, not sites.c's cache of 64 drop sites (granaries among them): past 64 a Settlement just laid
            // was never seen and the mine got the next one - twenty round one mine, 303 laid (the player's game of 2026-11-15)
            int guard = 0, score = c * 1000000 + ivec2_dist2(p, base), has_drop = 0;
            // gold and iron: a Settlement right beside the mine, a tile's gap at most (the player 2026-11-15: "a settlemnt a
            // fe wtiles close isnt good enough for iron and gold, they deserve a settlent directly beside them with
            // maximal one tile gap") - one a few tiles off no longer counts as theirs; stone as before
            int dr = r >= 5 ? BD_DROP_METAL : BD_DROP;
            for (int j = 0; j < nds && !has_drop; j++) has_drop = ivec2_dist2(dsite[j], p) <= dr * dr + (r >= 5 ? 1 : 0);
            for (int j = 0; j < g_bd_dmem[idx].n && !has_drop; j++) has_drop = ivec2_dist2(g_bd_dmem[idx].e[j].p, p) <= dr * dr + (r >= 5 ? 1 : 0);   // THE DROP SITES REMEMBERED
            for (int j = 0; j < ndef && !guard; j++) guard = abs(def[j].x - p.x) <= BD_GUARD && abs(def[j].y - p.y) <= BD_GUARD;
            b->mines_drop += has_drop; b->mines_guard += guard;
            if (raiders_near(pl, p, 12) || tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p)) continue;   // not a mine under an enemy tower it has seen
            // TOWER FIRST across the water (c 5 or 10: work.c ACROSS THE WATER; the player 2026-11-14: "the citezens
            // imediatly start building a tower ... than a towncenter"): its mine gets its tower before its Settlement -
            // with a TOWER IN REACH: else the Settlement first, or the stone across the water that would pay for the tower
            // is never fetched
            if ((c == 5 || c == 10) && !guard && treach) { if (score < tbest) { tbest = score; tp = p; tfirst = !has_drop; } }
            else if (!has_drop) {
                if (score < sbest && !bd_noroom(idx, p, now)) {
                    sbest = score; sp = p; smetal = r >= 5;
                    snear = 0;   // a drop site within BD_DROP: one laid further off for want of room beside it (below)
                    for (int j = 0; j < nds && !snear; j++) snear = ivec2_dist2(dsite[j], p) <= BD_DROP * BD_DROP;
                    for (int j = 0; j < g_bd_dmem[idx].n && !snear; j++) snear = ivec2_dist2(g_bd_dmem[idx].e[j].p, p) <= BD_DROP * BD_DROP;
                }
            }
            else if (!guard && score < tbest && !mr_open(idx, p) && !ring_holds(idx, p.x, p.y)) { tbest = score; tp = p; tfirst = 0; }   // defence.c ONE RING AN AREA: a laid ring holds it
        }
        // THE FIRST TOWN (priority.c; the player 2026-12-05, a nomad start at sea): with no Town Center or Capitol, standing
        // or laid, nothing trains a citizen - the drop site is a Capitol then (first_town_type), as cheap as a Settlement in
        // the game's data (100 wood) and a producer once built, where a Settlement needs 5 citizens used up (garrison.c NO PRODUCER:
        // the way left when none can be laid)
        // THE FOUNDING (founding.c: at sea, on foot, a town lost): the place it settled on, looked at, in place of the nearest
        // mine - that one only once a founding found no place on any land it reached
        ivec2 ssp;
        int sea = found_spot(idx, &ssp), ft = first_town_type(pl);
        // A TOWN LOST (the player 2026-12-26: Temur, its last town lost, laid the next two by a mine in the land the enemy
        // stood in, at minutes 175 and 182 - neither was ever built): with land of its own left the town goes up again by a drop site in a
        // quiet territory of its, the backland first, the one with the most buildings - not only by a mine without a
        // Settlement. One laid in land being lost does not count as laid
        if (!type && !placed && !sea && ncen > 0 && !wait[1] && ut_has(ft) && !bd_town_laid(pl, s) && can_build(pl, ft) && bd_pays(pl, ft, com)) {
            int cb = -1, cs = 0;
            for (int c = 0; c < ncen; c++) {
                unsigned r = ter_near(centre[c].p.x, centre[c].p.y);
                if (centre[c].cost < 1 || centre[c].cost > 3 || r >= (unsigned)s->n || s->t[r].state != TV_QUIET || raiders_near(pl, centre[c].p, 12) || bd_noroom(idx, centre[c].p, now)) continue;
                int sc = (4 - centre[c].cost) * 10000 + s->t[r].bld;
                if (sc > cs) { cs = sc; cb = c; }
            }
            if (cb >= 0) {
                if (bd_spot(pl, idx, ft, centre[cb].p, 3, 14, &at)) { type = ft; what = "the town lost, again in a quiet territory"; }
                else { b->no_spot++; bd_noroom_add(idx, centre[cb].p, now); }
            }
        }
        if (!type && !placed && (sbest < 0x7FFFFFFF || sea) && !wait[1] && ut_has(ft) && !towns_laid(pl, 0) && can_build(pl, ft) && bd_pays(pl, ft, com)) {
            if (bd_spot_on(pl, idx, ft, sea ? ssp : sp, 2, sea ? BD_SEA_R : 6, sea ? found_land_at(ssp.x, ssp.y, 1) : 0, &at)) { type = ft; what = sea ? "the first town at the place the founding settled on" : "the first town by a mine (no citizen producer)"; } else { b->no_spot++; if (sea) found_no_room(idx); }
        }
        // A TOWN OF ITS OWN (founding.c): a party of the founding settled on a place of its own - its Town Center there
        ivec2 own;
        if (!type && !placed && !wait[1] && ut_has(UT(B_TOWN_CENTER)) && can_build(pl, UT(B_TOWN_CENTER)) && found_town_due(pl, idx, now, &own) && bd_pays(pl, UT(B_TOWN_CENTER), com)) {
            if (bd_spot_on(pl, idx, UT(B_TOWN_CENTER), own, 2, BD_SEA_R, found_land_at(own.x, own.y, 1), &at)) { type = UT(B_TOWN_CENTER); what = "a Town Center at a town of its own the founding found"; } else b->no_spot++;
        }
        if (sea) sbest = 0x7FFFFFFF;   // nor a Settlement by a mine elsewhere (one seen from the sea, on another land)
        if (!type && !placed && sbest < 0x7FFFFFFF && !open_settle && !wait[1] && ut_has(UT(B_SETTLEMENT)) && can_build(pl, UT(B_SETTLEMENT)) && bd_pays(pl, UT(B_SETTLEMENT), com)) {
            // ... and gold or iron with no room beside it (NO ROOM BY THE MINE): one as near as BD_DROP, unless one stands
            // that near already - better a walk than no Settlement at all
            if (bd_spot(pl, idx, UT(B_SETTLEMENT), sp, 2, smetal ? BD_DROP_METAL : 6, &at)) { type = UT(B_SETTLEMENT); what = "a Settlement by a mine"; mine_lay = 1; }
            else if (smetal && !snear && bd_spot(pl, idx, UT(B_SETTLEMENT), sp, BD_DROP_METAL + 1, BD_DROP, &at)) { type = UT(B_SETTLEMENT); what = "a Settlement by a mine, no room beside it"; mine_lay = 1; }
            else { b->no_spot++; bd_noroom_add(idx, sp, now); }
        }
        if (!type && !placed && tbest < 0x7FFFFFFF && !open_tower && !wait[2] && ttype && can_build(pl, ttype) && bd_pays(pl, ttype, com)) {
            if (bd_spot(pl, idx, ttype, tp, 2, 5, &at)) { type = ttype; what = "a tower by a mine"; mine_lay = tfirst; } else b->no_spot++;
        }
        // A HERD'S SETTLEMENT (the player 2026-11-18, a Stone Age game whose AIs had hunted bare the ground round their
        // drop sites while a herd of 8 grazed 50 tiles off: "yes, drop settlemts near heards"): before farms, while
        // citizens wanted on food find no site (work.c food_short), a wild herd with more grown animals than HERDS KEPT
        // leaves (one to hunt) out of every drop site's hunting reach ([ai_base] food_hunt_range) gets a Settlement 2
        // to 6 tiles from it - in a territory its citizens work or beside one, the cheapest first, then the nearest to
        // the base; one going up at a time, one every BD_HERD_EVERY (a herd walks: one laid where it stood is soon off)
        if (!type && !placed && !open_settle && !wait[1] && g_wk[idx].food_short > 0 && g_herd_keep >= 0 &&
            farmless && (!b->herd_t || now < b->herd_t || now - b->herd_t >= BD_HERD_EVERY) &&
            ut_has(UT(B_SETTLEMENT)) && can_build(pl, UT(B_SETTLEMENT)) && bd_pays(pl, UT(B_SETTLEMENT), com)) {
            int hbest = 0x7FFFFFFF, reach2 = g_hunt_range * g_hunt_range;
            ivec2 hp = iv2(0, 0);
            for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
                ee_unit *a = it.u;
                if (!bd_game(a, it.td)) continue;
                ivec2 p = unit_get_tile(a);
                int c = wk_cost(s, ter_near(p.x, p.y)), reached = 0;
                if (!c) continue;
                int score = c * 1000000 + ivec2_dist2(p, base);
                if (score >= hbest) continue;
                for (int j = 0; j < nds && !reached; j++) reached = ivec2_dist2(dsite[j], p) <= reach2;
                if (reached || raiders_near(pl, p, 12) || tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p)) continue;
                hbest = score; hp = p;
            }
            if (hbest < 0x7FFFFFFF) {
                if (bd_spot(pl, idx, UT(B_SETTLEMENT), hp, 2, 6, &at)) { type = UT(B_SETTLEMENT); what = "a Settlement by a herd"; pick = BD_PICK_HERD; }
                else b->no_spot++;
            }
        }
        // TO THE TREES ACROSS ([ai_base] forest_across (gone 2026-11-27: always on); work.c): while BD_FOREST_IDLE or more of its citizens stand idle,
        // the trees on a land with no drop site of its and no foundation of its waiting for builders - in a territory its
        // citizens may work, the cheapest first, then the nearest to the base, out of danger - get a Settlement 2 to 10
        // tiles off, one every BD_FOREST_EVERY; ACROSS THE WATER below lays it with nobody there, the ferry brings the
        // builders and then the wood cutters
        if (!type && !placed && !open_settle && !wait[1] && (g_wk[idx].idle >= BD_FOREST_IDLE || g_wk[idx].want[3] - g_wk[idx].have[3] >= BD_FOREST_IDLE) &&   // work.c WOOD ACROSS: short of wood cutters as many
            (!b->forest_t || now < b->forest_t || now - b->forest_t >= BD_FOREST_EVERY) &&
            ut_has(UT(B_SETTLEMENT)) && can_build(pl, UT(B_SETTLEMENT)) && bd_pays(pl, UT(B_SETTLEMENT), com)) {
            b->forest_t = now ? now : 1;
            int fbest = 0x7FFFFFFF;
            ivec2 fp = iv2(0, 0);
            b->forest_n[0] = b->forest_n[1] = b->forest_n[2] = 0;
            for (int r = 0; r < s->n; r++) {
                int c = g_ter.t[r].water ? 0 : wk_cost(s, (unsigned)r);
                if (!c) continue;
                unsigned fl = area_id(g_ter.t[r].c, 2);
                if (fl && (rs_drop_land(idx, fl) || bd_waits(idx, fl, NULL))) continue;
                b->forest_n[0]++;
                ee_unit *tree = wk_tree(pl, s, g_ter.t[r].c, 24, r, 0, -1);
                if (!tree) continue;
                b->forest_n[1]++;
                ivec2 p = unit_get_tile(tree);
                unsigned tl = area_id(p, 2);
                int score = c * 1000000 + ivec2_dist2(p, base);
                if (!tl || rs_drop_land(idx, tl) || bd_waits(idx, tl, NULL) || raiders_near(pl, p, 12) || tv_unsafe(idx, p.x, p.y)) continue;
                b->forest_n[2]++;
                if (score >= fbest) continue;
                fbest = score; fp = p;
            }
            if (fbest < 0x7FFFFFFF) {
                if (bd_spot(pl, idx, UT(B_SETTLEMENT), fp, 2, 10, &at)) { type = UT(B_SETTLEMENT); what = "a Settlement by trees across the water"; pick = BD_PICK_FOREST; }
                else { b->no_spot++; b->forest_nospot++; }
            }
        }
        // A FISHING DOCK (the player 2026-11-18: "improve fishing" - his Stone Age game had 75 fish nobody worked: a dock
        // came only as a harbour, and the harbours run only while the fleet does, which wants an enemy across the water):
        // while citizens wanted on food find no site and the seas are fished (sea_fishing), the fish nearest a drop site
        // of its - BD_FISH_NEAR tiles at most, no dock of its within BD_FISH_R of it - gets a dock on the shore beside it,
        // on that drop site's land; BD_FISH_DOCKS docks at most, one every BD_FISH_EVERY. Laid as a harbour's dock is
        // (fleet.c hb_lay: the game's placement says it laid a dock it didn't); fleet.c boats_tick trains the boats there
        if (!type && !placed && g_wk[idx].food_short > 0 && ndock < BD_FISH_DOCKS && nds &&
            (!b->fdock_t || now < b->fdock_t || now - b->fdock_t >= BD_FISH_EVERY) &&
            ut_has(UT(B_DOCK)) && can_build(pl, UT(B_DOCK))) {
            int fbest = BD_FISH_NEAR * BD_FISH_NEAR + 1;
            ivec2 fp = iv2(0, 0);
            unsigned fland = 0;
            for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
                if (unit_type_get_id(it.td) != UT(RES_FISH) || unit_get_amount(it.u) <= 0) continue;
                ivec2 p = unit_get_tile(it.u);
                int d = 0x7FFFFFFF, dj = -1, docked = 0;
                for (int j = 0; j < nds; j++) { int dd = ivec2_dist2(dsite[j], p); if (dd < d) { d = dd; dj = j; } }
                if (dj < 0 || d >= fbest) continue;
                for (int j = 0; j < ndock && !docked; j++) docked = ivec2_dist2(dock[j], p) <= BD_FISH_R * BD_FISH_R;
                if (docked || raiders_near(pl, p, 12) || wk_danger(idx, p)) continue;
                fbest = d; fp = p; fland = area_id(dsite[dj], 2);
            }
            if (fland) {
                int laid = 0, tried = 0;
                for (int r = 1; r <= 8 && !laid && !tried; r++)
                    for (int ax = -r; ax <= r && !laid && !tried; ax++)
                        for (int ay = -r; ay <= r && !laid && !tried; ay++) {
                            ivec2 q = iv2(fp.x + ax, fp.y + ay);
                            if ((abs(ax) != r && abs(ay) != r) || !can_place(pl, UT(B_DOCK), q) || fl_dock_land(q) != fland || tv_unsafe(idx, q.x, q.y) || wk_danger(idx, q)) continue;
                            tried = 1;   // the spot: laid now, or the price not there yet (the next look)
                            if (!hb_lay(pl, idx, bm, current_epoch(pl), UT(B_DOCK), q)) break;
                            laid = 1; placed = 1; b->fdock_t = now ? now : 1; b->fdocks++;
                            for (int rr = 2; rr < 7; rr++) g_bd_com[idx][rr] += unit_cost(pl, UT(B_DOCK), rr);
                            if (g_log) log_locked("# build: P%u at %.1f min: a fishing dock - %d at %d,%d by the fish at %d,%d: laid\n", idx, now / 60000.0, UT(B_DOCK), q.x, q.y, fp.x, fp.y);
                        }
                if (!tried) b->no_spot++;
            }
        }
        // A CLAIM (the player 2026-11-15: "controlling the whole map is the endgoal ... but within reason"; "the ai also
        // dosnt yet clam territoires that have no resources in it, they are still needed for map control"): a tower in
        // the middle of a territory nobody has a building in, beside one it holds where BD_CLAIM_GUARD of its soldiers
        // stand (the border is secured first) - the nearest to its base, one every BD_CLAIM_EVERY (divided by the
        // strategy plan's spread, plans.c; BD_CLAIM_OPEN times it going up), when nothing else is to lay and it has
        // BD_CLAIM_CITS citizens. The tower makes the territory its own (territories.c TV_HOLDS): the
        // shares station soldiers there, its citizens may work there and beside it, and the next claim starts from it.
        // ... and a building (the player, the same day: "a building and a tower"): a Settlement beside the tower of a
        // claim that has nothing else yet
        int lone = -1;
        for (int r = 0; r < s->n && lone < 0; r++)
            if (!g_ter.t[r].water && s->t[r].role != TVR_NONE && s->t[r].state == TV_QUIET && s->t[r].bld == 1 && s->t[r].hold >= 1) lone = r;   // its tower stands finished (territories.c TV_HOLDS)
        if (!type && !placed && lone >= 0 && !open_settle && !wait[1] && ut_has(UT(B_SETTLEMENT)) && can_build(pl, UT(B_SETTLEMENT)) && bd_pays(pl, UT(B_SETTLEMENT), com)) {
            ivec2 c = g_ter.t[lone].c;
            for (int j = 0; j < ndef; j++) if ((int)ter_near(def[j].x, def[j].y) == lone) c = iv2(def[j].x, def[j].y);
            if (!raiders_near(pl, c, 12) && !wk_danger(idx, c) && bd_spot(pl, idx, UT(B_SETTLEMENT), c, 2, 8, &at)) { type = UT(B_SETTLEMENT); what = "a claim's Settlement beside its tower"; }
        }
        // ... and the ground a push has cleared and holds (stations.c THE CLEARED GROUND) first and at once: its
        // soldiers stand there for the tower - no wait for the last claim, a lone tower's Settlement or the tower
        // going up elsewhere
        int held_r = -1;
        ivec2 held_at = iv2(0, 0);
        for (int r = 0; r < s->n && held_r < 0; r++)
            if (!g_ter.t[r].water && !s->t[r].bld && sn_holding(idx, r, &held_at) && !wk_danger(idx, held_at)) held_r = r;   // by its soldiers; whatever the view still remembers of the enemy's there (3 of 4 holds got no tower: the push sees no building left, the view's count of them lasts)
        // THE CLAIM'S TURN (the player 2026-11-16, his game at minute 141: "the ai never expands into territoy that have
        // no resoucres, this causes that it never can close it border, everething is front" - 3 claims each in 141
        // minutes): with nothing else to lay it hardly ever came (test games, Continental large, 60 min: the mines'
        // Settlements and towers, granaries, the morale's Houses first in most looks, 0-2 claims) - a claim that is
        // due takes the look, what else would have been laid waits for the next (BD_EVERY). No tower it can build or
        // pay (stone): a Barracks claims it instead - it holds (territories.c TV_HOLDS: it trains; a Fortress doesn't)
        // and costs wood. A claim's Settlement still missing no longer holds the next claim back (BD_CLAIM_LONE at most
        // before; the player 2026-12-09, "the ai needs to expand more agressevly": his P5 held back so in 28 of its looks
        // to minute 65, mostly while a mine's Settlement went up - one Settlement at a time). The tower holds the
        // territory; the Settlement comes in a look of its own (every BD_EVERY).
        // THE BARRACKS NOT HELD BACK BY THE SINK (the player's game of 2026-12-06, P2 at minute 134: 9,934 wood, 251 stone,
        // no claim for 15 minutes - "no tower or Barracks to build or pay" in most looks): the wood sink below laid a
        // production building every minute, and each one's BD_WAIT held the claim's Barracks back as the next of its
        // kind. A claim has its own pace (claim_every, claim_open); the price laid but not shown yet is in com. So the
        // wood that piles up claims ground first, the sink takes what is left.
        int arms_wait = arms && g_pr[idx].type && g_pr[idx].first;   // its first Barracks or Archery Range is saved for: a claim's Barracks (225 wood, up to four of them came before the Range) waits, its tower doesn't
        int ctype = !wait[2] && ttype && can_build(pl, ttype) && bd_pays(pl, ttype, com) ? ttype :
                    !arms_wait && ut_has(UT(B_BARRACKS)) && can_build(pl, UT(B_BARRACKS)) && bd_pays(pl, UT(B_BARRACKS), com) ? UT(B_BARRACKS) : 0;
        // CLAIMS GOING UP: not every tower going up anywhere (a mine's, a watch tower - the rich test games: 50 of 70
        // looks held back so), only its own claims laid within BD_CLAIM_LONE whose territory it doesn't hold yet,
        // BD_CLAIM_OPEN of them at most
        int claims_going = 0;
        float sf = plan_f(idx, LN_SPREAD);   // plans.c: its plan's spread - claims that often more, that many more going up
        uint32_t claim_every = (uint32_t)((float)BD_CLAIM_EVERY / sf);
        int claim_open = (int)((float)BD_CLAIM_OPEN * sf + 0.5f);
        if (claim_open < 1) claim_open = 1;
        for (unsigned k = 0; k < 8 && k < b->nclaim_open; k++) {
            int r = b->claim_open[k].r;
            claims_going += r >= 0 && r < s->n && s->t[r].role == TVR_NONE && now >= b->claim_open[k].t && now - b->claim_open[k].t < BD_CLAIM_LONE;
        }
        b->claim_why = placed ? "something else laid" : !ctype ? (wait[2] ? "a tower just laid" : "no tower or Barracks to build or pay") :
                       workforce(pl) < BD_CLAIM_CITS ? "too few citizens" : held_r >= 0 ? NULL :
                       claims_going >= claim_open ? "claims still going up" :
                       b->claim_t && now >= b->claim_t && now - b->claim_t < claim_every && !mshort ? "the last one too recent" : NULL;
        // MINES SHORT: no wait for the last claim for one whose territory has a mine - the claims for map control keep
        // their pace (mine_only)
        int mine_only = held_r < 0 && b->claim_t && now >= b->claim_t && now - b->claim_t < claim_every;
        memset(b->claim_n, 0, sizeof b->claim_n);
        if (!b->claim_why) {
            // a territory with a mine nobody works counts as BD_CLAIM_MINE times nearer: the claims grow towards the mines
            // (the player, the same game: "it can also not reach some resource nodes on it path trough the map")
            static uint8_t mine_r[PR_T];
            memset(mine_r, 0, sizeof mine_r);
            for (int k = 0; k < g_ter.nsite; k++) {
                unsigned r = ter_near(g_ter.site[k].x, g_ter.site[k].y);
                if (g_ter.site[k].res >= 4 && g_ter.site[k].res <= 6 && r < PR_T) mine_r[r] = 1;
            }
            // THE NEXT ONE (the same game: "no spot for the claim" in 6 of its looks from minute 60 - only the nearest
            // territory was tried, and while it had no spot nothing else was claimed): the BD_CLAIM_TRY nearest in turn
            struct { int r, d; } cand[BD_CLAIM_TRY];
            int nc = 0;
            if (held_r >= 0) { cand[0].r = held_r; cand[0].d = 0; nc = 1; }
            for (int r = 0; r < s->n; r++) {
                struct tv_terr *t = &s->t[r];
                // its own buildings that don't hold (a mine's Settlement, Houses, fields - territories.c TV_HOLDS) no longer
                // keep a claim off: of 27 territories in the view 2 held, 6 empty, most others with a building of its
                if (held_r >= 0 || g_ter.t[r].water || t->role != TVR_NONE || t->hold || t->ebld || t->abld) continue;
                b->claim_n[0]++;
                if (t->state != TV_QUIET) continue;
                b->claim_n[1]++;
                // ... nor one with its claim going up (THE NEXT ONE: three Barracks laid in territory 41 in 3 minutes, the
                // territory not its own until one stands - the next territory waits otherwise)
                int going = 0;
                for (unsigned k = 0; k < 8 && k < b->nclaim_open && !going; k++)
                    going = b->claim_open[k].r == r && now >= b->claim_open[k].t && now - b->claim_open[k].t < BD_CLAIM_LONE;
                if (going) continue;
                int guarded = 0;
                for (int k = 0; k < g_ter.t[r].nbn && !guarded; k++) {
                    unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
                    // enemy soldiers its guard beats there don't count against it (TV_FOES), only one it is losing (TV_UNSAFE):
                    // a scout passing kept the claims off for good on a busy map. A tower of its there guards it too ([ai_base]
                    // claim_from_towers (on for good and the key gone 2026-11-28, stats.c); the player 2026-11-22, "p2 is very passive (barely expanding)": his P2's home island
                    // full at minute 72, its foothold across the water - a gold mine's tower and Settlement, 63 and 79 free
                    // beside it - never had 3 soldiers stationed, no claim in the 80 minutes since). Off: on his save (minute
                    // 169 -> 200, 5 game_seeds) P2 held 8 -> 10.8 territories with it, 8 -> 11 without - its force had come to
                    // the foothold by then (the stations' share from minute 152), the claims came of the soldiers either way
                    guarded = o < (unsigned)s->n && !g_ter.t[o].water && s->t[o].role != TVR_NONE && s->t[o].state != TV_UNSAFE &&
                              (s->t[o].sold >= BD_CLAIM_GUARD || (s->t[o].def > 0));
                }
                // MINES SHORT: beside one it holds is enough (wk_cost's WITHIN REASON: no enemy seen in it) - the claim's own
                // tower guards it. His P5 at minute 108: 36 territories quiet, 2 of them beside a guarded one
                for (int k = 0; k < g_ter.t[r].nbn && !guarded && mshort; k++) {
                    unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
                    guarded = o < (unsigned)s->n && !g_ter.t[o].water && s->t[o].role != TVR_NONE && s->t[o].state != TV_UNSAFE;
                }
                if (!guarded) continue;
                if (mine_only && !(r < PR_T && mine_r[r])) continue;
                b->claim_n[2]++;
                ivec2 c = g_ter.t[r].c;
                if (raiders_near(pl, c, 12) || wk_danger(idx, c)) continue;
                b->claim_n[3]++;
                // mine_r holds the first PR_T territories (as produce.c's tables): one past them counts no mine
                int d = ivec2_dist2(c, base) / (r < PR_T && mine_r[r] ? BD_CLAIM_MINE * BD_CLAIM_MINE : 1), j;
                for (j = nc; j > 0 && cand[j - 1].d > d; j--) if (j < BD_CLAIM_TRY) cand[j] = cand[j - 1];   // the nearest first
                if (j < BD_CLAIM_TRY) { cand[j].r = r; cand[j].d = d; if (nc < BD_CLAIM_TRY) nc++; }
            }
            ivec2 cat;
            int cb = -1;
            for (int j = 0; j < nc && cb < 0; j++)
                if (bd_spot(pl, idx, ctype, cand[j].r == held_r ? held_at : g_ter.t[cand[j].r].c, 0, ctype == ttype ? 8 : 12, &cat)) cb = cand[j].r;
                else b->no_spot++;
            if (!nc) b->claim_why = mine_only ? "the last one too recent" : "no territory to claim";
            else if (cb >= 0) {
                at = cat; type = ctype; pick = 0; b->claim_why = mine_only ? "claimed, a mine's territory with mines short" : "claimed"; claim_r = cb; mine_lay = mshort;   // its time and count once laid (CLAIMS GOING UP below)
                what = ctype == ttype ? "a claim: a tower in a territory nobody holds" : "a claim: a Barracks in a territory nobody holds (no tower to build or pay)";
            }
            else b->claim_why = "no spot for the claim";
        }
        // A WATCH TOWER (the player 2026-11-16: "build towers in the long term so it knows whats going on in its own
        // borders"): with nothing else to lay, a tower in the middle of the largest place of a territory it holds that
        // it has had in sight less than a quarter of the time (watch.c DIM) with no defence of its within BD_WATCH_NEAR
        // tiles (one just laid counts: the place stays dim until the tower stands) - one every BD_WATCH_EVERY
        if (!type && !placed && !open_tower && !wait[2] && ttype && can_build(pl, ttype) && bd_pays(pl, ttype, com) && workforce(pl) >= g_min_workforce &&
            (!b->watch_t || now < b->watch_t || now - b->watch_t >= BD_WATCH_EVERY)) {
            ivec2 w;
            for (int k = 0; !type && watch_tower_spot(idx, k, &w); k++) {
                int near_def = 0;
                for (int j = 0; j < ndef && !near_def; j++) near_def = ivec2_dist2(def[j], w) <= BD_WATCH_NEAR * BD_WATCH_NEAR;
                if (near_def || raiders_near(pl, w, 12) || wk_danger(idx, w)) continue;
                if (bd_spot(pl, idx, ttype, w, 0, 4, &at)) { type = ttype; what = "a watch tower over ground of its it rarely sees"; b->watch_t = now ? now : 1; watch_count(idx, 3); }
            }
        }
    }
    // HOSPITALS WHERE THE FIGHTING IS (bd_fought), after the first of them
    if (!have_rb[1] || !ut_has(rb[1]) || !prio_buildable(pl, rb[1])) g_bd_hosp_want[idx] = 0;
    else if (!type && !placed && (!g_bd_hf[idx].look_t || now < g_bd_hf[idx].look_t || now - g_bd_hf[idx].look_t >= BD_HF_EVERY)) {
        g_bd_hf[idx].look_t = now ? now : 1;
        ivec2 hc;
        int hl = 0, ho = 0, hr = bd_fought(pl, idx, s, now, &hc, &hl, &ho);
        g_bd_hosp_want[idx] = 0;
        if (hr >= 0 && ho < BD_HF_OPEN) {
            if (!bd_pays(pl, rb[1], com) || prio_refuses(pl, rb[1])) g_bd_hosp_want[idx] = 1;
            else if (bd_spot(pl, idx, rb[1], hc, 2, 7, &at)) {
                type = rb[1]; what = "a Hospital where the fighting is"; g_bd_hf[idx].laid++;
                if (g_log) log_locked("# hospitals: P%u at %.1f min: territory %d, %d counted for its fights in 10 minutes: a Hospital by %d,%d (%u so far)\n", idx, now / 60000.0, hr, hl, hc.x, hc.y, g_bd_hf[idx].laid);
            } else b->no_spot++;
        }
    }
    // TEMPLES OVER ITS BUILDINGS (bd_temples), its own step (the player 2026-11-29, his game at minute 83: "the ai still
    // looses lots of buildings to earthquakes ... the issue is that temple covargae is still shit" - the Temples were
    // laid by THE WOOD SINK only, with 10,000 wood or 2,500 stone in the bank, in a quiet territory, after everything
    // else: of the AIs of his save one had the bank for it): every BD_TEMPLE_EVERY, once it has its first Temple (THE
    // RESEARCH BUILDINGS), while BD_TEMPLE_OPEN at most go up, a Temple by the building of the territory with the most
    // left out of their reach - one the bank can't pay is saved for (priority.c's row "temples": its price held from
    // the soldiers and buildings after it), nothing else laid meanwhile by this step.
    if (!type && !placed && have_rb[2] && open_temple < BD_TEMPLE_OPEN && ut_has(rb[2]) && temples_protect() && prio_buildable(pl, rb[2]) &&
        (!b->temple_t || now < b->temple_t || now - b->temple_t >= BD_TEMPLE_EVERY)) {
        b->temple_t = now ? now : 1;
        ivec2 tc;
        int tw = 0, tr = bd_temples(pl, idx, s, now, &tc, &tw);
        g_bd_temple_want[idx] = 0;
        if (tr >= 0 && !bd_pays(pl, rb[2], com)) g_bd_temple_want[idx] = 1;
        else if (tr >= 0 && !raiders_near(pl, tc, 12) && bd_spot(pl, idx, rb[2], tc, 2, 7, &at)) { type = rb[2]; what = "a Temple over its buildings no Temple reaches"; b->temples++; }
        else if (tr >= 0) b->no_spot++;
    } else if (!have_rb[2] || open_temple >= BD_TEMPLE_OPEN) g_bd_temple_want[idx] = 0;
    // THE MORALE'S HOUSES (the player 2026-11-15: "the ai dosnt build houses yet in the influence are of its towncenters
    // and capitols (the morale bonus)"): the game's data (dbareaeffect.dat "TC Morale Bonus Rng 10", "Capitol Morale
    // Bonus Rng 10": a square 10 tiles each way, the most 2 and 4, and the game variant's more - 2 in Standard:
    // morale_houses, the player 2026-12-07) and its count (the owner's finished Houses whose footprint meets the
    // square) - each House there is a level of morale for its units in that square, up to 4 round a Town Center and 6
    // round a Capitol (Standard; Tournament 2 and 4). With nothing else to lay: a House by the Town Center or Capitol
    // that has the fewest of its number (going up counts), a front territory's first, where its citizens may work -
    // one at a time, one every BD_HOUSE_EVERY.
    if (!type && !placed && !open_house && ntown && ut_has(UT(B_HOUSE)) && can_build(pl, UT(B_HOUSE)) && bd_pays(pl, UT(B_HOUSE), com) && workforce(pl) >= g_min_workforce &&
        (!b->house_t || now < b->house_t || now - b->house_t >= BD_HOUSE_EVERY)) {
        int bt = -1, bs = 0;
        int pend = b->house_t && now >= b->house_t && now - b->house_t < BD_HOUSE_PEND;   // the last one laid may not show yet (the builder walks there): it counts, and the next keeps off its spot
        if (pend) list_add(house, nhouse, b->house_at);
        for (int j = 0; j < ntown; j++) {
            int have_h = 0;
            for (int k = 0; k < nhouse; k++) have_h += abs(house[k].x - town[j].p.x) <= BD_HOUSE_REACH && abs(house[k].y - town[j].p.y) <= BD_HOUSE_REACH;
            unsigned r = ter_near(town[j].p.x, town[j].p.y);
            if (have_h >= town[j].max || r >= (unsigned)s->n || !wk_workable(idx, town[j].p) || raiders_near(pl, town[j].p, 12) || wk_danger(idx, town[j].p)) continue;
            int sc = (s->t[r].role == TVR_FRONT ? 100 : 0) + (town[j].max - have_h);
            if (bt < 0 || sc > bs) { bt = j; bs = sc; }
        }
        if (bt >= 0) {
            b->house_t = now ? now : 1;
            if (bd_spot(pl, idx, UT(B_HOUSE), town[bt].p, 3, BD_HOUSE_REACH - 1, &at) && !(pend && abs(at.x - b->house_at.x) <= 3 && abs(at.y - b->house_at.y) <= 3)) { b->house_at = at; type = UT(B_HOUSE); what = "a House for the morale of its Town Center or Capitol"; } else b->no_spot++;
        }
    }
    // THE WOOD SINK (the player 2026-11-15: "the ai sould also be building more in general, right now it sits on 130k
    // wood. these can be spend in front territoies on hospitals, temples and production buildings (even when nobody
    // asked) above 10k wood it should try to get rid of it"): BD_SINK wood in the bank and nothing else to lay - a
    // Hospital, a Temple or a production building in a quiet front territory of its, the kind that territory has the
    // fewest of (BD_SINK_MAX of a kind in one at most), one every BD_SINK_EVERY while fewer than BD_SINK_OPEN of its
    // buildings stand unfinished. Its kinds with an area of effect (AREA OF EFFECT below) go only where none of its kind
    // reaches yet - the University among them (the player 2026-11-16: "it should add universities ... it prevents
    // conversions, so atleast one per territory as save space isnt a bad idea"; its own step at first, every minute
    // with the money, made it the first building beside every new Settlement - the player 2026-11-17: "a bit agressive
    // ... i also fear it got a bit of a sepcial case isntead of being part of teh regular systems"). No front territory
    // to build in: a University or a production building in a quiet backland.
    // THE STONE SINK ([ai_base] stone_sink (gone 2026-11-27: always on); territories.c BORDER TOWERS has its towers): with BD_STONE_SINK stone in the
    // bank the kinds that cost stone too - the Hospital, the Temple, the University - are laid by these rules without
    // BD_SINK wood (the price itself still in the bank: bd_pays)
    int wsink = player_get_stock(pl, 3) >= BD_SINK, ssink = player_get_stock(pl, 4) >= BD_STONE_SINK;
    if (!type && !placed && (wsink || ssink) && open_sink < BD_SINK_OPEN && (!b->sink_t || now < b->sink_t || now - b->sink_t >= BD_SINK_EVERY)) {
        int kinds[4 + PR_NK], nk = 0;
        kinds[nk++] = rb[1]; kinds[nk++] = rb[2]; kinds[nk++] = rb[0]; kinds[nk++] = UT(B_AIRPORT);   // the area's three (BD_AOE), an Airport near the front: the planes' reach
        for (int k = 0; k < PR_NK; k++) kinds[nk++] = g_ut[PR_KINDS[k]];
        static uint8_t have[BD_SINK_T][4 + PR_NK];
        static ivec2 *aoe_at[BD_AOE], place[BD_SINK_T];   // AREA OF EFFECT: its Hospitals', Temples' and Universities' middles; each territory's place
        int tn = s->n < BD_SINK_T ? s->n : BD_SINK_T, naoe[BD_AOE] = { 0, 0, 0 }, reach[BD_AOE] = { bd_reach(pl, kinds[0]), bd_reach(pl, kinds[1]), bd_reach(pl, kinds[2]) };
        memset(have, 0, (size_t)tn * sizeof *have);
        FOR_PLAYER_UNITS(u, pl) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
            unsigned r = ter_near(unit_get_x(u), unit_get_y(u));
            for (int k = 0; r < (unsigned)tn && k < nk; k++) if (kinds[k] >= 0 && unit_type_get_id(td) == kinds[k] && have[r][k] < 255) have[r][k]++;
            for (int k = 0; k < BD_AOE; k++)
                if (kinds[k] >= 0 && unit_type_get_id(td) == kinds[k]) {
                    int sz = unit_type_get_size(td);
                    list_add(aoe_at[k], naoe[k], iv2(unit_get_x(u) + sz / 2, unit_get_y(u) + sz / 2));
                }
        }
        for (int r = 0; r < tn; r++) place[r] = g_ter.t[r].c;
        for (int j = 0; j < ncen; j++) { unsigned r = ter_near(centre[j].p.x, centre[j].p.y); if (r < (unsigned)tn) place[r] = centre[j].p; }
        // no quiet front territory with room: a University or a production building in a quiet backland (the fronts of
        // the player's P4 were all under attack, 100,000 wood in the bank)
        int br = -1, bk = -1, bn = 0;
        for (int back = 0; back < 2 && br < 0; back++)
        for (int r = 0; r < tn; r++) {
            if (g_ter.t[r].water || s->t[r].role != (back ? TVR_BACK : TVR_FRONT) || s->t[r].state != TV_QUIET) continue;
            for (int k = 0; k < nk; k++) {
                if (k == 1 || (back && k < 2)) continue;   // the Temples: their own step (TEMPLES OVER ITS BUILDINGS)
                if (kinds[k] < 0 || (back && k == 3) || have[r][k] >= (k == 3 ? 1 : BD_SINK_MAX) ||   // one Airport a territory (18 of one player's in the player's game)
                     !ut_has(kinds[k]) || !prio_buildable(pl, kinds[k]) || !bd_pays(pl, kinds[k], com)) continue;
                if (!wsink && (k >= BD_AOE || unit_cost(pl, kinds[k], 4) <= 0)) continue;   // THE STONE SINK: only those that cost stone
                int covered = 0;   // AREA OF EFFECT: one of its kind already reaches the territory's place
                for (int j = 0; k < BD_AOE && j < naoe[k] && !covered; j++) covered = ivec2_dist2(aoe_at[k][j], place[r]) < reach[k] * reach[k];
                if (covered) continue;
                if (br < 0 || have[r][k] < bn) { br = r; bk = k; bn = have[r][k]; }
            }
        }
        if (br >= 0) {
            ivec2 c = place[br];
            int near_same = 0;
            if (!raiders_near(pl, c, 12) && !wk_danger(idx, c) && bd_spot(pl, idx, kinds[bk], c, 3, 14, &at)) {
                ee_unit_type *ktd = type_data(kinds[bk]);
                int sz = ktd ? unit_type_get_size(ktd) : 0;
                ivec2 mid = iv2(at.x + sz / 2, at.y + sz / 2);
                for (int j = 0; bk < BD_AOE && j < naoe[bk] && !near_same; j++) near_same = ivec2_dist2(aoe_at[bk][j], mid) < reach[bk] * reach[bk];   // AREA OF EFFECT: the spot itself too
                if (!near_same) { type = kinds[bk]; what = s->t[br].role == TVR_FRONT ? (wsink ? "the wood sink: one more in a front territory" : "the stone sink: one more in a front territory") : (wsink ? "the wood sink: one more in a backland" : "the stone sink: one more in a backland"); b->sink_t = now ? now : 1; b->sinks++; }
            }
            if (!type) { b->no_spot++; if (near_same) b->sink_t = now ? now : 1; }   // too near its own: the next look in BD_SINK_EVERY
        }
    }
    ivec2 sea_at;
    if ((type == UT(B_SETTLEMENT) || type == UT(B_TOWN_CENTER) || type == UT(B_CAPITOL)) && found_spot(idx, &sea_at) && ivec2_rings(at, sea_at) > BD_SEA_R + 2 && !found_town_at(idx, at))
        type = 0;   // THE FOUNDING settled on a place: its town there, none elsewhere (founding.c). Measured as bd_spot
                    // searches, by square rings: by a circle a spot in the square's corner was found and dropped every look,
                    // never counted as NO ROOM (planetfall seed 2, 2026-12-16: 2 AIs idle for good, the spot 10, 7 tiles off)
    if (type) {
        census_build_ask(bm, type);   // the test log's count: the mod's, not the game's entry
        if (pick == BD_PICK_AIRPORT) g_bd_airport[idx] = 0;
        else if (pick == BD_PICK_AIRPORT_FWD) g_bd_ap_fwd[idx].t = 0;   // paid or not: asked again while it holds
        else if (pick == BD_PICK_HERD) { b->herd_t = now ? now : 1; b->herds++; }
        else if (pick == BD_PICK_FOREST) b->forests++;
        // ACROSS THE WATER: on a land with no citizen of its the game's placement makes no foundation (it looks for a
        // builder first): laid every minute from 43 to 59, it stood once the outposts' citizens came - laid as its own,
        // a builder's start pays it, and BUILDERS above has the ferry bring citizens to it
        // - THE FIRST TOWN's hold asked there too (hook_place asks it): with every citizen aboard every land is across the
        // water, and the sea start's citizens saw a Town Center laid at their old home's mine as it set out (start_sea.eeai)
        // NOBODY FREE: the same on a land whose citizens are all at other work - the game's placement refuses, and
        // hook_place reports every third refusal in a row as laid (planetfall, 2026-12-16: P2's first town "laid" 14
        // times in 5 minutes at one spot and never there, its 3 citizens building towers). Laid as its own, but not past
        // the priority list
        unsigned aland = area_id(at, 2);
        int nobody = aland && !bd_citizen_on(pl, aland), busy = aland && !nobody && !is_field_type(type) && !bd_builder_free(pl, aland);
        int first_any = 0;
        g_claim_ordering = claim_r >= 0;   // priority.c S_CLAIM: a claim passes the ring's saving
        g_mines_ordering = (mshort && mine_lay) || food_lay;   // priority.c S_MINES: MINES SHORT, FOOD FIRST
        if (nobody || busy) {
            ok = !(busy ? prio_refuses(pl, type) : prio_first_town(pl, type, &first_any)) && lay_foundation(pl, type, at.x, at.y) != NULL;
            if (ok && nobody) b->across++;
        }
        else ok = hook_place(bm, type, at.x, at.y);
        g_claim_ordering = g_mines_ordering = 0;
        if (!ok) b->refused++;
        else {
            // CLAIMS GOING UP: a claim counts once its foundation is laid (one refused - its price not in the bank - held
            // the next claims back and, with THE NEXT ONE's skip, its own territory for BD_CLAIM_LONE) - and its time
            // too: one refused started the wait for the next all the same (the player's game of 2026-12-09, P5 from
            // minute 53.7 to 64: 7 claims picked, 1 laid, "the last one too recent" in between)
            b->mines_short_laid += mshort && mine_lay;
            if (food_lay) { b->food_t = now ? now : 1; b->foods++; if (food_herd) { b->herd_t = b->food_t; b->herds++; } }
            if (claim_r >= 0) { b->claim_open[b->nclaim_open++ & 7].r = claim_r; b->claim_open[(b->nclaim_open - 1) & 7].t = now ? now : 1; b->claim_t = now ? now : 1; b->claims++; }
            if (type == UT(B_TOWN_CENTER) || type == UT(B_CAPITOL)) bd_base_first(pl, bm, idx, at, now);   // THE BASE AT ITS FIRST TOWN
            if ((type == UT(B_TOWN_CENTER) || type == UT(B_CAPITOL)) && !cz_producers(pl)) bd_look_now(idx);   // THE FIRST TOWN'S CREW at once
            int k = type == UT(B_GRANARY) || type == UT(B_GRANARY_IMPROVED) ? 0 : type == UT(B_SETTLEMENT) ? 1 : type == rb[0] || type == rb[1] || type == rb[2] ? 3 : pr_kind(type) >= 0 ? 4 : type == UT(B_AIRPORT) ? 5 : 2;
            if (type == UT(B_HOUSE)) b->houses++;
            else if (k == 0) b->granaries++; else if (k == 1) b->settlements++; else if (k == 3) b->research++; else if (k == 4) { b->production++; g_pr[idx].type = 0; if (type == g_pr_more[idx]) g_pr_more[idx] = 0; } else if (k == 2) b->towers++;
            if (type != UT(B_HOUSE)) { b->laid_t[k] = now ? now : 1; b->laid_type[k] = type; }
            for (int r = 2; r < 7; r++) g_bd_com[idx][r] += unit_cost(pl, type, r);
            if (type == UT(B_AIRPORT)) ap_laid(idx, at, now);   // defence.c: its strip is taken until it shows
            b->ap_fwds += pick == BD_PICK_AIRPORT_FWD;
        }
        if (g_log && (ok || !(b->refused % 20)))
            log_locked("# build: P%u at %.1f min: %s - %d at %d,%d (territory %u): %s\n", idx, now / 60000.0, what, type, at.x, at.y, ter_near(at.x, at.y),
                       ok ? "laid" : "not laid (the price not in the bank, or held back for what the priority list saves for)");
    }
    static uint32_t who_log[PLAYER_SLOTS];
    if (g_log && (!who_log[idx] || now - who_log[idx] >= 300000)) {   // WHO BUILDS: whom the builders were taken from
        const unsigned (*w)[6] = g_bd_whos[idx].by;
        who_log[idx] = now ? now : 1;
        log_locked("# builders: P%u at %.1f min: taken at the game's asking %u with no order, %u from wood, %u from food, %u from stone, %u from fields, %u from gold or iron (%u left to the game's pick); "
                   "the mod's own sends %u with no order, %u from wood, %u from food, %u from stone, %u from fields, %u from gold or iron\n",
                   idx, now / 60000.0, w[0][0], w[0][1], w[0][2], w[0][3], w[0][4], w[0][5], g_bd_whos[idx].game, w[1][0], w[1][1], w[1][2], w[1][3], w[1][4], w[1][5]);
    }
    if (g_log && (!b->log_t || now - b->log_t >= 60000)) {
        b->log_t = now ? now : 1;
        log_locked("# build: P%u at %.1f min: %d granaries, %d fields (%d going up, %d places still without one), %d unfinished buildings (%d left on lost ground) | mines in reach %d, with a drop site %d, with a defence %d | "
                   "so far %u builders sent (fields: %u waited for the wood, %u let go for it, %u let go as a second), %u fields, %u granaries, %u Settlements, %u towers, %u research and %u production buildings laid, %u not laid, %u without a spot | wall pieces going up %d, builders sent to them %u | "
                   "claims %u, the last look: %s (territories nobody holds %d, quiet %d, beside a guarded one %d, safe %d) | food first: %u Settlements (patches %d, with one %d, herds %d, with one %d) | Settlements by a herd %u, by trees across the water %u (the last look: %d territories on a land with no drop site of its, %d with a tree, %d out of danger; %u found no spot), fishing docks %u, laid across the water %u | mines short by %d citizens, %u laid for mines so\n",
                   idx, now / 60000.0, ngran, nfld, open_fields, fields_due, no, b->lost_ground, b->mines, b->mines_drop, b->mines_guard, b->sent, b->farm_wait, b->farm_nowood, b->farm_extra, b->fields, b->granaries, b->settlements, b->towers, b->research, b->production, b->refused, b->no_spot, nw, b->walls,
                   b->claims, b->claim_why ? b->claim_why : "-", b->claim_n[0], b->claim_n[1], b->claim_n[2], b->claim_n[3], b->foods, b->patches, b->patches_drop, b->fherds, b->fherds_drop, b->herds, b->forests, b->forest_n[0], b->forest_n[1], b->forest_n[2], b->forest_nospot, b->fdocks, b->across, g_wk[pslot(idx)].mine_short, b->mines_short_laid);
    }
}
internal void build_new_game(void) { memset(g_bd, 0, sizeof g_bd); memset(g_bd_gr, 0, sizeof g_bd_gr); for (int i = 0; i < PLAYER_SLOTS; i++) g_bd_dmem[i].n = 0; memset(g_bd_holds, 0, sizeof g_bd_holds); memset(g_bd_com, 0, sizeof g_bd_com); memset(g_bd_hf, 0, sizeof g_bd_hf); memset(g_bd_rep, 0, sizeof g_bd_rep); memset(g_bd_hosp_want, 0, sizeof g_bd_hosp_want); produce_new_game(); }
