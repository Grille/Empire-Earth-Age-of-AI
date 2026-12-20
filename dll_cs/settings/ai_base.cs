// [ai_base]: the computer players, a value per difficulty (g_set_ai[d]): the medium AI plays it as it is
namespace ageofai.settings;

///
/// --------------------------------------------------------------------------------------------
///  AI behaviour. Everything in [ai_base] applies to every difficulty (the medium AI plays it as it is).
///  To set something for the easy or the hard AI only, put the same line into [ai_easy] or [ai_hard] -
///  it wins over [ai_base].
///  Numbers here may be written as small expressions: 35% is 0.35, 2 * 60, min(...) - shares always as
///  shares (navy_share=25%, home_guard_share=35% or 0.35). A value the mod can't read (25 for a share: 2500%)
///  is logged in ageofai_log.csv (# ini:) and the default is used.
/// --------------------------------------------------------------------------------------------
[section(70), title("AI"), all]
class ai_base
{
    /// AoAI enabled: 1 = Age of AI's own AI plays the computer players - their citizens' work, building, research and
    /// epochs, production and the soldiers by territory (default). 0 = the game's own computer player runs, led, vetted
    /// and fed by the mod: the old AI, of the mod's earlier versions, which the keys of the group "Old AI: the game's
    /// own" below tune. With vanilla_compatible the game's own, as without the mod
    [title("AoAI Enabled"), vanilla(false)]
    bool aoai_enabled = true;
    /// Vanilla AI in scenarios: 1 = the game's own computer player plays the computer players of a scenario or a
    /// campaign (a saved one too) whatever aoai_enabled says - a scenario's AI is written for it (its triggers' AI
    /// groups, AI variables, the economy it is given); Age of AI's own AI follows only the AI toggles and military
    /// targets there (default). 0 = aoai_enabled decides there too
    [title("Vanilla AI in Scenarios"), vanilla(true)]
    bool game_ai_scenarios = true;
    /// Skirmish mode: the game's own computer player in a scenario started from the menu plans as in a skirmish game.
    /// The game switches most of its planning off there (it only gathers) - but not in the scenario editor's test play
    /// or a saved game, where the scenario's author saw it play: only while a computer player takes its turn the
    /// game's scenario flag reads off, its triggers and everything else still see a scenario. Only where the game's own
    /// computer player plays (Vanilla AI in scenarios, or aoai_enabled = 0). 0 = the original
    [title("Skirmish Mode"), under("game_ai_scenarios"), vanilla(false)]
    bool scenario_ai = true;
    class EconomyAndEpochs
    {
        /// Resource discount: what the AI pays, in percent of the real price.
        ///   100% = fair (same prices as you), 75% = a quarter cheaper, 50% = half price.
        ///   0    = don't touch it: use the game's "Cheat" setting (scenario editor / data files).
        /// Skirmishes and random maps only: a scenario's and a campaign's computer players keep the Cheat toggle their
        /// maker gave them - many are built on it, some with no economy of their own.
        [range(0, 10), game("the price the AI pays, in percent of the real one (with the game's Cheat toggle)", "100%", 0)]
        share cost_percent = 1;
        /// Damage by difficulty: the game's easy and hard change how hard units hit between humans and computer players -
        /// on easy a human's units hit the computer's 1.4 times as hard and the computer's hit back 0.714 times (two
        /// equal units: the human's wins with half its health left), on hard the reverse; on medium, and between humans
        /// or between computer players, as the units are. Here the factors, per difficulty like every key here:
        ///   damage_to_humans = the computer players' units hitting a human's, damage_to_ais = a human's hitting theirs
        ///   100% = fair (default at every difficulty); the game's own: [ai_easy] 71% and 140%, [ai_hard] 140% and 71%
        [range(0.25, 4), game("how hard the computer's units hit a human's", "easy 71%, medium 100%, hard 140%", -1)]
        factor damage_to_humans = 1;
        [range(0.25, 4), game("how hard a human's units hit the computer's", "easy 140%, medium 100%, hard 71%", -1)]
        factor damage_to_ais = 1;
        enum copper_plan_choice
        {
            /// the original behaviour
            game,
            /// the plan
            on,
            /// experimental: only the next epoch is saved for, and above min_workforce the
            /// citizens keep training - epoch_share of the income goes into an epoch account instead; food_floor
            /// food workers before farms
            next_epoch,
        }
        ///
        /// Early-game economy plan (before farms, which arrive in the Copper Age):
        /// the AI builds up its economy, counts the food it can find, saves for the next epochs,
        /// keeps only a token army and advances as soon as it can pay:
        [advanced]
        copper_plan_choice copper_plan = copper_plan_choice.on;
        [advanced, range(0, 1), commented]
        share epoch_share = 0.4;
        [advanced, commented]
        int food_floor = 18;
        /// share of the starting stock / of all income that may go into the army (0% - 100%)
        [advanced, range(0, 1)]
        share military_start_share = 0.3;
        [advanced, range(0, 1)]
        share military_income_share = 0.4;
        /// from the Copper Age on (farms: food no longer runs out) a player puts most of his income into the army
        [advanced, range(0, 1)]
        share military_income_share_farms = 0.65;
        enum epoch_pacing_choice
        {
            /// the original game: its epoch timer (epoch_min..epoch_max below), and at most one epoch ahead of
            /// the highest human epoch - the timer runs twice as long while ahead, half while behind. [ai_easy] below
            classic,
            /// only the epoch timer, the human players' epochs don't matter
            timer,
            /// as soon as the next epoch can be paid (the AI puts epochs before everything else)
            rush,
            /// never ahead of the highest human epoch: it prepares the next epoch's buildings and advances as soon
            /// as it can pay once a human is ahead (no human in the game: the timer)
            follow,
            /// the epoch timer, and a few minutes after a human reaches an epoch the AI is behind in, it follows
            /// (for now; planned: the AI weighs when the next epoch pays off)
            independent,
        }
        ///
        /// Epoch pacing - when the AI advances to the next epoch. Every mode but timer has the game's catch-up: a human
        /// reaching a new epoch makes every AI behind it try its next epoch a few minutes later (catch_up_ais: after other
        /// computer players too, not only humans; 0 = humans only, as the original). Before the Copper Age the economy plan
        /// (copper_plan) advances as soon as it can pay in every mode (follow: once a human is ahead; classic: one epoch
        /// ahead at most):
        epoch_pacing_choice epoch_pacing = epoch_pacing_choice.independent;
        /// the epoch timer: minutes between epochs (original game: 50 - 70; the game still scales this a little by difficulty)
        [advanced, game("the AI's epoch timer, minutes at least (the game scales it a little by difficulty)", "50", 0)]
        int epoch_min = 50;
        [advanced, game("the AI's epoch timer, minutes at most", "70", 0)]
        int epoch_max = 70;
        /// Population limit of the AIs: 0 = the game limit, the same as yours (the AI at its strongest); 1 = follows the
        /// humans (original): 0.8 x the largest human population + 0.2 x the game limit, x 70% / 90% / 140% (easy / medium /
        /// hard) - the AI grows with you and doesn't flood you with units. Per difficulty: [ai_easy] below sets 1.
        bool pop_follow_human = false;
        /// share of the population cap for citizens (the rest is military), e.g. 60%; 0 = as many as it has work for, the
        /// spare ones into Fortresses when the army needs their room (default)
        [advanced, range(0, 1), game("the AI's share of the population cap for citizens", "45%", 0), commented("0")]
        share citizen_share = 0;
    }

