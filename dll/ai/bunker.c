// BUNKERS: the Fortress (type 672, CLS_FORTRESS, tech 3072 - Copper Age) holds units like a transport (type +0x54C
// capacity, 40): inside they are off the map, safe, and (the playtester) don't count toward the population limit. The
// game's AI never builds or uses it. The playtester's uses: citizens out of bombing runs, a refuge for an outpost's
// gatherers until an army comes, a reserve at low population limits that replaces losses at once. A garrison is
// something else (the playtester): citizens put into a building for good, to upgrade it (type +0x550, its most: Town
// Center 15, Capitol 50, Settlement 5, Granary 8; the trigger attribute Garrison Level) - no shelter. Included by eeaimod.c
// after landing.c (the load goal as the transports': EEUGLoadTransport 0x61487F on the holder, its part for each unit).

#define FORTRESS_TYPE UT(B_FORTRESS)
// (TOWN GUARDS - town_guards, a fortress at each front station filled from the soldiers round it: gone 2026-11-30, the
// reserve that fills fortresses runs only with the game's computer player on; the player: "we can rebuild them later if
// the need arises")
internal int g_bk_shelter = 0, g_v_bk_shelter = -1;   // [autotest] shelter_build, v_shelter_build: the shelter's Fortress with the game's computer player off (shelf_off_tick THE SHELTER'S TOO; off)
internal void bunker_install(void) {
    if (g_autotest) { g_bk_shelter = ini_int("autotest", "shelter_build", 0, g_ini); g_v_bk_shelter = ini_int("autotest", "v_shelter_build", -1, g_ini); }
}
internal int bk_capacity(ee_unit *u) {   // what a building holds as a transport does, 0 = none
    ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
    // (Art of Conquest's Teleporter is of the Fortress's class: no shelter, no reserve - teleporter.c)
    return td && unit_type_get_class_id(td) == CLS_FORTRESS && unit_type_get_id(td) != UT(B_TELEPORTER) ? unit_type_get_transport_capacity(td) : 0;
}
internal int bk_held(ee_unit *u) { return unit_count_inside(u); }   // units inside
// the room a unit takes inside (its type's transport size: a Phalanx 1, a Bronze Cavalry 2 - read in the player's game
// of 2026-11-16), and what a holder has left of its capacity by them (a Fortress 40): its head count was no guide -
// the reserve's Fortresses stood at 23-24 for 10 minutes, the next 5 ordered in every 10 s never got in
internal int bk_space(ee_unit *f) {
    int n = bk_held(f), used = 0;
    ee_unit **in = n > 0 ? (ee_unit **)vector_first(unit_inside_at(f) - 4) : NULL;
    for (int i = 0; in && i < n; i++) used += unit_transport_size(in[i]);
    return bk_capacity(f) - used;
}

struct bk_scan { ee_player *pl; ivec2 p; int r, nf, nc; ee_unit *f[8], *c[128]; };
internal void bk_unit(ee_unit *u, void *ctx) {
    struct bk_scan *b = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    int t = unit_type_get_id(td);
    if (unit_get_owner(u) != b->pl || !unit_alive(u) || ivec2_dist2(unit_get_tile(u), b->p) > b->r * b->r) return;
    if (bk_capacity(u) > 0 && b->nf < 8) b->f[b->nf++] = u;   // LIMIT: a pipe command's
    else if (is_citizen_type(t) && b->nc < 128) b->c[b->nc++] = u;   // LIMIT: a pipe command's
}
// the holder loads these units (each walks in): 1 if ordered
internal int bk_load(ee_unit *f, ee_unit **units, int n) {
    if (!n) return 0;
    ee_goal *g = goal_load(f, units, n);
    if (!g) return 0;   // refused: deleted by unit_goal, no parts from it
    for (int j = 0; j < n; j++) unit_goal(units[j], goal_load_part(g), 0, 0x1F40);
    return 1;
}
// the holder lets everyone out: 1 if ordered. The game takes an unload to a spot it can't put them on and does nothing:
// on the player's save "standing army" P7's fortress at 116,334 was told 1394 times in 15 minutes to let its 17 out at
// the tile 3 south and held them all (halberdiers, ballistas - its army and its room); 3 north (its Town Center) and
// 3 north-east the same, 3 east they came out at once. A spot that works isn't told by the tiles' buildings (a guess
// from them ruled out east too), so: 3 tiles out on a side on land, and a holder holding as many at its next unload
// as at this one tries the next side. A holder is its address and serial: a new holder at a gone one's address starts
// on the first side, not on where the gone one's unloads had got to
internal struct { ee_unit *f; int id, side, held; } g_bk_out[128];
internal unsigned g_bk_out_next;
internal int bk_unload(ee_unit *f) {
    static const int dir[8][2] = { { 0, 3 }, { 3, 0 }, { 0, -3 }, { -3, 0 }, { 3, 3 }, { -3, 3 }, { 3, -3 }, { -3, -3 } };
    int fx = unit_get_x(f), fy = unit_get_y(f), held = bk_held(f), k = 0, id = unit_get_serial(f);
    while (k < 128 && g_bk_out[k].f != f) k++;
    if (k < 128 && g_bk_out[k].id != id) g_bk_out[k].f = NULL;   // a gone holder's: this holder's slot from now on
    if (k == 128 || !g_bk_out[k].f) {
        if (k == 128) k = (int)(g_bk_out_next++ & 127);
        g_bk_out[k].f = f; g_bk_out[k].id = id; g_bk_out[k].side = 0; g_bk_out[k].held = -1;
    }
    else if (g_bk_out[k].held == held) g_bk_out[k].side = (g_bk_out[k].side + 1) & 7;   // nothing came out the last time
    g_bk_out[k].held = held;
    int s = g_bk_out[k].side;
    for (int t = 0; t < 8 && !area_id(iv2(fx + dir[s][0], fy + dir[s][1]), 2); t++) s = (s + 1) & 7;
    g_bk_out[k].side = s;
    ee_goal *g = goal_unload(f, fx + dir[s][0], fy + dir[s][1], 1);
    return g ? unit_goal(f, g, 0, 0x1F40) : 0;
}

// LET OUT FEW ([ai_base] stash_let_out_few (gone 2026-11-27: always on); the player 2026-11-19: "units can be selectively orderd out of a fortress ...
// that might makes balancing them esier if not 40 watever drop out when someone isnide is needed"): up to n of the
// units inside f out one at a time, at once beside it (unit_let_out: the click on a held unit's icon), the last in
// first - no unload order, so no side of the fortress the game can't put them on (bk_unload). The number let out: it
// stops at the first refused (a Fortress at the population cap)
internal int bk_let_out(ee_unit *f, int n) {
    int out = 0;
    for (int i = unit_inside_n(f) - 1; i >= 0 && out < n; i--) {   // from the end: one let out shifts only those after it
        if (!unit_let_out(f, unit_inside_get(f, i))) break;
        out++;
    }
    return out;
}
// SHARED ([ai_base] stash_shared (gone 2026-11-27: always on); the player 2026-11-27: "why cant fortress not be shared? the ai alredy knows how to
// get single units out, free shelf/reserve storage should be one number"): with LET OUT FEW and the game's computer
// player off a Fortress holds the shelf's citizens and the reserve's soldiers together - each side counts and lets out
// its own kind (bk_held_kind, bk_let_out_kind), one unit at a time; only a Fortress sheltering citizens under fire is
// nobody else's. Their free places are one number: no Fortress is built for the reserve while the free places of all
// of them hold what it still wants (stations.c FORTRESSES WHERE THEY ARE NEEDED), nor for the shelf while one has room
// (THE SHELF). Before (store: a Fortress the shelf's or the reserve's by who went in first) the shelf put each look's
// 1-3 citizens into another empty Fortress, the reserve built more for its soldiers and the shelf took those too: the
// player's game of 2026-11-27, P6 35 Fortresses to 61 in ten minutes at minute 806, nearly all holding a citizen or two.
#define BK_SHARED(idx) (!GAME_AI(idx))
internal int bk_is_cit(ee_unit *u) {
    ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
    return td && is_citizen_type(unit_type_get_id(td));
}
internal int bk_held_kind(ee_unit *f, int cit) {   // its citizens (cit 1) or the rest, its soldiers (0), inside
    int n = 0;
    for (int i = 0; i < unit_inside_n(f); i++) n += bk_is_cit(unit_inside_get(f, i)) == !!cit;
    return n;
}
internal int bk_let_out_kind(ee_unit *f, int n, int cit) {   // bk_let_out of that kind only
    int out = 0;
    for (int i = unit_inside_n(f) - 1; i >= 0 && out < n; i--) {
        ee_unit *u = unit_inside_get(f, i);
        if (bk_is_cit(u) != !!cit) continue;
        if (!unit_let_out(f, u)) break;
        out++;
    }
    return out;
}

