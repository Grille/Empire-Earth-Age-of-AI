// SHIP ROUTES (`ship_routes`, default 0 until measured; docs/engine-notes.md "Routes"): a ship's route planned whole
// and in straight lines instead of the game's. The game's route request (path.c) gives a tile A* in the 8 tile
// directions, a long route in pieces of 8-18 tiles through its sector graph, a new piece whenever that few waypoints
// are left - each piece its own split between straight and 45 degrees, so a route at any other angle zigzags (12-21%
// longer, tests/probes/ship_long.eeai). Here a ship's request is answered at once: an A* over the whole map on the
// game's own tile test (the type's terrain byte, the edge of the map's diamond, the water's class against the ship's
// mode - the shallows, which the naval movement refuses -, every object on the tile asked), tiles nearer to land than
// the ship's hull radius (half its formation size, the larger of its two spheres) dearer so the route keeps to the middle of a channel, then pulled
// straight - from each corner on to the furthest tile still in a clear line - and given as the unit's waypoints, one
// every 2 tiles along each straight leg (the game's obstacle detour, RepathAroundObstacle, rebuilds the list up to a
// few points ahead and drops the rest: with the corners alone it dropped the destination). The movement tests only
// the tile under the ship's centre (EEPMNaval::vf21), so the clear line needs no hull's width: SR_MARGIN keeps it off
// the tiles' corners. The movement turns at the corners in its own arcs. A target it can't reach (land, another sea) or a search too big
// goes to the game's request as before. A group sent far gets no sector route for a cluster of ships (the game's
// chain of auto-waypoint goals through the sector centres, EEActiveGroup::vf16): each ship asks for its own route.
// AoC too (its request takes an 8th argument, handed on: hook_path_request_aoc). `land_routes` (default 0 until measured): the same for
// land units (and hovercraft: model_kind's MODEL_LAND) - the game's tile test as it is (buildings, walls, gates, the
// terrain byte), without the ships' water test and their dearer tiles near the shore; each search timed (fmove sum
// prints them: land units ask for routes far more often than ships). `land_widen` (with land_routes, default 0 until
// measured; the player: units scraped every corner on their way): the pulled route's corners hug what they round - a
// tile's centre beside it, the leg past its corner by SR_MARGIN -, so each corner of a land unit's route is moved away
// from what blocks around it, towards where the room grows, up to LR_WIDEN and only while the room still grows (in a
// gap it stops in the middle: a choke point is still taken) and both legs to it stay clear; then the points along the
// legs as before. `danger_routes` ([ai_base]; the player: AI citizens walk into enemy reach - a danger map per player
// instead of each manager's checks, and fishing boats and transports have the same problem): an AI's unit that can't
// fight (a citizen, or no attack: fishing boats, transports) pays SR_COST_DANGER more for each threat on a tile of
// its owner's danger map (game/danger.c), so it goes round where it can and through only where it must; the route is
// pulled straight only where the line meets no more danger than its two ends.

#define SR_COST_STRAIGHT 10
#define SR_COST_DIAGONAL 14
#define SR_COST_SHORE 6                 // for each tile of the hull radius a tile lies too near to land
#define SR_COST_DANGER 40               // for each threat on a tile of the owner's danger map (danger_routes)
#define SR_RADIUS_MAX 3                 // tiles: the hull radius looked at, at most
#define SR_MARGIN 0.3f                  // the clear line's half-width in tiles
#define SR_RETARGET 6                   // tiles: a target it can't enter moves to the nearest one it can this near
#define SR_STEP 2.0f                    // a waypoint at least every this many tiles along a straight leg
#define SR_MAX_POINTS 512
#define SR_SEARCH_PER_D2 64             // tiles a search may expand per tile of the trip's length squared
#define SR_SEARCH_MIN 4096              // and at least this many
#define SR_SHARED 32                    // routes kept for others to join (share_routes)
#define SR_SHARED_MS 1000               // game ms a kept route stays valid
#define SR_JOIN_MAX 4096                // tiles a search for a kept route may expand
#define SR_STEP_TILES 20000             // tiles the searches of one simulation step may expand before pieces (route_budget)
#define SR_PIECE_TILES 1024             // a piece's search, at most
#define SR_PIECE_TRIP 16                // tiles: a trip this long or longer may get a piece
#define SR_PIECE_PRIORITY 3             // budgets a step may spend on the units already holding a piece
#define SR_PIECE_SLOTS 4096
#define SR_PIECE_SHIP 10                // tiles of a piece a ship sails (A SHIP'S PIECE)
#define SR_JOIN_NEAR 24                // tiles from its start a kept route must pass to be joined
#define SR_JOIN_WAY 36                  // tiles' cost its own way to a kept route may take: no farther
#define SR_JOIN_SLACK 8                 // tiles' cost it looks on for a better join once it reached the route
#define LR_WIDEN 1.5f                   // tiles: a land route's corner moved at most this far (land_widen)
#define LR_LOOK 3                       // tiles around a corner looked at for what blocks
#define LR_GAP 0.6f                     // tiles: the room wanted at a corner beyond the unit's own radius

internal int g_sr_on, g_sr_log, g_lr_on, g_lr_widen;
internal unsigned g_lr_corners, g_lr_widened;   // land_widen: corners looked at, moved
internal double g_lr_room0, g_lr_room1;         // their room before and after (tiles, summed)
internal int g_sr_ship;                 // this search's unit is a ship (1: the water test, the shore) or a spaceship (2: the shore)
internal unsigned g_lr_routes;           // land searches made, and their time (ms): all, the longest
internal double g_lr_ms, g_lr_ms_max;
internal float g_sr_radius;             // this search's ship: its hull radius in tiles
internal unsigned g_sr_routed, g_sr_passed;   // routes given, requests left to the game
internal unsigned g_sr_tiles;           // tiles the searches expanded, all
internal const uint8_t *g_sr_danger;    // this search's danger map (danger_routes), NULL: none
internal int g_lr_corridor, g_sr_corr;   // route_corridor; this search keeps to the corridor (game/reachmap.c)
internal unsigned g_lr_no_way_cut;      // trips with no land route handed to the game's search with SR_NO_WAY_NODES a tile
internal unsigned g_lr_corr[7];         // land searches: in a corridor, no land route (cut short), searched again without it, can't tell: the type, the start, the goal; searched again in vain
#define SR_CORRIDOR_TRIP 16             // tiles: a shorter trip searches without a corridor (but no further than its walking region)
// A TRIP WITH NO WAY IN, LEFT TO THE GAME (2026-12-25): its search may look at the trip's length in tiles x 375 nodes
// (x 140 past 16 tiles), x 40 only when the target is on another of the game's continents (0x4A0E2F) - a target
// closed in on the same land (a tree or a mine whose free tiles lie in a pocket among trees and buildings, a spot
// behind a wall) got the full search: some 4500 a game minute on the player's 264-minute save, finished at once when
// the unit ran out of waypoints (NextWaypointRetrieved, EEUnitClass::vf39 0x61B677 -> 0x4A1015) - half of all the
// units' own AI. The reach map knows such a trip goes nowhere, so the game's search gets the other continent's 40.
// It still ends at the nearest spot reached, and it still fails as the game's own. Tried first: a route of the mod's
// own to the tile of the unit's region nearest the target - the gatherers there asked again and again (2300 a minute
// already standing on it), the simulation's time grew by the minute, 12-13 s a game minute -> 17-18 by the sixth.
#define SR_NO_WAY_NODES 40              // nodes a tile of the trip
internal int g_sr_no_way;               // the request sr_request left to the game has no land route (the reach map's)
internal int sr_no_way_limit(const int *from, const int *to, int limit) {   // the node limit to hand the game's search on
    if (!g_sr_no_way || limit >= 1 || !from || !to) return limit;
    float dx = (float)(to[0] - from[0]), dy = (float)(to[1] - from[1]);
    int d = (int)lroundf(sqrtf(dx * dx + dy * dy));
    g_lr_no_way_cut++;
    return (d > 1 ? d : 1) * SR_NO_WAY_NODES;
}
internal struct {
    uint32_t n;                         // tiles (the map's size squared) the arrays hold
    uint32_t gen;                       // this search's stamp: an entry of another is unset
    uint32_t *seen, *closed;            // stamps
    int32_t *g, *parent;
    uint32_t pgen;                      // the passable cache's stamp: gen's at the last sr_stamp (a formation's searches for wider ways share it)
    uint8_t *pass;                      // 1 passable, 2 not (valid with seen_pass == pgen and pass_kind == g_sr_kind)
    uint8_t *pass_kind;                 // whose answer: g_sr_kind when it was given
    uint32_t *seen_pass;
    uint8_t *clr;                       // sr_width of the tile (valid with clr_at == cgen)
    uint32_t *clr_at, cgen;
    uint32_t *heap;                     // tile indexes, by f
    float *f;
    int heap_n;
    int32_t *on_path;                   // a kept route's index of the tile (valid with path_mark == mark)
    uint32_t *path_mark, mark;
} g_sr;

// Shared routes: a group sent far asked for a route per unit, each a search over the map - 14-58 searches of 17000-
// 35000 tiles in one simulation step, 50-100 ms that held the world's lock, the picture standing (the player's game
// at minute 750, 2026-10-28). So a route found is kept a while (SR_SHARED_MS), and the next request to the same tile
// by a unit that passes the same tiles at the same cost - the same owner (a gate lets its own side through), terrain
// kinds, ship or not with its sea mode and hull radius, danger map; an army of several types shares them - searches
// towards the target only till it meets the kept route (SR_JOIN_MAX tiles), then a little further for a cheaper join
// (its own way there plus the route's rest), and takes the route on from there, pulled straight as one. Not met: a
// search of its own, kept in turn. Nor one near only as the crow flies (SR_JOIN_WAY, 2026-12-15): a citizen beside its
// goal but for a cliff walked 45 tiles to a kept route and 120 on along it, where its own way round was 95 in all.
// The terrain kinds are compared by the bytes the game sets (terrain_kinds()): until 2026-12-19 by 18, five of them
// whatever the heap had held - a man and a woman on their way to one place shared a route in one game and not in the
// same game played again, and the PCs of a multiplayer game fell out of sync over it.
typedef struct {
    ee_map *map;
    ee_player *owner;
    const uint8_t *danger;
    uint8_t kinds[TERRAIN_KINDS_MAX];
    int ship, sea_mode, n;              // n: tiles, start to goal
    float radius;
    uint32_t goal, at, mark;            // at: game time kept; mark: its tiles' stamp in on_path
    uint32_t *tiles;
    int32_t *g;                         // the cost from its start to each tile
} sr_shared;
internal sr_shared g_sr_kept[SR_SHARED];
internal int g_sr_kept_next;
internal int g_sr_share, g_sr_budget;
internal float g_sr_weight = 1.0f;     // the A*'s estimate times this (tests: route_weight)
internal uint32_t g_sr_budget_step;     // the simulation step the budget counts
internal unsigned g_sr_budget_used, g_sr_pieces;   // its tiles so far; first pieces given
internal uint32_t g_sr_piece_holder[SR_PIECE_SLOTS];   // units holding a piece, by serial (a slot each; a clash only loses priority)
internal unsigned g_sr_joined, g_sr_join_missed;   // requests answered from a kept route, kept routes too far

internal float ff_lead_area(ee_unit *u);   // groupmove.c
internal int ff_lead_need(ee_unit *u, int set);
#define SR_KIND_SPACE 12   // the tile kind of Art of Conquest's space (docs/engine-notes.md "Space")
internal int sr_is_ship(ee_unit *u) {
    ee_unit_type *td = unit_get_type_data(u);
    if (!td || unit_type_terrain_ok(td, 0)) return 0;
    return unit_type_terrain_ok(td, 1) ? 1 : unit_type_terrain_ok(td, SR_KIND_SPACE) ? 2 : 0;   // 1 water; 2 Art of Conquest's space: its spaceships are routed, steered and kept apart as ships
}

internal int sr_is_land(ee_unit *u) {
    ee_unit_type *td = unit_get_type_data(u);
    return td && model_kind(unit_type_get_model(td)) == MODEL_LAND;
}

// a request this planner answers: a ship's with ship_routes, a land unit's with land_routes
internal int sr_wants(ee_unit *u) { return u && ((g_sr_on && sr_is_ship(u)) || (g_lr_on && sr_is_land(u))); }

