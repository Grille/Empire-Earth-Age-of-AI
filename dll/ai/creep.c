// TOWER CREEP (always, in a stalemate only: THE MODE; [ai_base] tower_creep and [autotest] v_tower_creep until
// 2026-11-28 - the player: "we should finish tower_creep, make sure it dosnt trigger in a normal game and turn it on
// for good") - towers laid at an enemy's buildings, while the
// game's computer player is off
//
// The player, 2026-11-16: "offensive towers and tower creep, espacialy in these prehistoric stealmates they shoudl come
// handy. if an enemy territory seems mostly unguard walk up and place a tower just in range of its buildings, greeping
// in, it can even be used to take down enemy towers, just bring enough citezens to out repair the other towers demage
// while building, than add 2 or 3 more towers to overpower the enemy one."
//
// THE STALEMATE (the player 2026-11-16: "its a tiebreaker for no food but lots of stone games. (Epoch 0 and 1 only
// skirmish or special scenarios)"): a creep begins only after CR_STARVED without a citizen of its gathering food
// (cr_gatherers: the food list's gatherers) and in a stalemate all that while (cr_stalemate, 2026-11-28: no food
// to pay a citizen, no fishing boat at work, hardly a soldier left): THE MODE. (Begun on a low income instead - under
// a quarter of what training citizens nonstop takes - it began at minute 5 of a normal game: 12 citizens, 17 food a
// minute.) It ends when the food comes in at CR_FOOD_BACK of what training citizens nonstop takes (econ.c's income
// rate against cz_nonstop_food), no more than CR_FOOD_MIN, for CR_FED - the creep going on is dropped, its soldiers
// push again. The player 2026-11-28 wanted it to end ("maybe the ai finds a food patch while exploring"), first by a
// citizen trained; 2026-11-30, once work.c had its citizens hunt in the mode (herds bred back by its drop sites had
// gone unhunted for two hours): "instead of available food or if it could train a citezen, it should be based on food
// income (only significantly lower than wanted) - that way it stays in creep mode and a citezens trainable every few
// minutes goes to help instead of calling it of falsly signaling the situation changed much" (a test game had left
// the mode on a few deer and was back in it 6 minutes later).
// ITS SOLDIERS (the player: "that why it still needs a few, their job is to protects the citezens (and towers against
// rams), and sicne they are ireplacable attacking with them becomes to great a risk"): in the mode its land soldiers
// with a food price are the guard (stations.c THE CREEP'S LAST SOLDIERS: no push takes them) - at the crew's place while
// a creep is on, else at its base - and the main force of its land is stationed at the crew's place too (creep_mode,
// creep_guard). Those without one (the Slinger, the Sampson; the player: "as long as the ai has access to wood it should
// be conservative with them still") push only while it has wood (CR_WOOD, creep_wood), judged SN_PUSH_LIGHT to one,
// back below SN_BACK_LIGHT (stations.c THE LIGHT PUSH). Before farms the land's food runs out and soldiers can't be paid;
// its crew is CR_CREW_TOWER whatever the target (its citizens have nothing else to do; fewer, down to CR_CREW_LOW, only
// when no more are left - CR_CREW_EXPOSED in a tower's reach), no min_workforce is kept back, and the owner's citizens
// end a creep only once they have killed one of its crew (idle ones stand about everywhere: 45 of 128 drops before).
// "at some point one side runs out of citzens or stone" (the player): what kept 600-minute games undecided, found by
// tracing them - min_workforce (42 and 49 at work, 30000-54000 stone, no creep for 400 minutes), CR_REACH 40 (no
// enemy building that near), one or two enemy soldiers left in a territory (every target there "guarded" for good),
// the enemy's last buildings never seen (111 citizens, 125000 stone: THE SCOUT), 9 citizens against the last
// buildings under towers.
// One creep at a time per AI, every CR_EVERY a look:
//   THE TARGET  - a finished enemy building it knows (seen_by: seen, or remembered), not a wall's piece, the nearest
//                 to a finished building of its own first, however far (the creep starts from its ground and goes on
//                 from its towers), unguarded: no more than CR_FOES enemy soldiers in its territory or seen within
//                 CR_FOE_R (THE LAST SOLDIERS: without food they are not replaced, the crew takes them on), no more than CR_CITS of its citizens seen within
//                 CR_FOE_R (a crew of 4 among the owner's working citizens was beaten to death by them, 5 hp a blow
//                 from ten and more: 118 of 120 crew members lost in 8 games died, mostly so). The nearest to its own
//                 buildings first; one where a creep was dropped not again for CR_BAD_WAIT.
//   THE SPOT    - a tile at the edge of its best tower's range of the target - the range with its upgrades (the
//                 player's stats of the type: a Stone Age tower's 4 is 5 with them) - out of the reach of every enemy
//                 defence it knows or has explored (work.c wk_danger), on the crew's land, the one nearest its own
//                 buildings (the side it comes from). A tower as the target: from outside its reach where its own
//                 tower outranges it; else from in it, never where the enemy's outranges its own.
//   IN A TOWER'S REACH (the player 2026-11-16: "if the tower is placed exactly in range (with the upgrade) the
//                 citezens can savely build from behind, but you have to activly position them on athe far side"):
//                 the spot as far out as CR_EDGE past its own range but no farther than its sight (cr_reach: a tower
//                 fires on what is seen - range 6 towers of sight 5 stood 6.0 to 6.7 off their targets, ordered onto
//                 them, and never hurt them; 1.25 past laid them 7.2 off) - the farthest by half tiles, then the nearest its
//                 own (so the next towers go beside the first, not round the enemy tower) - and its crew builds from
//                 the far side. A probe (a range 4 Stone Age tower of the enemy's spawned by its base, 12 citizens):
//                 a tower 3.6 tiles off, its builders on the tiles beside it 4.5 to 5 off, lost 5 of 12; 4.5 off, 5 of
//                 12 and two foundations shot at 1 hp; 5.0 off (range + 1 still hits a tower) none - all 12 at full hp,
//                 the enemy tower down in 2.9 minutes by 4 towers. A tower's reach on a citizen is about a tile more
//                 than on a House (range 5: a House 5 off hit, 6 off not; builders 5.0 off a range 4 tower hit).
//                 QUICKLY (the player 2026-11-30: "placing inside the towers range is ok, and often needed, but the ai has
//                 to do it right, bring the tower up quickly, its citezens behind"): the foundation laid only when the
//                 whole crew but one stands within CR_THERE_EXPOSED of its place (half of it within 5 before: the
//                 foundation was shot down while the rest walked in), and a tower of it lost there - standing or going up -
//                 drops the creep at once (RETREAT) instead of laying the next one into the same fire. Measured with
//                 tests/probes/creep_tower.eeai (a Primitive tower of P3's 40% of the way to P2, both towers range 5,
//                 seeds 2, 3, 6, 7, 11, 12, 12 minutes): P2's citizens lost 30 against 41, foundations on the tower 9
//                 against 16, the tower down in 1 game either way - against an equal tower the foundation still dies in
//                 seconds, 5 or 15 builders (out-repairing works only against a tower it outranges).
//   THE OUTER BORDER (the player 2026-11-30: "towers and units in general dont auto attck in the outher border of their
//                 range, even if an manual attack order would work"): a unit's own search (unit_functions.find_target)
//                 takes what is within its range middle to middle, an attack reaches the target's edge - a tower hits
//                 another one at its range + 1 (the probe above: 5.0 off a range 4 tower). So the spot in a tower's
//                 reach lies past that tower's range by CR_OUT and within its own range + CR_EDGE and its sight, the
//                 farthest first; its tower ordered onto the target (ITS TOWERS ON THE TARGET), the other never takes
//                 on the foundation by itself. Before, the spot was capped by its own range (cr_reach): exactly the
//                 other's range when both were alike - creep_tower.eeai: a foundation 5.00 off a range 5 tower picked
//                 by its own search (its goal not ordered) the moment building began, gone at 15-20 hp.
//   BEHIND      - the crew's place: CR_BEHIND tiles past the spot's far edge, straight away from the target, out of
//                 the reach of every enemy defence it knows (by CR_MARGIN). Before, the crew built from wherever it
//                 came: the tower shot it, 65 hp in two shots - a crew of 8 was gone with the tower half up.
//   THE CREW    - CR_CREW of its citizens gathering or idle, stone and gold miners last (THE CREW'S CITIZENS), the nearest; CR_CREW_TOWER for a spot in a tower's reach
//                 (the foundation under its fire is out-repaired: 12 put up 1500 hp in under a minute). In the stalemate
//                 no min_workforce is kept back (without food the economy only piles up stone).
//   THE WALK    - the crew walks to its place behind the spot first; the first foundation is laid once half of it
//                 stands within CR_THERE tiles of it (laid at the start, a creep dropped on the way had paid for its
//                 tower - and the owner's soldiers came for a foundation in its land before the builders did).
//   THE TOWERS  - laid by the mod's own placement (place_foundation, as towns.c lays a town's), the crew sent to build
//                 them from its place behind (one elsewhere walks there first: a builder goes to the side of the
//                 foundation nearest it): a standing tower of the creep under CR_REPAIR of its hp first (a crew on the
//                 second let the first go from 1500 to 450), else the one going up, else the most damaged. Against a
//                 building CR_TOWERS_B towers at most (the second when the first stands and the target still does
//                 after CR_SECOND), against a tower CR_TOWERS_T, each laid when the one before stands ("2 or 3
//                 more"). A tower of it standing idle is ordered onto the target (one stood beside a Dock for minutes).
//   THE END     - the target gone: the next look picks the next target, nearest its buildings - its new towers among
//                 them, so it creeps on. Dropped (the target noted for CR_BAD_WAIT): enemy soldiers seen within
//                 CR_FOE_R of the spot while none of its towers there stands finished (seen: one remembered there
//                 dropped creeps whose way was clear) or as many of the owner's citizens as it has crew, fewer than
//                 CR_CREW_MIN of the crew left, no tower laid within CR_LAY_WAIT, its towers destroyed, CR_RELAY
//                 foundations destroyed, the target no worse CR_HIT_WAIT after a tower of it stood (a Dock stayed at
//                 3000 hp under one), CR_GIVEUP since it began; its towers going up are taken up again then (refunded).
// The crew is not held from the economy: between two towers a crew member may go to work again and is taken back by
// the next look; citizens_safety still sends them home from raiders (an army coming is the end of a creep anyway).
// Log: "# creep:".
// MEASURED 2026-11-28, with THE MODE, ITS SOLDIERS and THE TEMPLE. Normal games (4 AIs, 60-90 min: Continental from
// epoch 1, 3 and 9, Small Islands large from epoch 5): no creep in any, with the trigger of before either; one AI down
// to 12 citizens without food entered the mode and found no target. The Prehistoric stalemate (2 AIs held in epoch 0,
// Continental small, 300 min, seeds 4-6): the mode 3-9 times a game, 6-19 creeps, 1-9 targets down, the guard at the
// crew's place each time, the mode ended by a citizen trained 3-10 times; a Temple once (an enemy prophet known: it
// stood after 0.6 min, the tower followed). Held in the Stone Age (4 games) no game reached a stalemate: decided by
// minute 68-125. Not seen yet: the guard against rams, a guard of Stone Slingers trained from wood.
// With THE LIGHT PUSH and the guard of those with a food price (2026-11-29): tests/scenarios/stalemate_stone.eeai
// (seeds 4-7, 150 min): the mode on for 7 of 8 AIs, 4-12 creep lines an AI, a Temple first against the prophets the
// script gives (up to 5 a game), light pushes judged 2.5 and more and called back at 1.15-1.17 with nobody lost; 2 games
// decided (75, 94 min), 2 not (both sides out of stone - one with 4400 wood and 9700 gold trained no Slingers from
// them: the army's spending knows no stalemate yet). A fishing boat counts only gathering (any order: 25 rafts on a sea
// fished out kept an AI from the mode for good). 6 normal games (Continental from epoch 0, 1 twice and 3, Small Islands
// large from 1 and 5, 90 min): no creep; the mode 3 times - two AIs down to 2 and 5 citizens, one Stone Age map's food
// gone at minute 80 (57 citizens) - against 2 with HEAD's build (1 and 4 citizens).
// With THE STONE, the crew down to 1 (CR_CREW_LOW), no food needed in the mode (work.c) and diplo.c THE LAST ATTACK
// (2026-11-29, stalemate_stone.eeai seeds 4-11): decided 7 of 8 by minute 58-96 (before 5 of 8, the last at 137), 105
// creeps, 23 targets down (67, 16); in the mode stone the largest share of its citizens (18 of 44 wanted, food 0 - before
// 24 of 30 on food, which had no site). Undecided: seed 6, two shells of 2 citizens each with 398 and 518 stone and no
// creep for 75 minutes (one's citizens building, the other's targets guarded by 2 soldiers and 4 Sampsons).
// Before that, off by default: 8 games of 4 AIs from the first epoch on Continental small, seeds 3-10, on against off (the same
// DLL): at minute 60 citizens 325 against 342, soldiers 54 against 64, citizens killed 83 against 59, buildings 194
// against 195; 10.8 creeps a game, 29 of 86 against a tower, 1.1 targets down (drops: soldiers 25, the owner's
// citizens 17, no hurt done 12, no tower laid 11, the crew gone 10). The first version (no place behind, its spot by
// the type's range) 330 against 361 citizens, killed 67 against 53.
// The Prehistoric stalemate (the player 2026-11-16: "if you try a few epoch 0 games the creep might be the only way to
// win. When there is no food left and both players lost most of their army alredx"): 2 AIs held in epoch 0
// ([autotest] end_epoch=0), Continental small, 180 min, seeds 4-13, both creeping against neither: games decided 7
// against 5 (the decided ones over at 106 against 119 min on average), 5.6 targets down a game, the weaker side's
// buildings at the end 17 against 21 - but citizens 74 against 117 (both sides creep, both bleed). Drops: the owner's
// citizens 45, soldiers 24, no hurt done 17 (before the sight cap and the order off other buildings: 32 of 101).
// With THE STALEMATE (300 min, seeds 4-23): both creeping against neither - decided 12 against 11, citizens 71
// against 128, 2.6 targets down a game; one side creeping (P2, then P3, 40 games): the creeping side won 8, lost 9,
// 23 undecided - seeds its side had won without it were left undecided. Towers do hurt buildings (a Primitive tower 6
// a shot every 4 s on a Barracks or a Town Center; three or four bring a tower down in two minutes), but a creep
// costs its side more citizens than it takes from the other: no tiebreaker yet between two of the mod's AIs.
// With the fixes after (600 min, seeds 4-23, 80 games): decided both creeping 16 of 20, neither 4 (other runs of the
// same: 8 and 12 - the games are not repeatable); one side creeping: P2 won 8 lost 3, P3 won 3 lost 9 (the P3 seat
// loses most games anyway). The undecided ones with both creeping end at 0-7 citizens a side but one, where nobody
// can build any more.
#define CR_EVERY 4000
#define CR_REACH 1000   // no cap: the nearest first (a stalemate of 500 minutes: the enemy's last buildings more than 40 tiles from any of its own, no creep)
#define CR_FOE_R 12
#define CR_IN 0.3f          // the spot this far inside its tower's range of the target (middle to middle, a House's size)
#define CR_MARGIN 1.0f      // ... and this far outside every other enemy defence's reach
#define CR_BEHIND 2.0f      // the crew's place: this far past the spot's far edge
#define CR_REPAIR 0.6f      // a standing tower of the creep under this share of its hp is repaired before the next is built
#define CR_EDGE 0.75f       // in a tower's reach: the spot this far past its own range at most (IN A TOWER'S REACH; 1.25 laid range 6 towers 7.07 and 7.2 off an enemy tower: they never fired; 1.0 a range 5 one 6.0 off a tower, ordered by the message: no hurt in a minute, creep_tower.eeai seed 3)
#define CR_OUT 0.5f         // THE OUTER BORDER: a spot in a tower's reach this far past that tower's range at least
#define CR_AT 2             // a crew member this near its place is there
#define CR_CREW 4
#define CR_CREW_TOWER 12
#define CR_CITS 2
#define CR_FOES 2   // THE LAST SOLDIERS: this many of the enemy's soldiers seen about a target or its spot are taken on by the crew
#define CR_RELAY 3
#define CR_CREW_MIN 2
#define CR_TOWERS_B 2
#define CR_TOWERS_T 4
#define CR_SECOND 90000
#define CR_LAY_WAIT 120000   // from the start: the walk, then the foundation
#define CR_THERE 5
#define CR_THERE_EXPOSED 3   // ... in a tower's reach: this near its place (its place is out of that tower's reach by CR_MARGIN only)
#define CR_GIVEUP 900000
#define CR_HIT_WAIT 60000   // a tower of it standing this long and the target no worse: dropped (a Dock, ordered on, stayed at 3000 for minutes)
#define CR_BAD 16
#define CR_BAD_WAIT 600000
#define CR_AGAIN 20000      // after a creep ends or is dropped, the next look for a target
#define CR_TRIES 12         // targets tried for a spot a look
#define CR_STARVED 180000   // THE STALEMATE: this long without a citizen gathering food, in a stalemate all the while (cr_stalemate)
#define CR_FOOD_BACK 0.5f   // THE MODE off again: the food coming in at this share of what training citizens nonstop takes ...
#define CR_FOOD_MIN 100.0f  // ... or this much a minute (about a Town Center's nonstop: 50 food each 28 s; with 2 and 3 of them
                            // 16 deer and 4 forage patches brought 100-120, 8 deer 40-65) ...
