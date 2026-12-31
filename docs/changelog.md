# Changelog

What changed between releases that a player or a modder notices: new features, changed defaults, renamed or removed
settings, fixes of what players ran into, and what an upgrade needs. The topmost section is the release being made;
each release ships this file as `ageofai\changelog.md`. The day-to-day detail is in the commits.

## 0.4 (not released yet)

### Diplomacy

- **Peace between others:** you can ask a computer player for peace with someone it is at war with: "Peace with" on the
  diplomacy screen, beside "War" and "Leave alliance". Add a tribute to win it over, or a threat ("or else war"); you can
  also offer your own peace with a friend of theirs for a price. It takes both: when the one you asked agrees, the
  other is asked at once. If that one refuses, you learn how far off it is, sometimes with a counter-offer, and the
  first one's word stands for 5 minutes in which you can come to terms with it. Nothing is paid before both agree. The peace is between
  those two alone; a vassal leaves it to its lord. A computer player thinks better of whoever ended a war it was losing,
  and worse of whoever breaks a peace it made; if someone breaks one you made within 30 minutes, you are told.
- **Computer players make peace between others:** one that is at war with neither can end a war for a friend who is losing it,
  or offer one of the two peace for a fee, once the war has lasted 20 minutes. Whoever doesn't want the peace gets
  something for it from the other side, and for a friend the one in the middle may add to it. You get such proposals too,
  on the diplomacy screen, at most one in 15 minutes, and only when the other side would agree; nothing is paid before
  the peace is made. No answer within 3 minutes, or refusing to buy, costs you nothing; turning down a plea for a friend
  costs a little goodwill.
- **A vassalage needs no peace beside it:** a computer player you were at war with refused a vassalage that came with
  resources either way ("no trade with an enemy") unless you added peace. A vassalage ends the war by itself, so it now
  counts as peace there; and peace or an alliance added beside it no longer changes the answer (they used to make it
  more willing).
- **A beaten computer player gives up in time:** it used to offer its surrender only with the enemy at its main town, or when many
  times weaker counting all its buildings, and so lost its land town by town for half an hour. Now it also counts as beaten once the enemies
  on its built-up land outnumber the soldiers it has left, and the more of its army is gone, the less superiority it
  holds out against. Proud ones still fight on longer.
- **A vassal rebels only with real backing:** a vassal counted everyone at war with its lord as help for a rebellion -
  even an enemy it hated, against whom it was fighting too, being its lord's vassal. It would rebel, find itself at war
  with both and capitulate a minute later. Now only those it could ally with count. And a computer player no longer
  offers an alliance to someone it has just declared war on: it waits as long as its pride makes it wait for peace after
  a declaration against itself.
- **A fallen vassal is no traitor:** a player who is out is set at war with everyone (so its last soldiers can roam).
  The computer players took that for a war it declared: a lord counted its beaten vassal's fall as a betrayal, thought far
  worse of it and called it a traitor ("Poor Sir Gunther. Traitors so rarely age well."), and its allies spoke of it as of
  a fallen enemy. Now nobody counts it, and allies and lords say their line for a fallen friend.
- **A vassal's vassal is yours too:** when a computer player with a vassal of its own became your vassal, that vassal's
  wars already followed yours, but towards you it was just a neighbour at peace: it warned you off its land, could
  claim your mines, and your victory waited for it. Now it is your vassal's vassal: at peace with you (no alliance - if
  your vassal breaks away, it goes along), shown teal on the diplomacy screen ("Your vassal's vassal" and whose), with no
  claims or warnings between you, and it gives up with the others when you claim victory. A lord defends it too, and
  can't declare war on it: it goes where its own lord goes.
- **The relationship in one click:** on the diplomacy screen the relation is coloured (allied green, neutral yellow,
  at war red, lord purple, vassal teal), and how a computer player sees you (protector, friend, rival, prey ...) is an
  underlined word in the colour of its opinion of you, from red to green. Click it to see the whole relationship where
  the talk was: why it sees you so, every reason for its opinion, a mine of yours it claims, an ultimatum's time left,
  and whom it is allied with, at peace with and at war with. Click it again, or any button, for the talk. The header
  no longer shows "friendly" and the reasons.
- **Honest hint on a threat:** a computer player that shrugs off your threat no longer says that it makes it waver.
- **Words and deeds together:** with a language model on, a computer player's offer, threat or declaration of war used to
  reach you seconds before its own words for it. Now it writes the words first and acts as they appear, if it still can;
  the same goes for the answers it gives by its rules. If the model fails or takes too long, the ready-made line comes with the
  deed. In multiplayer nothing waits.
- **For personalities:** the value `attitude.mediate` (what a request from them adds to the will for peace), the `memory`
  kinds `mediated` and `broke_mediated`, the lines `accept_mediation` and `refuse_mediation` (`{enemy}` the other side).
  For making peace between others: the deed `me.settle_war(p, q)` (`me.settle_war(p, q, true)` for a fee), the values
  `attitude.peacemaker_<role>`, `sell_peace` and `peace_fee`, the rule `make_peace_between()`, the lines
  `ask_peace_for_friend`, `sell_peace` and `arrange_peace`.
- **Computer players speak of their own age:** they talked of horses, swords, masons and mercenaries from the Stone Age to space. Now the
  words of all fifteen go with the age they are in - clubs and hunters, riders and swords, tanks and rifles, war
  machines - and the big moments (greeting, war, attack ...) have lines of their own for prehistory, the world wars and
  the future. Before there is writing, Livia paints her little book on the walls of a cave. With a language model on, every computer player is told what the
  world of its age looks like.
- **No more world peace for nothing:** computer players made peace with everyone they had not fought for 10 minutes, you
  included, and next to nothing ever ended it. Now they look at the land: the less of it is left free, the more a
  neighbour that holds it is in their way, and the aggressive ones soonest. They offer such a neighbour less peace, and
  end one over it - with a demand, an army gathering at the border or a war, as before. One that wants land of someone too
  strong for it no longer gives up: it looks for a partner first, you too ("offers an alliance against ..."), and allies go to
  war beside each other. One that is busy with another war still makes peace on the other side.
- **No vassal for nothing:** a computer player that offered its protection, or demanded that a beaten enemy become its vassal,
  took it for free when the other wouldn't pay. The strongest collected everyone who was under attack that way, and
  their wars were over. Now a share of the income belongs to it: who won't pay it stays on its own. Only one the lord
  really likes gets its protection for nothing, and a greedy lord is harder to please. A computer player that surrenders offers
  a quarter of what it gathers from then on as well, beside the tribute, to you too.
- **Vassals judge their lord by what they get:** a computer player that serves you or another grumbled by the time it
  served and the share it paid, whatever happened to it. Now it counts what it loses: citizens, buildings and land. A lord who keeps his vassals safe is resented half as much as before;
  one who lets them bleed soon hears about it, and may lose them.
- **Vassals ask for supplies:** a computer player that became a vassal often had no mine left and nobody who wanted its food
  and wood, and stayed in the same epoch for the rest of the game. Now it asks its lord for what the next epoch lacks. A
  computer player promises what it can spare - more to a vassal it likes, less if it is greedy - and pays it from a quarter
  of what it gathers. As its lord you get the request on
  the diplomacy screen, with 3 minutes to answer: it never asks for more than would leave you as much of it as it has, and
  again after 10 minutes at the earliest, later if you refused. Helping it earns its goodwill, a refusal costs some. As a vassal
  you can ask your lord too: propose a treaty in which only your lord gives.
