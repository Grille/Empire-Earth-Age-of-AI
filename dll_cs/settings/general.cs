// [general]: the mod as a whole, the AI chat and personalities, tools
namespace ageofai.settings;

/// ============================================================================================
///  Empire Earth AI mod (ageofai.dll) - settings
///  Changes take effect when a game starts (or a saved game is loaded); enabled= when Empire Earth starts.
///  This file is required: without it Empire Earth shows an error and closes. For the original game set
///  enabled=0 below, or delete ageofai.dll.
/// ============================================================================================
///
[section(10)]
class general
{
    [root]
    class TheMod
    {
        /// 1 = the mod is active. 0 = the mod does nothing at all: the original game (no AI changes, no scenario fix,
        /// no display options, no personalities)
        [local]
        bool enabled = true;
        /// Vanilla compatible: 1 = everything of the mod that changes the game itself is off, so that it plays as the
        /// original does - with players who don't have the mod, in multiplayer above all (the main menu's Multiplayer
        /// button opens then). Off: the mod's AI (the computer players play the game's own), its fixes and changes of
        /// the simulation (movement, combat, walls, the reload ...), its map types and sizes, its population limit, the
        /// personalities' names and lines, the AI voice, setup.eeai. What only this PC sees stays as set here: the
        /// picture, the camera, the sound, the interface, the scenario editor's tools. 0 = the mod as set below (default)
        [local]
        bool vanilla_compatible = false;
        /// Automatic victory: 1 = the game ends by itself once one alliance is left (original). 0 = it goes on until you end
        /// it: once everyone still in is allied with you (vassals or allies) or nobody is left, a hint says so, and typing
        /// sieg / victory in the chat, Resign or Exit ends it as a victory (your allies win with you, your vassals resign).
        /// Players without units are still out, as in the original. Like the editor's victory flag, for every game
        [vanilla(true)]
        bool auto_victory = true;
        /// First contact: 1 = two players have no diplomacy with each other until they have met - a unit or building of
        /// the one in the other's sight, or a fight; allies know everyone their ally knows. Until then a computer player
        /// makes the other no offers, threats or trades, thinks nothing of them and says nothing to them, no treaty can
        /// be made between the two, and the mod's diplomacy screen lists the other as "Unknown player". Not in scenarios
        /// or with fixed teams. 0 = everyone knows everyone from the start (original)
        [vanilla(false)]
        bool first_contact = true;
        /// The diplomacy screen the Diplomacy button opens: 1 = the mod's own (default): what each computer player thinks
        /// of you and why, who is allied, at war or a vassal, the talk with each player, and treaties made of items - peace,
        /// an alliance, a vassal, tributes, a share of the income. 0 = the game's, as always with vanilla_compatible
        [local]
        bool diplomacy_screen = true;
        /// The mod's diplomacy screen with the AIs' numbers, for testing: the opinions and their reasons in points, the
        /// exact tribute a refused offer lacks and the button "What would it take?". 0 = words and hints (default): an AI
        /// says how far off an offer was, not its price
        [local, advanced]
        bool diplomacy_numbers = false;
        /// Skip the intro movies at game start. 1 = skip, 0 = play them (original)
        [local]
        bool skip_intro = false;
        /// Multiplayer: not supported yet. The mod changes the game itself (the AI, damage, movement ...), so every PC
        /// needs the same version of the mod, the same AI personalities and the same settings (all but what only a PC
        /// sees: the picture, the camera, the sound, the editor) - the host's Start checks it, and names the PC and the
        /// keys that differ - and even then expect problems. 0 = the main menu's Multiplayer button shows a box saying so and stays in the menu (default),
        /// 1 = it opens the multiplayer menu (every player sets it)
        [vanilla(true)]
        bool multiplayer = false;
        /// Population limit: the most the game's setup offers for its population limit (all players together; the
        /// game's own data: 1200 - 150 each with 8 players), its list in steps of 50 to 200, 100 to 1500, then 500 (the
        /// game's: 50 all the way). A higher limit in the game's data (a loose Data\DB\dbworld.dat) is kept; 0 = the
        /// game's own, its steps too. The multiplayer lobby keeps the game's list. In multiplayer every player needs the
        /// same setting: a PC with a lower one starts the game at the default of 50
        [range(0, 100000), game("the population limit's most", "1200", 1200), vanilla(0)]
        int population_limit_max = 4000;
        /// Civilization powers in skirmishes (The Art of Conquest): there each civilization has a power of its own on
        /// top of its bonuses - Flaming Arrows, Slavery, Crusaders, Cloaking ... (a special unit or building, or an
        /// effect), a custom civilization the one it picked. 0 = random-map games are played without them, every
        /// civilization with its bonuses alone; scenarios and campaigns keep theirs, a saved game what it began with.
        /// In multiplayer every player needs the same setting. 1 = on (original)
        [title("Civilization powers in skirmishes"), target(aoc), vanilla(true)]
        bool skirmish_civ_powers = true;
        /// Map sizes past Gigantic: the game setup's, the multiplayer lobby's and the scenario editor's lists of map sizes
        /// go on with Enormous (300), Colossal (400) and Titanic (500) - Gigantic is 220, a map of 500 is 1000 tiles a
        /// side (Gigantic's 440). The mod's own map types fill them as any size; the game's own types play them with
        /// Gigantic's script, its distances grown with the map and its neutral lands (with their resources) with the
        /// area. In multiplayer every player needs the same setting. 0 = the game's six sizes (original)
        [vanilla(false)]
        bool map_sizes = true;
    }