internal int sr_alloc(uint32_t n) {
    if (n <= g_sr.n) return 1;
    free(g_sr.seen); free(g_sr.closed); free(g_sr.g); free(g_sr.parent); free(g_sr.pass); free(g_sr.pass_kind); free(g_sr.seen_pass); free(g_sr.heap); free(g_sr.f);
    free(g_sr.on_path); free(g_sr.path_mark); free(g_sr.clr); free(g_sr.clr_at);
    g_sr.seen = calloc(n, 4); g_sr.closed = calloc(n, 4); g_sr.g = calloc(n, 4); g_sr.parent = calloc(n, 4);
    g_sr.pass = calloc(n, 1); g_sr.pass_kind = calloc(n, 1); g_sr.seen_pass = calloc(n, 4); g_sr.heap = calloc(n, 4); g_sr.f = calloc(n, 4);
    g_sr.on_path = calloc(n, 4); g_sr.path_mark = calloc(n, 4); g_sr.clr = calloc(n, 1); g_sr.clr_at = calloc(n, 4);
    g_sr.n = g_sr.seen && g_sr.closed && g_sr.g && g_sr.parent && g_sr.pass && g_sr.pass_kind && g_sr.seen_pass && g_sr.heap && g_sr.f &&
             g_sr.on_path && g_sr.path_mark && g_sr.clr && g_sr.clr_at ? n : 0;
    g_sr.gen = g_sr.pgen = g_sr.cgen = 0;
    g_sr.mark = 0;
    for (int k = 0; k < SR_SHARED; k++) g_sr_kept[k].n = 0;   // their marks are gone with the arrays
    return g_sr.n != 0;
}

// a new stamp: every cached entry unset (a search, or a test of things that move)
internal int g_sr_need;                 // this search passes only where the way is this many tiles wide (sr_wide; 0: any passable tile)
internal int g_sr_need_at[4], g_sr_need_r;   // but within g_sr_need_r tiles of its start and its goal (x, y, x, y)
internal void sr_stamp_search(void) {   // the search's stamps alone: what is passable stays known
    if (++g_sr.gen == 0) {   // the stamps wrapped: clear them
        memset(g_sr.seen, 0, g_sr.n * 4); memset(g_sr.closed, 0, g_sr.n * 4); memset(g_sr.seen_pass, 0, g_sr.n * 4);
        g_sr.gen = g_sr.pgen = 1;
    }
}
// whose answers the tiles' cache gives and takes now: 0 a search's unit (sr_stamp: the cache its own), 1 .. a kind of
// unit of this step's steering (st_stamp_step), ST_KIND_NONE one of more kinds than the step can number (never cached)
#define ST_KIND_NONE 255
internal uint8_t g_sr_kind;
internal void sr_stamp(void) {
    sr_stamp_search();
    g_sr.pgen = g_sr.gen;
    g_sr_need = 0;
    g_sr_kind = 0;
}

// the game's tile test for u (0x41D36A) with the naval movement's test of the water (EEPMNaval::vf21), but for the
// units that move, cached for this search
internal int sr_pass_tile(ee_map *map, ee_unit *u, ee_unit_type *td, int size, int x, int y) {
    if (x < 0 || y < 0 || x >= size || y >= size) return 0;
    uint32_t i = (uint32_t)(y * size + x);
    if (g_sr.seen_pass[i] == g_sr.pgen && g_sr.pass_kind[i] == g_sr_kind && g_sr_kind != ST_KIND_NONE) return g_sr.pass[i] == 1;
    g_sr.seen_pass[i] = g_sr.pgen;
    g_sr.pass_kind[i] = g_sr_kind;
    g_sr.pass[i] = 2;
    if (x + y == map_get_edge_sum(map) || x + y == map_get_edge_sum_2(map) || y - x == map_get_edge_diff(map) || x - y == map_get_edge_diff(map)) return 0;
    ee_tile *tile = map_tile_of(map, x, y);
    if (!tile || !unit_type_terrain_ok(td, tile_get_kind(tile))) return 0;
    int sea = tile_get_sea_class(tile), mode = unit_get_sea_mode(u);   // the naval movement's own test (its route search's sea modifier)
    if (g_sr_ship == 1 && ((sea < 0 && mode != 0) || (sea > 0 && mode == 3))) return 0;   // the water's depth: not a spaceship's (space has no shallows - a capital ship's start had no tile to go to by this test)
    for (void *node = tile_get_objects(tile); node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);   // units that move are left to the movement (they won't be there)
        if (o && o != u && !unit_moves(o) && !unit_lets_pass(o, u)) return 0;
    }
    g_sr.pass[i] = 1;
    return 1;
}
// how wide the way is at the tile, in tiles: across each of the four lines through it (along x, along y, the two
// diagonals) the tiles free to both sides, the tile itself counted, each side looked at up to `most` tiles - the least
// of the four. Blocked on one side only it is `most` or more: a route round a corner hugs it, the formation moves
// across to the side with room (ff_side) - only what blocks on both sides is a gap. And only what runs on blocks: a
// side ends at a blocked tile with SR_WALL_RUN blocked tiles in a row behind it along the line (a wall across it is a
// tile thick: one of the two beside it along the wall then) - a tree, a rock, a house's corner is walked round, and
// the way between two of them counted as a gap a tile wide (Continental seed 101: every route "1 wide" at two trees
// by the goal, and a formation of 70 took the wider way for it, 14-33 s later on its spots)
#define SR_WALL_RUN 3
#define SR_WIDE_MAX 16                  // tiles: the width looked for, at most
internal int g_sr_w_most;               // the cache's `most`
internal int sr_width(ee_map *map, ee_unit *u, ee_unit_type *td, int size, int x, int y) {
    static const int ax[4] = { 1, 0, 1, 1 }, ay[4] = { 0, 1, 1, -1 };
    uint32_t i = (uint32_t)(y * size + x);
    if (g_sr.clr_at[i] == g_sr.cgen) return g_sr.clr[i];
    int least = 2 * g_sr_w_most;
    for (int a = 0; a < 4; a++) {
        int w = 1;
        for (int side = -1; side <= 1; side += 2) {
            int k = 1;
            while (k <= g_sr_w_most && sr_pass_tile(map, u, td, size, x + side * k * ax[a], y + side * k * ay[a])) k++;
            if (k <= g_sr_w_most) {   // blocked there: does it run on - behind it along the line, or to either side across it
                int bx = x + side * k * ax[a], by = y + side * k * ay[a], run = 1, along = 1;
                for (int j = 1; j < SR_WALL_RUN && !sr_pass_tile(map, u, td, size, bx + side * j * ax[a], by + side * j * ay[a]); j++) run++;
                for (int j = 1; j < SR_WALL_RUN && !sr_pass_tile(map, u, td, size, bx - j * ay[a], by + j * ax[a]); j++) along++;
                for (int j = 1; j < SR_WALL_RUN && !sr_pass_tile(map, u, td, size, bx + j * ay[a], by - j * ax[a]); j++) along++;
                if (run < SR_WALL_RUN && along < SR_WALL_RUN) k = g_sr_w_most + 1;
            }
            w += k - 1;
        }
        if (w < least) least = w;
    }
    g_sr.clr_at[i] = g_sr.cgen;
    g_sr.clr[i] = (uint8_t)least;
    return least;
}
internal int sr_need_free(int x, int y) {   // near the search's start or goal: the unit stands where it stands, its spot is where it is
    return (abs(x - g_sr_need_at[0]) <= g_sr_need_r && abs(y - g_sr_need_at[1]) <= g_sr_need_r) || (abs(x - g_sr_need_at[2]) <= g_sr_need_r && abs(y - g_sr_need_at[3]) <= g_sr_need_r);
}
internal int sr_pass(ee_map *map, ee_unit *u, ee_unit_type *td, int size, int x, int y) {
    if (!sr_pass_tile(map, u, td, size, x, y)) return 0;
    return !g_sr_need || sr_need_free(x, y) || sr_width(map, u, td, size, x, y) >= g_sr_need;
}

// is the straight line between two points clear, margin to each side
internal int sr_danger_at(int size, float x, float y) {
    int tx = (int)floorf(x), ty = (int)floorf(y);
    return g_sr_danger && tx >= 0 && ty >= 0 && tx < size && ty < size ? g_sr_danger[ty * size + tx] : 0;
}
internal int sr_clear_by(ee_map *map, ee_unit *u, ee_unit_type *td, int size, float ax, float ay, float bx, float by, float margin) {
    float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
    int steps = (int)(len / 0.2f) + 1;
    int da = sr_danger_at(size, ax, ay), db = sr_danger_at(size, bx, by), lim = da > db ? da : db;   // a search's danger map: no more than at the ends
    for (int k = 0; k <= steps; k++) {
        float px = ax + dx * (float)k / (float)steps, py = ay + dy * (float)k / (float)steps;
        if (g_sr_danger && sr_danger_at(size, px, py) > lim) return 0;
        for (int c = 0; c < 4; c++) {
            float qx = px + (c & 1 ? margin : -margin), qy = py + (c & 2 ? margin : -margin);
            if (!sr_pass(map, u, td, size, (int)floorf(qx), (int)floorf(qy))) return 0;
        }
    }
    return 1;
}
internal int sr_clear(ee_map *map, ee_unit *u, ee_unit_type *td, int size, float ax, float ay, float bx, float by) {
    return sr_clear_by(map, u, td, size, ax, ay, bx, by, SR_MARGIN);
}

// how much nearer to land than the hull radius the tile lies (tiles, 0: clear)
internal float sr_crowded(ee_map *map, ee_unit *u, ee_unit_type *td, int size, int x, int y) {
    int r = (int)ceilf(g_sr_radius);
    float nearest = g_sr_radius + 1;
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            if (!dx && !dy) continue;
            float d = sqrtf((float)(dx * dx + dy * dy)) - 0.5f;   // to the blocked tile's near side
            if (d < nearest && !sr_pass(map, u, td, size, x + dx, y + dy)) nearest = d;
        }
    return nearest < g_sr_radius ? g_sr_radius - nearest : 0;
}

// the room around a point: its distance to the nearest tile it may not enter (LR_LOOK + 1 when none within LR_LOOK);
// *away the way from what blocks, weighted by nearness
internal float lr_room(ee_map *map, ee_unit *u, ee_unit_type *td, int size, float x, float y, vec2 *away) {
    int fx = (int)floorf(x), fy = (int)floorf(y);
    float room = LR_LOOK + 1;
    vec2 a = v2(0, 0);
    for (int dy = -LR_LOOK; dy <= LR_LOOK; dy++)
        for (int dx = -LR_LOOK; dx <= LR_LOOK; dx++) {
            int tx = fx + dx, ty = fy + dy;
            if (sr_pass(map, u, td, size, tx, ty)) continue;
            float ex = x < tx ? tx - x : x > tx + 1 ? x - tx - 1 : 0, ey = y < ty ? ty - y : y > ty + 1 ? y - ty - 1 : 0;
            float d = sqrtf(ex * ex + ey * ey);
            if (d < room) room = d;
            vec2 from = v2(x - ((float)tx + 0.5f), y - ((float)ty + 0.5f));
            float l2 = vec2_dot(from, from);
            if (l2 > 1e-6f) a = vec2_add(a, vec2_scale(from, 1.0f / (l2 * sqrtf(l2))));
        }
    if (away) *away = a;
    return room;
}

// land_widen: corner c (between the legs from prev and to next) moved away from what blocks around it till it has the
// room wanted (want: the unit's radius + LR_GAP; further only lengthens the route), while the room grows, up to
// LR_WIDEN, both legs clear
internal void lr_widen(ee_map *map, ee_unit *u, ee_unit_type *td, int size, float *c, const float *prev, const float *next, float want) {
    vec2 away;
    float room = lr_room(map, u, td, size, c[0], c[1], &away), l = vec2_len(away), room0 = room;
    g_lr_corners++;
    g_lr_room0 += room0;
    if (l > 1e-6f && room < want) {
        away = vec2_scale(away, 1.0f / l);
        float bx = c[0], by = c[1];
        for (float s = 0.25f; s <= LR_WIDEN + 0.01f; s += 0.25f) {
            float qx = c[0] + away.x * s, qy = c[1] + away.y * s, r = lr_room(map, u, td, size, qx, qy, NULL);
            if (r <= room + 0.01f) break;   // past the middle of the room
            if (!sr_clear(map, u, td, size, prev[0], prev[1], qx, qy) || !sr_clear(map, u, td, size, qx, qy, next[0], next[1])) break;
            bx = qx; by = qy; room = r;
            if (room >= want) break;
        }
        if (bx != c[0] || by != c[1]) { c[0] = bx; c[1] = by; g_lr_widened++; }
    }
    g_lr_room1 += room;
}