- **For personalities:** `me.ask_supplies(lord)`, `me.supply_wait` (the minutes my own mines need for what I lack),
  `attitude.supplies` (what a vassal's request is worth to me as its lord), the rule `would_ask_supplies()`, the lines `ask_supplies`,
  `they_refuse_supplies`, `send_supplies` and `refuse_supplies`.
- **Vassals ask to work your mines:** a computer player that became your vassal and has no mine left asks for one of yours
  that none of your citizens works. You get the request on the diplomacy screen, a flare shows the mine, and you have 3
  minutes to answer. If you allow it, it puts one Settlement beside that mine and nothing else on your land. Send citizens of
  your own there and its people leave at once; if yours stay for a few minutes, it takes its Settlement down as well.
  Computer players as lords lend a mine when they have places to spare and don't dislike their vassal.
- **For personalities:** `me.ask_mine(lord)`, `me.mines_short`, `attitude.mining_rights`, the rule `would_ask_mine()`, the lines
  `ask_mine`, `they_grant_mine`, `they_refuse_mine`, `leave_mine`, and the lord's `grant_mine` and `refuse_mine`.
- **Ideologies:** each computer player believes in something - order, freedom, faith or progress - and judges by it what players do
  to each other, not only what they do to it. Take a vassal, and those who believe in order may respect you for it, while
  those of freedom hold it against you; faith resents betrayal and slaughtered citizens and admires mercy and Wonders; progress
  likes trade and brokered peace and dislikes whoever breaks one. Computer players that resent the same player look for each other
  as allies and may go to war over it. It counts for you and for the computer players alike, as
  far as they have met both sides. No points for believing the same: only deeds count, they fade, and a war or a betrayal weighs
  more. Click how a computer player sees you on the diplomacy screen to read its ideology and the deed that counts most. One that
  believes in freedom demands no vassals itself. A game saved before this needs `> persona reload` in the chat once.
- **For personalities:** `ideology`, `ideologies`, the record `judge` (what a deed is worth by ideology), the `memory` kind `ideals`,
  `me.ideology`, `me.ideals(p)`, and the rules `grievance(p)`, `shared_grievance(q, p)` and `quarrel(p)`.
- **For personalities:** `me.unprotected` (how badly a vassal's lord protects it), `attitude.forgo_share` and
  `attitude.surrender_share`.
- **For personalities:** the relation `me.hemmed_by(p)` (the share of the land round its own that p holds), the values
  `attitude.land_<role>` (a war over land) and `attitude.join_<role>` (siding against someone), the rules `hunger(p)`, `odds(p)`, `seek_partner()` and `join_wars()`;
  `me.offer_alliance(p, against)` now also works against one it is still at peace with.
- **For personalities:** the names `prehistoric`, `modern`, `motorized` and `future`, the function `by_age(...)` and words made with it
  (`{sword}`, `{ride}` ...): README.md "The age's words". `character` is now written `character => "..."` and can hold
  `{words}`; `character = ` is told as a mistake.

### Computer players

- **Defending together:** a computer player weighs an attack on its land before it goes out to meet it. Against an army
  that would beat it, its soldiers gather among its towers, fight there whoever comes, and go out all together once
  they are clearly the stronger; they used to walk one by one into the middle of the enemy, straight from the Barracks.
  Against a large early army of archers and horsemen it has about three quarters more soldiers left after an hour, and kills somewhat fewer.
- **Saving up for soldiers:** a computer player too short of food for any soldier now saves up for one; it used to order
  none at all. It saves for the one that does best against the soldiers its enemy fields: no more Spearmen against archers
  when a Maceman costs the same.
- **Remembering a siege:** a computer player holding out behind its towers keeps count of the besiegers it lost sight of. It
  used to go out against the dozen it could see and meet all of them.
- **Soldiers pick their fights:** a computer player's archers step back behind their own infantry or horsemen when a
  Maceman or Horseman gets close, and its melee turns on whoever is at its archers. Melee with nobody in reach goes for
  the enemy's archers or joins a fight that is on, whichever enemy it beats best, instead of running out one by one to
  meet attackers who come anyway; it no longer chases archers that step back, nor follows a target into the reach of
  enemy towers. Soldiers that have an enemy in reach are left to fight it. A mixed army before its town keeps more of
  its soldiers and leaves fewer of the attackers.
- **Barracks, Archery Range and Bowmen first:** from the Copper Age a computer player now builds its first Archery Range
  right after its first Barracks, before a Temple, a Hospital or a University it has to save for, and its first
  soldiers and Bowmen no longer wait for the wood of those. The Range stands 15 to 35 minutes sooner, there are
  about half as many soldiers again at minute 40, and it trains Bowmen early where it had next to none - at the
  same growth. It also builds the Range while its town is under attack and holds. On maps of islands the order is
  the same as before.
- **Wood for its first buildings, metal when it can be spent:** from the Copper Age a computer player moved its wood cutters to the
  gold and iron mines once it had 40 citizens, even while its University and first Barracks waited for wood - the metal lay
  unused and the first soldiers came late. Now it cuts the wood for its first military building first, and the gold and iron it
  puts by grows with the buildings that can spend it: ten of the dearest soldier as before, but only from five such buildings
  on. From the Copper Age the first one stands about ten minutes sooner, and on Continental maps the army after an hour is
  worth almost twice as much.
- **A Barracks in time when attacked early:** a computer player whose land is overrun before it has a production
  building now puts citizens on what that building lacks at once (wood for a Barracks), and trains soldiers even
  while its economy is still small. Before, an early army of Bowmen and Horsemen met only towers and armed citizens: the
  first Barracks often came 20 to 40 minutes into the game.
- **Fighting back when its land is overrun:** a computer player losing its land kept its gold and iron for the next epoch,
  a hero and warships, and refused nearly every soldier with over 1000 gold in the bank. Now its soldiers come first while the enemies in its
  land outnumber all it has. With no finished Town Center or Capitol left to research an epoch in it no longer saves for
  one, and it builds its next town on land of its that is quiet, not by a mine where the enemy stands.
- **Loading a game no longer confuses the economy:** after loading a save, computer players counted most of their citizens twice,
  for many minutes. The game itself listed them both at work and without work.
- **Bombers know where to strike:** the computer players' bombers hit what hurts: Airports, production buildings and towns at
  mines count for more than their price, and they pick places within their reach. They no longer fear fighters everywhere: only round the
  enemy's Airports they know of, and as strong as those really proved to be. The Library of Alexandria, which shows every enemy
  building, used to make their bombers stay at home; now it is a real help to them.
- **Missile subs that fire:** computer players' Tridents and Tritons gave up every target near an enemy tower at once, so they sailed
  about and destroyed next to nothing. Now they fire from beyond the towers' reach, bring down one target before the next,
  the whole group at the same one, and the computer player buys more of them the more enemy buildings it knows near the sea.
- **Brighter colours:** the 15 personalities' colours stand out from each other and from the ground: Temur red, Tomyris
  turquoise, Arslan green, Livia crimson, Lucius blue, Hedda orange, Vauban lilac, Benedict gold, Amalia pink, Marco sky
  blue, Brann lime, Sigrun white, Gunther violet, Tomoe coral, Zheng jade. Many were brown, olive or dull before. A computer player
  whose colour is close to yours or another's now takes a different one, not just when it is exactly the same.
- **No more crowds at one building site:** when a citizen's build order was cut short - the way blocked, enemies near -, the
  game sent another one, however many were there already. A tower nobody could start took over 1000 of a computer
  player's 1187 citizens that way and brought its economy to a stop. Now two are enough, and a crowd in an older save
  goes back to work.
- **Builders can get there:** computer players sent citizens to building sites they could not walk to, behind another player's
  wall or a shut gate. Now only a citizen with a way there goes. When none has one, nobody is sent, and a site not begun
  that stays cut off for 3 minutes is given up and its price returned.
- **No stampede from a single ship:** when enemy units came near a computer player's workplace, every citizen there went
  home at once, however few the enemies were. Two or three ships off the shore sent over 400 woodcutters home, and most
  still stood idle a minute later. Now only as many leave as those enemies can hurt, the nearest first; more follow
  while the enemies stay.
- **No fear of scout dogs:** a Canine Scout has no attack, but computer players took it for a soldier: in the early
  epochs their citizens left their work and hid behind a tower, their own scouts turned back, and their towns and outposts saw an
  enemy force. Now they carry on.
- **Allies share one town wall:** when the towns of two allies stand close together, both computer players now plan one
  wall round both towns and build on each other's pieces. Before, each walled its own town, and the two walls ran
  across each other between the buildings. An ally of only a few minutes is still walled off, halfway between the towns,
  until they trust each other. Walls that already stand stay.
- **No wall mazes where towns have grown into each other:** buildings that stand among another player's (within 8
  tiles of them, towers aside) now count as the border. The town wall goes round the rest of the town, halfway towards
  the neighbour, and leaves the border outside. Before, a computer player tried to wall them in too, while keeping
  halfway to every building of the neighbour's, so its wall wound round each house, and the neighbour's wound
  between them. A town that is nearly all border gets no wall.
- **Trespassing at peace:** a computer player at peace with you (not allied) now holds it against you when your
  soldiers stand on its land or your buildings go up there: the diplomacy screen lists it as "trespassed on its land".
  This fades again, but enough of it can end the peace. Its land means territory it holds more firmly than you, outside
  your own towns. In turn, computer players now keep off the land of anyone they are at peace with: no houses, fields,
  Settlements or soldiers' posts there, and no foundations next to that player's Town Centers and Settlements, as
  before only for allies. Personalities: a new `memory` kind, `trespass`. A saved game keeps its personalities, which
  don't know it yet: they count it fully until `persona reload`.
- **A guard for trespassers:** soldiers of a player at peace who stay on a computer player's land for more than a
  minute and a half, rather than marching through, now draw a guard: the computer player brings as many soldiers as
  they are, and one more, and posts them between them and its town. No attack while the peace holds; they go back to
  their posts a minute after the trespassers leave.
- **Friendly fire has consequences you hear about:** a computer player that isn't at war with you - your ally, your
  vassal, your lord or one at peace with you - now tells you when your weapons kill its people. Three soldiers may have
  been a mistake: it asks you to hold your fire. Two citizens or a building are not: it accuses you of it (a farm
  field or a piece of wall alone may be a stray shell). What it lost
  to you now counts apart for soldiers, citizens and buildings, each with a limit of its own, and citizens and
  buildings weigh more on its opinion of you, in a war as well. Personalities: the new lines `protest_friendly_fire`,
  `protest_killed_citizens` and `protest_destroyed_building`; the `memory` kind `losses` is now `lost_soldiers`,
  `lost_citizens` and `lost_buildings`.
- **Computer players can scheme:** one that means to turn on a neighbour it is at peace with may now prepare in secret
  instead of threatening. Its army gathers on its own side of your border, towers and a Barracks can go up there, and
  when it feels strong enough - often after 5 to 10 minutes - it breaks the peace and strikes. Its soldiers there are the
  sign, and it has an excuse for them. Strengthen that border or win it over, and it drops the plan without a word;
  conquerors like Temur can't be won over with gifts. The less loyal it is, the more often it schemes. Only over land.
  Personalities: the value `attitude.scheme`, the deed `me.scheme(p)`, `me.scheme_minutes(p)`,
  `me.scheme_off_minutes(p)`, the line `excuse_buildup`.
- **Friends warn you:** a computer player that likes you tells you when it has seen another one gather an army against you in
  secret, and a flare on your minimap shows where. It has to see the soldiers itself, so a friend or an ally near that
  border is worth having. The more loyal it is, the sooner it speaks; it stays silent about anyone it likes better than you.
  Personalities: the values `attitude.warn_<role>`, the deed `me.warn_of(p, q)`, the line `warn_of_buildup`.
- **Leave my land, or it's war:** a computer player now tells you when your soldiers stay on its land for two
  minutes or your buildings go up there, at most every 15 minutes. If you keep trespassing until it weighs heavily,
  it gives you an ultimatum: leave within three minutes, or war. The diplomacy screen shows the time left. Leave, and
  the peace holds. Stay, and it declares war, unless it was bluffing. Personalities: the new lines `warn_trespass` and
  `threaten_over_trespass`.
- **Through their own gates:** since 0.3 the mod's route planner looked at every player's gates as if it were the
  first player, so for the others their own gates counted as shut. Their units' trips through them were left to the
  game's own, plainer routes. Now each player's units go by their own gates.

### Combat

- **Shots at units walking uphill:** archers, catapults and others aim ahead of a moving target by its speed. A unit
  walking uphill slows down and speeds up all the time, and they went by its speed at the moment of the shot, so arrows
  came down before or behind it. Now they go by its real pace on the slope. Whoever turns or stops after the shot
  still dodges it. This holds for every player (`lead_targets`).

### Graphics

- **Wrecks and remains are saved:** loading a save brought back none of the mod's wrecks and remains. Gone were the
  ships going down, broken or whole, with their masts, the aircraft falling or burnt out, the tanks lying with their
  turrets blown off, and the dead lying on after the game itself lets them go. Now they go into the save's `.ageofai` file
  and come back where they were. Each one goes on from where the save left it: a sinking ship sinks on, and the dead
  sink into the ground when their time is up. A save gets about 2.4 KB bigger for each wreck.
- **Lights stay on their aircraft:** the blinking lights of aircraft, ships and buildings were moved only with each of the
  game's steps, while the aircraft glided on smoothly between them: the lights fell behind and jumped to catch up. They
  are now drawn where the aircraft is drawn, turning and banking with it.

### Performance

- **The interface keeps up in huge late games:** with thousands of units, the game's turns took up to 2 seconds and followed
  one another without a gap. Selecting units, buttons, orders and even the pause key waited for them, so the game could
  hardly be played. Now a turn makes way for the interface between two units, and a click or an order goes in before
  the next turn. The game's simulation plays the same.
- **Shorter turns in big games:** units sent to a spot nearby that they can't reach (closed in by buildings, walls,
  cliffs or water) searched thousands of tiles for a way before giving up, dozens of times a second in a late game.
  Now the map of what land joins what turns such a trip down at once, as it already did for long ones, and the unit
  goes to the nearest spot it can reach as before. On a 264-minute game with 5 computer players the route searches cost
  a fifth of what they did, and the game ran 15% faster.
- **Units' own AI costs less in big games:** a unit sent somewhere it can't walk to still asks the game's own route
  search, which takes it as close as it can get. That search looked as far as it would
  for a reachable target, thousands of times a minute in a late game. Now it looks only as far as the game itself does
  for a target on another landmass: the units' own AI costs a quarter less on a 264-minute game with 5 computer players.
- **Woodcutters no longer pick trees they can't reach:** the computer players sent citizens by the dozen to a tree on
  the edge of a clearing inside a forest, a few steps away through the trees. Each one found no way in and was sent
  there again. Now a citizen gets only a tree or a mine with a free tile it can walk to. On a 264-minute game with 5
  computer players the game ran about 30% faster, and the AIs gathered as much as before.
- **Orders no longer wait minutes in a slow game:** the game gives a slow PC fewer steps a second, but never fewer
  than 15. A huge late game that can't manage that many piled up steps it still had to work through, and every order,
  even the pause, waited behind them: two minutes in a 290-minute game. Now no new steps are handed out until the
  last ones are done: such a game runs slower than the speed set, and orders are carried out at once.

### Fixes

- **A handover keeps your peaces:** `> handover` gave the computer player that takes your seat an alliance with everyone you
  were at peace with, so nobody could go to war with anybody. It is at peace with them now.
- **No crash when quitting from the scenario editor:** Alt+F4 or Exit while the scenario editor was open could crash the
  game, because it tore down its connection while the editor still used it. It now waits for the editor to let go.
- **No war with yourself:** a computer player that lost units to its own ally or lord took them for losses in a war and
  could complain to you about "your war with" yourself. Only what its enemies kill counts now.
- **Citizens no longer stand in each other at work:** since 0.3 citizens walk through one another on their way to work,
  so hunters don't get stuck. But they also stopped on the same spot at a tree, a mine or a carcass, two or more in
  one another. Now each one that has arrived steps aside until it has room, as close to its work as before. In a
  loaded game those already standing in each other part too. Builders and repairers too: each steps aside on its
  own spot by the building.