    class Combat
    {
        /// Ranged attacks lead moving targets: arrows, bullets, cannon balls and catapult stones fly a fixed arc to where
        /// the target stood when they were fired, so a unit walking across the line of fire was almost never hit. They now
        /// aim where the target will be when they come down if it goes straight on (its direction and speed, uphill its
        /// slower pace, x the flight time), for every player.
        /// Homing missiles are unchanged. In multiplayer every player needs the same setting. 1 = on, 0 = off (original)
        [vanilla(false)]
        bool lead_targets = true;
        /// Homing missiles fly towards where the target will be (intercept) instead of where it is (pursuit). Tested
        /// against helicopters: about the same hits and flight times - missiles are 2.5x faster than aircraft and hit
        /// within 1.5 tiles, so plain pursuit rarely misses. 1 = on, 0 = off (original)
        [advanced, vanilla(false)]
        bool lead_missiles = false;
        /// Missile launchers (AA towers, missile troopers, ...) don't all fire at the same target: when the missiles already
        /// on their way will destroy it, a launcher takes another enemy of the same kind in range, or holds its shot.
        /// 1 = on, 0 = off (original)
        [vanilla(false)]
        bool spread_missiles = true;
        /// Bowmen look before every shot: archers, slingers, the pilum and the trebuchet shoot flat, and once a shot
        /// hit a wall in the way they lobbed every shot after it (slower, at 1.5 x their reload) until given a new
        /// order, even with the wall gone. Now they look along the line to the target before each shot: a wall in the
        /// way - the high arc, else flat. In multiplayer every player needs the same setting. 1 = on, 0 = off
        /// (original)
        [vanilla(false)]
        bool lob_each_shot = true;
    }