#define CR_FED 120000       // ... this long (the income rate is smoothed over about 2 minutes: a hunt's first loads are a spike)
#define CR_ARMY_PCT 25      // ... which it is not with this many soldiers to 100 citizens
#define CR_WOOD 100         // ITS SOLDIERS: wood to train more with - this much in stock, or a citizen gathering it
#define CR_CREW_LOW 1       // THE LAST CITIZENS: a crew this small against a building when no more are left (3 until 2026-11-29 - the
                            // player: "do the remaining citezens atleast go back to stone until they have enough for a tower?" -
                            // an AI's last citizen beside 518 stone never laid one)
#define CR_CREW_EXPOSED 6   // ... and in a tower's reach (the last enemy buildings under its towers: 9 citizens left and 9000 stone never went for them)
#define CR_SCOUT_WAIT 180000   // a scout's walk to one place at most
#define CR_SCOUT_AGAIN 300000  // a place looked at this recently is not scouted
#define CR_OWN 1024
#define CR_CAND 512
internal struct cr_st {
    uint32_t t, start_t, end_t, laid_t, stood_t, log_t; int hp_stood;   // hp_stood: the target's hp when its first tower stood
    ee_unit *target; int tid, ttype, tower, exposed, lays; ivec2 tp;   // tower: the target is a defence; exposed: its spot in the target's reach; lays: foundations laid
    ivec2 spot, behind; int ntow; ee_unit *tow[CR_TOWERS_T]; int tow_id[CR_TOWERS_T];
    int ncrew; ee_unit *crew[CR_CREW_TOWER]; int crew_id[CR_CREW_TOWER];
    struct { int id; uint32_t t; } bad[CR_BAD]; int nbad;
    unsigned started, laid, down, dropped, sends;
    uint32_t fed_t; int crew0;
    ee_unit *temple; int temple_id; uint32_t temple_t;   // THE TEMPLE going up for this creep; temple_t: the last look for its spot
    uint32_t rich_t; uint8_t mode, can, wood, prophets;   // THE MODE: rich_t since when the food comes in at CR_FOOD_BACK (0: it doesn't), can: a tower it can build, wood: wood to train soldiers with (ITS SOLDIERS), prophets: an enemy prophet known (THE STONE)
    uint32_t sl_t; unsigned slingers, ranges; ee_unit *range; int range_id;   // THE SLINGERS: the last order, soldiers ordered so far; the building for them laid (so far, the last)
    ee_unit *scout; int scout_id; uint32_t scout_t; ivec2 scout_to; unsigned scouted;   // THE SCOUT: one citizen out to find the enemy's buildings   // fed_t: the last look with the food at CR_FOOD_LOW or no stalemate (0: none yet); crew0: the crew at the start
} g_cr[PLAYER_SLOTS];
internal int bd_send(ee_player *pl, ee_unit *cit, ee_unit *building);   // build.c
internal int bd_pays(ee_player *pl, int type, const int *com);
// a unit of the creep's list still that unit (its serial: the address of one freed may be another's by now), its,
// alive and on the map
internal int cr_alive(ee_player *pl, ee_unit *u, int id) {
    return unit_same(u, id) && unit_get_owner(u) == pl && unit_alive(u) && unit_on_map(u);
}
internal int cr_is_bad(struct cr_st *c, int id, uint32_t now) {
    for (int k = 0; k < c->nbad && k < CR_BAD; k++) if (c->bad[k].id == id && now >= c->bad[k].t && now - c->bad[k].t < CR_BAD_WAIT) return 1;
    return 0;
}
// THE TEMPLE (the player 2026-11-28: "temple creep is an important part of it if the enemy still has prophets. elswise
// the towers are easily brought down or worse the citezens get plaqued"): while it knows of an enemy prophet (seen, or
// remembered) and none of its finished Temples has both the spot and the crew's place in its reach (build.c bd_reach:
// 8 tiles, more with its range techs), a creep's first building is a Temple at the crew's place - the towers wait
// until it stands. No Temple it can build or pay: the towers as before.
internal int cr_prophets(ee_player *pl) {
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_player *o = unit_get_owner(it.u);
        if (it.td && unit_type_get_id(it.td) == UT(PROPHET) && o && o != pl && player_get_index(o) > 0 && is_enemy(pl, o) && unit_alive(it.u) && seen_by(it.u, pl)) n++;
    }
    return n;
}
internal int cr_temple_covers(ee_player *pl, ivec2 a, ivec2 b) {
    int r = bd_reach(pl, UT(B_TEMPLE));
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || unit_type_get_id(td) != UT(B_TEMPLE) || !unit_alive(u) || !unit_is_built(u)) continue;
        ivec2 p = unit_get_tile(u);
        if (ivec2_dist2(p, a) <= r * r && ivec2_dist2(p, b) <= r * r) return 1;
    }
    return 0;
}
// the end of a creep: dropped (why) or done (why NULL: its target gone)
internal void cr_end(unsigned idx, struct cr_st *c, uint32_t now, const char *why) {
    if (why) { c->bad[c->nbad++ % CR_BAD].id = c->tid; c->bad[(c->nbad - 1) % CR_BAD].t = now ? now : 1; c->dropped++; }
    else c->down++;
    if (g_log) log_locked("# creep: P%u at %.1f min: the creep on %d at %d,%d %s after %.1f min - %d towers laid there (%u creeps, %u targets down, %u dropped so far)\n",
                          idx, now / 60000.0, c->ttype, c->tp.x, c->tp.y, why ? "dropped:" : "done: its target is gone", (now - c->start_t) / 60000.0, c->ntow,
                          c->started, c->down, c->dropped);
    if (why && g_log) log_locked("# creep: P%u   why: %s\n", idx, why);
    // dropped: its towers going up taken up, refunded (world.c foundation_take_up) - a foundation left
    // in another's land drew build.c's builders to it
    for (int k = 0; why && k < c->ntow; k++)
        if (unit_same(c->tow[k], c->tow_id[k]) && !unit_is_built(c->tow[k])) foundation_take_up(c->tow[k]);
    if (why && unit_same(c->temple, c->temple_id) && unit_alive(c->temple) && !unit_is_built(c->temple))
        foundation_take_up(c->temple);
    c->temple = NULL; c->temple_id = 0; c->temple_t = 0;
    c->target = NULL; c->ntow = 0; c->ncrew = 0; c->end_t = now ? now : 1;
}
// enemy citizens (they fight) pl sees within r of p
internal int cr_cits(ee_player *pl, ivec2 p, int r) {
    int n = 0;
    for (struct grid_it it = grid_it_box(p.x, p.y, r, 1); grid_it_next(&it); ) {
        ee_player *o = unit_get_owner(it.u);
        if (o && o != pl && player_get_index(o) > 0 && is_citizen_type(unit_type_get_id(it.td)) && unit_alive(it.u) && is_enemy(pl, o) && seen_by(it.u, pl)) n++;
    }
    return n;
}
// the enemy's soldiers it sees within r of p (land units with an attack, not citizens)
internal int cr_soldiers(ee_player *pl, ivec2 p, int r) {
    int n = 0;
    for (struct grid_it it = grid_it_box(p.x, p.y, r, 1); grid_it_next(&it); ) {
        ee_player *o = unit_get_owner(it.u);
        if (!it.td || !o || o == pl || player_get_index(o) <= 0 || !unit_alive(it.u) || unit_type_get_class_id(it.td) != CLS_LAND ||
            is_citizen_type(unit_type_get_id(it.td)) || unit_type_get_attack(it.td) <= 0 || !is_enemy(pl, o) || !seen_by(it.u, pl)) continue;
        n++;
    }
    return n;
}
// the enemy defences it knows covering q (but skip, the target)
internal int cr_covered(unsigned idx, ivec2 q, ee_unit *skip) {
    for (int k = 0; k < g_threat[idx].n; k++) {
        struct defence *d = &g_threat[idx].d[k];
        // the target's entry by its tile (one defence a tile there; a building stays put): d->u is up to 5 s old
        // (threat_refresh) - by its address alone a defence freed since could be skipped as the target
        if (skip && d->x == unit_get_x(skip) && d->y == unit_get_y(skip)) continue;
        float r = d->range + CR_MARGIN, dx = (float)(q.x - d->x), dy = (float)(q.y - d->y);
        if (dx * dx + dy * dy <= r * r) return 1;
    }
    return 0;
}
// pl's range of a ttype, with its upgrades
internal float cr_range(ee_player *pl, int ttype) {
    ee_unit_stats *st = player_stats_of(pl, ttype);
    ee_unit_type *td = type_data(ttype);
    return st ? unit_stats_get_range(st) : td ? unit_type_get_range(td) : 0.0f;
}
// how far a tower of pl's ttype hits what it doesn't see by others: its range, but no farther than its sight (with
// its upgrades both) - a tower fires only on what is seen, and its builders behind it see less far than it does
// (range 6 towers of sight 5 stood 6.0 to 6.7 off their targets, ordered onto them, for minutes without a shot that
// hurt; one of range 4 hit a tower 5.0 off)
internal float cr_reach(ee_player *pl, int ttype) {
    ee_unit_stats *st = player_stats_of(pl, ttype);
    float rng = cr_range(pl, ttype), sight = st ? unit_stats_get_sight(st) : 0.0f;
    return sight > 0.0f && sight < rng ? sight : rng;
}
// a spot for a tower of ttype within its range of target, nearest to the own buildings own[0..nown), out of the reach
// of every enemy defence it knows but skip (NULL: every one), with its crew's place behind it (BEHIND); 0 none
internal int cr_spot(ee_player *pl, unsigned idx, int ttype, ee_unit *target, ee_unit *skip, unsigned land, const ivec2 *own, int nown, ivec2 *out, ivec2 *behind) {
    ee_unit_type *td = type_data(ttype), *gd = unit_get_type_data(target);
    if (!td || !gd) return 0;
    float rng = cr_range(pl, ttype), sight = cr_reach(pl, ttype), half = (float)(unit_type_get_size(gd) - 2) * 0.5f, own_half = (float)unit_type_get_size(td) * 0.5f;
    if (!(rng > 2.0f) || rng > 30.0f) return 0;
    float r1 = sight + (half > 0.0f ? half : 0.0f) - CR_IN, r0 = r1 - 1.5f;   // a ring at the edge of its reach (a building larger than a House: its half beyond)
    if (skip) {   // in the target tower's reach: THE OUTER BORDER - past the other's range, within its own range + CR_EDGE and its sight
        ee_unit_stats *st = player_stats_of(pl, ttype);
        float own_sight = st ? unit_stats_get_sight(st) : rng, er, ea;
        if (!defence_stats(skip, &er, &ea)) return 0;
        r1 = rng + CR_EDGE < own_sight ? rng + CR_EDGE : own_sight;
        r0 = er + CR_OUT;
        if (r0 > r1) return 0;   // no border: its own reach ends where the other's own search does
    }
    ivec2 t = unit_get_tile(target);
    int box = (int)r1 + 1, best = 0x7FFFFFFF;
    for (int ax = -box; ax <= box; ax++)
        for (int ay = -box; ay <= box; ay++) {
            float d2 = (float)(ax * ax + ay * ay), d = sqrtf(d2);
            ivec2 q = iv2(t.x + ax, t.y + ay);
            if (d2 > r1 * r1 || d2 < r0 * r0 || d < 1.0f || (land && area_id(q, 2) != land) || cr_covered(idx, q, skip) || (!skip && wk_danger(idx, q)) || !can_place_open(pl, ttype, q)) continue;
            float k = (own_half + CR_BEHIND) / d;
            ivec2 b = iv2(q.x + (int)lroundf((float)ax * k), q.y + (int)lroundf((float)ay * k));
            if ((land && area_id(b, 2) != land) || cr_covered(idx, b, NULL) || (!skip && wk_danger(idx, b))) continue;   // its crew out of every reach (in the target's: by CR_MARGIN - wk_danger's 2 left no place behind a tower's equal)
            int sc = 0x7FFFFFFF;
            for (int j = 0; j < nown; j++) { int e = ivec2_dist2(own[j], q); if (e < sc) sc = e; }
            if (skip) sc = (int)((r1 - d) * 2.0f) * 0x100000 + (sc < 0xFFFFF ? sc : 0xFFFFF);   // the farthest by half tiles first, then the nearest its own (the next beside the first: by the first's place a third went round the enemy tower to its far side)
            if (sc < best) { best = sc; *out = q; *behind = b; }
        }
    return best < 0x7FFFFFFF;
}
// a crew member to its place behind the spot; 1 there
internal int cr_to_place(struct cr_st *c, ee_unit *u) {
    if (ivec2_dist2(unit_get_tile(u), c->behind) <= CR_AT * CR_AT) return 1;
    ee_goal *g = unit_get_goal(u);
    float bx = (float)c->behind.x + 0.5f, by = (float)c->behind.y + 0.5f;
    if (unit_get_frozen(u) || unit_get_ai_held(u) || unit_get_busy(u) || (g && goal_is_location(g) && fabsf(goal_get_dest_x(g) - bx) < 1.5f && fabsf(goal_get_dest_y(g) - by) < 1.5f)) return 0;
    unit_goal(u, goal_move(bx, by), 0, 0x1F40);
    return 0;
}
// pl's citizens gathering food now (the resource manager's food list, those with a gather goal)
internal int cr_gatherers(ee_civ_mgr *cm, int res) {   // res: the stock's index - 2 food, 3 wood
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    uint8_t *list = rm ? resource_mgr_list_at(rm, res) : NULL;
    int n = 0;
    for (unsigned k = 0, first = list ? deque_front(list) : 0, cnt = list ? deque_count(list) : 0; k < cnt && k < 1024; k++) {
        ee_unit *u = deque_at(list, first + k);
        ee_goal *g = u && unit_alive(u) ? unit_get_goal(u) : NULL;
        if (g && goal_is_gather(g)) n++;
    }
    return n;
}
// THE CREW'S CITIZENS (the player 2026-11-29: "the ai still keeps citezens on stone and gold in creep mode right? while
// it should be able to take these workers, it should only when nothing else is left"): the crew is taken by its
// citizens' work - the idle (and the rest) first, then iron's gatherers (soldiers of iron cost food), wood's (Slingers,
// a Temple), gold's and last stone's (the towers' own price) - and the nearest among equals. Before, the nearest free:
// stone and gold mined for the creep stood still while it went on (two scripted Stone Age stalemates stayed
// undecided with both sides out of stone).
#define CR_RANK_MINE 3   // ... from this rank on: gold, stone
struct cr_free { ee_unit *u; ivec2 p; int rank; };
// A CITIZEN ON FOOD stays at it (the player 2026-11-30: "in creep mode it can pulls citezens from any task, since it
// asumes that further resources gathering is useless anyways, a citezens that can gather food should be the critical
// exception"): the food is what ends the stalemate, and cr_ranks knew no food list - a hunter ranked as an idle
// citizen, taken first. Gathering at a site of food: an animal, its carcass, a bush, a field.
internal int cr_on_food(ee_unit *u) {
    ee_goal *g = unit_get_goal(u);
    ee_unit *site = g && !strcmp(rtti_name(g), "EEUGGather@@") ? goal_get_site(g) : NULL;
    return site && unit_get_resource(site) == 2;
}
// the lists hold the citizens' serials, not their addresses (lockstep: a unit's address is its PC's allocator's, no
// key to look up by - the serial is the same on every PC; ter_int_cmp: serials are positive, the difference fits)
internal void cr_ranks(ee_civ_mgr *cm, struct cr_free *f, int n) {
    static const int rank[7] = { 0, 0, 0, 2, 4, 3, 1 };   // by the stock's index: food 0, wood 2, stone 4, gold 3, iron 1
    static int on[7][1024];
    static int non[7];
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    for (int r = 3; r < 7; r++) {
        uint8_t *list = rm ? resource_mgr_list_at(rm, r) : NULL;
        non[r] = 0;
        for (unsigned k = 0, first = list ? deque_front(list) : 0, cnt = list ? deque_count(list) : 0; k < cnt && k < 1024; k++) {
            ee_unit *u = deque_at(list, first + k);
            if (u) on[r][non[r]++] = unit_get_serial(u);
        }
        sim_sort(on[r], (size_t)non[r], sizeof on[r][0], ter_int_cmp);
    }
    for (int k = 0; k < n; k++) {
        int id = unit_get_serial(f[k].u);
        for (int r = 3; r < 7; r++)
            if (rank[r] > f[k].rank && sim_bsearch(&id, on[r], (size_t)non[r], sizeof on[r][0], ter_int_cmp))
                f[k].rank = rank[r];
    }
}
// THE STALEMATE's other marks (the player 2026-11-28: "a special case meant for when the ai has mostly citecens left and
// no food income, its a desperate attempt to bring a stalemate to an end and not a general tactic"): no food it could
// pay a citizen with, no fishing boat of its at work, and its land soldiers fewer than CR_ARMY_PCT of its citizens - an AI
// whose citizens sit in a Fortress through a raid, or that gathers no food because it has plenty, is in no stalemate;
// nor one with a farm it can build and pay (the player 2026-11-16: "Epoch 0 and 1 only skirmish or special scenarios"
// - by what it can do, not by its epoch): its food comes back. Every land soldier counts, those without a food price
// too (the Slinger, the Sampson, the bowmen: wood and gold) - counted only with one, the mode came on 7 times in 4 of 6
// normal games (Continental from epoch 0, 1 and 3; an army of bowmen and 45 to 87 citizens)
internal int cr_stalemate(ee_player *pl, int *ncit) {
    int cits = 0, sold = 0, ctype = 0, boats = 0;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u)) continue;
        int type = unit_type_get_id(td);
        if (is_fishing_boat(type)) { ee_goal *g = unit_get_goal(u); boats += g && goal_is_gather(g); continue; }   // gathering: with any order, 25 rafts with the sea fished out kept an AI from the mode for good
        if (is_citizen_type(type)) { cits++; ctype = type; }
        else if (unit_type_get_class_id(td) == CLS_LAND) sold++;   // land soldiers: ships and aircraft end no stalemate on land
    }
    *ncit = cits;
    if (boats || sold * 100 >= cits * CR_ARMY_PCT) return 0;
    if (can_build(pl, UT(B_FARM)) && player_get_stock(pl, 3) >= unit_cost(pl, UT(B_FARM), 3))
        return 0;   // a farm: its food comes back
    return !ctype || player_get_stock(pl, 2) < unit_cost(pl, ctype, 2);
}
// THE SCOUT: no enemy building known within reach - one free citizen walks to the open land on its own land looked at
// longest ago (never first, then the nearest), one place after the other (a stalemate of 500 minutes: 111 citizens and
// 125000 stone, the enemy's last buildings never seen)
internal void cr_scout(ee_player *pl, unsigned idx, struct cr_st *c, uint32_t now, ivec2 from) {
    if (c->scout && cr_alive(pl, c->scout, c->scout_id) && now - c->scout_t < CR_SCOUT_WAIT && ivec2_dist2(unit_get_tile(c->scout), c->scout_to) > 16) return;
    unsigned land = area_id(from, 2);
    int best = -1; uint32_t bago = 0; int bd = 0x7FFFFFFF;
    for (int r = 0; r < g_ter.n; r++) {
        struct ter_terr *t = &g_ter.t[r];
        if (t->water || (land && area_id(t->c, 2) != land)) continue;
        uint32_t ago = intel_looked_ago(pl, t->c.x, t->c.y);
        if (ago < CR_SCOUT_AGAIN) continue;
        int d = ivec2_dist2(t->c, from);
        if (ago > bago || (ago == bago && d < bd)) { best = r; bago = ago; bd = d; }
    }
    if (best < 0) return;
    ivec2 to = g_ter.t[best].c;
    ee_unit *sc = NULL; int sd = 0x7FFFFFFF;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !is_citizen_type(unit_type_get_id(td)) || !(citizen_free(u, 0) || citizen_free(u, 1)) || cr_on_food(u) || (land && area_id(unit_get_tile(u), 2) != land)) continue;   // A CITIZEN ON FOOD stays
        int d = ivec2_dist2(unit_get_tile(u), to);
        if (d < sd) { sd = d; sc = u; }
    }
    if (!sc) return;
    unit_goal(sc, goal_move((float)to.x + 0.5f, (float)to.y + 0.5f), 0, 0x1F40);
    c->scout = sc; c->scout_id = unit_get_serial(sc); c->scout_t = now ? now : 1; c->scout_to = to; c->scouted++;
    if (g_log) log_locked("# creep: P%u at %.1f min: no enemy building known - a scout to %d,%d (%s, %u so far)\n", idx, now / 60000.0, to.x, to.y,
                          bago == 0xFFFFFFFFu ? "never looked at" : "looked at long ago", c->scouted);
}
// ITS TOWER: the best of the line it may build, its price aside (world.c may_build) - defence.c tower_newest asks the
// game's can_build, which asks the price too: with its stone under a tower's (175 in the Stone Age) an AI had no tower
// type, THE MODE counted as off (creep_mode wants one it can build) and THE STONE held none - its citizens never went
// back to stone for one (a scripted Stone Age game, seed 6: 4-7 citizens, 10 stone, 40 minutes so)
internal int cr_tower(ee_player *pl) {
    for (int i = TOWER_LINE_N - 1; i >= 0; i--)
        if (ut_has(g_ut[k_tower_line[i]]) && may_build(pl, g_ut[k_tower_line[i]])) return g_ut[k_tower_line[i]];
    return 0;
}
// THE SLINGERS (the player 2026-11-28: "stoneslingers (no need for food, good as support army if wood is still
// availabe)"; 2026-11-29, the threat build-up shelved and this asked for alone: "yes to both" - in a stalemate one AI sat
// on 4400 wood and 9700 gold and trained none): in the mode, while it has wood (creep_wood), what the priority list does
// not hold of its wood, gold and iron (the row "creep": the next tower's stone and a Temple's stay) beyond CR_SL_KEEP
// goes into the strongest ranged land soldier with neither a food nor a stone price an idle building of its trains (the
// Slinger, the Simple Bowman ...) - up to CR_SL_N every CR_SL_EVERY, in its population room. They stand with the crew
// and push only far stronger (stations.c THE LIGHT PUSH). No building of its trains them (none of 16 AIs had an Archery
// Range at minute 20 of the scripted Stone Age stalemates; 2 of 8 games trained any): it lays that building by its base
// (build.c bd_spot), paid from what the priority list does not hold; build.c's builders put it up. Measured
// (stalemate_stone.eeai seeds 4-11): 10 such buildings laid, Slingers trained in 7 of 8 games (3-16 a side; before 2),
// decided 7 of 8 by minute 50-98 (before 8 of 8, 49-129); the undecided: one side's 45 soldiers, most of them its guard
// (THE CREEP'S LAST SOLDIERS), against 2 citizens and their towers.
#define CR_SL_EVERY 10000
#define CR_SL_KEEP 100
#define CR_SL_N 5
internal int cr_light_type(ee_player *pl, const int *vis) {
    int best = 0;
    for (int t = 0; t < G_TYPES_N; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || !land_soldier(t) || !ap_no_aa(t) || soldier_score(t) <= 0 || unit_type_get_range(td) <= 2.0f) continue;
        if (unit_cost(pl, t, 2) > 0 || unit_cost(pl, t, 4) > 0 || (best && soldier_score(t) <= soldier_score(best)) || !can_build(pl, t)) continue;
        int pays = 1, paid = 0;
        for (int r = 3; r < 7; r++) { int c = unit_cost(pl, t, r); paid |= c > 0; if (vis[r] < c) pays = 0; }
        if (paid && pays && ap_trains_now(pl, t)) best = t;
    }
    return best;
}
internal int cr_light_kind(ee_player *pl) {   // the kind, its price and buildings aside (priority.c prio_buildable: may_build asks for a building that makes it)
    int best = 0;
    for (int t = 0; t < G_TYPES_N; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || !land_soldier(t) || !ap_no_aa(t) || soldier_score(t) <= 0 || unit_type_get_range(td) <= 2.0f) continue;
        if (unit_cost(pl, t, 2) > 0 || unit_cost(pl, t, 4) > 0 || (best && soldier_score(t) <= soldier_score(best)) || !prio_buildable(pl, t)) continue;
        if (unit_cost(pl, t, 3) + unit_cost(pl, t, 5) + unit_cost(pl, t, 6) <= 0 || !ap_producer(pl, t)) continue;   // one that is trained (a hero, Grigor II, passed the epoch's test)
        best = t;
    }
    return best;
}
internal void cr_sl_building(ee_player *pl, unsigned idx, struct cr_st *c, ee_civ_mgr *cm, ee_unit_mgr *um, uint32_t now) {
    int kind = cr_light_kind(pl), mk = kind ? ap_producer(pl, kind) : 0, h = 0, busy = 0;
    if (!mk) return;
    am_bld(um, mk, &h, &busy);
    if (h || cr_alive(pl, c->range, c->range_id) || !may_build(pl, mk) || prio_refuses(pl, mk) || !bd_pays(pl, mk, g_bd_com[idx])) return;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    ivec2 at;
    if (!build_mgr_has_base(bm) || !bd_spot(pl, idx, mk, iv2(build_mgr_get_base_x(bm), build_mgr_get_base_y(bm)), 3, 12, &at)) return;
    ee_unit *b = lay_foundation(pl, mk, at.x, at.y);
    if (!b) return;
    c->range = b; c->range_id = unit_get_serial(b); c->ranges++;
    if (g_log) log_locked("# creep: P%u at %.1f min: a building for its Slingers (type %d, for type %d) laid at %d,%d (%u so far)\n", idx, now / 60000.0, mk, kind, at.x, at.y, c->ranges);
}
internal void cr_slingers(ee_player *pl, unsigned idx, struct cr_st *c, ee_civ_mgr *cm, uint32_t now) {
    if (!c->mode || !c->wood || (c->sl_t && now >= c->sl_t && now - c->sl_t < CR_SL_EVERY)) return;
    c->sl_t = now ? now : 1;
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    cr_sl_building(pl, idx, c, cm, um, now);
    int res[7] = { 0 }, vis[7] = { 0 };
    prio_hold(pl, S_MIL | S_ORDER, res, NULL);
    for (int r = 3; r < 7; r++) vis[r] = r == 4 ? 0 : player_get_stock(pl, r) - res[r] - CR_SL_KEEP;
    int room = unit_limit(pl) - unit_mgr_get_in_production(um) - player_population(pl, 1, 0) - 2;
    int t = room > 0 ? cr_light_type(pl, vis) : 0, n = CR_SL_N;
    for (int r = 3; t && r < 7; r++) { int cst = unit_cost(pl, t, r); if (cst > 0 && vis[r] / cst < n) n = vis[r] / cst; }
    if (n > room) n = room;
    if (!t || n <= 0) return;
    int req[4] = { t, n, 0, 0 };
    unsigned got = 0;
    g_priority_mil = 1;   // the stock above what the list holds pays, not the military account's share
    hook_train_units(um, req, (uintptr_t)&got);
    g_priority_mil = 0;
    c->slingers += got;
    if (g_log && got)
        log_locked("# creep: P%u at %.1f min: %u of type %d ordered from its wood and gold (%u so far; bank wood %d "
                   "gold %d iron %d)\n", idx, now / 60000.0, got, t, c->slingers, player_get_stock(pl, 3),
                   player_get_stock(pl, 5), player_get_stock(pl, 6));
}
// RETREAT (the player 2026-11-30: "if the tower fails, they should retreat imediatly, not just stand around confused
// until the are killed"): a creep dropped sends its crew home to its base - before, a dropped creep let its crew go
// with the order it had, and builders of a foundation shot down stood beside it in the enemy tower's reach until work.c
// or citizens_safety came for them (P3 at 137.5 min in his Prehistoric game: three foundations 5.8 tiles off a range 6
// tower, destroyed in 20 s, laid again each time)
internal void cr_retreat(ee_player *pl, struct cr_st *c, ee_build_mgr *bm) {
    if (!build_mgr_has_base(bm)) return;
    float bx = (float)build_mgr_get_base_x(bm) + 0.5f, by = (float)build_mgr_get_base_y(bm) + 0.5f;
    for (int k = 0; k < c->ncrew; k++) {
        ee_unit *u = c->crew[k];
        if (!cr_alive(pl, u, c->crew_id[k]) || unit_get_frozen(u) || unit_get_ai_held(u) || ivec2_dist2(unit_get_tile(u), c->spot) > CR_FOE_R * CR_FOE_R) continue;   // one gone back to work between two towers stays at it
        unit_goal(u, goal_move(bx, by), 0, 0x1F40);
    }
}
internal void reach_unbuilt(ee_player *pl, unsigned idx, struct cr_st *c);   // below
internal void creep_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    struct cr_st *c = &g_cr[idx];
    if (!pl || GAME_AI(idx)) return;
    if (now < c->t) memset(c, 0, sizeof *c);
    if (c->t && now - c->t < CR_EVERY) return;
    c->t = now ? now : 1;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int ttype = cr_tower(pl);
    if (!bm) return;
    {   // THE MODE: on after CR_STARVED of the stalemate, off again at CR_FOOD_BACK (CR_FOOD_MIN at most) for CR_FED
        // (not by a citizen trained: a few deer paid one, the mode ended and was back 6 minutes later)
        int cits = 0, stale = cr_stalemate(pl, &cits);
        float want = cz_nonstop_food(pl), rate = g_rate[idx].rate[2], back = CR_FOOD_BACK * want;
        if (back > CR_FOOD_MIN) back = CR_FOOD_MIN;
        c->can = ttype != 0;   // ITS TOWER: one it may build, paid or not yet
        c->wood = player_get_stock(pl, 3) >= CR_WOOD || cr_gatherers(cm, 3) > 0;
        c->prophets = c->mode && cr_prophets(pl) > 0;
        if (!c->fed_t || (!c->mode && (cr_gatherers(cm, 2) || !stale))) c->fed_t = now ? now : 1;
        if (!c->mode || rate < back || back <= 0) c->rich_t = 0;
        else if (!c->rich_t) c->rich_t = now ? now : 1;
        if (c->mode && c->rich_t && now - c->rich_t >= CR_FED) {
            c->mode = 0; c->rich_t = 0; c->fed_t = now ? now : 1;   // CR_STARVED anew (from the mode's start: back in it at the next look, its hunters between two animals)
            if (g_log) log_locked("# creep: P%u at %.1f min: food comes in again (%.0f a minute, %.0f or more for %d s; training citizens nonstop takes %.0f) - the stalemate is over, no creep, its soldiers push again\n",
                                  idx, now / 60000.0, (double)rate, (double)back, CR_FED / 1000, (double)want);
            if (c->target) cr_end(idx, c, now, "food comes in again: no stalemate any more");
        } else if (!c->mode && now - c->fed_t >= CR_STARVED) {
            c->mode = 1;
            if (g_log) log_locked("# creep: P%u at %.1f min: a stalemate - %d citizens, no food and none gathered for %d s: tower creep, its soldiers with a food price guard it, the others push only %s\n", idx, now / 60000.0, cits, CR_STARVED / 1000,
                                  c->wood ? "when far stronger" : "not at all (no wood)");
        }
    }
    cr_slingers(pl, idx, c, cm, now);   // THE SLINGERS
    threat_refresh(pl, now);
    reach_unbuilt(pl, idx, c);   // NOT UNDER AN ENEMY'S GUNS: its foundations in a known defence's reach taken up
    // the creep going on: its target, towers and crew as they are
    if (c->target) {
        int m = 0;
        for (int k = 0; k < c->ntow; k++) if (cr_alive(pl, c->tow[k], c->tow_id[k])) { c->tow[m] = c->tow[k]; c->tow_id[m++] = c->tow_id[k]; }
        int lost = m < c->ntow;   // a tower of it, standing or going up, destroyed since the last look
        c->ntow = m; m = 0;
        for (int k = 0; k < c->ncrew; k++) if (cr_alive(pl, c->crew[k], c->crew_id[k])) { c->crew[m] = c->crew[k]; c->crew_id[m++] = c->crew_id[k]; }
        c->ncrew = m;
        // the target still that unit by its serial before anything of it is read: the address of one freed since the
        // last look may be another's (the heap reuses addresses differently on each PC)
        ee_unit *tg = unit_same(c->target, c->tid) ? c->target : NULL;
        ee_player *to = tg ? unit_get_owner(tg) : NULL;
        int stood = 0, going = -1;
        for (int k = 0; k < c->ntow; k++) { if (unit_is_built(c->tow[k])) stood++; else going = k; }
        if (stood && !c->stood_t) { c->stood_t = now ? now : 1; c->hp_stood = tg ? unit_get_hp(tg) : 0; }
        // the owner's citizens in its towers' reach: they shoot those first (a tower 3.6 off a Barracks, 6 a shot, left
        // it at full hp for a minute with 9 of the owner's units about) - the minute for the target starts again
        if (c->stood_t && cr_cits(pl, c->spot, (int)cr_reach(pl, ttype) + 2)) {
            c->stood_t = now ? now : 1; c->hp_stood = tg ? unit_get_hp(tg) : 0;
        }
        if (!to || !unit_alive(tg) || !is_enemy(pl, to)) { cr_end(idx, c, now, NULL); return; }
        const char *why = c->exposed && lost ? "its tower in the enemy tower's reach was destroyed" :   // RETREAT
                          c->ncrew < (c->crew0 < CR_CREW_MIN ? c->crew0 : CR_CREW_MIN) && !stood ? "its crew is gone" :
                          !stood && cr_soldiers(pl, c->spot, CR_FOE_R) > CR_FOES ? "enemy soldiers came before a tower stood" :
                          !stood && c->ncrew < c->crew0 && cr_cits(pl, c->spot, CR_FOE_R) >= c->ncrew ? "the owner's citizens there outnumber its crew" :
                          !c->ntow && !c->temple && c->lays >= CR_RELAY ? "its foundations were destroyed" :
                          !c->ntow && !c->temple && c->laid_t && now - c->laid_t >= CR_LAY_WAIT ? (c->lays ? "its towers were destroyed" : "no tower laid") :
                          stood && c->stood_t && now - c->stood_t >= CR_HIT_WAIT && unit_get_hp(c->target) >= c->hp_stood ? "its towers don't hurt it" :
                          now - c->start_t >= CR_GIVEUP ? "it took too long" : NULL;
        if (why) { cr_retreat(pl, c, bm); cr_end(idx, c, now, why); return; }
        // THE WALK: to the spot, before the first foundation - in a tower's reach the whole crew (but one straggler)
        // at its place first, so all of it builds from the start (QUICKLY)
        if (!c->lays) {
            int there = 0;
            for (int k = 0; k < c->ncrew; k++) there += ivec2_dist2(unit_get_tile(c->crew[k]), c->behind) <= (c->exposed ? CR_THERE_EXPOSED * CR_THERE_EXPOSED : CR_THERE * CR_THERE);
            if (c->exposed ? there < c->ncrew - (c->ncrew >= 4) : 2 * there < c->ncrew) {
                for (int k = 0; k < c->ncrew; k++) cr_to_place(c, c->crew[k]);
                return;
            }
        }
        // THE TEMPLE: before the first tower, and again when prophets show later
        if (c->temple && (!cr_alive(pl, c->temple, c->temple_id) || unit_is_built(c->temple))) {
            if (cr_alive(pl, c->temple, c->temple_id)) c->laid_t = now ? now : 1;   // it stands: the first tower's wait from now
            c->temple = NULL; c->temple_id = 0;
        }
        if (!c->temple && going < 0 && (!c->temple_t || now - c->temple_t >= 20000)) {
            int tt = UT(B_TEMPLE), r = bd_reach(pl, tt) - 2;
            c->temple_t = now ? now : 1;
            if (can_build(pl, tt) && !prio_refuses(pl, tt) && bd_pays(pl, tt, g_bd_com[idx]) && cr_prophets(pl) > 0 && !cr_temple_covers(pl, c->spot, c->behind)) {
                ivec2 best = iv2(-1, -1);
                int bd = 0;
                ee_unit *skip = c->exposed ? c->target : NULL;
                for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
                    ivec2 q = iv2(c->behind.x + dx, c->behind.y + dy);
                    int d = dx * dx + dy * dy;
                    if (d > r * r || ivec2_dist2(q, c->spot) > r * r || (best.x >= 0 && d >= bd) || ivec2_dist2(q, c->spot) < 9) continue;
                    if (area_id(q, 2) != area_id(c->behind, 2) || cr_covered(idx, q, skip) || !can_place_open(pl, tt, q)) continue;
                    best = q; bd = d;
                }
                ee_unit *b = best.x >= 0 ? lay_foundation(pl, tt, best.x, best.y) : NULL;
                if (b) {
                    c->temple = b; c->temple_id = unit_get_serial(b); c->lays++; c->laid_t = now ? now : 1;
                    if (g_log) log_locked("# creep: P%u at %.1f min: a Temple laid at %d,%d before the towers - %d enemy prophets known (reach %d, the spot %d,%d, its crew at %d,%d)\n",
                                          idx, now / 60000.0, best.x, best.y, cr_prophets(pl), r + 2, c->spot.x, c->spot.y, c->behind.x, c->behind.y);
                }
            }
        }
        // the next tower: none going up, the last one stands, fewer than the most for its target
        int most = c->tower ? CR_TOWERS_T : CR_TOWERS_B;
        if (!c->temple && going < 0 && c->ntow < most && (!c->ntow || (stood == c->ntow && (c->tower || now - c->stood_t >= CR_SECOND))) &&
            ttype && can_build(pl, ttype) && !prio_refuses(pl, ttype) && bd_pays(pl, ttype, g_bd_com[idx])) {
            ivec2 at = c->spot;
            ivec2 own[CR_TOWERS_T + 1];
            int nown = 0;
            own[nown++] = c->spot;
            ee_unit *skip = c->exposed ? c->target : NULL;
            ivec2 bh = c->behind;
            if (c->ntow && !cr_spot(pl, idx, ttype, c->target, skip, area_id(c->spot, 2), own, nown, &at, &bh)) at = iv2(-1, -1);   // the next beside the first
            ee_unit *b = at.x >= 0 && can_place_open(pl, ttype, at) && !cr_covered(idx, at, skip) ? lay_foundation(pl, ttype, at.x, at.y) : NULL;
            if (b) {
                c->behind = bh;
                c->tow[c->ntow] = b; c->tow_id[c->ntow++] = unit_get_serial(b); going = c->ntow - 1; c->laid++; c->lays++; c->laid_t = now ? now : 1;
                if (g_log) log_locked("# creep: P%u at %.1f min: tower %d laid at %d,%d against %d at %d,%d (%s, tower %d of the creep, %d of its crew)\n", idx, now / 60000.0,
                                      ttype, at.x, at.y, c->ttype, c->tp.x, c->tp.y, c->tower ? "a defence" : "a building", c->ntow, c->ncrew);
            }
        }
        // ITS TOWERS ON THE TARGET: one standing idle or on another building is ordered onto it (a tower 4.5 tiles from
        // a Dock it reached stood idle beside it for minutes: towers take on units, not every building, by themselves;
        // others took a House or a Town Center beside the target and stayed on it); one on a unit is left on it (the
        // enemy's citizens and soldiers at its crew). The order is the player's attack message (stations.c sn_attack_msg,
        // as a click gives it): an attack goal made by the mod on a target at THE OUTER BORDER stayed in state 0 - the
        // tower never fired (creep_tower.eeai seed 12: three towers 5.7-6.4 off a range 5 tower, ordered, 1500 hp for
        // minutes); one in state 0 on the target is ordered again
        for (int k = 0; k < c->ntow; k++) {
            if (!unit_is_built(c->tow[k])) continue;
            ee_goal *g = unit_get_goal(c->tow[k]);
            ee_unit *on = g && goal_is_attack(g) ? attack_goal_get_target((ee_attack_goal *)g) : NULL;
            ee_unit_type *od = on ? unit_get_type_data(on) : NULL;
            int fam = od ? unit_type_get_class_id(od) : -1;
            if (!g || (on == c->target && !unit_ai_state_id(c->tow[k])) || (on != c->target && (class_is_structure(fam))))
                sn_attack_msg(pl, (uint32_t)unit_get_serial(c->tow[k]), c->target);
        }
        // the crew: onto a tower of its standing under CR_REPAIR of its hp, else the tower going up, else the most
        // damaged one (a crew on the second tower let the first go from 1500 to 450 under the enemy tower's fire)
        ee_unit *job = NULL;
        float worst = CR_REPAIR;
        for (int k = 0; k < c->ntow; k++) {
            float f = unit_is_built(c->tow[k]) ? (float)unit_get_hp(c->tow[k]) / (float)(unit_hp_max(c->tow[k]) > 0 ? unit_hp_max(c->tow[k]) : 1) : 1.0f;
            if (f < worst) { worst = f; job = c->tow[k]; }
        }
        if (!job && c->temple) job = c->temple;   // THE TEMPLE first
        if (!job && going >= 0) job = c->tow[going];
        if (!job) {
            worst = 0.95f;
            for (int k = 0; k < c->ntow; k++) {
                float f = (float)unit_get_hp(c->tow[k]) / (float)(unit_hp_max(c->tow[k]) > 0 ? unit_hp_max(c->tow[k]) : 1);
                if (f < worst) { worst = f; job = c->tow[k]; }
            }
        }
        for (int k = 0; job && k < c->ncrew; k++) {
            ee_unit *u = c->crew[k];
            ee_goal *g = unit_get_goal(u);
            int on = 0;
            if (g && !strcmp(rtti_name(g), "EEUGBuildRepair@@")) for (int j = 0; j < c->ntow && !on; j++) on = goal_get_building(g) == c->tow[j];
            if (on || unit_get_frozen(u) || unit_get_ai_held(u) || unit_get_busy(u) || !cr_to_place(c, u)) continue;   // from behind: a builder goes to the side of the foundation nearest it
            if (bd_send(pl, u, job)) c->sends++;
        }
        return;
    }
    // a new creep
    if (!ttype || !can_build(pl, ttype) || (c->end_t && now >= c->end_t && now - c->end_t < CR_AGAIN) || !c->mode) return;
    if (prio_refuses(pl, ttype) || !bd_pays(pl, ttype, g_bd_com[idx]) || workforce(pl) < CR_CREW_LOW) return;   // no min_workforce kept back: without food the economy only piles up stone (two AIs sat 400 minutes on 30000-54000 of it, 42 and 49 at work, min_workforce 40)
    static ivec2 own[CR_OWN];
    static struct { ee_unit *u; int d; } cand[CR_CAND];
    int nown = 0, ncand = 0;
    FOR_PLAYER_UNITS(u, pl) {
        if (nown >= CR_OWN) break;
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
        int fam = unit_type_get_class_id(td);
        if ((class_is_building(fam)) && !is_wall(unit_type_get_id(td)) && unit_is_built(u)) own[nown++] = unit_get_tile(u);
    }
    if (!nown) return;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && ncand < CR_CAND; ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        int fam = it.td ? unit_type_get_class_id(it.td) : -1;
        if ((!class_is_building(fam)) || !o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(u) || !unit_on_map(u) ||
            is_wall(unit_type_get_id(it.td)) || !unit_is_built(u) || !seen_by(u, pl) || cr_is_bad(c, unit_get_serial(u), now)) continue;   // a foundation is no target (one went for another's tower going up: gone before its own was laid)
        ivec2 p = unit_get_tile(u);
        int d = 0x7FFFFFFF;
        for (int k = 0; k < nown; k++) { int e = ivec2_dist2(own[k], p); if (e < d) d = e; }
        if (d > CR_REACH * CR_REACH) continue;
        cand[ncand].u = u; cand[ncand++].d = d;
    }
    // the crew's citizens: the free ones (gathering or idle), by their work (THE CREW'S CITIZENS)
    static struct cr_free free_[2048];
    int nfree = 0;
    FOR_PLAYER_UNITS(u, pl) {
        if (nfree >= 2048) break;
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !is_citizen_type(unit_type_get_id(td)) || !(citizen_free(u, 0) || citizen_free(u, 1)) || cr_on_food(u)) continue;   // A CITIZEN ON FOOD stays
        free_[nfree].u = u; free_[nfree].p = unit_get_tile(u); free_[nfree++].rank = 0;
    }
    cr_ranks(cm, free_, nfree);
    if (nfree < CR_CREW_LOW) return;
    if (!ncand) { cr_scout(pl, idx, c, now, free_[0].p); return; }
    for (int tries = 0; tries < CR_TRIES && ncand; tries++) {
        int bj = 0;
        for (int j = 1; j < ncand; j++) if (cand[j].d < cand[bj].d) bj = j;
        ee_unit *tg = cand[bj].u;
        int tdist = cand[bj].d;
        cand[bj] = cand[--ncand];
        ivec2 tp = unit_get_tile(tg), at;
        float r, a;
        int tower = defence_stats(tg, &r, &a), exposed = 0;
        unsigned tr = ter_near(tp.x, tp.y);
        struct tv_terr *tt = tr < (unsigned)g_tv[idx].n && g_tv[idx].version == g_ter.version ? &g_tv[idx].t[tr] : NULL;
        if (!tt || tt->foe > CR_FOES || cr_soldiers(pl, tp, CR_FOE_R) > CR_FOES || cr_cits(pl, tp, CR_FOE_R) > CR_CITS) continue;   // guarded (its citizens: idle without food, they still beat a crew to death)
        // its land: the nearest free citizen's
        int nk = 0;
        for (int k = 1; k < nfree; k++) if (ivec2_dist2(free_[k].p, tp) < ivec2_dist2(free_[nk].p, tp)) nk = k;
        unsigned land = area_id(free_[nk].p, 2);
        ivec2 bh;
        if (!cr_spot(pl, idx, ttype, tg, NULL, land, own, nown, &at, &bh)) {   // in the target tower's reach: only as far as its own reaches (both with their upgrades)
            if (!tower || nfree < CR_CREW_EXPOSED || !cr_spot(pl, idx, ttype, tg, tg, land, own, nown, &at, &bh)) continue;
            exposed = 1;
        }
        int want = nfree < CR_CREW_TOWER ? nfree : CR_CREW_TOWER;   // the stalemate's crew: every creep with the large one (its citizens have nothing else to do) - fewer only when no more are left
        if (want < CR_CREW_LOW || workforce(pl) < want || cr_soldiers(pl, at, CR_FOE_R) > CR_FOES || cr_cits(pl, at, CR_FOE_R) > CR_CITS) continue;
        memset(c->tow, 0, sizeof c->tow);
        c->target = tg; c->tid = unit_get_serial(tg); c->ttype = unit_type_id(tg); c->tower = tower; c->exposed = exposed; c->lays = 0; c->tp = tp; c->spot = at; c->behind = bh;
        c->start_t = c->laid_t = now ? now : 1; c->stood_t = 0; c->hp_stood = 0; c->ntow = 0; c->ncrew = 0;
        int miners = 0;
        while (c->ncrew < want && nfree > 0) {   // the least needed at their work first, among those the nearest to the spot, on its land
            int bk = -1, bd = 0x7FFFFFFF, br = 0x7FFFFFFF;
            for (int k = 0; k < nfree; k++) {
                int d = ivec2_dist2(free_[k].p, at);
                if ((free_[k].rank < br || (free_[k].rank == br && d < bd)) && (!land || area_id(free_[k].p, 2) == land)) { bd = d; br = free_[k].rank; bk = k; }
            }
            if (bk < 0) break;
            miners += free_[bk].rank >= CR_RANK_MINE;
            c->crew[c->ncrew] = free_[bk].u; c->crew_id[c->ncrew++] = unit_get_serial(free_[bk].u); c->crew0 = c->ncrew;
            free_[bk] = free_[--nfree];
        }
        c->started++;
        if (g_log) log_locked("# creep: P%u at %.1f min: a creep on %d at %d,%d (%s of P%d, %.0f tiles from its nearest building) from %d,%d, its crew behind at %d,%d, %d citizens (%d off stone and gold), tower %d (range %.1f, sight %.1f; the target's range %.1f, %.1f off)\n",
                              idx, now / 60000.0, c->ttype, tp.x, tp.y, !tower ? "a building" : exposed ? "a defence, in its reach" : "a defence, from beyond its reach", unit_owner_index(tg), sqrtf((float)tdist),
                              at.x, at.y, bh.x, bh.y, c->ncrew, miners, ttype, (double)cr_range(pl, ttype), (double)(player_stats_of(pl, ttype) ? unit_stats_get_sight(player_stats_of(pl, ttype)) : 0.0f), (double)(tower ? r : 0.0f), (double)sqrtf((float)ivec2_dist2(at, tp)));
        c->t = now > CR_EVERY ? now - CR_EVERY : 1;   // its first tower at the next look
        return;
    }
}
// stations.c: THE MODE is on and a tower can be built - no push; a creep on - its crew's place, for its soldiers
internal int creep_mode(unsigned idx) { const struct cr_st *c = &g_cr[pslot(idx)]; return c->mode && c->can && !GAME_AI(pslot(idx)); }
// THE STONE (the player 2026-11-29: "do the remaining citezens atleast go back to stone until they have enough for a
// tower?" - they did not: work.c shares its citizens by what it needs, and a creep's price was none of that; an AI with
// 5 citizens and 75 stone kept them on wood and gold, one with 3 ended 12 short of a tower): in the mode the priority
// list's row "creep" holds the next tower's price, and a Temple's while an enemy prophet is known - work.c needs what
// the bank has not got of it, so its citizens go to stone for it. Buildings may use it (the creep's own tower is one)
internal void creep_hold(ee_player *pl, int r[7]) {
    unsigned idx = pslot(player_get_index(pl));
    const struct cr_st *c = &g_cr[idx];
    int tt = cr_tower(pl);
    if (!creep_mode(idx) || !tt) return;
    for (int k = 2; k < 7; k++) r[k] += unit_cost(pl, tt, k) + (c->prophets && can_build(pl, UT(B_TEMPLE)) ? unit_cost(pl, UT(B_TEMPLE), k) : 0);
}
internal int creep_wood(unsigned idx) { const struct cr_st *c = &g_cr[pslot(idx)]; return creep_mode(idx) && c->wood; }
internal int creep_guard(unsigned idx, ivec2 *at) { const struct cr_st *c = &g_cr[pslot(idx)]; if (!creep_mode(idx) || !c->target) return 0; *at = c->behind; return 1; }
// NOT UNDER AN ENEMY'S GUNS: no building of the AI where a defence of an enemy it knows (threat_refresh: seen, or
// remembered) takes it on by itself - within that defence's range + CR_OUT middle to middle (THE OUTER BORDER), a
// building larger than a tower by its half more. Before, build.c laid a Settlement by a mine 3 tiles from an enemy
// tower and sent builder after builder into its fire (creep_tower.eeai seed 2: most of the citizens lost there died
// so, the danger map's routes round its reach no help - the place was in it). The creep's own spots lie at that border
// or beyond. Asked twice: a foundation is not laid there (game/world.c g_lay_refused, asked by lay_foundation and
// lay_queued - every building the AI lays), and one going up that turns out to be there - laid before the defence
// was seen, the AI's spots are picked on a map it is handed whole - is taken up again, refunded (reach_unbuilt)
internal const struct defence *in_reach(unsigned idx, int type, int x, int y) {
    ee_unit_type *td = type_data(type);
    if (!td || is_wall(type)) return NULL;   // a wall's piece: walls.c's own business (a ring closes across reach too)
    float half = (float)(unit_type_get_size(td) - 2) * 0.5f;
    for (int i = 0; i < TOWER_LINE_N; i++) if (ut_has(g_ut[k_tower_line[i]]) && g_ut[k_tower_line[i]] == type) half = 0.0f;   // a tower middle to middle, as the creep measures its spot
    if (half < 0.0f) half = 0.0f;
    for (int k = 0; k < g_threat[pslot(idx)].n; k++) {
        const struct defence *d = &g_threat[pslot(idx)].d[k];
        float r = d->range + CR_OUT + half, dx = (float)(x - d->x), dy = (float)(y - d->y);
        if (dx * dx + dy * dy < r * r) return d;
    }
    return NULL;
}
internal unsigned g_reach_refused[PLAYER_SLOTS], g_reach_removed[PLAYER_SLOTS];
internal uint32_t g_reach_logged[PLAYER_SLOTS];
internal void reach_log(unsigned idx, const char *what, int type, int x, int y, const struct defence *d) {
    uint32_t now = game_time();
    if (!g_log || (g_reach_logged[idx] && now >= g_reach_logged[idx] && now - g_reach_logged[idx] < 60000)) return;   // the first a minute
    g_reach_logged[idx] = now ? now : 1;
    log_locked("# lay: P%u at %.1f min: type %d at %d,%d %s - in the reach of an enemy defence (type %d at %d,%d, range %.1f); so far refused %u, taken up %u\n",
               idx, now / 60000.0, type, x, y, what, d->type, d->x, d->y, (double)d->range, g_reach_refused[idx], g_reach_removed[idx]);
}
internal int lay_in_reach(ee_player *pl, int type, int x, int y) {
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    if (!pl || GAME_AI(idx)) return 0;
    threat_refresh(pl, game_time());
    const struct defence *d = in_reach(idx, type, x, y);
    if (!d) return 0;
    g_reach_refused[idx]++;
    reach_log(idx, "refused", type, x, y, d);
    return 1;
}
internal void reach_unbuilt(ee_player *pl, unsigned idx, struct cr_st *c) {
    static ee_unit *hit[64];
    int n = 0;
    FOR_PLAYER_UNITS(u, pl) {
        if (n >= 64) break;
        ee_unit_type *td = unit_get_type_data(u);
        int fam = td ? unit_type_get_class_id(td) : -1;
        if ((!class_is_building(fam)) || !unit_alive(u) || !unit_on_map(u) || unit_is_built(u)) continue;
        int mine = 0;
        for (int k = 0; k < c->ntow; k++) mine |= c->tow[k] == u && c->tow_id[k] == unit_get_serial(u);
        if (!mine && in_reach(idx, unit_type_get_id(td), unit_get_x(u), unit_get_y(u))) hit[n++] = u;
    }
    for (int k = 0; k < n; k++) {   // collected first: taking one up changes the list
        ee_unit_type *td = unit_get_type_data(hit[k]);
        int type = unit_type_get_id(td), x = unit_get_x(hit[k]), y = unit_get_y(hit[k]);
        const struct defence *d = in_reach(idx, type, x, y);
        foundation_take_up(hit[k]);
        g_reach_removed[idx]++;
        if (d) reach_log(idx, "taken up again", type, x, y, d);
    }
}
internal void creep_new_game(void) { memset(g_cr, 0, sizeof g_cr); g_lay_refused = lay_in_reach; }
