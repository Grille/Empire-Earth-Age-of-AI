// THE WRECKS' FALL (collect_remains.c includes it after the corpses' entries): a ship's or an aircraft's wreck as
// points on a frame - their forces, the water's and the air's, the ground, their pose and look
// THE SHIPS SINKING ([display] remains_physics, with remains_sink; the player, 2026-11-11: "i wonderd if we could make sinking
// ships more intretsing. maybe 4 points (one front, one back, and 2 in the middle to keep it upright) - each point has a
// buoyancy, 1 to 3 point get a negative buoyancy ... ships that sink similar to now, ships that fall over etc", the
// outcomes weighted, a wreck half out of the water in the shallows welcome). The game sinks every ship alike - it moves
// the unit itself, its animation still: turned about one axis to 36 degrees in 2 s, down at 0.28 tiles a second to
// 1.3 tiles under, 2 s still rotting, gone (logged 2026-11-11, a frigate: state 6000, then the rotting 6002 with a rot
// time of 2 s). Here a dead ship (its hit points at 0) is drawn by four floats of its own from its first sight on: bow and
// stern 0.8 of the way to its hull's ends along its longer side (the frame's bounding box, GEModel boxes), port and
// starboard as far to its sides, at its waterline; a rigid frame (their six distances held) under gravity, each float
// lifted by its buoyancy times how deep it lies (0 dry, 1 fully under over range: half under at rest), slowed by the
// water's drag, and stopped by the seabed under it at its keel's depth. Their buoyancy leaks away: all of them slowly to
// less than their weight (it goes down in the end), and by the plan of its serial (the same on every PC, the picture only)
// one or two fast to below nothing - a dive by the bow or the stern two thirds of the time (now and then with a list), a
// roll onto one side a third (the other side holding on longest). A quarter went down level until 2026-11-12 (the
// player: "a ship that sits level is indisguingisble from a alive one, but bow or stern must dip and/or its falling
// over"). Stepped by the game time (stands while paused),
// US_DT a step; kept after the game removes it as the other corpses, its time theirs from its death.
// A ship's fifth way (the player, 2026-11-12: "what would it take for a wrek to stqand up when sinking?" - "the middle
// buoyant so it stay at the waterline, with the other side rasing in the air"): a seesaw, US_SEESAW of them, the four
// above sharing the rest as before - its bow or its stern flooded at once to a little below nothing, its sides lifting
// US_SEESAW_LIFT (the middle carries the whole ship and that end's pull at the waterline: at 2 it went under with it)
// until they leak, late and slowly - one side from 3 - 6 s, the other 3 - 6 s after it, each over 14 - 22 s (both from
// 8 - 15 s over 10 - 20 until 2026-11-13, the player: "the seesaw looks a bit stiff, the middle should ease into the
// sinking a bit earlier", "also make one point fail before the other": it heels to that side as it settles) -, the
// other end's slow leak as any; the flooded end goes down, the other rises out of the water, it hangs about its middle
// and slides under. Not a submarine's or an aircraft's. Each float goes into
// the seabed by a depth of its own, up to US_DIG of the beam by the same plan (the player, the same day: "each point
// should have a random value how deep it can sink into the ground"): a wreck comes to rest unevenly buried, tilted.
// It goes on at the speed it had when it died (the player: "also let the unit keep its velocity on death"): the floats
// start with its last step's move along the water (us_velocity), the drag slows it, the seabed stops it.
// A fifth point, its ballast (the player: "a thried point in the middle that a bit lower than the others with a heigher
// wieght, to simulate a real ships balance better"): under its middle at US_LOW of the keel, US_BALLAST times a float's
// weight, no buoyancy of its own - the floats carry it (their lift times all the weight over theirs: half under at rest
// as before, the leaks' shares of the weight as before). Its weight below the floats rights a heeling hull; the frame's
// distances are held by the points' weights (the heavy one moves the least). Heeled past US_SHIFT the ballast breaks
// loose and slides to the low side over US_SHIFT_S, as a cargo shifts, and the hull stays over: held in the middle it
// rights every rolled ship as it fills (tried: all ten of a test came to rest upright, their sails out of the water).
#define US_PTS 5        // the four floats and the ballast (the last)
#define US_LOW 0.6f     // the ballast under the waterline: a share of the keel's depth
#define US_BALLAST 3.0f // its weight, a float's 1
#define US_SHIFT 0.8f   // the heel (its sine: 53 degrees) past which the ballast slides
#define US_SHIFT_S 1.5f // ... over this long (s), 0.8 of the way to the low side
#define US_SEESAW (1.0f / 6.0f)   // the ships that go down as a seesaw
#define US_SEESAW_LIFT 3.0f        // its side floats' buoyancy, fully under (g's), until they leak
// A SHIP BREAKING IN TWO (the player, 2026-11-13: "could ships split in halp on sink?", "short ones like fisihing boats
// shouldnt snap"): a ship US_SNAP_LEN tiles long or more draws it, US_SNAP of them (the pipe's wreck snap all / none /
// random), before the other plans. Kicked at its death (us_kick), US_SNAP_AT .. + US_SNAP_AT_RND s after it - the kick's
// turn begun, the halves take it on - it breaks (the player, the same day: "make the ship break the moment it dies after
// the kick"; 1.5 .. 3.5 s before, settling with slow leaks) at 0.45 .. 0.55 of its length: its entry the bow's half
// from then on and a new one the stern's (twin), each with four floats and its ballast of its own over its own stretch of the hull - as far as its
// hull's ends from its middle as a whole ship's - and all the rest the ship's, its pose and way at the break (both
// halves' points from the frame's pose then and a step before). The broken end's float floods at once, its far end
// holds longest, its sides between: each half stands up on its broken end and goes down by it; their broken ends drop
// (US_SNAP_DROP) and they drift apart (US_SNAP_PART). Each half drawn as a model of its own, made from the ship's when it is
// first drawn broken (render_units.c A BROKEN SHIP'S HALF: us_clip_tag). Not an aircraft's (a submarine's by its own shares: A SUBMARINE
// BREAKING); one met already sinking stays whole.
#define US_SNAP 0.3f
#define US_SNAP_LEN 1.5f
#define US_CUTS 4         // the places a hull breaks at, evenly over its range: ships of a kind broken at the same place
                          // share their halves' models (render_units.c uh_find; the player, 2026-11-17: "shouldnt the broken
                          // ship model be reused?")
#define US_SNAP_AT 0.25f
#define US_SNAP_AT_RND 0.15f
#define US_SNAP_DROP 0.3f   // tiles/s
#define US_SNAP_PART 0.12f  // tiles/s, each away from the other
// BREAKING ON THE SEABED (the player, 2026-11-13: "what do you think about a 50% chance a ship breaks apart after it hit
// seafloor?" - "yes"): a ship long enough that doesn't break at its death draws it again, US_SNAP_FLOOR of them (the
// pipe's wreck floor all / none / random), and breaks at its first touch of the bottom going down faster than US_FLOOR_V
// (one that settles gently stays whole), lying as it hit: its halves go on as broken halves do (their broken ends
// flooded, their far ends holding: one may stand up again - flooded through at once they dropped, jarring: the player,
// "dont do that ... them standing up etc based on their simulation isnt nercesarly a problem"), their broken ends sunk US_FLOOR_SAG deeper into the seabed, one side of each a little (a list), drifting apart
#define US_SNAP_FLOOR 0.5f
// A SUBMARINE BREAKING (the player, 2026-11-13: "next subs a 50% chance to break apart on death (a modifer not an extra
// mode) and a 100% when they land on the floor"): as a ship's, by these shares, its own way down kept (its leaks; it
// hangs at its depth until they take it down)
#define US_SNAP_SUB 0.5f
#define US_SNAP_FLOOR_SUB 1.0f
#define US_FLOOR_V 0.05f    // tiles/s
#define US_FLOOR_SAG 0.12f  // tiles
#define US_FLOOR_STEPS 10  // the steps after its hit it breaks: the hit's change of its way and turn gone through all its
                           // points (the player, the same day, the halves broken at the hit: "the part hitting the floor
                           // overreacts and the other continues its part usualy sliding into the other piece" - "break
                           // the ship apart a few steps after the sea floor hit, than the new speed rotation etc could
                           // travel trough all points": the hit stopped the one float that touched, and the halves'
                           // poses made of that turned that one too hard while the other kept all its way)
