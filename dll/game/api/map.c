// THE MAP (EEMap: game_map()), its tiles, areas and unit grid: fields, functions.

// FIELDS
// A MAP TILE (the map's tile table, MAP +0x1816D4): its +0x10 is UNIT's
// +0x14 a signed class of its water for ships (a guess: depth): below 0 only a ship whose unit_get_sea_mode is 0 enters
// it, above 0 every ship but one of mode 3 (the naval movement's step test; the game's route search adds it for ships)
// +8 the objects on it: a list of nodes, each its object +4 and the next node +8
internal inline ee_unit *tilenode_get_object(const void *node) { return FIELD(node, of_tile_node_object, ee_unit *); }
internal inline void *tilenode_get_next(const void *node) { return FIELD(node, of_tile_node_next, void *); }
// THE TILES (scripts/build/dup_check.py: the one place the tile table is read): map's tile x, y - NULL off the map
// or without one - and the game map's (map_tile_at); code handed a map asks map_tile_of with it
internal ee_tile *map_tile_of(const ee_map *map, int x, int y) {
    int n = map ? (int)map_get_size(map) : 0;
    return x >= 0 && y >= 0 && x < n && y < n ? map_get_tiles(map)[y * n + x] : NULL;
}
internal ee_tile *map_tile_at(int x, int y) { return map_tile_of(game_map(), x, y); }
// the whole tile table, y * size + x (map_get_size: its side), of map or of the game map - for a pass over every
// tile that indexes it itself; NULL without a map. A single tile: map_tile_of, map_tile_at
internal ee_tile **map_tile_table_of(const ee_map *map) { return map ? map_get_tiles(map) : NULL; }
internal ee_tile **map_tile_table(void) { return map_tile_table_of(game_map()); }
// A BUILDING'S TILES: the ones whose object lists hold u, lo..hi - the game's own record, whatever the footprint's size
// and however its position lies on it (a Capitol, 2 tiles a side, stands at 97.5,173.5 on the tiles 97-98 x 173-174: a
// footprint taken round its position put the fields beside it under it). 0 when it is on no tile
internal int unit_footprint(ee_unit *u, ivec2 *lo, ivec2 *hi) {
    ee_unit_type *td = unit_get_type_data(u);
    int r = (td && unit_type_get_size(td) > 0 ? unit_type_get_size(td) : 1) + 1, tx = unit_get_x(u), ty = unit_get_y(u), any = 0;
    for (int y = ty - r; y <= ty + r; y++)
        for (int x = tx - r; x <= tx + r; x++) {
            ee_tile *t = map_tile_at(x, y);
            for (void *m = t ? tile_get_objects(t) : NULL; m; m = tilenode_get_next(m)) {
                if (tilenode_get_object(m) != u) continue;
                if (!any || x < lo->x) lo->x = x;
                if (!any || x > hi->x) hi->x = x;
                if (!any || y < lo->y) lo->y = y;
                if (!any || y > hi->y) hi->y = y;
                any = 1;
                break;
            }
        }
    return any;
}