// bunker P x y [r]: P's fortresses within r (10) of x,y and what they hold; bunker P x y r load: they load P's citizens
// there (up to their capacity); bunker P x y r unload: they let everyone out beside them; bunker P x y r out1: each
// lets its last one out alone (unit_let_out, the click on a held unit's icon) (tests)
internal void cmd_bunker(char *out, const char *args) {
    struct bk_scan b = { 0 };
    int p = 0;
    char verb[16] = "";
    b.r = 10;
    if (sscanf(args, "%d %d %d %d %15s", &p, &b.p.x, &b.p.y, &b.r, verb) < 3 || p <= 0 || p >= PLAYER_SLOTS || !game_player(p)) {
        REPLY("error: bunker P x y [r [load|unload|out1]]\n");
        return;
    }
    b.pl = game_player(p);
    grid_each(bk_unit, &b);
    int pop1 = player_population(b.pl, 0, 0), pop2 = player_population(b.pl, 0, 1);
    REPLY("ok: P%d population %d (with fortresses' %d), %d fortresses, %d citizens within %d of %d,%d:", p, pop1, pop2, b.nf, b.nc, b.r, b.p.x, b.p.y);
    int used = 0;
    for (int k = 0; k < b.nf; k++) {
        ee_unit *f = b.f[k];
        int cap = bk_capacity(f), held = bk_held(f), fx = unit_get_x(f), fy = unit_get_y(f);
        REPLY(" [%d,%d %s, hp %d, holds %d of %d", fx, fy, unit_is_built(f) ? "finished" : "going up", unit_get_hp(f), held, cap);
        if (!strcmp(verb, "load")) {
            int n = cap - held;
            if (n > b.nc - used) n = b.nc - used;
            if (n > 0 && bk_load(f, b.c + used, n)) { REPLY(", loads %d", n); used += n; }
        } else if (!strcmp(verb, "unload") && held > 0) {
            if (bk_unload(f)) REPLY(", unloads");
        } else if (!strcmp(verb, "out1") && held > 0) {
            int n = unit_inside_n(f);
            int ok = n > 0 && unit_let_out(f, unit_inside_get(f, n - 1));
            REPLY(", %d listed, one out %s, holds %d", n, ok ? "yes" : "no", bk_held(f));
        }
        REPLY("]");
    }
    REPLY("\n");
}

