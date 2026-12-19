// ITS OWN WONDERS (the player 2026-12-16: "start on the ai building its own wonders"; the answer to an enemy's: wonders.c,
// whose look at every Wonder on the map and whose rule of the victory this reads). Each costs 500 each of three resources
// and 20% more an epoch after its first (dbworld record 80: 1400 each nine epochs on), is told to every player as its
// building starts, and is built in 15 minutes by one citizen, in 3 by 13 (900 s x 3 / (builders + 2)). Two reasons to
// build one:
// FOR WHAT IT GIVES (dbobjects' "Wonder bonus", a second one of a kind gives nothing):
// - the Temple of Zeus heals all its land units wherever they stand, as a Hospital does: 9 hit points and 4.5 an epoch
//   every 10 s (dbworld records 37, 51, 52).
// - the Coliseum: 20% of the game's population limit more for its owner, as much less for his enemies that have none
//   (record 36); a side whose enemy has one gets its 20% back with its own.
// - the Ishtar Gates: more hit points for every building, wall and tower (record 50).
// - the Library (its enemies' buildings' sight), the Pharos (70 tiles of sight of its own, over water) and the Tower of
//   Babylon (a priest converts several at once) are not built for what they give. The first two measured 2026-12-19, once
//   an AI sees only what is in sight (intel.c), two AIs of four with it, seats swapped. The Library for nothing at minute
//   45: no gain (16 games each on Continental and Small Islands; at 119 min territories held -0.8 +- 0.8 and -0.5 +- 0.4) -
//   perhaps as a push goes at the neighbour with the most enemy buildings, not at the weakest. The Pharos for nothing, Small
//   Islands, 40 games: at 99 min 1900 +- 1100 less lost, 7 +- 4 soldiers more. Paid for (3300 and more, 15 to 35 minutes
//   of saving, laid from minute 94 on by 23 AIs of 48), 24 games of 3 hours: level in everything (at 178 min soldiers
//   -2 +- 9, killed +1800 +- 5200, lost +1500 +- 2800).
// Built when its worth - a share of what it helps, in resources (wb_worth) - is WB_GAIN times its price.
// One at a time, the best first, and before any to win: saving for all three at once took 37 minutes of a game in which
// the Temple of Zeus was worth twice its price all the while. Never the one that starts the countdown unless:
// TO WIN, with the standard victory and "Wonders for victory" on: every Wonder its side still lacks at once, once it can
// hold them for the 30 minutes against all who then come for them (wb_can_hold; WB_KEEP less once it has begun to save
// for it), all their price in the bank: laid together they are up together, and the enemy's warning is the building's
// few minutes, not the whole race.
// WHERE: by one of its Town Centers or Capitols in a quiet territory, backland first, the furthest from the enemies'
// buildings it knows, WB_APART tiles from its side's other Wonders (one bomb, one earthquake: one Wonder). The Temples
// and the anti-air follow by a building's worth (build.c TEMPLES OVER ITS BUILDINGS, airguard.c), a force stands at them
// once the side is one short (wonders.c DEFENDED).
// SAVED FOR: the price is the priority list's row "wonder" until it is paid (a foundation is paid when its building
// starts); work.c gathers for it. BUILT by WB_CREW citizens each, whoever is missed least (build.c bd_leaves).
// MEASURED (2026-12-16, the player's save zz_drip from minute 150, quit_minutes=260, P2 the weaker side, 4 games each):
// nobody builds any: none decided, P2 killed 0.94 to 1.01 times what it lost, P3 0.99 to 1.06. P2 alone builds: it won
// 4 of 4 by its Wonders (226 to 252 min), killing 1.15 to 1.26 times its losses; P3 alone: 4 of 4 (220 to 228 min), 1.15
// to 1.32 times. The Temple of Zeus came at 160 to 178 min, the other two 22 to 46 minutes later.
// A finished one given to P2 at once (5 games each, 26 min of "# returns:"): the Temple of Zeus 16% less lost, 9500
// resources' worth (WB_ZEUS is that over its army's price); the Ishtar Gates nothing sure.
#define WB_EVERY 5000
#define WB_CREW 12
#define WB_CREW_SHARE 8        // ... at most one in this many of its citizens at all of them
#define WB_ARMY 30             // land soldiers before any
#define WB_APART 10
#define WB_SPOTS 6             // centres tried for a place, the best first
#define WB_AGAIN 60000         // no place, not laid: the next try
#define WB_MOURN 600000        // after one of its own was lost: none for so long, twice as long after the second ...
#define WB_GAIN 1.25f
#define WB_ZEUS 0.25f          // of the price of the land army it has
#define WB_ISHTAR 0.03f        // of the price of its defences and other buildings
#define WB_COL_FULL 90         // percent of its population limit used, from which the limit is worth more
#define WB_COL_UNIT 100.0f     // ... a place's worth
#define WB_BEST 0.8f           // TO WIN: its army to the strongest other's it knows of
#define WB_ALL 0.4f            // ... and to all others' together
#define WB_KEEP 0.75f          // ... begun, it goes on down to this share of both
#define WB_UNSEEN 0.5f         // ... a player whose soldiers it has not seen for 10 minutes counts as this much of its own
#define WB_SOON 15.0f          // ... the price there within so many minutes of income
enum { WBK_ZEUS, WBK_COLISEUM, WBK_ISHTAR, WBK_LIBRARY, WBK_PHAROS, WBK_BABYLON, WBK_N };   // the order they are built in where only their number counts
internal int wb_type(int k) {
    switch (k) {
    case WBK_ZEUS: return UT(W_TEMPLE_OF_ZEUS);
    case WBK_COLISEUM: return UT(W_COLISEUM);
    case WBK_ISHTAR: return UT(W_ISHTAR_GATES);
    case WBK_LIBRARY: return UT(W_LIBRARY);
    case WBK_PHAROS: return UT(W_LIGHTHOUSE);
    case WBK_BABYLON: return UT(W_TOWER_OF_BABYLON);
    }
    return -1;
}
internal struct wb_st {
    uint32_t t, log_t, spot_t, lost_t;
    int win;                    // it builds to win: the rest of its side's Wonders
    int built;                  // its finished ones at the last look
    unsigned laid, finished, lost;
    const char *why;            // the last look: why none (the log's)
    float own, top, all;        // ... the armies (wb_can_hold)
} g_wb[PLAYER_SLOTS];