- **Hunters don't leave meat lying:** with many citizens on one animal, those who found no free spot at the meat stopped
  beside it. They then took up the spots themselves, so clicking the meat again didn't help either and it rotted. Now
  they keep working on it as long as there is food left and no other animal is near.
- **A script's `spawn` over the map's edge:** a building that a script put down with a part of its ground past the map's edge
  crashed the game later, when it was repaired or destroyed. `spawn` refuses such a place now.
- **No towers on a neighbour's land in peace:** computer players took the buildings of a neighbour at peace for an enemy's,
  and their idle citizens put towers beside them, even on the neighbour's own land. Now only an enemy's count.
- **Formation spots moved off buildings stay behind the front, close together:** where buildings, trees or water take
  part of a formation's place, the soldiers whose spots lie there get others. Those could lie ahead of the point you
  sent the formation to, before the arrow you drag for its facing, and they stood a tile apart. Now none is placed
  further forward than the formation's front row, and they stand as close as the rest of the formation, beside and
  behind it.

- **Male and female citizens share one card:** with citizens selected, the cards at the bottom left showed the men
  and the women as two kinds, each with its own number, though they are one unit. Now they are one card with all
  of them counted, and a click on it keeps (left) or drops (right) all of them.

- **Citizens sent to populate no longer end up standing before the building:** the game's movement sometimes gives a
  walk up, at a crowded door or when it finds no way: a citizen sent into a Settlement, a Town Center or a Granary
  then stood there for good, and the building stayed one or two short. Since the populate button sends only as many
  as the building lacks, each one lost left a place empty. Such a citizen is now sent again, a few times if need be,
  unless you have selected it again or given it another order.

### Interface

- **Citizens onto a silo, a mine or a forage patch, only as many as it has work for:** right-clicking one with a crowd of
  citizens sent all of them, and those without a field or a place stood about beside it. Now only as many go as there are
  free places (8 fields at a silo, 6 at a mine or a forage patch), the nearest ones, and they leave your selection. The
  rest stay selected and keep what they were doing, so you can click the next one, and the next, until nobody is
  left. Citizens still walking there count too. The populate button works the same way: only as many go in as the
  building still lacks for its next tier (a Settlement 5, a Town Center 15; a Capitol takes up to 50). `gather_places = 0` in ageofai.ini brings back the original.
- **Double right-click sends everyone straight there:** sometimes a formation is more in the way than a help. A second
  right-click on the same point within 0.4 seconds now sends every selected unit there without one: no march and no
  waiting for each other, each unit takes its own route at its own speed, and they end in a block round the point,
  the fastest furthest in. A single click, a drag and shift-clicks are formations as before.
  `formation_double_click = 0` in ageofai.ini turns it off.

### For modders (.eeai files)