// SHELTER (no switch since 2026-11-27; it was [ai_base] bunkers): citizens under fire - one of them hurt within 6 tiles in the last 30 s, or enemy
// soldiers within 8 tiles (raiders_near) - go into a fortress of theirs with room within 15 tiles instead of back to
// their drop site (citizens_safety), and come out to work again once nothing has hurt anyone within 10 tiles of the
// fortress for 45 s and no enemy soldiers stand near it. A fortress is built beside the drop site nearest the base
// point (without a fortress within 10 tiles) once enemy aircraft are possible (World War I, an enemy there too) or 3
// citizens were hurt in the last 2 minutes; a second one from 40 citizens. Not through the build queue: the build
// manager's placement (0x46580A) failed every fortress, at a spot or with its own search (0,0) - the foundation is laid
// as the landing's forward base lays its (0x62EF8A, which pays), when it has the wood, 3 gatherers build it, an
// unfinished one gets 2 again every minute (the game's builders mostly finish it first); its wood is held back from
// unit training while it waits (bunker_reserve). tests/scenarios/bombing_late.eeai (the bombing at 35 min, P3 off vs on):
// 20 seeds - workers 57.4 vs 66.2, buildings lost 2.4 vs 1.4, games down to 4-28 workers 4 vs 2 (10-seed batches
// gave 72.6, 61.7 and 52.2 against 53.1: noise); shelling and raid_ww1 (the fortress up only after minute 20 there:
// a WW1 start leaves little wood) about even.
internal int g_bk_res = -1;   // [ai_base] bunker_reserve (below): every player
internal int bk_room(ee_player *pl);
internal struct shelf_st { int want, plenty; unsigned in, out; uint32_t t; } g_shelf[PLAYER_SLOTS];   // the shelf (below): a fortress more wanted, citizens in/out
// BK_MAX fortresses a player (8 until 2026-11-15, the player: "raise it to 64 or something, its not just citecenz, the
// ai should never stop training units if it can help it, if its at its pop limit it should train straight into the
// stash" - stations.c THE RESERVE). store: 1 the shelf's citizens, 2 the reserve's soldiers.
#define BK_MAX 64
internal int g_bk_more[PLAYER_SLOTS];   // stations.c THE RESERVE: more fortresses wanted (FORTRESSES AHEAD)
// stations.c THE RESERVE BY TERRITORY: the territory the next of them goes into (-1: by the base, as before) and the
// place to lay it by there (its town building, else its middle); a territory where none found a place is left out
// BK_TER_NO_T (bk_ter_refused) - else every look tried the same crowded one again
#define BK_TER_NO_T 300000
internal int g_bk_ter[PLAYER_SLOTS] = { [0 ... PLAYER_SLOTS - 1] = -1 };
internal ivec2 g_bk_ter_at[PLAYER_SLOTS];
internal struct { int ter; uint32_t t; } g_bk_ter_no[PLAYER_SLOTS][8];
internal int bk_ter_refused(unsigned pi, int r, uint32_t now) {
    for (int k = 0; k < 8; k++) if (g_bk_ter_no[pslot(pi)][k].t && g_bk_ter_no[pslot(pi)][k].ter == r && now >= g_bk_ter_no[pslot(pi)][k].t && now - g_bk_ter_no[pslot(pi)][k].t < BK_TER_NO_T) return 1;
    return 0;
}
internal int g_res_claim[PLAYER_SLOTS];  // stations.c THE RESERVE: the room the training claims (FULL STEAM) - the shelf keeps it too
// f, all: the fortresses as of the last bk_refresh (every 4 s), fid, aid their serials - read between two refreshes
// only through bk_fo_ok / bk_all_ok (one destroyed since is freed, a new unit may have its address); q the citizens
// queued for each, qid theirs; shelter: when citizens were sent in (the quiet release); walk: units on their way in;
// store: 1 the shelf's, 2 the reserve's
internal struct {
    int nf, nall; ee_unit *f[BK_MAX], *all[BK_MAX]; int fid[BK_MAX], aid[BK_MAX];
    int nq[BK_MAX]; ee_unit *q[BK_MAX][40]; int qid[BK_MAX][40];
    uint32_t build_t, quiet_t[BK_MAX]; unsigned in, out; int need_wood;
    uint32_t shelter[BK_MAX]; int walk[BK_MAX]; uint8_t store[BK_MAX];
} g_bk[PLAYER_SLOTS];
// fortress k of player pi still the one bk_refresh found (by its serial: its memory not read)
internal int bk_fo_ok(unsigned pi, int k) { return unit_same(g_bk[pslot(pi)].f[k], g_bk[pslot(pi)].fid[k]); }
internal int bk_all_ok(unsigned pi, int k) { return unit_same(g_bk[pslot(pi)].all[k], g_bk[pslot(pi)].aid[k]); }
internal int bk_hurt_recent(unsigned pi, int x, int y, int r, uint32_t ms) {
    uint32_t now = game_time();
    int n = 0;
    for (int k = 0; k < HURT_N; k++) {
        typeof(&g_hurt[0].h[0]) h = &g_hurt[pi].h[k];
        if (h->t && now >= h->t && now - h->t <= ms && abs(h->x - x) <= r && abs(h->y - y) <= r) n++;
    }
    return n;
}
internal int expand_building(unsigned idx, ee_unit *b);   // expand.c
struct bk_own {
    ee_player *pl; int nf, nall; ee_unit *f[BK_MAX], *all[BK_MAX]; int fid[BK_MAX], aid[BK_MAX], nw; ee_unit **w;
};
internal ee_unit *bk_walking_into(ee_unit *u) {   // the holder unit u walks into (its load goal's part), else NULL
    ee_goal *g = unit_get_goal(u);
    ee_unit *h = g && goal_is_load(g) ? goal_get_holder(g) : NULL;
    return h != u ? h : NULL;   // the holder's own goal names itself
}
internal void bk_own_unit(ee_unit *u, void *ctx) {   // finished ones (f) and foundations too (all); who walks in (w)
    struct bk_own *o = ctx;
    if (unit_get_owner(u) != o->pl || !unit_alive(u)) return;
    ee_unit *h = bk_walking_into(u);
    if (h) list_add(o->w, o->nw, h);
    if (bk_capacity(u) <= 0) return;
    // an outpost's is its own to build, and no fortress of the base's count
    if (o->nall < BK_MAX && !expand_building(pslot(player_get_index(o->pl)), u)) {
        o->aid[o->nall] = unit_get_serial(u);
        o->all[o->nall++] = u;
    }
    if (unit_is_built(u) && o->nf < BK_MAX) { o->fid[o->nf] = unit_get_serial(u); o->f[o->nf++] = u; }
}
internal void bk_refresh(ee_player *pl, unsigned pi) {   // the player's fortresses (each pass of citizens_safety, every 4 s)
    static struct bk_own o;   // 1 KB of walkers: not on the stack
    ee_unit **w0 = o.w;   // the list kept
    memset(&o, 0, sizeof o);
    o.pl = pl; o.w = w0;
    grid_each(bk_own_unit, &o);
    for (int k = 0; k < o.nf; k++) {
        g_bk[pi].walk[k] = 0;
        for (int j = 0; j < o.nw; j++) g_bk[pi].walk[k] += o.w[j] == o.f[k];
    }
    g_bk[pi].nall = o.nall;
    memcpy(g_bk[pi].all, o.all, sizeof o.all);
    memcpy(g_bk[pi].aid, o.aid, sizeof o.aid);
    // keep each fortress's quiet time, shelter stamp and shelf mark across passes - read from a copy: a fortress finished
    // in an earlier grid cell comes before the old ones, and remapping in place read a slot already written for it. An
    // old one is matched only while still that unit (bk_fo_ok), by its serial too: a new fortress at a destroyed one's
    // address starts afresh
    uint32_t old_q[BK_MAX], old_sh[BK_MAX];
    uint8_t old_st[BK_MAX], old_ok[BK_MAX];
    memcpy(old_q, g_bk[pi].quiet_t, sizeof old_q);
    memcpy(old_sh, g_bk[pi].shelter, sizeof old_sh);
    memcpy(old_st, g_bk[pi].store, sizeof old_st);
    for (int j = 0; j < g_bk[pi].nf; j++) old_ok[j] = (uint8_t)bk_fo_ok(pi, j);
    for (int k = 0; k < o.nf; k++) {
        uint32_t q = 0;
        uint32_t sh = 0;
        uint8_t st = 0;
        for (int j = 0; j < g_bk[pi].nf; j++)
            if (old_ok[j] && g_bk[pi].f[j] == o.f[k] && g_bk[pi].fid[j] == o.fid[k]) {
                q = old_q[j]; sh = old_sh[j]; st = old_st[j];
            }
        g_bk[pi].quiet_t[k] = q;
        g_bk[pi].shelter[k] = sh;
        g_bk[pi].store[k] = st;
    }
    g_bk[pi].nf = o.nf;
    memcpy(g_bk[pi].f, o.f, sizeof o.f);
    memcpy(g_bk[pi].fid, o.fid, sizeof o.fid);
    memset(g_bk[pi].nq, 0, sizeof g_bk[pi].nq);
}
internal unsigned bk_land_of(ivec2 p) {   // the land a building stands on (its own tile may name none)
    unsigned a = area_id(p, 2);
    for (int d = 0; d < 8 && !a; d++) a = area_id(iv2(p.x + 3 * k_rm_dx[d], p.y + 3 * k_rm_dy[d]), 2);
    return a;
}
// citizen u is under fire: queued for the nearest fortress with room within reach tiles - 2 if so, 1 on its way into
// one already. force: whether under fire or not, a fortress on its own land (territories.c: its territory is being lost)
internal int bk_shelter_in(ee_player *pl, ee_unit *u, int force, int reach) {
    unsigned pi = pslot(player_get_index(pl));
    if (!g_bk[pi].nf) return 0;
    int ux = unit_get_x(u), uy = unit_get_y(u), best = -1, bd = reach * reach + 1;
    unsigned land = force ? area_id(iv2(ux, uy), 2) : 0;
    ee_unit *h = bk_walking_into(u);   // on its way into one of them already (the 4 s passes queued it again and again:
    int hid = h ? unit_get_serial(h) : 0;   // (the game's own holder: live; ours checked first, by serial too)
    for (int k = 0; h && k < g_bk[pi].nf; k++)   // the fortress re-ordered, over-filled)
        if (bk_fo_ok(pi, k) && g_bk[pi].f[k] == h && g_bk[pi].fid[k] == hid) return 1;
    if (!force && bk_hurt_recent(pi, ux, uy, 6, 30000) < 1 && !raiders_near(pl, iv2(ux, uy), 8)) return 0;   // not under fire right now
    for (int k = 0; k < g_bk[pi].nf; k++) {
        if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
        ee_unit *f = g_bk[pi].f[k];
        int d = ivec2_dist2(unit_get_tile(f), iv2(ux, uy));
        if (land && bk_land_of(unit_get_tile(f)) != land) continue;
        if (d < bd && (BK_SHARED(pi) || !g_bk[pi].store[k]) && bk_held(f) + g_bk[pi].walk[k] + g_bk[pi].nq[k] < bk_capacity(f) && g_bk[pi].nq[k] < 40) { bd = d; best = k; }
    }
    if (best < 0) return 0;
    g_bk[pi].qid[best][g_bk[pi].nq[best]] = unit_get_serial(u);
    g_bk[pi].q[best][g_bk[pi].nq[best]++] = u;
    return 2;
}
internal int bk_shelter(ee_player *pl, ee_unit *u) { return bk_shelter_in(pl, u, 0, 15); }
internal void bk_flush(ee_player *pl, unsigned pi, uint32_t now) {   // the queued citizens walk in; quiet fortresses let them out
    for (int k = 0; k < g_bk[pi].nf; k++) {
        if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
        ee_unit *f = g_bk[pi].f[k];
        int fx = unit_get_x(f), fy = unit_get_y(f), nq = 0;
        // the queue lasts until the next bk_refresh (the game's computer player off: up to 4 s, a load refused): the
        // citizens still the ones queued only
        for (int j = 0; j < g_bk[pi].nq[k]; j++)
            if (unit_same(g_bk[pi].q[k][j], g_bk[pi].qid[k][j])) {
                g_bk[pi].qid[k][nq] = g_bk[pi].qid[k][j];
                g_bk[pi].q[k][nq++] = g_bk[pi].q[k][j];
            }
        g_bk[pi].nq[k] = nq;
        if (g_bk[pi].nq[k] && bk_load(f, g_bk[pi].q[k], g_bk[pi].nq[k])) {
            g_bk[pi].in += (unsigned)g_bk[pi].nq[k];
            g_bk[pi].quiet_t[k] = 0;
            g_bk[pi].shelter[k] = now ? now : 1;
            if (g_log) fprintf(g_log, "# bunker: P%u at %.1f min: %d citizens into the fortress at %d,%d (holds %d)\n", pi, now / 60000.0, g_bk[pi].nq[k], fx, fy, bk_held(f));
            continue;
        }
        int held = bk_held(f);
        if (held <= 0) {   // empty - unless citizens are still walking in
            if (g_bk[pi].shelter[k] && now - g_bk[pi].shelter[k] > 30000) g_bk[pi].shelter[k] = 0;
            continue;
        }
        if (!g_bk[pi].shelter[k]) continue;   // the reserve's soldiers only: bk_reserve_tick
        if (bk_hurt_recent(pi, fx, fy, 10, 45000) || raiders_near(pl, iv2(fx, fy), 10)) { g_bk[pi].quiet_t[k] = 0; continue; }
        if (tv_unsafe(pi, fx, fy)) { g_bk[pi].quiet_t[k] = 0; tv_count(pi, 3); continue; }   // its territory still being lost (territories.c)
        if (!g_bk[pi].quiet_t[k]) { g_bk[pi].quiet_t[k] = now ? now : 1; continue; }
        if (now - g_bk[pi].quiet_t[k] < 8000) continue;   // two quiet looks
        if (BK_SHARED(pi) ? bk_let_out_kind(f, 40, 1) > 0 : bk_unload(f)) {   // SHARED: its citizens only (the soldiers stay the reserve's)
            g_bk[pi].out += (unsigned)held;
            g_bk[pi].shelter[k] = 0;
            if (g_log) fprintf(g_log, "# bunker: P%u at %.1f min: the fortress at %d,%d lets %d out (quiet)\n", pi, now / 60000.0, fx, fy, held);
        }
    }
}
// builders for fortress b: the n nearest gathering citizens that aren't building it already
internal int bk_builders(ee_player *pl, ee_unit *b, int n) {
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    int bx = unit_get_x(b), by = unit_get_y(b), have = 0, sent = 0;
    if (!rm) return 0;
    struct rm_round way;   // build.c A WAY TO IT
    rm_round_unit(&way, player_get_index(pl), b);
    for (int r = 0; r < 7; r++) {   // already on it
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt; k++) {
            ee_unit *u = deque_at(list, first + k); ee_goal *g = u ? unit_get_goal(u) : NULL;
            if (g && !strcmp(rtti_name(g), "EEUGBuildRepair@@") && goal_get_building(g) == b) have++;
        }
    }
    while (have + sent < n) {
        ee_unit *best = NULL;
        int bd = 0x7FFFFFFF;
        for (int r = 2; r < 7; r++) {
            uint8_t *list = resource_mgr_list_at(rm, r);
            for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt; k++) {
                ee_unit *u = deque_at(list, first + k);
                if (!citizen_free(u, 0) || !rm_round_walks(&way, unit_get_tile(u))) continue;
                int d = ivec2_dist2(unit_get_tile(u), iv2(bx, by));
                if (d < bd) { bd = d; best = u; }
            }
        }
        if (!best) break;
        void *mem = goal_build_alloc();
        if (!mem) break;
        ee_goal *goal = build_goal_init(mem, pl, b, 1);
        if (!unit_goal(best, goal, 0, 0x1F51)) break;   // with the unit type's vf29 (+0x74) as the game's assignment
        sent++;
    }
    return sent;
}
internal void bk_build(ee_player *pl, unsigned pi, uint32_t now) {
    if (g_bk[pi].build_t && now >= g_bk[pi].build_t && now - g_bk[pi].build_t < (g_shelter_urgent[pi] || g_bk_more[pi] > 1 ? 15000u : 60000u)) return;   // under fire, or the reserve wants several: a look every 15 s
    g_bk[pi].build_t = now ? now : 1;
    int e = current_epoch(pl);
    if (e < 2 || e >= epoch_lists()) return;
    for (int k = 0; k < g_bk[pi].nall; k++) {   // unfinished: builders
        if (bk_all_ok(pi, k) && !unit_is_built(g_bk[pi].all[k])) {
            int n = bk_builders(pl, g_bk[pi].all[k], 2);
            if (n && g_log) fprintf(g_log, "# bunker: P%u at %.1f min: %d more builders for the fortress at %d,%d\n", pi, now / 60000.0, n,
                                    unit_get_x(g_bk[pi].all[k]), unit_get_y(g_bk[pi].all[k]));
        }
    }
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL; ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!bm || !rm) return;
    int air = 0, cit = 0;
    for (int q = 1; q < PLAYER_SLOTS && !air; q++) {
        void *o = game_player(q);
        air = o && o != pl && is_enemy(pl, o) && current_epoch(o) >= 9 && e >= 9;
    }
    for (int t = 0; t < 7; t++) cit += (int)deque_count(resource_mgr_list_at(rm, t));
    int want = air || bk_hurt_recent(pi, 0, 0, 10000, 120000) >= 3 ? (cit >= 40 ? 2 : 1) : 0;
    if (g_bk_res >> pi & 1 && bk_room(pl) <= 5 && want < 1) want = 1;   // the reserve: near the population cap
    {   // the shelf, the reserve: full - the reserve asks for as many more as its room ahead takes (stations.c FORTRESSES AHEAD)
        int more = g_bk_more[pi] > 1 ? g_bk_more[pi] : 1;
        if ((g_shelf[pi].want || g_bk_more[pi]) && want < g_bk[pi].nall + more) want = g_bk[pi].nall + more < BK_MAX ? g_bk[pi].nall + more : BK_MAX;
    }
    g_bk[pi].need_wood = 0;
    // shelter_first: its citizens being hurt and a fortress still wanted - the fortress joins the priority list's first
    // row (priority.c g_shelter_urgent: its wood held from every other spender, its foundation refused by no row)
    // - and before that, the first one once enemy aircraft are possible and the economy runs (20 citizens): measured,
    // hurt alone came too late - after the first massed run its wood stock was 30 of the 350, the income gone with the
    // woodcutters, the row held wood that never came (in 2 of 8 games a fortress). Measured (2026-11-12, Small Islands
    // seed 101 from epoch 10, 60 min, 8 games each, off / on): a fortress in 1-2 / 8 of 8 games; 30 B-17s
    // (air_raid.eeai) its citizens at minute 30 / 40 / 50 13 / 5 / 7 against 17 / 15 / 11, with aa_strong 25 / 28 / 26;
    // 30 B-29s 0 / 0 / 0 against 9 / 6 / 0. Ordinary games (h2h, Continental from World War I, 4 AIs, 60 min, 12 games
    // mirrored, B on): alive +0.00 (se 0.09), workers -13 (14), soldiers -8 (10), razed +3 (6) - nothing beyond noise. On.
    g_shelter_urgent[pi] = g_bk[pi].nall < want &&
                           (bk_hurt_recent(pi, 0, 0, 10000, 120000) >= 3 || (air && cit >= 20 && !g_bk[pi].nall));
    g_shelter_wood[pi] = 0;
    if (g_bk[pi].nall >= want) return;
    // 350 wood (0x555710 also wants a free builder at that moment: it passed in 2 of 10 games before minute 20, the
    // game's own builders take the foundation up anyway)
    ee_unit_type *od = type_data(FORTRESS_TYPE);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *tech = od && tt ? tech_tree_lookup(tt, unit_type_get_tech(od)) : NULL;
    int cost = tech && tech_get_data(tech) ? tech_data_get_cost(tech_get_data(tech), 3) : 350;   // the cost lives in its tech (wood)
    if (g_shelter_urgent[pi]) g_shelter_wood[pi] = cost;
    // can't pay yet: saved for (bunker_reserve)
    if (player_get_stock(pl, 3) < cost) { g_bk[pi].need_wood = cost; return; }
    // the drop sites without a fortress within 10 tiles, the nearest the base point first - each tried in turn (the
    // nearest alone stood crowded: the reserve's test, P2 at minute 30-40, one more wanted and none laid, no word), then
    // for the reserve and the shelf the base point itself, further out
    ivec2 base = build_mgr_get_base(bm), cand[18];
    int cd[18], nc = 0, rmax[18];
    // BY TERRITORY (stations.c THE RESERVE BY TERRITORY): the reserve's Fortress goes into the territory whose stash
    // capacity its Fortresses fall shortest of - its drop sites by its town building first, then that building and the
    // territory's middle themselves; every spot inside that territory
    int tr = g_bk_more[pi] && g_bk_ter[pi] >= 0 && (unsigned)g_bk_ter[pi] < (unsigned)g_ter.n ? g_bk_ter[pi] : -1;
    if (tr >= 0) base = g_bk_ter_at[pi];
    drops_cached(pl);
    for (int i = 0; i < g_drops[pi].n; i++) {
        const struct drop *p = &g_drops[pi].d[i];
        int dd = ivec2_dist2(p->p, base), held_near = 0;
        if (tr >= 0 && ter_near(p->p.x, p->p.y) != (unsigned)tr) continue;
        for (int k = 0; k < g_bk[pi].nall && !held_near; k++)
            held_near = bk_all_ok(pi, k) && abs(unit_get_x(g_bk[pi].all[k]) - p->p.x) <= 10 &&
                        abs(unit_get_y(g_bk[pi].all[k]) - p->p.y) <= 10;
        if (p->food || held_near) continue;
        if (nc == 16 && dd >= cd[15]) continue;   // insertion by distance, the 16 nearest kept
        int j = nc < 16 ? nc++ : 15;
        while (j > 0 && cd[j - 1] > dd) { cand[j] = cand[j - 1]; cd[j] = cd[j - 1]; j--; }
        cand[j] = p->p; cd[j] = dd;
    }
    for (int i = 0; i < nc; i++) rmax[i] = 9;
    if (g_bk_more[pi] || g_shelf[pi].want) { cand[nc] = base; rmax[nc++] = 20; }
    if (tr >= 0) { cand[nc] = g_ter.t[tr].c; rmax[nc++] = 20; }
    if (!nc || prio_refuses(pl, FORTRESS_TYPE)) return;
    const char *why = air ? "aircraft possible" : g_bk_more[pi] ? "the reserve" : g_shelf[pi].want ? "the shelf" : "citizens hurt";
    char whyt[48];
    if (tr >= 0) { snprintf(whyt, sizeof whyt, "the reserve of territory %d", tr); why = whyt; }
    unsigned tland = tr >= 0 ? bk_land_of(g_ter.t[tr].c) : 0;
    for (int c = 0; c < nc; c++) {
        ivec2 d = cand[c];
        for (int r = 4; r <= rmax[c]; r++)
            for (int ax = -r; ax <= r; ax++)
                for (int ay = -r; ay <= r; ay++) {
                    int x = d.x + ax, y = d.y + ay;
                    if ((abs(ax) != r && abs(ay) != r) || (tr >= 0 && (ter_near(x, y) != (unsigned)tr || (tland && area_id(iv2(x, y), 2) != tland))) ||
                        !can_place_open(pl, FORTRESS_TYPE, iv2(x, y)) || !can_place(pl, FORTRESS_TYPE, iv2(x + 1, y + 1)) ||
                        !can_place(pl, FORTRESS_TYPE, iv2(x - 1, y - 1)) || raiders_near(pl, iv2(x, y), 8)) continue;
                    ee_unit *b = lay_foundation(pl, FORTRESS_TYPE, x, y);
                    int sent = b ? bk_builders(pl, b, 3) : 0;
                    if (g_log) fprintf(g_log, "# bunker: P%u at %.1f min: fortress foundation at %d,%d %s, %d builders (%s, %d citizens, %d fortresses)\n", pi,
                                       now / 60000.0, x, y, b ? "laid" : "refused", sent, why, cit, g_bk[pi].nall);
                    return;
                }
    }
    if (tr >= 0) {   // none there: that territory is left out a while (bk_ter_refused)
        int o = 0;
        for (int k = 1; k < 8; k++) if (g_bk_ter_no[pi][k].t < g_bk_ter_no[pi][o].t) o = k;
        g_bk_ter_no[pi][o].ter = tr; g_bk_ter_no[pi][o].t = now ? now : 1;
    }
    if (g_log) fprintf(g_log, "# bunker: P%u at %.1f min: no place for a fortress by %d spots (%s, %d fortresses)\n", pi, now / 60000.0, nc, why, g_bk[pi].nall);
}
// the wood a fortress waits for, held back from unit training (as the fields' wood and a landing's transports)
internal void bunker_reserve(ee_player *pl, int *reserve) {
    if (pl) reserve[3] += g_bk[pslot(player_get_index(pl))].need_wood;
}

