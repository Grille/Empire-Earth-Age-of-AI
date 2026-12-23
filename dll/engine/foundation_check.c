// A FOUNDATION WITHOUT ITS TECH: a citizen working on a foundation of its player's - a player with a computer player,
// the mod's AIs too - has the build manager look at it again (EECPBuildManager.foundation_check, from the build goal's
// vf19): its spot no longer good, the foundation is taken down and its price given back, read off its type's tech's node
// in the player's tree. That node is read without a check: a type whose tech the player's tree lacks crashes the game
// there (0x4682DD, a null read; 2026-11-22, a test game from the player's save at minute 219, an AI of epoch 13 - which
// type is not known: the notice names it). Fix: no node, no look - the foundation stays as it is (the look at a good
// spot, 0x5E8A3B, is skipped with it: a foundation the player's tree cannot price is rare enough).
//
// NO BUILDER FOR EACH ONE THAT STOPS (the player 2026-12-23: "zheng send all its citezens to a single point?"): the look
// comes whenever a citizen's build order ends unfinished - no way through, sent out of danger, another order - and a good
// spot gets a further citizen (unit_build_next), however many are on it already. Many orders end twice (cleared, then
// dropped), so each stop can add one: a harbour tower its builders could not begin had 1063 of 1187 citizens on it after
// 25 minutes, crowding each other off its ring, 60 left for work, 171281 builders picked. Now a foundation FC_CREW
// citizens still have an order for asks for none - the one whose order ends may still count, so not one but two.
#define FC_CREW 2
internal unsigned g_fc_enough[PLAYER_SLOTS];   // looks at a foundation with a crew: no further builder asked for
internal int fc_crewed(ee_player *pl, const ee_unit *f) {
    int n = 0;
    FOR_PLAYER_UNITS(u, pl) {
        const ee_goal *g = unit_get_goal(u);
        if (g && goal_is_build(g) && goal_get_building(g) == f && unit_alive(u) && ++n >= FC_CREW) return 1;
    }
    return 0;
}
internal void __thiscall hook_foundation_check(ee_build_mgr *bm, ee_unit *f) {
    ee_player *pl = bm ? build_mgr_get_player(bm) : NULL;
    if (pl && f && fc_crewed(pl, f)) { g_fc_enough[pslot(player_get_index(pl))]++; return; }
    // nobody can walk to it now: no look, it would take the foundation down at once - build.c SHUT OFF does after a while
    struct rm_round way;
    rm_round_unit(&way, pl ? player_get_index(pl) : -1, f);
    if (pl && f && !player_is_human(pl) && rm_round_shut(&way, pl, unit_get_tile(f))) return;
    ee_unit_type *td = f ? unit_get_type_data(f) : NULL, *ty = td ? type_data(unit_type_get_id(td)) : NULL;
    int tech = ty ? unit_type_get_tech(ty) : 100000;
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (tt && tech_tree_lookup(tt, tech)) { build_mgr_foundation_check(bm, f); return; }
    notice("a foundation whose tech its player's tree lacks", "type %d of P%d, tech %d - not looked at again (it crashed the game at 0x4682DD; engine/foundation_check.c)",
           td ? unit_type_get_id(td) : -1, pl ? player_get_index(pl) : -1, tech);
}
internal void foundation_check_install(void) { patch_foundation_check(hook_foundation_check); }