internal void sr_heap_push(uint32_t i) {
    int k = g_sr.heap_n++;
    while (k > 0) {
        int up = (k - 1) / 2;
        if (g_sr.f[g_sr.heap[up]] <= g_sr.f[i]) break;
        g_sr.heap[k] = g_sr.heap[up];
        k = up;
    }
    g_sr.heap[k] = i;
}
internal uint32_t sr_heap_pop(void) {
    uint32_t top = g_sr.heap[0], last = g_sr.heap[--g_sr.heap_n];
    int k = 0;
    for (;;) {
        int c = 2 * k + 1;
        if (c >= g_sr.heap_n) break;
        if (c + 1 < g_sr.heap_n && g_sr.f[g_sr.heap[c + 1]] < g_sr.f[g_sr.heap[c]]) c++;
        if (g_sr.f[last] <= g_sr.f[g_sr.heap[c]]) break;
        g_sr.heap[k] = g_sr.heap[c];
        k = c;
    }
    if (g_sr.heap_n) g_sr.heap[k] = last;
    return top;
}

// the step's cost into tile j from i in direction d (the A*'s and the join's), -1: not passable
internal int sr_step_cost(ee_map *map, ee_unit *u, ee_unit_type *td, int size, int x, int y, int d, uint32_t *jout) {
    static const int ddx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, ddy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    int nx = x + ddx[d], ny = y + ddy[d];
    if (!sr_pass(map, u, td, size, nx, ny)) return -1;
    if (d >= 4 && (!sr_pass(map, u, td, size, nx, y) || !sr_pass(map, u, td, size, x, ny))) return -1;   // no corner cutting
    uint32_t j = (uint32_t)(ny * size + nx);
    *jout = j;
    int shore = (int)(sr_crowded(map, u, td, size, nx, ny) * SR_COST_SHORE + 0.5f);
    return (d >= 4 ? SR_COST_DIAGONAL : SR_COST_STRAIGHT) + shore + (g_sr_danger ? g_sr_danger[j] * SR_COST_DANGER : 0);
}

// a kept route u may join: to the same tile, its tiles passed at the same cost, kept recently, the one passing
// nearest to its start (within SR_JOIN_NEAR tiles)
internal sr_shared *sr_kept_for(ee_map *map, ee_unit *u, ee_unit_type *td, uint32_t start, uint32_t goal) {
    uint32_t now = game_time();
    ee_player *owner = unit_get_owner(u);
    int mode = g_sr_ship ? unit_get_sea_mode(u) : 0, size = (int)map_get_size(map);
    int sx = (int)(start % (uint32_t)size), sy = (int)(start / (uint32_t)size);
    sr_shared *best = NULL;
    int best_d = SR_JOIN_NEAR + 1;
    for (int k = 0; k < SR_SHARED; k++) {   // the one that passes nearest: an army's units come from all over the map
        sr_shared *e = &g_sr_kept[k];
        if (!(e->n > 0 && e->goal == goal && e->map == map && e->owner == owner && e->danger == g_sr_danger && e->ship == g_sr_ship &&
              e->sea_mode == mode && e->radius == g_sr_radius && !memcmp(e->kinds, unit_type_terrain_ok_at(td), (size_t)terrain_kinds()) &&
              now >= e->at && now - e->at <= SR_SHARED_MS)) continue;
        for (int i = 0; i < e->n; i++) {
            int dx = abs((int)(e->tiles[i] % (uint32_t)size) - sx), dy = abs((int)(e->tiles[i] / (uint32_t)size) - sy);
            int d = dx > dy ? dx : dy;
            if (d < best_d) { best_d = d; best = e; }
        }
    }
    return best;
}

// keep the route just found (its tiles goal back to start in path, their costs in g_sr.g)
internal void sr_keep(ee_map *map, ee_unit *u, ee_unit_type *td, uint32_t goal, const uint32_t *path, int n) {
    sr_shared *e = &g_sr_kept[g_sr_kept_next];
    g_sr_kept_next = (g_sr_kept_next + 1) % SR_SHARED;
    uint32_t *t = realloc(e->tiles, (size_t)n * sizeof *t);
    int32_t *g = t ? realloc(e->g, (size_t)n * sizeof *g) : NULL;
    if (t) e->tiles = t;
    if (g) e->g = g;
    if (!t || !g) { e->n = 0; return; }
    for (int k = 0; k < n; k++) { e->tiles[k] = path[n - 1 - k]; e->g[k] = g_sr.g[path[n - 1 - k]]; }
    e->map = map; e->owner = unit_get_owner(u); e->danger = g_sr_danger; e->ship = g_sr_ship;
    e->sea_mode = g_sr_ship ? unit_get_sea_mode(u) : 0; e->radius = g_sr_radius;
    memcpy(e->kinds, unit_type_terrain_ok_at(td), (size_t)terrain_kinds());
    e->goal = goal; e->at = game_time(); e->n = n;
    e->mark = 0;   // marked when first joined
}

// u's way from start to the kept route e: an A* towards the route's goal till it meets the route (within SR_JOIN_MAX
// tiles), then SR_JOIN_SLACK on for a cheaper join (its way there + the route's rest); the tiles, goal back to start,
// into path; 0: not met
internal int sr_join(ee_map *map, ee_unit *u, ee_unit_type *td, int size, sr_shared *e, uint32_t start, uint32_t *path, int cap, int *expanded) {
    if (!e->mark || g_sr.path_mark[e->tiles[0]] != e->mark) {   // its tiles marked with their index
        if (++g_sr.mark == 0) { memset(g_sr.path_mark, 0, g_sr.n * 4); g_sr.mark = 1; }
        e->mark = g_sr.mark;
        for (int k = 0; k < e->n; k++) { g_sr.path_mark[e->tiles[k]] = e->mark; g_sr.on_path[e->tiles[k]] = k; }
    }
    int32_t total = e->g[e->n - 1];
    int tx = (int)(e->goal % (uint32_t)size), ty = (int)(e->goal / (uint32_t)size);
    g_sr.heap_n = 0;
    g_sr.seen[start] = g_sr.gen;
    g_sr.g[start] = 0;
    g_sr.parent[start] = -1;
    g_sr.f[start] = 0;
    sr_heap_push(start);
    int best_k = -1;
    int32_t best = 0;
    float reach = 0;
    uint32_t best_tile = 0;
    while (g_sr.heap_n && *expanded < SR_JOIN_MAX) {
        uint32_t i = sr_heap_pop();
        if (g_sr.closed[i] == g_sr.gen) continue;
        // from the route's first tile met on, a better join only a little further: one further along the route saves
        // its way there, and the route is pulled straight past the join anyway
        if (best_k >= 0 && g_sr.f[i] > reach) break;
        g_sr.closed[i] = g_sr.gen;
        (*expanded)++;
        g_sr_tiles++;
        if (g_sr.path_mark[i] == e->mark) {
            int k = g_sr.on_path[i];
            int32_t c = g_sr.g[i] + (total - e->g[k]);
            if (best_k < 0) reach = g_sr.f[i] + (float)(SR_JOIN_SLACK * SR_COST_STRAIGHT);
            if (best_k < 0 || c < best) { best_k = k; best = c; best_tile = i; }
        }
        int x = (int)i % size, y = (int)i / size;
        for (int d = 0; d < 8; d++) {
            uint32_t j;
            int step = sr_step_cost(map, u, td, size, x, y, d, &j);
            if (step < 0 || g_sr.closed[j] == g_sr.gen) continue;
            if (g_sr_corr && !rm_in_corridor((int)j % size, (int)j / size)) continue;   // route_corridor: off the coarse route
            int g = g_sr.g[i] + step;
            if (g > SR_JOIN_WAY * SR_COST_STRAIGHT || (g_sr.seen[j] == g_sr.gen && g >= g_sr.g[j])) continue;
            g_sr.seen[j] = g_sr.gen;
            g_sr.g[j] = g;
            g_sr.parent[j] = (int32_t)i;
            int nx = (int)j % size, ny = (int)j / size, hx = abs(tx - nx), hy = abs(ty - ny);
            g_sr.f[j] = (float)g + g_sr_weight * (float)(SR_COST_STRAIGHT * (hx > hy ? hx - hy : hy - hx) + SR_COST_DIAGONAL * (hx < hy ? hx : hy));
            sr_heap_push(j);
        }
    }
    if (best_k < 0) return 0;
    int n = 0;
    for (int k = e->n - 1; k > best_k && n < cap; k--) path[n++] = e->tiles[k];   // the route's rest, goal first
    for (int32_t i = (int32_t)best_tile; i >= 0 && n < cap; i = g_sr.parent[i]) path[n++] = (uint32_t)i;   // then its own way back
    return n;
}

// the A* from tile sx,sy to tx,ty: its tiles, goal back to start, into path; 0: none found. partial: a first piece
// only, at most that many tiles searched, up to the tile nearest the target (*whole 0 then) - in a corridor by the cells
// left on its coarse route: the tile nearest by the straight line was the dead end behind the target's cliff
internal int sr_find(ee_map *map, ee_unit *u, ee_unit_type *td, int size, int sx, int sy, int tx, int ty, uint32_t *path, int path_max, int *expanded,
                     int partial, int *whole) {
    uint32_t start = (uint32_t)(sy * size + sx), goal = (uint32_t)(ty * size + tx);
    g_sr.heap_n = 0;
    g_sr.seen[start] = g_sr.gen;
    g_sr.g[start] = 0;
    g_sr.parent[start] = -1;
    g_sr.f[start] = 0;
    sr_heap_push(start);
    // A target it can't reach is known only once the search has filled all it can reach: in a long game a few
    // tiles' trip to a spot inside a closed area searched 58000 tiles, about 100 ms in one simulation step - which
    // holds the world's lock, so the picture stood that long several times a second (the player's game at minute
    // 750, 2026-10-28). So the search is bounded by the trip: SR_SEARCH_PER_D2 tiles per tile of its length squared,
    // at least SR_SEARCH_MIN; beyond that it is left to the game's request, as when nothing is found. In that game's
    // 19317 searches it stopped 58, none of them one that found a route.
    int dx0 = abs(tx - sx), dy0 = abs(ty - sy), trip = dx0 > dy0 ? dx0 : dy0;
    long long cap = (long long)SR_SEARCH_PER_D2 * trip * trip;
    if (cap < SR_SEARCH_MIN) cap = SR_SEARCH_MIN;
    if (cap > 4LL * size * size) cap = 4LL * size * size;
    if (partial && cap > partial) cap = partial;
    int found = 0, near_h = -1;
    uint32_t nearest = start;
    *whole = 1;
    while (g_sr.heap_n && *expanded < cap) {
        uint32_t i = sr_heap_pop();
        if (g_sr.closed[i] == g_sr.gen) continue;
        g_sr.closed[i] = g_sr.gen;
        (*expanded)++;
        g_sr_tiles++;
        if (i == goal) { found = 1; break; }
        int x = (int)i % size, y = (int)i / size;
        if (partial) {   // the piece's end: the tile searched nearest the target
            int hx = abs(tx - x), hy = abs(ty - y), h = hx > hy ? hx : hy;
            if (g_sr_corr) { int left = rm_corridor_left(x, y); h = left < 0 ? 0x7FFFFFFF : left * 1024 + (h < 1023 ? h : 1023); }
            if (near_h < 0 || h < near_h) { near_h = h; nearest = i; }
        }
        for (int d = 0; d < 8; d++) {
            uint32_t j;
            int step = sr_step_cost(map, u, td, size, x, y, d, &j);
            if (step < 0 || g_sr.closed[j] == g_sr.gen) continue;
            if (g_sr_corr && !rm_in_corridor((int)j % size, (int)j / size)) continue;   // route_corridor: off the coarse route
            int g = g_sr.g[i] + step;
            if (g_sr.seen[j] == g_sr.gen && g >= g_sr.g[j]) continue;
            g_sr.seen[j] = g_sr.gen;
            g_sr.g[j] = g;
            g_sr.parent[j] = (int32_t)i;
            int nx = (int)j % size, ny = (int)j / size, hx = abs(tx - nx), hy = abs(ty - ny);
            g_sr.f[j] = (float)g + g_sr_weight * (float)(SR_COST_STRAIGHT * (hx > hy ? hx - hy : hy - hx) + SR_COST_DIAGONAL * (hx < hy ? hx : hy));
            sr_heap_push(j);
        }
    }
    if (!found && partial && *expanded >= cap && nearest != start) {
        found = 1;
        goal = nearest;
        *whole = 0;
    }
    if (!found) {
        if (g_log && g_sr_log) fprintf(g_log, "# shiproute: %06x %d,%d -> %d,%d: no route (%d tiles searched%s) - the game's\n", unit_get_serial(u) & 0xFFFFFF, sx, sy, tx, ty, *expanded,
                                       *expanded >= cap ? ", the trip's bound" : "");
        return 0;
    }
    int n = 0;
    for (int32_t i = (int32_t)goal; i >= 0 && n < path_max; i = g_sr.parent[i]) path[n++] = (uint32_t)i;
    return n;
}