// LET OUT FEW: n units out of the fortresses of one kind (store 1 the shelf's, 2 the reserve's) - the nearest to *at
// first, else the reserve's fullest, the shelf's emptiest; none with enemy soldiers within r tiles (0: no look). The number let out; *from the last
// fortress one came out of
internal int bk_let_out_of(ee_player *pl, unsigned pi, int store, int n, int r, const ivec2 *at, ee_unit **from) {
    uint8_t tried[BK_MAX] = { 0 };
    int out = 0;
    while (out < n) {
        int best = -1, bd = 0;
        int sh = BK_SHARED(pi);
        for (int k = 0; k < g_bk[pi].nf; k++) {
            if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
            ee_unit *fo = g_bk[pi].f[k];
            int h = sh ? bk_held_kind(fo, store == 1) : bk_held(fo);   // SHARED: the kind's in any Fortress but a shelter
            if (tried[k] || (sh ? g_bk[pi].shelter[k] != 0 : g_bk[pi].store[k] != store) || h <= 0 || (r > 0 && raiders_near(pl, unit_get_tile(fo), r))) continue;
            int d = at ? ivec2_dist2(unit_get_tile(fo), *at) : store == 1 ? h : -h;   // the shelf's: the emptiest first - a Fortress emptied is the reserve's again
            if (best < 0 || d < bd) { best = k; bd = d; }
        }
        if (best < 0) break;
        tried[best] = 1;
        int got = sh ? bk_let_out_kind(g_bk[pi].f[best], n - out, store == 1) : bk_let_out(g_bk[pi].f[best], n - out);
        if (got > 0 && from) *from = g_bk[pi].f[best];
        out += got;
        if (got > 0 && bk_room(pl) <= 0) break;   // the map full: the next would be refused too
    }
    return out;
}
// ... the fortresses by rank instead (stations.c THE RESERVE BY TERRITORY): the highest first, none of a negative one
internal int bk_let_out_ranked(ee_player *pl, unsigned pi, int store, int n, const int *rank, ee_unit **from) {
    uint8_t tried[BK_MAX] = { 0 };
    int out = 0, sh = BK_SHARED(pi);
    while (out < n) {
        int best = -1;
        for (int k = 0; k < g_bk[pi].nf; k++) {
            if (tried[k] || !bk_fo_ok(pi, k)) continue;   // (none destroyed since the last bk_refresh)
            if ((sh ? !g_bk[pi].shelter[k] && bk_held_kind(g_bk[pi].f[k], store == 1) > 0
                    : g_bk[pi].store[k] == store && bk_held(g_bk[pi].f[k]) > 0) &&
                rank[k] >= 0 && (best < 0 || rank[k] > rank[best])) best = k;
        }
        if (best < 0) break;
        tried[best] = 1;
        int got = sh ? bk_let_out_kind(g_bk[pi].f[best], n - out, store == 1) : bk_let_out(g_bk[pi].f[best], n - out);
        if (got > 0 && from) *from = g_bk[pi].f[best];
        out += got;
        if (got > 0 && bk_room(pl) <= 0) break;
    }
    return out;
}