// A SPACESHIP'S WRECK (the player, 2026-11-13: "how dou you think we should handle spaceships? right now they just stop
// and explore, than fade out in a second, i would say they explode break into 2-3 burnt pieces that each get a kick,
// (tendential downwards) that drift for a bit before a secondary explosion clears the debries" - "fighters should break
// to, i would increase the drifting to 10-30 seconds"): an Art of Conquest spaceship (its classes spaceship, space
// transport, planet spaceship) is a wreck of ours as an aircraft is - no drag, its ground a planet's only (over space
// nothing holds it), drawn burnt from its death (the game's death texture) - but with no air: no wings, a pull down of
// US_SPACE_G. Kicked at its death, it breaks US_SNAP_AT .. + US_SNAP_AT_RND s after it into two pieces, or three when
// it is US_SPACE_LEN3 tiles long or more (cuts at about a third and two thirds), each its own entry with its floats over
// its own stretch: each kicked again - its end away from the middle along the ship (US_SPACE_PART), sideways and up or
// down (US_SPACE_SIDE), down (US_SPACE_DOWN), a spin of its own (US_SPACE_SPIN) - drifting until its blast, US_BOOM_AT ..
// + US_BOOM_RND s after the death, each piece its own: the ship's death effect made where it is, and it is gone. A piece
// that comes down on a planet blows up there.
#define US_SPACE_G 0.02f      // tiles/s^2
#define US_SPACE_LEN3 1.5f    // tiles
#define US_SPACE_PART 0.25f   // tiles/s, half to 1.5 times
#define US_SPACE_SIDE 0.12f   // tiles/s, either way
#define US_SPACE_DOWN 0.1f    // tiles/s, half to 1.5 times
#define US_SPACE_SPIN 0.8f    // radians/s, half to all of it about an axis drawn
#define US_KICK_SPACE 0.4f    // radians/s about each axis at its death, half to all of it, either way
#define US_BOOM_AT 10.0f
#define US_BOOM_RND 20.0f
internal int uc_is_space(int k) { return k == CLS_SPACESHIP || k == CLS_SPACE_BUILDING || k == CLS_SPACE_TRANSPORT || k == CLS_PLANET_SPACESHIP; }
// THE SPACE CARRIER AND THE BUILDINGS IN SPACE (the player, 2026-11-26: "the space carrier, aswell as the 3 space buildings
// dont have the new death animations yet"): the Space Carrier is a unit of the class space building (32), left out of
// the spaceships' classes; the Space Dock, the Space Turret and the Orbital Space Station are plain buildings (class 2)
// standing in space - a building whose middle stands on a space tile (rg_space_tile) is a spaceship's wreck too: over
// space no ground to sink into, it breaks into burnt pieces that drift and blow up
internal int rg_space_tile(const void *mesh, int x, int y);   // render_ground.c
// THE GROUND IGNORES SPACE (the player, 2026-11-28: "the ground colison points of ships and planes should ignore space"):
// a space tile is a tile of the map with a height of its own far down, and every wreck's ground read there - a ship's
// floats on the bottom, an aircraft's middle, a piece's dig, the splash's test of water - took it for ground or seabed.
// Ground is a tile of the map that is no space; over space a wreck goes on down (a spaceship's piece blows up in time)
internal int us_ground_at(const void *mesh, float x, float y) {
    int tx = (int)floorf(x), ty = (int)floorf(y);
    return mesh_has_tile(mesh, tx, ty) && !rg_space_tile(mesh, tx, ty);
}
// THE SINKING ONLY UNDER WATER (the player, 2026-11-29: "i noticed that the ground sinking meses things up a bit, ground
// sinking only for underwater - start gradualy and let it reach full strength by -4 depth"): how deep point i goes into
// its ground at height ground - its drawn dig (k->dig) by the ground's depth, none at 0 and above (land: an aircraft
// on it, a ship on a beach), all of it from US_DIG_FULL down, plus how deep it already lay (k->dug: never pushed out).
// US_DIG_FULL in the editor's height units (half the map's height step, 0.204 tiles; the player, 2026-12-06: "is it
// editor height?" ... "yes, try -2 editor units") - 4 tiles (about 20 of them) before: the bay's seabed 0.4 - 2.6 tiles
// down gave the wrecks 10 - 65 % of their dig, few ever all of it
#define US_DIG_FULL 2.0f
internal float us_dig(const uc_corpse *k, int i, float ground) {
    ee_map *map = game_map();
    float unit = map ? 0.5f * map_get_height_step(map) : 0.0f;
    float f = unit > 0.0f ? -ground / (US_DIG_FULL * unit) : 1.0f;   // (no map: no ground to dig into either)
    return k->dig[i] * (f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f) + k->dug[i];
}
// WATER ONLY OVER A SEABED (the player, the same day: "the water colliders have a similar problem, planes falling into
// space hit "water" and even bofre they could hit water under flat land. water colliders should only be armed if the
// terrain height at their current position is bellow 0"): a point was wet by its height alone, under the water's level
// - a plane falling into space floated there, one over flat land at 0 met its "water" in the ground. A point is wet only
// where the ground under it (no space) lies below 0; elsewhere it is in the air down to the ground, or falls on
// through space (without a map, as before: by its height)
internal int us_water_at(const void *mesh, float x, float y) {
    return !mesh || (us_ground_at(mesh, x, y) && mesh_z(mesh, x, y) < 0.0f);
}
internal int uc_space_building(const ee_unit_type *ty, const float *t) {
    return unit_type_get_class_id(ty) == CLS_BUILDING && rg_space_tile(map_mesh_at(game_map()), (int)floorf(t[3]), (int)floorf(t[7]));
}
// The Orbital Space Station's rot time is 0: the game takes it off in the step it dies, and the walk never met it dead
// (logged: met alive, then gone). A living building in space with none gets the Space Dock's (US_SPACE_ROT_MS) - its
// type's, and its complex unit's type's (AoC reads that one) - so its dead object stays the moment the wreck is made of;
// the other buildings with none are markers and the volcano, never in space
#define US_SPACE_ROT_MS 1000
internal void uc_space_rot(ee_unit_type *ty) {
    if (ty && unit_type_get_rot_time(ty) <= 0) unit_type_set_rot_time(ty, US_SPACE_ROT_MS);
}
internal int g_us_floor;   // the pipe's: 1 every ship long enough that doesn't break at its death breaks on the seabed, -1 none, 0 drawn
// its hull's top: this share of its model's height over the water, at most US_HULL_MAX (the models' own space: a
// sailing ship's 0 .. 1 to its masts' tops, a modern one's 0 .. 0.35 - 0.55; an Imperial battleship's lower sails hang
// to 0.2) - a piece of the model reaching under it along most of the ship is the hull, cut; one that doesn't (a sail,
// a mast, an oar) goes whole to one half
#define US_HULL_TOP 0.3f
#define US_HULL_MAX 0.15f
internal int g_us_snap;     // the pipe's: 1 every ship long enough breaks, -1 none, 0 drawn (US_SNAP)
// a ship's leaks a second on at its death (the player, 2026-11-12: "most shift take a second before they sink, makes
// sence, looks good, but sadly reduces readabilithy... maybe skip a second of the flooding simulation so tzhat certan
// point will drag down imediatly?"): its fast leak pulls at once, the slow ones a second sooner; an aircraft's clock
// from its first touch of the water as before
#define US_LEAK_HEAD 1.0f
// The blow that kills it (the player, the same day: "on death an units should get a bit of random rotation for a start.
// even if it levels out again, the kick is suposed to make clearer something happend"): it starts turning about its
// own axes, half to all of these (radians/s) by its serial, either way - the buoyancy and the drag level it out again
#define US_KICK_ROLL 0.8f    // about its length: a heel of up to about 25 degrees
#define US_KICK_PITCH 0.35f  // about its beam
#define US_KICK_YAW 0.3f     // about its up: slewed round
// an aircraft's (the player: "helicopters get a strong yaw kick, and airplanes an roll kick"): nothing in the air holds it
// back, the turn goes on until it hits - a helicopter spins down, an airplane rolls over
#define US_KICK_HELI_YAW 1.0f    // a start: its spin builds up as it falls (US_HELI_TWIST; 4 until 2026-11-12)
#define US_KICK_PLANE_ROLL 0.5f   // 2.5 until 2026-11-12: now its controls and its own turn (us_spin) show the hit
#define US_KICK_AIR_OTHER 0.2f   // its other two axes
// gravity (tiles/s^2); the ships' 3 until 2026-11-12, then 1 for the player to try ("just set it to 1 for a quick test,
// i wnat to play around with it"): buoyancy scales with it (the same depth afloat), the water's drag and the planing
// don't - sinking about 3 times slower, heeling and bobbing about 1.7, a ship under way rearing about 3 times higher
#define US_G 1.0f
// an aircraft's (the player, the same day: "reduce grafithy to 1 tile/s"): it falls slower, its spin or roll and its
// planing have longer to show before it hits; its float in the water scaled alike (buoyancy is lift x gravity)
#define US_G_AIR 1.0f
#define US_DT 0.01      // the step (s of game time)
// The water's drag by the hull's own axes (the player, the same day: "what do you think of adding a lift plane? ... real
// ships glide when they sink right?"): a hull slips along its length and is held across it - sideways, and through its
// deck and keel - so one going down by the bow or the stern glides on along its line instead of dropping (the Titanic's
// bow came to rest about 600 m from its stern), one that sinks level goes straight down, and its way at its death
// carries it on where its bow points (a slew of the kick doesn't drift it sideways). Until then by the world's axes:
// 0.5 along the water, 1.6 up and down. The air's alike every way.
#define US_DRAG 1.6f    // the water's across the hull (1/s), along its length, the air's
#define US_ALONG 0.35f  // a frigate at 0.8 tiles/s at its death coasts about 2.3 tiles
// Its turning held harder still (the player: "the plane should heavely discurage quick rotation underwater right?"):
// a turning hull sweeps its whole flanks through the water, its ends the most - its points' way about their middle
// (by their weights; the way of the whole kept) slowed by US_TURN times how much of it is under. With the drag
// alone a leaking bow pivoted a frigate on end in about a second, and a diver at a slant now stays slanted longer.
#define US_TURN 8.0f    // 1/s, wholly under (4 hardly slowed the pivots)
// A hull under way lifts its leading end (the player: "how about an slight upwards rotation scaled by speed?"): as a
// boat planes, the water pushes the end it moves toward up and the other down - a pair, nothing lifted as a whole -
// by its way along its length, the bow going ahead, the stern going astern, as far as each end is under. A ship
// killed under way rears a little and settles as it slows; a dive's glide is flattened a little.
#define US_RISE 3.0f    // the push (tiles/s^2) per tile/s: about 5 degrees at a frigate's 0.8 tiles/s
#define US_RISE_TOP 2.0f   // tiles/s: no more than this counted (a ship of 170 rears, it doesn't flip)
// AN AIRPLANE'S WINGS AND FINS in the air (the player, the same day: "lets disable the plaing for planes in the air,
// underwater it could make for a nice dive"; then "keep the middle point as a coliider only, no lift. add 4 new points,
// two for each horizontal wing and one for the yaw wing. they are towards the back of the plane. the 4 point is a pure
// weight placed in the front", and "2 extra point for the main wings? along the center of weight? the ideas is that the
// wing points can be disabled or weakend randomly, to simulate failing wings"). Each surface point cancels its own way
// through its surface (its up: length x span; the fin's: its span) as far as it is dry - each point on its own, so the
// surfaces turn it: a dart, its weight ahead of its fins, turns its nose into its way; it falls as a thing thrown, its
// nose following the curve. The wings are its side floats (at the middle of its length: no pitch of their own), so a
// sinking plane is held up and noses over slowly - a glide that steepens; a weak wing drops, it rolls toward it and
// spirals in; both whole hold a roll back (the kick's levels out). No planing in the air (in the water as a ship's).
#define US_PTS_AIR 9    // the floats, the ballast; the tailplane's port and starboard points, the fin's, the nose weight
#define US_WING 16.0f   // a wing point's (1/s, wholly in the air)
#define US_TAILPLANE 12.0f
#define US_FIN 12.0f
// A FIN AND A RUDDER (the player, 2026-11-28: "the planes have nothing that prevent horizontal movement across right?
// that was the tailfins job but thats a control surface now", then "build the fin and rudder split"): the whole fin
// turned by the yaw pushed nothing once the air ran along it - a plane at yaw 30 skidded 30 degrees sideways all the
// way down. Now the fin stands straight (its span: it holds the tail's way across at US_FIN) and a rudder on the same
// point, turned by the yaw, pushes at US_RUDDER: the two balance at a small skid (a third: about a quarter of the
// yaw) and the plane turns by it. Logged (P-51s shot down in flight, base 10, pitch 10): at yaw 30 the skid 30 degrees
// before, 8 now, and it turns 6 - 14 degrees/s (it didn't turn at all: -2 .. 6 as at yaw 0); at -15 13 before, 5 now
#define US_RUDDER 4.0f
// A surface's push is across the plane's flight path, a share of it braking (the player, 2026-11-12: "roll is very
// unstable, instead of rolling properly it start to tumble very quickly", "its the base 4", "also it stillloses speed
// on death"): pushed along its own up, a surface tilted by a degrees braked the plane by sin(a)^2 of its way - at
// roll 45 two flat plates into the wind, 45% of its energy gone in 2.5 s, and with the base the two wings at 49 and
// -41 degrees braked unequally (0.57 against 0.43) and yawed it into a tumble (logged, P-51s in level flight). Now
// the part of each push along the flight path (the points' mean way: a turn about its middle stays held whole) is
// left out but US_SURF_DRAG of it when it brakes
#define US_SURF_DRAG 0.1f
// Its surfaces meet the air at angles of their own (the player, the same day: "no plane started rotating, are you sure
// the brocken wings work?" - a surface that only cancels the way across it pushes nothing once the tail has turned the
// nose into the way, so a weak wing made no difference after its first second; then "maybe disabeling/softening wings is
// the wrong lever, your (8 degrees nose-up) ... add a random number ... the same for the tailfins, instead of just not
// doing their job when failing they stear the plane. pitch the plane up and stall it, yaw it into a trun"): each
// pushes by the speed along it, across its tilted surface. Each wing between 8 degrees front up and 6 front down (by
// its serial, us_wings): two alike glide, two apart roll it; the tailplane pitches its nose up (a stall: it rears and
// sinks, slowed by its wings across the way) or down, the fin yaws it into a turn.
// Since the same day no surface draws its own angle (the player: "the airplanes dont make me happy yet, disable the per
// point randomness. the planes points should get feed 3 angle values: roll ... pitch ... and a yaw value"): every
// plane alike, its wings at a base angle (front up: the glide) plus the roll on the port wing and minus it on the
// starboard one, the tailplane's two points at the pitch, the fin at the yaw - degrees, set by the pipe's wreck plane
// for the planes killed from then on (the player tries them before any is drawn at random). Then drawn (the player:
// "4 lift is good as a modifier. roll: -30 to 30 pitch: -5 to 30 yae -30 to 30 would be the random values i would
// try"): the base the same for all, the three by its serial, even over these ranges - unless the pipe fixed them. The
// base 10 since 2026-11-20 (the player: "set it to 10"; 4 before)
internal float g_us_ctl[4] = { 10.0f, 0.0f, 0.0f, 0.0f };   // base, roll (+ port wing up: it banks right), pitch (+ nose up), yaw (+ nose right)
internal int g_us_fixed;   // the pipe's: roll, pitch and yaw g_us_ctl's for every plane, not drawn
#define US_RND_ROLL 30.0f      // degrees, either way
#define US_RND_PITCH_LO -5.0f
#define US_RND_PITCH_HI 30.0f
#define US_RND_YAW 30.0f
// ITS ENGINE RUNS ON (the player, 2026-11-20: "right now planes lose trust imediatly, how about a random value 0 -10
// seconds where they still acelerate in the direction they are pointing if bellowe their max speed?"): for 0 ..
// US_THRUST_S after its death (by its serial) each of its points dry in the air is pushed along its nose by US_THRUST
// while its way along it is under its top speed (its type's, the faster of its stats') - a dying plane flies on its own
// course for a while, its controls (the base, roll, pitch, yaw) steering it, before it glides down
#define US_THRUST_S 10.0f
#define US_THRUST 1.0f      // tiles/s^2: as the pull down
// A HELICOPTER'S FALL (the player, 2026-11-12: "now lets improve the helicopters, bougancy, some other ideas?", then
// "yes do 1- 4": it floats a little and rolls over, its rotor holds it, its spin builds up, its rotors turn until it
// hits). Six points: the floats, its ballast high - its engine and rotor over its cabin: top-heavy, a helicopter in
// the water rolls over and floats on its back before it goes, as ditched ones do - and its rotor's hub at its top.
// Its floats carry it briefly (US_HELI_FLOAT, leaking at US_HELI_LEAK of a ship's times). The hub's way through the
// rotor's disc is slowed by US_ROTOR times its hold, 0 .. 1 by its serial (autorotating down slowly, or dropping), and
// a little every way (held at its top it falls upright, a shuttlecock); the disc tilted up to US_DISC_TILT any way
// drifts it off sideways as it sinks.
// Its main rotor's torque, no tail rotor to hold it, turns it about its up the more the longer it falls (US_HELI_TWIST,
// the same way for all: their rotors turn alike), and its rotors turn on until it hits or is wet - all of it in the air
// only. Its rotors are its graphics' turned
// models, an Apache's the first values of its list a (logged: the main rotor's +7 radians/s, the tail rotor's -3.5,
// no parts): falling dry, they are the game's own while it is met, each one's rate measured, and on by those rates
// while it isn't (out of the view, or taken off where the game's copy lands); held from its hit or its first wet on
#define US_PTS_HELI 6       // the floats, the ballast (high), the rotor's hub
// A FLIER THAT SHATTERS (the player, 2026-11-12, of the Ares: "they have an shatter animation when hitting the ground, but
// its triggerd by the game, not by us, and it also triggers when hitting the water surface. it should only trigger when
// hitting land, and the remains position has to be corected than to sit properly on the terrain"). The game lets an
// Ares down to z 0 - the water's surface too - and there switches it to its death animation (5: its pieces flying
// apart, played as it dies and again from the start of its 14 s rot, then held; logged),
// while the wreck drawn here still fell, slowed by its rotor: it burst in the air and its pieces sank with the floats.
// A helicopter whose type has a rot time and a death animation of more than one frame is drawn with its animation at
// its death until its wreck hits land; from then its death animation plays once - its own stretch of its model's
// frames at its own frames' time (anim_first .. anim_last, anim_frame_ms: an Ares' 0 .. 15 at 97 ms, an Apollo's 14 ..
// 29 at 60; the model's every frame at the Ares' 95 ms until the same day showed an Apollo's other frames 0 .. 13
// first, rising - the player: "apol is a bit weired, on hitting the ground it get the death texture, moves up a bit,
// and than shatters after a second maybe") - and holds its last frame, upright on the ground under its floats,
// turned as the wreck lay. In the water it never shatters (it sinks whole), and it is never drawn burnt
#define US_SHATTER_ANIM 5
#define US_SHATTER_MS 95.0f   // a frame's time when its graphics give none
#define US_HELI_FLOAT 1.6f  // buoyancy, fully under (g's)
#define US_HELI_LEAK 0.3f   // its leaks' start and length: a share of a ship's (afloat a few seconds)
#define US_HELI_HIGH 0.6f   // the ballast at this share of its height over its floats
// ... and only once in the water (the player, 2026-11-29: "the helicopter ballast should only activate once the core
// collider hit the water surface"): until its ground collider (its middle, up its body) comes down to the water's
// surface over water its ballast weighs US_HELI_BALLAST_DRY of a float - it rides along, the falling helicopter not
// top-heavy - then US_BALLAST (ballast_on). Logged (Apaches killed in the air, Continental seed 5): over the water it
// weighed from 5 - 8 s on and they rolled over sinking as before; over land two of three had rolled onto their backs on
// hitting, now one landed on its skids and one tipped over; their rotors hold more of them - 1.15 up at 4 s, 0.72 before
#define US_HELI_BALLAST_DRY 0.1f
#define US_ROTOR 12.0f      // 1/s, a whole hold
#define US_ROTOR_SIDE 3.0f  // 1/s, the hub's every way, a whole hold
#define US_ROTOR_W 2.0f     // the hub's weight, a float's 1
#define US_DISC_TILT 12.0f  // degrees, the most
#define US_HELI_TWIST 1.5f  // radians/s^2: about 4.5 radians/s after 3 s
#define US_TAIL_SPAN 0.35f   // the tailplane's half span: a share of the wings' (a P-51's: 4 m to 11 m)
#define US_FIN_W 0.5f   // the tail's points' weights, a float's 1
#define US_NOSE 2.0f    // the nose weight's
#define US_AIR 0.3f
#define US_FLOAT 2.0f   // a float's buoyancy, fully under (g's): half under at rest
#define US_SUB_FLOAT 1.0f   // a submarine's: it hangs at its depth (all under) until the leaks take it down
#define US_DIG 0.6f     // the deepest a float goes into the seabed: a share of the beam
#define US_DIG_AIR 0.1f // ... an aircraft's into the ground (a flat thing: 0.6 buried it whole)
// an aircraft's ground collider up in its body (us_step's end; the player, 2026-11-12: "the ground collider should be
// placed a bit heigher, so that upright crashes sink in a bit and upside ones dont completly vanish"): at the floats -
// its model's foot - an upright one stopped on its skids or belly, untouched, and one on its back went in to its
// floats, its whole body buried
#define US_HIT_HIGH 0.35f   // of its model's height over its foot
// ITS CROWN (the player, 2026-11-29: "add a new contact point a good bit above the center, its a pure collider (no
// boyancy or weight) so that fliped over ships dont vanish in the ground, planes and helicopters should use it too"):
// a point k->crown up its body from its floats' middle - a ship's hull's top (its deck: the masts go in), an
// aircraft's US_CROWN_AIR of its model's height - that never moves itself: on its ground (no space) the whole wreck is
// held up by as much as it went in, its way down there gone and dragged along it as a float is. A ship on its back lies
// on it. Since the same day a float of its own (us_crown: ITS CROWN A FLOAT)
#define US_CROWN_AIR 0.8f
#define US_CROWN_BIT 4   // its bit among its floats' (gnd_off, gnd_hurt, touched, floor_on; us_touch's i)
internal int us_crown_at(const uc_corpse *k, float *c);   // below
internal void us_crown(uc_corpse *k, const void *mesh, float dt, uint8_t *held, uint8_t *snap);
// ITS FLOATS ON THE GROUND TOO (the player, 2026-11-28: "planes have only one ground collider today, what if the floats
// also had ground collision? but with a speed limit, over it the point is part of the sim for one tick and than
// breaks/disables. the center point stays as stuck point"): an aircraft's four floats - an airplane's nose, tail and
// wing tips, a helicopter's skids - are held on the ground (a tile of the map, no space) as a ship's on the seabed, dug
// in by their dig, dragged along it. One that comes down on it faster than g_us_gnd_v (tiles/s, straight down) is held
// that step only and then broken: it goes through the ground from then on - a crash's first touch turns the wreck (a
// nose in lifts its tail, a wing tip rolls it) before its middle hits; a slow one stays held, the wreck tips onto it and
// settles - unless one of its floats has broken already: then the others break at any touch. Between the two a damaged
// float (A DAMAGED FLOAT). Its middle's hit still ends it; held up on its floats the middle may never get down, so a wreck none
// of whose points moved further than US_REST_D for US_REST_S while a float is held ends there too - as a hit, its crash effect on land (the
// player, the same day: "if a plane comes to rest on its floats it also should explode (on land) also give it some
// time before you frezze it as resting"; at once and without it before). The pipe's wreck ground sets the limit. 1 (logged, P-51s shot down over land and Apaches killed in the
// air): a P-51's floats came down at 1 - 2+ and broke - on its nose, its tail up, as before; an Apache's skids at
// 0.35 - 0.55 held, it settled on them in 1 - 2 s; at 0.3 every one broke (no change), at 2 the planes slid on their
// noses for up to 4 s and lay flatter
internal float g_us_gnd_v = 1.5f;   // (1.5 the player's, 2026-11-29: "increse the max speed to 1.5", with A DAMAGED FLOAT below it)
internal float g_us_hurt_v = 0.6f;   // (A DAMAGED FLOAT: the pipe's wreck ground's second value)
// AT REST BY ITS PLACE (the player, 2026-11-29: "airplanes come to rest quickly after a float hit ground, giving them no
// opertunithy to fall over"): by how far its points went since the window began, not by their way - a wreck tipping
// over from where it balanced (a P-51 on its nose) starts slowly, its floats' middle at 0.07 - 0.09 tiles/s for half a
// second and the window under US_REST_V (0.1 tiles/s, its floats' mean way) counted on; one shaking in place (us_rigid:
// 0.02 - 0.07 tiles/s each float) goes nowhere. Up and down only: falling over turns it, its points' heights change;
// held on the ground wrecks crept along it at about 0.03 tiles/s, their heights kept (a P-51 lying on its tail, a wing
// and its crown, an Apache on its skids: by every way 4 - 33 s later than by their way). Stricter the same day, for
// ships too (the player: "for rest to trigger the wreck should not move or rotate much for at least 5 seconds"): by
// every way again - no point further than US_REST_D from where it was, which a turn moves too -, over 5 s (1.5 before,
// by the heights alone); a ship's wreck at rest on the seabed is no longer stepped (it was until the game took it
// away), not while its floats still flood or a break into halves is to come; one half at rest is no longer pushed by
// the other. Wrecks crept along the ground at 0.01 - 0.04 tiles/s for a minute and more, never at rest so: not the
// ground or the links (they keep the middle's place by the weights) - the crown's lever (THE CROWN PUSHES NO WAY), a
// helicopter's rotor and an airplane's surfaces on the ground (A WRECK ON THE GROUND GLIDES NOT); without them a lying
// wreck's last way dies out in a second or two (the drag of its held floats), 0.001 - 0.007 tiles/s left
#define US_REST_D 0.04f   // tiles: the most a point may go from its place at the window's start
#define US_REST_S 5.0f    // s within it, a float held all the while
#define US_FAST 1.5f    // a move between its poses faster than this times its top speed (at least US_JUMP tiles/s)
#define US_JUMP 4.0f    // was no sailing but a jump: a ship of 170 tiles/s stopped dead at a fixed 4 (the player)
// the ships on the water and the submarines (the player, the same day: "next add subs to the system"): a submarine's
// floats at its hull's middle height, neutral (US_SUB_FLOAT) - it hangs at its depth until the leaks take it down
internal int uc_is_aircraft(int k) {
    return k == CLS_AIRPLANE || k == CLS_HELICOPTER || k == CLS_HELICOPTER_TRANSPORT || k == CLS_HELICOPTER_PRIEST;
}
// ITS LAST POSE ALIVE (the player, 2026-11-30, of a jet stuck nose first in the ground by its airport: "planes that
// start from the ground and are killed turn horizontal downwards, thats game behavior that shoudl be disabled"): the
// game's crash step (EEPMAirplane's vf12) turns a dead airplane's nose down each tick - in the air toward 72 degrees
// under the horizon, on the ground (its height 0 or less) at once to 90 -, and its wreck took the game's pose as the
// walk first met it dead: after a tick of that step it started pointing down (it lay level when the walk came first, as
// in the tests: killed taking off it started at the climb's 30 degrees up, the game's own corpse 72 down). The walk
// keeps each living aircraft's turn here (its serial's slot, the last of its frames), and the wreck starts with it -
// at its place now: the step moves it little in a tick
#define UC_AIR_POSES 512
typedef struct { int32_t serial; double at; float r[9]; } uc_air_pose;
internal uc_air_pose g_uc_air[UC_AIR_POSES];
internal void uc_air_alive(int32_t serial, const float *t) {
    uc_air_pose *a = &g_uc_air[(uint32_t)serial % UC_AIR_POSES];
    a->serial = serial, a->at = g_uc_now;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) a->r[i * 3 + j] = t[i * 4 + j];
}
// its turn put into t (rows; its axes the columns: across, forward, up) if the walk saw it alive within the last
// second; else, met first in the crash step's dive (its nose more than US_DIVE under the horizon - a living aircraft's
// never is: the step's own limit is 72), levelled on its heading (its nose's way, its up's for a nose straight down)
#define US_DIVE 0.94f   // the sine: about 70 degrees
internal void uc_air_last(int32_t serial, float *t) {
    const uc_air_pose *a = &g_uc_air[(uint32_t)serial % UC_AIR_POSES];
    if (a->serial == serial && g_uc_now - a->at >= 0.0 && g_uc_now - a->at <= 1000.0) {   // (not an earlier game's)
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++) t[i * 4 + j] = a->r[i * 3 + j];
        return;
    }
    float len[3], f[3], u[3];
    for (int c = 0; c < 3; c++) len[c] = sqrtf(t[c] * t[c] + t[4 + c] * t[4 + c] + t[8 + c] * t[8 + c]);
    if (len[1] < 1e-6f || len[2] < 1e-6f || t[9] / len[1] > -US_DIVE) return;
    for (int j = 0; j < 3; j++) f[j] = t[j * 4 + 1] / len[1], u[j] = t[j * 4 + 2] / len[2];
    float h[2] = { f[0], f[1] }, lh = sqrtf(h[0] * h[0] + h[1] * h[1]);
    if (lh < 0.2f) h[0] = u[0], h[1] = u[1], lh = sqrtf(h[0] * h[0] + h[1] * h[1]);
    if (lh < 1e-6f) return;
    h[0] /= lh, h[1] /= lh;
    const float fw[3] = { h[0], h[1], 0.0f }, up[3] = { 0.0f, 0.0f, 1.0f }, ac[3] = { h[1], -h[0], 0.0f };   // (across: forward x up)
    for (int j = 0; j < 3; j++) t[j * 4] = ac[j] * len[0], t[j * 4 + 1] = fw[j] * len[1], t[j * 4 + 2] = up[j] * len[2];
}
// ... and the aircraft (the player: "i want helicopters and airplanes to use the same system, with the difrence betwen
// water and air being just the drag. aiplanes mayb could also have boyancy that only drains once they hit water, so
// they raise up a bit before sinking"). The game glides a plane shot down to the ground over about 3.5 s (its dying
// state 6000, on forward), then it lies as a wreck for 30 s; a helicopter it lets down at about a tile a second and
// removes at the ground (rot time 0; logged 2026-11-11, P-51, B-17, Apache). Here it falls from where it was hit
// with its way and the kick, through the air's light drag, onto the ground or into the water: an airplane floats there
// as a ship does, its leaks' clock from its first touch of the water (it comes up before it goes down), a helicopter
// has no buoyancy. Its length is its model's y (the way it faces; a fighter is wider than long), a tilt is no sign of
// its going down (it banks in flight), and it digs into the ground by US_DIG_AIR of its span at most.
// Not a fish: its class a ship's (it moves on the ships' model), killed by a fishing boat's first hit (1 hp) it was taken
// for a wreck and went down under the boats fishing it - the game leaves it where it swims until its food is gone (the
// player, 2026-11-13: "fisherboats kill the fish and now the fish sinks to the seafloor where it cant be reached", "fish
// have no death animation, they just stay where they are und vanish when the resource is fully gathered")
internal int uc_is_ship(const ee_unit_type *ty) {
    int k = unit_type_get_class_id(ty);
    return (class_is_ship(k) || k == CLS_SUBMERGED_NAVAL || uc_is_aircraft(k) || uc_is_space(k)) && unit_type_get_family(ty) != KIND_FISH;
}
// a float's lift for its buoyancy (us_step): its share of all the weight - its floats carry the ballast too
internal float us_w(const uc_corpse *k, int i);   // below
internal float us_carry(const uc_corpse *k) {
    float carry = 0.0f;
    for (int i = 0; i < k->n; i++) carry += 0.25f * us_w(k, i);
    return carry;
}
internal float us_rnd(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return (float)(*s >> 8) / 16777216.0f; }
// a break's place in its range (0 .. 1) by the stream: one of US_CUTS
internal float us_cut_at(uint32_t *s) { return floorf(us_rnd(s) * (float)US_CUTS) / (float)(US_CUTS - 1); }
// a stream's start by a serial, its bits mixed whole (salt: the stream's own): a product alone drew alike for ids a power
// of two or a few apart - the leaks' plan climbed evenly with the id and wrapped round, three neighbours the same way
// down and ids 32 or 64 apart dozens alike (the player, 2026-11-12: "it seems ships of the same type nerly always pick
// the same sinking": built in a batch among other units)
internal uint32_t us_seed(int32_t serial, uint32_t salt) {
    uint32_t s = (uint32_t)serial ^ salt;
    s ^= s >> 16, s *= 0x7FEB352Du, s ^= s >> 15, s *= 0x846CA68Bu, s ^= s >> 16;
    return s;
}
// a point's weight (a float's 1): the ballast, a helicopter's hub, an airplane's tail points and nose weight
internal float us_w(const uc_corpse *k, int i) {
    return i < 4 ? 1.0f : i == 4 ? (k->heli && !k->ballast_on ? US_HELI_BALLAST_DRY : US_BALLAST) : k->heli ? US_ROTOR_W : i == 8 ? US_NOSE : US_FIN_W;
}
// a helicopter's rotor by its serial (a stream of its own, hashed): its hold even 0 .. 1, its disc's tilt any way
internal void us_rotor(uc_corpse *k, int32_t serial) {
    uint32_t s = us_seed(serial, 0x27D4EB2Fu);
    k->rotor[0] = us_rnd(&s);
    float dir = 6.2831853f * us_rnd(&s), a = sinf(US_DISC_TILT * us_rnd(&s) * 3.14159265f / 180.0f);
    k->rotor[1] = a * cosf(dir), k->rotor[2] = a * sinf(dir);
}
// a held turn for the record (kind: 0 a part's, 1 list a's, 2 list b's first value): a falling helicopter's on by its rate
internal uint32_t us_turn(const uc_corpse *k, int kind, int32_t i, uint32_t held) {
    if (!k->ship || !k->heli || k->turn_ms <= 0.0) return held;
    float f;
    uint32_t r;
    memcpy(&f, &held, 4);
    f = fmodf(f + k->turn_rate[kind][i] * (k->spin_t - k->turn_at), 6.2831853f);
    memcpy(&r, &f, 4);
    return r;
}
// ... the game's turn now into held, its rate from the one held dms ms before (the shorter way round)
internal void us_turn_seen(float *rate, uint32_t *held, uint32_t now, double dms) {
    float a, b;
    memcpy(&a, held, 4), memcpy(&b, &now, 4);
    if (dms > 0.0 && dms < 500.0) {
        float d = b - a;
        d -= 6.2831853f * floorf(d / 6.2831853f + 0.5f);
        *rate = d / (float)(dms / 1000.0);
    }
    *held = now;
}
// an airplane's surfaces' angles from its controls: the base and, drawn by its serial (a stream of their own, its seed
// hashed: ids one apart drew nearly alike by a product alone) or the pipe's, its roll, pitch and yaw
internal void us_wings(uc_corpse *k, int32_t serial) {
    const float rad = 3.14159265f / 180.0f;
    float roll = g_us_ctl[1], pitch = g_us_ctl[2], yaw = g_us_ctl[3];
    if (!g_us_fixed) {
        uint32_t s = us_seed(serial, 0x165667B1u);
        roll = US_RND_ROLL * (2.0f * us_rnd(&s) - 1.0f);
        pitch = US_RND_PITCH_LO + (US_RND_PITCH_HI - US_RND_PITCH_LO) * us_rnd(&s);
        yaw = US_RND_YAW * (2.0f * us_rnd(&s) - 1.0f);
    }
    k->tilt[0] = sinf((g_us_ctl[0] + roll) * rad), k->tilt[1] = sinf((g_us_ctl[0] - roll) * rad);
    k->tilt[2] = sinf(pitch * rad), k->tilt[3] = sinf(yaw * rad);
}
// the pipe: wreck plane [<base> <roll> <pitch> <yaw> | random [<base>]] - a falling airplane's controls (degrees,
// -45 .. 45) for every plane killed from then on, or drawn for each again; without more what they are
// ...; wreck snap [all | none | random]: which ships long enough break in two (A SHIP BREAKING IN TWO); wreck ground
// [<break tiles/s> [<damage tiles/s>]]: the speeds down over which an aircraft's float breaks on the ground (ITS FLOATS ON THE
// GROUND TOO) and is damaged (A DAMAGED FLOAT)
internal int g_um_fall;   // collect_remains_masts.c
internal int g_ut_mode;   // collect_remains_machines.c
internal void cmd_wreck(char *out, const char *args) {
    char mode[16] = "", word[16] = "";
    float v[4];
    int n = sscanf(args, "%15s %f %f %f %f", mode, &v[0], &v[1], &v[2], &v[3]), nb = 0;
    if (!strcmp(mode, "snap")) {
        if (sscanf(args, "%*s %15s", word) == 1) {
            if (!strcmp(word, "all")) g_us_snap = 1;
            else if (!strcmp(word, "none")) g_us_snap = -1;
            else if (!strcmp(word, "random")) g_us_snap = 0;
            else { REPLY("error: usage: wreck snap [all | none | random]\n"); return; }
        }
        if (g_us_snap) REPLY("ok: ships of %.1f tiles or longer break in two: %s\n", US_SNAP_LEN, g_us_snap > 0 ? "all" : "none");
        else REPLY("ok: ships of %.1f tiles or longer break in two: %.0f%% of them, drawn by their ids\n", US_SNAP_LEN, US_SNAP * 100.0f);
        return;
    }
    if (!strcmp(mode, "floor")) {
        if (sscanf(args, "%*s %15s", word) == 1) {
            if (!strcmp(word, "all")) g_us_floor = 1;
            else if (!strcmp(word, "none")) g_us_floor = -1;
            else if (!strcmp(word, "random")) g_us_floor = 0;
            else { REPLY("error: usage: wreck floor [all | none | random]\n"); return; }
        }
        if (g_us_floor) REPLY("ok: ships of %.1f tiles or longer that don't break at their death break on the seabed: %s\n", US_SNAP_LEN, g_us_floor > 0 ? "all" : "none");
        else REPLY("ok: ships of %.1f tiles or longer that don't break at their death break on the seabed: %.0f%% of them, drawn by their ids\n", US_SNAP_LEN, US_SNAP_FLOOR * 100.0f);
        return;
    }
    if (!strcmp(mode, "masts")) {
        if (sscanf(args, "%*s %15s", word) == 1) {
            if (!strcmp(word, "all")) g_um_fall = 1;
            else if (!strcmp(word, "none")) g_um_fall = -1;
            else if (!strcmp(word, "random")) g_um_fall = 0;
            else { REPLY("error: usage: wreck masts [all | none | random]\n"); return; }
        }
        REPLY("ok: the masts of ships sunk from now on break: %s\n", g_um_fall > 0 ? "all" : g_um_fall < 0 ? "none" : "most, drawn by the ships' ids");
        return;
    }
    if (!strcmp(mode, "turrets")) {
        static const char *const k_word[4] = { "none", "random", "all", "crooked" };
        int got = sscanf(args, "%*s %15s", word) == 1, at = 0;
        while (got && at < 4 && strcmp(word, k_word[at])) at++;
        if (at == 4) { REPLY("error: usage: wreck turrets [all | crooked | none | random]\n"); return; }
        if (got) g_ut_mode = at - 1;
        REPLY("ok: the turrets of tanks destroyed from now on: %s\n", g_ut_mode == 1 ? "all blown off" : g_ut_mode == 2 ? "all crooked" : g_ut_mode ? "all stay" : "some blown off, some crooked, drawn by the tanks' ids");
        return;
    }
    if (!strcmp(mode, "ground")) {
        if (n > 3) { REPLY("error: usage: wreck ground [<break tiles/s> [<damage tiles/s>]]\n"); return; }
        if (n >= 2) {
            float hurt = n >= 3 ? v[1] : fminf(g_us_hurt_v, v[0]);   // (one value: the damage's no more than it)
            if (!(v[0] >= 0.0f && v[0] <= 100.0f && hurt >= 0.0f && hurt <= v[0])) { REPLY("error: the limits are 0 .. 100 tiles/s, the damage's no more than the break's\n"); return; }
            g_us_gnd_v = v[0], g_us_hurt_v = hurt;
        }
        REPLY("ok: an aircraft's float on the ground breaks when it comes down faster than %.2f tiles/s, is damaged faster than %.2f\n", g_us_gnd_v, g_us_hurt_v);
        return;
    }
    if (!strcmp(mode, "list")) {   // the corpses kept and the wrecks: what a save holds of them (THE REMAINS IN A SAVE)
        if (!g_kc_cs_ok || !game_physics()) { REPLY("error: no game\n"); return; }
        double now = physics_get_time_ms(game_physics());
        os_lock_enter(&g_kc_cs);
        REPLY("ok: %u kept, %u of a load not yet put in, at %.1f s\n", g_kc_n, g_kc_pend_n, now / 1000.0);
        for (uint32_t i = 0; i < g_kc_n && i < 120; i++) {
            const uc_corpse *k = &g_kc[i];
            float at[3] = { k->t[3], k->t[7], k->t[11] };
            if (k->ship) for (int j = 0; j < 3; j++) at[j] = 0.25f * (k->sp[0][j] + k->sp[1][j] + k->sp[2][j] + k->sp[3][j]);
            else if (k->settled) at[0] = k->mw.pose[3], at[1] = k->mw.pose[7], at[2] = k->mw.pose[11];
            REPLY("  %d type %d %s%s%s%s%s age %.1f s at %.2f %.2f %.2f%s%s\n", (int)k->serial, k->ty ? unit_type_get_id(k->ty) : -1,
                  k->ship ? (k->air ? "air" : "ship") : k->settled ? "machine" : "corpse", k->half ? " half" : "", k->stuck ? " stuck" : "",
                  k->burnt ? " burnt" : "", k->gone ? " gone" : "", (now - k->died) / 1000.0, (double)at[0], (double)at[1], (double)at[2],
                  k->ship_masts ? " masts" : "", k->mw.turret ? " turret" : "");
        }
        os_lock_leave(&g_kc_cs);
        return;
    }
    if (n < 1 || strcmp(mode, "plane")) { REPLY("error: usage: wreck plane [<base> <roll> <pitch> <yaw> | random [<base>]] (degrees) | wreck snap [all | none | random] | wreck floor [all | none | random] | wreck masts [all | none | random] | wreck turrets [all | crooked | none | random] | wreck ground [<tiles/s>] | wreck list\n"); return; }
    int drawn = n == 1 && sscanf(args, "%*s %15s", word) == 1 && !strcmp(word, "random");
    if (drawn) nb = sscanf(args, "%*s %*s %f", &v[0]);
    else if (n != 1 && n != 5) { REPLY("error: usage: wreck plane [<base> <roll> <pitch> <yaw> | random [<base>]] (degrees)\n"); return; }
    for (int i = 0; i < (drawn ? nb : n == 5 ? 4 : 0); i++)
        if (!(v[i] >= -45.0f && v[i] <= 45.0f)) { REPLY("error: an angle is -45 .. 45 degrees\n"); return; }
    if (drawn) g_us_fixed = 0, g_us_ctl[0] = nb == 1 ? v[0] : g_us_ctl[0];
    else if (n == 5) memcpy(g_us_ctl, v, sizeof v), g_us_fixed = 1;
    if (!g_us_fixed)
        REPLY("ok: a falling plane's base %.1f, roll %.0f .. %.0f, pitch %.0f .. %.0f, yaw %.0f .. %.0f drawn for each (degrees: + port wing up, nose up, nose right)\n",
              g_us_ctl[0], -US_RND_ROLL, US_RND_ROLL, US_RND_PITCH_LO, US_RND_PITCH_HI, -US_RND_YAW, US_RND_YAW);
    else
        REPLY("ok: a falling plane's base %.1f roll %.1f pitch %.1f yaw %.1f for all (degrees: + port wing up, nose up, nose right)\n",
              g_us_ctl[0], g_us_ctl[1], g_us_ctl[2], g_us_ctl[3]);
}
// its leaks by the plan of its serial; late: met already sinking (come into the view): at their end at once; seesaw: a
// ship's (a submarine's and an aircraft's plans as before)
internal void us_leaks(uc_corpse *k, int32_t serial, int late, int seesaw) {
    uint32_t s = us_seed(serial, 0x9E3779B9u);
    float plan = us_rnd(&s);
    for (int i = 0; i < 4; i++)   // the slow leaks: each float to less than its weight
        k->leak[i][0] = 0.55f + 0.3f * us_rnd(&s), k->leak[i][1] = 1.0f + 2.0f * us_rnd(&s), k->leak[i][2] = 6.0f + 6.0f * us_rnd(&s),
        k->leak[i][3] = k->lift;
    if (seesaw && plan >= 1.0f - US_SEESAW) {   // one end flooded at once, the middle holding late
        int e = us_rnd(&s) < 0.5f;   // the bow or the stern
        k->leak[e][0] = -0.3f - 0.3f * us_rnd(&s), k->leak[e][1] = 0.2f * us_rnd(&s), k->leak[e][2] = 1.5f + 2.0f * us_rnd(&s);
        int a = 2 + (us_rnd(&s) < 0.5f);   // the side that fails first
        k->leak[a][1] = 3.0f + 3.0f * us_rnd(&s), k->leak[a ^ 1][1] = k->leak[a][1] + 3.0f + 3.0f * us_rnd(&s);
        for (int i = 2; i < 4; i++) k->leak[i][2] = 14.0f + 8.0f * us_rnd(&s), k->leak[i][3] = US_SEESAW_LIFT;
        plan = -1.0f;
    } else if (seesaw) plan /= 1.0f - US_SEESAW;   // the others share the rest as before
    int fast = plan < 0.0f ? -1 : plan < 1.0f / 3.0f ? 0 : plan < 2.0f / 3.0f ? 1 : 2 + (us_rnd(&s) < 0.5f);   // bow, stern, a side
    if (fast >= 0) {
        k->leak[fast][0] = -0.6f - 0.6f * us_rnd(&s), k->leak[fast][1] = 0.2f * us_rnd(&s), k->leak[fast][2] = 1.5f + 2.0f * us_rnd(&s);
        if (fast >= 2) {   // the other side holds on longest: it rolls over before it goes
            int o = fast ^ 1;
            k->leak[o][0] = 0.8f + 0.15f * us_rnd(&s), k->leak[o][1] = 4.0f + 2.0f * us_rnd(&s), k->leak[o][2] = 10.0f + 8.0f * us_rnd(&s);
        } else if (us_rnd(&s) < 0.4f) {   // a dive with a list to one side
            int o = 2 + (us_rnd(&s) < 0.5f);
            k->leak[o][0] = 0.1f + 0.4f * us_rnd(&s), k->leak[o][1] = 0.5f + us_rnd(&s), k->leak[o][2] = 3.0f + 3.0f * us_rnd(&s);
        }
    }
    for (int i = 0; i < US_PTS; i++) k->dig[i] = us_rnd(&s);   // its share of US_DIG (drawn last: the leaks stay as they were)
    if (late) for (int i = 0; i < 4; i++) k->leak[i][1] = -1000.0f, k->leak[i][2] = 0.01f;
}
// how fast it can have gone between its poses (tiles/s): faster was a jump
internal float us_fastest(const uc_obj *o) {
    return fmaxf(US_FAST * fmaxf(o->st ? unit_stats_get_speed(o->st) : 0.0f, o->cst ? unit_stats_get_speed(o->cst) : 0.0f), US_JUMP);
}
// its velocity at its death (tiles/s) into v: its newest move between the poses the collection kept of it (the game may
// stop it in the step it dies: then the one before), none if it is met already sinking; along the water - an aircraft's
// up or down too (the player, 2026-11-12: "can it be that airplanes lose speed when they die?" - "its espacialy
// noticable at launch when they are pointing up": a P-51 shot climbing from its airfield, 0.9 tiles/s on and 0.45
// up, its nose 27 degrees up, went on level only - across its wings, which took half its way in 1.5 s; logged)
internal void us_velocity(const uc_obj *o, float *v, int air, int *pair) {
    v[0] = v[1] = v[2] = 0.0f, *pair = -1;
    const float *now = (const float *)o->pm;
    float fast = us_fastest(o);
    for (int i = 0; i < 2; i++) {
        const float *a = i ? o->was2 : o->was, *b = i ? o->was : now;
        float dt = (o->ms[i] - o->ms[i + 1]) / 1000.0f;
        if (!(i ? o->has_was2 : o->has_was) || dt <= 0.0f || dt > 1.0f) return;
        float dx = (b[3] - a[3]) / dt, dy = (b[7] - a[7]) / dt, s = dx * dx + dy * dy;
        if (s > fast * fast) return;
        if (s > 1e-4f) { v[0] = dx, v[1] = dy, v[2] = air ? (b[11] - a[11]) / dt : 0.0f, *pair = i; return; }
    }
}
// an aircraft's own turn between the same two poses (pair: us_velocity's; the game banks and turns it), each point a
// step behind by it (the player, 2026-11-12: "are the point copping the planes rotation and velocithy peroperly?" -
// only its way was, the kick instead of its turn); a snap of more than 30 degrees between them is no turn
internal void us_spin(uc_corpse *k, const uc_obj *o, const float *t, int pair) {
    const float *a = pair ? o->was2 : o->was, *b = pair ? o->was : (const float *)o->pm;
    float dt = (o->ms[pair] - o->ms[pair + 1]) / 1000.0f, sa = 0.0f, sb = 0.0f, m[3][3];
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) sa += a[r * 4 + c] * a[r * 4 + c], sb += b[r * 4 + c] * b[r * 4 + c];
    if (dt <= 0.0f || sa < 1e-8f || sb < 1e-8f) return;
    float n = 3.0f / sqrtf(sa * sb);   // their scales out
    for (int j = 0; j < 3; j++)   // its turn over dt (b times a's transpose), less the unit
        for (int l = 0; l < 3; l++) {
            float s = 0.0f;
            for (int c = 0; c < 3; c++) s += b[j * 4 + c] * a[l * 4 + c];
            m[j][l] = n * s - (j == l ? 1.0f : 0.0f);
        }
    if (1.0f + 0.5f * (m[0][0] + m[1][1] + m[2][2]) < 0.866f) return;
    float f = (float)US_DT / dt;
    for (int i = 0; i < k->n; i++) {
        float r[3] = { k->sp[i][0] - t[3], k->sp[i][1] - t[7], k->sp[i][2] - t[11] };
        for (int j = 0; j < 3; j++) k->sq[i][j] -= f * (m[j][0] * r[0] + m[j][1] * r[1] + m[j][2] * r[2]);
    }
}
// the kick at its death: each point's way a step behind by the turn about its own axes (the frame's as it starts,
// about its points' middle by their weights), random by its serial - a stream of its own, the leaks' plans as before
internal void us_kick(uc_corpse *k, int32_t serial) {
    uint32_t s = us_seed(serial, 0x85EBCA6Bu);
    float w[3], m[3] = { 0, 0, 0 }, al[3], ac[3], up[3], la = 0.0f, lc = 0.0f, lu = 0.0f, sum = 0.0f;
    static const float ship[3] = { US_KICK_ROLL, US_KICK_PITCH, US_KICK_YAW },
                       plane[3] = { US_KICK_PLANE_ROLL, US_KICK_AIR_OTHER, US_KICK_AIR_OTHER },
                       heli[3] = { US_KICK_AIR_OTHER, US_KICK_AIR_OTHER, US_KICK_HELI_YAW };
    static const float space[3] = { US_KICK_SPACE, US_KICK_SPACE, US_KICK_SPACE };
    const float *rate = k->space ? space : !k->air ? ship : k->heli ? heli : plane;
    for (int a = 0; a < 3; a++) w[a] = rate[a] * (0.5f + 0.5f * us_rnd(&s)) * (us_rnd(&s) < 0.5f ? -1.0f : 1.0f);
    for (int j = 0; j < 3; j++) al[j] = k->sp[0][j] - k->sp[1][j], ac[j] = k->sp[2][j] - k->sp[3][j], la += al[j] * al[j], lc += ac[j] * ac[j];
    la = sqrtf(la), lc = sqrtf(lc);
    if (la < 1e-6f || lc < 1e-6f) return;
    for (int j = 0; j < 3; j++) al[j] /= la, ac[j] /= lc;
    up[0] = al[1] * ac[2] - al[2] * ac[1], up[1] = al[2] * ac[0] - al[0] * ac[2], up[2] = al[0] * ac[1] - al[1] * ac[0];
    for (int j = 0; j < 3; j++) lu += up[j] * up[j];
    lu = sqrtf(lu);
    if (lu < 1e-6f) return;
    float om[3];   // the turn in the world: about its length, its beam, its up
    for (int j = 0; j < 3; j++) om[j] = w[0] * al[j] + w[1] * ac[j] + w[2] * up[j] / lu;
    for (int i = 0; i < k->n; i++) {
        float wt = us_w(k, i);
        for (int j = 0; j < 3; j++) m[j] += wt * k->sp[i][j];
        sum += wt;
    }
    for (int i = 0; i < k->n; i++) {
        float r[3], dt = (float)US_DT;
        for (int j = 0; j < 3; j++) r[j] = k->sp[i][j] - m[j] / sum;
        k->sq[i][0] -= (om[1] * r[2] - om[2] * r[1]) * dt;
        k->sq[i][1] -= (om[2] * r[0] - om[0] * r[2]) * dt;
        k->sq[i][2] -= (om[0] * r[1] - om[1] * r[0]) * dt;
    }
}
// its floats set up from the game's pose t (rows; the model's scale apart) and its model's frame
// ITS HULL'S BEAM (the player, 2026-12-05, of galleys lying on their oars' tips on the seabed: "you take the meshes
// widt, and not the coliders? for models with rudders this is a very bad idea, many ships end up laing on their side on
// the thin rudders"): a ship's side floats were 0.4 of its model's box's width out - the box takes in its oars, its
// side rudders, its yards (an oared galley's box 1.8 - 2.2 tiles wide, its hull 0.5 - 0.6: its floats on its oars'
// tips). The game's collider is a sphere by its length (unit_type collider_size), no beam. The hull is read from the
// model's mesh at the frame it died in: its vertices welded by place (SP_WELD of its length) into pieces joined by
// its triangles - the oars, the rudders, the masts, the sails pieces of their own -, and the hull the longest piece that
// crosses its middle line low down (its lowest point in the box's lowest third: no yard or sail; an oar bank or a side
// rudder doesn't cross the middle). Its across from lo to hi into hull (the model's units); 0 when the mesh can't be
// read (its vertices not plain, more than SP_VERTS) or no piece crosses - the box then. Logged, 23 ship types: the
// galleys' hulls 0.13 - 0.30 tiles half wide (their boxes 0.47 - 1.11), the galleons', frigates' and battleships' 0.15 -
// 0.28 (0.44 - 0.76), the modern ships' 0.12 - 0.28 (as their boxes, but a destroyer's 0.19 of 0.33)
internal int us_hull_beam(ee_model *m, int frame, int x_long, const float *lo, const float *hi, float *hull) {
    int a = x_long ? 1 : 0, l = x_long ? 0 : 1, h = sp_read(m, frame, SP_WELD * (hi[l] - lo[l])) ? sp_hull(a, l, lo, hi) : -1;
    if (h < 0) return 0;
    hull[0] = g_smp.box[h][a], hull[1] = g_smp.box[h][3 + a];
    return 1;
}
internal void um_start(uc_corpse *k, ee_model *m, int x_long, const float *lo, const float *hi, float s);   // collect_remains_masts.c
// a model's box at a frame, lo .. hi in its own space (its radius's guess where it has none)
internal void us_box(ee_model *m, int32_t frame, float *lo, float *hi) {
    ee_box *box = m ? model_box(m, (uint32_t)frame) : NULL;
    float r = m ? model_get_radii(m)[frame] : 1.0f;
    lo[0] = -0.9f * r, lo[1] = -0.3f * r, lo[2] = -0.2f * r, hi[0] = 0.9f * r, hi[1] = 0.3f * r, hi[2] = 0.5f * r;
    if (box) {
        vec3 a = box_get_min(box), b = box_get_max(box);
        if (b.x > a.x && b.y > a.y) lo[0] = a.x, lo[1] = a.y, lo[2] = a.z, hi[0] = b.x, hi[1] = b.y, hi[2] = b.z;
    }
}
internal void us_start(uc_corpse *k, const uc_obj *o, const float *game_t) {
    float t[12];   // (an aircraft's turn its last alive: ITS LAST POSE ALIVE)
    memcpy(t, game_t, sizeof t);
    if (uc_is_aircraft(unit_type_get_class_id(o->ty))) uc_air_last(o->serial, t);
    ee_model *m = ((ee_model **)dmg_model_anim_model_at(o->gfx))[o->anim];
    float lo[3], hi[3], s = o->cu_height;
    us_box(m, o->anim_frame, lo, hi);
    // a ship's floats at its waterline (its model's 0), a submarine's at its hull's middle height: its model stands on
    // its keel (0 .. 0.5 of its scale, logged), the game holds it 0.4 tiles under the water, wholly under
    int cls = unit_type_get_class_id(o->ty), sub = cls == CLS_SUBMERGED_NAVAL, space = uc_is_space(cls) || uc_space_building(o->ty, t), air = uc_is_aircraft(cls) || space;
    int x_long = (!air || space) && hi[0] - lo[0] >= hi[1] - lo[1];   // (a spaceship's the longer way, as a ship's)
    float fz = sub ? 0.5f * (lo[2] + hi[2]) * s : 0.0f;
    float c[3] = { 0.5f * (lo[0] + hi[0]) * s, 0.5f * (lo[1] + hi[1]) * s, fz };
    float half_long = 0.4f * (x_long ? hi[0] - lo[0] : hi[1] - lo[1]) * s, half_across = 0.4f * (x_long ? hi[1] - lo[1] : hi[0] - lo[0]) * s;
    float hull[2];   // (ITS HULL'S BEAM: a ship's side floats on its hull, not its oars' or rudders' tips)
    if (!air && us_hull_beam(m, (int)o->anim_frame, x_long, lo, hi, hull)) {
        int a = x_long ? 1 : 0;
        c[a] = 0.5f * (hull[0] + hull[1]) * s, half_across = fminf(half_across, 0.4f * (hull[1] - hull[0]) * s);
    }
    float al[3] = { x_long ? 1.0f : 0.0f, x_long ? 0.0f : 1.0f, 0.0f }, ac[3] = { x_long ? 0.0f : -1.0f, x_long ? 1.0f : 0.0f, 0.0f };   // across: up x along
    memcpy(k->along, al, sizeof al), memcpy(k->across, ac, sizeof ac);
    for (int j = 0; j < 3; j++) {
        k->body[0][j] = c[j] + half_long * al[j], k->body[1][j] = c[j] - half_long * al[j];
        k->body[2][j] = c[j] + half_across * ac[j], k->body[3][j] = c[j] - half_across * ac[j];
    }
    k->keel = fminf(fmaxf(fz - lo[2] * s, 0.05f), 1.0f);
    k->body[4][0] = c[0], k->body[4][1] = c[1], k->body[4][2] = fz - US_LOW * k->keel;
    k->heli = (uint8_t)(air && !space && cls != CLS_AIRPLANE), k->spin_t = 0.0f;
    k->space = (uint8_t)space, k->blown = 0, k->boom_t = -1.0f, k->burnt = (uint8_t)space;
    ee_model *sm = ((ee_model **)dmg_model_anim_model_at(o->gfx))[US_SHATTER_ANIM];
    k->shatters = (uint8_t)(k->heli && unit_type_get_rot_time(o->ty) > 0 && sm &&
                            ((const int32_t *)dmg_model_anim_last_at(o->gfx))[US_SHATTER_ANIM] > ((const int32_t *)dmg_model_anim_first_at(o->gfx))[US_SHATTER_ANIM]);
    k->shatter_t = -1.0f;   // its look at its death (met already shattered: its first animation)
    k->fly_anim = o->anim == US_SHATTER_ANIM ? 0 : o->anim, k->fly_frame = o->anim == US_SHATTER_ANIM ? 0 : o->anim_frame;
    k->n = cls == CLS_AIRPLANE ? US_PTS_AIR : k->heli ? US_PTS_HELI : US_PTS;
    if (k->heli) {   // its ballast high over its floats (its model stands on them), its hub at its top
        float top = fmaxf(hi[2] * s, 0.1f);
        k->body[4][2] = fz + US_HELI_HIGH * top;
        k->body[5][0] = c[0], k->body[5][1] = c[1], k->body[5][2] = fz + 0.95f * top;
        us_rotor(k, o->serial);
    }
    if (k->n == US_PTS_AIR) {   // the tail at the stern float, the fin over it, the nose weight at the bow float's height
        float tail = US_TAIL_SPAN * half_across, fin = fmaxf(0.6f * hi[2] * s, 0.2f * half_across);
        for (int j = 0; j < 3; j++) {
            k->body[5][j] = c[j] - half_long * al[j] + tail * ac[j], k->body[6][j] = c[j] - half_long * al[j] - tail * ac[j];
            k->body[7][j] = c[j] - half_long * al[j], k->body[8][j] = c[j] + 0.9f * half_long * al[j];
        }
        k->body[7][2] += fin;
        // its ballast at its wings' height: under them it hung from their lift as a pendulum and rolled a plane with a
        // broken wing level again (logged: banked to 40 degrees in a second, back to 25 by its crash)
        k->body[4][2] = fz;
        us_wings(k, o->serial);
        uint32_t ts = us_seed(o->serial, 0x7FEB352Du);
        k->thrust_t = US_THRUST_S * us_rnd(&ts);
        k->top = fmaxf(o->st ? unit_stats_get_speed(o->st) : 0.0f, o->cst ? unit_stats_get_speed(o->cst) : 0.0f);
    } else k->thrust_t = 0.0f, k->top = 0.0f;
    k->lift = space ? 0.0f : sub ? US_SUB_FLOAT : k->heli ? US_HELI_FLOAT : US_FLOAT;
    k->wet_at = air ? -1.0f : 0.0f;
    k->serial = o->serial, k->air = (uint8_t)air, k->fx_done = k->fx_due = k->stuck = k->crown_qok = k->gnd_off = k->gnd_hurt = k->touched = k->floor_on = k->pt_due = k->ballast_on = 0, k->rest_s = 0.0f, k->in_game = 1;
    // (a shattering flier's at its foot: raised, its body went a third of its height into the ground before its pieces
    // flew - the player, 2026-11-12: "they still react to slugish when hitting the ground, maybe becaus the ground
    // colidor is abit raised? for helicopter sthis makes sence, the 3 flying cybor unit need it at 0 again i think")
    k->hit = air && !k->shatters ? US_HIT_HIGH * fmaxf(hi[2] * s, 0.0f) : 0.0f;
    k->shift = 0.0f, k->shift_to = 0;
    k->range = fminf(fmaxf(1.2f * half_across, 0.1f), 0.5f);
    // the water's level: the drawn water's, known while some is in the view; else a ship's own height (it lies on the
    // water), an aircraft's the game's water line, z 0 (its crash steps' splash) - its own height made the air at its death
    // its water: with no water on the screen every helicopter killed splashed at once and floated where it died (the
    // player, 2026-11-12, "standing army waterhely": "all helecopter in cmaera view that die imdeiatly splash into water
    // even tough they are over land and heigh in the air")
    k->zw = g_sh.water_on ? g_sh.level : air ? 0.0f : t[11];
    for (int i = 0; i < k->n; i++)
        for (int j = 0; j < 3; j++) {
            const float *b = k->body[i];
            k->sp[i][j] = k->sq[i][j] = t[j * 4 + 3] + t[j * 4] * b[0] + t[j * 4 + 1] * b[1] + t[j * 4 + 2] * b[2];
        }
    // (a spaceship's wreck never late: nothing has moved it as the game sinks a ship - a Space Dock met already rotting
    // neither broke nor blew up and sank on for good)
    int late = !space && (o->rotting || (!air && (t[10] < 0.98f || (!sub && t[11] < k->zw - 0.05f))));   // (a submarine is under anyway)
    memset(k->dig, 0, sizeof k->dig), memset(k->dug, 0, sizeof k->dug);
    us_leaks(k, o->serial, late, !air && !sub);
    for (int i = 0; i < 4 && k->heli; i++) k->leak[i][1] *= US_HELI_LEAK, k->leak[i][2] *= US_HELI_LEAK;
    for (int i = 0; i < US_PTS; i++) k->dig[i] *= (air ? US_DIG_AIR : US_DIG) * 2.5f * half_across;   // the beam: half_across is 0.4 of it
    // breaking in two (A SHIP BREAKING IN TWO): long enough and drawn by its id (a stream of its own) - its leaks slow
    // until then
    float len = (x_long ? hi[0] - lo[0] : hi[1] - lo[1]) * s;
    k->ends[0] = (x_long ? lo[0] : lo[1]) * s, k->ends[1] = (x_long ? hi[0] : hi[1]) * s;
    k->half = k->twin = k->floor_snap = k->floor_hit = 0, k->hit_v = 0.0f, k->snap_t = -1.0f, k->deck = fminf(US_HULL_TOP * hi[2], US_HULL_MAX);
    k->crown = air ? US_CROWN_AIR * fmaxf(hi[2] * s, 0.0f) : fmaxf(k->deck * s - fz, 0.05f);   // (ITS CROWN: over the floats)
    if (!air && !late && len >= US_SNAP_LEN && ud_cuts()) {   // (its halves drawn: the mod's record draw)
        uint32_t ss = us_seed(o->serial, 0xC2B2AE3Du);
        float drawn = us_rnd(&ss);
        if (g_us_snap > 0 || (!g_us_snap && drawn < (sub ? US_SNAP_SUB : US_SNAP))) {
            k->snap_t = US_SNAP_AT + US_SNAP_AT_RND * us_rnd(&ss);
            k->cut = k->cut2 = k->ends[0] + (0.45f + 0.1f * us_cut_at(&ss)) * (k->ends[1] - k->ends[0]);
            for (int i = 0; i < 4 && !sub; i++)   // (a submarine's own leaks kept: it hangs at its depth as it would)
                k->leak[i][0] = 0.6f + 0.25f * us_rnd(&ss), k->leak[i][1] = 1.0f + 2.0f * us_rnd(&ss), k->leak[i][2] = 6.0f + 6.0f * us_rnd(&ss),
                k->leak[i][3] = k->lift;
        } else {   // on the seabed, by a stream of its own (its leaks as any ship's)
            uint32_t sf = us_seed(o->serial, 0x165667B1u);
            if (g_us_floor > 0 || (!g_us_floor && us_rnd(&sf) < (sub ? US_SNAP_FLOOR_SUB : US_SNAP_FLOOR)))
                k->floor_snap = 1, k->cut = k->ends[0] + (0.45f + 0.1f * us_cut_at(&sf)) * (k->ends[1] - k->ends[0]), k->cut2 = k->cut;
        }
    }
    if (space && !late) {   // (A SPACESHIP'S WRECK) its blast whole, unless it breaks (each piece its own then)
        uint32_t ss = us_seed(o->serial, 0x1B873593u);
        k->boom_t = US_BOOM_AT + US_BOOM_RND * us_rnd(&ss);
        if (ud_cuts()) {
            float span = k->ends[1] - k->ends[0];
            k->snap_t = US_SNAP_AT + US_SNAP_AT_RND * us_rnd(&ss);
            if (len >= US_SPACE_LEN3) k->cut = k->ends[0] + (0.3f + 0.08f * us_cut_at(&ss)) * span, k->cut2 = k->ends[0] + (0.62f + 0.08f * us_cut_at(&ss)) * span;
            else k->cut = k->cut2 = k->ends[0] + (0.4f + 0.2f * us_cut_at(&ss)) * span;
        }
    }
    // never pushed up out of the bottom where the game had it - a submarine in the shallows (0.4 under the water) stood
    // in the sand and came up with its nose out: a point below its stop at the start digs in as deep as it was
    const void *mesh = game_map() ? map_mesh_at(game_map()) : NULL;
    for (int i = 0; i < US_PTS && mesh; i++) {
        const float *p = k->sp[i];
        if (!us_ground_at(mesh, p[0], p[1])) continue;
        float g = mesh_z(mesh, p[0], p[1]), stop = g + (i == 4 ? 1.0f - US_LOW : 1.0f) * k->keel;   // upright: the keel under it
        if (p[2] < stop - us_dig(k, i, g)) k->dug[i] += stop - us_dig(k, i, g) - p[2];
    }
    float v[3] = { 0.0f, 0.0f, 0.0f };
    int pair = -1;
    // (a building in space stood still: no way nor turn from its poses - a freshly made one's, taken for its way, sent
    // its pieces off at 4 tiles/s)
    if (!late && unit_type_get_class_id(o->ty) != CLS_BUILDING) us_velocity(o, v, air, &pair);
    for (int i = 0; i < k->n; i++)   // Verlet: a step's way behind
        for (int j = 0; j < 3; j++) k->sq[i][j] -= v[j] * (float)US_DT;
    if (air && pair >= 0) us_spin(k, o, t, pair);
    if (!late) us_kick(k, o->serial);
    um_start(k, m, x_long, lo, hi, s);   // (its masts)
    k->sim = k->died;
    k->ship = 1;
}
// THE EFFECTS OF ITS FALL (the player, the same day: "the explosion and water splash still get triggerd by the old system,
// smoke also dosnt follow the demaged unit"). The game crashes an aircraft by moving it itself (EEPMAirplane's and
// EEPMHelicopter's crash steps): it makes the splash where it comes down through the water and the death effect where it
// reaches the ground - at its own place and moment, while the wreck drawn here fell elsewhere and sooner; and every
// effect on a unit (the damage smoke's puffs, the fire, the trails, a ship's death effect) reads the unit's matrix at
// each of its steps. So the game's two calls in the crash steps are let out (us_hook_crash_*) while the wrecks are the
// mod's, the fall here makes them where it splashes (a float going down through the water over a tile under it) and
// where it ends on land: its middle's hit, or at rest on its floats (ITS FLOATS ON THE GROUND TOO) - however slowly (the
// player, 2026-11-28: "the center point should always explode when it reaches the floor, and if a plane comes to rest
// on its floats it also should explode (on land)"; only going down faster than 0.15 tiles/s until then, and a rest
// none: an aircraft killed standing on its airfield never blew up), and
// around the effects' step (us_hook_effects_step) each wreck's unit has the wreck's pose for its matrix - the game's put
// back right after, so the simulation never sees it. The effects are the picture only (made or left out by each PC's
// detail setting, their own random numbers). Both made on the simulation's thread: the fall runs on the frame's, so it
// only notes them (fx_due).
#define US_FX_SPLASH 1
#define US_FX_CRASH 2
#define US_FX_BOOM 4
internal void us_fx(uc_corpse *k, uint8_t f, float x, float y, float z) {
    float *at = k->fx_at[f == US_FX_SPLASH ? 0 : f == US_FX_CRASH ? 1 : 2];
    at[0] = x, at[1] = y, at[2] = z;
    k->fx_done |= f, k->fx_due |= f;
}
// A FLOAT'S TOUCH (the player, 2026-11-29: "if a point breaks it shoudl give a small explosion of its own, if a point
// hits ground for the first time and dosnt break it should span a dust effect, this could aslo work nicely for ships"):
// float i's first touch of the ground or the seabed - an aircraft's float that breaks there the data's small explosion
// (GFX_EXPLOSION_SMALL), any other a puff of dust (GFX_DUST), at the point on the ground; the dust once a float, the
// blast as it breaks (once: it goes through the ground from then on) even after a soft first touch. The blast's bang
// (2026-11-30) the data's "Explosion" (its sound 37, explosion5-8.wav; "Explosion 3" 484, "tankexplode" 235 and "Air
// Explosion" 485 the others of its kind) at the blast as the game places an animation's sound, at half its own
// loudness (0.5): 0.25 (the player, the same day: "its good, but reduce it to 0.25" - 0.35 at 0.7 before). (Its
// record's first number, 43, played as the sound manager's sample, was a miner's pickaxe - the player: "lol, you picked
// the pickaxe sound from miners": Play takes the sample the sound object holds)
#define US_BLAST_SOUND 37u
#define US_BLAST_VOL 0.5f
internal void us_touch(uc_corpse *k, int i, int breaks, float x, float y, float z) {
    if (!breaks && k->touched & (1 << i)) return;
    int b = breaks ? i : 5 + i;   // (i: a float, or US_CROWN_BIT its crown)
    k->touched |= (uint8_t)(1 << i), k->pt_due |= (uint16_t)(1 << b);
    k->pt_at[b][0] = x, k->pt_at[b][1] = y, k->pt_at[b][2] = z;
}
// AN AIRCRAFT'S CRASH (the player, the same day: "the settling on the floor like sunken ships after an crash is silly ...
// airplanes and helicopters have only ground collison on a single point in the middle, once that point hits ground its
// stuck. no air drag, only planing"): in the air nothing slows it, only the planing turns a helicopter (US_RISE: the end it
// moves toward up) and an airplane's wings and fins hold it (US_PTS_AIR); the ground holds only its middle (its floats' mean), and once that touches the ground or the seabed it stays
// as it hit - nose in, a wing down - no more steps. In the water it floats and is slowed as a ship is.
// one step at t s after its death: each float moved by its forces (Verlet: its velocity its way since the step before),
// then the frame's distances and the seabed held, four times round
// how far the hull reaches under each point as it lies now (us_step's ground: its place's bottom this much above it, less
// its dig): the keel as far as it is upright, and under the bow and the stern half its beam as far as it lies on its side
// (the side floats are at its sides) - a ship rolled over comes to rest on its side; held at the keel alone, all four
// came to rest level and it stood up again on the bottom. The ballast above the keel on the middle line, on its side
// half the beam up - less as it slid to the low side. Its side's share (0 upright, 1 on its side)
internal float us_below(const uc_corpse *k, float *below) {
    float al[3], ac[3], lal = 0.0f, lac = 0.0f, uz;
    for (int j = 0; j < 3; j++) al[j] = k->sp[0][j] - k->sp[1][j], ac[j] = k->sp[2][j] - k->sp[3][j], lal += al[j] * al[j], lac += ac[j] * ac[j];
    lal = sqrtf(lal), lac = sqrtf(lac);
    uz = lal > 1e-6f && lac > 1e-6f ? (al[0] * ac[1] - al[1] * ac[0]) / (lal * lac) : 1.0f;   // the hull's up, its height
    float side = lac > 1e-6f ? fabsf(ac[2]) / lac : 0.0f, beam = 0.5f * lac;
    below[0] = below[1] = k->keel * fmaxf(uz, 0.0f) + beam * side;
    below[2] = below[3] = k->keel * fmaxf(uz, 0.0f);
    below[4] = (1.0f - US_LOW) * k->keel * fmaxf(uz, 0.0f) + beam * side * (1.0f - 0.8f * k->shift);
    return side;
}
// AN AIRPLANE HELD RIGID (the player, 2026-11-20: "the lift cause the planes to jitter, 10 make sit noticable, on 45 its
// extreme"): its surfaces push their own points, and the links between its points (four rounds a step) give - the wings
// and the body rang against each other at about 6 Hz, and the pose's place is the floats' mean (logged at a base of 45:
// the wings 0.013 - 0.026 tiles over the body and back, the body's way up and down 0.32 - 0.55 tiles/s; moving the
// wings' common push onto every point stilled that but not a roll's, the two wings pushed apart). After the links its
// points are put back on its shape as one rigid thing: their middle by the weights, its turn fitted to them (the
// along and across axes of the linear map that best takes its shape onto them by the weights - the points' spread
// over the shape's own, its fin above its tail counted out - made square), each point at its own place in it - the
// bending gone, its way and turn as the points had them
internal void us_rigid(uc_corpse *k) {
    float c[3] = { 0, 0, 0 }, c0[3] = { 0, 0, 0 }, ws = 0.0f, e[US_PTS_AIR][3], a[3][3] = { { 0 } }, m[3][3] = { { 0 } };
    for (int i = 0; i < k->n; i++) {
        float w = us_w(k, i);
        for (int j = 0; j < 3; j++) c[j] += w * k->sp[i][j], c0[j] += w * k->body[i][j];
        ws += w;
    }
    for (int j = 0; j < 3; j++) c[j] /= ws, c0[j] /= ws;
    for (int i = 0; i < k->n; i++) {   // its place in the plane's own axes (along, across, up), from the middle
        float d[3] = { k->body[i][0] - c0[0], k->body[i][1] - c0[1], k->body[i][2] - c0[2] }, w = us_w(k, i);
        e[i][0] = d[0] * k->along[0] + d[1] * k->along[1] + d[2] * k->along[2];
        e[i][1] = d[0] * k->across[0] + d[1] * k->across[1] + d[2] * k->across[2];
        e[i][2] = d[2];
        for (int r = 0; r < 3; r++)
            for (int s = 0; s < 3; s++) a[r][s] += w * (k->sp[i][r] - c[r]) * e[i][s], m[r][s] += w * e[i][r] * e[i][s];
    }
    // the map: a times m's inverse (m the shape's spread, symmetric); its first two columns the along and across axes
    float det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
                m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    if (fabsf(det) < 1e-12f) return;
    float inv[3][3], x[3], y[3];
    for (int r = 0; r < 3; r++)
        for (int s = 0; s < 3; s++) {   // the cofactor of (s, r) over the determinant
            int r1 = (s + 1) % 3, r2 = (s + 2) % 3, s1 = (r + 1) % 3, s2 = (r + 2) % 3;
            inv[r][s] = (m[r1][s1] * m[r2][s2] - m[r1][s2] * m[r2][s1]) / det;
        }
    for (int j = 0; j < 3; j++) {
        x[j] = a[j][0] * inv[0][0] + a[j][1] * inv[1][0] + a[j][2] * inv[2][0];
        y[j] = a[j][0] * inv[0][1] + a[j][1] * inv[1][1] + a[j][2] * inv[2][1];
    }
    float lx = 0.0f, xy = 0.0f, ly = 0.0f, u[3];
    for (int j = 0; j < 3; j++) lx += x[j] * x[j];
    lx = sqrtf(lx);
    if (lx < 1e-9f) return;
    for (int j = 0; j < 3; j++) x[j] /= lx, xy += y[j] * x[j];
    for (int j = 0; j < 3; j++) y[j] -= xy * x[j], ly += y[j] * y[j];
    ly = sqrtf(ly);
    if (ly < 1e-9f) return;
    for (int j = 0; j < 3; j++) y[j] /= ly;
    u[0] = x[1] * y[2] - x[2] * y[1], u[1] = x[2] * y[0] - x[0] * y[2], u[2] = x[0] * y[1] - x[1] * y[0];
    for (int i = 0; i < k->n; i++)
        for (int j = 0; j < 3; j++) k->sp[i][j] = c[j] + e[i][0] * x[j] + e[i][1] * y[j] + e[i][2] * u[j];
}
internal int us_flooded(const uc_corpse *k, float t);   // below
internal void us_step(uc_corpse *k, float t, const void *mesh) {
    if (k->stuck) return;
    const float dt = (float)US_DT;
    float carry = us_carry(k);   // a float's lift: its share of all the weight
    // the hull's length as it lies (from the stern to the bow): the way along it the water's drag spares
    float ln[3], ll = 0.0f;
    for (int j = 0; j < 3; j++) ln[j] = k->sp[0][j] - k->sp[1][j], ll += ln[j] * ln[j];
    ll = sqrtf(ll);
    for (int j = 0; j < 3; j++) ln[j] = ll > 1e-6f ? ln[j] / ll : 0.0f;
    const float f_across = expf(-US_DRAG * dt), f_along = expf(-US_ALONG * dt), f_air = k->air ? 1.0f : expf(-US_AIR * dt);
    float wet = 0.0f;   // how much of it is under: its floats' mean
    // its way along its length (the points' by their weights; + bow-ward), as far as it is counted
    float way = 0.0f, ws = 0.0f, fl[3] = { 0, 0, 0 }, lf = 0.0f;   // fl: its flight path (the mean way's direction)
    for (int i = 0; i < k->n; i++) {
        float w = us_w(k, i);
        for (int j = 0; j < 3; j++) way += w * (k->sp[i][j] - k->sq[i][j]) * ln[j], fl[j] += w * (k->sp[i][j] - k->sq[i][j]);
        ws += w;
    }
    for (int j = 0; j < 3; j++) lf += fl[j] * fl[j];
    lf = sqrtf(lf);
    for (int j = 0; j < 3; j++) fl[j] = lf > 1e-7f ? fl[j] / lf : 0.0f;
    way /= ws * dt;
    // an airplane's engine still running: pushes along its nose, under its top speed (US_THRUST), until a float or its
    // crown first touches the ground or the seabed (the player, 2026-11-29: "after any flaot made contact the trust some
    // planes have should stop"; it pushed on along the ground until its clock ran out)
    float thrust = k->n == US_PTS_AIR && !k->touched && t < k->thrust_t && way < k->top ? US_THRUST * dt * dt : 0.0f;
    way = fminf(fmaxf(way, -US_RISE_TOP), US_RISE_TOP);
    // an airplane's surfaces' ups: its wings' and tailplane's (length x span), its fin's (its span)
    float sn[3], un[3], ls = 0.0f, lu = 0.0f;
    for (int j = 0; j < 3; j++) sn[j] = k->sp[2][j] - k->sp[3][j], ls += sn[j] * sn[j];
    ls = sqrtf(ls);
    for (int j = 0; j < 3; j++) sn[j] = ls > 1e-6f ? sn[j] / ls : 0.0f;
    un[0] = ln[1] * sn[2] - ln[2] * sn[1], un[1] = ln[2] * sn[0] - ln[0] * sn[2], un[2] = ln[0] * sn[1] - ln[1] * sn[0];
    for (int j = 0; j < 3; j++) lu += un[j] * un[j];
    lu = sqrtf(lu);
    for (int j = 0; j < 3; j++) un[j] = lu > 1e-6f ? un[j] / lu : 0.0f;
    // each surface's up tilted by its angle: a wing's front up (back), the tailplane's to pitch the nose up (forward: it
    // pushes the tail down), the fin's to yaw it
    float nw[4][3], cm[3] = { 0, 0, 0 }, cw = 0.0f, hub = 0.0f;   // hub: the rotor's push this step (tiles/step, along its up)
    if (k->heli) {   // its middle by the weights (the spin's axis through it)
        for (int i = 0; i < k->n; i++) {
            for (int j = 0; j < 3; j++) cm[j] += us_w(k, i) * k->sp[i][j];
            cw += us_w(k, i);
        }
        for (int j = 0; j < 3; j++) cm[j] /= cw;
    }
    if (k->n == US_PTS_AIR)
        for (int s = 0; s < 4; s++) {
            const float *base = s == 3 ? sn : un;
            float st = k->tilt[s] * (s == 2 ? 1.0f : -1.0f), ct = sqrtf(1.0f - k->tilt[s] * k->tilt[s]);
            for (int j = 0; j < 3; j++) nw[s][j] = ct * base[j] + st * ln[j];
        }
    for (int i = 0; i < k->n; i++) {
        float *p = k->sp[i], *q = k->sq[i], b = 0.0f, under = 0.5f + (k->zw - p[2]) / k->range;
        under = k->space || under < 0.0f || !us_water_at(mesh, p[0], p[1]) ? 0.0f : under > 1.0f ? 1.0f : under;
        if (i < 4) wet += 0.25f * under;
        if (i < 4 && under > 0.0f && k->wet_at < 0.0f) k->wet_at = t;   // the leaks' clock starts
        if (i < 4 && k->lift > 0.0f) {
            float u = k->wet_at < 0.0f ? -1.0f : (t + (k->air ? 0.0f : US_LEAK_HEAD) - k->wet_at - k->leak[i][1]) / k->leak[i][2];
            u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u * u * (3.0f - 2.0f * u);
            b = (k->leak[i][3] + (k->leak[i][0] - k->leak[i][3]) * u) * carry;
        }
        float v[3], a = 0.0f;
        for (int j = 0; j < 3; j++) v[j] = p[j] - q[j], a += v[j] * ln[j];
        // in the water its way along the hull kept by the light drag, the rest across it by the heavy one; in the air the
        // air's every way - between them by how wet the point is: wholly in the water from the waterline down (the hull
        // under it), wholly in the air half its range up (one wholly in the water as soon as it was wet, until 2026-11-11)
        float wd = fminf(2.0f * under, 1.0f);
        for (int j = 0; j < 3; j++) {
            float in_water = a * ln[j] * f_along + (v[j] - a * ln[j]) * f_across, in_air = v[j] * f_air;
            v[j] = in_air + (in_water - in_air) * wd;
        }
        // A WRECK ON THE GROUND GLIDES NOT (the player, 2026-11-30: "most ships and aircraft slide a lot on the floor ...
        // they should come tho rest naturaly if the simulation is corect right?"): a helicopter's rotor - its brake, its
        // disc's drift, its torque - is done at its first touch, as an airplane's engine (on its skids it was still
        // braking each step's fall under the gravity and the tilted disc turned that into a push sideways, the torque
        // turning it); an airplane's surfaces act only while none of its floats is held (last step's floor_on): lying
        // still, each step's fall under the gravity cancelled through a wing tilted on a slope went along it - standing
        // P-51s crept on at 0.006 - 0.01 tiles/s, 0.002 without
        float surf = k->heli ? (i == 5 && !k->touched ? US_ROTOR * k->rotor[0] : 0.0f)
                   : k->n != US_PTS_AIR ? 0.0f : i == 2 || i == 3 ? US_WING : i == 5 || i == 6 ? US_TAILPLANE : i == 7 ? US_FIN : 0.0f;
        if (surf > 0.0f && k->heli) {   // the rotor: its hub's way along its up slowed, a little every way (it hangs
            // under its rotor as under a shuttlecock's feathers: upright); the disc's tilt only drifts the whole (below) -
            // pushed by a tilted disc at its top it tumbled in the air (logged: on its side in 2 s)
            float c = 0.0f, f = expf(-surf * (1.0f - wd) * dt), fs = expf(-US_ROTOR_SIDE * k->rotor[0] * (1.0f - wd) * dt);
            for (int j = 0; j < 3; j++) c += v[j] * un[j];
            for (int j = 0; j < 3; j++) v[j] = (v[j] - (1.0f - f) * c * un[j]) * fs;
            hub = -(1.0f - f) * c;
        } else if (surf > 0.0f && !k->floor_on)   // its way through its surface cancelled, as far as it is dry (the fin: straight, then
                                  // its rudder turned by the yaw - A FIN AND A RUDDER)
            for (int pass = 0; pass < (i == 7 ? 2 : 1); pass++) {
                const float *nv = i == 7 ? (pass ? nw[3] : sn) : nw[i == 2 ? 0 : i == 3 ? 1 : 2];
                float c = 0.0f, f = expf(-(pass ? US_RUDDER : surf) * (1.0f - wd) * dt), dv[3], br = 0.0f;
                for (int j = 0; j < 3; j++) c += v[j] * nv[j];
                for (int j = 0; j < 3; j++) dv[j] = -(1.0f - f) * c * nv[j], br += dv[j] * fl[j];
                if (br < 0.0f) br *= 1.0f - US_SURF_DRAG;   // along the flight path: a share of a brake, nothing that speeds it
                for (int j = 0; j < 3; j++) v[j] += dv[j] - br * fl[j];
            }
        float g = k->space ? US_SPACE_G : k->air ? US_G_AIR : US_G;
        v[2] += (-g + b * g * under) * dt * dt;
        if (thrust > 0.0f) for (int j = 0; j < 3; j++) v[j] += thrust * (1.0f - wd) * ln[j];
        if (k->heli && !k->touched) {   // the main rotor's torque about its up through its middle, as far as it is dry
            float r[3], tw = US_HELI_TWIST * (1.0f - wd) * dt * dt;
            for (int j = 0; j < 3; j++) r[j] = p[j] - cm[j];
            v[0] += tw * (un[1] * r[2] - un[2] * r[1]), v[1] += tw * (un[2] * r[0] - un[0] * r[2]), v[2] += tw * (un[0] * r[1] - un[1] * r[0]);
        }
        if (i < 2)   // the leading end up, the other down: in the water only (a helicopter's in the air too until 2026-11-12:
                     // spinning, its drift's way along it turned to and fro and rocked it over)
            v[2] += (i == 0 ? 1.0f : -1.0f) * US_RISE * way * under * dt * dt;
        for (int j = 0; j < 3; j++) q[j] = p[j], p[j] += v[j];
        if (k->air && i < 4 && !(k->fx_done & US_FX_SPLASH) && q[2] > k->zw && p[2] <= k->zw &&   // into the water
            mesh && us_water_at(mesh, p[0], p[1]))
            us_fx(k, US_FX_SPLASH, p[0], p[1], k->zw);
    }
    if (k->heli) {   // its rotors turn while it is dry and untouched; the disc's tilt drifts the whole by the rotor's push, sideways
        // (held from a float's first touch of its ground too, as from its first wet - the player, 2026-11-29: "once a
        // collider hits the floor stop the objects animations", "it alredy frezes on sea contact"; they turned on as it
        // lay on its skids until its middle hit)
        if (!k->touched) k->spin_t += dt * (1.0f - fminf(2.0f * wet, 1.0f));
        float dr = hub * US_ROTOR_W / cw;
        for (int i = 0; i < k->n; i++)
            for (int j = 0; j < 3; j++) k->sp[i][j] += dr * (k->rotor[1] * ln[j] + k->rotor[2] * sn[j]);
    }
    // its turning held: each point's way about the points' middle (by their weights) slowed, the whole's way kept
    float vm[3] = { 0, 0, 0 }, wsum = 0.0f, f_turn = expf(-US_TURN * wet * dt);
    for (int i = 0; i < k->n; i++) {
        float w = us_w(k, i);
        for (int j = 0; j < 3; j++) vm[j] += w * (k->sp[i][j] - k->sq[i][j]);
        wsum += w;
    }
    for (int i = 0; i < k->n; i++)
        for (int j = 0; j < 3; j++) {
            float m = vm[j] / wsum;
            k->sp[i][j] = k->sq[i][j] + m + (k->sp[i][j] - k->sq[i][j] - m) * f_turn;
        }
    float below[US_PTS], side = us_below(k, below);
    if (!k->air && !k->shift_to && side > US_SHIFT) k->shift_to = k->sp[2][2] < k->sp[3][2] ? 2 : 3;
    if (k->shift_to && k->shift < 1.0f) {   // sliding: its place in the hull from the middle toward the low side's float
        k->shift = fminf(k->shift + dt / US_SHIFT_S, 1.0f);
        const float *a = k->body[2], *b = k->body[3], *to = k->body[k->shift_to];
        for (int j = 0; j < 2; j++) {
            float mid = 0.5f * (a[j] + b[j]);
            k->body[4][j] = mid + 0.8f * k->shift * (to[j] - mid);
        }
    }
    us_below(k, below);   // (the ballast's as it slid)
    uint8_t held = 0, snap = 0;   // an aircraft's floats on the ground this step, those of them that break
    for (int round = 0; round < 4; round++) {
        for (int i = 0; i < k->n; i++)
            for (int j = i + 1; j < k->n; j++) {
                float d[3], e[3], len = 0.0f, rest = 0.0f;
                for (int c = 0; c < 3; c++) d[c] = k->sp[j][c] - k->sp[i][c], e[c] = k->body[j][c] - k->body[i][c], len += d[c] * d[c], rest += e[c] * e[c];
                len = sqrtf(len), rest = sqrtf(rest);
                if (len < 1e-6f) continue;
                // by their weights: the lighter moves the more (a float 1, the ballast US_BALLAST ...: us_w)
                float wi = 1.0f / us_w(k, i), wj = 1.0f / us_w(k, j), w = (len - rest) / (len * (wi + wj));
                for (int c = 0; c < 3; c++) k->sp[i][c] += d[c] * w * wi, k->sp[j][c] -= d[c] * w * wj;
            }
        for (int i = 0; i < US_PTS && !k->air; i++) {   // (an aircraft's ground: its middle, below)
            float *p = k->sp[i], *q = k->sq[i];
            if (!us_ground_at(mesh, p[0], p[1])) continue;
            float g = mesh_z(mesh, p[0], p[1]), bottom = g + below[i] - us_dig(k, i, g);
            if (p[2] < bottom) {   // on the bottom: held up, and dragged along it
                if (!k->floor_hit && (q[2] - p[2]) / dt > US_FLOOR_V) k->floor_hit = 1, k->hit_v = (q[2] - p[2]) / dt;   // (BREAKING ON THE SEABED)
                if (i < 4 && q[2] > p[2]) us_touch(k, i, 0, p[0], p[1], g);   // (A FLOAT'S TOUCH: coming down)
                if (i < 4) held |= (uint8_t)(1 << i);   // (a ship's: the overlay's floor_on only)
                p[2] = bottom;
                if (q[2] < p[2]) q[2] = p[2];
                q[0] = p[0] - (p[0] - q[0]) * 0.8f, q[1] = p[1] - (p[1] - q[1]) * 0.8f;
            }
        }
        // (ITS FLOATS ON THE GROUND TOO; not a flier that shatters: its middle alone meets the ground - the player,
        // 2026-11-29: "disable ground collsion for shattering fliers completly, they just collide with their center")
        for (int i = 0; i < 4 && k->air && !k->shatters; i++) {
            float *p = k->sp[i], *q = k->sq[i];
            if (k->gnd_off & (1 << i) || !us_ground_at(mesh, p[0], p[1])) continue;
            float g = mesh_z(mesh, p[0], p[1]), bottom = g - us_dig(k, i, g);
            if (p[2] >= bottom) continue;
            // once one of its floats has broken the others are fragile: any touch breaks them, slow or not (the player,
            // 2026-11-29: "once any float exploded all other floats become fragile (no save speed)")
            // A DAMAGED FLOAT (the player, the same day: "how about a step betwen fully broken and ok (yellow) ? it
            // explodes but keeps its collsion, and dosnt turn the wreck fragile"): one that comes down faster than
            // g_us_hurt_v but not g_us_gnd_v is damaged - its blast (once), held as before, breaking as an undamaged one
            // would (a second hard touch breaking it too broke an Apache that settled whole: its skid damaged at 0.64,
            // touching again at 0.62 as the wreck tipped onto it)
            int fragile = ((k->gnd_off | snap) & ~(1 << i)) != 0, hurt = 0;
            if (!(held & (1 << i))) {   // (its way at its first touch this step)
                float v = (q[2] - p[2]) / dt;
                if (fragile || v > g_us_gnd_v) snap |= (uint8_t)(1 << i);
                else if (v > g_us_hurt_v && !(k->gnd_hurt & (1 << i))) hurt = 1, k->gnd_hurt |= (uint8_t)(1 << i);
            }
            if (snap & (1 << i) || hurt || q[2] > p[2]) us_touch(k, i, (snap >> i & 1) | hurt, p[0], p[1], g);   // (A FLOAT'S TOUCH)
            // a float broken or damaged on land: burnt out from then on (the player, the same day: "if the colider breaks switch to
            // the burnt out model", "damaged should burn it out too"; at its middle's hit only until then) - not a flier that shatters (us_shatter)
            if ((snap & (1 << i) || hurt) && g >= k->zw && !k->shatters) k->burnt = 1;
            held |= (uint8_t)(1 << i);
            p[2] = bottom;
            if (q[2] < p[2]) q[2] = p[2];
            q[0] = p[0] - (p[0] - q[0]) * 0.8f, q[1] = p[1] - (p[1] - q[1]) * 0.8f;
        }
        us_crown(k, mesh, dt, &held, &snap);   // (ITS CROWN: a float of its own)
    }
    k->gnd_off |= snap;   // (held this step, through the ground from the next)
    k->floor_on = held & (uint8_t)~k->gnd_off;
    if (k->n == US_PTS_AIR) us_rigid(k);
    k->crown_qok = (uint8_t)us_crown_at(k, k->crown_q);   // (its way at its next touch)
    if (k->air) {   // its middle on the ground or the seabed: it stays as it hit (on land its crash effect)
        float m[3] = { 0, 0, 0 }, a[3], b[3], u[3], lu2 = 0.0f;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 3; j++) m[j] += 0.25f * k->sp[i][j];
        for (int j = 0; j < 3; j++) a[j] = k->sp[0][j] - k->sp[1][j], b[j] = k->sp[2][j] - k->sp[3][j];
        u[0] = a[1] * b[2] - a[2] * b[1], u[1] = a[2] * b[0] - a[0] * b[2], u[2] = a[0] * b[1] - a[1] * b[0];
        for (int j = 0; j < 3; j++) lu2 += u[j] * u[j];
        if (lu2 > 1e-12f) {   // the collider up its body, by US_HIT_HIGH (the way down its own as well)
            float h = k->hit / sqrtf(lu2);
            for (int j = 0; j < 3; j++) m[j] += h * u[j];
        }
        if (k->heli && !k->ballast_on && m[2] <= k->zw && us_water_at(mesh, m[0], m[1])) k->ballast_on = 1;   // (its ballast weighs from here)
        if (us_ground_at(mesh, m[0], m[1])) {
            float ground = mesh_z(mesh, m[0], m[1]);
            if (m[2] <= ground) {
                if (ground >= k->zw && !(k->fx_done & US_FX_CRASH)) us_fx(k, US_FX_CRASH, m[0], m[1], ground);
                k->stuck = 2, k->burnt = k->space || (!k->shatters && ground >= k->zw);
                if (k->space && k->boom_t > t) k->boom_t = t;   // (a spaceship's piece on a planet: blown up there)
                if (k->shatters && ground >= k->zw && k->shatter_t < 0.0f) k->shatter_t = t;
            }
        }
    }
    // at rest on its held floats for US_REST_S, an aircraft or a ship: it ends there, an aircraft as at a hit (AT REST
    // BY ITS PLACE) - not while it still floods or a break is to come (its halves from the wreck as it is then)
    float went = 0.0f;
    for (int i = 0; i < k->n && k->rest_s > 0.0f; i++) {
        float d = 0.0f;
        for (int j = 0; j < 3; j++) d += (k->sp[i][j] - k->rest_p[i][j]) * (k->sp[i][j] - k->rest_p[i][j]);
        went = fmaxf(went, d);
    }
    if (k->stuck || !(held & ~k->gnd_off) || !us_flooded(k, t) || k->snap_t >= 0.0f || (k->floor_snap && k->floor_hit)) k->rest_s = 0.0f;
    else if (k->rest_s > 0.0f && went <= US_REST_D * US_REST_D) k->rest_s += dt;
    else {   // (a window from here)
        k->rest_s = dt;
        for (int i = 0; i < k->n; i++)
            for (int j = 0; j < 3; j++) k->rest_p[i][j] = k->sp[i][j];
    }
    if (k->rest_s >= US_REST_S) {
        k->stuck = 1;
        if (k->air) {
            float fm[2] = { 0, 0 };   // (its floats' middle: where it rests)
            for (int i = 0; i < 4; i++) fm[0] += 0.25f * k->sp[i][0], fm[1] += 0.25f * k->sp[i][1];
            float ground = mesh_z(mesh, fm[0], fm[1]);
            // its crash effect only if no float's blast burnt it out already (the player, 2026-11-29: "when the model is
            // alredy burnt out than resting shouldnt trigger an explosion again")
            if (ground >= k->zw && !k->burnt && !(k->fx_done & US_FX_CRASH)) us_fx(k, US_FX_CRASH, fm[0], fm[1], ground);
            k->burnt = k->space || k->burnt || (!k->shatters && ground >= k->zw);
            if (k->space && k->boom_t > t) k->boom_t = t;
            if (k->shatters && ground >= k->zw && k->shatter_t < 0.0f) k->shatter_t = t;
        }
    }
}
// its floats' flooding over (AT REST BY ITS PLACE): nothing left to sink it further - dry it has none to come
internal int us_flooded(const uc_corpse *k, float t) {
    if (k->lift <= 0.0f || k->wet_at < 0.0f) return 1;
    for (int i = 0; i < 4; i++)
        if (k->leak[i][2] > 0.0f && t + (k->air ? 0.0f : US_LEAK_HEAD) - k->wet_at - k->leak[i][1] < k->leak[i][2]) return 0;
    return 1;
}
internal void us_snap(uc_corpse *k, float t, int floor);   // below
// its crown's place into c (ITS CROWN): k->crown up its body (its floats' bow-ward x port-ward) from their middle; 0 when
// its floats give no up - by points pts (where they are, sp, or its shape, body)
internal int us_crown_of(const uc_corpse *k, const float (*pts)[3], float *c) {
    float m[3] = { 0, 0, 0 }, a[3], b[3], u[3], lu = 0.0f;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++) m[j] += 0.25f * pts[i][j];
    for (int j = 0; j < 3; j++) a[j] = pts[0][j] - pts[1][j], b[j] = pts[2][j] - pts[3][j];
    u[0] = a[1] * b[2] - a[2] * b[1], u[1] = a[2] * b[0] - a[0] * b[2], u[2] = a[0] * b[1] - a[1] * b[0];
    for (int j = 0; j < 3; j++) lu += u[j] * u[j];
    if (lu < 1e-12f) return 0;
    for (int j = 0; j < 3; j++) c[j] = m[j] + k->crown / sqrtf(lu) * u[j];
    return 1;
}
internal int us_crown_at(const uc_corpse *k, float *c) { return us_crown_of(k, (const float (*)[3])k->sp, c); }
// ITS CROWN A FLOAT (the player, 2026-11-29: "make the collider above the center a normal float that can break etc, just
// with no weight or boyancy"): under its ground (no space) it is held there as a float is, its way down at its first
// touch in a step deciding as a float's does (an aircraft's: broken, damaged, fragile - A DAMAGED FLOAT -, burnt out on
// land), its touch's dust or blast; broken, it goes through the ground from then on. Weightless it has no place of its
// own - it is where its floats put it -, and held, each point is put back at its distance in the shape from it: a lever,
// the points over it pushed up the most, those beside it hardly (the whole wreck pushed straight up until then). A
// point's way up from that push gone as a float's is, all of them dragged along the ground once a step. An aircraft no
// longer ends at its touch as at its middle's hit: it lies on it as on a float (at rest its end as on held floats)
internal void us_crown(uc_corpse *k, const void *mesh, float dt, uint8_t *held, uint8_t *snap) {
    const int i = US_CROWN_BIT;
    float c[3], cb[3];
    if (k->crown <= 0.0f || k->shatters || k->gnd_off & (1 << i) || !us_crown_at(k, c) || !us_ground_at(mesh, c[0], c[1])) return;   // (a flier that shatters: its middle alone)
    float g = mesh_z(mesh, c[0], c[1]);
    if (c[2] >= g || !us_crown_of(k, (const float (*)[3])k->body, cb)) return;
    int first = !(*held & (1 << i)), hurt = 0;   // (its way at its first touch this step)
    float v = k->crown_qok ? (k->crown_q[2] - c[2]) / dt : 0.0f;
    if (k->air && first) {
        int fragile = ((k->gnd_off | *snap) & ~(1 << i)) != 0;
        if (fragile || v > g_us_gnd_v) *snap |= (uint8_t)(1 << i);
        else if (v > g_us_hurt_v && !(k->gnd_hurt & (1 << i))) hurt = 1, k->gnd_hurt |= (uint8_t)(1 << i);
    }
    if (*snap & (1 << i) || hurt || (first && v > 0.0f)) us_touch(k, i, (*snap >> i & 1) | hurt, c[0], c[1], g);   // (A FLOAT'S TOUCH)
    if ((*snap & (1 << i) || hurt) && g >= k->zw) k->burnt = 1;
    *held |= (uint8_t)(1 << i);
    const float pin[3] = { c[0], c[1], g };
    // THE CROWN PUSHES NO WAY (the player, 2026-11-30: "most ships and aircraft slide a lot on the floor ... on terrain
    // slopes ... the wreck even speed up and slides 1 whole tile after alredy having slowed down"): the lever only
    // raises and lowers - the ground holds the crown up, it pushes nothing sideways. Put back along the line from the
    // pin, the points went sideways each round with nothing against it, a way the next step kept: a transport
    // helicopter lying on a skid and its crown on a slope slid on at 0.04 - 0.054 tiles/s for 20 s and more (1.5
    // tiles), the crown's shifts a quarter of it, the way they gave the rest; their mean taken back, they still turned
    // the wreck about its up (its nose and tail 0.008 tiles/s round its middle, never at rest)
    for (int n = 0; n < k->n; n++) {
        float *p = k->sp[n], *q = k->sq[n], d[3], e[3], len = 0.0f, rest = 0.0f;
        for (int j = 0; j < 3; j++) d[j] = p[j] - pin[j], e[j] = k->body[n][j] - cb[j], len += d[j] * d[j], rest += e[j] * e[j];
        len = sqrtf(len), rest = sqrtf(rest);
        if (len < 1e-6f) continue;
        float f = (rest - len) / len;
        p[2] += d[2] * f;
        if (d[2] * f > 0.0f && q[2] < p[2]) q[2] = p[2];
        if (first) q[0] = p[0] - (p[0] - q[0]) * 0.8f, q[1] = p[1] - (p[1] - q[1]) * 0.8f;
    }
}
// THE HALVES KEPT APART (the player, 2026-11-13: "one remaining problem is them sliding into each other, maybe a simple
// sphere collison betwen the two pieces ... the "collison" is only betwen the two halfes"; a capsule each instead of a
// sphere - one big enough to keep them apart at the break held their middles apart too, and a V or the two on end side
// by side, the broken ends together, couldn't be): each half is a line along its length with a radius (US_HALF_R of its
// side floats' spacing), the line short of its ends by it, so at the break the two just touch. Closer than their radii,
// each half is moved apart by half the overlap, most where they touch (its points by how near they lie along it), and
// loses its way toward the other there - its places moved with it, its step before too, so the push adds no way: they
// come to rest against each other, not bounce. The bow's half does it after each of its steps against the stern's as it
// lies (stepped in its own run, a step apart at most); nothing else touches them.
#define US_HALF_R 0.5f
// a half's line a .. b (along its length u, bow-ward), its radius, its length, its middle - its stretch of the hull
// (its cuts and end) on the middle line through its side floats, placed by its pose (a half keeps its own points: its
// floats no longer lie 0.4 of its length from its middle, A HALF KEEPS ITS POINTS)
internal void us_pose(const uc_corpse *k, float *t);   // below
internal int us_capsule(const uc_corpse *k, float *a, float *b, float *u, float *r, float *len, float *mid) {
    float t[16], w = 0.0f, base[3], ca = 0.0f, ll = 0.0f;
    memset(t, 0, sizeof t);   // (left so when its floats give no pose: none, below)
    us_pose(k, t);
    for (int j = 0; j < 3; j++) w += (k->sp[2][j] - k->sp[3][j]) * (k->sp[2][j] - k->sp[3][j]);
    for (int j = 0; j < 3; j++) base[j] = 0.5f * (k->body[2][j] + k->body[3][j]), ca += base[j] * k->along[j];
    float lo = k->half == 2 ? k->ends[0] : k->half == 1 ? k->cut2 : k->cut, hi = k->half == 1 ? k->ends[1] : k->half == 2 ? k->cut : k->cut2;
    *len = hi - lo, *r = US_HALF_R * sqrtf(w);
    if (*len < 1e-6f) return 0;
    float h = fmaxf(0.5f * *len - *r, 0.0f), at = 0.5f * (lo + hi) - ca, bm[3];
    for (int j = 0; j < 3; j++) bm[j] = base[j] + at * k->along[j];
    for (int r2 = 0; r2 < 3; r2++) {
        mid[r2] = t[r2 * 4 + 3] + t[r2 * 4] * bm[0] + t[r2 * 4 + 1] * bm[1] + t[r2 * 4 + 2] * bm[2];
        u[r2] = t[r2 * 4] * k->along[0] + t[r2 * 4 + 1] * k->along[1] + t[r2 * 4 + 2] * k->along[2], ll += u[r2] * u[r2];
    }
    ll = sqrtf(ll);
    if (ll < 1e-6f) return 0;
    for (int j = 0; j < 3; j++) u[j] /= ll, a[j] = mid[j] + h * u[j], b[j] = mid[j] - h * u[j];
    return 1;
}
// the closest points c1 on p1 .. q1 and c2 on p2 .. q2 (Ericson, Real-Time Collision Detection 5.1.9)
internal void us_closest(const float *p1, const float *q1, const float *p2, const float *q2, float *c1, float *c2) {
    float d1[3], d2[3], rr[3], a = 0, e = 0, f = 0, c = 0, b = 0, s = 0.0f, t = 0.0f;
    for (int j = 0; j < 3; j++) d1[j] = q1[j] - p1[j], d2[j] = q2[j] - p2[j], rr[j] = p1[j] - p2[j];
    for (int j = 0; j < 3; j++) a += d1[j] * d1[j], e += d2[j] * d2[j], f += d2[j] * rr[j], c += d1[j] * rr[j], b += d1[j] * d2[j];
    if (a < 1e-9f && e < 1e-9f) s = t = 0.0f;
    else if (a < 1e-9f) s = 0.0f, t = clamp01(f / e);
    else if (e < 1e-9f) t = 0.0f, s = clamp01(-c / a);
    else {
        float den = a * e - b * b;
        s = den > 1e-12f ? clamp01((b * f - c * e) / den) : 0.0f;
        t = (b * s + f) / e;
        if (t < 0.0f) t = 0.0f, s = clamp01(-c / a);
        else if (t > 1.0f) t = 1.0f, s = clamp01((b - c) / a);
    }
    for (int j = 0; j < 3; j++) c1[j] = p1[j] + s * d1[j], c2[j] = p2[j] + t * d2[j];
}
// one half moved by push along n (most at its contact c) and its way toward the other there taken (n: away from it)
internal void us_half_push(uc_corpse *k, const float *n, float push, const float *c, const float *u, float len, const float *mid) {
    float at = 0.0f;
    for (int j = 0; j < 3; j++) at += (c[j] - mid[j]) * u[j];
    for (int i = 0; i < k->n; i++) {
        float al = 0.0f, vn = 0.0f;
        for (int j = 0; j < 3; j++) al += (k->sp[i][j] - mid[j]) * u[j];
        float f = clamp01(1.0f - fabsf(al - at) / len);
        for (int j = 0; j < 3; j++) vn += (k->sp[i][j] - k->sq[i][j]) * n[j];
        for (int j = 0; j < 3; j++) {
            k->sp[i][j] += f * push * n[j], k->sq[i][j] += f * push * n[j];
            if (vn < 0.0f) k->sq[i][j] += f * vn * n[j];   // (its way toward the other gone)
        }
    }
}
internal void us_halves_apart(uc_corpse *k, uc_corpse *o) {
    float a1[3], b1[3], u1[3], m1[3], r1, l1, a2[3], b2[3], u2[3], m2[3], r2, l2, c1[3], c2[3], n[3], d = 0.0f;
    if (!us_capsule(k, a1, b1, u1, &r1, &l1, m1) || !us_capsule(o, a2, b2, u2, &r2, &l2, m2)) return;
    us_closest(a1, b1, a2, b2, c1, c2);
    for (int j = 0; j < 3; j++) n[j] = c1[j] - c2[j], d += n[j] * n[j];
    d = sqrtf(d);
    if (d >= r1 + r2 || (k->stuck && o->stuck)) return;
    if (d > 1e-6f) for (int j = 0; j < 3; j++) n[j] /= d;
    else {   // (their lines cross: apart along the bow's half's length)
        for (int j = 0; j < 3; j++) n[j] = u1[j];
    }
    // (one at rest - AT REST BY ITS PLACE - stays: the other moved all the way)
    float push = (k->stuck || o->stuck ? 1.0f : 0.5f) * (r1 + r2 - d), m[3] = { -n[0], -n[1], -n[2] };
    if (!k->stuck) us_half_push(k, n, push, c1, u1, l1, m1);
    if (!o->stuck) us_half_push(o, m, push, c2, u2, l2, m2);
}
// simulated on to the walk's game time (at most 3 s at once: one long out of the view jumps there); a ship that breaks
// in two broken as its time comes
internal void us_overlay(const uc_corpse *k);   // below
internal void um_step(uc_corpse *k, float now, const void *mesh), um_snap(uc_corpse *k), um_overlay(const uc_corpse *k);   // collect_remains_masts.c
internal void us_run(uc_corpse *k) {
    if (g_uc_now < 0.0) return;
    if (g_uc_now - k->sim > 3000.0) k->sim = g_uc_now - 3000.0;
    const void *mesh = map_mesh_at(game_map());
    uc_corpse *other = NULL;   // the bow's piece: the middle's, else the stern's; the middle's: the stern's (THE HALVES KEPT APART)
    for (int want = k->half == 1 ? 3 : 2; want >= 2 && !other && (k->half == 1 || k->half == 3); want--)
        for (uint32_t i = 0; i < g_kc_n && !other; i++)
            if (g_kc[i].twin && g_kc[i].half == want && g_kc[i].serial == k->serial) other = &g_kc[i];
    while (k->sim + US_DT * 1000.0 <= g_uc_now) {
        k->sim += US_DT * 1000.0;
        float t = (float)((k->sim - k->died) / 1000.0);
        if (k->snap_t >= 0.0f && !k->half && t >= k->snap_t) us_snap(k, t, 0);
        us_step(k, t, mesh);
        if (k->floor_snap && k->floor_hit && !k->half && ++k->floor_hit > US_FLOOR_STEPS) us_snap(k, t, 1);   // (BREAKING ON THE SEABED)
        // (not a spaceship's: its pieces are kicked apart; a short wide one's - a Space Dock's three of 0.5 tiles with
        // capsules 0.75 across - overlapped from the break and were flung at 4 tiles/s, 2026-11-26)
        if (other && !k->space) us_halves_apart(k, other);
        um_step(k, t, mesh);
        if (k->space && !k->blown) {
            float m[3] = { 0, 0, 0 };
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 3; j++) m[j] += 0.25f * k->sp[i][j];
            // drifted off the map's edge: let go there, unseen (a Space Dock's piece 2026-11-26 - drawn it was a fault's
            // notice, uc_corpse_on_map)
            if (!(isfinite(m[0]) && isfinite(m[1]) && mesh_has_tile(mesh, (int)floorf(m[0]), (int)floorf(m[1])))) {
                k->blown = 1;
                break;
            }
            if (k->boom_t >= 0.0f && t >= k->boom_t) {   // (A SPACESHIP'S WRECK) its blast
                us_fx(k, US_FX_BOOM, m[0], m[1], m[2]);
                k->blown = 1;
                break;
            }
        }
    }
    us_overlay(k);
}
// THE WRECKS' POINTS ON THE OVERLAY (the player, 2026-11-29: "could you add an overlay option that display these points?";
// [display] overlay wrecks, the pipe's overlay wrecks): each simulated wreck's points as marks at their places in the
// air, drawn over everything - its floats (red broken, green on the ground or the seabed in its last step, else by what
// it lifts: deep blue less than its share of the weight, light blue less than at first, white as at first - the
// player, 2026-11-29: "the ships floats arent colored,
// they should be green when resting on floor, also draw them light blue when flooding and deep blue when filled"),
// its ballast grey (a helicopter's hollow until it weighs), an airplane's tailplane yellow, its fin cyan, its nose weight orange, a helicopter's rotor hub
// cyan, an aircraft's ground collider (its middle, up its body by US_HIT_HIGH) a magenta diamond - hollow once it
// is stuck, red once it hit the ground (magenta at rest on its floats: the player, 2026-11-29, "turn the center point
// red when it hit ground, so that its esier to diferentiate betwen rest anchor and it having collided") -, its crown (ITS CROWN) a violet triangle. Drawn after its steps each frame it is drawn; gone a second after it no longer is
internal void us_overlay(const uc_corpse *k) {
    static int layer = -2;
    if (layer == -2) layer = overlay_layer("wrecks");
    if (!overlay_on(layer)) return;
    overlay_begin(layer, (uintptr_t)k, game_time(), 1000);
    float t = (float)((k->sim - k->died) / 1000.0);
    for (int i = 0; i < k->n; i++) {
        const float *p = k->sp[i];
        // a float's flooding by its buoyancy now (us_step's b, of its share of the weight): under its share flooded,
        // under its first flooding, else dry - by what it lifts, which a break carries over (by its plan's progress
        // until ITS FLOOD CARRIED OVER: a half's float that had to flood further showed as begun again)
        float b = k->lift;
        if (i < 4 && k->wet_at >= 0.0f && k->leak[i][2] > 0.0f) {
            float r = (t + (k->air ? 0.0f : US_LEAK_HEAD) - k->wet_at - k->leak[i][1]) / k->leak[i][2];
            r = r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r * r * (3.0f - 2.0f * r);
            b = k->leak[i][3] + (k->leak[i][0] - k->leak[i][3]) * r;
        }
        uint32_t c = i < 4 ? (k->air && k->gnd_off & (1 << i) ? 0xFFFF3030u : k->air && k->gnd_hurt & (1 << i) ? 0xFFFFC020u : k->floor_on & (1 << i) ? 0xFF30E040u
                              : b < 1.0f ? 0xFF1840E0u : b < k->lift - 0.01f ? 0xFF80D0FFu : 0xFFFFFFFFu)
                   : i == 4 ? 0xFF909090u : k->heli || i == 7 ? 0xFF30E0E0u : i == 8 ? 0xFFFF9020u : 0xFFFFE040u;
        int hollow = i == 4 && k->heli && !k->ballast_on ? OVM_HOLLOW : 0;   // (a helicopter's ballast before the water)
        overlay_mark_at((vec3){ p[0], p[1], p[2] }, (i < 4 ? OVM_CIRCLE : OVM_SQUARE) | hollow, i < 4 ? 9.0f : 7.0f, c);
    }
    if (k->air) {   // its ground collider, as us_step finds it
        float m[3] = { 0, 0, 0 }, a[3], b[3], u[3], lu2 = 0.0f;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 3; j++) m[j] += 0.25f * k->sp[i][j];
        for (int j = 0; j < 3; j++) a[j] = k->sp[0][j] - k->sp[1][j], b[j] = k->sp[2][j] - k->sp[3][j];
        u[0] = a[1] * b[2] - a[2] * b[1], u[1] = a[2] * b[0] - a[0] * b[2], u[2] = a[0] * b[1] - a[1] * b[0];
        for (int j = 0; j < 3; j++) lu2 += u[j] * u[j];
        if (lu2 > 1e-12f)
            for (int j = 0; j < 3; j++) m[j] += k->hit / sqrtf(lu2) * u[j];
        overlay_mark_at((vec3){ m[0], m[1], m[2] }, OVM_DIAMOND | (k->stuck ? OVM_HOLLOW : 0), 13.0f, k->stuck == 2 ? 0xFFFF3030u : 0xFFFF40FFu);
    }
    float c[3];
    const int cr = 1 << US_CROWN_BIT;   // (ITS CROWN A FLOAT: coloured as a float, violet free)
    if (k->crown > 0.0f && us_crown_at(k, c))
        overlay_mark_at((vec3){ c[0], c[1], c[2] }, OVM_TRIANGLE, 11.0f, k->gnd_off & cr ? 0xFFFF3030u : k->gnd_hurt & cr ? 0xFFFFC020u : k->floor_on & cr ? 0xFF30E040u : 0xFF9060FFu);
    um_overlay(k);
    overlay_end();
}
// its pose into t (rows, the place in the fourth column) from its floats p (its own, or where they were a step before):
// bow-ward from the stern to the bow, port-ward from starboard to port square to it, up square to both - the hull's own
// axes there
internal void us_pose_at(const uc_corpse *k, const float (*p)[3], float *t) {
    float a[3], b[3], u[3], la = 0.0f, lb = 0.0f, ab = 0.0f, mean[3] = { 0, 0, 0 }, body[3] = { 0, 0, 0 };
    for (int j = 0; j < 3; j++) a[j] = p[0][j] - p[1][j], b[j] = p[2][j] - p[3][j], la += a[j] * a[j];
    la = sqrtf(la);
    if (la < 1e-6f) return;
    for (int j = 0; j < 3; j++) a[j] /= la, ab += a[j] * b[j];
    for (int j = 0; j < 3; j++) b[j] -= ab * a[j], lb += b[j] * b[j];
    lb = sqrtf(lb);
    if (lb < 1e-6f) return;
    for (int j = 0; j < 3; j++) b[j] /= lb;
    u[0] = a[1] * b[2] - a[2] * b[1], u[1] = a[2] * b[0] - a[0] * b[2], u[2] = a[0] * b[1] - a[1] * b[0];
    const float up[3] = { 0.0f, 0.0f, 1.0f };
    for (int r = 0; r < 3; r++)   // the world's axes over the hull's: [a b u] times [along across up] turned
        for (int c = 0; c < 3; c++) t[r * 4 + c] = a[r] * k->along[c] + b[r] * k->across[c] + u[r] * up[c];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++) mean[j] += 0.25f * p[i][j], body[j] += 0.25f * k->body[i][j];
    for (int r = 0; r < 3; r++) t[r * 4 + 3] = mean[r] - (t[r * 4] * body[0] + t[r * 4 + 1] * body[1] + t[r * 4 + 2] * body[2]);
}
internal void us_pose(const uc_corpse *k, float *t) { us_pose_at(k, (const float (*)[3])k->sp, t); }
// a spaceship's piece's points in the hull's own space: four floats and the ballast over its stretch a .. b along its
// length, as a whole ship's over its hull (the same beam, the ballast as deep; a ship's half keeps the ship's own:
// us_half_points)
internal void us_body_half(uc_corpse *k, float a, float b) {
    float c[3], ca = 0.0f, ha = 0.0f, z4 = k->body[4][2];
    for (int j = 0; j < 3; j++) c[j] = 0.25f * (k->body[0][j] + k->body[1][j] + k->body[2][j] + k->body[3][j]);
    for (int j = 0; j < 3; j++) ca += c[j] * k->along[j], ha += 0.5f * (k->body[2][j] - k->body[3][j]) * k->across[j];
    float mid = 0.5f * (a + b), hl = 0.4f * (b - a);
    for (int j = 0; j < 3; j++) {
        float base = c[j] + (mid - ca) * k->along[j];
        k->body[0][j] = base + hl * k->along[j], k->body[1][j] = base - hl * k->along[j];
        k->body[2][j] = base + ha * k->across[j], k->body[3][j] = base - ha * k->across[j];
        k->body[4][j] = base;
    }
    k->body[4][2] = z4;
    k->shift = 0.0f, k->shift_to = 0;
}
// A HALF KEEPS ITS POINTS (the player, 2026-11-29: "ships that break up have lots of edge cases ... mostly becaus they
// are a fresh set of floats. what if a half only copies the points its intrested in at their exact relative position.
// both halfes get a copy of the two middle floats, and a copy of the edn float on their side"): until then each half got
// four floats and a ballast of its own over its stretch, placed by the ship's pose - points under their ground flung it,
// a dig and a leak plan read for one point fell to another. Now the bow's half keeps the ship's bow float, its side
// floats and its ballast as they are (their places, their way, their digs) and the stern's half its stern float and
// copies of the same; each half's float at the break (the bow's half's stern float, the stern's half's bow float) is
// the side floats' middle - their mean place, way and dig - so a half's points keep the ship's frame and its pose the
// ship's at the break
internal void us_half_points(uc_corpse *k, int bow) {
    int m = bow ? 1 : 0;
    for (int j = 0; j < 3; j++) {
        k->body[m][j] = 0.5f * (k->body[2][j] + k->body[3][j]);
        k->sp[m][j] = 0.5f * (k->sp[2][j] + k->sp[3][j]);
        k->sq[m][j] = 0.5f * (k->sq[2][j] + k->sq[3][j]);
    }
    k->dig[m] = 0.5f * (k->dig[2] + k->dig[3]), k->dug[m] = 0.5f * (k->dug[2] + k->dug[3]);
    k->touched &= (uint8_t)~(1 << m);
}
// ITS FLOOD CARRIED OVER (the player, 2026-11-29: "the flood level isnt carried over on a break"): float i kept from the
// ship at a break (at: the leaks' clock), its plan's aim aim (no more than it has), the half's own start from now and
// length - its buoyancy carried over and, since then, how far it had flooded too: until then each one began a plan of
// the half's from where it was, 1.5 - 9 s on (a float flooding paused and the overlay showed it dry again). One under
// way goes on on its own clock, its start moved so that it is where it was now; one not begun yet takes the half's
// start; one done stays done, unless it lifts more than the aim (a ship's own aims are over a half's): from now on
// toward it
internal void us_flood_on(uc_corpse *k, int i, float at, float aim, float from, float len) {
    float *l = k->leak[i], r = (at - l[1]) / l[2], u = r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r * r * (3.0f - 2.0f * r);
    float cur = l[3] + (l[0] - l[3]) * u, to = fminf(aim, cur);
    if (r <= 0.0f) l[3] = cur, l[0] = to, l[1] = at + from, l[2] = len;
    else if (u < 0.95f) l[3] = (cur - to * u) / (1.0f - u), l[0] = to;   // (on its own clock: cur at u now)
    else if (cur > aim) l[3] = cur, l[0] = aim, l[1] = at, l[2] = len;
}
// a half's leaks from now (t s after the death) by its own stream, its broken end dropping and the half drifting away
// from the other (sign: + bow-ward; now: the ship's pose); floor: broken on the seabed (BREAKING ON THE SEABED).
// ITS FLOODING GOES ON (the player, 2026-11-29: "is the flooding sim still going after the break?", then "yes, build
// that"): its floats kept from the ship (A HALF KEEPS ITS POINTS) go on from their own flooding and never gain any
// (their aims the half's plan's, at most what they have: ITS FLOOD CARRIED OVER), the one at the break from its side
// floats' mean - all of them from the ship's floats' mean until then: a flooded end rose again, a dry one dropped
internal void us_half_go(uc_corpse *k, const float *now, float t, float sign, int floor) {
    uint32_t s = us_seed(k->serial, 0x27220A95u + k->half);
    int cut = k->half == 1 ? 1 : 0, end = 1 - cut;   // the bow's half's stern float lies at the break, the stern's half's bow float
    float at = t + US_LEAK_HEAD - k->wet_at, cur[4];   // the leaks' clock now (us_step's u), each float's buoyancy now
    for (int i = 0; i < 4; i++) {
        float u = (at - k->leak[i][1]) / k->leak[i][2];
        u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u * u * (3.0f - 2.0f * u);
        cur[i] = k->leak[i][3] + (k->leak[i][0] - k->leak[i][3]) * u;
    }
    // ... and flooded is under its own weight (the player, the same day: "broken halfes end have a tendency to stand up,
    // even when the end point is fully flooded", "its when they alredy rest on the floor still"): a float's buoyancy is
    // its plan's times its share of all the weight (us_carry: 1.75 for a ship, its floats carry its ballast) - an end
    // flooded to 0.3 - 0.7 still lifted 0.5 - 1.2 of its own weight, and with the half's ballast at its break on the
    // seabed it rose (logged: the far end up 0.02 - 0.03 tiles/s, a half from level to 11 - 18 degrees in 15 s, one to
    // 75; the planing, the halves' push, the turning's hold and the ballast's floor ruled out). The aims are of a float's
    // own weight now: over the carry
    float lift = 1.0f / us_carry(k);
    k->leak[cut][3] = 0.5f * (cur[2] + cur[3]);
    k->leak[cut][0] = (-0.4f - 0.4f * us_rnd(&s)) * lift, k->leak[cut][1] = at, k->leak[cut][2] = 0.6f + 0.8f * us_rnd(&s);
    float aim = (0.3f + 0.4f * us_rnd(&s)) * lift, from = 5.0f + 4.0f * us_rnd(&s);
    us_flood_on(k, end, at, aim, from, 10.0f + 6.0f * us_rnd(&s));
    for (int i = 2; i < 4; i++) {
        aim = (0.2f + 0.4f * us_rnd(&s)) * lift, from = 1.5f + 2.0f * us_rnd(&s);
        us_flood_on(k, i, at, aim, from, 6.0f + 5.0f * us_rnd(&s));
    }
    if (floor) {   // its broken end and one side deeper in the seabed (its leaks as a broken half's on the water)
        // a point of it in the seabed counts as dug in as deep as it lies (the player, the same day: "the pice hitting
        // the ground bounces/ fling up a bit sometimes": its points - new ones over its own stretch until 2026-11-29, now
        // the ship's and the side floats' middle - could start under their ground, and the push out of it went through
        // the half as a fling)
        const void *mesh = game_map() ? map_mesh_at(game_map()) : NULL;
        float below[US_PTS];
        us_below(k, below);
        for (int i = 0; i < US_PTS && mesh; i++) {
            const float *p = k->sp[i];
            if (!us_ground_at(mesh, p[0], p[1])) continue;
            float g = mesh_z(mesh, p[0], p[1]), under = g + below[i] - us_dig(k, i, g) - p[2];
            if (under > 0.0f) k->dug[i] += under;
        }
        k->dig[cut] += US_FLOOR_SAG;
        k->dig[2 + (us_rnd(&s) < 0.5f)] += 0.4f * US_FLOOR_SAG * us_rnd(&s);
    }
    float al[3], dt = (float)US_DT;
    for (int r = 0; r < 3; r++) al[r] = now[r * 4] * k->along[0] + now[r * 4 + 1] * k->along[1] + now[r * 4 + 2] * k->along[2];
    for (int i = 0; i < US_PTS; i++)
        for (int r = 0; r < 3; r++) k->sq[i][r] -= sign * US_SNAP_PART * dt * al[r];
    k->sq[cut][2] += US_SNAP_DROP * dt;
}
// a spaceship's piece placed by the pose now and a step before, and kicked (A SPACESHIP'S WRECK): along the ship by side
// (+ bow-ward, - stern-ward, 0 the middle: sideways only), sideways, down, a spin of its own; its blast's time
internal void us_space_go(uc_corpse *k, const float *now, const float *was, float t, float side) {
    for (int i = 0; i < US_PTS; i++)
        for (int r = 0; r < 3; r++) {
            const float *p = k->body[i];
            k->sp[i][r] = now[r * 4 + 3] + now[r * 4] * p[0] + now[r * 4 + 1] * p[1] + now[r * 4 + 2] * p[2];
            k->sq[i][r] = was[r * 4 + 3] + was[r * 4] * p[0] + was[r * 4 + 1] * p[1] + was[r * 4 + 2] * p[2];
        }
    uint32_t s = us_seed(k->serial, 0x5BD1E995u + k->half);
    float al[3], ac[3], v[3], om[3], ol = 0.0f, m[3] = { 0, 0, 0 }, dt = (float)US_DT;
    for (int r = 0; r < 3; r++)
        al[r] = now[r * 4] * k->along[0] + now[r * 4 + 1] * k->along[1] + now[r * 4 + 2] * k->along[2],
        ac[r] = now[r * 4] * k->across[0] + now[r * 4 + 1] * k->across[1] + now[r * 4 + 2] * k->across[2];
    float part = side * US_SPACE_PART * (0.5f + us_rnd(&s)), sa = US_SPACE_SIDE * (2.0f * us_rnd(&s) - 1.0f);
    float su = US_SPACE_SIDE * (2.0f * us_rnd(&s) - 1.0f), down = US_SPACE_DOWN * (0.5f + us_rnd(&s));
    for (int r = 0; r < 3; r++) v[r] = part * al[r] + sa * ac[r] + (r == 2 ? su - down : 0.0f);
    for (int r = 0; r < 3; r++) om[r] = 2.0f * us_rnd(&s) - 1.0f, ol += om[r] * om[r];
    ol = sqrtf(ol);
    float w = US_SPACE_SPIN * (0.5f + 0.5f * us_rnd(&s)) / (ol > 1e-6f ? ol : 1.0f);
    for (int r = 0; r < 3; r++) om[r] *= w;
    for (int i = 0; i < 4; i++)
        for (int r = 0; r < 3; r++) m[r] += 0.25f * k->sp[i][r];
    for (int i = 0; i < US_PTS; i++) {
        float d[3] = { k->sp[i][0] - m[0], k->sp[i][1] - m[1], k->sp[i][2] - m[2] };
        k->sq[i][0] -= (v[0] + om[1] * d[2] - om[2] * d[1]) * dt;
        k->sq[i][1] -= (v[1] + om[2] * d[0] - om[0] * d[2]) * dt;
        k->sq[i][2] -= (v[2] + om[0] * d[1] - om[1] * d[0]) * dt;
    }
    k->boom_t = fmaxf(t, US_BOOM_AT + US_BOOM_RND * us_rnd(&s));
}
// it breaks (A SHIP BREAKING IN TWO) t s after its death - floor: on the seabed (BREAKING ON THE SEABED): this entry the
// bow's half, a new one the stern's; none when the table is full (it goes down whole)
internal void us_snap(uc_corpse *k, float t, int floor) {
    k->snap_t = -1.0f, k->floor_snap = 0;
    static LONG logged;
    if (floor && g_log && os_atomic_inc(&logged) <= 16)
        log_locked("# wrecks: a ship (serial %d) broke on the seabed %.1f s after its death, going down at %.2f tiles/s\n", (int)k->serial, (double)t, (double)k->hit_v);
    int three = k->cut2 > k->cut;
    if (g_kc_n + (three ? 2u : 1u) > UC_CORPSES) return;
    float now[16], was[16];
    us_pose_at(k, (const float (*)[3])k->sp, now), us_pose_at(k, (const float (*)[3])k->sq, was);
    uc_corpse *o = &g_kc[g_kc_n++];
    *o = *k;
    graphics_acquire(o->gfx);
    o->twin = 1, o->gone = 1, o->in_game = 0, o->half = 2;
    if (!floor) o->sim -= US_DT * 1000.0;   // (on the water the step at t is still to come for both: us_run takes this one's next)
    uc_corpse *mid = NULL;
    if (three) {   // the middle's (A SPACESHIP'S WRECK)
        mid = &g_kc[g_kc_n++];
        *mid = *o;
        graphics_acquire(mid->gfx);
        mid->half = 3;
    }
    k->half = 1;
    if (k->space) {   // (its pieces: points of their own over their stretches, kicked apart)
        us_body_half(k, k->cut2, k->ends[1]);
        us_body_half(o, k->ends[0], k->cut);
        if (mid) us_body_half(mid, k->cut, k->cut2);
        us_space_go(k, now, was, t, 1.0f);
        us_space_go(o, now, was, t, -1.0f);
        if (mid) us_space_go(mid, now, was, t, 0.0f);
        return;
    }
    us_half_points(k, 1), us_half_points(o, 0);   // (A HALF KEEPS ITS POINTS)
    us_half_go(k, now, t, 1.0f, floor);
    us_half_go(o, now, t, -1.0f, floor);
    um_snap(k), um_snap(o);   // (each its own masts)
}
// a broken half's cut for its record (render_units.c A BROKEN SHIP'S HALF): the break's plane in the world by its pose t,
// its normal toward the half kept
internal ee_texture *us_death_texture(ee_player *pl);   // collect_remains.c
internal void us_clip_tag(const void *rec, const uc_corpse *k, const float *t) {
    if (!k->ship || !k->half) return;
    float pl[4], nt = 0.0f;
    for (int r = 0; r < 3; r++) {
        pl[r] = t[r * 4] * k->along[0] + t[r * 4 + 1] * k->along[1] + t[r * 4 + 2] * k->along[2];
        nt += pl[r] * t[r * 4 + 3];
    }
    pl[3] = -nt;   // (along . (x - its place), turned into the world: the cuts are on it)
    float lo = k->half == 2 ? -1e30f : k->half == 1 ? k->cut2 : k->cut, hi = k->half == 1 ? 1e30f : k->half == 2 ? k->cut : k->cut2;
    us_death_texture(k->owner);   // (the filling's)
    float span = k->ends[1] - k->ends[0];   // (the cuts' places as shares of the hull: what the half is, with its model)
    uint32_t cuts = span > 0.0f ? (uint32_t)lrintf((k->cut - k->ends[0]) / span * 1000.0f) << 16 | (uint32_t)lrintf((k->cut2 - k->ends[0]) / span * 1000.0f) : 0;
    ud_clip_tag(rec, g_uc_walk_gen, (uint32_t)k->serial, cuts, k->half, pl, lo, hi, k->deck);
}
internal int us_burnt(const uc_corpse *k);   // below: a crashed aircraft drawn burnt out
// a shattering flier's animation, frame, next frame and fraction now, and its pose t upright on the ground once it
// shatters; others' left as they are
internal void us_shatter(const uc_corpse *k, float *t, int32_t *anim, int32_t *frame, int32_t *next, float *fraction) {
    if (!k->ship || !k->shatters) return;
    if (k->shatter_t < 0.0f) {
        *anim = k->fly_anim, *frame = *next = k->fly_frame, *fraction = 0.0f;
        return;
    }
    int32_t first = ((const int32_t *)dmg_model_anim_first_at(k->gfx))[US_SHATTER_ANIM],
            last = ((const int32_t *)dmg_model_anim_last_at(k->gfx))[US_SHATTER_ANIM],
            ms = ((const int32_t *)dmg_model_anim_frame_ms_at(k->gfx))[US_SHATTER_ANIM], n = last - first + 1;
    float f = (float)((k->sim - k->died) / 1000.0 - k->shatter_t) * 1000.0f / (ms > 0 ? (float)ms : US_SHATTER_MS);
    f = f < 0.0f ? 0.0f : f;
    int32_t i = (int32_t)f;
    *anim = US_SHATTER_ANIM, *frame = first + (i < n - 1 ? i : n - 1), *next = first + (i + 1 < n - 1 ? i + 1 : n - 1);
    *fraction = i < n - 1 ? f - (float)i : 0.0f;
    float ex = t[0], ey = t[4], l = sqrtf(ex * ex + ey * ey), cx = 0.0f, cy = 0.0f;   // its x axis laid flat
    if (l < 1e-4f) ex = 1.0f, ey = 0.0f, l = 1.0f;
    ex /= l, ey /= l;
    for (int i2 = 0; i2 < 4; i2++) cx += 0.25f * k->sp[i2][0], cy += 0.25f * k->sp[i2][1];
    const void *mesh = game_map() ? map_mesh_at(game_map()) : NULL;
    t[0] = ex, t[1] = -ey, t[2] = 0.0f, t[3] = cx;
    t[4] = ey, t[5] = ex, t[6] = 0.0f, t[7] = cy;
    t[8] = 0.0f, t[9] = 0.0f, t[10] = 1.0f;
    t[11] = mesh && us_ground_at(mesh, cx, cy) ? mesh_z(mesh, cx, cy) : t[11];
}
