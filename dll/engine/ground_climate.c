// THE MAP'S CLIMATE AND ROCK (the player 2026-12-19: "it probably makes sence to keep climate and rock data? it could be
// a lower resolution than the real map, still enough to sample"): a map of the mod's own generator keeps what it was made
// of - the temperature before the height cools it, the moisture, what kind of rock lies under it - at a point every 4
// tiles (8 past 528 tiles a side), drawn from it are the cliffs' rock and frost (render_rock.c). It goes with the map
// into its file (map_file.c's record CLIM). A map without it - the game's own types, a campaign, a scenario or a save from
// before - has none (side 0), and its cliffs are the game's. Nothing of the game's rules reads it.
#define GC_SIDE 134        // points a side at most: their 3 bytes each within a record's 64 KB
#define GC_VERSION 1
#define GC_TEMP 64.0f      // a temperature of 1 in the grid's whole numbers (-1.98 .. 1.98)
enum gc_rock { GC_OWN, GC_ROCKY, GC_SANDSTONE, GC_RED, GC_GRANITE, GC_BASALT, GC_LIMESTONE, GC_SLATE, GC_MOON, GC_ROCKS };
// A SET OF ROCKS (the player 2026-12-19: "some rock types dont mix well, what do you think of limiting continets/islands to
// sets of rocks?"): three that lie on each other, the lowest first - above the third the second and the third in turn
// (render_3d.c rock). A point's rock byte: under GC_ROCKS one rock alone (the moons', and all of the maps made on the
// first day), from GC_SET0 on how the set lies there, times the sets, the set, times 8, and a draw 0 .. 7 - how far its
// layers are shifted down (GC_SHIFT steps each), which of its rocks it is where not all of them are there
enum gc_set { GC_CANYON, GC_PALE, GC_GREY, GC_ALPINE, GC_VOLCANIC, GC_SETS };
// ... HOW IT LIES (the player, the same day: "maybe the layers should be a sometimes thing?"): all three in layers; one of
// them alone; two of them - the upper a cap on the lower, or thin bands in it, or the lowest a foot under the second
enum gc_form { GC_LAYERED, GC_PLAIN, GC_PARTLY, GC_FORMS };
#define GC_SET0 16
#define GC_SHIFT 0.6f
internal const struct { const char *name; uint8_t rock[3]; } k_gc_set[GC_SETS] = {
    [GC_CANYON]   = { "canyon",   { GC_RED, GC_OWN, GC_SANDSTONE } },
    [GC_PALE]     = { "pale",     { GC_OWN, GC_SANDSTONE, GC_LIMESTONE } },
    [GC_GREY]     = { "grey",     { GC_BASALT, GC_SLATE, GC_GRANITE } },
    [GC_ALPINE]   = { "alpine",   { GC_SLATE, GC_GRANITE, GC_LIMESTONE } },
    [GC_VOLCANIC] = { "volcanic", { GC_BASALT, GC_ROCKY, GC_RED } },
};
internal inline int gc_rock_ok(int v) { return v < GC_ROCKS || (v >= GC_SET0 && v < GC_SET0 + 8 * GC_SETS * GC_FORMS); }
// the rock of layer k (0 the lowest) at a point of rock byte v
internal int gc_layer(int v, int k) {
    static const uint8_t plain[8] = { 0, 1, 1, 1, 2, 2, 2, 0 }, two[4][3] = { { 1, 1, 2 }, { 0, 1, 1 }, { 1, 1, 2 }, { 1, 1, 0 } };
    if (v < GC_SET0) return v;
    int d = (v - GC_SET0) % 8, set = (v - GC_SET0) / 8 % GC_SETS, form = (v - GC_SET0) / 8 / GC_SETS;
    return k_gc_set[set].rock[form == GC_PLAIN ? plain[d] : form == GC_PARTLY ? two[d & 3][k] : k];
}
// what lies over the third layer: -1 no layers at all, 0 the third goes on (a cap, a foot), 1 the second and the third in turn
internal int gc_over(int v) {
    int form = v < GC_SET0 ? GC_PLAIN : (v - GC_SET0) / 8 / GC_SETS;
    return form == GC_PLAIN ? -1 : form == GC_LAYERED || ((v - GC_SET0) & 2);
}
typedef struct {
    int side, step, n;     // points a side (0: the map has no climate), tiles from one to the next, the map's tiles a side
    int8_t temp[GC_SIDE * GC_SIDE];
    uint8_t wet[GC_SIDE * GC_SIDE], rock[GC_SIDE * GC_SIDE];   // moisture 0 .. 255 of 1; the rock byte
} gc_grid;
internal gc_grid g_gc;             // under g_lock
internal volatile LONG g_gc_ver;   // counts its changes: the renderer's copy goes by it

