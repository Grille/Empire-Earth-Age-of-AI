// SPENT WALLS (the player 2026-12-02, of a 235-minute save - stubs and lone pieces of wall all over two AIs' land, a
// knot where two plans' lines met, a stretch under an enemy's towers shot to pieces and laid again: "the keep inner wall
// is meant for finished usefull devenses, scaterd attempts of a wall arent only ugly but also take space that could be
// used better elsewise"). Once every SW_EVERY (defence_tick) an AI's own wall pieces, finished or not, that lie on no
// plan of its - a town or coast ring's line (ringfit.c, defence.c ENCLOSE), the border being walled (territories.c
// BORDER WALLS), a site fort's square, a town's fort square or its front wall (towns.c) - are taken in stretches (their
// pieces touching, diagonals too, as the wall closes); a stretch that closes nothing is taken down once it has closed
// nothing for SW_WAIT. Closes: the ground its builders walk (reachmap.c rm_tile_ok - buildings, cliffs, water, other
// walls and gates shut it) round the stretch, within SW_PAD tiles of it, falls apart into two parts of SW_POCKET tiles
// or more (or reaching the box's edge: more beyond it) - a gap a border wall left on purpose (THE GAP) shut for this.
// So a closed ring outgrown stays as an inner wall (the player's choice of 2026-11-13), and a wall from a cliff to the
// sea; a U, a stub, a lone piece, a branch off a line or old pieces beside it go. A finished piece is shown dying, as
// clearing.c takes buildings down; one not finished is taken up (refunded).
// SHOT HOLES (the player 2026-12-03: "the ai just razed a huge front wall because a single piece got destroyed"): the
// tiles where a finished piece or gate of its stood at one look and stands no more at the next - and it did not take it
// down itself - are remembered (g_sw_lost). A wall is judged as if they stood: they join its fragments into one stretch
// and are shut ground, as long as no more of the stretch is gone than stands. Before, a piece knocked out had the town
// plan anew, the old line was on no plan, and with its hole it closed nothing: three minutes later it went, fragment
// by fragment (the player's game, minute 219: 6, 1, 3 and 10 pieces in a line).
// MENDED (the player 2026-12-04: "fix the holes"): a stretch kept with its shot holes had them for good - its plan
// forgotten, nothing laid the pieces again. Each look the holes of a stretch it keeps for closing something get their
// piece again, SW_MEND orders a look at most: a piece of wall on its own, where it can stand, out of an enemy tower's
// reach and with no enemy soldiers within SW_RAID tiles, the stone there (100 kept back, as the rings do). Not where it
// took a piece down itself (a ring's pocket, a border's gap). A gate goes whole when one of its five pieces is
// destroyed (tests: the five tiles empty at once) - and a wall over them would shut the way it was for: the gates are
// remembered (g_sw_gates, kept over a load: their middle, the way they run), a gate gone that way gets its five pieces
// of wall again and the gate over them once they stand (as a ring lays its gates), SW_GATE_WAIT at most. A plan's own
// walls are mended by the plan (ringfit.c).
// ONCE CLOSED (the player 2026-12-05: "wall leaning on forests have a huge problem, trees are an resource that gets
// removed over time, wich leaves many wall open to a side, the ai took that as reason to demolish a 20 tile front wall",
// "the wall destruction logic is a disaster"; his game: P3's wall beside its gate, 7 and 3 pieces, and before them the
// lone piece next to the gate, taken down as closing nothing once the wood at its end was cut): the tiles of the pieces
// of a stretch seen closing something are remembered (g_sw_once, kept over a load). Such a stretch is never taken down
// for closing nothing: where its line has come open at an end it is laid on along its line, SW_EXTEND tiles at most, to
// the next thing that closes it (a tree, a cliff, water, a building, a wall) - the orders as MENDED's; with none that
// near it stays as it is. Only a stretch that never closed anything goes (the stubs and lone pieces this was for).
// LONG STRETCHES (the player 2026-12-05, of P2's wall in land it fought for, 33 pieces taken down at once: "ai just
// demolished a huge strech of wall in a fought for land for no good reason watsoever"; it had closed nothing since a
// piece of it was taken down for a woodcutter's pocket, and a new plan of its town ring had left it): a stretch of
// SW_LONG standing pieces or more is a wall, not a stub - it stops and turns an enemy closed or not - and is kept as
// ONCE CLOSED keeps one: mended, laid on where an end has come open. Only shorter ones go.
// IN THE LINE (the player 2026-12-08, P2's town ring with one piece gone from its middle: "keep pieces in the middle of
// a line"): a ring planned anew had its line go over two tiles of cliff behind a piece instead of the piece, and the
// piece, closing nothing with the cliff behind it, went - a gap in a standing wall that only looks open. A stretch
// whose neighbours of its line (pieces on a plan, gates) don't meet but through it within SW_PAD tiles of it stays; a
// stub, a branch or old pieces beside a line touch it at one place, and still go; so does a piece laid again where it
// opened a line itself (sw_took: a border wall's gap, a ring's pocket).
// UNDER ENEMY TOWERS (the same look, every defence tick): a piece not finished within the reach of an enemy tower it
// knows (attack.c route_covered: the tower's range + 2) is taken up. The rings order no new piece there (encl_lay), but
// a run ordered before the tower stood or was seen kept its builders walking into the fire, and the pieces it finished
// were shot down; the line waits until the tower is gone.
// Not in a scenario (econ.c g_scen_game): the walls its maker placed are on no plan of the AI's.
// "# spent walls:" lines: each stretch taken down, the pieces taken up under towers.
#define SW_EVERY 60000
#define SW_WAIT 180000
#define SW_PAD 10
#define SW_POCKET 9
#define SW_PIECES 4096   // an AI's pieces looked at, at most
#define SW_STRETCH 256   // a longer stretch is kept (a whole old line: not one look's guess)
#define SW_BOX 192
#define SW_LOST 1024     // SHOT HOLES remembered an AI, the oldest forgotten
#define SW_STOOD 8192    // ... the pieces and gates' pieces of the last look
#define SW_MARK 1024     // pieces of stretches that close nothing, remembered from look to look
#define SW_MEND 6        // MENDED: orders a look
#define SW_RAID 10
#define SW_GATES 48      // ... gates remembered an AI
#define SW_GATE_WAIT 1200000
#define SW_ONCE 4096     // ONCE CLOSED: tiles remembered an AI
#define SW_EXTEND 8
#define SW_LONG 8        // LONG STRETCHES: standing pieces from which a stretch is kept
struct sw_piece { int16_t x, y; uint32_t serial; ee_unit *u; uint8_t keep, done, finished, lost; };   // lost: no piece, a shot hole
internal struct {
    struct sw_piece p[SW_PIECES]; int n;
    int st[SW_PIECES], nst;          // the stretch being looked at: its pieces
    uint8_t walk[SW_BOX * SW_BOX];   // the box round it: 1 walkable, 0 shut; its regions' marks while flooded
    uint16_t reg[SW_BOX * SW_BOX];
    int16_t q[SW_BOX * SW_BOX][2];
} g_sww;   // one look's work, the sim thread's
internal struct {
    struct { uint32_t serial, first; } mark[SW_MARK]; int nmark;
    uint32_t t;
    unsigned stretches, pieces, under_towers;   // so far: stretches taken down, their pieces, pieces taken up under towers
} g_sw[PLAYER_SLOTS];
internal int sw_on_run(int ax, int ay, int bx, int by, int x, int y) {   // x, y on the straight run a-b (8 directions)
    int dx = bx - ax, dy = by - ay, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), ux = dx > 0 ? 1 : dx < 0 ? -1 : 0, uy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
    for (int j = 0; j <= len; j++) if (ax + ux * j == x && ay + uy * j == y) return 1;
    return 0;
}
internal int sw_on_square(int fx, int fy, int x, int y) {   // on a fort's square (defence.c SITE FORTS: its corners SF_R out)
    int dx = abs(x - fx), dy = abs(y - fy);
    return (dx > dy ? dx : dy) == SF_R;
}
// SHOT HOLES (above; g_sw_lost kept over a load), and what stood at the last look: tiles, y << 16 | x, sorted
internal struct { int n, at; struct { int16_t x, y; } t[SW_LOST]; } g_sw_lost[PLAYER_SLOTS];
internal struct { int n; uint32_t t[SW_STOOD]; } g_sw_stood[PLAYER_SLOTS], g_sw_stands;
internal struct { int n; struct { int16_t x, y; uint8_t dir, lost, mend; uint32_t t; } g[SW_GATES]; } g_sw_gates[PLAYER_SLOTS];   // MENDED: lost - gone, its holes not filled yet (t: since); mend - in a stretch it keeps   // g_sw_stands: this look's
internal int sw_tile_cmp(const void *a, const void *b) { uint32_t p = *(const uint32_t *)a, q = *(const uint32_t *)b; return p < q ? -1 : p > q; }
internal uint32_t sw_tile(int x, int y) { return (uint32_t)y << 16 | (uint32_t)x; }
internal int sw_standing(int x, int y) {
    uint32_t t = sw_tile(x, y);
    return sim_bsearch(&t, g_sw_stands.t, (size_t)g_sw_stands.n, sizeof t, sw_tile_cmp) != NULL;
}
internal void sw_holes(unsigned idx) {   // this look's: the holes a piece stands in again out, the new ones in
    typeof(&g_sw_lost[0]) l = &g_sw_lost[idx];
    sim_sort(g_sw_stands.t, (size_t)g_sw_stands.n, sizeof g_sw_stands.t[0], sw_tile_cmp);
    int j = 0;
    for (int i = 0; i < l->n; i++) if (!sw_standing(l->t[i].x, l->t[i].y)) l->t[j++] = l->t[i];
    if (j < l->n) l->at = 0;
    l->n = j;
    for (int i = 0; i < g_sw_stood[idx].n; i++) {
        int x = (int)(g_sw_stood[idx].t[i] & 0xFFFF), y = (int)(g_sw_stood[idx].t[i] >> 16), have = sw_standing(x, y);
        for (int k = 0; k < l->n && !have; k++) have = l->t[k].x == x && l->t[k].y == y;
        if (have) continue;
        int k = l->n < SW_LOST ? l->n++ : l->at++ % SW_LOST;
        l->t[k].x = (int16_t)x; l->t[k].y = (int16_t)y;
    }
    g_sw_stood[idx] = g_sw_stands;
}
internal void sw_not_lost(unsigned idx, int x, int y) {   // it takes the piece down itself
    uint32_t t = sw_tile(x, y);
    uint32_t *at = sim_bsearch(&t, g_sw_stood[idx].t, (size_t)g_sw_stood[idx].n, sizeof t, sw_tile_cmp);
    if (!at) return;
    memmove(at, at + 1, (size_t)(g_sw_stood[idx].t + g_sw_stood[idx].n - at - 1) * sizeof t);
    g_sw_stood[idx].n--;
}
// KEPT OVER A LOAD (persist.c block g_sw_keep): the plans the game's save doesn't hold and the mod forgets on a load -
// the site forts' and the towns' fort squares (their walls a U: they close nothing), the towns' front walls, the gaps a
// border wall left - remembered as they were seen, a fort or front wall until no piece of its stands any more
#define SW_FORTS 48
#define SW_RUNS 32
#define SW_HOLES 64
internal struct sw_keep {
    struct { int16_t x, y; } fort[SW_FORTS], hole[SW_HOLES];
    struct { int16_t ax, ay, bx, by; } run[SW_RUNS];
    int nfort, nrun, nhole;
} g_sw_keep[PLAYER_SLOTS];
internal void sw_keep_fort(struct sw_keep *k, int x, int y) {
    for (int i = 0; i < k->nfort; i++) if (k->fort[i].x == x && k->fort[i].y == y) return;
    if (k->nfort < SW_FORTS) { k->fort[k->nfort].x = (int16_t)x; k->fort[k->nfort++].y = (int16_t)y; }
}
internal void sw_keep_run(struct sw_keep *k, const int16_t *w) {
    for (int i = 0; i < k->nrun; i++) if (k->run[i].ax == w[0] && k->run[i].ay == w[1] && k->run[i].bx == w[2] && k->run[i].by == w[3]) return;
    if (k->nrun < SW_RUNS) { k->run[k->nrun].ax = w[0]; k->run[k->nrun].ay = w[1]; k->run[k->nrun].bx = w[2]; k->run[k->nrun++].by = w[3]; }
}
internal int sw_square_stands(int fx, int fy);
internal int sw_run_stands(int ax, int ay, int bx, int by);
internal int sw_gate_piece(ee_player *pl, int x, int y);
// this look's plans into g_sw_keep, and those whose walls are all gone out (g_sww.p sorted)
internal void sw_remember(unsigned idx) {
    struct sw_keep *k = &g_sw_keep[idx];
    int j = 0;
    for (int i = 0; i < k->nfort; i++) if (sw_square_stands(k->fort[i].x, k->fort[i].y)) k->fort[j++] = k->fort[i];
    k->nfort = j; j = 0;
    for (int i = 0; i < k->nrun; i++) if (sw_run_stands(k->run[i].ax, k->run[i].ay, k->run[i].bx, k->run[i].by)) k->run[j++] = k->run[i];
    k->nrun = j;
    for (int i = 0; i < g_sf_n[idx]; i++) sw_keep_fort(k, g_sf[idx][i].x, g_sf[idx][i].y);
    for (int i = 0; i < g_tn[idx].n; i++) {
        const struct tn_town *t = &g_tn[idx].town[i];
        if (!t->state) continue;
        if (t->fort_set) sw_keep_fort(k, t->fort.x, t->fort.y);
        if (t->wall[0] || t->wall[1]) sw_keep_run(k, t->wall);
    }
    for (int i = 0; i < g_bwl[idx].nhole; i++) {
        int x = g_bwl[idx].hole[i].x, y = g_bwl[idx].hole[i].y, have = 0;
        for (int h = 0; h < k->nhole && !have; h++) have = k->hole[h].x == x && k->hole[h].y == y;
        if (!have && k->nhole < SW_HOLES) { k->hole[k->nhole].x = (int16_t)x; k->hole[k->nhole++].y = (int16_t)y; }
    }
}
internal int sw_planned(ee_player *pl, unsigned idx, int x, int y) {   // a tile of one of its plans' walls
    if (fit_on_line(idx, x, y)) return 1;
    for (int r = 0; r < RING_N; r++) if (g_encs[idx][r].pl == pl && encl_ring_has(&g_encs[idx][r], x, y)) return 1;
    if (g_bwl[idx].on && g_bwl_ring[idx].pl == pl && encl_ring_has(&g_bwl_ring[idx], x, y)) return 1;
    const struct sw_keep *k = &g_sw_keep[idx];
    for (int i = 0; i < k->nfort; i++) if (sw_on_square(k->fort[i].x, k->fort[i].y, x, y)) return 1;
    for (int i = 0; i < k->nrun; i++) if (sw_on_run(k->run[i].ax, k->run[i].ay, k->run[i].bx, k->run[i].by, x, y)) return 1;
    return 0;
}
internal int sw_hole(unsigned idx, int x, int y) {   // a gap a border wall left on purpose (territories.c THE GAP)
    for (int k = 0; k < g_sw_keep[idx].nhole; k++) if (g_sw_keep[idx].hole[k].x == x && g_sw_keep[idx].hole[k].y == y) return 1;
    return 0;
}
// by tile (y, x), then the standing piece before a shot hole on its tile, then the serial: one order on every PC
// (lockstep: a piece laid again on a hole, not finished yet, shares its tile with it - by tile alone which of the two
// sw_find met was the C library sort's)
internal int sw_cmp(const void *a, const void *b) {
    const struct sw_piece *p = a, *q = b;
    if (p->y != q->y) return p->y - q->y;
    if (p->x != q->x) return p->x - q->x;
    if (p->lost != q->lost) return p->lost - q->lost;
    return p->serial < q->serial ? -1 : p->serial > q->serial;
}
internal int sw_find(int x, int y) {   // the piece on x, y (g_sww.p sorted), -1 none
    int lo = 0, hi = g_sww.n - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        const struct sw_piece *p = &g_sww.p[m];
        if (p->y == y && p->x == x) return m;
        if (p->y < y || (p->y == y && p->x < x)) lo = m + 1; else hi = m - 1;
    }
    return -1;
}
internal int sw_square_stands(int fx, int fy) {   // a piece of its own on the fort's square
    for (int d = -SF_R; d <= SF_R; d++)
        if (sw_find(fx + d, fy - SF_R) >= 0 || sw_find(fx + d, fy + SF_R) >= 0 || sw_find(fx - SF_R, fy + d) >= 0 || sw_find(fx + SF_R, fy + d) >= 0) return 1;
    return 0;
}
internal int sw_run_stands(int ax, int ay, int bx, int by) {   // a piece of its own on the run
    int dx = bx - ax, dy = by - ay, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), ux = dx > 0 ? 1 : dx < 0 ? -1 : 0, uy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
    for (int j = 0; j <= len; j++) if (sw_find(ax + ux * j, ay + uy * j) >= 0) return 1;
    return 0;
}
internal int sw_pocket_mark(unsigned idx, int x, int y) {   // a tile a ring took its piece down from for a pocket (defence.c)
    for (int r = 0; r < RING_N; r++)
        for (int i = 0; i < g_encs[idx][r].nopen; i++) if (g_encs[idx][r].open_x[i] == x && g_encs[idx][r].open_y[i] == y) return 1;
    return 0;
}
// the stretch g_sww.st closes something (above): 1 yes - also when it can't be judged (too big, off the map). A tile
// a ring took its piece down from for a pocket counts as walled (the player 2026-12-05: "ai just demolished a huge
// strech of wall in a fought for land for no good reason watsoever" - P2's 33 pieces, closing nothing for the one
// tile it had opened itself for a woodcutter's pocket)
internal int sw_closes(ee_map *map, int n, unsigned idx, int holes_shut) {   // holes_shut: the shot holes as if their pieces stood
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
    for (int k = 0; k < g_sww.nst; k++) {
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        if (p->x < x0) x0 = p->x;
        if (p->x > x1) x1 = p->x;
        if (p->y < y0) y0 = p->y;
        if (p->y > y1) y1 = p->y;
    }
    x0 -= SW_PAD; y0 -= SW_PAD; x1 += SW_PAD; y1 += SW_PAD;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= n) x1 = n - 1;
    if (y1 >= n) y1 = n - 1;
    int w = x1 - x0 + 1, h = y1 - y0 + 1;
    if (w > SW_BOX || h > SW_BOX || w < 1 || h < 1) return 1;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            g_sww.walk[y * SW_BOX + x] = (uint8_t)(rm_tile_ok(map, n, x0 + x, y0 + y) == 1 && !sw_hole(idx, x0 + x, y0 + y) && !sw_pocket_mark(idx, x0 + x, y0 + y));
            g_sww.reg[y * SW_BOX + x] = 0;
        }
    for (int k = 0; k < g_sww.nst; k++) { const struct sw_piece *p = &g_sww.p[g_sww.st[k]]; g_sww.walk[(p->y - y0) * SW_BOX + p->x - x0] = 0; }   // a piece not finished yet: shut too
    if (!holes_shut) for (int k = 0; k < g_sww.nst; k++) {
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        if (p->lost) g_sww.walk[(p->y - y0) * SW_BOX + p->x - x0] = (uint8_t)(rm_tile_ok(map, n, p->x, p->y) == 1);
    }
    for (int i = 0; holes_shut && i < g_sww.n; i++) {   // the other stretches' and the plans' holes too: filled again as these
        const struct sw_piece *p = &g_sww.p[i];
        if (p->lost && p->x >= x0 && p->y >= y0 && p->x <= x1 && p->y <= y1) g_sww.walk[(p->y - y0) * SW_BOX + p->x - x0] = 0;
    }
    static const int8_t nx4[4] = { 1, -1, 0, 0 }, ny4[4] = { 0, 0, 1, -1 };
    int regions = 0, big = 0;
    for (int k = 0; k < g_sww.nst && big < 2; k++) {   // the ground beside each piece: a region each, flooded once
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        for (int d = 0; d < 4 && big < 2; d++) {
            int sx = p->x + nx4[d] - x0, sy = p->y + ny4[d] - y0;
            if (sx < 0 || sy < 0 || sx >= w || sy >= h || !g_sww.walk[sy * SW_BOX + sx] || g_sww.reg[sy * SW_BOX + sx]) continue;
            int head = 0, tail = 0, size = 0, edge = 0;
            regions++;
            g_sww.reg[sy * SW_BOX + sx] = (uint16_t)regions;
            g_sww.q[tail][0] = (int16_t)sx; g_sww.q[tail++][1] = (int16_t)sy;
            while (head < tail) {
                int cx = g_sww.q[head][0], cy = g_sww.q[head][1];
                head++; size++;
                if (cx == 0 || cy == 0 || cx == w - 1 || cy == h - 1) edge = 1;
                for (int e = 0; e < 4; e++) {
                    int ax = cx + nx4[e], ay = cy + ny4[e];
                    if (ax < 0 || ay < 0 || ax >= w || ay >= h || !g_sww.walk[ay * SW_BOX + ax] || g_sww.reg[ay * SW_BOX + ax]) continue;
                    g_sww.reg[ay * SW_BOX + ax] = (uint16_t)regions;
                    g_sww.q[tail][0] = (int16_t)ax; g_sww.q[tail++][1] = (int16_t)ay;
                }
            }
            if (size >= SW_POCKET || edge) big++;
        }
    }
    return big >= 2;
}
// IN THE LINE (above): the stretch g_sww.st joins pieces of a line - its pieces on a plan, its gates - that don't meet
// but through it within SW_PAD tiles of it (8 ways, as a wall closes); 1 also when it can't be judged
internal int sw_in_line(ee_player *pl, int n) {
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
    for (int k = 0; k < g_sww.nst; k++) {
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        if (p->x < x0) x0 = p->x;
        if (p->x > x1) x1 = p->x;
        if (p->y < y0) y0 = p->y;
        if (p->y > y1) y1 = p->y;
    }
    x0 = x0 - SW_PAD < 0 ? 0 : x0 - SW_PAD; y0 = y0 - SW_PAD < 0 ? 0 : y0 - SW_PAD;
    x1 = x1 + SW_PAD >= n ? n - 1 : x1 + SW_PAD; y1 = y1 + SW_PAD >= n ? n - 1 : y1 + SW_PAD;
    int w = x1 - x0 + 1, h = y1 - y0 + 1;
    if (w > SW_BOX || h > SW_BOX || w < 1 || h < 1) return 1;
    for (int y = 0; y < h; y++)   // reg: 1 a piece of the line, 0 not (the stretch's own tiles not); then its part's mark
        for (int x = 0; x < w; x++) {
            int j = sw_find(x0 + x, y0 + y);
            g_sww.reg[y * SW_BOX + x] = (uint16_t)((j >= 0 && g_sww.p[j].keep) || sw_gate_piece(pl, x0 + x, y0 + y));
        }
    for (int k = 0; k < g_sww.nst; k++) { const struct sw_piece *p = &g_sww.p[g_sww.st[k]]; g_sww.reg[(p->y - y0) * SW_BOX + p->x - x0] = 0; }
    int parts = 1;
    for (int k = 0; k < g_sww.nst; k++) {   // the line's pieces beside the stretch: a part each, flooded once
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int sx = p->x + dx - x0, sy = p->y + dy - y0;
                if (sx < 0 || sy < 0 || sx >= w || sy >= h || g_sww.reg[sy * SW_BOX + sx] != 1) continue;
                if (++parts > 2) return 1;   // a second part: the stretch is between them
                int head = 0, tail = 0;
                g_sww.reg[sy * SW_BOX + sx] = (uint16_t)parts;
                g_sww.q[tail][0] = (int16_t)sx; g_sww.q[tail++][1] = (int16_t)sy;
                while (head < tail) {
                    int cx = g_sww.q[head][0], cy = g_sww.q[head][1];
                    head++;
                    for (int ey = -1; ey <= 1; ey++)
                        for (int ex = -1; ex <= 1; ex++) {
                            int ax = cx + ex, ay = cy + ey;
                            if (ax < 0 || ay < 0 || ax >= w || ay >= h || g_sww.reg[ay * SW_BOX + ax] != 1) continue;
                            g_sww.reg[ay * SW_BOX + ax] = (uint16_t)parts;
                            g_sww.q[tail][0] = (int16_t)ax; g_sww.q[tail++][1] = (int16_t)ay;
                        }
                }
            }
    }
    return 0;
}
internal unsigned g_sw_inline[PLAYER_SLOTS];   // IN THE LINE: stretches kept (looks) so far
internal uint32_t sw_first(unsigned idx, uint32_t serial, uint32_t now) {   // since when the piece has closed nothing (now: new)
    for (int k = 0; k < g_sw[idx].nmark; k++) if (g_sw[idx].mark[k].serial == serial) return g_sw[idx].mark[k].first;
    return now;
}
internal int sw_lost_at(unsigned idx, int x, int y) {
    for (int k = 0; k < g_sw_lost[idx].n; k++) if (g_sw_lost[idx].t[k].x == x && g_sw_lost[idx].t[k].y == y) return 1;
    return 0;
}
internal int sw_gate_piece(ee_player *pl, int x, int y) {   // a piece of a gate of pl's on the tile
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    if (x < 0 || y < 0 || x >= n || y >= n) return 0;
    ee_tile *tile = map_tile_at(x, y);
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (td && unit_get_owner(o) == pl && unit_alive(o) && ut_role(unit_type_get_id(td), UTR_GATE)) return 1;
    }
    return 0;
}
internal int sw_gate_of(unsigned idx, int x, int y) {   // the lost gate whose five pieces' tiles hold x, y (-1 none)
    for (int i = 0; i < g_sw_gates[idx].n; i++) {
        const typeof(g_sw_gates[0].g[0]) *g = &g_sw_gates[idx].g[i];
        if (!g->lost) continue;
        for (int k = -2; k <= 2; k++) if (g->x + k_gate_step[g->dir][0] * k == x && g->y + k_gate_step[g->dir][1] * k == y) return i;
    }
    return -1;
}
internal int sw_took(unsigned idx, int x, int y) {   // a tile where it took a piece down itself, to stay open
    if (sw_hole(idx, x, y)) return 1;
    for (int r = 0; r < RING_N; r++)
        for (int i = 0; i < g_encs[idx][r].nopen; i++) if (g_encs[idx][r].open_x[i] == x && g_encs[idx][r].open_y[i] == y) return 1;
    for (int i = 0; i < g_bwl_ring[idx].nopen; i++) if (g_bwl_ring[idx].open_x[i] == x && g_bwl_ring[idx].open_y[i] == y) return 1;
    for (int i = 0; i < g_bwl[idx].nhole; i++) if (g_bwl[idx].hole[i].x == x && g_bwl[idx].hole[i].y == y) return 1;
    return 0;
}
// this look's gates (g_sww.gx, the middle pieces standing) into g_sw_gates: those gone with a hole lost, the rest out
internal struct { int n; int16_t x[SW_GATES], y[SW_GATES]; uint8_t dir[SW_GATES]; } g_sw_gseen;
internal void sw_gates(ee_player *pl, unsigned idx, uint32_t now) {
    typeof(&g_sw_gates[0]) gs = &g_sw_gates[idx];
    int j = 0;
    for (int i = 0; i < gs->n; i++) {
        typeof(&gs->g[0]) g = &gs->g[i];
        int seen = 0, held = 0;
        for (int k = 0; k < g_sw_gseen.n && !seen; k++) seen = g_sw_gseen.x[k] == g->x && g_sw_gseen.y[k] == g->y;
        if (seen) { g->lost = g->mend = 0; gs->g[j++] = *g; continue; }   // stands (again)
        for (int k = -2; k <= 2 && !held; k++) {   // its tiles: a hole still, or a piece of the wall it is laid on
            int x = g->x + k_gate_step[g->dir][0] * k, y = g->y + k_gate_step[g->dir][1] * k;
            held = sw_lost_at(idx, x, y) || (g->lost && encl_own_piece(pl, x, y));
        }
        if (!held || (g->lost && now - g->t >= SW_GATE_WAIT)) continue;   // taken down, never finished, or not to be laid
        if (!g->lost) { g->lost = 1; g->mend = 0; g->t = now ? now : 1; }
        gs->g[j++] = *g;
    }
    gs->n = j;
    for (int k = 0; k < g_sw_gseen.n && gs->n < SW_GATES; k++) {
        int have = 0;
        for (int i = 0; i < gs->n && !have; i++) have = gs->g[i].x == g_sw_gseen.x[k] && gs->g[i].y == g_sw_gseen.y[k];
        if (have) continue;
        memset(&gs->g[gs->n], 0, sizeof gs->g[0]);
        gs->g[gs->n].x = g_sw_gseen.x[k]; gs->g[gs->n].y = g_sw_gseen.y[k]; gs->g[gs->n++].dir = g_sw_gseen.dir[k];
    }
}
internal unsigned g_sw_mended[PLAYER_SLOTS][2];   // MENDED: pieces ordered, gates laid again, so far
internal struct { int n; uint32_t t[SW_ONCE]; } g_sw_once[PLAYER_SLOTS];   // ONCE CLOSED: y << 16 | x, sorted
internal unsigned g_sw_kept[PLAYER_SLOTS][2];   // ONCE CLOSED: stretches kept that close nothing now (looks), pieces laid on their lines
internal int sw_once_at(unsigned idx, int x, int y) {
    uint32_t t = sw_tile(x, y);
    return sim_bsearch(&t, g_sw_once[idx].t, (size_t)g_sw_once[idx].n, sizeof t, sw_tile_cmp) != NULL;
}
internal void sw_once_add(unsigned idx) {   // g_sww.st's stretch closes something: its tiles remembered (sorted after the look)
    for (int k = 0; k < g_sww.nst && g_sw_once[idx].n < SW_ONCE; k++) {
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        if (!sw_once_at(idx, p->x, p->y)) g_sw_once[idx].t[g_sw_once[idx].n++] = sw_tile(p->x, p->y);
    }
    sim_sort(g_sw_once[idx].t, (size_t)g_sw_once[idx].n, sizeof g_sw_once[idx].t[0], sw_tile_cmp);
}
internal void sw_once_prune(unsigned idx) {   // only the tiles a piece of its (or a shot hole) is on still
    int j = 0;
    for (int i = 0; i < g_sw_once[idx].n; i++) {
        int x = (int)(g_sw_once[idx].t[i] & 0xFFFF), y = (int)(g_sw_once[idx].t[i] >> 16);
        if (sw_find(x, y) >= 0) g_sw_once[idx].t[j++] = g_sw_once[idx].t[i];
    }
    g_sw_once[idx].n = j;
}
// ONCE CLOSED: g_sww.st's stretch laid on along its line at its open ends; *left: the orders still to give this look
internal void sw_extend(ee_player *pl, unsigned idx, void *wm, int *stock, int *left) {
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    static const enum ut_name wline[] = { UT_WALL_LINE };   // oldest first
    int wtype = 0;
    for (int i = (int)(sizeof wline / sizeof *wline) - 1; i >= 0 && !wtype; i--)
        if (ut_has(g_ut[wline[i]]) && can_build(pl, g_ut[wline[i]])) wtype = g_ut[wline[i]];
    for (int k = 0; k < g_sww.nst && wtype && wm && n && *left > 0; k++) {
        const struct sw_piece *e = &g_sww.p[g_sww.st[k]];
        int nb = 0, bx = 0, by = 0;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                if (!dx && !dy) continue;
                int j = sw_find(e->x + dx, e->y + dy);
                if (j >= 0 || sw_gate_piece(pl, e->x + dx, e->y + dy)) { nb++; bx = dx; by = dy; }
            }
        if (nb != 1) continue;   // an end: one piece beside it - the line goes on away from that one
        int ux = -bx, uy = -by, len = 0, shut = 0;
        for (int s2 = 1; s2 <= SW_EXTEND + 1 && !shut; s2++) {
            int x = e->x + ux * s2, y = e->y + uy * s2;
            if (rm_tile_ok(map, n, x, y) != 1) { shut = s2 > 1; break; }   // closed there (the tile beside the end too: nothing to lay)
            if (s2 > SW_EXTEND || sw_took(idx, x, y) || !can_place(pl, wtype, iv2(x, y)) || route_covered(pl, -10000, 0, x, y)) break;
            len = s2;
        }
        if (!shut || len < 1 || raiders_near(pl, iv2(e->x + ux, e->y + uy), SW_RAID)) continue;
        int pays = 1;
        for (int r = 2; r < 7 && pays; r++) pays = stock[r] - (r == 4 ? 100 : 0) >= unit_cost(pl, wtype, r) * len;
        if (!pays) return;
        int a[2] = { e->x + ux, e->y + uy }, b[2] = { e->x + ux * len, e->y + uy * len };
        if (!lay_wall(pl, wm, a, b, wtype)) return;
        for (int r = 2; r < 7; r++) stock[r] -= unit_cost(pl, wtype, r) * len;
        (*left)--; g_sw_kept[idx][1] += (unsigned)len;
        if (g_log) fprintf(g_log, "# spent walls: P%u lays on a wall that closed before from %d,%d to %d,%d (%d pieces; %u pieces so far)\n", idx, a[0], a[1], b[0], b[1], len, g_sw_kept[idx][1]);
    }
}

