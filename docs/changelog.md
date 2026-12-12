# Changelog

What changed between releases that a player or a modder notices: new features, changed defaults, renamed or removed
settings, fixes of what players ran into, and what an upgrade needs. The topmost section is the release being made;
each release ships this file as `ageofai\changelog.md`. The day-to-day detail is in the commits.

## 0.3 (unreleased)

### The AI

- **Economy:** a Dock's queue holds at most two transports or fishing boats of a kind. A building that can't place
  the unit it made gets its way out cleared - the AI's idle units by it are sent off - and does no research meanwhile.
- A soldier in a close fight finishes it first: the AI no longer pulls it away to a station, a push's point or a
  far-off mortar while an enemy beside it hits it, and one sent at a mortar turns on whoever hits it on the way.
- An AI claims new territories faster: a claim's tower or Barracks no longer waits while the town ring saves its
  stone, a claim refused for its price no longer starts the two minutes' wait for the next one, and a claim whose
  Settlement isn't up yet no longer holds back the next. Its town rings are walled later for it (expansion first).
  In 60-minute Continental games an AI held 4.2 territories instead of 2.8.
- An AI whose mines are all worked full while its citizens want more no longer waits on its town ring, its towers or
  its research for the next mine: a mine's Settlement, the tower a mine across the water needs first and a claim are
  laid at once, a claim needs no soldiers stationed beside it, and one towards a mine doesn't wait for the last. On the
  player's save the AI with free land held 19.5 territories instead of 16 by minute 110, with 93 miners instead of 77.
- An AI's silos get all 8 of their fields: a new one goes where all 8 places round it are free (6 or 7 only where
  there is no such place), and its other buildings stay off a silo's free field places on every land, not only on
  small islands. Fields per silo went from 6.4 to 7.2 - 7.9 in the test games.
- An AI's transports are repaired: one that comes back from a trip below 3/4 of its hit points goes right beside
  the nearest safe dock on its sea and stays until it is nearly whole (the game repairs ships only within some 3
  tiles of a dock; the transports parked further off). A trip takes it only when no other transport is free.
- An AI's empty transports no longer sail into enemy warships on their way to pick up their passengers: a trip
  weighs that way's danger too and takes the free transport with the safest one (or waits), and transports park
  and are repaired at docks out of the enemy's reach where there is one. On the player's save the AIs lost half as
  many transports.
