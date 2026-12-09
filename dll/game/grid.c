// UNIT GRID: the map's unit grid (map_get_grid(map): +4 cells, 16 bytes each {?, first, last, end} - a vector
// of unit pointers; +8 cell size in tiles, +0x10 columns, +0x14 rows; cell (gx, gy) at gx * rows + gy). A big building
// stands in every cell it covers; a unit's own cell is the one of its position (+0x1C / +0x20 tiles).
// Included by eeaimod.c after control.c (data_game_map, map_get_grid).

// Iterator over the cells covering tiles x-r..x+r, y-r..y+r (or the whole grid): the units with a type, cell by cell
// (columns outer, rows inner), each cell's vector as it stands (its end read at every step). once = 1: each unit once -
// in the cell of its own position, or, when that lies outside the area, the area's cell nearest to it (a big building
// stands in every cell it covers, up to 4 - buildings and towers, families 2 and 29; every other unit in one cell, and
// every unit in the cell of its own position: gridcheck, Continental and Small Islands, 4 looks each). The same units
// as once = 0, which visits every entry (a big building once per cell: counted, its strength summed 2-4 times - the
// 36 loops it replaced did that, except those with their own own-cell test). A footprint is a rectangle of cells
// holding the own cell, so the nearest area cell to the own cell is one of it. break / continue / return in the loop
// body work as in a plain loop:
//     for (struct grid_it it = grid_it_box(x, y, r, 1); grid_it_next(&it); ) { ee_unit *u = it.u; uint8_t *td = it.td; ... }
// FOUNDATIONS ARE THEIR OWNER'S (the player 2026-11-15: "right now the ai sees placed foundations of other players, it
// shouldnt, in rare cases it gives the ai and small advantage, in most its just noise that confuses it"): a building
// laid and not begun (its foundation flag, 0x345 - cleared once a builder starts: a site going up is everyone's to see)
// the game draws for its owner only. While an AI's turn runs (rm_tick sets g_grid_viewer) the iterator leaves out
// the other players' - every look an AI takes over the grid; seen_by (attack.c) says no to them too. Part of
// [ai_base] honest_vision (0: as before). Measured (Continental 101, 4 AIs, epoch 5, rich, base_ring, 120 min, seeds
// 1-6): within the noise - the two weaker AIs out at 55/34 min on average before, 43/40 with it.
internal ee_player *g_grid_viewer;
internal int foundation_unseen(ee_unit *u, ee_unit_type *td, ee_player *viewer) {   // viewer NULL: hidden from everyone
    int c = unit_type_get_class_id(td);
    if (!class_is_structure(c)) return 0;
    ee_player *o = unit_get_owner(u);
    ee_unit *st = unit_get_physics(u);
    return o && o != viewer && st && unit_get_foundation(st);
}
struct grid_it {
    ee_grid_cell *cells, *cell;   // the grid's cells, the current cell
    ee_unit **b;                  // the next entry in it
    ee_unit *u;                   // the unit found
    ee_unit_type *td;             // and its type
    int cs, ny, once;
    int cx, cy;                   // the current cell
    int gx, gy, x0, x1, y0, y1;   // the next cell, the area's columns and rows
    int (*keep)(ee_unit_type *td, int arg);   // set: only units whose type it keeps (before anything else of the unit is read)
    int keep_arg;
};
internal struct grid_it grid_it_area(int x0, int y0, int x1, int y1, int once) {   // cells x0..x1, y0..y1 (clamped)
    struct grid_it it = { 0 };
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    it.gx = 1; it.x1 = 0;   // nothing unless set below
    if (!grid) return it;
    int nx = grid_get_nx(grid);
    it.cells = grid_get_cells(grid);
    it.cs = grid_get_cell_size(grid);
    it.ny = grid_get_ny(grid);
    if (!it.cells || it.cs <= 0) return it;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= nx) x1 = nx - 1;
    if (y1 >= it.ny) y1 = it.ny - 1;
    if (y0 > y1) return it;
    it.gx = x0; it.x0 = x0; it.x1 = x1; it.gy = y0; it.y0 = y0; it.y1 = y1; it.once = once;
    return it;
}
// the cells covering tiles x-r..x+r, y-r..y+r. C division truncates toward 0: (x - r) / cs is cell 0 for -1..-(cs-1)
// as well, below that negative and left out by the clamp - as the hand-written loops' `cx < 0` test did
internal struct grid_it grid_it_box(int x, int y, int r, int once) {
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    int cs = grid ? grid_get_cell_size(grid) : 0;
    if (cs <= 0) return grid_it_area(1, 1, 0, 0, once);
    return grid_it_area((x - r) / cs, (y - r) / cs, (x + r) / cs, (y + r) / cs, once);
}
internal struct grid_it grid_it_all(int once) { return grid_it_area(0, 0, 0x7FFFFFFF, 0x7FFFFFFF, once); }
internal int grid_it_next(struct grid_it *it) {
    for (;;) {
        while (it->b && it->b < grid_cell_get_units_end(it->cell)) {
            ee_unit *u = *it->b++;
            ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
            if (!td || (it->keep && !it->keep(td, it->keep_arg)) || (g_grid_viewer && foundation_unseen(u, td, g_grid_viewer))) continue;
            if (it->once) {   // only in its own cell, or the area's cell nearest to it
                int ox = unit_get_x(u) / it->cs, oy = unit_get_y(u) / it->cs;
                ox = ox < it->x0 ? it->x0 : ox > it->x1 ? it->x1 : ox;
                oy = oy < it->y0 ? it->y0 : oy > it->y1 ? it->y1 : oy;
                if (ox != it->cx || oy != it->cy) continue;
            }
            it->u = u; it->td = td;
            return 1;
        }
        if (it->gx > it->x1) return 0;
        it->cx = it->gx; it->cy = it->gy;
        it->cell = grid_cell_at(it->cells, it->cx * it->ny + it->cy);
        it->b = grid_cell_get_units_begin(it->cell);
        if (++it->gy > it->y1) { it->gy = it->y0; it->gx++; }
    }
}

// Callback over every unit of the unit grid (each unit once: only in the cell of its own position).
internal void grid_each(void (*fn)(ee_unit *u, void *ctx), void *ctx) {
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) fn(it.u, ctx);
}