    class SelectionAndOrders
    {
        /// Big selections: double-click (every unit of that kind on screen) and the selection box took at most 63 units.
        /// 1 = every unit found (what one selection message can't carry goes after it as messages that add to the
        /// selection, as a shift box does) - the game's own messages, an unmodded game in multiplayer carries them out
        /// the same. 0 = the original 63
        [local]
        bool big_selection = true;
        /// The selection's cards at the bottom left: 1 = a card a kind of unit - the number of them on it, the health bar
        /// their average; a left click selects that kind alone, a right click takes it out of the selection. The units
        /// inside a transport or building stay a card each (a click lets that one out). 0 = the original (a card a unit:
        /// a click selects that unit, control-click its kind, a right click takes it out)
        [local]
        bool selection_cards_by_kind = true;
        /// The number of units queued on a production button drawn as the selection's cards draw theirs: at its top left,
        /// sized to the button, on a black drop shadow; a 0 while one is made and none queued (the game showed nothing
        /// then). 0 = the game's
        [local]
        bool queue_numbers = true;
        /// Goal markers: a move order showed the circle at each unit's goal for only the first 15 units of the group (20 in
        /// the other lines and wedges). 1 = every unit's circle, 0 = the original
        [local]
        bool goal_markers = true;
        /// Loading transports (ships, helicopters, trucks): units right-clicked onto a transport are shared out over it and
        /// the other selected transports (each the nearest units it has room for, a ship its own meeting point at the beach; a
        /// yellow circle where each one goes); units without room keep what they did, with one transport too.
        /// 0 = the original (every unit to the clicked transport; those without room are turned back)
        [vanilla(false)]
        bool transport_split = true;
        /// Unloading several transports at one spot: each gets its own tile there (a yellow circle on each). 0 = the original
        /// (one tile for all)
        [vanilla(false)]
        bool transport_unload_spread = true;
        /// Citizens right-clicked onto a silo (Granary), a mine or a forage patch: only as many go as it has free places
        /// (8 fields, 6 at a mine or a patch), the nearest ones, and they leave the selection; the others stay selected
        /// and keep what they did, for the next click. The populate button the same: as many as the building lacks for its
        /// next tier (Settlement 5, Town Center 15; a Capitol takes 50). 0 = the original (all go, those without a place stand beside it)
        [vanilla(false)]
        bool gather_places = true;
        /// Citizens sent to build: one that ends its walk a tile off the building site (pushed off it by the others - five
        /// citizens moved together all head for the same spot) is sent again, up to three times, instead of standing there.
        /// 0 = the original (it stands idle next to the site)
        [vanilla(false)]
        bool build_retry = true;
        /// A unit that picked a building to attack by itself turns on the nearest enemy unit within its range + 4 tiles between
        /// its shots (the original keeps shooting the building while the enemy's soldiers shoot it). Every player's units; an
        /// ordered attack is never changed. 0 = the original
        [advanced, vanilla(false)]
        bool units_first = false;
        enum answer_fire_choice
        {
            /// the original
            game,
            /// every player's units
            all,
            /// the computer players' only
            computers,
        }
        /// An idle soldier shot by an enemy beyond its reply range (a mortar, a sniper, a tower further off than it shoots) goes
        /// for it when it can see it, hurt it and walk there, within 24 tiles (the original stands and is shot):
        [vanilla("game")]
        answer_fire_choice answer_fire = answer_fire_choice.game;
        enum nearest_first_choice
        {
            /// the original
            game,
            /// every player's units
            all,
            /// the computer players' only
            computers,
        }
        /// A unit walking after an enemy it picked by itself turns on the nearest enemy unit within its range + 2 tiles that it
        /// can see and hurt (the original walks through the enemy's lines after its first pick, shot at on the way). An
        /// ordered attack is never changed:
        [advanced, vanilla("game")]
        nearest_first_choice nearest_first = nearest_first_choice.all;
    }