// the holes in g_sww.st's stretch (kept) laid again; *left: the orders still to give this look
internal void sw_mend(ee_player *pl, unsigned idx, void *wm, int *stock, int *left) {
    static const enum ut_name wline[] = { UT_WALL_LINE };   // oldest first
    int wtype = 0;
    for (int i = (int)(sizeof wline / sizeof *wline) - 1; i >= 0 && !wtype; i--)
        if (ut_has(g_ut[wline[i]]) && can_build(pl, g_ut[wline[i]])) wtype = g_ut[wline[i]];
    for (int k = 0; k < g_sww.nst && wtype && wm && *left > 0; k++) {
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        if (!p->lost) continue;
        int g = sw_gate_of(idx, p->x, p->y);
        if (g >= 0) g_sw_gates[idx].g[g].mend = 1;
        if (sw_took(idx, p->x, p->y) || !can_place(pl, wtype, iv2(p->x, p->y)) || route_covered(pl, -10000, 0, p->x, p->y) || raiders_near(pl, iv2(p->x, p->y), SW_RAID)) continue;
        int pays = 1;
        for (int r = 2; r < 7 && pays; r++) pays = stock[r] - (r == 4 ? 100 : 0) >= unit_cost(pl, wtype, r);
        if (!pays) return;
        int a[2] = { p->x, p->y };
        if (!lay_wall(pl, wm, a, a, wtype)) return;
        for (int r = 2; r < 7; r++) stock[r] -= unit_cost(pl, wtype, r);
        (*left)--; g_sw_mended[idx][0]++;
        if (g_log) fprintf(g_log, "# spent walls: P%u mends a shot hole at %d,%d%s (%u pieces, %u gates so far)\n", idx, p->x, p->y, g >= 0 ? " (a gate's)" : "", g_sw_mended[idx][0], g_sw_mended[idx][1]);
    }
}
internal void sw_mend_gates(ee_player *pl, unsigned idx) {   // a lost gate whose five pieces of wall stand finished: the gate over them
    int gtype = encl_gate_type(pl);
    for (int i = 0; gtype && i < g_sw_gates[idx].n; i++) {
        typeof(&g_sw_gates[idx].g[0]) g = &g_sw_gates[idx].g[i];
        if (!g->lost || !g->mend || !gate_fits(pl, g->x, g->y, g->dir)) continue;
        int tile[2] = { g->x, g->y };
        build_gate(tile, player_get_index(pl), unit_type_get_tech(type_data(gtype)), g->dir);
        g->lost = g->mend = 0;
        g_sw_mended[idx][1]++;
        if (g_log) fprintf(g_log, "# spent walls: P%u lays its gate %d at %d,%d again (%u pieces, %u gates so far)\n", idx, gtype, g->x, g->y, g_sw_mended[idx][0], g_sw_mended[idx][1]);
    }
}
internal void spent_walls_tick(ee_player *pl, unsigned idx, void *wm, uint32_t now) {
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    if (!n || idx >= PLAYER_SLOTS) return;
    int all = !g_scen_game && (!g_sw[idx].t || now < g_sw[idx].t || now - g_sw[idx].t >= SW_EVERY);   // the stretches' look (not in a scenario: its maker's walls are on no plan); the towers' every tick
    g_sww.n = 0; g_sw_stands.n = 0; g_sw_gseen.n = 0;
    int under = 0;
    static ee_unit *fire[256];   // UNDER ENEMY TOWERS: taken up once the list is walked
    FOR_PLAYER_UNITS(u, pl) {
        if (g_sww.n >= SW_PIECES) break;
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !is_wall(unit_type_get_id(td))) continue;
        int x = unit_get_x(u), y = unit_get_y(u), fin = unit_is_built(u);
        if (all && fin && g_sw_stands.n < SW_STOOD) g_sw_stands.t[g_sw_stands.n++] = sw_tile(x, y);
        if (ut_role(unit_type_get_id(td), UTR_GATE)) {   // a gate stays; its middle piece (the last of its chain) seen
            for (int d = 1; d <= 4 && all && fin && !unit_get_chain(u) && g_sw_gseen.n < SW_GATES; d++)
                if (sw_gate_piece(pl, x + k_gate_step[d][0], y + k_gate_step[d][1]) && sw_gate_piece(pl, x - k_gate_step[d][0], y - k_gate_step[d][1])) {
                    g_sw_gseen.x[g_sw_gseen.n] = (int16_t)x; g_sw_gseen.y[g_sw_gseen.n] = (int16_t)y; g_sw_gseen.dir[g_sw_gseen.n++] = (uint8_t)d;
                    break;
                }
            continue;
        }
        if (!fin && route_covered(pl, -10000, 0, x, y)) {   // UNDER ENEMY TOWERS
            if (under < 256) fire[under++] = u;
            continue;
        }
        if (!all) continue;
        struct sw_piece *p = &g_sww.p[g_sww.n++];
        p->x = (int16_t)x; p->y = (int16_t)y; p->u = u; p->serial = (uint32_t)unit_get_serial(u);
        p->done = 0; p->finished = (uint8_t)fin; p->lost = 0;
    }
    for (int k = 0; k < under; k++) foundation_take_up(fire[k]);
    if (under) {
        g_sw[idx].under_towers += (unsigned)under;
        if (g_log) fprintf(g_log, "# spent walls: P%u took up %d pieces not finished in an enemy tower's reach (%u so far)\n", idx, under, g_sw[idx].under_towers);
    }
    if (!all) return;
    g_sw[idx].t = now ? now : 1;
    sim_sort(g_sww.p, (size_t)g_sww.n, sizeof g_sww.p[0], sw_cmp);
    sw_remember(idx);
    sw_holes(idx);
    sw_gates(pl, idx, now);
    int stock[7], left = SW_MEND;   // MENDED: what its orders leave
    for (int r = 0; r < 7; r++) stock[r] = player_get_stock(pl, r);   // by index: OpenEE64 keeps the stock as longs
    for (int k = 0; k < g_sw_lost[idx].n && g_sww.n < SW_PIECES; k++) {
        struct sw_piece *p = &g_sww.p[g_sww.n++];
        p->x = g_sw_lost[idx].t[k].x; p->y = g_sw_lost[idx].t[k].y; p->u = NULL; p->serial = 0;
        p->done = p->finished = 0; p->lost = 1;
    }
    sim_sort(g_sww.p, (size_t)g_sww.n, sizeof g_sww.p[0], sw_cmp);
    for (int i = 0; i < g_sww.n; i++) g_sww.p[i].keep = (uint8_t)sw_planned(pl, idx, g_sww.p[i].x, g_sww.p[i].y);
    static struct { uint32_t serial, first; } marks[SW_MARK];
    int nmarks = 0;
    for (int i = 0; i < g_sww.n; i++) {
        if (g_sww.p[i].keep || g_sww.p[i].done) continue;
        g_sww.nst = 0;   // the stretch: the pieces off every plan touching this one
        g_sww.st[g_sww.nst++] = i;
        g_sww.p[i].done = 1;
        for (int h = 0; h < g_sww.nst; h++) {
            const struct sw_piece *c = &g_sww.p[g_sww.st[h]];
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int j = (dx || dy) ? sw_find(c->x + dx, c->y + dy) : -1;
                    if (j < 0 || g_sww.p[j].keep || g_sww.p[j].done) continue;
                    g_sww.p[j].done = 1;
                    g_sww.st[g_sww.nst++] = j;
                }
        }
        int holes = 0;
        for (int k = 0; k < g_sww.nst; k++) holes += g_sww.p[g_sww.st[k]].lost;
        if (holes == g_sww.nst || g_sww.nst > SW_STRETCH) continue;
        if (sw_closes(map, n, idx, holes * 2 <= g_sww.nst)) {
            if (holes && holes * 2 <= g_sww.nst) sw_mend(pl, idx, wm, stock, &left);   // MENDED
            sw_once_add(idx);   // ONCE CLOSED
            continue;
        }
        int once = 0;
        for (int k = 0; k < g_sww.nst && !once; k++) once = sw_once_at(idx, g_sww.p[g_sww.st[k]].x, g_sww.p[g_sww.st[k]].y);
        once |= g_sww.nst - holes >= SW_LONG;   // LONG STRETCHES
        if (once) {   // ONCE CLOSED: kept, laid on where it came open
            g_sw_kept[idx][0]++;
            if (holes && holes * 2 <= g_sww.nst) sw_mend(pl, idx, wm, stock, &left);
            sw_extend(pl, idx, wm, stock, &left);
            continue;
        }
        int took = 0;   // a piece laid again where it opened the line itself (a border wall's gap, a ring's pocket): not the line's
        for (int k = 0; k < g_sww.nst && !took; k++) took = sw_took(idx, g_sww.p[g_sww.st[k]].x, g_sww.p[g_sww.st[k]].y);
        if (!took && sw_in_line(pl, n)) {   // IN THE LINE
            g_sw_inline[idx]++;
            const struct sw_piece *a = &g_sww.p[g_sww.st[0]];
            if (g_log) fprintf(g_log, "# spent walls: P%u keeps a stretch of %d pieces at %d,%d closing nothing: in the middle of a line (%u looks so far)\n",
                               idx, g_sww.nst - holes, a->x, a->y, g_sw_inline[idx]);
            continue;
        }
        uint32_t since = 0;   // the stretch closes nothing since its newest piece's mark
        for (int k = 0; k < g_sww.nst; k++) {
            if (g_sww.p[g_sww.st[k]].lost) continue;
            uint32_t f = sw_first(idx, g_sww.p[g_sww.st[k]].serial, now);
            if (f > since) since = f;
            if (nmarks < SW_MARK) { marks[nmarks].serial = g_sww.p[g_sww.st[k]].serial; marks[nmarks++].first = f; }
        }
        if (now - since < SW_WAIT) continue;
        int fin = 0;
        for (int k = 0; k < g_sww.nst; k++) {
            const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
            if (p->lost) continue;
            fin += p->finished;
            sw_not_lost(idx, p->x, p->y);
            if (p->finished) unit_destroy(p->u, 1, 0, 0); else foundation_take_up(p->u);
        }
        g_sw[idx].stretches++; g_sw[idx].pieces += (unsigned)(g_sww.nst - holes);
        if (g_log) {
            const struct sw_piece *a = &g_sww.p[g_sww.st[0]];
            fprintf(g_log, "# spent walls: P%u took down a stretch of %d pieces (%d finished, %d shot holes) at %d,%d: on no plan, closing nothing for %u s (%u stretches, %u pieces so far)\n",
                    idx, g_sww.nst - holes, fin, holes, a->x, a->y, (now - since) / 1000, g_sw[idx].stretches, g_sw[idx].pieces);
        }
    }
    sw_mend_gates(pl, idx);
    sw_once_prune(idx);
    memcpy(g_sw[idx].mark, marks, sizeof marks[0] * (size_t)nmarks);
    g_sw[idx].nmark = nmarks;
}
internal void spent_walls_new_game(void) { memset(g_sw, 0, sizeof g_sw); memset(g_sw_inline, 0, sizeof g_sw_inline); memset(g_sw_keep, 0, sizeof g_sw_keep); memset(g_sw_lost, 0, sizeof g_sw_lost); memset(g_sw_stood, 0, sizeof g_sw_stood); memset(g_sw_gates, 0, sizeof g_sw_gates); memset(g_sw_mended, 0, sizeof g_sw_mended); memset(g_sw_once, 0, sizeof g_sw_once); memset(g_sw_kept, 0, sizeof g_sw_kept); }   // a save's g_sw_keep read after it