// THE MAP ([data_game_map], game_map(): EEMap)
// the view table: per tile 4 bytes, the first 2 the viewed player's sight count (kept beside the tiles' own: 0x55EA8B
// adds as data_map_fn_tile_sight_add does, 0x55E904 / 0x5F896F take one off, no floor), bytes 2 and 3 other uses - a row per
// y of {first x, length, data}
internal inline void *map_view_row(const ee_map *map, unsigned y) { return (uint8_t *)map_get_view_rows(map) + y * 0xC; }
internal inline uint16_t *viewrow_count_at(const void *row, unsigned x) {
    unsigned i = x - FIELD(row, of_view_row_start, unsigned);
    return i < FIELD(row, of_view_row_len, unsigned) ? (uint16_t *)(FIELD(row, of_view_row_data, uint8_t *) + i * 4) : NULL;
}
// the ground's corner x, y (a tile's corners are x, y .. x + 1, y + 1), NULL off the map: a row of {first x, length,
// corners} per corner y, 0xC a corner - the map's diamond, short rows at its top and bottom
internal inline const ee_corner_row *map_corner_row(const ee_map *map, unsigned y) {
    return (const ee_corner_row *)((uint8_t *)map_get_corner_rows(map) + y * 0xC);
}
// a row's i-th corner (i < its length)
internal inline ee_corner *corner_row_at(const ee_corner_row *row, unsigned i) {
    return (ee_corner *)((uint8_t *)corner_row_get_corners(row) + i * size_ee_corner);
}
internal inline ee_corner *map_corner(const ee_map *map, int x, int y) {
    if (y < 0 || (unsigned)y > map_get_size(map)) return NULL;
    const ee_corner_row *row = map_corner_row(map, (unsigned)y);
    unsigned i = (unsigned)(x - (int)corner_row_get_start(row));
    return i < corner_row_get_len(row) ? corner_row_at(row, i) : NULL;
}
// its height (tiles), NAN off the map
internal inline float ground_corner(const ee_map *map, int x, int y) {
    const ee_corner *c = map_corner(map, x, y);
    return c ? corner_get_height(c) : NAN;
}
// the ground's height at a point (tiles), from its tile's four corners - exact on a tile's edges and corners, where a
// wall piece's ends lie; NAN off the map
internal inline float ground_at(const ee_map *map, float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy;
    float a = ground_corner(map, ix, iy), b = ground_corner(map, ix + 1, iy), c = ground_corner(map, ix, iy + 1), d = ground_corner(map, ix + 1, iy + 1);
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy;
}
// the drawn ground's height at a point: its tile's triangle there, as the engine's GetMeshZ has it (a tile is split from
// (x, y) to (x + 1, y + 1)). ground_at's mix is off it inside a twisted tile, most beside a building's levelled ground;
// NAN off the map
internal inline float ground_drawn(const ee_map *map, float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float u = x - (float)ix, v = y - (float)iy;
    float z00 = ground_corner(map, ix, iy), z10 = ground_corner(map, ix + 1, iy), z01 = ground_corner(map, ix, iy + 1), z11 = ground_corner(map, ix + 1, iy + 1);
    return v >= u ? z00 + v * (z01 - z00) + u * (z11 - z01) : z00 + u * (z10 - z00) + v * (z11 - z10);
}
// the map's diamond: a tile with x + y = edge_sum or edge_sum_2, or y - x or x - y = edge_diff, is on its edge (no
// unit enters it - the path search's tile test)
// the unit grid (map +0x181724, unit_grid()): cells of cs tiles, nx x ny of them; a cell's units begin .. end
internal inline ee_grid_cell *grid_cell_at(ee_grid_cell *cells, int i) { return (ee_grid_cell *)((uint8_t *)cells + i * 16); }   // cell (gx, gy): gx * ny + gy
internal inline ee_unit **grid_cell_get_units_end(const ee_grid_cell *cell) { return FIELD(cell, of_grid_cell_units_begin + 0x4, ee_unit **); }
// a resource site's ownership record (unit_get_vis(site)): +4 1 while the site is flagged (taken)
// a unit's visibility: a uint16 per vision slot (player +0x45C, the player's index), its low byte != 0 seen by it
// THE SIGHT COUNT. That record is the unit's map tile (TILE_SIGHT the same field), the slot its sight count: 0
// unexplored, 1 explored, 2 + n while n units of the player see it. Every reader of the game takes its low byte only
// (unit_vis_explored, the draw list's collection 0x503B83, the fog's ...), and its add restarts a low byte of 0 at 2: a tile
// seen by 255 units turned unexplored, and its count fell behind for good. engine/sight.c keeps the count so that its
// low byte means the same - 0, 1, or 2 .. 255 for any count from 2 on, the rest in the high byte -; sight_count reads
// it (a count below 256 is stored as the game stores it).
#define SIGHT_MAX 65025u   // 0xFFFF
internal inline unsigned sight_count(uint16_t raw) {
    unsigned lo = raw & 0xFFu;
    return lo < 2 ? lo : 2u + (raw >> 8) * 254u + (lo - 2u);
}
internal inline uint16_t sight_raw(unsigned count) {
    if (count < 2) return (uint16_t)count;
    unsigned d = count - 2;
    return (uint16_t)((d / 254u) << 8 | (2u + d % 254u));
}
// in the sight of the player of that slot (its units', its allies' that share it, what a Wonder shows it) now: a tile, a unit
internal inline int tile_in_sight(const ee_tile *t, unsigned slot) { return t && sight_count(tile_get_sight(t)[slot]) >= 2; }
internal inline int unit_in_sight(const ee_unit *u, unsigned slot) {
    ee_unit_vis *v = unit_get_vis(u);
    uint16_t *seen = v ? unit_vis_get_seen(v) : NULL;
    return seen && sight_count(seen[slot]) >= 2;
}