    [advanced]
    class Attacks
    {
        /// the game's answer to a Wonder: its groups sent at an enemy's Wonder, or to defend its own or an ally's (only with
        /// Wonders for victory). Off: it only baited the AI's armies to their death. The mod's own answer plays either way:
        /// its whole force at a Wonder of those about to win by them
        bool wonder_reactions = false;
    }

    class WhatTheAISees
    {
        /// What the AIs know. 0 = everything that stands on ground they have explored, in their sight or not (all there is
        /// with honest_map 0). 1 = honest: an AI knows only what its units (and its allies') see now, remembers what it saw -
        /// buildings until it looks again and they are gone, soldiers for 10 minutes where it saw them - and assumes a quarter
        /// of the army it knows of at a place it hasn't looked at for 3 minutes; a landing's warships look at the beach first.
        /// The memories are saved with the game. (The game's own AI code still sees everything either way - but
        /// honest_intel.)
        bool honest_vision = true;
        /// The map at the start: the game hands a computer player the whole map explored at its first moment - the ground
        /// everywhere, and with it every resource, every site and every building laid on it later, known at once wherever
        /// it is. 1 = the AIs the mod plays (the game's own computer player off) start knowing only what a player in their
        /// place knows: the ground their units have seen, or the whole map when the game's setup reveals it for everyone;
        /// they find the rest by exploring. The game's own computer player (aoai_enabled = 0, scenarios) still gets the map - its
        /// code relies on it. 0 = the map handed over (on by default since 2026-11-22, the player's call)
        bool honest_map = true;
    }

    [advanced]
    class CitizensUnderAttack
    {
        /// ... with militia_estimate: caught by faster soldiers, the citizens fight back only when they would still destroy this
        /// share of the attackers (100% = all of them; 33% had 3 citizens attack a tank 42 times)
        [advanced, range(0, 1), commented]
        share militia_caught_share = 1;
    }

    [advanced]
    class SafetyAndFortresses
    {
        /// Raids the town holds (as a player keeps his citizens working under attack while his towers and soldiers there
        /// beat the raiders before they kill them): a site with enemy soldiers near stays worked while the AI's
        /// soldiers within 10 tiles and its towers covering it beat them by this much on the fight estimate (150% =
        /// clearly, the default - with hurt_seen_short against the cheating game AI, 40 long games a map: Small Islands
        /// won 0 -> 2, lost 36 -> 29, the worker gap -116 -> -62; Large Islands won 11 -> 16; Continental the same). 0 = off
        [advanced, range(0, 5), commented]
        share raid_held = 1.5;
        /// ... and a reserve outside the population limit (units in a fortress don't count): with the map full, idle soldiers
        /// at home go in so training goes on; they come out after losses or when enemies come near. A mask of players
        /// (-1 = all, 0 = off)
        [advanced]
        int bunker_reserve = -1;
        [advanced, range(500, 1000000)]
        int shelve_stock = 5000;
        /// Carriers (the game's computer player off): the fleets get carriers - the Aircraft Carrier from the Navy
        /// Yard on water, the Space Carrier from the Space Dock in space, about one for every seven warships and a new
        /// one only once the others are full - that sail behind the fleet's main group, out of reach of what it
        /// fights, filled with the planes they make. The planes rise at enemy aircraft over the fleet, then at enemy
        /// ships and spaceships within their reach where the enemy's anti-air can't bring the flight down. The
        /// Airports' fighters hunt ships and spaceships too, the Space Age's Planetary Fighters out into space.
        /// 0 = none.
        [advanced]
        bool carriers = true;
        /// The fleet by the sea territory: the fleet's size comes from the AI's waters instead
        /// of from how many enemies live across the water - a warship per this many tiles of every sea territory along
        /// land it holds that borders land or water not its own (a lake inside its own land wants none, a pond two), up
        /// to navy_fleet_pop of the population limit, and all of that share while no land it holds borders land of
        /// others (an island: the sea is its only front); the navy's share of the income follows it, and the ships are
        /// trained at docks on the fleet's sea. 0 = off (the fleet by the map's kind); 300 is the value measured: level
        /// on islands, on Continental 10 warships a player for 40 more units lost in 90 minutes and nothing a game of
        /// AIs can show for them (none of them comes by sea there)
        [advanced, range(0, 5000)]
        int sea_fleet = 300;
    }

    [advanced]
    class SiegeAndTowerRouting
    {
        [advanced, commented]
        int avoid_towers_margin = 6;
    }

    [advanced]
    class Building
    {
        /// Paid upgrades: on reaching an epoch the game's AI got all unit and tower upgrades of that epoch for free, on the
        /// spot. It now researches them at their buildings and pays, like a player; an upgrade the game's AI drops on the way
        /// (its building refused or was lost) is asked for again. 1 = on
        bool paid_upgrades = true;
    }

    [advanced]
    class Navy
    {
        /// The navy's share of the income on island maps (all enemies across the water)
        [advanced, range(0, 1)]
        share navy_share = 0.25;
        enum navy_fleet_choice
        {
            /// the game's own sea groups
            game,
            /// the fleet as described (test stage)
            own,
            /// a big fleet (default): the AI trains warships itself up to navy_fleet_pop of its population limit (the
            /// navy's share of the income rising toward navy_share_max while short), masses them under its towers while
            /// weaker than the enemy fleet (navy_fleet_mass), strikes as one force once stronger, and splits the fleet when
            /// clearly stronger into a home guard, hunters, raiders (fishing boats, coastal citizens and docks), a patrol
            /// on the sea lanes and a landing escort
            big,
        }
        /// Fleet (water maps): the AI leads its warships itself instead of the game's sea groups - it guards its fishing
        /// grounds and home waters, fights enemy ships that come near when it is not weaker, hunts the enemy fleet, its
        /// fishing boats and transports and shells its coast when clearly stronger (retreating at half strength), clears the
        /// sea route of a landing and stays off its beach, and never sails into the reach of known enemy towers, cannons and
        /// artillery. Damaged ships go back to the dock; fishing boats flee to the dock from enemy warships it can't beat:
        navy_fleet_choice navy_fleet = navy_fleet_choice.big;
        /// (navy_fleet=big) the fleet's size as a share of the population limit (15%: 26 warships at a limit of 176)
        [advanced, range(0, 1)]
        share navy_fleet_pop = 0.15;
        /// (navy_fleet=big) the navy's share of the income while the fleet is below that size
        [advanced, range(0, 1)]
        share navy_share_max = 0.5;
    }

