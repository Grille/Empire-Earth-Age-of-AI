// THE CITIZENS' WORK BY TERRITORY - the first piece of the mod's own economy, played while the game's computer player
// is off ([ai_base] aoai_enabled = 1, eeaimod.c cp_update_own: nobody else sends a citizen to work then).
// The player, 2026-11-14, asked where to begin on the clean slate: "should we handle citezens and buildings over
// territors too maybe? teretories tell the ai what resouces it offers and asign the terretory citezens, they work on
// the mines. farming and woodworks is reserved for save backside territories where possible".
// So the territory view (territories.c) is the ground of it:
//   WHERE  - a territory is worked when the AI has a building in it (its drop sites are there) and it is not being
//            lost (TV_UNSAFE: nobody is sent in, as the shelter has it); no site in the reach of an enemy tower it
//            has explored (wk_danger - remembered, not only those in sight now: attack.c's threat_at forgets a
//            tower nobody looks at, and on a small map the next woodcutter walked under it: 61 of one AI's
//            citizens dead to a neighbour's towers in 40 minutes), and a citizen whose site lies under one is
//            sent to another. Of those, BACKLAND first for wood and food
//            (a site's distance counts double in a front, three times in a territory it only stands in), mines
//            wherever they lie - a mine does not move. A territory next to one of its own is the last resort (a
//            long walk: the drop site there is the building step's to bring).
//   WHAT   - each mine a territory offers takes the game's places for one (table value 0x16, 6) of its citizens,
//            walking there counted; trees and bushes as many as come.
//   HOW MANY - of its free citizens (those not building, not held for a landing or an outpost) a share per resource
//            by what it needs (WHAT IT NEEDS, below: what the last 10 minutes brought in and spent) - in a game's
//            first minutes by a plain rule, WK_SHARE, pushed towards what the bank lacks; the mines' share is cut to
//            the places the worked territories offer and what is cut goes to food and wood.
//   WHO    - every WK_EVERY: an idle citizen (no goal, or a gather goal whose site is gone or empty) to the resource
//            furthest under its share, at the nearest site that fits on its land (resource_mgr_assign, the game's
//            executor); then up to WK_MOVES citizens from a resource 2 or more over its share to one 2 or more under.
//   ITS TERRITORY - every citizen belongs to a territory (the player 2026-11-15, after a far drop site had drawn 250 of
//            an AI's citizens into an enemy's towers: "citezens shouldnt be able to be pulled in like that in the first
//            place, every one should be locked to its asigned territory, and moving to another territory is an
//            deliberate ai decison. not an unfinished settlement that pulls the whole population into death"): the
//            one it stands in when it is first seen. It is sent to sites of that territory only. A CHANGE of
//            territory is a step of its own: a citizen that finds no site of the resource it is wanted on at home
//            may be given the nearest territory by the territory graph - over territories its citizens may work
//            in only (wk_cost: one it holds or one beside it, quiet, no enemy building) - that has one, WK_XFER
//            citizens a look at most; the rest stays where it is, on another resource or idle. A territory that
//            may no longer be worked gives its citizens to the nearest it holds (a retreat, not counted).
// Food: its finished fields first, a farmer each (build.c lays them), then the bushes, then animals. What is built
// is build.c's. Nothing of the old economy's tuning is here (econ_targets, the food plan, the mine slots): those vet
// the game's numbers and are silent with it - what proves itself here is brought over piece by piece.
#define WK_EVERY 3000
#define WK_MOVES 2
#define WK_XFER 2     // citizens given another territory a look ...
#define WK_XFER_IDLE 20   // ... and one more for each so many idle: a crowd let go at one place (build.c A CROWD AT ONE FOUNDATION) had 800
                      // idle with 500 places free elsewhere, 182 of them moved in 5 minutes