// RESERVE ([ai_base] bunker_reserve, a mask of players, default all; the playtester: "another use is to amass units at
// lower population limits, so losses can immediately be drawn from them"): units in a fortress don't count toward
// the population (0x556E11 adds them only when asked: (x, 1); the training's room uses (1, 0)). Every 10 s: with the
// map full (population at the cap - 1), up to 10 free land soldiers at home (in no group: 0x4707D8 on the combat
// manager, within 25 tiles of the base point; 4 stay out) go into the fortress with the most room, and training fills
// the map again; once the population is 4 below the cap with nothing loaded for a minute (losses), or enemy soldiers
// come within 20 tiles of it, the fullest fortress lets everyone out (not one where citizens shelter). The room the
// training sees (cap - in production - population) was no guide: its count of units in production ran up to 16-30
// while nothing came out, the reserve filled to 39 and never let anyone out - P3's losses fell (23 -> 14), its kills
// didn't rise. tests/scenarios/lowpop.eeai (unit_limit 60 = 20 a player, cap 30; 10 seeds, P3 off vs on): kills 21.3 vs 21.3,
// losses 23.1 vs 19.0, buildings lost 9.4 vs 9.5 - no clear gain: of 153 soldiers ordered in, about 30 were inside at
// once (the AI's own groups take free soldiers back), and its units-in-production count, not the cap, held training
// back - the mod's own orders queued with no room (fixed: train_room, econ.c). With that, 20 seeds, P3 off vs on (both
// with train_room): P3 kills 22.7 vs 28.8, losses 27.2 vs 23.2, P2's losses 21.7 vs 27.4. On.
// The combat manager's free test doesn't see attack-group membership (army.c ou_members): on the player's game
// (2026-10-28, minute 642) P6 ordered 10 soldiers in every 10 s for over 10 minutes, both fortresses stayed at 28 of
// 40 ("1015 in, 338 out") - nearly all of its soldiers were in attack subgroups (423 of 426 on a copy of that save), so
// most likely their subgroups took them back on the way. Members of the attack subgroups are left out (not measured).
internal unsigned g_bk_res_in[PLAYER_SLOTS], g_bk_res_out[PLAYER_SLOTS];
internal uint32_t g_bk_res_load_t[PLAYER_SLOTS];
internal int ou_members(ee_player *pl, ee_unit **out, int max);   // army.c
internal ee_unit *g_bk_mem[4096];
internal int g_bk_mem_id[4096], g_bk_nmem;   // the members' serials, sorted: looked up by serial, never by address
internal int bk_room(ee_player *pl) {   // cap - population on the map (the fortresses' units left out)
    int cap = unit_limit(pl);
    return cap - player_population(pl, 0, 0);
}
// the room the training still has: the population's less the units its buildings have queued (econ.c units_queued,
// not the unit manager's count, which drifts). The shelf and the reserve (stations.c) stash and let out by it - by the
// population's alone the player's game of 2026-11-16 (P2, minute 118-125) put 20 citizens in and let them out
// again 10-20 s later, before the soldiers ordered into their places came out, every 20 s for 8 minutes: the room
// the stash makes is the training's, and nobody comes out into places already ordered
internal int bk_room_free(ee_player *pl) {
    return bk_room(pl) - units_queued(pl);
}
struct bk_free { ee_player *pl; ee_combat_mgr *cm; ivec2 b; int n; ee_unit *u[64]; };
internal void bk_free_unit(ee_unit *u, void *ctx) {
    struct bk_free *f = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    if (unit_get_owner(u) != f->pl || !unit_alive(u) || !td || f->n >= 64) return;
    if (ivec2_dist2(unit_get_tile(u), f->b) > 25 * 25 || !is_soldier(td) || is_ship_or_air(td)) return;
    int id = unit_get_serial(u);
    if (sim_bsearch(&id, g_bk_mem_id, (size_t)g_bk_nmem, sizeof *g_bk_mem_id, ter_int_cmp)) return;
    if (combat_mgr_unit_free(f->cm, unit_get_physics(u))) f->u[f->n++] = u;
}
internal void bk_reserve_tick(ee_player *pl, unsigned pi, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (!(g_bk_res >> pi & 1) || !g_bk[pi].nf) return;
    if (last[pi] && now >= last[pi] && now - last[pi] < 10000) return;
    last[pi] = now ? now : 1;
    int room = bk_room(pl), threat = -1;
    for (int k = 0; k < g_bk[pi].nf && threat < 0; k++) {
        if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
        ee_unit *fo = g_bk[pi].f[k];
        if (!g_bk[pi].shelter[k] && !g_bk[pi].store[k] && bk_held(fo) > 0 && raiders_near(pl, unit_get_tile(fo), 20)) threat = k;
    }
    if (room <= 1 && threat < 0) {
        void *cm2 = player_get_civ_mgr(pl);
        ee_build_mgr *bm = cm2 ? civ_mgr_get_build_mgr(cm2) : NULL;
        struct bk_free f = { pl, player_get_combat_mgr(pl), bm ? build_mgr_get_base(bm) : iv2(0, 0), 0, { 0 } };
        if (!f.cm || !bm) return;
        g_bk_nmem = ou_members(pl, g_bk_mem, 4096);
        for (int k = 0; k < g_bk_nmem; k++) g_bk_mem_id[k] = unit_get_serial(g_bk_mem[k]);
        sim_sort(g_bk_mem_id, (size_t)g_bk_nmem, sizeof *g_bk_mem_id, ter_int_cmp);   // game/territory.c's int order
        int best = -1, space = 0;
        grid_each(bk_free_unit, &f);
        for (int k = 0; k < g_bk[pi].nf; k++) {
            if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
            int s = bk_capacity(g_bk[pi].f[k]) - bk_held(g_bk[pi].f[k]) - g_bk[pi].walk[k];
            if (s > space && !g_bk[pi].store[k]) { space = s; best = k; }
        }
        int n = f.n - 4;
        if (n > 10) n = 10;
        if (n > space) n = space;
        if (best < 0 || n <= 0 || !bk_load(g_bk[pi].f[best], f.u, n)) return;
        g_bk_res_in[pi] += (unsigned)n;
        g_bk_res_load_t[pi] = now ? now : 1;
        if (g_log) fprintf(g_log, "# reserve: P%u at %.1f min: room %d - %d soldiers into the fortress at %d,%d (holds %d; %u in, %u out so far)\n", pi,
                           now / 60000.0, room, n, unit_get_x(g_bk[pi].f[best]), unit_get_y(g_bk[pi].f[best]), bk_held(g_bk[pi].f[best]),
                           g_bk_res_in[pi], g_bk_res_out[pi]);
    } else if (threat >= 0 || (room >= 4 && (!g_bk_res_load_t[pi] || now - g_bk_res_load_t[pi] >= 60000))) {
        int best = threat, held = threat >= 0 ? bk_held(g_bk[pi].f[threat]) : 0;
        for (int k = 0; k < g_bk[pi].nf && threat < 0; k++) {
            if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
            ee_unit *fo = g_bk[pi].f[k];
            int h = bk_held(fo);
            if (h > held && !g_bk[pi].shelter[k] && !g_bk[pi].store[k]) { held = h; best = k; }
        }
        if (best < 0) return;
        ee_unit *fo = g_bk[pi].f[best];
        if (!bk_unload(fo)) return;
        g_bk_res_out[pi] += (unsigned)held;
        if (g_log) fprintf(g_log, "# reserve: P%u at %.1f min: room %d%s - the fortress at %d,%d lets %d out (%u in, %u out so far)\n", pi, now / 60000.0,
                           room, threat >= 0 ? ", enemies near" : "", unit_get_x(fo), unit_get_y(fo), held, g_bk_res_in[pi], g_bk_res_out[pi]);
    }
}