    [advanced]
    class WorkersAndResources
    {
        [advanced, commented]
        int food_hunt_range = 15;
        /// Herds kept: before the Copper Age's farms (or all game, when the game ends before them) the hunters take only
        /// grown animals and leave at least this many living ones in each herd - a herd breeds back up to its size while
        /// one of it lives, so the wild food never runs out (12 games from the Stone Age, 1 against 0: food gathered by
        /// minute 60 / 90 / 115 +7% / +11% / +12%, a little less by minute 30). 0 = off (hunted to the last, young ones too)
        [advanced, range(0, 10)]
        int herd_keep = 1;
    }

    [advanced]
    class EconomyPlans
    {
        struct citizen_plan_fields
        {
            /// from the Copper Age the Town Centers keep training citizens up to every mine slot near a drop
            /// site + the food and wood gatherers (not only the game's 45% of the population cap), the new ones
            /// to the mines' empty slots
            bool mine_slots;
            /// food gets the gatherers that pay the citizens still missing
            bool food_pays;
            /// also a Settlement at the home continent's unworked mine
            bool mine_settlement;
            /// citizens before the epoch reserve while the food income pays both
            bool before_reserve;
        }
        /// Citizen production.
        /// Default mine_slots|food_pays (+15-35 workers at 60 min, more on the mines, the base AI with the cheat won 31 of 120
        /// games instead of 45); empty = the game's citizen share. Its parts:
        [advanced, on("mine_slots, food_pays")]
        citizen_plan_fields citizen_plan;
        /// the population cap's share kept for the army when citizen_plan's goal is larger (the home mines always fit);
        /// room on a full map is made whatever it says, while the bank pays for soldiers
        [advanced, range(0, 0.9), commented]
        share citizen_army_share = 0.4;
        struct workforce_plan_fields
        {
            /// the citizens wanted at most what the economy uses (mine slots, food, the wood actually spent,
            /// builders, a margin of cap / 40)
            bool what_is_used;
            /// wood's target at most the wood spent while wood piles, the rest to the mines' slots and the fields
            bool wood_spent;
            /// army_plan's soldiers into the room and more production buildings on every map from a population
            /// cap of workforce_army_cap
            bool army_room;
            /// a soldier refused for gold or iron replaced at once by the most strength per gold + iron while
            /// food or wood pile
            bool replace_refused;
        }
        /// Workforce into army, from the Copper Age.
        /// Empty = off (default): fewer citizens (what_is_used) or 10-20 more soldiers on the large maps (army_room), but no
        /// gain in the fights. Its parts:
        [advanced]
        workforce_plan_fields workforce_plan;
        [advanced, commented]
        int workforce_army_cap = 250;
        struct army_plan_fields
        {
            /// money lying unused for 2 minutes tops up the military account
            bool top_up;
            /// soldiers trained into the population room the citizens don't need, while the account pays
            bool room_soldiers;
            /// one more Barracks / Archery Range / Stable when they train most of the time
            bool more_buildings;
            /// workers from piled-up food to the wood, gold or iron the army lacks
            bool workers_to_metals;
            /// line upgrades only for the lines in use
            bool used_lines;
            /// top_up, room_soldiers and more_buildings only from the epoch army_plan_epoch (the Middle Ages):
            /// before it the extra soldiers died under the enemy's towers (Continental from the Stone Age)
            bool from_epoch;
            /// more_buildings judges the buildings of the kind it trains from alone (an AI training only
            /// cavalry, its stables full and its barracks idle, got no stable more) and, with resources piled
            /// up, may have more of them
            bool per_kind;
        }
        /// Economy into army, from the Copper Age and only with an enemy on the
        /// AI's own continent.
        /// Default top_up|room_soldiers|more_buildings|from_epoch|per_kind: with 39 Continental Large without the cheat the AI
        /// won 61 of 80 games against the base AI instead of 35; per_kind with resources piled up head-to-head soldiers +16,
        /// razed +16 a game; empty = off. Its parts:
        [advanced, on("top_up, room_soldiers, more_buildings, from_epoch, per_kind")]
        army_plan_fields army_plan;
        [advanced, commented]
        int army_plan_epoch = 5;
        [advanced, commented]
        int army_float_keep = 300;
        [advanced, commented]
        int army_float_keep_mineral = 100;
        [advanced, commented]
        int army_mix_food = 500;
        struct metal_plan_fields
        {
            /// a land soldier the game asks for is trained as the one that does most per gold + iron against
            /// the enemy army the AI has seen (the game's counters), when that is 25% better
            bool best_per_metal;
            /// no saving for a unit whose gold or iron won't come within substitute_wait
            bool no_waiting;
            /// (with best_per_metal) food, wood and stone lying unused count little in the price
            bool surplus_cheap;
            /// the fleet's size at most metal_fleet_pct of the enemy warships seen + 6 (at least
            /// metal_fleet_min) instead of 15% of the population cap
            bool fleet_by_enemy;
            /// while the sea is calm the navy account keeps 100 gold and 100 iron at most
            bool calm_navy_cap;
        }
        /// Gold and iron, only from a population cap of metal_cap.
        /// Empty = off (default): on the large island maps fleet_by_enemy (+calm_navy_cap) gave 60-90 more soldiers trained and
        /// more kills - losses without the cheat, but against the cheating base AI the kills - losses fell on two maps;
        /// best_per_metal cost wins on small Continental. Its parts:
        [advanced]
        metal_plan_fields metal_plan;
        [advanced, commented]
        int metal_cap = 250;
        [advanced, commented]
        int metal_fleet_pct = 250;
        [advanced, commented]
        int metal_fleet_min = 20;
    }