- An AI's town wall no longer keeps a hole of one tile for minutes: a piece the game didn't lay (it lays a run's
  pieces at once and leaves out silently what it can't place or finds no builder for) is laid again within seconds,
  not after 4 minutes. A clearing in a wood that the game takes for a land of its own (nobody walks in there, and
  no wall can be laid on it) is left as the trees around it close it, no longer ordered again and again.
- An AI's soldiers at rest stand in their own territory, out of the reach of enemy towers and of an enemy army they
  would lose to. Before, they could pick open ground across the border as their resting place - across a ford held
  by the player's army - and march through it again and again, losing a dozen each time.
- The strategist hero goes where its soldiers are hurt and attack-moves there, so it looks for the wounded over its
  whole sight, instead of standing back and being sent on every few seconds: it heals about a third of the time
  instead of a fifth.

### Graphics

- A unit behind a building or a tree has its silhouette behind their see-through parts too (leaves, glass).
- A wall piece that runs into a post, a tower or a gate keeps its own size: the half of a next piece carries on into
  it instead of the piece being stretched, so battlements, banners, windows and posts stay evenly spaced (the
  half's cut end closed with the wall's own end face).

### Interface

- A diplomacy screen of the mod's own is being built: what each AI thinks of you, vassals and allies at a glance, a
  chat with each player, treaties made of items. `[general] diplomacy_screen = 1` (advanced, off by default) opens it
  in place of the game's screen from the Diplomacy button, in that screen's look (dark and see-through: the game
  goes on behind it and stays in view; every button and box as high as its buttons). Three columns, each scrolling on
  its own - the mouse wheel over it, or a slim bar beside it while it holds more than fits (drag it, click above or
  below it for a page); the timeline scrolls back through the older lines and stays where you are while new ones
  come. On the left the players - each name in its
  colour (exactly the game's; a too dark colour of a personality's own lifted, its hue kept), a dot before it for the relation of the player selected towards it (green allied, grey neutral, red at
  war), the selected AI's opinion of it as a number (you selected: each AI's opinion of you), (V) after a vassal, a
  star while it proposes something to you. In the middle the conversation with the player selected: under its name
  its civilization, the relation, its lord or vassal and its opinion of you, then one timeline - what it said to you
  and you to it, its words to others you read along, your proposals, its proposals and the answers - and a line to
  write to it alone (Send or Enter), which an AI answers with the language model on; you selected: your relations
  and the tributes running. On the right the items, a click each into your offer: Give resources and Ask for
  resources (a line of 100 - in it the resource to pick, the amount to type and once or each minute for 10
  minutes), peace, an alliance, it becoming your vassal, war on a third player declared by you or by it - grey while
  it can't be, a click says why -, and Declare war (a second click declares it: one-sided, no answer needed). An offer to a computer player is proposed: the AI
  answers by its personality's rules (what the treaty is worth to it, its opinion, its pride after a declaration of
  war, its allies' say) and, when it refuses for the price alone, names the tribute that would do; "What would it
  take?" asks that before proposing and adds it. Nothing is paid before a treaty is accepted (the game's own screen
  took a tribute at once and gave it back on Cancel); a tribute each minute ends when the two go to war or the giver
  hasn't got it. Peace is the neutral stance: no shared sight, no ally's privileges. A treaty proposed to you - by
  another human, or an AI's offer of an alliance, of peace or its capitulation (vassal and tribute) - shows as a card
  over your offer with Accept, Reject and Counter (its items copied into your offer, to change and propose), and a
  system line tells you it came. With the language model deciding (`[llm] llm_decide = 1`) an AI decides your treaty
  itself and answers in its own words in the chat, its rules' verdict (or the price they would ask) as its advisers'
  advice; asked in the chat it may propose a treaty of its own - tributes both ways, peace, an alliance - which waits
  as such a card. No answer from the model: the rules decide as before.
- **Relations go both ways** (not in scenarios): two players are at war, at peace (neutral) or allied, the same for
  both - no more allied on one side and at war on the other. A declaration of war is the war of both at once (the AI
  still answers it with its line and a revenge attack); peace and an alliance take both sides: setting a player
  allied on the game's diplomacy screen asks for it - accepting their offer or proposal if one stands, else proposing
  peace (at war) or an alliance (at peace), which they accept or refuse. Peace an AI makes - its peace offer accepted,
  two AIs of one alliance block - is neutral now, an alliance is a step on top; a war after peace is no betrayal.
- A chat line that reaches one AI alone is that AI's to answer, even when it names another player (it was left
  unanswered with a "can't reach" hint before).

### Fixes

- A crash with the mouse at the top or left edge of the screen: the game saves the pixels under its cursor and doesn't
  clip that rectangle there, and the mod's renderer wrote the row above the screen into memory before the picture's
  (GitHub issue 13).
- An AI no longer mourns a building it took down itself ("That was my favourite building" in peace): the line comes
  only when another player has hit it (GitHub issue 13).
- A game whose exe hasn't the 4 GB flag says so, once a session (`ageofai_config.exe`, the Game page: Allow 4 GB):
  with 2 GB a big map runs out of memory, and NVIDIA's driver finds no room for its shader cache and crashes
  (NvMemMapStorage.dll). A crash's line in the log says how full the memory was.
- A formation told to move a few tiles re-forms on the way: every unit to the nearest place of the selected
  formation, a unit shoved aside or standing off it taken in, instead of each keeping where it stood.
