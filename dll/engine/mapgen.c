// THE MOD'S OWN MAP TYPES (the player 2026-11-24: "i would circumvent the games own generator fully, put our entries
// directly in the list of available map types and if selected we take over fully"). The game's random maps are a
// script per type (Data\Random Map Scripts\*.rmv: some 110 numbers and placement lists) run by a generator plug-in
// (Default.dll: land grown round each player's start and round neutral points, a fractal height map, resources in
// rings) - a script can't say where land goes, so two continents shared by the players, climates by region or rivers
// are beyond it (his wish, the same day). The mod's types sit beside the game's in its list of types
// (random_map.types, what every list of the setup screens, the lobby and the editor shows) and a map of one of them is
// made here whole: the game's generator, its plug-in and the scripts are not run for it (hook_random_map_create: the
// game start's and the editor's call of the game's own). The game's types play as before.
// What the game needs of a random map (read from its own, random_map_create): the ground of the new map it hands over
// (heights, textures, cliffs), the world's objects on it (mines, trees, animals: the world player's), each playing
// player's start units (made, built and paid for as its own are), where this PC's view begins - and 0 for "made".
// Nothing else of the start asks for the generator's own object.
// IN MULTIPLAYER every PC makes the map itself from the setup, the seed and the host's options (g_mg_host): the same
// numbers on each. So nothing here
// is drawn from the clock or the game's random numbers, and no sine, cosine or arc tangent is used (the C library's
// may differ between PCs in a last bit; +, -, x, / and the square root don't) - directions are vectors, turned by
// adding a share of their normal.
// ONE ENTRY, "Age of AI" (the player 2026-11-25: one entry with its options in a dialog, not a line per kind of map):
// what it makes is [random_map]'s (map_layout - two continents, west and east or north and south - and how much of what: g->opt below), the
// scenario editor asks for them when it makes one (mapgen_ask.c, screens/map_options.c). Its numbers in the code until the steps are
// settled (then a description in .eeai).
#define MG_NAME "Age of AI"
internal int g_mapgen_added;
// the seed of the options' preview to play (the setup screen's, "play this map"): the next single-player random
// map of the mod's type is made from it instead of the game's, once
internal struct { int on; uint32_t seed; } g_mg_keep;
// THE OPTIONS ASKED FOR: the screen over the game (screens/map_options.c, set by map_options_install - engine/ knows no
// screen) for a map of n tiles a side and np players, its preview from seed: opened, 0 not (no memory). It answers
// later, the game and its interface go on meanwhile: done(1 OK - the choices in g_set and the file - or 0 cancelled, the
// seed, "play this map" ticked). setup: the game setup screen's - "play this map" offered, 2: greyed -, 0 the editor's
typedef void (*mapgen_options_done_fn)(int ok, uint32_t seed, int keep);
internal int (*g_mapgen_options_open)(int n, int np, uint32_t seed, int setup, mapgen_options_done_fn done);
// THE HOST'S OPTIONS IN MULTIPLAYER (step 4 of the plan): every PC makes the map itself, so every PC must make it from
// the same options - the host's. Its Start sends them to every PC as the mod's own message (hook_lobby_check: before
// the game's start message, through the same server, so they are carried out first - its own PC's too) with the
// preview's seed when "play this map" is ticked; each PC's map of that game is made from what came (mg_options), once
#define MG_OPT_FIRST SETTING_FIRST_random_map   // the map's options: every key of [random_map], in its order
#define MG_OPT_LAST SETTING_LAST_random_map
#define MG_OPTS (MG_OPT_LAST - MG_OPT_FIRST + 1)
internal struct { int got; uint8_t v[MG_OPTS]; int keep; uint32_t seed; } g_mg_host;

internal int mapgen_is_ours(const char *name) { return name && !os_strcmpi(name, MG_NAME); }

// the mod's types pushed into the game's list, once, when the game has made its own
internal void mapgen_types_add(void) {
    if (g_mapgen_added || !map_types_count()) return;
    g_mapgen_added = 1;
    const char *title = word("map_age_of_ai");   // the list's line, in the game's language (English before the words are read)
    map_types_add(MG_NAME, os_strcmp(title, "map_age_of_ai") ? title : MG_NAME, "Default");
    if (g_log) log_locked("# mapgen: \"%s\" added to the game's %u map types\n", MG_NAME, map_types_count() - 1);
}
internal void game_rules_variant_add(void);                    // game_rules.c: the mod's game variant, as soon as the
internal void game_rules_host_send(const ee_setup *lobby);     // game's are loaded; a host's rules at its Start
internal int __cdecl hook_random_map_types_load(void *path) {
    int r = random_map_types_load(path);
    mapgen_types_add();
    game_rules_variant_add();
    return r;
}

// THE BIOMES (the player 2026-11-24: "should we maybe adapt a system like minecraft? both a temperature and moisture
// layer over the map which decide what biome can generate. hot and dry is desert, moist and hot tropical"). Two layers
// over the map: the temperature - cold in the far north, hot in the near south, pushed about by noise, colder on
// hills - and the moisture - a noise of its own, wetter near water (the sea's and the rivers': 7 tiles in). Each in
// three bands, a tile's biome the pair: what its ground looks like, which trees grow how densely, which animals live
// there, how likely a mine, a forage patch or a herd is. So the biomes are not fair to each other, on purpose (he:
// "competitive players are probably happy with the basegame maps. this might lean more in a 4x flavour of the game,
// casual play with ai or online trying to build up their nations"): a desert has gold and stone and next to no wood,
// the tropics food and wood and few mines. A start still gets what a game can't begin without - its mines, two forage
// patches, a herd and one forest of timber (in a biome without timber trees a grove of the nearest kind that has).
#define MG_BIOMES 19         // the Earth's 9, then the alien planet's 9 in the same order (MG_L_PLANETS: mg_planet), then the Earth's moon
#define MG_EARTH_BIOMES 9
#define MG_MOON_BIOME 18     // (one of its own, no band's: mg_forest_rain)
internal inline int mg_warm(int b) { return b % MG_EARTH_BIOMES >= 3; }
internal inline int mg_band(int b) { return b % MG_EARTH_BIOMES / 3; }   // a biome's: 0 cold, 1 mild, 2 hot
#define MG_CRYSTALS_BLACK "carbon_rock_1", "carbon_rock_2", "carbon_rock_3", "carbon_rock_4"
#define MG_CRYSTALS_BLUE "carbon_rock_5", "carbon_rock_6", "carbon_rock_7", "carbon_rock_8"
#define MG_CRYSTALS_AMBER "carbon_rock_9", "carbon_rock_10", "carbon_rock_11", "carbon_rock_12"
#define MG_MAPLE "tree_01_maple", "tree_02_maple", "tree_04_maple", "tree_30_maple"
#define MG_MIXED "tree_07_spruce", "tree_09_spruce", "tree_10_spruce", "tree_11_spruce", "tree_01_maple", "tree_04_maple"
#define MG_CONIFERS "tree_12_spruce", "tree_07_spruce", "tree_11_spruce", "tree_10_spruce"
#define MG_FIRS "tree_31_winter_spruce_1", "tree_32_winter_spruce_2", "tree_33_winter_spruce_3", "tree_34_winter_spruce_4", "tree_35_winter_spruce_5", "tree_36_winter_spruce_6"
#define MG_PALMS "tree_21_palm", "tree_22_palm", "tree_23_palm", "tree_26_palm", "tree_28_palm", "tree_29_palm"
#define MG_DEAD "tree_05_spruce_dead", "tree_06_spruce_dead", "tree_14_spruce_dead"
enum { MG_RICH_GOLD, MG_RICH_IRON, MG_RICH_STONE, MG_RICH_FORAGE, MG_RICH_HERD };
internal const struct mg_biome {
    const char *name;
    const char *land[5];         // its ground textures (db\dbterrain.dat's names) and their shares of 100, the first the plain one
    uint8_t share[5];
    const char *beach, *res, *wood;   // under water up to a step deep, under a mine, under trees
    const char *trees[6];        // what grows there
    const char *grove[6];        // a start's own forest where those are no timber
    int16_t forest_tiles;        // land tiles to a forest
    uint8_t size_lo, size_hi;    // a forest's tiles
    const char *animals[4];
    uint8_t rich[5];             // of 100 mines (gold, iron, stone), forage patches and herds drawn for a place there, how many are laid
    uint8_t by_warmth;           // a forest is spruce, mixed or maple by the warmth where it grows (mg_forest), not of trees[]
    int8_t lean;                 // and that many hundredths of the way warmer: more maple
} k_mg_biome[MG_BIOMES] = {
    // cold: dry, middling, wet
    { "ice desert", { "Snow", "Ice", "Snow - Dirt Patches", "Snow", "Snow" }, { 45, 25, 20, 5, 5 }, "Ice", "Snow - Dirt Patches", "Snow - Tufts",
      { MG_DEAD }, { MG_FIRS }, 1500, 6, 14, { "res_walrus", "res_goat" }, { 60, 100, 100, 10, 30 }, 0, 0 },
    { "tundra", { "Snow", "Snow - Grass Patches", "Snow - Tufts", "Snow", "Snow" }, { 40, 30, 20, 5, 5 }, "Ice", "Snow - Dirt Patches", "Snow - Tufts",
      { MG_FIRS }, { NULL }, 650, 18, 36, { "res_deer", "res_goat", "res_walrus" }, { 60, 100, 80, 30, 60 }, 0, 0 },
    { "taiga", { "Snow - Tufts", "Snow", "Snow - Grass Patches", "Snow", "Snow" }, { 40, 30, 20, 5, 5 }, "Ice", "Snow - Dirt Patches", "Snow - Tufts",
      { MG_FIRS }, { NULL }, 200, 36, 60, { "res_deer", "res_goat" }, { 50, 90, 60, 50, 80 }, 0, 0 },
    // mild
    // (no Dry Leaves on its open land - the player 2026-11-26: they look a forest's floor, not dry ground; green
    // enough not to be taken for the hot desert's sand: the sparse grass with plain grass and tufts, as the game's own
    // temperate maps have them)
    { "steppe", { "Grass - Sparse", "Grass", "Grass - Patches", "Grass - Tufts", "Grass - Sparse" }, { 40, 25, 15, 15, 5 }, "Beach", "Sand - Medium", "Dry Leaves",
      { MG_DEAD }, { MG_MAPLE }, 1200, 8, 20, { "res_horse", "res_goat", "res_ostrich" }, { 80, 80, 80, 50, 80 }, 0, 0 },
    { "grassland", { "Grass", "Grass - Tufts", "Grass - Tall", "Grass - Patches", "Grass" }, { 60, 10, 6, 8, 16 }, "Beach", "Sand - Medium", "Grass - Sparse",
      { MG_MAPLE }, { NULL }, 420, 26, 50, { "res_deer", "res_horse", "res_goat" }, { 70, 70, 70, 100, 100 }, 1, 15 },
    { "woodland", { "Grass", "Grass - Tall", "Grass - Tufts", "Grass - Overgrown", "Grass" }, { 40, 22, 15, 18, 5 }, "Beach", "Sand - Medium", "Grass - Sparse",
      { MG_MIXED }, { NULL }, 170, 40, 60, { "res_deer", "res_goat" }, { 50, 60, 50, 100, 90 }, 1, 0 },
    // hot
    { "desert", { "Sand - Fine", "Sand - Medium", "Desert", "Sand - Cracked", "Dark Cracked Mud" }, { 35, 25, 20, 12, 8 }, "Desert", "Pebbles - Small", "Sand - Medium",
      { MG_PALMS }, { NULL }, 1300, 5, 12, { "res_ostrich", "res_goat" }, { 100, 60, 100, 15, 20 }, 0, 0 },
    { "savanna", { "Grass - Patches", "Grass - Sparse", "Sand - Medium", "Grass", "Grass - Patches" }, { 40, 30, 15, 10, 5 }, "Beach", "Pebbles - Small", "Grass - Sparse",
      { MG_PALMS }, { NULL }, 800, 10, 24, { "res_giraffe", "res_elephant", "res_ostrich", "res_horse" }, { 90, 60, 70, 60, 100 }, 0, 0 },
    { "tropics", { "Grass - Overgrown", "Grass - Tall", "Grass", "Grass - Tufts", "Grass - Overgrown" }, { 40, 25, 20, 10, 5 }, "Beach", "Sand - Medium", "Grass - Tall",
      { MG_PALMS }, { NULL }, 160, 40, 60, { "res_elephant", "res_hippopotamus", "res_giraffe" }, { 50, 40, 40, 100, 90 }, 0, 0 },
    // THE ALIEN PLANET'S (the player 2026-12-03: "some kind of alian world"; Art of Conquest's Mars grounds and its
    // carbon rocks, which give wood as trees do): the climate's bands as the Earth's - ice, red rock, sand and lava -,
    // the crystals as dense as its rain says; forage, and the herds of the Earth's biome of its band, as often (the
    // player 2026-12-06: "also enable animals for the aliebn world, elsewise its a much worse start" - none before, and
    // no herd of a start's own: the game's data has no alien animals)
    { "alien ice", { "Mars - Polar Cap", "Mars - Ice Cliff", "Mars - Polar Cap", "Mars - Snow Glacier", "Mars - Polar Cap" }, { 55, 20, 10, 10, 5 }, "Mars - Water", "Mars - Striations", "Mars - Striations",
      { MG_CRYSTALS_BLUE }, { NULL }, 1300, 8, 16, { "res_walrus", "res_goat" }, { 60, 100, 100, 30, 30 }, 0, 0 },
    { "alien frost", { "Mars - Ice Cliff", "Mars - Polar Cap", "Mars - Snow Glacier", "Mars - Ice Cliff", "Mars - Polar Cap" }, { 40, 30, 15, 10, 5 }, "Mars - Water", "Mars - Striations", "Mars - Water",
      { MG_CRYSTALS_BLUE }, { NULL }, 450, 20, 36, { "res_deer", "res_goat", "res_walrus" }, { 60, 100, 80, 60, 60 }, 0, 0 },
    { "alien glacier", { "Mars - Snow Glacier", "Mars - Ice Cliff", "Mars - Glacier", "Mars - Polar Cap", "Mars - Snow Glacier" }, { 40, 25, 20, 10, 5 }, "Mars - Water", "Mars - Striations", "Mars - Water",
      { MG_CRYSTALS_BLUE }, { NULL }, 200, 36, 60, { "res_deer", "res_goat" }, { 50, 90, 60, 90, 80 }, 0, 0 },
    { "alien craters", { "Mars - Brown Craters", "Mars - Striations", "Mars - Red Craters", "Mars - Brown Craters", "Mars - Striations" }, { 45, 25, 20, 5, 5 }, "Mars - Water", "Mars - Sand Dunes", "Mars - Red Rocky",
      { MG_CRYSTALS_BLACK }, { NULL }, 1200, 8, 18, { "res_horse", "res_goat", "res_ostrich" }, { 90, 90, 80, 50, 80 }, 0, 0 },
    { "alien plain", { "Mars - Red Craters", "Mars - Striations", "Mars - Orange Rocky", "Mars - Red Craters", "Mars - Brown Craters" }, { 50, 25, 10, 10, 5 }, "Mars - Water", "Mars - Sand Dunes", "Mars - Lava Flow",
      { MG_CRYSTALS_BLACK }, { NULL }, 420, 24, 46, { "res_deer", "res_horse", "res_goat" }, { 70, 70, 70, 100, 100 }, 0, 0 },
    { "alien highland", { "Mars - Glacier", "Mars - Striations", "Mars - Red Craters", "Mars - Red Rocky", "Mars - Glacier" }, { 40, 30, 15, 10, 5 }, "Mars - Water", "Mars - Brown Craters", "Mars - Red Rocky",
      { MG_CRYSTALS_BLACK }, { NULL }, 180, 40, 60, { "res_deer", "res_goat" }, { 50, 60, 50, 100, 90 }, 0, 0 },
    { "alien dunes", { "Mars - Sand Dunes", "Mars - Orange Rocky", "Mars - Sand Dunes", "Mars - Red Craters", "Mars - Sand Dunes" }, { 60, 20, 10, 5, 5 }, "Mars - Water", "Mars - Orange Rocky", "Mars - Orange Rocky",
      { MG_CRYSTALS_AMBER }, { NULL }, 1300, 6, 14, { "res_ostrich", "res_goat" }, { 100, 60, 100, 30, 20 }, 0, 0 },
    { "alien rock", { "Mars - Orange Rocky", "Mars - Red Rocky", "Mars - Sand Dunes", "Mars - Orange Rocky", "Mars - Red Volcanic" }, { 40, 25, 20, 10, 5 }, "Mars - Water", "Mars - Sand Dunes", "Mars - Red Rocky",
      { MG_CRYSTALS_AMBER }, { NULL }, 600, 14, 30, { "res_giraffe", "res_elephant", "res_ostrich", "res_horse" }, { 90, 70, 70, 70, 100 }, 0, 0 },
    { "alien lava", { "Mars - Lava Flow", "Mars - Red Volcanic", "Mars - Red Rocky", "Mars - Lava Flow", "Mars - Red Volcanic" }, { 45, 25, 15, 10, 5 }, "Mars - Water", "Mars - Orange Rocky", "Mars - Red Volcanic",
      { MG_CRYSTALS_AMBER }, { NULL }, 180, 40, 60, { "res_elephant", "res_hippopotamus", "res_giraffe" }, { 60, 50, 50, 100, 90 }, 0, 0 },
    // THE EARTH'S MOON (the player 2026-12-05: "one of the two moons should be earth moon, using the 2 rock textures,
    // ice and snowy cliff"): the Earth-like planet's moon (body 2, mg_biomes) - the other the alien rock as before -,
    // grey rock with ice, the winter's cliffs (mg_steps), no trees, no animals
    { "earth moon", { "Rock1", "Rock2", "Ice", "Rock1", "Rock2" }, { 45, 30, 15, 5, 5 }, "Ice", "Rock2", "Rock1",
      { NULL }, { NULL }, 1200, 8, 18, { NULL }, { 90, 90, 80, 0, 0 }, 0, 0 },
};

// THE GENERATOR'S STATE. Tiles x, y (0 .. n - 1), corners 0 .. n: the map is the diamond of them the game made (a tile
// there has its ee_tile). Across the diamond run u = x - y and v = x + y - n, each from -n / 2 to n / 2: the screen's
// two ways - v from left to right, u from the near edge to the far one; the far end is the north. The continents
// (map_layout: mg_layout) lie apart west and east, along v, and stretch along u - or north and south, the two swapped: what
// is the land's is said along and across them (mg_along, mg_across), the weather's by u (mg_temp: the north cold).
enum { MG_GOLD, MG_IRON, MG_STONE, MG_FORAGE, MG_FISH, MG_TREE, MG_ANIMAL, MG_AMBIENT, MG_KINDS };
#define MG_PLAYERS PLAYERS_MAX   // the starts a map has room for: every player's
#define MG_SPOTS 1024
#define MG_FORDS 256
#define MG_BLOBS 16
#define MG_CONTS 64        // continents at most: the archipelago's islands, the players' and the empty ones between
#define MG_RANGES 120             // mountain ranges at most (g->range: 1 .. MG_RANGES; the plateaus' after)
#define MG_PLATEAUS 64            // plateaus at most (MG_RANGES + 1 + which)
#define MG_LAKES 64
#define MG_OASES 64
#define MG_SWAMPS 32
#define MG_ISLES 64
// THE FEATURES BY THE LAND'S AREA (the player 2026-11-28, of the mountains on Titanic - "just a few mountains strips
// here and there, spread thin over the larger map" - and: "rules based on map area is just the sane way to do this"):
// one of each per so many tiles of land (corners inside it once the land is made), a crest line's tile of a mountain
// range per MG_LAND_CREST, the islands per so many tiles of the map. Until then counts of 2 + n/100 ranges, 1 + n/110
// lakes ... grew with the side alone and stopped at 15 ranges, 12 lakes, 16 islands: a Titanic map (1000 tiles, 5.2
// times Gigantic's land) had 12 ranges no longer than Gigantic's 6. The numbers are Gigantic's counts before (440
// tiles, some 44000 of land); the capes, bays and fjords stay by the side: a coast grows with it.
#define MG_LAND_CREST 120.0f      // land tiles a tile of ranges' crest line (one per 103 on 116 - 440 tiles before -
                                  // 29, 89 - 120, 367 - 548 tiles of it -; the last range goes past it by half of one)
#define MG_LAND_LAKE 8800.0f      // (5)
#define MG_LAND_OASIS 14700.0f    // (3)
#define MG_LAND_SWAMP 22000.0f    // (2)
#define MG_MAP_ISLE 25800.0f      // tiles of the map an island (7.5)
// a blob of a shape (mg_blobs_in): its middle, its axis (du, dv), its half lengths a along it and b across; a bite
// is cut out of the others
struct mg_blob { float u, v, du, dv, a, b; int bite; };
struct mg {
    ee_map *map;              // the game's new map; NULL: a preview (mapgen_preview) - the generator's own arrays alone
    ee_player *world;
    int n, m;                 // tiles a side, corners a side
    uint32_t rng, seed;
    float *f;                 // [corner] how far inside the land (tiles; below 0: that far out in the water)
    float *fc;                // [corner] f without the islands: the continents' (the sea's bed by them, mg_heights)
    float *f0;                // [corner] f before the fjords: the mountains' fade by the shore (they stand up to a fjord's walls)
    float *fd;                // [corner] how far from a fjord's water (tiles; 99: none near): its walls and high ground (mg_heights)
    float *h;                 // [corner] its height in height steps (below 0: under the water)
    float *mt;                // [corner] the mountains' height there (steps; 0: none) - over the ground the range stands on (mb)
    float *mb;                // [corner] the ground that range stands on: the plateau's height under its crest (steps; mg_range)
    float *foot;              // [corner] 0 .. 1 how near a range's foot is (its foothills; 0: 12 tiles and more beyond it)
    float *plat;              // [corner] a plateau's height there (steps; 0: none)
    float *hl;                // [corner] a hill land's height there (steps; 0: none) - a layer of its own (mg_hill_lands)
    float *bare;              // [corner] its height without what the hill lands add (mg_heights; a valley lowers the ground towards it: mg_hill_cut)
    float *fjord;             // [corner] 0 .. 1 a fjord's shore: rocky whatever the coast's noise says
    uint8_t *range;           // [corner] which range's that is, from 1, or MG_RANGES + 1 + which plateau's - the one on top (mg_heights; 0: none)
    uint8_t *pid;             // [corner] which plateau's, MG_RANGES + 1 + which (0: none) - the layer's own
    int8_t range_cliffs[MG_RANGES + MG_PLATEAUS];   // a range's and a plateau's cliff type (CLIFFS_*): one for the whole of it
    uint8_t *used;            // [tile] taken: a start's yard, a river's bank, a mine, a tree; 2: a ford's gravel
    uint8_t *clim;            // [tile] its biome (k_mg_biome)
    uint8_t *marsh;           // [tile] water: 2 the sea's, 1 a river's or a pond's all under water and not frozen (marsh), 0 other inland water
    uint8_t *kind;            // [tile] a preview's tile kinds (MG_K_*: the game's rules, mg_kinds) - the game's map has its own
    int16_t *tex;             // [tile] its ground texture
    uint8_t *obj;             // [tile] the object made there: its kind (MG_GOLD ...) + 1, 0 none (what a start has near it; a preview's picture)
    uint8_t *rock;            // [tile] a preview's cliff texture there: its cliff type + 1, 0 none (mg_cliff_run)
    float *z;                 // [corner] the heights handed to the game's map (tiles)
    float half;               // n / 2: u and v reach that far
    int np;                   // the players that play
    int sx[MG_PLAYERS], sy[MG_PLAYERS];   // their starts (a tile corner: the Capitol's middle)
    int placed;               // the starts placed: 0 until the land is made (mg_starts), then np
    int start_how[5];         // the starts placed at each of mg_starts' levels (0: where it looked first ... 4: forced)
    int topped[6];            // what the starts' own gave them beyond the map's near them: forage, gold, iron, stone, forests, herds
    int started[5];           // the players' starts by how they began (MG_START_*: a Capitol where the others found no place)
    int short_own[6];        // the starts' own not laid even in THE PILE: forage, gold, iron, stone, groves, herds (mg_starts_own)
    int piled[6];            // the starts' own laid in THE PILE by the Capitol: forage, gold, iron, stone, groves, herds
    struct { int x, y; } spot[MG_SPOTS];  // the mines', forests' and herds' places: kept apart from each other
    int nspot;
    int tex_land[MG_BIOMES][5], tex_beach[MG_BIOMES], tex_res[MG_BIOMES], tex_wood[MG_BIOMES], tex_shore[MG_BIOMES], tex_deep, tex_inland, tex_pebbles, tex_space;
    int tree[MG_BIOMES][6], ntree[MG_BIOMES], grove[MG_BIOMES][6], ngrove[MG_BIOMES], animal[MG_BIOMES][4], nanimal[MG_BIOMES];   // the biomes' types the data has
    int wood[3][6], nwood[3], wood_made[3];   // a by_warmth biome's forests: spruce, mixed, maple; how many of each
    struct { int x, y, r; float size; int nb; struct mg_blob b[4]; } lake[MG_LAKES];   // the lakes: middle, reach (tiles), size and shape (mg_small_shape)
    struct { int x, y, r, area, parent; float rr, high, base; uint32_t sd; } plateau[MG_PLATEAUS];   // the plateaus and their tiers: middle, radius, tiles on top,
                                                     // the one it stands on (-1: the plain), height over its base (that one's top), its outline's seed
    int plateaus;
    int hill_share;           // the land's percent under hill lands (mg_hill_lands: of the land 6 tiles inside the shore)
    int islands, bays, capes, fjords;
    struct { float at, al, ra, rb; int moon; } body[4];   // the planet layouts' bodies (mg_layout): middle and reach across and along (of half)
    int bodies, moon_mines;
    float lat_lo, lat_hi;     // the land's northmost and southmost (u of half, mg_steps): the climate zones' ends (mg_temp)
    struct { int x, y; float r, reach; int nb; struct mg_blob b[4];
             int tie; float ax, ay, bx, by, w; } isle[MG_ISLES];   // the islands: middle, size, reach (tiles) and shape (mg_small_shape); a coastal one's bank (mg_bank)
    int ties, ties_waded;     // the coastal islands, and those a walker from their bank's shore end reaches (mg_afoot)
    int feet;                 // cliffs' feet raised out of the water (mg_cliff_feet)
    uint32_t rng_shape;       // the shapes' own draws (mg_own_rnd): the map's draws stay as they were
    int afoot;                // 1: a walker from a start reaches the other continent's (0: the sea parts them)
    int cut;                  // starts a walker from its continent's first start does not reach
    int walked, walkable;     // land tiles (no cliffs) reached on foot from the starts, and all there are
    int fords_ok, mended;     // the fords that are laid and to wade; those of them laid for a start or land cut off (mg_afoot)
    int ramps;                // ramps cut to land cut off by cliffs - a plateau's top (mg_ramp_way)
    int shut;                 // objects not put: one would have shut a way (mg_shuts)
    int left, left_tiles;     // pieces of land cut off (40 tiles and more) the last look found no way to, their tiles (mg_afoot)
    struct { int x, y, r; } oasis[MG_OASES], swamp[MG_SWAMPS];   // the deserts' ponds, the hot wet south's swamps
    int oases, swamps;
    struct { float x, y, w, ax, ay; } ford[MG_FORDS];   // the rivers' fords, laid once all water is dug (x under 0: not laid), w its river's half-width, ax ay across it (a unit)
    int crest;                // the ranges' crest lines' tiles so far (mg_range)
    int creeks;               // creek ways above the rivers (mg_rivers: of MG_RS tiles each)
    int gullies, rim_gullies; // mg_erosion's: the ranges', the plateaus' rims'
    struct { float x[24], y[24]; int n; } ftail[16];   // a fjord's way on past its water: a creek, then a gully (mg_fjord_tails)
    int lakes, fords, deltas, joined, short_off, gorges;   // (mg_rivers: rivers turned into a bigger one beside them, short side rivers left out, ways cut through rock)
    int made[MG_KINDS], rivers, land, water, cliffs, forests, ranges, mountain, mountain_mines, types_missing, biome_tiles[MG_BIOMES];
    int clumps, clump_mines;  // mg_clump's: how many, and the mines in them
    // THE CONTINENTS (map_layout: mg_layout): each an ellipse in the layout's frame (its shape made within it and its
    // land nine tenths of it: mg_shapes), its middle across and its half
    // widths across and along in halves of the map (times the land option); the first `homes` of them the players'
    // (seat s on continent s % homes), the others nobody's. The sea's channel between two runs along at `chan` across
    // (tiles; chan_on 0: one continent, none)
    // (al: its middle along, the archipelago's islands' - the continents' 0)
    struct { float at, wide, len, al; } cont[MG_CONTS];
    struct mg_blob blob[MG_CONTS][MG_BLOBS];   // a continent's shape (mg_shapes)
    int blobs[MG_CONTS];
    float lift[MG_CONTS];   // added to a continent's shape: its land nine tenths of its ellipse's (mg_shapes)
    int nc, homes, chan_on;   // (chan_on 2: the archipelago's straits between every two islands - mg_isle_of)
    float chan;
    int turned;               // the layout's rotation made: quarters clockwise (map_rotation's, or the seed's for random)
    int ring;                 // the players round their continent, not along it (mg_layout)
    int shore_ramps;          // ramps cut from a start's ground down to the sea (mg_afoot)
    const uint8_t *reach;     // while a start's own are laid: the tiles its walk reaches (mg_starts_own) - mg_near counts, mg_ring picks only those
    float hole;               // the donut's inner sea: its radius, a share of the continent's (0: none; mg_hole)
    int dry;                  // the land map and the lakes map: no sea (mg_land, mg_steps)
    float dig_top;            // the highest ground on the map while a repair digs (mg_afoot, mg_pass_dig)
    int lakeland;             // the lakes map: large lakes, the rivers' ends (mg_lake, mg_rivers)
    int new_forests;              // the New World's own beyond the land's (old_new_world: mg_objects)
    struct mg_opt {           // [random_map] as numbers (mg_options); "normal" a factor of exactly 1, a shift of 0: the map as before
        int lay;              // the layout: MG_L_*
        int rot;              // its rotation: quarters clockwise 0 .. 3, -1 random (from the seed: g->turned)
        int ns;               // the layout's frame: 0 the continents west and east (along them u), 1 north and south (along them v)
        float land;           // the continents' size
        float temp, wet;      // added to the temperature and the moisture (their bands: -0.3 / 0.3, 0.4 / 0.6)
        float temp_spread, wet_spread;   // a factor on their variation over the map (the zones and the noise): 1 all of it
        int zones;            // where it is cold and where hot: MG_ZONES_*
        float biome;          // a factor on the temperature's and the moisture's noise frequency: under 1 larger patches
        float lake_share;         // the lakes map: the map's share under its lakes (by its land size)
        float mountains, rivers, lakes, islands, fjords, erosion, forests, mines, forage;   // factors on how many
        float peak, mwide;        // the ranges' height and width: factors (map_mountain_size)
        float plateaus;           // a factor on the land under them (map_plateaus)
        float psize, pshare;      // their largest radius: a share of the map's side, and the land's share under them (map_plateau_size)
        int tiers;                // a plateau's tiers at most (map_plateau_tiers)
        float hills;              // a factor on the land under hill lands (map_hills)
        float hhigh, hwide;       // the hills' height and width: factors (map_hill_size)
        int forest_tiles[MG_BIOMES], size_lo[MG_BIOMES], size_hi[MG_BIOMES];   // a biome's forests by the rain's say (mg_forest_rain)
        int trees_of[MG_BIOMES];  // the biome whose trees grow in a biome's forests (even: a dry one's its band's middle's)
        int start_own[6];         // what a start gets of its own: forage patches, gold, iron, stone mines, herds,
                                  // forests (the grove the first) - 0 .. 10 each (map_start_*, mg_starts_own)
        int start;                // how a player begins (map_start: MG_START_*, mapgen_make)
        int citizens;             // ... with how many citizens: 0 the game's count for each (map_start_citizens' per_player)
        int houses;               // ... TOWN: the Houses whose morale a Capitol takes in the game's variant (its setup's)
        float forest_f;           // the forests' size's factor (map_forest_size): the forests' draws 1 / it as many
        int mp;               // a multiplayer game: the host's options (none came: the defaults)
        int from;             // MG_FROM_*: whose they are
        int v[MG_OPTS];       // the choices, [random_map]'s order
    } opt;
};
internal uint32_t mg_next(struct mg *g) {
    uint32_t x = g->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return g->rng = x;
}
internal float mg_rnd(struct mg *g) { return (float)(mg_next(g) >> 8) * (1.0f / 16777216.0f); }          // 0 .. 1
internal int mg_int(struct mg *g, int lo, int hi) { return lo + (int)(mg_next(g) % (uint32_t)(hi - lo + 1)); }   // lo .. hi
// how many of a thing: the map's count of it times an option's factor (1: the count itself, not through a float)
internal int mg_amount(int base, float f) { return f == 1.0f ? base : (int)((float)base * f + 0.5f); }
// a count of a feature from its share of the map (MG_LAND_*): the whole of it, and one more by a draw for the rest - a
// small map's 0.3 of a plateau one now and then, not never
internal int mg_count(struct mg *g, float amount) {
    int whole = (int)amount;
    return whole + (mg_rnd(g) < amount - (float)whole);
}
// THE OPTIONS ([random_map], dll_cs/settings/random_map.cs) as the steps use them: this PC's own, in a multiplayer
// game the host's (g_mg_host: its Start sent them) - none came (a host whose mod has no step 4, the type chosen
// otherwise than by the lobby's list): the defaults, as on every other PC then.
enum { MG_FROM_OWN, MG_FROM_HOST, MG_FROM_DEFAULTS };
enum { MG_ZONES_NORTH_SOUTH, MG_ZONES_POLES, MG_ZONES_MIXED };   // [random_map] map_climate_zones (mg_temp)
enum { MG_L_TWO, MG_L_ONE, MG_L_NEW_WORLD, MG_L_DONUT, MG_L_ARCHIPELAGO, MG_L_LAND, MG_L_LAKES, MG_L_PLANETS, MG_L_NEW_PLANET };   // [random_map] map_layout (mg_layout; New Planet not a choice for now: random_map.cs)
// AN OPTION THAT DOES NOTHING for the others' choices (the player 2026-12-02: "steps that wont do anething on the current
// layout shoudl be grayed out"): the land maps' sea's (islands, fjords), their lakes (the lakes map's by its land size),
// Landlocked's rivers and land size (the whole map is land), and an option of a feature chosen none (a plateau's size and tiers, the hills' and
// the mountains' sizes, the forests' rain and size; the fjords without a range: mg_fjords). v: every option's choice,
// [random_map]'s order (its row's index); row: the one asked about -> 1 it does nothing (the map options' screen greys it)
#define MG_V(key) v[SETTING_##key - MG_OPT_FIRST]
internal int mg_opt_idle(const int *v, int row) {
    int lay = MG_V(map_layout), dry = lay == MG_L_LAND || lay == MG_L_LAKES, k = MG_OPT_FIRST + row;
    if (dry && (k == SETTING_map_islands || k == SETTING_map_fjords || k == SETTING_map_lakes)) return 1;
    if ((lay == MG_L_PLANETS || lay == MG_L_NEW_PLANET) && (k == SETTING_map_islands || k == SETTING_map_fjords)) return 1;
    if (lay == MG_L_LAND && (k == SETTING_map_rivers || k == SETTING_map_land)) return 1;
    if (MG_V(map_plateaus) == 0 && (k == SETTING_map_plateau_size || k == SETTING_map_plateau_tiers)) return 1;
    if (MG_V(map_hills) == 0 && k == SETTING_map_hill_size) return 1;
    if (MG_V(map_mountains) == 0 && (k == SETTING_map_mountain_size || k == SETTING_map_fjords)) return 1;
    if (MG_V(map_forests) == 0 && (k == SETTING_map_forest_rain || k == SETTING_map_forest_size)) return 1;
    return 0;
}
#undef MG_V
// THE LAYOUTS (the player 2026-11-26: "Two Continents WE ... and Two Continents NS"; 2026-11-27 of the ones I proposed:
// "do one continent first, then old and new world"). Two continents: 0.42 of the half wide, 0.85 long, their middles
// half the half off the map's middle, the channel between. One continent: 0.8 wide, 0.85 long in the middle (as much
// land as the two have, no channel), the players round it. Old and New World: all players on the Old World, a strip
// along one side, the New World across the channel some three quarters of the land, richer (mg_objects), nobody's at
// the start: a place to settle by sea. The two 0.16 of the half apart as the two continents are.
// THE ROTATION (map_rotation; the player 2026-11-27: "two continents are already 2 layouts, new and old world could
// be expanded into 4 to get every direction - maybe we need a layout rotation modifier?"): the layout turned by
// quarters clockwise, the first continent (seat 0's, the Old World) west, north, east, south - the frame north and
// south for 90 and 270 degrees (mg_along, mg_across), the continents on the other side of the middle for 180 and 270;
// random: a quarter from two bits of the seed (the map's draws stay as they are). The weather keeps the map's north.
// THE DONUT (the player 2026-11-30: "expanding on what we have, how about a donut layout?"): one continent as round as
// it is long, 0.85 of the half each way, round an inner sea of 0.45 of its radius (mg_hole) - the players round the
// ring between the two seas, the inner sea for whoever holds its shores (islands may come up in it as in any sea)
// THE ARCHIPELAGO (the player 2026-11-30: "lest do Archipelago"): an island for each player and 0 - 3 empty ones
// between every two, round a ring of 0.55 of the half, each a warped ellipse (mg_shape) of 0.46 of the way to its neighbour's middle,
// 0.42 of the half at most; a strait between every two (mg_isle_of: deep in its middle as the channel - apart on
// foot), the small islands (map_islands) about them as on any map. Teams on neighbouring islands (mg_seats).
// THE LAND MAP (the player 2026-12-01: "the land map really has just no water features"; rivers kept for a lakes map):
// the whole map one land to its side, no sea, lake, river, oasis or swamp - no capes, bays, islands, fjords. The
// players round it as on one continent (the ring 0.6 of 0.85 of the half out, whatever the land option); the ranges,
// plateaus, hills, climate and the rest as on any map. A start reaches every other's on foot (mg_afoot), no shore asked.
// THE LAKES MAP (the player 2026-12-01: "now lets do the lakes map"): the land map with lakes until the land size's
// share of the map is under them (opt.lake_share; the lakes option does nothing - the player 2026-12-02: "we alredy hav
// the land(share) setting that would fit well here"), larger and closer together the more it is, the rivers ending in them (no sea for them to reach: mg_rivers), the
// oases and swamps as on any map.
// THE PLANETS (Art of Conquest's; the player 2026-12-03: "a map with 2 planets, one earthlike and one alien, both cut by
// water into two continents", "bothy layouts would be intresting, basiclya new world and two continents blown to
// planitary sscale"): two planets in space, each rim round and jagged by a fine noise, land out to the rim (a Space Dock
// stands half on land, half in space), cut by a sea across its middle - its middle line wound by a noise, the land
// option its width. new_planet: side by side, each an ellipse 0.44 of the half across and 0.9 along, the players all on
// the first planet's two continents, the other nobody's (mg_wild). planets (the player's drawing 2026-12-03: "pink the
// two main planets, green their moons"): two discs the map's side cuts through, off the middle line in opposite ways,
// a moon for each in the corner that leaves - the whole the same turned half round, mirrored by a draw, the moons a
// little along their orbits by one -, the players by turns on the planets' continents; larger planets for more
// players. A moon: bare alien rock, nobody's, its mines its worth (mg_moon_mines).
// The engine: a tile's kind follows its texture, "Space" is kind 12 (docs/engine-notes.md "Space") - but a tile under
// the water's level is water whatever it is given: the space lies over it (mg_space_keep). The sea runs out to the rim,
// deep to its last tile: nothing walks round its end. In a game without space (the 2017 update) two continents and
// the New World.
// the cosine (and *sn the sine) of a turn x (0 .. 2.1) by their series: the same on every PC (a multiplayer game's
// maps), no run time library's sine
internal float mg_turn_of(float x, float *sn) {
    float c = 1, s = x, tc = 1, ts = x, xx = x * x;
    for (int k = 1; k <= 10; k++) {
        tc *= -xx / (float)((2 * k - 1) * (2 * k)); c += tc;
        ts *= -xx / (float)((2 * k) * (2 * k + 1)); s += ts;
    }
    if (sn) *sn = s;
    return c;
}
// a draw 0 .. 1 of the seed's for a place k: a hash, the map's other draws (g->rng) untouched
internal float mg_hash01(uint32_t seed, int k) {
    uint32_t h = (seed + 0x9E3779B9u * (uint32_t)(k + 1)) * 0x85EBCA6Bu;
    h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return (float)(h >> 8) * (1.0f / 16777216.0f);
}
internal int mg_space_here(void) { return build_is("aoc"); }   // (the check program's and the settings window's: no game)
internal void mg_layout(struct mg *g) {
    int l = (unsigned)g->opt.lay <= MG_L_NEW_PLANET ? g->opt.lay : MG_L_TWO;
    if (l >= MG_L_PLANETS && !mg_space_here()) l = l == MG_L_PLANETS ? MG_L_TWO : MG_L_NEW_WORLD;
    int r = g->opt.rot >= 0 && g->opt.rot < 4 ? g->opt.rot : (int)((g->seed >> 5) & 3);
    float s = r >= 2 ? -1.0f : 1.0f;   // (a sign on the continents' places across: 1 the first west or north)
    g->opt.ns = r & 1;
    g->turned = r;
    g->hole = 0;
    g->lakeland = l == MG_L_LAKES;
    if (g->lakeland) l = MG_L_LAND;
    g->dry = l == MG_L_LAND;
    memset(g->cont, 0, sizeof g->cont);
    if (l == MG_L_ARCHIPELAGO) {
        // empty islands between every two players' (the player 2026-11-30: "every 1, 2, 3 etc empty islands sit
        // between each player ... atleast 3 islands"): as many as keep an island 18 tiles in radius at least - by the
        // map's size, the land's and the players' -, 3 at most between two, at least so many that there are 3 islands
        int np = g->np < 1 ? 1 : g->np, e = np >= 3 ? 0 : np == 2 ? 1 : 2, all = np * (1 + e);
        for (int t = e + 1; t <= 3 && np * (1 + t) <= MG_CONTS; t++) {
            float x = 6.2831853f / (float)(np * (1 + t)), cs = mg_turn_of(x, NULL);
            float rad = fminf(0.42f, 0.46f * 2 * 0.55f * sqrtf(fmaxf(0, (1 - cs) * 0.5f)));   // (the gap: 2 r sin of half the turn)
            if (rad * g->half * g->opt.land / 1.41f < 18) break;   // (12 crammed them: gigantic with 4 players got 3 between two - the player 2026-11-30: "for 4 player it should alredy drop to 2, to allow the islands to brethe")
            e = t;
        }
        all = np * (1 + e);
        float sn1, cs1 = mg_turn_of(6.2831853f / (float)all, &sn1), c = s, sn = 0;   // (cos, sin of the way from the middle: turned by the one turn)
        float gap = 2 * 0.55f * sqrtf(fmaxf(0, (1 - cs1) * 0.5f)), rad = fminf(0.42f, 0.46f * gap);
        g->nc = all; g->homes = np; g->chan_on = 2; g->chan = 0;
        for (int t = 0, empty = np; t < all; t++) {
            int i = t % (1 + e) ? empty++ : t / (1 + e);   // (the players' islands 0 .. np - 1, every (1 + e)-th round the ring)
            // each pushed in or out off the ring by a draw of the seed's (the player 2026-11-30: "push the empty island
            // randomly in or outwads ... look more natural and give the island more space ... maybe even not jsut
            // empty islands"): an empty one up to 0.15 of the half, a player's 0.07 (their starts as fair as before),
            // kept 0.08 inside the map's side
            float push = (2 * mg_hash01(g->seed, t) - 1) * (i < np ? 0.07f : 0.15f);
            float ring = fminf(0.55f + push, 0.92f - rad);
            g->cont[i].at = ring * c; g->cont[i].al = ring * sn; g->cont[i].wide = g->cont[i].len = rad;
            float nc = c * cs1 - sn * sn1; sn = sn * cs1 + c * sn1; c = nc;
        }
        // THE OPEN SEA's islands (the player 2026-11-30: "lots of emty water, maybe inner and outer rings with a low
        // island densithy?"): empty ones 0.6 of the ring's size (0.14 of the half at most) - an inner ring in the
        // middle, one for each 6 of the ring's (one at least, 4 at most) at 0.22 of the half, turned by a draw; and the
        // map's four corners, each by a draw of 6 in 10
        float small = fminf(0.6f * rad, 0.14f);
        int inner = all / 6 < 1 ? 1 : all / 6 > 4 ? 4 : all / 6;
        float isn, ics = mg_turn_of(6.2831853f / (float)inner > 2.1f ? 2.1f : 6.2831853f / (float)inner, &isn), a0 = 2.1f * mg_hash01(g->seed, 100);
        float ac0, as0;
        ac0 = mg_turn_of(a0, &as0);
        if (inner == 2) { ics = -1; isn = 0; }   // (half a turn: past the series' 2.1)
        if (inner == 1) { ics = 1; isn = 0; }
        for (int q = 0; q < inner && g->nc < MG_CONTS; q++, g->nc++) {
            g->cont[g->nc].at = (0.22f - (inner == 1 ? 0.22f : 0)) * ac0; g->cont[g->nc].al = (0.22f - (inner == 1 ? 0.22f : 0)) * as0;
            g->cont[g->nc].wide = g->cont[g->nc].len = small;
            float nc = ac0 * ics - as0 * isn; as0 = as0 * ics + ac0 * isn; ac0 = nc;
        }
        for (int q = 0; q < 4 && g->nc < MG_CONTS; q++) {
            if (mg_hash01(g->seed, 200 + q) >= 0.6f) continue;
            float cu = q & 1 ? 0.8f : -0.8f, cv = q & 2 ? 0.8f : -0.8f, j = 0.06f * (2 * mg_hash01(g->seed, 300 + q) - 1);
            g->cont[g->nc].at = cv - (cv > 0 ? 1 : -1) * (fabsf(j) + small * 0.5f); g->cont[g->nc].al = cu - (cu > 0 ? 1 : -1) * (j + 0.06f + small * 0.5f);
            g->cont[g->nc].wide = g->cont[g->nc].len = small;
            g->nc++;
        }
        g->ring = 0;
        return;
    } else if (l >= MG_L_PLANETS) {
        // (continent k: planet k & 1 or k >> 1 - by turns on the planets, or the first planet's two first)
        g->nc = 4; g->homes = l == MG_L_PLANETS ? 4 : 2; g->chan_on = 3; g->chan = 0; g->ring = 0;
        for (int k = 0; k < 4; k++) {
            int planet = g->homes == 4 ? k & 1 : k >> 1, half = g->homes == 4 ? k >> 1 : k & 1;
            g->cont[k].at = (planet ? 0.5f : -0.5f) * s; g->cont[k].al = half ? 0.45f : -0.45f;
            g->cont[k].wide = 0.4f / g->opt.land; g->cont[k].len = 0.36f / g->opt.land;   // (the places' frame, the map's: mg_starts multiplies by the land option)
        }
        g->bodies = 2;
        for (int p = 0; p < 2; p++) {
            g->body[p].at = (p ? 0.5f : -0.5f) * s; g->body[p].al = 0;
            g->body[p].ra = 0.44f; g->body[p].rb = 0.9f; g->body[p].moon = 0;
        }
        if (l != MG_L_PLANETS) return;
        // the discs by the drawing, in shares of the half: middles 0.9 across and 0.22 along, their moons 1.15 off them.
        // A moon 0.2 in radius, a small map's 12 tiles at least (0.26 at most: its rim 6 tiles inside the map's side)
        int more = g->np < 2 ? 0 : g->np > 7 ? 5 : g->np - 2;
        float ra = 0.72f + 0.012f * (float)more, rm = fminf(0.26f, fmaxf(0.2f, 17.0f / g->half)), m = mg_hash01(g->seed, 400) < 0.5f ? -1.0f : 1.0f;
        float os, oc = mg_turn_of(0.1f * mg_hash01(g->seed, 401), &os);
        float mat = 0.9f - (0.63f * oc + 0.96f * os), mal = fminf(0.96f * oc - 0.63f * os - 0.22f, 0.95f - rm);
        g->bodies = 4;
        for (int p = 0; p < 2; p++) {
            float sg = p ? 1.0f : -1.0f;
            g->body[p].at = 0.9f * sg * s; g->body[p].al = -0.22f * sg * m; g->body[p].ra = g->body[p].rb = ra;
            g->body[p + 2].at = mat * sg * s; g->body[p + 2].al = mal * sg * m; g->body[p + 2].ra = g->body[p + 2].rb = rm;
            g->body[p + 2].moon = 1;
        }
        for (int k = 0; k < 4; k++) {
            g->cont[k].at = (k & 1 ? 0.6f : -0.6f) * s; g->cont[k].al = g->body[k & 1].al + ((k >> 1) != (k & 1) ? 0.38f : -0.38f);
            g->cont[k].wide = 0.36f / g->opt.land; g->cont[k].len = 0.3f / g->opt.land;
        }
        return;
    } else if (l == MG_L_ONE || l == MG_L_DONUT || l == MG_L_LAND) {
        g->nc = g->homes = 1; g->chan_on = 0; g->chan = 0;
        g->cont[0].at = 0; g->cont[0].wide = l == MG_L_DONUT || l == MG_L_LAND ? 0.85f : 0.8f; g->cont[0].len = 0.85f;
        if (l == MG_L_LAND) { g->cont[0].wide /= g->opt.land; g->cont[0].len /= g->opt.land; }   // (the ring's places: the map's, not the land option's)
        if (l == MG_L_DONUT) g->hole = 0.45f;
    } else if (l == MG_L_NEW_WORLD) {
        // the Old World a strip along the map's side, 0.2 of the half wide, from 0.88 of the half out; 0.16 of
        // channel; the New World the rest to the far side's 0.88 - three quarters of the land (the player 2026-11-27:
        // "the new world should at least get 3/4 of the map"; a third larger than the Old World was "very similar
        // to two continents still"; widened for many players it was so again) - on every size: on 116 tiles four
        // players don't fit the strip (two starts in four forced, 210 tiles with five none), and that is the small
        // map's and the player count's, not the layout's to give up its shape for (the player: "not every map size
        // has to work for every player count")
        float ow = 0.2f, oat = -0.88f + ow, from = oat + ow + 0.16f;
        g->nc = 2; g->homes = 1; g->chan_on = 1; g->chan = (oat + ow + 0.08f) * s * g->half;
        g->cont[0].at = oat * s; g->cont[0].wide = ow; g->cont[0].len = 0.88f;
        g->cont[1].at = (from + 0.88f) * 0.5f * s; g->cont[1].wide = (0.88f - from) * 0.5f; g->cont[1].len = 0.92f;
    } else {
        g->nc = g->homes = 2; g->chan_on = 1; g->chan = 0;
        g->cont[0].at = -0.5f * s; g->cont[1].at = 0.5f * s;
        g->cont[0].wide = g->cont[1].wide = 0.42f; g->cont[0].len = g->cont[1].len = 0.85f;
    }
    // the players round their one continent when it is about as wide as long (one_continent), else along it by turns
    // on either side of its middle line as on two continents (the Old World's strip: round it, two would sit right
    // across from each other)
    g->ring = g->homes == 1 && g->cont[0].len < 1.5f * g->cont[0].wide;
}
internal int mg_humans(const ee_setup *setup) {   // the humans' slots (1 this PC's or a seated player's, 2 a network one's)
    int humans = 0;
    for (int k = 0; setup && k < (int)setup_slots(); k++) { int t = setup_slot_get_type(setup_slot_at(setup, k)); humans += t == 1 || t == 2; }
    return humans;
}
// THE FORESTS AND THE RAIN ([random_map] map_forest_rain; the player 2026-11-28: "we should go back on dry having
// nearly no trees ... or make how much rain influences trees another setting"; moderate the default and the band's
// middle trees on even, his picks): a biome's share of land under trees, its forests' size over the land per forest
// (k_mg_biome), went from 0.7 % in the dry biomes to 24 - 31 % in the wet ones of a band, some 1 : 40 by the table
// (made: 1 - 2 % against 13 - 20 % - the starts' own forests, and the wet ones' run out of room). strong: as the
// table has it. even: each biome its band's mean share by the table - its middle's forest size, as often as that
// needs -, a dry biome's forests of its middle's trees (no dead woods): made 8 - 14 % in every biome, 10 % of all
// the land against strong's 7. moderate: half way between on the products' scale - size and land per forest each
// the root of the biome's times even's: made 3 - 5 % in the dry biomes, 10 - 14 % in the wet, 7.5 % of all
// (three seeds on a map of 600 tiles). THE FORESTS' SIZE ([random_map] map_forest_size; the player 2026-11-28, with
// the dialog's groups: "we also could add a size option"): a forest's tiles and the land per forest both times 0.5,
// 1, 2 - as much land under trees, in more small forests or fewer large ones (normal: the maps as before).
// a biome's forests at moderate (how 1) or even (2): mg_forest_rain
internal void mg_forest_rain_of(struct mg *g, int b, const struct mg_biome *k, const struct mg_biome *mid, int how) {
    float share = 0;   // the band's mean share
    for (int r = 0; r < 3; r++) {
        const struct mg_biome *o = &k_mg_biome[b / 3 * 3 + r];
        share += (float)(o->size_lo + o->size_hi) * 0.5f / (float)o->forest_tiles / 3;
    }
    float size = (float)(k->size_lo + k->size_hi) * 0.5f, even_size = (float)(mid->size_lo + mid->size_hi) * 0.5f;
    float tiles = (float)k->forest_tiles, even_tiles = even_size / share;
    float f = how == 2 ? even_size / size : sqrtf(even_size / size);   // the forests' size, by its factor
    tiles = how == 2 ? even_tiles : sqrtf(tiles * even_tiles);
    if (how == 2) { g->opt.size_lo[b] = mid->size_lo; g->opt.size_hi[b] = mid->size_hi; }
    else {
        g->opt.size_lo[b] = (int)((float)k->size_lo * f + 0.5f);
        g->opt.size_hi[b] = (int)((float)k->size_hi * f + 0.5f);
    }
    g->opt.forest_tiles[b] = (int)(tiles + 0.5f);
}
#define MG_FOREST_MAX 120   // a forest's tiles at most (mg_forest)
internal void mg_forest_rain(struct mg *g, int how, float size_f) {
    g->opt.forest_f = size_f;
    for (int b = 0; b < MG_BIOMES; b++) {
        int band = b < MG_MOON_BIOME;   // (the moon's in no band of three: as the table has it)
        const struct mg_biome *k = &k_mg_biome[b], *mid = &k_mg_biome[band ? b / 3 * 3 + 1 : b];
        g->opt.trees_of[b] = band && how == 2 && b % 3 == 0 ? b + 1 : b;
        if (!how || !band) { g->opt.forest_tiles[b] = k->forest_tiles; g->opt.size_lo[b] = k->size_lo; g->opt.size_hi[b] = k->size_hi; }
        else mg_forest_rain_of(g, b, k, mid, how);
        if (size_f != 1) {
            g->opt.size_lo[b] = (int)((float)g->opt.size_lo[b] * size_f + 0.5f);
            g->opt.size_hi[b] = (int)((float)g->opt.size_hi[b] * size_f + 0.5f);
            g->opt.forest_tiles[b] = (int)((float)g->opt.forest_tiles[b] * size_f + 0.5f);
        }
        if (g->opt.size_lo[b] < 1) g->opt.size_lo[b] = 1;
        if (g->opt.size_hi[b] < g->opt.size_lo[b]) g->opt.size_hi[b] = g->opt.size_lo[b];
        if (g->opt.size_hi[b] > MG_FOREST_MAX) g->opt.size_hi[b] = MG_FOREST_MAX;
    }
}
// more than one human in the setup, or this PC joined: multiplayer (the host of a single-player game is a server too)
internal int mg_multiplayer(const ee_setup *setup) { return mg_humans(setup) > 1 || net_joined(); }
// want: a preview's choices ([random_map]'s order), NULL g_set's or the host's
internal void mg_options(struct mg *g, const ee_setup *setup, const int *want) {
    static const float amount[6] = { 0, 0.25f, 0.5f, 1, 2, 3 }, land[5] = { 0.6f, 0.8f, 1, 1.12f, 1.3f };   // (amount: none, very few .. lots)
    // THE CLIMATE'S AND THE RAIN'S RANGE (the player 2026-11-28: "full (what we have now), half (when selecting cold it
    // would only reach temperate), none (basically only the selected climate zone)"): the variation over the map - the
    // zones' gradient and the noise, not a mountain's cold, the water's and the rain shadow's wet - times 1, 0.5, 0,
    // and the choice's shift the further into its band the narrower: cold at narrow from -1.15 to 0.15 (temperate at
    // most). Uniform none at all (the player, of a leftover 0.2 first: "remove the small remaining randomness from
    // uniform. cool & uniform just replicates cold & narrow right now"): one temperature all over, cold and hot deep
    // in their bands, cool and warm the temperate band's cool and warm side (-0.2, 0.2: spruce or maple woods, snow on
    // the mountains from 6.4 or 12 steps up against normal's 9.3 - mg_biomes, mg_forest; GC_COOL_FROM); one moisture, the rain's five
    // told apart by the water's and the mountains' (0.22, 0.36, 0.5, 0.64, 0.78: arid medium only at the water's edge,
    // dry within 6 tiles of it, normal wet within 3, wet dry only in a deep rain shadow, lush not even there). Wide
    // (the player named them wide, narrow, uniform; first full, half, none): the maps as before.
    static const float temp[3][5] = { { -0.4f, -0.2f, 0, 0.2f, 0.4f }, { -0.5f, -0.25f, 0, 0.25f, 0.5f }, { -0.6f, -0.2f, 0, 0.2f, 0.6f } };
    static const float wet[3][5] = { { -0.2f, -0.1f, 0, 0.1f, 0.2f }, { -0.2f, -0.08f, 0.04f, 0.14f, 0.25f }, { -0.2f, -0.06f, 0.08f, 0.22f, 0.36f } };
    static const float spread[3] = { 1, 0.5f, 0 };
    // the noises' frequency, a patch's area by the square (the player 2026-11-28: "make huge the new normal and keep
    // tiny as it is, extrapolate the remaining 3 values"): normal the old huge, tiny the old tiny, even steps of 0.48
    // between - a twentieth, a quarter, once, four times, twenty times normal's area (mg_temp, mg_wet0)
    static const float biome[5] = { 4.4f, 2.1f, 1, 0.48f, 0.228f };
    struct settings s = g_set;
    g->opt.mp = mg_multiplayer(setup);
    g->opt.from = !g->opt.mp ? MG_FROM_OWN : g_mg_host.got ? MG_FROM_HOST : MG_FROM_DEFAULTS;
    for (int i = MG_OPT_FIRST; i <= MG_OPT_LAST; i++) {
        int *v = (int *)((uint8_t *)&s + k_settings[i].off);
        if (want) *v = want[i - MG_OPT_FIRST];
        else if (g->opt.from == MG_FROM_HOST) *v = g_mg_host.v[i - MG_OPT_FIRST];
        else if (g->opt.from == MG_FROM_DEFAULTS) setting_default(&k_settings[i], (uint8_t *)v);
        g->opt.v[i - MG_OPT_FIRST] = *v;
    }
#define MG_PICK(t, v) t[(unsigned)(v) < sizeof t / sizeof *t ? (unsigned)(v) : sizeof t / sizeof *t / 2]
    g->opt.lay = s.map_layout;
    g->opt.rot = s.map_rotation < 4 ? s.map_rotation : -1;   // (-1: random)
    g->opt.land = MG_PICK(land, s.map_land);
    static const float lake_share[5] = { 0.3f, 0.19f, 0.1f, 0.06f, 0.03f };   // (the lakes map's: tiny land .. huge)
    g->opt.lake_share = MG_PICK(lake_share, s.map_land);
    int tr = (unsigned)s.map_climate_range < 3 ? s.map_climate_range : 0, wr = (unsigned)s.map_rain_range < 3 ? s.map_rain_range : 0;
    g->opt.temp = MG_PICK(temp[tr], s.map_climate);
    g->opt.wet = MG_PICK(wet[wr], s.map_rain);
    g->opt.temp_spread = spread[tr];
    g->opt.wet_spread = spread[wr];
    g->opt.zones = (unsigned)s.map_climate_zones <= MG_ZONES_MIXED ? s.map_climate_zones : MG_ZONES_NORTH_SOUTH;
    g->opt.biome = MG_PICK(biome, s.map_biome_size);
    g->opt.mountains = MG_PICK(amount, s.map_mountains);
    // THE MOUNTAINS' SIZE (the player 2026-11-29, of higher mountains - the editor's brush stops at 40 steps, the
    // ground's heights are floats in the game and its saves: "sound like mountain size itself also should become a
    // setting"): small, normal (as before), large, huge - the crest's height and the flanks' width by these, so a
    // larger range is higher and wider, not only steeper (its foot as walkable); fewer of them the wider they are
    // (mg_steps: their crest lines' length by the width), the land they cover about the same
    static const float peak[4] = { 0.7f, 1, 1.85f, 2.4f }, mwide[4] = { 0.85f, 1, 1.4f, 1.7f };
    g->opt.peak = (unsigned)s.map_mountain_size < 4 ? peak[s.map_mountain_size] : 1;
    g->opt.mwide = (unsigned)s.map_mountain_size < 4 ? mwide[s.map_mountain_size] : 1;
    g->opt.rivers = MG_PICK(amount, s.map_rivers);
    g->opt.lakes = MG_PICK(amount, s.map_lakes);
    g->opt.islands = MG_PICK(amount, s.map_islands);
    g->opt.fjords = MG_PICK(amount, s.map_fjords);
    g->opt.plateaus = MG_PICK(amount, s.map_plateaus);
    // (small .. huge: the largest a plateau may be, and the land under them - a larger one needs the room: half a
    // continent is a quarter of the land)
    static const float psize[4] = { 0.04f, 0.1f, 0.18f, 0.3f }, pshare[4] = { 0.05f, 0.08f, 0.16f, 0.3f };
    g->opt.psize = (unsigned)s.map_plateau_size < 4 ? psize[s.map_plateau_size] : 0.1f;
    g->opt.pshare = (unsigned)s.map_plateau_size < 4 ? pshare[s.map_plateau_size] : 0.08f;
    g->opt.tiers = (unsigned)s.map_plateau_tiers < 3 ? 1 + s.map_plateau_tiers : 2;
    // THE HILL LANDS (the player 2026-11-30: "the last feature needed woul be hilllands ... they would also mix with the
    // 2 other terrain feature via max"): the land's share under them, and the hills' height and width together - as
    // steep at every size, only higher and wider (mg_hill_lands)
    g->opt.hills = MG_PICK(amount, s.map_hills);
    static const float hhigh[4] = { 0.6f, 1, 1.5f, 2 }, hwide[4] = { 0.7f, 1, 1.5f, 2 };
    g->opt.hhigh = (unsigned)s.map_hill_size < 4 ? hhigh[s.map_hill_size] : 1;
    g->opt.hwide = (unsigned)s.map_hill_size < 4 ? hwide[s.map_hill_size] : 1;
    g->opt.erosion = MG_PICK(amount, s.map_erosion);
    g->opt.forests = MG_PICK(amount, s.map_forests);
    // a start's own: map_start_resources' preset - the game's levels, all but nothing with a grove, two more forests and
    // a herd (as before the rows, 2026-11-29) -, custom the rows (the player 2026-11-30: "id like it back with an added
    // custom option")
    static const int preset[5][6] = { { 0, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 1, 3 }, { 2, 1, 1, 0, 1, 3 }, { 2, 2, 2, 1, 1, 3 }, { 2, 3, 3, 2, 1, 3 } };
    const int own[6] = { s.map_start_forage, s.map_start_gold, s.map_start_iron, s.map_start_stone, s.map_start_herds, s.map_start_forests };
    const int *from = (unsigned)s.map_start_resources < 5 ? preset[s.map_start_resources] : own;
    for (int k = 0; k < 6; k++) {   // (a host's byte: its row's range, as the file's is)
        const struct setting_row *r = &k_settings[SETTING_map_start_forage + k];
        g->opt.start_own[k] = from[k] < r->a ? r->a : from[k] > r->b ? r->b : from[k];
    }
    g->opt.start = (unsigned)s.map_start < 5 ? s.map_start : 0;
    const struct setting_row *cr = &k_settings[SETTING_map_start_citizens];   // (a host's byte: per_player 0, else its range)
    g->opt.houses = setup ? morale_houses(setup_get_variant(setup), 1) : 0;   // (the world's own variant is set after the map; a preview has no game)
    g->opt.citizens = s.map_start_citizens <= 0 ? 0 : s.map_start_citizens < cr->a ? cr->a : s.map_start_citizens > cr->b ? cr->b : s.map_start_citizens;
    static const float forest_size[3] = { 0.5f, 1, 2 };
    mg_forest_rain(g, (unsigned)s.map_forest_rain < 3 ? s.map_forest_rain : 1, MG_PICK(forest_size, s.map_forest_size));
    // the mines half the other amounts' (the player 2026-11-29: "lets shift the mines few as the new normal"): Normal
    // lays what Few laid, Many what Normal did - the land's and the mountains' feet's; a plateau's gold mine stays
    g->opt.mines = 0.5f * MG_PICK(amount, s.map_mines);
    g->opt.forage = MG_PICK(amount, s.map_forage);
    mg_layout(g);
#undef MG_PICK
}
internal void mg_options_log(const struct mg *g) {
    if (!g_log) return;
    static const char *const from[3] = { "", " (a multiplayer game: the host's)", " (a multiplayer game, none came from the host: the defaults)" };
    char line[1200];   // (every option: 400 ended it before the starts' own, 2026-12-05)
    int at = snprintf(line, sizeof line, "# mapgen: \"%s\" options%s:", MG_NAME, from[g->opt.from]);
    for (int i = MG_OPT_FIRST; i <= MG_OPT_LAST && at > 0 && at < (int)sizeof line - 40; i++) {
        char name[32];
        if (k_settings[i].kind == SETK_CHOICE) setting_choice_name(k_settings[i].choices, g->opt.v[i - MG_OPT_FIRST], name, sizeof name);
        else setting_text(&k_settings[i], (const uint8_t *)&g->opt.v[i - MG_OPT_FIRST], name, sizeof name);   // (a number: map_start_forage ..., the citizens' per_player)
        at += snprintf(line + at, sizeof line - (size_t)at, " %s %s", k_settings[i].key + 4, name);
    }
    log_locked("%s\n", line);
}

// The host's options sent (its Start, the lobby checked): [random_map]'s choices, "play this map" and its seed. The
// payload: a format byte (1), the choices' count, the choices, keep, the seed (little-endian)
internal int mg_host_send(void) {
    uint8_t b[2 + MG_OPTS + 1 + 4];
    b[0] = 1;
    b[1] = MG_OPTS;
    for (int i = MG_OPT_FIRST; i <= MG_OPT_LAST; i++) b[2 + i - MG_OPT_FIRST] = (uint8_t)*(const int *)((const uint8_t *)&g_set + k_settings[i].off);
    int keep = g_mg_keep.on && setup_reveal_map(setup_lobby_at());   // (only on a revealed map: mapgen_setup_ask)
    b[2 + MG_OPTS] = (uint8_t)keep;
    memcpy(b + 3 + MG_OPTS, &g_mg_keep.seed, 4);
    int sent = mod_msg_send(MOD_MSG_MAP_OPTIONS, b, (int)sizeof b);
    if (g_log) log_locked("# mapgen: the host's \"%s\" options %s to every PC%s\n", MG_NAME, sent ? "sent" : "NOT sent (no server, the message not registered)",
                          keep ? ", with the preview's seed (play this map)" : g_mg_keep.on ? ", not the preview's seed: the map is not revealed" : "");
    if (sent) g_mg_keep.on = 0;   // its seed goes with the options: every PC's map from it
    return sent;
}
// ... and carried out on every PC, the host's too: kept for the game's map. Only from the host (on every PC its
// messages come from 0xFE), only the format known
internal void mg_host_seen(int from, const uint8_t *data, int n) {
    if (from != 0xFE || n != 2 + MG_OPTS + 1 + 4 || data[0] != 1 || data[1] != MG_OPTS) {
        if (g_log) log_locked("# mapgen: a message of map options left out (from slot %d, %d bytes, format %d) - another build's?\n", from, n, n > 0 ? data[0] : -1);
        return;
    }
    memcpy(g_mg_host.v, data + 2, MG_OPTS);
    g_mg_host.keep = data[2 + MG_OPTS];
    memcpy(&g_mg_host.seed, data + 3 + MG_OPTS, 4);
    g_mg_host.got = 1;
    if (g_log) log_locked("# mapgen: the host's \"%s\" options came%s\n", MG_NAME, g_mg_host.keep ? ", with the seed of its preview" : "");
}
// a lobby set up (the setup screen's activations): what an earlier one's host sent is not this game's
internal void mapgen_host_forget(void) { g_mg_host.got = 0; }
// the Start button's check (setup_functions.lobby_check): passed on a multiplayer game's host with the mod's type
// chosen in a random-map game, the options go - before the start message the button's code sends next
internal uint8_t __cdecl hook_lobby_check(void) {
    uint8_t ok = lobby_check();
    ee_setup *s = setup_lobby_at();
    // (every PC's mod and settings alike first, whatever the map: mp_settings.c - refused, nobody's game starts)
    if (ok && net_hosting() && mg_humans(s) > 1 && !mps_host_start(mg_humans(s))) return 0;
    const char *map = ok && net_hosting() && *game_type_var() == 0 && mg_humans(s) > 1 ? string_text(setup_map_name_at(s)) : NULL;   // (the UString's characters)
    if (map && mapgen_is_ours(map)) mg_host_send();
    if (ok && net_hosting() && mg_humans(s) > 1) game_rules_host_send(s);
    if (ok) sr_save(s);   // (a single-player game starts: its players kept for the next setup - setup_rows.c)
    return ok;
}
// noise: a number 0 .. 1 per lattice point of a seed, smoothed between them; three octaves of it
internal float mg_lattice(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 0x9E3779B1u ^ (uint32_t)y * 0x85EBCA77u ^ s * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return (float)(h >> 8) * (1.0f / 16777216.0f);
}
internal float mg_noise(float x, float y, uint32_t s) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = mg_lattice(ix, iy, s), b = mg_lattice(ix + 1, iy, s), c = mg_lattice(ix, iy + 1, s), d = mg_lattice(ix + 1, iy + 1, s);
    return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
}
internal float mg_fbm(float x, float y, uint32_t s) {
    return 0.5f * mg_noise(x, y, s) + 0.3f * mg_noise(x * 2, y * 2, s + 1) + 0.2f * mg_noise(x * 4, y * 4, s + 2);
}
internal float mg_step(float lo, float hi, float v) {   // 0 below lo, 1 above hi, smooth between
    float t = (v - lo) / (hi - lo);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return t * t * (3 - 2 * t);
}
// a corner of the map: the game's map's, a preview's the diamond the game's has - u and v within half the side and
// one more (its rows read 2026-11-26: row 0 of 150 tiles corners 74 .. 76, the middle rows 0 .. 150; a tile where its
// four corners are)
internal inline int mg_corner(const struct mg *g, int x, int y) {
    if (x < 0 || y < 0 || x > g->n || y > g->n) return 0;
    return g->map ? map_corner(g->map, x, y) != NULL : fabsf((float)(x - y)) <= g->half + 1 && fabsf((float)(x + y - g->n)) <= g->half + 1;
}
internal inline ee_tile *mg_tile(const struct mg *g, int x, int y) { return map_tile_of(g->map, x, y); }
// a tile of the map (a preview's: its four corners are)
internal inline int mg_on(const struct mg *g, int x, int y) {
    if (g->map) return mg_tile(g, x, y) != NULL;
    return x >= 0 && y >= 0 && x < g->n && y < g->n && mg_corner(g, x, y) && mg_corner(g, x + 1, y) && mg_corner(g, x, y + 1) && mg_corner(g, x + 1, y + 1);
}
// what a tile is to a walker: the game's map's kind, a preview's by the game's rules (mg_kinds)
enum { MG_K_OFF, MG_K_LAND, MG_K_SHALLOWS, MG_K_DEEP, MG_K_CLIFF };
internal int mg_kind(const struct mg *g, int x, int y) {
    if (!g->map) return x >= 0 && y >= 0 && x < g->n && y < g->n ? g->kind[y * g->n + x] : MG_K_OFF;
    ee_tile *t = mg_tile(g, x, y);
    return !t || tile_is_space(t) ? MG_K_OFF : tile_is_cliff(t) ? MG_K_CLIFF : tile_is_deep(t) ? MG_K_DEEP : tile_is_shallows(t) ? MG_K_SHALLOWS : MG_K_LAND;
}
internal inline float mg_f(const struct mg *g, int x, int y) { return mg_corner(g, x, y) ? g->f[y * g->m + x] : -99.0f; }
// THE CONTINENTS' FRAME (map_layout): along them and across - u and v west and east, v and u north and south.
// mg_side: which continent a place is on - of two the one on its side of the channel (the two continents' first under
// 0, seat 0's: the west, the north), of one that one. mg_chan: how far across from the channel (none: far). mg_from:
// a place's x, y from along and across
internal inline int mg_along(const struct mg *g, int x, int y) { return g->opt.ns ? x + y - g->n : x - y; }
internal inline int mg_across(const struct mg *g, int x, int y) { return g->opt.ns ? x - y : x + y - g->n; }
// the archipelago's island a place is on: the nearest middle; *gap how far from the strait to the next nearest
// (the line half way between the two middles, u/v units)
internal int mg_isle_of(const struct mg *g, int x, int y, float *gap) {
    float u = (float)mg_along(g, x, y), v = (float)mg_across(g, x, y), d1 = 1e30f, d2 = 1e30f;
    int a = 0, b = -1;
    for (int k = 0; k < g->nc; k++) {
        float du = u - g->cont[k].al * g->half, dv = v - g->cont[k].at * g->half, d = du * du + dv * dv;
        if (d < d1) { d2 = d1; b = a; d1 = d; a = k; }
        else if (d < d2) { d2 = d; b = k; }
    }
    if (b < 0 || b == a) { *gap = 1e6f; return a; }
    float cu = (g->cont[a].al - g->cont[b].al) * g->half, cv = (g->cont[a].at - g->cont[b].at) * g->half;
    *gap = (d2 - d1) / (2 * sqrtf(cu * cu + cv * cv));
    return a;
}
// THE PLANETS' PLACE: which body (0 the first planet, 1 the second, 2 and 3 their moons), how far along from its sea's
// middle line (u/v units, under 0 its first continent; a moon: far, it has none) and, *rim, how far inside its rim
// (tiles; under 0: space)
internal int mg_planet(const struct mg *g, int x, int y, float *along, float *rim) {
    float u = (float)mg_along(g, x, y), v = (float)mg_across(g, x, y), half = g->half, d = 0, best = -1e30f;
    int p = 0;
    for (int i = 0; i < g->bodies; i++) {
        float dv = (v - g->body[i].at * half) / (g->body[i].ra * half), du = (u - g->body[i].al * half) / (g->body[i].rb * half);
        float di = sqrtf(du * du + dv * dv), in = (1 - di) * g->body[i].ra;
        if (in > best) { best = in; d = di; p = i; }
    }
    int moon = g->body[p].moon, cut = g->bodies > 2;
    float s = g->body[p].at > 0 ? 211.0f : 0, ra = g->body[p].ra * half, k = 3.0f / half;
    // (the rim round from afar, jagged close up - the player 2026-12-05: "right now they just look misformed ... an
    // edge thats perfectly round from afar but jagged from close up": a noise of a few tiles' wavelength, its reach
    // in tiles, not a share of the radius - a moon's the less)
    float jag = (mg_fbm((float)x * 0.22f + 300 + s, (float)y * 0.22f + 700, g->seed + 97) - 0.5f) * (moon ? 6.0f : 10.0f);   // (2 .. 3 tiles in and out)
    *rim = (1 - d) * ra * 0.7071f + jag;
    if (!cut) *rim = fminf(*rim, (fabsf(v) - 4) * 0.7071f);
    if (!cut || moon) *rim = fminf(*rim, (fminf(half - fabsf(u), half - fabsf(v)) - 6) * 0.7071f);   // (a planet cut by the map's side: land to it)
    *along = moon ? 1e6f : u - g->body[p].al * half + (mg_fbm((float)x * k + 40 + s, (float)y * k + 900, g->seed + 98) - 0.5f) * (cut ? 0.3f : 0.5f) * half;
    if (cut && p == 1) *along = -*along;   // (the second planet the first turned half round: its first continent too)
    return p;
}
internal inline int mg_planets(const struct mg *g) { return g->chan_on == 3; }
internal int mg_moon(const struct mg *g, int x, int y) {   // on a moon
    float along, rim;
    return g->bodies > 2 && mg_planets(g) && mg_planet(g, x, y, &along, &rim) >= 2;
}
internal inline int mg_space(const struct mg *g, int x, int y) {   // a corner in space
    float along, rim;
    if (!mg_planets(g)) return 0;
    mg_planet(g, x, y, &along, &rim);
    return rim <= 0;
}
// a tile that is space: 3 of its corners in it (one of water beside 3 of space would else be land at the sea's end, a
// way round it)
internal inline int mg_space_tile(const struct mg *g, int x, int y) {
    return mg_planets(g) && mg_space(g, x, y) + mg_space(g, x + 1, y) + mg_space(g, x, y + 1) + mg_space(g, x + 1, y + 1) >= 3;
}
internal inline float mg_planet_sea(const struct mg *g) { return g->half * (0.09f + 0.16f * fmaxf(0, 1.35f - g->opt.land)); }   // half its width (u/v units)
internal inline int mg_side(const struct mg *g, int x, int y) {
    float gap, rim;
    if (mg_planets(g)) {
        int p = mg_planet(g, x, y, &gap, &rim), h = gap > 0;
        if (p >= 2) return p + 2;   // (a moon: none of the four continents)
        return g->homes == 4 ? p + 2 * h : 2 * p + h;
    }
    if (g->chan_on == 2) return mg_isle_of(g, x, y, &gap);
    return g->nc < 2 ? 0 : ((float)mg_across(g, x, y) > g->chan) != (g->cont[0].at > 0);
}
internal inline float mg_chan(const struct mg *g, int x, int y) {
    float gap = 1e6f;
    float rim;
    if (g->chan_on == 2) mg_isle_of(g, x, y, &gap);
    else if (mg_planets(g)) { mg_planet(g, x, y, &gap, &rim); gap = fabsf(gap); }
    else if (g->chan_on) gap = fabsf((float)mg_across(g, x, y) - g->chan);
    return gap;
}
// the continent the i-th range, plateau or lake goes to: by turns - but the New World gets two in three, the Old World
// all the players' room (on 116 tiles with four players it is some 30 tiles across: with half the mountains and lakes
// four games in five had a start forced, one cut off - 2026-11-27); the New World the wild one
// the New World: a continent nobody starts on, its own rules (the mines, the features, the forests) - the archipelago's
// empty islands are islands as the players' are
internal inline int mg_wild(const struct mg *g) { return g->nc > g->homes && g->chan_on != 2; }
internal inline int mg_feature_on(const struct mg *g, int i) { return mg_wild(g) && !mg_planets(g) ? i % 3 != 2 : i % g->nc; }
internal void mg_from(const struct mg *g, float along, float across, float *x, float *y) {
    float u = g->opt.ns ? across : along, v = g->opt.ns ? along : across;
    *x = (u + v + (float)g->n) * 0.5f; *y = (v + (float)g->n - u) * 0.5f;
}
// a tile's lowest and highest corner (height steps); 0: no tile there
internal int mg_tile_span(const struct mg *g, int x, int y, float *lo, float *hi) {
    if (!mg_on(g, x, y) || !mg_corner(g, x + 1, y) || !mg_corner(g, x, y + 1) || !mg_corner(g, x + 1, y + 1)) return 0;
    const float *h = g->h + y * g->m + x;
    *lo = fminf(fminf(h[0], h[1]), fminf(h[g->m], h[g->m + 1]));
    *hi = fmaxf(fmaxf(h[0], h[1]), fmaxf(h[g->m], h[g->m + 1]));
    return 1;
}

internal float mg_temp(const struct mg *g, int x, int y);
// a point of the shore (f 0 .. 1.5 tiles inside) at least `clear` tiles from the map's edge and the middle channel,
// and the way out to sea there (ox, oy: down f's slope, length 1); 0: none found in 400 draws
internal int mg_shore_point(struct mg *g, float clear, int *px, int *py, float *ox, float *oy) {
    for (int t = 0; t < 400; t++) {
        int x = mg_int(g, 3, g->n - 3), y = mg_int(g, 3, g->n - 3);
        float f = mg_f(g, x, y), u = (float)(x - y), v = (float)(x + y - g->n);
        if (f < 0 || f > 1.5f || fminf(g->half - fabsf(u), g->half - fabsf(v)) < clear + 4 || mg_chan(g, x, y) < clear + 4) continue;
        float gx = mg_f(g, x - 2, y) - mg_f(g, x + 2, y), gy = mg_f(g, x, y - 2) - mg_f(g, x, y + 2), gl = sqrtf(gx * gx + gy * gy);
        if (gl < 0.2f) continue;
        *px = x; *py = y; *ox = gx / gl; *oy = gy / gl;
        return 1;
    }
    return 0;
}
// a tongue along a line from (x0, y0), `len` tiles the way (dx, dy), its half width `wide` at the root and 0.4 of it
// at the tip, a noise in its outline: land laid into the sea (sign 1: a cape) or sea cut into the land (-1: a bay).
// A bay's land the distance to its water however far within 20 tiles more: the heights read f 14 tiles inland - cut
// off at 6 tiles, as a cape's shoal still is, f jumped from 6 back to the land's 16 there and the ranges' fade by the
// shore and the hill lands with it (steps of 5 - 8 heights across one tile, 2026-11-30)
internal void mg_tongue(struct mg *g, int x0, int y0, float dx, float dy, float len, float wide, int sign) {
    int reach = (int)(len + wide) + 3 + (sign < 0 ? 20 : 0);
    for (int cy = y0 - reach; cy <= y0 + reach; cy++)
        for (int cx = x0 - reach; cx <= x0 + reach; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float ex = (float)(cx - x0), ey = (float)(cy - y0), t = ex * dx + ey * dy;
            t = t < -3 ? -3 : t > len ? len : t;
            float ax = ex - dx * t, ay = ey - dy * t, r = wide * (1 - 0.6f * fmaxf(0, t) / len) + (mg_fbm((float)cx * 0.15f, (float)cy * 0.15f, g->seed + 95) - 0.5f) * 3.0f;
            float in = r - sqrtf(ax * ax + ay * ay);   // tiles inside the tongue
            float *f = &g->f[cy * g->m + cx];
            if (sign > 0 ? in > -6 && in > *f : -in < *f) *f = sign > 0 ? in : -in;   // 6 tiles of shoal round a cape, no further
        }
}
// THE CONTINENTS' SHAPES (the player 2026-11-27: "the continents are quite obviously using a circle as a base, any
// idea to make their shape more interesting?" - an ellipse, its shore pushed some 3 tiles in and out by a noise; of
// my list: blobs along a spine, the place read warped, the land's amount kept). A continent in its ellipse's box: a
// spine of 4 - 5 blobs end to end along it, each its own width (0.7 - 1 of the ellipse's, the ends 0.65 of that -
// blunt ends made a box) and a little off the middle line; 2 - 4 lobes grown out of them (0.35 - 0.55 of the width,
// turned any way); 1 - 3 gulfs bitten into its sides (0.3 - 0.5). The blobs joined smoothly and the gulfs cut so; the
// place they are read at pushed by a slow noise (some a sixth of the width, at most half: the outline bent, its
// bumps hooked); kept a tenth of the width off the map's side and the channel, smoothly (mg_shape_kept); then the
// whole lifted or lowered until its land is nine tenths of its ellipse's (a thin one's all: mg_thin) - the same on every seed whatever outline
// came out. Not all of it: the ellipse fills its box all but the corners, and a shape with gulfs and as much land
// was pushed up against the channel and the map's side (lifts of a fifth of the width filled the gulfs again, the
// channel a straight cut 6 tiles wide - 2026-11-27, 8 seeds). The draws from a generator of their own (the map's
// draws stay as they were).
internal float mg_own_rnd(uint32_t *r) { uint32_t x = *r; x ^= x << 13; x ^= x >> 17; x ^= x << 5; *r = x; return (float)(x >> 8) * (1.0f / 16777216.0f); }
internal float mg_smax(float a, float b, float k) { float h = fmaxf(k - fabsf(a - b), 0) / k; return fmaxf(a, b) + h * h * k * 0.25f; }
// how far inside a blob (u/v units; under 0 outside): its axis (du, dv), its half lengths a along it, b across
internal float mg_blob_in(const struct mg_blob *b, float u, float v) {
    float eu = u - b->u, ev = v - b->v, p = eu * b->du + ev * b->dv, q = ev * b->du - eu * b->dv;
    return (1 - sqrtf(p * p / (b->a * b->a) + q * q / (b->b * b->b))) * fminf(b->a, b->b);
}
// how far inside a shape of n blobs: the blobs joined smoothly (over ku), the bites cut so (kb); the first a blob
internal float mg_blobs_in(const struct mg_blob *b, int n, float u, float v, float ku, float kb) {
    float in = -1e9f;
    for (int i = 0; i < n; i++)
        if (!b[i].bite) { float x = mg_blob_in(&b[i], u, v); in = i ? mg_smax(in, x, ku) : x; }
    for (int i = 0; i < n; i++)
        if (b[i].bite) in = -mg_smax(-in, mg_blob_in(&b[i], u, v), kb);
    return in;
}
// AN ISLAND'S OR A LAKE'S SHAPE (the player 2026-11-27: "next the small islands and lakes, they are all just the same
// round uninteresting things" - a circle each, its radius pushed in and out by a noise): up to 4 blobs about its middle
// (tiles; r its size), of a kind drawn, turned any way - lumpy (a broad blob, a smaller one on its rim), long and bent
// (two long ones end to end at an angle), an island a crescent round a sheltered bay (a bite out of its side) and a
// lake two basins joined by a waist, an island a chain of three islets on a bent line (some joined, some apart) and a
// lake a middle with two arms. A lake's middle always well inside its first blob: its fish and its outflow's spring
// are there. -> the blobs; *reach how far from its middle they go (tiles)
internal int mg_small_shape(uint32_t *rs, float r, int lake, struct mg_blob *b, float *reach) {
    float ax = mg_own_rnd(rs) - 0.5f, ay = mg_own_rnd(rs) - 0.5f, al = sqrtf(ax * ax + ay * ay);
    if (al < 0.05f) { ax = 1; ay = 0; al = 1; }
    ax /= al; ay /= al;
    float px = -ay, py = ax, side = mg_own_rnd(rs) < 0.5f ? -1.0f : 1.0f, t = mg_own_rnd(rs);
    int kind = (int)(mg_own_rnd(rs) * 4.0f) & 3, n = 0;
    if (kind == 0) {
        b[n++] = (struct mg_blob){ 0, 0, ax, ay, r, r * (0.7f + 0.3f * t), 0 };
        b[n++] = (struct mg_blob){ (ax * 0.6f + px * side * 0.5f) * r, (ay * 0.6f + py * side * 0.5f) * r, px, py, 0.55f * r, 0.45f * r, 0 };
    } else if (kind == 1) {
        float bx = ax + px * side * (0.3f + 0.5f * t), by = ay + py * side * (0.3f + 0.5f * t), bl = sqrtf(bx * bx + by * by);
        bx /= bl; by /= bl;
        b[n++] = (struct mg_blob){ 0, 0, ax, ay, r, 0.45f * r, 0 };
        b[n++] = (struct mg_blob){ ax * 0.7f * r + bx * 0.6f * r, ay * 0.7f * r + by * 0.6f * r, bx, by, 0.8f * r, 0.4f * r, 0 };
    } else if (kind == 2 && !lake) {
        b[n++] = (struct mg_blob){ 0, 0, ax, ay, 1.15f * r, 0.85f * r, 0 };
        b[n++] = (struct mg_blob){ px * side * 0.75f * r, py * side * 0.75f * r, ax, ay, 0.8f * r, 0.55f * r, 1 };
    } else if (kind == 2) {
        b[n++] = (struct mg_blob){ 0, 0, ax, ay, 0.75f * r, 0.65f * r, 0 };
        b[n++] = (struct mg_blob){ ax * 1.05f * r, ay * 1.05f * r, px, py, 0.6f * r, 0.5f * r, 0 };
    } else if (!lake) {
        for (int i = -1; i <= 1; i++) {
            float s = (float)i * 0.95f * r, bend = i ? 0 : 0.35f * side * r, a = fmaxf(2, (0.4f + 0.15f * mg_own_rnd(rs)) * r);
            b[n++] = (struct mg_blob){ ax * s + px * bend, ay * s + py * bend, ax, ay, a, fmaxf(1.5f, 0.75f * a), 0 };
        }
        if (n > 1) { struct mg_blob m = b[0]; b[0] = b[1]; b[1] = m; }   // (the middle one first)
    } else {
        float bx = -ax * 0.5f + px * side * 0.85f, by = -ay * 0.5f + py * side * 0.85f, bl = sqrtf(bx * bx + by * by);
        bx /= bl; by /= bl;
        b[n++] = (struct mg_blob){ 0, 0, ax, ay, 0.7f * r, 0.6f * r, 0 };
        b[n++] = (struct mg_blob){ ax * 0.8f * r, ay * 0.8f * r, ax, ay, 0.8f * r, 0.3f * r, 0 };
        b[n++] = (struct mg_blob){ bx * 0.8f * r, by * 0.8f * r, bx, by, 0.75f * r, 0.3f * r, 0 };
    }
    for (int i = 0; i < n && !lake; i++)   // an island's blob 2.5 tiles across it at least (a long one of 3 tiles was a sliver)
        if (!b[i].bite) { b[i].a = fmaxf(b[i].a, 2.5f); b[i].b = fmaxf(b[i].b, 2.5f); }
    *reach = 0;
    for (int i = 0; i < n; i++)
        if (!b[i].bite) *reach = fmaxf(*reach, sqrtf(b[i].u * b[i].u + b[i].v * b[i].v) + fmaxf(b[i].a, b[i].b));
    *reach += 0.3f * r;   // (its outline's noise)
    return n;
}
// how far inside island i a corner is (tiles; under 0: outside it) - its shape's outline pushed in and out by a noise
internal float mg_isle_in(const struct mg *g, int cx, int cy, int i) {
    float r = g->isle[i].r;
    return mg_blobs_in(g->isle[i].b, g->isle[i].nb, (float)(cx - g->isle[i].x), (float)(cy - g->isle[i].y), 0.4f * r, 0.25f * r)
           + (mg_fbm((float)cx * 0.2f, (float)cy * 0.2f, g->seed + 96) - 0.5f) * 0.6f * r;
}
// A COASTAL ISLAND'S BANK (the player 2026-11-27: "some costal islands that are reachable by wadding trough shallows
// could be an intresting feature"): a sandbar from the island's shore to the land's (ax, ay to bx, by: each 1.5
// tiles in), bent to one side in its middle by up to a quarter of its length, 2 w wide (0.8 .. 1.2 of that along it
// by a noise: never the island's whole width), 0.3 - 0.55 steps under water - shallows, waded (map.c
// tile_is_shallows: a tile's lowest corner no more than 0.75 down) - and falling 0.4 a tile at its sides. -> how much
// a corner is on a bank, 1 on it, 0 from 3 tiles beside it (no rocky shore, no bluff there: mg_coast); *depth the
// shallowest bank's height there (0 nowhere near one)
internal float mg_bank(const struct mg *g, int x, int y, float *depth) {
    float on = 0;
    *depth = -99;
    for (int i = 0; i < g->islands; i++) {
        if (!g->isle[i].tie) continue;
        float ax = g->isle[i].ax, ay = g->isle[i].ay, dx = g->isle[i].bx - ax, dy = g->isle[i].by - ay, len = sqrtf(dx * dx + dy * dy);
        dx /= len; dy /= len;
        float ex = (float)x - ax, ey = (float)y - ay, t = ex * dx + ey * dy, s = ey * dx - ex * dy;
        if (t < -8 || t > len + 8 || fabsf(s) > 0.25f * len + 10) continue;
        float k = fminf(fmaxf(t / len, 0), 1), lt = k * len, ii = (float)i;
        float bend = 0.25f * len * 4 * k * (1 - k) * (2 * mg_noise(lt * 0.15f + ii * 17, ii * 5, g->seed + 113) - 1);
        float w = g->isle[i].w * (0.8f + 0.4f * mg_noise(lt * 0.2f + 40, ii * 3 + 50, g->seed + 114));
        float off = fabsf(s - bend), past = t < 0 ? -t : t > len ? t - len : 0, dd = sqrtf(off * off + past * past);
        float b = -0.3f - 0.25f * mg_noise(lt * 0.25f + 9, ii * 7 + 20, g->seed + 115) - 0.4f * fmaxf(0, dd - w);
        on = fmaxf(on, 1 - mg_step(w, w + 3, dd));
        *depth = fmaxf(*depth, b);
    }
    if (on <= 0) *depth = 0;
    return on;
}
// how far outside the donut's inner sea (u/v units; none: far): an ellipse of `hole` of the continent's radii, its
// rim pushed in and out by a noise of the continent's scale (a quarter of the hole's radius) - no circle drawn with a
// compass
internal float mg_hole(const struct mg *g, int x, int y) {
    if (g->hole <= 0) return 1e6f;
    float ra = g->cont[0].wide * g->half * g->opt.land, rb = g->cont[0].len * g->half * g->opt.land, kw = 1.41f / ra;
    // (larger land: the sea smaller, the ring grown inwards - grown with it, the ring met the map's side and the land
    // option's huge gave 5 % more land, not 40; the sea at normal's size, large and huge alike: the ring's outside at
    // the side from large on - by the factor's square)
    float hole = g->opt.land > 1 ? g->hole / (g->opt.land * g->opt.land) : g->hole;
    float du = (float)mg_along(g, x, y) / rb, dv = ((float)mg_across(g, x, y) - g->cont[0].at * g->half) / ra;
    float d = sqrtf(du * du + dv * dv) + (mg_fbm((float)x * kw + 900, (float)y * kw + 300, g->seed + 96) - 0.5f) * 0.5f * hole;
    return (d - hole) * fminf(ra, rb);
}
// how far inside the map's side, off the channel and outside the donut's inner sea (u/v units): no land beyond (the
// side and the channel: mg_land's last cut; the inner sea only the continent's shape - islands may come up in it)
internal float mg_bounds(const struct mg *g, int x, int y) {
    float u = (float)(x - y), v = (float)(x + y - g->n);
    return fminf(fminf(fminf(g->half - fabsf(u), g->half - fabsf(v)), mg_chan(g, x, y)), mg_hole(g, x, y)) - 4;
}
// a continent's shape lifted, kept off the map's side and the channel by a tenth of its width - smoothly: a lobe or a
// lift that came up to them bends away instead of being cut straight there
internal float mg_shape_kept(const struct mg *g, int k, float shape, float bounds) {
    float ra = g->cont[k].wide * g->half * g->opt.land;
    return -mg_smax(-shape, -(bounds - 0.1f * ra), 0.3f * ra);
}
// A THIN CONTINENT (under 0.3 as wide as long: the Old World's strip, some 30 tiles across on 210) has no gulfs, half
// the warp and all of its ellipse's land: the warp and the gulfs, scaled by its width, pinched it - 12 starts forced in
// 10 games of old_new_world (5 before) and one cut off from the others (2026-11-27)
internal inline int mg_thin(const struct mg *g, int k) { return g->cont[k].wide < 0.3f * g->cont[k].len; }
// how far inside continent k a corner is (u/v units), its lift left out
internal float mg_shape(const struct mg *g, int k, int x, int y) {
    float ra = g->cont[k].wide * g->half * g->opt.land, kw = 1.41f / ra, w = (mg_thin(g, k) ? 0.7f : 1.4f) * ra, s = (float)k * 37.0f;
    if (g->hole > 0 || g->chan_on == 2) {
        // the donut and the archipelago's islands: an ellipse, its rim pushed in and out by a tenth of its radius (the
        // spine's blobs filled a circle unevenly - the ring a thick arc on one side, broken on the other: 2 of 3 maps
        // open to the ocean)
        float rb = g->cont[k].len * g->half * g->opt.land, du = ((float)mg_along(g, x, y) - g->cont[k].al * g->half) / rb, dv = ((float)mg_across(g, x, y) - g->cont[k].at * g->half) / ra;
        float d = sqrtf(du * du + dv * dv) + (mg_fbm((float)x * kw + 300 + s, (float)y * kw + 700, g->seed + 97) - 0.5f) * 0.2f;
        return (1 - d) * fminf(ra, rb);
    }
    float u = (float)mg_along(g, x, y) + (mg_fbm((float)x * kw + 300 + s, (float)y * kw + 700, g->seed + 97) - 0.5f) * w;
    float v = (float)mg_across(g, x, y) + (mg_fbm((float)x * kw + 500, (float)y * kw + 100 + s, g->seed + 98) - 0.5f) * w;
    return mg_blobs_in(g->blob[k], g->blobs[k], u, v, 0.25f * ra, 0.15f * ra);
}
internal void mg_shapes(struct mg *g) {
    uint32_t r = g->seed ^ 0x6A09E667u;
    r ^= r >> 16; r *= 0x7FEB352Du; r ^= r >> 15; r *= 0x846CA68Bu; r ^= r >> 16;
    if (!r) r = 1;
    for (int k = 0; k < g->nc; k++) {
        float ra = g->cont[k].wide * g->half * g->opt.land, rb = g->cont[k].len * g->half * g->opt.land, at = g->cont[k].at * g->half;
        struct mg_blob *b = g->blob[k];
        int nb = 0, spine = 4 + (mg_own_rnd(&r) < 0.5f);
        float gap = 1.2f * rb / (float)(spine - 1);
        for (; nb < spine; nb++) {   // (the ends 0.9 - 1 of the ellipse's length out, 0.65 as wide as the middle: blunt ends made a box)
            float t = -0.6f + 1.2f * (float)nb / (float)(spine - 1), wide = ra * (0.7f + 0.3f * mg_own_rnd(&r)) * sqrtf(1 - 1.6f * t * t);
            b[nb] = (struct mg_blob){ t * rb + (mg_own_rnd(&r) - 0.5f) * 0.3f * gap, at + (mg_own_rnd(&r) - 0.5f) * 1.6f * (ra - wide), 1, 0,
                                      gap * (0.75f + 0.25f * mg_own_rnd(&r)), wide, 0 };
        }
        for (int i = 2 + (int)(mg_own_rnd(&r) * 3.0f); i > 0 && nb < MG_BLOBS; i--, nb++) {
            const struct mg_blob *from = &b[(int)(mg_own_rnd(&r) * (float)spine) % spine];
            float du = mg_own_rnd(&r) - 0.5f, dv = mg_own_rnd(&r) - 0.5f, l = sqrtf(du * du + dv * dv);
            float au = mg_own_rnd(&r) - 0.5f, av = mg_own_rnd(&r) - 0.5f, al = sqrtf(au * au + av * av);
            float size = ra * (0.35f + 0.2f * mg_own_rnd(&r)), out = 0.6f + 0.3f * mg_own_rnd(&r), thin = 0.6f + 0.4f * mg_own_rnd(&r);
            if (l < 0.05f) { du = 0; dv = 1; l = 1; }
            if (al < 0.05f) { au = 1; av = 0; al = 1; }
            du /= l; dv /= l;
            // its middle that way from the spine blob's, `out` of the way to that one's rim - in the box
            float rim = 1 / sqrtf(du * du / (from->a * from->a) + dv * dv / (from->b * from->b));
            float cu = from->u + du * rim * out, cv = from->v + dv * rim * out;
            cu = fminf(fmaxf(cu, size - rb), rb - size); cv = fminf(fmaxf(cv, at - ra + size), at + ra - size);
            b[nb] = (struct mg_blob){ cu, cv, au / al, av / al, size, size * thin, 0 };
        }
        for (int i = mg_thin(g, k) ? 0 : 1 + (int)(mg_own_rnd(&r) * 3.0f); i > 0 && nb < MG_BLOBS; i--, nb++) {
            const struct mg_blob *from = &b[(int)(mg_own_rnd(&r) * (float)spine) % spine];
            float side = mg_own_rnd(&r) < 0.5f ? -1.0f : 1.0f, size = ra * (0.3f + 0.2f * mg_own_rnd(&r)), along = mg_own_rnd(&r) - 0.5f, len = 0.8f + 0.6f * mg_own_rnd(&r);
            b[nb] = (struct mg_blob){ from->u + along * from->a, from->v + side * (from->b + 0.1f * size), 1, 0, size * len, size, 1 };
        }
        g->blobs[k] = nb;
    }
    g->rng_shape = r;   // (the islands' and lakes' shapes go on from here)
    // the lifts, on every other corner each way: a bisection of the land's count against the ellipse's
    int w = g->n / 2 + 1;
    float *in = malloc((size_t)(w * w) * sizeof *in), *bound = malloc((size_t)(w * w) * sizeof *bound);
    for (int k = 0; k < g->nc; k++) {
        float ra = g->cont[k].wide * g->half * g->opt.land, rb = g->cont[k].len * g->half * g->opt.land, at = g->cont[k].at * g->half, lo = -ra, hi = ra;
        int want = 0, c = 0;
        g->lift[k] = 0;
        if (!in || !bound) continue;
        for (int y = 0; y <= g->n; y += 2)
            for (int x = 0; x <= g->n; x += 2, c++) {
                float da = ((float)mg_across(g, x, y) - at) / ra, db = ((float)mg_along(g, x, y) - g->cont[k].al * g->half) / rb;
                bound[c] = mg_bounds(g, x, y);
                in[c] = mg_shape(g, k, x, y);
                want += fminf((1 - sqrtf(da * da + db * db)) * ra, bound[c]) > 0;
            }
        if (!mg_thin(g, k)) want = want * 9 / 10;
        for (int it = 0; it < 24; it++) {
            float mid = (lo + hi) * 0.5f;
            int got = 0;
            for (int i = 0; i < c; i++) got += mg_shape_kept(g, k, in[i] + mid, bound[i]) > 0;
            if (got < want) lo = mid; else hi = mid;
        }
        g->lift[k] = (lo + hi) * 0.5f;
    }
    free(in); free(bound);
}
// THE LAKES MAP'S LAKES, part of the land's shape (f under 0 in them as in a sea: the ranges, the rivers, the starts and
// the ground keep to it) until the land size's share of the map is under them - dug into the plain the mountains left,
// as another map's are, a map had 10 % at most. Each 5 - 20 tiles' size by the map's (more past 300 tiles a side) and up to 1.7 times that with the
// share, smaller as room gets short; 6 tiles of land between two at least (12 with the land size large), 8 to the map's
// side, 18 to the places the starts look first
internal void mg_ring_place(const struct mg *g, int j, int count, float *u, float *v);
internal void mg_lakes(struct mg *g) {
    float land = 0, water = 0, wet = sqrtf(g->opt.lake_share / 0.1f), px[MG_PLAYERS], py[MG_PLAYERS];
    for (int i = 0; i < g->m * g->m; i++) land += g->f[i] > 12;
    for (int j = 0; j < g->np; j++) {
        float u, v;
        mg_ring_place(g, j, g->np, &u, &v);
        mg_from(g, u, v, &px[j], &py[j]);
    }
    float *in = malloc((size_t)(g->m * g->m) * sizeof *in);
    float apart = g->opt.lake_share < 0.15f ? 12.0f : 6.0f;
    for (int t = 0; in && t < 24000 && g->lakes < MG_LAKES && (g->lakes < 2 || water < land * g->opt.lake_share); t++) {
        float most = (8 + 12 * fminf(3, (float)g->n / 300)) * fminf(1.7f, fmaxf(0.7f, wet)) * (1 - 0.15f * (float)(t / 4000)), least = fmaxf(5, 0.4f * most), reach;
        float size = least + mg_rnd(g) * fmaxf(0, most - least);
        int x0 = mg_int(g, 0, g->n), y0 = mg_int(g, 0, g->n), i = g->lakes, ok = 1;
        if (mg_f(g, x0, y0) < 0.5f * size + apart) continue;
        g->lake[i].nb = mg_small_shape(&g->rng_shape, size, 1, g->lake[i].b, &reach);
        int r = (int)reach + 1, out = r + 20;
        float got = 0;
        for (int j = 0; j < g->np && ok; j++) {
            float ex = px[j] - (float)x0, ey = py[j] - (float)y0;
            ok = ex * ex + ey * ey > 18 * 18;
        }
        for (int cy = y0 - out; cy <= y0 + out && ok; cy++)
            for (int cx = x0 - out; cx <= x0 + out && ok; cx++) {
                if (!mg_corner(g, cx, cy)) continue;
                float d = mg_blobs_in(g->lake[i].b, g->lake[i].nb, (float)(cx - x0), (float)(cy - y0), 0.4f * size, 0.25f * size)
                          + (mg_fbm((float)cx * 0.15f, (float)cy * 0.15f, g->seed + 80) - 0.5f) * 0.5f * size;
                in[cy * g->m + cx] = d;
                got += d > 0;
                // (f: 12 more than the tiles to the map's side, the tiles to a lake's shore)
                float f = g->f[cy * g->m + cx];
                if (d > 0 && (f < apart || fminf(g->half - fabsf((float)(cx - cy)), g->half - fabsf((float)(cx + cy - g->n))) * 0.7071f < 8)) ok = 0;
                for (int j = 0; d > 0 && j < g->np && ok; j++) {
                    float ex = px[j] - (float)cx, ey = py[j] - (float)cy;
                    ok = ex * ex + ey * ey > 18 * 18;
                }
            }
        // (not one that takes the map far past its share)
        if (!ok || got < 20 || (g->lakes >= 2 && water + 0.5f * got > land * g->opt.lake_share)) continue;
        for (int cy = y0 - out; cy <= y0 + out; cy++)
            for (int cx = x0 - out; cx <= x0 + out; cx++) {
                int c = cy * g->m + cx;
                // (in it twice as far out as it is: deep sooner than a sea, or a small lake is shallows all over)
                float f = mg_corner(g, cx, cy) ? in[c] > 0 ? -2 * in[c] : -in[c] : 0;
                if (mg_corner(g, cx, cy) && f < g->f[c]) g->f[c] = g->fc[c] = f;
            }
        g->lake[i].x = x0; g->lake[i].y = y0; g->lake[i].r = r; g->lake[i].size = size;
        g->lakes++;
        water += got;
    }
    free(in);
}
// THE LAND: the layout's continents (mg_layout), each its shape (mg_shapes), and a rough edge to their shores - a quick
// noise (features of some 4 tiles) pushing them up to 3 tiles in and out, fading within 9 tiles of the shore: inlets
// and points, the inland untouched. f is the distance inside the land in tiles. Then the coast's own shapes (the player 2026-11-25 agreed to the list: "small offshore islands, bays and
// peninsulas, and fjords in the cold north"): capes - tongues of land 10 - 18 tiles out to sea -, bays - as far cut
// in -, 1 + n/200 of each (the fjords come after the mountains: mg_fjords); islands, one per MG_MAP_ISLE tiles of the map: of 3 - 7 tiles' size, a
// shape drawn (mg_small_shape: lumpy, long and bent, a crescent round a bay, a chain of islets),
// its shore 8 tiles of water from any other land's - an island, no spit: deep water goes round it (mg_heights). A
// third of them (drawn each; one not placed in 400 tries is made an offshore one) are coastal islands instead: 3 - 8
// tiles of water off their continent's shore, the same 8 from other islands, and a bank to it waded (mg_bank) - to
// their own continent's shore; 5 tiles off the channel as any island (its middle is deep: the continents stay apart
// on foot, mg_afoot says).
// Last the water along the map's edge and in the channel between two continents, whatever is there.
internal void mg_land(struct mg *g) {
    float half = g->half, ox, oy;
    int x, y;
    if (g->dry) {   // the land map: land to the map's side, 12 tiles inside the land there (no coast's shapes anywhere)
        // (the lakes' shapes' draws seeded as mg_shapes seeds them: left at 0 the xorshift stays 0 - every lake of the
        // lakes map one shape, its fish in the same places - the player 2026-12-01: "all lakes have the same shape")
        uint32_t r = g->seed ^ 0x6A09E667u;
        r ^= r >> 16; r *= 0x7FEB352Du; r ^= r >> 15; r *= 0x846CA68Bu; r ^= r >> 16;
        g->rng_shape = r ? r : 1;
        for (y = 0; y <= g->n; y++)
            for (x = 0; x <= g->n; x++) {
                float u = (float)(x - y), v = (float)(x + y - g->n);
                g->f[y * g->m + x] = g->fc[y * g->m + x] = 12 + fminf(half - fabsf(u), half - fabsf(v)) * 0.7071f;
            }
        if (g->lakeland) mg_lakes(g);
        return;
    }
    if (mg_planets(g)) {   // (the sea by the distance to its line, the rim no shore: 12 tiles inside the land there)
        uint32_t r = g->seed ^ 0x6A09E667u;
        r ^= r >> 16; r *= 0x7FEB352Du; r ^= r >> 15; r *= 0x846CA68Bu; r ^= r >> 16;
        g->rng_shape = r ? r : 1;
        float wide = mg_planet_sea(g);
        for (y = 0; y <= g->n; y++)
            for (x = 0; x <= g->n; x++) {
                float along, rim, f;
                mg_planet(g, x, y, &along, &rim);
                f = fminf((fabsf(along) - wide) * 0.7071f, 12 + fmaxf(rim, 0));
                f += (mg_fbm((float)x * 0.11f + 51, (float)y * 0.11f + 77, g->seed + 99) - 0.5f) * 8.0f * (1 - mg_step(2, 9, fabsf(f)));
                g->f[y * g->m + x] = g->fc[y * g->m + x] = rim <= 0 ? -50 : f;
            }
        return;
    }
    mg_shapes(g);
    for (y = 0; y <= g->n; y++)
        for (x = 0; x <= g->n; x++) {
            float best = -1e9f;
            for (int k = 0; k < g->nc; k++) best = fmaxf(best, mg_shape_kept(g, k, mg_shape(g, k, x, y) + g->lift[k], mg_bounds(g, x, y)));
            float f = best * 0.7071f, rough = (mg_fbm((float)x * 0.11f + 51, (float)y * 0.11f + 77, g->seed + 99) - 0.5f) * 8.0f;
            g->f[y * g->m + x] = f + rough * (1 - mg_step(2, 9, fabsf(f)));
        }
    for (int k = 1 + g->n / 200; k > 0; k--)
        if (mg_shore_point(g, 20, &x, &y, &ox, &oy)) { mg_tongue(g, x, y, ox, oy, (float)mg_int(g, 10, 18), (float)mg_int(g, 3, 5), 1); g->capes++; }
    for (int k = 1 + g->n / 200; k > 0; k--)
        if (mg_shore_point(g, 8, &x, &y, &ox, &oy)) { mg_tongue(g, x, y, -ox, -oy, (float)mg_int(g, 8, 14), (float)mg_int(g, 4, 6), -1); g->bays++; }
    memcpy(g->fc, g->f, (size_t)(g->m * g->m) * sizeof *g->fc);
    for (int want = mg_count(g, (float)g->n * (float)g->n / MG_MAP_ISLE * g->opt.islands), t = 0, tie = -1, tries = 0; g->islands < want && g->islands < MG_ISLES && t < 1000 * (want + 5); ) {
        if (tie < 0) { tie = mg_rnd(g) < 0.34f; tries = 0; }
        if (tie && ++tries > 400) tie = 0;
        t += !tie;   // (a coastal island's tries its own 400: the offshore ones as many as before)
        x = mg_int(g, 0, g->n); y = mg_int(g, 0, g->n);
        float r = (float)mg_int(g, 3, 7);
        int i = g->islands;
        g->isle[i].r = r; g->isle[i].tie = 0;
        g->isle[i].nb = mg_small_shape(&g->rng_shape, r, 0, g->isle[i].b, &g->isle[i].reach);
        int reach = (int)g->isle[i].reach + 1, sx, sy;
        float sox, soy, out = 0.8f * (float)reach + (float)mg_int(g, 2, 5);
        // a coastal island's middle out from a shore point by most of its reach and 2 - 5 tiles more (the checks
        // below say whether its gap is right: points drawn anywhere hit that band off the shore a few times in 400)
        if (tie && !mg_shore_point(g, (float)reach, &sx, &sy, &sox, &soy)) continue;
        if (tie) { x = (int)floorf((float)sx + sox * out + 0.5f); y = (int)floorf((float)sy + soy * out + 0.5f); }
        g->isle[i].x = x; g->isle[i].y = y;
        float f = mg_f(g, x, y), u = (float)(x - y), v = (float)(x + y - g->n);
        int clear = tie ? mg_corner(g, x, y) && g->fc[y * g->m + x] <= -3 : f <= -8 && f >= -20;
        clear = clear && fminf(half - fabsf(u), half - fabsf(v)) > (float)reach + 6 && mg_chan(g, x, y) > (float)reach + 5;
        clear = clear && (!tie || g->fc[y * g->m + x] >= -(float)reach - 10);
        // nothing within 4 tiles of it that is within 4 tiles of the land there is (the continents, a cape, an island
        // before); a coastal island: of the islands before, and its continent's shore 3 tiles of water off it at least
        // (a corner within 1.5 of both is in a gap narrower)
        for (int cy = y - reach - 8; clear && cy <= y + reach + 8; cy++)
            for (int cx = x - reach - 8; clear && cx <= x + reach + 8; cx++) {
                if (!mg_corner(g, cx, cy)) continue;
                float in = mg_isle_in(g, cx, cy, i), fo = g->f[cy * g->m + cx], fk = g->fc[cy * g->m + cx];
                clear = !tie ? fo <= -4 || in <= -4 : (fo <= fk + 0.01f || fo <= -4 || in <= -4) && (fk <= -1.5f || in <= -1.5f);
            }
        // its bank: from its shore's corner nearest the continent's shore (fc the highest) to the nearest corner of
        // that shore 1 tile in, within 9 tiles; each end 1.5 tiles further in
        float ax = 0, ay = 0, bx = 0, by = 0, best = -1e9f, len = 1e9f;
        for (int cy = y - reach; clear && tie && cy <= y + reach; cy++)
            for (int cx = x - reach; cx <= x + reach; cx++)
                if (mg_corner(g, cx, cy) && mg_isle_in(g, cx, cy, i) >= 0 && g->fc[cy * g->m + cx] > best) { best = g->fc[cy * g->m + cx]; ax = (float)cx; ay = (float)cy; }
        for (int cy = (int)ay - 10; clear && tie && cy <= (int)ay + 10; cy++)
            for (int cx = (int)ax - 10; cx <= (int)ax + 10; cx++) {
                float ex = (float)cx - ax, ey = (float)cy - ay, d = sqrtf(ex * ex + ey * ey);
                if (mg_corner(g, cx, cy) && g->fc[cy * g->m + cx] >= 1 && d < len && mg_side(g, cx, cy) == mg_side(g, x, y)) { len = d; bx = (float)cx; by = (float)cy; }
            }
        clear = clear && (!tie || (best > -1e8f && len >= 3 && len <= 9));
        if (!clear) continue;
        if (tie) {
            float dx = (bx - ax) / len, dy = (by - ay) / len;
            g->isle[i].tie = 1; g->ties++;
            g->isle[i].ax = ax - 1.5f * dx; g->isle[i].ay = ay - 1.5f * dy; g->isle[i].bx = bx + 1.5f * dx; g->isle[i].by = by + 1.5f * dy;
            g->isle[i].w = 1.6f + 0.6f * mg_rnd(g);
        }
        tie = -1;
        for (int cy = y - reach - 6; cy <= y + reach + 6; cy++)
            for (int cx = x - reach - 6; cx <= x + reach + 6; cx++) {
                if (!mg_corner(g, cx, cy)) continue;
                float in = mg_isle_in(g, cx, cy, i);
                if (in > -6 && in > g->f[cy * g->m + cx]) g->f[cy * g->m + cx] = in;
            }
        g->islands++;
    }
    for (y = 0; y <= g->n; y++)
        for (x = 0; x <= g->n; x++) {
            float u = (float)(x - y), v = (float)(x + y - g->n);
            float edge = fminf(half - fabsf(u), half - fabsf(v)) - 4, channel = mg_chan(g, x, y) - 4;
            g->f[y * g->m + x] = fminf(g->f[y * g->m + x], fminf(edge, channel) * 0.7071f);
            g->fc[y * g->m + x] = fminf(g->fc[y * g->m + x], fminf(edge, channel) * 0.7071f);
        }
}
// THE COAST, its kind at a corner from a noise along it (the player 2026-11-24: "make the ocean beaches more dynamic,
// some wide beaches, (maybe with a cliff behind) some just rocky coasts"): beach 0 .. 1 a wide, flat beach of `width`
// tiles, bluff 0 .. 1 a cliff behind it; rocky 0 .. 1 the land up out of deep water at once; all 0: the plain shore.
internal void mg_coast(const struct mg *g, int x, int y, float *beach, float *width, float *bluff, float *rocky) {
    float c = mg_fbm((float)x * 0.022f + 800, (float)y * 0.022f + 130, g->seed + 50), c2 = mg_noise((float)x * 0.03f + 60, (float)y * 0.03f + 900, g->seed + 51);
    *beach = mg_step(0.56f, 0.64f, c);
    *width = 2 + 4 * mg_step(0.60f, 0.75f, c);
    *bluff = *beach * mg_step(0.5f, 0.6f, c2);
    *rocky = 1 - mg_step(0.36f, 0.44f, c);
    float fjord = g->fjord[y * g->m + x];   // a fjord's shores: rock, no beach
    *rocky = fmaxf(*rocky, fjord); *beach *= 1 - fjord; *bluff *= 1 - fjord;
    float depth, bank = mg_bank(g, x, y, &depth);   // a coastal island's bank comes ashore: no cliff in its way
    *rocky *= 1 - bank; *bluff *= 1 - bank;
}
// a bluff: 1.8 steps up within a tile from `at` tiles inside the land (a cliff: a tile whose corners differ by 1.5
// steps is one), down again to the plain 3 .. 12 tiles behind
internal float mg_bluff(float f, float at) { return 1.8f * mg_step(at, at + 0.8f, f) * (1 - mg_step(at + 3, at + 12, f)); }
internal float mg_start_dist(const struct mg *g, float x, float y);
// the temperature at a place before its height (its bands: cold under -0.3, hot over 0.3), by the climate zones
// ([random_map] map_climate_zones; the player 2026-11-26: "north to south (what we have now), poles (north and south
// are cold with a warm equator), none (no bias based on position, noise only)"): from the far north (-1) to the near
// south (1) along the land; poles: 0.85 in the middle falling to -0.85 at the land's ends (below: times MG_LAT_SLOPE)
// - cold, mild, hot, mild, cold along each, the hot band a quarter of it (from 1 at the middle a half of each
// continent was hot, deserts the most of it); mixed - a noise alone, 2.5 times as strong, its patches of warm and cold
// some 40 tiles across. Then the noise and the climate's shift. The noise's scale is the biome size's
// ([random_map] map_biome_size; normal: 0.0125 a tile - until 2026-11-28 0.025, huge half that): its patches larger or smaller, the
// zones' bands the same. North and south are the map's whatever the layout: with the continents north and south
// the northern one is the colder (poles: each cold at its far end, hot by the channel)
// THE LAND'S NORTH AND SOUTH (the player 2026-12-05, of the land maps' extremes - Landlocked's land 25% hot and 11%
// desert against Two Continents' 12% and 0%, its land out to the map's ends where the others have sea: "maybe the
// range should be based on the heigherst and lowest land tile that can be found?"): the zones run from the land's
// northmost to its southmost, not the map's (lat_lo, lat_hi: mg_steps, once the land is made). Every layout's land
// then runs through the whole range as the land maps' did, and the values once set for the continents' tips (land
// narrowing to its ends) are set for land as wide at its ends as in its middle (the player: "obviusly it needs
// rebalancing after since the current values are balanced for continental and fail on land only maps"): the zones'
// gradient MG_LAT_SLOPE of it, the poles' warm middle from 0.7 to 0.85 (equal cold and hot ends of land as wide
// throughout). Measured 2026-12-05 (Large, seeds 1-3, the land's cold / mild / hot): Landlocked 32/40/28 -> 28/49/23,
// Lakeland 29/41/30 -> 26/49/25, Two Continents 25/52/22 -> 22/58/19, Old World / New World 25/51/25 -> 22/59/20,
// Donut 28/40/32 -> 27/45/28, Archipelago 23/49/28 -> 21/56/22; poles Landlocked 38/42/20 -> 25/51/23, Two Continents
// 16/53/31 -> 11/58/32 (0.6: Landlocked 25/57/18, the continents' hot down to 11-14)
#define MG_LAT_SLOPE 0.75f
// THE BORDERS' ROUGHNESS (the player 2026-12-05: "the biomes espacialy on large size look very smoth, give them some
// roughness noise"): the zones' noise scales with the biome size - at Large its finest detail some 40 tiles across,
// the borders between biomes long smooth curves. A noise of its own at a fixed scale (10, 5 and 2.5 tiles), added to
// the temperature (MG_ROUGH_TEMP of it) and the moisture (mg_wet0), frays every border by a few tiles either way
// whatever the biome size; the shares stay as they were (it averages out)
#define MG_ROUGH_TEMP 0.35f
#define MG_ROUGH_WET 0.3f
internal float mg_rough(int x, int y, uint32_t s) { return mg_fbm((float)x * 0.1f + 17, (float)y * 0.1f + 61, s) - 0.5f; }
internal float mg_temp(const struct mg *g, int x, int y) {
    float k = 0.0125f * g->opt.biome, u = (float)(x - y) / g->half, noise;
    if (g->lat_hi > g->lat_lo) u = 2 * (u - g->lat_lo) / (g->lat_hi - g->lat_lo) - 1;
    noise = mg_fbm((float)x * k + 90, (float)y * k + 40, g->seed + 20) - 0.5f;
    float lat = MG_LAT_SLOPE * (g->opt.zones == MG_ZONES_POLES ? 0.85f - 1.7f * fabsf(u) : g->opt.zones == MG_ZONES_MIXED ? 0 : u);
    return g->opt.temp_spread * (lat + noise * (g->opt.zones == MG_ZONES_MIXED ? 2.5f : 1.0f) + MG_ROUGH_TEMP * mg_rough(x, y, g->seed + 23)) + g->opt.temp;   // (the climate's range)
}
// A MOUNTAIN RANGE (the player 2026-11-24: "cliffs, mountain ranges, rivers flowing from the mountains, increased
// chance for mine in mountains"; then, of the first ones - 5 steps high, in terraces -: "the mountains inland still
// need some work, they should also be a lot higher to justify the snow"): a line from a point well inside the land of
// the continent asked for (10 tiles), a tile a step, turned a little at random each step, n/6 .. n/3 tiles long or
// until it comes within 7 tiles of the shore (shorter than n/12: none) - wherever the starts will be: they are
// placed on the land made (mg_starts). The
// mountain along it: a crest up to 14 steps high - peaks of half to the whole of that by a noise along the line,
// lower towards its ends -, falling to the plain 10 - 15 tiles to either side, steeply by the crest (cliffs) and
// gently at its foot (to walk and build on); a pass every 30 - 45 tiles of the line, the crest down to a fifth for
// 6 tiles and up again over 7 more: a saddle to walk over (the first ones, 2 tiles and up over 4, were none - the
// peaks' flanks beside them filled the notch, the cliff pass the rest). A range has one
// cliff type, by the temperature at its middle (the player 2026-11-24, of mountains with the cold biomes' cliffs on
// top and the default below: "try to stick to a single cliff type"): the winter's but in the hot south, where it is
// the default's and the mountain bare of snow.
#define MG_PEAK 14.0f
internal int mg_range(struct mg *g, int continent) {
    float px[512], py[512];   // (a third of the largest map, 1024 tiles)
    int x0 = mg_int(g, 0, g->n), y0 = mg_int(g, 0, g->n), want = mg_int(g, g->n / 6, g->n / 3), len = 0;
    if (mg_side(g, x0, y0) != continent || mg_f(g, x0, y0) < 10) return 0;
    float x = (float)x0, y = (float)y0, dx = mg_rnd(g) - 0.5f, dy = mg_rnd(g) - 0.5f, dl = sqrtf(dx * dx + dy * dy);
    if (dl < 0.01f) { dx = 1; dy = 0; dl = 1; }
    dx /= dl; dy /= dl;
    for (want = want > 511 ? 511 : want; len < want; len++) {
        px[len] = x; py[len] = y;
        float turn = (mg_rnd(g) - 0.5f) * 0.5f, nx = dx - dy * turn, ny = dy + dx * turn, nl = sqrtf(nx * nx + ny * ny);
        nx /= nl; ny /= nl;
        if (mg_f(g, (int)floorf(x + nx + 0.5f), (int)floorf(y + ny + 0.5f)) < 7) break;
        dx = nx; dy = ny; x += nx; y += ny;
    }
    if (len < g->n / 12 || g->ranges >= MG_RANGES) return 0;
    g->crest += len;
    int pass[16], npass = 0;
    for (int at = mg_int(g, 10, 18); at < len - 8 && npass < 16; at += mg_int(g, 30, 45)) pass[npass++] = at;
    for (int i = 0; i < len; i++) {
        float end = (float)(i < len - 1 - i ? i : len - 1 - i), gap = 99, on = 0;
        for (int j = i - 6; j <= i + 6; j++) {   // (the plateaus under the crest, 6 tiles either way: up onto one as a ridge)
            int k = j < 0 ? 0 : j >= len ? len - 1 : j, kx = (int)floorf(px[k] + 0.5f), ky = (int)floorf(py[k] + 0.5f);
            on += mg_corner(g, kx, ky) ? g->plat[ky * g->m + kx] / 13 : 0;
        }
        for (int k = 0; k < npass; k++) gap = fminf(gap, fabsf((float)(i - pass[k])));
        float wide = (10 + 5 * mg_noise(px[i] * 0.08f, py[i] * 0.08f, g->seed + 60)) * g->opt.mwide, hills = 12 * g->opt.mwide;
        float top = MG_PEAK * g->opt.peak * (0.4f + 0.6f * mg_step(0, 5, end)) * (0.5f + 0.5f * mg_noise((float)i * 0.2f, (float)g->ranges * 7.3f, g->seed + 63))
                    * (0.2f + 0.8f * mg_step(3, 10, gap));
        int reach = (int)(wide + hills) + 1;
        for (int cy = (int)py[i] - reach; cy <= (int)py[i] + reach; cy++)
            for (int cx = (int)px[i] - reach; cx <= (int)px[i] + reach; cx++) {
                if (!mg_corner(g, cx, cy)) continue;
                // (its width wobbles by a quarter at 7 tiles' scale: its flanks' cliffs run straight along the line else)
                float wob = wide * (0.85f + 0.3f * mg_fbm((float)cx * 0.14f + 1, (float)cy * 0.14f + 9, g->seed + 64));
                float ex = (float)cx - px[i], ey = (float)cy - py[i], d = sqrtf(ex * ex + ey * ey), s = 1 - d / wob, by = 1 - d / (wide + hills);
                float v = s > 0 ? top * s * s * sqrtf(sqrtf(s)) : 0;   // (1 - d / wide) ^ 2.25: a sharp crest, a flat foot
                if (by > g->foot[cy * g->m + cx]) g->foot[cy * g->m + cx] = by;
                if (v > 0 && on + v > g->mb[cy * g->m + cx] + g->mt[cy * g->m + cx]) { g->mt[cy * g->m + cx] = v; g->mb[cy * g->m + cx] = on; g->range[cy * g->m + cx] = (uint8_t)(g->ranges + 1); }
            }
    }
    g->range_cliffs[g->ranges] = mg_temp(g, (int)px[len / 2], (int)py[len / 2]) > 0.3f ? CLIFFS_DEFAULT : CLIFFS_WINTER;
    return 1;
}
// A PLATEAU (the player 2026-11-25: "terraces"; 2026-11-29: "platues being ablue to span wieder ranges from a small one
// to half a continent"): flat high ground 2.5 - 4 steps over the plain behind a cliff - a place for a fortress, its
// ramps chokepoints. Its size drawn evenly on a log scale from MG_PLATEAU_MIN tiles' radius to map_plateau_size's
// share of the map's side (no larger than the plateaus' area still owed - mg_steps, by map_plateau_size too - holds), its outline a noise
// at its own scale (bays, spurs, an outlier now and then: the detail grows with it), 5 tiles off the shore at least.
// Its ramps - 4 tiles wide, 6 long, from its middle out - evenly round it from a direction drawn, two and one more
// per 12 tiles of radius (8 at most): a large one is reached from every side. Its middle well inside the land, the
// land within 0.8 of its radius under no plateau yet (their rims may meet: the higher's cliff stands on the lower).
// Made before the ranges, a layer of its own (2026-11-29: the ranges kept off them before; the player: "maybe make
// mountains and platues indpended layer that get mixed with max at the end?" - a range's height counted from the
// plateau: mg_range, mg_heights). Its cliffs are the red rock in the hot south, the winter's in the cold north, the
// default's between, by its middle - one type each, as a range's. tight 0 .. 3: a small map's. -> its area (tiles)
// TIERS (the player 2026-11-29: "maybe even staking platus on platus"; map_plateau_tiers): a plateau of 12 tiles'
// radius and more carries one more three times in four - 0.4 to 0.65 of its radius, its middle where it
// is that much and 6 tiles more inside its rim, its own outline held 6 tiles inside the lower one's rim, 2 - 3.5 steps
// over its top, its own ramps down onto it -, as many tiers as map_plateau_tiers allows. Each tier is a plateau of its
// own (its cliffs' type, its gold), on the one it stands on (base: that one's top).
#define MG_PLATEAU_MIN 5.0f
// tiles inside plateau k's rim at a corner (below 0: outside) - a tier's held 6 inside the one it stands on
internal float mg_plateau_in(const struct mg *g, int k, int cx, int cy) {
    float ex = (float)(cx - g->plateau[k].x), ey = (float)(cy - g->plateau[k].y), r = g->plateau[k].rr, q = 2.2f / r;
    // (and a wobble of 3 tiles either way at 8 tiles' scale, whatever its size - the player 2026-11-30, of a large
    // one's rim: "such a clean strigh cliff looks weired": its own noise at its radius' scale runs straight for long)
    float in = r * (0.55f + 0.9f * mg_fbm((float)cx * q + 3, (float)cy * q + 11, g->plateau[k].sd)) - sqrtf(ex * ex + ey * ey)
               + 6 * (mg_fbm((float)cx * 0.125f + 7, (float)cy * 0.125f + 5, g->plateau[k].sd + 3) - 0.5f);
    return g->plateau[k].parent >= 0 ? fminf(in, mg_plateau_in(g, g->plateau[k].parent, cx, cy) - 6) : fminf(in, g->f[cy * g->m + cx] - 5);   // (off the shore)
}
// plateau k laid: its height raised over its base inside its rim, but for its ramps - 4 tiles wide, 6 long, from its
// middle out, evenly round it from a direction drawn, two and one more per 12 tiles of radius (8 at most) -> its
// area (tiles on top)
internal int mg_plateau_lay(struct mg *g, int k) {
    float r = g->plateau[k].rr, base = g->plateau[k].base, high = g->plateau[k].high, rx[8], ry[8], a0 = mg_rnd(g) * 6.2831853f, area = 0;
    int ramps = 2 + (int)(r / 12), x0 = g->plateau[k].x, y0 = g->plateau[k].y, reach = (int)(r * 1.45f) + 8;
    ramps = ramps > 8 ? 8 : ramps;
    for (int j = 0; j < ramps; j++) {   // every PC builds the map from the seed: the same bits on each (detmath.h)
        float a = a0 + 6.2831853f * (float)j / (float)ramps;
        rx[j] = sim_cosf(a), ry[j] = sim_sinf(a);
    }
    for (int cy = y0 - reach; cy <= y0 + reach; cy++)
        for (int cx = x0 - reach; cx <= x0 + reach; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float in = mg_plateau_in(g, k, cx, cy), ex = (float)(cx - x0), ey = (float)(cy - y0), w = 0;
            if (in < -4) continue;
            for (int j = 0; j < ramps; j++)
                if (ex * rx[j] + ey * ry[j] > 0) w = fmaxf(w, 1 - mg_step(2.0f, 3.5f, fabsf(ex * ry[j] - ey * rx[j])));
            float steep = mg_step(0, 0.9f, in), up = base + high * (steep + (mg_step(-3, 3, in) - steep) * w);
            area += in > 0;
            if (up > g->plat[cy * g->m + cx]) { g->plat[cy * g->m + cx] = up; g->pid[cy * g->m + cx] = (uint8_t)(MG_RANGES + 1 + k); }
        }
    g->plateau[k].area = (int)area;
    return (int)area;
}
// a plateau's entry: its middle, radius, height over its base -> its index (-1: none left)
internal int mg_plateau_add(struct mg *g, int x0, int y0, float r, float high, float base, int parent) {
    if (g->plateaus >= MG_PLATEAUS) return -1;
    int k = g->plateaus++;
    g->plateau[k].x = x0; g->plateau[k].y = y0; g->plateau[k].r = (int)r; g->plateau[k].rr = r; g->plateau[k].high = high;
    g->plateau[k].base = base; g->plateau[k].parent = parent; g->plateau[k].sd = g->seed + 90 + 7 * (uint32_t)k; g->plateau[k].area = 0;
    float temp = mg_temp(g, x0, y0);
    g->range_cliffs[MG_RANGES + k] = parent >= 0 ? g->range_cliffs[MG_RANGES + parent] : temp > 0.3f ? CLIFFS_ROCKY : temp < -0.3f ? CLIFFS_WINTER : CLIFFS_DEFAULT;
    return k;
}
internal int mg_plateau(struct mg *g, int continent, int tight, float owed) {
    float hi = fmaxf(MG_PLATEAU_MIN + 2, (float)g->n * g->opt.psize);
    float r = MG_PLATEAU_MIN * sim_powf(hi / MG_PLATEAU_MIN, mg_rnd(g));
    r = fmaxf(MG_PLATEAU_MIN, fminf(r, sqrtf(fmaxf(owed, 0) * 1.2f / 3.14159f)));
    int x0 = mg_int(g, 0, g->n), y0 = mg_int(g, 0, g->n), ir = (int)r;
    if (g->plateaus >= MG_PLATEAUS || mg_side(g, x0, y0) != continent || mg_f(g, x0, y0) < fminf(0.5f * r, 30.0f) + (float)(10 - 2 * tight)) return 0;
    for (int cy = y0 - ir; cy <= y0 + ir; cy += 3)
        for (int cx = x0 - ir; cx <= x0 + ir; cx += 3)
            if (mg_corner(g, cx, cy) && (cx - x0) * (cx - x0) + (cy - y0) * (cy - y0) <= (int)(0.64f * r * r) && g->plat[cy * g->m + cx] > 0) return 0;
    int k = mg_plateau_add(g, x0, y0, r, 2.5f + 1.5f * mg_rnd(g), 0, -1), area = mg_plateau_lay(g, k);
    for (int tier = 1; tier < g->opt.tiers && g->plateau[k].rr >= 12 && mg_rnd(g) < 0.75f; tier++) {   // (the tiers on it)
        float cr = fmaxf(MG_PLATEAU_MIN, g->plateau[k].rr * (0.4f + 0.25f * mg_rnd(g)));
        int c = -1;
        for (int t = 0; t < 30 && c < 0; t++) {
            int cx = g->plateau[k].x + mg_int(g, -(int)(0.6f * g->plateau[k].rr), (int)(0.6f * g->plateau[k].rr));
            int cy = g->plateau[k].y + mg_int(g, -(int)(0.6f * g->plateau[k].rr), (int)(0.6f * g->plateau[k].rr));
            if (mg_corner(g, cx, cy) && mg_plateau_in(g, k, cx, cy) >= 0.6f * cr + 6) c = mg_plateau_add(g, cx, cy, cr, 2.0f + 1.5f * mg_rnd(g), g->plateau[k].base + g->plateau[k].high, k);
        }
        if (c < 0) break;
        mg_plateau_lay(g, c);
        k = c;
    }
    return area;
}
// FJORDS (the player 2026-11-25: "fjords in the cold north"; 2026-11-29, of them cut wherever it was cold, before the
// mountains: "does looking a geography feature behind temprature really make sence? they also usual dont look great
// right now", then "go ahead, tie them to mountains"): the sea up a valley where a mountain range comes near the coast,
// as a glacier carved it - after the ranges, before the heights; a climate makes their look only (snow, rock, forest).
// A shore point (mg_shore_point) with a range MG_FJORD_HIGH steps high within 30 tiles inland, its mouth 24 tiles from
// another's; from 3 tiles out at sea up the land, at each tile the way of three (straight on, a little to either side)
// whose ground 4 tiles ahead is the lowest - the valley between the heights -, drawn to the range's highest point it
// saw, turning half of that; until the range is MG_FJORD_HEAD steps high under it (its head at the mountain's flank)
// or 16 - 34 tiles; one under 12 none. Its water 7 tiles wide at the mouth narrowing to 3 four tiles from the head and
// to a point there (a round end first, the player: "still have the round end in water"), on up the land as a creek and
// a gully (mg_fjord_tails), its outline wavering a little; half of them with a side arm (6 - 12 tiles from a third to two thirds up, as wide as the fjord
// there and narrowing). Its shores rock (g->fjord, mg_coast), and the mountains stand up to them (mg_heights: their
// fade by the shore by the land before the fjords, f0), rising no more than 0.8 steps a tile off its water, on high
// ground it cuts through (2.2 steps up from 1 to 4 tiles off, down to the plain from 3 - 9 tiles off, by a noise, over
// 10 more): the rocky shore's cliff, a
// steep slope behind it (first 1 step and 1.1 a tile, and 5 to 2 tiles of water: two cliffs a side and the water
// between them all but gone, a head a cliff; then the shore's bluff alone: dikes either side). 1 + n/150 of them (by the side: a coast grows with it), times map_fjords; none without a range.
#define MG_FJORD_HIGH 6.0f   // a range's height inland a fjord needs (steps: a crest is up to MG_PEAK; both times the mountains' size)
#define MG_FJORD_HEAD 4.5f   // the range's height under its head
#define MG_FJORD_LEN 64      // a fjord's tiles at most
internal float mg_fjord_low(const struct mg *g, float x, float y) {   // how high the ground will be there (a mountain, a plateau)
    int cx = (int)floorf(x + 0.5f), cy = (int)floorf(y + 0.5f);
    return mg_corner(g, cx, cy) ? fmaxf(g->plat[cy * g->m + cx], g->mb[cy * g->m + cx] + g->mt[cy * g->m + cx]) : 99.0f;
}
// its way from (x, y), (dx, dy) on, at most len tiles (aim: drawn to (tx, ty)) into px, py: the points, a tile apart;
// it ends on ground `stop` high (mg_fjord_low)
internal int mg_fjord_way(struct mg *g, float x, float y, float dx, float dy, int len, int aim, float tx, float ty, float stop, float *px, float *py) {
    int n = 0;
    for (; n < len && n < MG_FJORD_LEN; n++) {
        if (!mg_corner(g, (int)x, (int)y) || mg_chan(g, (int)x, (int)y) < 8) break;
        px[n] = x; py[n] = y;
        if (mg_fjord_low(g, x, y) >= stop) { n++; break; }
        float best = 1e9f, bx = dx, by = dy, ax = tx - x, ay = ty - y, al = sqrtf(ax * ax + ay * ay);
        if (al > 0.01f) { ax /= al; ay /= al; }
        for (int k = -1; k <= 1; k++) {
            float c = k ? 0.9553f : 1, s = 0.2955f * (float)k;   // (cos, sin of 0.3)
            float nx = dx * c - dy * s, ny = dx * s + dy * c, ex = x + 4 * nx, ey = y + 4 * ny;
            float score = mg_fjord_low(g, ex, ey) + (aim ? 3 * (1 - (nx * ax + ny * ay)) : 0) + (mg_rnd(g) - 0.5f);
            if (n > 4 && mg_f(g, (int)ex, (int)ey) < 0) score += 100;   // not out into other water
            if (score < best) { best = score; bx = nx; by = ny; }
        }
        float nx = dx + bx, ny = dy + by, nl = sqrtf(nx * nx + ny * ny);   // half the turn: a gentle bend
        dx = nx / nl; dy = ny / nl; x += dx; y += dy;
    }
    return n;
}
// its water cut along the points, half wide hw0 at the first, hw1 at the fourth from the last, the last three narrowing
// to under half of that: a point, the creek on from it (mg_fjord_tails) - not a round end
internal void mg_fjord_cut(struct mg *g, const float *px, const float *py, int n, float hw0, float hw1) {
    for (int i = 0, last = n > 4 ? n - 4 : 0; i < n; i++) {
        float hw = hw0 + (hw1 - hw0) * fminf(1, (float)i / (float)(last > 0 ? last : 1)) + 0.6f * (mg_noise((float)i * 0.3f, px[0] * 0.37f + py[0], g->seed + 120) - 0.5f);
        if (i > last) hw *= 1 - 0.55f * (float)(i - last) / 3;
        // (out to 24 tiles: f and fd are distances the heights read that far - the fjord's high ground to 19 tiles off;
        // 8 tiles, its first box, cut the high ground off at the box's edges: straight walls along the map's axes)
        for (int cy = (int)py[i] - 24; cy <= (int)py[i] + 25; cy++)
            for (int cx = (int)px[i] - 24; cx <= (int)px[i] + 25; cx++) {
                if (!mg_corner(g, cx, cy)) continue;
                int c = cy * g->m + cx;
                float ex = (float)cx - px[i], ey = (float)cy - py[i], d = sqrtf(ex * ex + ey * ey), by = 1 - mg_step(hw + 1.5f, hw + 4.5f, d);
                if (d - hw < g->f[c]) g->f[c] = d - hw;
                if (d - hw < g->fc[c]) g->fc[c] = d - hw;
                if (d - hw < g->fd[c]) g->fd[c] = d - hw;
                if (by > g->fjord[c]) g->fjord[c] = by;
            }
    }
}
internal void mg_fjords(struct mg *g) {
    memcpy(g->f0, g->f, (size_t)(g->m * g->m) * sizeof *g->f0);
    for (int i = 0; i < g->m * g->m; i++) g->fd[i] = 99.0f;
    // (the land maps: no sea, no fjord - but f0 and fd are the mountains' too, mg_heights: left at 0 they held every
    // range down flat - the player 2026-12-02: "mountains dont work on the landlocked map")
    if (g->dry) return;
    float px[2][MG_FJORD_LEN], py[2][MG_FJORD_LEN], mouth[16][2];
    int x, y;
    for (int want = mg_count(g, (float)(1 + g->n / 150) * g->opt.fjords), t = 0; g->fjords < want && g->fjords < 16 && t < 400 * (want + 1); t++) {
        float ox, oy, top = 0, tx = 0, ty = 0;
        if (!mg_shore_point(g, 8, &x, &y, &ox, &oy)) continue;
        int crowded = 0;
        for (int k = 0; k < g->fjords; k++) crowded |= fabsf(mouth[k][0] - (float)x) + fabsf(mouth[k][1] - (float)y) < 24;
        if (crowded) continue;
        for (int a = 6; a <= 30; a += 2)   // the heights inland: a cone up the land
            for (int s = -a / 2; s <= a / 2; s += 2) {
                float cx = (float)x - ox * (float)a - oy * (float)s, cy = (float)y - oy * (float)a + ox * (float)s, h = mg_fjord_low(g, cx, cy);
                if (h < 90 && h > top) { top = h; tx = cx; ty = cy; }
            }
        if (top < MG_FJORD_HIGH * g->opt.peak) continue;
        int n0 = mg_fjord_way(g, (float)x + ox * 3, (float)y + oy * 3, -ox, -oy, mg_int(g, 16, 34), 1, tx, ty, MG_FJORD_HEAD * g->opt.peak, px[0], py[0]);
        if (n0 < 12) continue;
        float hw0 = 3.4f, hw1 = 1.6f;
        mg_fjord_cut(g, px[0], py[0], n0, hw0, hw1);
        {   // its way on past the water, up into the mountain: a creek, then a gully (dug once the ground is made)
            float dx = px[0][n0 - 1] - px[0][n0 - 2], dy = py[0][n0 - 1] - py[0][n0 - 2], dl = sqrtf(dx * dx + dy * dy);
            g->ftail[g->fjords].n = dl > 0.01f ? mg_fjord_way(g, px[0][n0 - 1], py[0][n0 - 1], dx / dl, dy / dl, mg_int(g, 10, 18), 1, tx, ty, 99.0f,
                                                              g->ftail[g->fjords].x, g->ftail[g->fjords].y) : 0;
        }
        if (mg_rnd(g) < 0.5f) {   // a side arm
            int at = mg_int(g, n0 / 3, 2 * n0 / 3);
            float side = mg_rnd(g) < 0.5f ? -1.0f : 1.0f, turn = side * (0.6f + 0.4f * mg_rnd(g));
            float dx = px[0][at + 1] - px[0][at - 1], dy = py[0][at + 1] - py[0][at - 1], dl = sqrtf(dx * dx + dy * dy);
            dx /= dl; dy /= dl;
            float c = sim_cosf(turn), s = sim_sinf(turn), hw = hw0 + (hw1 - hw0) * (float)at / (float)(n0 - 1);
            int n1 = mg_fjord_way(g, px[0][at], py[0][at], dx * c - dy * s, dx * s + dy * c, mg_int(g, 6, 12), 0, 0, 0, MG_FJORD_HEAD * g->opt.peak, px[1], py[1]);
            if (n1 > 2) mg_fjord_cut(g, px[1], py[1], n1, hw * 0.8f, 0.8f);
        }
        mouth[g->fjords][0] = (float)x; mouth[g->fjords][1] = (float)y;
        g->fjords++;
    }
}
// THE FJORDS' WAYS ON past their water, once the ground is made (the player 2026-11-29: "still have the round end in
// water, maybe let it dig channels that dont reach water too? aswell as only one vertex wide?"): 10 - 18 tiles more
// the fjord's way up the land (mg_fjord_way, to the range's top, its height no stop), a floor dug along it - 1.6 steps
// under the ground at the head, less further up, none at its end: under the water (low ground by the head) a creek
// one corner wide (mg_creek_dig), over it a dry gully notched into the slope, fading out up the mountain
#define MG_CREEK_DEEP 0.45f   // a creek's corner under the water (steps: shallows a land unit walks, under the 0.75)
#define MG_CREEK_BANK 0.6f    // its next corners over that: 0.15 over the water
internal void mg_creek_dig(struct mg *g, float qx, float qy, float bed, float bank);
internal void mg_fjord_tails(struct mg *g) {
    for (int k = 0; k < g->fjords; k++) {
        int n = g->ftail[k].n;
        const float *tx = g->ftail[k].x, *ty = g->ftail[k].y;
        float bed[24];
        for (int i = 0; i < n; i++) {   // (the ground under it before any of it is dug)
            int cx = (int)floorf(tx[i] + 0.5f), cy = (int)floorf(ty[i] + 0.5f);
            bed[i] = mg_corner(g, cx, cy) ? g->h[cy * g->m + cx] - 1.6f * (1 - (float)i / (float)n) : 0;
        }
        for (int i = 0; i + 1 < n; i++)
            for (float t = 0; t < 1; t += 0.35f) {
                float fl = bed[i] + (bed[i + 1] - bed[i]) * t;
                mg_creek_dig(g, tx[i] + (tx[i + 1] - tx[i]) * t, ty[i] + (ty[i + 1] - ty[i]) * t, fl < 0 ? -MG_CREEK_DEEP : fl, fl < 0 ? MG_CREEK_BANK : 0.5f);
            }
    }
}
// EROSION (the player 2026-11-29: "you know these erosion lines real mountains have?" - the gullies down a mountain's
// flanks, the spurs standing between them): from starts on a grid over the map - a cell MG_GULLY_CELL tiles a side
// (narrower by the option: map_erosion's factor), one corner a cell at a place drawn by the seed (mg_lattice: no
// draw of the map's own, the rest of the map as without them), where a range is 2.5 steps high or more - the
// steepest way down, corner by corner, to the range's foot, to low ground or a fjord, or where it goes no lower; dug
// along it (mg_creek_dig: a corner wide, its walls as steep as the slope round it needs) under the ground as it was,
// deeper the further down - water gathers - to MG_GULLY_DEEP, fading out over the foot; never up (a bed no higher
// than the one above it) and never under the water. Two that meet run on as one. A PLATEAU'S RIM (2026-11-30, step 5
// of the plateaus' overhaul) has its own: from starts on a grid of their own (cells MG_RIM_CELL a side - closer, they ran
// together: the rim a slope all round), on a plateau or tier of 8 tiles' radius
// and more where it is the top, 2 - 7 tiles inside its rim, straight out across it (against the rim's distance's rise)
// to 5 tiles past it - deeper to the rim, half its height there, then down the cliff with the ground to its foot:
// notches in the escarpment, its lip still a cliff (a ramp is the plateau's own, or mg_ramp_way's)
#define MG_GULLY_CELL 5.0f    // a start per cell at Normal
#define MG_GULLY_DEEP 1.6f    // steps under the ground at most (times the mountains' height ^ 0.7: a longer flank's deeper)
#define MG_GULLY_MAX 64       // corners a gully's way at most
#define MG_RIM_CELL 8.0f      // a rim's start per cell at Normal
internal void mg_erosion(struct mg *g) {
    if (g->opt.erosion <= 0) return;
    float cell = MG_GULLY_CELL / sqrtf(g->opt.erosion);
    int cells = (int)((float)g->n / cell) + 1;
    for (int cy = 0; cy < cells; cy++)
        for (int cx = 0; cx < cells; cx++) {
            int x = (int)(((float)cx + mg_lattice(cx, cy, g->seed + 140)) * cell), y = (int)(((float)cy + mg_lattice(cx, cy, g->seed + 141)) * cell);
            if (!mg_corner(g, x, y) || g->mt[y * g->m + x] < 2.5f || g->plat[y * g->m + x] >= g->mb[y * g->m + x] + g->mt[y * g->m + x]) continue;
            int px[MG_GULLY_MAX], py[MG_GULLY_MAX], k = 0;
            float was[MG_GULLY_MAX], fade[MG_GULLY_MAX];
            for (;;) {   // (the way first, the ground as it was along it: a gully's own digging steers it no further)
                int i = y * g->m + x;
                px[k] = x; py[k] = y; was[k] = g->h[i]; fade[k] = mg_step(0.3f, 2.0f, g->mt[i]);
                if (++k == MG_GULLY_MAX || g->mt[i] < 0.3f || g->h[i] < 0.5f || g->fd[i] < 4 || g->plat[i] >= g->mb[i] + g->mt[i]) break;
                int bx = x, by = y;
                float best = 0;   // (the steepest: the most drop a tile)
                for (int d = 0; d < 8; d++) {
                    static const int8_t dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
                    int ux = x + dx[d], uy = y + dy[d];
                    if (!mg_corner(g, ux, uy)) continue;
                    float drop = (g->h[i] - g->h[uy * g->m + ux]) / (d < 4 ? 1.0f : 1.4142f);
                    if (drop > best) { best = drop; bx = ux; by = uy; }
                }
                if (bx == x && by == y) break;
                x = bx; y = by;
            }
            if (k < 4) continue;
            float bed[MG_GULLY_MAX], way = 0, deep = MG_GULLY_DEEP * sim_powf(g->opt.peak, 0.7f);
            for (int j = 0; j < k; j++) {
                if (j) way += (px[j] != px[j - 1] && py[j] != py[j - 1]) ? 1.4142f : 1.0f;
                bed[j] = fmaxf(0.3f + g->mb[py[j] * g->m + px[j]], was[j] - fminf(deep, 0.15f * way) * fade[j]);
                if (j && bed[j] > bed[j - 1]) bed[j] = bed[j - 1];
            }
            for (int j = 0; j + 1 < k; j++)
                for (float t = 0; t < 1; t += 0.35f)
                    mg_creek_dig(g, (float)px[j] + (float)(px[j + 1] - px[j]) * t, (float)py[j] + (float)(py[j + 1] - py[j]) * t, bed[j] + (bed[j + 1] - bed[j]) * t, 0.15f);
            g->gullies++;
        }
    float rcell = MG_RIM_CELL / sqrtf(g->opt.erosion);
    int rcells = (int)((float)g->n / rcell) + 1;
    for (int cy = 0; cy < rcells; cy++)   // (the rims')
        for (int cx = 0; cx < rcells; cx++) {
            int x = (int)(((float)cx + mg_lattice(cx, cy, g->seed + 142)) * rcell), y = (int)(((float)cy + mg_lattice(cx, cy, g->seed + 143)) * rcell);
            if (!mg_corner(g, x, y) || !mg_corner(g, x - 1, y - 1) || !mg_corner(g, x + 1, y + 1)) continue;
            int i = y * g->m + x, k = (int)g->pid[i] - MG_RANGES - 1;
            if (k < 0 || k >= g->plateaus || g->plateau[k].rr < 8 || g->plat[i] < g->mb[i] + g->mt[i]) continue;
            float in = mg_plateau_in(g, k, x, y);
            if (in < 2 || in > 7) continue;
            float gx = mg_plateau_in(g, k, x + 1, y) - mg_plateau_in(g, k, x - 1, y), gy = mg_plateau_in(g, k, x, y + 1) - mg_plateau_in(g, k, x, y - 1), gl = sqrtf(gx * gx + gy * gy);
            if (gl < 0.01f) continue;
            gx /= -gl; gy /= -gl;
            float len = in + 5, top = g->h[i], bed = top, floor = g->plateau[k].base + 0.3f;
            for (float t = 0; t <= len; t += 0.35f) {
                float qx = (float)x + gx * t, qy = (float)y + gy * t;
                int ix = (int)floorf(qx + 0.5f), iy = (int)floorf(qy + 0.5f);
                if (!mg_corner(g, ix, iy)) break;
                float ground = g->h[iy * g->m + ix], want = t <= in ? top - 0.5f * g->plateau[k].high * t / in : ground;
                bed = fmaxf(floor, fminf(bed, want));
                mg_creek_dig(g, qx, qy, bed, 0.15f);
            }
            g->rim_gullies++;
        }
}
// the high ground a fjord cuts through at a corner (steps): up 2.2 from 1 to 4 tiles off the water, held to 3 - 9 tiles
// off the fjord's (a noise) and down to the plain over 10 more - the shore's bluff alone fell back behind it (a
// channel between two dikes), its edge at one distance all round a rim the fjord's shape. A river's valley leaves it
// as a mountain's flank (mg_river_dig: cut off at the valley's edge it stood there as a straight wall)
internal float mg_fjord_high(const struct mg *g, int x, int y) {
    float fd = g->fd[y * g->m + x];
    if (fd > 30) return 0;
    float rim = 3 + 6 * mg_fbm((float)x * 0.08f + 300, (float)y * 0.08f + 12, g->seed + 121);
    return 2.2f * mg_step(1, 4, g->f[y * g->m + x]) * (1 - mg_step(rim, rim + 10, fd));
}
// the sea's bed d tiles out from the shore: a shelf falling s steps a tile to 1.5 steps down, then its slope, `steep`
// steps a tile (mg_heights joins it to the floor)
internal float mg_sea_bed(float d, float s, float steep) {
    float shelf = 1.5f / s;
    return d < shelf ? -s * d : -1.5f - steep * (d - shelf);
}
// THE SEA'S FLOOR (the player 2026-11-27: "varry the seafloor, most of it is flat at -10, when going to -24 for deep
// sea is possible" - the editor's -24 are 12 steps: its unit is half a step): 3.5 steps down by the land, deeper the
// further out (+3.5 from 6 to 40 tiles off any land), basins and rises some 50 tiles across (+0 .. 4), trenches out
// in the open sea (+2.5 along a noise's middle line, some 5 tiles wide), a fine noise (+-0.4) so no stretch of it is
// flat; at most 11.75 steps down, met smoothly. d: tiles to the nearest land
internal float mg_sea_floor(const struct mg *g, int x, int y, float d) {
    float fx = (float)x, fy = (float)y, out = mg_step(6, 40, d);
    float basin = mg_step(0.3f, 0.7f, mg_fbm(fx * 0.02f + 211, fy * 0.02f + 97, g->seed + 110));
    float trench = mg_step(0.85f, 0.97f, 1 - fabsf(2 * mg_noise(fx * 0.03f + 7, fy * 0.03f + 300, g->seed + 111) - 1));
    float down = 3.5f + 3.5f * out + 4.0f * basin + 2.5f * out * trench + 0.8f * (mg_fbm(fx * 0.12f + 5, fy * 0.12f + 61, g->seed + 112) - 0.5f);
    return mg_smax(-down, -11.75f, 1.5f);
}
// THE HILL LANDS (the player 2026-11-30: "the last feature needed woul be hilllands i think (seperate from the general
// terrain sloping and elevation) they would also mix with the 2 other terrain feature via max"; the plain's rolling
// hills stay as they were - "they also function as a moidier fro plateus etc, hilland would be a feature on top"): a
// country raised over the plain with big hills on it, where a slow noise of its own (its patches some 80 tiles
// across) is over the level that puts map_hills' share of the land under it (15 % at normal, 45 % at lots: of the
// land 6 tiles inside the shore), fading in over 16 tiles from 4 tiles off the shore. It is raised by a fifth of its
// height, the hills on it the rest - up to 8 steps (16 in the editor's numbers), some 22 tiles apart, smaller ones on
// their flanks - and never a cliff: no steeper than MG_HILL_SLOPE (a third of its height on the hills' rim were
// round mounds, a low plateau rather than hill country; the edge's ramp as wide as the noise's spread left most of
// it on the ramp, its hills half as high). map_hill_size their height and width together, as steep at every size.
// A layer of its own (g->hl), mixed with the ranges and the plateaus by max (mg_heights): a range rises out of a
// hill land, a hill higher than a plateau through its top; a river through it a valley (mg_hill_valley)
#define MG_HILL_SHARE 0.15f
#define MG_HILL_HIGH 8.0f
#define MG_HILL_SLOPE 0.65f
internal float mg_hill_region(const struct mg *g, int x, int y) {
    float q = 0.012f / g->opt.hwide;
    return mg_fbm((float)x * q + 611, (float)y * q + 87, g->seed + 150);
}
internal void mg_hill_lands(struct mg *g) {
    if (g->opt.hills <= 0) return;
    int hist[256] = { 0 }, all = 0, under = 0;
    for (int y = 0; y <= g->n; y++)
        for (int x = 0; x <= g->n; x++)
            if (mg_corner(g, x, y) && g->f[y * g->m + x] >= 6) {
                float r = mg_hill_region(g, x, y);
                hist[r <= 0 ? 0 : r >= 1 ? 255 : (int)(r * 256)]++;
                all++;
            }
    float want = fminf(0.9f, MG_HILL_SHARE * g->opt.hills) * (float)all, got = 0;
    int b = 255;
    for (; b > 0 && got + (float)hist[b] < want; b--) got += (float)hist[b];
    float mid = (float)b / 256, lo = mid - 0.05f, hi = mid + 0.05f;   // (the land over mid: the share)
    float high = MG_HILL_HIGH * g->opt.hhigh, wide = g->opt.hwide, q = 0.045f / wide;
    for (int y = 0; y <= g->n; y++)
        for (int x = 0; x <= g->n; x++) {
            int i = y * g->m + x;
            float f = g->f[i], r;
            if (!mg_corner(g, x, y) || f <= 0 || (r = mg_hill_region(g, x, y)) <= lo) continue;
            under += f >= 6 && r > mid;
            float in = mg_step(lo, hi, r) * mg_step(4, 4 + 16 * wide, f);
            float hn = 0.58f * mg_noise((float)x * q + 51, (float)y * q + 13, g->seed + 151) + 0.3f * mg_noise((float)x * 2 * q + 9, (float)y * 2 * q + 77, g->seed + 152)
                       + 0.12f * mg_noise((float)x * 4 * q + 5, (float)y * 4 * q + 3, g->seed + 153);
            g->hl[i] = high * in * (0.2f + 0.8f * mg_step(0.3f, 0.8f, hn));
        }
    // no steeper than MG_HILL_SLOPE a tile anywhere, 1.41 times that across one (the cliffs' 1.2 off): the layer
    // lowered where it is, a sweep each way. The fade by the shore reads f, which is steep in places (2 a tile where
    // a lobe's shore bends) - unswept, 20 - 50 tiles a map were cliffs at normal, some hundred at huge
    for (int pass = 0; pass < 2; pass++)
        for (int k = 0; k <= g->n; k++)
            for (int j = 0; j <= g->n; j++) {
                int y = pass ? g->n - k : k, x = pass ? g->n - j : j, dy = pass ? 1 : -1;
                float *v = &g->hl[y * g->m + x];
                if (*v <= 0) continue;
                for (int e = 0; e < 4; e++) {   // (the corners swept before this one: beside it, and the row before's three)
                    int nx = x + (e == 0 ? dy : e - 2), ny = y + (e == 0 ? 0 : dy);
                    if (nx < 0 || ny < 0 || nx > g->n || ny > g->n) continue;
                    *v = fminf(*v, g->hl[ny * g->m + nx] + MG_HILL_SLOPE * (e == 1 || e == 3 ? 1.414f : 1));
                }
            }
    g->hill_share = all ? 100 * under / all : 0;
}
// THE HEIGHTS. The plain shore rises 0.3 steps a tile to the plain at 1 step, the sea falls as gently to 1.5 steps
// down and on more steeply to its floor (mg_sea_floor); a wide beach lies nearly flat for its width (0.08 a tile, the sea before it shallow twice as far), a rocky
// coast and a beach's bluff are cliffs. Inland the plain swells by up to 0.8 steps; HILL COUNTRY (the player
// 2026-11-25: "hills as well as lakes would be my first ideas") where a slow third layer - the land's roughness, as
// temperature and moisture are layers - says so, and as foothills within 12 tiles of a range: rolling hills of up to
// 3 steps, some 14 tiles across, never a cliff (0.8 steps a tile at their steepest). The mountains (the ranges
// before: g->mt) keep 5 tiles off the shore, a noise makes their sides rugged (0.75 .. 1.25 of their height).
// SPACE, its corners at the water's level (0: dry - the game's water is under it): no water, no cliff by its own (the
// rim's ground goes down to it within 5 tiles, mg_heights) - again after all that digs (mg_steps). THE LIP: a space
// tile's corners beside the water raised to the level too, else the tile were water whatever its texture. Both 0 since
// the player 2026-12-05: "space points should always be height 0, as should the thin land border around water on
// planets" - until then space 0.1 and the lip a rock rim a step up, a cliff over the sea; the sea's end stays apart on
// foot without it (space tiles are no walker's, mg_kinds; g->afoot in the log line)
#define MG_LIP 0.0f
internal void mg_space_keep(struct mg *g) {
    for (int y = 0; mg_planets(g) && y <= g->n; y++)
        for (int x = 0; x <= g->n; x++) {
            int c = y * g->m + x;
            if (!mg_space(g, x, y)) continue;
            g->h[c] = 0; g->bare[c] = 0;
            g->mt[c] = g->mb[c] = g->plat[c] = g->hl[c] = g->foot[c] = 0;
            g->range[c] = g->pid[c] = 0;
        }
    // a sea's or lake's corner of a space tile: the lip (a corner under water there was a rim dipping under the level
    // and no water drawn on the tile)
    for (int y = 0; mg_planets(g) && y < g->n; y++)
        for (int x = 0; x < g->n; x++) {
            if (!mg_space_tile(g, x, y)) continue;
            for (int k = 0; k < 4; k++) {
                int c = (y + (k >> 1)) * g->m + x + (k & 1);
                if (g->h[c] < 0) g->h[c] = g->bare[c] = MG_LIP;
            }
        }
}
internal void mg_heights(struct mg *g) {
    for (int y = 0; y <= g->n; y++)
        for (int x = 0; x <= g->n; x++) {
            float f = g->f[y * g->m + x], hn = mg_fbm((float)x * 0.035f + 17, (float)y * 0.035f + 5, g->seed + 10), beach, width, bluff, rocky;
            mg_coast(g, x, y, &beach, &width, &bluff, &rocky);
            if (f < 0) {
                // the sea: its shelf, then its slope down to its floor (mg_sea_bed, mg_sea_floor). The shelf's first
                // 0.75 steps are shallows a land unit walks through (map.c tile_is_shallows) - 5 tiles of them off a
                // wide beach. The continents' bed and each island's are their own, the shallower of them taken
                // (smoothly: a trough between): f holds an island's shape only 6 tiles out (mg_land) - the bed by f
                // alone was a shallow shelf round an island and a step down to the floor there (the player
                // 2026-11-27: "remove that shallow ring ... it should join the seafloor height at some point").
                // An island's shelf falls 0.4 steps a tile at least: no wading out to it, and a ring 3 - 5 tiles off
                // an offshore island's shore is deep; a coastal island's bank rises over all that (mg_bank). The
                // channel between the continents is deep whatever is in it
                float s = 0.3f - 0.15f * beach + 1.0f * rocky, steep = 0.6f + 0.6f * rocky, d = -g->fc[y * g->m + x];
                float deep = mg_sea_bed(d, s, steep);
                int ring = 0;
                for (int i = 0; i < g->islands; i++) {
                    int reach = (int)g->isle[i].reach + 24;
                    if (abs(x - g->isle[i].x) > reach || abs(y - g->isle[i].y) > reach) continue;
                    float in = mg_isle_in(g, x, y, i);
                    ring |= !g->isle[i].tie && in > -5 && in < -3;
                    deep = mg_smax(deep, mg_sea_bed(-in, fmaxf(s, 0.4f), steep), 1.0f);
                    d = fminf(d, -in);
                }
                deep = mg_smax(deep, mg_sea_floor(g, x, y, d), 2.0f);
                float bank;
                if (ring) deep = fminf(deep, -1.2f);
                if (mg_bank(g, x, y, &bank) > 0) deep = fmaxf(deep, bank);
                deep = fminf(deep, -1.5f * (1 - mg_step(2, 5, mg_chan(g, x, y))));
                g->h[y * g->m + x] = deep;
                continue;
            }
            float base = fminf(f * 0.3f, 1.0f), flat = fminf(f * 0.08f, base);
            float h = base + (flat - base) * beach * (1 - mg_step(width, width + 3, f)) + bluff * mg_bluff(f, width) + rocky * mg_bluff(f, 0);
            float hilly = fmaxf(mg_step(0.5f, 0.62f, mg_fbm((float)x * 0.012f + 400, (float)y * 0.012f + 900, g->seed + 70)), 0.8f * mg_step(0.1f, 0.5f, g->foot[y * g->m + x]));
            float hn2 = 0.7f * mg_noise((float)x * 0.07f + 17, (float)y * 0.07f + 5, g->seed + 71) + 0.3f * mg_noise((float)x * 0.14f + 3, (float)y * 0.14f + 8, g->seed + 72);
            h += fmaxf(0, hn - 0.5f) * 1.6f * mg_step(5, 14, f);
            h += hilly * mg_step(4, 10, f) * (1 - mg_step(0.2f, 1.0f, g->plat[y * g->m + x])) * 6.0f * fmaxf(0, hn2 - 0.38f);   // a plateau's top is flat
            // (by the shore as the land was before the fjords: a fjord's walls the mountain's own, but rising no more
            // than 0.8 steps a tile off its water - mg_fjords)
            float f0 = g->f0[y * g->m + x], m = g->mt[y * g->m + x] * mg_step(5, 10, f0);
            m *= 0.75f + 0.5f * mg_fbm((float)x * 0.2f + 31, (float)y * 0.2f + 9, g->seed + 62);
            float fd = g->fd[y * g->m + x];   // (how far the fjord's water: by it alone - first by f where the fjord was
            m = fminf(m, 0.8f * fmaxf(fd, 0));   // the nearer water, its high ground cut off halfway to the coast: a straight wall)
            h += mg_fjord_high(g, x, y);   // and the high ground it cuts through
            g->mt[y * g->m + x] = m;
            // THE LAYERS MIXED (the player 2026-11-29: "make mountains and platues indpended layer that get mixed with max
            // at the end", "count range height from the plateau"): the plateau or the range on the plateau under its
            // crest, the higher - a range rises out of a plateau, buries its rim where it is the higher (a ridge up onto
            // it); the corner's range or plateau the one on top (its cliffs' type). The hill lands a third layer
            // (mg_hill_lands), no cliffs of their own
            float pl = g->plat[y * g->m + x], on = g->mb[y * g->m + x] + m;
            if (pl > on && g->pid[y * g->m + x]) g->range[y * g->m + x] = g->pid[y * g->m + x];
            g->bare[y * g->m + x] = h + fmaxf(pl, on);
            g->h[y * g->m + x] = h + fmaxf(fmaxf(pl, on), g->hl[y * g->m + x]);
            if (mg_planets(g)) {   // (down to the planet's rim)
                float along, rim;
                mg_planet(g, x, y, &along, &rim);
                float w = mg_step(0, 6, rim), *hh = &g->h[y * g->m + x], *bb = &g->bare[y * g->m + x];
                if (*hh > 0.6f) *hh = 0.6f + (*hh - 0.6f) * w;
                if (*bb > 0.6f) *bb = 0.6f + (*bb - 0.6f) * w;
                g->mt[y * g->m + x] *= w; g->plat[y * g->m + x] *= w; g->hl[y * g->m + x] *= w;
            }
        }
    mg_space_keep(g);
}
// THE STARTS, on the land made (the player 2026-11-26: "instead of deciding them first the map gets generated first
// independently, with the mod picking good starts after and adding the extra resource patches if needed"). Before,
// the starts came first and every range, plateau, hill, lake and river kept 11 - 24 tiles off them: each start sat
// in the same bare ring, and on a small map the features found no room (116 tiles, 4 players: no range, no lake,
// whatever the options). Now the land is made whole, and once the ground has its tile kinds (the first pass of
// mg_steps) the players are placed on it by turns on the two continents, each in its share of its continent's
// length - where it looks first is that share's middle, by turns on either side of the continent's middle line,
// 0.6 of the way to its shore -, at the best place within reach of it. A place (a tile corner) needs a yard round it of what
// levelling can't make ground to build on - no water, cliff, mountain or plateau (mg_starts_fields: bad) - 7 tiles
// every way, no water within 9 (the yard's levelling fades out at 10: a river's bed or a lake's shore stays as it is)
// and to be 8 tiles inside the land. Its worth: room (the share of the land 18 tiles round to build on, flat enough
// as well: farms, houses, walls), smooth ground (the heights' spread 8 tiles round: hills are levelled, but the less
// the better), water within 22 - 40 tiles (docks, fish), the biome's food (its forage and herds; counted twice - the
// first epoch lives on them) - less the further from where it looked first along the continent, 0.15 of that
// across it. The levels, the first with a place: 0 within reach (0.45 of the share, 12 .. 40 tiles), 1 within twice
// that, 2 so with 5 tiles of yard, water 6 off and 6 tiles inside the land, 3 with 3, 4 and 4, 4 forced: the place
// within twice the reach furthest from all of those (its yard levelled, whatever is there). A start keeps 0.6 of a
// share (16 tiles at least) from its continent's others, 16 from the other's.
// Nothing here is drawn at random: the places follow from the land, the land from the seed.
struct mg_fields {
    uint8_t *bad, *wet;   // [tile] the Chebyshev distance to water, a cliff, a mountain or a plateau (off the map too) / to water
    int *room;            // [(n + 1)^2] the summed area of the tiles to build on: none of those, under 0.8 steps between its corners
    double *hs, *hq;      // [(m + 1)^2] the summed area of the corners' heights and their squares
};
// the distances by two passes over the tiles (each tile the least of its 8 neighbours' + 1): exact for Chebyshev's
internal void mg_cheb(uint8_t *d, int n) {
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            int v = d[y * n + x];
            if (x > 0) v = v < d[y * n + x - 1] + 1 ? v : d[y * n + x - 1] + 1;
            if (y > 0)
                for (int dx = -1; dx <= 1; dx++)
                    if (x + dx >= 0 && x + dx < n && d[(y - 1) * n + x + dx] + 1 < v) v = d[(y - 1) * n + x + dx] + 1;
            d[y * n + x] = (uint8_t)(v > 255 ? 255 : v);
        }
    for (int y = n - 1; y >= 0; y--)
        for (int x = n - 1; x >= 0; x--) {
            int v = d[y * n + x];
            if (x < n - 1) v = v < d[y * n + x + 1] + 1 ? v : d[y * n + x + 1] + 1;
            if (y < n - 1)
                for (int dx = -1; dx <= 1; dx++)
                    if (x + dx >= 0 && x + dx < n && d[(y + 1) * n + x + dx] + 1 < v) v = d[(y + 1) * n + x + dx] + 1;
            d[y * n + x] = (uint8_t)(v > 255 ? 255 : v);
        }
}
internal int mg_starts_fields(const struct mg *g, struct mg_fields *f) {
    int n = g->n, m = g->m;
    f->bad = malloc((size_t)(n * n)); f->wet = malloc((size_t)(n * n));
    f->room = calloc((size_t)((n + 1) * (n + 1)), sizeof *f->room);
    f->hs = calloc((size_t)((m + 1) * (m + 1)), sizeof *f->hs); f->hq = calloc((size_t)((m + 1) * (m + 1)), sizeof *f->hq);
    if (!f->bad || !f->wet || !f->room || !f->hs || !f->hq) return 0;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float lo, hi;
            // by the heights alone, not the tiles' kinds: the game's cliff pass makes a few more cliffs than a
            // preview's (a tile beside a steep one, by its textures) - a start placed by them parted a map from its
            // preview. Water is the game's rule (mg_kinds), a cliff a tile with 1.2 steps between its corners or more
            // (the game's at 1.5, those it adds beside them a tile further: outside the yard's middle). A plateau's
            // top is a place like any (the player 2026-11-29: "allow start on it"): its rim is a cliff; a range is
            // not, on the plain or on a plateau (a corner where the range is the top layer)
            int i = y * m + x, bad = 1, steep = 1, wet = 0;
            if (mg_tile_span(g, x, y, &lo, &hi)) {
                const float *h = g->h + i;
                int dry = (h[0] >= 0) + (h[1] >= 0) + (h[m] >= 0) + (h[m + 1] >= 0), mtn = 0;
                for (int q = 0; q < 4; q++) {
                    int c = i + (q & 1) + (q >> 1) * m;
                    mtn |= g->mt[c] >= 0.3f && g->mb[c] + g->mt[c] > g->plat[c];
                }
                wet = lo < 0 && dry < 3;
                bad = wet || hi - lo >= 1.2f || mtn;
                steep = hi - lo >= 0.8f;
            }
            f->bad[y * n + x] = bad ? 0 : 255;
            f->wet[y * n + x] = wet ? 0 : 255;
            f->room[(y + 1) * (n + 1) + x + 1] = (!bad && !steep) + f->room[y * (n + 1) + x + 1] + f->room[(y + 1) * (n + 1) + x] - f->room[y * (n + 1) + x];
        }
    mg_cheb(f->bad, n);
    mg_cheb(f->wet, n);
    for (int y = 0; y < m; y++)
        for (int x = 0; x < m; x++) {
            double h = mg_corner(g, x, y) ? (double)g->h[y * m + x] : 0;
            int at = (y + 1) * (m + 1) + x + 1, up = y * (m + 1) + x + 1, left = (y + 1) * (m + 1) + x, both = y * (m + 1) + x;
            f->hs[at] = h + f->hs[up] + f->hs[left] - f->hs[both];
            f->hq[at] = h * h + f->hq[up] + f->hq[left] - f->hq[both];
        }
    return 1;
}
internal void mg_starts_fields_free(struct mg_fields *f) { free(f->bad); free(f->wet); free(f->room); free(f->hs); free(f->hq); }
// a square's sum of a summed area (side w + 1 of it), x0 .. x1 and y0 .. y1 clipped to 0 .. w - 1
internal double mg_area(const double *s, const int *si, int w, int x0, int y0, int x1, int y1, int *count) {
    x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0; x1 = x1 > w - 1 ? w - 1 : x1; y1 = y1 > w - 1 ? w - 1 : y1;
    *count = (x1 - x0 + 1) * (y1 - y0 + 1);
    int a = (y1 + 1) * (w + 1) + x1 + 1, b = y0 * (w + 1) + x1 + 1, c = (y1 + 1) * (w + 1) + x0, d = y0 * (w + 1) + x0;
    return s ? s[a] - s[b] - s[c] + s[d] : (double)(si[a] - si[b] - si[c] + si[d]);
}
// a place's worth (see above); ax, ay where it looked first, reach the reach
internal float mg_start_worth(const struct mg *g, const struct mg_fields *f, int x, int y, float ax, float ay, float reach) {
    int n = g->n, c;
    double room = mg_area(NULL, f->room, n, x - 18, y - 18, x + 17, y + 17, &c) / (37.0 * 37.0);   // (off the map: no room)
    double s = mg_area(f->hs, NULL, g->m, x - 8, y - 8, x + 8, y + 8, &c), q = mg_area(f->hq, NULL, g->m, x - 8, y - 8, x + 8, y + 8, &c);
    double var = q / c - (s / c) * (s / c);
    float rough = sqrtf((float)(var > 0 ? var : 0)), wet = (float)f->wet[y * n + x];
    float water = wet <= 22 ? 1 : wet >= 40 ? 0 : (40 - wet) / 18;
    const struct mg_biome *b = &k_mg_biome[g->clim[y * n + x]];
    float food = (float)(b->rich[MG_RICH_FORAGE] + b->rich[MG_RICH_HERD]) / 200.0f;
    // out of its share along the continent (u) costs, across it (v) 0.15 of that: the continent's width is the
    // start's to use (the player 2026-11-26: "still placed too much on the vertical line through the center of the
    // continent, they could spread way more horizontal")
    // (the players round one continent: as far either way - they keep apart by `apart`)
    float du = (float)(x - y) - (ax - ay), dv = (float)(x + y) - (ax + ay);
    if (g->opt.ns) { float t = du; du = dv; dv = t; }   // (along the continents is v there)
    float off = (du * du + (g->ring ? 1.0f : 0.15f) * dv * dv) * 0.5f / (reach * reach);
    return 3 * (float)room - 2 * rough + water + 2 * food - 1.5f * off;
}
// The players on one continent (one_continent, old_new_world: homes 1) sit round it instead: where they look first
// evenly round the ellipse at 0.6 of the way from its middle to its shore (the shore its shape's: mg_ring_place) - the first across it (two players: on either
// side, in one climate), the rest turned on by a table (no sine at run time: every PC's map the same) -, their shares
// of that ring's length; a single player in the middle.
internal const float k_mg_turn[][2] = {   // cos, sin of a full turn / (i + 1)
    { 1.00000000f, 0 }, { -1.00000000f, 0 }, { -0.50000000f, 0.86602540f }, { 0, 1.00000000f }, { 0.30901699f, 0.95105652f },
    { 0.50000000f, 0.86602540f }, { 0.62348980f, 0.78183148f }, { 0.70710678f, 0.70710678f }, { 0.76604444f, 0.64278761f },
    { 0.80901699f, 0.58778525f }, { 0.84125353f, 0.54064082f }, { 0.86602540f, 0.50000000f }, { 0.88545603f, 0.46472317f },
    { 0.90096887f, 0.43388374f }, { 0.91354546f, 0.40673664f }, { 0.92387953f, 0.38268343f },
};
_Static_assert(sizeof k_mg_turn / sizeof *k_mg_turn == MG_PLAYERS, "a turn for every player count: cos, sin of 2 pi / n");
// the longest run of continent k's land (f over 0) on a line from (u0, v0) the way (du, dv), t from lo to hi
// (u/v units, a step of 1) -> its ends a, b; 0: none
internal int mg_land_run(const struct mg *g, int k, float u0, float v0, float du, float dv, float lo, float hi, float *a, float *b) {
    int steps = (int)(hi - lo) + 1, best = 0;
    for (int i = 0, run = -1; i <= steps; i++) {
        int land = 0;
        if (i < steps) {
            float t = lo + (float)i, x, y;
            mg_from(g, u0 + du * t, v0 + dv * t, &x, &y);
            int cx = (int)floorf(x + 0.5f), cy = (int)floorf(y + 0.5f);
            land = mg_f(g, cx, cy) > 0 && mg_side(g, cx, cy) == k;
        }
        if (land && run < 0) run = i;
        if (!land && run >= 0) {
            if (i - run > best) { best = i - run; *a = lo + (float)run; *b = lo + (float)(i - 1); }
            run = -1;
        }
    }
    return best > 0;
}
// the j-th of count places round the home continent (u, v: the frame's along and across): the way round the ellipse
// as before, 0.6 of the way out on the land that way as it came out (mg_shapes: no longer the ellipse)
internal void mg_ring_place(const struct mg *g, int j, int count, float *u, float *v) {
    float ra = g->cont[0].wide * g->half * g->opt.land, rb = g->cont[0].len * g->half * g->opt.land, c = g->turned >= 2 ? -1.0f : 1.0f, s = 0;
    const float *turn = k_mg_turn[count - 1];
    for (int t = 0; t < j; t++) { float nc = c * turn[0] - s * turn[1]; s = s * turn[0] + c * turn[1]; c = nc; }
    float mid = g->cont[0].at * g->half, du = 0.6f * rb * s, dv = 0.6f * ra * c, l = sqrtf(du * du + dv * dv), a, b;
    int round = count > 1 || g->hole > 0;   // (a single player in the middle - on the ring when the middle is the donut's sea)
    *u = round ? du : 0;
    *v = mid + (round ? dv : 0);
    if (!round || l <= 0 || !mg_land_run(g, 0, 0, mid, du / l, dv / l, 0, l / 0.6f * 1.3f, &a, &b)) return;
    float t = a + 0.6f * (b - a);
    *u = du / l * t; *v = mid + dv / l * t;
}
// Round one continent the shares are in tiles (u and v run 1.41 a tile), and the starts keep apart by no more than
// 0.9 of the nearest two places' distance: on the Old World of a small map (some 30 tiles across) the 16 tiles
// asked of two across from each other made one in four a forced start (2026-11-27, 10 games of 116 tiles)
// THE MAINLAND of each home continent: the largest piece of its land (tiles) a walker crosses by the game's tile kinds
// - shallows waded, a river's deep water too (a start cut off by one gets fords: mg_afoot), the sea and cliffs not.
// A start goes on it, never on a piece the ellipse's tip or the noise left apart (2026-11-27: the Old World's strip on
// a small map ended in one, and a start went there). -> the pieces' ids per tile (-1 none), main[c] continent c's
// (-1 none); NULL no memory
internal int *mg_mainland(const struct mg *g, int main[MG_CONTS]) {
    int n = g->n, *comp = malloc((size_t)(n * n) * sizeof *comp), *queue = malloc((size_t)(n * n) * sizeof *queue), size[MG_CONTS] = { 0 }, id = 0;
    for (int c = 0; c < MG_CONTS; c++) main[c] = -1;
    if (!comp || !queue) { free(comp); free(queue); return NULL; }
    for (int i = 0; i < n * n; i++) comp[i] = -1;
    for (int i0 = 0; i0 < n * n; i0++) {
        if (comp[i0] >= 0 || mg_kind(g, i0 % n, i0 / n) != MG_K_LAND) continue;
        int head = 0, tail = 0, land = 0;
        queue[tail++] = i0; comp[i0] = id;
        while (head < tail) {
            int x = queue[head] % n, y = queue[head] / n;
            head++;
            land += mg_kind(g, x, y) == MG_K_LAND;
            for (int k = 0; k < 9; k++) {
                int tx = x + k % 3 - 1, ty = y + k / 3 - 1, kind = mg_kind(g, tx, ty);
                float lo, hi;
                if (kind == MG_K_OFF || kind == MG_K_CLIFF || comp[ty * n + tx] >= 0) continue;
                if (kind == MG_K_DEEP && !(mg_f(g, tx, ty) > 0.5f && mg_tile_span(g, tx, ty, &lo, &hi) && lo >= -1.0f)) continue;   // (the sea, a lake's middle)
                comp[ty * n + tx] = id;
                queue[tail++] = ty * n + tx;
            }
        }
        int c = mg_side(g, i0 % n, i0 / n);
        if (c < MG_CONTS && land > size[c]) { size[c] = land; main[c] = id; }
        id++;
    }
    free(queue);
    return comp;
}
internal void mg_starts(struct mg *g) {
    struct mg_fields f = { 0 };
    int main[MG_CONTS], *piece = mg_mainland(g, main);
    int n = g->n, homes = g->homes, count[MG_CONTS], ok = mg_starts_fields(g, &f);
    for (int k = 0; k < MG_CONTS; k++) count[k] = (g->np + homes - 1 - k) / homes;   // (continent k's seats: k, k + homes ...)
    float closest = 1e9f;
    for (int a = 0; g->ring && a < count[0]; a++)
        for (int b = a + 1; b < count[0]; b++) {
            float ua, va, ub, vb, xa, ya, xb, yb;
            mg_ring_place(g, a, count[0], &ua, &va); mg_ring_place(g, b, count[0], &ub, &vb);
            mg_from(g, ua, va, &xa, &ya); mg_from(g, ub, vb, &xb, &yb);
            closest = fminf(closest, sqrtf((xa - xb) * (xa - xb) + (ya - yb) * (ya - yb)));
        }
    for (int i = 0; i < g->np; i++) {
        int k = i % homes, j = i / homes, bx = -1, by = -1;
        float share, u, v;
        if (!g->ring) {
            float length = 2 * 0.72f * g->cont[k].len * g->half * g->opt.land;
            share = length / (float)count[k];
            // where it looks first: its share's middle along the continent, and by turns on either side of the
            // land's middle there, 0.6 of the way to its shore - the longest stretch of land across it there (mg_shapes;
            // none: the ellipse's) - a continent's one start in the middle
            float off = (((float)j + 0.5f) / (float)count[k] - 0.5f) * length;   // (from its middle along: an island's own)
            u = g->cont[k].al * g->half + off;
            float ra = g->cont[k].wide * g->half * g->opt.land, rb = g->cont[k].len * g->half * g->opt.land, a, b;
            float mid = g->cont[k].at * g->half, wide = ra * sqrtf(fmaxf(0, 1 - off * off / (rb * rb)));
            if (mg_land_run(g, k, u, 0, 0, 1, mid - 1.2f * ra, mid + 1.2f * ra, &a, &b)) { mid = (a + b) * 0.5f; wide = (b - a) * 0.5f; }
            v = mid + (count[k] > 1 ? (j & 1 ? 0.6f : -0.6f) * wide : 0);
        } else {
            float ra = g->cont[0].wide * g->half * g->opt.land, rb = g->cont[0].len * g->half * g->opt.land;
            share = 6.2831853f * 0.6f * sqrtf((ra * ra + rb * rb) * 0.5f) / (float)count[0] * 0.70710678f;
            mg_ring_place(g, j, count[0], &u, &v);
        }
        float reach = fminf(40, fmaxf(12, 0.45f * share)), apart = fmaxf(16, 0.6f * share);
        if (g->ring) apart = fminf(apart, 0.9f * closest);
        float ax, ay;
        mg_from(g, u, v, &ax, &ay);
        for (int level = 0; ok && level < 5 && bx < 0; level++) {
            static const int8_t yards[4] = { 7, 7, 5, 3 }, drys[4] = { 9, 9, 6, 4 }, insides[4] = { 8, 8, 6, 4 };
            float within = level ? 2 * reach : reach, best = -1e30f;
            int yard = yards[level & 3], dry = drys[level & 3], inside = insides[level & 3];
            for (int y = (int)(ay - within); y <= (int)(ay + within); y++)
                for (int x = (int)(ax - within); x <= (int)(ax + within); x++) {
                    float dx = (float)x - ax, dy = (float)y - ay;
                    if (x < 1 || y < 1 || x >= n - 1 || y >= n - 1 || mg_side(g, x, y) != k ||dx * dx + dy * dy > within * within) continue;
                    if (piece && main[k] >= 0 && piece[y * n + x] != main[k]) continue;   // (on its continent's mainland)
                    float in = mg_f(g, x, y), along, rim;
                    if (mg_planets(g)) { mg_planet(g, x, y, &along, &rim); rim = fminf(rim, (fminf(g->half - fabsf((float)(x - y)), g->half - fabsf((float)(x + y - n)))) * 0.7071f); in = fminf(in, rim - 4); if (rim < 9) continue; }   // (12 tiles from space, 9 at the least: its yard's)
                    if (level < 4 && (in < (float)inside || f.bad[y * n + x] < yard || f.wet[y * n + x] < dry)) continue;
                    int isle = 0;   // never on an offshore island (one 3 tiles off its shore: its continent's for mg_side)
                    for (int s = 0; s < g->islands && !isle; s++)
                        isle = abs(x - g->isle[s].x) < (int)g->isle[s].reach + 4 && abs(y - g->isle[s].y) < (int)g->isle[s].reach + 4 && mg_isle_in(g, x, y, s) > -3;
                    if (isle) continue;
                    int crowded = 0;
                    for (int o = 0; o < i && !crowded; o++) {
                        float ex = (float)(x - g->sx[o]), ey = (float)(y - g->sy[o]), need = o % homes == k ? apart : 16;
                        crowded = ex * ex + ey * ey < need * need;
                    }
                    if (crowded) continue;
                    int clear = f.bad[y * n + x] < f.wet[y * n + x] ? f.bad[y * n + x] : f.wet[y * n + x];
                    float w = level < 4 ? mg_start_worth(g, &f, x, y, ax, ay, reach) : (float)clear - 0.05f * sqrtf(dx * dx + dy * dy);
                    if (w > best) { best = w; bx = x; by = y; }
                }
            if (bx >= 0) g->start_how[level]++;
        }
        // forced: the tile of its continent's mainland nearest where it looked first, as far as it takes (the player
        // 2026-11-30: "the other is stuck on a plateu" - forced where it looked, a small island's middle a range, the
        // start stood on cliffs all round); none (no memory, no land): where it looked
        if (bx < 0) {
            g->start_how[4]++;
            bx = (int)ax; by = (int)ay;
            for (int t = 0, bd = 1 << 30; piece && main[k] >= 0 && t < n * n; t++) {
                int dx = t % n - (int)ax, dy = t / n - (int)ay;
                if (piece[t] != main[k] || dx * dx + dy * dy >= bd || mg_kind(g, t % n, t / n) != MG_K_LAND) continue;
                bd = dx * dx + dy * dy; bx = t % n; by = t / n;
            }
        }
        g->sx[i] = bx; g->sy[i] = by;
    }
    g->placed = g->np;
    mg_starts_fields_free(&f);
    free(piece);
}
// a start's yard: the ground within 7 tiles levelled to its own mean height there (the land's, not the water's),
// fading out to 10 - but for water, a mountain's flank and a plateau beyond 7 tiles: they stay as they are -, the
// yard kept free
internal void mg_yards(struct mg *g) {
    for (int i = 0; i < g->np; i++) {
        int bx = g->sx[i], by = g->sy[i], c = 0;
        float mean = 0;
        for (int y = by - 7; y <= by + 7; y++)
            for (int x = bx - 7; x <= bx + 7; x++)
                if (mg_corner(g, x, y) && (x - bx) * (x - bx) + (y - by) * (y - by) < 49 && g->h[y * g->m + x] >= 0.3f) { mean += g->h[y * g->m + x]; c++; }
        mean = c ? mean / (float)c : 1.0f;
        for (int y = by - 10; y <= by + 10; y++)
            for (int x = bx - 10; x <= bx + 10; x++) {
                if (!mg_corner(g, x, y)) continue;
                float d = sqrtf((float)((x - bx) * (x - bx) + (y - by) * (y - by))), w = 1 - mg_step(7, 10, d), *h = &g->h[y * g->m + x];
                if (d >= 7 && (*h < 0.3f || g->mt[y * g->m + x] >= 0.3f || g->plat[y * g->m + x] >= 0.3f)) continue;
                if (*h < 0 && mg_chan(g, x, y) < 8) continue;   // never the channel between continents (a forced start's yard by it joined them, 2026-11-27)
                *h += (mean - *h) * w;
                if (d < 7 && mg_on(g, x, y)) g->used[y * g->n + x] = 1;
            }
    }
}
internal float mg_start_dist(const struct mg *g, float x, float y) {   // to the nearest start placed (tiles)
    float best = 1e9f;
    for (int i = 0; i < g->placed; i++) {
        float dx = x - (float)g->sx[i], dy = y - (float)g->sy[i], d = sqrtf(dx * dx + dy * dy);
        if (d < best) best = d;
    }
    return best;
}
// THE RIVERS (the player 2026-11-27, of the first ones - each from a spring straight down to the nearest shore:
// "maybe the should go longer, being able to windo more, merge into other rivers that than get biger, maybe ending
// them off in a proper spreading delta on bigger maps", planned as a graph before the ground is dug; ships sail up
// the big ones, his choice - and the shallows too, ships sail any water). A NETWORK of points MG_RS tiles apart over
// the map (each pushed up to 1.5 tiles off the grid by a noise), made before a river is dug: from the sea inland,
// lowest first (a priority flood), each point drains into the point it was reached from - its height the ground's
// (hills, mountains, plateaus, the lakes dug before: a lake fills up to its outflow) and a slow noise of 1.6 steps,
// so the ways wind through the noise's valleys and a basin far inland drains a long way round. What flows: each
// point its rain (0.5 .. 1.5 by the moisture's noise, 0.5 more in the mountains; a lake as much as a river needs: its
// outflow) added down the tree. A river where a point gathers MG_RIVER_FLOW points' worth (over the rivers option): a
// stream 2 tiles wide and 0.95 steps deep in the middle (over the 0.75 a land unit wades), wider and deeper with the
// flow (half-width 1 + 0.32 (sqrt(flow / a river's) - 1) up to 3.25, depth up to 1.6) - the big ones reach the sea
// wide enough for ships. Its way between the points a Catmull-Rom curve, bent off it by up to 1 + its half-width
// midway (meanders, by a noise), dug as a river was: the bed, its valley rising 0.3 a tile for 10 tiles, a
// mountain's flank and a plateau left; nothing dug up a mountain (1.8 steps) or on a plateau - a river from a range
// begins at its foot -, but one from low ground cuts a gorge through them (below). Into the sea it goes on through the shallows to 1.2 steps deep. On a map of 300 tiles and more
// a river gathering 6 times a river's flow spreads into a DELTA (mg_delta). Before the ways are dug a river beside a
// bigger one joins it, and a short side river is left out (below). A ford on a stream or small river only, at a point
// MG_FORD_APART tiles from every other one (down the rivers, from the sea), none where two meet, a band across it
// (mg_fords leaves out those by the sea, a lake, an oasis).
#define MG_RS 5
#define MG_RIVER_FLOW 22.0f
#define MG_RIVER_LEAST 3.0f   // a side river's points at least (15 tiles; more on a map past Gigantic, with its side)
#define MG_FORD_HW 1.6f       // a ford's river's half-width at most
#define MG_FORD_APART 40.0f   // tiles between fords at least
#define MG_CREEK_WAYS 4       // a creek above a river: its ways at most (mg_rivers) ...
#define MG_CREEK_LEAST 2.5f   // ... and the least water it gathers (its points' rain: 0.5 .. 2 each)
#define MG_CREEK_OUT 3        // tiles past a creek's or a river's bank its walls reach the ground in (mg_creek_dig, mg_river_dig)
enum { MG_RN_OFF, MG_RN_SEA, MG_RN_LAND };
internal float mg_wet0(const struct mg *g, int x, int y);
internal void mg_heap_push(int *heap, int *len, const float *key, int v) {
    int i = (*len)++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (key[heap[p]] <= key[v]) break;
        heap[i] = heap[p];
        i = p;
    }
    heap[i] = v;
}
internal int mg_heap_pop(int *heap, int *len, const float *key) {
    int top = heap[0], v = heap[--(*len)], i = 0;
    for (;;) {
        int c = 2 * i + 1;
        if (c >= *len) break;
        if (c + 1 < *len && key[heap[c + 1]] < key[heap[c]]) c++;
        if (key[heap[c]] >= key[v]) break;
        heap[i] = heap[c];
        i = c;
    }
    if (*len) heap[i] = v;
    return top;
}
// a river's bed at a point of its way: hw its half-width (tiles), deep its middle's depth (steps); its bank 0.1 steps
// over the water rising 0.3 a tile to 2.9 tiles off the middle - a strip of bank under a mountain's flank (the rock
// rose at the bank's first tile until 2026-11-28: a tile with corners in the water and 1.5 steps up, which
// mg_cliff_feet raises out of the water - the river past a mountain's flank or through a range's pass filled; the
// player: "rivers sometimes are cut in half by mountain ranges") -, from there its walls as steep as the ground round
// it needs to be out of the dig MG_CREEK_OUT tiles further, as a creek's (the player 2026-11-29: "rivers could also
// use the new slope handeling" - before, a valley 0.3 a tile out to 11.5 tiles, the mountain's own height on it from
// 2.9 to 4: a sheer wall in a gorge, an edge where the valley ended in high ground)
// A VALLEY THROUGH HILL LAND: round a river's or a creek's dig (core: how far off its line it digs) the hills taken
// away - what the hill layer adds over the ranges and plateaus there (`over`), a range's flank or a plateau's rim
// walls the dig as before (a canyon) -, all of it at the dig, none `over` 1.5 / MG_HILL_SLOPE further: a smooth
// valley, no steeper than the hills. Before it the walls were fitted to the hills as to a range: 85 - 90 % of the
// cliffs in hill land by water; then a V at MG_HILL_SLOPE out from the dig made the hillsides planes, the hills
// pyramids (2026-11-30). The ground no higher than its height without the hills (bare) and what is left of them - the
// dig nearest a corner the lowest; what dug it deeper meanwhile stays (taking the hills' part off the ground as it was
// let a river's valley sink a lake's bed by the hills' height: a round pit 5 steps deep, 2026-11-30). A lake and a pond
// the same round their shore (mg_lake, mg_basin)
#define MG_HILL_REACH(g) ((int)(1.5f * MG_HILL_HIGH * (g)->opt.hhigh / MG_HILL_SLOPE) + 1)   // (tiles: how far out a valley takes some)
internal void mg_hill_cut(struct mg *g, int c, float d) {   // corner c, d tiles off the dig
    float over = g->hl[c] - fmaxf(g->plat[c], g->mb[c] + g->mt[c]);
    if (over <= 0) return;
    float to = g->bare[c] + over * mg_step(0, 1.5f * over / MG_HILL_SLOPE, d);
    if (to < g->h[c]) g->h[c] = to;
}
internal void mg_hill_valley(struct mg *g, float qx, float qy, float core) {
    if (g->opt.hills <= 0) return;
    int r = (int)core + MG_HILL_REACH(g);
    for (int cy = (int)qy - r; cy <= (int)qy + r + 1; cy++)
        for (int cx = (int)qx - r; cx <= (int)qx + r + 1; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float ex = (float)cx - qx, ey = (float)cy - qy;
            mg_hill_cut(g, cy * g->m + cx, fmaxf(0, sqrtf(ex * ex + ey * ey) - core));
        }
}
internal void mg_river_dig(struct mg *g, float qx, float qy, float hw, float deep) {
    float core = hw - 1.0f, foot = 0.1f + 0.3f * (2.9f - 1.5f), wall = 0;
    int r = (int)(core + 11.0f);
    mg_hill_valley(g, qx, qy, core + 2.9f);
    for (int cy = (int)qy - r; cy <= (int)qy + r + 1; cy++)   // (the least slope that leaves every corner from 3 tiles past the strip out as it is)
        for (int cx = (int)qx - r; cx <= (int)qx + r + 1; cx++) {
            float ex = (float)cx - qx, ey = (float)cy - qy, dd = fmaxf(0, sqrtf(ex * ex + ey * ey) - core);
            if (mg_corner(g, cx, cy) && dd >= 2.9f + MG_CREEK_OUT && dd <= 11.5f) wall = fmaxf(wall, (g->h[cy * g->m + cx] - foot) / (dd - 2.9f));
        }
    for (int cy = (int)qy - r; cy <= (int)qy + r + 1; cy++)
        for (int cx = (int)qx - r; cx <= (int)qx + r + 1; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float ex = (float)cx - qx, ey = (float)cy - qy, dd = fmaxf(0, sqrtf(ex * ex + ey * ey) - core);
            if (dd > 11.5f) continue;
            float bed = dd < 1.4f ? fmaxf(-deep, -1.9f + 1.407f * dd) : dd < 2.9f ? 0.1f + 0.3f * (dd - 1.5f) : foot + wall * (dd - 2.9f);
            if (bed < g->h[cy * g->m + cx]) g->h[cy * g->m + cx] = bed;
            if (dd < 3 && mg_on(g, cx, cy) && !g->used[cy * g->n + cx]) g->used[cy * g->n + cx] = 1;
        }
}
// A CREEK (the player 2026-11-29, of a fjord's round end in the water: "maybe let it dig channels that dont reach
// water too? aswell as only one vertex wide? (could aslo benefit rivers, to let them be creek for a bit before
// becoming proper rivers"): at a point of its way the corner nearest it down to `bed` steps - under the water a creek
// one corner wide, the water round that corner alone (a unit steps over it); over the water a dry gully -, the ground
// round it no higher than `bed` + `bank` and its walls rising from there as steeply as the ground round it needs to be
// out of the dig MG_CREEK_OUT tiles further (the player 2026-11-29: "right now creeks cut very visible squares into
// the mountains ... increasing the slope to 4 steps / 1 tile, that way creeks can vanish into ravines like a propper
// spring" - at 0.6 a tile the walls ended in the mountain 5 tiles out, a box -, and of 4 a tile everywhere: "a bit to
// agressive now, cutting revines into flatland, maybe it takes a look how step it has to go to reach the top in 3
// step? so it can do a gentle slop over 3 tiles when possible"): a gentle valley in the plain, a ravine in a mountain.
// The tiles round its corner kept free (no tree, no mine in it)
internal void mg_creek_dig(struct mg *g, float qx, float qy, float bed, float bank) {
    int ix = (int)floorf(qx + 0.5f), iy = (int)floorf(qy + 0.5f);
    float wall = 0;   // (steps a tile: the least that leaves every corner from MG_CREEK_OUT tiles past the bank out as it is)
    mg_hill_valley(g, qx, qy, 1);
    for (int cy = iy - 5; cy <= iy + 5; cy++)
        for (int cx = ix - 5; cx <= ix + 5; cx++) {
            float ex = (float)cx - qx, ey = (float)cy - qy, d = sqrtf(ex * ex + ey * ey);
            if (mg_corner(g, cx, cy) && d >= 1 + MG_CREEK_OUT) wall = fmaxf(wall, (g->h[cy * g->m + cx] - bed - bank) / (d - 1));
        }
    for (int cy = iy - 5; cy <= iy + 5; cy++)
        for (int cx = ix - 5; cx <= ix + 5; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float ex = (float)cx - qx, ey = (float)cy - qy, d = sqrtf(ex * ex + ey * ey);
            float v = cx == ix && cy == iy ? bed : bed + bank + wall * fmaxf(0, d - 1);
            if (v < g->h[cy * g->m + cx]) g->h[cy * g->m + cx] = v;
        }
    for (int t = 0; t < 4; t++)
        if (mg_on(g, ix - (t & 1), iy - (t >> 1)) && !g->used[(iy - (t >> 1)) * g->n + ix - (t & 1)]) g->used[(iy - (t >> 1)) * g->n + ix - (t & 1)] = 1;
}
// the way between two points of the network p1 -> p2 (p0 before, p3 after: the curve's tangents), dug with its
// meanders; on into the sea's shallows past p2 when `mouth`. gorge: the river has run over low ground above p1 -
// where its way meets a mountain or a plateau it cuts through them (between walls: mg_river_dig); else nothing is dug there:
// a river from a range begins at its foot. hw 0: a creek (mg_creek_dig, deep under the water), its points closer
// (a corner nearest each: none skipped). -> whether a gorge was cut
internal int mg_river_way(struct mg *g, const float *p0, const float *p1, const float *p2, const float *p3, float hw, float deep, int mouth, int gorge) {
    int cut = 0;
    float lx = p2[0] - p1[0], ly = p2[1] - p1[1], len = sqrtf(lx * lx + ly * ly);
    int steps = (int)(len / (hw > 0 ? 0.7f : 0.35f)) + 1;
    for (int s = 0; s <= steps; s++) {
        float t = (float)s / (float)steps, t2 = t * t, t3 = t2 * t, c[2], d[2];
        for (int k = 0; k < 2; k++) {
            c[k] = 0.5f * (2 * p1[k] + (p2[k] - p0[k]) * t + (2 * p0[k] - 5 * p1[k] + 4 * p2[k] - p3[k]) * t2 + (3 * p1[k] - p0[k] - 3 * p2[k] + p3[k]) * t3);
            d[k] = 0.5f * ((p2[k] - p0[k]) + 2 * (2 * p0[k] - 5 * p1[k] + 4 * p2[k] - p3[k]) * t + 3 * (3 * p1[k] - p0[k] - 3 * p2[k] + p3[k]) * t2);
        }
        float dl = sqrtf(d[0] * d[0] + d[1] * d[1]);
        if (dl < 0.001f) { d[0] = lx; d[1] = ly; dl = len > 0.001f ? len : 1; }
        float bend = (1.0f + hw) * 4 * t * (1 - t) * (2 * mg_fbm(c[0] * 0.09f + 13, c[1] * 0.09f + 29, g->seed + 123) - 1);
        float qx = c[0] - d[1] / dl * bend, qy = c[1] + d[0] / dl * bend;
        int ix = (int)floorf(qx + 0.5f), iy = (int)floorf(qy + 0.5f);
        if (!mg_corner(g, ix, iy)) continue;
        int i = iy * g->m + ix, rock = g->mt[i] > 1.8f && g->mb[i] + g->mt[i] > g->plat[i];   // (a range's flank; a plateau's top is no rock: a canyon)
        if (rock && !gorge) continue;
        cut |= rock;
        if (hw > 0) mg_river_dig(g, qx, qy, hw, deep);
        else mg_creek_dig(g, qx, qy, -deep, MG_CREEK_BANK);
    }
    if (!mouth || len < 0.001f || hw <= 0) return cut;
    for (float s = 1; s <= 10; s += 0.7f) {   // on out to the sea's deeper water
        float qx = p2[0] + lx / len * s, qy = p2[1] + ly / len * s;
        int ix = (int)floorf(qx + 0.5f), iy = (int)floorf(qy + 0.5f);
        if (!mg_corner(g, ix, iy) || g->h[iy * g->m + ix] < -1.2f) break;
        mg_river_dig(g, qx, qy, hw, deep);
    }
    return cut;
}
// A DELTA (the player's "a proper spreading delta on bigger maps"): a river gathering 6 times a river's flow, on a
// map of 300 tiles and more - from its point 3 upstream of the sea (s, about 15 tiles) 2 arms more beside the river's
// own way (3 from 12 times the flow), fanning out to the coast 7 tiles apart beside its mouth (the arm's end moved
// out to the sea's water, else no arm), each a curve bulging outward, 0.55 of the river's width, 1 step deep; the land
// between the arms let down to low ground (0.15 - 0.4 steps). mouth: the river's last point, in the sea
internal int mg_delta(struct mg *g, const float *s, const float *mouth, float hw, float flow) {
    static const float side[3] = { -1, 1, 2 };
    float dx = mouth[0] - s[0], dy = mouth[1] - s[1], dl = sqrtf(dx * dx + dy * dy);
    if (dl < 4) return 0;
    dx /= dl; dy /= dl;
    float lo_end[2] = { mouth[0], mouth[1] }, hi_end[2] = { mouth[0], mouth[1] };
    int arms = 0, flip = mg_noise(s[0] * 0.7f, s[1] * 0.7f, g->seed + 124) < 0.5f;
    for (int a = 0; a < (flow >= 12 * MG_RIVER_FLOW ? 3 : 2); a++) {
        float k = flip ? -side[a] : side[a];
        float end[2] = { mouth[0] - dy * 7 * k, mouth[1] + dx * 7 * k };
        int sea = 0;
        for (int t = 0; t < 14 && !sea; t++) {
            int ix = (int)floorf(end[0] + 0.5f), iy = (int)floorf(end[1] + 0.5f);
            if (!mg_corner(g, ix, iy)) break;
            sea = mg_f(g, ix, iy) < -1.0f && g->h[iy * g->m + ix] < -0.3f;
            if (!sea) { end[0] += dx; end[1] += dy; }
        }
        if (!sea) continue;
        float mid[2] = { (s[0] + end[0]) * 0.5f - dy * 2.5f * k, (s[1] + end[1]) * 0.5f + dx * 2.5f * k };
        float back[2] = { s[0] - dx * 5, s[1] - dy * 5 }, past[2] = { end[0] + dx * 5, end[1] + dy * 5 };
        mg_river_way(g, back, s, mid, end, fmaxf(1.0f, hw * 0.55f), 1.0f, 0, 0);
        mg_river_way(g, s, mid, end, past, fmaxf(1.0f, hw * 0.55f), 1.0f, 1, 0);
        if (k < 0) { lo_end[0] = end[0]; lo_end[1] = end[1]; } else { hi_end[0] = end[0]; hi_end[1] = end[1]; }
        arms++;
    }
    // the land between: in the triangle s - the outermost arms' ends, let down
    float ax = lo_end[0] - s[0], ay = lo_end[1] - s[1], bx = hi_end[0] - s[0], by = hi_end[1] - s[1], det = ax * by - ay * bx;
    if (arms && fabsf(det) > 1) {
        int x0 = (int)fminf(s[0], fminf(lo_end[0], hi_end[0])) - 1, x1 = (int)fmaxf(s[0], fmaxf(lo_end[0], hi_end[0])) + 2;
        int y0 = (int)fminf(s[1], fminf(lo_end[1], hi_end[1])) - 1, y1 = (int)fmaxf(s[1], fmaxf(lo_end[1], hi_end[1])) + 2;
        for (int cy = y0; cy <= y1; cy++)
            for (int cx = x0; cx <= x1; cx++) {
                if (!mg_corner(g, cx, cy)) continue;
                float qx = (float)cx - s[0], qy = (float)cy - s[1], u = (qx * by - qy * bx) / det, v = (ax * qy - ay * qx) / det;
                float *h = &g->h[cy * g->m + cx];
                if (u < 0 || v < 0 || u + v > 1.05f || *h <= 0.4f) continue;
                *h = 0.15f + 0.25f * mg_noise((float)cx * 0.4f, (float)cy * 0.4f, g->seed + 125);
            }
    }
    return arms > 0;
}
internal void mg_rivers(struct mg *g) {
    int gn = g->n / MG_RS + 2, nn = gn * gn, nord = 0, hl = 0;
    float *px = malloc((size_t)nn * sizeof *px), *py = malloc((size_t)nn * sizeof *py), *key = malloc((size_t)nn * sizeof *key), *flow = calloc((size_t)nn, sizeof *flow);
    int *down = malloc((size_t)nn * sizeof *down), *order = malloc((size_t)nn * sizeof *order), *heap = malloc((size_t)nn * sizeof *heap);
    int *tl = malloc((size_t)nn * sizeof *tl), *main_up = malloc((size_t)nn * sizeof *main_up), *top_up = malloc((size_t)nn * sizeof *top_up);
    float *rain = malloc((size_t)nn * sizeof *rain);
    uint8_t *kind = calloc((size_t)nn, 1), *seen = calloc((size_t)nn, 1), *drop = calloc((size_t)nn, 1), *low = calloc((size_t)nn, 1), *creek = calloc((size_t)nn, 1);
    float scale = (float)g->n / 440.0f, wide = 0.012f / scale;   // a smaller map's valleys and basins smaller with it
    // (the lakes map's twice the water a river: its ways to a lake run far longer than to a coast - the rivers were a
    // third of a small map's land)
    float one = g->opt.rivers > 0 ? MG_RIVER_FLOW * scale * sqrtf(scale) / g->opt.rivers * (g->lakeland ? 2.0f : 1.0f) : 0;
    if (!px || !py || !key || !flow || !down || !order || !heap || !kind || !seen || !tl || !main_up || !rain || !drop || !low || !creek || !top_up || one <= 0) goto done;
    for (int j = 0; j < gn; j++)
        for (int i = 0; i < gn; i++) {
            int v = j * gn + i;
            px[v] = fminf(fmaxf((float)(i * MG_RS) + (mg_noise((float)i * 3.17f + 5, (float)j * 2.71f + 9, g->seed + 120) - 0.5f) * 3.0f, 1), (float)g->n - 1);
            py[v] = fminf(fmaxf((float)(j * MG_RS) + (mg_noise((float)i * 2.39f + 41, (float)j * 3.53f + 7, g->seed + 121) - 0.5f) * 3.0f, 1), (float)g->n - 1);
            int ix = (int)floorf(px[v] + 0.5f), iy = (int)floorf(py[v] + 0.5f);
            down[v] = -1;
            if (!mg_corner(g, ix, iy) || mg_space(g, ix, iy)) continue;
            float h = g->h[iy * g->m + ix];
            // (the lakes map: a lake's deep water is where the rivers end - no sea to reach)
            if ((mg_f(g, ix, iy) < -1.0f || (g->lakeland && h < -1.0f)) && h < 0) { kind[v] = MG_RN_SEA; key[v] = -100; seen[v] = 1; mg_heap_push(heap, &hl, key, v); continue; }
            // (a planet cut by the map's side: no river's point within 9 tiles of it, one ran along the side)
            float side = fminf(g->half - fabsf((float)(ix - iy)), g->half - fabsf((float)(ix + iy - g->n))) * 0.7071f;
            if (g->bodies > 2 && mg_planets(g) && side < 9) continue;
            kind[v] = MG_RN_LAND;
            int c = iy * g->m + ix;
            float top = g->mb[c] + g->mt[c] > g->plat[c] ? 0.7f * (g->mb[c] + g->mt[c]) : 0.2f * g->plat[c];   // (a range's top as before, a plateau's less: canyons)
            key[v] = 0.3f * h + top + 3.0f * (mg_fbm(px[v] * wide + 31, py[v] * wide + 77, g->seed + 122) - 0.5f) + 0.8f * (mg_fbm(px[v] * 0.05f + 5, py[v] * 0.05f + 9, g->seed + 126) - 0.5f);
            if (mg_planets(g)) {   // (a planet's rim the higher: no river along it)
                float along, rim;
                mg_planet(g, ix, iy, &along, &rim);
                key[v] += 5.0f * (1 - mg_step(0, 0.16f * g->half, g->bodies > 2 ? fminf(rim, side) : rim));
            }
            flow[v] = 0.5f + fminf(1.0f, fmaxf(0, mg_wet0(g, ix, iy))) + (g->mt[iy * g->m + ix] > 1.0f ? 0.5f : 0);
            for (int k = 0; !g->lakeland && k < g->lakes; k++)   // a lake: its outflow a river
                if ((ix - g->lake[k].x) * (ix - g->lake[k].x) + (iy - g->lake[k].y) * (iy - g->lake[k].y) < g->lake[k].r * g->lake[k].r && h < 0) { flow[v] += one; break; }
        }
    while (hl) {   // the flood: each point drains into the one it was reached from
        int u = mg_heap_pop(heap, &hl, key), ui = u % gn, uj = u / gn;
        if (kind[u] == MG_RN_LAND) order[nord++] = u;
        for (int k = 0; k < 9; k++) {
            int vi = ui + k % 3 - 1, vj = uj + k / 3 - 1, v = vj * gn + vi;
            if (k == 4 || vi < 0 || vj < 0 || vi >= gn || vj >= gn || kind[v] != MG_RN_LAND || seen[v]) continue;
            float ex = px[v] - px[u], ey = py[v] - py[u];
            key[v] = fmaxf(key[v], key[u]) + 0.002f * sqrtf(ex * ex + ey * ey);
            down[v] = u;
            seen[v] = 1;
            mg_heap_push(heap, &hl, key, v);
        }
    }
    for (int v = 0; v < nn; v++) rain[v] = flow[v];
    for (int k = nord - 1; k >= 0; k--)
        if (down[order[k]] >= 0 && kind[down[order[k]]] == MG_RN_LAND) flow[down[order[k]]] += flow[order[k]];
    // A RIVER BESIDE A BIGGER ONE JOINS IT (the player: "sometimes instead of merging they just run in parallel"): a
    // river's point next to a river with more flow than where it drains to turns into that one - points 5 tiles
    // apart with valleys of 10 tiles share a valley, and two flows down neighbouring points each the flood's own way
    // to the sea ran side by side. Where it drains to and a neighbour that drains there too (they meet at the next
    // point) stay as they are. Every way, turned or not, goes to more of the first count's flow: no loop.
    for (int k = 0; k < nord; k++) {
        int v = order[k], d = down[v], vi = v % gn, vj = v / gn, best = -1;
        if (d < 0 || flow[v] < one) continue;
        float to = fmaxf(flow[v], kind[d] == MG_RN_LAND ? flow[d] : 0);
        for (int q = 0; q < 9; q++) {
            int ui = vi + q % 3 - 1, uj = vj + q / 3 - 1, u = uj * gn + ui;
            if (q == 4 || ui < 0 || uj < 0 || ui >= gn || uj >= gn || kind[u] != MG_RN_LAND || u == d || down[u] < 0 || down[u] == d || flow[u] <= to) continue;
            if (best < 0 || flow[u] > flow[best]) best = u;
        }
        if (best >= 0) { down[v] = best; g->joined++; }
    }
    // counted again down the new ways, upstream first: by the first count's flow (each way goes to more of it)
    for (int k = 0; k < nord; k++) mg_heap_push(heap, &hl, flow, order[k]);
    for (int k = 0; hl; k++) order[k] = mg_heap_pop(heap, &hl, flow);
    for (int k = 0; k < nord; k++) flow[order[k]] = rain[order[k]];
    for (int k = 0; k < nord; k++)
        if (down[order[k]] >= 0 && kind[down[order[k]]] == MG_RN_LAND) flow[down[order[k]]] += flow[order[k]];
    // A SIDE RIVER SHORTER THAN MG_RIVER_LEAST points (the player: "some rivers joining others end up being very
    // short" - a stream that gathered a river's flow a point or two before it met a bigger one) left out, with all
    // above it; its water still counts below. tl: the longest way of river points from a spring down to a point;
    // main: the river with the most flow into a point (the one going on through it).
    for (int v = 0; v < nn; v++) { tl[v] = 0; main_up[v] = -1; drop[v] = 0; }
    for (int k = 0; k < nord; k++) {
        int v = order[k], d = down[v];
        if (d < 0 || flow[v] < one) continue;
        tl[v]++;
        if (kind[d] != MG_RN_LAND) continue;
        if (tl[d] < tl[v]) tl[d] = tl[v];
        if (main_up[d] < 0 || flow[v] > flow[main_up[d]]) main_up[d] = v;
    }
    for (int k = nord - 1; k >= 0; k--) {
        int v = order[k], d = down[v];
        if (d < 0 || flow[v] < one || kind[d] != MG_RN_LAND) continue;
        drop[v] = drop[d] || (main_up[d] != v && (float)tl[v] < MG_RIVER_LEAST * fmaxf(1.0f, scale));
        g->short_off += drop[v] && !drop[d];
    }
    // the way into each point that brings it the most water, whatever its flow (a creek goes up it)
    for (int v = 0; v < nn; v++) top_up[v] = -1;
    for (int k = 0; k < nord; k++) {
        int v = order[k], d = down[v];
        if (d >= 0 && kind[d] == MG_RN_LAND && (top_up[d] < 0 || flow[v] > flow[top_up[d]])) top_up[d] = v;
    }
    // A GORGE (the player 2026-11-28: "rivers sometimes are cut in half by mountain ranges, unable to cutt trough"):
    // the ground's height alone (0.3 of it, beside 3 steps of the valleys' noise) let the flood take a way over a range
    // now and then, and nothing was dug in the mountain - the river ended at one flank and began again at the other.
    // A mountain weighs 0.7 of its height more in the flood now (the ways go round a range or through its passes),
    // and where a river that has run over low ground (low: a point of it so far off the rock) still meets one, it
    // cuts through (mg_river_way). A river from a range still begins at its foot. A PLATEAU (2026-11-30, step 5 of
    // their overhaul: canyons) weighs 0.2 of its height and is no rock: a river on its way over one digs down
    // through it, its walls as a river's are (mg_river_dig) - a canyon; a range on a plateau is a range.
    for (int k = 0; k < nord; k++) {
        int v = order[k], d = down[v], ix = (int)floorf(px[v] + 0.5f), iy = (int)floorf(py[v] + 0.5f);
        if (d < 0 || flow[v] < one || drop[v]) continue;
        int i = iy * g->m + ix;
        low[v] |= !(g->mt[i] > 1.8f && g->mb[i] + g->mt[i] > g->plat[i]);
        if (kind[d] == MG_RN_LAND) low[d] |= low[v];
    }
    // the rivers' ways, point by point down the tree from the sea; upstream of a point the river with the most flow into it
    for (int k = nord - 1; k >= 0; k--) {
        int v = order[k], d = down[v], up = -1, ups = 0;
        // a CREEK above a river (mg_creek_dig): from a river's spring up the way that brings it the most water, at most
        // MG_CREEK_WAYS ways (MG_RS tiles each) - a river's upper course one corner wide before it is a river (none
        // straight into the sea: a river's own begins there; every way into a river a creek was every brook of the
        // land, and one with a share of a river's flow a stub, its last 5 tiles in the river's valley). Downstream
        // first: a creek's way down is known when it comes
        if (d >= 0 && flow[v] < one && flow[v] >= MG_CREEK_LEAST && kind[d] == MG_RN_LAND && top_up[d] == v
            && (creek[d] ? creek[d] < MG_CREEK_WAYS : flow[d] >= one && !drop[d])) {
            int dd = down[d];
            float p1[2] = { px[v], py[v] }, p2[2] = { px[d], py[d] }, p0[2] = { 2 * p1[0] - p2[0], 2 * p1[1] - p2[1] };
            float p3[2] = { dd >= 0 && kind[dd] == MG_RN_LAND ? px[dd] : 2 * p2[0] - p1[0], dd >= 0 && kind[dd] == MG_RN_LAND ? py[dd] : 2 * p2[1] - p1[1] };
            creek[v] = (uint8_t)(creek[d] + 1);
            g->creeks++;
            mg_river_way(g, p0, p1, p2, p3, 0, MG_CREEK_DEEP, 0, 0);
            continue;
        }
        if (d < 0 || flow[v] < one || drop[v]) continue;
        int vi = v % gn, vj = v / gn;
        for (int q = 0; q < 9; q++) {
            int ui = vi + q % 3 - 1, uj = vj + q / 3 - 1, u = uj * gn + ui;
            if (q == 4 || ui < 0 || uj < 0 || ui >= gn || uj >= gn || down[u] != v || flow[u] < one || drop[u]) continue;
            ups++;
            if (up < 0 || flow[u] > flow[up]) up = u;
        }
        g->rivers += !ups;
        float r = sqrtf(flow[v] / one) - 1, hw = fminf(3.25f, 1.0f + 0.32f * r), deep = fminf(1.6f, 0.95f + 0.093f * r);
        int dd = kind[d] == MG_RN_LAND ? down[d] : -1, mouth = kind[d] == MG_RN_SEA;
        float p1[2] = { px[v], py[v] }, p2[2] = { px[d], py[d] };
        float p0[2] = { up >= 0 ? px[up] : 2 * p1[0] - p2[0], up >= 0 ? py[up] : 2 * p1[1] - p2[1] };
        float p3[2] = { dd >= 0 ? px[dd] : 2 * p2[0] - p1[0], dd >= 0 ? py[dd] : 2 * p2[1] - p1[1] };
        g->gorges += mg_river_way(g, p0, p1, p2, p3, hw, deep, mouth, low[v]);
        if (mouth && g->n >= 300 && flow[v] >= 6 * one) {   // a delta from 3 points upstream
            int s = v;
            for (int t = 0; t < 3; t++) {
                int si = s % gn, sj = s / gn, best = -1;
                for (int q = 0; q < 9; q++) {
                    int ui = si + q % 3 - 1, uj = sj + q / 3 - 1, u = uj * gn + ui;
                    if (q != 4 && ui >= 0 && uj >= 0 && ui < gn && uj < gn && down[u] == s && flow[u] >= one && !drop[u] && (best < 0 || flow[u] > flow[best])) best = u;
                }
                if (best < 0) break;
                s = best;
            }
            float ps[2] = { px[s], py[s] };
            if (s != v) g->deltas += mg_delta(g, ps, p2, hw, flow[v] / one * MG_RIVER_FLOW);
        }
        // a ford: on a stream or small river only (half-width to MG_FORD_HW), at a point MG_FORD_APART tiles from every
        // other one, none where rivers meet or by the sea (mg_fords' 6 tiles: one put there and left out would keep
        // the others off) - the player: "way to common ... they should be rarer, and maybe be fully dropped from wide
        // rivers" (12 tiles apart on every river before); land a wide river cuts off gets its own (mg_afoot)
        float wx = p2[0] - p0[0], wy = p2[1] - p0[1], wl = sqrtf(wx * wx + wy * wy);   // the curve's way at p1 (its tangent)
        if (ups <= 1 && hw <= MG_FORD_HW && wl > 0.5f && g->fords < MG_FORDS && mg_f(g, (int)floorf(p1[0] + 0.5f), (int)floorf(p1[1] + 0.5f)) >= 6) {
            int crowd = 0;
            for (int f = 0; f < g->fords && !crowd; f++) crowd = (g->ford[f].x - p1[0]) * (g->ford[f].x - p1[0]) + (g->ford[f].y - p1[1]) * (g->ford[f].y - p1[1]) < MG_FORD_APART * MG_FORD_APART;
            if (!crowd) {
                g->ford[g->fords].x = p1[0]; g->ford[g->fords].y = p1[1]; g->ford[g->fords].w = hw;
                g->ford[g->fords].ax = -wy / wl; g->ford[g->fords].ay = wx / wl;
                g->fords++;
            }
        }
    }
done:
    free(px); free(py); free(key); free(flow); free(down); free(order); free(heap); free(kind); free(seen);
    free(tl); free(main_up); free(rain); free(drop); free(low); free(creek); free(top_up);
}
// a basin dug: r tiles in radius, a noise in its outline, `deep` steps deep in the middle, the ground rising 0.5 a
// tile from its rim - out to 10 tiles past it, the hills round it taken away first (mg_hill_cut: all within those 10
// tiles, the bank's - else they rose past its end as steeply as it does): 6 tiles were the
// plain's 3 steps, in a hill land the square's edge stood as a wall (the player 2026-11-30, a lake's: "any idea what
// happend here?"); its shore (a tile and a half) kept free
internal void mg_basin(struct mg *g, int x0, int y0, int r, float deep) {
    int out = g->opt.hills > 0 ? 10 + MG_HILL_REACH(g) : 0;
    for (int cy = y0 - r - out; out && cy <= y0 + r + out; cy++)
        for (int cx = x0 - r - out; cx <= x0 + r + out; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float d = sqrtf((float)((cx - x0) * (cx - x0) + (cy - y0) * (cy - y0)));
            float s = 1 - d * (0.75f + 0.5f * mg_fbm((float)cx * 0.15f, (float)cy * 0.15f, g->seed + 80)) / (float)r;
            mg_hill_cut(g, cy * g->m + cx, fmaxf(0, -s * (float)r - 10));   // (all within the bank's 10 tiles)
        }
    for (int cy = y0 - r - 10; cy <= y0 + r + 10; cy++)
        for (int cx = x0 - r - 10; cx <= x0 + r + 10; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float d = sqrtf((float)((cx - x0) * (cx - x0) + (cy - y0) * (cy - y0)));
            float s = 1 - d * (0.75f + 0.5f * mg_fbm((float)cx * 0.15f, (float)cy * 0.15f, g->seed + 80)) / (float)r;
            float bed = s > 0 ? -deep * mg_step(0, 0.6f, s) : -s * (float)r * 0.5f;
            if (bed < g->h[cy * g->m + cx]) g->h[cy * g->m + cx] = bed;
            if (s > -1.5f / (float)r && mg_on(g, cx, cy)) g->used[cy * g->n + cx] = 1;
        }
}
// the moisture a place has of the noise alone - before the water near it and the mountains' rain shadow (mg_biomes);
// its scale the biome size's, as the temperature's
internal float mg_wet0(const struct mg *g, int x, int y) {
    float k = 0.015f * g->opt.biome;
    return 0.42f + g->opt.wet + g->opt.wet_spread * ((mg_fbm((float)x * k + 510, (float)y * k + 260, g->seed + 40) - 0.5f) * 1.5f + MG_ROUGH_WET * mg_rough(x, y, g->seed + 43));   // (the rain's range; the borders' roughness: mg_temp)
}
// is the ground round (x0, y0) plain land for a feature of r tiles: no mountain, foothill, plateau or water, `inside`
// tiles inside the land, 14 from the lakes, oases and swamps so far
internal int mg_plain(const struct mg *g, int x0, int y0, int r, float inside) {
    if (mg_f(g, x0, y0) < inside) return 0;
    for (int i = 0; i < g->lakes + g->oases + g->swamps; i++) {
        int j = i - g->lakes, k = j - g->oases;
        int ox = j < 0 ? g->lake[i].x : k < 0 ? g->oasis[j].x : g->swamp[k].x, oy = j < 0 ? g->lake[i].y : k < 0 ? g->oasis[j].y : g->swamp[k].y;
        int apart = 14 + r + (j < 0 ? g->lake[i].r : k < 0 ? g->oasis[j].r : g->swamp[k].r);
        if ((ox - x0) * (ox - x0) + (oy - y0) * (oy - y0) < apart * apart) return 0;
    }
    for (int cy = y0 - r - 3; cy <= y0 + r + 3; cy += 3)
        for (int cx = x0 - r - 3; cx <= x0 + r + 3; cx += 3)
            if (!mg_corner(g, cx, cy) || g->mt[cy * g->m + cx] > 0.2f || g->foot[cy * g->m + cx] > 0.45f || g->plat[cy * g->m + cx] > 0 || g->h[cy * g->m + cx] < 0.8f || mg_f(g, cx, cy) < 5) return 0;
    return 1;
}
// AN OASIS (the player 2026-11-25 agreed to the list: "a desert oasis (pond, palms, forage)"): a pond of 2 - 3 tiles'
// radius where the land will be desert - hot and, of the noise alone, dry; its palms and its forage patch come with
// the objects (mg_objects), the water makes the ground round it less dry (mg_biomes).
internal int mg_oasis(struct mg *g) {
    int x0 = mg_int(g, 0, g->n), y0 = mg_int(g, 0, g->n), r = mg_int(g, 2, 3);
    if (g->oases >= MG_OASES || mg_temp(g, x0, y0) < 0.4f || mg_wet0(g, x0, y0) > 0.3f || mg_moon(g, x0, y0) || !mg_plain(g, x0, y0, r, 8)) return 0;
    mg_basin(g, x0, y0, r, 1.2f);
    g->oasis[g->oases].x = x0; g->oasis[g->oases].y = y0; g->oasis[g->oases].r = r;
    g->oases++;
    return 1;
}
// A SWAMP (the same list: "tropical swamp with trees standing in marsh"): where the land will be hot and wet, 9 - 13
// tiles in radius - the plain let down to the water's level and broken up by a fine noise: pools some 3 tiles across, 0.6 steps deep at most
// (four tenths of it; their bed the inland water's, mg_textures) between low ground, where its trees
// stand thick (mg_objects). Its pools are shallows: land units wade through it, nothing is built in them. tight 0 .. 3: where
// no such place was found - smaller, less hot and wet.
internal int mg_swamp(struct mg *g, int tight) {
    int x0 = mg_int(g, 0, g->n), y0 = mg_int(g, 0, g->n), r = mg_int(g, 9, 13 - tight);
    if (g->swamps >= MG_SWAMPS || mg_temp(g, x0, y0) < 0.3f - 0.04f * (float)tight || mg_wet0(g, x0, y0) < 0.58f - 0.03f * (float)tight || mg_moon(g, x0, y0) || !mg_plain(g, x0, y0, r, 8)) return 0;
    for (int cy = y0 - r; cy <= y0 + r; cy++)
        for (int cx = x0 - r; cx <= x0 + r; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float d = sqrtf((float)((cx - x0) * (cx - x0) + (cy - y0) * (cy - y0))) * (0.8f + 0.4f * mg_fbm((float)cx * 0.12f, (float)cy * 0.12f, g->seed + 85));
            float w = 1 - mg_step((float)r - 3, (float)r, d), low = fmaxf(-0.6f, 0.2f + (mg_noise((float)cx * 0.3f + 9, (float)cy * 0.3f + 4, g->seed + 86) - 0.5f) * 2.6f);   // its pools shallows: waded through
            g->h[cy * g->m + cx] += (low - g->h[cy * g->m + cx]) * w;
        }
    g->swamp[g->swamps].x = x0; g->swamp[g->swamps].y = y0; g->swamp[g->swamps].r = r;
    g->swamps++;
    return 1;
}
// A LAKE (the player 2026-11-25): a basin of 5 - 8 tiles' size, its shape drawn (mg_small_shape: lumpy, long and bent,
// two basins joined by a waist, a middle with two arms - a circle until 2026-11-27), its outline pushed in and out by a
// noise, 2.2 steps deep where it is wide (a thin arm shallower: waded), by turns on the two continents, its middle well
// inside the land (12 tiles), 9 tiles of land from another lake, on the plain all over (no mountain, no foothills, no
// water there yet). The water is the sea's level - the game has one water plane. Its shore (a tile and a half) is kept
// free; the ground rises 0.5 a tile from it. tight 0 .. 3: a small map's.
internal int mg_lake(struct mg *g, int tight) {
    int x0 = mg_int(g, 0, g->n), y0 = mg_int(g, 0, g->n), i = g->lakes;
    float size = (float)mg_int(g, 5, 8), reach;
    if (g->lakes >= MG_LAKES || mg_side(g, x0, y0) != mg_feature_on(g, g->lakes) || mg_f(g, x0, y0) < (float)(12 - 2 * tight)) return 0;
    g->lake[i].nb = mg_small_shape(&g->rng_shape, size, 1, g->lake[i].b, &reach);
    int r = (int)reach + 1;
    for (int k = 0; k < g->lakes; k++)
        if ((g->lake[k].x - x0) * (g->lake[k].x - x0) + (g->lake[k].y - y0) * (g->lake[k].y - y0) < (g->lake[k].r + r + 9) * (g->lake[k].r + r + 9)) return 0;
    // the plain under it and 3 tiles round (its outline's noise reaches a quarter of its size; the whole square round its
    // reach, as a circle's was checked, found almost no place for a long one: 2 lakes in 60 maps for 38)
    for (int cy = y0 - r - 3; cy <= y0 + r + 3; cy += 2)
        for (int cx = x0 - r - 3; cx <= x0 + r + 3; cx += 2) {
            if (mg_blobs_in(g->lake[i].b, g->lake[i].nb, (float)(cx - x0), (float)(cy - y0), 0.4f * size, 0.25f * size) < -3 - 0.25f * size) continue;
            if (!mg_corner(g, cx, cy) || g->mt[cy * g->m + cx] > 0.2f || g->foot[cy * g->m + cx] > 0.45f || g->plat[cy * g->m + cx] > 0 || g->h[cy * g->m + cx] < 0.8f || mg_f(g, cx, cy) < 5) return 0;
        }
    // (the hills round it taken away first, its bank out to 10 tiles: mg_basin's)
    int out = g->opt.hills > 0 ? 10 + MG_HILL_REACH(g) : 0;
    for (int cy = y0 - r - out; out && cy <= y0 + r + out; cy++)
        for (int cx = x0 - r - out; cx <= x0 + r + out; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float in = mg_blobs_in(g->lake[i].b, g->lake[i].nb, (float)(cx - x0), (float)(cy - y0), 0.4f * size, 0.25f * size)
                       + (mg_fbm((float)cx * 0.15f, (float)cy * 0.15f, g->seed + 80) - 0.5f) * 0.5f * size;
            mg_hill_cut(g, cy * g->m + cx, fmaxf(0, -in - 10));
        }
    for (int cy = y0 - r - 10; cy <= y0 + r + 10; cy++)
        for (int cx = x0 - r - 10; cx <= x0 + r + 10; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            float in = mg_blobs_in(g->lake[i].b, g->lake[i].nb, (float)(cx - x0), (float)(cy - y0), 0.4f * size, 0.25f * size)
                       + (mg_fbm((float)cx * 0.15f, (float)cy * 0.15f, g->seed + 80) - 0.5f) * 0.5f * size;
            float s = in / size, bed = s > 0 ? -2.2f * mg_step(0, 0.6f, s) : -in * 0.5f;
            if (bed < g->h[cy * g->m + cx]) g->h[cy * g->m + cx] = bed;
            if (in > -1.5f && mg_on(g, cx, cy)) g->used[cy * g->n + cx] = 1;
        }
    g->lake[i].x = x0; g->lake[i].y = y0; g->lake[i].r = r; g->lake[i].size = size;
    g->lakes++;
    return 1;
}
// THE FORDS, once all water is dug (the player 2026-11-25: "water at -1 can be walked trough, so you can use that
// for fords" - the first ones were gravel bars over the water): at a ford the river's bed comes up to 0.4 steps under
// the water, 2 tiles up and down its way - shallows, which the game's land units walk through (map.c
// tile_is_shallows: a water tile whose lowest corner is no more than 0.75 steps down); gravel under it and on its
// banks shows where it is. None in a lake, by a pond or by the sea. A band across the river (ax ay): 2 tiles more
// than its half-width each way across, 2.4 along it - a round patch as wide along as across until 2026-11-27 (the
// player: "look weired being just that blob of shallow gravel"); the band's measure flat across, its ends round.
// Beyond the band the bed falls away as a shoal's sides do (mg_shoal_fall) - until 2026-12-13 it ended at 0.95 steps
// down and the bed beside it began at once: by a ford across the sea (mg_ford_way) its floor, 3.5 steps and more (the
// player: "the terrain should slope more naturaly into the deeper water")
// THE SHOAL'S FALL: how far a raised floor's sides lie under its edge d tiles beyond it - 0.4 steps the first tile,
// steeper on (2.2 at 4 tiles, 6 at 8), as a sea's shelf goes down to its floor; nothing past MG_SHOAL_REACH tiles.
// Every corner beyond the edge lies 0.8 steps down and more: no tile beside a wading way is waded that was not before
#define MG_SHOAL_REACH 12
internal float mg_shoal_fall(float d) { return 0.35f * d + 0.05f * d * d; }
internal void mg_ford_lay(struct mg *g, int k) {
    float b = g->ford[k].w + 2.0f, a = 2.4f, ax = g->ford[k].ax, ay = g->ford[k].ay;
    int fx = (int)floorf(g->ford[k].x + 0.5f), fy = (int)floorf(g->ford[k].y + 0.5f), r = (int)b + 1 + MG_SHOAL_REACH;
    for (int cy = fy - r; cy <= fy + r; cy++)
        for (int cx = fx - r; cx <= fx + r; cx++) {
            float ex = (float)cx - g->ford[k].x, ey = (float)cy - g->ford[k].y, pc = ex * ax + ey * ay, pl = ey * ax - ex * ay;
            float ac = pc / b, al = pl / a, e = sqrtf(al * al + ac * ac * ac * ac), bed;
            if (!mg_corner(g, cx, cy)) continue;
            if (e > 1) {   // (beyond the band: its distance from the band's box, 0 by its round ends' corners)
                float ox = fmaxf(fabsf(pc) - b, 0), oy = fmaxf(fabsf(pl) - a, 0), d = sqrtf(ox * ox + oy * oy);
                if (d > MG_SHOAL_REACH) continue;
                bed = -0.95f - mg_shoal_fall(d);
            } else
                bed = -0.4f - 0.55f * mg_step(0.7f, 1.0f, e);
            if (g->h[cy * g->m + cx] < bed) g->h[cy * g->m + cx] = bed;
            if (mg_on(g, cx, cy) && e < 0.65f) g->used[cy * g->n + cx] = 2;
        }
}
internal void mg_fords(struct mg *g) {
    for (int k = 0; k < g->fords; k++) {
        int fx = (int)floorf(g->ford[k].x + 0.5f), fy = (int)floorf(g->ford[k].y + 0.5f);
        int off = !mg_corner(g, fx, fy) || mg_f(g, fx, fy) < 6;
        for (int i = 0; i < g->lakes; i++) off |= (g->lake[i].x - fx) * (g->lake[i].x - fx) + (g->lake[i].y - fy) * (g->lake[i].y - fy) < (g->lake[i].r + 4) * (g->lake[i].r + 4);
        for (int i = 0; i < g->oases; i++) off |= (g->oasis[i].x - fx) * (g->oasis[i].x - fx) + (g->oasis[i].y - fy) * (g->oasis[i].y - fy) < (g->oasis[i].r + 4) * (g->oasis[i].r + 4);
        if (off) g->ford[k].x = -99; else mg_ford_lay(g, k);
    }
}
// THE WAY ON FOOT, once the tiles have their kinds (the game's own: deep water, shallows, cliffs). What a land unit
// reaches from a tile, 8 ways over all but deep water and cliffs: seen[] of those tiles set to mark. dry: over land
// only (a citizen's way to its work: mg_starts_own's trees).
// NO STEP BETWEEN TWO CLIFFS (2026-12-08, the player: "fix the continent numbers in the map generator"): a diagonal
// step only where one of the two tiles beside it is walked too - the game's own rule (its continent manager's flood,
// EEAIAStarMachine's corners; no unit takes the step either). The walk took it, so a cliff line running diagonally -
// each tile touching the next by a corner - was no wall to the generator and one to the game: a plateau's top or a
// stretch behind a ridge counted as reached, no ramp was cut to it, and the game numbered it a land of its own.
// Read on Art of Conquest (planets, seed 1, 116 tiles): 101 land numbers, a planet's land in patches of 472, 388, 286,
// 270 ... tiles; three Marines sent from one into the next (24,55 to 30,64) stopped at the ridge for good. The
// game asks those numbers: a Fortress or Teleporter takes a unit of its own land's number only (docs/engine-notes.md
// "The Teleporter"), the mod's AI tells lands apart by them.
internal int mg_foot(const struct mg *g, int x, int y, int dry) {
    int kind = mg_kind(g, x, y);
    return kind != MG_K_OFF && kind != MG_K_DEEP && kind != MG_K_CLIFF && !(dry && kind == MG_K_SHALLOWS);
}
internal int mg_corner_shut(const struct mg *g, int x, int y, int tx, int ty, int dry) {   // the step from x,y to tx,ty goes between two tiles no walker is on
    return tx != x && ty != y && !mg_foot(g, tx, y, dry) && !mg_foot(g, x, ty, dry);
}
internal void mg_walk(const struct mg *g, int x0, int y0, uint8_t *seen, int *queue, uint8_t mark, int dry) {
    int n = g->n, head = 0, tail = 0;
    queue[tail++] = y0 * n + x0;
    seen[y0 * n + x0] = mark;
    while (head < tail) {
        int x = queue[head] % n, y = queue[head] / n;
        head++;
        for (int k = 0; k < 9; k++) {
            int tx = x + k % 3 - 1, ty = y + k / 3 - 1;
            int kind = mg_kind(g, tx, ty);
            if (kind == MG_K_OFF || seen[ty * n + tx] || kind == MG_K_DEEP || kind == MG_K_CLIFF || (dry && kind == MG_K_SHALLOWS)) continue;
            if (mg_corner_shut(g, x, y, tx, ty, dry)) continue;
            seen[ty * n + tx] = mark;
            queue[tail++] = ty * n + tx;
        }
    }
}
// THE LANDS AS THE GAME WILL NUMBER THEM, in the log: the pieces of 40 land tiles and more a walk makes of the ground
// as it lies, and with what stands on it (trees, mines, forage) - the same since NO OBJECT SHUTS A WAY
internal int mg_stands(const struct mg *g, int x, int y);
internal void mg_lands_log(const struct mg *g) {
    int n = g->n, *queue = malloc((size_t)(n * n) * sizeof *queue);
    uint8_t *lab = malloc((size_t)(n * n));
    for (int obj = 0; queue && lab && g_log && obj < 2; obj++) {
        memset(lab, 0, (size_t)(n * n));
        fprintf(g_log, "# mapgen: the lands of 40 tiles and more %s:", obj ? "with what stands on it" : "as the ground lies");
        for (int i = 0; i < n * n; i++) {
            int head = 0, tail = 0, land = 0;
            if (lab[i] || (obj ? mg_stands(g, i % n, i / n) : !mg_foot(g, i % n, i / n, 0))) continue;
            queue[tail++] = i; lab[i] = 1;
            while (head < tail) {
                int x = queue[head] % n, y = queue[head] / n;
                head++;
                land += mg_kind(g, x, y) == MG_K_LAND;
                for (int k = 1; k < 9; k += 2) {   // by the sides: a step by a corner needs one of them (mg_walk)
                    int tx = x + k % 3 - 1, ty = y + k / 3 - 1;
                    if ((obj ? mg_stands(g, tx, ty) : !mg_foot(g, tx, ty, 0)) || lab[ty * n + tx]) continue;
                    lab[ty * n + tx] = 1; queue[tail++] = ty * n + tx;
                }
            }
            if (land >= 40) fprintf(g_log, " %d", land);
        }
        fprintf(g_log, "%s", obj ? "" : "\n");
    }
    if (g_log) fprintf(g_log, " (%d objects not put: one would have shut a way)\n", g->shut);
    free(queue); free(lab);
}
// THE GROUND A START'S UNITS STAND ON (map_start's capitol and nomads): what its citizens reach from x0, y0 as the
// game sees it once the map's objects stand - over land and through shallow water (a ford: the player 2026-12-06, "the
// landmass check seems to be stopped by shallow water, wich cuts the spread short of rivers with fords"), not through a
// tree, a mine or a forage patch, and a diagonal step only where both tiles beside it are open too. seen 1 a land tile
// (a citizen may be put there), 2 shallow water (walked through only). The game's land areas are split so (2026-12-06, the
// citizens' tiles' areas read: up to 88 of 500 nomads on One Continent in another area than their start by mg_walk);
// a citizen in a pocket of its own got an order to gather beyond it, found nothing it reaches and was sent to 0,0 -
// the game's gathering read an empty target and crashed (Lakeland's seed 2, 30 citizens and more). Nor on the map's
// edge: the tiles beside the diamond's border or space are an area of their own in the game (all of the rest, read:
// x - y = -58 on a map of 116, Art of Conquest's beside space)
internal int mg_open(const struct mg *g, int x, int y) {
    int o = x < 0 || y < 0 || x >= g->n || y >= g->n ? 0 : g->obj[y * g->n + x];
    int kind = mg_kind(g, x, y);
    if ((kind != MG_K_LAND && kind != MG_K_SHALLOWS) || (o && o - 1 != MG_FISH && o - 1 != MG_ANIMAL && o - 1 != MG_AMBIENT)) return 0;
    for (int k = 0; k < 9; k++)
        if (mg_kind(g, x + k % 3 - 1, y + k / 3 - 1) == MG_K_OFF) return 0;
    return 1;
}
internal void mg_walk_open(const struct mg *g, int x0, int y0, uint8_t *seen, int *queue) {
    int n = g->n, head = 0, tail = 0;
    queue[tail++] = y0 * n + x0;
    seen[y0 * n + x0] = mg_kind(g, x0, y0) == MG_K_LAND ? 1 : 2;
    while (head < tail) {
        int x = queue[head] % n, y = queue[head] / n;
        head++;
        for (int k = 0; k < 9; k++) {
            int tx = x + k % 3 - 1, ty = y + k / 3 - 1;
            if (!mg_open(g, tx, ty) || seen[ty * n + tx] || (tx != x && ty != y && (!mg_open(g, tx, y) || !mg_open(g, x, ty)))) continue;
            seen[ty * n + tx] = mg_kind(g, tx, ty) == MG_K_LAND ? 1 : 2;
            queue[tail++] = ty * n + tx;
        }
    }
}
// A START'S GROUND (the player 2026-11-30: "it should stay playable ... one player has no trees and cant reach most
// mines on its island, the other is stuck on a plateu with no acces to the coast"): of its continent's land the tiles
// its walk reaches (*own all of them), and whether it reaches the shore (a tile beside the sea: its docks) -> reached
internal int mg_start_ground(const struct mg *g, int i, uint8_t *seen, int *queue, int *own, int *shore) {
    int n = g->n, k = mg_side(g, g->sx[i], g->sy[i]), got = 0;
    memset(seen, 0, (size_t)(n * n));
    mg_walk(g, g->sx[i], g->sy[i], seen, queue, 1, 0);
    *own = 0; *shore = 0;
    for (int t = 0; t < n * n; t++) {
        int x = t % n, y = t / n;
        if (mg_kind(g, x, y) != MG_K_LAND || mg_side(g, x, y) != k) continue;
        (*own)++;
        if (!seen[t]) continue;
        got++;
        for (int d = 0, kd; d < 9 && !*shore; d++) *shore = ((kd = mg_kind(g, x + d % 3 - 1, y + d / 3 - 1)) == MG_K_DEEP || kd == MG_K_SHALLOWS) && g->marsh[(y + d / 3 - 1) * n + x + d % 3 - 1] == 2;
    }
    return got;
}
// the starts' ground appended to a line: "; the starts' ground: 1210 of 1388 shore, ..." (each start's reached of its
// continent's land, and whether it reaches the shore)
internal void mg_ground_report(const struct mg *g, char *out, int cap) {
    int n = g->n, *queue = malloc((size_t)(n * n) * sizeof *queue), at = (int)strlen(out);
    uint8_t *seen = malloc((size_t)(n * n));
    if (queue && seen && at < cap - 40) at += snprintf(out + at, (size_t)(cap - at), "; the starts' ground:");
    for (int i = 0; queue && seen && i < g->np && at < cap - 40; i++) {
        int own, shore, got = mg_start_ground(g, i, seen, queue, &own, &shore);
        at += snprintf(out + at, (size_t)(cap - at), " %d of %d%s", got, own, g->dry ? "" : shore ? " shore" : " NO SHORE");
    }
    free(queue); free(seen);
}
// the piece of land tile i is on, as a walk goes (mg_walk), labelled id in piece[] (queue: n n)
internal void mg_piece(const struct mg *g, int i, int *piece, int *queue, int id) {
    int n = g->n, head = 0, tail = 0;
    queue[tail++] = i;
    piece[i] = id;
    while (head < tail) {
        int x = queue[head] % n, y = queue[head] / n;
        head++;
        for (int k = 0; k < 9; k++) {
            int tx = x + k % 3 - 1, ty = y + k / 3 - 1;
            int kind = mg_kind(g, tx, ty);
            if (kind == MG_K_OFF || piece[ty * n + tx] || kind == MG_K_DEEP || kind == MG_K_CLIFF || mg_corner_shut(g, x, y, tx, ty, 0)) continue;
            piece[ty * n + tx] = id;
            queue[tail++] = ty * n + tx;
        }
    }
}
// A start a walker from its continent's first does not reach (a river from a range's foot to the sea on either side
// of it, say): the way to it from what is reached (seen[] = mark) that goes through the fewest tiles of a river's
// deep water - found level by level, a level the tiles reached through as many of them -, and a ford where it
// goes through some (as wide as the run of deep tiles). Only a river's water is gone through: inland, no deeper than a big river's bed (1.7) - not the sea's, a lake's
// middle, a cliff. target: the tile to reach (a start's, a tile of land cut off). -> the fords laid (0: no such way).
// queue: 2 n n, from: n n, cost: n n.
// A WADING BANK to land cut off by the sea (the player 2026-11-30: "it should stay playable" - a fjord across a
// continent's north left 37 % of its land beyond deep water, no ford there (a river's only) and no ramp (land to land)):
// the way from the target to the land reached that crosses the fewest tiles of deep water, on its own continent and 8
// off the channel or a strait (never two continents or islands joined), its deep water's corners raised to 0.4 under
// the level, 1.5 corners about the way - waded, as a coastal island's bank -, the floor beside it falling away from
// there (mg_shoal_fall, from 1.5 tiles off the way's tiles' middles: until 2026-12-13 the sea's floor began at the
// box's edge, a step of 3 and more tile by tile along the way). -> 1 laid, 0 none
internal int mg_bank_way(struct mg *g, const uint8_t *seen, uint8_t mark, int target, int *queue, int *from) {
    int n = g->n, side = mg_side(g, target % n, target / n), *dist = malloc((size_t)(n * n) * sizeof *dist), head = n * n, tail = n * n, end = -1;
    if (!dist) return 0;
    for (int i = 0; i < n * n; i++) { dist[i] = 1 << 30; from[i] = -2; }
    dist[target] = 0; from[target] = -1; queue[head] = target; tail = head + 1;
    while (head < tail && end < 0) {   // (0-1: land 0, deep water 1 - a deque in queue's 2 n n)
        int at0 = queue[head++], x = at0 % n, y = at0 / n;
        if (seen[at0] == mark) { end = at0; break; }
        for (int k = 0; k < 9; k++) {
            int tx = x + k % 3 - 1, ty = y + k / 3 - 1, at = ty * n + tx, kind = mg_kind(g, tx, ty);
            if (k == 4 || kind == MG_K_OFF || mg_side(g, tx, ty) != side || mg_chan(g, tx, ty) < 8 || mg_hole(g, tx, ty) < 8) continue;   // (over cliffs too: a ramp joins them next round)
            int c = kind == MG_K_DEEP, d = dist[at0] + c;
            if (d >= dist[at]) continue;
            dist[at] = d; from[at] = at0;
            if (c) { if (tail < 2 * n * n) queue[tail++] = at; }
            else if (head > 0) queue[--head] = at;
        }
    }
    int deep = end >= 0 ? dist[end] : 0;
    free(dist);
    if (end < 0 || deep > 10) return 0;   // (more than 10 tiles of deep water: an island of its own, not land cut off)
    for (int i = end; i >= 0; i = from[i]) {
        if (mg_kind(g, i % n, i / n) != MG_K_DEEP) continue;
        for (int cy = i / n - 1; cy <= i / n + 2; cy++)
            for (int cx = i % n - 1; cx <= i % n + 2; cx++)
                if (mg_corner(g, cx, cy) && g->h[cy * g->m + cx] < -0.4f) g->h[cy * g->m + cx] = -0.4f;
        float px = (float)(i % n) + 0.5f, py = (float)(i / n) + 0.5f;
        for (int cy = i / n - MG_SHOAL_REACH - 1; cy <= i / n + MG_SHOAL_REACH + 2; cy++)
            for (int cx = i % n - MG_SHOAL_REACH - 1; cx <= i % n + MG_SHOAL_REACH + 2; cx++) {
                float dx = (float)cx - px, dy = (float)cy - py, d = sqrtf(dx * dx + dy * dy) - 1.5f, bed = -0.4f - mg_shoal_fall(d);
                if (d > 0 && d <= MG_SHOAL_REACH && mg_corner(g, cx, cy) && g->h[cy * g->m + cx] < bed) g->h[cy * g->m + cx] = bed;
            }
    }
    return 1;
}
internal int mg_ford_way(struct mg *g, const uint8_t *seen, uint8_t mark, int target, int *queue, int *from, uint8_t *cost) {
    int n = g->n, *next = queue + n * n, head = 0, tail = 0, more = 0, laid = 0, way = 0;
    // a way at all? A flood from the target through what the search below goes through, until a tile beside one
    // reached: none (an island off the coast, land shut in by cliffs) and that search - from the whole of the land
    // reached, the most of the map - is spared, as it would find none either (a tile's passing is its own kind's, the
    // same both ways). The islands by the land's area made it fail some 50 times a map at 1000 tiles a side, 0.3 s.
    memset(cost, 0, (size_t)(n * n));
    queue[tail++] = target;
    cost[target] = 1;
    while (head < tail && !way) {
        int x = queue[head] % n, y = queue[head] / n;
        head++;
        for (int k = 0; k < 9 && !way; k++) {
            int tx = x + k % 3 - 1, ty = y + k / 3 - 1, at = ty * n + tx;
            int kind = mg_kind(g, tx, ty);
            float lo, hi;
            if (kind == MG_K_OFF) continue;
            if (seen[at] == mark) { way = 1; continue; }
            if (cost[at] || kind == MG_K_CLIFF) continue;
            if (kind == MG_K_DEEP && !(mg_f(g, tx, ty) > 0.5f && mg_tile_span(g, tx, ty, &lo, &hi) && lo >= -1.7f)) continue;
            cost[at] = 1;
            queue[tail++] = at;
        }
    }
    if (!way) return 0;
    head = tail = 0;
    memset(cost, 255, (size_t)(n * n));
    for (int i = 0; i < n * n; i++)
        if (seen[i] == mark) { cost[i] = 0; from[i] = -1; queue[tail++] = i; }
    for (int level = 0; level < 200 && cost[target] == 255 && tail; level++) {
        for (; head < tail; head++) {
            int x = queue[head] % n, y = queue[head] / n;
            for (int k = 0; k < 9; k++) {
                int tx = x + k % 3 - 1, ty = y + k / 3 - 1, at = ty * n + tx;
                int kind = mg_kind(g, tx, ty);
                float lo, hi;
                if (kind == MG_K_OFF || cost[at] != 255 || kind == MG_K_CLIFF) continue;
                if (kind != MG_K_DEEP) { cost[at] = (uint8_t)level; from[at] = queue[head]; queue[tail++] = at; }
                else if (mg_f(g, tx, ty) > 0.5f && mg_tile_span(g, tx, ty, &lo, &hi) && lo >= -1.7f) { cost[at] = (uint8_t)(level + 1); from[at] = queue[head]; next[more++] = at; }
            }
        }
        memcpy(queue, next, (size_t)more * sizeof *queue);
        head = 0; tail = more; more = 0;
    }
    if (cost[target] == 255) return 0;
    // back along the way: a ford at the middle of each run of deep tiles, across the river as the way goes (from the
    // tile before the run to the one after it)
    for (int i = target, run = 0, sx = 0, sy = 0, last = target; i >= 0; i = from[i]) {
        int deep = mg_kind(g, i % n, i / n) == MG_K_DEEP;
        if (deep) { run++; sx += i % n; sy += i / n; continue; }
        if (run && g->fords < MG_FORDS) {
            float wx = (float)(i % n - last % n), wy = (float)(i / n - last / n), wl = sqrtf(wx * wx + wy * wy);
            g->ford[g->fords].x = (float)sx / (float)run + 0.5f; g->ford[g->fords].y = (float)sy / (float)run + 0.5f; g->ford[g->fords].w = fmaxf(1.0f, (float)run * 0.5f);
            g->ford[g->fords].ax = wl > 0 ? wx / wl : 1; g->ford[g->fords].ay = wl > 0 ? wy / wl : 0;
            mg_ford_lay(g, g->fords++);
            laid++;
        }
        run = sx = sy = 0;
        last = i;
    }
    return laid;
}
// A RAMP to land cut off by cliffs (the player 2026-11-29, of plateaus on which a start may be: every plateau and tier
// reached - its own ramps can be taken by a range standing on it, the shore, another plateau's rim; 2026-11-30, of the
// first ones - the fewest tiles' way, a flat floor cut straight through a range: "give it pathfinding where it has to cut
// down the least abount of terrain, than it could have turned the gap to the left into a passage, also let it slope the
// terrain, not just cut trough with a flat path"): the cheapest way from the target to what is reached (seen[] = mark)
// - a tile a step (1.41 across), a cliff 2 more and 2 a step of its corners' spread, the ground over the target's 0.4
// a step: a gap before a wall, low ground before a ridge; deep water not gone through. Along it the floor as low as it
// must be to rise no more than MG_RAMP_SLOPE steps a tile anywhere - the ground where it is no steeper, lowered where it
// is, and on back onto the high ground behind the target as far as the drop needs -, dug as a pass (mg_pass_dig): a
// floor 3 corners wide, its sides as steep as the ground round them needs to be met MG_CREEK_OUT tiles further. Into
// the heights only (mg_afoot: the ground is set again). -> 1 if a ramp was cut. queue: n n, from: n n
#define MG_RAMP_SLOPE 0.7f
// a repair's way dug (a ramp, a landing): the floor v within 1.6 corners of the point, its sides rising 0.6 a corner
// from there - a valley, no cliff (the player 2026-11-30, a small island cut up: "it should stay playable"; the sides
// as steep as it took to meet the ground 8 corners out were cliffs - a way 6 steps down a plateau walled off the land
// beside it, 216 tiles of an island, and the next round dug again)
// - its sides out as far as it takes them to rise over the map's highest ground (g->dig_top): a box of 16 corners
// cut a high range's flanks off at its edge, a square walled in by straight cliffs (the player 2026-12-02, a ramp
// through Landlocked's mountains "lots, large": "a large square mountain section that got smothed out, with very
// strong cut looking edges")
internal void mg_pass_dig(struct mg *g, float qx, float qy, float v) {
    int ix = (int)floorf(qx + 0.5f), iy = (int)floorf(qy + 0.5f), r = (int)ceilf(1.6f + fmaxf(0, g->dig_top - v) / 0.6f) + 1;
    r = r < 16 ? 16 : r > 96 ? 96 : r;
    for (int cy = iy - r; cy <= iy + r; cy++)
        for (int cx = ix - r; cx <= ix + r; cx++) {
            if (!mg_corner(g, cx, cy)) continue;
            // (in a range's rock - its flank, never walked: a wall there cuts nothing off - a pass: 3 corners of that
            // slope beside the floor, then gorge walls of 2.5 a corner; the gentle sides all the way took a whole range
            // away to reach a valley in it - the player 2026-12-02: "shouldnt it digh pathways and passages insted?")
            int i = cy * g->m + cx, rock = g->mt[i] > 1.8f && g->mb[i] + g->mt[i] > g->plat[i];
            float ex = (float)cx - qx, ey = (float)cy - qy, d = sqrtf(ex * ex + ey * ey), out = fmaxf(0, d - 1.6f);
            float w = v + (rock ? 0.6f * fminf(out, 3) + 2.5f * fmaxf(0, out - 3) : 0.6f * out);
            if (w < g->h[cy * g->m + cx]) g->h[cy * g->m + cx] = w;
        }
}
internal float mg_tile_mean(const struct mg *g, int x, int y) {
    const float *h = g->h + y * g->m + x;
    return 0.25f * (h[0] + h[1] + h[g->m] + h[g->m + 1]);
}
internal int mg_ramp_way(struct mg *g, const uint8_t *seen, uint8_t mark, int target, int *queue, int *from) {
    // (the heap's entries keep their own cost - a tile's cost lowered later is a new entry, the old one passed over)
    int n = g->n, cap = 2 * n * n, len = 0, ne = 0, end = -1;
    float *key = malloc((size_t)(n * n) * sizeof *key), *ekey = malloc((size_t)cap * sizeof *ekey);
    int *heap = malloc((size_t)cap * sizeof *heap), *enode = malloc((size_t)cap * sizeof *enode);
    uint8_t *done = calloc((size_t)(n * n), 1);
    (void)queue;
    if (!key || !ekey || !heap || !enode || !done) { free(key); free(ekey); free(heap); free(enode); free(done); return 0; }
    for (int i = 0; i < n * n; i++) { key[i] = 1e30f; from[i] = -2; }
    float href = mg_tile_mean(g, target % n, target / n);
    key[target] = 0; from[target] = -1;
    ekey[ne] = 0; enode[ne] = target; mg_heap_push(heap, &len, ekey, ne++);
    while (len && end < 0) {
        int at0 = enode[mg_heap_pop(heap, &len, ekey)], x = at0 % n, y = at0 / n;
        if (done[at0]) continue;
        done[at0] = 1;
        if (seen[at0] == mark && mg_kind(g, x, y) != MG_K_CLIFF) { end = at0; break; }
        for (int k = 0; k < 9; k++) {
            int tx = x + k % 3 - 1, ty = y + k / 3 - 1, at = ty * n + tx, kind = mg_kind(g, tx, ty);
            float lo, hi;
            if (k == 4 || kind == MG_K_OFF || kind == MG_K_DEEP || done[at] || !mg_tile_span(g, tx, ty, &lo, &hi)) continue;
            float c = key[at0] + ((k & 1) ? 1.0f : 1.4142f) * (1 + (kind == MG_K_CLIFF ? 2 + 2 * (hi - lo) : 0) + 0.4f * fmaxf(0, mg_tile_mean(g, tx, ty) - href));
            if (c < key[at] && ne < cap) { key[at] = c; from[at] = at0; ekey[ne] = c; enode[ne] = at; mg_heap_push(heap, &len, ekey, ne++); }
        }
    }
    free(key); free(ekey); free(heap); free(enode); free(done);
    if (end < 0) return 0;
    int steps = 0;
    for (int i = end; i >= 0; i = from[i]) steps++;
    float g0 = mg_tile_mean(g, target % n, target / n), ge = mg_tile_mean(g, end % n, end / n);
    int back = g0 > ge ? (int)ceilf((g0 - ge) / MG_RAMP_SLOPE) + 2 : 0, np = steps + back;
    float *px = malloc((size_t)np * 5 * sizeof *px), *py = px + np, *gr = py + np, *s = gr + np, *v = s + np;
    if (!px) return 0;
    for (int i = end, q = np - 1; i >= 0; i = from[i], q--) { px[q] = (float)(i % n) + 0.5f; py[q] = (float)(i / n) + 0.5f; gr[q] = mg_tile_mean(g, i % n, i / n); }
    float bx = steps > 1 ? px[back] - px[back + 1] : 0, by = steps > 1 ? py[back] - py[back + 1] : 0, bl = sqrtf(bx * bx + by * by);
    if (bl > 0) { bx /= bl; by /= bl; }
    for (int q = 1; q <= back; q++) {   // (on back onto the high ground behind the target: the way's own direction there)
        float x = px[back] + bx * (float)q, y = py[back] + by * (float)q, lo, hi;
        int tx = (int)floorf(x), ty = (int)floorf(y);
        px[back - q] = x; py[back - q] = y;
        gr[back - q] = mg_tile_span(g, tx, ty, &lo, &hi) ? mg_tile_mean(g, tx, ty) : gr[back - q + 1];
    }
    s[0] = 0;
    for (int q = 1; q < np; q++) s[q] = s[q - 1] + sqrtf((px[q] - px[q - 1]) * (px[q] - px[q - 1]) + (py[q] - py[q - 1]) * (py[q] - py[q - 1]));
    for (int a = 0; a < np; a++) {   // (the floor: the highest that rises no more than MG_RAMP_SLOPE a tile and is nowhere over the ground)
        v[a] = gr[a];
        for (int b = 0; b < np; b++) v[a] = fminf(v[a], gr[b] + MG_RAMP_SLOPE * fabsf(s[a] - s[b]));
    }
    for (int a = 0; a + 1 < np; a++)
        for (float t = 0; t < 1; t += 0.4f)
            mg_pass_dig(g, px[a] + (px[a + 1] - px[a]) * t, py[a] + (py[a + 1] - py[a]) * t, v[a] + (v[a + 1] - v[a]) * t);
    free(px);
    g->ramps++;
    return 1;
}
// The map's promises looked at: the continents apart on foot (g->afoot 0: two continents' starts, or the New World no
// start's), a continent's starts
// reached from one another (g->cut 0) - with rivers too deep to walk through they were not always (the first huge
// map had one behind a range and the two rivers from its ends). mend: where one isn't, fords laid on the way to it
// (mg_ford_way) - into the heights only: the ground is to be set again. -> the fords laid.
internal int mg_afoot(struct mg *g, int mend) {
    int n = g->n, *queue = malloc((size_t)(n * n) * 2 * sizeof *queue), *from = malloc((size_t)(n * n) * sizeof *from), laid = 0;
    uint8_t *seen = calloc((size_t)(n * n), 1), *cost = malloc((size_t)(n * n));
    g->afoot = g->cut = g->walked = g->walkable = g->fords_ok = 0;
    g->dig_top = 0;
    for (int i = 0; i < g->m * g->m; i++) g->dig_top = fmaxf(g->dig_top, g->h[i]);
    for (int i = 0; queue && from && seen && cost && i < g->np; i++) {
        int at = g->sy[i] * n + g->sx[i], way;
        uint8_t mark = (uint8_t)(1 + i % g->homes);
        if (seen[at] == mark) continue;
        if (seen[at]) { g->afoot = 1; continue; }
        if (i >= g->homes) {
            way = mend ? mg_ford_way(g, seen, mark, at, queue, from, cost) : 0;
            if (mend && !way) way = mg_ramp_way(g, seen, mark, at, queue, from);   // (behind a cliff: a plateau's top)
            laid += way;
            g->cut += !way;
        }
        mg_walk(g, g->sx[i], g->sy[i], seen, queue, mark, 0);
    }
    // A START'S WAY TO THE SEA (the player 2026-11-30: "the other is stuck on a plateu with no acces to the coast" - a
    // small island's coast all rocky or bluffs, a plateau between): none from its walk's land - a landing dug down to its
    // continent's sea nearest it (below: through a rocky coast's cliff, off a plateau)
    for (int i = 0; mend && !g->dry && seen && queue && from && i < g->np; i++) {
        uint8_t mark = (uint8_t)(1 + i % g->homes);
        int side = mg_side(g, g->sx[i], g->sy[i]), shore = 0, best = -1, bd = 1 << 30;
        for (int t = 0; t < n * n && !shore; t++) {
            if (seen[t] != mark || mg_kind(g, t % n, t / n) != MG_K_LAND) continue;
            for (int d = 0, kd; d < 9 && !shore; d++) {
                int tx = t % n + d % 3 - 1, ty = t / n + d / 3 - 1;
                shore = ((kd = mg_kind(g, tx, ty)) == MG_K_DEEP || kd == MG_K_SHALLOWS) && g->marsh[ty * n + tx] == 2;
            }
        }
        if (shore) continue;
        for (int t = 0; t < n * n; t++) {   // the sea nearest the start, by its continent
            int x = t % n, y = t / n, dx = x - g->sx[i], dy = y - g->sy[i], kt = mg_kind(g, x, y);
            if (dx * dx + dy * dy >= bd || (kt != MG_K_DEEP && kt != MG_K_SHALLOWS) || g->marsh[t] != 2 || mg_side(g, x, y) != side) continue;
            bd = dx * dx + dy * dy; best = t;
        }
        int from_at = -1, fd = 1 << 30;   // its walk's land nearest that sea - 10 tiles off the start where it has any (the dig's walls round a yard walled it in)
        for (int pass = 0; pass < 2 && from_at < 0; pass++)
            for (int t = 0; best >= 0 && t < n * n; t++) {
                int dx = t % n - best % n, dy = t / n - best / n, sx = t % n - g->sx[i], sy = t / n - g->sy[i];
                if (!pass && sx * sx + sy * sy < 100) continue;
                if (seen[t] == mark && mg_kind(g, t % n, t / n) == MG_K_LAND && dx * dx + dy * dy < fd) { fd = dx * dx + dy * dy; from_at = t; }
            }
        if (from_at < 0) continue;
        // A LANDING: a way dug from that land down to the sea - its floor falling MG_RAMP_SLOPE a tile at most to just
        // over the water, begun back on the high ground as far as that takes (a ramp, mg_ramp_way, joins land to land:
        // a small island's coast all cliff over deep water has no land below to join; one the other way round, from
        // the coast up, dug a pit where it ended under the plateau's top)
        float ax = (float)(from_at % n) + 0.5f, ay = (float)(from_at / n) + 0.5f, wx = (float)(best % n) + 0.5f, wy = (float)(best / n) + 0.5f;
        float dx = wx - ax, dy = wy - ay, len = sqrtf(dx * dx + dy * dy), top = mg_tile_mean(g, from_at % n, from_at / n);
        if (len < 0.5f) continue;
        dx /= len; dy /= len;
        float back = fmaxf(0, (top - 0.2f) / MG_RAMP_SLOPE - len) + 1, all = back + len;
        // the floor as a ramp's (mg_ramp_way): the highest that rises no more than MG_RAMP_SLOPE a tile and is nowhere
        // over the ground, the water's end 0.2 - only dug, never filled (a floor straight down from the top left the
        // drop of a plateau's rim below it standing: still a cliff)
        int np2 = (int)(all / 0.4f) + 2;
        float *gr = malloc((size_t)np2 * 2 * sizeof *gr), *fl = gr ? gr + np2 : NULL;
        if (!gr) continue;
        for (int q = 0; q < np2; q++) {
            float s = fminf(all, (float)q * 0.4f), x = ax - dx * back + dx * s, y = ay - dy * back + dy * s, lo, hi;
            int tx = (int)floorf(x), ty = (int)floorf(y);
            gr[q] = mg_tile_span(g, tx, ty, &lo, &hi) ? mg_tile_mean(g, tx, ty) : 0.2f;
            if (q == np2 - 1 || gr[q] < 0.2f) gr[q] = fminf(gr[q], 0.2f);
        }
        for (int a = 0; a < np2; a++) {
            fl[a] = gr[a];
            for (int b = 0; b < np2; b++) fl[a] = fminf(fl[a], gr[b] + MG_RAMP_SLOPE * 0.4f * (float)abs(a - b));
        }
        for (int q = 0; q < np2; q++) {
            float s = fminf(all, (float)q * 0.4f);
            mg_pass_dig(g, ax - dx * back + dx * s, ay - dy * back + dy * s, fl[q]);
        }
        free(gr);
        // on into the water a beach's slope, 0.5 a step a tile from 0.2 to the seabed, 3 tiles wide (a rocky coast's
        // deep water at the foot of the dig left its last tile a cliff)
        for (float s = 0; s <= 6; s += 0.5f) {
            float x = wx + dx * s, y = wy + dy * s, bed = 0.2f - 0.5f * s;
            for (int cy = (int)y - 3; cy <= (int)y + 3; cy++)
                for (int cx = (int)x - 3; cx <= (int)x + 3; cx++) {
                    float ex = (float)cx - x, ey = (float)cy - y;
                    if (mg_corner(g, cx, cy) && ex * ex + ey * ey <= 6.25f && g->h[cy * g->m + cx] < bed) g->h[cy * g->m + cx] = bed;
                }
        }
        laid++;
        g->shore_ramps++;
    }
    for (int i = 0; seen && i < n * n; i++) {
        int land = mg_kind(g, i % n, i / n) == MG_K_LAND;
        g->walkable += land;
        g->walked += land && seen[i];
        if (land && seen[i] && mg_side(g, i % n, i / n) >= g->homes) g->afoot = 1;   // (the New World reached on foot)
    }
    // A CONTINENT NO START IS ON (2026-12-08, with NO STEP BETWEEN TWO CLIFFS: the planets' fourth continent with three
    // players, the New World) had no walker, so nothing of it was reached and none of its land joined - a ridge across
    // it left it two lands to the game (planets, seed 1, three players: 204 and 150 tiles). Its largest piece of
    // land is its reached land now (marked as a home continent's: its number + 1), the rest LAND CUT OFF's as any.
    if (seen && queue && from) {
        int *piece = from, pieces = 0, best[MG_CONTS], *size;
        uint8_t has[MG_CONTS];
        memset(has, 0, sizeof has);
        memset(piece, 0, (size_t)(n * n) * sizeof *piece);
        for (int i = 0; i < n * n; i++) {
            int side = mg_side(g, i % n, i / n);
            if (side < 0 || side >= g->nc || side >= MG_CONTS || mg_kind(g, i % n, i / n) != MG_K_LAND) continue;
            if (seen[i]) has[side] = 1;
            else if (!piece[i]) mg_piece(g, i, piece, queue, ++pieces);
        }
        size = calloc((size_t)pieces + 1, sizeof *size);
        for (int k = 0; k < MG_CONTS; k++) best[k] = -1;
        for (int i = 0; size && i < n * n; i++) if (piece[i] && mg_kind(g, i % n, i / n) == MG_K_LAND) size[piece[i]]++;
        for (int i = 0; size && i < n * n; i++) {
            int side = mg_side(g, i % n, i / n);
            if (!piece[i] || side < 0 || side >= g->nc || side >= MG_CONTS || has[side] || mg_kind(g, i % n, i / n) != MG_K_LAND) continue;
            if (best[side] < 0 || size[piece[i]] > size[piece[best[side]]]) best[side] = i;
        }
        for (int k = 0; size && k < g->nc && k < MG_CONTS; k++)
            if (best[k] >= 0 && !seen[best[k]]) mg_walk(g, best[k] % n, best[k] / n, seen, queue, (uint8_t)(k + 1), 0);
        free(size);
    }
    // LAND CUT OFF: a piece of a continent's land no walker from its starts reaches, 40 tiles and more (between
    // two rivers by the sea, where the network lays no ford: mg_rivers) - a way and fords to it as to a start cut off.
    // The rivers' first maps reached 83 % of the land on one map, the single rivers before 97 %.
    uint8_t *lab = seen && queue && from && cost ? calloc((size_t)(n * n), 1) : NULL;   // (without mend: counted only)
    if (lab) g->left = g->left_tiles = 0;
    for (int i = 0; lab && i < n * n; i++) {
        int side = mg_side(g, i % n, i / n), head = 0, tail = 0;
        if (lab[i] || seen[i] || side < 0 || side >= g->nc || side >= MG_CONTS || mg_kind(g, i % n, i / n) != MG_K_LAND) continue;
        queue[tail++] = i;
        lab[i] = 1;
        while (head < tail) {
            int x = queue[head] % n, y = queue[head] / n;
            head++;
            for (int k = 0; k < 9; k++) {
                int tx = x + k % 3 - 1, ty = y + k / 3 - 1, kind = mg_kind(g, tx, ty);
                if (kind == MG_K_OFF || kind == MG_K_DEEP || kind == MG_K_CLIFF || seen[ty * n + tx] || lab[ty * n + tx] || mg_corner_shut(g, x, y, tx, ty, 0)) continue;
                lab[ty * n + tx] = 1;
                queue[tail++] = ty * n + tx;
            }
        }
        if (tail >= 40) {
            int w = mend ? mg_ford_way(g, seen, (uint8_t)(side + 1), i, queue, from, cost) : 0;
            if (!w && mend) w = mg_ramp_way(g, seen, (uint8_t)(side + 1), i, queue, from);   // (behind a cliff: a plateau's top)
            if (!w && mend) w = mg_bank_way(g, seen, (uint8_t)(side + 1), i, queue, from);   // (beyond the sea: an inlet across)
            laid += w;
            if (!w) { g->left++; g->left_tiles += tail; }
        }
    }
    free(lab);
    // a coastal island's land by its bank's end reached from the bank's other end (on the shore): a walk from there is
    // the pieces of land its tiles are on (piece[], each labelled once - a walk each went over the whole continent,
    // 0.15 s for the islands of a map 1000 tiles a side)
    g->ties_waded = 0;
    int *piece = from, pieces = 0;
    if (piece) memset(piece, 0, (size_t)(n * n) * sizeof *piece);
    for (int k = 0; piece && queue && k < g->islands; k++) {
        int reached = 0, ax = (int)g->isle[k].ax, ay = (int)g->isle[k].ay, bx = (int)g->isle[k].bx, by = (int)g->isle[k].by, id[9], ids = 0;
        if (!g->isle[k].tie || !mg_on(g, bx, by)) continue;
        for (int q = 0; q < 9; q++) {   // (a walk goes from its first tile, whatever its kind, to those round it)
            int tx = bx + q % 3 - 1, ty = by + q / 3 - 1, kind = mg_kind(g, tx, ty), at = ty * n + tx;
            if (kind == MG_K_OFF || kind == MG_K_DEEP || kind == MG_K_CLIFF) continue;
            if (!piece[at]) mg_piece(g, at, piece, queue, ++pieces);
            int j = 0;
            while (j < ids && id[j] != piece[at]) j++;
            if (j == ids) id[ids++] = piece[at];
        }
        for (int y = ay - 2; !reached && y <= ay + 2; y++)
            for (int x = ax - 2; !reached && x <= ax + 2; x++) {
                if (!mg_on(g, x, y) || mg_kind(g, x, y) != MG_K_LAND || mg_isle_in(g, x, y, k) <= 0) continue;
                for (int j = 0; j < ids; j++) reached |= piece[y * n + x] == id[j];
                reached |= x == bx && y == by;
            }
        g->ties_waded += reached;
    }
    for (int k = 0; k < g->fords; k++) {
        int kind = g->ford[k].x < 0 ? MG_K_OFF : mg_kind(g, (int)g->ford[k].x, (int)g->ford[k].y);
        g->fords_ok += kind != MG_K_OFF && kind != MG_K_DEEP && kind != MG_K_CLIFF;
    }
    free(queue); free(from); free(seen); free(cost);
    return laid;
}
internal int mg_type(const char *ident) { return unit_type_named(ident, (int)strlen(ident)); }
// a tile's biome from the two layers. The distance to water first (tiles, 4 ways, the sea's and the rivers'), from every
// water tile outwards. THE RAIN SHADOW: the map has a wind (one of the four screen directions, by the seed); a mountain
// up the wind within 32 tiles dries a place (by up to 0.28 of the moisture), one down the wind within 12 wets it (0.15)
// - a range with forest on one flank and steppe on the other.
internal void mg_biomes(struct mg *g) {
    int n = g->n, *queue = malloc((size_t)(n * n) * sizeof *queue), head = 0, tail = 0;
    uint8_t *wd = calloc((size_t)(n * n), 1);
    if (!queue || !wd) { free(queue); free(wd); memset(g->clim, 4, (size_t)(n * n)); return; }   // no memory: grassland all over
    memset(wd, 255, (size_t)(n * n));
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float lo, hi;
            if (mg_tile_span(g, x, y, &lo, &hi) && lo < 0) { wd[y * n + x] = 0; queue[tail++] = y * n + x; }
        }
    while (head < tail) {
        int i = queue[head++], x = i % n, y = i / n;
        static const int8_t side[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int s = 0; s < 4 && wd[i] < 8; s++) {
            int nx = x + side[s][0], ny = y + side[s][1];
            if (!mg_on(g, nx, ny) || wd[ny * n + nx] != 255) continue;
            wd[ny * n + nx] = (uint8_t)(wd[i] + 1);
            queue[tail++] = ny * n + nx;
        }
    }
    // the sea: the water joined to the water round the land through tiles with a corner that was water before the
    // rivers were dug (f under 0) - a river's and a pond's water is not reached, its mouth is
    uint8_t *sea = g->marsh;
    memset(sea, 0, (size_t)(n * n));   // a second pass (mapgen_make: fords laid after the first) begins anew
    int wind_x = g->seed >> 3 & 1 ? 1 : -1, wind_y = g->seed >> 4 & 1 ? 1 : -1;
    head = tail = 0;
    for (int i = 0; i < n * n; i++)
        if (!wd[i] && mg_f(g, i % n, i / n) < -3.0f) { sea[i] = 2; queue[tail++] = i; }
    while (head < tail) {
        int i = queue[head++], x = i % n, y = i / n;
        static const int8_t side[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int s = 0; s < 4; s++) {
            int nx = x + side[s][0], ny = y + side[s][1], j = ny * n + nx;
            if (!mg_on(g, nx, ny) || wd[j] || sea[j]) continue;
            if (fminf(fminf(mg_f(g, nx, ny), mg_f(g, nx + 1, ny)), fminf(mg_f(g, nx, ny + 1), mg_f(g, nx + 1, ny + 1))) >= 0) continue;
            sea[j] = 2;
            queue[tail++] = j;
        }
    }
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float lo = 0, hi = 0;
            mg_tile_span(g, x, y, &lo, &hi);
            int bare = g->range[y * g->m + x] && g->range[y * g->m + x] <= MG_RANGES && g->range_cliffs[g->range[y * g->m + x] - 1] != CLIFFS_WINTER;   // a hot range: no snow up there
            float t0 = mg_temp(g, x, y), temp = t0 - (bare ? 0 : gc_cooling(t0, hi));
            float by_water = 1 - (float)(wd[y * n + x] < 7 ? wd[y * n + x] : 7) / 7.0f;
            float wet = mg_wet0(g, x, y) + 0.22f * by_water;
            float up = 0, down = 0;
            for (int d = 4; d <= 32; d += 4) {
                int ux = x - wind_x * d * 7 / 10, uy = y - wind_y * d * 7 / 10, vx = x + wind_x * d * 7 / 10, vy = y + wind_y * d * 7 / 10;
                if (mg_corner(g, ux, uy)) up = fmaxf(up, g->mt[uy * g->m + ux] * (1 - (float)d / 36.0f));
                if (d <= 12 && mg_corner(g, vx, vy)) down = fmaxf(down, g->mt[vy * g->m + vx] * (1 - (float)d / 16.0f));
            }
            wet += 0.15f * mg_step(1.5f, 6, down) - 0.28f * mg_step(1.5f, 6, up);
            int b = (temp < -0.3f ? 0 : temp > 0.3f ? 2 : 1) * 3 + (wet < 0.4f ? 0 : wet > 0.6f ? 2 : 1);
            float along, rim;
            int body = mg_planets(g) ? mg_planet(g, x, y, &along, &rim) : 0;
            if (body >= 2) b = 3;   // (a moon: bare rock, the alien craters)
            if (body) b += MG_EARTH_BIOMES;   // (the second planet's the alien one)
            if (body == 2) b = MG_MOON_BIOME;   // (the first planet's moon: the Earth's)
            g->clim[y * n + x] = (uint8_t)b;
            if (sea[y * n + x] != 2) g->marsh[y * n + x] = !wd[y * n + x] && hi < 0 && temp >= -0.3f;   // inland, all under water, not frozen
        }
    free(queue); free(wd);
}
// THE TEXTURES, by their names in the game's data (db\dbterrain.dat; the scripts, Common Terrain Painting.rmv, spell
// them without the blanks): a biome's five for its land, picked by a noise value in their shares; its beach for water
// up to a step deep, Underwater below; one under mines, one under trees. The rivers', lakes' and ponds' bed where they
// don't freeze is Sand - Medium (its own colour type a grey ramp, laid by the reset on its corners above the water;
// the player 2026-11-27: "marshland clashes to much with beach and ice on transitions, i think sand medium with the
// builtin grayscale color ramp is a good fit") - before it Marsh down to a step and the beach's sand below (the player
// 2026-11-24: "only use marshland underwater ... use biome appropriate texture for river shores") - on corners under
// the water, a corner at the water's edge or above has the biome's ground. A wide beach has
// its sand on the land too, a rocky coast pebbles; a mountain's walkable ground is its biome's (up there it is
// colder: mg_biomes - a rock texture of its own beside the cliffs "comes off weird", the player 2026-11-24); cliffs
// get theirs from the game's cliff pass.
// A texture gives its tiles their kind (ee_terrain.kind: what may stand and walk there - the land textures have kinds
// of their own, Grass 0). A name the data hasn't got, or a land texture whose kind is water's or a cliff's: the
// biome's plain one, Grass for that - told in the log.
internal void mg_textures_load(struct mg *g) {
    int grass = terrain_named("Grass"), def = grass >= 0 ? grass : g->map ? map_get_default_terrain(g->map) : 0, bad = 0;
    char names[400] = "";
#define MG_TEX(to, name, land) do { \
        int t_ = terrain_named(name); \
        if (t_ < 0 || ((land) && !terrain_is_land(terrain_at((uint32_t)t_)))) { \
            if (!strstr(names, name) && strlen(names) + strlen(name) + 3 < sizeof names) { strcat(names, names[0] ? ", " : ""); strcat(names, name); } \
            bad++; t_ = -1; \
        } \
        (to) = t_; } while (0)
    for (int b = 0; b < (mg_planets(g) ? MG_BIOMES : MG_EARTH_BIOMES); b++) {
        const struct mg_biome *k = &k_mg_biome[b];
        for (int i = 0; i < 5; i++) {
            MG_TEX(g->tex_land[b][i], k->land[i], 1);
            if (g->tex_land[b][i] < 0) g->tex_land[b][i] = i && g->tex_land[b][0] >= 0 ? g->tex_land[b][0] : def;
        }
        MG_TEX(g->tex_beach[b], k->beach, 0);
        MG_TEX(g->tex_res[b], k->res, 1);
        MG_TEX(g->tex_wood[b], k->wood, 1);
        g->tex_shore[b] = g->tex_beach[b] >= 0 && terrain_is_land(terrain_at((uint32_t)g->tex_beach[b])) ? g->tex_beach[b] : -1;
        if (g->tex_beach[b] < 0) g->tex_beach[b] = def;
        if (g->tex_res[b] < 0) g->tex_res[b] = g->tex_land[b][0];
        if (g->tex_wood[b] < 0) g->tex_wood[b] = g->tex_land[b][0];
        for (int i = 0; i < 6; i++) {
            const struct mg_biome *kt = &k_mg_biome[g->opt.trees_of[b]];   // (a dry biome's at even forests: map_forest_rain)
            int t = kt->trees[i] ? mg_type(kt->trees[i]) : -1, v = kt->grove[i] ? mg_type(kt->grove[i]) : -1;
            if (t >= 0 && type_data(t)) g->tree[b][g->ntree[b]++] = t;
            if (v >= 0 && type_data(v)) g->grove[b][g->ngrove[b]++] = v;
            g->types_missing += (kt->trees[i] && (t < 0 || !type_data(t))) + (kt->grove[i] && (v < 0 || !type_data(v)));
        }
        for (int i = 0; i < 4; i++) {
            int t = k->animals[i] ? mg_type(k->animals[i]) : -1;
            if (t >= 0 && type_data(t)) g->animal[b][g->nanimal[b]++] = t;
            g->types_missing += k->animals[i] && (t < 0 || !type_data(t));
        }
    }
    static const char *const wood[3][6] = { { MG_CONIFERS }, { MG_MIXED }, { MG_MAPLE } };
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 6; i++) {
            int t = wood[k][i] ? mg_type(wood[k][i]) : -1;
            if (t >= 0 && type_data(t)) g->wood[k][g->nwood[k]++] = t;
            g->types_missing += wood[k][i] && (t < 0 || !type_data(t));
        }
    MG_TEX(g->tex_deep, "Underwater", 0);
    MG_TEX(g->tex_inland, "Sand - Medium", 1);
    MG_TEX(g->tex_pebbles, "Pebbles - Small", 1);
    if (g->tex_deep < 0) g->tex_deep = def;
    g->tex_space = -1;
    if (mg_planets(g)) MG_TEX(g->tex_space, "Space", 0);
#undef MG_TEX
    if (g_log && (bad || g->types_missing))
        log_locked("# mapgen: %d ground textures not used (not in the data, or a water's or a cliff's kind of tile): %s; %d tree and animal types not in the data\n",
                   bad, names, g->types_missing);
}
// a tile's ground texture: the game's map's (its tile's kind follows the texture's), a preview's own
internal void mg_set_tex(struct mg *g, int x, int y, int tex) {
    g->tex[y * g->n + x] = (int16_t)tex;
    if (g->map) map_reset_tile(g->map, (uint32_t)x, (uint32_t)y, (uint32_t)tex);
}
// does the cliff pass's rock lie on the tile: a cliff (a step up, 1.5 steps between its corners) lays its type's
// textures on its 2 x 2 block x - 1 .. x, y - 1 .. y (mg_cliff_run), so on a tile whose block's partners right and
// below are one - by the heights, as the pass decides, or a cliff of the game's map. Those around a cliff are of
// the land's kind: free for a tree or a mine, whose ground went over the rock (the player 2026-11-26: "the ground
// texture for trees and mines overwrites cliff textures, stop that")
internal int mg_rock(const struct mg *g, int x, int y) {
    for (int j = 0; j < 4; j++) {
        float lo, hi;
        int cx = x + (j & 1), cy = y + (j >> 1);
        if (mg_tile_span(g, cx, cy, &lo, &hi) && hi >= 1.0f && hi - lo >= 1.4999f) return 1;
        if (mg_kind(g, cx, cy) == MG_K_CLIFF) return 1;
    }
    return 0;
}
// a forest's or a mine's ground on the tile - not over the cliffs' rock: the reset lays it on the tile's four corners,
// the cells x - 1 .. x, y - 1 .. y (mg_textures), none of them the rock's
internal void mg_set_floor(struct mg *g, int x, int y, int tex) {
    for (int j = 0; j < 4; j++)
        if (mg_rock(g, x - (j & 1), y - (j >> 1))) return;
    mg_set_tex(g, x, y, tex);
}
// a preview's tile kinds by the game's rules (spec map.kind_water, kind_shallows): under the water - fewer than 3
// corners at its level or above - deep below 0.75 steps, shallows above; the cliffs come after (mg_cliff_run)
internal void mg_kinds(struct mg *g) {
    int n = g->n;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float lo, hi;
            uint8_t *k = &g->kind[y * n + x];
            if (!mg_tile_span(g, x, y, &lo, &hi)) { *k = MG_K_OFF; continue; }
            const float *h = g->h + y * g->m + x;
            int dry = (h[0] >= 0) + (h[1] >= 0) + (h[g->m] >= 0) + (h[g->m + 1] >= 0);
            if (g->tex_space >= 0 && dry >= 3 && mg_space_tile(g, x, y)) { *k = MG_K_OFF; continue; }   // (space: no walker's; with a water corner too, or a bridge of land went round the sea's end)
            *k = lo < 0 && dry < 3 ? (lo < -0.75f ? MG_K_DEEP : MG_K_SHALLOWS) : MG_K_LAND;
        }
    memset(g->rock, 0, (size_t)(n * n));
}
// a preview's cliffs of a run of row y's tiles (x0 .. x1 - 1) of one cliff type, as the game's cliff pass makes them
// for that run (0x512FB0, mg_steps calls it as map_cliffs_run): first a tile whose highest corner is a step up at
// least and whose corners differ by 1.5 steps (less 0.0001) is a cliff, its 2 x 2 block (x - 1 .. x, y - 1 .. y) the
// type's textures (g->rock: the type + 1); then a tile of the run with 3 of its block off the map or of this type's
// textures laid so far is one too. A water tile stays water, steep or not: the tile's kind setter (EETile vf5
// 0x516E8C) gives one with fewer than 3 corners at the water's level or above its water kind whatever is asked - the
// preview's 901 cliffs against the game's 620 were those
internal void mg_cliff_run(struct mg *g, int x0, int x1, int y, int type) {
    int n = g->n;
    for (int x = x0; x < x1; x++) {
        float lo, hi;
        if (!mg_tile_span(g, x, y, &lo, &hi) || hi < 1.0f || hi - lo < 1.4999f) continue;
        if (g->kind[y * n + x] != MG_K_DEEP && g->kind[y * n + x] != MG_K_SHALLOWS && g->kind[y * n + x] != MG_K_OFF) g->kind[y * n + x] = MG_K_CLIFF;   // (water stays: mg_cliff_feet)
        for (int j = 0; j < 4; j++)
            if (mg_on(g, x - (j & 1), y - (j >> 1))) g->rock[(y - (j >> 1)) * n + x - (j & 1)] = (uint8_t)(type + 1);
    }
    for (int x = x0; x < x1; x++) {
        int block = 0, k = g->kind[y * n + x];
        if (k == MG_K_OFF || k == MG_K_CLIFF || k == MG_K_DEEP || k == MG_K_SHALLOWS) continue;
        for (int j = 0; j < 4; j++) {
            int bx = x - (j & 1), by = y - (j >> 1);
            block += !mg_on(g, bx, by) || g->rock[by * n + bx] == type + 1;
        }
        if (block >= 3) g->kind[y * n + x] = MG_K_CLIFF;
    }
}
// is the tile a cliff by its heights (the pass's first rule: a step up, 1.5 steps between its corners)
internal int mg_steep(const struct mg *g, int x, int y) {
    float lo, hi;
    return mg_tile_span(g, x, y, &lo, &hi) && hi >= 1.0f && hi - lo >= 1.4999f;
}
// THE KINDS AS A LOAD GIVES THEM, a preview's (the game's map: terrain_cliffs.c tc_kinds_as_loaded - a load keeps no
// kind, and a map made run by run of each range's cliff type got others; 98 of 1015 cliffs on a map of 210 tiles
// were a load's only, the player 2026-11-28: "a maps shouldnt change on load!"). The water as before (mg_kinds), a
// steep tile a cliff, then the pass's second rule over the whole map at once - a tile with 3 of its block off the map
// or of rock, every texture there already (a load keeps them): of any of the three types - the pass compares a
// texture's set with those of the map's type's, which they share (counting the map's type alone the preview had 851
// cliffs, the map 1015; any type: 383 of 383 on 116 tiles, 1040 of 1015 on 210 as before the change, 942 of 917) -
// and last a tile of a cliff's kind with rock of its own and nothing steep round it ground again (tc_flat)
internal void mg_kinds_loaded(struct mg *g) {
    int n = g->n;
    uint8_t *rock = g->rock;
    g->rock = calloc((size_t)(n * n), 1);   // (mg_kinds clears it: kept aside)
    if (!g->rock) { g->rock = rock; return; }
    mg_kinds(g);
    free(g->rock);
    g->rock = rock;
    for (int i = 0; i < n * n; i++)
        if (g->kind[i] == MG_K_LAND && mg_steep(g, i % n, i / n)) g->kind[i] = MG_K_CLIFF;
    // (with the editor's terrain_palette the pass is terrain_cliffs.c's: a load keeps the textures, and a block's rock
    // counts only of the map's own cliff type (CLIFFS_DEFAULT, mg_steps) - by any type the preview had 34209 cliffs, the
    // game's map of the player's options 29637, and its walks, repairs and objects parted from the preview's - the
    // player 2026-12-02: "the resources and forests in the preview and in the final generation arent the same")
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            if (g->kind[y * n + x] != MG_K_LAND) continue;
            int block = 0;
            for (int j = 0; j < 4; j++) {
                int bx = x - (j & 1), by = y - (j >> 1);
                block += !mg_on(g, bx, by) || (g_tp_on ? rock[by * n + bx] == CLIFFS_DEFAULT + 1 : rock[by * n + bx] != 0);
            }
            if (block >= 3) g->kind[y * n + x] = MG_K_CLIFF;
        }
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            int steep = 0;
            if (g->kind[y * n + x] != MG_K_CLIFF || !rock[y * n + x]) continue;
            for (int j = 0; j < 9 && !steep; j++) steep = mg_steep(g, x + j % 3 - 1, y + j / 3 - 1);
            if (!steep) g->kind[y * n + x] = MG_K_LAND;
        }
}
// A CLIFF'S FOOT OUT OF THE WATER: a rock wall's lowest tile, its foot corners just under the water and its top 1.8
// steps up, was shallows (mg_cliff_run: water stays water) - land units walked up the wall's face, a Dock stood on it
// against the wall (the player 2026-11-27: "units can stand on cliffs, it has the texture but not the corect flag";
// another session's look at a Dock on a rock coast found the tile) - and one out of deep water was a Dock's place
// against the wall, the wall's flat top its shore (the player's next screenshot, a lake's). The setter's two rules: a
// tile with a corner deeper than 0.75 steps is deep water, one with fewer than 3 corners at the water's level or
// above shallows - only else what is asked. A tile of water whose highest corner is 1.5 steps up has its shallowest
// corners under the water raised to its level, as many as make 3 dry, and its last one to 0.7 steps down if it was
// deeper: a cliff, the open water at its foot. That last corner stays under the water - a river's middle past a
// mountain's flank flows on (deep at its other corners). Twice: a corner raised can make the next tile one. -> the
// tiles raised
internal int mg_cliff_feet(struct mg *g) {
    int raised = 0;
    for (int pass = 0; pass < 2; pass++)
        for (int y = 0; y < g->n; y++)
            for (int x = 0; x < g->n; x++) {
                float lo, hi;
                if (!mg_tile_span(g, x, y, &lo, &hi) || lo >= 0 || hi < 1.5f) continue;
                float *h = g->h + y * g->m + x, *c[4] = { h, h + 1, h + g->m, h + g->m + 1 };
                int dry = (*c[0] >= 0) + (*c[1] >= 0) + (*c[2] >= 0) + (*c[3] >= 0);
                if (dry >= 3) continue;
                for (; dry < 3; dry++) {
                    int up = -1;
                    for (int k = 0; k < 4; k++)
                        if (*c[k] < 0 && (up < 0 || *c[k] > *c[up])) up = k;
                    *c[up] = 0;
                }
                for (int k = 0; k < 4; k++) *c[k] = fmaxf(*c[k], -0.7f);
                raised++;
            }
    return raised;
}
// SPACE LAID on its tiles, after the ground and the cliffs. A tile's kind after a load is its own cell's texture's
// (tc_kinds_as_loaded), and a reset (mg_set_tex) leaves its texture on the cell up and left of it: space reset tile by
// tile was all one tile too far that way, the planets' left rims thick, their right ones in the sea, the preview's
// right (the player 2026-12-03: "to the left the border is to hick and to the right there is nine"). Each cell itself
internal void mg_space_lay(struct mg *g) {
    for (int y = 0; g->tex_space >= 0 && y < g->n; y++)
        for (int x = 0; x < g->n; x++) {
            if (!mg_on(g, x, y) || !mg_space_tile(g, x, y)) continue;
            if (g->map) map_set_texture(g->map, x, y, g->tex_space, 1);
            else g->rock[y * g->n + x] = 0;
        }
}
// The tiles' ground by the height of their first corner (x, y). The game's reset of a tile (0x512D13, mg_set_tex) gives
// it its kind and lays the texture on the cells x - 1 .. x, y - 1 .. y - the tile's four corners, cell x, y being the
// point x + 1, y + 1 (render_ground.c, terrain_filter.c) -, so each corner keeps the last tile's that laid it, done in
// order: the one it is the first corner of. Until 2026-11-27 the water's ground went by the tile's four corners and
// lay half a tile toward -x, -y of the water (the player, of a pond's sand reaching further on one side: "it can be
// seen all over the map that the depth/height reading has an bias to the left"). The coast and the biomes were read
// at that corner already.
internal void mg_textures(struct mg *g) {
    for (int y = 0; y < g->n; y++)
        for (int x = 0; x < g->n; x++) {
            float lo, hi, beach, width, bluff, rocky, f = mg_f(g, x, y);
            if (!mg_tile_span(g, x, y, &lo, &hi)) continue;
            float at = g->h[y * g->m + x];   // the corner the texture lies on
            int b = g->clim[y * g->n + x], sort = g->marsh[y * g->n + x];
            int p = (int)(mg_fbm((float)x * 0.11f + 300, (float)y * 0.11f + 700, g->seed + 30) * 160.0f - 30.0f), k = 0;   // 0 .. 100, evened out
            p = p < 0 ? 0 : p > 99 ? 99 : p;
            while (k < 4 && p >= k_mg_biome[b].share[k]) p -= k_mg_biome[b].share[k++];
            int tex = g->tex_land[b][k];
            mg_coast(g, x, y, &beach, &width, &bluff, &rocky);
            if (lo < 0) g->water++;
            if (at < 0) {
                // the sea's: beach, Underwater only below 3 steps (the player: shallower it looked wrong, beach sand
                // there); a river's, a lake's and a pond's (not the sea's, not frozen): Sand - Medium, frozen its
                // ice; a corner at the water's edge or above the biome's ground
                if (g->used[y * g->n + x] == 2 && sort != 2 && mg_warm(b) && g->tex_pebbles >= 0) tex = g->tex_pebbles;   // a ford
                else if (at < -3.0f && b < MG_EARTH_BIOMES) tex = g->tex_deep;
                else if (sort != 2 && mg_warm(b) && b < MG_EARTH_BIOMES && g->tex_inland >= 0) tex = g->tex_inland;
                else tex = g->tex_beach[b];
            } else {
                // a wide beach's sand on the land, a rocky coast's pebbles
                if (g->used[y * g->n + x] == 2 && mg_warm(b) && g->tex_pebbles >= 0) tex = g->tex_pebbles;   // a ford's bank
                else if (beach > 0.5f && f < width && g->tex_shore[b] >= 0) tex = g->tex_shore[b];
                else if (rocky > 0.5f && f < 2.5f && mg_warm(b) && b < MG_EARTH_BIOMES && g->tex_pebbles >= 0) tex = g->tex_pebbles;
            }
            if (lo >= 0) {   // (the counts by the tiles)
                g->land++;
                g->biome_tiles[b]++;
                g->mountain += g->mt[y * g->m + x] > 2.0f;
            }
            mg_set_tex(g, x, y, tex);
        }
}

// THE WORLD'S OBJECTS. A tile is free for one when it is land of the plain (its corners 0.3 steps up at least and
// within 0.8 of each other), no cliff, not taken and not up a mountain (its foot only: what the plain reaches).
internal int mg_free(const struct mg *g, int x, int y) {
    float lo, hi;
    return mg_tile_span(g, x, y, &lo, &hi) && !g->used[y * g->n + x] && lo >= 0.3f && hi - lo < 0.8f && g->mt[y * g->m + x] < 1.4f && mg_kind(g, x, y) != MG_K_CLIFF;
}
// NO OBJECT SHUTS A WAY (2026-12-08, with mg_walk's NO STEP BETWEEN TWO CLIFFS): a tree, a mine or a forage patch is
// a tile no unit walks and the game's land numbers stop at - and the ways on foot are looked at before the objects
// stand (mg_afoot), so a forest between a cliff and the water, or a mine in a pass, cut a continent in two after all
// (two continents, seed 3: 1122 and 1186 tiles of land as the ground lay, 1098 + 666 + 185 + 93 by the game's
// numbers; one continent, seed 2: 2012, the game 1722 + 117). An object is not put where the open tiles round its
// tile - walked, nothing standing on them - fall apart without it: those beside it (not the corners) must be joined
// to each other round it, corner to side. Then no object parts ground that was one, however many are put: a forest
// keeps a tile's gap where it would have closed a ring or reached from wall to wall.
// LATER (mg_late): the look is a tile's eight neighbours only, and a forest filled in a drawn order has many tiles that
// part them for the moment - a tree to the north and one to the south, the open tiles east and west joined three
// tiles on. Refused for good, a quarter of the trees were gone (planets, seed 1: 275 of 403). So a refused object
// waits and is tried again once all are put, round after round while one more goes in: a pocket fills from its
// inside, and what stays out is the gap's tile.
#define MG_LATE 8192
internal struct { int type, x, y, kind; float angle; } g_mg_late[MG_LATE];   // the objects refused so far, this map's (mg_late)
internal int g_mg_late_n, g_mg_late_on;
internal int mg_stands(const struct mg *g, int x, int y) {   // a tile nothing walks: its kind, or what stands on it
    int o = mg_foot(g, x, y, 0) ? g->obj[y * g->n + x] : 1;
    return o && o - 1 != MG_FISH && o - 1 != MG_ANIMAL && o - 1 != MG_AMBIENT;
}
// THE WAY ROUND: the eight neighbours alone refuse too much - a forest beside a cliff leaves a lane along it, though
// the ground at both ends of the lane is joined round the forest's other side (planets, seed 1: 96 objects not put,
// 282 trees of 403). So where the neighbours fall apart, the open ground itself is walked from one of the tile's sides,
// the tile taken as shut: the other open sides reached, the object parts nothing. Up to MG_PARTS_FAR tiles - a way
// round longer than that counts as none (an object too few, never a land too many). A POCKET may be shut: open ground
// of MG_POCKET tiles at most (the tile a forest leaves bare in its middle - one in ten of its tiles has no tree -, a
// nook between trees and a cliff) is no land anything is sent to, and the tree that closes it was most of what was
// still refused (planets, seed 1: 66 objects not put with the walk alone, 14 with it, 359 trees; 15 maps of five
// layouts: 0 to 30 not put, every continent one land to the game).
#define MG_PARTS_FAR 20000
#define MG_POCKET 6
internal uint32_t *g_mg_parts_seen, g_mg_parts_gen;
internal int *g_mg_parts_queue, g_mg_parts_n;
internal int mg_parts(const struct mg *g, int x, int y) {
    int n = g->n, side[4], sides = 0, head = 0, tail = 0, left;
    for (int k = 1; k < 9; k += 2) if (!mg_stands(g, x + k % 3 - 1, y + k / 3 - 1)) side[sides++] = (y + k / 3 - 1) * n + x + k % 3 - 1;
    if (sides < 2) return 0;
    if (g_mg_parts_n != n * n) {
        free(g_mg_parts_seen); free(g_mg_parts_queue);
        g_mg_parts_seen = calloc((size_t)(n * n), sizeof *g_mg_parts_seen);
        g_mg_parts_queue = malloc((size_t)(n * n) * sizeof *g_mg_parts_queue);
        g_mg_parts_n = g_mg_parts_seen && g_mg_parts_queue ? n * n : 0;
        g_mg_parts_gen = 0;
        if (!g_mg_parts_n) return 1;
    }
    for (int s = 0; s < sides; s++) {   // a side whose ground is a pocket (MG_POCKET tiles at most) is none
        uint32_t gen = ++g_mg_parts_gen;
        head = tail = 0;
        g_mg_parts_seen[y * n + x] = gen;
        g_mg_parts_seen[side[s]] = gen; g_mg_parts_queue[tail++] = side[s];
        while (head < tail && tail <= MG_POCKET) {
            int cx = g_mg_parts_queue[head] % n, cy = g_mg_parts_queue[head] / n;
            head++;
            for (int k = 1; k < 9; k += 2) {
                int tx = cx + k % 3 - 1, ty = cy + k / 3 - 1;
                if (mg_stands(g, tx, ty) || g_mg_parts_seen[ty * n + tx] == gen) continue;
                g_mg_parts_seen[ty * n + tx] = gen; g_mg_parts_queue[tail++] = ty * n + tx;
            }
        }
        if (tail <= MG_POCKET) side[s--] = side[--sides];
    }
    if (sides < 2) return 0;
    uint32_t gen = ++g_mg_parts_gen;
    head = tail = 0;
    g_mg_parts_seen[y * n + x] = gen;
    g_mg_parts_seen[side[0]] = gen; g_mg_parts_queue[tail++] = side[0];
    left = sides - 1;
    while (head < tail && left && tail < MG_PARTS_FAR) {
        int cx = g_mg_parts_queue[head] % n, cy = g_mg_parts_queue[head] / n;
        head++;
        for (int k = 1; k < 9; k += 2) {
            int tx = cx + k % 3 - 1, ty = cy + k / 3 - 1;
            if (mg_stands(g, tx, ty) || g_mg_parts_seen[ty * n + tx] == gen) continue;
            g_mg_parts_seen[ty * n + tx] = gen; g_mg_parts_queue[tail++] = ty * n + tx;
            for (int s = 1; s < sides; s++) left -= side[s] == ty * n + tx;
        }
    }
    return left > 0;
}
internal int mg_shuts(const struct mg *g, int x, int y) {
    static const int ring[8][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 } };   // round it: a side, a corner, a side ...
    int open[8], all = 1, runs = 0;
    for (int k = 0; k < 8; k++) { open[k] = !mg_stands(g, x + ring[k][0], y + ring[k][1]); all &= open[k]; }
    if (all) return 0;
    for (int k = 0; k < 8; k++) {   // a run of open tiles starts after a shut one: counted if a side is in it
        if (!open[k] || open[(k + 7) & 7]) continue;
        int side = 0;
        for (int j = k; open[j & 7] && j < k + 8; j++) side |= !(j & 1);
        runs += side;
    }
    return runs > 1 && mg_parts(g, x, y);
}
// an object of the world's: the game's unit, a preview's mark on its tile -> 1 made
internal int mg_object(struct mg *g, int type, int x, int y, float angle, int kind) {
    ee_unit_type *t = type >= 0 ? type_data(type) : NULL;
    if (t && kind != MG_FISH && kind != MG_ANIMAL && kind != MG_AMBIENT && mg_foot(g, x, y, 0) && mg_shuts(g, x, y)) {
        if (!g_mg_late_on && g_mg_late_n < MG_LATE) { g_mg_late[g_mg_late_n].type = type; g_mg_late[g_mg_late_n].x = x; g_mg_late[g_mg_late_n].y = y; g_mg_late[g_mg_late_n].angle = angle; g_mg_late[g_mg_late_n++].kind = kind; }
        return 0;
    }
    int made = !t ? 0 : g->map ? unit_type_create_on(t, g->world, x, y, g->map, angle) != NULL : 1;
    if (made) g->obj[y * g->n + x] = (uint8_t)(kind + 1);
    g->made[kind] += made;
    return made;
}
internal void mg_late(struct mg *g) {   // the refused ones again, while one more goes in; g->shut: those left out
    g_mg_late_on = 1;
    for (int went = 1; went; ) {
        went = 0;
        for (int i = 0; i < g_mg_late_n; i++) {
            if (g_mg_late[i].type < 0 || g->obj[g_mg_late[i].y * g->n + g_mg_late[i].x]) continue;
            if (mg_object(g, g_mg_late[i].type, g_mg_late[i].x, g_mg_late[i].y, g_mg_late[i].angle, g_mg_late[i].kind)) { g_mg_late[i].type = -1; went = 1; }
        }
    }
    for (int i = 0; i < g_mg_late_n; i++) g->shut += g_mg_late[i].type >= 0 && !g->obj[g_mg_late[i].y * g->n + g_mg_late[i].x];
    g_mg_late_n = g_mg_late_on = 0;
    free(g_mg_parts_seen); free(g_mg_parts_queue);
    g_mg_parts_seen = NULL; g_mg_parts_queue = NULL; g_mg_parts_n = 0;
}
internal int mg_spot_far(const struct mg *g, int x, int y, int apart) {
    for (int i = 0; i < g->nspot; i++) {
        int dx = g->spot[i].x - x, dy = g->spot[i].y - y;
        if (dx * dx + dy * dy < apart * apart) return 0;
    }
    return 1;
}
internal void mg_spot_add(struct mg *g, int x, int y) {
    if (g->nspot < MG_SPOTS) { g->spot[g->nspot].x = x; g->spot[g->nspot].y = y; g->nspot++; }
}
// a free tile lo .. hi tiles from (cx, cy), `apart` from every spot so far: a random point of the ring, 80 tries
internal int mg_ring(struct mg *g, int cx, int cy, int lo, int hi, int apart, int *ox, int *oy) {
    for (int t = 0; t < 80; t++) {
        int dx = mg_int(g, -hi, hi), dy = mg_int(g, -hi, hi), d2 = dx * dx + dy * dy;
        if (d2 < lo * lo || d2 > hi * hi || !mg_free(g, cx + dx, cy + dy) || !mg_spot_far(g, cx + dx, cy + dy, apart)) continue;
        if (g->reach && !g->reach[(cy + dy) * g->n + cx + dx]) continue;
        *ox = cx + dx; *oy = cy + dy;
        return 1;
    }
    return 0;
}
// the nearest such tile lo .. hi from (cx, cy), no draw (a start's herd where the ring's tries found none: on a planet's
// start hemmed in by cliffs, the sea and space 3 of 5 starts had no herd of their own, 2026-12-06): 1, *ox *oy
internal int mg_ring_near(struct mg *g, int cx, int cy, int lo, int hi, int apart, int *ox, int *oy) {
    int best = -1;
    for (int dy = -hi; dy <= hi; dy++)
        for (int dx = -hi; dx <= hi; dx++) {
            int d2 = dx * dx + dy * dy, x = cx + dx, y = cy + dy;
            if (d2 < lo * lo || d2 > hi * hi || (best >= 0 && d2 >= best) || !mg_free(g, x, y) || !mg_spot_far(g, x, y, apart)) continue;
            if (g->reach && !g->reach[y * g->n + x]) continue;
            best = d2; *ox = x; *oy = y;
        }
    return best >= 0;
}
// a free tile anywhere, `away` from every start and `apart` from every spot: 200 tries
internal int mg_anywhere(struct mg *g, int away, int apart, int *ox, int *oy) {
    for (int t = 0; t < 200; t++) {
        int x = mg_int(g, 0, g->n - 1), y = mg_int(g, 0, g->n - 1);
        if (!mg_free(g, x, y) || mg_start_dist(g, (float)x, (float)y) < (float)away || !mg_spot_far(g, x, y, apart) || mg_moon(g, x, y)) continue;   // (a moon has its own: mg_moon_mines)
        *ox = x; *oy = y;
        return 1;
    }
    return 0;
}
// a mine or a forage patch: the object; the biome's ground for one only on its own tile - the 4 corners right under
// it (the player 2026-11-25: on the four tiles beside it too it was a patch round it) -, those beside it kept free
internal int mg_mine(struct mg *g, int kind, int x, int y) {
    static const char *const ident[4] = { "res_gold_mine", "res_iron", "res_stone_mine", "res_forage_bush" };
    static const int8_t side[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    if (!mg_object(g, mg_type(ident[kind]), x, y, 0, kind)) return 0;
    int b = g->clim[y * g->n + x], tex = kind == MG_FORAGE ? g->tex_wood[b] : g->tex_res[b];
    for (int k = 0; k < 5; k++) {
        int tx = x + side[k][0], ty = y + side[k][1];
        if (!mg_free(g, tx, ty)) continue;
        if (!k) mg_set_floor(g, tx, ty, tex);
        g->used[ty * g->n + tx] = 1;
    }
    mg_spot_add(g, x, y);
    return 1;
}
// A CLUMP of mines (the player 2026-11-25: "a low chance of 2 or even more near each other instead of them evenly
// spread over the map"): a place worth a Settlement, walls and a fight. After a mine at x, y, with `chance` in 100,
// 1 more (6 times in 10), 2 (3) or 3 (1) 4 - 6 tiles from it and from each other - room for six miners each and a
// wall round them all -, a gold mine's mostly iron or stone, an iron's or a stone's mostly gold, else its own kind
// (a district of mixed ores is more to hold than a double). within > 0: no further than that from cx, cy (a
// plateau's top). Not within 10 tiles of a start (as the land's other objects). Returns the
// mines laid beside it; each counts against the map's mines, not on top of them (mg_objects).
internal int mg_clump(struct mg *g, int kind, int x, int y, int chance, int cx, int cy, int within, int laid[3]) {
    static const int8_t other[3][2] = { { MG_IRON, MG_STONE }, { MG_GOLD, MG_GOLD }, { MG_GOLD, MG_IRON } };
    if (mg_int(g, 0, 99) >= chance || mg_start_dist(g, (float)x, (float)y) < 10) return 0;
    int r = mg_int(g, 0, 9), extra = r < 6 ? 1 : r < 9 ? 2 : 3, n = 0;
    for (int i = 0; i < extra; i++) {
        int k = mg_int(g, 0, 9) < 6 ? other[kind][mg_int(g, 0, 1)] : kind, ex, ey;
        if (!mg_ring(g, x, y, 4, 6, 4, &ex, &ey)) break;
        if ((within > 0 && (ex - cx) * (ex - cx) + (ey - cy) * (ey - cy) > within * within) || mg_start_dist(g, (float)ex, (float)ey) < 10) continue;
        if (mg_mine(g, k, ex, ey)) { laid[k]++; n++; }
    }
    if (n) { g->clumps++; g->clump_mines += n + 1; }    return n;
}
// a forest: free tiles grown from a seed tile, a neighbour of a tile it has at a time - as many as the seed's biome
// says; a tree of the biome's on 9 in 10 of them, its forest floor under all. grove: a start's own - the biome's
// timber trees where its own are none, 28 - 50 tiles. In the mild green biomes (by_warmth) a forest is all spruce,
// mixed or all maple by the warmth at its seed (the player 2026-11-25: "the pure variants also should exist,
// especially towards cold pure spruce"): from the mild band's cold edge to its warm one, give or take a quarter -
// at the cold edge spruce only, in the middle mixed three times in five, at the warm edge maple only.
internal void mg_forest(struct mg *g, int x, int y, int grove) {
    static const int8_t side[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int b = g->clim[y * g->n + x], other = grove && g->ngrove[b], kinds = other ? g->ngrove[b] : g->ntree[b];
    const int *trees = other ? g->grove[b] : g->tree[b];
    const struct mg_biome *kt = &k_mg_biome[g->opt.trees_of[b]];   // (whose trees: map_forest_rain)
    if (kt->by_warmth && !other) {
        float lo, hi, warm;
        mg_tile_span(g, x, y, &lo, &hi);
        float t0 = mg_temp(g, x, y);
        warm = (t0 - gc_cooling(t0, hi) + 0.3f) / 0.6f + (float)kt->lean / 100.0f + (mg_rnd(g) - 0.5f) * 0.5f;
        int k = warm < 0.35f ? 0 : warm > 0.65f ? 2 : 1;
        if (g->nwood[k]) { trees = g->wood[k]; kinds = g->nwood[k]; g->wood_made[k]++; }    }
    if (!kinds) return;
    int want = grove ? mg_int(g, 28, 50) : mg_int(g, g->opt.size_lo[b], g->opt.size_hi[b]), n = 1, tx[MG_FOREST_MAX], ty[MG_FOREST_MAX];
    tx[0] = x; ty[0] = y;
    g->used[y * g->n + x] = 1;
    for (int t = 0; n < want && t < want * 8; t++) {
        int from = mg_int(g, 0, n - 1), s = mg_int(g, 0, 3), nx = tx[from] + side[s][0], ny = ty[from] + side[s][1];
        if (!mg_free(g, nx, ny)) continue;
        g->used[ny * g->n + nx] = 1;
        tx[n] = nx; ty[n] = ny; n++;
    }
    for (int i = 0; i < n; i++) {
        mg_set_floor(g, tx[i], ty[i], g->tex_wood[b]);
        if (mg_int(g, 0, 9)) mg_object(g, trees[mg_int(g, 0, kinds - 1)], tx[i], ty[i], mg_rnd(g) * 6.2831853f, MG_TREE);
    }
    g->forests++;
    mg_spot_add(g, x, y);
}
// a herd: 3 - 6 animals of one kind of the biome on free tiles within 2 of a spot (they walk: the tiles stay free) -
// none on a moon (bare rock: the alien craters' ground, whose herds are the alien planet's)
internal void mg_herd(struct mg *g, int x, int y) {
    int b = g->clim[y * g->n + x];
    if (!g->nanimal[b] || mg_moon(g, x, y)) return;
    int type = g->animal[b][mg_int(g, 0, g->nanimal[b] - 1)], want = mg_int(g, 3, 6);
    for (int t = 0, n = 0; n < want && t < 30; t++) {
        int ax = x + mg_int(g, -2, 2), ay = y + mg_int(g, -2, 2);
        if (mg_free(g, ax, ay) && mg_object(g, type, ax, ay, mg_rnd(g) * 6.2831853f, MG_ANIMAL)) n++;
    }
    mg_spot_add(g, x, y);
}
internal int mg_rich(struct mg *g, int x, int y, int what) { return mg_int(g, 0, 99) < k_mg_biome[g->clim[y * g->n + x]].rich[what]; }
// a tile g->reach has, or one beside it (a mine, a tree stands on its own tile: the walk goes round it)
internal int mg_reached(const struct mg *g, int x, int y) {
    for (int k = 0; k < 9; k++) {
        int tx = x + k % 3 - 1, ty = y + k / 3 - 1;
        if (tx >= 0 && ty >= 0 && tx < g->n && ty < g->n && g->reach[ty * g->n + tx]) return 1;
    }
    return 0;
}
// the objects of a kind within r tiles of (cx, cy) - while a start's own are laid only those its walk reaches
internal int mg_near(const struct mg *g, int cx, int cy, int r, int kind) {
    int c = 0;
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++)
            c += x >= 0 && y >= 0 && x < g->n && y < g->n && (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r && g->obj[y * g->n + x] == kind + 1
                 && (!g->reach || mg_reached(g, x, y));
    return c;
}
// The land's objects - places drawn by its size, each laid as the biome there gives it, none within 10 tiles of a
// start (its yard and the ring round it its houses and farms take: forests 8 tiles out walled a start in) -, then
// each start's own topped up (the player 2026-11-26: "adding the extra resource patches if needed"): what the land
// already has near it counts. A start has at least its forage patches within 12 tiles, its gold, iron and stone mines
// within 20 (its own laid 13 - 20 out: far enough to want a Settlement), the first of its forests a grove of timber
// (whatever its biome) where it has fewer than 30 trees within 16, the second and third as the biome gives them where
// it has fewer than 60, a fourth fewer than 90, its herds 3 animals each within 18. A start on rich land gets less of
// its own; the map is not even - the player 2026-11-25 on fairness: "this might lean more in a 4x flavour of the
// game". (With one forage patch where the biome gave no second, a tundra start stood at 23 people after 38 minutes,
// the others at 91 - 168: the first epoch has no farms, its food is forage, game and fish - the default 2.)
// THE START'S OWN RESOURCES ([random_map]'s group Starting resources; the player 2026-11-29: "split starting resources
// into forages, gold, iron and stone rows, herds and starting trees too, it can go into its own group"): each 0 - 10 (4 until 2026-12-05),
// the default 2 forage, 2 gold, 2 iron, 1 stone, 1 herd, 3 forests (the grove and two more). The game's own levels
// (the player 2026-11-28: "Nothing" "1 Food" "2 Food, 1 Gold & Iron" "2 Food, 2 Gold & Iron, 1 Stone" "2 Food,
// 3 Gold & Iron, 2 Stone" (island start), one option map_start_resources for a day) are the first four rows so; a
// start without forage near stalls its AI: the player's to choose. Until 2026-11-28 every start got 2 of each.
// THE PILE (the player 2026-12-07: "its possible for the start resource generation to fail, wich is unacaptable,
// generate the in a pile next to the capitol if you must, but they hsould be there"): a start's own that its rings found
// no free place for - a crowded start's (small maps of 116 tiles for 5 players: 1 - 6 of a start's own mines short,
// 20 runs of 2026-12-07) - goes to the tiles nearest the Capitol, MG_PILE_LO tiles from the start's middle out (its
// footprint and two tiles round it kept), any land its walk reaches - on a slope or a mountain's foot too, not only the
// plain's tiles (mg_free) -, each the nearest to the pile's first (one pile beside the Capitol, not a ring round it):
// mines and forage a tile apart all round (the miners' way round them), a grove's trees side by side, a herd's animals
#define MG_PILE_LO 5
#define MG_PILE_HI 40
internal int mg_pile_free(const struct mg *g, int x, int y) {
    if (x < 1 || y < 1 || x >= g->n - 1 || y >= g->n - 1 || g->used[y * g->n + x] || g->obj[y * g->n + x] || mg_kind(g, x, y) != MG_K_LAND) return 0;
    for (int k = 0; k < 9; k++)
        if (mg_kind(g, x + k % 3 - 1, y + k / 3 - 1) == MG_K_OFF) return 0;   // (beside the map's edge: an area of its own in the game)
    return !g->reach || g->reach[y * g->n + x];
}
// the pile's next tile: the free one nearest *px, *py (the pile's first; none yet, *px < 0: the nearest the start sx,
// sy, which becomes it), MG_PILE_LO .. MG_PILE_HI from the start -> 1, *ox *oy
internal int mg_pile_tile(const struct mg *g, int sx, int sy, int *px, int *py, int *ox, int *oy) {
    long best = -1;
    int cx = *px < 0 ? sx : *px, cy = *px < 0 ? sy : *py;
    for (int y = sy - MG_PILE_HI; y <= sy + MG_PILE_HI; y++)
        for (int x = sx - MG_PILE_HI; x <= sx + MG_PILE_HI; x++) {
            long ds = (long)(x - sx) * (x - sx) + (long)(y - sy) * (y - sy), d = (long)(x - cx) * (x - cx) + (long)(y - cy) * (y - cy);
            if (ds < MG_PILE_LO * MG_PILE_LO || ds > MG_PILE_HI * MG_PILE_HI || (best >= 0 && d >= best) || !mg_pile_free(g, x, y)) continue;
            best = d; *ox = x; *oy = y;
        }
    if (best >= 0 && *px < 0) { *px = *ox; *py = *oy; }
    return best >= 0;
}
// a mine or forage patch of kind in the pile -> 1 laid
internal int mg_pile_mine(struct mg *g, int kind, int sx, int sy, int *px, int *py) {
    int x, y;
    for (int t = 0; t < 16 && mg_pile_tile(g, sx, sy, px, py, &x, &y); t++) {
        int laid = mg_mine(g, kind, x, y);
        for (int k = 0; k < 9; k++) g->used[(y + k / 3 - 1) * g->n + x + k % 3 - 1] = 1;   // (laid: a tile apart from the next; not: the game made none there)
        if (laid) return 1;
    }
    return 0;
}
// a grove of `want` trees in the pile, the biome's timber where it has its own (as mg_forest's grove) -> the trees made
internal int mg_pile_grove(struct mg *g, int want, int sx, int sy, int *px, int *py) {
    int x, y, made = 0;
    for (int t = 0; made < want && t < 2 * want && mg_pile_tile(g, sx, sy, px, py, &x, &y); t++) {
        int b = g->clim[y * g->n + x], kinds = g->ngrove[b] ? g->ngrove[b] : g->ntree[b];
        const int *trees = g->ngrove[b] ? g->grove[b] : g->tree[b];
        for (int o = 0; !kinds && o < MG_BIOMES; o++)   // (a biome with no trees: the first that has them)
            if (g->ntree[o]) { kinds = g->ntree[o]; trees = g->tree[o]; b = o; }
        g->used[y * g->n + x] = 1;
        if (!kinds) break;
        if (!mg_object(g, trees[mg_int(g, 0, kinds - 1)], x, y, mg_rnd(g) * 6.2831853f, MG_TREE)) continue;
        mg_set_floor(g, x, y, g->tex_wood[g->clim[y * g->n + x]]);
        made++;
    }
    if (made) { g->forests++; mg_spot_add(g, *px, *py); }
    return made;
}
// a herd of 3 - 6 in the pile, the biome's animals (another's where it has none) -> the animals made
internal int mg_pile_herd(struct mg *g, int sx, int sy, int *px, int *py) {
    int x, y, made = 0, want = mg_int(g, 3, 6);
    for (int t = 0; made < want && t < 2 * want && mg_pile_tile(g, sx, sy, px, py, &x, &y); t++) {
        int b = g->clim[y * g->n + x];
        for (int o = 0; !g->nanimal[b] && o < MG_BIOMES; o++) if (g->nanimal[o]) b = o;
        g->used[y * g->n + x] = 1;
        if (!g->nanimal[b]) break;
        made += mg_object(g, g->animal[b][mg_int(g, 0, g->nanimal[b] - 1)], x, y, mg_rnd(g) * 6.2831853f, MG_ANIMAL);
    }
    return made;
}
internal void mg_starts_own(struct mg *g) {
    static const struct { int8_t kind, lo, hi, within; } own[4] = { { MG_FORAGE, 8, 11, 12 }, { MG_GOLD, 13, 16, 20 }, { MG_IRON, 14, 18, 20 }, { MG_STONE, 15, 20, 20 } };
    const int *n = g->opt.start_own;   // forage, gold, iron, stone, herds, forests
    int x, y, *queue = malloc((size_t)(g->n * g->n) * sizeof *queue);
    uint8_t *seen = calloc((size_t)(g->n * g->n), 1), *dry = calloc((size_t)(g->n * g->n), 1);
    for (int i = 0; i < g->np; i++) {
        int sx = g->sx[i], sy = g->sy[i];
        // only what it walks to counts and is laid (the player 2026-11-30, an archipelago's small island: "one player
        // has no trees and cant reach most mines on its island" - the forests behind a plateau's cliff counted as
        // near, its own mines laid up there)
        if (seen && queue) { memset(seen, 0, (size_t)(g->n * g->n)); mg_walk(g, sx, sy, seen, queue, 1, 0); g->reach = seen; }
        int px = -1, py = -1;   // (THE PILE's first tile)
        for (int k = 0; k < 4; k++)
            for (int j = mg_near(g, sx, sy, own[k].within, own[k].kind); j < n[k]; j++) {
                // the ring 5 from the forests, mines and herds so far; none free there (the map's forests round the
                // start - the forests by the rain's moderate left a start of a 116-tile map without forage, its AI
                // stalled at 11 people): wider and 2 from them, then wider still and anywhere free in it
                int laid = 0;
                for (int a = 0; a < 3 && !laid; a++)
                    laid = mg_ring(g, sx, sy, own[k].lo - (a ? 2 : 0), own[k].hi + 3 * a, a == 0 ? 5 : a == 1 ? 2 : 0, &x, &y) && mg_mine(g, own[k].kind, x, y);
                if (laid) g->topped[k]++;
                else if (mg_pile_mine(g, own[k].kind, sx, sy, &px, &py)) {   // THE PILE
                    g->piled[k]++;
                    if (g->map && g_log) log_locked("# mapgen: the start at %d,%d: its %s in a pile by its Capitol at %d,%d\n", sx, sy, k ? "mine" : "forage", px, py);
                }
                else g->short_own[k]++;
            }
        // the trees by the way over land first (the player 2026-12-04, "yes, do both": an archipelago's start, seed 3,
        // 0 wood all game - its grove laid on a ledge the walk reached round the coast through the shallows, a way the
        // game's citizens don't take; its AI's woodcutters' orders failed). But some shallows they do walk (seed 1: a
        // start on a dry patch, its trees beyond a shallow strip, 31 woodcutters at minute 20): with no room for the
        // grove on its dry land, the way through the shallows as before
        if (dry && queue) { memset(dry, 0, (size_t)(g->n * g->n)); mg_walk(g, sx, sy, dry, queue, 1, 1); g->reach = dry; }
        int trees = mg_near(g, sx, sy, 16, MG_TREE), grove = 0;
        for (int j = 0; j < n[5]; j++) {   // (the grove, then the others)
            if (trees >= (j == 0 ? 30 : j <= 2 ? 60 : 30 * j)) continue;
            if (mg_ring(g, sx, sy, 10, 15, 6, &x, &y) && (!j || mg_int(g, 0, 99) < 42000 / g->opt.forest_tiles[g->clim[y * g->n + x]])) {
                mg_forest(g, x, y, !j);
                g->topped[4]++;
                grove |= !j;
                trees = mg_near(g, sx, sy, 16, MG_TREE);
            }
            // the grove found no free place and there are hardly any trees: a wider ring, then nearer the mines (a start
            // without trees in reach cuts no wood and builds nothing: an ice desert's between a plateau and the coast, 0
            // wood all game)
            for (int wet = 0; !j && wet < 2 && (trees < 10 || !grove); wet++) {   // (or no grove yet: one there)
                if (wet) { g->reach = seen; trees = mg_near(g, sx, sy, 16, MG_TREE); }   // (no room on its dry land)
                for (int a = 1; a < 5 && (trees < 10 || !grove); a++) {
                    if (!mg_ring(g, sx, sy, a < 2 ? 10 : 8, 15 + 2 * a, a == 1 ? 3 : 0, &x, &y)) continue;
                    mg_forest(g, x, y, 1);
                    g->topped[4]++;
                    grove = 1;
                    trees = mg_near(g, sx, sy, 16 + 2 * a, MG_TREE);
                }
            }
            if (!j && !grove) {   // no grove where it wanted one: THE PILE's (its dry land first, then the way through the shallows)
                int got = mg_pile_grove(g, mg_int(g, 28, 50), sx, sy, &px, &py);
                if (!got && seen) { g->reach = seen; got = mg_pile_grove(g, mg_int(g, 28, 50), sx, sy, &px, &py); }
                if (got) { g->piled[4]++; trees = mg_near(g, sx, sy, 16, MG_TREE); } else g->short_own[4]++;
                if (got && g->map && g_log) log_locked("# mapgen: the start at %d,%d: its grove of %d trees in a pile by its Capitol at %d,%d\n", sx, sy, got, px, py);
            }
            if (!j && trees < 10 && g_log) log_locked("# mapgen: the start at %d,%d has %d trees near it\n", sx, sy, trees);
        }
        g->reach = seen;
        // the herds last, in the ring the mines and forage crowd: wider and closer to them as the mines' (10 of each
        // a start, 2026-12-05: none of 40 herds found a place in the one ring); then the nearest room 8 - 30 tiles out
        for (int j = 0; j < n[4]; j++) {
            if (mg_near(g, sx, sy, 18, MG_ANIMAL) >= 3 * (j + 1)) continue;
            int a = 0;
            for (; a < 4; a++)
                if (a < 3 ? mg_ring(g, sx, sy, 11 - 2 * (a > 0), 16 + 3 * a, a == 0 ? 6 : a == 1 ? 3 : 1, &x, &y) : mg_ring_near(g, sx, sy, 8, 30, 1, &x, &y)) { mg_herd(g, x, y); g->topped[5]++; break; }
            if (a < 4) continue;
            if (mg_pile_herd(g, sx, sy, &px, &py)) {   // THE PILE
                g->piled[5]++;
                if (g->map && g_log) log_locked("# mapgen: the start at %d,%d: its herd in a pile by its Capitol at %d,%d\n", sx, sy, px, py);
            }
            else {
                g->short_own[5]++;
                if (g->map && g_log) log_locked("# mapgen: the start at %d,%d: no room for its herd, not even by its Capitol\n", sx, sy);
            }
        }
    }
    g->reach = NULL;
    free(seen); free(dry); free(queue);
}
// THE MINES OF THE OLD AND NEW WORLD (old_new_world; the player 2026-11-29, of the New World's mines once 2.5 times
// the Old World's: "giving the new worl just what the settings say adn the old one noting except the starting
// patches ... make the new vs old world only about the mines"): the land's, the plateaus' and the ranges' feet's mines
// only on the New World - at the Resources' density on its land -, the Old World its starts' own; forage, herds and
// forests on both as on any layout. On the other layouts everywhere.
internal inline int mg_mines_here(const struct mg *g, int x, int y) { return !mg_wild(g) || mg_side(g, x, y) >= g->homes; }
// a free tile anywhere where mines are laid (mg_anywhere's 200 tries, each round)
internal int mg_anywhere_mines(struct mg *g, int away, int apart, int *ox, int *oy) {
    for (int t = 0; t < 20; t++)
        if (!mg_anywhere(g, away, apart, ox, oy)) return 0;
        else if (mg_mines_here(g, *ox, *oy)) return 1;
    return 0;
}
// THE MOONS' MINES: worth a fight in space - the same on both: 3 gold, 3 iron and 2 stone (by the mines option), no
// forage, no forests, no herds; first 5 tiles clear of the last, where there is no room 3
internal void mg_moon_mines(struct mg *g) {
    static const int8_t kinds[8] = { MG_GOLD, MG_IRON, MG_STONE, MG_GOLD, MG_IRON, MG_GOLD, MG_STONE, MG_IRON };
    for (int p = 2; p < g->bodies && mg_planets(g); p++) {
        float fx, fy;
        mg_from(g, g->body[p].al * g->half, g->body[p].at * g->half, &fx, &fy);
        int reach = (int)(g->body[p].ra * g->half * 0.7071f) - 3;
        for (int j = mg_amount(8, 2 * g->opt.mines), i = 0; i < j; i++)
            for (int a = 0, x, y, laid = 0; a < 6 && !laid; a++) {
                laid = mg_ring(g, (int)fx, (int)fy, 0, reach, a < 3 ? 5 : 3, &x, &y) && mg_mine(g, kinds[i & 7], x, y);
                g->moon_mines += laid;
            }
    }
    if (g->bodies > 2 && mg_planets(g) && g_log) log_locked("# mapgen: the moons - %d mines\n", g->moon_mines);
}
internal void mg_objects(struct mg *g) {
    int x, y;
    // the land's mines and forage (the player 2026-11-25: a quarter of the mines of before - a gold or an iron mine
    // per 2600 land tiles, a stone mine per 4000 - "would still be plenty"; a start's own stay): drawn by turns
    // (gold, iron, stone, forage, gold ...), so that a clump's mines of another kind are taken off that kind's draws
    // still to come (owed) - clumps leave the map no richer
    static const struct { int8_t kind; int16_t tiles; } wild[4] = { { MG_GOLD, 2600 }, { MG_IRON, 2600 }, { MG_STONE, 4000 }, { MG_FORAGE, 1100 } };
    int draws[4], owed[3] = { 0, 0, 0 }, most = 0, land_mines = g->land;
    if (mg_wild(g)) for (int i = land_mines = 0; i < g->n * g->n; i++) land_mines +=mg_kind(g, i % g->n, i / g->n) == MG_K_LAND && mg_mines_here(g, i % g->n, i / g->n);
    for (int k = 0; k < 4; k++) { draws[k] = wild[k].kind == MG_FORAGE ? mg_amount(g->land / wild[k].tiles, g->opt.forage) : mg_amount(land_mines / wild[k].tiles, g->opt.mines); most = draws[k] > most ? draws[k] : most; }
    for (int j = 0; j < most; j++)
        for (int k = 0; k < 4; k++) {
            int kind = wild[k].kind;
            if (j >= draws[k] || !(kind == MG_FORAGE ? mg_anywhere(g, 10, 9, &x, &y) : mg_anywhere_mines(g, 10, 9, &x, &y)) || !mg_rich(g, x, y, kind)) continue;
            if (kind != MG_FORAGE && owed[kind] > 0) { owed[kind]--; continue; }   // one that would have been laid
            if (mg_mine(g, kind, x, y) && kind != MG_FORAGE) mg_clump(g, kind, x, y, 18, 0, 0, 0, owed);
        }
    mg_moon_mines(g);
    for (int j = mg_amount(g->land / (int)(150 * g->opt.forest_f), g->opt.forests); j > 0; j--)
        if (mg_anywhere(g, 10, 6, &x, &y) && mg_int(g, 0, 999) < (int)(150000 * g->opt.forest_f) / g->opt.forest_tiles[g->clim[y * g->n + x]]) mg_forest(g, x, y, 0);
    for (int j = g->land / 600; j > 0; j--)
        if (mg_anywhere(g, 10, 8, &x, &y) && mg_rich(g, x, y, MG_RICH_HERD)) mg_herd(g, x, y);
    // THE NEW WORLD's forests (old_new_world): half again of them - worth the crossing beside its mines (above)
    if (mg_wild(g)) {
        int land_new = land_mines;
        for (int j = mg_amount(land_new / (int)(300 * g->opt.forest_f), g->opt.forests), t = 0; j > 0 && t < 2000; t++) {
            if (!mg_anywhere(g, 10, 6, &x, &y) || mg_side(g, x, y) < g->homes) continue;
            j--;
            if (mg_int(g, 0, 999) < (int)(150000 * g->opt.forest_f) / g->opt.forest_tiles[g->clim[y * g->n + x]]) { mg_forest(g, x, y, 0); g->new_forests++; }
        }
        if (g->map && g_log) log_locked("# mapgen: the New World's own - %d land tiles, %d forests beyond the land's\n", land_new, g->new_forests);
    }
    // an oasis' own: two stands of the biome's trees (the deserts' and the savanna's are palms) and a forage patch by
    // its pond; a swamp's: a tree of the biome's on a quarter of its low ground, the rest of that kept free of mines
    for (int k = 0; k < g->oases; k++) {
        for (int j = 0; j < 2; j++)
            if (mg_ring(g, g->oasis[k].x, g->oasis[k].y, g->oasis[k].r + 2, g->oasis[k].r + 5, 3, &x, &y)) mg_forest(g, x, y, 0);
        if (mg_ring(g, g->oasis[k].x, g->oasis[k].y, g->oasis[k].r + 2, g->oasis[k].r + 6, 3, &x, &y)) mg_mine(g, MG_FORAGE, x, y);
    }
    for (int k = 0; k < g->swamps; k++)
        for (y = g->swamp[k].y - g->swamp[k].r; y <= g->swamp[k].y + g->swamp[k].r; y++)
            for (x = g->swamp[k].x - g->swamp[k].r; x <= g->swamp[k].x + g->swamp[k].r; x++) {
                float lo, hi;
                int dx = x - g->swamp[k].x, dy = y - g->swamp[k].y, b;
                if (dx * dx + dy * dy > (g->swamp[k].r - 1) * (g->swamp[k].r - 1) || !mg_tile_span(g, x, y, &lo, &hi) || lo < 0.02f || hi > 1.0f || g->used[y * g->n + x]) continue;
                g->used[y * g->n + x] = 1;
                b = g->clim[y * g->n + x];
                if (g->ntree[b] && mg_int(g, 0, 3) == 0) {
                    mg_set_floor(g, x, y, g->tex_wood[b]);
                    mg_object(g, g->tree[b][mg_int(g, 0, g->ntree[b] - 1)], x, y, mg_rnd(g) * 6.2831853f, MG_TREE);
                }
            }
    // a plateau's own: a gold mine within half its radius of its middle - a reason to hold it -, a clump every other
    // time, on its top (2 tiles in from its cliffs); those are a plateau's extra, not taken off the land's
    int spare[3] = { 0, 0, 0 };
    for (int k = 0; k < g->plateaus && g->opt.mines > 0; k++)   // (one and one more per 2500 tiles on top, on the top - not on a rim or a ramp)
        for (int j = 0, t = 0; j < 1 + g->plateau[k].area / 2500 && t < 30; t++) {
            if (!mg_ring(g, g->plateau[k].x, g->plateau[k].y, 0, (int)(0.8f * (float)g->plateau[k].r), 5, &x, &y) || !mg_mines_here(g, x, y)) continue;
            if (g->plat[y * g->m + x] < g->plateau[k].base + 0.95f * g->plateau[k].high || g->pid[y * g->m + x] != MG_RANGES + 1 + k || !mg_mine(g, MG_GOLD, x, y)) continue;
            j++;
            mg_clump(g, MG_GOLD, x, y, 50, g->plateau[k].x, g->plateau[k].y, g->plateau[k].r - 2, spare);
        }
    // the mountains' own (the player 2026-11-24: "increased chance for mine in mountains"): a gold, iron or stone
    // mine by turns per 360 tiles of the ranges' feet (their lowest 1.4 steps), whatever the biome; a clump 3 times
    // in 10 (a vein where the rock comes up), its mines counted among those of the feet
    int foot = 0, turn = 0;
    for (int ty = 0; ty < g->n; ty++)
        for (int tx = 0; tx < g->n; tx++) foot += g->mt[ty * g->m + tx] > 0.3f && g->mt[ty * g->m + tx] < 1.4f && mg_mines_here(g, tx, ty);
    for (int j = mg_amount(foot / 360, g->opt.mines), t = 0; j > 0 && t < 40000; t++) {
        static const int8_t kinds[3] = { MG_GOLD, MG_IRON, MG_STONE };
        x = mg_int(g, 0, g->n - 1); y = mg_int(g, 0, g->n - 1);
        if (g->mt[y * g->m + x] < 0.3f || !mg_free(g, x, y) || !mg_spot_far(g, x, y, 7) || !mg_mines_here(g, x, y)) continue;
        int kind = kinds[turn++ % 3], more;
        if (!mg_mine(g, kind, x, y)) continue;
        more = mg_clump(g, kind, x, y, 30, 0, 0, 0, spare);
        g->mountain_mines += 1 + more;
        j -= 1 + more;
    }
    // fish: in water a step deep at least, 2 - 7 tiles off a shore, 5 tiles apart - 5 a player and one per 1500 tiles of the map
    int fish = mg_type("res_fish"), first = g->nspot;
    for (int j = g->lakeland ? 0 : 5 * g->np + g->n * g->n / 1500, t = 0; j > 0 && t < 20000; t++) {
        float lo, hi, f;
        x = mg_int(g, 0, g->n - 1); y = mg_int(g, 0, g->n - 1);
        if (!mg_tile_span(g, x, y, &lo, &hi) || hi > -1.0f || (f = mg_f(g, x, y)) > -2 || f < -7) continue;
        int clear = 1;
        for (int i = first; clear && i < g->nspot; i++) clear = (g->spot[i].x - x) * (g->spot[i].x - x) + (g->spot[i].y - y) * (g->spot[i].y - y) >= 25;
        if (!clear || !mg_object(g, fish, x, y, 0, MG_FISH)) continue;
        mg_spot_add(g, x, y);
        j--;
    }
    // a lake's: one, one more for 7 tiles' reach and one for every 5 beyond, on its deep water anywhere 4 tiles apart
    // (the player 2026-12-01: "the same 2 fish sitting side by side" - two at fixed places by its middle in every lake);
    // their places by the seed's hash: the map's other draws stay as they were
    for (int k = 0, h = 0; k < g->lakes; k++) {
        int r = g->lake[k].r, want = r >= 7 ? 2 + (r - 7) / 5 : 1, fx[8], fy[8], got = 0;
        float lo, hi;
        for (int t = 0; got < want && got < 8 && t < 60; t++, h++) {
            x = g->lake[k].x + (int)((2 * mg_hash01(g->seed + 7001, h) - 1) * (float)r);
            y = g->lake[k].y + (int)((2 * mg_hash01(g->seed + 7002, h) - 1) * (float)r);
            if (!mg_tile_span(g, x, y, &lo, &hi) || hi > -1.0f) continue;
            int clear = 1;
            for (int i = 0; clear && i < got; i++) clear = (fx[i] - x) * (fx[i] - x) + (fy[i] - y) * (fy[i] - y) >= 16;
            if (!clear || !mg_object(g, fish, x, y, 0, MG_FISH)) continue;
            fx[got] = x; fy[got] = y; got++;
        }
    }
}

// THE GROUND'S SCATTER: stones, plants and the water's own - the game's maps have them (a ground texture of
// db\dbterrain.dat carries a list of unit types and how many of 100 tiles get one: "Beach" 15 of seagrass and
// seaweed, "RM Ambients - Forest" 1 of ferns, bamboo, bushes ...; its map maker's fill 0x66EA64 lays them - the mod's
// maps, textured tile by tile, got none: bare land, the player's list 2026-11-25). The mod's own sets, by what a
// tile is - the first that fits; of 1000 such tiles `rate` get an object of the set, a land set's in patches (0.3 to
// 2.5 times the rate by a noise: meadows of flowers, not confetti). They are the world's objects as the game's
// are: no obstacle, built over.
enum { MG_SC_LILIES, MG_SC_REEDS, MG_SC_SEA, MG_SC_REEF, MG_SC_FLOES, MG_SC_BERGS, MG_SC_STRAND, MG_SC_SCREE, MG_SC_BIOME, MG_SCATTERS = MG_SC_BIOME + MG_BIOMES };
#define MG_ROCKS "amb_rock_3", "amb_rock_4", "amb_rock_5", "amb_rock_6", "amb_rock_7", "amb_rock_8", "amb_rock_9", "amb_rock_10"
#define MG_FLOWERS "amb_flowers01_roses", "amb_flowers02_daisies", "amb_flowers03_daffodils", "amb_flowers04_thistles", "amb_flowers05_violets", "amb_flowers06_violets_2"
internal const struct mg_scatter_set {
    const char *what;
    int16_t rate;
    const char *ident[16];
} k_mg_scatter[MG_SCATTERS] = {
    { "a river's or a lake's water that isn't frozen", 70, { "amb_lillypads1", "amb_lillypads2", "amb_lillypads3", "amb_lillypads4", "amb_lillypads5" } },
    { "its bank", 160, { "amb_cattails_1", "amb_cattails_2", "amb_cattails_1", "amb_tall_grass" } },
    { "the sea 2 - 5 steps deep within 8 tiles of the land", 60, { "amb_seagrass1", "amb_seagrass2", "amb_seagrass3", "amb_seastalks1", "amb_seastalks2", "amb_seastalks3", "amb_seaweed1", "amb_seaweed2", "amb_seaweed3", "amb_seaweed4", "amb_seaweed5" } },
    { "the same in the hot south", 90, { "amb_coral_1", "amb_coral_2", "amb_coral_fan", "amb_seagrass1", "amb_seastalks1", "amb_seaweed1", "amb_seaweed3", "amb_starfish2" } },
    { "the cold north's sea up to a step deep", 25, { "amb_icefloat1", "amb_icefloat2", "amb_icefloat3", "amb_icefloat4" } },
    { "the cold north's deeper sea", 5, { "amb_iceberg1", "amb_iceberg2", "amb_iceberg3", "amb_iceberg4", "amb_icefloat2", "amb_icefloat4" } },
    { "a wide beach's sand", 25, { "amb_clam_1", "amb_clam_2", "amb_starfish_01", "amb_starfish2", "amb_starfish3", "amb_giant_clam", "amb_clam_1", "amb_starfish3" } },
    { "a range's foot", 55, { MG_ROCKS, "amb_rock_granite", "amb_rock_large", "amb_rock_outcrop_1", "amb_rock_outcrop_2", "amb_rock_outcrop_3" } },
    { "ice desert", 8, { MG_ROCKS } },
    { "tundra", 14, { MG_ROCKS, "amb_log", "amb_tree_stump_1" } },
    { "taiga", 24, { "amb_log", "amb_tree_stump_1", "amb_tree_stump_2", "amb_tree_stump_3", "amb_tree_stump_4", "amb_rock_3", "amb_rock_5", "amb_rock_7" } },
    { "steppe", 26, { "amb_tall_grass", "amb_tumbleweed", "amb_crab_grass", "amb_rock_4", "amb_rock_6", "amb_rock_8", "amb_cowskull", "amb_bush", "amb_clump1", "amb_clump2" } },
    { "grassland", 45, { MG_FLOWERS, "amb_tall_grass", "amb_bush", "amb_clump1", "amb_clump2", "amb_crab_grass", "amb_rock_3", "amb_log" } },
    { "woodland", 60, { "amb_fern_1", "amb_fern_2", "amb_fern_patch", "amb_bush", "amb_log", "amb_tall_grass", "amb_tree_stump_1", "amb_tree_stump_3", "amb_flowers05_violets", "amb_flowers02_daisies", "amb_flowers04_thistles" } },
    { "desert", 20, { MG_ROCKS, "amb_rock_granite", "amb_rock_outcrop_3", "amb_cowskull", "amb_dinosaur_bones", "amb_aloe", "amb_tumbleweed", "amb_skeleton" } },
    { "savanna", 32, { "amb_tall_grass", "amb_aloe", "amb_bush", "amb_crab_grass", "amb_clump1", "amb_rock_5", "amb_rock_9", "amb_cowskull", "amb_tumbleweed" } },
    { "tropics", 70, { "amb_fern_1", "amb_fern_2", "amb_fern_patch", "amb_bamboo", "amb_bamboo", "amb_tall_grass", "amb_bush", "amb_flowers01_roses", "amb_flowers03_daffodils", "amb_log" } },
    { "alien ice", 8, { MG_ROCKS } },
    { "alien frost", 10, { MG_ROCKS } },
    { "alien glacier", 12, { MG_ROCKS } },
    { "alien craters", 14, { MG_ROCKS } },
    { "alien plain", 10, { MG_ROCKS } },
    { "alien highland", 14, { MG_ROCKS } },
    { "alien dunes", 8, { MG_ROCKS } },
    { "alien rock", 14, { MG_ROCKS } },
    { "alien lava", 16, { MG_ROCKS } },
    { "earth moon", 14, { MG_ROCKS } },
};
internal void mg_scatter(struct mg *g) {
    static const int8_t side[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int type[MG_SCATTERS][16], kinds[MG_SCATTERS], n = g->n;
    for (int k = 0; k < MG_SCATTERS; k++) {
        kinds[k] = 0;
        if (k >= MG_SC_BIOME + MG_EARTH_BIOMES && !mg_planets(g)) continue;
        for (int i = 0; i < 16 && k_mg_scatter[k].ident[i]; i++) {
            int t = mg_type(k_mg_scatter[k].ident[i]);
            if (t >= 0 && type_data(t)) type[k][kinds[k]++] = t; else g->types_missing++;
        }
    }
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float lo, hi, beach, width, bluff, rocky;
            if (!mg_tile_span(g, x, y, &lo, &hi) || mg_kind(g, x, y) == MG_K_CLIFF || mg_space_tile(g, x, y)) continue;
            int b = g->clim[y * n + x], water = g->marsh[y * n + x], set = -1, patchy = 0;
            if (lo < 0) {
                if (b >= MG_EARTH_BIOMES) set = -1;   // (nothing of the Earth's in the alien planet's water)
                else if (water == 1) set = lo > -1.0f && g->used[y * n + x] != 2 ? MG_SC_LILIES : -1;   // none on a ford
                // the sea's plants 2 - 5 steps down: up to a step deep (as first) they stood out of the water (the
                // player 2026-11-27, the editor's unit half a step: "most seaplants need a depth of atleast -4 editor
                // steps"); within 8 tiles of the land, as many as the shallows had (the floor is 3.5 steps by the land)
                else if (water == 2 && hi < 0) set = !mg_warm(b) ? (lo > -1.0f ? MG_SC_FLOES : MG_SC_BERGS) : hi <= -2.0f && lo >= -5.0f && mg_f(g, x, y) >= -8.0f ? (mg_band(b) == 2 ? MG_SC_REEF : MG_SC_SEA) : -1;
            } else if (g->used[y * n + x] == 1) {
                // a bank: land beside a river's or a lake's open water
                for (int k = 0; k < 4 && set < 0; k++)
                    if (mg_on(g, x + side[k][0], y + side[k][1]) && g->marsh[(y + side[k][1]) * n + x + side[k][0]] == 1) set = MG_SC_REEDS;
                if (set >= 0 && (b >= MG_EARTH_BIOMES || mg_start_dist(g, (float)x, (float)y) < 9)) set = -1;   // not in a start's yard
            } else if (!g->used[y * n + x] && lo >= 0.05f) {
                mg_coast(g, x, y, &beach, &width, &bluff, &rocky);
                if (b >= MG_EARTH_BIOMES) { set = MG_SC_BIOME + b; patchy = 1; }
                else if (beach > 0.5f && mg_f(g, x, y) < width && g->tex_shore[b] >= 0) set = MG_SC_STRAND;
                else if (g->mt[y * g->m + x] > 0.3f) set = g->mt[y * g->m + x] < 4.0f ? MG_SC_SCREE : -1;
                else { set = MG_SC_BIOME + b; patchy = 1; }
            }
            if (set < 0 || !kinds[set]) continue;
            float rate = (float)k_mg_scatter[set].rate;
            if (patchy) rate *= 0.3f + 2.2f * mg_step(0.48f, 0.66f, mg_fbm((float)x * 0.09f + 70, (float)y * 0.09f + 20, g->seed + 97));
            if (mg_rnd(g) * 1000.0f < rate) mg_object(g, type[set][mg_int(g, 0, kinds[set] - 1)], x, y, mg_rnd(g) * 6.2831853f, MG_AMBIENT);
        }
}

// a start unit as the game's random map makes one: the type's unit at a point of the map, built, paid for, a
// building's ground levelled first as the game's own create levels it in a game (building_level_ground: the game's
// skips a map not yet running - the town's Settlements stood in their slopes, 2026-12-06) - turned to heading (radians, atan2(-dx, dy) of the way it faces) as the editor's turn does (place_matrix: a unit made by
// create_at faces the same way whatever its angle, 2026-12-06's shot of 100 citizens)
internal ee_unit *mapgen_unit_facing(int type, ee_player *pl, float x, float y, ee_map *map, float heading) {
    ee_unit_type *t = ut_has(type) ? type_data(type) : NULL;
    int s = t && unit_type_get_size(t) > 0 ? unit_type_get_size(t) : 1;
    if (t && map) building_level_ground(map, t, (int)floorf(x) - (s - 1) / 2, (int)floorf(y) - (s - 1) / 2);
    ee_unit *u = t ? unit_type_create_at(t, pl, x, y, map, 0.0f) : NULL;
    ee_unit *ph = u ? unit_get_physics(u) : NULL;
    if (!ph) return u;
    unit_set_built(ph, 1, 0, 0);
    unit_set_paid_for(ph, 1);
    if (heading != 0.0f) {
        float m[16];
        memcpy(m, unit_matrix_at(ph), sizeof m);
        transform_orient(m, heading, 0, 0);
        unit_place_matrix(ph, m, 1);
        unit_set_yaw(ph, heading);
    }
    return u;
}
internal ee_unit *mapgen_unit(int type, ee_player *pl, float x, float y, ee_map *map) { return mapgen_unit_facing(type, pl, x, y, map, 0.0f); }

// THE START ([random_map] map_start; the player 2026-12-05: "start layout options, like only citezens spread randomly
// on the landmass their town would have started. or a ship with the citezens spanwing far away fron any land"): the
// start's place (mg_starts) and its own resources (mg_starts_own) as for a Capitol, then its citizens - map_start_citizens:
// the game's count for each (per_player), else that many for all (the player 2026-12-06: "add a citezens field to
// starting resources, the default is "per player" using the games count, but it also acapts custom values") -
//   CAPITOL - the Capitol, the citizens in a crowd round its front, turned away from it (mg_start_capitol; "town"
//     until 2026-12-06, the player: "rename tow to capitol. town i would use for actualy generating a starting town");
//   TOWN - the Capitol and a town round it (mg_start_town: a granary amid its farms, a production building of each
//     kind, a Temple, a Hospital and a University, a Settlement and towers by each of the start's mines), the citizens
//     at work there (THE WORK), the rest as CAPITOL's, off its buildings;
//   NOMADS - no town: each citizen anywhere on the start's own land (the player 2026-12-06: "they should spread fully
//     random over their landmass, i dont care about clumping or even distrubiution, or mixing with enemy citezens,
//     only that they stay on there starting landmass is important"; 10 - 25 tiles from it and 3 apart before):
//     mg_start_nomads. The view on the one nearest the start's place;
//   LANDFALL (off the coast until 2026-12-08) - no town: a transport of the player's epoch on its own water as far off the land as every
//     player's water allows, the same for all (mg_start_ships), the citizens put aboard at the game's first safe
//     point (unit_board, as the load goal does when one comes aboard: mapgen_safe_point; another transport on the
//     nearest water 2 tiles from the others when one is full: mg_ship_beside); the view on the ship.
//   PLANETFALL (the player 2026-12-06: "next add a planetfall start (spaceships)") - landfall from space: Space
//     Transports (mg_space_transport) out in space as far off every planet and moon as every player's space allows,
//     the same for all, the citizens aboard as at sea - the transports made at the first safe point (THE BOARDING: one
//     made with the map crashed, EE-AOC.exe+21a300). Only where there is space: Art of Conquest's Planets and New
//     Planet. The AI's sea start (ai/seastart.c) takes a space transport for a ship and space for a sea (ai/forces.c
//     SPACE AS A SEA): it sails out, lands and explores the planets as it does the islands.
// No fallback of one player's start to another (the player 2026-12-05: "silently falling back to a game that wast
// selected will come of weired, worse when its only for some players"): a layout without water at all can't have
// a start at sea - Landlocked -, one without space none from space - any but the planets, and every layout in the
// 2017 update (mg_start_avail: the options' screen refuses it, red; the 2017 update's lists planetfall not at all);
// asked for all the same (an ini, a host's choice) every player starts with a Capitol, the player told on the screen
// (notice). The AI lays its first town itself (ai/priority.c THE FIRST TOWN, ai/expand.c LANDFALL).
enum { MG_START_CAPITOL, MG_START_TOWN, MG_START_NOMADS, MG_START_LANDFALL, MG_START_PLANETFALL };
#define MG_CITIZENS_MAX 100  // (map_start_citizens' range; the game's own count at most so many too)
internal int mg_start_avail(int lay, int start) {
    if (start == MG_START_PLANETFALL) return (lay == MG_L_PLANETS || lay == MG_L_NEW_PLANET) && mg_space_here();
    return !(start == MG_START_LANDFALL && lay == MG_L_LAND);
}
// the nomads: each on a tile of the start's own ground drawn at random, every tile alike, a point in it and a heading
// at random too (the map's draws: every PC places them alike) - two on a tile or beside another player's are all right.
// That ground is mg_walk_open's from the start's place: the game's land area of it (the citizen in another one of
// 2026-12-06's crash: a forest, a mine or the map's edge cuts a pocket off, the game counts it apart), not all of the
// land the continent has. *vx, *vy the one nearest the start's place (the view)
internal int mg_start_nomads(struct mg *g, ee_player *pl, int sx, int sy, int want, float *vx, float *vy) {
    int n = g->n, made = 0, tiles = 0;
    uint8_t *seen = calloc((size_t)(n * n), 1);
    int *queue = malloc((size_t)(n * n) * sizeof *queue);
    if (!seen || !queue) { free(seen); free(queue); return 0; }
    mg_walk_open(g, sx, sy, seen, queue);
    for (int i = 0; i < n * n; i++)
        if (seen[i] == 1) queue[tiles++] = i;
    float near2 = -1;
    for (int k = 0; k < want && k < MG_CITIZENS_MAX && tiles; k++) {
        int i = queue[mg_int(g, 0, tiles - 1)];
        float x = (float)(i % n) + 0.15f + 0.7f * mg_rnd(g), y = (float)(i / n) + 0.15f + 0.7f * mg_rnd(g), heading = mg_rnd(g) * 6.2831853f;
        if (!mapgen_unit_facing(k & 1 ? UT(FEMALE_CITIZEN) : UT(CITIZEN), pl, x, y, g->map, heading)) continue;
        made++;
        float d2 = (x - (float)sx) * (x - (float)sx) + (y - (float)sy) * (y - (float)sy);
        if (near2 < 0 || d2 < near2) { near2 = d2; *vx = x; *vy = y; }
    }
    free(seen); free(queue);
    return made;
}
// the Capitol's citizens (the player 2026-12-06: "they should be placed in a half circle facing away from it, tightly packed
// and a bit chaotic", then of his pictures: "put them on the camera's side, the circle is also off center from the
// capitol"; the game's two columns east of the Capitol before): rows round the Capitol's front, each citizen turned
// away from it. The ring's middle the Capitol's: create_at stands it on the middle of tile sx, sy (read: 61,42 at
// 61.50,42.50 - the ring round sx, sy before was half a tile off it). The rows go round its footprint (its type's size,
// 2 tiles a side: the dome and its stones) at their distance from it - a square with round corners: a circle round it
// stood a tile off its sides (the player: "let them stand directly beside the capitol"), the first row a citizen's
// width off it (MG_CROWD_GAP). The front the camera's side as the game starts it (its turn 45 degrees: +x, -y on the map, the same on every PC - a camera the
// player turns later aside), unless the start's own ground (mg_walk_open: the game's land area, no tree, mine or forage)
// there within the crowd's reach is under 70% of the most open way's of 16 - then the open way nearest to it. The rows
// MG_CROWD_STEP apart, the citizens as far apart along them (a citizen's size 0.3), those in the front's half filled
// from its middle out, each turned straight out of the row -
// a slot's order its way along its row plus 1.2 tiles a row: a thick crescent at the front that grows into the half
// ring (100: 4 rows). Each moved up to 0.12 tiles off its slot and turned up to 0.4 off straight out (draws of its own,
// from the map's seed and the start's place: every PC alike, the map's draws untouched). A slot whose tile isn't that
// ground is left out; none left within the rows (a small island): the nearest land of that ground off the Capitol,
// then one taken already (two on a tile: the game moves them apart). With no memory to look none is made
#define MG_CROWD_STEP 0.45f
#define MG_CROWD_ROWS 14
#define MG_CROWD_SLOTS 800   // (14 rows: about 640)
#define MG_CROWD_CAMERA 14   // the camera's side of the 16 ways (315 degrees: +x, -y)
#define MG_CROWD_GAP 0.3f
// a point t along the square of half-side h widened by d (its corners rounded; t from 0 to 4 (2h + d pi/2)): *ox, *oy
// its place from the middle, *nx, *ny the way out there
internal void mg_round_square(float h, float d, float t, float *ox, float *oy, float *nx, float *ny) {
    float side = 2 * h + d * 1.5707964f, x, y, ux, uy;
    int k = (int)(t / side);
    t -= (float)k * side;
    if (t < 2 * h) { x = h + d; y = t - h; ux = 1; uy = 0; }
    else { float a = (t - 2 * h) / d; ux = sim_cosf(a); uy = sim_sinf(a); x = h + d * ux; y = h + d * uy; }
    for (k &= 3; k > 0; k--) {   // (the next side a quarter turn on)
        float x0 = x, u0 = ux;
        x = -y; y = x0;
        ux = -uy; uy = u0;
    }
    *ox = x; *oy = y; *nx = ux; *ny = uy;
}
internal int mg_start_capitol(struct mg *g, ee_player *pl, int sx, int sy, int want, const uint8_t *block) {
    int n = g->n, made = 0, placed = 0, ns = 0, px[MG_CITIZENS_MAX], py[MG_CITIZENS_MAX];
    uint8_t *seen = calloc((size_t)(n * n), 1);
    int *queue = seen ? malloc((size_t)(n * n) * sizeof *queue) : NULL;
    if (!seen || !queue) { free(seen); free(queue); return 0; }
    mg_walk_open(g, sx, sy, seen, queue);
    for (int i = 0; block && i < n * n; i++)
        if (block[i]) seen[i] = 0;   // (TOWN: none on its buildings)
    ee_unit_type *cap = ut_has(UT(B_CAPITOL)) ? type_data(UT(B_CAPITOL)) : NULL;
    int size = cap ? unit_type_get_size(cap) : 2;
    float cx = (float)sx + 0.5f, cy = (float)sy + 0.5f;   // (the Capitol's middle)
    float h = (float)(size < 1 ? 1 : size) * 0.5f, r0 = h + MG_CROWD_GAP, reach = r0;
    for (int row = 0, room = 0; row < MG_CROWD_ROWS && room < want; row++) {   // the rows the crowd fills (a row's half)
        float d = MG_CROWD_GAP + (float)row * MG_CROWD_STEP;
        reach = h * 1.4143f + d;
        room += (int)((4 * h + d * 3.1415927f) / MG_CROWD_STEP);
    }
    reach += 1.0f;
    int lo = (int)floorf(-reach) - 1, hi = (int)ceilf(reach) + 1, open[16], most = 0, way = MG_CROWD_CAMERA;
    for (int w = 0; w < 16; w++) {   // the start's own ground in each way's half
        float ux = sim_cosf((float)w * 0.39269908f), uy = sim_sinf((float)w * 0.39269908f);
        open[w] = 0;
        for (int dy = lo; dy <= hi; dy++)
            for (int dx = lo; dx <= hi; dx++) {
                int tx = sx + dx, ty = sy + dy;
                float ox = (float)dx, oy = (float)dy, d2 = ox * ox + oy * oy;   // (the tile's middle from the Capitol's)
                if (tx >= 0 && ty >= 0 && tx < n && ty < n && seen[ty * n + tx] == 1 && d2 >= r0 * r0 && d2 <= reach * reach && ox * ux + oy * uy > 0) open[w]++;
            }
        if (open[w] > most) most = open[w];
    }
    for (int t = 0; t <= 8 && open[way] * 10 < most * 7; t++) {   // the camera's side, else the open way nearest to it
        int a = (MG_CROWD_CAMERA + t) % 16, b = (MG_CROWD_CAMERA + 16 - t) % 16;
        if (open[a] * 10 >= most * 7) way = a;
        else if (open[b] * 10 >= most * 7) way = b;
    }
    float key[MG_CROWD_SLOTS], at_x[MG_CROWD_SLOTS], at_y[MG_CROWD_SLOTS], at_nx[MG_CROWD_SLOTS], at_ny[MG_CROWD_SLOTS];
    uint8_t at_first[MG_CROWD_SLOTS];
    float front = (float)way * 0.39269908f, fx = sim_cosf(front), fy = sim_sinf(front);
    for (int row = 0; row < MG_CROWD_ROWS; row++) {   // the slots: the front's half of each row
        float d = MG_CROWD_GAP + (float)row * MG_CROWD_STEP, len = 8 * h + d * 6.2831853f;
        int m = (int)(len / MG_CROWD_STEP);
        for (int j = 0; j < m && ns < MG_CROWD_SLOTS; j++) {
            float ox, oy, nx, ny;
            mg_round_square(h, d, ((float)j + 0.5f) * len / (float)m, &ox, &oy, &nx, &ny);
            float r = sqrtf(ox * ox + oy * oy), off = sim_atan2f(fx * oy - fy * ox, fx * ox + fy * oy);   // (its way from the front's)
            if (fabsf(off) > 1.5707964f) continue;
            key[ns] = fabsf(off) * r + (float)row * 1.2f + (float)ns * 1e-5f;   // (no two alike: the order the same on every PC)
            at_x[ns] = ox; at_y[ns] = oy; at_nx[ns] = nx; at_ny[ns] = ny; at_first[ns] = row == 0;
            ns++;
        }
    }
    uint32_t rs = g->seed ^ ((uint32_t)sx * 73856093u) ^ ((uint32_t)sy * 19349663u);
    if (!rs) rs = 1;
    for (int k = 0; k < want && k < MG_CITIZENS_MAX; k++) {
        int type = k & 1 ? UT(FEMALE_CITIZEN) : UT(CITIZEN);
        float x = 0, y = 0, heading = 0;
        int got = 0;
        while (!got) {   // the next slot on the start's own ground
            int s_best = -1;
            for (int i = 0; i < ns; i++)
                if (key[i] < 1e8f && (s_best < 0 || key[i] < key[s_best])) s_best = i;
            if (s_best < 0) break;
            key[s_best] = 1e9f;
            float jx = (mg_own_rnd(&rs) - 0.5f) * 0.24f, jy = (mg_own_rnd(&rs) - 0.5f) * 0.24f, turn = (mg_own_rnd(&rs) - 0.5f) * 0.8f;
            float nx = at_nx[s_best], ny = at_ny[s_best], inward = jx * nx + jy * ny;
            if (at_first[s_best] && inward < 0) { jx -= inward * nx; jy -= inward * ny; }   // (the first row's not towards the Capitol)
            x = cx + at_x[s_best] + jx;
            y = cy + at_y[s_best] + jy;
            int tx = (int)floorf(x), ty = (int)floorf(y);
            if (tx < 0 || ty < 0 || tx >= n || ty >= n || seen[ty * n + tx] != 1) continue;
            heading = sim_atan2f(-nx, ny) + turn;
            got = 1;
        }
        if (!got) {   // the rows full: the nearest land of that ground off the Capitol, then one taken already
            long closest = -1;
            int bx = 0, by = 0;
            for (int pass = 0; pass < 2 && closest < 0; pass++)
                for (int i = 0; i < n * n; i++) {
                    int tx = i % n, ty = i / n, dx = tx - sx, dy = ty - sy, ok;
                    long d2 = (long)dx * dx + (long)dy * dy;   // (the tile's middle from the Capitol's)
                    if ((float)d2 < r0 * r0 || (closest >= 0 && d2 >= closest) || seen[i] != 1) continue;
                    ok = 1;
                    for (int j = 0; j < placed && ok && !pass; j++) ok = px[j] != tx || py[j] != ty;
                    if (ok) { closest = d2; bx = tx; by = ty; }
                }
            if (closest < 0) continue;
            x = (float)bx + 0.5f; y = (float)by + 0.5f;
            heading = sim_atan2f(-(x - cx), y - cy);
            if (placed < MG_CITIZENS_MAX) { px[placed] = bx; py[placed] = by; placed++; }
        }
        made += mapgen_unit_facing(type, pl, x, y, g->map, heading) != NULL;
    }
    free(seen); free(queue);
    return made;
}
// THE TOWN (the player 2026-12-06: "town i would use for actualy generating a starting town (settlment and towers near
// start mine, a farm and one of each production building etc)", then of the first one: "i meant setlemnts and towers
// for every starting mine. farms are also missing. the citezens also should be placed at workspots and have workorders
// alredy, only whats over gets placed by the capitol" - farms from the Copper Age only, as the game has them: the
// player's choice): CAPITOL's Capitol, then round it what the game's start epoch has of - at every one of the start's
// mines a Settlement and two towers of its epoch's line flanking the mine (a mine within MG_TOWN_SHARE of one laid
// already shares them; the Settlement within 8 tiles of the mine, else 10), one of each land production building
// (Barracks, Archery Range, Stable, Siege Factory, Tank Factory, Cyber Factory: no Dock or Airport, whose places are
// the shore's and a runway's), a silo (THE SILO: a granary amid its farms) and a Temple, a Hospital and a University
// (the player 2026-12-06: "also place temples hospitals and universities") beside the Capitol, within MG_TOWN_R, else
// 4 tiles more - in that order: what a cramped town has no room for is what comes last (with 8 farms laid first a
// small map's town had no room for any production building; with the Hospital and University before the farms two
// of 20 towns had no farm). All built and paid for, as the Capitol is. Then its citizens at work (THE WORK), the rest
// round the Capitol's front as CAPITOL's, off the buildings' tiles.
// THE HOUSES and THE DOG (the player 2026-12-07: "also place the 5 houses for the capitol and add a dog"): after the
// production buildings the Houses whose morale the Capitol takes (morale_houses: 6 in a Standard game, 4 in
// Tournament - the player 2026-12-07: "its even 6 houses for a capitol") within MG_TOWN_HOUSE_R of the Capitol - each
// in its square a level of morale for the units there (ai/build.c THE MORALE'S HOUSES) -, and a Canine Scout on its
// front. There all 6 found room in every town of 30 (6 small maps, epochs 2 - 12, Standard), the others nearly as
// many as without them (101 production buildings of 103, 116 farms of 120, 18 silos of 19; with 5 Houses 102, 121,
// 19); 5 laid first cost 6 production buildings and 2 silos. The count from the setup the map is made with
// (opt.houses): the world's own variant is still Scenarios' then (read 2026-12-07). A building the start epoch no longer has (mg_town_has: past its tech's last epoch - the
// Archery Range, the Stable) is left out.
// THE SILO (the player 2026-12-06: "it also would make more sence to find a spot for a full silo and place that
// instead", of the loose block of farms before): a Granary (the Improved one when the data has no plain one: that
// one comes by research) in the middle of a 3 x 3 block of cells, a farm in each of the other 8 - as the game lays a
// granary's farms with it when a player places one (ghost_unit.create: max(its size, 3)^2 - 1 farms), as the AI's
// build.c lays them (2 tiles apart). The block within MG_TOWN_R + 8 of the Capitol where all 8 have room, the
// nearest first; none such: the one with room for the most, MG_TOWN_FARMS_MIN at least. Made at the game's first
// safe point (mapgen_safe_point, THE FIELDS). Laid after the production buildings still: first, it took their room
// (2 small test maps, 2026-12-06: 8 farms more, 3 production buildings and a University fewer, one more); 8 tiles
// further out than they look, as one block it found a place in 8 of 10 towns where 4 tiles found it in 7 - the
// others' room taken by a neighbour's town on maps of 116 tiles a side for 5 players (a looser slope found none more).
// The start's mines: every gold, iron and stone mine within MG_TOWN_OWN_R (its own are laid 13 - 20 out: mg_starts_own)
// its citizens reach, nearer it than any other start (a small map's starts 18 tiles apart shared one); none such: the
// nearest one within MG_TOWN_MINE_R - and never one another town's building stands within 3 tiles of.
// The buildings keep off the Capitol's front (the crowd's side, MG_CROWD_CAMERA) where they can, packed (THE PACKING:
// the production buildings, the Houses, the Temple, Hospital and University) or a tile apart (the farms a block), the Capitol and every mine and forage patch (a walk round each, miners' room), on the
// start's own land (mg_walk_open's, nothing of the world's on it, no cliff) and on ground level enough that the
// game's levelling cuts no wall into it (the player 2026-12-06, the first towns' Settlements and towers in their slopes:
// "flattening the ground or refusing if not possible"): every corner of the footprint within MG_TOWN_LEVEL of the
// others - the game's placement asks it of each tile, the town of the whole, towers and farms too (the game lets them
// stand on any slope, it levels neither). Made, a building's ground is levelled as the game's create levels it
// (mapgen_unit_facing, building_level_ground) and read back for the next ones (mg_heights_read). Whole numbers only
// in the places' order: every PC places them alike. A building with no room is left out (the log says so)
#define MG_TOWN_R 14        // the farms and the other buildings within so many tiles of the Capitol's middle
#define MG_TOWN_OWN_R 20    // the start's mines within so many tiles
#define MG_TOWN_MINE_R 24   // none of its own there: the nearest within so many
#define MG_TOWN_MINES 16
#define MG_TOWN_SHARE 5     // a mine so near a Settlement of the town's (its middle) shares it
#define MG_TOWN_FARMS_MIN 4   // a silo with room for fewer farms is none
#define MG_TOWN_LEVEL 0.7f    // (height steps: a footprint's corners within it - the game's placement's rule for a tile)
#define MG_TOWN_FARM_TOOK 0x80   // (took: a farm's tile - the town's number below it)
#define MG_TOWN_FRONT_R 12  // the Capitol's front costs a building as much as being so many tiles further out
#define MG_TOWN_FRONT (MG_TOWN_FRONT_R * MG_TOWN_FRONT_R)   // (squared)
#define MG_TOWN_HOUSE_R 9   // the Capitol's Houses' middles within so many tiles of its own: in its morale's square
#define MG_TOWN_DOG_R 8     // the dog within so many tiles of the Capitol, each way
// may pl have a building (or a unit) of type at the start: its tech's epochs (0 the Prehistoric) round the game's
// start epoch - from its first, to its last (an outdated one is none: the Archery Range ends with the Renaissance,
// the Stable with the Industrial Age - the player 2026-12-07: "the town start should not place depricated buildings
// (stall, archerie)"). Not the tech tree's own word: while the map is made it isn't set up yet - its epoch 0 in a game
// started in epoch 9, every tech "not available", may_build no (read 2026-12-06)
internal int mg_town_has(ee_player *pl, int type, int epoch) {
    ee_unit_type *td = ut_has(type) ? type_data(type) : NULL;
    ee_tech_tree *tt = td ? player_get_tech_tree(pl) : NULL;
    ee_tech *x = tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    return x && tech_get_epoch(x) <= epoch && tech_get_last_epoch(x) >= epoch;
}
// may a building of size s stand with its low corner at x, y (TOWN's rules); farm: 1 the other farms may touch it (a
// block of them, MG_TOWN_FARM_TOOK), 2 any building may (packed: game/packing.c's rules say where)
internal int mg_town_fits(const struct mg *g, const uint8_t *seen, const uint8_t *took, int x, int y, int s, int farm) {
    int n = g->n;
    float flo = 1e9f, fhi = -1e9f;   // (the footprint's lowest and highest corner)
    for (int ty = y - 1; ty <= y + s; ty++)
        for (int tx = x - 1; tx <= x + s; tx++) {
            int ring = tx < x || ty < y || tx >= x + s || ty >= y + s;
            if (tx < 0 || ty < 0 || tx >= n || ty >= n) return 0;
            if (took[ty * n + tx] && !(ring && (farm == 2 || (farm && (took[ty * n + tx] & MG_TOWN_FARM_TOOK))))) return 0;
            int o = g->obj[ty * n + tx] - 1;
            if (ring) {   // (the ring round it)
                if (o == MG_GOLD || o == MG_IRON || o == MG_STONE || o == MG_FORAGE) return 0;
                continue;
            }
            float lo, hi;
            if (seen[ty * n + tx] != 1 || o >= 0 || mg_kind(g, tx, ty) != MG_K_LAND || !mg_tile_span(g, tx, ty, &lo, &hi) || lo < 0.3f) return 0;
            flo = fminf(flo, lo); fhi = fmaxf(fhi, hi);
        }
    return fhi - flo <= MG_TOWN_LEVEL;
}
struct mg_pack;
internal int mg_town_keeps(const struct mg_pack *k, int x, int y, int s);
// the best low corner for a building of size s: its middle within hi tiles of the point near (doubled: a tile's middle
// 2x + 1), the nearest first, then the nearest to the point tie (doubled), the side of way (wx, wy) costing
// MG_TOWN_FRONT more; v (THE PACKING's view, NULL none): as the AI lays a building it doesn't pack (ai/packing.c
// tb_access_ok), its walkable ring one arc, its neighbours' way out and their ground kept (mg_town_keeps); 0: none
internal int mg_town_spot(const struct mg *g, const struct pack_view *v, const uint8_t *seen, const uint8_t *took, int s, int farm, int nx2, int ny2, int hi,
                          int tx2, int ty2, int wx, int wy, int *ox, int *oy) {
    long best = -1;
    for (int y = ny2 / 2 - hi - s; y <= ny2 / 2 + hi; y++)
        for (int x = nx2 / 2 - hi - s; x <= nx2 / 2 + hi; x++) {
            int dx = 2 * x + s - nx2, dy = 2 * y + s - ny2;
            long d2 = (long)dx * dx + (long)dy * dy, ex = 2 * x + s - tx2, ey = 2 * y + s - ty2;
            if (d2 > 4L * hi * hi) continue;
            long score = (d2 + ((long)dx * wx + (long)dy * wy > 0 ? 4L * MG_TOWN_FRONT : 0)) * 65536 + ex * ex + ey * ey;   // (the tie under a step of d2: 4)
            if ((best >= 0 && score >= best) || !mg_town_fits(g, seen, took, x, y, s, farm)) continue;
            if (v && (!mg_town_keeps(v->ctx, x, y, s) || !pack_ring_ok(v, x, y, s, 0, NULL) || !pack_neighbours_ok(v, x, y, s))) continue;
            best = score; *ox = x; *oy = y;
        }
    return best >= 0;
}
// THE SILO's best block (cells of cs tiles a side, its low corner *ox, *oy): the granary of size gs (0: none) in the
// middle cell, a farm of size fs in each other cell with room (*cells: bit c the cell c % 3, c / 3), the block's middle
// within hi tiles of the point near (doubled) - the most farms first, then as mg_town_spot (the nearest, the side of
// way (wx, wy) costing MG_TOWN_FRONT more); 0: none with room for MG_TOWN_FARMS_MIN
internal int mg_town_silo(const struct mg *g, const uint8_t *seen, const uint8_t *took, int gs, int fs, int cs, int nx2, int ny2, int hi,
                          int wx, int wy, int *ox, int *oy, int *cells) {
    long long best = -1;
    int b = 3 * cs;
    for (int y = ny2 / 2 - hi - b; y <= ny2 / 2 + hi; y++)
        for (int x = nx2 / 2 - hi - b; x <= nx2 / 2 + hi; x++) {
            int dx = 2 * x + b - nx2, dy = 2 * y + b - ny2, nf = 0, got = 0;
            long d2 = (long)dx * dx + (long)dy * dy;
            if (d2 > 4L * hi * hi) continue;
            long long score = d2 + ((long)dx * wx + (long)dy * wy > 0 ? 4L * MG_TOWN_FRONT : 0);
            if ((best >= 0 && score >= best) || (gs && !mg_town_fits(g, seen, took, x + cs, y + cs, gs, 1))) continue;   // (8 farms couldn't beat it)
            for (int c = 0; c < 9; c++)
                if (c != 4 && mg_town_fits(g, seen, took, x + c % 3 * cs, y + c / 3 * cs, fs, 1)) { nf++; got |= 1 << c; }
            score += (long long)(8 - nf) << 32;
            if (nf < MG_TOWN_FARMS_MIN || (best >= 0 && score >= best)) continue;
            best = score; *ox = x; *oy = y; *cells = got | (gs ? 1 << 4 : 0);
        }
    return best >= 0;
}
// THE PACKING (the player 2026-12-07: "maybe reuse the ai packing code for building placment?"): the production
// buildings, the Houses, the Temple, Hospital and University packed as the AI packs its production buildings
// (ai/packing.c tb_spot), by the same rules (game/packing.c) over the generator's grid: the free spot touching the most
// of the town's buildings to pack against (pack_kin), each tile it touches worth PK_TOUCH tiles nearer the Capitol, with
// an unbroken way round it, no lane a tile wide, no row longer than PK_BLOCK, its neighbours' way out and its own; the
// Houses in the Capitol's morale square. Not the AI's distances (6 tiles off a drop site, 4 off a mine, 2 off a tree:
// room for a town to grow its fields): the Capitol stands on the town's levellest ground, and 6 tiles round it, its
// Settlements and its granary left the rest too little - 178 buildings of 6 small maps' 30 towns found no room where
// 55 had (2026-12-07) - so MG_TOWN_CLEAR tiles off a drop site, a mine and forage, a way two tiles wide. The town's
// view of the ground: its own (mg_walk_open's), walkable where no building stands - a farm and the tile round a
// Capitol are.
#define MG_TOWN_CLEAR 2
#define MG_TOWN_BUILT 64
struct mg_built { int16_t x, y; uint8_t s, kin, drop; };   // a building of the town: low corner, size; one to pack against, a drop site
struct mg_pack { const struct mg *g; const uint8_t *seen, *took; int sc, c0, nb; struct mg_built b[MG_TOWN_BUILT]; };
internal int mg_pk_ring(const struct mg_pack *k, int t, int x, int y) {   // tile x, y, taken by town t, is the tile round its Capitol
    const struct mg *g = k->g;
    int st = t - 1, x0 = g->sx[st] + k->c0, y0 = g->sy[st] + k->c0, x1 = x0 + k->sc + 1, y1 = y0 + k->sc + 1;
    return x >= x0 && y >= y0 && x <= x1 && y <= y1 && (x == x0 || y == y0 || x == x1 || y == y1);
}
internal int mg_pk_walk(const struct pack_view *v, int x, int y) {
    const struct mg_pack *k = v->ctx;
    int n = k->g->n;
    if (x < 0 || y < 0 || x >= n || y >= n || !k->seen[y * n + x]) return 0;
    int t = k->took[y * n + x];
    return !t || (t & MG_TOWN_FARM_TOOK) || mg_pk_ring(k, t, x, y);
}
internal int mg_pk_built(const struct mg_pack *k, int x, int y) {   // a town's building stands on tile x, y (not a farm)
    int n = k->g->n, t = x >= 0 && y >= 0 && x < n && y < n ? k->took[y * n + x] : 0;
    return t && !(t & MG_TOWN_FARM_TOOK) && !mg_pk_ring(k, t, x, y);
}
// THE GROUND UNDER THE NEIGHBOURS (as the AI's, ai/defence.c ground_keeps): a building of 2 tiles a side or more is
// cut down to its footprint's lowest corner as it is made (building_level_ground, the game's rule); a corner it shares
// with a town's building stays as it is only within MG_TOWN_KEEP of that lowest - it stands beside it uphill, cut to
// its level (the player 2026-12-07: "the game allows flattening the ground to match the existing building height to
// an extend"); one downhill would sink the other's edge
#define MG_TOWN_KEEP 0.05f   // height steps
internal int mg_town_keeps(const struct mg_pack *k, int x, int y, int s) {
    const struct mg *g = k->g;
    if (s < 2) return 1;   // (it levels nothing)
    float lo = 1e9f;
    for (int cy = y; cy <= y + s; cy++)
        for (int cx = x; cx <= x + s; cx++) lo = fminf(lo, g->h[cy * g->m + cx]);
    for (int cy = y; cy <= y + s; cy++)
        for (int cx = x; cx <= x + s; cx++) {
            if ((cy != y && cy != y + s && cx != x && cx != x + s) || g->h[cy * g->m + cx] - lo <= MG_TOWN_KEEP) continue;   // (an inner corner is its own)
            for (int q = 0; q < 4; q++) {   // the tiles round the corner beyond the footprint
                int tx = cx - 1 + (q & 1), ty = cy - 1 + (q >> 1);
                if (!(tx >= x && ty >= y && tx < x + s && ty < y + s) && mg_pk_built(k, tx, ty)) return 0;
            }
        }
    return 1;
}
internal const struct mg_built *mg_pk_at(const struct mg_pack *k, int x, int y) {   // the town's building on tile x, y, NULL none
    for (int i = 0; i < k->nb; i++) {
        const struct mg_built *b = &k->b[i];
        if (x >= b->x && y >= b->y && x < b->x + b->s && y < b->y + b->s) return b;
    }
    return NULL;
}
internal int mg_pk_kin(const struct pack_view *v, int x, int y) {
    const struct mg_built *b = mg_pk_at(v->ctx, x, y);
    return b && b->kin;
}
internal const void *mg_pk_own(const struct pack_view *v, int x, int y, int k, ivec2 *lo, ivec2 *hi) {
    const struct mg_built *b = k ? NULL : mg_pk_at(v->ctx, x, y);
    if (b) { *lo = iv2(b->x, b->y); *hi = iv2(b->x + b->s - 1, b->y + b->s - 1); }
    return b;
}
internal unsigned mg_pk_land(const struct pack_view *v, int x, int y) {
    const struct mg_pack *k = v->ctx;
    int n = k->g->n;
    return x >= 0 && y >= 0 && x < n && y < n && k->seen[y * n + x];
}
internal void mg_pack_add(struct mg_pack *k, int type, int x, int y, int s) {
    if (k->nb < MG_TOWN_BUILT)
        k->b[k->nb++] = (struct mg_built){ (int16_t)x, (int16_t)y, (uint8_t)s, (uint8_t)pack_kin(type), (uint8_t)UT_IN(type, UT_TOWNS, UT_B_GRANARY, UT_B_GRANARY_IMPROVED) };
}
// nothing within MG_TOWN_CLEAR tiles of the footprint that wants the room: a drop site, a mine, forage
internal int mg_town_clear(const struct mg_pack *k, int x, int y, int s) {
    const struct mg *g = k->g;
    int r = MG_TOWN_CLEAR;
    for (int i = 0; i < k->nb; i++) {
        const struct mg_built *b = &k->b[i];
        if (b->drop && b->x < x + s + r && b->y < y + s + r && b->x + b->s > x - r && b->y + b->s > y - r) return 0;
    }
    for (int ty = y - r; ty < y + s + r; ty++)
        for (int tx = x - r; tx < x + s + r; tx++) {
            int o = tx >= 0 && ty >= 0 && tx < g->n && ty < g->n ? g->obj[ty * g->n + tx] - 1 : -1;
            if (o == MG_GOLD || o == MG_IRON || o == MG_STONE || o == MG_FORAGE) return 0;
        }
    return 1;
}
// THE PACKING's spot for a building of size s: its middle within hi tiles of the Capitol's (doubled: cx2, cy2), the
// least of its distance from it (tiles, the larger way) less PK_TOUCH a tile it touches, the side of way (wx, wy)
// costing MG_TOWN_FRONT_R more, ties the nearest; off what wants its room (mg_town_clear), its neighbours' ground
// kept (mg_town_keeps). 0: none
internal int mg_town_pack(const struct mg *g, const struct pack_view *v, const uint8_t *seen, const uint8_t *took, int s,
                          int cx2, int cy2, int hi, int wx, int wy, int *ox, int *oy) {
    long long best = 0;
    int found = 0;
    for (int y = cy2 / 2 - hi - s; y <= cy2 / 2 + hi; y++)
        for (int x = cx2 / 2 - hi - s; x <= cx2 / 2 + hi; x++) {
            int dx = 2 * x + s - cx2, dy = 2 * y + s - cy2, touch;
            long d2 = (long)dx * dx + (long)dy * dy;
            if (d2 > 4L * hi * hi || !mg_town_fits(g, seen, took, x, y, s, 2) || !mg_town_keeps(v->ctx, x, y, s) || !pack_ring_ok(v, x, y, s, 1, &touch)) continue;
            int r2 = abs(dx) > abs(dy) ? abs(dx) : abs(dy);   // (doubled)
            long long score = (long long)(r2 + ((long)dx * wx + (long)dy * wy > 0 ? 2 * MG_TOWN_FRONT_R : 0) - 2 * PK_TOUCH * touch) * 65536 + d2;
            if ((found && score >= best) || !mg_town_clear(v->ctx, x, y, s) || !pack_row_ok(v, x, y, s) || !pack_neighbours_ok(v, x, y, s)) continue;
            found = 1; best = score; *ox = x; *oy = y;
        }
    return found;
}
// the generator's heights of corners x .. x + s, y ... read back from the game's map (a building's levelled ground:
// building_level_ground) - the town's next places are tested on them
internal void mg_heights_read(struct mg *g, int x, int y, int s) {
    float step = g->map ? map_get_height_step(g->map) : 0;
    if (!(step > 0)) return;
    for (int cy = y; cy <= y + s; cy++)
        for (int cx = x; cx <= x + s; cx++) {
            float z = cx >= 0 && cy >= 0 && cx < g->m && cy < g->m && mg_corner(g, cx, cy) ? ground_corner(g->map, cx, cy) : NAN;
            if (z == z) g->h[cy * g->m + cx] = z / step;
        }
}
// a building of type made at low corner x, y and its tiles taken for town me (its start + 1), one of pk's -> 1 made. create_at
// stands a building on the middle of the tile it is asked onto, its footprint from (size - 1) / 2 tiles before that
// tile on (read with ringmap: a 2x2 asked at 44.0 stood at 44.5 on 44 and 45; the Capitol asked at the corner sx
// stands on sx and sx + 1)
internal int mg_town_lay(struct mg *g, ee_player *pl, uint8_t *took, struct mg_pack *pk, int me, int type, int x, int y, int s) {
    ee_unit *u = mapgen_unit(type, pl, (float)(x + (s - 1) / 2) + 0.5f, (float)(y + (s - 1) / 2) + 0.5f, g->map);
    if (!u) return 0;
    mg_heights_read(g, x, y, s);
    for (int ty = y; ty < y + s; ty++)
        for (int tx = x; tx < x + s; tx++) took[ty * g->n + tx] = (uint8_t)me;
    mg_pack_add(pk, type, x, y, s);
    return 1;
}
// THE FIELDS: a farm made with the map has no crops drawn - neither its ground nor its stalks (the player 2026-12-06's
// shot: "the farms you placed arent displaying"; a farm spawned in that game, as a scenario's Create makes one, had
// them) - and a granary made with it crashed the game as it began (0x52E706, reading a NULL's +0x464: set_built
// sends a granary's message by its id, none given while the map is made). So the silo is made at the game's first
// safe point (mapgen_safe_point) as that Create makes one - kept till then as pl's type at low corner x, y, its tiles
// taken for the town now (a granary's ground isn't levelled: EEUnitClass.level_ground stands it on its corners' mean)
#define MG_FIELDS_MAX (MG_PLAYERS * 8)
internal struct mg_field { ee_player *pl; int type, x, y, s; } g_mg_field[MG_FIELDS_MAX];
internal int g_mg_fields;
internal int mg_field_lay(struct mg *g, ee_player *pl, uint8_t *took, int me, int type, int x, int y, int s) {
    if (g_mg_fields >= MG_FIELDS_MAX || !ut_has(type)) return 0;
    g_mg_field[g_mg_fields++] = (struct mg_field){ pl, type, x, y, s };
    for (int ty = y; ty < y + s; ty++)
        for (int tx = x; tx < x + s; tx++) took[ty * g->n + tx] = (uint8_t)me;
    return 1;
}
internal int mg_type_size(int type) { ee_unit_type *td = ut_has(type) ? type_data(type) : NULL; return td && unit_type_get_size(td) > 0 ? unit_type_get_size(td) : 1; }
// x, y nearer start than any other start
internal int mg_town_nearest(const struct mg *g, int start, int x, int y) {
    long d2 = (long)(x - g->sx[start]) * (x - g->sx[start]) + (long)(y - g->sy[start]) * (y - g->sy[start]);
    for (int j = 0; j < g->np; j++)
        if (j != start && (long)(x - g->sx[j]) * (x - g->sx[j]) + (long)(y - g->sy[j]) * (y - g->sy[j]) <= d2) return 0;
    return 1;
}
// a tile beside x, y (or it) of the start's own ground: its citizens reach what stands there
internal int mg_town_reached(const struct mg *g, const uint8_t *seen, int x, int y) {
    for (int k = 0; k < 9; k++) {
        int tx = x + k % 3 - 1, ty = y + k / 3 - 1;
        if (tx >= 0 && ty >= 0 && tx < g->n && ty < g->n && seen[ty * g->n + tx] == 1) return 1;
    }
    return 0;
}
// THE WORK: the town's citizens at its places of work - beside them on its own ground, turned to them, and sent to
// gather there at the game's first safe point (mapgen_safe_point: the gather order a player's right-click gives; its
// objects have no ids while the map is made). By the shares k_mg_work (food, wood, gold, stone, iron: 4 3 2 1 1) - a
// citizen to the share furthest under its part that has room left: a farm takes a farmer, a forage bush, a mine
// MG_TOWN_MINERS (the player's six a mine), a tree at the forest's edge within MG_TOWN_WOOD_R a woodcutter. Food the
// farms first, then the bushes; the miners spread over the mines of their kind; the trees nearest the Capitol first.
// Those the places have no room for stand round the Capitol (mg_start_capitol).
enum { MG_W_FOOD, MG_W_WOOD, MG_W_GOLD, MG_W_STONE, MG_W_IRON, MG_W_N };
internal const int k_mg_work[MG_W_N] = { 4, 3, 2, 1, 1 };
#define MG_TOWN_MINERS 6
#define MG_TOWN_WOOD_R 20   // (a start's grove laid 10 - 15 out, others to 21: mg_starts_own)
#define MG_TOWN_TREES 48
#define MG_TOWN_SITES 96
#define MG_TOWN_FARM 255   // (a place's kind: a farm; else its MG_ kind)
struct mg_site { int16_t x, y; uint8_t s, kind, res, cap, n; };   // low corner x, y, size s; cap: the citizens it takes, n: sent
// a citizen at work, sent at the safe point: to the object on tile x, y - the farm of pl's there, else the world's
// resource with some left
internal struct mg_work { ee_unit *cit; ee_player *pl; int16_t x, y; uint8_t farm; } g_mg_work[MG_PLAYERS * MG_CITIZENS_MAX];
internal int g_mg_works;
internal void mg_site_add(struct mg_site *w, int *nw, int x, int y, int s, int kind, int res, int cap) {
    if (*nw < MG_TOWN_SITES) w[(*nw)++] = (struct mg_site){ (int16_t)x, (int16_t)y, (uint8_t)s, (uint8_t)kind, (uint8_t)res, (uint8_t)cap, 0 };
}
// the j-th tile round place w (j beyond them: round again) of the start's own ground and no building's, nearest the
// Capitol (its middle doubled: cx2, cy2) first -> 1, *ox *oy
internal int mg_work_tile(const struct mg *g, const uint8_t *seen, const uint8_t *took, const struct mg_site *w, int j, int cx2, int cy2, int *ox, int *oy) {
    int n = g->n, nt = 0, at_x[32], at_y[32];
    long key[32];
    for (int ty = w->y - 1; ty <= w->y + w->s; ty++)
        for (int tx = w->x - 1; tx <= w->x + w->s; tx++) {
            if ((tx >= w->x && ty >= w->y && tx < w->x + w->s && ty < w->y + w->s) || nt >= 32) continue;
            if (tx < 0 || ty < 0 || tx >= n || ty >= n || seen[ty * n + tx] != 1 || took[ty * n + tx]) continue;
            long dx = 2 * tx + 1 - cx2, dy = 2 * ty + 1 - cy2, d = dx * dx + dy * dy;
            int i = nt++;
            for (; i > 0 && key[i - 1] > d; i--) { key[i] = key[i - 1]; at_x[i] = at_x[i - 1]; at_y[i] = at_y[i - 1]; }
            key[i] = d; at_x[i] = tx; at_y[i] = ty;
        }
    if (!nt) return 0;
    *ox = at_x[j % nt]; *oy = at_y[j % nt];
    return 1;
}
// the heading of a unit facing the way (dx, dy) - its signs only (mg_start_capitol's atan2(-x, y), as numbers)
internal float mg_heading_to(int dx, int dy) {
    static const float h[3][3] = { { 2.3561945f, 3.1415927f, -2.3561945f }, { 1.5707964f, 0.0f, -1.5707964f }, { 0.7853982f, 0.0f, -0.7853982f } };   // [dy][dx], -1 0 1
    return h[(dy > 0) - (dy < 0) + 1][(dx > 0) - (dx < 0) + 1];
}
// the town of start `start` (g->sx, g->sy: its Capitol's middle, a tile corner) for the game's start epoch and its
// want citizens; took: the buildings' tiles, each town's its start + 1 (the Capitol's with a tile round it, the others'
// own) for the citizens to keep off -> the buildings and citizens made, *working the citizens it took (made or not)
internal int mg_start_town(struct mg *g, ee_player *pl, int start, int epoch, int want, uint8_t *took, int *working) {
    static const enum ut_name prod[] = { UT_B_BARRACKS, UT_B_ARCHERY_RANGE, UT_B_STABLE, UT_B_SIEGE_FACTORY, UT_B_TANK_FACTORY, UT_B_CYBER_FACTORY };
    static const enum ut_name civic[] = { UT_B_TEMPLE, UT_B_HOSPITAL, UT_B_UNIVERSITY };
    static const enum ut_name towers[] = { UT_TOWER_LINE };
    int n = g->n, made = 0, x, y, wx = 1, wy = -1, sx = g->sx[start], sy = g->sy[start], me = start + 1;   // (the front: MG_CROWD_CAMERA's way, +x -y)
    *working = 0;
    uint8_t *seen = calloc((size_t)(n * n), 1);
    int *queue = seen ? malloc((size_t)(n * n) * sizeof *queue) : NULL;
    if (!seen || !queue) { free(seen); free(queue); return 0; }
    mg_walk_open(g, sx, sy, seen, queue);
    int sc = mg_type_size(UT(B_CAPITOL)), c0 = -(sc - 1) / 2 - 1;   // (the Capitol's footprint - mg_town_lay - and a tile round it)
    int cx2 = 2 * (sx + c0 + 1) + sc, cy2 = 2 * (sy + c0 + 1) + sc;   // (its middle, doubled)
    for (int ty = sy + c0; ty <= sy + c0 + sc + 1; ty++)
        for (int tx = sx + c0; tx <= sx + c0 + sc + 1; tx++)
            if (tx >= 0 && ty >= 0 && tx < n && ty < n) took[ty * n + tx] = (uint8_t)me;
    struct mg_pack pk = { .g = g, .seen = seen, .took = took, .sc = sc, .c0 = c0 };   // THE PACKING's view of the town
    struct pack_view pv = { n, mg_pk_walk, mg_pk_kin, mg_pk_own, mg_pk_land, &pk };
    mg_pack_add(&pk, UT(B_CAPITOL), sx + c0 + 1, sy + c0 + 1, sc);
    struct mg_site site[MG_TOWN_SITES];
    int ns = 0;
    char what[2048];
    int at = snprintf(what, sizeof what, "# mapgen: P%d's town of epoch %d round its Capitol at %d,%d -", player_get_index(pl), epoch, sx, sy);
    #define MG_TOWN_SAY(...) do { if (at > 0 && at < (int)sizeof what) at += snprintf(what + at, sizeof what - (size_t)at, __VA_ARGS__); } while (0)
    int nm = 0, mxs[MG_TOWN_MINES], mys[MG_TOWN_MINES];   // THE MINES, the nearest first
    long mds[MG_TOWN_MINES];
    for (int pass = 0; pass < 2 && !nm; pass++) {
        int r = pass ? MG_TOWN_MINE_R : MG_TOWN_OWN_R;
        for (int ty = sy - r; ty <= sy + r; ty++)
            for (int tx = sx - r; tx <= sx + r; tx++) {
                long d2 = (long)(tx - sx) * (tx - sx) + (long)(ty - sy) * (ty - sy);
                int o = tx >= 0 && ty >= 0 && tx < n && ty < n ? g->obj[ty * n + tx] - 1 : -1, free_ = 1;
                if ((o != MG_GOLD && o != MG_IRON && o != MG_STONE) || d2 > (long)r * r || !mg_town_reached(g, seen, tx, ty)) continue;
                if (!pass && !mg_town_nearest(g, start, tx, ty)) continue;
                for (int k = 0; k < 49 && free_; k++) {   // (no other town's building within 3)
                    int qx = tx + k % 7 - 3, qy = ty + k / 7 - 3;
                    free_ = qx < 0 || qy < 0 || qx >= n || qy >= n || !took[qy * n + qx] || (took[qy * n + qx] & ~MG_TOWN_FARM_TOOK) == me;
                }
                if (!free_) continue;
                if (pass) { if (!nm || d2 < mds[0]) { nm = 1; mds[0] = d2; mxs[0] = tx; mys[0] = ty; } continue; }
                if (nm == MG_TOWN_MINES && mds[nm - 1] <= d2) continue;   // (the nearest so many)
                int i = nm < MG_TOWN_MINES ? nm++ : MG_TOWN_MINES - 1;
                for (; i > 0 && mds[i - 1] > d2; i--) { mds[i] = mds[i - 1]; mxs[i] = mxs[i - 1]; mys[i] = mys[i - 1]; }
                mds[i] = d2; mxs[i] = tx; mys[i] = ty;
            }
    }
    if (!nm) MG_TOWN_SAY(" | no mine within %d", MG_TOWN_MINE_R);
    int tw = -1, nb = 0, bx2[MG_TOWN_MINES], by2[MG_TOWN_MINES];   // the newest tower of the line the epoch has; the mines' anchors (doubled)
    for (int k = 0; k < (int)(sizeof towers / sizeof *towers); k++)
        if (mg_town_has(pl, g_ut[towers[k]], epoch)) tw = g_ut[towers[k]];
    for (int m = 0; m < nm; m++) {
        int mx = mxs[m], my = mys[m], m2x = 2 * mx + 1, m2y = 2 * my + 1, o = g->obj[my * n + mx] - 1, by = -1;
        const char *kind = o == MG_GOLD ? "gold" : o == MG_IRON ? "iron" : "stone";
        mg_site_add(site, &ns, mx, my, 1, o, o == MG_GOLD ? MG_W_GOLD : o == MG_IRON ? MG_W_IRON : MG_W_STONE, MG_TOWN_MINERS);
        for (int j = 0; j < nb && by < 0; j++)   // one by a Settlement of the town's (or a mine without one) shares it
            if ((long)(bx2[j] - m2x) * (bx2[j] - m2x) + (long)(by2[j] - m2y) * (by2[j] - m2y) <= 4L * MG_TOWN_SHARE * MG_TOWN_SHARE) by = j;
        if (by >= 0) { MG_TOWN_SAY(" | %s at %d,%d shares", kind, mx, my); continue; }
        int ux = 0, uy = 0;   // the way from the mine to its Settlement (the Capitol's when there is none)
        bx2[nb] = m2x; by2[nb] = m2y;
        MG_TOWN_SAY(" | %s at %d,%d:", kind, mx, my);
        if (mg_town_has(pl, UT(B_SETTLEMENT), epoch)) {   // the Settlement by it, on the Capitol's side
            int s = mg_type_size(UT(B_SETTLEMENT));
            if ((mg_town_spot(g, &pv, seen, took, s, 0, m2x, m2y, 8, cx2, cy2, 0, 0, &x, &y) || mg_town_spot(g, &pv, seen, took, s, 0, m2x, m2y, 10, cx2, cy2, 0, 0, &x, &y))
                && mg_town_lay(g, pl, took, &pk, me, UT(B_SETTLEMENT), x, y, s)) {
                made++; MG_TOWN_SAY(" settlement at %d,%d", x, y);
                ux = 2 * x + s - m2x; uy = 2 * y + s - m2y;
                bx2[nb] = 2 * x + s; by2[nb] = 2 * y + s;
            } else MG_TOWN_SAY(" settlement: NO ROOM");
        }
        nb++;
        if (!ux && !uy) { ux = cx2 - m2x; uy = cy2 - m2y; }
        for (int side = 0; side < 2 && tw >= 0; side++) {   // two towers, one each side across that way
            int s = mg_type_size(tw), px = side ? uy : -uy, py = side ? -ux : ux;
            if ((mg_town_spot(g, &pv, seen, took, s, 0, m2x, m2y, 6, m2x + 2 * px, m2y + 2 * py, 0, 0, &x, &y) || mg_town_spot(g, &pv, seen, took, s, 0, m2x, m2y, 8, m2x + 2 * px, m2y + 2 * py, 0, 0, &x, &y))
                && mg_town_lay(g, pl, took, &pk, me, tw, x, y, s)) { made++; MG_TOWN_SAY(" tower %d at %d,%d", tw, x, y); }
            else MG_TOWN_SAY(" tower %d: NO ROOM", tw);
        }
    }
    // the production buildings, the Houses, the farms, then the Temple, Hospital and University (the farms before
    // those: a cramped town's room went to them and left it no farm)
    for (int pass = 0; pass < 4; pass++) {
        if (pass == 1) {   // THE HOUSES round the Capitol, within its morale's reach
            int s = mg_type_size(UT(B_HOUSE)), nh = 0, nk = g->opt.houses;
            for (int k = 0; k < nk && mg_town_has(pl, UT(B_HOUSE), epoch); k++)
                if ((mg_town_pack(g, &pv, seen, took, s, cx2, cy2, MG_TOWN_HOUSE_R, wx, wy, &x, &y) || mg_town_spot(g, &pv, seen, took, s, 0, cx2, cy2, MG_TOWN_HOUSE_R, cx2, cy2, wx, wy, &x, &y))
                    && mg_town_lay(g, pl, took, &pk, me, UT(B_HOUSE), x, y, s)) { made++; nh++; }
            MG_TOWN_SAY(" %d houses of %d", nh, nk);
            continue;
        }
        if (pass == 2) {   // THE SILO by the Capitol
            if (!mg_town_has(pl, UT(B_FARM), epoch)) continue;
            int gt = mg_town_has(pl, UT(B_GRANARY), epoch) ? UT(B_GRANARY) : mg_town_has(pl, UT(B_GRANARY_IMPROVED), epoch) ? UT(B_GRANARY_IMPROVED) : -1;
            int fs = mg_type_size(UT(B_FARM)), gs = gt >= 0 ? mg_type_size(gt) : 0, cs = fs > gs ? fs : gs, cells = 0, nf = 0;
            if (!mg_town_silo(g, seen, took, gs, fs, cs, cx2, cy2, MG_TOWN_R + 8, wx, wy, &x, &y, &cells)) { MG_TOWN_SAY(" silo: NO ROOM"); continue; }
            if (gt >= 0 && mg_field_lay(g, pl, took, me, gt, x + cs, y + cs, gs)) {   // (no farm's: nothing walks through it)
                mg_pack_add(&pk, gt, x + cs, y + cs, gs);
                MG_TOWN_SAY(" granary %d at %d,%d", gt, x + cs, y + cs);
            }
            for (int c = 0; c < 9; c++) {
                int fx = x + c % 3 * cs, fy = y + c / 3 * cs;
                if (c == 4 || !(cells >> c & 1) || !mg_field_lay(g, pl, took, me | MG_TOWN_FARM_TOOK, UT(B_FARM), fx, fy, fs)) continue;
                mg_site_add(site, &ns, fx, fy, fs, MG_TOWN_FARM, MG_W_FOOD, 1);
                nf++;
            }
            MG_TOWN_SAY(" %d farms round it", nf);
            continue;
        }
        const enum ut_name *list = pass == 3 ? civic : prod;
        int nl = pass == 3 ? (int)(sizeof civic / sizeof *civic) : (int)(sizeof prod / sizeof *prod);
        for (int k = 0; k < nl; k++) {
            int t = g_ut[list[k]], s = mg_type_size(t);
            if (!mg_town_has(pl, t, epoch)) continue;
            int hi = MG_TOWN_R + (pass == 3 ? 8 : 4);   // (the last ones: 4 more again)
            if ((mg_town_pack(g, &pv, seen, took, s, cx2, cy2, MG_TOWN_R, wx, wy, &x, &y) || mg_town_pack(g, &pv, seen, took, s, cx2, cy2, MG_TOWN_R + 4, wx, wy, &x, &y)
                 || (pass == 3 && mg_town_pack(g, &pv, seen, took, s, cx2, cy2, hi, wx, wy, &x, &y))
                 || mg_town_spot(g, &pv, seen, took, s, 0, cx2, cy2, hi, cx2, cy2, wx, wy, &x, &y))   // (none packed: a tile apart)
                && mg_town_lay(g, pl, took, &pk, me, t, x, y, s)) { made++; MG_TOWN_SAY(" %d at %d,%d", t, x, y); }
            else MG_TOWN_SAY(" %d: NO ROOM", t);
        }
    }
    {   // how packed: the buildings to pack against touching another of them, and the buildings shut in (pack_leads_out)
        int nk = 0, touching = 0, shut = 0;
        for (int i = 0; i < pk.nb; i++) {
            const struct mg_built *b = &pk.b[i];
            shut += !pack_leads_out(&pv, b->x, b->y, b->x + b->s - 1, b->y + b->s - 1, 0, 0, 0);
            if (!b->kin) continue;
            int t = 0;
            for (int j = 0; j < pk.nb && !t; j++) {
                const struct mg_built *c = &pk.b[j];
                t = j != i && c->kin && c->x <= b->x + b->s && c->y <= b->y + b->s && c->x + c->s >= b->x && c->y + c->s >= b->y;
            }
            nk++; touching += t;
        }
        MG_TOWN_SAY(" | packed: %d of %d touching another, %d of %d buildings shut in", touching, nk, shut, pk.nb);
    }
    for (int ty = sy - 12; ty <= sy + 12; ty++)   // the forage bushes (its own laid within 12: mg_starts_own)
        for (int tx = sx - 12; tx <= sx + 12; tx++)
            if (tx >= 0 && ty >= 0 && tx < n && ty < n && g->obj[ty * n + tx] == MG_FORAGE + 1 && (tx - sx) * (tx - sx) + (ty - sy) * (ty - sy) <= 144
                && mg_town_reached(g, seen, tx, ty) && mg_town_nearest(g, start, tx, ty))
                mg_site_add(site, &ns, tx, ty, 1, MG_FORAGE, MG_W_FOOD, MG_TOWN_MINERS);
    {   // the trees at the forest's edge (a side its own ground, no building's), the nearest the Capitol first
        int nt = 0, tx_[MG_TOWN_TREES], ty_[MG_TOWN_TREES];
        long td[MG_TOWN_TREES];
        for (int ty = sy - MG_TOWN_WOOD_R - 1; ty <= sy + MG_TOWN_WOOD_R; ty++)
            for (int tx = sx - MG_TOWN_WOOD_R - 1; tx <= sx + MG_TOWN_WOOD_R; tx++) {
                if (tx < 1 || ty < 1 || tx >= n - 1 || ty >= n - 1 || g->obj[ty * n + tx] != MG_TREE + 1) continue;
                long dx = 2 * tx + 1 - cx2, dy = 2 * ty + 1 - cy2, d = dx * dx + dy * dy;
                int edge = 0;
                for (int k = 0; k < 4 && !edge; k++) {
                    int q = (ty + (k == 2) - (k == 3)) * n + tx + (k == 0) - (k == 1);
                    edge = seen[q] == 1 && !took[q];
                }
                if (!edge || d > 4L * MG_TOWN_WOOD_R * MG_TOWN_WOOD_R || !mg_town_nearest(g, start, tx, ty)) continue;
                if (nt == MG_TOWN_TREES && td[nt - 1] <= d) continue;
                int i = nt < MG_TOWN_TREES ? nt++ : MG_TOWN_TREES - 1;
                for (; i > 0 && td[i - 1] > d; i--) { td[i] = td[i - 1]; tx_[i] = tx_[i - 1]; ty_[i] = ty_[i - 1]; }
                td[i] = d; tx_[i] = tx; ty_[i] = ty;
            }
        for (int i = 0; i < nt; i++) mg_site_add(site, &ns, tx_[i], ty_[i], 1, MG_TREE, MG_W_WOOD, 1);
    }
    if (mg_town_has(pl, UT(DOMESTIC_WOLF), epoch)) {   // THE DOG on the Capitol's front, the tile nearest a point out there
        int bx = -1, by = -1, fx2 = cx2 + wx * (sc + 4), fy2 = cy2 + wy * (sc + 4);
        long bd = -1;
        for (int ty = sy - MG_TOWN_DOG_R; ty <= sy + MG_TOWN_DOG_R; ty++)
            for (int tx = sx - MG_TOWN_DOG_R; tx <= sx + MG_TOWN_DOG_R; tx++) {
                long dx = 2 * tx + 1 - fx2, dy = 2 * ty + 1 - fy2, d = dx * dx + dy * dy;
                if (tx < 0 || ty < 0 || tx >= n || ty >= n || (bd >= 0 && d >= bd) || seen[ty * n + tx] != 1 || took[ty * n + tx] || g->obj[ty * n + tx]
                    || mg_kind(g, tx, ty) != MG_K_LAND) continue;
                bd = d; bx = tx; by = ty;
            }
        if (bx >= 0 && mapgen_unit_facing(UT(DOMESTIC_WOLF), pl, (float)bx + 0.5f, (float)by + 0.5f, g->map, mg_heading_to(wx, wy))) {
            made++; took[by * n + bx] = (uint8_t)me;   // (no citizen on its tile)
            MG_TOWN_SAY(" | the dog at %d,%d", bx, by);
        } else MG_TOWN_SAY(" | the dog: NO ROOM");
    }
    int got[MG_W_N] = { 0 }, room[MG_W_N] = { 0 }, k = 0, sent = 0;   // THE WORK
    for (int i = 0; i < ns; i++) room[site[i].res] += site[i].cap;
    uint32_t rs = g->seed ^ ((uint32_t)sx * 2654435761u) ^ ((uint32_t)sy * 40503u) ^ 0x70776eu;
    if (!rs) rs = 1;
    while (k < want && k < MG_CITIZENS_MAX) {
        int r = -1, b = -1, tx, ty;
        for (int q = 0; q < MG_W_N; q++)   // the share furthest under its part with room left
            if (got[q] < room[q] && (r < 0 || (got[q] + 1) * k_mg_work[r] < (got[r] + 1) * k_mg_work[q])) r = q;
        if (r < 0) break;
        for (int i = 0; i < ns; i++)   // its place: food and wood the first with room, a mine the one with the fewest
            if (site[i].res == r && site[i].n < site[i].cap && (b < 0 || (r >= MG_W_GOLD && site[i].n < site[b].n))) b = i;
        struct mg_site *w = &site[b];
        if (!mg_work_tile(g, seen, took, w, w->n, cx2, cy2, &tx, &ty)) { room[r] -= w->cap - w->n; w->n = w->cap; continue; }   // (no room round it)
        w->n++; got[r]++;
        float fx = (float)tx + 0.5f + (mg_own_rnd(&rs) - 0.5f) * 0.4f, fy = (float)ty + 0.5f + (mg_own_rnd(&rs) - 0.5f) * 0.4f;
        ee_unit *c = mapgen_unit_facing(k & 1 ? UT(FEMALE_CITIZEN) : UT(CITIZEN), pl, fx, fy, g->map, mg_heading_to(2 * w->x + w->s - 2 * tx - 1, 2 * w->y + w->s - 2 * ty - 1));
        k++;
        if (!c) continue;
        made++;
        if (g_mg_works < (int)(sizeof g_mg_work / sizeof *g_mg_work)) {
            int farm = w->kind == MG_TOWN_FARM;
            g_mg_work[g_mg_works++] = (struct mg_work){ unit_get_physics(c), pl, (int16_t)(w->x + (farm ? (w->s - 1) / 2 : 0)), (int16_t)(w->y + (farm ? (w->s - 1) / 2 : 0)), (uint8_t)farm };
            sent++;
        }
    }
    *working = k;
    MG_TOWN_SAY(" | at work: food %d wood %d gold %d stone %d iron %d (%d to be sent), %d left for the Capitol", got[MG_W_FOOD], got[MG_W_WOOD], got[MG_W_GOLD],
                got[MG_W_STONE], got[MG_W_IRON], sent, (want < MG_CITIZENS_MAX ? want : MG_CITIZENS_MAX) - k);
    #undef MG_TOWN_SAY
    if (g_log) log_locked("%s\n", what);
    free(seen); free(queue);
    return made;
}
// the transport of the player's epoch: the game's six (raft, copper, bronze, imperial, atomic, Gargantua) by the epoch
// each comes with - the raft before the Stone Age too (its tech tree's epoch; none yet: the raft)
internal int mg_start_ship(ee_player *pl) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    int e = tt ? tech_tree_get_epoch(tt) : 0;
    const int epoch[6] = { 2, 3, 4, 8, 10, 13 }, type[6] = { UT(S02_STONE_TRANSPORT), UT(S03_COPPER_TRANSPORT), UT(S04_BRONZE_TRANSPORT),
                                                             UT(S08_IMPERIAL_TRANSPORT), UT(S10_ATOMIC_AGE_TRANSPORT), UT(S13_GARGANTUA_TRANSPORT) };
    int best = type[0];
    for (int k = 1; k < 6; k++)
        if (e >= epoch[k] && ut_has(type[k])) best = type[k];
    return best;
}
// a tile a start's ship may stand on: space - a space tile (the game's map's; a preview's by mg_kinds' rule), else
// water - deep water only, or any
internal int mg_ship_tile(const struct mg *g, int x, int y, int space, int deep) {
    if (space) {
        ee_tile *t = g->map ? mg_tile(g, x, y) : NULL;
        return g->map ? t && tile_is_space(t) : g->tex_space >= 0 && mg_on(g, x, y) && mg_kind(g, x, y) == MG_K_OFF && mg_space_tile(g, x, y);
    }
    int k = mg_kind(g, x, y);
    return k == MG_K_DEEP || (!deep && k == MG_K_SHALLOWS);
}
// NO POCKET: the waters (4 ways connected, as a ship passes) under a MG_SHIP_POCKET-th of the largest taken off the distances
// d - no start's ship there (a planets map, 2026-12-16: a player's ship in the space a planet cuts off at the map's
// edge, the one rock on it of one tile, no planet to be reached; a player with no other water of its own gets the
// nearest of any)
#define MG_SHIP_POCKET 8
internal void mg_no_pockets(int n, uint8_t *d) {
    int *body = calloc((size_t)(n * n), sizeof *body), *queue = malloc((size_t)(n * n) * sizeof *queue), *size = calloc((size_t)(n * n + 1), sizeof *size), nb = 0, most = 0;
    for (int s = 0; body && queue && size && s < n * n; s++) {
        if (!d[s] || body[s]) continue;
        int head = 0, tail = 0;
        body[s] = ++nb;
        queue[tail++] = s;
        while (head < tail) {
            int i = queue[head++], x = i % n, y = i / n;
            const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
            for (int k = 0; k < 4; k++) {
                if (nx[k] < 0 || ny[k] < 0 || nx[k] >= n || ny[k] >= n || !d[ny[k] * n + nx[k]] || body[ny[k] * n + nx[k]]) continue;
                body[ny[k] * n + nx[k]] = nb;
                queue[tail++] = ny[k] * n + nx[k];
            }
        }
        size[nb] = tail;
        if (tail > most) most = tail;
    }
    for (int i = 0; nb && i < n * n; i++) if (body[i] && size[body[i]] * MG_SHIP_POCKET < most) d[i] = 0;
    free(body); free(queue); free(size);
}
// the distance off the land over the water (space: over space, off a planet's or moon's land and water), 8 ways
// (mg_start_ships); 0 in a pocket too
internal uint8_t *mg_land_dist(const struct mg *g, int space) {   // [tile] tiles off the nearest land over the water (255: 255 or more), NULL no memory
    int n = g->n, *queue = malloc((size_t)(n * n) * sizeof *queue), head = 0, tail = 0;
    uint8_t *d = malloc((size_t)(n * n));
    if (!queue || !d) { free(queue); free(d); return NULL; }
    for (int i = 0; i < n * n; i++) {
        d[i] = mg_ship_tile(g, i % n, i / n, space, 0) ? 255 : 0;
        if (!d[i]) queue[tail++] = i;
    }
    while (head < tail) {
        int i = queue[head++], x = i % n, y = i / n;
        for (int k = 0; k < 9; k++) {
            int tx = x + k % 3 - 1, ty = y + k / 3 - 1;
            if (tx < 0 || ty < 0 || tx >= n || ty >= n || d[ty * n + tx] <= d[i] + 1 || d[i] >= 254) continue;
            d[ty * n + tx] = (uint8_t)(d[i] + 1);
            queue[tail++] = ty * n + tx;
        }
    }
    free(queue);
    mg_no_pockets(n, d);
    return d;
}
// THE SHIPS' PLACES, all players' at once (the player 2026-12-05: "off the coast should try to get as far away fom the
// coast as it can, while still giving all players the same distance"): each player's water is the water nearer its
// start than any other's (a lake on Lakeland may be in nobody's but one's: a player without water of its own looks
// over the whole map, 8 tiles from the ships placed before); d, the distance off the land every ship gets, the
// largest every player's water has (the least of their deepest); each ship on the tile of its water d off the land
// nearest its start. Deep water - the map having none, any water. space: the same in space (PLANETFALL: a player's
// space the space nearer its start than any other's). -> d (0: no water)
#define MG_SHIPS_APART 8
internal int mg_start_ships(const struct mg *g, const uint8_t *dl, const int *seat, int *wx, int *wy, int space) {
    int n = g->n, np = g->np, deepest[MG_PLAYERS], d = 0;
    for (int deep = 1; deep >= 0 && !d; deep--) {
        int any = 0;
        for (int p = 0; p < np; p++) deepest[p] = 0;
        for (int i = 0; i < n * n; i++) {   // each player's deepest water of its own, any's
            if (!dl[i] || (deep && !mg_ship_tile(g, i % n, i / n, space, 1))) continue;
            int x = i % n, y = i / n, own = 0;
            long od = -1;
            for (int p = 0; p < np; p++) {
                long q = (long)(x - g->sx[seat[p]]) * (x - g->sx[seat[p]]) + (long)(y - g->sy[seat[p]]) * (y - g->sy[seat[p]]);
                if (od < 0 || q < od) { od = q; own = p; }
            }
            if (dl[i] > deepest[own]) deepest[own] = dl[i];
            if (dl[i] > any) any = dl[i];
        }
        if (!any) continue;
        d = 255;
        for (int p = 0; p < np; p++) d = (deepest[p] ? deepest[p] : any) < d ? (deepest[p] ? deepest[p] : any) : d;
        for (int p = 0; p < np; p++) {
            int sx = g->sx[seat[p]], sy = g->sy[seat[p]];
            long best = -1;
            for (int i = 0; i < n * n; i++) {
                if (dl[i] != d || (deep && !mg_ship_tile(g, i % n, i / n, space, 1))) continue;
                int x = i % n, y = i / n, own = 0, ok = 1;
                long q0 = (long)(x - sx) * (x - sx) + (long)(y - sy) * (y - sy), od = -1;
                if (best >= 0 && q0 >= best) continue;
                if (deepest[p]) {   // its own water
                    for (int o = 0; o < np; o++) {
                        long q = (long)(x - g->sx[seat[o]]) * (x - g->sx[seat[o]]) + (long)(y - g->sy[seat[o]]) * (y - g->sy[seat[o]]);
                        if (od < 0 || q < od) { od = q; own = o; }
                    }
                    ok = own == p;
                } else
                    for (int o = 0; o < p && ok; o++) ok = (x - wx[o]) * (x - wx[o]) + (y - wy[o]) * (y - wy[o]) >= MG_SHIPS_APART * MG_SHIPS_APART;
                if (ok) { best = q0; wx[p] = x; wy[p] = y; }
            }
            if (best < 0) { d = 0; break; }   // (none - the spacing left no tile d off the land: any water next)
        }
    }
    return d;
}
// THE BOARDING once the game runs (mapgen_safe_point): taken aboard while the map is made, a citizen's way off the map
// (0x5EF8A8) went through the graphics, not made yet - the first test crashed in Low-Level Engine.dll (+0x4ABF). The
// ships and the citizens are made with the map (the citizens on the ship's tile), the pairs kept and boarded at the
// first safe point between simulation steps - every PC's the same, before the first step. Kept as their physics (the
// part that moves): their ids aren't given yet while the map is made (all -1: none was found by them), and in Art of
// Conquest the unit object the creation hands back isn't the one the game keeps - its physics pointer read 1 at the
// first step (a crash); the physics stays. The scenario editor's map (g_mg_editor: its clock never runs) once the
// editor has drawn a frame of it (walls.c g_ws_ed_seen, after the map was made): the scenario holds them aboard.
// PLANETFALL's transports are made there, before their citizens board: a Space Transport made with the map crashed in
// its own code (EE-AOC.exe+21a300, called from 0x61AA82, reading a table at the tile's x and y - the space regions,
// not made yet: 5 of 5 games, 2026-12-06) - as a scenario's Create makes one in a running game (unit_create: made with
// the map's call then, it was on no cell of the unit grid - nobody saw it, its AI resigned at minute 1 with its
// citizens aboard). Its citizens are made with the map, on its tile, as at sea: with none made yet every player had
// lost at minute 0 (the game's end check before the first safe point).
#define MG_BOARD_MAX (MG_PLAYERS * MG_CITIZENS_MAX)
// The list handed over once the map is made (g_mg_board_ready, interlocked) and boarded once the game's clock runs: Art
// of Conquest's simulation thread passes its safe point while the main thread still makes the map - it read a
// half-written list there (a NULL ship) and crashed
internal struct mg_board {
    ee_unit *ship, *cargo;
    ee_player *pl;            // PLANETFALL's: the transport made at the safe point - pl's, on tile x, y; ship_type a new one (0: the last one made)
    int ship_type, x, y;
} g_mg_board[MG_BOARD_MAX];
internal int g_mg_boards, g_mg_editor, g_mg_board_editor;
internal volatile long g_mg_board_ready;
internal DWORD g_mg_board_made;   // GetTickCount when the list was handed over
// another ship of a start's beside its first (x, y): the nearest water (space: space) 2 tiles from its others (ox,
// oy: ships of them), within 12 -> 1, *wx *wy
internal int mg_ship_beside(const struct mg *g, int x, int y, const int *ox, const int *oy, int ships, int *wx, int *wy, int space) {
    int best = -1;
    for (int dy = -12; dy <= 12; dy++)
        for (int dx = -12; dx <= 12; dx++) {
            int tx = x + dx, ty = y + dy, d2 = dx * dx + dy * dy, ok = 1;
            if (tx < 0 || ty < 0 || tx >= g->n || ty >= g->n || (best >= 0 && d2 >= best)) continue;
            if (!mg_ship_tile(g, tx, ty, space, 0)) continue;
            for (int j = 0; j < ships && ok; j++) ok = (tx - ox[j]) * (tx - ox[j]) + (ty - oy[j]) * (ty - oy[j]) >= 4;
            if (ok) { best = d2; *wx = tx; *wy = ty; }
        }
    return best >= 0;
}
// PLANETFALL's transport: the data's space transport (class 33) of the highest tech - Art of Conquest's Space
// Transport, a data mod's own too; 0 none
internal int mg_space_transport(void) {
    int best = 0, bt = -1;
    for (int t = 0; t < G_TYPES_N; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || !is_transport(t) || unit_type_get_class_id(td) != CLS_SPACE_TRANSPORT || (int)unit_type_get_tech(td) <= bt) continue;
        bt = (int)unit_type_get_tech(td); best = t;
    }
    return best;
}
// a start's citizens aboard at x, y: transports of the player's epoch on the water, space: space transports in space
// (space: the transports made at the first safe point - counted)
internal int mg_start_aboard(struct mg *g, ee_player *pl, int x, int y, int want, int space) {
    int ship = space ? mg_space_transport() : mg_start_ship(pl), made = 0, room = 0, ships = 0, fresh = 0, sx[MG_CITIZENS_MAX], sy[MG_CITIZENS_MAX];
    ee_unit *t = NULL;
    if (!ship) return 0;
    for (int k = 0; k < want && k < MG_CITIZENS_MAX; k++) {
        int c_type = k & 1 ? UT(FEMALE_CITIZEN) : UT(CITIZEN), size = ut_has(c_type) && unit_type_get_transport_size(type_data(c_type)) > 0 ? unit_type_get_transport_size(type_data(c_type)) : 1;
        if (!ships || room < size) {   // a ship (another beside the others when it is full: its type's room)
            int wx = x, wy = y;
            if (ships && !mg_ship_beside(g, x, y, sx, sy, ships, &wx, &wy, space)) break;
            if (!space && !(t = mapgen_unit(ship, pl, (float)wx + 0.5f, (float)wy + 0.5f, g->map))) break;
            sx[ships] = wx; sy[ships] = wy;
            ships++; made++; fresh = 1;
            room = unit_type_get_transport_capacity(type_data(ship));   // (its garrison capacity is a building's: 0, a ship a citizen)
        }
        float cx = (float)sx[ships - 1] + 0.5f, cy = (float)sy[ships - 1] + 0.5f;
        if (g_mg_boards >= MG_BOARD_MAX) break;
        struct mg_board *b = &g_mg_board[g_mg_boards];
        ee_unit *c = mapgen_unit(c_type, pl, cx, cy, g->map);
        if (!c) continue;
        memset(b, 0, sizeof *b);
        b->cargo = unit_get_physics(c);
        if (space) { b->pl = pl; b->ship_type = fresh ? ship : 0; b->x = sx[ships - 1]; b->y = sy[ships - 1]; }
        else b->ship = unit_get_physics(t);
        g_mg_boards++; made++; fresh = 0;
        room -= size;
    }
    return made;
}
// THE FIRST CAPITOL of a start with no town (the player 2026-12-16: "when no town or capitol exists its possibel to build
// a capitol directly once, in our maps that dosnt happen, wich causes sub 5 citezen game to be nearly imposible"): the
// game counts a player's Town Centers and Capitols, laid or standing (citizen_buildings), and while there are none its
// citizens build a Capitol - for a Settlement's 100 wood - and no Settlement. Both, and the Town Center, are one button
// of the panel (dbbuttons: one record, so one slot), which shows those queueable: the game closes the one as it opens
// the other, but only where the last town is lost (EEPlayer::vf49 0x55C397) and after a load (vf8
// 0x55A091) - never on a map begun without a town, all its own random maps laying a Capitol. There both stayed open, the
// Settlement's button over the Capitol's, and a Settlement needs 5 citizens for its Town Center. So the load's rule is
// applied to the starts with no town here, at every safe point until the first one is laid (the game's own code goes on
// from there): Art of Conquest's Expansionism, a power chosen as the game begins, opens the Town Center in the
// Settlement's place - closed there as the Settlement is (its vf49 and vf8 do; the 2017 update leaves the Town Center's
// at 1 throughout). Only the panel reads it (can_build doesn't), so nothing here is the simulation's
internal player_set g_mg_townless;   // the players (a bit each, by index) begun with no town, none laid yet
internal void mg_first_capitol(void) {
    if (!ut_has(UT(B_CAPITOL)) || !ut_has(UT(B_SETTLEMENT)) || !ut_has(UT(B_TOWN_CENTER))) { g_mg_townless = 0; return; }
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        if (!(g_mg_townless >> i & 1)) continue;
        ee_player *pl = game_player(i);
        ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
        ee_tech *cap = tt ? tech_tree_lookup(tt, unit_type_get_tech(type_data(UT(B_CAPITOL)))) : NULL;
        ee_tech *set = tt ? tech_tree_lookup(tt, unit_type_get_tech(type_data(UT(B_SETTLEMENT)))) : NULL;
        ee_tech *town = tt ? tech_tree_lookup(tt, unit_type_get_tech(type_data(UT(B_TOWN_CENTER)))) : NULL;
        if (!cap || !set || !town || player_get_citizen_buildings(pl) > 0) { g_mg_townless &= ~(1u << i); continue; }
        int aoc = build_is("aoc");
        if (tech_get_queueable(cap) && !tech_get_queueable(set) && !(aoc && tech_get_queueable(town))) continue;
        tech_set_queueable(cap, 1); tech_set_queueable(set, 0);
        if (aoc) tech_set_queueable(town, 0);
        if (g_log) log_locked("# mapgen: P%d has no town: its first building of one is a Capitol (no Settlement until it is laid)\n", i);
    }
}
// the safe point between the loop's passes (test/control.c hook_sim_receive, a game's or the editor's): the start's
// citizens aboard, the towns' silos made (THE FIELDS) and their citizens sent to work (THE WORK) - in a game once it
// runs (running: the simulation's, control.c sim_started) and its clock does, in the editor once it has drawn the map
internal void mapgen_safe_point(int running) {
    if (running && g_mg_townless) mg_first_capitol();
    if (!g_mg_board_ready) return;
    if (g_mg_board_editor ? !g_ws_ed_seen || (LONG)((DWORD)g_ws_ed_seen - g_mg_board_made) <= 0 : !running || game_time() <= 0) return;
    os_atomic_xchg(&g_mg_board_ready, 0);
    int taken = 0, n = g_mg_boards, fall_ships = 0, fall_want = 0, nw = g_mg_works, sent = 0, sent_ai = 0;
    ee_unit *last = NULL;   // PLANETFALL's transport made last
    for (int i = 0; i < n; i++) {
        struct mg_board *b = &g_mg_board[i];
        if (b->pl && b->ship_type) {   // PLANETFALL: a new transport
            ee_unit *t = unit_create(type_data(b->ship_type), b->x, b->y, player_get_index(b->pl));
            last = t ? unit_get_physics(t) : NULL;
            fall_want++; fall_ships += last != NULL;
        }
        if (b->pl) b->ship = last;
        if (!b->ship || !b->cargo) continue;
        ee_unit *s = b->ship, *c = b->cargo;
        int r = unit_alive(s) && unit_alive(c) ? unit_board(s, c, 1) : -1;
        taken += r == 0;
        if (r != 0 && g_log) log_locked("# mapgen: a start's citizen not taken aboard (%d): left where it stands\n", r);
    }
    g_mg_boards = 0;
    if (fall_want && g_log) log_locked("# mapgen: planetfall - %d of %d space transports made\n", fall_ships, fall_want);
    if (n && g_log) log_locked("# mapgen: the starts' citizens taken aboard: %d of %d\n", taken, n);
    int nfl = g_mg_fields, fields = 0, field_off = 0;   // THE FIELDS, before their farmers are sent
    for (int i = 0; i < nfl; i++) {
        struct mg_field *f = &g_mg_field[i];
        ee_unit *u = unit_create(type_data(f->type), f->x + (f->s - 1) / 2, f->y + (f->s - 1) / 2, player_get_index(f->pl));
        if (!u) continue;
        fields++;
        vec3 p = unit_spot(u);   // (its footprint as laid: its middle that of tiles x .. x + s)
        field_off += fabsf(p.x - ((float)f->x + 0.5f * (float)f->s)) > 0.01f || fabsf(p.y - ((float)f->y + 0.5f * (float)f->s)) > 0.01f;
    }
    g_mg_fields = 0;
    if (nfl && g_log) log_locked("# mapgen: the towns' granaries and farms made: %d of %d, %d off their place\n", fields, nfl, field_off);
    // THE WORK: each town's citizen sent to its place - the gather order a player's right-click gives (editor_orders.c
    // eo_send: its message carried out for its player at once, every PC's alike here), the place found again among its
    // tile's objects (a mine, a tree, a bush is in no cell of the unit grid: none was found there)
    for (int i = 0; i < nw; i++) {
        struct mg_work *w = &g_mg_work[i];
        ee_unit *c = w->cit, *t = NULL;
        ee_tile *tile = c && unit_alive(c) ? map_tile_at(w->x, w->y) : NULL;
        for (void *node = tile ? tile_get_objects(tile) : NULL; node && !t; node = tilenode_get_next(node)) {
            ee_unit *o = tilenode_get_object(node);
            ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
            if (!td || unit_moves(o) || !unit_alive(o)) continue;
            if (w->farm ? unit_get_owner(o) == w->pl && unit_type_get_id(td) == UT(B_FARM) : unit_type_get_class_id(td) == CLS_RESOURCE && unit_get_amount(o) > 0) t = o;
        }
        if (!t) continue;
        // a computer player's through its resource manager, as its work's own (ai/work.c): the game's lists then know
        // the citizen at work - by the order alone they kept it in the idle list, its AI moved most of them anew
        void *cm = player_is_human(w->pl) ? NULL : player_get_civ_mgr(w->pl);
        ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
        if (rm) resource_mgr_assign(rm, c, t);
        else { uint32_t id = (uint32_t)unit_get_serial(c); eo_send(w->pl, &id, 1, 1, t, v2(0, 0), 0.0f, 0, 0); }
        sent++; sent_ai += rm != NULL;
    }
    g_mg_works = 0;
    if (nw && g_log) log_locked("# mapgen: the towns' citizens sent to work: %d of %d (%d by a computer player's resource manager)\n", sent, nw, sent_ai);
}

// THE GENERATOR for a map of n tiles a side and np players: its state and arrays (map: the game's new map, NULL a
// preview); NULL: no memory
internal void mg_delete(struct mg *g) {
    if (!g) return;
    free(g->f); free(g->fc); free(g->f0); free(g->fd); free(g->h); free(g->mt); free(g->mb); free(g->range); free(g->pid); free(g->foot); free(g->plat); free(g->hl); free(g->bare); free(g->fjord); free(g->used); free(g->clim);
    free(g->marsh); free(g->kind); free(g->tex); free(g->obj); free(g->rock); free(g->z); free(g);
}
internal struct mg *mg_new(ee_map *map, int n, int np, uint32_t seed, const ee_setup *setup, const int *want) {
    struct mg *g = n > 0 && np > 0 ? calloc(1, sizeof *g) : NULL;
    if (!g) return NULL;
    g->map = map; g->n = n; g->m = n + 1; g->half = (float)n * 0.5f;
    g->seed = seed; g->rng = seed * 2654435761u | 1;
    g->np = np > MG_PLAYERS ? MG_PLAYERS : np;
    mg_options(g, setup, want);
    size_t c = (size_t)(g->m * g->m), t = (size_t)(n * n);
    g->f = calloc(c, sizeof *g->f); g->fc = calloc(c, sizeof *g->fc); g->f0 = calloc(c, sizeof *g->f0); g->fd = calloc(c, sizeof *g->fd); g->h = calloc(c, sizeof *g->h); g->mt = calloc(c, sizeof *g->mt); g->mb = calloc(c, sizeof *g->mb); g->range = calloc(c, 1); g->pid = calloc(c, 1);
    g->foot = calloc(c, sizeof *g->foot); g->plat = calloc(c, sizeof *g->plat); g->hl = calloc(c, sizeof *g->hl); g->bare = calloc(c, sizeof *g->bare); g->fjord = calloc(c, sizeof *g->fjord);
    g->used = calloc(t, 1); g->clim = calloc(t, 1); g->marsh = calloc(t, 1); g->tex = calloc(t, sizeof *g->tex);
    g->kind = map ? NULL : calloc(t, 1); g->obj = calloc(t, 1); g->rock = map ? NULL : calloc(t, 1); g->z = map ? calloc(c, sizeof *g->z) : NULL;
    if (!g->f || !g->fc || !g->f0 || !g->fd || !g->h ||!g->mt || !g->mb || !g->range || !g->pid || !g->foot || !g->plat || !g->hl || !g->bare || !g->fjord || !g->used || !g->clim || !g->marsh || !g->tex || !g->obj
        || (map ? !g->z : !g->kind || !g->rock)) { mg_delete(g); return NULL; }
    return g;
}

// THE MAP MADE, step by step - but for the start units: into the game's map, or a preview's into the generator's own
// arrays by the same steps and draws (the map OK will make), without the ground's scatter (last of all: nothing
// after it to keep the same)
internal void mg_steps(struct mg *g) {
    int n = g->n;
    if (g->map) mg_options_log(g);
    mg_land(g);
    // the features by the land's area (MG_LAND_*): the ranges until their crest lines reach theirs, the others a count
    float land = 0;
    for (int i = 0; i < g->m * g->m; i++) land += g->f[i] > 0;
    g->lat_lo = 1e9f; g->lat_hi = -1e9f;   // THE LAND'S NORTH AND SOUTH (mg_temp)
    for (int y = 0; y <= n; y++)
        for (int x = 0; x <= n; x++)
            if (mg_f(g, x, y) > 0) { float u = (float)(x - y) / g->half; g->lat_lo = fminf(g->lat_lo, u); g->lat_hi = fmaxf(g->lat_hi, u); }
    if (g->map && g_log) log_locked("# mapgen: the land from %.2f to %.2f of the map's north to south (-1 .. 1): the climate zones' ends\n", g->lat_lo, g->lat_hi);
    float crest = land / MG_LAND_CREST * g->opt.mountains / g->opt.mwide;
    float plat_owed = land * g->opt.pshare * g->opt.plateaus;   // (their tops' tiles: until the land's share is under them)
    for (int t = 0; plat_owed > 0.25f * MG_PLATEAU_MIN * MG_PLATEAU_MIN * 3.14159f && t < 40000; t++) plat_owed -= (float)mg_plateau(g, mg_feature_on(g, g->plateaus), t / 10000, plat_owed);
    for (int t = 0; (float)g->crest < crest && t < 40000; t++) g->ranges += mg_range(g, mg_feature_on(g, g->ranges));
    mg_fjords(g);   // (the land maps: none, mg_fjords)
    mg_hill_lands(g);
    mg_heights(g);
    if (!g->dry) mg_fjord_tails(g);
    mg_erosion(g);
    int wet = !g->dry || g->lakeland;   // (the land map: none of these)
    // (the lakes map's are in its land's shape: mg_lakes)
    for (int want = !wet || g->lakeland ? 0 : mg_count(g, land / MG_LAND_LAKE * g->opt.lakes), t = 0; g->lakes < want && t < 20000; t++) mg_lake(g, t / 5000);
    for (int want = !wet ? 0 : mg_count(g, land / MG_LAND_OASIS), t = 0; g->oases < want && t < 6000; t++) mg_oasis(g);
    for (int want = !wet ? 0 : mg_count(g, land / MG_LAND_SWAMP), t = 0; g->swamps < want && t < 24000; t++) mg_swamp(g, t / 6000);
    if (wet) mg_rivers(g);
    mg_fords(g);
    float step = g->map ? map_get_height_step(g->map) : 1;
    if (g->map) map_set_cliff_type(g->map, CLIFFS_DEFAULT);   // the map's one type, a load's (mg_kinds_loaded)
    mg_textures_load(g);
    // the ground, its textures and cliffs - and, once the game has given the tiles their kinds, the starts placed on
    // it and their yards levelled (the ground made again), then the way on foot between a continent's starts: where
    // one is cut off, fords are laid for it and the ground is made again
    // MG_MENDS looks that mend: a piece beyond the sea and behind a cliff takes two (a bank, then the ramp up from it),
    // and with NO STEP BETWEEN TWO CLIFFS more pieces want a ramp - at 5, one continent's seed 1 kept a cape of 83
    // tiles whose bank was laid in the last one. The look after them mends nothing and counts what is left.
    enum { MG_MENDS = 8 };
    for (int mends = 0; ; ) {
        for (int i = 0; i < g->m * g->m; i++)
            if (g->h[i] > -0.05f && g->h[i] < 0) g->h[i] = 0;   // no film of water
        mg_space_keep(g);
        g->feet += mg_cliff_feet(g);
        for (int i = 0; g->map && i < g->m * g->m; i++) g->z[i] = g->h[i] * step;
        if (g->map) map_ground_set(g->map, g->z);
        mg_biomes(g);
        g->land = g->water = g->mountain = 0;
        memset(g->biome_tiles, 0, sizeof g->biome_tiles);
        mg_textures(g);
        // the cliffs, a row's runs of one type at a time: a mountain's and a plateau's all of its own type, the others (the coasts')
        // the winter's in the cold biomes and the data's default else
        if (!g->map) mg_kinds(g);
        for (int y = 0; y < n; y++)
            for (int x = 0, x0 = 0, type = -1; x <= n; x++) {
                int r = x < n && (g->mt[y * g->m + x] > 0.3f || g->plat[y * g->m + x] > 0.3f) ? g->range[y * g->m + x] : 0;
                int t = x == n ? -1 : g->clim[y * n + x] == MG_MOON_BIOME ? CLIFFS_WINTER : r ? g->range_cliffs[r - 1] : mg_band(g->clim[y * n + x]) == 0 ? CLIFFS_WINTER : CLIFFS_DEFAULT;
                if (t == type) continue;
                if (type >= 0 && g->map) map_cliffs_run(g->map, x0, x, y, type);
                else if (type >= 0) mg_cliff_run(g, x0, x, y, type);
                x0 = x; type = t;
            }
        mg_space_lay(g);
        if (g->map) tc_kinds_as_loaded(g->map);   // a load changes nothing (terrain_cliffs.c)
        else mg_kinds_loaded(g);
        // (the first look for land cut off before the yards: its fords go into the heights with them - a third making
        // of the ground for them was 0.8 s of a map 1000 tiles a side)
        if (!g->placed) { mg_starts(g); g->mended += mg_afoot(g, mends++ < MG_MENDS); mg_yards(g); continue; }
        int laid = mg_afoot(g, mends++ < MG_MENDS);
        if (!laid) break;
        g->mended += laid;
    }
    for (int i = 0; i < n * n; i++) g->cliffs += mg_kind(g, i % n, i / n) == MG_K_CLIFF;
    // as the game's maps have it (Continental 0, the island types 1, Plains 2): 1 the players apart by water or a
    // continent to reach by it, 0 one continent's
    if (g->map) map_set_flags(g->map, g->nc > 1 ? 1 : 0);
    g_mg_late_n = 0;
    mg_objects(g);
    mg_starts_own(g);
    mg_late(g);
    if (g->map) mg_scatter(g);
    // once more after the forests' and mines' floors: a reset gives its own tile its kind but its texture to the corners
    // of the tiles up and left as well, which a load then gives that texture's kind (216 tiles on 210 tiles a side)
    mg_space_lay(g);
    if (g->map) tc_kinds_as_loaded(g->map);
    mg_lands_log(g);
}

// THE MAP'S CLIMATE AND ROCK KEPT (ground_climate.c): the temperature and the moisture the biomes were made of, at the
// grid's points, and the rock. THE ROCKS' REGIONS: a land joined without a sea is one region, a large one several (one for
// every MG_ROCK_LAND tiles, 8 at most): points strewn far from each other, each place's the one it is the nearest to
// where steep and mountainous ground counts an eighth of the way - so a mountain and the plateaus and cliffs at it fall to
// one region and the borders run through the lowlands. Each has a set of rocks that go together (k_gc_set), drawn by its mean
// climate - canyons in the hot dry lands, grey and alpine rock in the cold -, beside another only one that shares a rock with
// it; its layers are shifted by its own draw. The moons' rock is their own, and no frost on it. The draws are the
// seed's, beside the map's own: the map is the same with and without
#define MG_ROCK_LAND 4500
#define MG_ROCK_REGIONS 256
internal int mg_rock_beside(int a, int b) {   // two sets of one land side by side
    static const uint8_t ok[GC_SETS] = { 1 << GC_CANYON | 1 << GC_PALE | 1 << GC_VOLCANIC, 1 << GC_PALE | 1 << GC_CANYON | 1 << GC_ALPINE,
                                         1 << GC_GREY | 1 << GC_ALPINE | 1 << GC_VOLCANIC, 1 << GC_ALPINE | 1 << GC_PALE | 1 << GC_GREY,
                                         1 << GC_VOLCANIC | 1 << GC_GREY | 1 << GC_CANYON };
    return ok[a] >> b & 1;
}
internal int mg_rock_set(float t, float w, int alien, unsigned beside, const int *used, float draw) {
    static const uint8_t share[3][3][GC_SETS] = {   // [cold, mild, hot][dry, middling, wet]: canyon, pale, grey, alpine, volcanic
        { { 0, 5, 45, 45, 5 }, { 0, 5, 45, 45, 5 }, { 0, 5, 52, 37, 6 } },
        { { 17, 40, 15, 25, 3 }, { 10, 30, 22, 35, 3 }, { 6, 28, 30, 30, 6 } },
        { { 63, 30, 0, 0, 7 }, { 40, 42, 5, 5, 8 }, { 25, 40, 10, 10, 15 } },
    };
    static const uint8_t strange[GC_SETS] = { 45, 0, 15, 0, 40 };
    const uint8_t *s = alien ? strange : share[t < -0.3f ? 0 : t > 0.3f ? 2 : 1][w < 0.4f ? 0 : w > 0.6f ? 2 : 1];
    float of[GC_SETS], sum = 0;
    for (int k = 0; k < GC_SETS; k++) {
        of[k] = ((float)s[k] + 0.2f) / (1 + 0.5f * (float)used[k]);   // (the less the more of the map has it already)
        for (int b = 0; b < GC_SETS; b++) if ((beside >> b & 1) && !mg_rock_beside(k, b)) of[k] *= 0.001f;   // (none fits all its neighbours: the fewest clashes)
        sum += of[k];
    }
    draw *= sum;
    for (int k = 0; k < GC_SETS; k++) if ((draw -= of[k]) < 0) return k;
    return GC_PALE;
}
internal void mg_climate_keep(const struct mg *g) {
    gc_grid *c = calloc(1, sizeof *c);
    int step = 0, side = 0, np = 0, nr = 0;
    step = gc_step(g->n, &side);
    np = side * side;
    // a point's land (0: sea), its region + 1, whether its ground is steep or a mountain's; the way to its region's point
    int16_t *land = calloc((size_t)np, sizeof *land), *region = calloc((size_t)np, sizeof *region);
    uint8_t *rough = calloc((size_t)np, 1);
    float *way = malloc((size_t)np * sizeof *way);
    int *queue = malloc((size_t)np * sizeof *queue);
    if (!c || !land || !region || !rough || !way || !queue) goto out;
    c->n = g->n; c->step = step; c->side = side;
    for (int j = 0; j < side; j++) for (int i = 0; i < side; i++) {
        int at = j * side + i, x0 = i * step, y0 = j * step;
        c->temp[at] = (int8_t)lrintf(fminf(127, fmaxf(-127, mg_temp(g, x0, y0) * GC_TEMP)));
        c->wet[at] = (uint8_t)(fminf(1, fmaxf(0, mg_wet0(g, x0, y0))) * 255 + 0.5f);
        for (int y = y0 - step / 2; y <= y0 + step / 2; y++) for (int x = x0 - step / 2; x <= x0 + step / 2; x++) {
            if (!mg_corner(g, x, y)) continue;
            float h = g->h[y * g->m + x];
            if (g->f[y * g->m + x] > 0) land[at] = -1;
            if (g->mt[y * g->m + x] > 0.3f || (mg_corner(g, x + 1, y + 1) && (fabsf(g->h[y * g->m + x + 1] - h) > 1 || fabsf(g->h[(y + 1) * g->m + x] - h) > 1))) rough[at] = 1;
        }
    }
    for (int p = 0; p < np; p++) way[p] = 1e9f;
    static struct { int at, land, n; float t, w; unsigned beside; int set, form, shift, body; } reg[MG_ROCK_REGIONS];
    memset(reg, 0, sizeof reg);
    static const int8_t near8[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } };
    int lands = 0;
    for (int p = 0; p < np; p++) {   // each land's points, then its regions' points in it
        if (land[p] != -1 || lands > 30000) continue;
        int head = 0, tail = 0;
        land[p] = (int16_t)++lands;
        queue[tail++] = p;
        while (head < tail) {
            int q = queue[head++], x = q % side, y = q / side;
            for (int s = 0; s < 4; s++) {
                int nx = x + near8[s][0], ny = y + near8[s][1];
                if (nx < 0 || ny < 0 || nx >= side || ny >= side || land[ny * side + nx] != -1) continue;
                land[ny * side + nx] = (int16_t)lands;
                queue[tail++] = ny * side + nx;
            }
        }
        int want = (tail * step * step + MG_ROCK_LAND / 2) / MG_ROCK_LAND, first = nr;
        want = want < 1 ? 1 : want > 8 ? 8 : want;
        for (int k = 0; k < want && nr < MG_ROCK_REGIONS; k++) {   // each the farthest from those before, give or take a third
            float best = -1;
            int at = queue[(int)(mg_hash01(g->seed + 8101, lands) * (float)tail) % tail];
            for (int e = 0; k && e < tail; e++) {
                float near_d = 1e9f;
                for (int r = first; r < nr; r++) {
                    float dx = (float)(queue[e] % side - reg[r].at % side), dy = (float)(queue[e] / side - reg[r].at / side);
                    near_d = fminf(near_d, dx * dx + dy * dy);
                }
                near_d *= 0.6f + 0.4f * mg_lattice(queue[e], k, g->seed + 8111);
                if (near_d > best) { best = near_d; at = queue[e]; }
            }
            reg[nr].at = at; reg[nr].land = lands;
            region[at] = (int16_t)(nr + 1);
            way[at] = 0;
            nr++;
        }
    }
    // the ways, shortened until none gets shorter (the grid is 134 points a side at most: a few dozen passes)
    for (int again = 1, pass = 0; again && pass < 2000; pass++) {
        again = 0;
        for (int e = 0; e < np; e++) {
            int p = pass & 1 ? np - 1 - e : e, x = p % side, y = p / side;
            for (int s = 0; s < 8; s++) {
                int nx = x + near8[s][0], ny = y + near8[s][1], q = ny * side + nx;
                if (nx < 0 || ny < 0 || nx >= side || ny >= side || !region[q]) continue;
                if (land[p] && land[q] != land[p]) continue;   // (a land's own regions; the sea's points take the nearest land's)
                float d = way[q] + (land[p] ? 1 : 20) * (s < 4 ? 1 : 1.4142f) * (rough[p] && rough[q] ? 0.125f : 0.7f + 0.6f * mg_lattice(x, y, g->seed + 8121));
                if (d < way[p] - 1e-4f) { way[p] = d; region[p] = region[q]; again = 1; }
            }
        }
    }
    for (int p = 0; p < np; p++) {
        int r = region[p] - 1;
        if (r < 0 || !land[p]) continue;
        reg[r].n++;
        reg[r].t += (float)c->temp[p] / GC_TEMP;
        reg[r].w += (float)c->wet[p] / 255;
    }
    int used[GC_SETS] = { 0 }, lies[GC_FORMS] = { 0 };
    for (int r = 0; r < nr; r++) {
        float along, rim;
        int x = reg[r].at % side * step, y = reg[r].at / side * step;
        reg[r].body = mg_planets(g) ? mg_planet(g, x < g->n ? x : g->n - 1, y < g->n ? y : g->n - 1, &along, &rim) : 0;
        for (int p = 0; p < np; p++) {   // the sets of its neighbours drawn before it
            if (region[p] != r + 1 || !land[p]) continue;
            for (int s = 0; s < 4; s++) {
                int nx = p % side + near8[s][0], ny = p / side + near8[s][1], o = nx < 0 || ny < 0 || nx >= side || ny >= side ? 0 : region[ny * side + nx] - 1;
                if (o >= 0 && o < r && nx >= 0 && ny >= 0 && nx < side && ny < side && land[ny * side + nx] == land[p]) reg[r].beside |= 1u << reg[o].set;
            }
        }
        float k = 1.0f / (float)(reg[r].n ? reg[r].n : 1);
        reg[r].set = mg_rock_set(reg[r].t * k, reg[r].w * k, reg[r].body == 1, reg[r].beside, used, mg_hash01(g->seed + 8131, r));
        reg[r].shift = (int)(mg_hash01(g->seed + 8141, r) * 8) & 7;
        // how it lies, in shares of 100 (layered, plain, partly): water's and wind's rocks in layers the most, granite and
        // basalt seldom; one the map has already the less
        static const uint8_t form[GC_SETS][GC_FORMS] = { [GC_CANYON] = { 40, 25, 35 }, [GC_PALE] = { 20, 45, 35 }, [GC_GREY] = { 10, 58, 32 }, [GC_ALPINE] = { 12, 55, 33 }, [GC_VOLCANIC] = { 12, 55, 33 } };
        float of[GC_FORMS], sum = 0;
        for (int f = 0; f < GC_FORMS; f++) sum += of[f] = (float)form[reg[r].set][f] / (1 + 0.3f * (float)lies[f]);
        float d = mg_hash01(g->seed + 8151, r) * sum;
        for (reg[r].form = 0; reg[r].form < GC_FORMS - 1 && (d -= of[reg[r].form]) >= 0;) reg[r].form++;
        if (reg[r].n * step * step > 400) used[reg[r].set]++, lies[reg[r].form]++;   // (an islet's set is no share of the map)
    }
    int tiles[GC_SETS] = { 0 }, forms[GC_FORMS] = { 0 }, all = 0;
    for (int p = 0; p < np; p++) {
        int r = region[p] - 1, x = p % side * step, y = p / side * step;
        c->rock[p] = r < 0 ? GC_OWN : (uint8_t)(GC_SET0 + 8 * (GC_SETS * reg[r].form + reg[r].set) + reg[r].shift);
        if (mg_moon(g, x < g->n ? x : g->n - 1, y < g->n ? y : g->n - 1)) { c->rock[p] = GC_MOON; c->temp[p] = (int8_t)(1.5f * GC_TEMP); }
        else if (r >= 0 && reg[r].body == 1) c->wet[p] = 0;   // (no rain on the alien planet: no moss and no meltwater on its rock)
        if (c->rock[p] != GC_MOON && r >= 0 && land[p]) { tiles[reg[r].set]++; forms[reg[r].form]++; all++; }
    }
    if (g_log) {
        if (!all) all = 1;
        log_locked("# mapgen: climate and rock kept at %d x %d points, %d tiles apart - %d rock regions on %d lands, of the land in %%: canyon %d, pale %d, grey %d, alpine %d, volcanic %d; plain %d, partly layered %d, layered %d\n",
                   side, side, step, nr, lands, 100 * tiles[0] / all, 100 * tiles[1] / all, 100 * tiles[2] / all, 100 * tiles[3] / all, 100 * tiles[4] / all,
                   100 * forms[GC_PLAIN] / all, 100 * forms[GC_PARTLY] / all, 100 * forms[GC_LAYERED] / all);
    }
out:
    gc_set(c && c->side ? c : NULL);
    free(land); free(region); free(rough); free(way); free(queue); free(c);
}

// WHO STARTS WHERE (the player 2026-11-26: "next the per team sorting, and then randomize the teams' positions in the
// list, so that team 1 (usually player 1) doesn't always start in the north west"). The starts are the map's places
// (seats: seat s on continent s & 1, the (s / 2)-th along it, mg_starts; the players round one continent: the s-th
// round it) whoever sits there - a preview's map is the
// game's whatever the teams. The players get them by team: the game makes its players from the setup's slots in
// order, one for each slot of a computer, a human or an observer (0, 1, 2: game start 0x52599B), and allies those of
// one team (a slot's +0x28; 0 none, an observer none). A team's players sit on one continent side by side; one too
// large for either continent's seats left is split over both. The teams go in an order drawn - the largest first -
// each to a continent where it fits whole (the one with more seats free; a tie drawn), the blocks of a continent along
// it in an order drawn, from one end or the other. The draws from a generator of their own seeded by the map's seed
// (the map's own draws stay as they were): the same on every PC. seat[i], team[i]: player i's seat and team (0 none).
internal int mg_draw(uint32_t *r, int m) {
    uint32_t x = *r;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *r = x;
    return (int)(x % (uint32_t)m);
}
internal void mg_seats(const struct mg *g, const ee_setup *setup, int *seat, int *team) {
    int np = g->np, key[MG_PLAYERS], id[MG_PLAYERS], size[MG_PLAYERS], order[MG_PLAYERS], nt = 0, k = 0;
    uint32_t r = g->seed * 0x9E3779B1u ^ 0x7EA35u;
    if (!r) r = 1;
    for (int i = 0; i < np; i++) {   // the players' teams: the i-th slot of a computer, a human or an observer is player i
        int t = 0;
        while (setup && k < (int)setup_slots()) {
            const ee_setup_slot *sl = setup_slot_at(setup, k++);
            int type = setup_slot_get_type(sl);
            if (type == 0 || type == 1 || type == 2) { t = type == 2 ? 0 : setup_slot_get_team(sl); break; }
        }
        team[i] = t > 0 ? t : 0;
        key[i] = t > 0 ? t : 1000 + i;   // none: a team of its own
        seat[i] = -1;
    }
    for (int i = 0; i < np; i++) {
        int j = 0;
        while (j < nt && id[j] != key[i]) j++;
        if (j == nt) { id[nt] = key[i]; size[nt++] = 0; }
        size[j]++;
    }
    for (int i = 0; i < nt; i++) order[i] = i;
    for (int i = nt - 1; i > 0; i--) { int j = mg_draw(&r, i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
    for (int i = 1; i < nt; i++)   // the largest first (stable: the drawn order among those of a size)
        for (int j = i; j > 0 && size[order[j]] > size[order[j - 1]]; j--) { int t = order[j]; order[j] = order[j - 1]; order[j - 1] = t; }
    // (two planets: the planet is what a team shares - the player 2026-12-03: "keep teams together" -, as one of two
    // continents; its seats by its continents, the first's first: a team's neighbours on one where they fit)
    int planets = mg_planets(g) && g->homes == 4;
    if (g->homes > 2 && !planets) {   // the archipelago: an island each, the islands round the ring in turn - a team's neighbours
        for (int o = 0, at = 0; o < nt; o++)
            for (int i = 0; i < np; i++) if (key[i] == id[order[o]]) seat[i] = at++;
        return;
    }
    int homes = planets ? 2 : g->homes, left[2] = { (np + homes - 1) / homes, (np + homes - 2) / homes }, nb = 0;   // (one continent: all its seats)
    struct { int team, k, n; } block[2 * MG_PLAYERS];
    for (int o = 0; o < nt; o++)
        for (int want = size[order[o]]; want > 0; ) {
            int fits0 = left[0] >= want, fits1 = left[1] >= want, c;
            if (homes == 1) c = 0;
            else if (fits0 != fits1) c = fits1;
            else c = left[0] > left[1] ? 0 : left[1] > left[0] ? 1 : mg_draw(&r, 2);
            int take = want < left[c] ? want : left[c];
            block[nb].team = order[o]; block[nb].k = c; block[nb].n = take; nb++;
            left[c] -= take; want -= take;
        }
    for (int c = 0; c < homes; c++) {
        int on[2 * MG_PLAYERS], m = 0, seats = (np + homes - 1 - c) / homes, from_end = mg_draw(&r, 2), at = 0;
        for (int b = 0; b < nb; b++) if (block[b].k == c) on[m++] = b;
        for (int i = m - 1; i > 0; i--) { int j = mg_draw(&r, i + 1), t = on[i]; on[i] = on[j]; on[j] = t; }
        for (int b = 0; b < m; b++)
            for (int q = 0; q < block[on[b]].n; q++, at++) {
                int j = from_end ? seats - 1 - at : at, i = 0;
                while (i < np && (seat[i] >= 0 || key[i] != id[block[on[b]].team])) i++;   // the team's next player without a seat
                if (planets) j = 2 * j < seats ? 2 * j : 2 * (j - (seats + 1) / 2) + 1;
                if (i < np) seat[i] = homes * j + c;
            }
    }
    for (int i = 0, s = 0; i < np; i++)   // (none left without one; a guard all the same: the seats nobody has)
        if (seat[i] < 0) {
            for (s = 0; s < np; s++) { int taken = 0; for (int o = 0; o < np; o++) taken |= seat[o] == s; if (!taken) break; }
            seat[i] = s < np ? s : i;
        }
}

// THE MAP'S SEED: the preview's instead of the game's - the next single-player random map's, or the host's. Before the
// generator is made: the layout (its turn, the continents' places) is drawn with the options, from the seed mg_new gets
// (set after it, the continents lay otherwise than in the preview - until 2026-12-17).
internal uint32_t mg_seed_kept(const ee_setup *setup, uint32_t seed) {
    int mp = mg_multiplayer(setup), host = mp && g_mg_host.got && g_mg_host.keep, kept = host;
    uint32_t keep = host ? g_mg_host.seed : 0;
    if (g_mg_keep.on && setup && setup_get_mode(setup) == 0) {   // (the setup screen's: a random-map game)
        g_mg_keep.on = 0;
        if (!setup_reveal_map(setup)) {   // (unticked after the options: its fog would hide a map seen - mapgen_setup_ask)
            if (g_log) log_locked("# mapgen: the seed of the options' preview, %u, left out - the map is not revealed\n", g_mg_keep.seed);
        } else if (!mp) { kept = 1; keep = g_mg_keep.seed; }
        else if (g_log) log_locked("# mapgen: the seed of the options' preview, %u, left out - a multiplayer game plays the host's\n", g_mg_keep.seed);
    }
    if (!kept) return seed;
    if (g_log) log_locked("# mapgen: the seed of the options' preview, %u, instead of the game's %u%s\n", keep, seed, host ? " (the host's)" : "");
    return keep;
}
// THE GAME'S MAP MADE. players: the game's vector of the players that play, the world first; human: this PC's index in
// it (0: none); start: where its view begins
internal int mapgen_make(const ee_setup *setup, void *players, int human, uint32_t seed, ee_map *map, float *start) {
    ee_player **pb = FIELD(players, VECTOR_FIRST, ee_player **), **pe = FIELD(players, VECTOR_LAST, ee_player **);
    int count = pb ? (int)(pe - pb) : 0, n = (int)map_get_size(map), units = 0;
    seed = mg_seed_kept(setup, seed);
    struct mg *g = count > 1 ? mg_new(map, n, count - 1, seed, setup, NULL) : NULL;
    if (!g) {
        notice("mapgen", "the map type \"%s\" could not be made (%d players, %d tiles a side) - an empty map instead", MG_NAME, count - 1, n);
        start[0] = start[1] = (float)n * 0.5f; start[2] = 0;
        return 0;
    }
    g->world = pb[0];
    g_mg_host.got = 0;   // this game's (the next game's options come with its own Start)
    os_atomic_xchg(&g_mg_board_ready, 0);   // (a map before that never ran)
    g_mg_boards = 0; g_mg_works = 0; g_mg_fields = 0; g_mg_townless = 0;
    int editor = g_mg_editor;
    g_mg_editor = 0;
    mg_steps(g);
    mg_climate_keep(g);
    int seat[MG_PLAYERS], team[MG_PLAYERS];
    mg_seats(g, setup, seat, team);
    start[0] = start[1] = g->half + 0.5f;
    // THE START: one for every player (mg_start_avail) - each one's water found first, the map having none: Capitols
    int how = g->opt.start, wx[MG_PLAYERS], wy[MG_PLAYERS], off = 0, space = how == MG_START_PLANETFALL, aboard = how == MG_START_LANDFALL || space;
    int avail = aboard && mg_start_avail(g->opt.lay, how) && (!space || mg_space_transport());
    uint8_t *dl = avail ? mg_land_dist(g, space) : NULL;
    if (dl) off = mg_start_ships(g, dl, seat, wx, wy, space);
    if (aboard && !off) {
        if (space)
            notice("mapgen", "\"%s\": a start from space needs space, this map has %s - every player starts with a Capitol", MG_NAME,
                   !mg_start_avail(g->opt.lay, how) ? "none (only Art of Conquest's Planets has it)" : !mg_space_transport() ? "no Space Transport in the game's data" : dl ? "none" : "no memory to look for it");
        else
            notice("mapgen", "\"%s\": a landfall start needs water, this map has %s - every player starts with a Capitol", MG_NAME,
                   !mg_start_avail(g->opt.lay, how) ? "none (Landlocked)" : dl ? "none" : "no memory to look for it");
        how = MG_START_CAPITOL;
    } else if (aboard && g_log) log_locked("# mapgen: the %s %d tiles off the land\n", space ? "space transports" : "ships", off);
    free(dl);
    uint8_t *took = how == MG_START_TOWN ? calloc((size_t)(n * n), 1) : NULL;   // (TOWN: its buildings' tiles, every player's)
    if (how == MG_START_TOWN && !took) how = MG_START_CAPITOL;
    for (int i = 0; i < g->np; i++) {
        ee_player *pl = pb[i + 1];
        float cx = (float)g->sx[seat[i]], cy = (float)g->sy[seat[i]], vx = cx + 0.5f, vy = cy + 0.5f;
        int want = g->opt.citizens ? g->opt.citizens : (int)player_get_start_citizens(pl);   // (per_player: the game's count)
        if (how == MG_START_NOMADS) units += mg_start_nomads(g, pl, g->sx[seat[i]], g->sy[seat[i]], want, &vx, &vy);
        else if (how == MG_START_LANDFALL || how == MG_START_PLANETFALL) {
            units += mg_start_aboard(g, pl, wx[i], wy[i], want, how == MG_START_PLANETFALL);
            vx = (float)wx[i] + 0.5f; vy = (float)wy[i] + 0.5f;
        } else {
            units += mapgen_unit(UT(B_CAPITOL), pl, cx, cy, map) != NULL;
            mg_heights_read(g, g->sx[seat[i]] - 4, g->sy[seat[i]] - 4, 9);   // (its levelled ground: the town's places)
            int working = 0;
            if (took) units += mg_start_town(g, pl, seat[i], setup_get_start_epoch(setup), want, took, &working);
            units += mg_start_capitol(g, pl, g->sx[seat[i]], g->sy[seat[i]], want - working, took);
        }
        g->started[how]++;
        if (how >= MG_START_NOMADS && !editor) g_mg_townless |= 1u << (pslot(player_get_index(pl)));   // THE FIRST CAPITOL
        if (i + 1 == human) { start[0] = vx; start[1] = vy; }
    }
    free(took);
    start[2] = ground_at(map, start[0], start[1]);
    if (g_mg_boards || g_mg_works || g_mg_fields) {   // (the boarding's, the fields' and the work's lists complete: mapgen_safe_point)
        g_mg_board_editor = editor;
        g_mg_board_made = os_ticks();
        os_atomic_xchg(&g_mg_board_ready, 1);
    }
    if (g_log) {
        os_lock_enter(&g_lock);
        fprintf(g_log, "# mapgen: land cut off the last look found no way to: %d pieces of 40 tiles and more, %d tiles (an island far off its continent's shore is one)\n", g->left, g->left_tiles);
        fprintf(g_log, "# mapgen: \"%s\" made - seed %u, %d tiles a side, %d land and %d water tiles, %d cliff tiles (%d feet raised out of the water), %d mountain ranges of %d tiles with %d mines at their feet, %d plateaus, %d%% of the land hill land, %d lakes, %d rivers (springs; %d turned into a bigger one beside them and %d short side rivers left out) with %d gorges and %d deltas and %d fords (%d laid for a start or land cut off, %d ramps cut to it), %d oases, %d swamps, %d islands (%d coastal, %d of them reached on foot from the shore), %d capes, %d bays, %d fjords, %d gullies (%d more in the plateaus' rims), the continents %s on foot, %d starts cut off from their continent's, %d of %d land tiles reached from the starts, %d players (%d start units) - each's start (/ its team) at",
                MG_NAME, seed, n, g->land, g->water, g->cliffs, g->feet, g->ranges, g->mountain, g->mountain_mines, g->plateaus, g->hill_share, g->lakes, g->rivers, g->joined, g->short_off, g->gorges, g->deltas, g->fords_ok, g->mended, g->ramps, g->oases, g->swamps, g->islands, g->ties, g->ties_waded, g->capes, g->bays, g->fjords, g->gullies, g->rim_gullies, g->afoot ? "JOINED" : "apart", g->cut, g->walked, g->walkable, g->np, units);
        for (int i = 0; i < g->np; i++) {
            fprintf(g_log, " %d,%d", g->sx[seat[i]], g->sy[seat[i]]);
            if (team[i]) fprintf(g_log, "/%d", team[i]);
        }
        fprintf(g_log, "; gold %d iron %d stone %d (%d of them in %d clumps) forage %d fish %d trees %d in %d forests (of the mild green biomes' %d spruce, %d mixed, %d maple), animals %d, scatter %d; the view from %.1f %.1f; land tiles by biome:", g->made[MG_GOLD],
                g->made[MG_IRON], g->made[MG_STONE], g->clump_mines, g->clumps, g->made[MG_FORAGE], g->made[MG_FISH], g->made[MG_TREE], g->forests, g->wood_made[0], g->wood_made[1], g->wood_made[2],
                g->made[MG_ANIMAL], g->made[MG_AMBIENT], (double)start[0], (double)start[1]);
        for (int b = 0; b < MG_BIOMES; b++) fprintf(g_log, " %s %d", k_mg_biome[b].name, g->biome_tiles[b]);
        fprintf(g_log, "; the players' starts in:");
        for (int i = 0; i < g->np; i++) fprintf(g_log, " %s", k_mg_biome[g->clim[g->sy[seat[i]] * n + g->sx[seat[i]]]].name);
        fprintf(g_log, "; the starts placed where they looked first %d, further out %d, with a smaller yard %d, with the smallest %d, forced %d;"
                       " their own laid beyond what the land had near them: forage %d gold %d iron %d stone %d forests %d herds %d"
                       ", laid in a pile by the Capitol for want of room: forage %d gold %d iron %d stone %d groves %d herds %d"
                       " (short of their own still: forage %d gold %d iron %d stone %d groves %d herds %d); the players began - with a Capitol %d, in a town %d, as nomads %d, by landfall %d, from space %d\n",
                g->start_how[0], g->start_how[1], g->start_how[2], g->start_how[3], g->start_how[4],
                g->topped[0], g->topped[1], g->topped[2], g->topped[3], g->topped[4], g->topped[5], g->piled[0], g->piled[1], g->piled[2], g->piled[3], g->piled[4], g->piled[5],
                g->short_own[0], g->short_own[1], g->short_own[2], g->short_own[3], g->short_own[4], g->short_own[5], g->started[0], g->started[1], g->started[2], g->started[3], g->started[4]);
        os_lock_leave(&g_lock);
        char ground[600] = "# mapgen";
        mg_ground_report(g, ground, (int)sizeof ground - 2);
        log_locked("%s (%d ramps cut down to the sea)\n", ground, g->shore_ramps);
    }
    mg_delete(g);
    return 0;
}

// THE PREVIEW'S GROUND COLOURS (the player 2026-11-30: "could it take a textures avrage multipled with the used color
// the get closer how the map will look?"): the game draws a tile's ground as its texture times its corners' colours,
// a corner's a slot of textures\ColorPalette.tga (16 x 16, its rows bottom up) drawn by a noise from its terrain's
// colour type's slots. db\dbterraintype.dat: a count, then 128 bytes a type - its id at +104, its first and last slot
// at +108, +112. db\dbterrain.dat: a count, then per terrain its textures' name's length and the name (textures\
// BaseGrass_1: the files basegrass_1_1 .. _1_<w h>.sst), then 0xCC bytes - its name at 0, its set w x h at +0x7C,
// +0x80, its colour type's id at +0x88 (the reset 0x512D13 colours the corners by it: +0x68 in memory). A terrain is
// shown by the mean of its files' pixels times the mean of its type's slots - read once, from data.ssa (the game
// folder's, the ini's folder's, the original game's: Art of Conquest's holds only what it changed), matched to the
// game's list by name (terrain_named's). Grass about 115 129 62 where the biomes' table had 120 165 80. Any part
// missing: the biome's colour as before.
#define MG_TERRAINS 256
internal uint8_t g_mg_ground[MG_TERRAINS][4];   // [terrain] r, g, b, and 1: known
internal int g_mg_ground_done;
// a TGA of the archive's (type 2, 24 or 32 bits) -> the colour table's 256 slots, 1 (0: not that)
internal int mg_palette(const uint8_t *t, uint32_t n, float pal[256][3]) {
    if (n < 18 || t[2] != 2 || (t[16] != 24 && t[16] != 32)) return 0;
    int w = t[12] | t[13] << 8, h = t[14] | t[15] << 8, k = t[16] / 8, top = t[17] & 0x20;
    const uint8_t *px = t + 18 + t[0];
    if (w * h < 256 || (size_t)(px - t) + (size_t)w * h * k > n) return 0;
    for (int i = 0; i < 256; i++) {
        int r = i / w, c = i % w;
        const uint8_t *p = px + ((size_t)(top ? r : h - 1 - r) * w + c) * k;
        pal[i][0] = p[2]; pal[i][1] = p[1]; pal[i][2] = p[0];
    }
    return 1;
}
// the mean of a set's files' pixels (base: textures\X, the files X_1 .. X_<count>): 1, 0 none read
internal int mg_texels(const char *base, int count, float *rgb) {
    double s[3] = { 0, 0, 0 };
    long long got = 0;
    const char *name = strrchr(base, '\\') ? strrchr(base, '\\') + 1 : base;
    for (int k = 1; k <= count && k <= 16; k++) {
        char file[96];
        int w, h;
        snprintf(file, sizeof file, "%s_%d", name, k);
        uint32_t *px = art_texture(file, &w, &h);
        for (int i = 0; px && i < w * h; i++) {
            s[0] += (double)(px[i] >> 16 & 255); s[1] += (double)(px[i] >> 8 & 255); s[2] += (double)(px[i] & 255);
            got++;
        }
        free(px);
    }
    for (int j = 0; got && j < 3; j++) rgb[j] = (float)(s[j] / (double)got);
    return got > 0;
}
internal void mg_ground_load(void) {
    if (g_mg_ground_done) return;
    g_mg_ground_done = 1;
    char dir[3][MAX_PATH];
    int dirs = game_data_dirs(dir), pal_ok = 0, left = 0;
    static float pal[256][3];
    uint8_t *db = NULL, *ty = NULL;
    uint32_t ndb = 0, nty = 0;
    for (int i = 0; i < MG_TERRAINS; i++) left += terrain_at((uint32_t)i) && terrain_get_name(terrain_at((uint32_t)i));
    for (int d = 0; d < dirs && left; d++) {
        if (!art_open(dir[d])) { art_close(); continue; }
        if (!db) db = art_load("db\\dbterrain.dat", &ndb);
        if (!ty) ty = art_load("db\\dbterraintype.dat", &nty);
        if (!pal_ok) {
            uint32_t n;
            uint8_t *t = art_load("textures\\colorpalette.tga", &n);
            pal_ok = t && mg_palette(t, n, pal);
            free(t);
        }
        for (uint32_t at = 4, k = 0, count = db && ndb >= 4 ? *(const uint32_t *)db : 0; pal_ok && ty && k < count && at + 4 <= ndb; k++) {
            uint32_t len = *(const uint32_t *)(db + at);
            if (len > 80 || at + 4 + len + 0xCC > ndb) break;
            char base[96] = "", name[100];
            memcpy(base, db + at + 4, len);
            base[len] = 0;
            const uint8_t *r = db + at + 4 + len;
            at += 4 + len + 0xCC;
            os_strcpyn(name, (const char *)r, sizeof name);
            int t = name[0] && base[0] ? terrain_named(name) : -1, type = *(const int32_t *)(r + 0x88);
            int w = *(const int32_t *)(r + 0x7C), h = *(const int32_t *)(r + 0x80);
            if (t < 0 || t >= MG_TERRAINS || g_mg_ground[t][3] || w < 1 || h < 1) continue;
            int lo = -1, hi = -1;   // (its type's slots)
            for (uint32_t q = 0, types = nty >= 4 ? *(const uint32_t *)ty : 0; q < types && 4 + (q + 1) * 128 <= nty; q++) {
                const uint8_t *tr = ty + 4 + q * 128;
                if (*(const int32_t *)(tr + 104) == type) { lo = *(const int32_t *)(tr + 108); hi = *(const int32_t *)(tr + 112); break; }
            }
            float c[3], m[3] = { 0, 0, 0 };
            if (lo < 0 || hi < lo || hi > 255 || !mg_texels(base, w * h, c)) continue;
            for (int i = lo; i <= hi; i++) for (int j = 0; j < 3; j++) m[j] += pal[i][j] / (float)(hi - lo + 1);
            for (int j = 0; j < 3; j++) g_mg_ground[t][j] = (uint8_t)fminf(255, c[j] * m[j] / 255.0f + 0.5f);
            g_mg_ground[t][3] = 1;
            left--;
        }
        art_close();
    }
    free(db); free(ty);
    if (g_log) {
        int known = 0;
        for (int i = 0; i < MG_TERRAINS; i++) known += g_mg_ground[i][3];
        log_locked("# mapgen: the preview's ground colours - %d terrains' from their textures and colour types%s\n", known,
                   known ? "" : " (none: data.ssa not read - the biomes' colours)");
    }
}
// THE PREVIEW (the player 2026-11-25: the options' dialog shows what they make): the map of n tiles a side for np
// players from seed, by the same steps into the generator's own arrays - no game's map, no units: in the editor the
// map OK makes (its seed is drawn before), on the setup screen the map of a game started with "play this map": the
// game's map's corners (mg_corner) and tile kinds by its rules (mg_kinds, mg_cliff_run), so that the walks, the
// fords and the free tiles come out alike - checked on maps of 150 - 440 tiles, the editor's and a game's: every lake,
// river, mine and forest where the preview had it (until the diamond was one corner wider, 2026-11-26, a game's map
// parted from its preview now and then) - painted top down into px, size x size (a 32-bit DIB's 0x00RRGGBB,
// the top row first): the far end, the north, up, the continents left and right as the game's minimap shows them. A
// tile's colour: its texture's as the game colours it (mg_ground_load; else its biome's, a mountain toward rock) - a
// forest darker -, the sea deeper darker, shallows and inland water lighter, a cliff its cliff texture's a little
// darker, lit from the north-west by its corners' heights; the mines as dots (gold
// yellow, iron red, stone grey, forage purple), the starts as white squares. want: the choices it is made with
// ([random_map]'s order). -> what was made (log line), 0 no memory
internal int mapgen_preview(const int *want, int n, int np, uint32_t seed, uint32_t *px, int size, char *what, int cap) {
    static const uint8_t land[MG_BIOMES][3] = { { 236, 240, 244 }, { 214, 222, 218 }, { 196, 208, 200 }, { 190, 178, 120 }, { 120, 165, 80 },
                                                { 95, 150, 70 }, { 226, 204, 150 }, { 196, 176, 100 }, { 70, 155, 70 },
                                                // (the alien planet's: their textures' mean colours)
                                                { 204, 203, 204 }, { 190, 190, 192 }, { 170, 120, 102 }, { 124, 88, 74 }, { 150, 90, 73 },
                                                { 144, 107, 82 }, { 191, 157, 105 }, { 156, 105, 67 }, { 148, 82, 63 },
                                                { 150, 152, 156 } };   // (the Earth's moon: grey rock and ice)
    // the game's minimap colours (db\dbcolortable.dat; a unit type's entry its +0x5AC, dbobjects.dat's field the DB editor
    // calls "Interaction type", read by 0x5169F5): gold, iron, stone, forage, fish, -, animals. The game's forage bush
    // takes the Animals entry like the game; the table's Berries entry, unused by it, here - the player 2026-11-30: "on
    // the minimap they are the same color as animals and fish (i dont mind the green tough)"
    static const uint32_t dot[MG_AMBIENT] = { 0xFFBE00, 0xFF91CF, 0xFFFFFF, 0x64E60A, 0xA5C46C, 0, 0xA5C46C };
    struct mg *g = mg_new(NULL, n, np, seed, NULL, want);
    if (!g) return 0;
    mg_steps(g);
    mg_ground_load();
    int cliff_tex[3] = { terrain_named("Cliff \\"), terrain_named("Cliffwinter \\"), terrain_named("CliffRock \\") };   // (CLIFFS_*)
    float half = g->half, scale = (float)n / (float)size;
    for (int j = 0; j < size; j++)
        for (int i = 0; i < size; i++) {
            float u = ((float)j + 0.5f) * scale - half, v = ((float)i + 0.5f) * scale - half;
            int x = (int)floorf((u + v + (float)n) * 0.5f), y = (int)floorf((v + (float)n - u) * 0.5f);
            uint32_t *o = &px[j * size + i];
            float lo, hi;
            if (!mg_tile_span(g, x, y, &lo, &hi)) { *o = 0x202020; continue; }
            int t = y * n + x, b = g->clim[t], kind = g->kind[t];
            if (kind == MG_K_OFF && mg_space_tile(g, x, y)) { *o = 0x05060C; continue; }   // (space)
            float c[3], *hc = g->h + y * g->m + x;
            for (int k = 0; k < 3; k++) c[k] = land[b][k];
            if (kind == MG_K_DEEP) {
                float d = mg_step(-0.75f, -11.75f, lo);
                static const float sea[2][3] = { { 70, 128, 178 }, { 22, 50, 104 } };
                for (int k = 0; k < 3; k++) c[k] = sea[0][k] + (sea[1][k] - sea[0][k]) * d;
            } else if (kind == MG_K_SHALLOWS) {
                // the water one walks through, sea or inland: teal as the game's own water colours begin (Ocean Water's
                // first slots, 22 234 210 and 61 254 255, toned down to the preview's) - in the sea's blue a ford, a
                // shelf or a shallow strait was hard to tell from the water the ships need
                float d = mg_step(0, -0.75f, lo);
                static const float wade[2][3] = { { 108, 202, 172 }, { 72, 174, 160 } };
                for (int k = 0; k < 3; k++) c[k] = wade[0][k] + (wade[1][k] - wade[0][k]) * d;
            } else if (kind == MG_K_CLIFF) {
                int ct = g->rock[t] >= 1 && g->rock[t] <= 3 ? cliff_tex[g->rock[t] - 1] : cliff_tex[0];   // (its cliff type's texture, a little darker: steep)
                if (ct >= 0 && ct < MG_TERRAINS && g_mg_ground[ct][3]) {
                    // (lit as the ground, less by the step: a cliff's corners are steps apart - flat, a range of them was
                    // one grey patch)
                    float shade = 1 - 0.06f * ((hc[g->m] - hc[1]) + (hc[0] - hc[g->m + 1]));
                    shade = shade < 0.45f ? 0.45f : shade > 1.4f ? 1.4f : shade;
                    for (int k = 0; k < 3; k++) c[k] = 0.8f * g_mg_ground[ct][k] * shade;
                } else { c[0] = 96; c[1] = 86; c[2] = 76; }
            } else {
                int tx = g->tex[t];
                if (tx >= 0 && tx < MG_TERRAINS && g_mg_ground[tx][3]) for (int k = 0; k < 3; k++) c[k] = g_mg_ground[tx][k];   // (its texture's: mg_ground_load)
                else {
                    if (g->tex[t] == g->tex_shore[b] && g->tex_shore[b] >= 0) { c[0] = 222; c[1] = 206; c[2] = 160; }
                    else if (g->tex[t] == g->tex_pebbles && g->tex_pebbles >= 0) { c[0] = 160; c[1] = 150; c[2] = 130; }
                    float rock = 0.7f * mg_step(2, 7, g->mt[y * g->m + x]);
                    if (mg_warm(b)) for (int k = 0; k < 3; k++) c[k] += (125 - c[k]) * rock;
                }
                if (g->obj[t] == MG_TREE + 1) { c[0] *= 0.45f; c[1] *= 0.62f; c[2] *= 0.45f; }
                float shade = 1 - 0.16f * ((hc[g->m] - hc[1]) + (hc[0] - hc[g->m + 1]));   // the north corner minus the south one, the west minus the east
                shade = shade < 0.55f ? 0.55f : shade > 1.35f ? 1.35f : shade;
                for (int k = 0; k < 3; k++) c[k] *= shade;
            }
            uint32_t r = (uint32_t)fminf(255, c[0]), gg = (uint32_t)fminf(255, c[1]), bb = (uint32_t)fminf(255, c[2]);
            *o = r << 16 | gg << 8 | bb;
        }
    // the fish and animals, then the mines and the starts over them: at their tiles' middles - fish and animals small and
    // unframed (as the minimap's, and many: at the mines' size they buried the map)
    int rad = size / 220 > 0 ? size / 220 : 1;
    for (int pass = 0; pass < 2; pass++)
        for (int t = 0; t < n * n + g->np; t++) {
            int x, y, r = rad, frame = 1;
            uint32_t col;
            if (t < n * n) {
                int o = g->obj[t] - 1, small = o == MG_FISH || o == MG_ANIMAL;
                if (o < MG_GOLD || o >= MG_AMBIENT || o == MG_TREE || small != !pass) continue;
                x = t % n; y = t / n; col = dot[o];
                if (small) { r = rad / 2; frame = 0; }
            } else if (pass) { x = g->sx[t - n * n]; y = g->sy[t - n * n]; col = 0xFF0000; r = rad + 2; }   // (the table's Player 2 red: white was the stone's)
            else continue;
            float u = (float)(x - y), v = (float)(x + y + 1 - n);
            int ci = (int)((v + half) / scale), cj = (int)((u + half) / scale);
            for (int dj = -r - frame; dj <= r + frame; dj++)
                for (int di = -r - frame; di <= r + frame; di++) {
                    int pi = ci + di, pj = cj + dj, edge = abs(di) > r || abs(dj) > r;
                    if (pi >= 0 && pj >= 0 && pi < size && pj < size) px[pj * size + pi] = edge ? 0x101010 : col;
                }
        }
    snprintf(what, (size_t)cap, "%d land tiles, %d cliff tiles, %d ranges, %d lakes, %d rivers, %d islands (%d coastal), gold %d iron %d stone %d forage %d, %d forests, %d gullies, hill land %d%%",
             g->land, g->cliffs, g->ranges, g->lakes, g->rivers, g->islands, g->ties, g->made[MG_GOLD], g->made[MG_IRON], g->made[MG_STONE], g->made[MG_FORAGE], g->forests, g->gullies, g->hill_share);
    mg_ground_report(g, what, cap);
    mg_delete(g);
    return 1;
}

// the game's own map being made: how many play on it, from which epoch, its tries so far (map_sizes.c gives many
// players more room and their food)
// - and whether the last try made it: the game gives up after 11, says "made" all the same and plays the bare map, on
// which everybody has lost at once (Tournament Islands Tiny with 15 players, 7 of 24 seeds, 2026-12-16). Then it is
// asked again, with the next seed
internal struct { int players, epoch, tries, failed; } g_mg_game;
#define MG_GAME_AGAIN 5
internal int __cdecl hook_random_map_create(ee_setup *setup, void *players, int human, void *name, uint32_t seed, ee_map *map, float *start) {
    if (mapgen_is_ours(name ? string_text(name) : NULL)) return mapgen_make(setup, players, human, seed, map, start);
    g_mg_game.players = setup_player_count(setup);
    g_mg_game.epoch = setup_get_start_epoch(setup);
    g_mg_game.tries = 0;
    int r = 0;
    for (uint32_t k = 0; k < MG_GAME_AGAIN && (!k || g_mg_game.failed); k++) {
        g_mg_game.failed = 0;
        r = random_map_create(setup, players, human, name, seed + k, map, start);
    }
    if (g_log) log_locked("# mapgen: the game's own map %s (%d) for %d players in %d tries: its flags %u\n", g_mg_game.failed ? "NOT made" : "made", r, g_mg_game.players, g_mg_game.tries, map_get_flags(map));
    return r;
}

// the game's list is made at its start, which may be over when the mod's patches go in: then the types are added now
internal void mapgen_install(void) {
    int of = 0, n = patch_random_map_create(hook_random_map_create, &of), l = patch_random_map_types_load(hook_random_map_types_load);
    int c = patch_lobby_check(hook_lobby_check);
    mod_msg_on(MOD_MSG_MAP_OPTIONS, mg_host_seen);
    mapgen_types_add();
    if (g_log) fprintf(g_log, "# mapgen: the mod's map types - the game's map maker's calls %d/%d, its list's load %s, the Start button's check %s%s\n", n, of,
                       l ? "hooked" : "FAILED", c ? "hooked" : "FAILED", g_mapgen_added ? " (the list was there: added now)" : "");
}
