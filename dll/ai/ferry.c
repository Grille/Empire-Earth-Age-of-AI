// THE FERRY SERVICE ([ai_base] ferry_service (gone 2026-11-28: always on); the player 2026-11-17, on citizens and soldiers kept from the other lands:
// "citezen balacning acroos territories dosnt work across water yet right? / or general reinforcment" - and yes to one
// service both use). The force's shares (stations.c) and the citizens' work (work.c) walk the land: sn_give over the
// territory graph without its seas, a citizen to sites on its own land only. So a territory across the water kept short
// of its share however many soldiers stood spare at home, and free gold across the water stayed free however many cut
// wood at home; only the outposts' ferry (expand.c, a fixed number of trips) and the landings crossed.
// AS ON LAND (the player 2026-11-18: "remove the limiters, the reinforcment/balancing should work like on land, and if an
// ferry is bussy, aditonal should be build"): every FY_LOOK, by land (any two lands of its - islands, a continent and
// an island, a custom map's mix alike), soldiers from a land over its territories' shares to one short of them, and
// citizens - idle ones first, then wood cutters - from a land with any to spare to one with free places at the mines
// of resources it wants more citizens on and a drop site of its there: as many trips at once as it has transports
// for (FY_TRIPS), each one transport, however few go along. Those aboard or on their way to the shore count for
// the land they go to (the stations and work.c leave a passenger alone - expand_has - so they count for neither
// land otherwise: with one trip at a time and no such count 148 soldiers went to and fro between two lands that each
// stood within 3 of their share, Small Islands seed 4). TURNS: the kind that did not start the last trip goes first -
// one trip at a time and soldiers always first, the player's game of 2026-11-18 ran 30 trips in a row for a
// territory with enemy soldiers that kept 0 of its share of 363 (254 soldiers and 12 citizens put off) while 254
// citizens stood idle at home and the other lands had 12-18 free places at their mines each.
// A trip: the nearest free transport on a sea both lands touch (no landing's, no outpost ferry's, no rescue's, no
// other trip's; empty) goes to the shore nearest the passengers' middle, they walk there meanwhile, board, and are put
// off at the shore nearest where they are wanted; there they are the others' again - the stations count a soldier
// where it stands, work.c gives a citizen the territory it stands in. MORE TRANSPORTS: a trip that finds no free one
// has one ordered (the expansion's way of paying - the priority list's row holds its price meanwhile,
// expand_transport_hold), as many as trips found none beyond those ordered within FY_ORDER.
// MEASURED 2026-11-18 (Small Islands large, 4 AIs, from epoch 5, 60 min, 20 seeds, every AI the same DLL; one trip at a
// time with its limits -> as on land, per AI): trips 3.2 -> 10.8, transports trained 1.0 -> 4.2, citizens put off 9.4 ->
// 23.3 (se 2.5), citizens on other islands 10.6 -> 16.0 (2.1), miners there 6.6 -> 9.2 (1.4), soldiers put off 4.2 ->
// 7.0, soldiers at the end +2.2 (3.2); trips back the way one came within 10 minutes 1.7 (2.5 before GIVING's band on
// the short side): a land under attack is short by any, as on land.
// "# ferry:" lines; each minute what the lands want and offer.
#define FY_LOOK 5000
#define FY_SHORE 60       // shores searched within this many tiles (a trip's pick-up and drop: THE SHORE ANYWHERE)
#define FY_BOARD 240000   // no one aboard this long: given up
#define FY_LOAD 90000     // some aboard this long: off with those
#define FY_SEA 360000     // not unloaded this long: put off where it is
#define FY_UNDERWAY 30000  // STILL UNDER WAY: made way within this long
#define FY_UNDERWAY_D 6   // ... by this many tiles
#define FY_UNDERWAY_MAX 1200000
#define FY_APPROACH 120000   // the transport not at the pick-up this long: the load given where it is
#define FY_BOARD_AFTER (FY_BOARD - FY_APPROACH)
// THE TIME BY THE WAY ([ai_base] ferry_time_by_way (gone 2026-11-27: always on)): the limits above are a small map's (measured on Small Islands) -
// on the player's huge map a transport makes 0.75 tiles a second, P3's main trip (land 2 to land 240, 270 tiles through
// the point off the line) takes 7-8 minutes: in 5 test games 110 of them, none landed - given up in 4 minutes with the
// transport still 180 tiles off, or put off at sea after 6. With it the time to the pick-up and the time across are
// the way's (straight, through the point off the line when there is one) times FY_WAY_DETOUR at the transport's
// speed, plus FY_WAY_SLACK; the limits above at the least.
#define FY_WAY_DETOUR 1.5f
#define FY_WAY_SLACK 60000
#define FY_ORDER 90000    // a transport ordered counts as coming this long
#define FY_FRESH 15000    // the lands' tables older than this: no trip
#define FY_GATHER 180000  // GATHERED FIRST: a push waits this long at most for transports enough
#define FY_MEET 75000     // TOGETHER: at the meeting point this long at most for the push's other transports
#define FY_MEET_SAIL 150000   // ... a transport at sea this long counts as there (one that stopped short of the point waited till it was sunk)
#define FY_TOGETHER 90000 // BOARD TOGETHER: a push's loaded transport waits this long at most for the wave's others
// ORDERS BY PRIORITY (claims.c; the player 2026-11-19, the transports after the ships, citizens and soldiers): a trip's
// transport and passengers are its at CLP_CARRY from its start to its end, renewed each act. Out of a storm or a danger
// zone (CLP_SURVIVE) comes first - its orders wait meanwhile: the trip gave the unload again each act and sailed back
// into the storm the storm's escape took it out of, 47 and 43 times over each other in 4 test games, to and fro -;
// a passenger another took (healing, under cover, the militia) is let go - the load order every 20 s called it back
// from the Hospital or a lost fight -; counter-fire, the stations, the citizens' safety leave those walking to the
// shore and boarding alone. Off with v_claims without 8. MEASURED 2026-11-19 (head-to-head, Small Islands large, 4 AIs
// from epoch 5, 60 min, seeds 1-12 mirrored, 24 games; B every other claim, v_claims=7): B - A soldiers -1.2 (se 5.7),
// kills -1.6 (11.7), losses +3.4 (9.6), razed -0.8 (0.7); held per AI at the end: islands 1.25 against 1.21, citizens
// off the home island 21.0 against 18.4, miners there 8.1 against 6.0, buildings 9.7 against 8.0 (fewer ferried, 47
// against 54, more of them stayed). On.
#define FY_CLAIM_T 20000
internal int fy_take(unsigned idx, ee_unit *u) { return !(PV(idx, g_v_cl, g_cl_on) & 8) || cl_take(u, CLP_CARRY, CLW_FERRY, FY_CLAIM_T); }
internal int fy_may(unsigned idx, ee_unit *u) { return !(PV(idx, g_v_cl, g_cl_on) & 8) || cl_may(u, CLP_CARRY, CLW_FERRY); }
internal PRINTF_LIKE(3, 4) void fy_say(unsigned idx, uint32_t now, const char *fmt, ...) {
    if (!g_log) return;
    char buf[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    log_locked("# ferry: P%u at %.1f min: %s\n", idx, now / 60000.0, buf);
}
internal void fy_end(ee_player *pl, unsigned idx, struct fy_trip *t, uint32_t now, const char *why) {
    if (t->phase >= 2 && ex_alive(&t->ship, pl) && ex_cargo(t->ship.u) > 0) {   // someone aboard: off at the nearest land with room
        ivec2 at = unit_get_tile(t->ship.u), d;
        if (ex_shore(t->to, t->ocean, at, 40, &d, NULL) || ex_shore(t->from, t->ocean, at, 40, &d, NULL))
            unit_goal(t->ship.u, ld_unload(t->ship.u, d), 0, 0x1F40);
    }
    if (why) fy_say(idx, now, "trip %u (risk %.2f): %s", t->no, (double)t->risk, why);
    if (ex_alive(&t->ship, pl)) cl_end(t->ship.u, CLW_FERRY);   // ORDERS BY PRIORITY: the others' again
    for (int k = 0; k < t->npass; k++) if (ex_alive(&t->pass[k], pl)) cl_end(t->pass[k].u, CLW_FERRY);
    t->phase = 0; t->npass = 0; t->ship.u = NULL;
}
// a free transport: its own, a ship, on the map, empty, nobody else's (expand_ship: no trip's either)
internal int fy_free_ship(ee_player *pl, ee_unit *u, ee_unit_type *td) {
    return unit_get_owner(u) == pl && unit_alive(u) && unit_on_map(u) && is_transport(unit_type_get_id(td)) &&
           ex_cargo(u) <= 0 && !landing_has_unit(pl, u) && !expand_ship(u);
}
#define FY_APP_N 6   // THE WAY TO THE PICK-UP: the nearest free transports rated for a trip
internal int fy_repairing(const struct fy_st *f, ee_unit *u);   // REPAIRS AFTER THE TRIP (below)
// a free transport's type (DOCKS UNDER THE GUNS: what hits it - the threats are by the type's class), NULL: none free
internal ee_unit_type *fy_free_type(ee_player *pl) {
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) if (fy_free_ship(pl, it.u, it.td)) return it.td;
    return NULL;
}
// THE TRANSPORTS LOST (the player 2026-12-09: "Yes, look at the transport losses" - Small Islands large, 90 minutes: 3 to
// 19 an AI, most 10 - 13): each one of its own sunk, by what it was doing - a trip to the pick-up, boarding, crossing,
// at the drop (within FY_AT_DROP tiles of its unload's water), a landing's, an outpost ferry's, under repair, free (parked
// or not) - and what sank it: a warship, a submarine, an aircraft, a tower or other building, a land unit, unknown; the
// passengers lost with it. The ferry's log line every minute.
enum { FYD_PICK, FYD_BOARD, FYD_CROSS, FYD_DROP, FYD_LANDING, FYD_OUTPOST, FYD_REPAIR, FYD_FREE, FYD_N };
enum { FYK_SHIP, FYK_SUB, FYK_AIR, FYK_BUILDING, FYK_LAND, FYK_NONE, FYK_N };
#define FY_AT_DROP 8
internal unsigned g_fylost[PLAYER_SLOTS][FYD_N][FYK_N], g_fylost_pass[PLAYER_SLOTS];
internal void fy_repair_end(struct fy_st *f, ee_unit *u);
internal int sn_ferry_pick(ee_player *pl, int pool, unsigned land, ivec2 toward, ee_unit **out, int max);    // stations.c
internal int wk_ferry_pick(ee_player *pl, unsigned land, ivec2 toward, ee_unit **out, int max);    // work.c
// a trip of kind (1 soldiers, 2 citizens) of n from land a to land b, wanted at dest, as trip t: 1 when it set out, 0
// nobody to take, -1 no free transport on a sea between the two, -2 not now for the risk (THE CROSSING)
// THE CROSSING (crossing.c): the risk a trip of kind may take now - an important one (imp) arriving before it is sunk,
// any other coming through, more the longer none of its kind went for the risk
// A push at the Wonder whose countdown runs (stations.c): what stands on the way fires at one transport at a time - of a
// wave of n it sinks about as many as one alone is rated, the others arrive: FY_WAVE_LOST of them may go, more as the
// time runs out (sn_rush), at the end it sails over anything
#define FY_WAVE_LOST 0.5f
internal float sn_rush(unsigned idx, int k);
internal float fy_tolerance(unsigned idx, const struct fy_st *f, int kind, int imp, int push, uint32_t now) {
    float bar = kind == 3 ? sn_rush(idx, push) : 1.0f;
    if (bar < 1) {
        float tol = (float)g_sn[pslot(idx)].push[push].ships * FY_WAVE_LOST;
        return bar <= 0 ? 1.0e9f : (tol > CX_GO_HIGH ? tol : CX_GO_HIGH) / bar;
    }
    if (imp) return kind == 5 ? 1.0e9f : CX_GO_HIGH;   // PROPHETS TO A WONDER: over anything
    float tol = CX_GO_LOW;
    if (f->risky_t[kind] && now >= f->risky_t[kind]) tol += (float)(now - f->risky_t[kind]) / 60000.0f * CX_GO_STEP;
    return tol < CX_GO_WAIT ? tol : CX_GO_WAIT;
}
internal int sn_push_pick(ee_player *pl, int k, ivec2 toward, ee_unit **out, int max);   // stations.c ACROSS
internal void squadrons_support(unsigned idx, int k, ivec2 at, int oc, uint32_t now);   // squadrons.c THE SQUADRON AHEAD
internal int squadrons_support_state(unsigned idx, int k);
#define FY_BH_TRIP 2   // THE BRIDGEHEAD (stations.c): a push's citizens a transport of its first wave takes at most
internal int fy_is_cit(const struct ex_unit *e) {   // a passenger that is a citizen (a push's bridgehead)
    ee_unit_type *td = unit_same(e->u, e->id) ? unit_get_type_data(e->u) : NULL;
    return td && is_citizen_type(unit_type_get_id(td));
}
internal int fy_trip_cits(const struct fy_trip *t) {
    int n = 0;
    for (int k = 0; k < t->npass; k++) n += fy_is_cit(&t->pass[k]);
    return n;
}
internal int fy_push_cits(unsigned idx, int k) {   // push k's citizens with a trip
    int n = 0;
    for (int i = 0; i < FY_TRIPS; i++) { const struct fy_trip *t = &g_fy[pslot(idx)].t[i]; if (t->phase && t->kind == 3 && t->push == k) n += fy_trip_cits(t); }
    return n;
}
// PROPHETS ACROSS ([ai_base] prophets_across (gone 2026-11-27: always on); the player 2026-11-19: "prophet strike groups dont cross water yet right?"
// - a strike at a building across the water walked to the shore and stood there 5 minutes, 2879 strikes for 68 casts in
// six games on Small Islands): a prophet whose way - a strike, home, behind the force - lies on other land asks the
// ferry each look (holy.c hl_go; trip kind 5): one transport for it and its escort (stations.c AN ESCORT: the soldiers
// given it on its land, as many as fit), a crossing that is no important one (it waits for a safe sea), put off at the
// shore nearest where it goes. holy.c leaves it to the ferry meanwhile (fy_carries) and keeps its strike.
#define FY_HX 4
internal struct { ee_unit *u; int id; unsigned from, to; ivec2 at; uint32_t t; } g_fy_hx[PLAYER_SLOTS][FY_HX];
internal void fy_holy_ask(unsigned idx, ee_unit *u, unsigned from, unsigned to, ivec2 at, uint32_t now) {
    int id = unit_get_serial(u), k = 0, f = -1;
    while (k < FY_HX && !(g_fy_hx[pslot(idx)][k].u == u && g_fy_hx[pslot(idx)][k].id == id)) { if (f < 0 && (!g_fy_hx[pslot(idx)][k].t || now - g_fy_hx[pslot(idx)][k].t > 15000)) f = k; k++; }
    if (k == FY_HX) k = f;
    if (k < 0) return;
    g_fy_hx[pslot(idx)][k].u = u; g_fy_hx[pslot(idx)][k].id = id; g_fy_hx[pslot(idx)][k].from = from; g_fy_hx[pslot(idx)][k].to = to;
    g_fy_hx[pslot(idx)][k].at = at; g_fy_hx[pslot(idx)][k].t = now ? now : 1;
}
internal int fy_carries_id(unsigned idx, int id) {   // a trip of the ferry has the unit of this serial (to the pick-up, aboard)
    for (int i = 0; i < FY_TRIPS; i++) {
        const struct fy_trip *t = &g_fy[pslot(idx)].t[i];
        for (int k = 0; t->phase && k < t->npass; k++) if (t->pass[k].id == id) return 1;
    }
    return 0;
}
internal const char *fy_kind_name(int kind) { return kind == 5 ? "prophets" : kind == 4 ? "scouts" : kind != 2 ? "soldiers" : "citizens"; }
internal const char *fy_pool_name(int kind, int push) { return kind == 1 && push == SNP_SIEGE ? "siege" : kind == 1 && push == SNP_AA ? "anti-air" : fy_kind_name(kind); }   // EVERY POOL BY THE FERRY
struct fy_want { unsigned a, b; ivec2 from, to; };   // THRIFT: a trip that found no free transport - its lands and points
internal struct fy_want g_fy_miss;   // fy_start's last
// THE SHORE ANYWHERE (the player 2026-11-20, of "none free on a sea both its lands touch": "that sounds like a really bad
// and often impossible check, shouldnt it only be the depature land?"): a trip's pick-up was the departure land's shore
// within FY_SHORE of its passengers, its drop the destination's within FY_SHORE of where they were wanted - on his large
// map (400 tiles) passengers inland or an inland goal found none ("looks with none between the lands" 5063 in 187
// minutes) though a transport could go. Both lands must touch the water the transport is on (a ship sails no other);
// where they do, the shore is the nearest however far. Which lands touch which water: once per map (g_fy_touch).
#define FY_TOUCH_L 512
#define FY_TOUCH_O 64     // water seas; the space seas (forces.c SPACE AS A SEA: SEA_SPACE + their id) in as many slots after them
// box: each land's extent (x0, y0, x1, y1) - fy_shore searches no farther than its farthest corner
internal struct { ee_map *map; int size; uint8_t t[FY_TOUCH_L][2 * FY_TOUCH_O / 8]; int16_t box[FY_TOUCH_L][4]; } g_fy_touch;
internal unsigned fy_sea_slot(unsigned oc) { return oc < FY_TOUCH_O ? oc : oc >= SEA_SPACE && oc - SEA_SPACE < FY_TOUCH_O ? FY_TOUCH_O + (oc - SEA_SPACE) : 2 * FY_TOUCH_O; }
internal int fy_touches(unsigned land, unsigned oc) {
    ee_map *map = game_map();
    unsigned os = fy_sea_slot(oc);
    if (!map || land >= FY_TOUCH_L || os >= 2 * FY_TOUCH_O) return 1;   // beyond the table: searched as before
    int size = (int)map_get_size(map);
    if (g_fy_touch.map != map || g_fy_touch.size != size) {
        memset(&g_fy_touch, 0, sizeof g_fy_touch);
        g_fy_touch.map = map; g_fy_touch.size = size;
        static const int nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++) {
                unsigned l = area_id(iv2(x, y), 2);
                if (!l || l >= FY_TOUCH_L) continue;
                int16_t *b = g_fy_touch.box[l];
                if (!b[2]) { b[0] = (int16_t)x; b[1] = (int16_t)y; b[2] = (int16_t)(x + 1); b[3] = (int16_t)(y + 1); }   // x1, y1 one past: 0 is none yet
                else { if (x < b[0]) b[0] = (int16_t)x; if (x + 1 > b[2]) b[2] = (int16_t)(x + 1); b[3] = (int16_t)(y + 1); }
                for (int k = 0; k < 4; k++) {
                    unsigned o = fy_sea_slot(area_id(iv2(x + nb[k][0], y + nb[k][1]), 1));
                    if (o && o < 2 * FY_TOUCH_O) g_fy_touch.t[l][o / 8] |= (uint8_t)(1u << (o % 8));
                }
            }
    }
    return g_fy_touch.t[land][os / 8] >> (os % 8) & 1;
}
// a new game or a load: the table is built again - the new map often takes the old one's address and size, and its
// lands' and seas' ids are its own (the last game's bits under them: no trip between lands that touch the same sea)
internal void fy_way_new_game(void);   // THE SEA FIRST (below)
internal void ferry_new_game(void) { memset(&g_fy_touch, 0, sizeof g_fy_touch); memset(g_fylost, 0, sizeof g_fylost); memset(g_fylost_pass, 0, sizeof g_fylost_pass); fy_way_new_game(); }
// the shore's search no farther than the land's farthest corner from p (the same tile found: none of it lies beyond -
// the whole map's radius walked 640k tiles on a 400 map wherever the land's coast on that sea had no free tile); and
// a land and sea with none is not searched again in the same look (fy_look clears g_fy_nosh: units don't move within
// it, and the search covers the whole land wherever p is)
internal struct { unsigned land; int oc; } g_fy_nosh[32];
internal int g_fy_nnosh;
internal int fy_shore(unsigned land, int oc, ivec2 p, ivec2 *o, ivec2 *w) {
    if (oc <= 0 || !fy_touches(land, (unsigned)oc)) return 0;
    ee_map *map = game_map();
    int far_ = map ? (int)map_get_size(map) : FY_SHORE;
    if (far_ < FY_SHORE) far_ = FY_SHORE;
    if (!map || land >= FY_TOUCH_L || fy_sea_slot((unsigned)oc) >= 2 * FY_TOUCH_O) return ex_shore(land, oc, p, far_, o, w);   // beyond the table: searched as before
    const int16_t *b = g_fy_touch.box[land];
    int r = 0, d[4] = { abs(p.x - b[0]), abs(p.x - (b[2] - 1)), abs(p.y - b[1]), abs(p.y - (b[3] - 1)) };
    for (int k = 0; k < 4; k++) if (d[k] > r) r = d[k];
    for (int k = 0; k < g_fy_nnosh; k++) if (g_fy_nosh[k].land == land && g_fy_nosh[k].oc == oc) return 0;
    if (ex_shore(land, oc, p, r < far_ ? r : far_, o, w)) return 1;
    if (r <= far_ && g_fy_nnosh < 32) { g_fy_nosh[g_fy_nnosh].land = land; g_fy_nosh[g_fy_nnosh++].oc = oc; }   // LIMIT: a look's cache: past it asked again
    return 0;
}
// A PICK-UP BOTH REACH ([ai_base] ferry_reach (gone 2026-11-27: always on); the player 2026-11-22: "the soldiers and ferries should try to find a
// spot both can reach"): the pick-up was the shore tile of the land nearest the passengers' middle - a land is the
// game's area, and a forest or a mountain splits it into parts nobody walks between. On his save P2's town stood north
// of a band of forest across its island, its soldiers' trips picked up on the south shore: 45% of all trips given up
// with nobody aboard, the soldiers wedged in the trees. With it the pick-up is a shore tile in a walking area of the
// reach map (game/reachmap.c, a citizen's way: trees, buildings, walls, cliffs; gates open to the player) that holds
// passengers, on the trip's sea (the transport's water beside it); the area with the most passengers first, the
// others after when it has no such shore. Passengers in another area stay home: a trip of their own from their area
// later. No area of theirs on the sea: no trip (the plain pick-up failed there too).
#define FY_REACH_AREAS 4
internal struct { int reg, oc; } g_fy_noreg[32];   // walking areas and seas none was found for: this look's (fy_look clears it)
internal int g_fy_nnoreg;
// the shore tile of walking area reg (of player idx) on land `land` nearest p with its sea oc beside it, 3x3 free;
// searched no farther than fy_shore does
internal int fy_reach_shore(unsigned idx, unsigned land, int oc, int reg, ivec2 p, ivec2 *o, ivec2 *w) {
    if (oc <= 0 || reg < 0 || !fy_touches(land, (unsigned)oc)) return 0;
    for (int k = 0; k < g_fy_nnoreg; k++) if (g_fy_noreg[k].reg == reg && g_fy_noreg[k].oc == oc) return 0;
    ee_map *map = game_map();
    int far_ = map ? (int)map_get_size(map) : FY_SHORE, r = far_;
    if (far_ < FY_SHORE) far_ = r = FY_SHORE;
    if (map && land < FY_TOUCH_L) {
        const int16_t *b = g_fy_touch.box[land];
        int d[4] = { abs(p.x - b[0]), abs(p.x - (b[2] - 1)), abs(p.y - b[1]), abs(p.y - (b[3] - 1)) };
        r = 0;
        for (int k = 0; k < 4; k++) if (d[k] > r) r = d[k];
        if (r > far_) r = far_;
    }
    for (int dd = 0; dd <= r; dd++)
        for (int dx = -dd; dx <= dd; dx++)
            for (int dy = -dd; dy <= dd; dy += (abs(dx) == dd || !dd ? 1 : 2 * dd)) {
                ivec2 q = iv2(p.x + dx, p.y + dy), a;
                if (area_id(q, 2) != land || area_id(q, 1)) continue;
                if ((int)ocean_near(q, 2, &a) != oc || !ld_tile_free(q) || rm_region_of((int)idx, q.x, q.y) != reg) continue;
                *o = q;
                if (w) *w = a;
                return 1;
            }
    if (g_fy_nnoreg < 32) { g_fy_noreg[g_fy_nnoreg].reg = reg; g_fy_noreg[g_fy_nnoreg++].oc = oc; }   // LIMIT: a look's cache: past it asked again
    return 0;
}
// the walking areas of the passengers (most passengers first; their middles), into reg / at; how many
internal int fy_reach_areas(unsigned idx, ee_unit **pass, int np, int *preg, int *reg, ivec2 *at) {
    int cnt[FY_REACH_AREAS] = { 0 }, n = 0;
    long sx[FY_REACH_AREAS] = { 0 }, sy[FY_REACH_AREAS] = { 0 };
    for (int k = 0; k < np; k++) {
        int x = unit_get_x(pass[k]), y = unit_get_y(pass[k]), r = rm_node_region_of((int)idx, rm_node_near(x, y)), j = 0;
        preg[k] = r;
        if (r < 0) continue;
        while (j < n && reg[j] != r) j++;
        if (j == n) { if (n == FY_REACH_AREAS) continue; reg[n++] = r; }
        cnt[j]++; sx[j] += x; sy[j] += y;
    }
    for (int i = 0; i < n; i++) at[i] = iv2((int)(sx[i] / cnt[i]), (int)(sy[i] / cnt[i]));
    for (int i = 1; i < n; i++)   // most first (stable: the first met first at a tie)
        for (int j = i; j > 0 && cnt[j] > cnt[j - 1]; j--) {
            int c = cnt[j]; cnt[j] = cnt[j - 1]; cnt[j - 1] = c;
            c = reg[j]; reg[j] = reg[j - 1]; reg[j - 1] = c;
            ivec2 v = at[j]; at[j] = at[j - 1]; at[j - 1] = v;
        }
    return n;
}
// SCOUTS ACROSS: the scout that asked still alive and its own (a dead one's object can be another unit by now, its
// serial another), and not aboard already
// THE TIME BY THE WAY: ms for a way of d tiles by transport u (FY_WAY_DETOUR at its speed, FY_WAY_SLACK), at least lo
internal uint32_t fy_way_ms(ee_unit *u, float d, uint32_t lo) {
    float v = unit_speed(u);
    if (v < 0.2f) v = 0.2f;
    float ms = d * FY_WAY_DETOUR / v * 1000.0f + (float)FY_WAY_SLACK;
    return ms > (float)lo ? (ms < 3600000.0f ? (uint32_t)ms : 3600000u) : lo;
}
// STILL UNDER WAY (2026-12-16): that time is the straight line's and half again - round a continent the way is four
// times the line (the player's P4: from its east coast to the land 120 tiles west 450 tiles of sea, 8 minutes), and the
// transport was turned for the nearest beach in sight of the shore, trip after trip. A transport that made FY_UNDERWAY_D
// tiles in the last FY_UNDERWAY is on its way: its time goes on, FY_UNDERWAY_MAX in all. The time `ms` as it is from now on
internal uint32_t fy_under_way(struct fy_trip *t, uint32_t ms, uint32_t now) {
    if (!t->way_t || now < t->way_t || t->way_t < t->since || ivec2_dist2(t->at, t->way_at) >= FY_UNDERWAY_D * FY_UNDERWAY_D) { t->way_at = t->at; t->way_t = now ? now : 1; }
    uint32_t gone = now - t->since;
    return gone >= ms && now - t->way_t < FY_UNDERWAY && gone < FY_UNDERWAY_MAX ? gone + 1000 : ms;
}
// THE SEA FIRST ([ai_base] sea_first (gone 2026-11-27: always on); the player 2026-11-22, of P3's soldiers wanted on land 240 across a sea the
// enemy's warships and aircraft held - 12 trips a game went to the pick-up, were held there by the crossing's risk (10
// to 200) and gave up when the boarding's time ran out: "do 1" (win the sea first), "we alredy have the excort, that was
// suposed to help in this case"). A crossing held for the risk - at its start or waiting at the pick-up - notes its way
// (FY_WAYS by AI: the sea, its two ends and its point off the line, the worst threat's place, how many wait); for
// FY_WAY_T after the last hold the squadrons (squadrons.c sq_sea_value) count the water within FY_WAY_R of it as worth
// holding - FY_WAY_V and FY_WAY_PASS a passenger waiting, twice within FY_WAY_TOP of the worst threat -, so a main
// squadron takes it as its zone and its rules decide: it fights there when clearly the stronger, else holds and calls
// help, and shells the guns on that coast. A trip held at the pick-up waits there for the way (FY_HOLD_MAX at most,
// the boarding's clock stopped meanwhile) and sails as soon as a rating lets it.
// MEASURED 2026-11-22 (his save, minute 204-230, 10 games each, every AI alike; none / transport_escort / sea_first /
// both): P3 - the weaker fleet, at war at sea with P2 - sank 25.7 / 26.8 / 34.3 / 40.9 of P2's warships and lost 54.6 /
// 54.6 / 56.9 / 59.9 (sunk - lost -28.9 / -27.8 / -22.6 / -19.0, se 5-7; its fleet's ratio at the end 0.6 / 0.6 / 0.8
// / 0.8); its soldiers put off 96 / 178 / 126 / 107 (se 18-31), trips given up 16.8 / 14.9 / 15.3 / 14.5; kills 304 /
// 347 / 388 / 372, losses 507 / 520 / 562 / 534. Of its trips that waited at the pick-up about half sailed after it.
// The sea won better with it, the soldiers across with the escort alone: both on since 2026-11-22, the player's call.
#define FY_WAYS 8
#define FY_WAY_T 180000
#define FY_WAY_NEAR 24      // the same way: both ends within this many tiles of the noted ones
#define FY_WAY_R 16
#define FY_WAY_V 50.0f
#define FY_WAY_PASS 3.0f
#define FY_WAY_TOP 40       // twice within this many tiles of the worst threat (squadrons.c SQ_REACH, a zone's reach)
#define FY_HOLD_MAX 480000
internal struct fy_way { int oc, has_via, held; ivec2 a, via, b, top; uint32_t t, held_t; float risk; } g_fy_way[PLAYER_SLOTS][FY_WAYS];
internal unsigned g_fy_way_notes[PLAYER_SLOTS], g_fy_way_waits[PLAYER_SLOTS], g_fy_way_sailed[PLAYER_SLOTS], g_fy_way_out[PLAYER_SLOTS];   // the log's: ways noted, trips that waited at the pick-up, sailed after it, gave up after FY_HOLD_MAX
internal void fy_way_new_game(void) {
    memset(g_fy_way, 0, sizeof g_fy_way); memset(g_fy_way_notes, 0, sizeof g_fy_way_notes); memset(g_fy_way_waits, 0, sizeof g_fy_way_waits);
    memset(g_fy_way_sailed, 0, sizeof g_fy_way_sailed); memset(g_fy_way_out, 0, sizeof g_fy_way_out);
}
internal void fy_way_note(unsigned idx, int oc, ivec2 a, ivec2 b, int has_via, ivec2 via, float risk, int pass, uint32_t now) {
    if (oc <= 0) return;
    struct fy_way *W = g_fy_way[pslot(idx)], *w = NULL;
    for (int k = 0; k < FY_WAYS && !w; k++)
        if (W[k].t && W[k].oc == oc && ivec2_dist2(W[k].a, a) <= FY_WAY_NEAR * FY_WAY_NEAR && ivec2_dist2(W[k].b, b) <= FY_WAY_NEAR * FY_WAY_NEAR) w = &W[k];
    if (!w) {   // a new one: a free place (or one past its time), else the stalest
        w = &W[0];
        for (int k = 0; k < FY_WAYS; k++) {
            if (!W[k].t || now < W[k].t || now - W[k].t >= FY_WAY_T) { w = &W[k]; break; }
            if (W[k].t < w->t) w = &W[k];
        }
        memset(w, 0, sizeof *w);
        g_fy_way_notes[pslot(idx)]++;
    }
    const struct cx_st *c = &g_cx_st[pslot(idx)];
    w->oc = oc; w->a = a; w->b = b; w->has_via = has_via; w->via = via; w->risk = risk;
    if (g_cx_top >= 0 && g_cx_top < c->n) w->top = c->th[g_cx_top].p;   // the last rating's worst (crossing_rate leaves it)
    if (!w->held_t || now < w->held_t || now - w->held_t >= 10000) { w->held = pass; w->held_t = now ? now : 1; }   // how many wait: the most noted within 10 s
    else if (pass > w->held) w->held = pass;
    w->t = now ? now : 1;
}
// what the water at p on sea oc is worth to AI idx's squadrons for the ways it holds (squadrons.c sq_sea_value)
internal float ferry_way_value(unsigned idx, int oc, ivec2 p, uint32_t now) {
    float v = 0;
    for (int k = 0; k < FY_WAYS; k++) {
        const struct fy_way *w = &g_fy_way[pslot(idx)][k];
        if (!w->t || now < w->t || now - w->t >= FY_WAY_T || w->oc != oc) continue;
        float d = w->has_via ? fminf(sqrtf(ivec2_seg_dist2(p, w->a, w->via)), sqrtf(ivec2_seg_dist2(p, w->via, w->b))) : sqrtf(ivec2_seg_dist2(p, w->a, w->b));
        if (d > FY_WAY_R) continue;
        float x = FY_WAY_V + FY_WAY_PASS * (float)w->held;
        v += ivec2_dist2(p, w->top) <= FY_WAY_TOP * FY_WAY_TOP ? 2.0f * x : x;
    }
    return v;
}
internal int fy_scout_ok(ee_player *pl, unsigned idx, int k) {
    ee_unit *u = g_sn_sx[pslot(idx)][k].u;
    return unit_same(u, g_sn_sx[pslot(idx)][k].id) && unit_get_owner(u) == pl && unit_alive(u) && !expand_has(pl, u);
}
internal int fy_start(ee_player *pl, unsigned idx, struct fy_st *f, struct fy_trip *t, int kind, int imp, unsigned a, unsigned b, int n, ivec2 dest, int push, uint32_t now) {
    ee_unit *pass[16];
    if (n > 16) n = 16;
    // A PICK-UP BOTH REACH: soldiers' and citizens' trips choose from 16, the n of one walking area taken - those nearest
    // the goal in a corner with no shore came first in every look and the trip never started (P3 on the player's save)
    int pn = (kind == 1 || kind == 2) ? 16 : n, lim = pn > n ? n : 16;
    int np = kind == 1 ? sn_ferry_pick(pl, push >= 0 && push < SNP_N ? push : SNP_MAIN, a, dest, pass, pn) : kind == 3 ? sn_push_pick(pl, push, dest, pass, n) : kind >= 4 ? 0 : wk_ferry_pick(pl, a, dest, pass, pn);
    if (kind == 4 && push >= 0 && push < SN_SX && fy_scout_ok(pl, idx, push)) { pass[0] = g_sn_sx[pslot(idx)][push].u; np = 1; }   // SCOUTS ACROSS
    if (kind == 5 && push >= 0 && push < FY_HX && unit_same(g_fy_hx[pslot(idx)][push].u, g_fy_hx[pslot(idx)][push].id)
        && unit_alive(g_fy_hx[pslot(idx)][push].u)) {   // PROPHETS ACROSS: it and its escort
        pass[0] = g_fy_hx[pslot(idx)][push].u;
        np = 1 + sn_escort_units(idx, a, pass + 1, n - 1);
        int m = 1;
        for (int k = 1; k < np; k++) if (!fy_carries_id(idx, unit_get_serial(pass[k]))) pass[m++] = pass[k];   // none another prophet's trip has (two took the same escort)
        np = m;
    }
    if (kind == 3 && np > 0) {   // THE BRIDGEHEAD: its first wave's citizens first, FY_BH_TRIP a transport
        int wc = sn_push_cits(idx, push) - fy_push_cits(idx, push);
        ee_unit *cits[FY_BH_TRIP];
        int nc = wc > 0 ? wk_ferry_pick(pl, a, dest, cits, wc < FY_BH_TRIP ? wc : FY_BH_TRIP) : 0;
        if (nc) {
            if (np + nc > 16) np = 16 - nc;
            memmove(pass + nc, pass, (size_t)np * sizeof *pass);
            memcpy(pass, cits, (size_t)nc * sizeof *pass);
            np += nc;
        }
    }
    { int m = 0; for (int k = 0; k < np; k++) if (fy_may(idx, pass[k])) pass[m++] = pass[k]; np = m; }   // ORDERS BY PRIORITY: none another holds (healing, under cover, the militia's)
    if (np < 1) return 0;
    long sx = 0, sy = 0;
    for (int k = 0; k < np; k++) { sx += unit_get_x(pass[k]); sy += unit_get_y(pass[k]); }
    ivec2 mid = iv2((int)(sx / np), (int)(sy / np));
    int preg[16], reg[FY_REACH_AREAS], nreg = 0;   // A PICK-UP BOTH REACH: the passengers' walking areas
    ivec2 rat[FY_REACH_AREAS];
    nreg = fy_reach_areas(idx, pass, np, preg, reg, rat);
    // the transport: the nearest free one on a sea both lands touch (each sea's shores looked for once)
    struct { int oc, ok, area; ivec2 pick, pick_w, drop, drop_w; } seas[4];
    int ns = 0, frees = 0, rfail = 0;
    ee_unit *best = NULL;
    int bs = -1;
    // THE WAY TO THE PICK-UP (crossing.c crossing_approach): of the FY_APP_N nearest free ones the one whose way to the
    // pick-up is safest for the time it takes (a minute's sailing counts CX_TIME, as for the way over); that way's risk
    // is the trip's too
    struct { ee_unit *u; int s, d; } cand[FY_APP_N];
    int ncand = 0;
    float app = 0;
    // REPAIRS AFTER THE TRIP (fy_repair): a transport under repair only when no other free one serves the trip (pass 1)
    // - a new one would be trained for it otherwise
    for (int rpass = 0; rpass < 2 && !ncand; rpass++)
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        int rep = fy_repairing(f, it.u);
        if (rep != rpass || !fy_free_ship(pl, it.u, it.td) || (!rep && !fy_may(idx, it.u))) continue;   // ... nor one out of a storm
        frees += !rep;
        int oc = (int)ocean_near(unit_get_tile(it.u), 2, NULL), s = 0;
        if (!oc) continue;
        while (s < ns && seas[s].oc != oc) s++;
        if (s == ns) {
            if (ns == 4) continue;
            seas[s].oc = oc; seas[s].area = -1;
            if (nreg) {   // A PICK-UP BOTH REACH: on a walking area of the passengers', the one with the most first
                int got = 0;
                for (int i = 0; i < nreg && !got; i++) if (fy_reach_shore(idx, a, oc, reg[i], rat[i], &seas[s].pick, &seas[s].pick_w)) { got = 1; seas[s].area = i; }
                seas[s].ok = got && fy_shore(b, oc, dest, &seas[s].drop, &seas[s].drop_w);
                rfail += !got;
            } else seas[s].ok = fy_shore(a, oc, mid, &seas[s].pick, &seas[s].pick_w) && fy_shore(b, oc, dest, &seas[s].drop, &seas[s].drop_w);   // THE SHORE ANYWHERE
            ns++;
        }
        if (!seas[s].ok) continue;
        int d = ivec2_dist2(unit_get_tile(it.u), seas[s].pick_w), j;
        for (j = ncand; j > 0 && cand[j - 1].d > d; j--) if (j < FY_APP_N) cand[j] = cand[j - 1];   // the nearest first
        if (j < FY_APP_N) { cand[j].u = it.u; cand[j].s = s; cand[j].d = d; if (ncand < FY_APP_N) ncand++; }
    }
    {
        float bsc = 1e9f;
        for (int j = 0; j < ncand; j++) {
            float v = unit_speed(cand[j].u), r = crossing_approach(pl, idx, cand[j].u, seas[cand[j].s].pick_w, (unsigned)seas[cand[j].s].oc);
            float sc = r + sqrtf((float)cand[j].d) / (v > 0.3f ? v : 0.3f) / 60.0f * CX_TIME;
            if (sc < bsc) { bsc = sc; best = cand[j].u; bs = cand[j].s; app = r; }
        }
    }
    if (!best) {
        if (frees && rfail) { f->reach_none++; return 0; }   // A PICK-UP BOTH REACH: no shore they walk to - not a transport short
        if (frees) f->no_shore++; else f->no_ship++;   // free ones, but on no sea between the two - or none
        g_fy_miss.a = a; g_fy_miss.b = b; g_fy_miss.from = mid; g_fy_miss.to = dest;
        return -1;
    }
    if (fy_repairing(f, best)) { fy_repair_end(f, best); f->rep_taken++; }
    int cap = ld_cap(unit_type_id(best)), room = 0;
    t->npass = 0;
    int area = seas[bs].area;
    if (area > 0) f->reach_second++;
    if (area >= 0) mid = rat[area];
    for (int k = 0; k < np && t->npass < lim; k++) {   // as many as fit (a gun or a rider takes more than one place)
        if (area >= 0 && preg[k] != reg[area]) { f->reach_left++; continue; }   // A PICK-UP BOTH REACH: another walking area's
        int sz = unit_transport_size(pass[k]);
        if (room + sz > cap) continue;
        room += sz;
        t->pass[t->npass].u = pass[k]; t->pass[t->npass++].id = unit_get_serial(pass[k]);
    }
    if (!t->npass) return 0;
    int hv = 0;
    ivec2 via = iv2(0, 0);
    float risk = 0;
    {   // rated with the check off too: the log's risk against what came of the trip
        struct cx_st *c = &g_cx_st[pslot(idx)];
        risk = crossing_rate(pl, idx, best, seas[bs].pick_w, seas[bs].drop_w, (unsigned)seas[bs].oc, &via, &hv);
        if (app > 0) { risk += app; f->app_risky += app > CX_GO_LOW; }   // THE WAY TO THE PICK-UP: the trip's whole way
        if (risk > fy_tolerance(idx, f, kind, imp, push, now)) {
            if (!f->risky_t[kind]) f->risky_t[kind] = now ? now : 1;
            if (!(c->held++ % 10)) {   // every tenth: what holds it
                char w[160];
                cx_top_text(idx, w, sizeof w);
                fy_say(idx, now, "the crossing: %d %s from land %u to land %u held - risk %.2f over %.2f%s; the worst: %s", t->npass, fy_kind_name(kind), a, b,
                       (double)risk, (double)fy_tolerance(idx, f, kind, imp, push, now), imp ? " (important)" : "", w);
            }
            fy_way_note(idx, seas[bs].oc, seas[bs].pick_w, seas[bs].drop_w, hv, via, risk, t->npass, now);   // THE SEA FIRST
            t->npass = 0;
            return -2;
        }
        if (!imp && risk > CX_FULL && room * 2 < cap) { c->held_load++; t->npass = 0; return -2; }   // into danger with a full load only
        if (imp && risk > CX_GO_LOW) c->gone_high++;
    }
    f->risky_t[kind] = 0;
    t->imp = imp; t->risk = risk; t->has_via = hv; t->via = via; t->via_done = 0; t->drop_w = seas[bs].drop_w; t->rate_t = now ? now : 1;
    t->push = push; t->push_ter = kind == 3 && push >= 0 && push < SN_PUSHES ? g_sn[pslot(idx)].push[push].from : kind == 4 && push >= 0 && push < SN_SX ? g_sn_sx[pslot(idx)][push].ter : -1; t->meet_t = t->ready_t = 0;
    if (kind == 3) {   // TOGETHER: the wave's meeting point off the beach (crossing.c cx_meet) - one for all its transports
        ivec2 w;
        int got = 0;
        for (int i = 0; i < FY_TRIPS && !got; i++) {
            const struct fy_trip *o = &f->t[i];
            if (o != t && o->phase && o->phase < 3 && o->kind == 3 && o->push == push && o->has_via) { w = o->via; got = 1; }
        }
        if (got || cx_meet(pl, idx, best, seas[bs].pick_w, seas[bs].drop_w, (unsigned)seas[bs].oc, &w)) { t->via = w; t->has_via = 1; t->via_done = 0; }
        else t->has_via = 0;
    }
    t->kind = kind; t->from = a; t->to = b; t->ocean = seas[bs].oc;
    if (kind == 3 && push >= 0 && push < SN_PUSHES) { g_sn[pslot(idx)].push[push].sup_at = t->drop_w; g_sn[pslot(idx)].push[push].sup_oc = t->ocean; }   // THE SQUADRON AHEAD
    t->pick = seas[bs].pick; t->pick_w = seas[bs].pick_w; t->drop = seas[bs].drop; t->dest = dest;
    t->ship.u = best; t->ship.id = unit_get_serial(best);
    t->app_ms = FY_APPROACH; t->sea_ms = FY_SEA;
    {   // THE TIME BY THE WAY
        t->app_ms = fy_way_ms(best, ivec2_dist(unit_get_tile(best), t->pick_w), FY_APPROACH);
        t->sea_ms = fy_way_ms(best, t->has_via ? ivec2_dist(t->pick_w, t->via) + ivec2_dist(t->via, t->drop_w) : ivec2_dist(t->pick_w, t->drop_w), FY_SEA);
    }
    t->phase = 1; t->since = now ? now : 1; t->load_t = 0; t->reissue = 0; t->there_t = 0; t->held_t = 0;
    f->trips++; f->last_kind = kind; t->no = f->trips;
    fy_take(idx, best);   // ORDERS BY PRIORITY: the trip's till it ends
    unit_goal(best, goal_move((float)t->pick_w.x + 0.5f, (float)t->pick_w.y + 0.5f), 0, 0x1F40);
    for (int k = 0; k < t->npass; k++) {   // to the shore meanwhile
        fy_take(idx, t->pass[k].u);
        unit_goal(t->pass[k].u, goal_move((float)t->pick.x + 0.5f, (float)t->pick.y + 0.5f), 0, 0x1F40);
    }
    fy_say(idx, now, "trip %u: %d %s from land %u (by %d,%d) to land %u (wanted at %d,%d) - the transport at %d,%d, boarding at %d,%d, off at %d,%d%s; risk %.2f%s; %u s to the pick-up, %u s across",
           t->no, t->npass, fy_pool_name(kind, push), a, mid.x, mid.y, b, dest.x, dest.y, unit_get_x(best), unit_get_y(best),
           t->pick.x, t->pick.y, t->drop.x, t->drop.y, hv ? " by a way off the line" : "", (double)risk, imp ? " (important)" : "", t->app_ms / 1000, t->sea_ms / 1000);
    return 1;
}
internal int fy_push_transit(unsigned idx, int k) {   // stations.c ACROSS: push k's soldiers with a trip (its citizens not)
    int n = 0;
    for (int i = 0; i < FY_TRIPS; i++) { const struct fy_trip *t = &g_fy[pslot(idx)].t[i]; if (t->phase && t->kind == 3 && t->push == k) n += t->npass - fy_trip_cits(t); }
    return n;
}
// stations.c SCOUTS WITH THE FERRY: the territories its scouts are under way to with a trip (kind 4: to the pick-up, aboard)
internal int fy_scouts_out(unsigned idx, short *ter, int max) {
    int n = 0;
    for (int i = 0; i < FY_TRIPS && n < max; i++) { const struct fy_trip *t = &g_fy[pslot(idx)].t[i]; if (t->phase && t->kind == 4 && t->npass > 0) ter[n++] = (short)t->push_ter; }
    return n;
}
internal int fy_push_trips(unsigned idx, int k) {
    int n = 0;
    for (int i = 0; i < FY_TRIPS; i++) n += g_fy[pslot(idx)].t[i].phase && g_fy[pslot(idx)].t[i].kind == 3 && g_fy[pslot(idx)].t[i].push == k;
    return n;
}
internal int fl_sea_docks(ee_unit_mgr *um, unsigned ocean, unsigned *area, unsigned *seas, int *nseas);   // fleet.c THE DOCKS OF A SEA
internal int fy_coming(const struct fy_st *f, uint32_t now) {   // transports ordered within FY_ORDER: still to come
    int n = 0;
    for (int k = 0; k < 4; k++) n += f->order_t[k] && now >= f->order_t[k] && now - f->order_t[k] < FY_ORDER;
    return n;
}
// A WAVE'S ORDERS ([ai_base] push_transport_orders; the player 2026-11-19, of his P2's 28 transports: "it looks like it
// just never stops producing them"): a push gathering room for its wave had a transport trained every look it lacked
// room, up to 4 at a time - P4 (Small Islands, 190 min) ordered 7 in 20 s for a wave of 101 that waited 184 s, the
// transports idle after it. With a limit: no more than that many trained for one wave; once they are there (none still
// to come) the wave sets out with the room it has, the rest of the push in later waves. g_fy_pord: trained for push k's
// wave so far
internal int g_fy_pord[PLAYER_SLOTS][SN_PUSHES];
// A DOCK FOR THE TRIP (the player 2026-12-03, of the moons first mined at minute 55: "might be a general problem with
// sea expansion?"): a trip with no dock of its on a sea between its lands trained no transport (THRIFT) and asked for no
// dock - the docks came as harbours alone, the navy's, by territory: an AI wanted transports from minute 9, its first
// dock stood at about 30, its first trip was at 43. With it: a dock (a Space Dock on space) on the departure land's shore by
// the trip, as a harbour's is laid (hb_lay: when it pays), one a look of FY_DOCK_LOOK, none while one is going up there
#define FY_DOCK_LOOK 15000
#define FY_DOCK_LAID 90000
internal struct { uint32_t t, laid_t; unsigned laid; } g_fyd[PLAYER_SLOTS];
internal int fy_dock_going(ee_player *pl, int type, unsigned sea) {   // a dock of its on that sea, finished or not
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); )
        if (unit_get_owner(it.u) == pl && unit_type_get_id(it.td) == type && unit_alive(it.u) && unit_on_map(it.u) && ocean_near(unit_get_tile(it.u), 4, NULL) == sea) return 1;
    return 0;
}
// can a trip between two lands be sailed with what it can train: a sea both touch, a transport of its layer. Without
// it a trip to a moon in an early epoch was asked for at every look, a transport's wood held for it all game
internal int fy_can_sail(ee_player *pl, unsigned a, unsigned b) {
    for (unsigned s = 1; s < 2 * FY_TOUCH_O; s++) {
        unsigned oc = s < FY_TOUCH_O ? s : SEA_SPACE + (s - FY_TOUCH_O);
        if (fy_touches(a, oc) && fy_touches(b, oc) && ld_transport_type_sea(pl, oc)) return 1;
    }
    return 0;
}
internal void fy_dock(ee_player *pl, unsigned idx, const struct fy_want *wt, int nwt, uint32_t now) {
    idx = pslot(idx);
    if (now < g_fyd[idx].t) memset(&g_fyd[idx], 0, sizeof g_fyd[idx]);   // a new game
    if (GAME_AI(idx) || (g_fyd[idx].t && now - g_fyd[idx].t < FY_DOCK_LOOK) || (g_fyd[idx].laid_t && now - g_fyd[idx].laid_t < FY_DOCK_LAID)) return;
    g_fyd[idx].t = now ? now : 1;
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int e = current_epoch(pl);
    if (!bm || e < 0 || e >= epoch_lists()) return;
    for (int i = 0; i < nwt; i++)
        for (unsigned s = 1; s < 2 * FY_TOUCH_O; s++) {
            unsigned oc = s < FY_TOUCH_O ? s : SEA_SPACE + (s - FY_TOUCH_O);
            int type = sea_is_space(oc) ? UT(B_SPACE_DOCK) : UT(B_DOCK);
            ivec2 o, w;
            if (!fy_touches(wt[i].a, oc) || !fy_touches(wt[i].b, oc) || !ut_has(type) || !ld_transport_type_sea(pl, oc) ||
                !fy_shore(wt[i].a, (int)oc, wt[i].from, &o, &w) || fy_dock_going(pl, type, oc)) continue;
            g_fy_dockw[idx].type = type; g_fy_dockw[idx].t = now ? now : 1;   // saved for (expand_transport_hold)
            if (!can_build(pl, type)) return;   // (its price not there yet)
            for (int r = 0; r <= 8; r++)
                for (int ax = -r; ax <= r; ax++)
                    for (int ay = -r; ay <= r; ay++) {
                        ivec2 q = iv2(w.x + ax, w.y + ay);
                        if ((abs(ax) != r && abs(ay) != r) || !can_place(pl, type, q) || fl_dock_land_of(q, type) != wt[i].a ||
                            ocean_near(q, 4, NULL) != oc || tv_unsafe(idx, q.x, q.y) || wk_danger(idx, q) || raiders_near(pl, q, 12)) continue;
                        g_fy_dockw[idx].on = 1;
                        int ok = hb_lay(pl, idx, bm, e, type, q);
                        g_fy_dockw[idx].on = 0;
                        if (!ok) return;   // the price not there yet: the next look
                        g_fy_dockw[idx].type = 0;
                        g_fyd[idx].laid_t = now ? now : 1; g_fyd[idx].laid++;
                        for (int rr = 2; rr < 7; rr++) g_bd_com[idx][rr] += unit_cost(pl, type, rr);
                        fy_say(idx, now, "a dock for the trip - type %d laid at %d,%d, from land %u to land %u", type, q.x, q.y, wt[i].a, wt[i].b);
                        return;
                    }
        }
}
#define FY_FREE_MAX 4   // NOT WHERE IT CAN'T SERVE: so many free, none trained where the game puts it
internal void fy_order(ee_player *pl, unsigned idx, struct fy_st *f, int wanted, const struct fy_want *wt, int nwt, uint32_t now) {   // MORE TRANSPORTS
    int coming = 0, slot = -1;
    for (int k = 0; k < 4; k++) {
        if (f->order_t[k] && now >= f->order_t[k] && now - f->order_t[k] < FY_ORDER) coming++;
        else if (slot < 0) slot = k;
    }
    if (wanted <= coming || slot < 0) return;
    void *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    int req[4] = { 0, 1, 0, 0 };
    unsigned sea = 0;
    // NOT WHERE IT CAN'T SERVE (the player 2026-11-20, "the ai is drowing in transports, something is very wrong" - his
    // P2 at minute 187 with 107 transports, 105 free, 293 trained; P3 116, 96 free, 174 trained: each where the game put
    // it while the trips that asked wanted another sea - "looks with none between the lands" 5063 -, so every look
    // ordered the next): at a dock on a sea both lands of a wanted trip touch (THRIFT's way); with none there, where
    // the game puts it only while fewer than FY_FREE_MAX of its transports stand free. Only the first (none without
    // such a dock) cost the island tests (Small Islands large from World War I, 90 min, 6 seeds) trips 76 -> 65 and
    // citizens put off 141 -> 117 per AI - there one from another dock got there.
    {
        unsigned seas[8], area = 0;
        int ns = 0;
        fl_sea_docks(um, 0, NULL, seas, &ns);
        ivec2 o, w;
        for (int i = 0; i < nwt && !sea; i++)
            for (int k = 0; k < ns && !sea; k++)
                if (fy_shore(wt[i].a, (int)seas[k], wt[i].from, &o, &w) && fy_shore(wt[i].b, (int)seas[k], wt[i].to, &o, &w) &&
                    fl_sea_docks(um, seas[k], &area, NULL, NULL) && area) { sea = seas[k]; req[3] = (int)area; }
        if (!sea) { f->no_dock++; fy_dock(pl, idx, wt, nwt, now); return; }   // THRIFT
        // SPACE AS A SEA (forces.c): with no dock of its on the trip's sea, where the game puts it only for a trip
        // across water - a ship can't serve one over space, and a Space Transport comes from a Space Dock only
        int water = 0;
        for (int i = 0; !sea && i < nwt && !water; i++)
            for (unsigned oc = 1; oc < FY_TOUCH_O && !water; oc++) water = fy_touches(wt[i].a, oc) && fy_touches(wt[i].b, oc);
        if (!sea && !water) { f->no_dock++; return; }
        if (!sea) {
            int nfree = 0;
            for (struct grid_it it = grid_it_all(1); nfree < FY_FREE_MAX && grid_it_next(&it); )
                if (unit_get_owner(it.u) == pl && unit_alive(it.u) && unit_on_map(it.u) && is_transport(unit_type_get_id(it.td))) nfree += fy_free_ship(pl, it.u, it.td);
            if (nfree >= FY_FREE_MAX) { f->no_dock++; return; }
        }
    }
    int tt = ld_transport_type_sea(pl, sea);   // the sea's layer: a Space Transport for a space sea (landing.c)
    if (!tt) return;
    req[0] = tt;
    unsigned got = 0;
    g_priority_mil = 1; g_landing_order = 1; g_expand_econ = 1;   // paid as the expansion's (expand.c ex_ferry_ship)
    hook_train_units(um, req, (uintptr_t)&got);
    g_priority_mil = 0; g_landing_order = 0; g_expand_econ = 0;
    if (!got) return;
    f->order_t[slot] = now ? now : 1; f->trained++;
    fy_say(idx, now, "trains a transport (type %d): %d trips found none free, %d ordered before still to come%s", tt, wanted, coming, sea ? " - at a dock on the sea of the trip" : "");
}
// HOME TO A DOCK ([ai_base] transport_park (gone 2026-11-27: always on); the player 2026-11-19: "send transports to the nearest habour once they
// dropped off, that should save quite a lot of ships for the ai"): a transport put off its passengers stayed where it
// put them off - off an outpost's beach, a push's, the land a landing took - until the next trip or the enemy found it.
// Every FY_LOOK a transport of its with no order, empty and nobody's (fy_free_ship: no landing's, no outpost ferry's,
// no rescue's, no trip's) goes to the water by its nearest finished dock on its sea that is out of danger (no enemy
// tower it has seen in reach, no territory being lost), FY_PARK tiles off it at most; it stays free for the next trip.
#define FY_PARK 8
// THRIFT (ferry_thrift until 2026-11-29, on since: a head-to-head on Small Islands, 10 games, units lost -27 (15), the
// rest level; the player 2026-11-19, his P2 at 187 minutes with 28 transports, 14 of them idle at
// one dock: "does p2 in my game really need all these transports? it looks like it just never stops producing them"):
// it had trained 65 - 18 of them from minute 120 to 154 while 7 to 13 stood free, for trips that found the free ones on
// a sea not between the two lands (a new one comes from a dock the game picks, as likely on that same sea) - and 1463
// citizens were put off in 658 trips, a land with 18 free places at its own mines sending its citizens to another
// with 6 while a third sent 9 to it, one or two a transport. With it: a transport is ordered only for a trip that found
// none free on a sea both its lands touch, and trained at a dock on such a sea (fleet.c fl_sea_docks: the game hands an
// order to the producers of one region, the biggest group unless it is named) - with no dock of its on one, none (the
// seas may not join: one free elsewhere is no help, and one from the biggest group of docks sailed there) - that part
// always first since 2026-11-20 (fy_order NOT WHERE IT CAN'T SERVE); a land's
// citizens fill its own free places first (its spare less them); a citizens' trip takes FY_CIT_MIN at least, fewer only
// when the land they go to wants no more. And the parked transports SPREAD over a sea's docks (the player: "idle
// transports should maybe spread betwen habours ti increase availabilithy"): a sea's free ones in even shares, a dock
// over its share sends one to the nearest under it.
#define FY_CIT_MIN 4
// REPAIRS AFTER THE TRIP (the player 2026-12-09: "do ferrys evcer get repaired? ferrys should go to an dock to be repaired
// after they made an delivery and got demaged"): the game repairs a ship within some 3 tiles of a Dock (docs/economy.md),
// and the parking above stopped up to FY_PARK tiles off one - and a damaged transport was the next trip's like any
// other. A free one below FY_REP_LOW of its hit points goes to the water beside the nearest dock on its sea that is out of
// danger, under the repair's claim (claims.c: nobody's errand meanwhile, ground stood), until FY_REP_HIGH; a trip takes
// it only when no other free one serves (a new one would be trained), a landing or an outpost's ferry when it needs it
// (the claim ends as it is no longer free).
#define FY_REP_LOW 0.75f
#define FY_REP_HIGH 0.95f
internal int fy_repairing(const struct fy_st *f, ee_unit *u) {
    for (int k = 0; k < f->nrep; k++) if (f->rep[k].u == u && unit_same(u, f->rep[k].id)) return 1;
    return 0;
}
internal void fy_repair_end(struct fy_st *f, ee_unit *u) {
    for (int k = 0; k < f->nrep; k++)
        if (f->rep[k].u == u) {
            if (unit_same(u, f->rep[k].id)) { int d = unit_get_hp(u) - f->rep[k].hp; if (d > 0) f->rep_hp += d; cl_end(u, CLW_REPAIR); }
            f->rep[k] = f->rep[--f->nrep];
            return;
        }
}
internal void fy_repair(ee_player *pl, unsigned idx, struct fy_st *f) {
    ee_unit_type *ftd = fy_free_type(pl);
    for (int k = 0; k < f->nrep; k++) {   // those done, gone, or no longer free (a landing's, an outpost's, aboard a trip)
        ee_unit *u = f->rep[k].u;
        ee_unit_type *td = unit_same(u, f->rep[k].id) ? unit_get_type_data(u) : NULL;
        if (!td || !fy_free_ship(pl, u, td) || unit_get_hp(u) >= FY_REP_HIGH * unit_hp_max(u)) { fy_repair_end(f, u); k--; }
    }
    void *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    uint8_t *dq = um && ut_has(UT(B_DOCK)) ? unit_mgr_type_list(um, UT(B_DOCK)) : NULL;
    static struct { ivec2 w; unsigned oc; } *dk;
    int nd = 0;
    for (unsigned k = 0, first = dq ? deque_front(dq) : 0, cnt = dq ? deque_count(dq) : 0; k < cnt && list_room(dk, nd + 1); k++) {
        ee_unit *d = deque_at(dq, first + k);
        if (!d || !unit_alive(d) || !unit_is_built(d) || !unit_on_map(d)) continue;
        ivec2 p = unit_get_tile(d), w;
        if (tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p)) continue;
        unsigned oc = ocean_near(p, 3, &w);   // the water right beside it: within the repair's reach
        if (oc && ftd && cx_dps_at(pl, idx, ftd, w, oc) > 0) { f->dock_guns++; continue; }   // DOCKS UNDER THE GUNS
        if (oc) { dk[nd].w = w; dk[nd++].oc = oc; }
    }
    if (!nd || !ftd) {   // no dock it may use: those under repair free again (they stood their ground where they were - sunk there)
        while (f->nrep) fy_repair_end(f, f->rep[f->nrep - 1].u);
        return;
    }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        if (!fy_free_ship(pl, it.u, it.td)) continue;
        int rep = fy_repairing(f, it.u), hp = unit_get_hp(it.u);
        if (!rep && (hp >= FY_REP_LOW * unit_hp_max(it.u) || f->nrep >= 16)) continue;
        ivec2 at = unit_get_tile(it.u);
        unsigned oc = ocean_near(at, 2, NULL);
        int b = -1, bd = 0;
        for (int k = 0; k < nd; k++) { int d = ivec2_dist2(at, dk[k].w); if (dk[k].oc == oc && (b < 0 || d < bd)) { b = k; bd = d; } }
        if (b < 0) { if (rep) fy_repair_end(f, it.u); continue; }   // no dock on its sea out of danger
        if (!cl_take(it.u, CLP_REPAIR, CLW_REPAIR, CL_REPAIR_T)) continue;   // ORDERS BY PRIORITY: out of a storm, the player's ... first
        if (!rep) { f->rep[f->nrep].u = it.u; f->rep[f->nrep].id = unit_get_serial(it.u); f->rep[f->nrep++].hp = hp; f->rep_sent++; cl_stance(it.u, 1); }
        if (bd > 4 && !goal_near(it.u, (float)dk[b].w.x + 0.5f, (float)dk[b].w.y + 0.5f, 1.5f))
            unit_goal(it.u, goal_move((float)dk[b].w.x + 0.5f, (float)dk[b].w.y + 0.5f), 0, 0x1F40);
    }
}
internal void fy_death(ee_unit *dead) {
    ee_player *pl = unit_get_owner(dead);
    ee_unit_type *td = unit_get_type_data(dead);
    if (!pl || !td || !is_transport(unit_type_get_id(td))) return;
    unsigned idx = pslot(player_get_index(pl));
    if (!mod_ai((int)idx) || GAME_AI(idx)) return;
    struct fy_st *f = &g_fy[idx];
    int what = FYD_FREE;
    for (int i = 0; i < FY_TRIPS; i++) {
        const struct fy_trip *t = &f->t[i];
        if (!t->phase || t->ship.u != dead) continue;
        what = t->phase == 1 ? FYD_PICK : t->phase == 2 ? FYD_BOARD : ivec2_dist2(unit_get_tile(dead), t->drop_w) <= FY_AT_DROP * FY_AT_DROP ? FYD_DROP : FYD_CROSS;
    }
    if (what == FYD_FREE) what = landing_has_unit(pl, dead) ? FYD_LANDING : expand_ship(dead) ? FYD_OUTPOST : fy_repairing(f, dead) ? FYD_REPAIR : FYD_FREE;
    ee_unit *e = unit_get_attacker(dead);
    ee_unit_type *etd = e && unit_get_owner(e) ? unit_get_type_data(e) : NULL;
    int c = etd ? unit_type_get_class_id(etd) : -1, k = FYK_NONE;
    if (etd) k = c == CLS_SUBMERGED_NAVAL ? FYK_SUB : kill_kind(etd) == K_AIR ? FYK_AIR : kill_kind(etd) == K_NAVY ? FYK_SHIP : class_is_building(c) ? FYK_BUILDING : FYK_LAND;
    g_fylost[idx][what][k]++;
    g_fylost_pass[idx] += (unsigned)ex_cargo(dead);
}
internal void fy_park(ee_player *pl, unsigned idx, struct fy_st *f) {
    void *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    uint8_t *dq = um && ut_has(UT(B_DOCK)) ? unit_mgr_type_list(um, UT(B_DOCK)) : NULL;
    static struct { ivec2 w; unsigned oc; int n, hot; } *dk;   // n: free ones parked there; hot: under the guns
    int nd = 0;
    ee_unit_type *ftd = fy_free_type(pl);
    if (!ftd) return;
    for (unsigned k = 0, first = dq ? deque_front(dq) : 0, cnt = dq ? deque_count(dq) : 0; k < cnt && list_room(dk, nd + 1); k++) {
        ee_unit *d = deque_at(dq, first + k), *st = d ? unit_get_physics(d) : NULL;
        if (!st || !unit_alive(d) || !unit_is_built(d) || !unit_on_map(d)) continue;
        ivec2 p = unit_get_tile(d), w;
        if (tv_unsafe(idx, p.x, p.y) || wk_danger(idx, p)) continue;
        unsigned oc = ocean_near(p, 5, &w);
        // DOCKS UNDER THE GUNS (fy_repair): one out of their reach first, the others only while its sea has none - left
        // out altogether, the free transports stayed where their trips had ended (Small Islands, 6 seeds: 109 lost
        // free against 13)
        if (oc) { dk[nd].w = w; dk[nd].n = 0; dk[nd].hot = cx_dps_at(pl, idx, ftd, w, oc) > 0; dk[nd++].oc = oc; }
    }
    if (!nd) return;
    // its free transports with no order: the dock they lie by (-1 none) - and those on their way to one, counted there and
    // left be (SPREAD: uncounted, the shares came out too small and ships went to and fro, 728 sent a game against 53)
    static struct { ee_unit *u; ivec2 at; unsigned oc; int dock, going; } *sh;
    int nsh = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && list_room(sh, nsh + 1); ) {
        if (!fy_free_ship(pl, it.u, it.td) || fy_repairing(f, it.u)) continue;   // REPAIRS AFTER THE TRIP: its own dock
        ee_goal *g = unit_get_goal(it.u);
        ivec2 at = unit_get_tile(it.u);
        sh[nsh].u = it.u; sh[nsh].at = at; sh[nsh].oc = ocean_near(at, 2, NULL); sh[nsh].dock = -1; sh[nsh].going = g != NULL;
        int bd = 0;   // the nearest dock (two within FY_PARK: counted at the first, one sent to the second went again)
        for (int k = 0; k < nd; k++) {
            if (dk[k].oc != sh[nsh].oc) continue;
            if (g) {
                if (goal_is_location(g) && fabsf(goal_get_dest_x(g) - ((float)dk[k].w.x + 0.5f)) < 2 && fabsf(goal_get_dest_y(g) - ((float)dk[k].w.y + 0.5f)) < 2) { sh[nsh].dock = k; break; }
                continue;
            }
            int d = ivec2_dist2(at, dk[k].w);
            if (d <= FY_PARK * FY_PARK && (sh[nsh].dock < 0 || d < bd)) { sh[nsh].dock = k; bd = d; }
        }
        if (sh[nsh].dock >= 0) dk[sh[nsh].dock].n++;
        if (!g || sh[nsh].dock >= 0) nsh++;   // one on another errand isn't the parking's
    }
    for (int i = 0; i < nsh; i++) {
        if (sh[i].going) continue;
        int b = -1, bd = 0, docks = 0, ships = 0, safe = 0;
        for (int k = 0; k < nd; k++) safe |= dk[k].oc == sh[i].oc && !dk[k].hot;
        for (int k = 0; k < nd; k++) if (dk[k].oc == sh[i].oc && !(safe && dk[k].hot)) { docks++; ships += dk[k].n; }
        for (int j = 0; j < nsh; j++) ships += sh[j].dock < 0 && sh[j].oc == sh[i].oc;
        int share = docks ? (ships + docks - 1) / docks : 0;   // SPREAD: even shares, rounded up
        int away = sh[i].dock >= 0 && safe && dk[sh[i].dock].hot;   // DOCKS UNDER THE GUNS: off to a safe one
        if (sh[i].dock >= 0 && !away && dk[sh[i].dock].n <= share) continue;   // parked, and not one too many there
        for (int k = 0; k < nd; k++) {
            if (dk[k].oc != sh[i].oc || k == sh[i].dock || (safe && dk[k].hot) || (sh[i].dock >= 0 && !away && dk[k].n + 1 > share)) continue;
            int d = ivec2_dist2(sh[i].at, dk[k].w) + dk[k].n * 400;   // SPREAD: a ship there counts as 20 tiles further
            if (b < 0 || d < bd) { b = k; bd = d; }
        }
        if (b < 0) continue;
        if (sh[i].dock >= 0) dk[sh[i].dock].n--;
        dk[b].n++; sh[i].dock = b;
        unit_goal(sh[i].u, goal_move((float)dk[b].w.x + 0.5f, (float)dk[b].w.y + 0.5f), 0, 0x1F40);
        f->parked++;
    }
}
// PROPHETS TO A WONDER (holy.c THE WONDER), its countdown on: each has a transport of a wave bound for that land, before
// the soldiers take them all, and sails over anything while a wave is on the water - what stands on the way fires at
// that -, or with FY_HOLY_LAST s left. Held for a safe sea as any prophet, they never crossed on the player's island save
#define FY_HOLY_LAST 420
#define FY_HOLY_WAVE 60
#define FY_HOLY_WAIT 240000   // ... and aboard they wait this long at most for the wave to be off (without: up to 3 minutes ahead of it, they cast at a Wonder in 3 of 8 games, with it in 12 of 20)
internal int fy_holy_wonder(unsigned idx, int k) {   // the seconds left to the Wonder the k-th prophet asks to cross for, -1 none
    ivec2 w;
    int left = -1;
    if (!wn_target((int)pslot(idx), &w, &left) || left < 0) return -1;
    for (int j = 0; j < WN_MAX; j++) if (wn_enemy_at((int)pslot(idx), j, &w) && ivec2_dist2(w, g_fy_hx[pslot(idx)][k].at) <= 8 * 8) return left;
    return -1;
}
internal int fy_holy_rush(unsigned idx, int k) {
    int left = fy_holy_wonder(idx, k), wave = 0;
    for (int j = 0; j < SN_PUSHES && left >= 0; j++) wave += fy_push_transit(idx, j);
    return left >= 0 && (wave >= FY_HOLY_WAVE || left < FY_HOLY_LAST);
}
internal int fy_holy_start(ee_player *pl, unsigned idx, struct fy_st *f, int k, int imp, uint32_t now) {   // fy_start's answer, 0 not asked or nothing to do
    ee_unit *u = g_fy_hx[idx][k].u;
    if (!g_fy_hx[idx][k].t || now - g_fy_hx[idx][k].t > 10000 || !unit_same(u, g_fy_hx[idx][k].id) || !unit_alive(u)) return 0;
    if (fy_carries_id(idx, g_fy_hx[idx][k].id) || !unit_on_map(u) || bk_land_of(unit_get_tile(u)) != g_fy_hx[idx][k].from) return 0;   // taken, or no longer where it asked from
    struct fy_trip *t = NULL;
    for (int i = 0; i < FY_TRIPS && !t; i++) if (!f->t[i].phase) t = &f->t[i];
    int r = t ? fy_start(pl, idx, f, t, 5, imp, g_fy_hx[idx][k].from, g_fy_hx[idx][k].to, 16, g_fy_hx[idx][k].at, k, now) : 0;
    if (r > 0) g_fy_hx[idx][k].t = 0;
    return r;
}
internal void fy_look(ee_player *pl, unsigned idx, struct fy_st *f, uint32_t now) {
    struct sn_lands *SP = g_snl[idx];   // EVERY POOL BY THE FERRY (stations.c): each pool's lands
    typeof(&g_wkl[0]) W = &g_wkl[idx];
    g_fy_nnosh = 0;   // the shores none was found for: this look's
    g_fy_nnoreg = 0;
    int sfresh = SP[SNP_MAIN].t && now >= SP[SNP_MAIN].t && now - SP[SNP_MAIN].t <= FY_FRESH, wfresh = W->t && now >= W->t && now - W->t <= FY_FRESH;
    // the lands' gaps, those on their way counted for the land they go to
    // cwood, cidle: work.c TO THE TREES ACROSS - the places at the trees and bushes (idle citizens only), the idle
    int sgap[SNP_N][SN_LANDS], cfree[WK_LANDS], cspare[WK_LANDS], cwood[WK_LANDS], cidle[WK_LANDS];
    for (int pool = 0; pool < SNP_N; pool++) for (int k = 0; k < SP[pool].n; k++) sgap[pool][k] = SP[pool].l[k].gap;
    for (int k = 0; k < W->n; k++) { cfree[k] = W->l[k].free; cspare[k] = W->l[k].spare; cwood[k] = W->l[k].wood; cidle[k] = W->l[k].idle; }
    for (int i = 0; i < FY_TRIPS; i++) {
        struct fy_trip *t = &f->t[i];
        if (!t->phase) continue;
        if (t->kind == 1) { int pool = t->push >= 0 && t->push < SNP_N ? t->push : SNP_MAIN; for (int k = 0; k < SP[pool].n; k++) if (SP[pool].l[k].land == t->to) sgap[pool][k] -= t->npass; }
        else if (t->kind == 2) for (int k = 0; k < W->n; k++) if (W->l[k].land == t->to) {   // citizens only: a push's (its bridgehead's citizens build there), a scout's or a prophet's passengers take no place at the mines or trees
            int m = t->npass < cfree[k] ? t->npass : cfree[k] > 0 ? cfree[k] : 0;
            cfree[k] -= t->npass; cwood[k] -= t->npass - m;
        }
    }
    drops_cached(pl);
    int blocked[3] = { 0, !sfresh, !wfresh }, unserved = 0, held = 0, nwt = 0, pw[SN_PUSHES] = { 0 };   // pw: pushes that asked for transports this look
    struct fy_want wt[8];   // THRIFT: the trips that found no free transport
    #define FY_MISSED() do { if (g_fy_miss.a && g_fy_miss.b && !fy_can_sail(pl, g_fy_miss.a, g_fy_miss.b)) break; unserved++; if (nwt < 8) wt[nwt++] = g_fy_miss; } while (0)   // LIMIT: trips a look
    // ACROSS (stations.c push_across): a push's soldiers first - every free transport at once, important ones (the
    // transports may be lost once they are over); those taken leave the push's count of soldiers still to cross
    // ONE WAVE AT A TIME (the player 2026-11-18, of the pushes across against landing.c's landings: "unifing the systems
    // dosnt mean throwing out what worked"): a push's soldiers set out as one wave, as a landing's - none while a wave of
    // it is on its way, its free transports taking three quarters of it first (GATHERED FIRST: "landings into hostile
    // situations should be coordinated to arrive in parallel"), a later wave half a transport at least. Without: every
    // soldier trained into the push's territory set out on a transport of its own - 504 trips for 53 pushes, 196 of them
    // with one soldier, the first to the last 5.5 minutes apart, the first put off after 5.3; a landing's 87% ashore at once
    for (int k = 0; k < SN_PUSHES; k++) {
        struct sn_push *p = &g_sn[idx].push[k];
        int left0 = p->on && p->across ? p->left - fy_push_transit(idx, k) : 0;
        if (left0 <= 0 || fy_push_transit(idx, k)) { p->wave_t = 0; g_fy_pord[pslot(idx)][k] = 0; continue; }
        int room = 0, tt = ld_transport_type(pl), cap = tt ? ld_cap(tt) : 10;
        if (p->waves && left0 < (cap + 1) / 2) { p->wave_t = 0; g_fy_pord[pslot(idx)][k] = 0; continue; }
        if (!p->wave_t) p->wave_t = now ? now : 1;
        if (!p->waves && !p->cits_want) {   // THE BRIDGEHEAD: 2 citizens a transport of the first wave, SN_CITS at most
            int cw = 2 * ((left0 + cap - 1) / (cap > 0 ? cap : 10));
            p->cits_want = cw < SN_CITS ? cw : SN_CITS;
        }
        // IN PLACES: a rider or a gun takes more than one of a transport's (unit_transport_size) - counted by soldiers, the first waves
        // with room for all of them took 18.8 of 31.1 on average, and THE LAST WORD called off 36 of 51
        static ee_unit *lp[512];
        int nl = sn_push_pick(pl, k, p->beach, lp, 512), places = 0;
        for (int j = 0; j < nl; j++) places += unit_transport_size(lp[j]);
        int need = (places > left0 ? places : left0) + (p->waves ? 0 : p->cits_want - p->ncit);
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) if (fy_free_ship(pl, it.u, it.td)) room += ld_cap(unit_type_get_id(it.td));
        // THE WHOLE PUSH FIRST: its first wave waits for room for all of it (a later one for three quarters) - the push
        // was judged with all its soldiers, its losses planned for; with three quarters the first waves took 19.6 of 32.9
        // soldiers on average, and THE LAST WORD found 42 of 51 too weak and called them off
        int share = p->waves ? 3 : 4;
        // THE TRANSPORTS HELD: while a push gathers them nobody else takes a free one - the soldiers' and citizens' trips
        // took each new one as it came (one AI trained 30, its pushes waited 3 minutes and sailed with one: 9 of 57
        // soldiers, called off by THE LAST WORD; 23 of 54 first waves so)
        int lim = PUSH_ORDERS(idx), capped = lim > 0 && g_fy_pord[pslot(idx)][k] >= lim;   // A WAVE'S ORDERS
        if (room * 4 < need * share && now - p->wave_t < FY_GATHER && !(capped && !fy_coming(f, now))) {
            int want = (need * share / 4 - room + cap - 1) / (cap > 0 ? cap : 10);
            if (!capped) { unserved += want > 0 ? want : 1; pw[k] = 1; }
            held = 1;
            if (nwt < 8 && p->from >= 0 && p->from < g_ter.n) { wt[nwt].a = p->from_land; wt[nwt].b = p->to_land; wt[nwt].from = g_ter.t[p->from].c; wt[nwt++].to = p->beach; }   // LIMIT: trips a look
            continue;
        }
        int ships = 0, set = 0;
        p->ships = ((need < room ? need : room) + cap - 1) / (cap > 0 ? cap : 10);
        for (int j = 0; j < FY_HX; j++) if (g_fy_hx[idx][j].to == p->to_land && fy_holy_wonder(idx, j) >= 0) fy_holy_start(pl, idx, f, j, 1, now);   // PROPHETS TO A WONDER: a transport each before the soldiers take them all
        for (int left = left0; left > 0; ) {
            struct fy_trip *t = NULL;
            for (int i = 0; i < FY_TRIPS && !t; i++) if (!f->t[i].phase) t = &f->t[i];
            if (!t) break;
            int r = fy_start(pl, idx, f, t, 3, 1, p->from_land, p->to_land, left, p->beach, k, now);
            if (r == -1) FY_MISSED();
            if (r <= 0) break;
            left -= t->npass - fy_trip_cits(t); set += t->npass - fy_trip_cits(t); ships++;
        }
        if (ships) {
            p->waves++;
            fy_say(idx, now, "a push's wave %d: %d of %d soldiers set out on %d transports (room %d, waited %.0f s for transports, %d trained for it)", p->waves, set, left0, ships, room,
                   (double)(now - p->wave_t) / 1000.0, g_fy_pord[pslot(idx)][k]);
            p->wave_t = 0; g_fy_pord[pslot(idx)][k] = 0;
        }
    }
    for (int tries = 0; tries < FY_TRIPS && !held; tries++) {
        struct fy_trip *t = NULL;
        for (int i = 0; i < FY_TRIPS && !t; i++) if (!f->t[i].phase) t = &f->t[i];
        if (!t) break;
        // soldiers - of any pool (EVERY POOL BY THE FERRY): the pair that moves most - the short land, the one with spare
        int bs = -1, as = -1, bn = 0, bp = SNP_MAIN;
        for (int pool = 0; !blocked[1] && pool < SNP_N; pool++)
            for (int b = 0; b < SP[pool].n; b++) {
                if (sgap[pool][b] < 1) continue;
                for (int a = 0; a < SP[pool].n; a++) {
                    if (a == b || sgap[pool][a] > -1) continue;
                    int n = sgap[pool][b] < -sgap[pool][a] ? sgap[pool][b] : -sgap[pool][a];
                    if (n > bn) { bn = n; bs = b; as = a; bp = pool; }
                }
            }
        struct sn_lands *S = &SP[bp];
        // citizens: the land with most free places (a drop site of its there), from the one with most to spare
        // (TO THE TREES ACROSS: the trees' and bushes' places count from a land with idle ones only)
        int bc = -1, ac = -1, cn = 0;
        #define FY_CPLACES(k) ((cfree[k] > 0 ? cfree[k] : 0) + (cwood[k] > 0 ? cwood[k] : 0))
        for (int k = 0; !blocked[2] && k < W->n; k++) if (FY_CPLACES(k) >= 1 && (rs_drop_land(idx, W->l[k].land) || bd_waits(idx, W->l[k].land, NULL)) && (bc < 0 || FY_CPLACES(k) > FY_CPLACES(bc))) bc = k;   // ACROSS THE WATER: a foundation waiting for builders there (build.c)
        for (int k = 0; bc >= 0 && k < W->n; k++) {
            int sp = cspare[k] - (cfree[k] > 0 ? cfree[k] : 0), si = cidle[k] > sp ? sp : cidle[k];   // THRIFT: its own free places first
            if (k == bc || sp < 1) continue;
            int mines = cfree[bc] > 0 ? (cfree[bc] < sp ? cfree[bc] : sp) : 0, idl = si - mines, wood = cwood[bc] > 0 && idl > 0 ? (cwood[bc] < idl ? cwood[bc] : idl) : 0;
            if (mines + wood > cn || (ac >= 0 && mines + wood == cn && cspare[k] > cspare[ac])) { cn = mines + wood; ac = k; }   // as many as it can, then the most to spare
        }
        if (ac >= 0 && cn < FY_CIT_MIN && cn < FY_CPLACES(bc)) { ac = -1; f->small++; }   // THRIFT: a transport for a few only where no more are wanted
        #undef FY_CPLACES
        int can[3] = { 0, bs >= 0, bc >= 0 && ac >= 0 };
        if (!can[1] && !can[2]) break;
        int first = can[2] && (!can[1] || f->last_kind == 1) ? 2 : 1;   // TURNS
        for (int j = 0; j < 2; j++) {
            int kind = j ? 3 - first : first;
            if (!can[kind]) continue;
            int r = kind == 1 ? fy_start(pl, idx, f, t, 1, S->l[bs].hot, S->l[as].land, S->l[bs].land, bn, S->l[bs].at, bp, now)
                              : fy_start(pl, idx, f, t, 2, 0, W->l[ac].land, W->l[bc].land, cn, W->l[bc].at, -1, now);
            if (r > 0) {
                if (kind == 1) { sgap[bp][bs] -= t->npass; sgap[bp][as] += t->npass; }
                else {
                    int m = cfree[bc] > 0 ? (t->npass < cfree[bc] ? t->npass : cfree[bc]) : 0;
                    cfree[bc] -= m; cwood[bc] -= t->npass - m; cspare[ac] -= t->npass; cidle[ac] -= t->npass < cidle[ac] ? t->npass : cidle[ac];
                }
                break;
            }
            blocked[kind] = 1;
            if (r == -1) FY_MISSED();
        }
    }
    for (int k = 0; k < SN_SX && !held; k++) {   // SCOUTS ACROSS (stations.c): one transport a scout
        if (!g_sn_sx[idx][k].t || now - g_sn_sx[idx][k].t > 10000 || !fy_scout_ok(pl, idx, k)) continue;
        struct fy_trip *t = NULL;
        for (int i = 0; i < FY_TRIPS && !t; i++) if (!f->t[i].phase) t = &f->t[i];
        if (!t) break;
        if (fy_start(pl, idx, f, t, 4, 0, g_sn_sx[idx][k].from, g_sn_sx[idx][k].to, 1, g_sn_sx[idx][k].at, k, now) == -1) FY_MISSED();
    }
    for (int k = 0; k < FY_HX && !held; k++) {   // PROPHETS ACROSS (holy.c): one transport a prophet and its escort
        int r = fy_holy_start(pl, idx, f, k, fy_holy_rush(idx, k), now);
        if (r == -1) FY_MISSED();
    }
    #undef FY_MISSED
    if (unserved) {
        unsigned tr0 = f->trained;
        f->want_t = now ? now : 1; fy_order(pl, idx, f, unserved, wt, nwt, now);
        for (int k = 0; k < SN_PUSHES && f->trained > tr0; k++) g_fy_pord[pslot(idx)][k] += pw[k];   // A WAVE'S ORDERS: counted for the pushes that asked
    }
    else f->want_t = 0;
}
internal void fy_minute(ee_player *pl, unsigned idx, struct fy_st *f, uint32_t now) {
    if (!g_log || (f->log_t && now >= f->log_t && now - f->log_t < 60000)) return;
    f->log_t = now ? now : 1;
    char b[300] = "";
    struct sn_lands *S = &g_snl[idx][SNP_MAIN];
    typeof(&g_wkl[0]) W = &g_wkl[idx];
    for (int k = 0; k < S->n; k++) { size_t l = strlen(b); if (l < sizeof b - 40) snprintf(b + l, sizeof b - l, " %u:%d/%d", S->l[k].land, S->l[k].have, S->l[k].want); }
    size_t l = strlen(b);
    snprintf(b + l, sizeof b - l, " | citizens land:spare/free places");
    for (int k = 0; k < W->n; k++) {   // +: TO THE TREES ACROSS, the trees' and bushes' places
        l = strlen(b);
        if (l < sizeof b - 40) snprintf(b + l, sizeof b - l, " %u:%d/%d", W->l[k].land, W->l[k].spare, W->l[k].free);
        l = strlen(b);
        if (W->l[k].wood > 0 && l < sizeof b - 40) snprintf(b + l, sizeof b - l, "+%d", W->l[k].wood);
    }
    int on[4] = { 0 }, ships = 0, free_ships = 0;
    for (int i = 0; i < FY_TRIPS; i++) on[f->t[i].phase & 3]++;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // its transports now (HOME TO A DOCK's measure: those kept)
        if (unit_get_owner(it.u) != pl || !unit_alive(it.u) || !unit_on_map(it.u) || !is_transport(unit_type_get_id(it.td))) continue;
        ships++; free_ships += fy_free_ship(pl, it.u, it.td);
    }
    if (g_log) log_locked("# ferry: P%u at %.1f min: transports %d (%d free)\n", idx, now / 60000.0, ships, free_ships);
    fy_say(idx, now, "%u trips (%u soldiers, %u citizens put off; %u given up, %u transports sunk, %u put off on a beach under fire), %u transports trained, looks without a free transport %u, with none between the lands %u; on now: %d to the pick-up, %d boarding, %d crossing; %u sent home to a dock, %u sent to one for repairs (%d under repair now, %u taken off it by a trip, %d hit points regained, %u docks under the guns passed over), trips whose way to the pick-up was risky %u, %u citizens' trips not started for too few, %u transports not ordered for want of a dock on the sea | soldiers land:stationed/share%s",
           f->trips, f->soldiers, f->citizens, f->failed, f->sunk, f->beached, f->trained, f->no_ship, f->no_shore, on[1], on[2], on[3], f->parked, f->rep_sent, f->nrep, f->rep_taken, f->rep_hp, f->dock_guns, f->app_risky, f->small, f->no_dock, b);
    {   // THE TRANSPORTS LOST: by what it did, then by what sank it (ship/sub/air/building/land/unknown)
        static const char *const dn[FYD_N] = { "to the pick-up", "boarding", "crossing", "at the drop", "a landing's", "an outpost's", "under repair", "free" };
        char lb[600];
        size_t ll = 0;
        unsigned all = 0;
        lb[0] = 0;
        for (int d = 0; d < FYD_N; d++) {
            unsigned nl = 0;
            for (int k = 0; k < FYK_N; k++) nl += g_fylost[idx][d][k];
            all += nl;
            if (nl && ll < sizeof lb - 60) { snprintf(lb + ll, sizeof lb - ll, "%s%s %u (%u/%u/%u/%u/%u/%u)", ll ? ", " : "", dn[d], nl, g_fylost[idx][d][0], g_fylost[idx][d][1], g_fylost[idx][d][2], g_fylost[idx][d][3], g_fylost[idx][d][4], g_fylost[idx][d][5]); ll = strlen(lb); }
        }
        fy_say(idx, now, "transports lost %u, %u aboard them | %s - by (warship/submarine/aircraft/building/land unit/unknown)", all, g_fylost_pass[idx], all ? lb : "none");
    }
    fy_say(idx, now, "pick-ups both reach (ferry_reach): %u candidates passed over in another walking area, %u trips from an area with fewer of them, %u not started for no shore they walk to",
           f->reach_left, f->reach_second, f->reach_none);
    {
        int ways = 0, held = 0;
        for (int k = 0; k < FY_WAYS; k++) { const struct fy_way *w = &g_fy_way[pslot(idx)][k]; if (w->t && now >= w->t && now - w->t < FY_WAY_T) { ways++; held += w->held; } }
        fy_say(idx, now, "the sea first (sea_first): ways held for the risk now %d (%d waiting to cross), noted so far %u; trips that waited at the pick-up %u, sailed after it %u, given up after %u s %u",
               ways, held, g_fy_way_notes[pslot(idx)], g_fy_way_waits[pslot(idx)], g_fy_way_sailed[pslot(idx)], FY_HOLD_MAX / 1000, g_fy_way_out[pslot(idx)]);
    }
    {
        struct cx_st *c = &g_cx_st[pslot(idx)];
        fy_say(idx, now, "the crossing: %u ways rated (%u off the line), trips held for the risk %u, for a load too small for it %u, important ones that went into danger %u; threats known %d (%u left out, the list full)",
               c->rated, c->detours, c->held, c->held_load, c->gone_high, c->n, c->dropped);
    }
}
// THE LAST WORD (stations.c sn_last_word): push k's first wave aboard - its soldiers against the beach and the target,
// their losses planned for; called off: every transport of it unloads where it boarded. 1 go, 0 wait, -1 called off
internal int fy_last_word(ee_player *pl, unsigned idx, struct fy_st *f, struct fy_trip *t, uint32_t now) {
    static ee_unit *u[FY_TRIPS * 16];
    int n = 0;
    for (int i = 0; i < FY_TRIPS; i++) {
        struct fy_trip *o = &f->t[i];
        if (o->phase != 2 || o->kind != 3 || o->push != t->push) continue;
        for (int k = 0; k < o->npass; k++)   // another trip's list, not pruned this tick: its serial first
            if (unit_same(o->pass[k].u, o->pass[k].id) && !unit_on_map(o->pass[k].u) && !fy_is_cit(&o->pass[k]))
                u[n++] = o->pass[k].u;
    }
    int r = sn_last_word(pl, idx, t->push, u, n, now), k = t->push;
    if (r >= 0) return r;
    for (int i = 0; i < FY_TRIPS; i++) {
        struct fy_trip *o = &f->t[i];
        if (!o->phase || o->phase == 3 || o->kind != 3 || o->push != k) continue;
        if (ex_alive(&o->ship, pl) && ex_cargo(o->ship.u) > 0) unit_goal(o->ship.u, ld_unload(o->ship.u, o->pick), 0, 0x1F40);
        fy_say(idx, now, "trip %u (risk %.2f): called off - too strong a beach, unloaded at home", o->no, (double)o->risk);
        o->phase = 0; o->npass = 0; o->ship.u = NULL;
    }
    sn_push_off(idx, k, "too strong a beach - called off, unloaded at home", now);
    return -1;
}
// one trip's step
internal void fy_trip_act(ee_player *pl, unsigned idx, struct fy_st *f, struct fy_trip *t, uint32_t now) {
    if (!ex_alive(&t->ship, pl)) {
        f->sunk++; f->failed++;
        if (t->phase == 3) cx_sunk(idx, t->at, now);   // THE CROSSING: as if what sank it were there still
        fy_end(pl, idx, t, now, t->phase == 3 ? "the transport was sunk on the way" : "the transport is gone");
        return;
    }
    ee_unit *sh = t->ship.u;
    t->at = unit_get_tile(sh);
    if (convoy_lifeboat(pl, sh)) return;   // LIFEBOAT (convoy.c): under fire, to the nearest beach - stands back meanwhile
    if (t->phase >= 2 && convoy_beached(idx, sh, t->since)) { f->beached++; fy_end(pl, idx, t, now, "the transport was under fire - its passengers put off on the nearest beach"); return; }
    int n = 0, aboard = 0;
    for (int k = 0; k < t->npass; k++)   // ... and still its (ORDERS BY PRIORITY: one another took is let go)
        if (ex_alive(&t->pass[k], pl) && (!unit_on_map(t->pass[k].u) || fy_take(idx, t->pass[k].u))) t->pass[n++] = t->pass[k];
    t->npass = n;
    for (int k = 0; k < t->npass; k++) aboard += !unit_on_map(t->pass[k].u);
    if (!fy_take(idx, sh)) return;   // out of a storm or a danger zone first: the trip's orders wait
    if (t->phase == 1 || t->phase == 2) {
        if (!t->npass) { fy_end(pl, idx, t, now, "no passenger left"); return; }
        int there = ivec2_dist2(unit_get_tile(sh), t->pick_w) <= 49;
        if (there && !t->there_t) t->there_t = now ? now : 1;
        if (t->phase == 1 && !there) t->app_ms = fy_under_way(t, t->app_ms, now);   // STILL UNDER WAY
        int waits = t->phase == 1 && t->held_t && !t->load_t && !aboard;   // THE SEA FIRST: held at the pick-up, it waits for the way
        if (waits && now - t->held_t >= FY_HOLD_MAX) {
            char why[120];
            snprintf(why, sizeof why, "held at the pick-up for the risk (%.2f) %.0f s - given up", (double)t->risk, (double)(now - t->held_t) / 1000.0);
            g_fy_way_out[pslot(idx)]++; f->failed++; fy_end(pl, idx, t, now, why); return;
        }
        if (!waits && now - t->since >= t->app_ms + FY_BOARD_AFTER && !aboard) {   // who was late: the transport, the passengers
            int close = 0, dmin = 0x7FFFFFFF, dmax = 0;
            for (int k = 0; k < t->npass; k++) {
                int d = ivec2_dist2(unit_get_tile(t->pass[k].u), t->pick);
                close += d <= 64; if (d < dmin) dmin = d; if (d > dmax) dmax = d;
            }
            char why[200];
            snprintf(why, sizeof why, "boarding failed in time (phase %d; the transport at %d,%d, %.0f tiles off the pick-up water, there %s%.0f s; %d of %d passengers within 8 tiles of the pick-up, %.0f-%.0f off)",
                     t->phase, t->at.x, t->at.y, (double)ivec2_dist(t->at, t->pick_w), t->there_t ? "after " : "never - ", (double)((t->there_t ? t->there_t : now) - t->since) / 1000.0,
                     close, t->npass, sqrt((double)dmin), sqrt((double)dmax));
            f->failed++; fy_end(pl, idx, t, now, why); return;
        }
        if (t->phase == 1) {
            if (!there && now - t->since < t->app_ms) {
                convoy_escort(idx, sh, t->pick_w, t->drop, 0, now);
                if (!goal_near(sh, (float)t->pick_w.x + 0.5f, (float)t->pick_w.y + 0.5f, 2.0f))
                    unit_goal(sh, goal_move((float)t->pick_w.x + 0.5f, (float)t->pick_w.y + 0.5f), 0, 0x1F40);
                return;
            }
            if (!aboard) {   // THE CROSSING: rated again before anyone boards - too risky, it waits off the shore, empty
                if (now - t->rate_t >= CX_LOOK) {
                    t->rate_t = now ? now : 1;
                    ivec2 rv = t->via;
                    int rh = t->has_via;
                    t->risk = crossing_rate(pl, idx, sh, t->pick_w, t->drop_w, (unsigned)t->ocean, &rv, &rh);
                    if (t->kind != 3) { t->via = rv; t->has_via = rh; }   // a push's way is its meeting point (TOGETHER)
                    if (t->risk > fy_tolerance(idx, f, t->kind, t->imp, t->push, now)) {
                        if (!f->risky_t[t->kind]) f->risky_t[t->kind] = now ? now : 1;
                        t->load_t = 0;
                        {   // THE SEA FIRST: the way noted, the wait begun
                            fy_way_note(idx, t->ocean, t->pick_w, t->drop_w, t->has_via, t->via, t->risk, t->npass, now);
                            if (!t->held_t) { t->held_t = now ? now : 1; g_fy_way_waits[pslot(idx)]++; }
                        }
                    }
                    else t->load_t = 1;
                }
                if (!t->load_t) { convoy_escort(idx, sh, t->pick_w, t->drop, 0, now); return; }
            }
            if (t->held_t) g_fy_way_sailed[pslot(idx)]++;   // THE SEA FIRST: it waited and goes
            t->phase = 2; t->load_t = now ? now : 1;
        }
        convoy_escort(idx, sh, t->pick_w, t->drop, 0, now);   // ESCORT (convoy.c): asked for from the start - the scouts sweep the way while it comes and boards
        int ready = aboard == t->npass || (aboard && now - t->load_t >= FY_LOAD);
        if (ready && t->kind == 3) {   // BOARD TOGETHER (as a landing's): a push's wave sails when all of it is aboard, FY_TOGETHER at most
            if (!t->ready_t) t->ready_t = now ? now : 1;
            int wait = 0;
            uint32_t first = t->ready_t;
            for (int i = 0; i < FY_TRIPS; i++) {
                const struct fy_trip *o = &f->t[i];
                if (o == t || !o->phase || o->phase == 3 || o->kind != 3 || o->push != t->push) continue;
                if (!o->ready_t) wait = 1; else if (o->ready_t < first) first = o->ready_t;
            }
            if (wait && now - first < FY_TOGETHER) ready = 0;
            if (ready) {   // THE LAST WORD
                int lw = fy_last_word(pl, idx, f, t, now);
                if (lw < 0) return;
                if (!lw) ready = 0;
            }
        }
        if (ready && t->kind == 5 && t->imp && now - t->load_t < FY_HOLY_WAIT)   // PROPHETS TO A WONDER: behind the wave, not before it
            for (int i = 0; i < FY_TRIPS && ready; i++) ready = !(f->t[i].kind == 3 && f->t[i].to == t->to && (f->t[i].phase == 1 || f->t[i].phase == 2));
        if (ready) {
            int m = 0;   // those left behind are the others' again
            for (int k = 0; k < t->npass; k++) if (!unit_on_map(t->pass[k].u)) t->pass[m++] = t->pass[k];
            t->npass = m;
            unit_goal(sh, t->has_via ? goal_move((float)t->via.x + 0.5f, (float)t->via.y + 0.5f) : ld_unload(sh, t->drop), 0, 0x1F40);
            t->phase = 3; t->since = now ? now : 1;
            fy_say(idx, now, "trip %u: %d aboard - to land %u, off at %d,%d", t->no, aboard, t->to, t->drop.x, t->drop.y);
            return;
        }
        if (t->reissue && now - t->reissue < 20000) return;   // the load goal (again every 20 s for those not aboard)
        t->reissue = now ? now : 1;
        ee_unit *list[16];
        int m = 0;
        for (int k = 0; k < t->npass; k++) if (unit_on_map(t->pass[k].u)) list[m++] = t->pass[k].u;
        if (!m) return;
        ee_goal *g = goal_load(sh, list, m);
        if (!g || unit_get_goal(sh) != g) return;   // a load goal the transport didn't keep is deleted - no parts from it
        for (int k = 0; k < m; k++) unit_goal(list[k], goal_load_part(g), 0, 0x1F40);
        return;
    }
    // phase 3: across
    if (ex_cargo(sh) <= 0) {
        int off = 0, offc = 0;
        for (int k = 0; k < t->npass; k++) if (unit_on_map(t->pass[k].u)) { off++; offc += t->kind == 3 && fy_is_cit(&t->pass[k]); }
        if (t->kind != 2) { f->soldiers += (unsigned)(off - offc); f->citizens += (unsigned)offc; } else f->citizens += (unsigned)off;
        fy_say(idx, now, "trip %u (risk %.2f): %d %s put off on land %u at %d,%d%s", t->no, (double)t->risk, off, fy_pool_name(t->kind, t->push), t->to, t->drop.x, t->drop.y,
               offc ? " - citizens for the bridgehead among them" : "");
        if (t->kind != 2)   // on to where they are wanted; the stations take them there - a push's back to its push (stations.c ACROSS)
            for (int k = 0; k < t->npass; k++) {
                if (t->kind == 3 && fy_is_cit(&t->pass[k])) { sn_bh_land(idx, t->push, t->pass[k].u); continue; }   // THE BRIDGEHEAD
                unit_goal(t->pass[k].u, goal_move((float)t->dest.x + 0.5f, (float)t->dest.y + 0.5f), 0, 0x1F40);
                if ((t->kind == 3 || t->kind == 4) && t->push_ter >= 0) sn_ferried(idx, t->pass[k].u, t->push_ter, t->kind == 4);
            }
        fy_end(pl, idx, t, now, NULL);
        return;
    }
    t->sea_ms = fy_under_way(t, t->sea_ms, now);   // STILL UNDER WAY
    if (now - t->since >= t->sea_ms) { f->failed++; fy_end(pl, idx, t, now, "not across in time - put off where it is"); return; }
    convoy_escort(idx, sh, t->pick_w, t->drop, 1, now);   // ESCORT (convoy.c)
    if (t->kind == 3 && t->has_via && !t->via_done && (ivec2_dist2(unit_get_tile(sh), t->via) <= 36 || now - t->since >= FY_MEET_SAIL)) {   // TOGETHER: the push's transports meet off the beach, then run in at once
        if (!t->meet_t) t->meet_t = now ? now : 1;
        int all = 1;
        uint32_t first = t->meet_t;
        for (int i = 0; i < FY_TRIPS; i++) {   // those at sea: one still at home is no reason to wait off the enemy's beach
            struct fy_trip *o = &f->t[i];
            if (o->phase != 3 || o->kind != 3 || o->push != t->push) continue;
            if (!o->meet_t) all = 0; else if (o->meet_t < first) first = o->meet_t;
        }
        // THE SQUADRON AHEAD (squadrons.c) on its way to the water off the beach: the wave waits for it here too
        if ((all && squadrons_support_state(idx, t->push) != 1) || now - first >= FY_MEET)
            for (int i = 0; i < FY_TRIPS; i++) if (f->t[i].phase == 3 && f->t[i].kind == 3 && f->t[i].push == t->push && f->t[i].meet_t) f->t[i].via_done = 1;
        if (!t->via_done) return;
    }
    if (t->has_via && !t->via_done) {   // THE CROSSING: the way off the line - its point first
        if (t->kind != 3 && ivec2_dist2(unit_get_tile(sh), t->via) <= 16) t->via_done = 1;
        else {
            if (!goal_near(sh, (float)t->via.x + 0.5f, (float)t->via.y + 0.5f, 2.0f)) unit_goal(sh, goal_move((float)t->via.x + 0.5f, (float)t->via.y + 0.5f), 0, 0x1F40);
            return;
        }
    }
    ee_goal *cur = unit_get_goal(sh);
    if (!cur || !goal_is_unload(cur)) unit_goal(sh, ld_unload(sh, t->drop), 0, 0x1F40);
}
internal void ferry_act(ee_player *pl, unsigned idx, uint32_t now) {
    struct fy_st *f = &g_fy[idx];
    fy_minute(pl, idx, f, now);
    for (int k = 0; k < SN_PUSHES; k++) {   // THE SQUADRON AHEAD (squadrons.c): from a push's first transport on until it is over
        struct sn_push *p = &g_sn[idx].push[k];
        if (p->on && p->across && p->sup_oc && (p->over || fy_push_trips(idx, k))) squadrons_support(idx, k, p->sup_at, p->sup_oc, now);
    }
    for (int i = 0; i < FY_TRIPS; i++) if (f->t[i].phase) fy_trip_act(pl, idx, f, &f->t[i], now);
    if (f->look_t && now >= f->look_t && now - f->look_t < FY_LOOK) return;
    f->look_t = now ? now : 1;
    fy_look(pl, idx, f, now);
    fy_repair(pl, idx, f);   // REPAIRS AFTER THE TRIP: the damaged first
    fy_park(pl, idx, f);   // after the trips took theirs
}