- Where the game draws through its own DirectDraw - `renderer = wrapper`, the fullscreen mode, and NeoEE until now
  (below) - the game no longer crashes in the scenario editor or a game
  (`DX7HRDisplay.dll` / `DX7HRTnLDisplay.dll`): the camera sees at most 50 tiles there (`camera_view_distance`; the
  own renderer keeps its 100), and the ground's polygons have the room the own renderer gives them. Units no longer
  stand for seconds there while the fog around them moves: their smooth movement between the simulation's steps
  (`units_smooth`) needs the own renderer and is off without it (GitHub issue 12).
- NeoEE gets the mod's own renderer (its shadows, water, smooth units, the long view): the `ddraw.dll` (dgVoodoo)
  its exe loads before the mod no longer keeps it off - the game's drawing never reached dgVoodoo anyway.
  dreXmod's HUD shows there too (its players' panel and the buttons' hotkeys: the renderer draws text written with
  GDI and pre-transformed rectangles now). Like everywhere, dreXmod places it for the desktop's resolution: at
  another one in the game it lies off the picture.

### Performance

- Late games with thousands of units run faster (a 217-minute game of 6 AIs: about 7%): the AIs' checks for enemy
  soldiers, their citizens' search for trees and the units' collisions do less work. The games play as before.

### For modders (.eeai files)

- `namespace`, `using` and `class` lines end at the line's end like every other statement: no `;` after them (a
  leftover one is an error, as is a `{ }` after them - they hold the whole file).
- A personality's fields are a C# class's: `name = value` at a class's top is a field, each AI's own (`slights =
  dict<player, int>()`, `conquered = 0`); a type written where the value has none or another (`darling: player?`,
  `ratio: float = 1`); `override name = value` starts a base's field otherwise. What every AI of the class shares is
  `const name = value` (`const recent_minutes = 20`). `let` at a file's top is an error now; inside a function's
  `{ }` it stays.