    class TheArmy
    {
        /// Strategy plans: every AI picks a plan at the start - balanced, air power, sea power, guarded (anti-air early),
        /// pressure (more of the income into the army), economy first, fortress (towers and walls) or expansion (claims) -
        /// by its personality's leanings (personality = { air_force = 70%, ... }) and by chance, so that no two games
        /// against it go alike; it changes the plan when the fighting shows that what it stands on brings back too little
        /// (planes lost to the enemy's anti-air, a fleet beaten). The plan and the leanings scale the air force's and the
        /// navy's shares, the anti-air built before any aircraft is seen, the army's share of the income, the border
        /// towers and walls and the claims of empty territories. 0 = every AI plays the same shares; on since 2026-11-22
        /// (the player: "there isnt a 'strongest' default ... giving the ai difrent strategy plans makes it less
        /// predictable"; head-to-head against AIs without plans level on three maps)
        bool strategy_plans = true;
        /// The warship the navy trains: the one that adds most to its fleet against the enemy's fleet as it expects it - the
        /// ships it has seen each enemy field and the counters that enemy will train against what it saw of the AI's ships -
        /// for what it costs, when it can pay it now; nothing expected at sea: the navy's mix as before (default off: measured
        /// without a gain over the mix)
        [advanced]
        bool fleet_by_need = false;
        /// While the place where its army meets the enemy lies beyond its bombers' reach - their flight time at their
        /// speed - from every Airport of its: one more Airport by the Town Center, Capitol or Settlement of its nearest
        /// that place, in a territory that has no Airport of its yet, and its aircraft move their base there. 0 =
        /// Airports only by its towns, the backland first; on since 2026-11-27 (the player's call; measured on a huge
        /// map, 20 games: the bombing and the game level with it or without)
        [advanced]
        bool airport_forward = true;
        /// Art of Conquest's Teleporter (the Space Age; one a player): the AI builds one by its base once it holds a
        /// territory far from it or wants soldiers on another land, and sends a load of soldiers through it where it
        /// decides something - to a territory of its under attack, into the middle of its own push, to a land short
        /// of soldiers; no load of a few. 0 = it builds and uses none (as the game's own computer player)
        [advanced]
        bool teleporter = false;
        /// The air force's size: from World War I this share of the AI's military - its land soldiers and aircraft - is
        /// fighters and bombers (fighters at least as many as the enemy aircraft it knows of, else 40% of it: air
        /// fighters against the enemy's aircraft, the rest fighter/bombers), with an Airport for every 15 of them;
        /// trained first while below the share, as the army's other priority orders. 0 = off (air fighters only against
        /// enemy aircraft seen, bombers only for the wing a position needs); 25% on by default since 2026-11-22 (the
        /// player's call; measured level head-to-head)
        [advanced, range(0, 1)]
        share air_force_share = 0.25;
        struct fall_back_fields
        {
            /// a land unit worth fall_back_value (resources) or more below fall_back_hp of its hit points walks to
            /// the nearest own Hospital on its land (fall_back_dist tiles at most), heals there to 90% (4 minutes at
            /// most) and rejoins
            bool hospital;
            /// a land unit in a fight it would lose - the fight estimate with what the AI sees (its fighters, the
            /// enemy's, the enemy towers known) below fall_back_ratio - falls back under the nearest own tower (else
            /// a Hospital, the base), 20 s there, then its attack has it again
            bool tower_cover;
            /// the fleet retreats under its towers instead of to open water, and a warship below half its hit
            /// points breaks off to a dock (one an own tower covers first) until 80%
            bool fleet_cover;
            /// (experimental, off) a unit that broke off from the same attack fall_back_breaks times gives it up
            /// (stays at the cover until that attack is over), a unit in a lost fight with no own cover near falls
            /// back toward home, and an attack most of whose units (fall_back_end) gave up, not winning where it
            /// stands, is called off - the next comes within 5 minutes
            bool give_up;
        }
        /// Fall back to cover, per unit (an attack is never called back).
        /// Default hospital|tower_cover|fleet_cover: against the base AI on six maps (40 games each, both cheats) kills - losses
        /// +2 to +56 a game (one map -5), fewer losses, more soldiers and warships alive; head-to-head +12 to +28. Empty = off.
        /// All four against the default (16 cells, head-to-head): no clear gain, and give_up's call-off can crash the game.
        /// Its parts:
        [advanced, on("hospital, tower_cover, fleet_cover")]
        fall_back_fields fall_back;
        /// 90%, 80% and 40 (nearly every soldier) since 2026-12-20, 50%, 60% and 100 before: one side with them, big
        /// armies (76 minutes of a Renaissance war), kills - losses +45000 resources (se 4000), 400 soldiers further ahead
        [advanced, range(0, 10), commented]
        share fall_back_ratio = 0.9;
        [advanced, range(0, 1), commented]
        share fall_back_hp = 0.8;
        [advanced, commented]
        int fall_back_value = 40;
        [advanced, commented]
        int fall_back_dist = 60;
        [advanced, commented]
        int fall_back_breaks = 2;
        [advanced, range(0, 1), commented]
        share fall_back_end = 0.5;
    }