// the mesh's visible tile rows as a vector's first and end pointers, { y, first x, last x } each
internal inline long **map_visible_rows_at(ee_map *map) { return (long **)(map_mesh_at(map) + value_engine_display_of_mesh_visible_rows + 4); }
// THE GROUND'S COLOURS (the map's mesh, map_get_mesh: Low-Level Engine.dll's GETerrainMesh): a corner's colour is a
// slot of the mesh's table (corner_get_color), the table 256 slots of 3 floats, the colour sets each a list of slots
internal inline float *mesh_color(void *mesh, unsigned slot) { return (float *)FIELD_AT(mesh, value_map_of_mesh_color_table) + slot * 3; }
// the mesh's colour sets: the first (0x10 each) and their count
internal inline uint8_t *mesh_color_sets(void *mesh, unsigned *n) {
    uint8_t *first = FIELD(mesh, value_map_of_mesh_color_sets + 4, uint8_t *), *end = FIELD(mesh, value_map_of_mesh_color_sets + 8, uint8_t *);
    *n = first ? (unsigned)(end - first) / 0x10 : 0;
    return first;
}
// set i's slots and their count
internal inline uint32_t *color_set_slots(uint8_t *sets, unsigned i, unsigned *n) {
    uint32_t *first = FIELD(sets + i * 0x10, 4, uint32_t *), *end = FIELD(sets + i * 0x10, 8, uint32_t *);
    *n = first ? (unsigned)(end - first) : 0;
    return first;
}
// the visible ground made anew at the next frame - with the table's colours now
internal inline void terrain_refresh(void) { *(volatile uint8_t *)map_terrain_current_at() = 0; }
// a colour type's record's size (map.color_types' records: a colour type of the mod's own in memory of its own)
internal inline unsigned color_type_size(void) { return size_ee_color_type; }
// a colour set more in the mesh, of n slots (RegisterColorSet copies them from an MSVC vector: its allocator, first,
// end, capacity end); its index
internal inline unsigned mesh_register_color_set(void *mesh, uint32_t *slots, unsigned n) {
    void *v[4] = { NULL, slots, slots + n, slots + n };
    unsigned long index = 0;
    ((long (__thiscall *)(void *, void *, unsigned long *))*(void **)data_map_iat_register_color_set)(mesh, v, &index);
    return (unsigned)index;
}