// THE SHELF ([ai_base] shelve_citizens (gone 2026-11-27: always on); the player: P6 sat at the population limit with 460 citizens and 100000+ of
// every resource, nothing it could train had room - fortresses are great for that, shelve unused citizens for later
// instead of deleting them): every 10 s, while the population stands at the cap (cap - population on the map <= 5, units
// queued waiting: the in production count alone is no guide - P6 in that save had 480 queued with 500 places free, its
// stables working flat out) and food, wood, gold and iron each lie at shelve_stock or more, up to 20 citizens go into
// a fortress of the shelf - the nearest gatherers (not builders) of the resource with the most in stock, never fewer
// than cap / 8 (at least 40) left out - and no new citizens are trained (hook_cit_wanted: no more than there are); with no room in the shelf's
// fortresses one more is built (up to 8). Out again, a fortress a time: once one of those four falls under half of
// shelve_stock, or the citizens out are under 3/4 of what is kept out (losses). The shelter and the reserve keep off
// the shelf's fortresses; enemies near one keep them in.
// Two faults the player's game "standing army" showed (2026-10-27, P6 at minute 650: 935 citizens sent in, 16 finished
// fields without a farmer): the citizens out were counted from the resource lists, which keep the shelved ones too
// (idle, at -10000) - the count never fell, so shelving went on while any fortress had room; and with food just over
// shelve_stock its farmers went in first among the nearest (54 farmers to 32 in two minutes), the fields stood empty,
// food fell under half and the fortress let them out again. Only citizens on the map count now, and no gatherer of a
// resource under twice shelve_stock goes in.
// PLENTY (the player 2026-11-15, his P4 with 92,000 food and 134,000 wood, 262 of its 369 citizens on them: "at 50k
// food and wood it should stash most citezens in fortresses to make space for more millitary"): with 50,000 of
// food and of wood in the bank the gatherers of those two go onto the shelf once the map is full (ONLY FOR ROOM) and
// whatever gold and iron stand at (they are what it is short of then: their miners stay), down to the same citizens
// kept out; out again once food or wood falls under half of that. (The first rule; THE POOL below replaced the bank's number.)
// THE POOL instead (the player, later that day: "i think we need a pool of unneeded citezens ... they do building ->
// populate mines -> work exxess food and wood -> stash if in the way"): no bank's number - the farmers and wood
// cutters beyond what food and wood need (work.c wk_pool) go in when the map is full, as many as the pool has; out
// again when the map has room for a fortress of them, or when the needs are 5 citizens short.
internal int wk_pool(unsigned idx, int sp[7]);   // work.c
internal int g_shelve_stock = 5000;
internal int shelf_rich(ee_player *pl, int k) {   // food, wood, gold and iron each at k or more
    return player_get_stock(pl, 2) >= k && player_get_stock(pl, 3) >= k && player_get_stock(pl, 5) >= k &&
           player_get_stock(pl, 6) >= k;
}
internal int shelf_keep(ee_player *pl) { int k = unit_limit(pl) / 8; return k > 40 ? k : 40; }
internal int shelf_held(unsigned pi) {   // citizens on the shelf (its fortresses hold only them)
    int n = 0;
    int sh = BK_SHARED(pi);   // SHARED: the citizens in any Fortress but a shelter
    for (int k = 0; k < g_bk[pi].nf; k++)   // (asked between two bk_refresh: none destroyed since)
        if ((sh ? !g_bk[pi].shelter[k] : g_bk[pi].store[k] == 1) && bk_fo_ok(pi, k))
            n += sh ? bk_held_kind(g_bk[pi].f[k], 1) : bk_held(g_bk[pi].f[k]);
    return n;
}
// hook_cit_wanted (citizens.c): while the shelf works or holds citizens, no more than there are - on the map or in it
internal int shelf_wanted(ee_player *pl, int n, int have) {
    unsigned pi = pslot(player_get_index(pl));
    uint32_t now = game_time();
    int on = g_shelf[pi].t && now >= g_shelf[pi].t && now - g_shelf[pi].t < 30000;
    return (on || shelf_held(pi) > 0) && n > have ? have : n;
}
// the game's computer player off: nobody keeps its resource lists (a citizen in the wood list mines gold by work.c's
// order - the first probe shelved the miners and the army's gold with them): what a citizen gathers is its goal's site
internal int shelf_res(ee_unit *u) {   // 2 food .. 6 iron, 0 none
    ee_goal *g = unit_get_goal(u);
    ee_unit *site = g && !strcmp(rtti_name(g), "EEUGGather@@") ? goal_get_site(g) : NULL;
    ee_unit_type *sd = site ? unit_get_type_data(site) : NULL;
    if (!sd || !unit_alive(site)) return 0;
    int r = is_field_type(unit_type_get_id(sd)) ? 2 : unit_get_resource(site);
    return r >= 2 && r <= 6 ? r : 0;
}
internal int bk_holds_soldiers(ee_unit *f) {   // the first unit inside is no citizen
    if (bk_held(f) <= 0) return 0;
    ee_unit *in = ((ee_unit **)vector_first(unit_inside_at(f) - 4))[0];
    ee_unit_type *td = in ? unit_get_type_data(in) : NULL;
    return td && !is_citizen_type(unit_type_get_id(td));
}
internal int shelf_citizens_out(ee_player *pl) {
    if (!GAME_AI(pslot(player_get_index(pl)))) {
        int n = 0;
        FOR_PLAYER_UNITS(u, pl) {
            ee_unit_type *td = unit_get_type_data(u);
            n += td && is_citizen_type(unit_type_get_id(td)) && unit_alive(u) && unit_on_map(u) && !bk_walking_into(u);
        }
        return n;
    }
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    int n = 0;
    for (int r = 0; rm && r < 7; r++) {
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned k = 0, first = deque_front(list), cnt = deque_count(list); k < cnt; k++) {
            ee_unit *u = deque_at(list, first + k);
            n += u && unit_alive(u) && unit_on_map(u);   // not in a fortress
        }
    }
    return n;
}
// ROOM FOR THE ARMY (citizens.c AS MANY AS ARE USABLE): the map full and the bank pays for soldiers: as many citizens as
// the training claims a look go onto the shelf whatever the work, those of food or wood, of which the bank has more,
// first (never the miners; shelf_keep of them stay out); none comes out again while the bank pays, and not for
// BK_TRAIN_MS (without it 158 in and 153 out in ten minutes). Until 2026-12-20 only up to a share of the cap for all that are
// no citizens ([ai_base] citizen_army_share, 40%): 120 of 300 with the ships and priests, 112 there when the map was full
// - the player wanted no such number. The room alone, head-to-head (seeds 861-866, 12 games a map; with -
// without): soldiers gigantic Continental +17 (se 12), gigantic Plains +8 (12), large Continental +2 (16). No Fortress stands and none is to be had (the first two epochs, a scenario without it): those past the game's
// share of the cap are let go instead (shelf_let_go) - a place in a Fortress costs 9 wood, a citizen trained again 50 food.
// The reserve (stations.c) sends no soldiers in meanwhile
#define BK_FULL 5
#define BK_TRAIN_MS 120000
internal int prio_buildable(ee_player *pl, int t);   // priority.c
internal int ap_training_pays(ee_player *pl, unsigned idx);   // army.c
internal int bk_fortress(ee_player *pl, unsigned pi) {   // one stands, or the game offers it now
    return g_bk[pi].nf > 0 || (ut_has(FORTRESS_TYPE) && prio_buildable(pl, FORTRESS_TYPE));
}
internal int shelf_for_army(ee_player *pl, unsigned pi) {
    if (GAME_AI(pi) || bk_room_free(pl) > BK_FULL || !ap_training_pays(pl, pi)) return 0;
    int n = g_res_claim[pi] > BK_FULL ? g_res_claim[pi] : BK_FULL, spare = shelf_citizens_out(pl) - shelf_keep(pl);
    if (n > spare) n = spare;
    return n > 0 ? n : 0;
}
// stations.c THE RESERVE: the shelf has citizens to take in (PLENTY: food and wood lie there, more citizens out than
// are kept) - they go first, a soldier on the map is worth more than a wood cutter at the 200,000th wood
internal int shelf_first(ee_player *pl, unsigned pi) {
    int sp[7];
    (void)pl;
    return !GAME_AI(pi) && wk_pool(pi, sp) > 0;
}
internal void shelf_tick(ee_player *pl, unsigned pi, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    if (current_epoch(pl) < 2) { g_shelf[pi].want = 0; return; }
    if (last[pi] && now >= last[pi] && now - last[pi] < 10000) return;
    last[pi] = now ? now : 1;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!um || !rm) return;
    int keep = shelf_keep(pl), out = shelf_citizens_out(pl);
    int room = GAME_AI(pi) ? unit_limit(pl) - player_population(pl, 1, 0) : bk_room_free(pl), queued = unit_mgr_get_in_production(um);   // off: the training's room (bk_room_free)
    if (!GAME_AI(pi) && g_res_claim[pi] > 0) {   // FULL STEAM: a place kept for each production building (the shelf stashed for the last 5 only)
        int q = units_queued(pl);
        room = bk_room(pl) - (q > g_res_claim[pi] ? q : g_res_claim[pi]);
    }
    g_shelf[pi].want = 0;
    // the game's computer player off: a fortress with units inside is the shelf's - nobody else fills one then (the
    // shelter and the reserve are the game's assignment hook's), and which were its is not in a save: after a load
    // they stood full for good, no citizen out, none more in
    // by who is inside: the reserve's soldiers (stations.c) or its citizens
    if (!GAME_AI(pi) && !BK_SHARED(pi))
        for (int k = 0; k < g_bk[pi].nf; k++)
            if (!g_bk[pi].store[k] && !g_bk[pi].shelter[k] && bk_fo_ok(pi, k) && bk_held(g_bk[pi].f[k]) > 0)
                g_bk[pi].store[k] = bk_holds_soldiers(g_bk[pi].f[k]) ? 2 : 1;
    int sp[7] = { 0 }, taken[7] = { 0 };
    int pool = GAME_AI(pi) ? 0 : wk_pool(pi, sp), army = shelf_for_army(pl, pi);
    if (army > pool) { pool = army; sp[2] = sp[3] = army; }   // ROOM FOR THE ARMY
    int plenty = pool > 0, rich = shelf_rich(pl, g_shelve_stock);
    if (shelf_held(pi) <= 0 && !plenty) g_shelf[pi].plenty = 0;
    if (!GAME_AI(pi) && pool <= 0 && room > 5 && shelf_held(pi) > 0 && ap_training_pays(pl, pi)) return;   // ROOM FOR THE ARMY: the room is the training's
    if (!GAME_AI(pi) && pool <= 0 && g_shelf[pi].t && now >= g_shelf[pi].t && now - g_shelf[pi].t < BK_TRAIN_MS) return;   // ROOM FOR THE ARMY: the training's
    // out again: the fullest of the shelf's, if quiet
    if (GAME_AI(pi) ? !shelf_rich(pl, g_shelve_stock / 2) || out < keep * 3 / 4 : pool <= -5) {
        if (!GAME_AI(pi)) {   // LET OUT FEW: as many as the work is short of (20 a look at most)
            ee_unit *fo = NULL;
            int want = -pool > 20 ? 20 : -pool, got = bk_let_out_of(pl, pi, 1, want, 15, NULL, &fo);
            for (int k = 0; k < g_bk[pi].nf; k++)
                if (g_bk[pi].store[k] == 1 && bk_fo_ok(pi, k) && bk_held(g_bk[pi].f[k]) <= 0 && !g_bk[pi].walk[k])
                    g_bk[pi].store[k] = 0;
            if (!got) return;
            g_shelf[pi].out += (unsigned)got;
            if (g_log) fprintf(g_log, "# shelf: P%u at %.1f min: %d citizens out, one at a time (the work %d short; the last from the fortress at %d,%d; %u in, %u out so far)\n",
                               pi, now / 60000.0, got, -pool, unit_get_x(fo), unit_get_y(fo), g_shelf[pi].in, g_shelf[pi].out);
            return;
        }
        int best = -1, held = 0;
        for (int k = 0; k < g_bk[pi].nf; k++) {
            if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
            ee_unit *fo = g_bk[pi].f[k];
            int h = bk_held(fo);
            if (g_bk[pi].store[k] != 1) continue;
            if (h <= 0 && !g_bk[pi].walk[k]) { g_bk[pi].store[k] = 0; continue; }   // empty: an ordinary fortress again
            if (h > held && !raiders_near(pl, unit_get_tile(fo), 15)) { held = h; best = k; }
        }
        if (best < 0 || !bk_unload(g_bk[pi].f[best])) return;
        g_shelf[pi].out += (unsigned)held;
        if (g_log) fprintf(g_log, "# shelf: P%u at %.1f min: %d citizens out of the fortress at %d,%d (out %d, keep %d, stock %d/%d/%d/%d; %u in, %u out so far)\n",
                           pi, now / 60000.0, held, unit_get_x(g_bk[pi].f[best]), unit_get_y(g_bk[pi].f[best]), out,
                           keep, player_get_stock(pl, 2), player_get_stock(pl, 3), player_get_stock(pl, 5),
                           player_get_stock(pl, 6), g_shelf[pi].in, g_shelf[pi].out);
        return;
    }
    // ONLY FOR ROOM (the player 2026-11-15: "the stash is only to free pop space, if the pop limit has space again the
    // units should go out and do tasks. even citezens farming the 200k th wood are better than them sitting in the
    // stash if the pop isnt actually needed yet for army"): with the game's computer player off a fortress of citizens
    // that fits into the room on the map (5 places kept) comes out - the reserve's soldiers first (stations.c) -,
    // and PLENTY sends nobody in while the map has room.
    if (!GAME_AI(pi)) {
        int sold = 0, ob = -1, oh = 0;
        for (int k = 0; k < g_bk[pi].nf; k++) {
            if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
            int h = bk_held(g_bk[pi].f[k]);
            if (BK_SHARED(pi) ? !g_bk[pi].shelter[k] && bk_held_kind(g_bk[pi].f[k], 0) > 0 : g_bk[pi].store[k] == 2 && h > 0) sold = 1;
            if (g_bk[pi].store[k] == 1 && h > oh && h + 5 <= room && !raiders_near(pl, unit_get_tile(g_bk[pi].f[k]), 15)) { oh = h; ob = k; }
        }
        if (!sold && room > 5) {   // LET OUT FEW: as many as the map has room for (5 places kept, 20 a look at most)
            ee_unit *fo = NULL;
            int got = bk_let_out_of(pl, pi, 1, room - 5 > 20 ? 20 : room - 5, 15, NULL, &fo);
            for (int k = 0; k < g_bk[pi].nf; k++)   // empty: an ordinary fortress again
                if (g_bk[pi].store[k] == 1 && bk_fo_ok(pi, k) && bk_held(g_bk[pi].f[k]) <= 0 && !g_bk[pi].walk[k])
                    g_bk[pi].store[k] = 0;
            if (got) {
                g_shelf[pi].out += (unsigned)got;
                if (g_log) fprintf(g_log, "# shelf: P%u at %.1f min: room %d - %d citizens out, one at a time (the last from the fortress at %d,%d; %u in, %u out so far)\n",
                                   pi, now / 60000.0, room, got, unit_get_x(fo), unit_get_y(fo), g_shelf[pi].in, g_shelf[pi].out);
                return;
            }
        } else if (!sold && ob >= 0) {
            if (bk_unload(g_bk[pi].f[ob])) {
                g_shelf[pi].out += (unsigned)oh;
                if (g_log) fprintf(g_log, "# shelf: P%u at %.1f min: room %d - %d citizens out of the fortress at %d,%d: the map has room for them (%u in, %u out so far)\n",
                                   pi, now / 60000.0, room, oh, unit_get_x(g_bk[pi].f[ob]), unit_get_y(g_bk[pi].f[ob]), g_shelf[pi].in, g_shelf[pi].out);
            }
            return;
        }
    }
    if (room > 5 || (GAME_AI(pi) ? queued < 1 || !rich || out <= keep : !plenty)) return;
    if (plenty) g_shelf[pi].plenty = 1;
    int only_fw = plenty;   // THE POOL: the farmers and the wood cutters beyond the need
    g_shelf[pi].t = now ? now : 1;
    // a fortress of the shelf with room (5 places at least), else an empty one. The shelf's own first, whatever an empty
    // one has more of: by the most space alone an empty one (40) beat its own with one inside (39) - the player's game
    // of 2026-11-27, minute 816: each look's 1-3 citizens into another empty Fortress, the reserve's no longer (a
    // Fortress with citizens in is the shelf's), so the reserve built more for its soldiers and the shelf took those
    // too - P6 35 Fortresses to 61 in ten minutes, nearly all holding a citizen or two
    int best = -1, space = 0, own = 0;
    for (int k = 0; k < g_bk[pi].nf; k++) {
        if (!bk_fo_ok(pi, k)) continue;   // destroyed since the last bk_refresh
        ee_unit *fo = g_bk[pi].f[k];
        int s = bk_capacity(fo) - bk_held(fo) - g_bk[pi].walk[k], mine = g_bk[pi].store[k] == 1;
        if (BK_SHARED(pi)) {   // SHARED: any Fortress but a shelter or one being loaded - the one with the least room that has 5, so they fill up
            s = bk_space(fo) - g_bk[pi].walk[k];
            if (g_bk[pi].shelter[k] || g_bk[pi].walk[k] > 0 || s < 5 || (best >= 0 && s >= space)) continue;
            space = s; best = k;
            continue;
        }
        if (g_bk[pi].shelter[k] || g_bk[pi].store[k] == 2 || (!g_bk[pi].store[k] && bk_held(fo) + g_bk[pi].walk[k] > 0)) continue;
        if (plenty && g_bk[pi].walk[k] > 0) continue;   // a load order replaces the one before: those still walking in were dropped by the next 20's (135 ordered for 23 inside)
        if (mine && s < 5) continue;
        if (mine > own || (mine == own && s > space)) { space = s; best = k; own = mine; }
    }
    if (best < 0 || space < 5) { g_shelf[pi].want = 1; return; }
    int n = only_fw ? pool : out - keep;
    if (n > 20) n = 20;
    if (n > space) n = space;
    int most = 2;   // the resource with the most in stock: its gatherers first
    for (int r = 3; r < (only_fw ? 4 : 7); r++) if (player_get_stock(pl, r) > player_get_stock(pl, most)) most = r;
    ee_unit *fo = g_bk[pi].f[best], *pick[20];
    ivec2 fp = unit_get_tile(fo);
    int np = 0;
    static ee_unit **cand; static uint8_t *cres;
    int ncand = 0, off = !GAME_AI(pi);
    if (off) {
        FOR_PLAYER_UNITS(u, pl) {
            if (!(list_room(cand, ncand + 1) && list_room(cres, ncand + 1))) break;
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !is_citizen_type(unit_type_get_id(td)) || !unit_alive(u) || !unit_on_map(u)) continue;
            int r = shelf_res(u);
            if (r) { cand[ncand] = u; cres[ncand++] = (uint8_t)r; }
        }
    }
    for (int pass = 0; pass < 2 && np < n; pass++)
        while (np < n) {
            ee_unit *bu = NULL;
            int bd = only_fw ? 0x7FFFFFFF : 60 * 60;   // PLENTY: from anywhere (the player's P4, 2026-11-15: 80 went in from within 60 tiles of its three fortresses, then nobody - 200 citizens out, 84,000 food)
            for (int r = 2; r < 7; r++) {
                // never the scarce resource's; THE POOL: no more of one than it has beyond its need
                if ((pass == 0) != (r == most) ||
                    (only_fw ? r > 3 || taken[r] >= sp[r] : player_get_stock(pl, r) < 2 * g_shelve_stock)) continue;
                uint8_t *list = resource_mgr_list_at(rm, r);
                for (unsigned k = 0, first = deque_front(list), cnt = off ? (unsigned)ncand : deque_count(list); k < cnt; k++) {
                    ee_unit *u = off ? (cres[k] == r ? cand[k] : NULL) : deque_at(list, first + k);
                    int d = u ? ivec2_dist2(unit_get_tile(u), fp) : 0x7FFFFFFF, dup = 0;
                    if (d >= bd || !citizen_free(u, 0) || bk_walking_into(u)) continue;
                    for (int j = 0; j < np && !dup; j++) dup = pick[j] == u;
                    if (!dup) { bd = d; bu = u; }
                }
            }
            if (!bu) break;
            pick[np++] = bu;
            if (only_fw) taken[shelf_res(bu)]++;
        }
    if (!np || !bk_load(fo, pick, np)) return;
    g_bk[pi].store[best] = 1;
    g_bk[pi].walk[best] += np;
    g_shelf[pi].in += (unsigned)np;
    if (g_log) fprintf(g_log, "# shelf: P%u at %.1f min: room %d - %d citizens into the fortress at %d,%d (holds %d; out %d, keep %d, stock %d/%d/%d/%d; %u in, %u out so far)\n",
                       pi, now / 60000.0, room, np, fp.x, fp.y, bk_held(fo), out, keep, player_get_stock(pl, 2),
                       player_get_stock(pl, 3), player_get_stock(pl, 5), player_get_stock(pl, 6), g_shelf[pi].in,
                       g_shelf[pi].out);
}