    class OtherIslands
    {
        struct expand_islands_fields
        {
            /// once the home island's mines are half worked (or from minute 15), a transport takes
            /// expand_citizens citizens and expand_guard soldiers to the nearest free island with mines (no
            /// town, no defence and few buildings of an enemy there), they build a Settlement, two towers and
            /// work the mines; more citizens follow (expand_trips trips in all); given up after 3 losses
            bool outposts;
            /// a barracks there too
            bool barracks;
            /// islands with an ally's buildings count as free
            bool ally_islands;
            /// from expand_minute without waiting for the home mines, its transport before every reserve
            bool early;
            /// the citizens it ships are additional (the citizen plan trains them, wood cutters go first)
            bool extra_citizens;
            /// more islands one after the other, each only once the last holds (expand_max at most, the nearest
            /// to what it holds)
            bool more_islands;
            /// an outpost nearer the enemy than home gets a barracks and two more towers while the AI holds the
            /// sea (no enemy warship seen in its waters for 5 minutes, its warships at least the enemy's it knows)
            bool forward_outpost;
            /// the outpost follows the sea and the army: planned and supplied only while the AI holds the sea
            /// and its army is 1.5 x the enemy's it knows, a guard of 4, four towers, the idle citizens board
            /// first
            bool hold_sea;
            /// the outpost keeps what it claims: a fort round its
            /// nearest mine (a tower at each of the four corners, rebuilt when lost and never given up for want of money, walls
            /// on the three sides away from its drop site), a garrison that grows with the citizens there (one soldier per
            /// three, 8 at least with enemies seen in the last 5 minutes, 12 at most) brought by boats of soldiers only, and an
            /// outpost lost is tried again after 15 minutes, once
            bool fort;
            /// the landing as a player does it: a tower by the landing first, every citizen on it, the guard on to the mines;
            /// the site's tower and the Settlement once it has looked there and found nobody; the transport waits by the shore
            /// and takes them off again when enemies there win before a tower stands (24 games on island maps: level with
            /// the landing without it, fewer outposts lost on a large map)
            bool beachhead;
        }
        /// Outposts on other islands, water maps only; the parts from
        /// early on are for the large maps.
        /// Islands it has hardly looked at are scouted first by the empty transport. Default outposts, extra_citizens,
        /// more_islands, fort, beachhead (beachhead since 2026-11-14; the others 2026-11-13: with the game's own ferrying of citizens kept, soldiers +9 to +19 from epoch 9 on
        /// Small Islands and a large one, level from the start). Empty = off. Earlier, measured against the
        /// base AI (outposts|ally_islands|early|extra_citizens|more_islands and more on Large / Huge maps, unit limit 1500) the
        /// outposts went up from minute 25-30 and the enemy's soldiers on the home island fell, but wins, kills - losses and the
        /// miners at 60 minutes moved both ways between the maps. Against the game's own ferrying of citizens (2026-11-13, in its
        /// place: outposts|extra_citizens|more_islands) level on Small Islands and behind on a large one - an outpost that holds
        /// is worth 10-25 soldiers, one that is lost costs as much, and half are lost. Its parts:
        [on("outposts, extra_citizens, more_islands, fort, beachhead")]
        expand_islands_fields expand_islands;
        [advanced, commented]
        int expand_citizens = 8;
        [advanced, commented]
        int expand_guard = 3;
        [advanced, commented]
        int expand_minute = 8;
        [advanced, commented]
        int expand_trips = 4;
        [advanced, commented]
        int expand_max = 3;
        /// A push across the water has at most this many transports trained for one wave while it waits for room for
        /// its soldiers; then it sets out with what has come, the rest in later waves - the transports trained for a big
        /// wave stood idle after it (the game's computer player off). 0 = no limit
        [advanced, range(0, 20)]
        int push_transport_orders = 0;
        struct towns_fields
        {
            /// a resource town once the mines near its drop sites are full (fewer than 4 free places) and its
            /// army at least the enemy's it knows - the richest explored mine group no other drop site is within 18 tiles
            /// of, none of its own within 32, no enemy building it knows within 22, 32-90 tiles from its base: a Town
            /// Center (a Settlement when it can't pay one) and towers_per_town towers on the enemy's side; towns_citizens
            /// of its nearest citizens (never its miners) build it and then gather at its mines
            bool resource_towns;
            /// the drop site a Settlement, never a Town Center
            bool settlement;
            /// army_plan's next production building goes up in the town nearest the enemy when it is 15+
            /// tiles nearer than the base
            bool forward_production;
            /// a forward base where its army is (its staging point, else its biggest group in the field, just out
            /// of the enemy's reach), 32+ tiles out (its army 0.8 x the enemy's): 8 citizens put up two towers, a Hospital,
            /// a production building, two more towers and a wall in front; then they go back - measured even, off
            bool forward_base;
            /// (with resource_towns) a town at the explored resources nearest to its towns, however far, without
            /// waiting for the home mines to fill - as many as it has the people for (15 workers a town; towns_max doesn't
            /// apply), one going up per 50 workers, only with a surplus (6 spare citizens, twice a Town Center's price in
            /// stock); within 45 tiles of a town where it can, never more than 20 tiles ahead of its front town; 2 towers
            /// and 1 per 4 mines, 5 houses, a wall 60+ tiles out (1v1 huge Continental 120 min, 24 games: 5 towns
            /// founded, even with off)
            bool spread;
            /// (with spread) a scout to unseen land - measured a cost, off
            bool scout;
            /// (with spread) with wood and stone to spare its towns grow (towers, Hospital, Temple, University,
            /// production) - measured worse, off
            bool grow;
            /// a resource town keeps what it claims while its continent isn't fully claimed (an enemy building known on it, or a
            /// mine no drop site is near): at least four towers, on the corners of a square round the mine nearest its drop site, rebuilt up to 8
            /// times and never dropped for want of money, walls on the three sides away from the drop site, and a garrison on foot
            /// (one soldier per three citizens, 3 at least, 8 with enemies seen there in the last 5 minutes, 12 at most, a quarter
            /// of its soldiers over all its towns)
            bool fort;
            /// the force's pushes go for the enemy drop sites it knows beside mines first, and a drop site razed with no other enemy
            /// building it knows near becomes its own town - more resources for it and fewer for the enemy: a drop site and
            /// four towers on the corners of a
            /// square round the mine, walls, rebuilt as a fort's; the force stays until the drop site and two towers stand (4 minutes at most)
            bool take_mines;
            /// a detachment of up to 20 soldiers from those at home, apart from the force, goes for the enemy drop site by a mine
            /// it knows that it beats best and is nearest, six citizens behind it; it clears what else stands within 22 tiles, founds
            /// a town there as take_mines does and stays until its drop site and towers stand, 15 minutes at most; one at a time, 3 minutes apart (not together with take_mines).
            /// Behind the enemy, or with too few at home or no mine it would beat: a hit and run instead, 10 to 12 cavalry (mounted archers
            /// first, trained for it) at the least defended mine no tower it knows covers, no citizens along; they kill the citizens there and
            /// leave; a mine towers cover is asked of the main army
            bool mine_raids;
            /// a new town founded as a player does it: its citizens walk with an escort of 3 soldiers; where they cross into the
            /// site's territory a tower first, every citizen on it, the escort on to the site; once that has been looked at
            /// and nobody is there a tower at the site, then the drop site; home again when enemies by them win before a tower
            /// of theirs stands (24 games on Continental maps: as many towns standing, the drop site a minute and a half
            /// later)
            bool party;
        }
        /// Towns on the home continent, a list of parts (apart by commas or '|'), not before the Copper Age, not with
        /// enemies in its base; empty = none:
        [on("resource_towns, spread, party")]
        towns_fields towns;
        [advanced, range(0, 6), commented]
        int towns_max = 3;
        [advanced, range(1, 12), commented]
        int towns_citizens = 6;
        [advanced, range(0, 7), commented]
        int towers_per_town = 2;
    }

