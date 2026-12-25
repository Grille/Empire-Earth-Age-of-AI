// THE FITTED RING (the town ring's line, [ai_base] base_ring; beside defence.c's eight straight sides for its first
// day as [ai_base] ring_fitted, those taken out with the key. The player
// 2026-11-27: "the current wall planbing of the ai is primitive, how about it actualy uses pathfidning to plan an
// enclosure for its base with needed gates etc? being able to fit it around existing building and mines"). The
// eight sides stood round the town whatever lay there; this plans the ring's line over the
// ground as it is: the cheapest set of tiles that, walled, cuts every walk from the town to the land around.
// The window: FIT_W tiles round the base point. Outside: the ground further than FIT_FAR tiles from every building of
// the town, and the ground nearer an enemy building it has seen than the town (two towns' rings never cross).
// Inside for certain: the town (defence.c TOWNS BY WORTH: its buildings joined by short gaps, not its towers, not those
// among another player's: THE MIXED BORDER, fit_window), a trusted ally's buildings joined to it alike (A TRUSTED
// ALLY'S TOWN BESIDE IT, fit_window) and the mines its citizens work by it, the way a citizen walks from the base point
// to each of them, and the open ground within FIT_MARGIN steps of those (room to walk and to build: no piece is planned nearer). A tile's price: a wall piece
// FIT_WALL where one can stand, and a quarter more for every FIT_WALL tiles from the town (a neck far out only when
// it is that much shorter); a tree FIT_TREE percent of a piece - no piece can stand there, it closes the line until
// it is cut down (the piece laid then), but not to everyone: the player 2026-11-27, of the first version's half a
// piece, "there are units that can traverse forests, while clsoing them of or eclosing them is often unpractical,
// the ai should cosider it if its relativly cheap" (the data's "Can walk through trees": partisans, barbarians). So
// the line leans on a wood only where walling past it would take four pieces for each of the wood's tiles on the line
// (half a piece more until 2026-12-02: round a wood is hardly ever over half as far again as through it, so lines ran through
// woods tile by tile, pieces and trees by turns - the player: "why is the wall so on/off along the forest? ... instead
// of either fully walling it in or leaning on it fully as border"); a tower of
// its own FIT_OBJ; a mine or another building of its own never (MINES AND BUILDINGS below); its own walls, standing,
// going up or ordered, nothing. What can be BUILT OVER is open ground (the player 2026-12-03, a standing stone in a line
// beside its gate, taken for part of it at a tower's price: "they actually block units, but can be easily overbuild and
// that way removed"): a piece laid there removes it. The game says which: its placement test asks each object on the
// tile (0x62E5D2), and a type with +0x5FB set never stands in a building's way - no list of ours. Water and
// cliffs are no tiles at all - the line runs to them and stops; shallows a citizen wades through are open ground
// like any (the player 2026-11-27: "shallows are threated as open land right? walls can also be build on them" - the
// tiles are asked as the game's routes ask them, the citizen's table of ground kinds, and a piece is planned only
// where the wall's own table lets it stand: the log counts both). Another player's building or wall costs a piece like
// open ground (not the town's to lean on: the first try's lines ran along the neighbours' walls). The cheapest such line is a smallest cut between the town and
// the outside (the tiles are the nodes, a walk goes four ways: a chain of pieces side by side or corner to corner
// closes it, as the game's diagonal walls do); of the cuts of one price the one nearest the town. Dinic's flow over
// the window's 16000 tiles: 1-9 ms a plan.
// The plan is kept while it holds: every look (encl_plan's, a minute) asks only whether the town still cannot walk
// out past its line (2: a building of the town beyond it) and whether something of the town has come within
// FIT_PRESS steps of a piece not laid yet (3). Planned anew then - but not while it is being laid (COMMITTED below) -,
// the walls that stand free: a closed ring outgrown stays an inner wall (the player's choice of 2026-11-13). A piece
// the enemy broke is the plan's still - its own walls on the line are its tiles too - and is laid again without a new
// plan.
// THE GATES: where its own ways cross the line. The ways: from the base point to each of its buildings, to each
// site its citizens work, and - through the window's edge - to its buildings further off, the land territories
// beside its own and the nearest enemy buildings it has seen. With the line shut but for the gates so far, the
// destination that got the longest way round (cut off, or FIT_DETOUR steps and a quarter more than before) gets a
// gate: of the straight runs of five of the line's pieces (to lay, or standing) on level ground with open ground on
// both sides (what the game's gate needs, gate_fits) the one nearest where that destination's way crossed the line,
// within FIT_GATE_REACH; FIT_GATES at most. GATES APART (the player 2026-12-06, a picture of P3's ring: two gates on
// one straight with a tower between - "a gate is a weakpoint, having 2 beside each other makes not much sence"): the
// straightest run wins over the nearest, so a second way crossing near a gate got its own on the same straight. No
// gate's middle within FIT_GATE_APART of another's (nor A GATE'S PLACE's); a way that crosses the line where only
// such runs are goes through the gate beside, its few steps more taken. The gates' pieces are laid first and nothing is laid that would shut
// something in (defence.c encl_lay, NOTHING SHUT IN). Towers: 2 tiles inside the line, beside the gates first, then
// FIT_TOWER_GAP apart along it.
// A GATE'S PLACE: the cheapest line has no such run where it is short - across a neck of three tiles between a wood
// and a cliff, along a line that turns every other tile (the first games: of the ways that wanted a gate up to 10 a
// plan found none, 104 looks of one AI's - and what cannot get a gate is never closed, NOTHING SHUT IN). Then the
// gate's place is chosen first and the line planned through it: five open tiles in a row on level ground, open
// ground along both sides, within FIT_PIN_REACH of where the way crossed the line and not on ground that is inside
// for certain. Its side towards the base point is inside for certain from then on, its other side outside, its five
// tiles free: the smallest cut then runs along exactly those five and on from their ends to whatever closes it
// there. Planned anew at once for it (the walls that stand free, as ever), FIT_GATES such places a town.
// COMMITTED (the player 2026-11-30, of the pictures of a test game - every AI's line planned anew 7-10 times in 88
// minutes, a plan kept 15 minutes at most once a piece of it stood: none ever closed, the stretches of each plan left
// standing as crossing lines and lone gates: "plan a bit larger, and than commit and reserve the space, having a wall
// with a few buildings outside is better than no closed wall at all ... idealy an unfisnished wall should happen
// anymore in the first place"; [ai_base] ring_commit for a day, level in a head-to-head - docs/testing.md -, on by his
// call and the old way gone with it). The line keeps FIT_MARGIN steps from the town (10 before: room to grow into);
// no piece is ordered before the stone for all of it is there - priority.c's row "ring" holds the open pieces' price, work.c and econ.c gather for it
// -; once a run of it is ordered the plan is kept until every piece is laid (a building outside it then stays outside;
// FIT_STALL without a run ordered gives it up - an enemy camped on the line; and so from when it is chosen to be laid
// and waits for its stone: re-planned each time the town grew past it while it waited, one AI's line went 34 plans
// and 90 minutes without a piece), no new gate's place re-plans it
// meanwhile; and its pieces are laid in order along the line from one end, a gate's five when the line gets there
// (defence.c encl_lay), so what stands is always one stretch.
#define FIT_STALL 1200000
#define FIT_W 125
#define FIT_H (FIT_W / 2)
#define FIT_R 60               // further from the base point (the greater of |dx|, |dy|): outside whatever else
#define FIT_N (FIT_W * FIT_W)
#define FIT_FAR 28
#define FIT_MARGIN 15
// ITS GATES FROM THE START (the player 2026-11-30: "wall that need a passage should be planed with a gate from the
// begining, if they need to have a hole cut in later they probably wont be usefull and shouldnt be greenlit, the ai
// should try to plan a larger wall than that allows the gate it needs"): a line that leaves a way of the town without a
// gate (fp->nogate - none could be found by its crossing, nor A GATE'S PLACE) is planned again FIT_GROW steps further
// out, FIT_GROWS times at most; still without, it is not laid (defence.c: it doesn't pay) - before, it was, and
// NOTHING SHUT IN cut a gate into it or took a piece down once something was shut in.
#define FIT_GROW 5
#define FIT_GROWS 3
// ROOM TO GROW (defence.c ONE RING AN AREA; the main ring of one AI planned 8 times in 85 minutes as its town grew from
// worth 12 to 337, each old line left standing inside): the margin FIT_MARGIN + a step for each FIT_ROOM_PER of the
// town's worth and FIT_GROW for each time the town walked out past the line, FIT_ROOM_MAX more at most
#define FIT_ROOM_PER 25
#define FIT_ROOM_MAX 15
internal int g_fit_margin = FIT_MARGIN;   // the plan's margin (ITS GATES FROM THE START)
#define FIT_PRESS 2
#define FIT_WALL 8
#define FIT_TREE 400
#define FIT_OBJ 2
// CLIFFS (the player 2026-12-03: "id like a heigher weight on cliffs jsut as on trees, to disincentivize ai from leaning on
// them for small gaps"): a cliff closed the line for nothing, so it ran from rock to rock with a few pieces between. Now
// each place the line runs into a cliff's side costs FIT_CLIFF percent of a piece, as a tree: in and out of a rock twice,
// whether it is three tiles or a whole ridge - the ridge is still the cheap border, the small rock is walled past. In the
// flow a cliff's outer tiles can be walked round it at that price, on one side of it: a tile with ground on two sides is no
// way (a thin ridge would be walked through, and walled along instead of used). Water stays free, and a cliff one of its
// own walls meets already.
#define FIT_CLIFF 400
// THE ISLAND'S COAST (the player 2026-12-05, of an island walled along its shore - towers in rows, a round post at every
// step of the beach, the shallows left outside: "coast walls look quite bad, no consideration for the autotilr, and
// they should also be pushed further out if possible, using the shallow water instead of blocking valuable space"):
// defence.c's coast ring was every tile of the land beside the sea - the shore's staircase, two tiles thick at its
// corners, and the shallows (the sea's to the game's areas, ground a citizen wades through and a wall stands on) beyond
// it. Now an island's ring is planned here as a town's is, with the island for the town: all its land inside for
// certain but its last tile before the deep water (FI_LAND, from FIT_W tiles round the base point - an island ringed
// is small: defence.c SAFE SPACE), outside the deep water's edge (FI_SEA: the tiles of water no one walks, beside one
// that is walked - a node of the flow, never a line's tile, so the line can stand on the last tile of the shallows).
// A piece on land costs FIT_COAST_LAND percent of one, on the shallows one and a half by the land, a quarter more a step
// further, one from the third step on: the line goes out as far as the shallows reach where its length grows by less,
// across a spit of them where going round would cost more. Its own walls cost nothing as ever (a coast walled before
// keeps its wall), it is pulled straight (STRAIGHT LINES) and laid along the line (COMMITTED, but laid as its stone
// comes, no price held for it - defence.c encl_walls). The docks (and Navy Yards) are in the line, their ships on the sea
// side; the one nearest the base point has its pocket (and one FIT_POCKET_APART from every other such, on a larger
// island): the ground within ENCL_POCKET - 1 of it outside, for the landings' boarding, so the line goes round it
// ENCL_POCKET tiles out, and the way to the dock gets its gate (THE GATES). (A pocket for each dock left a Small
// Islands island of 410 tiles with 4-5 docks a third outside, its houses there cut off, no straight run for a gate.) A building or a mine (or ground no wall stands on) on the last tile before the deep water or by a pocket
// closes the line there - it can only lean on it (the island's land is all inside, the rest of it outside: there was no
// cut at all in the player's game, 2026-12-05, 121 buildings and 8 docks on an island of 1034 tiles). No margin - the island's land is the room -, and the towers' spots on land behind the line, within
// FIT_COAST_REACH of it, FIT_COAST_GAP apart (as the coast ring's towers were: close, to keep the ships off).
enum { FI_NONE, FI_LAND, FI_SHALLOW, FI_SEA, FI_POCKET = 16, FI_PSINK = 32, FI_SHORE = 64 };   // a kind; flags: the pocket's ground (no source), its outside, a walked tile beside the deep water
#define FIT_COAST_LAND 200
#define FIT_COAST_REACH 4
#define FIT_COAST_GAP 5
#define FIT_POCKET_APART 32
#define FIT_INF 0x3FFFFFFF
#define FIT_GATES 6
#define FIT_DETOUR 16
#define FIT_GATE_REACH 16
#define FIT_GATE_APART 14
#define FIT_TOWER_GAP 8
#define FIT_PIN_REACH 10
// a tile: no ground a citizen walks (water, cliffs, off the map), open ground, a tree, something else in the way, a
// wall's piece of its own (standing, going up, ordered; a gate)
enum { FC_NONE, FC_FREE, FC_TREE, FC_OBJ, FC_OWN };
enum { FF_GATE = 1, FF_GPLAN = 2, FF_PROT = 4, FF_STREET = 8, FF_SRC = 16, FF_SNK = 32, FF_CUT = 64, FF_SHUT = 128, FF_IN = 256, FF_NOWALL = 512, FF_OTHER = 1024, FF_PIN = 2048, FF_MINE = 4096, FF_BLD = 8192, FF_MSRC = 16384 };
// MINES AND BUILDINGS (the player 2026-11-30, of a screenshot - a stone mine and its miners by the line: "dont lean on
// mines at all, threat them as something to protect if possible, the problem is that right now the miner have no
// protection againt projectiles, and it looks silly xD / leaning on towers is fine, other building should wraped by the
// wall, not become part of it"): a mine's or another resource's rock (not a tree) and a building of its own that is not
// a tower are never a tile of the line - it goes round them; those within RING_MINE of the town (as the mines its
// citizens work were already) are inside for certain, the line FIT_MARGIN steps beyond them. Before, such a tile cost
// FIT_OBJ, a quarter of a piece: the line ran along a mine's rocks, the miners outside, and through a building, the
// wall's gap once the mine was worked out or the building gone.
// A MINE'S MARGIN (the player the same day: "the 8 gap is nice, an prefarble against archers, but if to expensive or
// close to enemy territory an 1 tile gap from the mine is fine too, at least it protects agaisnt non arching
// projectiles"): a mine and its way from the town (FF_MSRC) are inside with FIT_MINE_GAP steps of open ground for
// certain, not the town's FIT_MARGIN; the open ground within FIT_MINE_SOFT of a mine costs FIT_MINE_DEAR percent of a
// piece - the line keeps 8 tiles off where that is not over twice the pieces, else it comes in, to a tile.
#define FIT_MINE_GAP 1
#define FIT_MINE_SOFT 8
#define FIT_MINE_DEAR 200
internal struct fit_plan {
    ee_player *pl;
    int n; int16_t x[ENCL_RING], y[ENCL_RING];   // the line's tiles
    int ngate; struct { int16_t x, y; uint8_t dir; } gate[FIT_GATES];
    int npin; struct { int16_t x, y; uint8_t dir; int8_t in; } pin[FIT_GATES];   // A GATE'S PLACE: its middle, its way, the side that is the town's (fit_pin_side's)
    unsigned pins, pins_lost, pins_done;   // such places made; given up (their ground taken, the town grown onto them); their gate stands
    unsigned looks, shut;   // SHUT OFF: looks since its walls began; those at which no walk led from the town to the outside
    int cost, nogate, open, trees, objs, stand;   // the last look's: the cut's price, destinations no gate could be found for, pieces to lay, the line's tiles under trees, under something else, walled
    unsigned plans, fails, held; uint32_t us, us_max, log_t; uint8_t why;   // held: looks that kept a plan that no longer holds (COMMITTED)
    unsigned ng_line, ng_level, ng_sides;   // THE GATES, why the runs of five nearest a crossing were none: not five of the line in a row, not level, no open ground on both sides
    unsigned beside;   // GATES APART: ways sent through the gate beside their crossing instead of a second gate there
    uint32_t run_t;   // COMMITTED: when a run of this plan was last ordered (0: none yet - it waits for its stone)
    uint32_t wait_t;  // COMMITTED: since it was chosen to be laid and waits for its stone (0: not chosen)
    int outgrown, plan_worth;   // ROOM TO GROW: plans the town walked out of; the town's worth at the last plan
    int margin, ungated;   // ITS GATES FROM THE START: the margin it was planned with; ways left without a gate at the last look (not laid)
    unsigned stalled, closed;   // COMMITTED: plans given up after FIT_STALL; plans laid to their last piece
    uint32_t plan_t, begun_t;   // THE FIRST BEGUN OWNS ITS GROUND: when this plan was made; its first run ordered (0: none)
    int hx, hy; uint8_t held_in[FIT_N / 8 + 1];   // the window it was made in and the tiles of it the line holds in, a bit each
    int nmine; int16_t mx[32], my[32];   // ONE PLAN (defence.c): the mines' tiles it holds in, at the last look - one a mine, about
    int st_runs, st_checks, st_price, st_bends[2], st_lone[2], st_no[6];   // STRAIGHT LINES at the last plan: stretches pulled straight, checks of the cut, the price added; bends and lone ones (posts) before and after
} g_fit[PLAYER_SLOTS][RING_N];   // a town ring's slot each (defence.c TOWNS BY WORTH)
internal void fit_ordered(unsigned idx, int slot, uint32_t now) {
    struct fit_plan *fp = &g_fit[pslot(idx)][slot];
    fp->run_t = now ? now : 1;
    if (!fp->begun_t) fp->begun_t = fp->run_t;
}   // defence.c encl_lay: a run of the town ring
internal int fit_begun(unsigned idx, int slot) { return g_fit[pslot(idx)][slot].run_t != 0; }
internal int fit_mine_in(unsigned idx, int slot, int x, int y) {   // ONE PLAN: a mine by x, y (its middle) held in by the plan
    const struct fit_plan *fp = &g_fit[pslot(idx)][slot];
    for (int i = 0; fp->n && i < fp->nmine; i++) if (abs(fp->mx[i] - x) <= 3 && abs(fp->my[i] - y) <= 3) return 1;
    return 0;
}
internal int fit_ungated(unsigned idx, int slot) { return g_fit[pslot(idx)][slot].ungated; }   // ITS GATES FROM THE START: ways without a gate - not laid
internal int fit_chosen(unsigned idx, int slot) { return g_fit[pslot(idx)][slot].run_t || g_fit[pslot(idx)][slot].wait_t; }
internal void fit_waits(unsigned idx, int slot, uint32_t now) { if (!g_fit[pslot(idx)][slot].wait_t) g_fit[pslot(idx)][slot].wait_t = now ? now : 1; }   // defence.c encl_walls: the ring that waits for its stone
internal void fit_clear(unsigned idx, int slot) { memset(&g_fit[pslot(idx)][slot], 0, sizeof g_fit[0][0]); }   // its town gone: no plan
internal struct {
    int x0, y0, start, wade, wade_wall;   // wade: its open tiles under shallow water; those a wall may stand on
    uint8_t cls[FIT_N], dt[FIT_N], de[FIT_N], dm[FIT_N]; uint16_t f[FIT_N]; float hgt[FIT_N];   // dt, de, dm: tiles to the town's nearest building, to the nearest enemy building seen, to its nearest mine inside (255: none)
    uint8_t dn[FIT_N], oin[FIT_N];   // SHARED BORDERS: tiles to the nearest building of its other ringed towns; 1 inside one of their lines, 2 a tile of such a line
    uint8_t sm[FIT_N]; int ch[FIT_N + 1];   // STRAIGHT LINES: a tile's marks (FS_*), a stretch of the line in order
    int d0[FIT_N], d1[FIT_N], q[2 * FIT_N + 2];
    int head[2 * FIT_N + 2], level[2 * FIT_N + 2], it[2 * FIT_N + 2], st[2 * FIT_N + 2];   // the flow's: a tile's two nodes 2i (in) and 2i + 1 (out)
    struct { int to, cap, next; } ed[FIT_N * 14 + 16];
    uint8_t cliff[FIT_N], cside[FIT_N];   // CLIFFS: 1 a cliff's outer tile, 2 one a wall of its own meets; the ground round it (a bit per k_fit_rx / ry)
    uint8_t isl[FIT_N]; int island;   // THE ISLAND'S COAST: a tile's kind (FI_*); the plan is an island's
    int ne;
} g_fitw;   // one look's work, the sim thread's
internal int fit_on_line(unsigned idx, int x, int y) {   // a tile of a kept plan's line
    for (int r = 0; r < RING_N; r++)
        for (int j = 0; j < g_fit[idx][r].n; j++) if (g_fit[idx][r].x[j] == x && g_fit[idx][r].y[j] == y) return 1;
    return 0;
}
internal const int8_t k_fit_dx[4] = { 1, -1, 0, 0 }, k_fit_dy[4] = { 0, 0, 1, -1 };
internal int trusts(int ai, int j);   // diplo.c TRUST
internal unsigned ocean_near(ivec2 p, int r, ivec2 *w);   // landing.c
internal int fit_has(int x, int y) { return x >= g_fitw.x0 && y >= g_fitw.y0 && x < g_fitw.x0 + FIT_W && y < g_fitw.y0 + FIT_W; }
internal int fit_i(int x, int y) { return (y - g_fitw.y0) * FIT_W + x - g_fitw.x0; }
internal int fit_cheb(int i) { int dx = abs(i % FIT_W - FIT_H), dy = abs(i / FIT_W - FIT_H); return dx > dy ? dx : dy; }   // from the base point
// DEAD ENDS (the player 2026-12-03, of a wall with a gate and two towers before a dip of a dozen tiles in a mountain: "the
// ai should only wall in section that go somewhere or contain something valuable, not a random fallof on a mountain"):
// far ground was outside for being far, a pocket in the rock nobody comes out of too. Outside is now only ground an enemy
// can come from: a stretch of it that reaches the window's edge, the sea (a landing), an enemy's building or another of
// its rings' ground. The rest is neither outside nor the town's.
internal unsigned g_fit_dead[2];   // stretches and tiles taken off the outside in the last look
internal void fit_dead_ends(uint32_t now) {
    static uint8_t seen[FIT_N];
    static int comp[FIT_N];
    memset(seen, 0, sizeof seen);
    g_fit_dead[0] = g_fit_dead[1] = 0;
    for (int i0 = 0; i0 < FIT_N; i0++) {
        if (seen[i0] || !(g_fitw.f[i0] & FF_SNK)) continue;
        int h = 0, t = 0, real = 0;
        seen[i0] = 1; comp[t++] = i0;
        while (h < t) {
            int i = comp[h++], x = i % FIT_W, y = i / FIT_W;
            real |= fit_cheb(i) >= FIT_R || g_fitw.oin[i] || !g_fitw.de[i] || (g_fitw.f[i] & FF_OTHER) || encl_coast(iv2(g_fitw.x0 + x, g_fitw.y0 + y));
            for (int k = 0; k < 4; k++) {
                int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k], j = ny * FIT_W + nx;
                if (nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || seen[j] || !(g_fitw.f[j] & FF_SNK)) continue;
                seen[j] = 1; comp[t++] = j;
            }
        }
        if (real) continue;
        for (int k = 0; k < t; k++) g_fitw.f[comp[k]] &= (uint16_t)~FF_SNK;
        g_fit_dead[0]++; g_fit_dead[1] += (unsigned)t;
    }
    static uint32_t said;
    if (g_log && g_fit_dead[0] && (!said || now < said || now - said >= 60000)) {
        said = now ? now : 1;
        fprintf(g_log, "# ring: %u dead ends (%u tiles) not taken for outside round %d,%d\n", g_fit_dead[0], g_fit_dead[1], g_fitw.x0 + FIT_H, g_fitw.y0 + FIT_H);
    }
}
#define FIT_OPEN(j) (g_fitw.cls[j] == FC_FREE || (g_fitw.f[j] & (FF_GATE | FF_GPLAN)))   // its own units walk there (a planned gate's tiles too)
// the window round b as it stands now: each tile's kind, its own walls and open gates, the runs ordered and not there yet
internal void fit_grid(ee_player *pl, struct encl *e, ivec2 b, ee_map *map, int n, uint32_t now) {
    static ee_unit_type *walker;
    static const enum ut_name wline[] = { UT_WALL_LINE };   // oldest first
    ee_unit_type *wtd = NULL;   // the wall it lays (encl_lay's choice): where its ground table lets it stand
    for (int i = (int)(sizeof wline / sizeof *wline) - 1; i >= 0 && !wtd; i--) if (ut_has(g_ut[wline[i]]) && can_build(pl, g_ut[wline[i]])) wtd = type_data(g_ut[wline[i]]);
    if (!walker) walker = type_data(UT(CITIZEN));
    g_fitw.wade = g_fitw.wade_wall = 0;
    int es = map_get_edge_sum(map), es2 = map_get_edge_sum_2(map), ed = map_get_edge_diff(map);
    g_fitw.x0 = b.x - FIT_H; g_fitw.y0 = b.y - FIT_H;
    for (int i = 0; i < FIT_N; i++) {
        int x = g_fitw.x0 + i % FIT_W, y = g_fitw.y0 + i / FIT_W, c = FC_NONE, f = 0;
        ee_tile *tile = x >= 0 && y >= 0 && x < n && y < n && x + y > es && x + y < es2 && y - x < ed && x - y < ed ? map_tile_of(map, x, y) : NULL;
        g_fitw.hgt[i] = tile ? tile_get_height(tile) : 0;
        if (tile && walker && unit_type_terrain_ok(walker, tile_get_kind(tile))) {
            int ok = rm_tile_ok(map, n, x, y), own = 0, other = 0, tree = 0, mine = 0, bld = 0;
            for (void *node = tile_get_objects(tile); node; node = tilenode_get_next(node)) {
                ee_unit *o = tilenode_get_object(node);
                ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                ee_player *ow = td ? unit_get_owner(o) : NULL;
                int cl = td ? unit_type_get_class_id(td) : -1;
                // a felled tree has no hit points and stands in the way until its wood is gone (lets_pass): a tree - taken
                // for something else at a tower's price, the line ran into the woods its citizens cut (2026-12-03)
                if (!td || (!unit_alive(o) && cl != CLS_RESOURCE) || unit_moves(o)) continue;
                // SHARED BORDERS: an ally's wall as its own - it stops the enemy alike, its gates open to it (the player
                // 2026-12-02: "pulls it towards existing ally walls if they are near ... reuses exsiting infrastructure")
                // - a trusted ally's only (diplo.c TRUST: an ally of a few minutes' walls are no shelter to count on)
                if (unit_type_get_is_wall(td) && (ow == pl || (ow && player_get_index(ow) > 0 && !is_enemy(pl, ow) && trusts(player_get_index(pl), player_get_index(ow))))) own = 1;
                else if (cl == CLS_RESOURCE) { tree |= unit_type_get_resource_type(td) == 3; mine |= unit_type_get_resource_type(td) != 3; }
                else if (ow == pl && (class_is_building(cl)) && !is_tower_type(unit_type_get_id(td))) bld = 1;
                else if (ow && ow != pl && player_get_index(ow) > 0 && (unit_type_get_is_wall(td) || class_is_building(cl))) other = 1;
            }
            if (own) {   // its wall, standing or going up: shut - but a gate of its that opens to it
                c = FC_OWN;
                if (ok == 2) { ee_unit *g = rm_gate_on(tile); if (g && gate_opens_for(g, pl)) f |= FF_GATE; }
            } else if (other) { c = FC_OBJ; f |= FF_OTHER; }   // another player's: a piece's price, laid when it is gone
            else if (ok == 1 || (wtd && can_place_area(pl, unit_type_get_id(wtd), x, y, 1))) {   // open, or what stands there can be BUILT OVER
                c = FC_FREE;
                if (wtd && !unit_type_terrain_ok(wtd, tile_get_kind(tile))) f |= FF_NOWALL;   // ground it walks and no wall stands on
                if (tile_is_shallows(tile)) { g_fitw.wade++; g_fitw.wade_wall += !(f & FF_NOWALL); }
            } else c = tree ? FC_TREE : FC_OBJ;
            if (c == FC_OBJ || c == FC_TREE) f |= (mine ? FF_MINE : 0) | (bld ? FF_BLD : 0);   // MINES AND BUILDINGS
        }
        g_fitw.cls[i] = (uint8_t)c; g_fitw.f[i] = (uint16_t)f;
    }
    for (int k = 0; k < 24; k++) {   // a run ordered: as good as standing (but a piece the game left out, defence.c encl_pending)
        if (!e->pend[k].t || now - e->pend[k].t >= 240000) continue;
        int ax = e->pend[k].ax, ay = e->pend[k].ay, dx = e->pend[k].bx - ax, dy = e->pend[k].by - ay;
        int len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
        for (int j = 0; j <= len; j++) {
            int x = ax + sx * j, y = ay + sy * j;
            if (fit_has(x, y) && g_fitw.cls[fit_i(x, y)] == FC_FREE && encl_pending(e, x, y, now)) g_fitw.cls[fit_i(x, y)] = FC_OWN;
        }
    }
    // a piece taken down for a pocket: the line's still, as if it stood (it was priced never to be walled until
    // 2026-12-05: the next plan bent off the whole stretch for one tile, and spent walls took the stretch down - P2's 33
    // pieces in the player's game, its hole a woodcutter's pocket; defence.c A WOODCUTTER'S POCKET lays it again)
    for (int k = 0; k < e->nopen; k++)
        if (fit_has(e->open_x[k], e->open_y[k]) && g_fitw.cls[fit_i(e->open_x[k], e->open_y[k])] == FC_FREE) g_fitw.cls[fit_i(e->open_x[k], e->open_y[k])] = FC_OWN;
    g_fitw.start = -1;
    for (int r = 0; r <= 6 && g_fitw.start < 0; r++)   // the open tile nearest the base point
        for (int dy = -r; dy <= r && g_fitw.start < 0; dy++)
            for (int dx = -r; dx <= r; dx++)
                if ((abs(dx) == r || abs(dy) == r) && FIT_OPEN(fit_i(b.x + dx, b.y + dy))) { g_fitw.start = fit_i(b.x + dx, b.y + dy); break; }
}
// its own units' walk from tile s (four ways) over open ground and its open gates, not over the tiles flagged `shut`
internal void fit_walk(int s, int shut, int *d) {
    int h = 0, t = 0;
    for (int i = 0; i < FIT_N; i++) d[i] = -1;
    d[s] = 0; g_fitw.q[t++] = s;
    while (h < t) {
        int i = g_fitw.q[h++], x = i % FIT_W, y = i / FIT_W;
        for (int k = 0; k < 4; k++) {
            int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k], j = ny * FIT_W + nx;
            if (nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || d[j] >= 0 || !FIT_OPEN(j) || (g_fitw.f[j] & shut)) continue;
            d[j] = d[i] + 1; g_fitw.q[t++] = j;
        }
    }
}
// tiles (eight ways, whatever stands between) from the tiles flagged `from`, or from the points p, into d; 255: none or further
internal void fit_spread(int from, const ivec2 *p, int np, uint8_t *d) {
    int h = 0, t = 0;
    memset(d, 255, FIT_N);
    for (int i = 0; from && i < FIT_N; i++) if (g_fitw.f[i] & from) { d[i] = 0; g_fitw.q[t++] = i; }
    for (int k = 0; k < np; k++) if (fit_has(p[k].x, p[k].y) && d[fit_i(p[k].x, p[k].y)]) { d[fit_i(p[k].x, p[k].y)] = 0; g_fitw.q[t++] = fit_i(p[k].x, p[k].y); }
    while (h < t) {
        int i = g_fitw.q[h++], x = i % FIT_W, y = i / FIT_W;
        if (d[i] >= 254) continue;
        for (int m = 0; m < 9; m++) {
            int nx = x + m % 3 - 1, ny = y + m / 3 - 1, j = ny * FIT_W + nx;
            if (nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || d[j] != 255) continue;
            d[j] = (uint8_t)(d[i] + 1); g_fitw.q[t++] = j;
        }
    }
}
// the footprint (x, y, sz) is the town's: its tiles, and the way there from the base point - inside the kept plan's
// line where there is one (d0: the walk with it shut), else the shortest (d1: a way that left through a stretch not
// laid yet and came back would press on the line every look)
internal void fit_protect(int x, int y, int sz, int mine) {   // mine: A MINE'S MARGIN, its tiles and way FF_MSRC
    uint16_t mf = (uint16_t)(FF_PROT | (mine ? FF_MSRC : 0));
    int best = -1;
    const int *d = g_fitw.d0;
    for (int pass = 0; pass < 2 && best < 0; pass++, d = g_fitw.d1)
        for (int ty = y - 1; ty <= y + sz; ty++)
            for (int tx = x - 1; tx <= x + sz; tx++) {
                if (!fit_has(tx, ty)) continue;
                int j = fit_i(tx, ty);
                if (tx >= x && tx < x + sz && ty >= y && ty < y + sz) g_fitw.f[j] |= mf;
                if (d[j] >= 0 && (best < 0 || d[j] < d[best])) best = j;
            }
    d = best >= 0 && g_fitw.d0[best] >= 0 ? g_fitw.d0 : g_fitw.d1;
    for (int j = best; j >= 0 && !(g_fitw.f[j] & FF_STREET); ) {
        g_fitw.f[j] |= (uint16_t)(FF_STREET | (mine ? FF_MSRC : 0));
        int nx = -1;
        for (int k = 0; k < 4 && nx < 0; k++) {
            int tx = j % FIT_W + k_fit_dx[k], ty = j / FIT_W + k_fit_dy[k];
            if (tx >= 0 && ty >= 0 && tx < FIT_W && ty < FIT_W && d[ty * FIT_W + tx] == d[j] - 1) nx = ty * FIT_W + tx;
        }
        j = nx;
    }
}
// what is inside for certain: the town's tiles and ways, and the open ground within `margin` steps of them - never
// a tile that is outside or beside one (the flow would have no cut)
internal void fit_sources_from(int mines, int margin);
internal void fit_sources(int margin) {   // the town's margin, then the mines' (A MINE'S MARGIN)
    for (int i = 0; i < FIT_N; i++) { g_fitw.f[i] &= (uint16_t)~FF_SRC; g_fitw.d1[i] = -1; }
    fit_sources_from(0, margin);
    fit_sources_from(1, margin < FIT_MINE_GAP ? margin : FIT_MINE_GAP);
}
internal void fit_sources_from(int mines, int margin) {
    int h = 0, t = 0;
    for (int i = 0; i < FIT_N; i++) {
        if (!(g_fitw.f[i] & (FF_PROT | FF_STREET)) || !(g_fitw.f[i] & FF_MSRC) != !mines || g_fitw.d1[i] >= 0 || g_fitw.cls[i] == FC_NONE || g_fitw.cls[i] == FC_OWN || fit_cheb(i) >= FIT_R) continue;
        if (g_fitw.oin[i] == 1) continue;   // SHARED BORDERS: a mine or way inside another of its rings is that ring's (inside and outside at once: no cut, a town's ring never laid)
        if (g_fitw.oin[i] == 2 && !(g_fitw.f[i] & FF_PROT)) continue;   // nor is a way along the other ring's line: inside for certain it took no piece, and the line ran one tile beside it (2026-12-03)
        g_fitw.f[i] = (uint16_t)((g_fitw.f[i] | FF_SRC) & ~FF_SNK);
        for (int k = 0; k < 4; k++) g_fitw.f[i + k_fit_dy[k] * FIT_W + k_fit_dx[k]] &= (uint16_t)~FF_SNK;   // fit_cheb < FIT_R: in the window
        g_fitw.d1[i] = 0; g_fitw.q[t++] = i;
    }
    while (h < t) {
        int i = g_fitw.q[h++];
        if (g_fitw.d1[i] >= margin) continue;
        for (int k = 0; k < 4; k++) {
            int j = i + k_fit_dy[k] * FIT_W + k_fit_dx[k], by_out = 0;
            if (g_fitw.d1[j] >= 0 || g_fitw.cls[j] != FC_FREE || g_fitw.oin[j] == 2 || (g_fitw.f[j] & (FF_SNK | FF_NOWALL)) || fit_cheb(j) >= FIT_R) continue;
            for (int m = 0; m < 4; m++) by_out |= g_fitw.f[j + k_fit_dy[m] * FIT_W + k_fit_dx[m]] & FF_SNK;
            if (by_out) continue;
            g_fitw.f[j] |= FF_SRC; g_fitw.d1[j] = g_fitw.d1[i] + 1; g_fitw.q[t++] = j;
        }
    }
}
internal void fit_edge(int a, int b, int cap) {
    g_fitw.ed[g_fitw.ne].to = b; g_fitw.ed[g_fitw.ne].cap = cap; g_fitw.ed[g_fitw.ne].next = g_fitw.head[a]; g_fitw.head[a] = g_fitw.ne++;
    g_fitw.ed[g_fitw.ne].to = a; g_fitw.ed[g_fitw.ne].cap = 0; g_fitw.ed[g_fitw.ne].next = g_fitw.head[b]; g_fitw.head[b] = g_fitw.ne++;
}
internal const int8_t k_fit_rx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 }, k_fit_ry[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };   // round a tile; the even ones beside it
internal void fit_cliffs(void) {
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    memset(g_fitw.cliff, 0, FIT_N);
    for (int i = 0; i < FIT_N; i++) {
        int x = i % FIT_W, y = i / FIT_W, mx = g_fitw.x0 + x, my = g_fitw.y0 + y, round = 0, own = 0, sides = 0, corners = 0, side = 0, corner = 0;
        if (g_fitw.cls[i] != FC_NONE || mx < 0 || my < 0 || mx >= n || my >= n || area_id(iv2(mx, my), 1)) continue;
        for (int m = 0; m < 8; m++) {
            int nx = x + k_fit_rx[m], ny = y + k_fit_ry[m];
            if (nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || g_fitw.cls[ny * FIT_W + nx] == FC_NONE) continue;
            round |= 1 << m; own |= g_fitw.cls[ny * FIT_W + nx] == FC_OWN;
        }
        if (!round) continue;
        if (round == 255) { sides = 1; side = 255; }
        else for (int m = 0; m < 8; m++) {   // the ground round it in stretches, each from its first tile on
            int g = 0, beside = 0;
            if (!(round >> m & 1) || (round >> ((m + 7) & 7) & 1)) continue;
            for (int k = m; round >> (k & 7) & 1; k++) { g |= 1 << (k & 7); beside |= !(k & 1); }
            if (beside) { sides++; side = g; } else { corners++; corner = g; }
        }
        if (sides > 1 || (!sides && corners > 1)) continue;
        g_fitw.cliff[i] = (uint8_t)(own ? 2 : 1); g_fitw.cside[i] = (uint8_t)(sides ? side : corner);
    }
}
internal int fit_same_side(int i, int j) {   // of two cliff tiles beside each other: ground by both, so the way round it goes on
    for (int m = 0; m < 8; m++)
        for (int k = 0; k < 8; k++)
            if ((g_fitw.cside[i] >> m & 1) && (g_fitw.cside[j] >> k & 1) && i + k_fit_ry[m] * FIT_W + k_fit_rx[m] == j + k_fit_ry[k] * FIT_W + k_fit_rx[k]) return 1;
    return 0;
}
internal int fit_walks(int i) { return g_fitw.cls[i] != FC_NONE || g_fitw.cliff[i] || (g_fitw.isl[i] & 15) == FI_SEA; }   // a node of the flow
internal int fit_price(int i) {   // what closing the tile costs
    int f = g_fitw.f[i], c = g_fitw.cls[i], wall = FIT_WALL + (g_fitw.dt[i] < 255 ? g_fitw.dt[i] : 255) / 4;
    if (g_fitw.island) wall = (g_fitw.isl[i] & 15) != FI_SHALLOW ? FIT_WALL * FIT_COAST_LAND / 100 : FIT_WALL + (g_fitw.dt[i] <= 1 ? 4 : g_fitw.dt[i] == 2 ? 2 : 0);   // THE ISLAND'S COAST
    if (c == FC_NONE) return (g_fitw.isl[i] & 15) == FI_SEA ? FIT_INF : g_fitw.cliff[i] == 1 ? wall * FIT_CLIFF / 100 : 0;
    if (g_fitw.dm[i] <= FIT_MINE_SOFT) wall = wall * FIT_MINE_DEAR / 100;   // A MINE'S MARGIN: in an archer's reach of its miners
    if (g_fitw.island && (f & (FF_NOWALL | FF_MINE | FF_BLD)) && !(f & FF_SRC)) return 0;   // THE ISLAND'S COAST: it closes the shore, a pocket's side
    return f & (FF_SRC | FF_NOWALL | FF_MINE | FF_BLD) ? FIT_INF : c == FC_OWN || (f & FF_PIN) ? 0 : c == FC_FREE && g_fitw.oin[i] == 2 ? 1 : c == FC_FREE || (f & FF_OTHER) ? wall : c == FC_TREE ? wall * FIT_TREE / 100 : FIT_OBJ;
}
// the smallest cut between what is inside for certain and the outside: its tiles flagged FF_CUT, its price - -1: none
// (the town reaches the outside over tiles no wall can stand on)
internal int fit_flow(void) {
    int S = 2 * FIT_N, T = S + 1, nn = T + 1, flow = 0;
    g_fitw.ne = 0;
    for (int i = 0; i < nn; i++) g_fitw.head[i] = -1;
    for (int i = 0; i < FIT_N; i++) {
        if (!fit_walks(i)) continue;
        int f = g_fitw.f[i], x = i % FIT_W, y = i / FIT_W;
        fit_edge(2 * i, 2 * i + 1, fit_price(i));
        for (int k = 0; k < 4; k++) {
            int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k];
            if (nx >= 0 && ny >= 0 && nx < FIT_W && ny < FIT_W && fit_walks(ny * FIT_W + nx) && (g_fitw.cls[i] != FC_NONE || g_fitw.cls[ny * FIT_W + nx] != FC_NONE || fit_same_side(i, ny * FIT_W + nx))) fit_edge(2 * i + 1, 2 * (ny * FIT_W + nx), FIT_INF);
        }
        if (f & FF_SRC) fit_edge(S, 2 * i, FIT_INF);
        if (f & FF_SNK) fit_edge(2 * i + 1, T, FIT_INF);
    }
    for (;;) {   // Dinic: the levels by a walk from S, then every way along them filled
        int h = 0, t = 0, sp = 0, u = S;
        for (int i = 0; i < nn; i++) g_fitw.level[i] = -1;
        g_fitw.level[S] = 0; g_fitw.q[t++] = S;
        while (h < t && g_fitw.level[T] < 0) {
            int a = g_fitw.q[h++];
            for (int ei = g_fitw.head[a]; ei >= 0; ei = g_fitw.ed[ei].next)
                if (g_fitw.ed[ei].cap > 0 && g_fitw.level[g_fitw.ed[ei].to] < 0) { g_fitw.level[g_fitw.ed[ei].to] = g_fitw.level[a] + 1; g_fitw.q[t++] = g_fitw.ed[ei].to; }
        }
        if (g_fitw.level[T] < 0) break;
        memcpy(g_fitw.it, g_fitw.head, (size_t)nn * sizeof g_fitw.it[0]);
        for (;;) {
            if (u == T) {
                int f = FIT_INF, i = 0;
                for (int k = 0; k < sp; k++) if (g_fitw.ed[g_fitw.st[k]].cap < f) f = g_fitw.ed[g_fitw.st[k]].cap;
                if (f >= FIT_INF) return -1;
                for (int k = 0; k < sp; k++) { g_fitw.ed[g_fitw.st[k]].cap -= f; g_fitw.ed[g_fitw.st[k] ^ 1].cap += f; }
                flow += f;
                while (i < sp && g_fitw.ed[g_fitw.st[i]].cap) i++;   // back to the first edge it filled
                sp = i; u = sp ? g_fitw.ed[g_fitw.st[sp - 1]].to : S;
                continue;
            }
            int ei = g_fitw.it[u];
            while (ei >= 0 && !(g_fitw.ed[ei].cap > 0 && g_fitw.level[g_fitw.ed[ei].to] == g_fitw.level[u] + 1)) ei = g_fitw.ed[ei].next;
            g_fitw.it[u] = ei;
            if (ei >= 0) { g_fitw.st[sp++] = ei; u = g_fitw.ed[ei].to; continue; }
            if (!sp) break;
            g_fitw.level[u] = -1;   // a dead end: not entered again at this level
            sp--; u = sp ? g_fitw.ed[g_fitw.st[sp - 1]].to : S;
            g_fitw.it[u] = g_fitw.ed[g_fitw.st[sp]].next;
        }
    }
    {   // the cut nearest the town: what S still reaches; its tiles those it reaches into and not through, with a
        // tile beyond it does not reach (a wall of its own inside the line has the town on both sides: not the line's)
        int h = 0, t = 0;
        for (int i = 0; i < nn; i++) g_fitw.level[i] = 0;
        g_fitw.level[S] = 1; g_fitw.q[t++] = S;
        while (h < t) {
            int a = g_fitw.q[h++];
            for (int ei = g_fitw.head[a]; ei >= 0; ei = g_fitw.ed[ei].next)
                if (g_fitw.ed[ei].cap > 0 && !g_fitw.level[g_fitw.ed[ei].to]) { g_fitw.level[g_fitw.ed[ei].to] = 1; g_fitw.q[t++] = g_fitw.ed[ei].to; }
        }
        for (int i = 0; i < FIT_N; i++) {
            int beyond = 0, x = i % FIT_W, y = i / FIT_W;
            g_fitw.f[i] &= (uint16_t)~FF_CUT;
            if (g_fitw.cls[i] == FC_NONE || !g_fitw.level[2 * i] || g_fitw.level[2 * i + 1]) continue;
            for (int k = 0; k < 4 && !beyond; k++) {
                int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k];
                beyond = nx >= 0 && ny >= 0 && nx < FIT_W && ny < FIT_W && (g_fitw.cls[ny * FIT_W + nx] != FC_NONE || (g_fitw.isl[ny * FIT_W + nx] & 15) == FI_SEA) && !g_fitw.level[2 * (ny * FIT_W + nx)];   // (the island's deep water too)
            }
            if (beyond || (g_fitw.f[i] & FF_SNK)) g_fitw.f[i] |= FF_CUT;
        }
    }
    return flow;
}
// THE FIRST BEGUN OWNS ITS GROUND (the player 2026-12-03, of two screenshots - knots of posts where two of an AI's rings
// met: "where also still geting these blobs"): a town of its own standing inside another's ring planned a ring of its
// own, whose line crossed the first's and ran on inside it - SHARED BORDERS takes as outside only the ground nearer the
// other town, and two rings planned at one look did not know each other's line. Now what a line holds in is outside
// to every ring begun after it, its line theirs to lean on; a later plan's tiles in there are not laid (a plan begun
// before this was known), and a plan that only waits for its stone is made anew once a ring beside it is begun.
internal int fit_holds(const struct fit_plan *o, int x, int y) {
    int dx = x - o->hx, dy = y - o->hy, i = dy * FIT_W + dx;
    return o->n && dx >= 0 && dy >= 0 && dx < FIT_W && dy < FIT_W && (o->held_in[i >> 3] >> (i & 7) & 1);
}
internal int fit_before(unsigned pi, const struct encl *e, int r) {   // its ring r was begun before e's
    const struct fit_plan *o = &g_fit[pi][r], *fp = &g_fit[pi][e->slot];
    if (r == e->slot || !o->begun_t || !o->n || !g_encs[pi][r].worth || o->pl != fp->pl) return 0;
    return !fp->begun_t || o->begun_t < fp->begun_t || (o->begun_t == fp->begun_t && r < e->slot);
}
internal int fit_owned(unsigned pi, const struct encl *e, int x, int y) {
    for (int r = 0; r < RING_N; r++) if (fit_before(pi, e, r) && fit_holds(&g_fit[pi][r], x, y)) return 1;
    return 0;
}
internal void fit_hold(struct fit_plan *fp, uint32_t now) {   // the plan just made: what it holds in (FF_IN)
    memset(fp->held_in, 0, sizeof fp->held_in);
    fp->hx = g_fitw.x0; fp->hy = g_fitw.y0; fp->plan_t = now;   // begun_t stays: a town keeps its claim when it plans anew (2026-12-03: 19 tiles held back until then were laid beside the standing line)
    for (int i = 0; fp->n && i < FIT_N; i++) if (g_fitw.f[i] & FF_IN) fp->held_in[i >> 3] |= (uint8_t)(1 << (i & 7));
}
// what the line (FF_CUT) holds in, from the tiles inside for certain (FF_SRC) - trees, buildings and its own walls
// off the line may go, so the walk passes them: FF_IN. 1: it gets outside
internal int fit_inside(void) {
    int h = 0, t = 0, out = 0;
    for (int i = 0; i < FIT_N; i++) {
        g_fitw.f[i] &= (uint16_t)~FF_IN;
        if ((g_fitw.f[i] & FF_SRC) && !(g_fitw.f[i] & FF_CUT)) { g_fitw.f[i] |= FF_IN; g_fitw.q[t++] = i; }
    }
    while (h < t) {
        int i = g_fitw.q[h++], x = i % FIT_W, y = i / FIT_W;
        out |= (g_fitw.f[i] & FF_SNK) || (g_fitw.isl[i] & FI_SHORE);   // (THE ISLAND'S COAST: the deep water beside it)
        for (int k = 0; k < 4; k++) {
            int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k], j = ny * FIT_W + nx;
            if (nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || g_fitw.cls[j] == FC_NONE || (g_fitw.f[j] & (FF_IN | FF_CUT))) continue;
            g_fitw.f[j] |= FF_IN; g_fitw.q[t++] = j;
        }
    }
    return out != 0;
}
// STRAIGHT LINES (the player 2026-12-02, of two screenshots - the walls' round posts in clusters, a corner every few
// tiles: "would it possible for the ai to consider how the autotile will fit together the pieces ... id like the ai to
// avoid thing like in the images for purly ästätic reasons"): of the many cuts of one price the flow finds one that
// turns where it likes - two straight pieces, a diagonal, three straight, a diagonal -, and the wall's joins
// (engine/walls.c WALL JOINS) put a round post at every lone bend. A wall drawn straight at any angle has none: its
// steps aside are jogs, one line through them. So the cut is pulled straight, stretch by stretch between its fixed tiles
// (its ends, a junction, its own walls and a gate's place - the tiles of no price): from a stretch's start, the farthest
// of its tiles a straight line (8-connected, as the game lays a wall) reaches instead of the tiles between - each of its
// tiles one a piece may stand on, not outside for certain, beside no tile of the line but its own (no new joint), its
// price at most a tenth and a piece more than theirs, and the town still shut off (fit_inside) -, then on from there.
// Corners stay where the line must turn.
#define FIT_STRAIGHT_LEN 48       // a straight line's tiles at most
#define FIT_STRAIGHT_CHECKS 400   // checks of the whole cut a plan, at most (one walk over the window each)
enum { FS_SEEN = 1, FS_NEW = 2, FS_OLD = 4, FS_BEND = 8 };
internal int fit_nb8(int i, int *nb) {   // the line's tiles beside i (eight ways)
    int x = i % FIT_W, y = i / FIT_W, k = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int nx = x + dx, ny = y + dy;
            if ((dx || dy) && nx >= 0 && ny >= 0 && nx < FIT_W && ny < FIT_W && (g_fitw.f[ny * FIT_W + nx] & FF_CUT)) nb[k++] = ny * FIT_W + nx;
        }
    return k;
}
internal int fit_fixed(int i) {   // a stretch's end: not two of the line beside it, or a tile of no price
    int nb[8];
    return fit_nb8(i, nb) != 2 || fit_price(i) <= 1;
}
// the bends of the line (a tile with two of it beside, not opposite each other) and the lone ones - no bend beside
// them: a jog's two bend back at each other - the round posts its corners get
internal void fit_bends(int *bends, int *lone) {
    int nb[8];
    *bends = *lone = 0;
    for (int i = 0; i < FIT_N; i++) {
        g_fitw.sm[i] &= (uint8_t)~FS_BEND;
        if (!(g_fitw.f[i] & FF_CUT) || fit_nb8(i, nb) != 2) continue;
        if (nb[0] % FIT_W - i % FIT_W == i % FIT_W - nb[1] % FIT_W && nb[0] / FIT_W - i / FIT_W == i / FIT_W - nb[1] / FIT_W) continue;
        g_fitw.sm[i] |= FS_BEND; ++*bends;
    }
    for (int i = 0; i < FIT_N; i++) {
        if (!(g_fitw.sm[i] & FS_BEND)) continue;
        int n = fit_nb8(i, nb), by = 0;
        for (int k = 0; k < n; k++) by |= g_fitw.sm[nb[k]] & FS_BEND;
        *lone += !by;
    }
}
// the tiles of the straight line from a to b (window indices) into out, as the game lays a wall: along the longer
// axis a tile a step, the other rounded to the nearest; -1 longer than max
internal int fit_line(int a, int b, int *out, int max) {
    int x0 = a % FIT_W, y0 = a / FIT_W, dx = b % FIT_W - x0, dy = b / FIT_W - y0, ax = abs(dx), ay = abs(dy);
    int major = ax > ay ? ax : ay, minor = ax > ay ? ay : ax, n = major + 1;
    if (n > max) return -1;
    for (int k = 0; k < n; k++) {
        int m = major ? (2 * k * minor + major) / (2 * major) : 0;
        int x = x0 + (dx < 0 ? -1 : 1) * (ax > ay ? k : m), y = y0 + (dy < 0 ? -1 : 1) * (ax > ay ? m : k);
        out[k] = y * FIT_W + x;
    }
    return n;
}
// one stretch ch[0..m-1] (its ends fixed) pulled straight where it may
internal void fit_pull(struct fit_plan *fp, int *ch, int m) {
    static int ln[FIT_STRAIGHT_LEN];
    int a = 0, nb[8];
    while (a < m - 2 && fp->st_checks < FIT_STRAIGHT_CHECKS) {
        int next = a + 1;
        for (int b = (m - 1 < a + FIT_STRAIGHT_LEN - 1 ? m - 1 : a + FIT_STRAIGHT_LEN - 1); b >= a + 2; b--) {
            int n = fit_line(ch[a], ch[b], ln, FIT_STRAIGHT_LEN), same = n == b - a + 1, ok = n > 0, was = 0, now = 0;
            for (int k = 0; same && k < n; k++) same = ln[k] == ch[a + k];
            if (same) { next = b; break; }   // straight already
            if (!ok) continue;
            for (int k = a + 1; k < b; k++) { g_fitw.sm[ch[k]] |= FS_OLD; was += fit_price(ch[k]); }
            for (int k = 0; k < n; k++) g_fitw.sm[ln[k]] |= FS_NEW;
            int why = 0;
            for (int k = 1; k < n - 1 && !why; k++) {
                int t = ln[k], f = g_fitw.f[t], p = fit_price(t), c = fit_nb8(t, nb);
                why = g_fitw.cls[t] == FC_NONE || p >= FIT_INF ? 1 : (f & FF_CUT) && !(g_fitw.sm[t] & FS_OLD) ? 2 : (f & (FF_SNK | FF_PROT)) && !(g_fitw.sm[t] & FS_OLD) ? 3 : 0;
                for (int j = 0; j < c && !why; j++) if (!(g_fitw.sm[nb[j]] & (FS_NEW | FS_OLD))) why = 4;   // no new joint with the line elsewhere
                now += p;
            }
            if (!why && now > was + was / 10 + FIT_WALL) why = 5;
            if (why) fp->st_no[why]++;
            ok = !why;
            if (ok) {
                for (int k = a + 1; k < b; k++) g_fitw.f[ch[k]] &= (uint16_t)~FF_CUT;
                for (int k = 1; k < n - 1; k++) g_fitw.f[ln[k]] |= FF_CUT;
                fp->st_checks++;
                if (fit_inside()) {   // the town gets out: as it was
                    fp->st_no[0]++;
                    for (int k = 1; k < n - 1; k++) g_fitw.f[ln[k]] &= (uint16_t)~FF_CUT;
                    for (int k = a + 1; k < b; k++) g_fitw.f[ch[k]] |= FF_CUT;
                    ok = 0;
                }
            }
            for (int k = a + 1; k < b; k++) g_fitw.sm[ch[k]] &= (uint8_t)~FS_OLD;
            for (int k = 0; k < n; k++) g_fitw.sm[ln[k]] &= (uint8_t)~FS_NEW;
            if (!ok) continue;
            for (int k = 0; k < n; k++) g_fitw.sm[ln[k]] |= FS_SEEN;
            fp->st_runs++; fp->st_price += now - was;
            // the stretch on from b as it was; the line in its place (its tiles fixed now)
            next = b;
            break;
        }
        a = next;
    }
}
internal void fit_straighten(struct fit_plan *fp) {
    int nb[8], *ch = g_fitw.ch;
    fp->st_runs = fp->st_checks = fp->st_price = 0;
    memset(fp->st_no, 0, sizeof fp->st_no);
    fit_bends(&fp->st_bends[0], &fp->st_lone[0]);
    for (int i = 0; i < FIT_N; i++) g_fitw.sm[i] &= (uint8_t)~FS_SEEN;
    for (int pass = 0; pass < 2; pass++)   // from the fixed tiles, then a closed loop with none from any of its tiles
        for (int s = 0; s < FIT_N; s++) {
            if (!(g_fitw.f[s] & FF_CUT) || (g_fitw.sm[s] & FS_SEEN) || (!pass && !fit_fixed(s))) continue;
            if (pass) g_fitw.sm[s] |= FS_SEEN;
            int c = fit_nb8(s, nb);
            for (int k = 0; k < c; k++) {
                int prev = s, cur = nb[k], m = 0;
                if ((g_fitw.sm[cur] & FS_SEEN) || fit_fixed(cur)) continue;
                ch[m++] = s;
                while (!fit_fixed(cur) && !(g_fitw.sm[cur] & FS_SEEN) && m < FIT_N) {
                    int nn[8];
                    fit_nb8(cur, nn);
                    int nx = nn[0] == prev ? nn[1] : nn[0];
                    g_fitw.sm[cur] |= FS_SEEN; ch[m++] = cur; prev = cur; cur = nx;
                }
                if (cur != s && !fit_fixed(cur)) continue;   // ran into a stretch walked already
                ch[m++] = cur;
                fit_pull(fp, ch, m);
            }
            if (!pass) g_fitw.sm[s] |= FS_SEEN;
        }
    fit_bends(&fp->st_bends[1], &fp->st_lone[1]);
}
// does the kept plan still hold: 0 yes, 2 the town walks out past it (a building of the town beyond it), 3 something
// of the town within FIT_PRESS steps of a piece not laid yet. Leaves its tiles flagged FF_CUT and what it holds FF_IN.
internal int fit_valid(struct fit_plan *fp) {
    int pressed = 0;
    fit_sources(g_fitw.island ? 0 : FIT_PRESS);   // THE ISLAND'S COAST: no margin
    for (int i = 0; i < FIT_N; i++) g_fitw.f[i] &= (uint16_t)~FF_CUT;
    for (int k = 0; k < fp->n; k++) {
        if (!fit_has(fp->x[k], fp->y[k])) continue;
        int i = fit_i(fp->x[k], fp->y[k]);
        pressed |= g_fitw.f[i] & FF_SRC;
        g_fitw.f[i] |= FF_CUT;
    }
    return fit_inside() ? 2 : pressed ? 3 : 0;
}
// A GATE'S PLACE: the tiles along one side of the five (sg 1 or -1) into out - 5 along the tiles, 10 (6 of them
// twice) on a diagonal; -1: one of them beyond the window
internal int fit_pin_side(int cx, int cy, int dir, int sg, int *out) {
    int ux = k_gate_step[dir][0], uy = k_gate_step[dir][1], n = 0;
    for (int i = -2; i <= 2; i++)
        for (int k = 0; k < 4; k++) {
            int x = cx + ux * i + k_fit_dx[k], y = cy + uy * i + k_fit_dy[k];
            if ((k_fit_dx[k] * -uy + k_fit_dy[k] * ux) * sg <= 0) continue;
            if (!fit_has(x, y)) return -1;
            out[n++] = fit_i(x, y);
        }
    return n;
}
internal int fit_by(int j, int flag) {   // a tile beside j (four ways) has the flag
    int x = j % FIT_W, y = j / FIT_W, r = 0;
    for (int k = 0; k < 4; k++) {
        int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k];
        if (nx >= 0 && ny >= 0 && nx < FIT_W && ny < FIT_W) r |= g_fitw.f[ny * FIT_W + nx] & flag;
    }
    return r != 0;
}
// can five tiles centred at (cx, cy) along dir be a gate's place, with side `in` the town's: the five open or its own
// pieces, level, not inside for certain; the town's side not outside nor beside it, the other side not inside for
// certain nor beside it, open ground all of both (after fit_sources(FIT_MARGIN): FF_SRC is the margin's)
// A GATE IN A STRAIGHT (the player 2026-11-30: "while the gate only needs 5 wall pices, the ai should try to place/plan it
// on a7 or idealy 9 piece straight wall, thats just meant to make the bases look cleaner with a only little extra cost
// for the ai"): the run its five are the middle of - 9, 7 or 5 - by the tiles 3 and 4 along each way: a gate's place
// on the line where they are the line's to wall or its own (fit_straight); a gate's place planned first where they are
// open ground it may wall (fit_pin_straight - and they are pinned too, the line drawn straight along them). Of the
// places within reach the one in the longest run, then the nearest.
internal int fit_straight(int cx, int cy, int dir, int pin) {
    int ux = k_gate_step[dir][0], uy = k_gate_step[dir][1], n = 5;
    for (int k = 3; k <= 4; k++, n += 2)
        for (int sg = -1; sg <= 1; sg += 2) {
            int x = cx + ux * k * sg, y = cy + uy * k * sg;
            if (!fit_has(x, y)) return n;
            int j = fit_i(x, y), f = g_fitw.f[j], c = g_fitw.cls[j];
            if (pin ? c != FC_FREE || (f & (FF_SRC | FF_SNK | FF_PROT | FF_STREET | FF_NOWALL | FF_GATE)) : !(f & FF_CUT) || (c != FC_FREE && c != FC_OWN)) return n;
        }
    return n;
}
internal float gate_level(ee_map *map);   // defence.c: the rise a gate's five tiles may have
internal int fit_pin_ok(ee_map *map, int cx, int cy, int dir, int in) {
    int ux = k_gate_step[dir][0], uy = k_gate_step[dir][1], side[10], n;
    float lo = 0, hi = 0;
    for (int i = -2; i <= 2; i++) {
        int x = cx + ux * i, y = cy + uy * i;
        if (!fit_has(x, y)) return 0;
        int j = fit_i(x, y);
        if ((g_fitw.cls[j] != FC_FREE && g_fitw.cls[j] != FC_OWN) || (g_fitw.f[j] & (FF_SRC | FF_SNK | FF_PROT | FF_STREET | FF_NOWALL | FF_GATE))) return 0;
        if (i == -2 || g_fitw.hgt[j] < lo) lo = g_fitw.hgt[j];
        if (i == -2 || g_fitw.hgt[j] > hi) hi = g_fitw.hgt[j];
    }
    if (hi - lo > gate_level(map)) return 0;
    n = fit_pin_side(cx, cy, dir, in, side);
    for (int k = 0; k < n; k++) if (g_fitw.cls[side[k]] != FC_FREE || (g_fitw.f[side[k]] & (FF_SNK | FF_NOWALL | FF_PIN)) || fit_by(side[k], FF_SNK) || fit_cheb(side[k]) >= FIT_R - 1) return 0;
    if (n <= 0) return 0;
    n = fit_pin_side(cx, cy, dir, -in, side);
    for (int k = 0; k < n; k++) if (g_fitw.cls[side[k]] != FC_FREE || (g_fitw.f[side[k]] & (FF_SRC | FF_PROT | FF_STREET | FF_NOWALL | FF_PIN)) || fit_by(side[k], FF_SRC)) return 0;
    return n > 0;
}
// the kept places into the window before the flow (after fit_sources(FIT_MARGIN)): the five free, the town's side
// inside for certain, the other outside; one that can no longer be is given up
internal void fit_pins(struct fit_plan *fp, ee_map *map) {
    for (int p = 0; p < fp->npin; p++) {
        int side[10], n, ux = k_gate_step[fp->pin[p].dir][0], uy = k_gate_step[fp->pin[p].dir][1];
        if (!fit_pin_ok(map, fp->pin[p].x, fp->pin[p].y, fp->pin[p].dir, fp->pin[p].in)) {
            if (g_fitw.f[fit_i(fp->pin[p].x, fp->pin[p].y)] & FF_GATE) fp->pins_done++; else fp->pins_lost++;   // its gate stands: the line runs through it for nothing now
            fp->pin[p] = fp->pin[--fp->npin]; p--;
            continue;
        }
        int run = fit_straight(fp->pin[p].x, fp->pin[p].y, fp->pin[p].dir, 1) / 2;   // A GATE IN A STRAIGHT: its open ground along it pinned too
        for (int i = -run; i <= run; i++) g_fitw.f[fit_i(fp->pin[p].x + ux * i, fp->pin[p].y + uy * i)] |= FF_PIN;
        n = fit_pin_side(fp->pin[p].x, fp->pin[p].y, fp->pin[p].dir, fp->pin[p].in, side);
        for (int k = 0; k < n; k++) g_fitw.f[side[k]] |= FF_SRC;
        n = fit_pin_side(fp->pin[p].x, fp->pin[p].y, fp->pin[p].dir, -fp->pin[p].in, side);
        for (int k = 0; k < n; k++) g_fitw.f[side[k]] |= FF_SNK;
    }
}
// a gate's five tiles centred at (cx, cy) along dir (gate_fits' dirs): pieces of the line - to lay, or its own standing
// -, on level ground, open ground on both sides of its middle. 0 it can be; else why not (1 the line, 2 level, 3 sides)
internal int fit_gate_no(ee_map *map, int cx, int cy, int dir) {
    int ux = k_gate_step[dir][0], uy = k_gate_step[dir][1], a = 0, b = 0;
    float lo = 0, hi = 0;
    for (int i = -2; i <= 2; i++) {
        int x = cx + ux * i, y = cy + uy * i;
        if (!fit_has(x, y)) return 1;
        int j = fit_i(x, y);
        if (!(g_fitw.f[j] & FF_SHUT) && !(g_fitw.cls[j] == FC_OWN && (g_fitw.f[j] & FF_CUT) && !(g_fitw.f[j] & (FF_GATE | FF_GPLAN)))) return 1;
        if (i == -2 || g_fitw.hgt[j] < lo) lo = g_fitw.hgt[j];
        if (i == -2 || g_fitw.hgt[j] > hi) hi = g_fitw.hgt[j];
    }
    if (hi - lo > gate_level(map)) return 2;
    for (int k = 0; k < 4; k++) {
        int x = cx + k_fit_dx[k], y = cy + k_fit_dy[k], side = k_fit_dx[k] * -uy + k_fit_dy[k] * ux;
        if (!side || !fit_has(x, y) || !FIT_OPEN(fit_i(x, y)) || (g_fitw.f[fit_i(x, y)] & FF_CUT)) continue;
        if (side > 0) a = 1; else b = 1;
    }
    return a && b ? 0 : 3;
}
// each gate planned is logged with the way it is for (the player 2026-12-05, of a gate in a wall along a wood: "the ai
// added a gate her ... to make a few tiles next to trees reachable nobody cares for" - it was for a mine its citizens
// worked in a clearing behind the wood, the line cutting it off: "# ring: P3 gate planned at ... for the way to ...")
enum { FD_BUILDING, FD_SITE, FD_LAND, FD_ENEMY };
internal const char *const k_fd_kind[] = { "a building", "a site its citizens work", "the land beside", "an enemy building" };
struct fit_dest { int16_t x, y; uint8_t sz, live, kind; int c0, t0; };   // a footprint its units go to; its way without the line: length, the tile it ends on
// the steps to a destination by the walk d (the tile it ends on into *at): in the window to a tile of it or beside it;
// beyond, to the window's edge and straight on from there. -1: no way
internal int fit_cost(const struct fit_dest *D, const int *d, int *at) {
    int best = -1;
    *at = -1;
    if (fit_has(D->x - 1, D->y - 1) && fit_has(D->x + D->sz, D->y + D->sz)) {
        for (int ty = D->y - 1; ty <= D->y + D->sz; ty++)
            for (int tx = D->x - 1; tx <= D->x + D->sz; tx++) {
                int j = fit_i(tx, ty);
                if (d[j] >= 0 && (best < 0 || d[j] < best)) { best = d[j]; *at = j; }
            }
        return best;
    }
    for (int k = 0; k < 4 * (FIT_W - 1); k++) {
        int s = k / (FIT_W - 1), o = k % (FIT_W - 1);
        int j = s == 0 ? o : s == 1 ? (FIT_W - 1) * FIT_W + o + 1 : s == 2 ? (o + 1) * FIT_W : o * FIT_W + FIT_W - 1;
        if (d[j] < 0) continue;
        float dx = (float)(g_fitw.x0 + j % FIT_W - D->x), dy = (float)(g_fitw.y0 + j / FIT_W - D->y);
        int c = d[j] + (int)(1.25f * sqrtf(dx * dx + dy * dy));
        if (best < 0 || c < best) { best = c; *at = j; }
    }
    return best;
}
internal void fit_dest_add(struct fit_dest *dst, int *nd, int max, int x, int y, int sz, int kind) {
    if (*nd >= max) return;
    if (!fit_has(x - 1, y - 1) || !fit_has(x + sz, y + sz)) {   // beyond the window: one for each 16 x 16 tiles
        sz = 1;
        for (int k = 0; k < *nd; k++) if (dst[k].sz == 1 && dst[k].x / 16 == x / 16 && dst[k].y / 16 == y / 16 && !fit_has(dst[k].x - 1, dst[k].y - 1)) return;
    }
    dst[*nd].x = (int16_t)x; dst[*nd].y = (int16_t)y; dst[*nd].sz = (uint8_t)sz; dst[*nd].live = 1; dst[*nd].kind = (uint8_t)kind; (*nd)++;
}
// the line's tiles to lay flagged FF_SHUT, the kept gates' five FF_GPLAN and not shut (a gate no longer on the line is dropped)
internal void fit_shut(struct fit_plan *fp) {
    for (int i = 0; i < FIT_N; i++) {
        g_fitw.f[i] &= (uint16_t)~(FF_SHUT | FF_GPLAN);
        if ((g_fitw.f[i] & FF_CUT) && g_fitw.cls[i] == FC_FREE) g_fitw.f[i] |= FF_SHUT;
    }
    for (int g = 0; g < fp->ngate; g++) {
        int ux = k_gate_step[fp->gate[g].dir][0], uy = k_gate_step[fp->gate[g].dir][1], on = 1;
        for (int i = -2; i <= 2 && on; i++) {
            int x = fp->gate[g].x + ux * i, y = fp->gate[g].y + uy * i;
            on = fit_has(x, y) && (g_fitw.f[fit_i(x, y)] & FF_CUT) && (g_fitw.cls[fit_i(x, y)] == FC_FREE || g_fitw.cls[fit_i(x, y)] == FC_OWN);
        }
        if (!on) { fp->gate[g] = fp->gate[--fp->ngate]; g--; continue; }
        for (int i = -2; i <= 2; i++) { int j = fit_i(fp->gate[g].x + ux * i, fp->gate[g].y + uy * i); g_fitw.f[j] = (uint16_t)((g_fitw.f[j] | FF_GPLAN) & ~FF_SHUT); }
    }
}
// THE GATES: the kept ones still on the line (fit_shut), then one more for the destination with the longest way
// round while there is such
// - where none can be, A GATE'S PLACE for it (`pins`: may make them); the places made (the line is planned again then)
// GATES APART: a gate (or A GATE'S PLACE) whose middle is within FIT_GATE_APART of x,y - this plan's; and on this
// line, its other towns' plans' (two rings meet: the first test games' close pairs left were such, a new town's gate
// beside its neighbour's on the stretch they share) and one standing (the window's FF_GATE: its tiles reach two from
// the middle). A gate of a line apart (a ring beside, an inner wall) is no way through this one: not counted
internal int fit_gate_near(const struct fit_plan *fp, int x, int y) {
    const int a2 = FIT_GATE_APART * FIT_GATE_APART;
    for (int g = 0; g < fp->ngate; g++) if (ivec2_dist2(iv2(fp->gate[g].x, fp->gate[g].y), iv2(x, y)) < a2) return 1;
    for (int p = 0; p < fp->npin; p++) if (ivec2_dist2(iv2(fp->pin[p].x, fp->pin[p].y), iv2(x, y)) < a2) return 1;
    for (int s = 0; fp->pl && s < RING_N; s++) {
        const struct fit_plan *o = &g_fit[pslot(player_get_index(fp->pl))][s];
        if (o == fp || !o->n || o->pl != fp->pl) continue;
        for (int g = 0; g < o->ngate; g++) {
            int lx = o->gate[g].x - g_fitw.x0, ly = o->gate[g].y - g_fitw.y0;
            if (lx >= 0 && ly >= 0 && lx < FIT_W && ly < FIT_W && (g_fitw.f[ly * FIT_W + lx] & FF_CUT) && ivec2_dist2(iv2(o->gate[g].x, o->gate[g].y), iv2(x, y)) < a2) return 1;
        }
    }
    int r = FIT_GATE_APART - 3, lx = x - g_fitw.x0, ly = y - g_fitw.y0;
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            int tx = lx + dx, ty = ly + dy;
            if (tx >= 0 && ty >= 0 && tx < FIT_W && ty < FIT_W && dx * dx + dy * dy <= r * r && (g_fitw.f[ty * FIT_W + tx] & (FF_GATE | FF_CUT)) == (FF_GATE | FF_CUT)) return 1;
        }
    return 0;
}
internal int fit_gates(ee_player *pl, struct fit_plan *fp, struct encl_scan *s, ivec2 b, ee_map *map, int pins) {
    static struct fit_dest dst[768];
    int nd = 0, made = 0, margin = 0;
    fit_shut(fp);
    for (int p = 0; p < fp->npin && fp->ngate < FIT_GATES; p++) {   // a gate's place on the line: its gate
        int have = 0, ux = k_gate_step[fp->pin[p].dir][0], uy = k_gate_step[fp->pin[p].dir][1];
        for (int g = 0; g < fp->ngate && !have; g++) have = abs(fp->gate[g].x - fp->pin[p].x) <= 4 && abs(fp->gate[g].y - fp->pin[p].y) <= 4;
        if (have || fit_gate_no(map, fp->pin[p].x, fp->pin[p].y, fp->pin[p].dir)) continue;
        fp->gate[fp->ngate].x = fp->pin[p].x; fp->gate[fp->ngate].y = fp->pin[p].y; fp->gate[fp->ngate++].dir = fp->pin[p].dir;
        for (int i = -2; i <= 2; i++) { int j = fit_i(fp->pin[p].x + ux * i, fp->pin[p].y + uy * i); g_fitw.f[j] = (uint16_t)((g_fitw.f[j] | FF_GPLAN) & ~FF_SHUT); }
    }
    // GATES APART: a gate its other towns' plans have where this line runs too (its five tiles on the cut) is this
    // plan's as well - the ways go through it, and fit_gate_near keeps a second one from beside it
    for (int t = 0; fp->pl && t < RING_N; t++) {
        const struct fit_plan *o = &g_fit[pslot(player_get_index(fp->pl))][t];
        if (o == fp || !o->n || o->pl != fp->pl) continue;
        for (int g = 0; g < o->ngate && fp->ngate < FIT_GATES; g++) {
            int ux = k_gate_step[o->gate[g].dir][0], uy = k_gate_step[o->gate[g].dir][1], on = 1, have = 0;
            for (int i = -2; i <= 2 && on; i++) {
                int lx = o->gate[g].x + ux * i - g_fitw.x0, ly = o->gate[g].y + uy * i - g_fitw.y0;
                on = lx >= 0 && ly >= 0 && lx < FIT_W && ly < FIT_W && (g_fitw.f[ly * FIT_W + lx] & FF_CUT);
            }
            for (int k = 0; k < fp->ngate && !have; k++) have = abs(fp->gate[k].x - o->gate[g].x) <= 4 && abs(fp->gate[k].y - o->gate[g].y) <= 4;
            if (!on || have) continue;
            fp->gate[fp->ngate++] = o->gate[g];
            for (int i = -2; i <= 2; i++) { int j = fit_i(o->gate[g].x + ux * i, o->gate[g].y + uy * i); g_fitw.f[j] = (uint16_t)((g_fitw.f[j] | FF_GPLAN) & ~FF_SHUT); }
        }
    }
    for (int i = 0; i < s->nb; i++) fit_dest_add(dst, &nd, 768, s->b[i].x, s->b[i].y, s->bs[i], FD_BUILDING);   // its buildings
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    for (int r = 0; rm && r < 7; r++) {   // the sites its citizens work
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned q = 0, first = deque_front(list), cnt = deque_count(list); q < cnt && q < 1024; q++) {
            ee_unit *u = deque_at(list, first + q);
            ee_goal *goal = u && unit_alive(u) ? unit_get_goal(u) : NULL;
            ee_unit *site = goal && !strcmp(rtti_name(goal), "EEUGGather@@") ? goal_get_site(goal) : NULL;
            if (!site || !unit_on_map(site) || (g_fitw.island && area_id(unit_get_tile(site), 1))) continue;   // THE ISLAND'S COAST: the fish its boats go to
            int dup = 0;
            for (int k = 0; k < nd && !dup; k++) dup = dst[k].x == unit_get_x(site) && dst[k].y == unit_get_y(site);
            if (!dup) fit_dest_add(dst, &nd, 768, unit_get_x(site), unit_get_y(site), 1, FD_SITE);
        }
    }
    unsigned home = ter_near(b.x, b.y);   // the land territories beside its own
    for (int k = 0; home < (unsigned)g_ter.n && k < g_ter.t[home].nbn; k++) {
        unsigned to = g_ter.nb[g_ter.t[home].nb0 + k].to;
        if (to < (unsigned)g_ter.n && !g_ter.t[to].water) fit_dest_add(dst, &nd, 768, g_ter.t[to].c.x, g_ter.t[to].c.y, 1, FD_LAND);
    }
    for (int k = 0, first = -1; k < 2; k++) {   // the two nearest enemy buildings it has seen, 20 tiles apart
        int best = -1;
        for (int i = 0; i < s->neb; i++)
            if ((best < 0 || ivec2_dist2(s->eb[i], b) < ivec2_dist2(s->eb[best], b)) && (first < 0 || ivec2_dist2(s->eb[i], s->eb[first]) > 400)) best = i;
        if (best < 0) break;
        fit_dest_add(dst, &nd, 768, s->eb[best].x, s->eb[best].y, 1, FD_ENEMY);
        first = best;
    }
    fit_walk(g_fitw.start, 0, g_fitw.d0);
    for (int k = 0; k < nd; k++) { dst[k].c0 = fit_cost(&dst[k], g_fitw.d0, &dst[k].t0); if (dst[k].c0 < 0) dst[k].live = 0; }
    fp->nogate = 0;
    for (int last = -1;;) {
        int worst = -1, most = 0, at;
        fit_walk(g_fitw.start, FF_SHUT, g_fitw.d1);
        for (int k = 0; k < nd; k++) {
            if (!dst[k].live) continue;
            int c1 = fit_cost(&dst[k], g_fitw.d1, &at), more = c1 < 0 ? 100000 : c1 - dst[k].c0;
            if (more > FIT_DETOUR + dst[k].c0 / 4 && more > most) { most = more; worst = k; }
        }
        if (worst < 0) break;
        if (worst == last) { dst[worst].live = 0; fp->nogate++; continue; }   // its gate did not shorten its way: no second one beside it
        last = worst;
        int X = -1, bc = -1, bdir = 0, bd = FIT_GATE_REACH * FIT_GATE_REACH + 1, bs = 0, why_d = 0x7FFFFFFF, why = 1, beside = 0;
        for (int j = dst[worst].t0; j >= 0 && g_fitw.d0[j] > 0; ) {   // its way without the line, back to the base point: where it crosses the line
            if (g_fitw.f[j] & FF_SHUT) X = j;
            int nx = -1;
            for (int k = 0; k < 4 && nx < 0; k++) {
                int tx = j % FIT_W + k_fit_dx[k], ty = j / FIT_W + k_fit_dy[k];
                if (tx >= 0 && ty >= 0 && tx < FIT_W && ty < FIT_W && g_fitw.d0[ty * FIT_W + tx] == g_fitw.d0[j] - 1) nx = ty * FIT_W + tx;
            }
            j = nx;
        }
        for (int i = 0; X >= 0 && fp->ngate < FIT_GATES && i < FIT_N; i++) {
            if (!(g_fitw.f[i] & FF_CUT) || (g_fitw.cls[i] != FC_FREE && g_fitw.cls[i] != FC_OWN)) continue;
            int dx = i % FIT_W - X % FIT_W, dy = i / FIT_W - X / FIT_W, d2 = dx * dx + dy * dy;
            if (d2 > FIT_GATE_REACH * FIT_GATE_REACH) continue;
            if (fit_gate_near(fp, g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W)) { beside = 1; continue; }   // GATES APART
            for (int dir = 1; dir <= 4; dir++) {
                int no = fit_gate_no(map, g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W, dir), st = no ? 0 : fit_straight(g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W, dir, 0);
                if (!no && (st > bs || (st == bs && d2 < bd))) { bd = d2; bs = st; bc = i; bdir = dir; }   // A GATE IN A STRAIGHT
                if (!no) continue;
                if (d2 < why_d || (d2 == why_d && no > why)) { why_d = d2; why = no; }   // the nearest run that was none: by what it came nearest to being one
            }
        }
        if (bc < 0 && beside && most < 100000) { dst[worst].live = 0; fp->beside++; continue; }   // GATES APART: through the gate beside the crossing
        if (bc < 0) {   // no gate can be there: A GATE'S PLACE near the crossing, else its way round stays
            int pc = -1, pdir = 0, pin = 0, pd = FIT_PIN_REACH * FIT_PIN_REACH + 1, ps = 0;
            dst[worst].live = 0;
            if (pins && X >= 0 && fp->ngate + made < FIT_GATES && fp->npin < FIT_GATES) {
                if (!margin) { fit_sources(g_fit_margin); margin = 1; }   // the walk d1 is its scratch: walked again at the loop's top
                for (int i = 0; i < FIT_N; i++) {
                    int dx = i % FIT_W - X % FIT_W, dy = i / FIT_W - X / FIT_W, d2 = dx * dx + dy * dy, taken = 0;
                    if (d2 > FIT_PIN_REACH * FIT_PIN_REACH || g_fitw.d0[i] < 0) continue;
                    for (int p = 0; p < fp->npin && !taken; p++) taken = abs(fp->pin[p].x - g_fitw.x0 - i % FIT_W) < 8 && abs(fp->pin[p].y - g_fitw.y0 - i / FIT_W) < 8;
                    taken |= fit_gate_near(fp, g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W);   // GATES APART
                    if (taken) continue;
                    for (int dir = 1; dir <= 4; dir++) {
                        int sa[10], sb[10], na = fit_pin_side(g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W, dir, 1, sa), nb = fit_pin_side(g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W, dir, -1, sb), da = 0, db = 0;
                        if (na <= 0 || nb <= 0) continue;
                        for (int k = 0; k < na; k++) { if (g_fitw.d0[sa[k]] < 0) da = -1000000; da += g_fitw.d0[sa[k]]; }
                        for (int k = 0; k < nb; k++) { if (g_fitw.d0[sb[k]] < 0) db = -1000000; db += g_fitw.d0[sb[k]]; }
                        if (da < 0 || db < 0 || da == db) continue;   // both sides walked to: the nearer the base point is the town's
                        int st = fit_straight(g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W, dir, 1);
                        if ((st > ps || (st == ps && d2 < pd)) && fit_pin_ok(map, g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W, dir, da < db ? 1 : -1)) { pd = d2; ps = st; pc = i; pdir = dir; pin = da < db ? 1 : -1; }   // A GATE IN A STRAIGHT
                    }
                }
            }
            if (pc >= 0) {
                fp->pin[fp->npin].x = (int16_t)(g_fitw.x0 + pc % FIT_W); fp->pin[fp->npin].y = (int16_t)(g_fitw.y0 + pc / FIT_W); fp->pin[fp->npin].dir = (uint8_t)pdir; fp->pin[fp->npin++].in = (int8_t)pin;
                for (int i = -ps / 2; i <= ps / 2; i++) g_fitw.f[pc + (k_gate_step[pdir][1] * FIT_W + k_gate_step[pdir][0]) * i] |= FF_PIN;
                fp->pins++; made++;
                continue;
            }
            fp->nogate++;
            if (X >= 0 && fp->ngate < FIT_GATES) { if (why == 3) fp->ng_sides++; else if (why == 2) fp->ng_level++; else fp->ng_line++; }
            continue;
        }
        fp->gate[fp->ngate].x = (int16_t)(g_fitw.x0 + bc % FIT_W); fp->gate[fp->ngate].y = (int16_t)(g_fitw.y0 + bc / FIT_W); fp->gate[fp->ngate++].dir = (uint8_t)bdir;
        if (g_log) fprintf(g_log, "# ring: P%u gate planned at %d,%d for the way to %s at %d,%d (%d steps without the line, %d with it)\n", player_get_index(pl), g_fitw.x0 + bc % FIT_W, g_fitw.y0 + bc / FIT_W,
                           k_fd_kind[dst[worst].kind], dst[worst].x, dst[worst].y, dst[worst].c0, most >= 100000 ? -1 : dst[worst].c0 + most);
        for (int i = -2; i <= 2; i++) { int j = bc + (k_gate_step[bdir][1] * FIT_W + k_gate_step[bdir][0]) * i; g_fitw.f[j] = (uint16_t)((g_fitw.f[j] | FF_GPLAN) & ~FF_SHUT); }
    }
    return made;
}
// the window round b with the town in it: what stands, the town's tiles and ways (the kept plan's line shut for
// them), what is outside. 0: no open ground by the base point
// THE ISLAND'S COAST: the window's tiles by kind (its land is the continent s->hc's), the docks' pockets, the land
// inside for certain - none in an island's plan
internal int fit_on_island(int x, int y) { return fit_has(x, y) && (g_fitw.isl[fit_i(x, y)] & (15 | FI_POCKET)) == FI_LAND; }
internal void fit_coast(const struct encl_scan *s, int n) {
    memset(g_fitw.isl, 0, FIT_N);
    if (!g_fitw.island) return;
    for (int i = 0; i < FIT_N; i++) {
        int x = i % FIT_W, y = i / FIT_W, mx = g_fitw.x0 + x, my = g_fitw.y0 + y, by = 0;
        if (mx < 0 || my < 0 || mx >= n || my >= n) continue;
        ivec2 q = iv2(mx, my);
        if (g_fitw.cls[i] != FC_NONE) { g_fitw.isl[i] = (uint8_t)(area_id(q, 1) ? FI_SHALLOW : area_id(q, 2) == s->hc ? FI_LAND : FI_NONE); continue; }
        if (!area_id(q, 1) || sea_inland_at(q)) continue;   // defence.c INLAND WATER: a river's banks no coast
        for (int k = 0; k < 4 && !by; k++) {
            int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k];
            by = nx >= 0 && ny >= 0 && nx < FIT_W && ny < FIT_W && g_fitw.cls[ny * FIT_W + nx] != FC_NONE;
        }
        if (by) g_fitw.isl[i] = FI_SEA;
    }
    int pk[8], npk = 0;   // the pockets' docks: the nearest the base point first, FIT_POCKET_APART from each other
    for (int pass = 0; pass < 8; pass++) {
        int best = -1, bd = 0;
        ivec2 dw;
        for (int k = 0; k < s->nb; k++) {
            if ((s->bt[k] != UT(B_DOCK) && s->bt[k] != UT(B_NAVY_YARD)) || !fit_has(s->b[k].x, s->b[k].y) || (ocean_near(s->b[k], 4, &dw) && sea_inland_at(dw))) continue;   // INLAND WATER: none by a river
            int d = ivec2_dist2(s->b[k], iv2(g_fitw.x0 + FIT_H, g_fitw.y0 + FIT_H)), apart = 1;
            for (int j = 0; j < npk && apart; j++) apart = abs(s->b[pk[j]].x - s->b[k].x) >= FIT_POCKET_APART || abs(s->b[pk[j]].y - s->b[k].y) >= FIT_POCKET_APART;
            if (apart && (best < 0 || d < bd)) { best = k; bd = d; }
        }
        if (best < 0) break;
        pk[npk++] = best;
    }
    for (int p = 0; p < npk; p++) {   // the pockets: outside within ENCL_POCKET - 1 of the dock, no source within ENCL_POCKET
        int k = pk[p], x0 = s->b[k].x, y0 = s->b[k].y, x1 = x0 + s->bs[k] - 1, y1 = y0 + s->bs[k] - 1;
        for (int y = y0 - ENCL_POCKET; y <= y1 + ENCL_POCKET; y++)
            for (int x = x0 - ENCL_POCKET; x <= x1 + ENCL_POCKET; x++) {
                if (!fit_has(x, y)) continue;
                int dx = x < x0 ? x0 - x : x > x1 ? x - x1 : 0, dy = y < y0 ? y0 - y : y > y1 ? y - y1 : 0;
                g_fitw.isl[fit_i(x, y)] |= (uint8_t)(FI_POCKET | ((dx > dy ? dx : dy) < ENCL_POCKET ? FI_PSINK : 0));
            }
    }
    for (int i = 0; i < FIT_N; i++) {   // the land but its last tile before the deep water
        int x = i % FIT_W, y = i / FIT_W, edge = 0;
        if (g_fitw.cls[i] == FC_NONE) continue;
        for (int k = 0; k < 4 && !edge; k++) {
            int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k];
            edge = nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || (g_fitw.isl[ny * FIT_W + nx] & 15) == FI_SEA;
        }
        if (edge) g_fitw.isl[i] |= FI_SHORE;
        else if (g_fitw.isl[i] == FI_LAND) g_fitw.f[i] |= FF_PROT;
    }
}
internal int fit_window(ee_player *pl, struct fit_plan *fp, struct encl *e, struct encl_scan *s, ivec2 b, ee_map *map, int n, uint32_t now, int *pheld, int *pmines, int *pally, int *pbord) {
    // THE MIXED BORDER (the player 2026-12-25, of two neighbours at peace whose towns had grown into each other, each ring
    // halfway to the other's buildings and so a tile or two round every house, a maze of walls side by side: "mixed areas
    // like that are usualy borders, maybe the ai should count the as unsafe and border other tow towards them, but dont
    // try to "protect" the border area itself"): a building of its own with another player's within RING_LINK - one the
    // ring keeps halfway to (s->eb: an enemy's seen, an ally's not trusted, a neighbour's at peace), not a tower: a
    // settlement's - is the border's, not the town's. Not inside for certain, nor the mines by it alone, nor the ways to it;
    // the halfway then runs between the rest of the town and the other's, and the border's buildings lie outside it or
    // inside as the cut falls (a gate towards them, as to any building of its beyond the line). The base point at the
    // border: moved to the town's building nearest it that isn't; a town that is all border gets no plan.
    static uint8_t *bord;
    static ivec2 *fb;
    static uint8_t *fsz;
    int nfb = 0, nbord = 0;
    for (int k = 0; k < s->neb; k++)   // the others' settlements by the window
        if (s->esz[k] && abs(s->eb[k].x - b.x) <= FIT_H + RING_LINK + 16 && abs(s->eb[k].y - b.y) <= FIT_H + RING_LINK + 16 && list_room(fsz, nfb + 1)) {
            fsz[nfb] = s->esz[k];
            list_add(fb, nfb, s->eb[k]);
        }
    if (s->nb && !list_room(bord, s->nb)) return 0;
    for (int i = 0; i < s->nb; i++) {
        bord[i] = 0;
        if (abs(s->b[i].x - b.x) > FIT_H || abs(s->b[i].y - b.y) > FIT_H) continue;
        for (int k = 0; k < nfb && !bord[i]; k++) bord[i] = tn_gap(s->b[i], s->bs[i], fb[k], fsz[k]) <= RING_LINK;
        nbord += bord[i];
    }
    if (nbord) {
        int at = -1, ad = 0, core = -1, cd = 0;
        for (int i = 0; i < s->nb; i++) {
            if (!e->island && g_tn_cl[i] != e->cl) continue;
            int d = tn_gap(s->b[i], s->bs[i], b, 1);
            if (at < 0 || d < ad) { at = i; ad = d; }
            if (!bord[i] && !s->btower[i] && abs(s->b[i].x - b.x) <= RING_SPAN && abs(s->b[i].y - b.y) <= RING_SPAN && (core < 0 || d < cd)) { core = i; cd = d; }
        }
        if (core < 0) { *pbord = nbord; return 0; }
        if (at >= 0 && bord[at]) b = iv2(s->b[core].x + s->bs[core] / 2, s->b[core].y + s->bs[core] / 2);
    }
    *pbord = nbord;
    fit_grid(pl, e, b, map, n, now);
    if (g_fitw.start < 0) return 0;
    for (int j = 0; j < fp->n; j++)   // the kept plan's line shut, but for its gates: the town's ways inside it (fit_protect)
        if (fit_has(fp->x[j], fp->y[j])) g_fitw.f[fit_i(fp->x[j], fp->y[j])] |= FF_CUT;
    fit_shut(fp);
    fit_walk(g_fitw.start, FF_SHUT, g_fitw.d0);
    fit_walk(g_fitw.start, 0, g_fitw.d1);
    static uint8_t in[2048];
    int held = 0, mines = 0;
    g_fitw.island = e->island;
    fit_coast(s, n);   // THE ISLAND'S COAST
    for (int i = 0; i < s->nb; i++)   // the town: its town of the scan (TOWNS BY WORTH), within RING_SPAN of its anchor - an island's: its buildings on it but the docks
        in[i] = g_fitw.island ? fit_on_island(s->b[i].x, s->b[i].y) : g_tn_cl[i] == e->cl && abs(s->b[i].x - b.x) <= RING_SPAN && abs(s->b[i].y - b.y) <= RING_SPAN;   // ONE RING AN AREA: the whole joined town
    g_fitw.f[g_fitw.start] |= FF_STREET;
    // THE MIXED BORDER's buildings: not wrapped in below (MINES AND BUILDINGS), and in the line's way as the other's are,
    // a piece's price - priced never, as the town's are, they stood in the outside beside a way of the town and no cut
    // was left (the player's main town of 450 buildings: 3 plans of 3 without one). What is left of the town worth less
    // than a ring (RING_WORTH: the player's town of 94 buildings, 4 of them not at the border): no plan.
    static uint8_t bm[FIT_N];
    int core = 0;
    memset(bm, 0, sizeof bm);
    for (int i = 0; i < s->nb; i++) if (in[i] && !bord[i]) core += s->bw[i];
    if (nbord && core < RING_WORTH) return 0;
    for (int i = 0; i < s->nb; i++) {
        if (bord[i]) {
            for (int y = s->b[i].y; y < s->b[i].y + s->bs[i]; y++)
                for (int x = s->b[i].x; x < s->b[i].x + s->bs[i]; x++) {
                    if (!fit_has(x, y)) continue;
                    int j = fit_i(x, y);
                    bm[j] = 1;
                    if (g_fitw.f[j] & FF_BLD) g_fitw.f[j] = (uint16_t)((g_fitw.f[j] & ~FF_BLD) | FF_OTHER);
                }
        } else if (in[i]) { fit_protect(s->b[i].x, s->b[i].y, s->bs[i], 0); held++; }
    }
    {   // A TRUSTED ALLY'S TOWN BESIDE IT (the player 2026-12-23, of two allies' towns 7 tiles apart, each ring fitted round its
        // own and running between the other's buildings, a maze of walls: "wtf is that?"): its buildings joined to the town by
        // gaps of RING_LINK at most - an ally's building joined joins the next - are the town's here, inside for certain.
        // Both allies then plan one ring round both towns, each on the other's pieces (SHARED BORDERS: its walls as its own).
        // An ally not trusted yet is an enemy here: each ring halfway (defence.c encl_scan_unit, diplo.c TRUST).
        static uint8_t *aj;
        static int *aq;
        int t = 0, h = 0, na = 0;
        if (s->nab && list_room(aj, s->nab) && list_room(aq, s->nab)) {
            for (int k = 0; k < s->nab; k++) {
                ivec2 a = s->ab[k];
                aj[k] = !fit_has(a.x, a.y) || abs(a.x - b.x) > RING_SPAN || abs(a.y - b.y) > RING_SPAN || (g_fitw.island && !fit_on_island(a.x, a.y));   // 1: never
                for (int i = 0; i < s->nb && !aj[k]; i++)
                    if (in[i] && !bord[i] && !s->btower[i] && tn_gap(s->b[i], s->bs[i], a, s->asz[k]) <= RING_LINK) { aj[k] = 2; aq[t++] = k; }
            }
            while (h < t) {
                int c = aq[h++];
                for (int k = 0; k < s->nab; k++)
                    if (!aj[k] && tn_gap(s->ab[c], s->asz[c], s->ab[k], s->asz[k]) <= RING_LINK) { aj[k] = 2; aq[t++] = k; }
            }
            for (int k = 0; k < t; k++) { fit_protect(s->ab[aq[k]].x, s->ab[aq[k]].y, s->asz[aq[k]], 0); na++; }
        }
        *pally = na;
    }
    void *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    for (int r = 4; rm && r < 7; r++) {   // the mines its citizens work near the town
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned q = 0, first = deque_front(list), cnt = deque_count(list); q < cnt && q < 1024; q++) {
            ee_unit *u = deque_at(list, first + q);
            ee_goal *goal = u && unit_alive(u) ? unit_get_goal(u) : NULL;
            ee_unit *site = goal && !strcmp(rtti_name(goal), "EEUGGather@@") ? goal_get_site(goal) : NULL;
            if (!site) continue;
            ee_unit_type *td = unit_get_type_data(site);
            int sz = td ? unit_type_get_size(td) : 1, x0 = unit_get_x(site), y0 = unit_get_y(site), by_town = 0;
            if (sz < 1 || sz > 16) sz = 1;
            for (int i = 0; i < s->nb && !by_town; i++) by_town = in[i] && !bord[i] && abs(s->b[i].x - x0) <= RING_MINE && abs(s->b[i].y - y0) <= RING_MINE;
            if (!by_town || !fit_has(x0, y0) || (g_fitw.f[fit_i(x0, y0)] & FF_PROT) || (g_fitw.island && !fit_on_island(x0, y0))) continue;
            fit_protect(x0, y0, sz, 1); mines++;
        }
    }
    fit_spread(FF_PROT, NULL, 0, g_fitw.dt);
    int wrap = 0;
    for (int i = 0; i < FIT_N; i++)   // MINES AND BUILDINGS: the mines and its other buildings within RING_MINE of the town inside
        if ((g_fitw.f[i] & (FF_MINE | FF_BLD)) && !(g_fitw.f[i] & FF_PROT) && !bm[i] && g_fitw.dt[i] <= RING_MINE && (!g_fitw.island || fit_on_island(g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W))) {
            fit_protect(g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W, 1, (g_fitw.f[i] & FF_MINE) != 0);
            wrap++;
        }
    for (int i = 0; g_fitw.island && i < FIT_N; i++)   // a way through a dock's pocket or along the shore, a building's tile there: not inside for certain
        if (g_fitw.isl[i] & (FI_POCKET | FI_SHORE)) { g_fitw.f[i] &= (uint16_t)~(FF_PROT | FF_STREET | FF_MSRC); wrap = 1; }
    if (wrap) fit_spread(FF_PROT, NULL, 0, g_fitw.dt);
    fit_spread(FF_MSRC, NULL, 0, g_fitw.dm);
    {   // the enemy's buildings: each line keeps halfway to them
        static ivec2 *away;
        unsigned pi = pslot(player_get_index(pl));
        int nf = 0;
        for (int i = 0; i < s->neb; i++) list_add(away, nf, s->eb[i]);
        fit_spread(0, away, nf, g_fitw.de);
        // SHARED BORDERS (the player 2026-12-02, of two of its towns' rings each drawn by the halfway between them, two
        // walls side by side: "do the shared border next"): its other ringed towns' ground is outside only behind their
        // line - the ground nearer them than this town, reached from their buildings without crossing their line (laid,
        // going up or planned) or a wall; that line a piece's price of 1. The ground between the halfway and their line
        // is this ring's to take, so the cheapest cut runs along their line. A town without a line yet: all the ground
        // nearer it outside, the halfway as before. (Their line merely cheap, the halfway gone: the rings overlapped and
        // their lines crossed, 2026-12-01.)
        static int16_t oq[FIT_N];
        memset(g_fitw.oin, 0, FIT_N);
        int no = 0, h = 0;
        for (int i = 0; i < s->nb; i++) {
            if (g_tn_cl[i] < 0 || g_tn_cl[i] == e->cl) continue;
            int other = 0;
            for (int r = 0; r < RING_N && !other; r++) other = r != e->slot && g_encs[pi][r].worth && g_encs[pi][r].cl == g_tn_cl[i];
            if (other) list_add(away, no, s->b[i]);
        }
        if (no) {
            fit_spread(0, away, no, g_fitw.dn);
            for (int r = 0; r < RING_N; r++) {
                const struct fit_plan *o = &g_fit[pi][r];
                if (r == e->slot || !g_encs[pi][r].pays || !g_encs[pi][r].worth || o->pl != pl) continue;
                for (int k = 0; k < o->n; k++) if (fit_has(o->x[k], o->y[k])) g_fitw.oin[fit_i(o->x[k], o->y[k])] = 2;
            }
            int t = 0;
            for (int k = 0; k < no; k++)
                if (fit_has(away[k].x, away[k].y) && !g_fitw.oin[fit_i(away[k].x, away[k].y)]) { g_fitw.oin[fit_i(away[k].x, away[k].y)] = 1; oq[t++] = (int16_t)fit_i(away[k].x, away[k].y); }
            while (h < t) {
                int i = oq[h++], x = i % FIT_W, y = i / FIT_W;
                for (int k = 0; k < 4; k++) {
                    int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k], j = ny * FIT_W + nx;
                    if (nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || g_fitw.oin[j] || g_fitw.cls[j] == FC_NONE || g_fitw.cls[j] == FC_OWN || g_fitw.dn[j] >= g_fitw.dt[j]) continue;
                    g_fitw.oin[j] = 1; oq[t++] = (int16_t)j;
                }
            }
        }
    }
    for (int r = 0; r < RING_N; r++) {   // THE FIRST BEGUN OWNS ITS GROUND
        const unsigned pi = pslot(player_get_index(pl));
        const struct fit_plan *o = &g_fit[pi][r];
        if (!fit_before(pi, e, r)) continue;
        for (int i = 0; i < FIT_N; i++) if (fit_holds(o, g_fitw.x0 + i % FIT_W, g_fitw.y0 + i / FIT_W)) g_fitw.oin[i] = 1;
        for (int k = 0; k < o->n; k++) if (fit_has(o->x[k], o->y[k]) && g_fitw.oin[fit_i(o->x[k], o->y[k])] != 1) g_fitw.oin[fit_i(o->x[k], o->y[k])] = 2;
    }
    for (int i = 0; i < FIT_N; i++)   // outside: far from the town, nearer an enemy building than it, by the window's edge
        if (g_fitw.cls[i] != FC_NONE && (g_fitw.dt[i] > FIT_FAR || g_fitw.de[i] < g_fitw.dt[i] || g_fitw.oin[i] == 1 || fit_cheb(i) > FIT_R)) g_fitw.f[i] |= FF_SNK;
    for (int i = 0; g_fitw.island && i < FIT_N; i++)   // THE ISLAND'S COAST: the deep water's edge, a dock's pocket
        if ((g_fitw.isl[i] & 15) == FI_SEA || ((g_fitw.isl[i] & FI_PSINK) && g_fitw.cls[i] != FC_NONE)) g_fitw.f[i] |= FF_SNK;
    {   // COMMITTED: in an enemy tower's reach outside too - no builder goes there (encl_lay
        // skips it: an AI's line under a neighbour's tower waited 510-690 looks a game for its last pieces, then gave up)
        unsigned pi = pslot(player_get_index(pl));
        threat_refresh(pl, now);
        for (int i = 0; g_threat[pi].n && i < FIT_N; i++)
            if (g_fitw.cls[i] != FC_NONE && !(g_fitw.f[i] & FF_SNK) && tower_covers(pi, (float)(g_fitw.x0 + i % FIT_W), (float)(g_fitw.y0 + i / FIT_W))) g_fitw.f[i] |= FF_SNK;
    }
    fit_dead_ends(now);
    fit_cliffs();
    *pheld = held; *pmines = mines;
    return 1;
}
// SHUT OFF (the measure of a ring; the eight sides were counted the same way): does a walk over open ground - not
// through a wall, a gate, a tree or a building as they stand now - lead from the town (FF_SRC) to the outside? Counted
// a look once its walls have begun (e->ready)
internal void fit_shut_off(struct fit_plan *fp, struct encl *e) {
    int h = 0, t = 0, out = 0;
    if (!e->ready) return;
    for (int i = 0; i < FIT_N; i++) { g_fitw.d1[i] = 0; if ((g_fitw.f[i] & FF_SRC) && g_fitw.cls[i] == FC_FREE) { g_fitw.d1[i] = 1; g_fitw.q[t++] = i; } }
    while (h < t && !out) {
        int i = g_fitw.q[h++], x = i % FIT_W, y = i / FIT_W;
        out = (g_fitw.f[i] & FF_SNK) || (g_fitw.isl[i] & FI_SHORE);
        for (int k = 0; k < 4; k++) {
            int nx = x + k_fit_dx[k], ny = y + k_fit_dy[k], j = ny * FIT_W + nx;
            if (nx < 0 || ny < 0 || nx >= FIT_W || ny >= FIT_W || g_fitw.d1[j] || g_fitw.cls[j] != FC_FREE) continue;
            g_fitw.d1[j] = 1; g_fitw.q[t++] = j;
        }
    }
    fp->looks++; fp->shut += !out && t;
}
// COMMITTED: the line's n tiles in k put in order along it (encl_plan keeps that order): from an end - a tile with one
// neighbour of the line (eight ways), where water, a cliff or a wood closes it - the one nearest the base point, else
// the tile nearest it; then each time the nearest tile not taken yet
internal void fit_order(struct encl_key *k, int n, ivec2 b) {
    int start = -1, sd = 0;
    for (int i = 0; i < n; i++) {
        int nb = 0;
        for (int j = 0; j < n && nb < 2; j++) nb += j != i && abs(k[j].x - k[i].x) <= 1 && abs(k[j].y - k[i].y) <= 1;
        int d = ivec2_dist2(iv2(k[i].x, k[i].y), b) + (nb == 1 ? 0 : 1 << 24);
        if (start < 0 || d < sd) { start = i; sd = d; }
    }
    for (int i = 0; i < n; i++) {
        int best = i, bd = 0x7FFFFFFF;
        if (!i) best = start;
        else
            for (int j = i; j < n; j++) {
                int d = ivec2_dist2(iv2(k[j].x, k[j].y), iv2(k[i - 1].x, k[i - 1].y));
                if (d < bd) { bd = d; best = j; }
            }
        struct encl_key t = k[i]; k[i] = k[best]; k[best] = t;
    }
}
// encl_plan's (base_ring): the ring's tiles to lay into k, its gates, the box of tiles kept free
internal void fit_plan(ee_player *pl, unsigned idx, struct encl *e, struct encl_scan *s, ivec2 b, int n, struct encl_key *k, int *pnk, uint32_t now) {
    struct fit_plan *fp = &g_fit[idx][e->slot];
    ee_map *map = game_map();
    LARGE_INTEGER hz, t0, t1;
    int held = 0, mines = 0, ally = 0, bord = 0;
    os_perf_freq(&hz); os_perf_count(&t0);
    if (fp->pl != pl) { memset(fp, 0, sizeof *fp); fp->pl = pl; }
    if (!map || b.x < 0 || b.y < 0 || b.x >= n || b.y >= n || !fit_window(pl, fp, e, s, b, map, n, now, &held, &mines, &ally, &bord)) return;
    int why = !fp->plans ? 1 : fit_valid(fp);
    // ROOM TO GROW: a town past its line planned for again once it grew (by a twentieth of its worth) - a town of 104
    // buildings that no plan could hold was planned anew every look, 15-25 plans in the last 20 minutes
    if (why == 2 && fp->plans && e->worth < fp->plan_worth + fp->plan_worth / 20 + 2 && !g_fitw.island) why = 0;
    if (why == 2 && fp->n && (fp->run_t || fp->wait_t)) fp->outgrown++;   // ROOM TO GROW: a line chosen to be laid (not one only planned - an empty plan "outgrown" each look grew 5 a look)
    int room = e->worth / FIT_ROOM_PER + FIT_GROW * fp->outgrown, base = g_fitw.island ? 0 : FIT_MARGIN + (room < FIT_ROOM_MAX ? room : FIT_ROOM_MAX);   // THE ISLAND'S COAST: no margin
    // COMMITTED: being laid - to its end first, while runs get ordered; chosen and waiting for its stone - its space kept.
    // Not an island's line with its outside inside (THE ISLAND'S COAST: a dock built since, its pocket - a Small Islands
    // AI's three docks of minute 20-40 stood walled in by the line planned at minute 15)
    if (why && fp->open && (fp->run_t || fp->wait_t) && !(g_fitw.island && why == 2)) {
        if (now - (fp->run_t ? fp->run_t : fp->wait_t) < FIT_STALL) { fp->held++; why = 0; }
        else fp->stalled++;
    }
    for (int r = 0; r < RING_N && !why && fp->n && !fp->run_t; r++)   // THE FIRST BEGUN OWNS ITS GROUND
        if (fit_before(pslot(idx), e, r) && g_fit[pslot(idx)][r].begun_t > fp->plan_t && abs(g_fit[pslot(idx)][r].hx - g_fitw.x0) < FIT_W && abs(g_fit[pslot(idx)][r].hy - g_fitw.y0) < FIT_W) why = 6;
    if (why && fp->run_t && !fp->open) fp->closed++;
    int chosen = !why && (fp->run_t || fp->wait_t), planned = 0;   // kept being laid or waited for (else planned anew below)
    if (why || fp->margin < base) fp->margin = base;
    for (int grow = 0; grow <= FIT_GROWS; grow++) {   // ITS GATES FROM THE START: larger while a way has no gate
        g_fit_margin = fp->margin;
        for (int round = 0; round < 3; round++) {   // planned again for A GATE'S PLACE, twice at most a look
            if (why) {
                for (int i = 0; i < FIT_N; i++) g_fitw.f[i] &= (uint16_t)~FF_PIN;
                fit_sources(g_fit_margin);
                fit_pins(fp, map);
                int flow = fit_flow();
                fp->n = 0; fp->cost = flow; fp->why = (uint8_t)why; fp->run_t = fp->wait_t = 0;
                if (!planned++) fp->plans++;
                fp->plan_worth = e->worth;
                if (flow < 0) { fp->fails++; for (int i = 0; i < FIT_N; i++) g_fitw.f[i] &= (uint16_t)~FF_CUT; }
                else { fit_straighten(fp); fp->cost += fp->st_price; }   // STRAIGHT LINES
                for (int i = 0; i < FIT_N && fp->n < ENCL_RING; i++)
                    if (g_fitw.f[i] & FF_CUT) { fp->x[fp->n] = (int16_t)(g_fitw.x0 + i % FIT_W); fp->y[fp->n++] = (int16_t)(g_fitw.y0 + i / FIT_W); }
                if (fit_inside() && flow >= 0) { fp->fails++; fp->n = 0; for (int i = 0; i < FIT_N; i++) g_fitw.f[i] &= (uint16_t)~FF_CUT; }   // never: a cut that leaks is no plan
                fit_hold(fp, now);
            }
            if (!fit_gates(pl, fp, s, b, map, round < 2 && !fp->run_t && !fp->wait_t)) break;   // COMMITTED: no new gate's place re-plans a line being laid or waited for
            if (!why) why = 4;
        }
        // a line kept as it was is not grown again (planned 0): it grew each look while it stayed ungated, 150 steps out
        if (!fp->nogate || chosen || !planned || fp->cost < 0 || !fp->n || fp->margin >= base + FIT_GROWS * FIT_GROW || g_fitw.island) break;   // an island's: its shore is where it is
        fp->margin += FIT_GROW; why = 5;   // ITS GATES FROM THE START: further out
    }
    fp->ungated = chosen ? 0 : fp->nogate;
    fp->nmine = 0;   // ONE PLAN: the mines it holds in (protected - inside for certain)
    for (int i = 0; i < FIT_N && fp->nmine < 32; i++) {
        if ((g_fitw.f[i] & (FF_MSRC | FF_STREET)) != FF_MSRC) continue;   // its tiles fit_protect'ed, not its way (FF_MINE: the rock as the tiles hold it - 2 of 8 such mines)
        int x = g_fitw.x0 + i % FIT_W, y = g_fitw.y0 + i / FIT_W, dup = 0;
        for (int j = 0; j < fp->nmine && !dup; j++) dup = abs(fp->mx[j] - x) <= 3 && abs(fp->my[j] - y) <= 3;
        if (!dup) { fp->mx[fp->nmine] = (int16_t)x; fp->my[fp->nmine++] = (int16_t)y; }
    }
    int nk = *pnk, owned = 0;
    fp->open = fp->trees = fp->objs = fp->stand = 0;
    e->box_x = g_fitw.x0 - 1; e->box_y = g_fitw.y0 - 1;
    memset(e->box, 0, sizeof e->box);
    for (int j = 0; j < fp->n; j++) {
        int x = fp->x[j], y = fp->y[j];
        if (!fit_has(x, y)) continue;
        int i = fit_i(x, y), c = g_fitw.cls[i];
        if (c != FC_OWN && fit_owned(pslot(idx), e, x, y)) { owned++; continue; }   // THE FIRST BEGUN OWNS ITS GROUND: not laid
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int bx = x + dx - e->box_x, by = y + dy - e->box_y;
                if (bx >= 0 && by >= 0 && bx < RING_BOX && by < RING_BOX) e->box[(by * RING_BOX + bx) >> 3] |= (uint8_t)(1 << (bx & 7));
            }
        if (c == FC_TREE) fp->trees++; else if (c == FC_OBJ) fp->objs++; else if (c == FC_OWN) fp->stand++; else fp->open++;
        if ((c == FC_FREE || c == FC_OWN) && nk < ENCL_RING) { k[nk].x = (int16_t)x; k[nk++].y = (int16_t)y; }   // to lay, or laid: a tree's tile once it is cut
    }
    fit_order(k + *pnk, nk - *pnk, b);
    *pnk = nk;
    fit_shut_off(fp, e);
    for (int g = 0; g < fp->ngate && e->ngate < 16; g++) {
        if (ring_own_gate(pl, fp->gate[g].x, fp->gate[g].y)) continue;   // it stands
        e->gate[e->ngate].x = fp->gate[g].x; e->gate[e->ngate].y = fp->gate[g].y; e->gate[e->ngate].dir = fp->gate[g].dir; e->gate[e->ngate++].tries = 0;
    }
    os_perf_count(&t1);
    fp->us = (uint32_t)((t1.QuadPart - t0.QuadPart) * 1000000 / hz.QuadPart);
    if (fp->us > fp->us_max) fp->us_max = fp->us;
    if (g_log && (why || !fp->log_t || now - fp->log_t >= 300000)) {
        if (owned) fprintf(g_log, "# ring: P%u town %d: %d tiles of its line inside a ring begun before it, not laid\n", idx, e->slot, owned);
        static const char *const whys[7] = { "kept", "its first", "the town walks out past the last", "the town pressed on the last", "a gate's place", "a way without a gate: larger", "a ring beside it begun" };
        int pin_gates = 0;
        for (int p = 0; p < fp->npin; p++) for (int g = 0; g < fp->ngate; g++) pin_gates += fp->gate[g].x == fp->pin[p].x && fp->gate[g].y == fp->pin[p].y;
        fp->log_t = now ? now : 1;
        fprintf(g_log, "# ring: P%u at %.1f min: town %d at %d,%d worth %d, fitted %d steps out (%s; plan %u, %u without a cut, %u looks a plan that no longer held was kept) round %d buildings (%d more of trusted allies, %d of its own at the mixed border left out) and %d mines by them - %d tiles: %d to wall, %d walled, %d under trees, %d under other things; "
                "price %d; %d gates, %d of them at the %d places chosen for one (%u such made, %u with their gate standing, %u given up), %d ways left without one (so far no run of five on the line %u, not level %u, no open ground on both sides %u; through the gate beside %u); the town shut off from the land around at %u of %u looks since its walls began; %d open tiles of the window under shallow water, a wall can stand on %d; %u us (the longest %u)\n",
                idx, now / 60000.0, e->slot, e->ax, e->ay, e->worth, fp->margin, whys[why < 7 ? why : 0], fp->plans, fp->fails, fp->held, held, ally, bord, mines, fp->n, fp->open, fp->stand, fp->trees, fp->objs, fp->cost, fp->ngate, pin_gates, fp->npin, fp->pins, fp->pins_done, fp->pins_lost, fp->nogate,
                fp->ng_line, fp->ng_level, fp->ng_sides, fp->beside, fp->shut, fp->looks, g_fitw.wade, g_fitw.wade_wall, fp->us, fp->us_max);
        fprintf(g_log, "# ring: P%u town %d committed: %s; plans laid to their last piece %u, given up after %u min without a run %u\n", idx, e->slot,
                            !fp->open ? "laid" : fp->run_t ? "being laid" : "waits for its stone", fp->closed, FIT_STALL / 60000, fp->stalled);
        if (why) fprintf(g_log, "# ring: P%u town %d straightened: %d stretches pulled straight, bends %d -> %d, of them lone (a round post) %d -> %d, price %+d, %d checks of the cut; lines refused: the town got out %d, no piece can stand %d, beside the line %d, outside for certain %d, a new joint %d, dearer %d\n",
                         idx, e->slot, fp->st_runs, fp->st_bends[0], fp->st_bends[1], fp->st_lone[0], fp->st_lone[1], fp->st_price, fp->st_checks,
                         fp->st_no[0], fp->st_no[1], fp->st_no[2], fp->st_no[3], fp->st_no[4], fp->st_no[5]);
    }
}
// the fitted ring's tower spots, 2 tiles inside the line: beside its gates first, then along it (right after fit_plan:
// the window's flags are its)
internal void fit_slots(struct encl *e, unsigned idx) {
    struct fit_plan *fp = &g_fit[idx][e->slot];
    for (int c = 0; c < 2 * fp->ngate + fp->n && e->nslot < 96; c++) {
        int cx, cy, found = 0, sx = 0, sy = 0;
        if (c < 2 * fp->ngate) {
            int g = c / 2, sg = c & 1 ? 4 : -4;
            cx = fp->gate[g].x + sg * k_gate_step[fp->gate[g].dir][0]; cy = fp->gate[g].y + sg * k_gate_step[fp->gate[g].dir][1];
        } else { cx = fp->x[c - 2 * fp->ngate]; cy = fp->y[c - 2 * fp->ngate]; }
        for (int r = 2; r <= (g_fitw.island ? FIT_COAST_REACH : 2) && !found; r++)   // THE ISLAND'S COAST: on its land, nearest the line first
        for (int dy = -r; dy <= r && !found; dy++)
            for (int dx = -r; dx <= r && !found; dx++) {
                if ((abs(dx) != r && abs(dy) != r) || !fit_has(cx + dx - 1, cy + dy - 1) || !fit_has(cx + dx + 1, cy + dy + 1)) continue;
                int j = fit_i(cx + dx, cy + dy), by_line = 0;
                if (g_fitw.cls[j] != FC_FREE || !(g_fitw.f[j] & FF_IN) || (g_fitw.f[j] & FF_CUT) || (g_fitw.island ? (g_fitw.isl[j] & 15) != FI_LAND : (g_fitw.f[j] & FF_PROT) != 0)) continue;
                for (int m = 0; m < 9; m++) by_line |= g_fitw.f[j + (m / 3 - 1) * FIT_W + m % 3 - 1] & FF_CUT;
                if (by_line) continue;
                if (tower_crowds(fp->pl, cx + dx, cy + dy)) continue;   // ONE RING AN AREA: not beside a tower that stands
                sx = cx + dx; sy = cy + dy; found = 1;
            }
        int gap = g_fitw.island ? FIT_COAST_GAP : FIT_TOWER_GAP;
        for (int j = 0; j < e->nslot && found; j++) found = abs(e->sx[j] - sx) >= gap || abs(e->sy[j] - sy) >= gap;
        if (found) { e->sx[e->nslot] = (int16_t)sx; e->sy[e->nslot++] = (int16_t)sy; }
    }
}