    /// Improved unit movement: the mod's changes to how units move (the routes, turns and collisions below), as one
    /// setting. The keys below count with file and the combinations: improved_unit_movement=file with formation_follow=0
    /// (the ; in front removed) is everything but the marching formations.
    [master]
    class ImprovedUnitMovement
    {
        /// Ship routes: a ship's route planned whole and in straight lines where the water allows (the game's comes in pieces
        /// of 8-18 tiles in the 8 tile directions, so at any other angle it zigzags), off the shallows and the coast.
        /// 0 = the original (the player's and the AI's ships alike)
        [commented("0"), vanilla(false)]
        bool ship_routes = true;
        /// Land routes: the same for land units (and hovercraft) - a route planned whole, straight wherever the ground
        /// between two points is clear, instead of the game's pieces in the 8 tile directions. 0 = the original
        [commented("0"), vanilla(false)]
        bool land_routes = true;
        /// Land route corners (with land routes): each corner of a route moved up to 1.5 tiles away from the buildings,
        /// trees and cliffs it rounds, as far as there is room (through a gap it keeps to the middle), so units don't scrape
        /// every corner on the way. 0 = the corners as the search finds them
        [advanced, commented("0"), vanilla(false)]
        bool land_widen = true;
        /// Shared routes (with ship or land routes): a route planned is kept for a second, and the next unit sent to the same
        /// spot joins it from where it stands instead of planning its own over the whole map - a group sent far asked for a
        /// route per unit, together long enough to make the picture stand. 0 = each unit its own route
        [advanced, commented("0"), vanilla(false)]
        bool share_routes = true;
        /// Route budget (with ship or land routes): the route planning of one simulation step is limited - past it a unit
        /// sent far gets the first part of its route at once and the rest a moment later, so a big army's order doesn't
        /// hold up the picture. 0 = every route planned whole at once
        [advanced, commented("0"), vanilla(false)]
        bool route_budget = true;
        /// Route corridor (with land routes): a long land trip's route is searched only along a coarse route through the
        /// map's walkable cells (who can walk where, gates by who may pass), and a spot no land unit can walk to is known at
        /// once instead of after searching everything reachable - the same routes for a third less work. 0 = every route
        /// searched over the whole map
        [advanced, commented("0"), vanilla(false)]
        bool route_corridor = true;
        /// Ship turns: a ship whose next waypoint lies more than 45 degrees off its bow (a new order while under way, a corner)
        /// turns in an arc at the speed the turn allows, where the circle is free, instead of slowing to a crawl and turning
        /// almost on the spot, steers at a point sliding along its route and sails through shift-queued points. 0 = the original
        [commented("0"), vanilla(false)]
        bool ship_turns = true;
        /// Land turns: land units (and hovercraft) steer at a point sliding along their route instead of at each tile's
        /// centre - the heading no longer jumps at every waypoint - and walk on through shift-queued points. 0 = the original
        [commented("0"), vanilla(false)]
        bool land_turns = true;
        /// Ship collision: ships (and submarines among themselves) are kept apart by their hulls (a capsule along the ship,
        /// its length the game's size) and slide past each other - the overlap undone gently over a few steps, the smaller
        /// ship giving way more, a standing ship of the same player nudged aside - instead of the game's thin-line test, which
        /// lets them pass through each other, halves the speed and jumps them back. 0 = the original
        [commented("0"), vanilla(false)]
        bool ship_collide = true;
        /// Land collision: the same for land units (and hovercraft): circles as big as the game's size for them, pushed
        /// apart gently instead of halved and jumped back, a standing unit of the same player nudged aside; units at work
        /// (gathering, building) walk through others and are walked through. 0 = the original
        [commented("0"), vanilla(false)]
        bool land_collide = true;
        /// Collision slide (with ship collide): a moving ship pressed against another one steers along it instead of into
        /// it, so it points the way it is actually going - before, a ship whose place lay beyond its neighbour kept steering
        /// at it and was pushed along sideways, a fleet sailing one way with some of its ships turned across it. It turns
        /// back to its place once nothing is in the way. 0 = it keeps steering at its place
        [advanced, commented("0"), vanilla(false)]
        bool collide_slide = true;
        /// Ship drift (with formation follow and ship collide): a ship of a marching fleet a little beside its place
        /// drifts sideways into it, slowly, its bow on the fleet's course - before, it steered at its place and back
        /// again for every small correction. Only within about its own length of its place and never onto ground it
        /// can't enter; further off it turns and sails as before. And a ship close to its spot, the spot beside or
        /// behind it, slides there sideways or astern while it turns to its facing, instead of sailing round to it.
        /// 0 = it steers for every correction and reaches a spot bow first only
        [advanced, commented("0"), vanilla(false)]
        bool ship_drift = true;
        /// Formations: a group sent somewhere takes up its formation (line, staggered, wedge, circle - as chosen) laid out
        /// by its units' own sizes around the clicked point, each unit keeping its place in the group (the front ones in front,
        /// the left ones left) - instead of the game's grid, spaced by the largest unit in only 5 columns behind the point, with
        /// units and places paired by distance alone, so a big mixed army spread over half the map. 0 = the original
        /// (its front row on the clicked point, turned by a right-button drag)
        [commented("0"), vanilla(false)]
        bool formations = true;
        /// Formation march (with formations): a group sent somewhere marches at its slowest unit's speed, so riders and
        /// tanks stay with the infantry instead of running ahead. 0 = the original, each at its own speed
        [commented("0"), vanilla(false)]
        bool formation_march = true;
        /// Formation follow (with formations; land units, or ships): a group sent somewhere marches in its formation behind a leader,
        /// each unit keeping its place beside and behind it, a blocked one taking its own way for a while; near the goal each
        /// goes to its own spot. 0 = the original, each on its own route (the formations' places stay)
        [commented("0"), vanilla(false)]
        bool formation_follow = true;
        /// Formation keep facing (with formation follow): a formation standing as it marched, clicked within its own size,
        /// keeps its facing - and re-forms there, every unit to the nearest place of the formation (a re-form in place
        /// always does). 0 = the game's: it turns to face the way from where it stands to the point
        [commented("1"), vanilla(false)]
        bool formation_keep_facing = false;
        /// Formation double click (with formations): a second right-click on the same point within 0.4 seconds sends every
        /// selected unit straight there instead - no formation and no march, each by its own route at its own speed, and
        /// they stand close together round the point. 0 = a second click is the same order again
        [commented("0"), vanilla(false)]
        bool formation_double_click = true;
        /// Formation wheel (with formation follow), in tiles: a formation turns as it stands - told to form where it stands
        /// facing another way, to face another way at its goal, or a shift-queued turn - when the turn moves its outermost
        /// unit no further than this; turned further it forms anew, each unit to the nearest place. A squad of six wheels
        /// right round within 3 tiles, a wedge of a hundred breaks up turning 30 degrees
        [advanced, range(1, 20)]
        int formation_wheel = 3;
        /// Formation catch-up (with formation follow): how fast a unit behind its place in the marching formation may go to
        /// keep it, in percent of its own top speed - all of it within its own size of its place, falling off to its own top
        /// speed at formation_catchup_falloff times that. Also how much the formation slows in a turn (the outermost unit
        /// keeps up within it). 100% = never faster than its own top speed
        [advanced, range(1, 3)]
        factor formation_catchup = 1.25;
        /// Formation catch-up fall-off (with formation follow): how far behind its place, in multiples of its own size, a
        /// unit's catch-up has fallen off to nothing - from there on it walks at its own top speed and the formation slows
        /// for it (formation_wait). 1 = the catch-up only within its own size of its place
        [advanced, range(1, 20)]
        int formation_catchup_falloff = 4;
        /// Formation re-form (with formation follow): how fast a unit may go to take its place when the formation forms -
        /// for 5 seconds after a march begins or it was last in its place (a re-form or a new order on the march), in
        /// percent of its own top speed, fading out; no more than the catch-up it had at that moment (a straggler with
        /// none gets none, and none from rest). 100% = at its own top speed
        [advanced, range(1, 3)]
        factor formation_reform = 1.25;
        /// Formation wait (with formation follow): the formation goes at most this share of a straggler's speed - a unit
        /// fallen behind the formation's rear beyond its catch-up (formation_catchup_falloff times its size) has only its
        /// top speed, so the formation slows to this share of it until the unit is within its catch-up of its place
        /// again; a unit within the formation's body, or one held up, slows it no further than it goes itself, and one
        /// not gaining on its place for 10 seconds (blocked, jostled in a crowd) is given up on. Lower = the formation
        /// waits more for stragglers (tighter, slower), 0% = it stands until they have caught up, 100% = it doesn't slow
        /// below a straggler's speed (the straggler never gains on it)
        [advanced, range(0, 1)]
        factor formation_wait = 1;
        /// Formation narrowing (with formation follow): a marching formation becomes a narrower, deeper column where the
        /// room across its way is less than this share of its width, and spreads out again where the ground opens. Under
        /// 40% of its width the column is always packed tight and files through in order. Higher = it re-forms already
        /// for gaps a little narrower than itself (its units keep the formation's spacing, the ranks are filled anew),
        /// lower = it squeezes through those as it is, the flanks drawn in
        [advanced, range(0.1, 1)]
        factor formation_narrow = 0.4;
        /// Formation wide routes (with formation follow and land routes): a formation's route is chosen for the whole
        /// formation, not for one unit - a gap it must file through counts as the extra way its last unit walks for it,
        /// so a wider gap a little further off is taken instead, a far one is not. Large formations only (about 100
        /// foot soldiers and more): smaller ones lose little in a gap and keep the shortest way
        [advanced, vanilla(false)]
        bool formation_wide_routes = true;
        /// Friendly collision (with land collide / ship collide): two units of one player or of allies push each other off
        /// at this share of their size, so they slip past each other instead of getting stuck (a formation's places stay as
        /// far apart); a standing ally steps aside for a moving unit like one's own. 100% = as any two units
        [advanced, range(0.25, 1)]
        factor friendly_collision = 0.75;
    }