    [advanced]
    class ResearchAndDefence
    {
        /// The game's own walls: the ring around the base its wall manager builds a segment at a time (in practice a stray
        /// piece with a gate) - its builders walk to the front one by one. 0 = off (the mod's AIs build none), 1 = as the game
        [advanced]
        bool game_walls = false;
        /// Walls: does the AI build any. 1 = a closed ring round each of its valuable towns (wherever they stand, the start
        /// not for being the start; only where the wall's price - its stone weighed by how scarce stone is to it - stays
        /// within half of what the town's buildings cost) and the mines worked by it - the shortest wall
        /// that shuts them off from the land around: cliffs, water and the walls that stand close it where they are (a
        /// forest only where walling past it would be much dearer - some units walk through trees), no piece nearer
        /// than 15 steps to its buildings, gates where the ways of its citizens and soldiers cross the line, towers just
        /// inside. Started once enclose_citizens work and the stone for all of it is in the bank, then laid in one go
        /// along the line and kept until its last piece stands; the town grown past a closed ring, a new line further
        /// out and the old ring an inner wall. And, while 1500 stone lie in the bank, a wall along the border between a territory
        /// it holds and land nobody of its side holds, the shortest such border first, a gate in its middle (where none
        /// can stand: one tile left open, two towers beside it). 0 = no walls at all. On since 2026-11-27 (the player's
        /// call: against the AIs the ring rarely closes before the town has grown past it, and the games with it
        /// leaned a little against it, within their noise)
        [advanced]
        bool base_ring = true;
        /// Towers first where the citizens work by the sea (towers defend the resources inland and sink ships on the
        /// coast): on an island map each tower goes to the busiest place of work within a ship's reach of the sea
        /// that has fewer than this many towers by it, near the shore; the usual tower line after those. 0 = off (2 since
        /// 2026-11-30: level in a head-to-head, the player's call)
        [advanced, range(0, 4)]
        int coast_towers = 2;
        /// Forts round the mines (a mine in a small square, a tower at each corner, walls between them, one side open for
        /// the citizens): up to this many, the busiest mines first - those in a ship's reach of the sea or
        /// where citizens were hurt before the others. Towers first, then the walls of the three sides away from the town;
        /// the side towards the town stays open. 0 = off (2 since 2026-11-30: level in a head-to-head, the player's call)
        [advanced, range(0, 6)]
        int site_forts = 2;
        /// With enclose or base_ring: the ring only once the AI has this many citizens, the usual towers before (with
        /// enclose the front walls too) - the economy first (the ring from the start took most of the citizens off
        /// gathering: every Small Islands game lost)
        [advanced, range(0, 400)]
        int enclose_citizens = 40;
        /// With enclose or base_ring: runs of wall (up to 12 pieces each) ordered every 20 s
        [advanced, range(1, 4)]
        int enclose_runs = 1;
        /// With enclose or base_ring: a new run of wall only while fewer than this many ordered stand unfinished - a few builders at a
        /// time, so the ring can start early (0 = no limit)
        [advanced, range(0, 8)]
        int enclose_in_flight = 0;
        /// With enclose, on its own land in the sea: no wall round the coast when at least this many of its tiles lie
        /// beyond a ship's reach of the sea (9 tiles) - room enough to build and work safe without walling itself in
        /// (a small island needs the wall, a large one has safe space inland). 0 = the coast always
        [advanced, range(0, 5000)]
        int enclose_safe_tiles = 200;
        /// tiles from the base centre to the tower line
        [advanced, commented]
        int defence_distance = 10;
        [advanced]
        int aa_ahead_buildings = 3;
        /// Strong anti-air, in place of the counts above: the threat weighed (a bomber counts as 2-3 fighters, an atomic
        /// bomber as 6) from the aircraft seen, the air force it expects of its enemies and, before any are seen, an enemy
        /// in World War I or with an airport; AA buildings, 2 a place and out of one bomb's reach of each other, at its
        /// Town Centers and Airports first, then its drop sites, one more place per 6 of the threat; the rest AA units in
        /// groups that go where aircraft attack, up to an eighth of its unit limit - more AA buildings where it can't
        /// have the units (default off until measured; with the game's computer player off always - the counts
        /// above build through the game's build list, which nobody works then)
        [advanced]
        bool aa_strong = false;
    }

    [advanced]
    class Training
    {
        /// ... but a unit it can train and only can't pay yet is saved for first: this many seconds without a requested
        /// soldier before it trains a substitute (at once with enemy soldiers in its base). 0 = substitute at once
        [advanced]
        int substitute_wait = 90;
        /// The mod's own training orders (AA units, siege, home guard, transports) only up to the room under the population
        /// cap - at the cap they were paid for and stuck in the queue, blocking the AI's own training. A mask of players
        /// (-1 = all, 0 = off)
        [advanced]
        int train_room = -1;
        /// Catch-up after AIs: the game lets an AI behind in the epochs catch up only when a human reaches a new epoch;
        /// with this an AI reaching one does the same for the AIs behind it (their next attempt a few minutes from now,
        /// none with epoch_pacing = timer). 1 = on
        [advanced]
        bool catch_up_ais = true;
        /// Units each finished production building may hold (the one in the making and its queue): the game queued every
        /// request however deep the queues were - 80 soldiers in one building are resources tied up for 40 minutes. A request
        /// is cut to what keeps each producer of the unit at this many; the resources stay free for more production buildings.
        /// 0 = no limit, as the original
        [advanced, range(0, 100)]
        int train_queue = 3;
        /// Experimental: no new citizens while food is short and more than this many (and 15% of all) stand idle - stalled
        /// the growth in tests. 9999 = off (default)
        [advanced, commented]
        int idle_citizen_slack = 9999;
    }

    [advanced]
    class Muster
    {
    }