// WIDE ROUTES (`formation_wide_routes`, with formation follow; the player, 2026-11-11, on "pick the route by width":
// "they sound interesting"): the route above is one unit's - the shortest, through a gap a tile wide when that saves a
// few tiles - and a formation's leader took it, the whole formation filing through behind it. For a formation's
// leader the shortest route is weighed against wider ones: its narrowest place (the least sr_width of its tiles, those
// within the formation's half-width of its start and goal left out - it stands and ends where it does) costs what
// the formation's last unit walks more for it, the formation of `area` square tiles drawn out to that width instead
// of its own (taken as twice as wide as deep: W = sqrt(2 area); area / w - area / W tiles) - then searched again
// through tiles a tile wider than that narrowest place only, and again from what that finds (SR_WIDE_TRIES at most),
// while a way is found and its length alone doesn't cost more than the best so far. The cheapest of them is the
// route: a gap a little further off that the formation fits through beats the near one it must file through, a far
// one doesn't. path[] in and out (n tiles, goal first), g_sr_need left at the chosen route's so its pulled legs keep
// to tiles as wide. Measured (Continental seed 101, a wall across a 40-tile march, a gap on the straight way and a
// 12-tile one 10 tiles south; 90% of the units on their spots, off / on at the whole cost): 70 units, a 1-tile gap
// 109 / 102 s, a 3-tile gap 94 / 96 s; 164 units 186 / 111 s and 131 / 101 s - the 164 lost about 40 tiles' time to
// the 1-tile gap where the whole cost says 77, the 70 about 10 where it says 36: SR_WIDE_COST. At half the cost the
// 70 still went round for the 3-tile gap and stood 15 s later (94 / 109 s): SR_WIDE_MARGIN
#define SR_WIDE_TRIES 6
#define SR_WIDE_AREA 60.0f             // square tiles: a smaller formation keeps the shortest way (measured, below: no gain for 41)
#define SR_WIDE_MARGIN 6.0f            // tiles: a wider way must be this much cheaper - a formation off the straight way wheels, and slows in its turns
#define SR_WIDE_COST 0.5f              // of that way: the units press through a gap closer than they march (measured, below)
internal unsigned g_sr_wide[3];         // formation leaders' routes weighed, with a narrow place on the shortest, given a wider way
internal int sr_narrowest(ee_map *map, ee_unit *u, ee_unit_type *td, int size, const uint32_t *path, int n, int skip) {
    int least = 2 * g_sr_w_most, sx = (int)(path[n - 1] % (uint32_t)size), sy = (int)(path[n - 1] / (uint32_t)size), tx = (int)(path[0] % (uint32_t)size), ty = (int)(path[0] / (uint32_t)size);
    for (int k = 0; k < n; k++) {
        int x = (int)(path[k] % (uint32_t)size), y = (int)(path[k] / (uint32_t)size);
        if ((abs(x - sx) <= skip && abs(y - sy) <= skip) || (abs(x - tx) <= skip && abs(y - ty) <= skip)) continue;
        int w = sr_width(map, u, td, size, x, y);
        if (w < least) least = w;
    }
    return least;
}
internal float sr_wide_cost(float area, float width, int w) { return (float)w >= width ? 0 : SR_WIDE_COST * (area / (float)w - area / width); }
internal int sr_wide(ee_map *map, ee_unit *u, ee_unit_type *td, int size, int sx, int sy, int tx, int ty, uint32_t *path, int n, int *expanded, float area) {
    float width = sqrtf(2 * area);
    int fit = (int)ceilf(width);   // the width the formation fits through
    if (fit > SR_WIDE_MAX) fit = SR_WIDE_MAX;
    if (fit < 2 || n < 2 || area < SR_WIDE_AREA) return n;
    if (++g_sr.cgen == 0) { memset(g_sr.clr_at, 0, g_sr.n * 4); g_sr.cgen = 1; }
    g_sr_w_most = fit;
    g_sr_wide[0]++;
    uint32_t goal = (uint32_t)(ty * size + tx);
    int skip = (fit + 1) / 2, w = sr_narrowest(map, u, td, size, path, n, skip), w0 = w, need = 0;
    if (w >= fit) return n;
    g_sr_wide[1]++;
    float len0 = (float)g_sr.g[goal] / SR_COST_STRAIGHT, best = len0 + sr_wide_cost(area, width, w) - SR_WIDE_MARGIN, best_len = len0;
    static uint32_t alt[65536];
    g_sr_need_at[0] = sx; g_sr_need_at[1] = sy; g_sr_need_at[2] = tx; g_sr_need_at[3] = ty;
    g_sr_need_r = skip;
    for (int t = 0; t < SR_WIDE_TRIES && w < fit; t++) {
        int whole = 1;
        sr_stamp_search();
        g_sr_need = w + 1;
        int m = sr_find(map, u, td, size, sx, sy, tx, ty, alt, 65536, expanded, 0, &whole);
        if (m < 2) break;
        float len = (float)g_sr.g[goal] / SR_COST_STRAIGHT;
        if (len >= best) break;   // its length alone costs more: so does every wider one
        int at = g_sr_need;
        w = sr_narrowest(map, u, td, size, alt, m, skip);
        if (w < at) w = at;
        float cost = len + sr_wide_cost(area, width, w);
        if (cost < best) { best = cost; best_len = len; need = at; n = m; memcpy(path, alt, (size_t)m * 4); }
    }
    g_sr_need = need;
    if (need) g_sr_wide[2]++;
    if (g_log) fprintf(g_log, "# wide route: %06x %d,%d -> %d,%d for a formation of %.0f square tiles (%.1f wide): the shortest way %.0f tiles, %d wide at its narrowest - %s%c", unit_get_serial(u) & 0xFFFFFF, sx, sy, tx,
                       ty, area, width, len0, w0, need ? "a wider one taken" : "kept", need ? ':' : 10);
    if (g_log && need) fprintf(g_log, " %.0f tiles, %d wide or more%c", best_len, need, 10);
    return n;
}

// the way u's route from `from` to `to` sets out, as this planner finds it (the formation's leader will ask it for the
// same, from the same place: from the group's middle it was 20 degrees off the leader's own, and the formation swung
// onto the route over its first 10 s): *leg the direction of its first leg (as the route's corners are pulled: to the
// furthest tile in a clear line; to the point `ahead` tiles along it when the leg is shorter), 1 - 0 when the planner
// is off for u, the start or the target can't be entered or no route is found. The formation's march lays out facing it: laid out facing the point, a group whose route sets out another
// way (the player's "siphon", 2026-11-03: 71 units in a walled bowl, the way out east and the point south) turned on the
// spot before it moved ("they reform to face the destination, not their first checkpoint, which makes them very slow
// to start moving")
internal int sr_first_leg(ee_unit *u, vec2 from, vec2 to, float ahead, float area, vec2 *leg) {
    ee_map *map = game_map();
    ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
    int size = map ? (int)map_get_size(map) : 0;
    if (!sr_wants(u) || !td || size <= 0 || !sr_alloc((uint32_t)(size * size))) return 0;
    int sx = (int)floorf(from.x), sy = (int)floorf(from.y), tx = (int)floorf(to.x), ty = (int)floorf(to.y);
    if (sx < 0 || sy < 0 || sx >= size || sy >= size || tx < 0 || ty < 0 || tx >= size || ty >= size) return 0;
    sr_stamp();
    g_sr_ship = sr_is_ship(u);
    g_sr_radius = g_sr_ship ? unit_type_get_formation_size(td) * 0.5f : 0;
    if (g_sr_ship && g_sr_radius < 0.35f) g_sr_radius = 0.35f;
    if (g_sr_radius > SR_RADIUS_MAX) g_sr_radius = SR_RADIUS_MAX;
    g_sr_corr = 0;
    if (!sr_pass(map, u, td, size, sx, sy)) return 0;
    if (!sr_pass(map, u, td, size, tx, ty)) {   // as sr_search: the nearest tile it can enter
        int best = -1, bx = tx, by = ty;
        for (int dy = -SR_RETARGET; dy <= SR_RETARGET; dy++)
            for (int dx = -SR_RETARGET; dx <= SR_RETARGET; dx++) {
                int d2 = dx * dx + dy * dy;
                if ((best < 0 || d2 < best) && sr_pass(map, u, td, size, tx + dx, ty + dy)) { best = d2; bx = tx + dx; by = ty + dy; }
            }
        if (best < 0) return 0;
        tx = bx;
        ty = by;
    }
    static uint32_t path[65536];
    int expanded = 0, whole = 1;
    int n = sr_find(map, u, td, size, sx, sy, tx, ty, path, 65536, &expanded, 0, &whole);
    if (n < 2) return 0;
    if (area > 0 && !g_sr_ship) n = sr_wide(map, u, td, size, sx, sy, tx, ty, path, n, &expanded, area);   // as the leader's search will
    // the route's first leg as sr_search pulls it: from the start on to the furthest tile still in a clear line - the
    // leader's first waypoint, where its anchor heads. A leg shorter than `ahead` (a corner close by): the direction
    // to the route's point that far along it instead, so the formation isn't laid out for a leg it leaves at once
    int at = n - 1, next = at - 1;
    float ax = (float)(path[at] % (uint32_t)size) + 0.5f, ay = (float)(path[at] / (uint32_t)size) + 0.5f;
    while (next > 0 && sr_clear(map, u, td, size, ax, ay, (float)(path[next - 1] % (uint32_t)size) + 0.5f, (float)(path[next - 1] / (uint32_t)size) + 0.5f)) next--;
    vec2 d = v2((float)(path[next] % (uint32_t)size) + 0.5f - ax, (float)(path[next] / (uint32_t)size) + 0.5f - ay);
    if (vec2_len(d) < ahead) {
        float gone = 0;
        for (next = at; next > 0 && gone < ahead; next--) {
            int dx = abs((int)(path[next] % (uint32_t)size) - (int)(path[next - 1] % (uint32_t)size)), dy = abs((int)(path[next] / (uint32_t)size) - (int)(path[next - 1] / (uint32_t)size));
            gone += dx && dy ? 1.4142f : 1.0f;
        }
        d = v2((float)(path[next] % (uint32_t)size) + 0.5f - ax, (float)(path[next] / (uint32_t)size) + 0.5f - ay);
    }
    float dl = vec2_len(d);
    if (dl < 0.5f) return 0;
    *leg = vec2_scale(d, 1.0f / dl);
    return 1;
}