// FUNCTIONS
// the map's area id at pt (kind 1 water, 2 land): one id per connected region
internal inline unsigned short map_area(ivec2 p, int kind) {
    return fn_continent_mgr_region((void *)data_map_map_areas, &p.x, kind);   // &p.x: the game's int pos[2]
}
// the area number of the tile a unit stands on, as a herd keeps it (EEHerd.area; 0 off the map)
internal inline unsigned unit_area(ee_unit *u) { return continent_mgr_unit_area((ee_continent_mgr *)data_map_map_areas, u); }
// the tile p counted to q's area in those numbers
internal inline void tile_area_join(ivec2 p, ivec2 q) {
    ee_continent_mgr *m = (ee_continent_mgr *)data_map_map_areas;
    uint16_t *a = continent_mgr_get_tile_area(m);
    unsigned w = continent_mgr_get_tile_area_w(m), h = continent_mgr_get_tile_area_h(m);
    if (a && (unsigned)p.x < w && (unsigned)q.x < w && (unsigned)p.y < h && (unsigned)q.y < h) a[(unsigned)p.x * w + (unsigned)p.y] = a[(unsigned)q.x * w + (unsigned)q.y];
}
// a map with space tiles (Art of Conquest's planets: map_area kind 3 the space regions, 4 the planets - the 2017
// update answers 0 for both and has no such tiles)
internal inline int map_has_space(const ee_map *m) { return m && of_map_space_tiles != NA && *(int *)((uint8_t *)m + of_map_space_tiles) > 0; }
// the map's area object at a tile (regions, continents)
internal inline uint8_t *area_at(int *pt) { return fn_continent_mgr_area_at((void *)data_map_map_areas, pt); }
// the number of the region a unit stands in (0: none) - what a training request's fourth value names to keep the
// order to the producers standing there (ee_unit_mgr::train)
internal inline unsigned unit_region(ee_unit *u) {
    int r = continent_mgr_shore_to_unload((ee_continent_mgr *)data_map_map_areas, u);
    return r ? region_get_number((void *)(intptr_t)r) : 0;
}
// the minimap (RTSMiniMap): a unit more sees the tile (x, y) - its pixel's own count of them +1

