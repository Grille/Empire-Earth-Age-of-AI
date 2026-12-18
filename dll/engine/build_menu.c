// THE CITIZENS' BUILD MENU (AoC): the Space Age's Space Dock, Space Turret and Orbital Space Station have the button
// slots of the Dock, the Navy Yard and the Lighthouse of Alexandria in the game's data - the game offers the space ones
// only where the map has space, and the panel shows the later of a unit's techs in a slot over the earlier one: on a
// map with sea and space the sea's were gone from the menu (the player 2026-11-28: "space building override sea ones
// in the build menu, could you shift up the 2 space buildings and the wonder 2 menu tiles up"). Each moves two rows
// up, over its own (space_buttons_apart): the panel has 6 rows of 16, the citizen's buildings fill the lowest two, the
// third has the civs' and the scenarios' own (Pagoda, churches, bamboo walls, Radar Center) - the Space Dock comes to
// the third row's free column 6 over the Navy Yard, the Space Turret over it in the fourth, the Orbital Space Station
// in the fourth's column 12 (no citizen's button of the game's data in those slots). The prophet's Meteor Storm has the
// Hurricane's slot (10) the same way and covered it (the player 2026-12-06: "the propheat has a space desaster that
// overrides the hurricane, move it one tile up please"): one row up, slot 26, no prophet's button there. The buttons
// are one table for every player and game: moved once they are there, looked for each second of a game (a step's end)
// until then.
internal uint32_t g_bm_next;   // game time of the next look
internal int g_bm_done;        // all moved

internal void build_menu_step(void) {
    uint32_t now = game_time();
    if (g_bm_done || !build_is("aoc") || (now < g_bm_next && g_bm_next - now <= 1000)) return;
    g_bm_next = now + 1000;
    ee_tech_tree *tt = NULL;
    for (unsigned i = 0; i < game_player_count() && i < PLAYER_SLOTS && !tt; i++) {
        ee_player *pl = game_players()[i];
        tt = pl ? player_get_tech_tree(pl) : NULL;
    }
    g_bm_done = tt && space_buttons_apart(tt);
}
