// [random_map]: the mod's own random map, "Age of AI" in the game's list of map types (engine/mapgen.c). The
// scenario editor's Create Map asks for these on a screen when that type is chosen (screens/map_options.c), which
// writes them back here, so does the game setup screen's Options button (engine/mapgen_button.c); a multiplayer game
// plays the host's (every PC makes the map itself: the host's Start sends them to every PC). Every key here is one of
// the map's options, a choice or a whole number 0 .. 255 at most (the screen's list - a number's field takes one typed
// too -, a byte of the host's message): the section's rows are them
// (mapgen.c MG_OPT_FIRST .. MG_OPT_LAST); a group (a class) is a heading of the screen's over its keys, its word
// map_group_<its name in snake_case> (language.eeai), and ageofai_config.exe's topic.
namespace ageofai.settings;

///
/// The "Age of AI" map type: the mod's own random maps. The scenario editor asks for these when you create such a
/// map, the game setup's Options button beside the map type too, and keeps what you chose here. In a multiplayer
/// game every player gets the host's.
/// The amounts: none, very_few (a quarter as many as the map's size gives), few (half as many), normal, many (twice
/// as many), lots (three times).
/// A start's own (map_start_...): none, one, two, three or four, as many as the land near it lacks - what it has
/// counts.
[section(45), title("Age of AI maps")]
class random_map
{
    // the amounts' one type, the section's (mapgen.c mg_options: 0, 0.25, 0.5, 1, 2, 3 times; very_few the player
    // 2026-11-29: "amounts should get very few betwen few and none")
    enum amount_choice { none, very_few, few, normal, many, lots }
    // The land and the water: the layout first, the others what it is made with (the player 2026-11-29: "make a group
    // ... that contains all the lose keyes, and evrething currently in water. layout is the master key, and the
    // others basicly modifiers for the layout") - Geography, not Terrain: the game's terrain is the ground's kinds
    // and colours (the editor's terrain panel). Its features each a group of their own after it (the player
    // 2026-12-05: "geography shoudl be split into subsections i think?" - 16 rows in one; groups of groups the
    // dialog and ageofai_config.exe don't know, so groups side by side): mountains, plateaus, hill lands, water
    class Geography
    {
        enum map_layout_choice
        {
            /// two continents west and east, the sea between them running north to south, the players by turns on
            /// either
            two_continents,
            /// one continent for all, the sea round it: the players by turns round it
            one_continent,
            /// all players on one continent (the Old World, in the west), across the sea a larger and richer one
            /// nobody starts on
            old_new_world,
            /// one round continent, a ring round an inner sea, the ocean outside: the players round the ring
            donut,
            /// an island for each player round the map's middle, straits between them, small islands about
            archipelago,
            /// the whole map land, no water of any kind: the players round it
            landlocked,
            /// the whole map land, no sea, large lakes the rivers run into: the players round it
            lakeland,
            /// Art of Conquest: two planets in space, cut off by the map's edge, a moon for each; a sea makes two
            /// continents of every planet, the players by turns on all
            planets,
            // new_planet (Art of Conquest: two planets side by side, the players on the first one, the other nobody's)
            // is off until it is finished - the player 2026-12-06: "disable new planet for now, its unfinished and i
            // wnat to get a release ready"; mapgen.c still has it (MG_L_NEW_PLANET), back as the last choice here
        }
        /// What the map is:
        map_layout_choice map_layout = map_layout_choice.two_continents;
        enum map_rotation_choice
        {
            /// as said above
            deg_0,
            /// the continents north and south (the Old World in the north)
            deg_90,
            /// the first continent in the east (the Old World in the east)
            deg_180,
            /// the continents south and north (the Old World in the south)
            deg_270,
            /// one of those, drawn from the map's seed
            random,
        }
        /// The layout turned clockwise - the land only: the north stays the colder (Climate zones):
        map_rotation_choice map_rotation = map_rotation_choice.random;
        enum map_land_choice
        {
            /// the continents some a third of normal's land, much sea
            tiny,
            /// smaller continents, more sea
            small,
            /// as made so far
            normal,
            /// larger continents, a narrower sea between them
            large,
            /// the continents as large as the map's side and the sea between allow
            huge,
        }
        /// How large the land is (lakeland: how much of the map is lakes - tiny land 30 %, small 19, normal 10, large 6,
        /// huge 3):
        map_land_choice map_land = map_land_choice.normal;
    }
    class Mountains
    {
        /// How many mountain ranges:
        amount_choice map_mountains = amount_choice.normal;
        enum map_mountain_size_choice
        {
            /// lower and narrower: the highest peaks about 22 in the editor's height numbers
            small,
            /// as made so far: the highest about 28
            normal,
            /// higher and wider, fewer ranges: the highest about 50 - past the editor's own brush (40)
            large,
            /// the highest about 65, fewer ranges still
            huge,
        }
        /// How large the mountains are - their height and width together, the land they cover about the same:
        map_mountain_size_choice map_mountain_size = map_mountain_size_choice.normal;
        /// How many gullies down the mountains' flanks - the spurs standing between them (none without mountains):
        amount_choice map_erosion = amount_choice.normal;
    }
    class Plateaus
    {
        /// How many plateaus - flat high ground behind cliffs, reached by ramps (a range on one stands on it):
        amount_choice map_plateaus = amount_choice.normal;
        enum map_plateau_size_choice
        {
            /// mesas: the largest some 8% of the map's side across
            small,
            /// the largest a fifth of the map's side across
            normal,
            /// the largest over a third of it
            large,
            /// the largest over half of it: half a continent
            huge,
        }
        /// How large the plateaus may grow - each drawn from a small mesa up to this; the larger, the more land under them (5, 8, 16, 30%):
        map_plateau_size_choice map_plateau_size = map_plateau_size_choice.normal;
        enum map_plateau_tiers_choice { one, two, three }
        /// How many tiers a plateau may stack - a smaller plateau on a large one's top (12 tiles' radius and more), three times in four:
        map_plateau_tiers_choice map_plateau_tiers = map_plateau_tiers_choice.two;
    }
    class HillLands
    {
        /// How much of the land is hill land - a country raised over the plain with big hills on it, never a cliff (15% of the land at normal, 45% at lots; the plain's own gentle hills whatever this says):
        amount_choice map_hills = amount_choice.normal;
        enum map_hill_size_choice
        {
            /// lower and closer together: the highest about 10 in the editor's height numbers
            small,
            /// the highest about 16, some 22 tiles apart
            normal,
            /// the highest about 24
            large,
            /// the highest about 32, some 44 tiles apart
            huge,
        }
        /// How large the hill lands' hills are - their height and width together, as steep at every size:
        map_hill_size_choice map_hill_size = map_hill_size_choice.normal;
    }
    class Water
    {
        /// How many rivers (none: no lake has an outflow either):
        amount_choice map_rivers = amount_choice.normal;
        /// How many lakes (lakeland: by map_land instead):
        amount_choice map_lakes = amount_choice.normal;
        /// How many islands off the coasts:
        amount_choice map_islands = amount_choice.normal;
        /// How many fjords - the sea up a valley where the mountains come near the coast (none without mountains):
        amount_choice map_fjords = amount_choice.normal;
    }
    class Climate
    {
        enum map_biome_size_choice
        {
            /// warm and cold, dry and wet places a twentieth as large: many small ones
            tiny,
            /// a quarter as large
            small,
            /// some 80 tiles across (until 2026-11-28 the largest)
            normal,
            /// four times as large
            large,
            /// twenty times as large: a few wide ones, on the largest maps
            huge,
        }
        /// How large the biomes' patches are (the size of the weather's warm and cold, dry and wet places):
        map_biome_size_choice map_biome_size = map_biome_size_choice.normal;
        enum map_climate_zones_choice
        {
            /// cold in the far north, hot in the near south
            north_south,
            /// cold at both ends of the continents, hot along the middle of the map
            poles,
            /// no zones: warm and cold places mixed, wherever the weather has them
            mixed,
        }
        /// Where it is cold and where hot:
        map_climate_zones_choice map_climate_zones = map_climate_zones_choice.north_south;
        enum map_climate_choice
        {
            /// snow and ice over half the map
            cold,
            /// more of the cold, less of the hot
            cool,
            /// cold in the far north, hot in the near south
            normal,
            /// more of the hot, less of the cold
            warm,
            /// desert, savanna and tropics over half the map
            hot,
        }
        /// The climate (the north of the map is the far end):
        map_climate_choice map_climate = map_climate_choice.normal;
        enum range_choice
        {
            /// the whole scale, cold to hot or dry to wet, by the zones and the weather
            wide,
            /// half of it, round the choice above: cold reaches temperate, never hot
            narrow,
            /// the choice above all over: cool and warm the temperate's cool or warm side (spruce or maple, snow lower or
            /// higher on the mountains); the rain differs only by the water and the mountains' rain shadow
            uniform,
        }
        /// How much the temperature varies over the map (the rain's the same below):
        range_choice map_climate_range = range_choice.wide;
        enum map_rain_choice
        {
            /// deserts, steppes and tundra where it is dry
            arid,
            /// drier than normal
            dry,
            /// dry and wet places by the weather and the water near them
            normal,
            /// wetter than normal
            wet,
            /// forest, tropics and taiga where it is wet
            lush,
        }
        /// How much rain falls:
        map_rain_choice map_rain = map_rain_choice.normal;
        /// How much the rain varies over the map - by the water and the mountains' rain shadow as much as ever:
        range_choice map_rain_range = range_choice.wide;
    }
    class Forests
    {
        /// How many forests away from the starts:
        amount_choice map_forests = amount_choice.normal;
        enum map_forest_rain_choice
        {
            /// dry land nearly bare (1 - 2 % of it under trees), the wet land thick with forest (13 - 20 %)
            strong,
            /// dry land with some forest (3 - 5 %), the wet land still the thickest (10 - 14 %)
            moderate,
            /// about as much forest whatever the rain (8 - 14 %) - the warmth alone says which trees
            even,
        }
        /// How much the rain decides where forests grow:
        map_forest_rain_choice map_forest_rain = map_forest_rain_choice.moderate;
        enum map_forest_size_choice
        {
            /// half as large, twice as many: woods and groves all over
            small,
            /// as made so far
            normal,
            /// twice as large, half as many: wide woods with open land between
            large,
        }
        /// How large a forest is (as much land under trees whatever its size):
        map_forest_size_choice map_forest_size = map_forest_size_choice.normal;
    }
    class Resources
    {
        /// How many gold, iron and stone mines away from the starts (on the land, at the mountains' feet, on plateaus):
        amount_choice map_mines = amount_choice.normal;
        /// How many forage patches away from the starts (on the land; a start's own are below):
        amount_choice map_forage = amount_choice.normal;
    }
    // What every start gets of its own, as much as the land near it lacks (what it has counts) - the game's own
    // levels as forage, gold, iron, stone: Nothing 0 0 0 0; 1 Food 1 0 0 0; 2 Food, 1 Gold & Iron 2 1 1 0; 2 Food,
    // 2 Gold & Iron, 1 Stone 2 2 2 1 (the default); 2 Food, 3 Gold & Iron, 2 Stone 2 3 3 2 (the game's island start)
    class StartingResources
    {
        // how a player begins (the player 2026-12-05: "start layout options, like only citezens spread randomly on the
        // landmass their town would have started. or a ship with the citezens spanwing far away fron any land", built
        // as a Capitol ("town" until the player 2026-12-06: "rename tow to capitol. town i would use for actualy generating
        // a starting town") / nomads / off the coast (landfall since the player 2026-12-08: "off the coast might could use a
        // btter name?") first; "next add a planetfall start (spaceships)" 2026-12-06; then the
        // town: "yes build the town start"): the start's place and its own resources as ever, its town or not
        // (mapgen.c THE START). The AI lays its first town itself (ai/priority.c THE FIRST TOWN, ai/expand.c LANDFALL)
        enum map_start_choice
        {
            /// a Capitol with the citizens beside it
            capitol,
            /// a Capitol and a town round it, built: the Houses of its morale (6, Tournament 4), a granary amid its farms (from the Copper Age), one of each production building on
            /// land the epoch has (not those it has left behind), a Canine Scout, a Temple, a Hospital and a University, a Settlement and two towers by each of the start's mines - the citizens at work on
            /// the farms, mines, forage and trees, those left over beside the Capitol
            town,
            /// no town: the citizens anywhere on the land where it would have stood, at random - they lay their
            /// first town themselves
            nomads,
            /// no town: the citizens aboard a transport on the water nearest that place, as far off the land as every
            /// player's water allows - the same distance for all (Lakeland: a lake) - they make landfall and lay their
            /// first town; not on Landlocked, which has no water
            landfall,
            /// no town: the citizens aboard a Space Transport in space, as far off the planets and moons as every
            /// player's space allows - the same distance for all; only on Planets (Art of Conquest)
            planetfall,
        }
        /// How every player starts:
        map_start_choice map_start = map_start_choice.capitol;
        // the citizens a player starts with (the player 2026-12-06: "add a citezens field to starting resources, the
        // default is "per player" using the games count, but it also acapts custom values"): the game's count for each
        // player, or the same number for all (mapgen.c THE START); then "reduce the citezen dropdown to 1,2,3,4,5,10,15,20
        // and allow manual number up to 100" (map_options.c k_mop_lists)
        /// Every player's citizens - per_player: the game's own count for each, else 1 - 100 (the map options' list
        /// has 1 - 5, 10, 15 and 20, any other typed in):
        [range(1, 100, error: true), value_name(0, "per_player")]
        int map_start_citizens = 0;
        // the game's own levels as presets again, and custom: the rows below (the player 2026-11-30: "id like it back
        // with an added custom option, the other fields only apear when custom is selected" - the map options' screen
        // shows them only then; mapgen.c mg_options)
        enum map_start_resources_choice
        {
            /// nothing of its own: only what the land has near it (an AI with no forage near stalls)
            nothing,
            /// a forage patch, a grove, two more forests and a herd
            food,
            /// two forage patches, a gold and an iron mine, a grove, two more forests and a herd
            food_metal,
            /// two forage patches, two gold and two iron mines, a stone mine, a grove, two more forests and a herd
            standard,
            /// two forage patches, three gold and three iron mines, two stone mines, a grove, two more forests and a
            /// herd (the game's island start)
            island,
            /// as the rows below say
            custom,
        }
        /// What every start gets of its own where the land has less near it:
        map_start_resources_choice map_start_resources = map_start_resources_choice.standard;
        // the counts plain numbers, 0 - 10 (the player 2026-12-05: "some fields like the custom ones in starting
        // resources should maybe become plain number fields?", then "a dropbox that also acapts typing in? (and red
        // text if the value cant be parsed)": the map options' screen lists 0 - 10 and takes one typed; 0 - 4 until
        // then). As many as there is room for in the start's rings (mapgen.c mg_starts_own; what found none is
        // counted in the log's line)
        /// With custom above - a start's forage patches, within 12 tiles (the first epoch's food: an AI with none near stalls):
        [range(0, 10, error: true)]
        int map_start_forage = 2;
        /// A start's gold mines, 13 - 20 tiles out:
        [range(0, 10, error: true)]
        int map_start_gold = 2;
        /// A start's iron mines, 13 - 20 tiles out:
        [range(0, 10, error: true)]
        int map_start_iron = 2;
        /// A start's stone mines, 13 - 20 tiles out:
        [range(0, 10, error: true)]
        int map_start_stone = 1;
        /// A start's herds of 3 - 6 animals, within 18 tiles:
        [range(0, 10, error: true)]
        int map_start_herds = 1;
        /// A start's forests within 16 tiles - the first a grove of timber whatever the biome, the others the biome's:
        [range(0, 10, error: true)]
        int map_start_forests = 3;
    }
}