// HOOKS
// a tile's sight count for the player: a unit more (data_map_fn_tile_sight_add) or less (data_map_fn_tile_sight_sub) sees it - every
// change of the count but its setter (0x51979C: unexplored, explored, the fog's reset)
typedef void (__thiscall *tile_sight_hook)(ee_tile *tile, ee_player *pl);
internal inline int patch_tile_sight(tile_sight_hook add, tile_sight_hook sub) {
    return patch_all_calls(data_map_fn_tile_sight_add, (void *)add) + patch_all_calls(data_map_fn_tile_sight_sub, (void *)sub);
}
// the minimap's rebuild (0x5150F2: the viewed player changed, a new game) takes each tile's count from its low byte
typedef void (__thiscall *minimap_tile_hook)(void *mm, ee_tile *tile, int x, int y);
internal inline int patch_minimap_tile(minimap_tile_hook h) { return patch_all_calls((uintptr_t)fn_minimap_tile, (void *)h); }
// the view table's refill from the tiles' counts (player_view_sight_copy: a load, the viewed player changed) - their low byte
typedef void (__thiscall *view_sight_copy_hook)(ee_player *pl);
internal inline int patch_view_sight_copy(view_sight_copy_hook h) { return patch_all_calls((uintptr_t)fn_player_view_sight_copy, (void *)h); }
// a new map's colour table handed to its mesh (data_map_iat_color_table: the exe's import of SetColorTable, its colour
// sets registered just before) - the original into *orig
typedef void (__thiscall *mesh_color_table_fn)(void *mesh, void *colors);
internal inline int patch_mesh_color_table(mesh_color_table_fn h, mesh_color_table_fn *orig) {
    return iat_hook(data_map_iat_color_table, "Low-Level Engine.dll",
                    "?SetColorTable@GETerrainMesh@@QAEXAAV?$vector@VGEColor@@V?$allocator@VGEColor@@@std@@@std@@@Z", (void *)h, (void **)orig);
}
// the mesh's SetColorSet and SetWaterColorSet through the exe's imports
typedef void (__thiscall *mesh_set_color_set_fn)(void *mesh, unsigned long x, unsigned long y, unsigned long set);
typedef void (__thiscall *mesh_set_water_color_set_fn)(void *mesh, unsigned long x, unsigned long y);
internal inline int patch_mesh_set_color_set(mesh_set_color_set_fn h, mesh_set_color_set_fn *orig) {
    return iat_hook(data_map_iat_set_color_set, "Low-Level Engine.dll", "?SetColorSet@GETerrainMesh@@QAEXKKK@Z", (void *)h, (void **)orig);
}
internal inline int patch_mesh_set_water_color_set(mesh_set_water_color_set_fn h, mesh_set_water_color_set_fn *orig) {
    return iat_hook(data_map_iat_set_water_color_set, "Low-Level Engine.dll", "?SetWaterColorSet@GETerrainMesh@@QAEXKK@Z", (void *)h, (void **)orig);
}
// what changes the ground under a running game, through the exe's imports (the corner's x, y; SetZ its height too)
typedef void (__thiscall *mesh_set_z_fn)(void *mesh, unsigned long x, unsigned long y, float z);
typedef void (__thiscall *mesh_at_fn)(void *mesh, unsigned long x, unsigned long y);
internal inline int patch_mesh_set_z(mesh_set_z_fn h, mesh_set_z_fn *orig) {
    return iat_hook(data_map_iat_set_z, "Low-Level Engine.dll", "?SetZ@GETerrainMesh@@QAEXKKM@Z", (void *)h, (void **)orig);
}
internal inline int patch_mesh_compute_normal(mesh_at_fn h, mesh_at_fn *orig) {
    return iat_hook(data_map_iat_compute_normal, "Low-Level Engine.dll", "?ComputeVertexNormal@GETerrainMesh@@QAEXKK@Z", (void *)h, (void **)orig);
}
internal inline int patch_mesh_compute_shorelines(mesh_at_fn h, mesh_at_fn *orig) {
    return iat_hook(data_map_iat_compute_shorelines, "Low-Level Engine.dll", "?ComputeShorelines@GETerrainMesh@@QAEXKK@Z", (void *)h, (void **)orig);
}
// a texture of a terrain type's set replaced, through the exe's import: the type's textures made, or all let go when its
// last tile is painted over (the old one freed then, unless something else holds it)
typedef void (__thiscall *texture_set_texture_fn)(void *set, unsigned long x, unsigned long y, void *tex);
internal inline int patch_texture_set_texture(texture_set_texture_fn h, texture_set_texture_fn *orig) {
    return iat_hook(data_map_iat_texture_set_texture, "Low-Level Engine.dll", "?SetTexture@GETextureSet@@QAEXKKPAVGETexture@@@Z", (void *)h, (void **)orig);
}
internal inline void mesh_set_z(void *mesh, unsigned long x, unsigned long y, float z) { (*(mesh_set_z_fn *)data_map_iat_set_z)(mesh, x, y, z); }
internal inline void mesh_compute_normal(void *mesh, unsigned long x, unsigned long y) { (*(mesh_at_fn *)data_map_iat_compute_normal)(mesh, x, y); }
internal inline void mesh_compute_shorelines(void *mesh, unsigned long x, unsigned long y) { (*(mesh_at_fn *)data_map_iat_compute_shorelines)(mesh, x, y); }
// a cliff's kind: a tile's, the one a texture gives its tiles
internal inline int tile_is_cliff(const ee_tile *t) { return tile_get_kind(t) == (int)value_map_kind_cliff; }
internal inline int terrain_is_cliff(const ee_terrain *t) { return terrain_get_kind(t) == (int)value_map_kind_cliff; }
internal inline void tile_make_cliff(ee_tile *t, int *pos, void *map) { tile_change_kind(t, (int)value_map_kind_cliff, pos, map); }
// water's two kinds, the game's own by a tile's lowest corner (spec map.kind_shallows): shallows down to 0.75 height
// steps - land units walk through them, ships sail them -, deep water under that - ships only
internal inline int tile_is_shallows(const ee_tile *t) { return tile_get_kind(t) == (int)value_map_kind_shallows; }
internal inline int tile_is_space(const ee_tile *t) { return tile_get_kind(t) == (int)value_map_kind_aoc_12; }   // (AoC's)
internal inline int tile_is_deep(const ee_tile *t) { return tile_get_kind(t) == (int)value_map_kind_water; }
// THE DOCK'S SHORE, the game's own (ghost_unit.check_shore, the player's preview of a Dock or a Navy Yard): the tiles
// of the ring one tile round the footprint at x, y (s tiles a side), corners too, that are on the map and no water or
// cliff - placeable with at least dock_shore_min (3). The AI's placement test (can_place_game) leaves it out
internal inline int tile_shore_land(const ee_tile *t) {
    int k = tile_get_kind(t);
    return k != (int)value_map_kind_water && k != (int)value_map_kind_shallows && k != (int)value_map_kind_cliff && k != (int)value_map_kind_aoc_12;
}
internal inline int dock_shore_ok(const ee_map *map, int x, int y, int s) {
    int n = (int)map_get_size(map), land = 0;
    ee_tile *const *tiles = map_get_tiles(map);
    for (int ty = y - 1; ty <= y + s; ty++)
        for (int tx = x - 1; tx <= x + s; tx++) {
            if (tx >= x && tx < x + s && ty >= y && ty < y + s) continue;   // the footprint: the per-tile test's
            const ee_tile *t = tx >= 0 && ty >= 0 && tx < n && ty < n ? tiles[ty * n + tx] : NULL;
            land += t && tile_shore_land(t);
        }
    return land >= (int)value_map_dock_shore_min;
}
// THE SPACE DOCK'S FOOTPRINT, the game's own (0x63D1F1, the player's preview of a Space Dock - docs/engine-notes.md
// "The Space Dock"): its tiles part land, part space - 3 land and 1 space or 1 and 3, never 2 and 2. The AI's placement
// test (can_place_game) leaves it out, and a Space Dock wholly on land keeps the default facing (its making, EEUCBuilding
// vf30 0x60F17F, turns it to its space tile through 0x63D008 only when there is one): it never launched what it made,
// its queue grew with paid orders (AoC Small Planets 2026-11-24: P2's and P3's only docks, a Space Transport making
// for 35 minutes, 8 warships waiting behind it; the player's game: "the ai dosnt buy warships at all")
internal inline int space_dock_ok(const ee_map *map, int x, int y, int s) {
    int n = (int)map_get_size(map), space = 0, all = 0;
    ee_tile *const *tiles = map_get_tiles(map);
    for (int ty = y; ty < y + s; ty++)
        for (int tx = x; tx < x + s; tx++) {
            const ee_tile *t = tx >= 0 && ty >= 0 && tx < n && ty < n ? tiles[ty * n + tx] : NULL;
            if (!t) return 0;
            all++;
            space += tile_get_kind(t) == (int)value_map_kind_aoc_12;
        }
    return space > 0 && space < all && 2 * space != all;
}
// a tile's texture (its byte 2 in the view table), -1 off the map
internal inline int map_tile_texture(const ee_map *map, int x, int y) {
    if (y < 0 || (unsigned)y >= map_get_size(map)) return -1;
    const uint16_t *at = viewrow_count_at(map_view_row(map, (unsigned)y), (unsigned)x);
    return at ? ((const uint8_t *)at)[2] : -1;
}
// a unit's place within the map's diamond (the square's corners outside it are no map: the game never puts a unit
// there, and the minimap indexes its 64 x 64 tables with such a place unchecked - spawned units in a corner wrote
// over its dot lists and the game crashed a minute later, 0x516079 / 0x516235)
internal int spawn_on_map(ee_map *map, const float *xy) {
    int x = (int)xy[0], y = (int)xy[1];
    return x + y > map_get_edge_sum(map) && x + y < map_get_edge_sum_2(map) && abs(x - y) < map_get_edge_diff(map);
}
// ... with all its ground: a building over the diamond's edge stands on tiles that are none, and the game crashed when it
// was finished, repaired or taken down (0x638A6B, 0x5EF32F: a Library of Alexandria a script put there, 2026-12-25)
internal int spawn_type_on_map(ee_map *map, const ee_unit_type *td, const float *xy) {
    int half = unit_type_get_size(td) > 1 ? unit_type_get_size(td) / 2 : 0;
    for (int i = 0; i < 4; i++) {
        float at[2] = { xy[0] + (float)(i & 1 ? half : -half), xy[1] + (float)(i & 2 ? half : -half) };
        if (!spawn_on_map(map, at)) return 0;
    }
    return 1;
}