// u's route from tile from to tile to as its waypoints; 0: left to the game
internal int sr_search(ee_unit *u, int *from, int *to, void *caller, int sectors) {
    ee_map *map = game_map();
    ee_unit_type *td = unit_get_type_data(u);
    int size = map ? (int)map_get_size(map) : 0;
    const char *why = !map || !td ? "no map" : unit_get_waypoints_left(u) > 0 ? "waypoints left" : size <= 0 || !sr_alloc((uint32_t)(size * size)) ? "no memory" : NULL;
    if (why) {
        if (g_log && g_sr_log) fprintf(g_log, "# shiproute: %06x -> %d,%d: %s - the game's\n", unit_get_serial(u) & 0xFFFFFF, to[0], to[1], why);
        return 0;
    }
    sr_stamp();
    int sx = from[0], sy = from[1], tx = to[0], ty = to[1];
    g_sr_ship = sr_is_ship(u);
    g_sr_radius = unit_type_get_formation_size(td) * 0.5f;
    if (g_sr_radius < 0.35f) g_sr_radius = 0.35f;
    if (g_sr_radius > SR_RADIUS_MAX) g_sr_radius = SR_RADIUS_MAX;
    if (!g_sr_ship) g_sr_radius = 0;   // a land unit: no dearer tiles near what blocks
    if (sx < 0 || sy < 0 || sx >= size || sy >= size) return 0;
    if (!sr_pass(map, u, td, size, tx, ty)) {   // a target it can't enter (shallows, land, a building): the nearest it can, as the game's search ends there
        int best = -1, bx = tx, by = ty;
        for (int dy = -SR_RETARGET; dy <= SR_RETARGET; dy++)
            for (int dx = -SR_RETARGET; dx <= SR_RETARGET; dx++) {
                int d2 = dx * dx + dy * dy;
                if ((best < 0 || d2 < best) && sr_pass(map, u, td, size, tx + dx, ty + dy)) { best = d2; bx = tx + dx; by = ty + dy; }
            }
        if (best < 0) {
            if (g_log && g_sr_log) fprintf(g_log, "# shiproute: %06x -> %d,%d: nothing it can enter within %d tiles of the target - the game's\n", unit_get_serial(u) & 0xFFFFFF, tx, ty, SR_RETARGET);
            return 0;
        }
        tx = bx;
        ty = by;
    }
    uint32_t start = (uint32_t)(sy * size + sx), goal = (uint32_t)(ty * size + tx);
    static uint32_t path[65536];
    int n = 0, expanded = 0, joined = 0, whole = 1;
    // The step's budget (route_budget): the tiles the searches of this simulation step expanded - counted, not
    // timed, so every PC of a multiplayer game decides alike. Past it a long trip gets a first piece only (the
    // nearest the target SR_PIECE_TILES of search reach); when the unit has walked it, the game asks again
    // (PrepareToMove: not there yet) and a later step gives the rest.
    ee_physics *ph = game_physics();
    uint32_t step = ph ? physics_get_steps(ph) : 0;
    if (step != g_sr_budget_step) { g_sr_budget_step = step; g_sr_budget_used = 0; }
    // A unit with a piece asks again a few tiles on, and in a big order's steps the budget is spent again: it walked on
    // piece by piece (six in a row), each a search of its own. So one that holds a piece goes before the new ones:
    // its whole route unless the step has spent SR_PIECE_PRIORITY budgets.
    int dxt = abs(tx - sx), dyt = abs(ty - sy);
    uint32_t serial = unit_get_serial(u), slot = serial % SR_PIECE_SLOTS;
    int holds = g_sr_piece_holder[slot] == serial;
    // A SHIP'S PIECE (2026-12-16, the player's game: his P4 put nobody ashore in 55 minutes): a piece ends at the tile
    // searched nearest the target as the crow flies - on land the corridor leads it, at sea it is the head of whichever
    // bay points there. The transports sailed into it, found no way on and went round the whole continent from there,
    // past their trip's time. So a ship goes before the new ones too (there are few of them), and of a piece it
    // does get it sails SR_PIECE_SHIP tiles only, then asks for the rest
    unsigned allowed = holds || g_sr_ship ? SR_PIECE_PRIORITY * SR_STEP_TILES : SR_STEP_TILES;
    int piece = g_sr_budget && g_sr_budget_used >= allowed && (dxt > dyt ? dxt : dyt) >= SR_PIECE_TRIP ? SR_PIECE_TILES : 0;
    sr_shared *kept = g_sr_share && !(ff_lead_area(u) > 0) ? sr_kept_for(map, u, td, start, goal) : NULL;   // a formation's leader searches for itself (sr_wide)
    if (kept) {
        n = sr_join(map, u, td, size, kept, start, path, 65536, &expanded);
        if (n) { joined = 1; g_sr_joined++; }
        else { g_sr_join_missed++; sr_stamp(); }   // a search of its own, its stamps fresh
    }
    if (!joined) {
        // route_corridor: a land trip searched along the reach map's coarse route only; no land route at all -> left to
        // the game at once; the corridor failing (a building, a wall in the way) -> searched again without it
        // ... and a short trip into another walking region (a target closed in by buildings, walls, cliffs, water) is
        // left to the game at once too, as a long one: it searched its 4096 tiles first, in vain - some 50 such trips a
        // second of game time, 85% of all the tiles searched (the player's 264-minute game, 2026-12-24: units by the
        // dozen asking again and again for a spot closed in among buildings). The game's own search takes them to the
        // nearest spot they can reach, as before.
        int trip = dxt > dyt ? dxt : dyt, corr = -1, ns, nt;
        if (g_lr_corridor && !g_sr_ship)
            corr = trip >= SR_CORRIDOR_TRIP ? rm_corridor(sx, sy, tx, ty, u, g_sr_danger) : rm_walk_joins(sx, sy, tx, ty, u, &ns, &nt) == 0 ? 0 : -1;
        if (corr == 0) { g_lr_corr[1]++; g_sr_no_way = 1; if (g_log && g_sr_log) fprintf(g_log, "# shiproute: %06x %d,%d -> %d,%d: no land route (reach map) - the game's\n", serial & 0xFFFFFF, sx, sy, tx, ty); return 0; }
        if (g_lr_corridor && !g_sr_ship && corr < 0 && trip >= SR_CORRIDOR_TRIP) g_lr_corr[2 - corr]++;
        g_sr_corr = corr == 1;
        if (g_sr_corr) g_lr_corr[0]++;
        n = sr_find(map, u, td, size, sx, sy, tx, ty, path, 65536, &expanded, piece, &whole);
        if (!n && g_sr_corr) {
            g_lr_corr[2]++;
            g_sr_corr = 0;
            sr_stamp();
            n = sr_find(map, u, td, size, sx, sy, tx, ty, path, 65536, &expanded, piece, &whole);
            if (!n) g_lr_corr[6]++;   // not the corridor's miss: no way at all (a unit boxed in)
        }
        g_sr_corr = 0;
        if (!n) { g_sr_budget_used += (unsigned)expanded; return 0; }
        float area = whole && !g_sr_ship && !g_sr_danger ? ff_lead_area(u) : 0;   // a formation's leader: its way weighed against wider ones
        int kept_need = area > 0 ? ff_lead_need(u, -1) : -1;   // weighed once a march: a leader asking again on its way (at a gap's mouth: "a wider one taken", round the wall it stood at) keeps to what was chosen
        if (area > 0 && kept_need < 0) {
            n = sr_wide(map, u, td, size, sx, sy, tx, ty, path, n, &expanded, area);
            ff_lead_need(u, g_sr_need);
        } else if (kept_need > 0) {
            static uint32_t again[65536];
            int whole2 = 1;
            if (++g_sr.cgen == 0) { memset(g_sr.clr_at, 0, g_sr.n * 4); g_sr.cgen = 1; }
            g_sr_w_most = kept_need + 1 < SR_WIDE_MAX ? kept_need + 1 : SR_WIDE_MAX;
            g_sr_need_at[0] = sx; g_sr_need_at[1] = sy; g_sr_need_at[2] = tx; g_sr_need_at[3] = ty;
            g_sr_need_r = (kept_need + 1) / 2;
            sr_stamp_search();
            g_sr_need = kept_need;
            int m = sr_find(map, u, td, size, sx, sy, tx, ty, again, 65536, &expanded, 0, &whole2);
            if (m >= 2) { n = m; memcpy(path, again, (size_t)m * 4); }
            else g_sr_need = 0;   // no such way from here: the shortest
        }
        if (!whole) {
            g_sr_pieces++; g_sr_piece_holder[slot] = serial;
            if (g_sr_ship && n > SR_PIECE_SHIP + 1) { memmove(path, path + n - (SR_PIECE_SHIP + 1), (SR_PIECE_SHIP + 1) * sizeof *path); n = SR_PIECE_SHIP + 1; }   // goal first: its first tiles are the last
        }
        else if (g_sr_share && !g_sr_need) sr_keep(map, u, td, goal, path, n);   // a wider way is the formation's, not the next unit's
    }
    if (whole && holds) g_sr_piece_holder[slot] = 0;
    g_sr_budget_used += (unsigned)expanded;
    // pulled straight from the start: from each kept tile on to the furthest one still in a clear line
    static float pts[SR_MAX_POINTS][3], cn[SR_MAX_POINTS][2];
    int np = 0, nc = 0, at = n - 1;
    cn[nc][0] = (float)(path[at] % (uint32_t)size) + 0.5f; cn[nc][1] = (float)(path[at] / (uint32_t)size) + 0.5f; nc++;
    while (at > 0 && nc < SR_MAX_POINTS) {
        float ax = (float)(path[at] % (uint32_t)size) + 0.5f, ay = (float)(path[at] / (uint32_t)size) + 0.5f;
        int next = at - 1;
        while (next > 0 && sr_clear(map, u, td, size, ax, ay, (float)(path[next - 1] % (uint32_t)size) + 0.5f, (float)(path[next - 1] / (uint32_t)size) + 0.5f)) next--;
        cn[nc][0] = (float)(path[next] % (uint32_t)size) + 0.5f; cn[nc][1] = (float)(path[next] / (uint32_t)size) + 0.5f; nc++;
        at = next;
    }
    int corners = nc - 1;
    if (g_lr_widen && !g_sr_ship)   // the corners between start and goal moved off what they round
        for (int c = 1; c < nc - 1; c++) lr_widen(map, u, td, size, cn[c], cn[c - 1], cn[c + 1], unit_type_get_formation_size(td) * 0.5f + LR_GAP);
    for (int c = 1; c < nc; c++) {
        float ax = cn[c - 1][0], ay = cn[c - 1][1], bx = cn[c][0], by = cn[c][1];
        int steps = (int)ceilf(sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)) / SR_STEP);
        for (int k = 1; k <= steps && np < SR_MAX_POINTS - 1; k++) {
            pts[np][0] = ax + (bx - ax) * (float)k / (float)steps;
            pts[np][1] = ay + (by - ay) * (float)k / (float)steps;
            pts[np][2] = 0;
            np++;
        }
    }
    if (np == 0) return 0;
    // the last point where the goal wants it (a group's place inside the tile)
    ee_goal *goal_obj = unit_get_goal_object(u);
    if (goal_obj) {
        vec3 t = goal_target(goal_obj, u);
        if (whole && (int)floorf(t.x) == tx && (int)floorf(t.y) == ty) { pts[np - 1][0] = t.x; pts[np - 1][1] = t.y; }
    }
    for (int k = 0; k < np; k++) unit_add_waypoint(u, pts[k], 1);   // 1: a point on the map's edge lines kept
    g_sr_routed++;
    if (g_sr_danger) {
        g_dr_routes++;
        for (int k = 0; k < n; k++) g_dr_tiles += g_sr_danger[path[k]] != 0;
    }
    if (g_log && g_sr_log) {
        ee_goal *lg = unit_get_goal_object(u);
        const char *gname = rtti_name(lg);
        ee_unit *site = lg && !strcmp(gname, "EEUGGather@@") ? goal_get_site(lg) : NULL;   // a gatherer's site: its resource and place
        ivec2 sp = site ? unit_get_tile(site) : (ivec2){ -1, -1 };
        fprintf(g_log, "# shiproute: %06x %d,%d -> %d,%d (from %p, sectors %d, P%d type %d, goal %s, state %u, site res %d at %d,%d): %d tiles (%d searched%s), %d legs, %d points:", unit_get_serial(u) & 0xFFFFFF, sx, sy,
                tx, ty, caller, sectors & 0xFF, unit_owner_index(u), unit_type_get_id(td),
                gname, unit_ai_state_id(u), site ? unit_get_resource(site) : -1, sp.x, sp.y, n, expanded, joined ? ", joined a kept route" : !whole ? ", a first piece" : "", corners, np);
        for (int k = 0; k < np && k < 40; k++) fprintf(g_log, " %.1f,%.1f", pts[k][0], pts[k][1]);
        fprintf(g_log, "\n");
    }
    return 1;
}