// how much a place is colder for its height (hi: steps over the sea) at a temperature t before it: 0.07 a step from
// GC_COOL_FROM up where it is mild or cold, less the hotter it is - a third at the hot band's heart (0.6; the player
// 2026-12-05: "height shoudlnt cool the same in every climate, the biome should have a heigher weight so that colling
// down hot biomes is harder"). The generator's ground goes by it (mapgen.c), and the frost (render_3d.c ps, the same there)
#define GC_COOL_FROM 5.0f
internal float gc_cooling(float t, float hi) {
    float u = fminf(1, fmaxf(0, t / 0.6f));
    return fmaxf(0, hi - GC_COOL_FROM) * 0.07f * (1 - 0.67f * u * u * (3 - 2 * u));
}

// the points of a map of n tiles a side: the tiles from one to the next, the points a side
internal int gc_step(int n, int *side) {
    int step = 4;
    while ((n + step - 1) / step + 1 > GC_SIDE) step *= 2;
    *side = (n + step - 1) / step + 1;
    return step;
}
// the map's own climate (NULL: it has none)
internal void gc_set(const gc_grid *g) {
    os_lock_enter(&g_lock);
    int had = g_gc.side;
    if (g) g_gc = *g;
    else g_gc.side = 0;
    os_lock_leave(&g_lock);
    if (g || had) os_atomic_inc(&g_gc_ver);
}

// map_file.c's record CLIM: the version, the step, the tiles a side, then the points' three bytes, a layer at a time
internal uint32_t gc_save(uint8_t *buf, uint32_t cap) {
    uint32_t k = (uint32_t)(g_gc.side * g_gc.side), len = 4 + 3 * k;
    if (!k || len > cap) return 0;
    buf[0] = GC_VERSION; buf[1] = (uint8_t)g_gc.step; buf[2] = (uint8_t)g_gc.n; buf[3] = (uint8_t)(g_gc.n >> 8);
    memcpy(buf + 4, g_gc.temp, k);
    memcpy(buf + 4 + k, g_gc.wet, k);
    memcpy(buf + 4 + 2 * k, g_gc.rock, k);
    return len;
}
internal void gc_load(const uint8_t *p, uint32_t len) {
    gc_grid *g = p && len > 4 && p[0] == GC_VERSION ? calloc(1, sizeof *g) : NULL;
    if (g) {
        g->n = p[2] | p[3] << 8;
        g->step = gc_step(g->n, &g->side);
        uint32_t k = (uint32_t)(g->side * g->side);
        if (g->n > 0 && g->step == p[1] && len == 4 + 3 * k) {
            memcpy(g->temp, p + 4, k);
            memcpy(g->wet, p + 4 + k, k);
            for (uint32_t i = 0; i < k; i++) g->rock[i] = gc_rock_ok(p[4 + 2 * k + i]) ? p[4 + 2 * k + i] : GC_OWN;
        } else g->side = 0;
    }
    if (p && g_log) log_locked("# map climate: %s the file\n", g && g->side ? "read from" : "NOT read (not as expected) from");
    gc_set(g && g->side ? g : NULL);
    free(g);
}

// the folders whose Data\ holds the game's data: the game's, the ini's, the original game's beside Art of Conquest's
// (which holds only what it changed); how many
internal int game_data_dirs(char dir[3][MAX_PATH]) {
    char *s;
#ifdef _WIN32
    GetModuleFileNameA(NULL, dir[0], MAX_PATH);
    if ((s = strrchr(dir[0], '\\'))) *s = 0;
#else
    // the game folder: OpenEE64's two above the mod's (<game>/mods/Age of AI/, g_game_dir there), no exe path asked
    snprintf(dir[0], MAX_PATH, "%s..%s..", g_game_dir, OS_SEP);
#endif
    os_strcpyn(dir[1], g_aimod_ini, MAX_PATH);
    for (int up = 0; up < 2; up++) if ((s = strrchr(dir[1], OS_SEP_C))) *s = 0;
    return theme_original_dir(g_aimod_ini, dir[2], MAX_PATH) ? 3 : 2;
}