internal void wonder_build_new_game(void) { memset(g_wb, 0, sizeof g_wb); memset(g_wb_hold, 0, sizeof g_wb_hold); memset(g_wb_want, 0, sizeof g_wb_want); }
internal int wb_has(uint32_t side, int type) {   // a Wonder of the type of the side's, going up too
    for (int i = 0; i < g_wn_n; i++) if ((side >> g_wns[i].owner & 1) && unit_type_id(g_wns[i].u) == type) return 1;
    return 0;
}
// what one of kind k gives AI idx now, in resources
internal float wb_worth(ee_player *pl, unsigned idx, int k) {
    const struct rt_st *r = &g_rt[idx];
    if (k == WBK_ZEUS) return WB_ZEUS * r->field[RK_LAND];
    if (k == WBK_ISHTAR) return WB_ISHTAR * (r->field[RK_DEF] + r->field[RK_OTHER]);
    if (k == WBK_COLISEUM) {
        int cap = unit_limit(pl), foe = 0;
        for (int i = 0; i < g_wn_n; i++) foe |= g_wns[i].built && unit_type_id(g_wns[i].u) == wb_type(k) && relation_of((int)idx, g_wns[i].owner) == REL_ENEMY;
        return cap > 0 && player_population(pl, 0, 0) * 100 >= cap * WB_COL_FULL ? WB_COL_UNIT * 0.2f * (float)cap * (foe ? 2.0f : 1.0f) : 0.0f;
    }
    return 0.0f;
}
// the minutes until all of price is there at its income now
internal float wb_wait(ee_player *pl, unsigned idx, const float price[7]) {
    float t = 0;
    for (int r = 2; r < 7; r++) {
        float miss = price[r] - (float)(player_get_stock(pl, r) - g_bd_com[idx][r]);
        if (price[r] <= 0 || miss <= 0) continue;
        float m = g_rate[idx].rate[r] > 0 ? miss / g_rate[idx].rate[r] : 999.0f;
        if (m > t) t = m;
    }
    return t;
}
// SAVING: of each resource what the income until then (80% of it counted) will not bring - of the one it waits for that is
// more than it has, so none of it is spent; stone it is (160-270 a minute where 1200-1400 are needed), and gold and iron
// lying by from the first minute are soldiers not trained. The citizens and the trades go by the whole price (g_wb_want).
internal void wb_hold(ee_player *pl, unsigned idx, const float price[7]) {
    float t = wb_wait(pl, idx, price);
    for (int r = 2; r < 7; r++) {
        float h = price[r] - 0.8f * g_rate[idx].rate[r] * t;
        g_wb_hold[idx][r] += h > 0 ? (int)h : 0;
        g_wb_want[idx][r] += (int)price[r];
    }
}
internal float wb_price(ee_player *pl, int type) { float c = 0; for (int r = 2; r < 7; r++) c += (float)unit_cost(pl, type, r); return c; }
// TO WIN: can it hold them? Its side's land army against what it knows of the others' - all come once the countdown runs
internal int wb_can_hold(unsigned idx, struct wb_st *b, uint32_t side) {
    float own = 0, foe[PLAYER_SLOTS] = { 0 }, top = 0, all = 0;
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        ee_player *o = side >> j & 1 ? game_player(j) : NULL;
        if (!o || is_out(o)) continue;
        FOR_PLAYER_UNITS(u, o) {
            ee_unit_type *td = unit_get_type_data(u);
            if (td && unit_alive(u) && ms_land_soldier(u, td)) own += unit_power(u);
        }
    }
    const struct intel *in = &g_intel[idx];
    for (int k = 0; k < in->n; k++)
        if (in->r[k].kind == 1 && in->now - in->r[k].t <= 600000 && in->r[k].owner > 0 && in->r[k].owner < PLAYER_SLOTS)
            foe[in->r[k].owner] += (float)in->r[k].hp * in->r[k].att;
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        if ((side >> j & 1) || !game_player(j) || is_out(game_player(j))) continue;
        int any = 0;   // one with nothing left on the map, not yet told out
        FOR_PLAYER_UNITS(u, game_player(j)) if (unit_alive(u)) { any = 1; break; }
        if (!any) continue;
        float f = foe[j] > 0 ? foe[j] : WB_UNSEEN * own;
        all += f;
        if (f > top) top = f;
    }
    b->own = own; b->top = top; b->all = all;
    float keep = b->win ? WB_KEEP : 1.0f;
    return own > 0 && own >= keep * WB_BEST * top && own >= keep * WB_ALL * all;
}
// a place for one: by its Town Centers and Capitols, the safest first
internal int wb_spot(ee_player *pl, unsigned idx, int type, uint32_t side, ivec2 *out) {
    struct tv_st *s = &g_tv[idx];
    struct { ivec2 p; float v; } c[WB_SPOTS];
    int nc = 0;
    if (!s->n || s->version != g_ter.version) return 0;
    FOR_PLAYER_UNITS(u, pl) {
        int t = unit_type_id(u);
        if ((t != UT(B_TOWN_CENTER) && t != UT(B_CAPITOL)) || !unit_alive(u) || !unit_is_built(u)) continue;
        ivec2 p = unit_get_tile(u);
        unsigned r = ter_near(p.x, p.y);
        if (r >= (unsigned)s->n || s->t[r].state != TV_QUIET || !wk_cost(s, r)) continue;
        float d = 200.0f;   // tiles to the nearest territory with an enemy's buildings
        for (int e = 0; e < s->n; e++) {
            if (s->t[e].tbld <= 0) continue;
            float q = sqrtf((float)ivec2_dist2(p, g_ter.t[e].c));
            if (q < d) d = q;
        }
        float v = d + (s->t[r].role == TVR_BACK ? 30.0f : 0.0f);
        for (int i = 0; i < g_wn_n; i++) if ((side >> g_wns[i].owner & 1) && ivec2_dist2(g_wns[i].at, p) < WB_APART * WB_APART) v -= 20.0f;
        int k = nc < WB_SPOTS ? nc++ : nc;
        for (; k > 0 && c[k - 1].v < v; k--) if (k < WB_SPOTS) c[k] = c[k - 1];
        if (k < WB_SPOTS) { c[k].p = p; c[k].v = v; }
    }
    for (int k = 0; k < nc; k++)
        for (int r = 4; r <= 16; r += 4) {
            ivec2 q;
            if (!bd_spot(pl, idx, type, c[k].p, r, r + 3, &q)) continue;
            int close = 0;   // APART
            for (int i = 0; i < g_wn_n && !close; i++) close = (side >> g_wns[i].owner & 1) && ivec2_dist2(g_wns[i].at, q) < WB_APART * WB_APART;
            if (!close && !raiders_near(pl, q, 12)) { *out = q; return 1; }
        }
    return 0;
}
// the crew of a Wonder going up: up to want at it, the least missed sent (those sent now)
internal int wb_crew(ee_player *pl, unsigned idx, ee_unit *site, int want) {
    static ee_unit *cit[1024];
    int n = 0, has = 0, sent = 0, kind;
    ivec2 p = unit_get_tile(site);
    unsigned land = area_id(p, 2);
    if (raiders_known(pl, p, 8)) return 0;
    FOR_PLAYER_UNITS(u, pl) {
        if (!is_citizen_type(unit_type_id(u)) || !unit_alive(u) || !unit_on_map(u)) continue;
        ee_goal *g = unit_get_goal(u);
        if (g && !strcmp(rtti_name(g), "EEUGBuildRepair@@")) { has += goal_get_building(g) == site; continue; }
        if (n < 1024 && !pc_held(u) && (citizen_free(u, 0) || citizen_free(u, 1)) && cl_may(u, CLP_ROUTINE, CLW_BUILD) && area_id(unit_get_tile(u), 2) == land) cit[n++] = u;
    }
    for (; has + sent < want && n; ) {
        int b = -1;
        float bs = 1.0e9f;
        for (int k = 0; k < n; k++) {
            float v = sqrtf((float)ivec2_dist2(unit_get_tile(cit[k]), p)) + (float)bd_leaves(idx, cit[k], &kind);
            if (v < bs) { bs = v; b = k; }
        }
        if (!bd_send(pl, cit[b], site)) break;
        cit[b] = cit[--n];
        sent++;
    }
    return sent;
}
internal int wb_lay(ee_player *pl, unsigned idx, struct wb_st *b, int type, uint32_t side, const char *what, uint32_t now) {
    ivec2 at;
    if (b->spot_t && now >= b->spot_t && now - b->spot_t < WB_AGAIN) { b->why = "no place by a town of its lately"; return 0; }
    if (!wb_spot(pl, idx, type, side, &at)) { b->spot_t = now ? now : 1; b->why = "no place by a town of its"; return 0; }
    ee_unit *u = lay_foundation(pl, type, at.x, at.y);
    if (g_log) log_locked("# wonder: P%u at %.1f min: builds the %s at %d,%d (territory %u) - %s%s\n", idx, now / 60000.0, g_unit_ident[type], at.x, at.y, ter_near(at.x, at.y), what, u ? "" : ": refused");
    if (!u) { b->spot_t = now ? now : 1; return 0; }
    b->laid++;
    if (g_wn_n < WN_MAX) g_wns[g_wn_n++] = (struct wn){ u, (uint32_t)unit_get_serial(u), 0, at, (uint8_t)idx, 0, 0 };   // the next look's own count, now
    return 1;
}
internal void wonder_build_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    struct wb_st *b = &g_wb[idx];
    if (now < b->t) memset(b, 0, sizeof *b);
    if (b->t && now - b->t < WB_EVERY) return;
    int first = !b->t;
    b->t = now ? now : 1;
    memset(g_wb_hold[idx], 0, sizeof g_wb_hold[idx]); memset(g_wb_want[idx], 0, sizeof g_wb_want[idx]);
    if (!ut_has(UT(W_TEMPLE_OF_ZEUS))) return;
    uint32_t side = wn_side((int)idx);
    int mine = wn_of(1u << idx, 1), open = 0, cit = workforce(pl);
    if (!first && mine < b->built) {
        b->lost += (unsigned)(b->built - mine); b->lost_t = now ? now : 1; b->win = 0;
        if (g_log) log_locked("# wonder: P%u at %.1f min: lost one of its own (%d left, %u lost so far)\n", idx, now / 60000.0, mine, b->lost);
    }
    if (!first && mine > b->built) b->finished += (unsigned)(mine - b->built);
    b->built = mine;
    for (int i = 0; i < g_wn_n; i++) open += g_wns[i].owner == idx && !g_wns[i].built;
    for (int i = 0; i < g_wn_n && open; i++) {   // THE CREWS
        const struct wn *w = &g_wns[i];
        if (w->owner != idx || w->built || !unit_alive(w->u) || unit_get_serial(w->u) != (int)w->id) continue;
        if (unit_get_hp(w->u) <= 1) for (int r = 2; r < 7; r++) { int c = unit_cost(pl, unit_type_id(w->u), r); g_wb_hold[idx][r] += c; g_wb_want[idx][r] += c; }   // paid when its building starts
        int want = cit / WB_CREW_SHARE / open;
        wb_crew(pl, idx, w->u, want > WB_CREW ? WB_CREW : want < 2 ? 2 : want);
    }
    b->why = NULL;
    int need = g_wn_need, all = wn_of(side, 0), missing = need > all ? need - all : 0, nsol = 0;
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        nsol += td && unit_alive(u) && ms_land_soldier(u, td);
    }
    if (b->lost && b->lost_t && now >= b->lost_t && now - b->lost_t < WB_MOURN * (b->lost < 4 ? b->lost : 4)) b->why = "one of its own lost lately";
    else if (cit < g_min_workforce) b->why = "too few citizens";
    else if (nsol < WB_ARMY) b->why = "no army";
    else if (g_wna[idx].dphase == WN_COUNT) b->why = "another side's countdown runs";
    int may = !b->why;
    if (may && (!need || missing != 1)) {   // FOR WHAT IT GIVES
        int best = -1;
        float bv = WB_GAIN;
        for (int k = 0; k < WBK_N; k++) {
            int t = wb_type(k);
            if (!ut_has(t) || wb_has(1u << idx, t) || !prio_buildable(pl, t)) continue;
            float c = wb_price(pl, t), v = c > 0 ? wb_worth(pl, idx, k) / c : 0;
            if (v > bv) { bv = v; best = t; }
        }
        if (best >= 0) {
            float price[7] = { 0 };
            for (int r = 2; r < 7; r++) price[r] = (float)unit_cost(pl, best, r);
            if (!open) wb_hold(pl, idx, price);
            if (open) b->why = "one going up";
            else if (!bd_pays(pl, best, g_bd_com[idx])) b->why = "for its gift: not its price yet";
            else wb_lay(pl, idx, b, best, side, "for what it gives", now);
            goto log;
        }
    }
    if (may && missing > 0 && missing <= WBK_N) {   // TO WIN
        int type[WBK_N], n = 0;
        float price[7] = { 0 };
        for (int pass = 0; pass < 2; pass++)   // those its side has none of first
            for (int k = 0; k < WBK_N && n < missing; k++) {
                int t = wb_type(k);
                if (!ut_has(t) || !prio_buildable(pl, t) || wb_has(side, t) == !pass) continue;
                type[n++] = t;
            }
        int hold = wb_can_hold(idx, b, side);
        for (int k = 0; k < n; k++) for (int r = 2; r < 7; r++) price[r] += (float)unit_cost(pl, type[k], r);
        float wait = wb_wait(pl, idx, price);
        int soon = wait <= WB_SOON, there = wait <= 0, was = b->win;
        b->win = n == missing && hold && (soon || was);
        if (b->win != was && g_log)
            log_locked("# wonder: P%u at %.1f min: %s - its side's army %.0f against the strongest other's %.0f, all others' %.0f; %d of %d Wonders to build\n", idx, now / 60000.0,
                       b->win ? "goes for the win by Wonders" : "no longer goes for the win by Wonders", (double)b->own, (double)b->top, (double)b->all, missing, need);
        if (b->win) {
            wb_hold(pl, idx, price);
            if (!there) b->why = "to win: not their price yet";
            else if (!b->spot_t || now < b->spot_t || now - b->spot_t >= WB_AGAIN)
                for (int k = 0; k < n; k++) if (!wb_lay(pl, idx, b, type[k], side, "to win", now)) break;
            goto log;
        }
        b->why = !hold ? "to win: the others too strong" : "to win: the price too far off";
    } else if (!missing) b->win = 0;
    if (!b->why) b->why = "none worth its price";
log:
    if (g_log && (first || now - b->log_t >= 120000)) {
        b->log_t = now ? now : 1;
        log_locked("# wonder build: P%u at %.1f min: %d of its own finished, %d going up, its side %d of %d to win (laid %u, finished %u, lost %u so far)%s%s | army %.0f, the strongest other's %.0f, all %.0f | worth Zeus %.1f, Coliseum %.1f, Ishtar %.1f times the price\n",
                   idx, now / 60000.0, mine, open, all, need, b->laid, b->finished, b->lost, b->why ? " - none now: " : "", b->why ? b->why : "", (double)b->own, (double)b->top, (double)b->all,
                   (double)(wb_worth(pl, idx, WBK_ZEUS) / (wb_price(pl, wb_type(WBK_ZEUS)) + 1)), (double)(wb_worth(pl, idx, WBK_COLISEUM) / (wb_price(pl, wb_type(WBK_COLISEUM)) + 1)),
                   (double)(wb_worth(pl, idx, WBK_ISHTAR) / (wb_price(pl, wb_type(WBK_ISHTAR)) + 1)));
    }
}