- `dict<K, V>()`: a dict whose missing keys give V's default (0, false, "", null).
- Where a text's own words come from is written at its top, as a namespace is: `using aoai.situation`
  (`me`, `them`, `enemy`, `lord`, `opinion` ...) and `using aoai.game` (`minutes`, `players_in`,
  `population_limit`, `max_population` - the game's values, `game.minutes` without the line). A file that uses them
  without the line is an error. The count of players still in is `players_in` now (`players` is `game.players`,
  the list).
- Scripts (setup.eeai, test scripts) too: `time` and `player(2)` are the game's (`game.time`, `game.player(2)`), by
  their own names with `using aoai.game` at the file's top, as are `minutes`, `unit(id)`, `timer(...)` and
  `setup(...)`. A script that uses them without the line is an error - the shipped setup.eeai has it.

### License

- Still the GNU GPL v3, now with an additional permission (`LICENSE-EXCEPTION.txt`): the mod may be shipped
  together with Empire Earth, The Art of Conquest or a program built from them, such as OpenEE64, without the GPL
  applying to the game's own code. The mod's own code stays under the GPL, source and all.

## 0.2 (2026-12-09)

### Upgrading from 0.1

- **Use the new `ageofai\ageofai.ini`.** Many settings were renamed, merged or removed (below). An old file still
  loads - a key the mod no longer knows is ignored with a line in the log - but what it says may not mean what it did.
  Most important: `[ai_base] game_ai=0` is now `aoai_enabled=1` (the meaning turned round: 1 = the mod's AI).
- **Personalities written for 0.1 don't load any more**: the format changed (classes, namespaces, case-sensitive
  names - see "For modders"). The shipped ones are updated; `ageofai_check.exe` names what to change in your own.

### The AI

- **Strategy plans:** each AI picks a plan from its personality (balanced, air power, sea power, guarded, pressure,
  economy first) and switches when it is losing.
- **Town walls:** the AI rings its most valuable towns with walls that follow the ground, gates on the roads, and
  finishes what it starts. It locks the gates toward enemies, opens them for its own units, keeps archers behind the
  wall, mends holes and takes down walls that no longer close anything - stubs and lone pieces, never a piece in the
  middle of a standing line. Towers along the coast and small forts by
  its mines are on too.
- **Economy:** farms are paid for before they are laid, builders are the citizens the economy misses least, no more
  than six citizens on one forage patch, citizens trained before an epoch while the workforce is short, a second
  production building sooner, queues spread over more buildings instead of dozens of units in one.
- **Building:** the AI lays its buildings itself (no longer through the game's build queue), keeps out of the reach
  of enemy defences, places buildings where they block the least ground, clears disposable ones when there is no room
  left, and repairs damaged buildings, walls, towers and docks. Temples against earthquakes, Hospitals where the
  fighting is heavy and for the plague's sick.
- **Military:** a balanced army when it knows no counter, one strategist hero with an army (Battle Cry, healing),
  pushes that go out through their own gates, breaches that go for the gate and escort their siege, pushes that wait
  for an overwhelming force (up to 4 to 1) while the AI has room to grow and its army gains on the enemy's and are
  sized by everything the AI knows in the territory they go into (not only round its first building) and that, finding
  more than they can take, wait out of reach for the soldiers they call instead of walking home, bombers
  that stay within their flight time, Airports moved toward the front, anti-air sized to the aircraft it has seen.
  Once it has seen enemy aircraft, mobile anti-air gathers with the soldiers for a push and walks with it, on guard
  by the army (a push's losses to aircraft fell from 60 to 4 a game on a test save). Soldiers no longer chase their
  first target through the enemy's lines: one walking after an enemy it picked itself turns on a nearer one it can
  hurt (every player's units; a clicked target is kept - `nearest_first`). Stalemates are broken by creeping towers forward.
  No more drip-feeding: one push a target - the quiet territories, and those beside the one it goes into, join it with
  their soldiers - and new soldiers no longer walk into a fight in handfuls.
  Soldiers, coastal guns and the strategist hero are trained in the territory where they are wanted - one under
  attack, where a push gathers or its base across the water, a threatened coast, else one short of its soldiers -
  and citizens by the mines and fields nobody works, not where the game picks (often the far end of its land).
- **Navy and space:** carriers with their planes, sea scouting like land scouting, ships that hold station and
  finish what they start (a carrier no longer sails off after each arrival to be called back), warships stuck in a
  pocket of water leave the fleet. Art of Conquest: space is a sea to the AI (Space Docks, transports, turrets, spaceships), the 15th epoch and its techs, Robotic Farms.
- **Art of Conquest's Teleporter** (`teleporter`, off: not measured yet): the AI builds its one and sends a
  load of soldiers through it where it decides something - a territory under attack, its own push, a land short of them.
- **Diplomacy:** an ally counts as its own side only once trusted - how soon by its caution, later after a betrayal.
  Personalities' titles change with the game (Chieftain - King - General). AI-to-AI chat is readable in godview.

### Map Generator

- A new random map type, **Age of AI**, with an Options dialog (in the game setup and the scenario editor) and a
  live preview: layouts (Twin Continents, Pangea, A New World, Donut, Archipelago, Landlocked, Lakeland; in Art of
  Conquest Two Planets with moons), climate and biomes, mountains, plateaus, hills, rivers with fords
  and deltas, fjords, lakes, oases, swamps, forests by climate, resources, animals (on the alien planet too) and teams
  together. Every start is checked to be playable, and gets all of its own resources: what finds no room in their
  ring is piled beside its Capitol. A continent is one land on foot: no ridge or forest walls a part of it off.
- **Starts:** a Capitol; a built town (a Granary amid its farms, a production building of each kind, a Temple, a
  Hospital, a University, a Settlement and two towers at every mine, the Capitol's Houses, a Canine Scout, the citizens
  at work - its buildings packed as the AI packs them, no way cut, nothing shut in); nomads; landfall from
  a transport offshore; in Art of Conquest planetfall from space. Up to 100 starting citizens. An AI without a town -
  nomads, a landing, or every town lost - explores its land and founds one where it is worth it; AIs that want the
  same place fight for it.
- Map sizes past Gigantic: Enormous, Colossal and Titanic (`[general] map_sizes`).

### Graphics

- Glass and crystals drawn see-through in the right order; water tinted by depth, with refraction and soft
  waterlines; sharper shadows up close; fog that fades distant land into the sky; terrain borders blended by height.
- Menus at the screen's resolution, without switching the display.
- A CRT look for the scaled picture (`[display] scaling = crt`).
- Wrecks: floats break, rotors stop, broken ships keep flooding, wrecks come to rest instead of sliding.
- Art of Conquest's space: lit cliffs, stars below the map, energy fields on space walls, the overlay over space in
  front of a cliff no longer hidden by it.
- The AI overlay (`[display] overlay`) stays readable on big maps: no label over another, less of it the further
  out the camera is, empty lines gone, borders of unheld territories only close up; drawn sharp near and far (no
  coarse band one camera step away) and up to the water's moving surface; each AI's heroes marked with a star.
- Trees in fog take the sky's gradient and the hour's colour, not one fog colour from when they were loaded.
- Shaders are cached (`ageofai\shaders\`): no stall in the first frames. Without Direct3D 11 the game says why it
  closes and what to set instead.

### Camera and interface

- Free camera turn in play with the ^ / ` key, wheel zoom toward the mouse at any zoom, a smoother camera over rough
  ground, the camera can go under water (`camera_above_water=1` keeps it above), a followed unit stays followed.
- **Selection cards by kind:** one card per unit type with a count and the average health; left click keeps that
  type, right click removes it. Production queues show their numbers the same way.
- **Godview shows a unit's orders:** with one unit selected, a line to each of its orders - green a move, orange an
  attack-move, red an attack, yellow gathering or repairing, blue anything else (a power cast, loading, unloading);
  also while the game is paused.
- A wall dragged onto the end of your own wall shows as placeable, no longer red.
- Faults the mod catches and gets round are shown on screen once and kept in `ageofai\ageofai_notices.txt` - send
  that file with a bug report.
- The mod's on-screen words in draft French, Spanish, Italian, Brazilian Portuguese, Polish and Russian.
- Art of Conquest: civilization powers can be switched off for skirmishes (`skirmish_civ_powers`).
- `ageofai_config.exe`: the main switches at the top, keys greyed while `vanilla_compatible` overrides them, decimal
  numbers.

### Scenario editor

- Free camera turn, F2 view cycling, paint strokes show at once, no scroll stalls; the terrain palette is on by
  default.

### Multiplayer

- Still blocked by default (`multiplayer=1` on every PC to try it). The host's Start now waits until every PC has
  the same mod build, personalities and settings and names what differs; a PC that differs gets a "Host's settings"
  button in the lobby. Age of AI map options are sent to every PC.
- `[general] vanilla_compatible=1`: the game plays as the original (its AI, no simulation changes, its map types),
  only what this PC sees stays - for playing with players who don't have the mod. Not tried against one yet.

### OpenEE64

- A first test build: Age of AI also builds as a native mod of OpenEE64 (Empire Earth rebuilt from source as a
  64-bit program; the mod's module for Windows, Linux and macOS), its AI, random map and patch settings on OpenEE64's
  Mods page, the host's personalities on every PC ([openee64.md](openee64.md)). Not part of this zip.

### Fixes

- Crashes: loading a save made during a fight or one where a gate dies, quitting a long skirmish, after hours of play,
  a foundation whose tech is missing, an attack called off during a capitulation, a wreck off the map, Random Map after
  the editor changed the resolution, several in the scenario editor, the music thread, Art of Conquest started while
  Empire Earth runs, a dying unit drawn while the game steps (in big fights, often within the first hour), the whole
  map's screenshot (Shift/Ctrl+F9) with the camera zoomed out past the game's furthest on a big map, saving a game
  where a citizen's build order had lost its building (the game closed without a word), the overlay on an Art of
  Conquest space map with the camera far out over the map's edge.
- A render hang about a minute into a skirmish; camera scrolling with the mod's renderer; a cursor stuck after a menu;
  lines and leftovers in menu panels; selection and orders after switching players in godview.
- Ships no longer stall in straits, stack on one point or slide in place at icebergs; ships correct small errors
  sideways instead of turning (`ship_drift`); animals no longer circle; a unit given its own order leaves its
  formation. A fleet given a new order while sailing goes on at its speed instead of slowing almost to a stop first.
- Animals no longer gather into ever bigger crowds at one spot, often by the map's edge: a herd kept the map area
  of the last animal that joined it and, standing elsewhere, refused its own young - each became a herd of its own
  that bred up again, a new one at every birth (82 deer in 16 herds after two hours; `herd_area`).
- Scenarios and campaigns: their computer players keep the Cheat toggle and prices their maker gave them -
  `cost_percent` switched every scenario AI's cheat off, and many are built on it, some with no economy at all.
  `cost_percent` is for skirmishes and random maps.
- Art of Conquest no longer stops at the start when the original game's folder moved; a crash where the ground under
  bent objects changed; the Robotic Farm no longer goes onto any hill; the prophet's Meteor Storm button no longer
  covers Hurricane.
- A building of yours put up where an AI had laid a foundation takes the foundation up quietly - it vanishes and the
  AI gets back what it paid - instead of destroying it with a notice on the screen.
- The AI's strategist hero no longer stands still for the rest of the game after a Battle Cry when the game finds no
  place for it to step back to. After a cast the AI's prophets and heroes are no longer handed to the game's own AI,
  which walked them off or left them standing.
- An AI looking for its first town by sea (Landfall, Planetfall, every town lost) explores the water beyond the lands
  it knows, no longer lands at a narrow strait or again and again at one shore, gives up a shore it can't unload at,
  and in a loaded save goes on with its search instead of forgetting it.
- The AI's strategist hero goes with its army where it is largest near it - a push rather than the trainees at home -
  instead of walking across the map to the biggest group, and no longer turns back and forth between groups.
- The AI's strategist hero no longer fights: it heals on its way where no enemy is near and walks past enemies
  otherwise, and an attack no longer takes it along to the front.
- The AI's strategist hero stays with the fight: each fight it broke off and each order after a Battle Cry left its old
  move queued under the new one, and it walked back to those old places one after another while the fight went on.
  It also stands behind its soldiers, out of the enemy's reach, instead of in the melee (on a test save it lost less
  than half the hit points and died 2 times instead of 7). A new one is trained at the Town Center or Capitol nearest
  the fight, not where the game picks (often home, the other end of the map).
- The AI's siege in an attack stays with the main body of its soldiers - it stood halfway between the fight and the
  soldiers still at home. An attack that has spread out gathers before it goes on, and the AI's soldiers stand on
  guard instead of aggressive: they no longer chase across the territory.
- An AI army that has cleared a territory and holds it until its tower stands waits there in one loose formation,
  no longer crowded onto the tower's place: its builders couldn't reach the tower.
- An AI whose town stands between the arms of a river no longer takes that strip for an island and walls it in along
  both banks, fords and all, with its gates onto the water: its citizens couldn't get out to work.
- An AI that came in on a Space Transport (Planetfall) counts the lands across space as within its reach before it
  can build a Space Dock: it claims, settles and ferries its citizens there with the transport it has, instead of
  waiting on a home land with nothing to work.
- An AI with no gatherers at work - after a sea or space start, a lost town, or in a loaded save - could lay no
  building at all once it had given its transport an order: the game kept the transport selected for it and allowed
  buildings only where that transport could go, and the AI's first Town Center found "no room" at every place.
- An AI without stone at home settles the mines across the water: each waited for a tower first, paid in stone it
  never had. A mine with no room for a Settlement beside it (hilly ground) no longer holds up every other mine - it
  waits its turn, and gold or iron takes a Settlement a few tiles off. On the player's game where an AI had sat on
  13000 food and 8000 wood for 50 minutes with 20 soldiers, it now settled the next island and had 40 - 50.
- An AI answering siege weapons sends the whole force it judged enough against their escort, not five at a time
  that ran into the escort one group after another.

### Performance

- Trees kept on the graphics card in chunks (also in the editor and with tens of thousands in view); cheaper drawing
  zoomed out, also on Titanic maps; no lag spikes from stranded citizens; faster map generation.

### Settings

- **Renamed:** `[ai_base] game_ai=0` -> `aoai_enabled=1` (turned round); `[general] scenario_ai` -> `[ai_base]
  scenario_ai`; `[display] smooth_scaling` -> `scaling = nearest | linear | crt`; `[patches] wall_slopes` ->
  `improved_walls` (with `wall_skirts` and `wall_build_preview` of their own).
- **New defaults:** town walls (`base_ring=1`), coast towers and site forts (`coast_towers=2`, `site_forts=2`), the
  editor's terrain palette.
- **The old AI's keys** (the game's own computer player as the mod tunes it - it plays with `aoai_enabled=0` and in
  scenarios) are a group of their own, "Old AI: the game's own"; `ageofai_config.exe` says on each that the mod's AI
  never reads it, and greys them out where the old AI plays nowhere (`game_ai_scenarios=0`).
- **Removed:** about 150 of `[ai_base]`'s on/off switches. What they switched is now either always on (it measured
  better) or gone (it measured worse, or belonged to the game's own AI, which the mod's AI no longer uses).
- **New:** a `[random_map]` section (the map generator), `vanilla_compatible`, `map_sizes`, `selection_cards_by_kind`,
  `queue_numbers`, `skirmish_civ_powers`, camera keys (`camera_free_turn`, `camera_above_water`, `camera_focus_stays`,
  `camera_epic_angle`), display keys (`scaling`, `water_depth_tint`, `unit_transparency`, `menus_sharp`, the CRT
  look's), AI keys (`strategy_plans`, `carriers`, `airport_forward`).

### For modders (.eeai files)

- Personalities are classes: `class name : computer;` with `override` and `merge` for a base's records;
  `include()` and `register_personality()` are gone.
- Namespaces: `using aoai.unitkinds;` for unit groups, the words are `aoai.word`; a file sees only its own names,
  its includes' and its bases'.
- Names are case-sensitive (`true`, not `TRUE`; `kind.`, `color.`, `resource.`, `epoch.` exactly).
- A record's `key =` is data read once, `key =>` is worked out each time (lines, title, civilization, priorities);
  the wrong one is an error. Titles and civilizations are worked out again every 10 s.
- `class`, `abstract`, `override`, `merge`, `namespace` and `using` are reserved words.

## 0.1 (2026-11-22)

The first release: a single DLL for Empire Earth 1.04 (GOG, Steam Gold Edition, NeoEE) and The Art of Conquest, the
game's own files untouched.

- **The mod's own computer player** in place of the game's: fair prices, no damage bonus at any difficulty, and it
  knows only what it has scouted. It works the map by territories (a Settlement and a tower by every mine, soldiers
  where they are needed), gathers where it is safe, farms, researches and goes up the epochs at a sensible pace,
  pushes when it is winning and pulls back when it isn't, brings siege, priests and prophets. Scenarios and
  campaigns keep the game's own AI, which their triggers are written for (`game_ai_scenarios`).
- **Diplomacy and personalities:** the AIs answer declarations of war, make peace and alliances, capitulate and
  sometimes betray, and remember it across save and load. Each has a personality in a plain text file and talks in
  its own voice; optionally a language model on your own PC to chat with them.
- **The picture:** windowed and borderless mode through the mod's own Direct3D 11 renderer, with shadows and smoothed
  edges; a smoother camera that zooms out further; day and night in skirmishes and random maps, the game's own cycle
  that only scenarios could switch on (`skirmish_day_night`).
- **Big armies:** a population limit far beyond 1200, selections of more than 63 units, no objects blinking in big
  fights, 4 GB of memory for the game.
- **Movement:** straighter routes, units that turn and collide properly, formations that hold together, transports
  that share out their load.
- **More:** walls that follow the ground, a scenario editor at high resolutions, more sound channels, and
  `ageofai_config.exe` with every setting and its explanation in one window.