#define WK_XFER_T 12  // territories looked at for one
#define WK_T 4096     // territories at most
// a look's citizens: as many as its walk over the player's units takes (768 until 2026-11-21: the citizens past the
// 768th counted busy and got no work, none of them idle for the training or the ferry, the same ones every look)
#define WK_CITS 16384
#define WK_MINES 512
#define WK_BUSHES 512
internal const float WK_SHARE[7] = { 0, 0, 0.36f, 0.30f, 0.06f, 0.14f, 0.14f };   // food, wood, stone, gold, iron
#define WK_PATCH 6   // citizens at a food patch (a bush)
#define WK_PATCH_BANK 600
struct wk_cit { ee_unit *u; ee_unit *site; uint8_t res, off; short home, hk; };   // res 0: idle; off: at a mine it may no longer work (ai/mining.c); home: its territory, hk: its entry in wk_st.home
struct wk_home { ee_unit *u; int id; short ter; };
struct wk_site { ee_unit *u; uint16_t terr; uint8_t res, n, cost, cap; };   // n: its citizens there or on their way; cost: its territory's (wk_cost); cap: the food sites' places (a bush 3, a field 1)
internal struct wk_st {
    uint32_t t, log_t;
    int need_c[7];   // THE POOL: the citizens each resource needs (wk_needs' count and a margin, a mine's no more than its places)
    int target, t_mines, t_fw; uint32_t target_t;   // THE CITIZENS WANTED: the target, its miners and its food and wood citizens, when
    int mine_short;   // MINES SHORT: citizens the shares want at the mines beyond all their places (build.c: claims and mines before the savings)
    int mine_short_of[7];   // ... by resource (landclaim.c)
    int have[7], want[7], places[7], idle, busy, n, food_short, by_need, crowd, crowd_bush;   // food_short: citizens wanted on food that found no site at the last look; crowd: of the idle, those beyond an animal's WK_HUNTERS; crowd_bush: those beyond a bush's WK_PATCH
    unsigned assigned, moved, pulled, none[7];   // none: no site found for a citizen wanted on that resource; pulled: looks a citizen's site lay under an enemy tower
    unsigned xfers, retreats;   // ITS TERRITORY: citizens given another territory for a site, given one it holds because theirs may not be worked
    unsigned delivering, load_lost;   // ITS LOAD FIRST: moves held while the citizen carries a load; loads lost (idle, none of its resource)
    int nh; struct wk_home home[WK_CITS];
} g_wk[PLAYER_SLOTS];
internal struct { struct wk_site mine[WK_MINES], bush[WK_BUSHES]; int nm, nb; unsigned cap; } g_wks;   // a look's sites
internal struct rm_round g_wks_way[WK_MINES];   // the look's mines: the player's walking regions round each (game/reachmap.c ROUND A BUILDING)
internal struct { uint32_t t; int ter, n; } g_wkfree[PLAYER_SLOTS];   // TRAINED WHERE WANTED: the territory with the most free work places, how many, when
// the enemy defences it has explored (buildings stay known once seen), every 5 s; wk_danger: a tile in the reach of one
internal struct { uint32_t t; int n; struct { short x, y; float r; } *d; } g_wkd[PLAYER_SLOTS];
internal void wk_defences(ee_player *pl, unsigned idx, uint32_t now) {
    if (g_wkd[idx].t && now >= g_wkd[idx].t && now - g_wkd[idx].t < 5000) return;
    g_wkd[idx].t = now ? now : 1;
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        float r, a;
        if (!unit_alive(it.u) || !is_enemy(pl, unit_get_owner(it.u)) || !defence_stats(it.u, &r, &a) || !seen_by(it.u, pl)) continue;   // the enemy defences it has seen (in sight or remembered)
        if (!list_room(g_wkd[idx].d, n + 1)) break;
        g_wkd[idx].d[n].x = (short)unit_get_x(it.u); g_wkd[idx].d[n].y = (short)unit_get_y(it.u); g_wkd[idx].d[n++].r = r + 2.0f;
    }
    g_wkd[idx].n = n;
}
internal int wk_danger(unsigned idx, ivec2 p) {
    for (int k = 0; k < g_wkd[pslot(idx)].n; k++) {
        float dx = (float)(p.x - g_wkd[pslot(idx)].d[k].x), dy = (float)(p.y - g_wkd[pslot(idx)].d[k].y), r = g_wkd[pslot(idx)].d[k].r;
        if (dx * dx + dy * dy <= r * r) return 1;
    }
    return 0;
}
// ACROSS THE WATER ([ai_base] expand_across; the player 2026-11-18: expansion and pushes across water "should make
// expansion and pushes across water possible by drawing from the ferry pool, not be a separate system"): a land
// territory is beside another land's territory that touches the same sea territory, or one of two seas side by side -
// as a territory over land is beside its neighbour. The ferry (ferry.c) carries what goes over. With it build.c lays a
// Settlement and a tower by the mines there (TOWER FIRST; on a land with none of its citizens the foundation laid as its
// own - the game's placement makes none without a builder), the ferry brings builders to it (bd_waits) and miners to the
// free places, the stations an ISLAND GUARD.
// MEASURED 2026-11-18 against the outposts (expand.c; head-to-head, mirrored, 12 seeds, Small Islands large, 4 AIs, epoch
// 5, 60 min; with expand_islands=0 for this side), per AI outposts -> this: islands held besides home 0.40 -> 0.96, drop
// sites there 2.8 -> 4.6, citizens there 14 -> 25, miners 8 -> 10, citizens ferried 20 -> 53; soldiers +2.7 (se 3.5),
// kills +1.8 (6.2), workers +3.5 (2.3), losses +18 (5.7): citizens killed 11 -> 27 (enemy soldiers 6.5 -> 17, ships 3.5 ->
// 8). Before the guard and the tower first 33 were killed; before the foundation laid as its own nothing settled at all.
// More ground held and worked for more citizens lost - the player: "dosnt matter if the islands can be hold in the end",
// and a small escort for every settling of unclaimed ground, over land too (stations.c THE ESCORT). With it, against the
// outposts again: islands held at the end 0.44 -> 0.96, drop sites there 3.4 -> 4.3, workers +6.8 (se 1.6), razed +0.5
// (0.3), soldiers -3.5 (3.5), kills -5.8 (7.8), losses +24.8 (7.9), citizens killed 9 -> 29. ON, the outposts off with it
// for the game's computer player off (expand.c EXPAND).
#define WK_ACROSS 16
internal struct { unsigned version; int n; uint16_t (*o)[WK_ACROSS]; uint8_t (*by)[WK_ACROSS], *no; } g_wkx;   // by: over water 1, over space 2
internal void wk_across_build(void) {
    if (g_wkx.o && g_wkx.version == g_ter.version && g_wkx.n == g_ter.n) return;
    free(g_wkx.o); free(g_wkx.by); free(g_wkx.no);
    g_wkx.n = g_ter.n; g_wkx.version = g_ter.version;
    g_wkx.o = calloc((size_t)g_ter.n + 1, sizeof *g_wkx.o); g_wkx.by = calloc((size_t)g_ter.n + 1, sizeof *g_wkx.by); g_wkx.no = calloc((size_t)g_ter.n + 1, 1);
    if (!g_wkx.o || !g_wkx.by || !g_wkx.no) { g_wkx.n = 0; return; }
    for (int r = 0; r < g_ter.n; r++) {
        if (g_ter.t[r].water) continue;
        unsigned land = area_id(g_ter.t[r].c, 2);
        for (int i = 0; i < g_ter.t[r].nbn; i++) {
            unsigned w1 = g_ter.nb[g_ter.t[r].nb0 + i].to;
            if (w1 >= (unsigned)g_ter.n || !g_ter.t[w1].water) continue;
            for (int j = -1; j < g_ter.t[w1].nbn; j++) {   // the sea itself (-1), then the seas beside it
                unsigned w = j < 0 ? w1 : g_ter.nb[g_ter.t[w1].nb0 + j].to;
                if (w >= (unsigned)g_ter.n || !g_ter.t[w].water) continue;
                uint8_t by = sea_is_space(area_id(g_ter.t[w].c, 1)) ? 2 : 1;
                if (by != (sea_is_space(area_id(g_ter.t[w1].c, 1)) ? 2 : 1)) continue;   // (a sea and space side by side at a planet's rim: no ship goes over)
                for (int k = 0; k < g_ter.t[w].nbn; k++) {
                    unsigned o = g_ter.nb[g_ter.t[w].nb0 + k].to, q;
                    if (o >= (unsigned)g_ter.n || g_ter.t[o].water || area_id(g_ter.t[o].c, 2) == land) continue;
                    for (q = 0; q < g_wkx.no[r] && g_wkx.o[r][q] != o; q++) ;
                    if (q == g_wkx.no[r] && g_wkx.no[r] < WK_ACROSS) g_wkx.o[r][g_wkx.no[r]++] = (uint16_t)o;
                    if (q < g_wkx.no[r]) g_wkx.by[r][q] |= by;
                }
            }
        }
    }
}
// ONLY WHAT IT CAN CROSS (2026-12-03, two AI games on the planets: a tower laid on a moon at minute 1 - 11, in epoch 5 too,
// a foundation nobody reached for the whole game, every later tower of its held back while it counted as going up): a
// land across water counts once it can train a ship or a helicopter for it, one across space a Space Transport. 1, 2 as
// g_wkx.by; looked up every 5 s.
// ... OR WHAT IT HAS (the player 2026-12-08, his Art of Conquest planets game: "p4 got itself completly stuck, even tough
// it could easily use its transporter"): its Planetfall start had put it on a strip of 107 tiles with no food and no
// mine, the Space Transport it came in beside it; a Space Transport is trained at a Space Dock only, out of its reach in
// the Copper Age, so no land across space was ever one its citizens may work - no claim, no Settlement, no trip of
// citizens, 25 of its 31 idle and 13,000 food in the bank from minute 22 to 45. A transport of its own on the map counts
// as what it can train
internal int wk_crosses(unsigned idx) {
    static struct { uint32_t t; int by; } c[PLAYER_SLOTS];
    uint32_t now = game_time();
    idx = pslot(idx);
    if (c[idx].t && now >= c[idx].t && now - c[idx].t < 5000) return c[idx].by;
    ee_player *pl = player_at(idx);
    c[idx].t = now ? now : 1;
    c[idx].by = !pl ? 0 : (ld_transport_type(pl) || ld_air_transport_type(pl) ? 1 : 0) | (ld_transport_type_sea(pl, SEA_SPACE) ? 2 : 0);
    if (pl && c[idx].by != 3)
        FOR_PLAYER_UNITS(u, pl) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !is_transport(unit_type_get_id(td)) || !unit_alive(u) || !unit_on_map(u)) continue;
            c[idx].by |= unit_type_get_class_id(td) == CLS_SPACE_TRANSPORT ? 2 : 1;
            if (c[idx].by == 3) break;
        }
    return c[idx].by;
}
// is land territory r across the water from one it holds (safe)
internal int wk_across_held(struct tv_st *s, unsigned r) {
    wk_across_build();
    if (r >= (unsigned)g_wkx.n) return 0;
    int by = wk_crosses((unsigned)(s - g_tv));
    for (int q = 0; q < g_wkx.no[r]; q++) {
        unsigned o = g_wkx.o[r][q];
        if (!(g_wkx.by[r][q] & by)) continue;
        if (o < (unsigned)s->n && s->t[o].role != TVR_NONE && s->t[o].state != TV_UNSAFE) return 1;
    }
    return 0;
}
// THE FIRST AGES' GROUND (build.c FOOD FIRST): before farms a quiet territory with a building of its and nobody else's
// is as good as held: its citizens work it and what lies beside it, so each Settlement by berries or a herd opens the
// ground round it. Not in the Copper Age any more: the far ones met the neighbours' citizens and towers (twice the dead
// by minute 60; a start in the Copper Age had 101 citizens for 112 at minute 40)
internal int wk_foothold(struct tv_st *s, unsigned r) {
    if (s->t[r].bld < 1 || s->t[r].ebld || s->t[r].state != TV_QUIET) return 0;
    ee_player *pl = game_player((int)(s - g_tv));
    return pl && current_epoch(pl) < FARM_EPOCH;
}
// what a site's distance is multiplied by, by its territory: 1 backland, 2 a front it holds; beside one it holds
// (WITHIN REASON, below) 3 one it has a building in, 6 one nobody has a building in; across the water from one it holds
// (ACROSS THE WATER) 5 and 10, beside such a one over its land (ACROSS, INLAND) 10 and 20; 0: not to be worked (water, being lost, another's, far from everything of its)
internal int wk_cost(struct tv_st *s, unsigned r) {
    if (r >= (unsigned)s->n || g_ter.t[r].water || s->t[r].state == TV_UNSAFE) return 0;
    if (s->t[r].ahold > 0 && !s->t[r].town) return 0;   // territories.c AN ALLY'S GROUND
    if (s->t[r].role == TVR_BACK) return 1;
    if (s->t[r].role == TVR_FRONT) return 2;
    // WITHIN REASON (the player 2026-11-15: "controlling the whole map is the endgoal, so mines further out fit into that,
    // but within reason, right now yellow(p3) is on a giant death march into territory 46, a territory thats far beyond
    // its border, its soilders disnt secure, with build order under an enemy towers" - a drop site laid there had made it
    // a worked territory, and the wood cutters with no tree left at home went: 296 citizens down to 38): a territory it
    // does not hold is worked only beside one it holds, with no enemy soldier seen in it and no building of another's -
    // a building of its own there changes the price, not that.
    if (s->t[r].ebld || s->t[r].state != TV_QUIET) return 0;
    if (wk_foothold(s, r)) return 3;
    int held = 0, across = 0;
    for (int k = 0; k < g_ter.t[r].nbn && !held; k++) {
        unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
        held = o < (unsigned)s->n && !g_ter.t[o].water && ((s->t[o].role != TVR_NONE && s->t[o].state != TV_UNSAFE) || wk_foothold(s, o));
    }
    if (!held && wk_across_held(s, r)) held = across = 1;   // ACROSS THE WATER
    // ACROSS, INLAND ([ai_base] expand_across_inland, on since 2026-11-20 by the player's call ("just turn them on now"); the player 2026-11-20, his P3 on Large Islands:
    // "p3 has a single transport and gets nothing done" - at minute 146 with 280 soldiers on its home island and 2 idle
    // transports: the islands across its seas had no mine on their coasts (territories 10, 18, 25), the free iron and gold
    // lay one territory further in (8 behind 18, 29 behind 25), and a claim over land wants a neighbour it holds - nothing
    // was ever asked of the ferry after its scouts): a territory beside one across the water from one it holds, over that
    // land, is worked as across too, at twice the price
    if (!held)
        for (int k = 0; k < g_ter.t[r].nbn && !held; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (o < (unsigned)s->n && !g_ter.t[o].water && !s->t[o].ebld && s->t[o].state == TV_QUIET && wk_across_held(s, o)) held = across = 2;
        }
    if (!held) {   // it holds nothing yet (the start: a Capitol is one building, TV_HELD make a territory its own): where it has a building, and beside
        for (int o = 0; o < s->n; o++) if (!g_ter.t[o].water && s->t[o].role != TVR_NONE) return 0;
        held = s->t[r].bld >= 1;
        for (int k = 0; k < g_ter.t[r].nbn && !held; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            held = o < (unsigned)s->n && !g_ter.t[o].water && s->t[o].bld >= 1 && s->t[o].state != TV_UNSAFE;
        }
        if (!held) return 0;
    }
    if (s->t[r].bld >= 1) return across ? 5 * across : 3;
    if (s->t[r].ebld || s->t[r].abld) return 0;   // somebody lives there: no ground to walk into or settle (an AI's Settlement and tower by a mine in its neighbour's home shot that neighbour's citizens at their work: 34 to 52 of an AI's dead in 40 minutes)
    return across ? 10 * across : 6;
}
internal int wk_workable(unsigned idx, ivec2 p) { return wk_cost(&g_tv[pslot(idx)], ter_near(p.x, p.y)) > 0; }   // garrison.c: a place its citizens may go to
// a site at p: its territory's wk_cost, 0 by an ally's town building (territories.c AN ALLY'S MINES)
// - but a mine its lord lets it work (ai/mining.c) as one beside its land, while the lord's citizens aren't there; and 0 by one it lent itself
internal int wk_site_cost(struct tv_st *s, unsigned idx, ivec2 p) {
    if (mr_open(idx, p)) return 3;
    return tv_ally_site(idx, p) || mr_shut(idx, p) || mr_lent(idx, p) ? 0 : wk_cost(s, ter_near(p.x, p.y));
}
internal void mr_look(ee_player *pl, int v, uint32_t now);   // ai/mining.c
internal int mr_home(struct tv_st *s, ivec2 p);
internal void mr_leave(unsigned v, ee_unit *u);
internal int wk_beside(ivec2 a, ivec2 b) {   // garrison.c: the same territory, or two side by side
    unsigned ra = ter_near(a.x, a.y), rb = ter_near(b.x, b.y);
    if (ra == rb) return ra != TER_NONE;
    if (ra >= (unsigned)g_ter.n || rb >= (unsigned)g_ter.n) return 0;
    for (int k = 0; k < g_ter.t[ra].nbn; k++) if (g_ter.nb[g_ter.t[ra].nb0 + k].to == rb) return 1;
    return 0;
}
// WHAT IT NEEDS (the player 2026-11-14: "we probably also record resource stats for the ai, how much as gatherd in the
// last 10 minutes, how much spend, defrence etc, so where not stuck on hard numbers but what the ai actually needs").
// A minute at a time, the last WK_WIN of them: what came in of each resource (the income the budget counts), what went
// out (that less the bank's change) and how many of its citizens stood on it. From 3 minutes on the shares come of it:
//   a citizen brings  - in / citizen-minutes (WK_PER_CIT until 3 citizen-minutes are there),
//   needed a minute   - what was spent a minute, and what the priority list holds back and the bank has not got, over
//                       5 minutes (budget_reserve: the epoch, what is saved for; wood within one until a building stands
//                       that can spend gold and iron: METAL ONLY WHEN IT CAN BE SPENT); food at least what keeps its citizen
//                       producers training the citizens still wanted (none at its cap); half as much again while the bank has under 150 of it (it
//                       would have spent more: spending follows income); half of it with more than 5 minutes of it and
//                       1500 in the bank, a fifth with 15 minutes and 4000; and never under 4% of all that is needed
//                       (what it never had it never spent),
//   citizens          - needed / a citizen brings, scaled to the citizens there are.
// "# needs:" every 5 minutes.
#define WK_WIN 10
#define WK_ARMY_MS 30000   // a soldier's training, about
#define WK_ARMY_BANK 400    // above what is held back
internal const float WK_PER_CIT[7] = { 0, 0, 20, 20, 15, 15, 15 };
internal struct wk_need {
    uint32_t t, log_t;
    int n, cur, samples;
    int in[WK_WIN][7], out[WK_WIN][7], inc0[7], stock0[7], acc[7], sum_in[7], sum_out[7];
    int cit[WK_WIN], cit0;   // THE CITIZENS WANTED: the citizens ordered by the minute (their food is no steady need)
    float cm[WK_WIN][7], per_cit[7], need[7], steady[7];   // steady: the need without the food of the citizens still to come (THE CITIZENS WANTED)
    int plenty[7];   // the bank from which half of it is needed only
    int above[7];    // the bank beyond what is held back (THE MINES BEFORE WOOD)
} g_wn[PLAYER_SLOTS];
// the bank of r from which it needs half of it only - as good as never while the needs are not known yet
internal int wk_plenty(unsigned idx, int r) { struct wk_need *q = &g_wn[pslot(idx)]; return q->n >= 3 ? q->plenty[r] : 1000000000; }
#define WK_BUILDERS 4      // THE CITIZENS WANTED: builders beyond the twentieth
// THE CITIZENS WANTED for citizens.c: the target of a look within the last 15 s, -1 none (the needs not known yet)
internal int wk_citizen_target(unsigned idx, int *mines, int *fw) {
    struct wk_st *w = &g_wk[pslot(idx)];
    uint32_t now = game_time();
    if (!w->target_t || now < w->target_t || now - w->target_t > 15000) return -1;
    *mines = w->t_mines; *fw = w->t_fw;
    return w->target;
}
internal int creep_mode(unsigned idx);   // creep.c THE MODE: a stalemate
internal int wk_food_places(ee_player *pl, ee_resource_mgr *rm);   // IN A STALEMATE, below
// THE NEEDS EVENED OUT (2026-12-19): the need jumps with the bank (a half more under 150, half of it over plenty, a fifth
// over far more), and each jump sent citizens from one resource to another and back: 15 changes of work a minute, each a
// walk with empty hands. The shares follow the need's average of the last WK_EVEN. Measured with THE PATCHES FIRST's end
// at the farms, gigantic maps, 4 AIs, seeds 811-816, 150 minutes: changes of work halved (1099 to 543 and 1025 to 559
// by minute 140); Plains: 13% more gold and iron income at minute 120, the army worth 5% more at 148; Continental
// level. Head-to-head (12 games each, seeds 841-846, seats swapped): soldiers level (-2 (13), -2 (11), large +9 (11)),
// kills +6 (24), +48 (16), +57 (38), buildings razed +12 (13), +19 (16), +23 (21)
#define WK_EVEN 120000
// TRIED, NOT KEPT (2027-01-01, rush_screen.eeai, 12 seeds, 60 minutes): no citizens at gold and iron while minutes of
// them lie in the bank and food or wood is short. Besieged it had 500 metal unspent at minute 30, food and wood at 50 -
// but the metal is what its soldiers of minute 45 on are paid with: 10 (3) fewer at minute 58, income 12% down
internal struct { uint32_t t; float v[7]; } g_wkeven[PLAYER_SLOTS];
internal void wk_even(unsigned idx, uint32_t now, float cits[7]) {
    uint32_t t = g_wkeven[idx].t;
    float a = !t || now < t || now - t > WK_EVEN / 2 ? 1.0f : (float)(now - t) / (float)WK_EVEN;
    g_wkeven[idx].t = now ? now : 1;
    for (int r = 2; r < 7; r++) cits[r] = g_wkeven[idx].v[r] += (cits[r] - g_wkeven[idx].v[r]) * a;
}
// THE MINES BEFORE WOOD (the player 2026-12-20: "the buildings it wants to build are important, but the mines are more so,
// with the 300 pop your testing the ai should easely have enough citezens to fill all mines and have spare for wood and
// food"; "also increse the amount banked, there a units that cost 700 gold and iron, being able to buy stuff like that in
// bursts is valuable"): from the Copper Age, g_min_workforce citizens there, the free places at the gold and iron mines
// are filled off the wood cutters - food keeps what it had -, half the citizens at the mines at most. Not for good: past
// WK_BURST of the dearest soldier it can train in the bank (beyond what is held back; gold and iron alike, the next
// type may cost the other) a metal's places empty again, down to its need at twice that. Before, the shares by need
// alone had 41 citizens at 63 places: metal that lay there for a minute took its miners away, and the wood's need is
// what was spent, which the buildings always are. Taken off food and wood alike it left the food at nothing a fifth of the time
// Measured with bunker.c's ROOM FOR THE ARMY without its share (head-to-head, 2 AIs of 4 with both, seeds 861-866, seats swapped,
// 12 games a map; with - without): soldiers gigantic Continental +8 (se 8), gigantic Plains +47 (20), large
// Continental -1 (18); razed +9 (12), +28 (21), -2 (24); alive level, -0.08 (0.06), -0.04 (0.07)
#define WK_BURST 10
// THE WOOD SAVED FOR (2026-12-29): the mines take no wood cutter the wood the priority list holds back and the bank lacks
// needs - its shortfall over wk_wood_min, as wk_needs counts it, over what a citizen brings. In a game from the Middle Ages
// (h2h late, epoch 5) an AI with 49 citizens wanted 1 on wood and 20 at the gold and iron mines while its University
// and first Barracks waited for 400 wood: the University laid at minute 38, the Barracks at 45, no soldier before -
// and the metal lay in the bank with nothing to train it. [autotest] v_wood_saved=0 for the variant players: without it.
// MEASURED 2026-12-29 (h2h late, Continental, 4 AIs, mirrored, B without): its first production building finished at
// minute 32 on average from the Middle Ages (median 30; without 35, median 36), from the Copper Age 37 (40); the fights
// level - from epoch 5, 60 min, 12 games, B - A kills -19.0 (se 16.1), losses +3.8 (13.8), workers -17 (15); from the
// Copper Age, 90 min, 11 games, kills +11.3 (25.8), losses -4.9 (18.3). On: the savings for its first buildings losing
// their wood cutters was no rule anyone meant.
internal int g_v_wk_wood_saved = -1;
// METAL ONLY WHEN IT CAN BE SPENT (2026-12-29): the mines took the wood cutters from g_min_workforce citizens on, whether
// or not anything could spend what they brought. In fresh games from the Copper Age (8, Continental large, 4 AIs) the
// first production building waited for its wood until minute 17-55, and from minute 30 to 50 an AI had 700 to 1100 gold
// and as much iron in the bank, the wood under 100 most of the time: 20 of 90 citizens dug for nothing. So
//   the reserve of WK_BURST soldiers counts WK_BURST_BLD for each finished building that trains for gold and iron
//   (army.c k_am_bld but the Fortress): none, no citizen off the wood for it; five, all of it, the rule as it was;
//   and until the first of them stands the wood the priority list saves for is needed within WK_FIRST_MIN, then
//   within WK_SAVE_MIN as everything else.
// The short time for the first one only: kept up to the fifth, on Plains, where wood is no shortage, the second and third
// went up before the fields (29 for 36 at minute 40, 400 wood lying unspent), the Capitols by the mines came later, and
// the AI ended with 33 (se 9) soldiers and 7% metal less. MEASURED, head-to-head, 4 AIs, 2 with it, seats swapped (with -
// without): Continental large from the Copper Age, 90 min, 20 games: soldiers +20 (8), razed +18.5 (3.9), gold and iron
// by minute 90 +22%, the first production building at minute 30 for 41; gigantic Plains, 130 min, 16 games: level
// (soldiers +9 (10), razed -5 (6)), first building 22 for 33; from the Middle Ages, 75 min, 20 games: soldiers +23 (5),
// razed +12 (3); Small Islands, 20 games: level (soldiers +4 (3), kills +22 (15)). Against rush_screen.eeai, 60 seeds, at
// its 9th wave: soldiers 29 for 21, +14 (5) destroyed, +14 (7) lost. [autotest] v_burst=0 for the variant players: without it.
internal int g_v_wk_burst = -1;
#define WK_BURST_BLD 2
#define WK_SAVE_MIN 5.0f
#define WK_FIRST_MIN 1.0f
// ARMS FIRST (the player's early Bowmen and Horsemen, tests/scenarios/rush_screen.eeai): its land overrun (territories.c
// THE LAND OVERRUN: more enemy soldiers by a territory of its than all its own) now or within WK_ARMS_KEEP, and no
// production building yet - what its first one's price lacks is needed within the minute, not as the other savings
// over 5; and the army's appetite counts below g_min_workforce citizens too. Before, the waves came from minute 13-19
// and its Barracks waited until minute 17-58 (20 on average) for its 225 wood: 6 of 29 citizens on wood at minute 12,
// 10 on stone for its towers, the research row's saving for the Barracks spread over 5 minutes. (Laying it before the
// research buildings changed nothing: the University stands from minute 0.1, the wood was missing.) MEASURED
// 2026-12-29, rush_screen, game_seed 1-20, at its 9th wave: alone, the AI lost 85 (se 9) for 81 destroyed, without 98
// (12) for 75; with tactics.c IN THE FIGHT, seeds 1-40: 70 (4) for 74, without both 93 (8) for 74. Its first
// production building laid at minute 17-44 (27 on average).
#define WK_ARMS_KEEP 300000u
internal int tv_overrun_within(unsigned idx, uint32_t now, uint32_t within);   // territories.c
internal int pr_first_type(unsigned idx);   // produce.c
internal int ap_mix_ok(int t);   // army.c
internal float wk_spends(ee_player *pl) {   // METAL ONLY WHEN IT CAN BE SPENT: the share of the reserve its buildings can spend
    ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    int nb = 0;
    for (size_t k = 0; um && k < sizeof k_am_bld / sizeof *k_am_bld; k++) {
        int h = 0, b = 0;
        if (k_am_bld[k] != UT_B_FORTRESS) am_bld(um, g_ut[k_am_bld[k]], &h, &b);
        nb += h;
    }
    return nb * WK_BURST_BLD >= WK_BURST ? 1.0f : (float)(nb * WK_BURST_BLD) / (float)WK_BURST;
}
internal float wk_wood_min(ee_player *pl, unsigned idx) {   // the minutes in which the wood it saves for is to be there
    return PV(idx, g_v_wk_burst, 1) && wk_spends(pl) <= 0.0f ? WK_FIRST_MIN : WK_SAVE_MIN;
}
internal int wk_burst(ee_player *pl, unsigned idx, uint32_t now) {   // the gold or iron of WK_BURST of the dearest, as far as it can spend them
    static struct { uint32_t t; int most; } c[PLAYER_SLOTS];
    if (!c[idx].t || now < c[idx].t || now - c[idx].t >= 30000) {
        c[idx].t = now ? now : 1; c[idx].most = 0;
        for (int t = 0; t < G_TYPES_N; t++) {
            if (!ap_mix_ok(t) || !can_build(pl, t)) continue;
            for (int r = 5; r < 7; r++) { int p = unit_cost(pl, t, r); if (p > c[idx].most) c[idx].most = p; }
        }
    }
    return (int)((float)(c[idx].most * WK_BURST) * (PV(idx, g_v_wk_burst, 1) ? wk_spends(pl) : 1.0f));
}
internal int wk_needs(ee_player *pl, ee_resource_mgr *rm, unsigned idx, struct wk_st *w, uint32_t now, float cits[7]) {
    struct wk_need *q = &g_wn[idx];
    if (!q->t || now < q->t) {
        memset(q, 0, sizeof *q);
        q->t = now ? now : 1;
        for (int r = 2; r < 7; r++) { q->inc0[r] = g_bud[idx].income[r]; q->stock0[r] = player_get_stock(pl, r); }
        q->cit0 = (int)g_czo[idx].ordered;
    }
    for (int r = 2; r < 7; r++) q->acc[r] += w->have[r];
    q->samples++;
    if (now - q->t >= 60000) {   // the minute's bucket
        int k = q->cur;
        for (int r = 2; r < 7; r++) {
            int in = g_bud[idx].income[r] - q->inc0[r], out = in - (player_get_stock(pl, r) - q->stock0[r]);
            q->in[k][r] = in > 0 ? in : 0; q->out[k][r] = out > 0 ? out : 0;
            q->cm[k][r] = q->samples ? (float)q->acc[r] / (float)q->samples : 0;
            q->inc0[r] = g_bud[idx].income[r]; q->stock0[r] = player_get_stock(pl, r); q->acc[r] = 0;
        }
        q->cit[k] = (int)g_czo[idx].ordered - q->cit0; if (q->cit[k] < 0) q->cit[k] = 0; q->cit0 = (int)g_czo[idx].ordered;   // the citizens ordered that minute (citizens.c cz_own)
        q->samples = 0; q->cur = (k + 1) % WK_WIN; q->t = now;
        if (q->n < WK_WIN) q->n++;
    }
    if (q->n < 3) return 0;
    int reserve[7];
    budget_reserve(pl, reserve);
    if (g_rs_epoch[idx])   // research.c: the epoch it would buy now - budget_reserve knows it only by the game's time for it (epoch_pacing = rush: Bronze 26 minutes after it was due, 3 citizens on gold and iron)
        for (int r = 2; r < 7; r++) if (epoch_cost(pl, g_rs_epoch[idx], r) > reserve[r]) reserve[r] = epoch_cost(pl, g_rs_epoch[idx], r);
    prio_research(pl, 0, reserve);   // priority.c: what the research's ranks 1 and 2 wait for, the research building it saves for
    prio_creep(pl, 0, reserve);      // ... the tower creep's next tower in a stalemate (creep.c THE STONE)
    prio_towers(pl, 0, reserve);     // ... the defence tower due (defence.c THE TOWERS DUE)
    prio_ring(pl, 0, reserve);       // ... the town ring's open pieces (ringfit.c COMMITTED)
    prio_wonder(pl, 0, reserve);     // ... the Wonders it builds now (wonder_build.c)
    // THE ARMY'S APPETITE (the player 2026-11-15: "the ai just barely order units right now, even with full bank it just
    // sits on it" - his game at minute 70: 5 to 13 of 120-300 citizens each on gold and iron, the epoch's saving held
    // all of it, 34 soldiers): what was spent says nothing of what the army would spend - a soldier costs gold or
    // iron, none came in, none was spent, none was needed. What its land production buildings use training without
    // a pause (a soldier of the type it trains now every WK_ARMY_MS in each; of gold and iron each at least half its
    // metal - the next type may cost the other) is needed whatever was spent, of a resource with less than
    // WK_ARMY_BANK above what is held back.
    float army[7] = { 0 };
    int arms = tv_overrun_within(idx, now, WK_ARMS_KEEP), arms_first = arms ? pr_first_type(idx) : 0;   // ARMS FIRST
    {
        ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
        int nb = 0, ty = g_ap[idx].last_type;
        for (size_t k = 0; um && k < sizeof k_ap_land / sizeof *k_ap_land; k++) { int h = 0, b = 0; am_bld(um, g_ut[k_ap_land[k]], &h, &b); nb += h; }
        if (ty && nb && (workforce(pl) >= g_min_workforce || arms)) {   // the economy first: before that its citizens went to the mines for it and the growth stalled (27 citizens for 40 at minute 20 from the Stone Age)
            float per = (float)nb * 60000.0f / (float)WK_ARMY_MS, metal = (float)(unit_cost(pl, ty, 5) + unit_cost(pl, ty, 6)) * 0.5f;
            for (int r = 2; r < 7; r++) army[r] = (float)unit_cost(pl, ty, r) * per;
            for (int r = 5; r < 7; r++) if (army[r] < metal * per) army[r] = metal * per;
        }
    }
    float total = 0;
    for (int r = 2; r < 7; r++) {
        float cm = 0;
        q->sum_in[r] = q->sum_out[r] = 0;
        for (int k = 0; k < q->n; k++) { q->sum_in[r] += q->in[k][r]; q->sum_out[r] += q->out[k][r]; cm += q->cm[k][r]; }
        float pc = cm >= 3.0f && q->sum_in[r] > 0 ? (float)q->sum_in[r] / cm : WK_PER_CIT[r];
        q->per_cit[r] = pc < 3.0f ? 3.0f : pc > 80.0f ? 80.0f : pc;
        float spend = (float)q->sum_out[r] / (float)q->n, need = spend;
        if (reserve[r] > player_get_stock(pl, r)) need += (float)(reserve[r] - player_get_stock(pl, r)) / (r == 3 ? wk_wood_min(pl, idx) : WK_SAVE_MIN);
        if (arms_first && unit_cost(pl, arms_first, r) > player_get_stock(pl, r)) need += (float)(unit_cost(pl, arms_first, r) - player_get_stock(pl, r));   // ARMS FIRST
        if (r == 2 && player_get_stock(pl, r) - reserve[r] > WK_ARMY_BANK) army[r] = 0;
        // THE CITIZENS WANTED (below): without the food of the citizens still to come - nor of those ordered in the window
        // (spent while it grew, it would hold the target up that keeps it growing)
        float steady = need;
        if (r == 2) { int c = 0; for (int j = 0; j < q->n; j++) c += q->cit[j]; steady -= (float)c * (float)unit_cost(pl, UT(CITIZEN), 2) / (float)q->n; if (steady < 0) steady = 0; }
        if (steady < army[r]) steady = army[r];
        if (r == 2 && need < cz_feed_food(pl) + army[2]) need = cz_feed_food(pl) + army[2];   // the citizens still wanted (citizens.c cz_feed_food: at its cap none)
        if (player_get_stock(pl, r) - reserve[r] > WK_ARMY_BANK)
            army[r] = 0;   // enough of it lies there: another resource is what its soldiers wait for
        if (r > 2 && need < army[r]) need = army[r];
        float plenty = 1500.0f + 5.0f * spend;
        q->plenty[r] = (int)plenty;
        q->above[r] = player_get_stock(pl, r) - reserve[r];
        float k = player_get_stock(pl, r) < 150 ? 1.5f
                : (float)player_get_stock(pl, r) > 4000.0f + 15.0f * spend ? 0.2f
                : (float)player_get_stock(pl, r) > plenty ? 0.5f : 1.0f;
        need *= k;
        q->steady[r] = steady * k;
        q->need[r] = need; total += need;
    }
    // IN A STALEMATE (creep.c THE MODE: no food anywhere it could gather, none for 3 minutes): no food is needed - wanted
    // there, most citizens found no site and stood about or went anywhere (24 of 30 wanted on food), the tower creep's
    // stone (the priority list's row "creep") a share as small as the gold's.
    // But only while there is nothing to gather: with no food wanted none came in, and the mode held for good - the
    // player 2026-11-30, a Prehistoric game at minute 183: "why is the ai not farming the animals it has? instead its
    // stuck in tower creep" (P2: herds by its drop sites, out of danger, 0 citizens on food for two hours). With
    // animals or bushes in reach food keeps its need, no more than their places take; the mode stays on until the
    // food comes in at about what training citizens takes (creep.c CR_FOOD_BACK), the citizens it pays go to work.
    int stale = creep_mode(idx), fplaces = stale ? wk_food_places(pl, rm) : 0;
    if (stale) {
        float cap = (float)fplaces * q->per_cit[2], was = q->need[2];
        q->need[2] = was < cap ? was : cap;
        total -= was - q->need[2];
        if (fplaces) stale = 0;   // the 4% floor below as in any game
    }
    for (int r = 2; r < 7; r++) {
        if (q->need[r] < 0.04f * total && !(stale && r == 2)) q->need[r] = 0.04f * total;
        cits[r] = q->need[r] / q->per_cit[r];
    }
    if (g_log && (!q->log_t || now - q->log_t >= 300000)) {
        q->log_t = now ? now : 1;
        static const char *nm[7] = { "", "", "food", "wood", "stone", "gold", "iron" };
        os_lock_enter(&g_lock);
        fprintf(g_log, "# needs: P%u at %.1f min: the last %d minutes", idx, now / 60000.0, q->n);
        for (int r = 2; r < 7; r++)
            fprintf(g_log, " | %s in %d out %d bank %d, a citizen brings %.0f a minute, needed %.0f a minute "
                    "(held back %d)",
                    nm[r], q->sum_in[r], q->sum_out[r], player_get_stock(pl, r),
                    (double)q->per_cit[r], (double)q->need[r], reserve[r]);
        fprintf(g_log, "\n");
        os_lock_leave(&g_lock);
    }
    return total > 0;
}
// the map's site of resource res on a tile with something left (a tree, a mine, a bush): the tiles hold them, not the
// unit grid (territory.c ter_tiles reads them the same way)
internal ee_unit *wk_tile_site(ee_map *map, int size, int x, int y, int res) {
    if (x < 0 || y < 0 || x >= size || y >= size) return NULL;
    ee_tile *tile = map_tile_of(map, x, y);
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (!td || unit_type_get_resource_type(td) != res || unit_get_amount(o) <= 0) continue;
        if (res == 2 && unit_type_get_id(td) != UT(RES_FORAGE_BUSH)) continue;   // the animals: food_animal; the fish: the boats; the fields: the building step
        return o;
    }
    return NULL;
}
// THE TURN'S TREES (the player 2026-12-09: "the simulation slows down noticably at 1000+ units"): in his save of 217
// minutes wk_tree was up to a twentieth of the simulation - a citizen sent for wood at home looks up to 60 tiles round it,
// ring by ring, each tile's objects read for a tree, and the next citizen of the turn reads them all again. Within an
// AI's turn (rm_tick: g_ai_turn odd) no tree is cut, felled or made, so each tile's tree is read once a turn and kept
// with the turn's stamp: the same tree for every look of the turn. Outside a turn: read as before.
internal struct { int size; uint32_t *at; ee_unit **tree; } g_wktc;
internal ee_unit *wk_tree_tile(ee_map *map, int size, int x, int y) {
    if (!(g_ai_turn & 1) || x < 0 || y < 0 || x >= size || y >= size) return wk_tile_site(map, size, x, y, 3);
    if (g_wktc.size != size) {
        free(g_wktc.at); free(g_wktc.tree);
        g_wktc.at = calloc((size_t)size * (size_t)size, sizeof *g_wktc.at);
        g_wktc.tree = calloc((size_t)size * (size_t)size, sizeof *g_wktc.tree);
        g_wktc.size = g_wktc.at && g_wktc.tree ? size : 0;
        if (!g_wktc.size) return wk_tile_site(map, size, x, y, 3);
    }
    size_t i = (size_t)y * (size_t)size + (size_t)x;
    if (g_wktc.at[i] != g_ai_turn) { g_wktc.at[i] = g_ai_turn; g_wktc.tree[i] = wk_tile_site(map, size, x, y, 3); }
    return g_wktc.tree[i];
}
// the nearest tree for a citizen at p: ring by ring out to `reach` tiles, by distance x its territory's cost (a ring
// further out cannot beat what is found once its bare distance is past that). land: the citizen's (0: any) - a tree
// is cut from a tile beside it, one of that land (wk_tree_on): a forest below a cliff or across the water is none for
// it (an archipelago's start, seed 3: its island ringed by a forest on lower land, the order failed at once, 6
// citizens sent there again every round and no wood all game)
internal int wk_tree_on(int x, int y, unsigned land) {
    for (int k = 0; k < 9; k++) if (k != 4 && area_id(iv2(x + k % 3 - 1, y + k / 3 - 1), 2) == land) return 1;
    return 0;
}
// ... and a tile beside it in the citizen's own walking region (reg: game/reachmap.c's for its owner p, -1 not known:
// any). The land is the game's whole landmass: a tree on the edge of a clearing inside a forest, its free side in the
// clearing, is on it too (the player's 264-minute save, 2026-12-25: P5 sent its woodcutters by the dozen to one such
// tree 4 tiles from them through the forest; each one's route search failed, and it was sent there again - some 2400
// such failed searches a game minute)
internal int wk_tree_reached(int p, int x, int y, int reg) {
    if (reg < 0) return 1;
    for (int k = 0; k < 9; k++) if (k != 4 && rm_region_of(p, x + k % 3 - 1, y + k / 3 - 1) == reg) return 1;
    return 0;
}
// ... and the turn's answers: some 17 looks a turn in his save, most of them for the tree nearest a territory's middle
// (wk_find, build.c), each over up to 81 x 81 tiles. An answer is kept for the turn with what it was found by: the
// territory view's last look (tv_tick, which alone changes what wk_cost reads) and the map's territories' build, the
// enemy defences' look (wk_danger) - the same question asked again while those stand gets the same tree.
#define WK_MEMO 64
internal struct { uint32_t turn, tick, tver, wkd; struct tv_st *s; ee_player *pl; ivec2 p; int reach, ter, reg; unsigned land; ee_unit *tree; } g_wkm[WK_MEMO];
internal ee_unit *wk_tree_look(ee_player *pl, struct tv_st *s, ivec2 p, int reach, int ter, unsigned land, int reg);
// reg: the walking region of the citizen it is for (wk_tree_reached), -1 none (a look from a territory's middle)
internal ee_unit *wk_tree(ee_player *pl, struct tv_st *s, ivec2 p, int reach, int ter, unsigned land, int reg) {
    if (!(g_ai_turn & 1)) return wk_tree_look(pl, s, p, reach, ter, land, reg);
    unsigned idx = pslot(player_get_index(pl)), h = ((unsigned)p.x * 73856093u ^ (unsigned)p.y * 19349663u ^ (unsigned)ter * 83492791u ^ land ^ idx * 2654435761u ^ (unsigned)reg * 40503u) % WK_MEMO;
    typeof(&g_wkm[0]) m = &g_wkm[h];
    if (m->turn == g_ai_turn && m->tick == s->tick && m->tver == g_ter.version && m->wkd == g_wkd[idx].t && m->s == s && m->pl == pl &&
        m->p.x == p.x && m->p.y == p.y && m->reach == reach && m->ter == ter && m->land == land && m->reg == reg)
        return m->tree;
    ee_unit *t = wk_tree_look(pl, s, p, reach, ter, land, reg);
    m->turn = g_ai_turn; m->tick = s->tick; m->tver = g_ter.version; m->wkd = g_wkd[idx].t; m->s = s; m->pl = pl;
    m->p = p; m->reach = reach; m->ter = ter; m->land = land; m->reg = reg; m->tree = t;
    return t;
}
internal ee_unit *wk_tree_look(ee_player *pl, struct tv_st *s, ivec2 p, int reach, int ter, unsigned land, int reg) {
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    ee_unit *best = NULL;
    float bd = 0;
    for (int d = 1; d <= reach && size && (!best || (float)(d * d) < bd); d++)
        for (int k = -d; k <= d; k++)
            for (int side = 0; side < 4; side++) {
                if ((side & 1) && (k == -d || k == d)) continue;   // the corners once
                int x = p.x + (side == 0 ? k : side == 2 ? k : side == 1 ? -d : d), y = p.y + (side == 0 ? -d : side == 2 ? d : k);
                ee_unit *u = wk_tree_tile(map, size, x, y);   // THE TURN'S TREES
                if (!u) continue;
                if (ter >= 0 && (int)ter_near(x, y) != ter) continue;   // ITS TERRITORY
                if (land && !wk_tree_on(x, y, land)) continue;   // ITS LAND
                int c = wk_cost(s, ter_near(x, y));
                if (!c || !explored_by(u, pl) || wk_danger(pslot(player_get_index(pl)), iv2(x, y))) continue;   // not under an enemy tower it has seen
                float dd = (float)((x - p.x) * (x - p.x) + (y - p.y) * (y - p.y)) * (float)(c * c);
                if ((!best || dd < bd) && !overrun_at(pl, iv2(x, y)) && wk_tree_reached(player_get_index(pl), x, y, reg)) { best = u; bd = dd; }
            }
    return best;
}
// THE ANIMALS BY TERRITORY, once a look (the player 2026-11-15, on food_animal being half of the simulation's work in
// his game at 94 min: "shouldnt that value be cached per territory? a flag that says wether it has animals or berries
// at all"). food_animal gives the one animal nearest to any of the player's drop sites - scanning 31 x 31 tiles round
// every one of them, asked again by each citizen for each territory it tried, and its answer of no use but in the
// territory it lay in: a citizen asking for B got nothing while B had animals, the nearest being in A. Now the scan
// runs once, the first time a look asks: every animal food_animal would take (its rules: within food_hunt_range of a
// drop site that takes hunters, food left, not fierce, explored, no enemy near, no known towers on the way) listed by
// its territory, nearest to its drop site first. A territory's list empty: no animals there. The hunters are counted
// at the ask (site_gatherers, under 3), the citizen's land too.
#define WK_ANIMALS 2048
struct wk_animal { ee_unit *u; int d2, id; uint16_t ter; short area; };   // id: its serial (wk_animal_order)
internal struct { int n, built; struct wk_animal e[WK_ANIMALS]; } g_wka;
// HERDS KEPT ([ai_base] herd_keep; the player 2026-11-16: "right now the ai hunts animals to extinction, but in the
// first two epochs it shoudl always leave two animals per herd alive so it can reproduce, that way its always guranted
// food, after the first farm it dosnt matter anymore"; 2026-11-18: one left is enough - "if i than kill one animal an
// small one imediatly spawn from one of the remaining" - and "leave atlest one alive and only hunt grown up animals"):
// before farms (FARM_EPOCH, or never in a game that ends before them) a living animal is listed only when it is grown
// (its scale 1: a herd's young grow up to it) and its herd (spec EEHerd, the animal's +0x200; the world player's list)
// keeps herd_keep living grown ones besides those being hunted - those stay listed, more may join them (its young
// don't count: they breed only once grown, and a herd of young was left to die out). Dead ones (their meat) and the
// animals of no herd (they don't breed) always.
#define WK_HERDS 512
internal struct { ee_herd *h; int allow; } g_wkh[WK_HERDS];
internal int g_wkh_n;
internal unsigned g_wkh_kept, g_wkh_young;   // left out of a look's list: for their herd, as young (the log)
internal int wk_hunt_ok(ee_unit *a);   // THE HUNTER'S OWN NEXT ANIMAL
internal int wk_herd_takes(ee_unit *a) {
    if (!unit_alive(a)) return 1;
    ee_herd *h = unit_get_herd(a);
    if (!h) return 1;
    if (unit_get_scale(a) < 1.0f) { g_wkh_young++; return 0; }
    int k = 0;
    while (k < g_wkh_n && g_wkh[k].h != h) k++;
    if (k == g_wkh_n) {
        if (k == WK_HERDS) return 0;
        int alive = 0, hunted = 0;
        ee_unit **b = herd_get_members_begin(h), **e = herd_get_members_end(h);
        for (ee_unit **m = b; b && m < e && m - b < 256; m++)
            if (*m && unit_alive(*m) && unit_on_map(*m) && unit_get_scale(*m) >= 1.0f) { alive++; hunted += site_gatherers(*m) > 0; }
        g_wkh[k].h = h; g_wkh[k].allow = alive - g_herd_keep - hunted; g_wkh_n++;
        if (alive <= g_herd_keep) g_wkh[k].allow = -1000;   // none of it: those already on one finish it
    }
    if (g_wkh[k].allow <= -1000) { g_wkh_kept++; return 0; }
    if (site_gatherers(a) > 0) return wk_hunt_ok(a);   // being hunted: more may join it - while the check of its hunters lets it be (else handed it again each turn: 4495 times a game)
    if (g_wkh[k].allow <= 0) { g_wkh_kept++; return 0; }
    g_wkh[k].allow--;
    return wk_hunt_ok(a);   // listed only as the check of its hunters will let it be: else handed back and forth
}
internal void wk_herds_keep(ee_player *pl) {
    if (!g_herd_keep || (current_epoch(pl) >= FARM_EPOCH && end_epoch() >= FARM_EPOCH)) return;
    g_wkh_n = 0;
    int m = 0;
    for (int i = 0; i < g_wka.n; i++) {   // in the look's order (nearest first): the nearest of a herd are the ones taken
        int dup = 0;
        for (int j = 0; j < m && !dup; j++) dup = g_wka.e[j].u == g_wka.e[i].u;   // in reach of two drop sites: once
        if (!dup && wk_herd_takes(g_wka.e[i].u)) g_wka.e[m++] = g_wka.e[i];
    }
    g_wka.n = m;
}
// THE HUNTER'S OWN NEXT ANIMAL (the player 2026-11-18: "i just watched them hunt dear to extinction, they attacked
// young animals aswell as the last dear. are you alredy handeling that the hunters switch to the next animal
// automaticly when the current one is depleted? they dont need an explict order"): a hunter whose carcass is gone
// takes the nearest animal on its own, past the look's list - so each look asks of every citizen on a living animal
// (its gather or its attack) whether HERDS KEPT allows it: grown, and of its herd those hunted in the herd's order
// leave herd_keep unhunted. One that isn't is given another site at once (wk_hunters_check, below); the look's list
// asks the same of the animals being hunted. Not an animal fighting the citizen (the militia's, AN ANIMAL'S FIGHT),
// not after the farms
internal unsigned g_wkh_stopped;   // hunters given another site off an animal HERDS KEPT leaves (the log)
internal int wk_hunt_ok(ee_unit *a) {
    ee_herd *h = unit_get_herd(a);
    if (!h || !unit_alive(a)) return 1;
    if (unit_get_scale(a) < 1.0f) return 0;
    ee_unit **b = herd_get_members_begin(h), **e = herd_get_members_end(h);
    int alive = 0;
    for (ee_unit **m = b; b && m < e && m - b < 256; m++) alive += *m && unit_alive(*m) && unit_on_map(*m) && unit_get_scale(*m) >= 1.0f;
    for (ee_unit **m = b; b && m < e && m - b < 256; m++) {   // the hunted grown ones in the herd's order, each taking one off
        if (!*m || !unit_alive(*m) || !unit_on_map(*m) || unit_get_scale(*m) < 1.0f || (*m != a && !site_gatherers(*m))) continue;
        if (alive - 1 < g_herd_keep) return 0;
        if (*m == a) return 1;
        alive--;
    }
    return alive - 1 >= g_herd_keep;
}
internal ee_unit *wk_hunted(ee_unit *u, ee_goal *g) {   // the living wild animal u hunts by its goal, else NULL
    if (!g) return NULL;
    const char *gn = rtti_name(g);
    ee_unit *a = !strcmp(gn, "EEUGGather@@") ? goal_get_site(g) : goal_is_attack(g) ? goal_get_target(g) : NULL;
    ee_unit_type *td = a ? unit_get_type_data(a) : NULL;
    ee_player *o = a ? unit_get_owner(a) : NULL;
    if (!td || !o || player_get_index(o) != 0 || unit_type_get_family(td) != KIND_ANIMAL || !unit_alive(a)) return NULL;
    ee_goal *ag = unit_get_goal(a);
    if (ag && goal_is_attack(ag) && goal_get_target(ag) == u) return NULL;   // it fights this citizen: its fight
    return a;
}
// THE HUNTER'S OWN NEXT ANIMAL, at its source (the player 2026-11-18, a Stone Age game: "all animals killed by minute
// 24"): the turn's check takes a hunter off an animal only after its first blows - a herd's last grown giraffe stood at
// 5 of 15 hit points beside its young, and the next round killed it. So the game's own choice of a citizen's next
// resource (unit_functions.citizen_next_resource: a hunter whose carcass is eaten) gives a mod's player no animal
// HERDS KEPT leaves: none instead - the citizen stands idle with its load, and the next look gives it work, its load's
// resource first (ITS LOAD FIRST)
internal unsigned g_wkh_source;   // next animals refused at the game's choice (the log)
// A CROWD ON ONE ANIMAL (the player 2026-11-18, his Stone Age game at 95 min: "100 citezens walking up to a single dear
// isnt usefull" - the game's next animal is the nearest, however many already went for it; 208 of the other AI's
// citizens on food, the island's last animals among them; "a single animal should maximal get 4 citezens"): an animal
// takes WK_HUNTERS of its citizens at most - the game's choice of one that has them is none (the citizen waits for the
// look, which gives it work), and the hunters' check below gives those beyond them another site. Those it finds none
// for count as idle at the look ("the citezens also drop out of idel to hunt, fasly making them look like they have
// something to do"): other work for them, the ferry's spare. Every epoch: a crowd is as useless after the farms.
#define WK_HUNTERS 4
#define WK_PREY 256
internal struct { ee_unit *a; int n; } g_wkp[WK_PREY];   // the look's animals and the hunters counted on each
internal int g_wkp_n;
internal int wk_animal_site(ee_unit *site) {   // a wild animal, living or its meat
    ee_unit_type *td = site ? unit_get_type_data(site) : NULL;
    ee_player *o = site ? unit_get_owner(site) : NULL;
    return td && o && player_get_index(o) == 0 && unit_type_get_family(td) == KIND_ANIMAL;
}
// one more citizen of the look on site: is it beyond WK_HUNTERS (an animal only)
internal int wk_crowd(ee_unit *site) {
    if (!wk_animal_site(site)) return 0;
    int k = 0;
    while (k < g_wkp_n && g_wkp[k].a != site) k++;
    if (k == g_wkp_n) { if (k == WK_PREY) return 0; g_wkp[k].a = site; g_wkp[k].n = 0; g_wkp_n++; }
    return ++g_wkp[k].n > WK_HUNTERS;
}
// the hunters on animal a: the game's count knows those gathering only - the look's count (wk_crowd) and those it sent
// meanwhile (wk_prey_add) also the ones still on their way: by the game's alone the look sent a dozen to one animal
// and the check took all but four off again, 13091 orders in an hour for one AI
internal int wk_prey_n(ee_unit *a) {
    int k = 0, n = (int)site_gatherers(a);
    while (k < g_wkp_n && g_wkp[k].a != a) k++;
    return k < g_wkp_n && g_wkp[k].n > n ? g_wkp[k].n : n;
}
internal void wk_prey_add(ee_unit *a) {
    if (!wk_animal_site(a)) return;
    int k = 0;
    while (k < g_wkp_n && g_wkp[k].a != a) k++;
    if (k == g_wkp_n) { if (k == WK_PREY) return; g_wkp[k].a = a; g_wkp[k].n = (int)site_gatherers(a); g_wkp_n++; }
    g_wkp[k].n++;
}
internal unsigned g_wkh_crowd[2];   // next animals refused for their crowd, hunters taken off a crowd (the log)
internal ee_unit *__thiscall hook_citizen_next_resource(ee_unit_type *td, ee_unit *u, ee_unit *res, int kind, void *excluded) {
    ee_unit *n = citizen_next_resource(td, u, res, kind, excluded);
    if (!n || !unit_alive(n)) return n;
    ee_player *pl = unit_get_owner(u);
    int pi = pl ? player_get_index(pl) : 0;
    if (pi <= 0 || pi >= PLAYER_SLOTS || !g_players[pi] || is_vanilla_idx(pi)) return n;   // a mod's player only
    if (overrun_at(pl, unit_get_tile(n))) return NULL;   // attack.c WHERE THE FLIGHT TAKES THEM FROM: nor the tree beside the enemy
    ee_unit_type *nt = unit_get_type_data(n);
    ee_player *o = unit_get_owner(n);
    if (!nt || !o || player_get_index(o) != 0 || unit_type_get_family(nt) != KIND_ANIMAL) return n;
    if ((int)site_gatherers(n) >= WK_HUNTERS) { g_wkh_crowd[0]++; return NULL; }
    if (!g_herd_keep || (current_epoch(pl) >= FARM_EPOCH && end_epoch() >= FARM_EPOCH) || wk_hunt_ok(n)) return n;
    g_wkh_source++;
    return NULL;
}
internal void work_install(void) {
    if (g_autotest) g_v_wk_wood_saved = ini_int("autotest", "v_wood_saved", -1, g_ini);   // THE WOOD SAVED FOR
    if (g_autotest) g_v_arms = ini_int("autotest", "v_arms", -1, g_ini);   // priority.c ARMS BEFORE THE UNIVERSITY
    if (g_autotest) g_v_wk_burst = ini_int("autotest", "v_burst", -1, g_ini);   // METAL ONLY WHEN IT CAN BE SPENT
    int of = 0, ok = patch_citizen_next_resource(hook_citizen_next_resource, &of);
    if (g_log) fprintf(g_log, "# work: the hunters' next animal hook %d/%d\n", ok, of);
}
// every turn of the player (a young deer dies to 3 hunters within a look's 3 s): its hunters on an animal not to be
// had are given another site by the game's own hand-out (resource_mgr_assign, as the look does) - food first, so the
// meat it carries stays (ITS LOAD FIRST): an animal of the look's list in its territory (built anew), a free bush;
// none, a tree. A halt (game/api unit_halt: the slot cleared, its goals dropped) inside the player's turn crashed the
// game in the movement's code (0x54DBED, read 0) within 10 minutes; an attack order alone left its gathering under it,
// which put the attack back (8 citizens on one young giraffe, again about once a second each)
internal void wk_animals(ee_player *pl, ee_resource_mgr *rm);
internal ee_unit *wk_animal(ee_player *pl, ee_resource_mgr *rm, ee_unit *cu, int ter);
internal unsigned g_wkh_to[3];   // stopped hunters sent to an animal, a bush, a tree (the log)
internal void wk_hunters_check(ee_player *pl, ee_resource_mgr *rm) {
    int herds = g_herd_keep && !(current_epoch(pl) >= FARM_EPOCH && end_epoch() >= FARM_EPOCH);
    unsigned idx = pslot(player_get_index(pl));
    int fresh = 0;
    // A CROWD ON ONE ANIMAL: its hunters counted first, by gather and by attack (site_gatherers knows the gathering only)
    static struct { ee_unit *a; int n; } *prey_n;
    int np = 0;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(td))) continue;
        ee_unit *prey = wk_hunted(u, unit_get_goal(u));
        if (!prey) continue;
        int k = 0;
        while (k < np && prey_n[k].a != prey) k++;
        if (k == np) { if (!list_room(prey_n, np + 1)) continue; prey_n[np].a = prey; prey_n[np++].n = 0; }
        prey_n[k].n++;
    }
    FOR_PLAYER_UNITS(u, pl) {
        if (!np) break;
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(td))) continue;
        ee_unit *prey = wk_hunted(u, unit_get_goal(u));
        if (!prey || !cl_may(u, CLP_ROUTINE, CLW_WORK)) continue;
        int pk = 0;
        while (pk < np && prey_n[pk].a != prey) pk++;
        int crowd = pk < np && prey_n[pk].n > WK_HUNTERS;
        if (!crowd && (!herds || wk_hunt_ok(prey))) continue;
        if (!fresh) { wk_animals(pl, rm); fresh = 1; }   // the list of this moment: the last look's may hold the dead
        ivec2 p = unit_get_tile(u);
        int ter = (int)ter_near(p.x, p.y), k = 0;
        ee_unit *to = ter >= 0 ? wk_animal(pl, rm, u, ter) : NULL;
        if (to == prey) to = NULL;
        if (!to && (to = food_bush(pl, rm, u, 60 * 60))) k = 1;
        if (!to && ter >= 0 && g_tv[idx].n && (to = wk_tree(pl, &g_tv[idx], p, 40, ter, area_id(p, 2), rm_region_of(player_get_index(pl), p.x, p.y)))) k = 2;
        if (!to) continue;   // nothing to give it: it goes on
        resource_mgr_assign(rm, u, to);
        if (k == 1) aim_add(idx, to);   // sites.c A BUSH THE SAME: the next search sees it at once
        wk_prey_add(to);
        if (crowd) { prey_n[pk].n--; g_wkh_crowd[1]++; }   // those beyond the places only: the others stay on it
        else { g_wkh_stopped++; g_wkh_to[k]++; }
    }
}
// ties by the serial, not the address (lockstep: of two animals as far from a drop site, the one with the lower
// address was hunted - the PC's allocator's choice)
internal int wk_animal_order(const void *a, const void *b) {
    const struct wk_animal *x = a, *y = b;
    if (x->ter != y->ter) return (int)x->ter - (int)y->ter;
    return x->d2 != y->d2 ? x->d2 - y->d2 : (x->id > y->id) - (x->id < y->id);
}
internal void wk_animals(ee_player *pl, ee_resource_mgr *rm) {
    g_wka.built = 1; g_wka.n = 0;
    ee_civ_mgr *cm = resource_mgr_get_owner(rm);
    void *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!bm) return;
    unsigned pi = pslot(player_get_index(pl));
    drops_cached(pl);
    int reach2 = g_hunt_range * g_hunt_range;
    for (int i = 0; i < g_drops[pi].n; i++) {
        const struct drop *d = &g_drops[pi].d[i];
        if (d->food) continue;
        for (struct grid_it it = grid_it_box(d->p.x, d->p.y, g_hunt_range, 1); grid_it_next(&it) && g_wka.n < WK_ANIMALS; ) {
            ee_unit *a = it.u;
            ee_unit_type *td = it.td;
            if (!td || unit_get_resource(a) != 2 || unit_get_amount(a) <= 0 || unit_type_get_family(td) != KIND_ANIMAL) continue;
            if (food_fierce(unit_type_get_id(td)) || !explored_by(a, pl)) continue;   // not on ground it hasn't explored (honest_map: it knew every herd of the map)
            ivec2 pos = unit_get_tile(a);
            int d2 = ivec2_dist2(pos, d->p);
            if (d2 > reach2) continue;
            if (build_mgr_enemy_near(bm, pos.x, pos.y) || site_danger(pl, a, 1)) continue;
            struct wk_animal *e = &g_wka.e[g_wka.n++];
            e->u = a; e->d2 = d2; e->id = unit_get_serial(a); e->ter = (uint16_t)ter_near(pos.x, pos.y);
            e->area = food_area(pos);   // food.c AN ANIMAL'S LAND
        }
    }
    sim_sort(g_wka.e, (size_t)g_wka.n, sizeof *g_wka.e, wk_animal_order);
    wk_herds_keep(pl);   // HERDS KEPT
}
// an animal in territory ter for the citizen cu: the nearest to its drop site with under 3 hunters, on the citizen's land
internal ee_unit *wk_animal(ee_player *pl, ee_resource_mgr *rm, ee_unit *cu, int ter) {
    if (!g_wka.built) wk_animals(pl, rm);
    int lo = 0, hi = g_wka.n;
    while (lo < hi) { int m = (lo + hi) / 2; if ((int)g_wka.e[m].ter < ter) lo = m + 1; else hi = m; }
    short ur = (short)map_area(unit_get_tile(cu), 2);
    for (int k = lo; k < g_wka.n && (int)g_wka.e[k].ter == ter; k++)
        if (g_wka.e[k].area == ur && wk_prey_n(g_wka.e[k].u) < 3) return g_wka.e[k].u;
    return NULL;
}
// IN A STALEMATE (wk_needs): the food places the look offers - the bushes' and fields' (as THE PATCHES FIRST counts
// them) and 3 a listed animal (wk_animal's hunters), the hunt list built anew for this player
internal int wk_food_places(ee_player *pl, ee_resource_mgr *rm) {
    int n = 0;
    for (int k = 0; k < g_wks.nb; k++) n += g_wks.bush[k].cap > 1 ? (unit_get_amount(g_wks.bush[k].u) > 0 ? g_wks.bush[k].cap : 0) : 1;
    wk_animals(pl, rm);
    return n + 3 * g_wka.n;
}
// a site of resource r in territory ter for the citizen cu at p (land: its land): the nearest mine with a place, a
// field or bush with one, a tree, an animal; *mk, *bk: the mine's, the bush's entry
internal ee_unit *wk_find(ee_player *pl, ee_resource_mgr *rm, struct tv_st *s, ee_unit *cu, ivec2 p, unsigned land, int r, int ter, int home, int *mk, int *bk) {
    *mk = *bk = -1;
    float bd = 0;
    int reg = rm_region_of(player_get_index(pl), p.x, p.y);   // its walking region: a site it can't walk to is none for it
    if (r >= 4) {
        for (int k = 0; k < g_wks.nm; k++) {
            struct wk_site *m = &g_wks.mine[k];
            if (m->res != r || m->terr != ter || m->n >= g_wks.cap || site_gatherers(m->u) >= g_wks.cap) continue;
            ivec2 q = unit_get_tile(m->u);
            if (land && area_id(q, 2) && area_id(q, 2) != land) continue;
            if (!rm_round_has(&g_wks_way[k], reg)) continue;   // closed in by buildings, walls or a forest for it
            float d = (float)ivec2_dist2(p, q);
            if (*mk < 0 || d < bd) { *mk = k; bd = d; }
        }
        return *mk >= 0 ? g_wks.mine[*mk].u : NULL;
    }
    if (r == 3) return ter == home ? wk_tree(pl, s, p, 60, ter, land, reg) : wk_tree(pl, s, g_ter.t[ter].c, 40, ter, land, reg);
    for (int k = 0; k < g_wks.nb; k++) {   // a field (a farmer; cost 0: before any bush), a bush (WK_PATCH of its citizens at most)
        struct wk_site *b = &g_wks.bush[k];
        if (b->terr != ter || b->n >= b->cap || (b->cap > 1 && unit_get_amount(b->u) <= 0)) continue;
        ivec2 q = unit_get_tile(b->u);
        if (land && area_id(q, 2) && area_id(q, 2) != land) continue;
        float d = (float)ivec2_dist2(p, q) * (float)(b->cost * b->cost);
        if (*bk < 0 || d < bd) { *bk = k; bd = d; }
    }
    if (*bk >= 0) return g_wks.bush[*bk].u;
    // an animal to hunt, by food_animal's rules - in the territory asked for (from the Stone Age the hunt is most of the
    // food: with the animals of its own territory only an AI had 43 citizens for 70 at minute 30)
    return wk_cost(s, (unsigned)ter) ? wk_animal(pl, rm, cu, ter) : NULL;
}
// the territories a citizen of territory home may be given, nearest first by the graph, over land its citizens may work in
internal int wk_reach(struct tv_st *s, int home, short *out, int max) {
    static uint8_t seen[WK_T];
    int n = 0, head = 0, tn = s->n < WK_T ? s->n : WK_T;
    if (home < 0 || home >= tn) return 0;
    memset(seen, 0, (size_t)tn);
    static short queue[WK_T];
    int qn = 0;
    queue[qn++] = (short)home; seen[home] = 1;
    while (head < qn && n < max) {
        int r = queue[head++];
        if (r != home) out[n++] = (short)r;
        for (int k = 0; k < g_ter.t[r].nbn; k++) {
            unsigned o = g_ter.nb[g_ter.t[r].nb0 + k].to;
            if (o >= (unsigned)tn || seen[o] || g_ter.t[o].water || !wk_cost(s, o)) continue;
            seen[o] = 1; queue[qn++] = (short)o;
        }
    }
    return n;
}
// THE FERRY SERVICE (expand.c), by land: the free places at the mines of the resources it wants more citizens on
// (want over have) and the citizens there on wood or idle - work.c sends a citizen to sites on its own land only, so
// free mines across the water stay free however many cut wood at home. at: the mine with the most free places.
// TO THE TREES ACROSS ([ai_base] forest_across; the player 2026-11-19, after IDLE ABROAD below had left about 50
// citizens an AI idle at minute 100 of a Stone Age game, its island's food and wood gone: yes to "free islands with
// trees, or with no drop site yet" pulling them over): while citizens stand idle after the look, a land with none of
// its idle on it offers wood too - WK_TREE_PLACES a territory its citizens may work with a tree in it (wk_tree from its
// middle, once a minute) less its wood cutters on that land - and its bushes' free places; the ferry takes idle
// citizens only to those (wood), to a land with a drop site of its or a foundation waiting for builders (build.c lays
// a Settlement by such trees on a land with no drop site of its). idle: its idle citizens on the land.
// WOOD ACROSS (the player 2026-11-20: "p3 is starved for wood and has none left on its home island, but it also dosnt
// bring its citezens to the island it controls with wood reserves" - his P3 at minute 349: 42 wood cutters wanted, 0
// at work, 111 on food against 57 wanted, nobody idle: those who found no tree were set to food, so neither the trees
// across, the land's spare nor the ferry's pick saw them): while it is short of wood cutters the trees across count as
// with idle citizens, and those beyond their resource's share are spare and taken as the idle are.
#define WK_LANDS 16
#define WK_TREE_PLACES 8
#define WK_TREE_EVERY 60000
struct wk_land { unsigned land; int free, spare, wood, idle; ivec2 at; };
internal struct { uint32_t t; int n; struct { unsigned land; int ter; } e[64]; } g_wkt[PLAYER_SLOTS];   // the territories with a tree, at the last minute's look
internal struct { uint32_t t; int n; struct wk_land l[WK_LANDS]; } g_wkl[PLAYER_SLOTS];
internal struct wk_land *wk_land_at(unsigned idx, unsigned land) {
    typeof(&g_wkl[0]) L = &g_wkl[pslot(idx)];
    int k = 0;
    while (k < L->n && L->l[k].land != land) k++;
    if (k == L->n) { if (k == WK_LANDS) return NULL; memset(&L->l[k], 0, sizeof L->l[k]); L->l[k].land = land; L->n++; }
    return &L->l[k];
}
// citizens of land `land` free to cross - idle first, then those on wood - nearest to `toward`, into out (at most max)
internal int expand_has(ee_player *pl, ee_unit *u);   // expand.c: a passenger of one of its ferries
internal int wk_ferry_pick(ee_player *pl, unsigned land, ivec2 toward, ee_unit **out, int max) {
    static ee_unit *c[WK_CITS];
    static int d[WK_CITS];
    int nc = 0, got = 0, over[7];
    struct wk_st *w = &g_wk[pslot(player_get_index(pl))];
    for (int r = 0; r < 7; r++) over[r] = w->want[3] > w->have[3] ? w->have[r] - w->want[r] : 0;   // WOOD ACROSS
    FOR_PLAYER_UNITS(u, pl) {
        if (nc >= WK_CITS) break;
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(td))) continue;
        if (unit_get_frozen(u) || unit_get_ai_held(u) || unit_get_busy(u) || expand_has(pl, u) || area_id(unit_get_tile(u), 2) != land) continue;
        ee_goal *g = unit_get_goal(u);
        ee_unit *site = g && !strcmp(rtti_name(g), "EEUGGather@@") ? goal_get_site(g) : NULL;
        int crowd = site && wk_animal_site(site) && (int)site_gatherers(site) > WK_HUNTERS;   // A CROWD ON ONE ANIMAL: as idle
        int rs = site ? unit_get_resource(site) : -1, extra = rs >= 2 && rs < 7 && rs != 3 && over[rs] > 0;   // WOOD ACROSS: beyond its resource's share
        if (g && !crowd && !extra && !(site && unit_get_amount(site) > 0 && rs == 3)) continue;   // idle, or on wood
        if (extra) over[rs]--;
        c[nc] = u; d[nc++] = ivec2_dist2(unit_get_tile(u), toward) / 4 + (g ? 0x10000000 : 0);
    }
    while (got < max) {
        int b = -1;
        for (int k = 0; k < nc; k++) if (c[k] && (b < 0 || d[k] < d[b])) b = k;
        if (b < 0) break;
        out[got++] = c[b]; c[b] = NULL;
    }
    return got;
}
// ITS LOAD FIRST, the drop-off: a citizen to be moved to another resource while it carries a load is sent to unload
// first, as the player's right-click on a drop site does (game/api unit_drop_off: it keeps its gathering), and given
// its new site by the first turn of its player that finds it empty - on its way back to its old resource. The game's
// own assignment (0x48C81C) sets a load to 0 when the new site is of another resource. Given up after WK_DROP_WAIT
// (still loaded: the look tries again) or when it takes another order meanwhile
#define WK_DROPS 128
#define WK_DROP_WAIT 60000
internal struct { int n; struct { int id, site; uint32_t t; uint8_t r; } e[WK_DROPS]; } g_wkdrop[PLAYER_SLOTS];
internal unsigned g_wkd_sent[PLAYER_SLOTS], g_wkd_moved[PLAYER_SLOTS], g_wkd_lapsed[PLAYER_SLOTS], g_wkd_full[PLAYER_SLOTS];   // the log
internal int wk_drop_at(unsigned idx, int id) {
    for (int k = 0; k < g_wkdrop[idx].n; k++) if (g_wkdrop[idx].e[k].id == id) return k;
    return -1;
}
internal int wk_drop(unsigned idx, ee_unit *u, ee_unit *site, int r, uint32_t now) {
    typeof(&g_wkdrop[0]) D = &g_wkdrop[idx];
    int id = unit_get_serial(u);
    if (D->n >= WK_DROPS || wk_drop_at(idx, id) >= 0 || !unit_drop_off(u)) return 0;
    D->e[D->n].id = id; D->e[D->n].site = unit_get_serial(site); D->e[D->n].t = now ? now : 1; D->e[D->n].r = (uint8_t)r; D->n++;
    g_wkd_sent[idx]++;
    return 1;
}
internal void wk_drops_check(ee_player *pl, ee_resource_mgr *rm, unsigned idx, uint32_t now) {
    typeof(&g_wkdrop[0]) D = &g_wkdrop[idx];
    int m = 0;
    for (int k = 0; k < D->n; k++) {
        ee_unit *u = unit_by_id((unsigned)D->e[k].id);
        if (!u || unit_get_serial(u) != D->e[k].id || !unit_alive(u) || unit_get_owner(u) != pl) continue;
        ee_goal *g = unit_get_goal(u);
        if (!g || !goal_is_gather(g) || !cl_may(u, CLP_ROUTINE, CLW_WORK)) continue;   // another order meanwhile: that one stands
        if (unit_get_amount(u) > 0) {
            if (now - D->e[k].t < WK_DROP_WAIT) D->e[m++] = D->e[k]; else g_wkd_lapsed[idx]++;
            continue;
        }
        ee_unit *site = object_by_id((unsigned)D->e[k].site);
        if (!site) continue;   // gone meanwhile: the next look finds it work
        resource_mgr_assign(rm, u, site);
        g_wkd_moved[idx]++;
    }
    D->n = m;
}
internal void work_tick(ee_player *pl, ee_resource_mgr *rm, uint32_t now) {
    static struct wk_cit *cit;
    struct wk_site *mine = g_wks.mine, *bush = g_wks.bush;
    static struct wk_home nhome[WK_CITS];
    unsigned idx = pslot(player_get_index(pl));
    struct wk_st *w = &g_wk[idx];
    struct tv_st *s = &g_tv[idx];
    if (now < w->t) { memset(w, 0, sizeof *w); g_wkdrop[idx].n = 0; g_wkd_sent[idx] = g_wkd_moved[idx] = g_wkd_lapsed[idx] = g_wkd_full[idx] = 0; }
    wk_drops_check(pl, rm, idx, now);   // ITS LOAD FIRST, the drop-off
    wk_hunters_check(pl, rm);   // THE HUNTER'S OWN NEXT ANIMAL
    if (w->t && now - w->t < WK_EVERY) return;
    w->t = now ? now : 1;
    if (!s->n || s->version != g_ter.version) return;   // the view first
    wk_defences(pl, idx, now);
    int nc = 0, nm = 0, nb = 0;
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    if (!size) return;
    mr_look(pl, (int)idx, now);
    memset(w->have, 0, sizeof w->have); memset(w->places, 0, sizeof w->places);
    w->idle = w->busy = 0;
    unsigned cap = table_value(0x16);
    if (cap < 1 || cap > 32) cap = 6;
    g_wks.cap = cap;
    for (int k = 0; k < g_ter.nsite; k++) {   // what the worked territories offer: the mines and the bushes of the map's sites
        int r = g_ter.site[k].res, x = g_ter.site[k].x, y = g_ter.site[k].y;
        if (r != 2 && (r < 4 || r > 6)) continue;
        unsigned tr = ter_near(x, y);
        int c = wk_site_cost(s, idx, iv2(x, y));
        ee_unit *u = c ? wk_tile_site(map, size, x, y, r) : NULL;
        if (u && r >= 4 && mr_open(idx, iv2(x, y))) {   // its lord's mine: worked by the citizens of its own land nearest to it
            int h = mr_home(s, iv2(x, y));
            if (h < 0) continue;
            tr = (unsigned)h;
        }
        // nor one citizens_safety would send them back from (raiders seen or remembered there, its citizens hurt there,
        // enemy towers on the way from its drop site): sent there, sent back, sent there again
        if (!u || !explored_by(u, pl) || wk_danger(idx, iv2(x, y)) || site_danger_res(pl, u, r == 2, r)) continue;
        struct wk_site *e = r == 2 ? (nb < WK_BUSHES ? &bush[nb++] : NULL) : (nm < WK_MINES ? &mine[nm++] : NULL);
        if (!e) continue;
        e->u = u; e->terr = (uint16_t)tr; e->res = (uint8_t)r; e->n = 0; e->cost = (uint8_t)c; e->cap = WK_PATCH;
        if (r >= 4) { w->places[r] += (int)cap; rm_round_unit(&g_wks_way[e - mine], player_get_index(pl), u); }
    }
    {   // its finished fields: a farmer each (build.c lays them; none under raiders, as the old field pass had it)
        ee_civ_mgr *cm = player_get_civ_mgr(pl);
        ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
        for (int fk = 0; fk < UT_FIELDS_N; fk++) {   // THE FIELD LINE (unit_ids.h): the game's Robotic Farms too
        uint8_t *dq = type_list(um, field_type(fk));
        for (unsigned k = 0, first = dq ? deque_front(dq) : 0, cnt = dq ? deque_count(dq) : 0; k < cnt && nb < WK_BUSHES; k++) {
            ee_unit *f = deque_at(dq, first + k), *st = f ? unit_get_physics(f) : NULL;
            if (!st || !unit_alive(f) || !unit_is_built(f) || !unit_on_map(f) || !field_farmed(field_type(fk))) continue;   // a Robotic Farm farms itself (roles.c)
            unsigned tr = ter_near(unit_get_x(f), unit_get_y(f));
            int c = wk_cost(s, tr);
            if (!c || raiders_near(pl, unit_get_tile(f), 6) || overrun_at(pl, unit_get_tile(f)) || wk_danger(idx, unit_get_tile(f))) continue;
            bush[nb].u = f; bush[nb].terr = (uint16_t)tr; bush[nb].res = 2; bush[nb].n = 0; bush[nb].cost = 0; bush[nb++].cap = 1;   // cost 0: a field before any bush
        }
        }
    }
    int nhn = 0;
    g_wkp_n = 0; w->crowd = w->crowd_bush = 0;
    FOR_PLAYER_UNITS(u, pl) {   // its citizens: what each does
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(td))) continue;
        // ITS TERRITORY: the one it had, else where it stands; one that may not be worked: the nearest it holds
        int home = -1, hk = -1;
        if (nhn < WK_CITS) {
            int o = nhn < w->nh && w->home[nhn].u == u ? nhn : -1;
            for (int j = 0; o < 0 && j < w->nh; j++) if (w->home[j].u == u) o = j;
            ivec2 hp = unit_get_tile(u);
            home = o >= 0 && w->home[o].id == (int)unit_get_serial(u) ? w->home[o].ter : (int)ter_near(hp.x, hp.y);
            if (home >= 0 && home < s->n) {   // across the water (a ferry put it off there): the territory it stands in
                unsigned hl = area_id(g_ter.t[home].c, 2), ul = area_id(hp, 2);
                if (hl && ul && hl != ul) home = (int)ter_near(hp.x, hp.y);
            }
            if (home < 0 || home >= s->n || !wk_cost(s, (unsigned)home)) {
                int b = -1, bd = 0;
                for (int r = 0; r < s->n; r++) {
                    if (g_ter.t[r].water || s->t[r].role == TVR_NONE || !wk_cost(s, (unsigned)r)) continue;
                    int d = ivec2_dist2(g_ter.t[r].c, hp);
                    if (b < 0 || d < bd) { b = r; bd = d; }
                }
                if (b >= 0) { if (o >= 0) w->retreats++; home = b; }
            }
            hk = nhn; nhome[nhn].u = u; nhome[nhn].id = (int)unit_get_serial(u); nhome[nhn++].ter = (short)home;
        }
        if (unit_get_frozen(u) || unit_get_ai_held(u) || unit_get_busy(u) || expand_has(pl, u) || !cl_may(u, CLP_ROUTINE, CLW_WORK)) { w->busy++; continue; }   // ... or another's claim (claims.c: its safety sent it off, the militia's, HOLDING THE GROUND's)   // held for a landing or an outpost, building, a ferry's passenger (expand.c)
        int dk = wk_drop_at(idx, (int)unit_get_serial(u));
        if (dk >= 0) { w->have[g_wkdrop[idx].e[dk].r]++; continue; }   // on its way to unload: counted at its new resource, not moved again
        ee_goal *g = unit_get_goal(u);
        int gather = g && !strcmp(rtti_name(g), "EEUGGather@@");
        if (g && !gather) { w->busy++; continue; }   // building, repairing, walking on an order
        ee_unit *site = gather ? goal_get_site(g) : NULL;
        int field = site && unit_get_type_data(site) && is_field_type(unit_type_id(site)) && unit_alive(site);
        int r = field ? 2 : site && unit_get_amount(site) > 0 ? unit_get_resource(site) : 0;
        if (r < 2 || r > 6) { r = 0; site = NULL; }
        if (r == 2 && wk_crowd(site)) { r = 0; site = NULL; w->crowd++; }   // A CROWD ON ONE ANIMAL: one beyond its places is idle
        int off = r >= 4 && site && mr_shut(idx, unit_get_tile(site));   // its lord's citizens are there, or the right is over
        if (off) { r = 0; site = NULL; }
        if (site && wk_danger(idx, unit_get_tile(site))) { r = 0; site = NULL; w->pulled++; }   // its site under an enemy tower it has seen: to another
        // A BUSH THE SAME (sites.c): one beyond a bush's WK_PATCH is idle - a crowd the other searches made before they
        // counted those walking (8 on one patch in the player's game, 2026-11-29) goes off again
        for (int k = 0; r == 2 && site && k < nb; k++)
            if (bush[k].u == site) { if (bush[k].cap > 1 && bush[k].n >= bush[k].cap) { r = 0; site = NULL; w->crowd_bush++; } break; }
        if (!list_room(cit, nc + 1)) { w->busy++; continue; }
        cit[nc].u = u; cit[nc].site = site; cit[nc].home = (short)home; cit[nc].hk = (short)hk; cit[nc].off = (uint8_t)off; cit[nc++].res = (uint8_t)r;
        if (r) w->have[r]++; else w->idle++;
        for (int k = 0; r >= 4 && k < nm; k++) if (mine[k].u == site) { if (mine[k].n < 255) mine[k].n++; break; }
        for (int k = 0; r == 2 && k < nb; k++) if (bush[k].u == site) { if (bush[k].n < 255) bush[k].n++; break; }
    }
    memcpy(w->home, nhome, (size_t)nhn * sizeof *nhome); w->nh = nhn;
    g_wks.nm = nm; g_wks.nb = nb;
    {   // TRAINED WHERE WANTED (econ.c; citizens.c cz_own): the territory with the most free work places - a mine's
        // places nobody takes, a finished field without its farmer -, where the next citizens are trained
        static int fr[WK_T];
        int nt = s->n < WK_T ? s->n : WK_T, best = -1;
        memset(fr, 0, (size_t)nt * sizeof *fr);
        for (int k = 0; k < nm; k++) if (mine[k].terr < nt && mine[k].n < cap) fr[mine[k].terr] += (int)cap - mine[k].n;
        for (int k = 0; k < nb; k++) if (bush[k].terr < nt && bush[k].cap == 1 && !bush[k].n) fr[bush[k].terr]++;
        for (int r = 0; r < nt; r++) if (fr[r] > 0 && (best < 0 || fr[r] > fr[best])) best = r;
        g_wkfree[idx].ter = best; g_wkfree[idx].n = best >= 0 ? fr[best] : 0; g_wkfree[idx].t = now ? now : 1;
    }
    w->n = nc;
    w->food_short = 0;
    w->mine_short = 0;
    memset(w->mine_short_of, 0, sizeof w->mine_short_of);
    if (!nc) return;
    {   // the shares: by what it needs - at first the plain rule, pushed towards what the bank lacks -, the mines' cut to their places
        float wt[7] = { 0 }, sum = 0, cut = 0;
        w->by_need = wk_needs(pl, rm, idx, w, now, wt);
        if (w->by_need) wk_even(idx, now, wt);
        int farms = w->by_need && current_epoch(pl) >= FARM_EPOCH;   // THE PATCHES FIRST: no more than the need, never off the mines
        for (int r = 2; r < 7; r++) {
            int bank = player_get_stock(pl, r);
            float k = 600.0f / ((float)(bank > 0 ? bank : 0) + 300.0f);
            if (!w->by_need) wt[r] = WK_SHARE[r] * (k < 0.5f ? 0.5f : k);
            sum += wt[r];
        }
        // THE POOL (the player 2026-11-15: "i think we need a pool of unneeded citezens ... they do building -> populate
        // mines -> work exxess food and wood -> stash if in the way"): what each resource needs in citizens is
        // wk_needs' count - what is spent and saved for over what a citizen brings - and a quarter more; the citizens
        // beyond the sum of it are the pool. They work all the same: builders are taken from the free ones, the
        // mines' places and their Settlements are filled first (the shares below, garrison.c), the rest cuts wood and
        // farms beyond the need - and when the map is full they are the ones the shelf takes (bunker.c: wk_pool).
        for (int r = 2; r < 7; r++) {
            int c = w->by_need ? (int)(wt[r] * 1.25f) + 2 : nc;
            w->need_c[r] = r >= 4 && c > w->places[r] ? w->places[r] : c;
        }
        // THE CITIZENS WANTED (the player 2026-11-30, of the mine cap's mines x 6 x 1.5: "its a crude rule. on a map with
        // very few mines but much wood it could heavaly restrain the economy. the ai should be able to actualy figure out
        // how much wood and food income it needs and the resonable amount of citezens to train for it on top of
        // miners"): every place at the mines of the territories it works, the citizens food and wood need as the pool
        // counts them (a quarter more, 2 more) - but without the food of the citizens still to come (wk_needs' steady:
        // with it the target fed itself, each citizen wanted wanting the food of more) - and WK_BUILDERS and a twentieth
        // more for the builders; citizens.c cz_mine_cap takes it from the Copper Age, half the population cap at most
        if (w->by_need) {
            int mines = w->places[4] + w->places[5] + w->places[6], fw = 0;
            for (int r = 2; r < 4; r++) fw += (int)(g_wn[idx].steady[r] / g_wn[idx].per_cit[r] * 1.25f) + 2;
            w->target = mines + fw + WK_BUILDERS + (mines + fw) / 20;
            w->t_mines = mines; w->t_fw = fw; w->target_t = now ? now : 1;
        }
        int left = nc;
        for (int r = 4; r < 7; r++) {
            int n = (int)((float)nc * wt[r] / sum + 0.5f);
            if (n > w->places[r]) { w->mine_short_of[r] = n - w->places[r]; cut += (float)(n - w->places[r]); n = w->places[r]; }
            w->want[r] = n; left -= n;
        }
        // MINES SHORT (the player 2026-12-09: "the ai is still starving for resoucess, so waiting on walls or soilders when
        // it needs more mines is self defeating" - his P5 at minute 106: 288 citizens, its 13 mines' 78 places all taken,
        // no site for gold 376 times so far): what the shares wanted at the mines beyond their places
        w->mine_short = (int)(cut + 0.5f);
        if (left < 0) left = 0;
        int food = (int)((float)left * wt[2] / (wt[2] + wt[3]) + 0.5f);   // before the mines take theirs
        int burst = farms && nc >= g_min_workforce ? wk_burst(pl, idx, now) : 0;
        if (burst > 0) {   // THE MINES BEFORE WOOD
            int add[7] = { 0 }, sum_a = 0, room = nc / 2 - w->want[4] - w->want[5] - w->want[6];
            for (int r = 5; r < 7; r++) {
                float f = 2.0f - (float)g_wn[idx].above[r] / (float)burst;
                add[r] = (int)((float)(w->places[r] - w->want[r]) * (f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f) + 0.5f);
                sum_a += add[r];
            }
            int lack = -g_wn[idx].above[3], keep = 0;   // THE WOOD SAVED FOR: the citizens what the savings lack of wood needs
            if (PV(idx, g_v_wk_wood_saved, 1) && lack > 0 && g_wn[idx].per_cit[3] > 0.0f) keep = (int)((float)lack / wk_wood_min(pl, idx) / g_wn[idx].per_cit[3] + 0.999f);
            if (keep && room > left - food - keep) room = left - food - keep;
            if (room < 0) room = 0;
            for (int r = 5; r < 7 && sum_a; r++) { int n = sum_a > room ? add[r] * room / sum_a : add[r]; w->want[r] += n; left -= n; }
        }
        // THE MINES FIRST ([ai_base] mine_places_first (gone 2026-11-27: always on); the player 2026-11-22, his game at minute 157: both AIs short of gold
        // and iron, 26 and 34 thousand food in the bank, P3's gold mines worked by 0 to 4 of 6 - its iron needed 145
        // citizens for 36 places, and the cut went to food and wood): food and wood keep what they need (need_c), the
        // citizens beyond it fill the free places at the mines first, by each mine resource's need, and only the rest
        // cuts wood and farms beyond the need - the pool's order. With few citizens nothing is beyond food's and wood's
        // need and nothing changes. On since 2026-11-22 by the player's call ("the only reason not to mine every gold and
        // iron is low pop limits"); measured before: Large Islands e9 90 min and e11 150 min, 6 seeds each, within noise
        // (e11: miners on gold 16 of 24 places against 13, citizens 111 against 93 (6), gold+iron income -3.6k (4k))
        if (w->by_need) {
            int spare = left - w->need_c[2] - w->need_c[3];
            for (int round = 0; round < 3 && spare > 0; round++) {
                float ws = 0;
                for (int r = 4; r < 7; r++) if (w->want[r] < w->places[r]) ws += wt[r];
                if (ws <= 0) break;
                int given = 0;
                for (int r = 4; r < 7 && spare - given > 0; r++) {
                    int room = w->places[r] - w->want[r];
                    if (room <= 0) continue;
                    int n = (int)((float)spare * wt[r] / ws + 0.999f);
                    if (n > room) n = room;
                    if (n > spare - given) n = spare - given;
                    w->want[r] += n; given += n;
                }
                spare -= given; left -= given;
                if (!given) break;
            }
        }
        w->want[2] = (int)((float)left * wt[2] / (wt[2] + wt[3]) + 0.5f);
        if (farms && w->want[2] < food) w->want[2] = food < left ? food : left;   // THE MINES BEFORE WOOD
        w->want[3] = left - w->want[2];
        // THE PATCHES FIRST (the player 2026-11-14: "the ai has a very slow start right now - the ai should focus a bit more on
        // the natural food resource patches early on, trying to fill them up with 6 citezens all time before anething
        // else"): food wants at least the places of its fields and of the patches with something left, WK_PATCH each;
        // what that takes comes off wood first, then the mines - but wood keeps a quarter of the citizens (3 at least:
        // with all 15 on food at minute 5 the wood came in at 9 a minute, 935 food lay in the bank and the first Barracks
        // stood at minute 18 to 28), and not while food piles up (WK_PATCH_BANK in the bank)
        int fplaces = 0;
        for (int k = 0; k < nb; k++) fplaces += bush[k].cap > 1 ? (unit_get_amount(bush[k].u) > 0 ? bush[k].cap : 0) : 1;
        if (fplaces > nc) fplaces = nc;
        if (player_get_stock(pl, 2) >= WK_PATCH_BANK) fplaces = 0;
        int wood_keep = nc / 4 > 3 ? nc / 4 : 3;
        // ONCE IT FARMS the rule is for no more places than food needs, and nobody leaves a mine for them (the player 2026-12-19, of
        // filling the mines before anything else: "Should be the case already, something went wrong?"): each finished field counts as a
        // place, up to 88 on Plains, so every time the food fell under WK_PATCH_BANK most miners were called to the
        // fields, and back a minute later
        if (farms) {
            if (fplaces > w->need_c[2]) fplaces = w->need_c[2];
            if (wood_keep > w->need_c[3]) wood_keep = w->need_c[3];
        }
        for (int r = 3; r < (farms ? 4 : 7) && w->want[2] < fplaces; r++) {
            int spare = r == 3 ? w->want[r] - wood_keep : w->want[r];
            int take = fplaces - w->want[2] < spare ? fplaces - w->want[2] : spare;
            if (take <= 0) continue;
            w->want[r] -= take; w->want[2] += take;
        }
    }
    int moves = 0, xfers = 0;
    float mx, my;
    int overrun = muster_rally(idx, &mx, &my);
    g_wka.built = 0;   // the look's animals anew
    int xfer_max = WK_XFER + w->idle / WK_XFER_IDLE;
    for (int pass = 0; pass < 2; pass++)   // the idle ones first, then those of a resource over its share
        for (int i = 0; i < nc; i++) {
            struct wk_cit *c = &cit[i];
            if (pass ? (!c->res || w->have[c->res] - w->want[c->res] < 2 || moves >= WK_MOVES) : c->res != 0) continue;
            ivec2 p = unit_get_tile(c->u);
            unsigned land = area_id(p, 2);
            int tried[7] = { 0 }, done = 0;
            // ITS LOAD FIRST (the player 2026-11-18: "if the work is another resource what it currently holds is lost, i
            // noticed that in other areas alredy. if its asigned a new task on a difrent resource it should deliver what
            // it holds first to avoid waste"): a citizen carries what it gathered (unit +0x40, of the resource +0x38) until
            // its drop-off, and a gather of another resource starts it at 0. An idle one with a load asks for its load's
            // resource first; one to be moved off its resource while it carries some of it is sent to unload first and
            // moved once empty (wk_drop, the drop-off above; its gather goal's gathering flag set to 0 didn't send it
            // there: it went on gathering) - with no drop site to take its load it stays until a look finds it empty
            int load = unit_get_amount(c->u), lr = unit_get_resource(c->u);
            if (load <= 0 || lr < 2 || lr > 6) load = 0;
            for (int attempt = 0; attempt < 5 && !done; attempt++) {
                int r = 0, most = pass ? 1 : -0x7FFFFFFF;   // a move only to a resource 2 or more under its share
                for (int q = 2; q < 7; q++) if (!tried[q] && q != c->res && w->want[q] - w->have[q] > most) { most = w->want[q] - w->have[q]; r = q; }
                if (!pass && !attempt && load && w->want[lr] > 0) r = lr;   // ITS LOAD FIRST
                if (!r) break;
                tried[r] = 1;
                // ITS TERRITORY: a site at home; none there: another territory, while the look has changes left
                int mk = -1, bk = -1, home = c->home;
                ee_unit *site = home >= 0 && home < s->n ? wk_find(pl, rm, s, c->u, p, land, r, home, home, &mk, &bk) : NULL;
                if (!site && xfers < xfer_max && home >= 0 && home < s->n) {
                    short to[WK_XFER_T];
                    int tn = wk_reach(s, home, to, WK_XFER_T);
                    for (int k = 0; k < tn && !site; k++) {
                        site = wk_find(pl, rm, s, c->u, p, land, r, to[k], home, &mk, &bk);
                        if (!site) continue;
                        c->home = to[k]; xfers++; w->xfers++;
                        if (c->hk >= 0) w->home[c->hk].ter = to[k];
                    }
                }
                if (site && overrun) {   // WHERE THE FLIGHT TAKES THEM FROM (attack.c): nor by a way past the enemy
                    ivec2 q = unit_get_tile(site);
                    if (path_raided(pl, p.x, p.y, q.x, q.y)) site = NULL;
                }
                if (!site) { w->none[r]++; w->food_short += r == 2; continue; }
                ee_goal *cg = unit_get_goal(c->u);
                int drop = load && lr != r && cg && goal_is_gather(cg);   // ITS LOAD FIRST: sent to unload, moved once empty
                if (drop && !wk_drop(idx, c->u, site, r, now)) { w->delivering++; break; }   // no drop site for it: held until a look finds it empty
                if (load && lr != r && !drop) w->load_lost += (unsigned)load;   // idle with a load, none of its resource to be had
                if (bk >= 0) { bush[bk].n++; if (bush[bk].cap > 1) aim_add(idx, site); }   // a bush, not a field: sites.c A BUSH THE SAME
                if (!drop) { resource_mgr_assign(rm, c->u, site); wk_prey_add(site); }
                // ITS LOAD UNLOADED FIRST (the player 2026-12-06: "the currently selected citizen is stuck, occasionally
                // switching to its moving animation without actually moving"): a new gather goal has no storage (the
                // AI's assignment leaves it to the citizen's FindStorage state, which runs when it gets full while
                // gathering) - and a citizen already full of the resource it is sent to never gets there: the goal
                // sends it to its own tile (no storage, not gathering: EEUGGather vf2), it can take no more, the goal
                // ends where it stands. Seen on the player's save: 15 of 15 food beside its Capitol, sent to a bush
                // every 9 s and by the game's own idle search between, for minutes; its load set to 0 by hand, it went
                // to work at once. An idle one with a load of that resource is sent to unload first (the drop-off
                // order, as ITS LOAD FIRST): it goes back to the resource from there
                if (!drop && !c->res && load && lr == r && unit_drop_off(c->u)) g_wkd_full[idx]++;
                if (c->res) { w->have[c->res]--; w->moved++; moves++; } else { w->idle--; w->assigned++; }
                w->have[r]++;
                if (mk >= 0 && mine[mk].n < 255) mine[mk].n++;
                c->res = (uint8_t)r; c->site = site;
                done = 1;
            }
        }
    for (int i = 0; i < nc; i++) if (cit[i].off && !cit[i].res) mr_leave(idx, cit[i].u);   // no other work: home
    {   // THE FERRY SERVICE: by land
        typeof(&g_wkl[0]) L = &g_wkl[idx];
        int most[WK_LANDS] = { 0 };
        L->n = 0; L->t = now ? now : 1;
        for (int k = 0; k < nm; k++) {
            int fr = (int)g_wks.cap - mine[k].n;
            // IDLE ABROAD (the player 2026-11-18: his AI's island bare of food and wood, 232 citizens idle while the mines
            // across the water had 22 places free - "they should be agressivly shiped off to other territoes instead"):
            // while citizens stand idle after the look, every free place counts, not only those of a resource under its share
            if (fr <= 0 || (w->want[mine[k].res] <= w->have[mine[k].res] && w->idle <= 0)) continue;
            struct wk_land *l = wk_land_at(idx, area_id(unit_get_tile(mine[k].u), 2));
            if (!l || !l->land) continue;
            l->free += fr;
            if (fr > most[l - L->l]) { most[l - L->l] = fr; l->at = unit_get_tile(mine[k].u); }
        }
        int wood_on[WK_LANDS] = { 0 }, over[7];
        for (int r = 0; r < 7; r++) over[r] = w->have[r] - w->want[r];
        for (int i = 0; i < nc; i++) {
            // WOOD ACROSS: those beyond their resource's share are spare too, while it is short of wood cutters
            int extra = w->want[3] > w->have[3] && cit[i].res >= 2 && cit[i].res < 7 && cit[i].res != 3 && over[cit[i].res] > 0;
            if (cit[i].res != 0 && cit[i].res != 3 && !extra) continue;
            if (extra) over[cit[i].res]--;
            struct wk_land *l = wk_land_at(idx, area_id(unit_get_tile(cit[i].u), 2));
            if (!l || !l->land) continue;
            l->spare++;
            if (cit[i].res == 0 || extra) l->idle++; else wood_on[l - L->l]++;   // WOOD ACROSS: the extra ones as idle (the ferry fills the trees' places from those)
        }
        if ((w->idle > 0 || w->want[3] > w->have[3])) {   // TO THE TREES ACROSS (WOOD ACROSS: short of wood cutters too)
            typeof(&g_wkt[0]) T = &g_wkt[idx];
            if (!T->t || now < T->t || now - T->t >= WK_TREE_EVERY) {
                T->t = now ? now : 1; T->n = 0;
                for (int r = 0; r < s->n && T->n < 64; r++) {
                    if (g_ter.t[r].water || !wk_cost(s, (unsigned)r)) continue;
                    ee_unit *tree = wk_tree(pl, s, g_ter.t[r].c, 24, r, 0, -1);
                    if (!tree) continue;
                    T->e[T->n].land = area_id(unit_get_tile(tree), 2); T->e[T->n++].ter = r;
                }
            }
            int trees[WK_LANDS] = { 0 };
            for (int k = 0; k < T->n; k++) {
                int j = 0;
                while (j < L->n && L->l[j].land != T->e[k].land) j++;
                if (j < L->n && L->l[j].idle) continue;   // its own idle there: no wood for them
                struct wk_land *l = j < L->n ? &L->l[j] : wk_land_at(idx, T->e[k].land);
                if (!l || !l->land) continue;
                trees[l - L->l] += WK_TREE_PLACES;
                if (!l->at.x && !l->at.y) l->at = g_ter.t[T->e[k].ter].c;
            }
            for (int k = 0; k < nb; k++) {
                int fr = bush[k].cap - bush[k].n;
                if (fr <= 0) continue;
                struct wk_land *l = wk_land_at(idx, area_id(unit_get_tile(bush[k].u), 2));
                if (!l || !l->land || l->idle) continue;
                l->wood += fr;
                if (!l->at.x && !l->at.y) l->at = unit_get_tile(bush[k].u);
            }
            for (int k = 0; k < L->n; k++) { int tw = trees[k] - wood_on[k]; if (tw > 0) L->l[k].wood += tw; }
        }
    }
    if (g_log && (!w->log_t || now - w->log_t >= 60000)) {
        w->log_t = now ? now : 1;
        int worked = 0;
        for (int r = 0; r < s->n; r++) worked += !g_ter.t[r].water && s->t[r].bld >= 1 && s->t[r].state != TV_UNSAFE;
        log_locked("# work: P%u at %.1f min: %d citizens free for work (%d idle, %d more building or held), shares %s | at food %d wood %d stone %d gold %d iron %d | wanted %d %d %d %d %d | "
                   "%d mines and %d bushes in reach of %d worked territories (places stone %d gold %d iron %d) | so far %u sent to work, %u moved, %u given another territory, %u back from one not to be worked, no site for food %u wood %u stone %u gold %u iron %u | its load first: %u sent to unload before a move (%u moved once empty, %u still loaded after a minute), %u moves held for a load, %u lost, %u idle with a load of it unloaded first | a crowd on one animal: %d of the idle, so far %u next animals refused, %u hunters taken off | beyond a bush's places: %d of the idle\n",
                   idx, now / 60000.0, nc, w->idle, w->busy, w->by_need ? "by need" : "by the plain rule", w->have[2], w->have[3], w->have[4], w->have[5], w->have[6], w->want[2], w->want[3], w->want[4], w->want[5], w->want[6],
                   nm, nb, worked, w->places[4], w->places[5], w->places[6], w->assigned, w->moved, w->xfers, w->retreats, w->none[2], w->none[3], w->none[4], w->none[5], w->none[6], g_wkd_sent[idx], g_wkd_moved[idx], g_wkd_lapsed[idx], w->delivering, w->load_lost, g_wkd_full[idx], w->crowd, g_wkh_crowd[0], g_wkh_crowd[1], w->crowd_bush);
        static uint32_t wild_t;
        if (g_autotest && (!wild_t || now < wild_t || now - wild_t >= 60000)) {   // HERDS KEPT's measure: the map's living food animals once a minute
            wild_t = now ? now : 1;
            int alive = 0, young = 0, inh = 0, carc = 0;
            for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
                if (unit_type_get_family(it.td) != KIND_ANIMAL || unit_get_resource(it.u) != 2) continue;
                if (!unit_alive(it.u)) { carc += unit_get_amount(it.u) > 0; continue; }
                alive++; young += unit_get_scale(it.u) < 1.0f; inh += unit_get_herd(it.u) != NULL;
            }
            log_locked("# wild: at %.1f min: %d food animals alive (%d young, %d in a herd), %d carcasses with food | herd_keep %d: left out %u times for their herd, %u as young; %u hunters given another site on their own next animal (an animal %u, a bush %u, a tree %u), %u next animals refused at the game's choice\n",
                       now / 60000.0, alive, young, inh, carc, g_herd_keep, g_wkh_kept, g_wkh_young, g_wkh_stopped, g_wkh_to[0], g_wkh_to[1], g_wkh_to[2], g_wkh_source);
        }
    }
}
// ... the territory with the most free work places at its last look and how many (0: none; not while it does not run)
internal int work_free_places(unsigned idx, int *ter) {
    uint32_t now = game_time(), t = g_wkfree[pslot(idx)].t;
    *ter = g_wkfree[pslot(idx)].ter;
    return t && now >= t && now - t <= 4 * WK_EVERY && *ter >= 0 ? g_wkfree[pslot(idx)].n : 0;
}
// the citizens it found without work at its last look, -1 while it does not run (the game's computer player on)
internal int work_idle(unsigned idx) {
    struct wk_st *w = &g_wk[pslot(idx)];
    uint32_t now = game_time();
    return w->t && now >= w->t && now - w->t <= 4 * WK_EVERY ? w->idle : -1;
}
// the drop-offs by serial, the trees' and the lands' tables too: work_tick's time-went-back reset never fires once g_wk
// is cleared, so a load found the last game's serials (another object behind one) and territory numbers of another map
internal void work_new_game(void) {
    memset(g_wk, 0, sizeof g_wk); memset(g_wn, 0, sizeof g_wn); memset(g_wkeven, 0, sizeof g_wkeven); for (int i = 0; i < PLAYER_SLOTS; i++) { list_free(g_wkd[i].d); g_wkd[i].n = 0; g_wkd[i].t = 0; } memset(g_wkfree, 0, sizeof g_wkfree);
    memset(g_wkdrop, 0, sizeof g_wkdrop); memset(g_wkd_sent, 0, sizeof g_wkd_sent); memset(g_wkd_moved, 0, sizeof g_wkd_moved);
    memset(g_wkd_lapsed, 0, sizeof g_wkd_lapsed); memset(g_wkd_full, 0, sizeof g_wkd_full); memset(g_wkt, 0, sizeof g_wkt); memset(g_wkl, 0, sizeof g_wkl);
}
// what one more citizen brings a minute: on food or on wood, the less (0: not known yet)
internal float wk_brings(unsigned idx) {
    struct wk_need *q = &g_wn[pslot(idx)];
    return q->n < 3 ? 0 : q->per_cit[2] < q->per_cit[3] ? q->per_cit[2] : q->per_cit[3];
}
// THE POOL for bunker.c's shelf: the citizens beyond what its resources need - sp[2], sp[3] those of them on food and
// on wood (the ones a fortress may take), the return their sum; under 0: that many citizens short of the need (the
// stashed are wanted back). 0 while the shares do not go by need yet or work.c has not looked for 30 s.
internal int wk_pool(unsigned idx, int sp[7]) {
    struct wk_st *w = &g_wk[pslot(idx)];
    uint32_t now = game_time();
    for (int r = 0; r < 7; r++) sp[r] = 0;
    if (!w->by_need || !w->t || now < w->t || now - w->t > 30000) return 0;
    int need = 0;
    for (int r = 2; r < 7; r++) need += w->need_c[r];
    int tot = w->n - need;
    if (tot <= 0) return tot;
    for (int r = 2; r < 4; r++) { int v = w->have[r] - w->need_c[r]; sp[r] = v < 0 ? 0 : v > tot ? tot : v; }
    if (sp[2] + sp[3] > tot) sp[3] = tot - sp[2];
    return sp[2] + sp[3];
}