    class Diplomacy
    {
        /// Answer war: whoever declares war on an AI gets its answer a few seconds later - a revenge attack and a taunt (war
        /// itself is mutual at once; in a scenario, where stances are one way, its own stance turns enemy then, with the stance
        /// line - the original AI has no diplomacy and stays allied). 1 = on
        bool answer_war = true;
        enum stance_lines_choice
        {
            /// none
            none,
            /// only an AI's stance changes towards you, naming it ("<AI> is now your enemy / ally")
            yours,
            /// the game's line for every AI stance change, also between AIs (it doesn't say towards whom)
            all,
        }
        /// Stance lines:
        stance_lines_choice stance_lines = stance_lines_choice.yours;
        /// AI diplomacy: AIs judge peace offers (opinion, power, grudge, tribute - per personality), offer alliances against
        /// a much stronger enemy and may betray a weak ally (disloyal personalities). Not in scenarios or with locked teams.
        /// An offer to you - an alliance, peace, a capitulation - is only a message that the AI would take peace now: it
        /// fights on until you accept, and withdraws the offer once its reason is gone (the common enemy isn't one
        /// any more, it holds its own again) - an alliance also when you leave it unanswered for 5 minutes.
        /// An AI that is clearly losing to an attacker offers
        /// peace and tribute (capitulation; the tribute is paid as far as its stock still has it). A vassal (capitulated,
        /// still allied with its lord) has no diplomacy of its own: it sends peace offers to its lord and makes none
        /// itself - a disloyal, proud one rebels once it is clearly stronger than its lord.
        /// Breaking an alliance costs reputation with every AI (by its loyalty; attacking
        /// one's own vassal x3, right after accepting its capitulation x5). Peace offers are always judged; 0 switches off
        /// only the AIs' own initiative
        bool ai_diplomacy = true;
        /// Alliance blocks (with ai_diplomacy): everyone linked by alliances is one block. Whoever turns on a member splits
        /// the block: every other AI takes a side (the one it capitulated to, else its direct ally, else the one it likes
        /// better - the attacked a bit more) and a traitor betrays the victim's whole block. No peace is forced inside a
        /// block: an AI whose ally is allied with its enemy makes peace with that enemy only when both want it (an AI at
        /// war with you offers it to you); else it thinks worse of the ally each minute and after a while tells it to
        /// choose - the ally leaves the enemy, or the AI leaves the ally. An AI refuses to join a side when it or one of
        /// its allies holds a grudge (a war declared recently, opinion below -30) against a member of it, and names who
        /// stands in the way. A vassal has no say when its lord is part of the deal (it grumbles).
        /// 1 = on, 0 = off (alliances only between two players)
        bool alliance_blocks = true;
        /// Surrender: an AI that has lost all its citizens and can't train new ones (no Town Center or nothing to pay with)
        /// resigns after a minute - or after 3 minutes without citizens in any case - instead of leaving its last buildings
        /// to be hunted down. Not while its army still has half the strength of its strongest enemy; not in scenarios. 1 = on
        bool surrender = true;
        /// The spoils of a resign: a player out of the game is at war with everyone; its land fighters roam in bands, hunting
        /// units and ignoring buildings, and 30 s later its buildings go to those who did 20% or more of the damage it took in
        /// its last 10 minutes, shared by that damage (nobody with 20%: they stay). Not in scenarios. 1 = on
        bool resign_spoils = true;
    }

    class AdvancedTuning
    {
        ///
        /// --- advanced tuning (same for all difficulties) ---
        /// workers the AI grows to before its houses, towers and the army's metal come first (from the
        /// Copper Age: below it the economy first). Citizens before the Copper Age train while all its
        /// workers together cost less than the epochs' food to it, and the food it
        /// has and finds still pays them
        [advanced]
        int min_workforce = 40;
        /// before the Copper Age: citizens on stone, gold and iron only for the epoch costs + this much for the army
        /// (else they sat on 1000 iron while the Stone Age waited for food); -1 = follow the army's demand
        [advanced]
        int mineral_worker_margin = 300;
        /// share of the wild food it has found (berries and herds) the AI counts on gathering
        [advanced, range(0, 1)]
        share wild_food_share = 0.6;
        /// food above the epoch reserve + this amount may always go into the army (no endless hoarding)
        [advanced]
        int hoard_cap = 3000;
        /// the same for stone, gold and iron (hardly any civilian use besides the epoch cost, which is reserved anyway) -
        /// 600 kept ~600 iron lying while the army failed for iron hundreds of times every 5 minutes
        [advanced]
        int hoard_cap_mineral = 200;
        /// from the Copper Age on: minutes before a planned epoch advance in which the AI starts saving
        [advanced]
        int reserve_window_min = 5;
        /// distance (tiles) from the base within which the wild food (berries and herds) counts for the food budget before farms
        [advanced]
        int site_max_distance = 20;
    }