// the game's computer player off: the game's citizen assignment, whose hook kept the fortresses' list and laid them,
// is not called - eeaimod.c calls this instead, every 4 s: the list, the shelf, the fortresses to lay.
// THE SHELTER'S TOO ([autotest] shelter_build, v_shelter_build for the variant players; OFF - the player's call): only
// the shelf's and the reserve's are laid - when this was written nobody walked into a shelter with the game's computer
// player off; since ba12a168 citizens_safety runs then (attack.c: its citizens under fire go into a Fortress within
// reach), but the Fortress to go into is never laid: shelter_first, on by the player's call of 2026-11-12, has done
// nothing since 2026-11-14. With it, under the massed raid (air_raid.eeai, 30 B-17s from minute 14, 8 seeds):
// a Fortress in 0 -> 8 of 8 games, laid at minute 13 - 14 (its 350 wood waits behind the fields'), 20 citizens in by
// minute 17; citizens killed from the air 73.5 -> 64.0 (se 5.3, 4.0), bombers shot down 2.4 -> 6.0 - and the town
// still out by minute 23 - 30 in every game: the raid's runs go at buildings (21 of 23 bombers), the Fortress has
// 2000 hit points and falls within a minute, its citizens die beside it. Held inside between the runs (3 minutes
// after a hit by what it does not see, instead of 45 s: it let 20 out between two runs) they died with it all the
// same - 59.4 killed (3.4), none left at minute 30 against 2.8: not kept.
// Ordinary games, head-to-head mirrored (4 AIs, 60 min, 10 games a map, with it - without): Continental from World War I
// soldiers -12.6 (se 8.4), razed -9.1 (6.3), epoch -0.15 (0.08), workers -10.1 (14.6), alive -0.10 (0.12) - its 350
// wood ahead of everything at 20 citizens (2026-11-12, the game's computer player on, 12 games: soldiers -8 (10),
// workers -13 (14)); Small Islands large from epoch 12 soldiers +5.3 (4.4), losses -21.7 (15.8), razed +3.6 (2.8),
// epoch +0.10 (0.07). No shelter from a raid of that size, a cost on land from the first air age: off.
internal void shelf_let_go(ee_player *pl, unsigned pi, uint32_t now) {   // ROOM FOR THE ARMY without a Fortress
    static struct { uint32_t t; unsigned gone; } st[PLAYER_SLOTS];
    if (now < st[pi].t) memset(&st[pi], 0, sizeof st[pi]);   // a new game
    if (st[pi].t && now - st[pi].t < 10000) return;
    st[pi].t = now ? now : 1;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um || bk_fortress(pl, pi)) return;
    int n = shelf_for_army(pl, pi), past = shelf_citizens_out(pl) - unit_mgr_citizens_wanted(um), ng = 0;
    ee_unit *go[20];
    if (n > past) n = past;
    if (n > 20) n = 20;
    int r = player_get_stock(pl, 2) > player_get_stock(pl, 3) ? 2 : 3;
    for (int pass = 0; pass < 2 && ng < n; pass++, r = 5 - r)
        FOR_PLAYER_UNITS(u, pl) {
            if (ng >= n) break;
            if (bk_is_cit(u) && citizen_free(u, 0) && shelf_res(u) == r) go[ng++] = u;
        }
    for (int k = 0; k < ng; k++) unit_destroy(go[k], 1, 0, 0);
    st[pi].gone += (unsigned)ng;
    if (ng) log_locked("# shelf: P%u at %.1f min: no Fortress to be had - %d citizens let go for soldiers (%u so far)\n", pi, now / 60000.0, ng, st[pi].gone);
}
internal void shelf_off_tick(ee_player *pl, uint32_t now) {
    static uint32_t last[PLAYER_SLOTS];
    unsigned pi = pslot(player_get_index(pl));
    if ((last[pi] && now >= last[pi] && now - last[pi] < 4000)) return;
    last[pi] = now ? now : 1;
    bk_refresh(pl, pi);
    shelf_let_go(pl, pi, now);
    shelf_tick(pl, pi, now);
    if (g_shelf[pi].want || g_bk_more[pi] || PV(pi, g_v_bk_shelter, g_bk_shelter)) bk_build(pl, pi, now);
}
// a new game (the game start hook): the fortresses and the citizens queued for them are the last game's
internal void bunker_new_game(void) {
    memset(g_bk, 0, sizeof g_bk);
    memset(g_shelf, 0, sizeof g_shelf);
    memset(g_bk_res_in, 0, sizeof g_bk_res_in);
    memset(g_bk_res_out, 0, sizeof g_bk_res_out);
    memset(g_bk_out, 0, sizeof g_bk_out);
    memset(g_bk_res_load_t, 0, sizeof g_bk_res_load_t);
    memset(g_bk_ter_no, 0, sizeof g_bk_ter_no);
    for (int k = 0; k < PLAYER_SLOTS; k++) g_bk_ter[k] = -1;
}