// danger_routes: an AI player's unit that can't fight (a citizen, or a type without an attack) routed by its owner's
// danger map; its soldier on the way somewhere (a move goal) by the map's lost fights
internal int sr_route(ee_unit *u, int *from, int *to, void *caller, int sectors) {
    ee_player *pl = unit_get_owner(u);
    ee_unit_type *td = unit_get_type_data(u);
    ee_map *map = game_map();
    int pi = pl ? player_get_index(pl) : 0;
    g_sr_danger = NULL;
    if (map && td && pi > 0 && !player_is_human(pl)) {
        int size = (int)map_get_size(map);
        ee_goal *g = unit_get_goal_object(u);
        if (is_citizen_type(unit_type_get_id(td)) || unit_type_get_attack(td) <= 0) g_sr_danger = danger_map((unsigned)pi, DANGER_THREATS, size);
        else if (g && goal_is_location(g) && (g_sr_danger = danger_map((unsigned)pi, DANGER_LOST, size)) != NULL) g_dr_lost_routes++;
    }
    int done = sr_search(u, from, to, caller, sectors);
    g_sr_danger = NULL;
    return done;
}

// the searches of the simulation step running (control.c's step hook reads and clears them: a slow step's line)
internal struct { unsigned n, tiles, longest_tiles; double ms, longest_ms; int lx0, ly0, lx1, ly1, lfound; } g_sr_step;

// 1: the mod routed it, the game's request not to be called
internal int sr_request(ee_unit *u, int *from, int *to, void *caller, int sectors) {
    static uint32_t corr_logged;
    uint32_t now = game_time();
    g_sr_no_way = 0;
    if (g_lr_corridor && g_log && (now < corr_logged || now - corr_logged >= 60000)) {   // route_corridor's count, once a game minute
        corr_logged = now;
        static unsigned tiles0, routes0;
        static double ms0;
        fprintf(g_log, "# route corridor: %u searches in a corridor (%u searched again without it, %u of them in vain), %u with no land route, couldn't tell: %u the type, %u the start, %u the goal;"
                " the last minute's land searches %u, %u tiles (ships' too), %.0f ms; %u left to the game with its other continent's node limit\n",
                g_lr_corr[0], g_lr_corr[2], g_lr_corr[6], g_lr_corr[1], g_lr_corr[3], g_lr_corr[4], g_lr_corr[5], g_lr_routes - routes0, g_sr_tiles - tiles0, g_lr_ms - ms0, g_lr_no_way_cut);
        tiles0 = g_sr_tiles; routes0 = g_lr_routes; ms0 = g_lr_ms;
    }
    if (sr_wants(u) && from && to) {
        int land = !sr_is_ship(u);
        LARGE_INTEGER t0, t1, f;
        os_perf_count(&t0);
        unsigned tiles0 = g_sr_tiles;
        int done = sr_route(u, from, to, caller, sectors);
        os_perf_count(&t1);
        os_perf_freq(&f);
        double ms = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart;
        if (land) {
            g_lr_routes++;
            g_lr_ms += ms;
            if (ms > g_lr_ms_max) g_lr_ms_max = ms;
        }
        g_sr_step.n++;
        g_sr_step.ms += ms;
        g_sr_step.tiles += g_sr_tiles - tiles0;
        if (ms > g_sr_step.longest_ms) {
            g_sr_step.longest_ms = ms;
            g_sr_step.longest_tiles = g_sr_tiles - tiles0;
            g_sr_step.lx0 = from[0]; g_sr_step.ly0 = from[1]; g_sr_step.lx1 = to[0]; g_sr_step.ly1 = to[1];
            g_sr_step.lfound = done;
        }
        if (done) return 1;
        g_sr_passed++;
    }
    return 0;
}
internal void __thiscall hook_path_request(void *mgr, ee_unit *u, int *from, int *to, int sync, int limit, int sectors, void *ctx) {
    if (!sr_request(u, from, to, __builtin_return_address(0), sectors)) path_mgr_request(mgr, u, from, to, sync, sr_no_way_limit(from, to, limit), sectors, ctx);
}
internal void __thiscall hook_path_request_aoc(void *mgr, ee_unit *u, int *from, int *to, int sync, int limit, int sectors, void *ctx, int skip_try) {
    if (!sr_request(u, from, to, __builtin_return_address(0), sectors)) path_mgr_request_aoc(mgr, u, from, to, sync, sr_no_way_limit(from, to, limit), sectors, ctx, skip_try);
}

internal void __thiscall hook_group_sector_route(ee_group *group, int *from, int *to, void *units) {
    if (g_sr_on && units) {
        int ships = 0, others = 0;
        for (ee_unit **p = unitlist_get_begin(units); p && p < unitlist_get_end(units); p++) {
            if (sr_wants(*p)) ships++;
            else others++;
        }
        if (ships && !others) {
            if (g_log && g_sr_log) fprintf(g_log, "# shiproute: a group's %d units to %d,%d without the sector route\n", ships, to ? to[0] : -1, to ? to[1] : -1);
            return;
        }
    }
    group_sector_route(group, from, to, units);
}

// SHIP TURNS (`ship_turns`, default 0 until measured): the naval movement brakes to a crawl whenever the waypoint
// lies more than 45 degrees off the bow - a new order while under way, a corner - and turns almost on the spot
// (tests/probes/ship_reorder.eeai: 0.6 -> 0.09 in 1.7 s, 6-7 s for a 100-degree turn). A ship turning at its top
// rate w at speed v sweeps a circle of radius v / w and still reaches a point d away at e off the bow while
// d >= 2 (v / w) sin e: so it keeps the speed v = w d / (2 sin e) (at most its top speed, a tenth to spare) and turns
// in an arc - wide towards a far point, tight and slower towards a near one. Within 45 degrees and on the last
// waypoint (the approach and stop) the game's decision stays.
#define ST_SPARE 0.9f
#define ST_MIN_RADIUS 0.6f              // tiles: a tighter circle is the game's crawl
#define ST_HULL 1.0f                    // tiles: another ship this near the circle is in the way
internal int g_st_on, g_lt_on;           // ship_turns; land_turns: the steering along the route (slot 7) for land units too
internal unsigned g_st_kept;             // ticks the game would have braked and the arc kept the speed

// is the circle (cx, cy, r) free for u: every tile in it one u may enter (the route's test, a new stamp: things move),
// no other unit that doesn't let it pass within the circle and a hull of it
internal int st_circle_clear(ee_unit *u, float cx, float cy, float r) {
    ee_map *map = game_map();
    ee_unit_type *td = unit_get_type_data(u);
    int size = map ? (int)map_get_size(map) : 0;
    if (!td || size <= 0 || !sr_alloc((uint32_t)(size * size))) return 0;
    sr_stamp();
    g_sr_ship = sr_is_ship(u);
    int x0 = (int)floorf(cx - r), x1 = (int)floorf(cx + r), y0 = (int)floorf(cy - r), y1 = (int)floorf(cy + r);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy;
            if (dx * dx + dy * dy <= (r + 0.5f) * (r + 0.5f) && !sr_pass(map, u, td, size, x, y)) return 0;
        }
    int reach = (int)ceilf(r + ST_HULL) + 1;
    for (struct grid_it it = grid_it_box((int)cx, (int)cy, reach, 1); grid_it_next(&it); ) {
        ee_unit *o = it.u;
        if (o == u || !unit_alive(o) || unit_lets_pass(o, u)) continue;
        vec3 q = unit_get_pos(o);
        float dx = q.x - cx, dy = q.y - cy;
        if (dx * dx + dy * dy <= (r + ST_HULL) * (r + ST_HULL)) return 0;
    }
    return 1;
}

// STEERING: the movement steers straight at the current waypoint and takes it only within the type's +0x474 and on
// its tile, so a waypoint off to the side within the ship's turning circle can't be hit - the ship overshoots, steers
// back hard and circles it (a submarine at 5.65 tiles/s looped one and a half times around one, then once more at the
// end). Here the tick's turn (slot 7) is given another point: the one on the route ST_AHEAD turning radii (at the top
// speed, v / w) away from the ship - it slides along the route as the ship moves, so the ship homes in on the route
// and rounds a corner in an arc - when the line there is clear, else the waypoint. The waypoints stay the game's (its
// arrival, the obstacle detour and the approach to the last read them); one passed, or within a turning radius, is
// dropped for the next when that lies in a clear line. From the top speed, not the speed now: from rest the radius is
// small - the ship steered at the near waypoint, drifted while it turned and swung 30 degrees past the route, then 10
// back. The last waypoint, the turn to a facing and the stop are the game's.
#define ST_AHEAD 4.0f
#define ST_SCAN 8                       // waypoints looked along for the point
internal unsigned g_st_skipped;          // waypoints dropped
internal unsigned g_st_steered;          // ticks steered at a point on the route
internal unsigned g_st_passing;          // ticks a leg's end was passed through (another move queued)
internal ee_unit *g_st_aim_unit;         // this tick's unit steered at a point and its distance (for the speed's turn)
internal int g_st_aim_id;                 // its serial: a unit freed since and another at its address isn't it
internal float g_st_aim_dist, g_st_aim_x, g_st_aim_y;

// the stamp of the tiles' cache once a step: the clear lines of a step's steering share it (a route search takes its
// own) - each KIND of unit its own answers. What a tile answers depends on who asks: the owner (a gate lets its own
// through), the type's terrain, a ship's water (g_sr_ship, its sea mode). Until 2026-12-19 the cache knew the tile
// alone, and whoever asked first in a step answered for all the units steered in it: where a soldier's clear line
// had crossed the beach the water there was "not passable" for the ships of that step, the beach "passable" for a
// ship whose place lay on it (its own route for a tick, or its place not drawn in off the land); the water's depth
// was tested or not by what the last route search had been for (g_sr_ship was the search's, left as it was), and
// the width a formation's leader had searched its wider way with (g_sr_need) held for every unit steered after it
// in that step. A step's kinds are numbered as they come; more than ST_KINDS: the rest uncached
#define ST_KINDS 64
internal void st_stamp_step(ee_unit *u) {
    static unsigned last = ~0u;
    static struct { ee_player *owner; int ship, mode; uint8_t kinds[TERRAIN_KINDS_MAX]; } kind[ST_KINDS];
    static int kinds;
    static ee_unit_type *last_td;   // the unit before's type and owner: the same kind again
    static ee_player *last_owner;
    static uint8_t last_kind;
    ee_physics *ph = game_physics();
    unsigned step = ph ? physics_get_steps(ph) : 0;
    if (step != last || g_sr.gen == 0) { sr_stamp(); last = step; kinds = 0; last_td = NULL; }
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *owner = unit_get_owner(u);
    g_sr_need = 0;
    g_sr_ship = sr_is_ship(u);
    if (td && td == last_td && owner == last_owner) { g_sr_kind = last_kind; return; }
    int ship = g_sr_ship, mode = ship ? unit_get_sea_mode(u) : 0, k = 0;
    for (; td && k < kinds; k++)
        if (kind[k].owner == owner && kind[k].ship == ship && kind[k].mode == mode && !memcmp(kind[k].kinds, unit_type_terrain_ok_at(td), (size_t)terrain_kinds())) break;
    if (td && k == kinds && kinds < ST_KINDS) {
        kind[k].owner = owner; kind[k].ship = ship; kind[k].mode = mode;
        memcpy(kind[k].kinds, unit_type_terrain_ok_at(td), (size_t)terrain_kinds());
        kinds++;
    }
    g_sr_kind = td && k < kinds ? (uint8_t)(k + 1) : ST_KIND_NONE;
    last_td = td; last_owner = owner; last_kind = g_sr_kind;
}