- **Long unit names work in scripts:** a dotted name such as `unit.a_helicopterxprt12_chinook_transport_12` was cut
  off after 39 characters, `unit.` included, and the rest was told as "not a script". The longest of the game's
  identifiers (the Chinook's, the Middle Ages' and Byzantine battleships') could not be named. Now each part of a
  dotted name may have 39 characters, and a longer one is told as "a name over 39 characters".

## 0.3 (2026-12-22)

### Upgrading from 0.2

- **Your `ageofai\ageofai.ini` still works:** no setting was renamed or removed, and one your file doesn't name plays at
  its new default. The new file only lists the new settings too. If you set `fall_back_ratio`, `fall_back_hp` or
  `fall_back_value` yourself, their defaults have changed (soldiers leave a losing fight sooner).
- **For the new diplomacy screen** set `diplomacy_screen=1` in a file from 0.2: that file has the old default, the game's
  screen, written in it.
- **The personalities have the names of their characters now.** Where you name one (`personality_P2=`, `persona.` in a
  script): `fuchs` is `livia`, `eroberer` `temur`, `baumeister` `hedda`, `haendler` `benedict`, `hitzkopf` `brann`,
  `ritter` `gunther`.
- **Personalities and scripts written for 0.2 need changes** (see "For modders"); the shipped ones are updated, and
  `ageofai_check.exe` names what to change in your own.
- **Saved games of 0.2 load** and go on with the new personalities. What computer players thought of each other goes on
  as one sum, "earlier".

### The AI

- **Computer players pay for their epochs.** They got every epoch for nothing: Empire Earth never charges a computer
  player for one, and the mod had kept that without noticing. They now pay what you pay, save the true price - in a
  Standard game they had counted on less than half of it - and the Age of AI variant's epoch cost counts for them too.
  Researching an epoch takes them as long as it takes you; the game gave them half the time.
- **Food first before the Copper Age.** Computer players starting in the Prehistoric or Stone Age now settle at the
  berries and herds on their own side of the map before they build a Temple, a Barracks or Settlements at mines, and
  their citizens work that ground too. With room to expand (4 of them on a gigantic map) they reached the Copper Age 3
  to 4 minutes sooner in tests, with an eighth more citizens after an hour; on crowded maps it changes little.
- **As many citizens as there is work for.** Computer players stopped at 45% of their population limit in citizens,
  the game's own rule, with half the limit unused and mines standing empty. They now go on while there is work, and put
  citizens into Fortresses when the army needs the room. Where no Fortress can be built, they train an extra citizen
  only if it earns its food back twice before the limit is reached. In tests on gigantic maps their income after two
  hours was 30 to 40% higher; against computer players without it they had 35 to 110% more soldiers at the end. Expect
  a stronger opponent in long games. A `citizen_share` you set in `ageofai.ini` still holds.
- **Miners stay at the mines.** Each time a computer player's food ran low, it called most of its miners to its
  fields, and sent them back a minute later. Fields now only get the citizens the food needs, and none from a mine.
  Citizens change jobs half as often.
- **Mines before wood, and gold and iron in the bank.** From the Copper Age on computer players fill their gold and
  iron mines before they cut wood, and no longer take the miners away as soon as some metal lies in the bank: they save
  up to ten of the dearest soldier they can train, so they can buy several expensive units at once.
- **Citizens make room for the army.** At a full population computer players put citizens into Fortresses for as long as
  they can pay for soldiers. Before, they stopped once soldiers, ships and priests together had 40% of the limit.
- **Spare food becomes Capitols by the mines.** Citizens inside a Town Center or Capitol raise what its miners bring,
  by up to double. A bug kept computer players from ever sending more than the first five into a Town Center; their
  food piled up instead. They now fill the ones beside worked mines: 6 to 9 Capitols after two and a half hours on a
  gigantic map, where they had one, and fewer citizens at work for the same or more gold and iron.
- **Soldiers get out of a losing fight sooner, and nearly all of them heal.** A soldier now breaks off as soon as the
  fight around it tips against its side, not only when the enemy is twice as strong, and walks to a Hospital at 80% of
  its hit points instead of 40%, where half of those sent were hit again on the way and died; cheap soldiers do too,
  not only those worth 100 resources or more. In long tests
  computer players with this lost a fifth fewer units and won more of their attacks. Expect armies that keep their
  strength. (`fall_back_ratio`, `fall_back_hp`, `fall_back_value` in `ageofai.ini`.)
- **Anti-air that moves, and no longer stands in blocks.** Computer players put their anti-air guns well apart - one
  bomb took a whole block before - and at their Airports too. Two guns a town are the base; beyond that they rely on
  mobile anti-air, which stands in groups of about four between the towns and drives to wherever aircraft attack. Guns
  fill in where units can't: no Tank Factory, little room in the population, no food or iron, or bombers already there
  and the factory too slow. In tests against waves of 30 bombers they lost a quarter fewer citizens.
- **Computer players scout with a balloon.** Once an enemy has reached World War I, each keeps one observation balloon
  over the enemies' land, out of reach of the anti-air it knows. So it finds your airports and bombers while they are
  still being built up, and has anti-air ready before the first raid: in tests, half as many citizens killed by bombs.
  Shoot the balloon down, and the next one takes 3 minutes or longer. On an unexplored map the balloon comes as soon as
  the Hot Air Balloon can be trained, and explores: on large maps the AI knew half again as many mines after 40
  minutes. Its fighters now also scout enemy land it hasn't seen; before, a gun that might be there kept them home.
  A personality's `priorities` has the new row `scout`.
- **Computer players expand earlier.** Their first Settlements at mines no longer wait until the research is paid, and
  they claim free land from 20 citizens on instead of 40. On large land maps from a later age they have about a tenth
  more citizens after 25 minutes and a tenth more income after 30.
- **Computer players build a bigger army.** They bought attack, hit point and range improvements for a unit type as soon
  as they had one soldier of it, and spent more on them than on soldiers for 50 minutes. Now an improvement waits until
  enough units of the type are there to be worth its price. In tests they had half again as many soldiers after 50
  minutes, and about a quarter more land after 100, than computer players without the change.
- **Spare citizens go into Town Centers sooner, missing ones stay out.** Citizens inside a Town Center raise what the mines
  beside it bring. Computer players sent them in only from 10,000 food in the bank on, and then even while they were
  short of workers. Now as many go in as their spare food can replace, once no workers are missing. On Small Islands they
  have about 30% more citizens after 90 minutes; elsewhere it makes no difference.
- **Computer players see only what is in their sight again.** They saw everything an enemy had on ground they had ever
  explored, with nobody there - since they start on an unexplored map, and from the first enemy unit on ground they
  didn't know. Now they have to look, and remember what they saw. In tests their land and economy stay the same, their
  armies fight more and are about a tenth smaller.
- **Computer players remember every enemy they have seen.** They remembered 1,024 units and buildings each, and in long
  games forgot the oldest. What an allied unit or a Library of Alexandria shows them counts as looked at too.
- **Computer players build Wonders.** First the ones that help them: a Temple of Zeus once their army is big enough for
  its healing to pay, a Coliseum at the population limit. And where the game can be won by Wonders, the rest of them at
  once when they think their army can hold them for the 30 minutes: you are told as each is begun, as with a player's,
  and have until the countdown ends to bring one down. They save for them: soldiers, towers and walls wait for what
  the price still lacks. In long games on the player's save, undecided after 260 minutes before, the AI that built
  Wonders won all 8 at minute 220 to 250. A personality's `priorities` has the new row `wonder`. Who doesn't want
  such a victory plays with "Wonders for victory" off.
- **Computer players answer Wonders.** When a rival side is one Wonder short of the "Wonders for victory", they warn it
  and aim their attacks at one of its Wonders. Once its countdown runs they go for that Wonder with their whole army,
  bombers included, from 15 minutes left with whoever can walk; a computer player at peace with that side declares war
  on it, and those who would lose together offer each other peace. They guard their own side's Wonders the same way.
  With the way open their cavalry leaves the fight and rides past everything at the Wonder itself. In tests the stronger
  side stopped the countdown in 9 of 16 games (without the ride in none of 6); a weaker one still can't. Across the
  water the whole army now sails at once, on up to 48 transports (16 before), and risks more the less time is left:
  before, a few transports sailed and the rest waited for a safer sea until the countdown was over.
  They bring rams: a few to a Wonder that stands open, a dozen where they have seen it walled in, and the rams go for the
  wall in their way and then the Wonder. In tests against Wonders behind a closed wall with towers, a strong enough army
  stopped the countdown in 12 of 14 games, most after 10 minutes; an outnumbered one still fails there.
  Its Prophets go along: a few earthquakes bring a Wonder down, if no Temple of its owner stands by it. Outnumbered at
  Wonders behind a wall, without a Temple near, computer players stopped the countdown in 12 of 32 games, before in none
  of 10. So keep a Temple beside your Wonders: theirs mostly have one. Prophets cross the water with the army, too.
- Computer players no longer take an enemy's closed gate for an open way: they look for another way or break through.
- Computer players no longer forget a mine after a saved game is loaded: where a building laid close by had left a steep
  edge under the mine, they neither mined it nor fought over it again for the rest of the game.
- An AI no longer marches its citizens into the army they are fleeing from: when its town is being lost they go to a
  safe drop site only by a way on foot the enemy doesn't reach, look ahead as they walk, and without such a way keep
  out of the enemy's reach and work on where they can. Replayed from the player's save with 40 archers by the town,
  the AI went from 127 citizens to 116 and back to 129 in eight minutes; before it was left with 48.
- Citizens no longer walk in circles while an enemy army stands in their town: they were sent back every 40 seconds
  to the very trees, animals or fields they had just fled from, and others on food searches past the enemy. Work near
  the enemy or behind it is no longer handed out meanwhile, and those who flee go to the nearest safe drop site.
  Replayed from the player's save with 90 archers in the town, 112 of the AI's 150 citizens worked on instead of 60.
- An AI with 3,000 food or more in the bank no longer sends citizens out to look for food.
- Computer players reckon with their civilization's prices: a discount or surcharge on a unit or a building was not in
  what they saved for and judged a price by - a Temple at 191 wood and 42 stone was saved for at 225 and 50.
- Computer players offer trades that fit the other's stock: of what they can spare they offer what the other has
  least of, and another computer player that refuses is offered their other spare resources in turn. You only get an
  offer that evens out your stock - after it you still have at least as much of what you give as of what you get - so
  no more offers of your last gold for wood you have plenty of.
- Computer players trade for the last units of their next epoch: one that lacks only a little of one resource for it
  asks the others for just that, and pays with anything it doesn't need for the epoch. Two AIs on the player's save
  stood before the Copper Age for over 40 minutes, one 60 iron short, the other 26 gold; now they swap and both
  advance within five minutes.
- Ships find their way round a coast: in a busy game a ship's first stretch of route could lead into a bay that only
  pointed at its target, and it went the whole way round from there. A transport still under way is no longer
  told to put its passengers off where it is. On the player's save 2 trips of three AIs ran out of time in 55
  minutes instead of 17, and one AI that had landed nobody now does.
- Fishing boats with no fish left no longer lie by the docks: up to 24 of an AI's go exploring - the water round its
  docks, then other coasts, then the open sea - and patrol when all of it is known. Where they find fish they go back
  to fishing. On the player's save an AI with 45 idle boats had them all at work again within ten minutes.
- **Diplomacy - claims on mines:** once the free land is gone, mines cause friction. A computer player that is short
  of gold, iron or stone and has no mine of it left to settle claims one that a neighbour holds; the
  diplomacy screen shows "Wants a mine of yours: Iron" beside how it sees you. It speaks of it only when you can answer:
  once with a trade offer, and if you don't take it, after ten minutes or more it may demand the resource once, or else
  war - your minimap flares at the mine then. Some of that resource, or a share of your income, lets the claim rest for
  30 minutes. Allies, and those who find you too strong, only offer the trade; enemies say nothing. It is no part of its
  opinion of you. An old claim without a deal also makes the computer player
  likelier to end its peace with you, and at war with you its attacks from beside the mine go there first. Personalities:
  the new lines `claim_mine`, `threaten_over_mine`, the row `claim` and the number `claim_war` in `attitude` and the name
  `claim` (the resource).
- The way round danger is found where it is a long one: an AI's citizens and soldiers used to look for it within some
  12 tiles of the shortest way only, so a few archers across that way were walked into.
- **Economy:** a Dock's queue holds at most two transports or fishing boats of a kind. A building that can't place
  the unit it made gets its way out cleared - the AI's idle units by it are sent off - and does no research meanwhile.
- A soldier in a close fight finishes it first: the AI no longer pulls it away to a station, a push's point or a
  far-off mortar while an enemy beside it hits it, and one sent at a mortar turns on whoever hits it on the way.
- An AI claims new territories faster: a claim's tower or Barracks no longer waits while the town ring saves its
  stone, a claim refused for its price no longer starts the two minutes' wait for the next one, and a claim whose
  Settlement isn't up yet no longer holds back the next. Its town rings are walled later for it (expansion first).
  In 60-minute Continental games an AI held 4.2 territories instead of 2.8.
- **Town walls:** an AI no longer rings every town. A town gets its wall where the enemy comes by land - enemy
  soldiers seen at its territory in the last ten minutes (a landing too) or an enemy's buildings on the land beside
  it. A town on quiet land - the backland, a front nobody came to - gets one only when it is valuable and the wall
  short for it. A ring already begun is finished and standing walls stay. In the test games an AI laid about a
  quarter fewer wall pieces; its losses were the same.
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
- Allied AIs that start without a town (nomads, off the coast) each look for a place of their own. They see what
  each other's explorers see, and before all of them settled on the first good place any of them found, their Town
  Centers side by side on one food patch. Now a place nearer an ally's start than to its own, or one an ally has
  settled on, is the ally's.
- An AI keeps out of its allies' land: it no longer sends citizens to the mines and bushes by an ally's Town
  Center, Capitol or Settlement (within 10 tiles, unless a town of its own is nearer) or into a territory an ally
  holds with its town, towers or production buildings, and it lays no Settlements, farms, granaries or towers there.
  Before, an AI next to a player rushed in to work the player's mines and put its farms by the player's Capitol.
- **Atomic bombers:** an AI uses them now. It buys one only for a target worth it - buildings, an army or a fleet
  that one bomb takes and that its bomber reaches and comes back from - and flies it where no anti-air gun brings
  it down, round the guns where that is the safer way. Where a gun or two guard the target it sends a few fighters
  in just ahead of the bomber: a gun stays on the first aircraft it finds. It never drops the bomb with units of
  its own side or of a player it is not at war with near the blast - the bomber turns home with its bomb instead,
  as it does when its target is gone or its hit points no longer take it there and back. Back in its Airport it gets
  a new bomb and flies again.
- **Against atomic bombers:** an AI's fighters go at an enemy's atomic bombers from much further out, four to a
  bomber and the one about to drop first. It keeps a fighter for every atomic bomber it has seen of an enemy and
  builds more Airports for them, so they get up together.
- **Bombers reckon with the anti-air as it hits:** an AI's bombers count a gun's fire on the bombers in its reach, not
  spread over the whole wing, and they count the anti-air they meet but haven't seen, so they turn home in time.
  They lose about 40% fewer bombers and fly twice as many sorties.
- **Bombers with an escort:** where an AI knows of enemy fighters over its bombers' target, pure fighters fly with
  the wing - as many as those fighters, or none. They come in just behind the first bomber, go at the enemy's
  aircraft near the wing and fly home when the bombers are out. An AI keeps a few more pure fighters for it,
  beside those that guard its towns.
- The strategist hero goes where its soldiers are hurt and attack-moves there, so it looks for the wounded over its
  whole sight, instead of standing back and being sent on every few seconds: it heals about a third of the time
  instead of a fifth.
- **Diplomacy - an enemy it never fought is no beaten enemy:** computer players begin at war with everyone, and
  one far stronger than you demanded that you become its vassal - in a conqueror's words - even when the two of
  you had never fought. Now a computer player demands vassalage only of one it is fighting (units lost between
  the two in the last 10 minutes, or soldiers at the other's base). In a war without fighting it may offer peace
  instead - to those it has no quarrel with (new line `offer_peace`, a card on the diplomacy screen; another
  computer player answers at once), and it takes your own peace proposal more readily there. And one it has been
  at peace with for 10 minutes and is far stronger than, it may offer its protection: you become its vassal for
  the share it asks, as with a demand, but it is an offer - refusing costs nothing (new line `offer_protection`).
  A computer player asked to become a vassal in peace weighs whether it needs the protection. Personalities: the
  new `attitude` row `quiet_<role>` - what a war without fighting adds to the peace score, above 0 the AI offers.
- **Diplomacy - a beaten computer player takes your terms:** asked to surrender and give a share of its income, one
  that had lost the war named a price in gold for it. Now it answers by how the war stands: the stronger you are
  against it, the less of its income it still hopes to keep; with your army in its town it gives in as early as it
  would by itself. Its refusal says that it might serve you for a smaller share, or that it would rather fight on.
- **Diplomacy - haggling instead of price tags:** a refused offer no longer names the exact tribute that would do. It
  says how far off you were - almost willing, wants somewhat more, wants far more, out of the question (a trade: an
  insult) - and what the computer player is short of. When you are close it makes a counter-offer of its own, a card
  like any proposal: what it would like, not the least it would take, and it comes down when you raise yours. Letting
  it pass costs nothing.
- **Diplomacy - annoyance:** every refused offer makes a computer player ask more for the next one for a few minutes.
  Raising your offer costs next to nothing, repeating it or going lower costs more, an insulting offer the most;
  proud ones are annoyed faster, forgiving ones calm down sooner. Pestered too much it says so and stops making
  counter-offers for a while. It is no part of its opinion of you, and a deal ends it. Personalities: the new lines
  `refuse_deal_low`, `refuse_deal_insulted`, `refuse_deal_tired`, `counter_offer`.
- **Messages in colours:** in the mod's white lines every player's name is in that player's colour, an alliance
  green, an enemy red, a peace yellow, a vassal teal, a lord purple, a tribute's amounts gold ("Master Builder Hedda offers an alliance against
  Princess Livia."). Modders: `mod/system.eeai` marks such words with `<allied>`, `<war>`, `<neutral>`,
  `<vassal>`, `<lord>`, `<tribute>`. The diplomacy screen has the same colours: neutral and peace are yellow (grey
  until now), and the dot before a player shows the selected player's lord purple and its vassals teal - so who
  belongs to whom is seen with a click. The talk on the diplomacy screen has the colours too: who speaks, to whom, and every player named in the
  mod's grey lines. The whole talk is kept, not only the last 64 lines, and saved with the game: after loading,
  what you and the others said is still there (saves made from now on).
- **A new vassal is announced as one:** when a computer player became your vassal - its capitulation accepted, your demand
  or a treaty -, the white line said "... is now your ally". It says vassal now, and names your lord when you become one.
- **Diplomacy - shorter messages:** the white lines about a computer player's offer say what is offered and no
  more ("Master Builder Hedda offers an alliance against Princess Livia.") - how to answer and what it means is
  on the diplomacy screen. With the game's own screen (`diplomacy_screen = 0`) the line still adds "Set ... to
  allied to accept."
  What a computer player says itself when it surrenders or thanks for a tribute names no amounts either: the Khan
  says "Take your spoils", not "Take your 200 gold, 800 iron". The amounts are in the offer.
- **Diplomacy - an alliance offer that ends says why:** a computer player's open offer of an alliance against
  someone used to end with its "you did not answer" line whatever the reason. Now: you allied with the very enemy
  it was against - it tells you so (new line `they_ally_with_enemy`); it made peace with that enemy itself - it says the
  offer no longer stands (new line `withdraw_offer`), and that no longer counts as an offer you ignored; the enemy
  defeated, or the offerer a vassal by now - the offer just ends. Personalities: both lines optional, `{enemy}`
  is the player the alliance was against. And an alliance offer to you no longer stands for ever: it waits 5
  minutes for your answer, then the computer player withdraws it with its "you
  did not answer" line and waits longer before it asks again - as after a refusal.
- **Diplomacy - first contact:** two players have no diplomacy with each other until they have met: a unit or
  building of the one in the other's sight, or a fight between them. Allies know each other, and everyone their
  ally knows. Until then a computer player makes the other no offers, threats or trades, has no opinion of them
  and says nothing to them, no treaty can be made between the two ("the two have not met yet"), and the mod's
  diplomacy screen lists them as "Unknown player". When you meet someone you read "You have met ...", and a
  computer player greets you then - its first impression of you is that moment's. On a continent that is a matter
  of minutes; across the sea it takes ships. Players who begin as enemies stay enemies they have not seen yet. Not
  in scenarios, campaigns or with fixed teams; a saved game from before goes on with everyone met.
  `[general] first_contact = 0` plays without it (everyone knows everyone from the start).
- **Diplomacy - trade:** a computer player weighs the resources in a treaty by what it has and needs. Until now a
  unit was a unit: it sold the iron it was short of for wood it could not spend, at the same rate to a friend and
  to an enemy. Now what its plans hold of a resource (buildings, research, the next epoch, units saved for) counts
  double while it lacks it, and stock well beyond that counts half: it pays well for what it lacks, lets spare
  stock go cheaply and wants a lot for what it needs itself. It asks a little more than it gives - an even trade
  from one it likes, half as much again from one it dislikes - and gives an enemy at war nothing but for peace
  ("no trade with an enemy"). Asked what a treaty would take, it names the resource it is short of. And it offers
  trades itself: short of a resource for 2 minutes with another to spare, it offers the spare one for it - to
  another computer player that gains by it too, else to you (its line `offer_trade`, a card on the diplomacy
  screen with 3 minutes to answer; nothing under 200, at most one such offer in 5 minutes, fewer from a computer
  player you keep refusing; saying no costs nothing). A personality's `trade` record sets all of it
  (personalities\README.md "Trade").
- **Diplomacy - allies of enemies:** two computer players that share an ally no longer make peace by themselves (it
  pulled every alliance and every vassal's old allies into one side, and the AIs' games ended with all of them
  allied). They fight on, and the one whose ally stands with its enemy thinks worse of that ally every minute
  ("Why: allied with its enemy" on the diplomacy screen). The two make peace only when both want it for their
  ally's sake - an AI at war with you offers it to you. Else, after 5 to 15 minutes, the AI tells its ally to
  choose: "leave your alliance with them, or I leave ours" - another AI answers by how strong and how believable
  the one asking is, you get it as a card on the diplomacy screen with 3 minutes to answer. Refused, it leaves the
  alliance (no war). A vassal has no say in it: its lord's wars and peaces are its own (below).
- **Diplomacy - vassals follow their lord:** a vassal was only allied with its lord and kept its own wars: it sent you
  to its lord when you asked it for peace, and fought on when the lord made peace with you. Now whoever its lord is
  at war with, it is at war with too, and its lord's peace or alliance with someone is peace with the vassal. Attack a
  vassal and you are at war with its lord. The same goes for you as a vassal - the price of it: you take over your
  lord's wars, also on an ally of yours, and its peaces; a message says with whom. You declare no war and make no
  peace or alliance of your own any more, only war on your lord sets you free. Computer players think twice
  before they break the peace with a vassal whose lord's side is stronger than they are.
- **Vassals say why they turn on you:** a computer player that became a vassal took over its lord's wars and peaces without a
  word, which looked like a war of its own. Now it tells you: that it is at war with you because its lord is - in other
  words if the two of you were allied until then - or that your war is over because its lord wants none. Personalities:
  the lines `war_as_vassal`, `war_on_ally_as_vassal` and `peace_as_vassal`, `{enemy}` the lord.
- **Taking a vassal that others are fighting:** a player that became someone's vassal was at peace with everyone its new
  lord was at peace with, so a capitulation to a third player ended your war without a word. Now the one who is fighting
  the vassal chooses: peace with it, or war with its lord too. A computer player decides at once, by both sides'
  strength, its character and how much of the fighting was its own, and says so. You are told, and get the lord's
  proposal on the diplomacy screen: accept it for peace, refuse it for war with both; after 3 minutes without an answer it is
  peace. A computer player no longer takes a vassal whose enemies are too strong for the two of them, and leaves one to
  a friend who fought it more. Whoever fought the vassal expects a part of its tribute now, not only the lord's allies,
  and thinks less of a lord that keeps it all. Personalities: the lines `warn_off_vassal`, `fight_over_vassal` and
  `give_up_vassal`.
- **A lord defends its vassals:** a computer player let its vassals fight its wars alone. Now it sends soldiers of its
  nearest quiet land when enemies stand on a vassal's land that the vassal can't deal with itself - over land, while its own is safe
  and the two together are strong enough. A vassal that bleeds with no help from its lord for 5 minutes thinks less of
  it by the minute and says so ("Is this your protection?") - you as its lord too -, and one that has come to dislike
  its lord rebels.
- **Allies hold out together:** a computer player could ask you for an alliance against a stronger enemy and become that
  enemy's vassal seconds later, because it compared only its own strength with the enemy's. Now it counts the allies that
  fight the same enemy, and the enemy's allies against it, before it gives in; a loyal one holds out longer still. An
  ally that lets it bleed without helping counts less by the minute, after 5 minutes no more, and one that would give in even with your help
  doesn't offer you the alliance.
- **Diplomacy screen - an offer's lines are sentences:** a line of your offer reads as a sentence now - "You give
  100 (140) Gold", "Temur declares war on Benedict", "Hedda gives 25% of all income" - in place of a row of buttons.
  The underlined words in colour are the ones to click: who gives or declares it, the resource, the other player,
  the percent (each click steps to the next, a right click to the one before; a right click on an item's button at the
  right takes its last line out again); the "x" still takes the line out. A tribute's
  amount is such a word too and says both numbers - "100 (140)": 100 is received, its giver pays 140 with the game's
  tribute fee -; a click opens a small box to type either of them, the other follows. A word is as wide as it
  needs, so a name is no longer cut to a button's width; a computer player's name stands there without its title
  ("Temur", not "Khan Temur" - the rows, the timeline and the texts keep the full name). The sentences are
  `ds_line_...` in `language.eeai`, in all eight languages.
- **Diplomacy - an ally that lets the other bleed:** an ally's kills of a computer player's enemies earn its good
  opinion - an ally that only watched lost nothing. Now an ally that has killed none of its enemies for five minutes
  in which the AI lost units is told so ("We bleed against ..., and your armies stand idle") and loses a point of
  its opinion for each such minute more ("Why: left it alone in its war"), up to 30. One kill of yours ends the
  count. An ally it comes to dislike this way it leaves when it no longer needs it - or turns on, if it can.
  Not counted: its lord or vassal, and an ally under a quarter of its strength.
- **Diplomacy - vassals resent, and rebel when their lord is in trouble:** a vassal stayed one for good - it had
  to be stronger than its lord's whole side alone, and it never saw its lord as someone to turn on. Now serving
  costs a vassal's opinion of its lord a little every minute, more the larger the share of its income the lord
  takes and the prouder it is ("Why: a vassal's burden" on the diplomacy screen); the lord's help in its wars and
  gifts earn it back. A vassal that has come to dislike its lord says so ("Your rule weighs heavy on us ...") and
  rebels when the moment is there: when it and those already at war with its lord are together strong enough
  against the lord's side (1 to 3 times, by its loyalty and pride). As a lord you keep a vassal by taking a
  smaller share, giving, fighting its enemies - or by staying out of wars you cannot win.
  The burden grows half as fast as it first did: a computer player's vassal had come to dislike its lord before it was
  strong enough to ask for its freedom, and always asked with "or else war". Now four in ten ask politely first.
- **Diplomacy - a vassal can be set free, and stay an ally:** until now a vassal could only rebel. A computer player that
  has grown about as strong as its lord now asks to be set free: the two stay allied, as equals, and the share of its
  income it paid ends. One that dislikes its lord - and Khan Temur always - says "or else war" and rebels when refused;
  one that likes its lord stays a vassal, thinks less of it and asks again later. As its lord you get the request as a
  card with Accept and Reject; letting it go makes a friend that lasts. On the diplomacy screen the item "Freedom for
  the vassal" stands where "Becomes a vassal" does for others: give a vassal its freedom, sell it, or ask your own lord
  for yours. A computer player lets a strong vassal go rather than risk a rebellion, and wants a lot for a weak one.
  Asking politely pays: the longer you have served and the better your lord likes you, the sooner it lets you go - a
  greedy one later than others. A threat earns none of that.
- **Loyal service counts:** a computer player thought no better of a vassal that had paid it half its income for an
  hour. Now each minute of service raises its opinion of the vassal, more the larger the share ("Why: loyal service" on
  the diplomacy screen), up to a limit. Personalities: `memory.service`.
- **Diplomacy - each personality goes its own way:** until now they differed only by their numbers; now each has a
  few rules of its own.
  - Princess Livia keeps her books: she asks her favourite for an alliance before anyone, never the one who has
    wronged her most, and offers no peace to anyone who owes her. Once someone has declared war on her three times
    (or betrayed her twice) and is at peace with her but weaker, she calls the account in: pay a share of what you
    gather, or war. Paying settles it.
  - Master Builder Hedda wages one war at a time: while anyone fights her she starts no other. She looks for allies
    as soon as an enemy is as strong as she is.
  - Khan Temur asks for help only against an enemy twice his strength, and never of a weakling. A weakling at war
    with him is told to kneel, fought or not; peace he makes only with the worthy.
  - Merchant Benedict courts those who have paid him, and offers peace in a war that costs him more than it brings.
  - Chieftain Brann gets restless: when nobody has fought him for ten minutes, he declares war on the biggest
    neighbour he is at peace with, without a threat first. After a good brawl he offers peace just as quickly.
  - Sir Gunther never betrays an ally or leaves one. He offers peace to an enemy he has beaten, and nothing to one
    who betrayed him.
- **New personality - Prince Lucius:** Livia's elder brother keeps the same book of slights and favours, but he is
  colder and prouder, puts his army on land rather than in the air, and calls an account in sooner: two wars declared
  on him are enough. He calls everyone "cousin". Where Livia offers a weaker neighbour her protection, he makes war on
  it - mostly without a threat first, and never with an empty one.
- **New personalities - Queen Tomyris and Sultan Arslan:** two conquerors who play as Khan Temur does - the same
  contempt for weaklings, the same demands - each in their own words. Queen Tomyris of the Saka, colder still, never
  makes peace or an alliance with anyone who has killed many of her warriors. Sultan Arslan of the Lion Sultanate
  sends his mamluks out of the desert; he asks the weak to kneel sooner but takes only a quarter of what they gather,
  not half, and builds a few more ships and walls.
- **Each personality has a colour of its own,** none of the game's 17: Temur gold, Tomyris teal, Arslan sand, Livia
  crimson, Lucius steel blue, Hedda brown, Benedict navy, Brann olive, Gunther violet. A 16-player game no longer
  runs out of colours for them, and the game's own colours stay free for humans. A second copy of a personality in
  one game takes its old colours.
- **Six new personalities, fifteen in all:** enough for a game of 16 players without a repeat. Each plays as its
  family does, with a few numbers of its own:
  - Engineer Vauban (a builder like Hedda) trusts his forts: he asks for allies only against an enemy half again his
    strength. King Zheng of Qin (a builder too) walls in an empire and fights two wars at a time, where Hedda fights one.
  - Banker Amalia (a merchant like Benedict) offers peace as soon as a war costs as much as it brings. She lends to
    kings and collects: once twice as strong as a player she is at peace with she offers her protection for a share
    of what they gather, and one half as strong as she is she threatens for a share, not a tribute once. Captain Marco
    trades by sea with a big fleet and fights for his routes until a war costs twice what it brings.
  - Sigrun of the Longship Clans (a brawler like Brann) swings an axe, raids by sea and picks a fight after six
    minutes of peace, where Brann waits ten.
  - Lady Tomoe of the Minamoto (a knight like Gunther) leads samurai, keeps every oath, and spares an enemy only
    once its side is under a third of her strength (Gunther: half).
- **One of every family first.** The fifteen are six families whose members speak much alike. A game now gives its
  computer players one of each family before a family's second, so with up to six of them no two sound the same.
- **Diplomacy - alliances end without a war:** a computer player that sees no reason for an alliance any more
  now leaves it - no war, the two are at peace ("Nothing binds us any longer ..."). Before, it could only stay or
  betray, and betrayal takes a victim under half its strength - so an AI that had come to see its ally as a rival
  or a threat stayed allied for good. Whom it leaves: an ally it no longer trusts (below) and does not like - a
  rival, a much weaker ally that gives it nothing, a stronger one it fears (only the bold: the cautious stay). The
  loyal take their time. Never while the two fight a common enemy as strong as the AI itself, never its lord or
  vassal, never an ally that pays it a share of its income.
- **Diplomacy - no common enemy, no blind trust:** a computer player trusted an ally for as long as the alliance
  lasted, whatever it thought of it. Now that trust needs a common cause - someone both are at war with (lord and
  vassal have one in each other). 5 to 25 minutes after the last common enemy is gone, by its loyalty, the AI
  reads its ally by its opinion alone ("Sees you as: ... no common enemy" on the diplomacy screen): unless it
  thinks well of you - help in its wars, tributes, a shared tribute - a stronger ally becomes a threat to it and a
  weaker one a nobody, and nobodies get betrayed. A new common enemy brings the trust back.
- **Diplomacy - nothing counts without end:** each kind of thing a computer player remembers about you now holds
  only so many points of its opinion (of 100): help in its wars 50, tributes 50, its losses to you 50, refusals 12,
  an ally of its enemy 30 ... Before, only the sum was limited - a long war fought side by side or one very large
  tribute piled up far more than the scale shows, and that hidden reserve outweighed whatever came after, a
  betrayal too, for hours. A tribute can no longer buy a peace that needs more than tributes can give ("no price").
- **Diplomacy - the spoils:** when a player becomes someone's vassal, the lord's allies that fought that player too
  expect their part. A computer player that takes a vassal passes on a share of the tribute it was paid, by each
  ally's part of the fighting and by its own greed ("... sends you your share of the tribute"); what it keeps, its
  AI allies hold against it ("Why: took the spoils alone"). Take a vassal yourself and the computer players allied
  with you that fought it tell you so - a tribute to them mends it.
- **Art of Conquest: computer players understand their technologies.** The mod misread what a technology does there, so
  they couldn't tell which ones speed up gathering or improve the units they have, and researched in a poor order.

### Graphics

- **Cliffs of different rock, with frost by the climate.** On maps of the mod's generator an island has one
  set of rocks that go together, a continent a few: canyon (red, the game's brown, sandstone), pale (brown, sandstone,
  limestone), grey (basalt, slate, granite), alpine (slate, granite, limestone) or volcanic (black basalt under red), by
  the climate there. Some lands show one rock of their set, some two, some all three in layers, the lowest at the water;
  a layer is thick in one place, thin in the next, and runs out altogether in another. Frost and ice lie where it is cold: all over in the north, on the peaks of a milder range, none in the
  south - before, a whole range was either icy or brown, next to green meadows too. The weather shows on the rock: wet and
  darker where the ice melts, dusty in the hot dry lands, damp with patches of moss in the rainy ones. It is the game's own cliff texture
  in other colours, and goes with the map into its saves and scenarios. All other maps, and saves from before, keep the game's
  cliffs. Own renderer only; `[display] cliff_rock = 0` turns it off.
- A unit behind a building or a tree has its silhouette behind their see-through parts too (leaves, glass).
- A wall piece that runs into a post, a tower or a gate keeps its own size: the half of a next piece carries on into
  it instead of the piece being stretched, so battlements, banners, windows and posts stay evenly spaced (the
  half's cut end closed with the wall's own end face).
- **Sinking sail ships lose their masts.** A mast with its sails and flags breaks, falls over the side the ship leans
  to, floats on the water for a while, fills and goes down after the ship. Some stay standing; a ship that breaks in
  two keeps on each half the masts that stand on it.
- **Destroyed tanks lose their turret.** About a third blow it off: it spins up out of the explosion - or a moment later,
  with a blast of its own - and comes to lie beside the wreck, any way up. On others it hangs crooked in its ring, the rest
  keep it. A tank destroyed while driving rolls on a little instead of stopping dead (a very fast one a long way, or into what
  stands there), and every wreck jolts and settles
  onto the ground as it lies there. The Sherman, Mk V and A7V have no turret of their own and keep it.

### Interface

- **Your own game rules: the game variant "Age of AI".** The game setup has a third choice beside Standard and
  Tournament. Its Options button opens a screen of rules: what epochs cost (all of them, and the discount on the first
  two), how fast resources are gathered, what Wonders and towers cost, how many Houses raise a Town Center's morale,
  the hit points of buildings, towers and walls, and the damage of earthquakes - everything Tournament does differently
  from Standard. Two boxes leave out Priests or Prophets altogether, with everything the Temple researches for them.
  100% is the Standard game; two buttons set all rules as Standard or as Tournament has them. In
  multiplayer everyone plays the host's rules, and a saved game keeps its own. The rules are also in ageofai.ini
  (`[game_rules]`).
- **Skirmish setup:** up to 16 players instead of 8, and the players of the last skirmish are there again - who plays,
  your colour, the teams, the citizens (kept in `ageofai\skirmish.ini` when a game starts; delete it for the game's
  own). A multiplayer lobby keeps its 8. With more than 8 on a small island map the islands lie closer together,
  and everybody has as many berries by their town as with 8: the game's map scripts gave players past the eighth half
  of them, on island maps none.
  `personality_P1` .. `personality_P16` in ageofai.ini (ageofai_config.exe lists all 16). Saves made before load as
  they did: the AIs' memories of them are taken over.
- **The game setup screen** shows its lists, options and players together a quarter of a second after the click: they
  came 0.6 s or more after its labels, when the game's own server got round to it.
- **The Age of AI map's options** are a screen of the game instead of a Windows dialog, in the game setup and the
  scenario editor, with a larger preview. A click on a value opens the list of them, a number can be typed, a heading
  folds its group; Escape closes the list, then the screen. "Play this map" has the game's red X where it can't be
  ticked (the setup's map not revealed). Over the scenario editor the screen has the editor's look: its
  parchment, its font, yellow texts, black fields.
- **The scenario editor's terrain colours** are made and changed on a screen of the game instead of a Windows dialog,
  in the editor's look: the kind, blend and slots as lists, the colours as a strip, a colour square with its hue bar,
  R, G, B and hex fields, the colour before and the last 16 colours picked. Escape and Enter as on the map's options.
  It was the mod's last Windows dialog in the game. (language.eeai: the words `blend` and `slots` are `colour_blend`
  and `colour_slots` now, `colour_kind` is new, `slots_taken` and the `hint_` words are gone.)
- **Your own colour.** In a single-player game setup a click on your colour square opens a colour screen: the game's
  16 colours beside a colour picker (the one of the editor's terrain colours) - any colour you like, and the next
  setup has it again. A right click still steps back through the 16 (from your own colour to the nearest of them).
  The computer players take no colour close to yours. A multiplayer lobby keeps the game's 16.
- "Play this map" in the Age of AI map's options plays the map of the preview: the continents could lie otherwise in
  the game than in the preview (in multiplayer the host's choice too).
- **A diplomacy screen of the mod's own:** what each AI thinks of you, vassals and allies at a glance, a
  chat with each player, treaties made of items. The Diplomacy button opens it in place of the game's screen
  (`[general] diplomacy_screen = 0`: the game's as before), in that screen's look (dark and see-through: the game
  goes on behind it and stays in view; every button and box as high as its buttons, their texts in the names' font; in your offer a player's name
  in its colour, a resource in the minimap's). Three columns on one grid - their headings on one line, their
  fields from one top to one bottom, two rows of buttons under them -, each in a field of its own with a thin border and scrolling on its own, smoothly by pixels (a row half out of view is shown cut at the
  border) - the mouse wheel over it, or the game's own scroll bar beside it while it holds more than fits (its
  arrows, held to repeat; the silver ball dragged; a click beside the ball for a page); the timeline scrolls back through the older lines and stays where you are while new ones
  come. On the left the players - each name in its
  colour (exactly the game's, its deep blue a little lighter; a too dark colour of a personality's own lifted, its hue kept), a dot before it for the relation of the player selected towards it (green allied, grey neutral, red at
  war), the selected AI's opinion of it in signs, `+++` to `---` (you selected: each AI's opinion of you), (V) after a vassal, a
  star while it proposes something to you. In the middle the conversation with the player selected: under its name
  its civilization, the relation, its lord or vassal and its opinion of you - under it why, its largest reasons
  ("friendly - first impression +++, tributes +, war declared on it --": the AIs remember what happened between you as
  events of a kind) -, then one timeline - what it said to you
  and you to it, its words to others you read along, your proposals, its proposals and the answers -, at its end your
  offer, scrolling with it (out of the way while you read back; as many items as a treaty can hold, 8 before), and
  under it Propose, Clear and a line to write to it alone (Send or Enter), which an AI answers with the language model on; you selected: your relations.
  On the right the items in colours (resources gold, peace grey, an alliance green,
  war red), a click each into your offer: a tribute (a line of 100 - in it who gives it, you or the
  other, the resource to pick and the amount to type), peace, an alliance, it becoming your vassal,
  an income share (its line: who gives it, you or the other, and how much - 25, 50 or 75% of what the giver gathers
  from then on; it arrives less the tribute fee, and tributes received or refunds are not shared. It is no timed
  deal: it stands until a treaty of the two sets another share (0%: none) or they go to war - so both must agree
  to it and to its end, and the giver's own way out is a declaration of war. A player gives away 75% at most in
  all; the header says what runs: "Gives you of its income: 25%"), war (one entry: its line in your offer has a
  button for who declares it, you or it, and one for on whom - the player you talk to first, then each other war that
  can be), and beside it leaving an alliance (orange, its line the same: who leaves, you or it, and with whom; the two
  are neutral then - no war, no betrayal, but an AI left behind thinks worse of the one who left) - grey while it can't
  be, a click says why. Propose says what the offer is: an offer of only what you give
  is a gift (Give: carried out at once, no answer needed); your war on the player you talk to alone is a declaration
  (Declare war, a second click declares it); with demands it is a threat (Threaten) - not binding: accepted, the rest
  is carried out and no war; refused, nothing happens and you have 3 minutes to declare the war yourself (the time
  left in your offer's line), else the threat was empty and the other is told so. Leaving your alliance with the
  player you talk to goes the same way: alone it is carried out at once (Leave alliance, clicked twice), with demands
  it is a threat ("or else the alliance ends"). The AIs keep count of the threats
  you kept and left empty, and a threat weighs in an AI's answer by it: how far it believes you (no threat refused
  yet: half; one kept: two thirds; one left empty: a third - threats to others count half) times what the war would
  cost it (nothing from an AI twice your strength, the most from one a quarter of it; more while it fights someone
  as strong as itself) - "500 gold or else war" is no longer weighed as 500 gold for nothing. Giving in costs you
  its opinion, and for 10 minutes after it has given in no second threat weighs with it. An offer to a computer
  player is proposed: the AI
  answers by its personality's rules (what the treaty is worth to it, its opinion, its pride after a declaration of
  war, its allies' say) and, when it refuses for the price alone, hints how far off you were. `[general]
  diplomacy_numbers = 1` (advanced, for testing) shows the AIs' numbers instead: the opinions and their reasons in
  points, the exact price, and a button "What would it take?". Nothing is paid before a treaty is accepted (the game's own screen
  took a tribute at once and gave it back on Cancel). Peace is the neutral stance: no shared sight, no ally's privileges. A treaty proposed to you - by
  another human, or an AI's offer of an alliance, of peace or its capitulation (vassal and tribute) - shows as a card
  at the timeline's end over your offer with Accept, Reject and Counter (its items copied into your offer, to change and propose), and a
  system line tells you it came. With the language model deciding (`[llm] llm_decide = 1`) an AI decides your treaty
  itself and answers in its own words in the chat, its rules' verdict (and its counter-offer) as its advisers'
  advice; asked in the chat it may propose a treaty of its own - tributes both ways, peace, an alliance - which waits
  as such a card. No answer from the model: the rules decide as before.
  The players named on a card are in their colours, as in the talk.
  An offer you have put together and not sent yet is saved with the game, and there again after loading.
- **Relations go both ways** (not in scenarios): two players are at war, at peace (neutral) or allied, the same for
  both - no more allied on one side and at war on the other. A declaration of war is the war of both at once (the AI
  still answers it with its line and a revenge attack); peace and an alliance take both sides: setting a player
  allied on the game's diplomacy screen asks for it - accepting their offer or proposal if one stands, else proposing
  peace (at war) or an alliance (at peace), which they accept or refuse. Peace an AI makes - its peace offer accepted,
  two AIs of one alliance block - is neutral now, an alliance is a step on top; a war after peace is no betrayal.
- A chat line that reaches one AI alone is that AI's to answer, even when it names another player (it was left
  unanswered with a "can't reach" hint before).

### Fixes

- **Hunters keep hunting.** Your citizens stopped now and then once their animal was dead, and stood beside the meat until
  you clicked them again. The mod's collision between units kept them away from the meat: citizens already at work
  there, other animals and hunters still fighting stood in the way, and those behind gave up. Citizens on their way to
  work or at it now walk through other units, at mines and building sites too. (GitHub issue 13)
- **Computer players no longer lose count in big games.** Many of their lists stopped at a fixed number: 128 soldiers
  and 256 enemies in the defence of a town, 64 towers, 16 enemy docks, the first 16 Hospitals. Whatever came after
  that was ignored. The lists now grow as needed. With more than 64 Hospitals and Temples the game could even crash.
- **A crash when a unit was priced for a human player.** The mod read the computer players' cheat setting there, which a
  human player doesn't have: mostly harmless, rarely a crash.
- Turning the camera over a large map no longer fills the game's memory until its picture stands still. Every plant in
  view was fitted to the ground anew at each step of the turn and each of those copies kept; on a Titanic map seen from
  far out that took all 4 GB a 32-bit program has within a minute or two. And when the memory is full for a moment, the
  picture goes on with the next frame.
- Hills' shadows follow the ground when a building levels it: a site cut into a slope was shaded as if the slope were
  still there.
- A mine beside a newly placed building follows the levelled ground. The height under every mine, tree and remembered
  building was looked up once a game: where the levelling had moved it, mines hung in the air or sank in, trees kept
  their old height. And a mine on a tile left steep and twisted by it could come out too high or too low as well.
- An earthquake's cracks and the debris of destroyed buildings lie on the ground everywhere. On a hillside, and worst
  beside a building that had levelled its ground, large parts of them were hidden under it: their triangles are a tile
  wide or more, and only the corners were put on the ground.
- Starting as nomads, by landfall or planetfall on an Age of AI map, your first town building is a Capitol again, as
  the game means it: without a town your citizens can build one Capitol for 100 wood. The Settlement's button lay over
  the Capitol's, and a Settlement needs 5 citizens to become a Town Center - a start with fewer could hardly be
  played. In a game already running, save and load it: the Capitol's button is there then. Computer players now lay
  a Capitol first too, where they laid a Town Center.
- A computer player starting with few citizens and no town builds that town before anything else. With every citizen
  busy at a tower its town was never begun, though its log said "laid", and in a Planetfall start with 3 citizens they
  walked on from tower to tower until they were dead. Now no tower comes before the first town, up to five citizens
  build it together, and where another player turns out to have built there first it goes to the next place instead.
  Four more things left such a start without a town for good: builders that arrived together and blocked each other at
  the foundation, a place with room for the town only at the edge of where it may go, citizens put off on a bare rock
  beside their ship, and - on the mod's own maps - a ship that started in a strip of water or space cut off from the rest.
- Computer players get the price back for a building site they take up again - a lost town's, a forward tower's, one in
  an enemy tower's reach -, of one half built the part not built yet. They lost all of it before.
- An AI sent its soldiers into the land of players it was at peace or allied with but didn't trust yet, as if to
  attack there: they walked in, found no enemy, came back and went again - instead of standing at their stations.
  Its pushes and the part of its force that stands ready to attack now count only the buildings of enemies; the
  border with such a player is still guarded.
- A crash in long games: a soldier, a vehicle or a submarine whose target was gone in the middle of its step took the game
  down with it (guarded for ships before). It now stands still for that step.
- A crash in long games when units came out of a Fortress or another building: one of them had dropped out of the game's
  list of units on the map. It is now put back in, and a notice tells you; why it drops out isn't known yet.
- The crash dialog also comes up when the game crashes on its main thread: before, the game closed without a word.
- A crash while placing a Prophet's volcano: its preview under the mouse asks which places a Temple protects, and now
  and then read the game's list of them at the moment the game made it anew. The two now wait for each other.
- A crash when a treaty, a vassal's submission or anything else that shares sight took effect while trees or buildings
  you remember under the fog were on the screen. The mod did such work between two steps of the game without keeping
  the picture and the player's input out; it now does it as part of the step.
- Easy AIs stopped training after a saved game was loaded (GitHub issue 17): their population limit came back as 0,
  so they stayed at the citizens they had. Their limit now follows the humans' population again every minute, as
  `pop_follow_human=1` says. Before, it was set once at the start and never updated.
- The ground drawn without its textures (only its colours and shading) until something else was drawn first, such as
  a unit selected: the mod's renderer took from the game's states whether a texture was bound, and the game sometimes
  had none bound right before the ground.
- A crash with the mouse at the top or left edge of the screen: the game saves the pixels under its cursor and doesn't
  clip that rectangle there, and the mod's renderer wrote the row above the screen into memory before the picture's
  (GitHub issue 13).
- An AI no longer mourns a building it took down itself ("That was my favourite building" in peace): the line comes
  only when another player has hit it (GitHub issue 13).
- A crash after changing the resolution during a game (Game Settings, Restore Default): the game makes its textures
  anew, and the trees the mod's renderer keeps on the graphics card could still draw with one it had freed - most
  likely in a paused game, where nothing made them anew first (GitHub issue 16).
- A game whose exe hasn't the 4 GB flag says so, once a session (`ageofai_config.exe`, the Game page: Allow 4 GB):
  with 2 GB a big map runs out of memory, and NVIDIA's driver finds no room for its shader cache and crashes
  (NvMemMapStorage.dll). A crash's line in the log says how full the memory was.
- A formation told to move a few tiles re-forms on the way: every unit to the nearest place of the selected
  formation, a unit shoved aside or standing off it taken in, instead of each keeping where it stood.
- With Formation keep facing, a right-button drag always turns the formation to the drag's direction: a drag pointing
  nearly the way the formation would walk was taken for a click and the formation kept its old facing.
- A fleet through a winding strait follows its lead ship's wake, as a land column follows its head, and stays one
  march until its last ship is through: its ships stood about half as long on the way. Before, the ships behind
  waited for places that lay across the land after each bend, and those still in the strait when the lead arrived
  went on each by itself.
- Units waiting to enter a gap or a strait queue up behind each other instead of running together into one heap
  before it (ships passed through each other's sides there): a unit that goes in later no longer closes on the one
  straight ahead of it, and one that loses sight of its place no longer runs ahead at full speed. A ship or soldier
  whose march ends short of its spot goes there from where it stands - one could sail a long way back to a point of
  its old route first.
- A formation sent to a point where part of it can't stand - a fleet beside an island, soldiers at a pond, a wall or
  a house - closes up on the ground it can reach from the clicked point: a spot that lay on land (or in the water,
  or behind the wall) moves to the nearest free ground beside the others. Before, such a unit was sent to a spot it
  could never reach and gave up somewhere on the way: of a fleet of 16 sent to a point off an island, 5 or 6 ships
  lay idle up to 10 tiles away.
- Ships and land units near the same shore no longer disturb each other's steering. Whether a tile can be entered was
  looked up once a step and the first unit's answer given to every unit steered in that step: where a soldier had
  looked across a beach, the water there counted as blocked for the ships, and the beach as free for a ship. Ships
  now also heed the water's depth while steering whatever moved before them (a fleet with deep ships goes round
  shallows in a column instead of steering onto them), and a large formation's search for a wide way no longer
  narrows what the units steered after it may enter.
- When a formation arrives, its spots are handed out anew among the units of one type by where each of them is, so
  nobody walks or sails through the others to the spot it was given at the order - a march that turned on its way,
  went through a gap or waited for stragglers arrives in another order than it set out in. The last unit mostly
  stands 4 to 9 seconds sooner, a fleet's last ship 10 to 16. (Before, only a formation that arrived narrowed to a
  column did this.)
- A group whose way to its goal first leads away from it - round a river, out of a walled yard - no longer stands
  for up to half a minute before it sets out, a few units creeping along while the rest wait. The formation was
  laid out as far behind the group as the goal lay behind its way, and every unit waited for its place to come up
  to it (85 archers sent across a river 20 tiles off: 25 seconds at a standstill, now moving within a second).
- A formation that narrows to a column for a short tight spot - a few trees beside a wall's end - and spreads out
  again no longer narrows for the same spot a second and a third time, every unit sent to a new place each time.
- A formation no longer slows down for every bend of its way. It slowed for each change of heading as for a corner,
  so that its outer wing could keep up - also for the small bends of a route, and for an S-bend, where the wing has
  nothing to make up. Now it slows only once the outer wing is further behind than its units catch up by themselves.
  A group sent 40 tiles through a corridor has its first unit there after 58 seconds instead of 65 and half of them
  after 61 instead of 74; howitzers with infantry through a gap arrive 17 to 21 seconds sooner. (On the way its
  units are a little further behind their places for it: two thirds of a tile to a tile instead of a third to two
  thirds.)
- Every unit of a group sets out at once. A unit that stood ahead of its place in the formation - the front half of
  a group does - waited for the formation to come up to it: half of a group's cavalry moved 1.5 seconds after the
  order and the last after 6.5, howitzers after 5.5 and 10, a fleet's battleships after 4 and 15. They now walk
  ahead slowly until their place has caught up with them, and a fleet at rest gets under way at once instead of
  creeping for its first second.
- A unit that its neighbours press off its spot when a formation has arrived no longer turns out of the press and
  circles back to the spot again and again (a howitzer among infantry did so three times, 12 seconds each, and
  stood where it had stood before).
- A formation whose column spreads out again on the way no longer hands its leader another place. The march follows
  its leader's way, and a leader with a new place elsewhere led the whole formation there: a group sent to a point
  beside a rock went round the rock through a crack one tile wide and was twice as long on the way.
- A formation no longer narrows to a column for a tight spot beyond the end of its way (a rock just behind its goal
  put a group into single file two tiles before it arrived, and it took a minute and a half to sort itself).
- A formation whose way leads the opposite way than it will face - sent behind itself with Formation keep facing or
  a drag, or out of a yard whose exit lies behind it - marches as it will stand, its rear rank ahead. Before, it
  marched in a layout of its own that had its unit types on the other side, and at the goal every unit crossed the
  formation to its spot.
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

- **Computer players can be scripted.** A personality may have a handler `on_second()`: statements that run once a second
  and decide what its computer player does of its own accord, with `me.declare_war(p)`, `me.threaten(p)` and
  `me.leave_alliance(p)`. How the shipped ones betray allies, break a peace, leave an alliance and rebel is written that
  way now, in `mod/computer.eeai`, with the same chances a minute as before; it still reads the `attitude` numbers. New
  in conditions: `me.peace_minutes(p)`, `p.same_side(q)`, `p.side_strength(me)`, `me.common_cause(p)`, `me.dislikes(p)`,
  `p.income_share(me)`, `p.gave_in_minutes(me)`, `me.claim_minutes(p)`, `me.vassal_minutes`, `me.attitude(p, attitude.war)`,
  and `chance(10%, 1min)`. See "on_second" in the personalities' README.
- **A vassal's freedom:** `me.demand_freedom(lord)`, with `true` as "or else war"; `attitude` has `freedom` (its chance a
  minute), `freedom_threat` and `let_go` (what a polite request is worth to me as the lord), `memory` has `freed`. New lines: `ask_freedom`, `demand_freedom`, `they_grant_freedom`,
  `they_refuse_freedom` and, as the lord, `grant_freedom`, `refuse_freedom`. A personality without them uses the mod's.
- **All of an AI's own diplomacy is scripted now.** Alliance offers, demands for vassalage, peace offers in a quiet war,
  protection offers and the war on a player whose Wonders are about to win moved into `on_second()` too: new
  `me.offer_alliance(p, against)`, `me.demand_vassalage(p)`, `me.offer_peace(p)`, `me.offer_protection(p)`, and in
  conditions `me.fighting(p)`, `me.quiet(p)`, `me.peace_will(p)`, `me.wins_by_wonders(p)`. The `decide` keys `seek_ally`
  and `ally_score` are gone: `seek_ally()` and `ally_score(p)` in `mod/computer.eeai` do their work (to be replaced with
  `override`). Each shipped personality has a few such overrides at the end of its file, to start from.
- **An attitude's row by its name:** `me.attitude(p, attitude.war)`, no text - `me.attitude(p, "war")` is a mistake
  now. A row the attitude record has not (`attitude.wra`) is told with file and line when the file is read, by
  `ageofai_check.exe` too; before, only once that rule ran in a game. Rows of your own (`merge attitude = { raid_ward =
  10%, ... }`) are named the same way: `attitude.raid`.
- **A record's members are checked:** a member a record of the files hasn't got - `roles.wardd`, `regard.likedd`,
  `memory.freed.capp`, in a rule or in a line's `{...}` - is a mistake when the file is read, told with the members it
  has; before, it passed and failed in the game, seen only in the log. And an entry `merge` or `override` adds to such
  a record that no base has and nothing reads (`merge attitude = { betray_wardd = 25% }`) is a mistake too - a new
  entry is fine as soon as a rule or a line reads it.
- **Families of personalities.** A personality can be the child of an abstract family that holds the lines, rules and
  fields: `fuchs.eeai` is now the schemers' family and `livia.eeai` Princess Livia (`persona.livia` in scripts;
  `persona.fuchs` is a mistake now), and `eroberer.eeai` the conquerors' family of Khan Temur (`temur.eeai`,
  `persona.temur`, `personality_P2=temur`), Queen Tomyris and Sultan Arslan; `baumeister.eeai`, `haendler.eeai`,
  `hitzkopf.eeai` and `ritter.eeai` the families of Hedda, Benedict, Brann and Gunther (`persona.hedda` ...) and their
  new children. `decide.peace_score`'s number is the name `peace_base` now, for a personality's own to build on
  (`blood_feud(them) ? -100% : peace_base`). A child sets its name, gender, colours, character and the family's words
  and numbers, consts (`override const dear = "my friend"`) - the same lines then sound like someone else. New for it:
  the `gender` key of `personality` and `X.gender`, a type of its own like `color`: `gender = gender.female`,
  `me.gender == gender.male` (a text there is a mistake, `gender.femal` an unknown name; in a line it reads "female",
  nothing without one; the language model is told it too), and `cap(t)` for a word at a sentence's start
  (`"{cap(dear)} {them}, ..."`). An `override const` keeps its base's kind of value (a text for a text).
- **`color =` takes colours only:** `[rgb(140, 70, 90), color.purple]` - one of the game's by its constant
  (`color.darkred`), or one of its own. A colour's name as a text (`"darkred"`, the German ones too) or a bare number
  is a mistake now, with the constant to write instead. In a line a constant reads as its name
  (`{color.purple}`: "purple"; it was its number, 10). Fixed for it: a base's lines and `decide` keys
  were worked out with the base's own names, so an `override` of a name they use did not reach them - they see the
  child's now, as the README always said.
- **The lines' keys say who does what.** A key names what the computer player does (`accept_peace`, `threaten`), and one
  that starts with `they_` what the other player did (`they_accept_vassalage`). The handlers (`on_<key>`) and the
  language model's texts (`sit_<key>`, `pair_<key>`) changed with them. An old name in a personality of yours is a
  mistake that tells you the new one; saved games keep their lines and handlers. The `style` and `attitude` keys
  (`demand_vassal`, `attack_threat`) are the same as before.

  | Until 0.2 | Now |
  |---|---|
  | `war_declared` | `they_declare_war` |
  | `betrayed` | `they_betray` |
  | `peace_accept` | `accept_peace` |
  | `peace_refuse` | `refuse_peace` |
  | `alliance_offer` | `offer_alliance` |
  | `offer_accepted` | `they_accept_alliance` (they take the AI's offer), `accept_alliance` (the AI takes theirs) |
  | `offer_withdrawn` | `they_ignore_offer` |
  | `tribute_thanks` | `they_send_tribute` |
  | `tribute_small` | `they_send_small_tribute` |
  | `capitulate_accepted` | `they_accept_capitulation` |
  | `capitulate_refused` | `they_refuse_capitulation` |
  | `attack_threat` | `announce_attack` |
  | `block_refuse` | `refuse_peace_their_ally` |
  | `block_refuse_own` | `refuse_peace_my_ally` |
  | `vassal_grumble` | `grumble_at_lord` |
  | `ask_lord` | `refuse_peace_as_vassal` |
- `offer_accepted` was said both when they took the computer player's alliance and when it took theirs; it is two keys
  now, so each can fit. New too: `refuse_alliance`, its no to an offered alliance, which was the no to a peace before
  (without a line of its own it still says `refuse_peace`).
- A saved game holds the personalities it is played with, compiled, with their bases - as it holds its scripts: files
  edited or removed later, or a newer version of the mod, change nothing in it. A save from before plays the files as
  they are now.
- `> persona reload` in the game's chat (or over the control pipe) reads the personality files again while a game runs,
  in a loaded one too: every AI goes on with its file as it is now and keeps what it remembers. With a mistake in a
  file nothing changes, and it says where the mistake is.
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
- `memory = { ... }` in `mod/computer.eeai`: what an AI remembers, by kind of event - its weight and how many minutes
  until half of it is faded, shaped by the traits (`war = { weight = 100%, fade => 40 * (150% - forgiveness) }`); a
  personality changes kinds with `merge memory = { ... }` (personalities README "memory"). An AI's opinion is what
  is left of those events - an ally attacked, threats (made, given in to, left empty), help in its wars and its
  losses count too; being allied or at war gives nothing by itself any more, only deeds count. A game saved
  before keeps its opinions as "earlier" in the screen's "Why:".
- `regard = { ... }` in `mod/computer.eeai`: how an AI sees each player - a role (protector, friend, ward, threat,
  rival, nobody, danger, enemy, prey) from the player's strength against its own (stronger, equal, weaker), its
  opinion and its trust (liked, unknown, disliked); a personality sets the borders and the role of each of the nine
  cells with `merge regard = { ... }` (personalities README "regard": Khan sees a weak stranger as prey, Livia as a
  ward). The diplomacy screen shows it under the opinion ("Sees you as: ward - weaker (0.2x), trusted"), lines ask
  for it with `role` and `trust`. The role decides whom an AI betrays: `attitude = { betray_prey = 100%, betray_ward = 0 ... }` in `mod/computer.eeai` is the
  share of its chance a minute by the role it sees its ally in (Khan turns on a ward too, at a quarter), instead
  of any weak ally it thinks less than 30 of; and it adds to its will for peace and alliances with that player
  (`ally_protector = 20%`, `ally_prey = -20%` ...: added to `peace_score` and `ally_score`; Livia takes in the
  weak, Khan makes no peace with prey). Giving in reads it too: `yield_<role>` divides the superiority that makes
  an AI capitulate and weighs a demand for vassalage in a treaty (`yield_protector = 150%`: sooner; 0 for the
  weaker roles: never, "it bows to no one it sees this way"; Khan hardly yields to one he hates, Livia bends
  early), and a vassal rebels by how it sees its lord (`betray_<role>`) instead of "unless it thinks 30 of it".
  The winner's side too: an AI takes another AI's capitulation by what such a vassal is worth to it (`vassal_<role>`
  plus the tribute's worth above 0 - by the peace score a winner took 2 of 22), and demands vassalage of an enemy
  itself once it is `demand_vassal` times as strong (Livia at twice, Khan at 2.5 times: "submit or be destroyed");
  new lines `demand_vassalage`, `accept_vassalage`, `refuse_vassalage`, `they_accept_vassalage`. Of you too: the demand stands as a
  card on the diplomacy screen ("demands: You: Becomes vassal", Accept / Reject; or set the AI to allied) - accepted,
  you are its vassal: allied, "Your lord" on the screen, free again by declaring war on it. With the demand an AI
  asks a share of what its vassal gathers (`demand_share`: 25%, Khan half - the card's second item; no vassal pays
  by itself, and a computer player that would submit but not at that price submits without). And whose land its
  soldiers go at: `attack_<role>` is what an enemy's building counts where the AI's force stands along its borders
  and where a push goes (`attack_prey = 150%`, `attack_ward = 50%`; 0: no push into their land - Khan takes the
  weak first, Livia starts no push at a ward). And whom it ends a peace with: an AI never did - now, at peace
  for 10 minutes with a player it sees as prey, an enemy or a nobody (`war_<role>`: times its chance a minute), it
  declares war, with its new line `break_peace`; not on one it shares an ally with, not while they pay it for the
  peace, not while it is at war with someone no weaker than itself. And it may threaten first:
  `threaten` is the share of such peaces it announces - a tribute, once (`threat_tribute`, of the resource you have
  most of), or of one it is four times as strong as a quarter of what they gather from then on (`threat_share`: a
  raw deal without a lord's protection, so only then) - or else war, its new line `threaten`. You have 3 minutes to
  answer (the diplomacy screen's card; with the game's own screen: set it to allied to pay), no answer is a refusal.
  Paid, the peace holds for 10 minutes - a share: while it runs; refused, it declares the war within a minute - unless it bluffed (`bluff`:
  the share of its threats it doesn't mean - the Fox's half; she also threatens where she couldn't afford the
  war). Its empty threats are counted as yours are. An AI threatened answers with `give_in_to_threat` or `defy_threat`.
- Allies of enemies (above): `attitude.common_ally` is what an AI adds to its `peace_score` for an enemy its ally
  is allied with (`=> 10% + 20% * loyalty`), `memory.ally_of_enemy` the point a minute its opinion of that ally
  loses; new lines `give_ultimatum` and `leave_ally_over_enemy` ({them}: the ally, {enemy}: whom it is about). The system line
  `block_unity` has {ally} now, `block_peace` another text.
- Nothing counts without end (above): a kind of `memory = { ... }` has a third member, `cap` - the points it holds
  at most (`help = { weight = 100%, fade => 60 * (50% + loyalty), cap = 50 }`; 100 without one). A personality that
  replaces a kind states it too.
- An ally that lets the other bleed (above): a new kind of `memory`, `idle_ally`, and a new line `complain_to_ally`
  ({them}: the ally, {enemy}: whom the AI loses the most to). A personality without the line fails the check.
- Vassals resent (above): a new kind of `memory`, `servitude`; a new row of `attitude`, `rebel_<role>` - a vassal's
  rebellion read the `betray` row before, and loyalty from 50% on no longer rules it out; a new line
  `resent_lord` ({them}: the lord). A personality without the line fails the check.
- Alliances end without a war (above): a new row of `attitude`, `leave_<role>` (times the chance a minute, (100% -
  loyalty) / 10; 0 never - README "attitude"), and a new line `end_alliance` ({them}: the ally). A personality
  without the line fails the check.
- No common enemy (above): `regard.common_cause` is how many minutes an AI's trust in an ally outlasts their last
  common enemy (`=> 5 + 20 * loyalty`); `me.trust(them)` is 0 after that.
- The spoils (above): `attitude.share_spoils` is the share of an ally's part of a new vassal's tribute an AI passes
  on (`=> 100% - greed`), `memory.spoils` what the ally thinks of the rest (weight `=> 50% + greed`); new lines
  `they_keep_spoils` and `pass_on_spoils` ({them}: the ally, {enemy}: the vassal), new system lines `spoils_share` and
  `spoils_resented`.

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
  ring is piled beside its Capitol. A continent is one land on foot: no ridge or forest walls a part of it off, and a
  wading way laid across the sea slopes off into the deep water at its sides instead of ending in a drop.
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
- Fixed a cause of games falling out of sync: citizens sent to the same place could take different ways on each PC.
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