    [advanced, old_ai, title("Old AI: the game's own")]
    class OldAI
    {
        ///
        /// --- Old AI: the game's own --- the game's own computer player as the mod tunes and fixes it (the AI of the mod's
        /// earlier versions). It plays every game with aoai_enabled = 0, and with aoai_enabled = 1 (the default) only in
        /// scenarios and campaigns, while game_ai_scenarios = 1 (the default). Age of AI's own AI never reads these keys
        ///
        /// --- Attacks ---  (remove the ';' to use a line; without it the original value applies)
        /// minutes until the first attack (original 20 - 40)
        [game("minutes until the AI's first attack, at least", "20", 0), commented("20")]
        int first_attack_min = 0;
        [game("minutes until the AI's first attack, at most", "40", 0), commented("40")]
        int first_attack_max = 0;
        /// minutes between regular attack waves (original 14 - 17; the game scales this by difficulty)
        /// suggestion below: fewer but bigger waves - in tests the AIs kept ~20% more workers
        [game("minutes between the AI's attack waves, at least (scaled by difficulty)", "14", 0)]
        int attack_interval_min = 20;
        [game("minutes between the AI's attack waves, at most", "17", 0)]
        int attack_interval_max = 25;
        /// size of an attack group (original: easy 80%, medium 110%, hard computed)
        [range(0, 10), game("the size of the AI's attack groups", "easy 80%, medium 110%, hard computed", 0)]
        share attack_group_percent = 1.5;
        /// chance of an extra, immediate attack - the source of many small, wasted waves:
        ///   on contact with an enemy (original 71%), to take an enemy's resources (original 20%),
        ///   out of revenge when attacked (original 10%). 0% = never.
        [range(0, 1), game("the chance of an extra attack on contact with an enemy", "71%", -1)]
        share attack_on_contact = 0;
        [range(0, 1), game("the chance of an extra attack to take an enemy's resources", "20%", -1)]
        share attack_for_resources = 0;
        [range(-0.01, 1), game("the chance of an extra attack out of revenge", "10%", -1), commented("10%")]
        share attack_revenge = -0.01;
        /// how many of its 9 activities the AI attends to each 30 seconds (citizens, gatherers, research, the building plan,
        /// the epoch's techs, defence, exploring, its attacks, houses): the game takes the first ones that pass its own stock
        /// checks. 0 = the game's own (5), 9 = all that pass
        [range(0, 9), game("how many of its activities the AI attends to each period", "5", 0)]
        int attention_activities = 0;
        /// with fewer buildings than this the game sends every citizen at an enemy (its Bonzai Attack, repeated every 5
        /// minutes). 0 = never, -1 = the game's own (9)
        [range(-1, 999), game("the buildings left under which the AI's citizens make a last all-out attack", "9", -1)]
        int last_stand_buildings = 0;
        /// Idle transports: the game's own order for one more transport ship trains none while this many of the AI's
        /// transports stand empty with nothing to do (seen: an AI with 40 idle transports at minute 176, 250 wood and a
        /// place under the population cap each). The mod's landings and outposts order their own as before. 0 = off
        [advanced, range(0, 50)]
        int idle_transports = 2;
        /// advanced: route cost per tower (a normal step costs 10-14), extra tiles kept from a tower's range,
        /// search radius (tiles) around the original goal for a weak spot
        [advanced, commented]
        int avoid_towers_weight = 2000;
        [advanced, commented]
        int attack_weak_spot_radius = 60;
        struct food_plan_fields
        {
            /// before farms the worker plan counts the food of the citizens the Town Center trains (and the
            /// wood only of real buildings)
            bool count_trained;
            /// gatherers that ended up elsewhere (after a raid, as leftovers on a mine) go back to food while
            /// it is short
            bool back_to_food;
            /// forage at the bush nearest a drop site
            bool forage_near;
            /// hunt every animal near a drop site first (newborns too)
            bool hunt_near;
            /// from the Copper Age no fields while wild food is free
            bool no_fields_wild;
            /// a Settlement by rich wild food far from the town
            bool wild_settlement;
        }
        /// Food.
        /// Default count_trained|back_to_food (the first epoch ~8 minutes earlier, +7-9 workers at minute 30 on Continental);
        /// hunt_near, no_fields_wild, wild_settlement cost workers or fights in the tests. Its parts:
        [advanced, on("count_trained, back_to_food")]
        food_plan_fields food_plan;
        struct mine_fill_fields
        {
            /// from the Copper Age every mine slot near a drop site gets a worker (from piled-up wood, spare
            /// food, idle citizens)
            bool fill_slots;
            /// a Settlement at the home continent's unworked mine
            bool mine_settlement;
            /// mines before wood and food
            bool mines_first;
        }
        /// Mines.
        /// Empty = off (default). All three on the large maps: kills - losses +12 to +80 a game against the base AI, its wins
        /// halved - the gold piled while the wood went short becomes an army before the war; on the small ones the war comes
        /// first and the gold lies unused: Small Islands with the cheat -6 to -7, Continental Stone Age head-to-head -12. Its parts:
        [advanced]
        mine_fill_fields mine_fill;
        struct army_mass_fields
        {
            /// reinforcements for an attack that is out gather at a rally point by the towers and go as a group
            /// (5 together, 3 after 2 minutes)
            bool rally;
            /// the attack waits (10 minutes at most) while the land army is weaker than 1.3 x the strongest
            /// enemy army it knows
            bool wait_stronger;
            /// (with rally) only while that attack fights
            bool only_fighting;
            /// a member of an attack out picks no target more than army_mass_tether (12) tiles from its pack
            bool tether;
            /// a member out far from its pack and idle walks back to it
            bool walk_back;
            /// (with rally) the released reinforcements walk to their attack's pack
            bool to_pack;
            /// (with tether) the tether only for buildings
            bool only_buildings;
        }
        /// The army as one, only with an enemy on the AI's own continent.
        /// Empty = off (default): rally lost fewer soldiers and killed more in head-to-head games and against the base AI
        /// without the cheat, but against the cheating base AI it killed fewer (kills - losses -10) and razed less; tether the
        /// same (kills -14 against the cheat); tether|only_buildings neutral everywhere. Its parts:
        [advanced]
        army_mass_fields army_mass;
        [advanced, commented]
        int army_mass_group = 5;
        [advanced, commented]
        int army_mass_hold = 120;
        [advanced, range(0, 10), commented]
        share army_mass_ratio = 1.3;
        [advanced, commented]
        int army_mass_wait = 10;
        [advanced, commented]
        int army_mass_tether = 12;
        /// The army (with the game's computer player on: the land soldiers one force of the mod's instead of the game's
        /// attack commander's groups): a raid is answered only when the force beats it by this much (a player follows raiders only with soldiers
        /// to spare; 100% = an even fight)
        [advanced, range(1, 5), commented]
        share raid_answer = 1;
        [advanced, range(0, 10), commented]
        share army_stage_go = 1.3;
        /// One target a wave: an attack on a player has no target, so the game splits the wave into squads of about 10 that
        /// each walk their own legs; with this the wave goes to one building of that player the AI has seen, then the next
        /// nearest, all its land squads together. 1 = on (neutral in AI-vs-AI tests: off)
        [advanced]
        bool wave_focus = false;
        struct late_targets_fields
        {
            /// wood gets the workers that close its gap (what the AI wants to build and train - ships too -
            /// beyond its stock) within about 2 minutes, and no more: a pile of wood buys nothing
            bool wood_gap;
            /// surplus workers are moved to wood too
            bool surplus_to_wood;
            /// workers the farms can't take go to stone, gold and iron (the army's metals) instead of piling
            /// wood or food
            bool metals;
            /// while 4000+ food lie beyond the age reserve, farmers move to the metals (fields stand idle; off by
            /// default: a bigger army in a long game, but in AI-only tests the AIs survived less often, 70% vs 78%)
            bool food_to_metals;
            /// when the army's orders fail for gold/iron/stone (more than for food) and food is above its
            /// reserve, farmers move to the metals, 2 every 10 s (back 4 at a time when food runs short) - the
            /// game gives gold and iron 1-6% of the workers next to its phantom food demand (off by default
            /// until tested)
            bool metal_pull;
        }
        /// Wood after the Copper Age: the game's food demand never shrinks, so wood got 1-3 workers and nothing was built.
        /// Default wood_gap|surplus_to_wood|metals, all = every part, empty = none (the original). Its parts:
        [advanced, on("wood_gap, surplus_to_wood, metals")]
        late_targets_fields late_targets;
        /// Home guard: the AI keeps 6 + this many soldiers per age at home (it only trained for its next attack). 0 = off
        int home_guard = 4;
        /// ... and at least this share of its room for soldiers (population cap x (1 - citizen share)) - grows with the cap
        [advanced, range(0, 1)]
        share home_guard_share = 0.35;
        /// Citizen attacks: an AI that can't train soldiers still launched its attacks on time - with citizens, who walked
        /// into the enemy's army and towers. An attack group of at least half citizens is called off. 1 = allowed (original)
        [advanced]
        bool citizen_attacks = false;
        /// Landings (with the game's computer player on - a scenario's, aoai_enabled = 0; with it off the pushes across the
        /// water take their place): the AI plans a landing behind your lines across the sea - the weakest defended beach
        /// next to your buildings, warships ahead, its transports gather and run in together, a bridgehead with towers
        /// and a forward base, then waves. landing_transports = the most transports (the size follows the beach),
        /// landing_citizens = citizens for the forward base, landing_waves = waves after the first.
        /// (tests only: landing, landing_flag, landing_knows_map, landing_trace, transport_log)
        [advanced]
        int landing_transports = 8;
        [advanced]
        int landing_citizens = 10;
        [advanced]
        int landing_waves = 3;
        /// Experimental: a beach too strong for the army it can send is shelled first by a fleet of warships (trained for it,
        /// 4-16), then the landing comes. 0 = off (default)
        [advanced, commented]
        bool landing_bombard = false;
    }
}