// SETTLING (`ship_drift`, its second part; the player, 2026-11-23: "giving ships the ability to slowly move sideways
// or backwards ... real ships don't have to turn for such small corrections"): the game's ship reaches its spot bow
// first only - the spot beside or behind it within its turning circle, it sails off and round to it, or circles it.
// On its last waypoint with no move queued after it, within ST_SETTLE_LEN of its length of it (its turning radius
// when that is more, ST_SETTLE_MAX tiles at most) and the spot not ahead of its bow (beyond ST_SETTLE_AHEAD's cosine),
// a ship slides to it instead: its way there at ST_SETTLE_GAIN of the distance a second, no faster than
// ST_SETTLE_TOP of its top speed - the part along its bow its speed (hook_ship_speed_step), the rest, sideways and
// astern, a push in its collision step (collide.c) - while it turns to the facing of its goal (none: it keeps its
// heading). Not onto a tile it may not enter, nor with its hull against one. The arrival is the game's (on the spot's tile, within its size).
#define ST_SETTLE_LEN 1.5f
#define ST_SETTLE_MAX 3.0f
#define ST_SETTLE_AHEAD 0.9f
#define ST_SETTLE_GAIN 0.6f
#define ST_SETTLE_TOP 0.4f
#define ST_SET_UNITS 256
internal struct { uint32_t id, step; float fwd; vec2 push; } g_st_set[ST_SET_UNITS];   // by serial: the ship settling this step
internal unsigned g_st_settled;          // ticks a ship slid to its spot
internal vec2 fo_dir(float a);           // groupmove.c
internal ee_goal *st_pass_through(ee_unit *u, float *onward);
internal void st_stamp_step(ee_unit *u);
// u settles this step: 1, *face the way it turns to - its speed along its bow and its push kept for the step's other hooks
internal int st_settle(ee_unit *u, const float *pos, vec2 *face) {
    ee_goal *g = unit_get_goal(u);
    ee_physics *ph = game_physics();
    float wp[3], onward[3], w = unit_max_turn(u), top = unit_max_speed(u);
    if (!g_set.ship_drift || !ph || !g || !goal_is_location(g) || unit_get_waypoints_left(u) != 1 || w <= 0 || st_pass_through(u, onward) || unit_waypoint(u, wp)) return 0;
    vec3 f = unit_get_facing(u);
    float fl = sqrtf(f.x * f.x + f.y * f.y), dx = wp[0] - pos[0], dy = wp[1] - pos[1], dist = sqrtf(dx * dx + dy * dy), reach = ST_SETTLE_LEN * unit_get_size(u);
    if (reach < top / w) reach = top / w;
    if (reach > ST_SETTLE_MAX) reach = ST_SETTLE_MAX;
    if (fl <= 0 || dist < 0.02f || dist > reach) return 0;
    vec2 bow = v2(f.x / fl, f.y / fl), to = v2(dx / dist, dy / dist);
    if (vec2_dot(bow, to) > ST_SETTLE_AHEAD) return 0;   // ahead of its bow: it sails there
    float v = ST_SETTLE_GAIN * dist + 0.03f, along = vec2_dot(bow, to);
    if (v > ST_SETTLE_TOP * top) v = ST_SETTLE_TOP * top;
    float fwd = along > 0 ? v * along : 0;
    vec2 push = vec2_sub(vec2_scale(to, v), vec2_scale(bow, fwd));
    float pl = vec2_len(push);
    ee_map *map = game_map();
    ee_unit_type *td = unit_get_type_data(u);
    int size = map ? (int)map_get_size(map) : 0;
    if (pl > 0.001f) {   // the water it is pushed over: a tile it may enter
        if (!td || size <= 0 || !sr_alloc((uint32_t)(size * size))) return 0;
        st_stamp_step(u);
        float look = dist < 0.7f ? dist : 0.7f;
        float hull = unit_get_size(u) * 0.5f + 0.5f;   // and room for its hull that side
        if (!sr_pass(map, u, td, size, (int)floorf(pos[0] + push.x / pl * look), (int)floorf(pos[1] + push.y / pl * look)) || !sr_pass(map, u, td, size, (int)floorf(pos[0] + push.x / pl * hull), (int)floorf(pos[1] + push.y / pl * hull))) return 0;
    }
    float yaw = location_goal_get_yaw((ee_location_goal *)g);
    *face = bow;
    if (yaw != 0) {   // the goal's facing (-sin, cos of the game's angle: groupmove.c ff_resume)
        float ang = yaw + 1.5707963f;
        while (ang < 0) ang += 6.2831853f;
        while (ang >= 6.2831853f) ang -= 6.2831853f;
        *face = fo_dir(ang);
    }
    uint32_t id = (uint32_t)unit_get_serial(u);
    g_st_set[id % ST_SET_UNITS].id = id;
    g_st_set[id % ST_SET_UNITS].step = physics_get_steps(ph);
    g_st_set[id % ST_SET_UNITS].fwd = fwd;
    g_st_set[id % ST_SET_UNITS].push = push;
    g_st_settled++;
    return 1;
}
// u's settling of this step (st_settle, at its turn): 1, its speed along its bow and its push (tiles a second)
internal int st_settling(ee_unit *u, float *fwd, vec2 *push) {
    ee_physics *ph = game_physics();
    uint32_t id = u ? (uint32_t)unit_get_serial(u) : 0;
    if (!g_set.ship_drift || !ph || !u || g_st_set[id % ST_SET_UNITS].id != id || physics_get_steps(ph) - g_st_set[id % ST_SET_UNITS].step > 1) return 0;
    if (fwd) *fwd = g_st_set[id % ST_SET_UNITS].fwd;
    if (push) *push = g_st_set[id % ST_SET_UNITS].push;
    return 1;
}

// per ship the distance its point was last at (by serial, a small open table: a ship not found takes the slot over)
#define ST_MEM_UNITS 1024
#define ST_GROW 1.05f                   // the point goes out by this a tick
#define ST_SHRINK 0.85f                 // and in by this a try
#define ST_AIM_MARGIN 0.1f              // tiles: the line to the point (the movement tests only the tile under the centre)
#define ST_END_TURNS 3.0f               // turning circles from a route's end: its waypoint before it dropped by the aim's test (st_drop_passed)
internal struct { uint32_t id; float reach; } g_st_mem[ST_MEM_UNITS];
// a new game starts the table empty: it steers the simulation, so every PC of a game must start alike
internal void shipturns_new_game(void) { memset(g_st_mem, 0, sizeof g_st_mem); memset(g_st_set, 0, sizeof g_st_set); }

internal float *st_unit_mem(ee_unit *u) {
    uint32_t id = unit_get_serial(u), h = (id * 2654435761u) % ST_MEM_UNITS;
    for (int k = 0; k < 8; k++) {
        uint32_t i = (h + (uint32_t)k) % ST_MEM_UNITS;
        if (g_st_mem[i].id == id) return &g_st_mem[i].reach;
        if (!g_st_mem[i].id) { g_st_mem[i].id = id; g_st_mem[i].reach = 0; return &g_st_mem[i].reach; }
    }
    g_st_mem[h].id = id;
    g_st_mem[h].reach = 0;
    return &g_st_mem[h].reach;
}

// drops the waypoints u has passed or can't steer onto, when the line on to the next is clear (SR_MARGIN) - to the
// route's end within end_reach by the aim's own test (ST_AIM_MARGIN): the player 2026-12-02, deer of the map's herds
// running in circles for ever - a herd walk's end within SR_MARGIN of a cliff, the steering aimed at it (clear by 0.1)
// past the waypoint before it, never dropped (not clear by 0.3): the deer ran to the end, came within its turning
// circle, lost the aim, turned back to the waypoint, aimed at the end again (it circled 0.3 - 0.6 tiles from it, its
// turning circle 0.23) ... Only there, within ST_END_TURNS turning circles of the end: dropped by 0.1 at every corner,
// soldiers scraped round them (land_routes.eeai the last in 116 s against 102, march_gap.eeai standing longer), and
// within the steering's whole reach of the end march_gap.eeai (game_seed 1) still lost 6 s
internal void st_drop_passed(ee_unit *u, ee_map *map, ee_unit_type *td, int size, float px, float py, float radius, float end_reach) {
    for (int k = 0; k < 4 && unit_get_waypoints_left(u) >= 2; k++) {
        float a[3], b[3];
        if (unit_waypoint_at(u, 0, a) || unit_waypoint_at(u, 1, b)) break;
        float dx = a[0] - px, dy = a[1] - py, ex = b[0] - px, ey = b[1] - py;
        int passed = (px - a[0]) * (b[0] - a[0]) + (py - a[1]) * (b[1] - a[1]) > 0;
        if (!passed && dx * dx + dy * dy >= radius * radius) break;
        float margin = unit_get_waypoints_left(u) == 2 && ex * ex + ey * ey < end_reach * end_reach ? ST_AIM_MARGIN : SR_MARGIN;
        if (!sr_clear_by(map, u, td, size, px, py, b[0], b[1], margin) || unit_pop_waypoint(u)) break;
        g_st_skipped++;
    }
}

// PASSING THROUGH: a leg's end with another move queued after it (shift) is an in-between point to the game's arrival
// (EEUnitClass::vf34: within the type's +0x474 on its tile, when the current order is a move, +5 1, and more are
// queued), but its speed step brakes for it as for a stop - on the last waypoint no faster than the distance left,
// and slower within the stopping distance - and the steering ends there: a dreadnought slowed from 0.6 to 0.34 at each
// queued point, the game's crawled at 0.1 where the next leg turned more than 45 degrees. While the next order is a
// move too, its target continues the route: the point slides on towards it and the speed step is given the way on.
// the order after u's current one when u passes its leg's end without stopping - on its last waypoint, the next order a
// move whose target lies in a clear line from that end (into onward) - else NULL: where the next leg starts round land
// the point slid onto the blocked line and the ship circled short of the end
internal ee_goal *st_pass_through(ee_unit *u, float *onward) {
    if (unit_get_waypoints_left(u) != 1 || unit_orders(u) < 2) return NULL;
    ee_goal *g = unit_order_at(u, 0), *next = unit_order_at(u, 1);
    if (!g || !next || goal_get_state(g) != 1 || goal_get_state(next) != 1) return NULL;
    ee_map *map = game_map();
    ee_unit_type *td = unit_get_type_data(u);
    int size = map ? (int)map_get_size(map) : 0;
    float end[3];
    if (!td || size <= 0 || !sr_alloc((uint32_t)(size * size)) || unit_waypoint_at(u, 0, end)) return NULL;
    st_stamp_step(u);
    vec3 t = goal_target(next, u);
    if (!sr_clear(map, u, td, size, end[0], end[1], t.x, t.y)) return NULL;
    onward[0] = t.x; onward[1] = t.y; onward[2] = t.z;
    return next;
}

// the point on u's route (from p along its waypoints, then on to onward when given) reach away from p, the furthest
// such: 1, else the waypoint is nearer to steer at (it lies further, or the route ends within reach)
internal int st_aim_point(ee_unit *u, float px, float py, float reach, const float *onward, float *out) {
    float pts[ST_SCAN + 1][3];
    int n = 0, left = unit_get_waypoints_left(u);
    for (; n < left && n < ST_SCAN; n++)
        if (unit_waypoint_at(u, n, pts[n])) return 0;
    if (onward && n == left) { pts[n][0] = onward[0]; pts[n][1] = onward[1]; pts[n][2] = onward[2]; n++; }
    float from[2] = {px, py};
    for (int i = 0; i < n; i++) {
        float *pt = pts[i], dx = pt[0] - px, dy = pt[1] - py;
        if (dx * dx + dy * dy >= reach * reach) {
            if (i == 0) return 0;
            float sx = pt[0] - from[0], sy = pt[1] - from[1], fx = from[0] - px, fy = from[1] - py;   // the leg's way out of the circle
            float qa = sx * sx + sy * sy, qb = 2 * (fx * sx + fy * sy), qc = fx * fx + fy * fy - reach * reach, disc = qb * qb - 4 * qa * qc;
            if (qa <= 0 || disc < 0) return 0;
            float t = (-qb + sqrtf(disc)) / (2 * qa);
            out[0] = from[0] + sx * t; out[1] = from[1] + sy * t; out[2] = pt[2];
            return 1;
        }
        from[0] = pt[0]; from[1] = pt[1];
    }
    if (n < 2) return 0;
    out[0] = pts[n - 1][0]; out[1] = pts[n - 1][1]; out[2] = pts[n - 1][2];   // the route ends within reach: its end
    return 1;
}