    class AIChatAndPersonalities
    {
        enum chat_choice
        {
            /// none (original)
            off,
            /// the AI says what it decides (attacks, new epoch, extra towers, walls, siege, counter-siege, home guard)
            debug,
            /// also a status line every 5 minutes
            status,
        }
        /// AI chat lines (shown in the game's chat as the AI player), rate-limited per player; ai_debug_chat_seconds = how long a line
        /// stays on screen:
        [vanilla("off")]
        chat_choice ai_debug_chat = chat_choice.off;
        [advanced, range(0, 3600), local]
        int ai_debug_chat_seconds = 15;
        /// AI personalities: copy the mod's folder personalities into this folder (ageofai). Every AI gets one of the personalities in
        /// it (name, favoured colour on random maps, traits for diplomacy, lines for situations of the game - see
        /// personalities\README.md for the format). A saved game finds its personalities again by their names.
        /// ai_lines = 1 the AIs speak their lines, 0 silent; ai_names = 1 they take the personality's name
        [vanilla(false)]
        bool ai_lines = true;
        [vanilla(false)]
        bool ai_names = true;
        /// the personality folder somewhere else (absolute, or relative to the game folder) - for whoever works on the texts:
        /// the game reads them where they are edited, e.g. the mod's repository; empty = personalities in this folder
        [advanced, length(limits.MAX_PATH), commented("_aimod\\config\\personalities"), local]
        string ai_dir = "";
        /// the game's language: the AI voice answers in it, colour names follow it - the texts in personalities are English. Detected from the game (all 12 retail languages:
        /// de, en, fr, es, it, pl, pt-br, ru, ko, zh-cn, zh-tw); set it here if that fails or to choose another, e.g.
        /// language=en
        [length(16), commented("de"), local]
        string language = "";
        /// EXPERIMENTAL: 1 = the personalities' style settings change how they play (earlier/later attacks, army
        /// share, home guard). 0 (default) = every AI plays the same, tested way; personalities only talk and negotiate
        [advanced, vanilla(false)]
        bool ai_style = false;
        /// For whoever writes the texts in personalities (personalities, mod/computer.eeai, mod/prompt.eeai, mod/system.eeai): 1 = every mistake comes
        /// up at once - the files' at startup in a message box, those found while playing (an unknown name in a condition, a
        /// broken expression, a placeholder nobody fills) as a line in the game. 0 (default) = a mistake is only logged
        /// (ageofai_log.csv, # texts:) and that key is skipped - a bad file never stops the game
        [advanced]
        bool strict_parsing = false;
        /// Saved games: the mod's own state (opinions, grudges, who capitulated to whom, pending offers, army accounts)
        /// goes into <save name>.ageofai next to the save and comes back when it is loaded. 0 = off (all of it starts
        /// fresh after loading)
        [advanced]
        bool save_state = true;
        /// a fixed personality for one player slot (file name without .eeai), e.g.:
        [per_player, length(40), commented("temur", "personality_P2")]
        string personality_P = "";
    }

    [advanced, local]
    class ToolsAndDebugging
    {
        /// Remote control for tools (scripts/test/eectl.py, the MCP server scripts/test/ee_mcp.py): a local named pipe that can read
        /// and change the game (peek/poke, spawn units, give resources...). 1 = open, 0 = closed (default). Never in a
        /// multiplayer game - a command on one PC desyncs it. Test runs (ageofai_autotest.ini) always open it
        bool control_pipe = false;
        /// Memory dumps for debugging: 2 files per AI and game in ageofai_dumps (never deleted). 1 = on, 0 = off (default;
        /// test runs always write them)
        bool memory_dumps = false;
        /// When the game crashes: 1 = a box says what happened and offers "Dump and close" (a crash report in ageofai_dumps
        /// to attach to an issue on the project's page, which then opens) or "Close"; the game stays open until then - a
        /// debugger can attach (default); 0 = the game just ends (test runs always 0)
        bool crash_dialog = true;
    }
    /// The log ageofai_log.csv: over 20 MB at the start of a game it becomes ageofai_log.old.csv and a new one starts
}