internal int fo_follow_aim(ee_unit *u, const float *pos, float *aim);   // groupmove.c: formation_follow's point
internal float ff_speed(ee_unit *u, float s, float angle);              // ... and its speed
internal void ff_turn(ee_unit *u, const float *left, float *rate, float *heading);   // ... and a ship's turn
internal int uc_slide_aim(ee_unit *u, const float *pos, const float *to, float *out);   // collide.c: the aim along a hull pressed into
internal void __thiscall hook_ship_turn_towards(void *model, ee_unit *u, float *pos, float *target, float *left, float *rate, float *heading, char facing) {
    float aim[3], slid[3], *to = target;
    if (!facing && fo_follow_aim(u, pos, aim)) {   // a unit of a formation's march (land units and ships)
        if (uc_slide_aim(u, pos, aim, slid)) memcpy(aim, slid, sizeof aim);
        physics_model_turn_towards(model, u, pos, aim, left, rate, heading, facing);
        if (model_kind(model) != MODEL_LAND) ff_turn(u, left, rate, heading);   // a ship turns steadily (land units at a fixed rate in their own tick)
        return;
    }
    if (u == g_st_aim_unit) g_st_aim_unit = NULL;
    vec2 face;
    if (!facing && u && model_kind(model) != MODEL_LAND && st_settle(u, pos, &face)) {   // sliding to its spot: it turns to its facing there
        aim[0] = pos[0] + face.x * 10; aim[1] = pos[1] + face.y * 10; aim[2] = pos[2];
        physics_model_turn_towards(model, u, pos, aim, left, rate, heading, facing);
        return;
    }
    ee_map *map = game_map();
    ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
    int size = map ? (int)map_get_size(map) : 0, wps = u ? unit_get_waypoints_left(u) : 0;
    float w = u ? unit_max_turn(u) : 0, onward[3];
    int on = model_kind(model) == MODEL_LAND ? g_lt_on : g_st_on;
    ee_goal *next = on && u ? st_pass_through(u, onward) : NULL;
    if (on && !facing && td && size > 0 && w > 0 && (wps >= 2 || next) && sr_alloc((uint32_t)(size * size))) {
        st_stamp_step(u);
        float reach = ST_AHEAD * unit_max_speed(u) / w;
        st_drop_passed(u, map, td, size, pos[0], pos[1], reach / ST_AHEAD, model_kind(model) == MODEL_LAND ? ST_END_TURNS * reach / ST_AHEAD : 0);   // (a ship keeps the hull's margin to its end too)
        // the leg's end passed (or within a turning radius) on the way to the next order's target: it moves onto the
        // ship, so the game's arrival takes it next tick - the point had slid on, the ship cut the corner, never came
        // within the type's +0x474 of the end and circled it
        float a[3];
        if (next && unit_get_waypoints_left(u) == 1 && !unit_waypoint_at(u, 0, a)) {
            float dx = a[0] - pos[0], dy = a[1] - pos[1], rad = reach / ST_AHEAD;
            int passed = (pos[0] - a[0]) * (onward[0] - a[0]) + (pos[1] - a[1]) * (onward[1] - a[1]) > 0;
            if ((passed || dx * dx + dy * dy < rad * rad) && sr_clear(map, u, td, size, pos[0], pos[1], onward[0], onward[1]))
                unit_set_waypoint_at(u, 0, pos[0], pos[1]);
        }
        // a point whose line clips land comes nearer along the route (from the far one straight to the waypoint the
        // heading jumped up to 20 degrees along a coast); it goes out again slowly - from the full distance each tick
        // the point flicked between two and the heading by a turn step (3 degrees)
        float *last = st_unit_mem(u), r = last && *last > 0 && *last * ST_GROW < reach ? *last * ST_GROW : reach;
        int found = 0;
        for (; r >= reach * 0.2f; r *= ST_SHRINK)
            if ((found = st_aim_point(u, pos[0], pos[1], r, next ? onward : NULL, aim) && sr_clear_by(map, u, td, size, pos[0], pos[1], aim[0], aim[1], ST_AIM_MARGIN))) break;
        if (last) *last = found ? r : 0;
        if (found) {
            to = aim;
            g_st_steered++;
        } else if (!unit_waypoint(u, aim)) to = aim;   // the current one (it may have moved on)
        float dx = to[0] - pos[0], dy = to[1] - pos[1];
        g_st_aim_unit = u; g_st_aim_id = unit_get_serial(u);
        g_st_aim_dist = sqrtf(dx * dx + dy * dy);
        g_st_aim_x = to[0];
        g_st_aim_y = to[1];
    }
    if (!facing && uc_slide_aim(u, pos, to, slid)) to = slid;   // the speed's arc keeps the point on the route (g_st_aim_*)
    physics_model_turn_towards(model, u, pos, to, left, rate, heading, facing);
}

// a spaceship's turn (Art of Conquest's EEPMSpaceship, slot 7): the game's own turns towards the point only while the
// unit's physics order is 5 and takes the turn step alone otherwise - steered as a ship in the first case, the game's in
// the other
internal void __thiscall hook_space_turn_towards(void *model, ee_unit *u, float *pos, float *target, float *left, float *rate, float *heading, char facing) {
    if (u && unit_get_physics_order(u) == 5) hook_ship_turn_towards(model, u, pos, target, left, rate, heading, facing);
    else g_space_turn(model, u, pos, target, left, rate, heading, facing);
}

// the speed step at a leg's end that is passed through: given the way on to the next order's target, it neither
// brakes for the stop nor caps the speed at the distance left; a ship of a formation's march at its speed there
internal float __thiscall hook_ship_speed_step(void *model, ee_unit *u, float dist, float angle) {
    float wp[3], t[3];
    if (g_st_on && u && st_pass_through(u, t) && !unit_waypoint(u, wp)) {
        dist += sqrtf((t[0] - wp[0]) * (t[0] - wp[0]) + (t[1] - wp[1]) * (t[1] - wp[1]));
        g_st_passing++;
    }
    float sp = ff_speed(u, physics_model_speed_step(model, u, dist, angle), angle), fwd;
    if (st_settling(u, &fwd, NULL)) {   // sliding to its spot: along its bow no faster than its way there's part, by its acceleration
        ee_physics *ph = game_physics();
        float v = unit_get_speed(u), acc = ph ? physics_get_step_s(ph) * unit_accel(u) : 0.01f;
        return v < fwd ? (v + acc < fwd ? v + acc : fwd) : (v - acc > fwd ? v - acc : fwd);
    }
    return sp;
}

internal int __thiscall hook_ship_speed(void *model, ee_unit *u, float dist, float angle) {
    int d = physics_model_speed_decide(model, u, dist, angle);
    int aimed = u && u == g_st_aim_unit && unit_get_serial(u) == g_st_aim_id;
    float e = fabsf(angle), wp[3], onward[3];
    if (aimed) {   // the turn steered at another point this tick: the arc's distance and side are to it
        dist = g_st_aim_dist;
        wp[0] = g_st_aim_x; wp[1] = g_st_aim_y;
        g_st_aim_unit = NULL;
    }
    if (!g_st_on || !u || e <= 0.7853982f || (unit_get_waypoints_left(u) < 2 && !st_pass_through(u, onward)) || dist <= 0) return d;
    ee_physics *ph = game_physics();
    float w = unit_max_turn(u), v = unit_get_speed(u), top = unit_max_speed(u), step = ph ? physics_get_step_s(ph) * unit_accel(u) : 0;
    float s = sim_sinf(e), keep = s > 0.001f ? ST_SPARE * w * dist / (2 * s) : top;   // the physics: every PC alike
    if (keep > top) keep = top;
    // the circle it would sweep must be free (water it may enter, no other ship in it): else a tighter, slower one, at
    // the least the game's crawl - a U-turn at speed out of a packed fleet ran into the others and the game gave up
    vec3 p = unit_get_pos(u), f = unit_get_facing(u);
    float fl = sqrtf(f.x * f.x + f.y * f.y);
    if (w <= 0 || fl <= 0 || (!aimed && unit_waypoint(u, wp))) return d;
    float side = (f.x * (wp[1] - p.y) - f.y * (wp[0] - p.x)) >= 0 ? 1.0f : -1.0f, nx = -f.y / fl * side, ny = f.x / fl * side;
    for (;;) {
        float r = keep / w;
        if (r < ST_MIN_RADIUS) return d;
        if (st_circle_clear(u, p.x + nx * r, p.y + ny * r, r)) break;
        keep *= 0.6f;
    }
    int arc = v < keep ? 3 : v > keep + step ? 4 : 2;
    if (arc != 4 && d == 4) g_st_kept++;
    return arc;
}

// a test run's simulation step of SR_SLOW_STEP_MS or more, logged with the route searches in it: a step holds the
// world's lock for its whole time, and the picture waits (render_3d.c's minute line counts those waits)
#define SR_SLOW_STEP_MS 40
internal void sr_step_timed(double ms) {
    if (ms >= SR_SLOW_STEP_MS && g_log)
        log_locked("# slow step: %.0f ms; route searches %u, %.1f ms, %u tiles; the longest %.1f ms, %u tiles, %d,%d -> %d,%d%s\n",
                   ms, g_sr_step.n, g_sr_step.ms, g_sr_step.tiles, g_sr_step.longest_ms, g_sr_step.longest_tiles, g_sr_step.lx0,
                   g_sr_step.ly0, g_sr_step.lx1, g_sr_step.ly1, g_sr_step.n ? g_sr_step.lfound ? " (routed)" : " (the game's)" : "");
    memset(&g_sr_step, 0, sizeof g_sr_step);
}

// A unit whose goal is gone (its goal_object empty, as the unit's removal leaves it): the game's step reads through it
// and dies (a ship in the player's game of 2026-11-09, 0x54EF1D, a game of 153 minutes; a land unit in a replay of the one
// of 2026-12-16, 0x54DBED, after 272; the submarines' step reads the same way). It stands for that step instead.
internal int step_no_goal(ee_unit *u) {
    static int told;
    if (unit_get_goal_object(u)) return 0;
    if (g_log && told < 5) {
        told++;
        fprintf(g_log, "# step: P%d type %d at %.1f min has no goal in its step: left standing\n", unit_owner_index(u),
                unit_type_id(u), game_time() / 60000.0);
    }
    return 1;
}
internal void __thiscall hook_naval_step(ee_physics_model *model, ee_unit *u) { if (!step_no_goal(u)) physics_model_naval_step(model, u); }
internal void __thiscall hook_sub_step(ee_physics_model *model, ee_unit *u) { if (!step_no_goal(u)) physics_model_sub_step(model, u); }
internal void __thiscall hook_land_step(ee_physics_model *model, ee_unit *u) { if (!step_no_goal(u)) physics_model_land_step(model, u); }

internal void shiproute_install(const char *autotest_ini) {
    if (patch_naval_step(hook_naval_step) + patch_sub_step(hook_sub_step) + patch_land_step(hook_land_step) < 4 && g_log)
        fprintf(g_log, "# step: the guard of a step without a goal FAILED\n");
    g_st_on = g_set.ship_turns;
    g_lt_on = g_set.land_turns;
    int lt = g_lt_on || (g_set.formations && g_set.formation_follow) ? patch_land_turn_towards(hook_ship_turn_towards) : 0;   // formation_follow steers there too
    int follow = g_set.formations && g_set.formation_follow;   // formation_follow steers ships and sets their speed there too
    int st = g_st_on ? patch_ship_speed_decide(hook_ship_speed) : 0;
    st += g_st_on || follow ? patch_ship_turn_towards(hook_ship_turn_towards) + patch_ship_speed_step(hook_ship_speed_step) : 0;
    int sp = g_st_on || follow ? patch_spaceship(g_st_on ? hook_ship_speed : NULL, hook_ship_speed_step, hook_space_turn_towards, NULL) : 0;
    if (g_log && has_spaceships()) fprintf(g_log, "# shipturns: the spaceships' model as the ships' (hooks %d/%d)%c", sp, g_st_on ? 3 : 2, 10);
    if (g_log) fprintf(g_log, "# shipturns: ship_turns=%d (hooks %s) land_turns=%d (hooks %d/2)\n", g_st_on, !g_st_on && !follow ? "-" : st == (g_st_on ? 6 : 4) ? "ok" : "FAILED", g_lt_on, lt);
    g_sr_on = g_set.ship_routes;
    if (autotest_ini) g_sr_log = ini_int("autotest", "ship_route_log", 0, autotest_ini);
    g_lr_on = g_set.land_routes;
    g_lr_widen = g_lr_on && g_set.land_widen;
    g_sr_share = (g_sr_on || g_lr_on) && g_set.share_routes;
    g_sr_budget = (g_sr_on || g_lr_on) && g_set.route_budget;
    g_sr_weight = (float)g_set.route_weight / 100.0f;
    g_lr_corridor = g_lr_on && g_set.route_corridor;
    int ok = g_sr_on || g_lr_on ? patch_path_request(hook_path_request, hook_path_request_aoc) && patch_group_sector_route(hook_group_sector_route) : 0;
    if (g_log) fprintf(g_log, "# shiproute: ship_routes=%d land_routes=%d (corners widened: %d, shared: %d, step budget: %d, corridor: %d) (hook %s)%s\n", g_sr_on, g_lr_on, g_lr_widen, g_sr_share, g_sr_budget, g_lr_corridor, !g_sr_on && !g_lr_on ? "-" : ok ? "ok" : "FAILED",
                       g_sr_log ? ", routes logged" : "");
}
