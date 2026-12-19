// THE TECH TREE (ee_tech_tree), ITS TECHS (ee_tech) AND THEIR DATA (ee_tech_data), the tech effects: fields,
// functions, hooks.

// FIELDS
// A PLAYER'S TECH TREE (EETechTree, player_get_tech_tree(pl))
// +0x8 the epoch records, 0x54 apart (Art of Conquest's epoch field lies one record further: 0x538)
internal inline ee_tt_epoch *tech_tree_epoch_rec_at(const ee_tech_tree *tt, int e) { return (ee_tt_epoch *)FIELD_AT(tt, of_tech_tree_epoch_recs + e * 0x54); }
// an epoch record: +0x8 the epoch's tech's data, the new things the epoch needs +0x40 and has +0x48 (0x5BD681)

// A TECH (EETechTreeNode, tech_tree_lookup(tt, id); an epoch's node, its children: game/tech.c)
// an epoch node's children (game/tech.c): the 2017 update's vector +0x24 .. +0x28, Art of Conquest's map head +0x28
internal inline uint8_t *tech_get_kids_end(const ee_tech *t) { return FIELD(t, of_tech_kids_begin + 0x4, uint8_t *); }

// A TECH'S DATA (tech_get_data(t): the same for every player)
// +0x10 .. +0x14 the unit types that make it (its buildings)
// +0x24 its cost by resource r (2 food .. 6 iron)
internal inline int tech_data_get_cost(const ee_tech_data *d, int r) { return FIELD(d, of_tech_data_costs + (r - 2) * 4, int); }
// +0x7D it counts as one of an epoch's new things (EETechTree::vf4)
// +0x81 Art of Conquest: granted by its epoch's line upgrades (only_new)

// AN EFFECT LIST (data_game_epoch_techs[i], a tech's tech_data_get_effects): +0x4 the effect ids, +0x8 their count

// a tech effect (tech_effect(id)): +0x20 its kind (2 an attribute, 0x13 a line upgrade), +0x14 the unit type it is on
// (-1 all; a line upgrade's old type), +0x18 a line upgrade's new type, +0x2C the attribute

// FUNCTIONS
// can it be researched now (EETechTreeNode's vtable)
internal inline char tech_available(ee_tech *t) { return ((char (__thiscall *)(void *))(*(void ***)t)[value_tech_slot_tech_available])(t); }
// researched for nothing (EETechTreeNode::vf6) - the 2017 update's, AoC's takes an argument
// the tech tree's next epoch (to the game's end epoch: it sets it and sends the epoch event)
// the epoch's line upgrades granted (node: the epoch's tech, cat 7); Art of Conquest: only_new - only the ones with
// data +0x81 set (econ.c PAID UPGRADES)
internal inline void epoch_upgrades_grant(ee_tech *node, int cat, int only_new) {
    if (build_is("aoc")) ((void (__thiscall *)(void *, int, int))data_tech_fn_epoch_upgrades)(node, cat, only_new);
    else ((void (__thiscall *)(void *, int))data_tech_fn_epoch_upgrades)(node, cat);
}

// HOOKS
// the epoch's upgrades: the 2017 update's (node, category), Art of Conquest's (node, category, only new)
typedef void (__thiscall *epoch_upgrades_hook)(ee_tech *node, int cat);
typedef void (__thiscall *epoch_upgrades_aoc_hook)(ee_tech *node, int cat, int only_new);
internal inline int patch_epoch_upgrades(epoch_upgrades_hook h, epoch_upgrades_aoc_hook h_aoc) {
    return patch_call(data_tech_call_epoch_upgrades, data_tech_fn_epoch_upgrades, build_is("aoc") ? (void *)h_aoc : (void *)h);
}
// a tech researched for nothing (EETechTreeNode::vf6, its vtable slot data_tech_vts_tech_researched)
typedef int (__thiscall *tech_grant_hook)(ee_tech *t);
internal inline int patch_tech_grant(tech_grant_hook h) { return patch_vtable(data_tech_vts_tech_researched, 0, (uintptr_t)fn_tech_grant, (void *)h); }

// a standing Wall - Space piece (alive, no foundation; built or not, as the field's link takes them): one an energy
// field links to
internal int energy_wall_piece(ee_unit *u) {
    if (value_unit_type_energy_wall == NA) return 0;
    ee_unit_type *td = unit_get_type_data(u);
    return td && unit_type_get_id(td) == (int)value_unit_type_energy_wall && unit_get_hp(u) > 0 && !unit_is_foundation(u);
}
// ART OF CONQUEST'S ENERGY FIELDS (engine/energy_walls.c): a Wall - Space that should have its field and has none - the
// game's own test where it finishes or lays one (the type, no foundation, the owner's tech_energy_wall available), and
// no effect hung on it, alive, built: a building site isn't a foundation by vf22, and the construction's end makes its
// field without a look at the slot - one given before would stay beside it, drawn twice (the player 2026-11-26: "walls
// build during the game render in double strength"); energy_wall_make gives it the field as those places do. Never in
// the 2017 update
internal int energy_wall_wanted(ee_unit *u) {
    if (!fn_make_energy_wall || of_unit_effect == NA || !energy_wall_piece(u) || !unit_get_finished(u) || unit_get_effect(u)) return 0;
    ee_player *pl = unit_get_owner(u);
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    ee_tech *t = tt ? tech_tree_lookup(tt, (int)value_unit_tech_energy_wall) : NULL;
    return t && tech_available(t);
}
internal inline void energy_wall_make(ee_unit *u) { make_energy_wall(u); }
// the energy field's link (EEE3DEnergyWall): its store of a neighbour's height (unit.energy_wall_link_store, 7 bytes)
// made a call of thunk, which does the store itself (mov eax, [ebp-8]; faddp; fstp [eax]) and then its own - the
// neighbour in edi, the field in esi. 0: not AoC, or the code not as expected
internal int patch_energy_wall_link(void *thunk) {
    static const uint8_t k_store[7] = { 0x8B, 0x45, 0xF8, 0xDE, 0xC1, 0xD9, 0x18 };
    return data_unit_energy_wall_link_store && patch_insns_call(data_unit_energy_wall_link_store, k_store, 7, thunk);
}

// AoC's Space Dock, Space Turret and Orbital Space Station: their buttons two rows up from the data's slots - the Dock's,
// the Navy Yard's and the Lighthouse of Alexandria's -, the prophet's Meteor Storm one row up from the Hurricane's
// (engine/build_menu.c). The buttons are tt's (every tree's: one table); 1 when all are where they belong (or not this
// build's), 0 while one isn't in tt yet
internal int space_buttons_apart(ee_tech_tree *tt) {
    const struct { const char *name; uint32_t tech, was; int rows; } k[4] = {
        { "Space Dock", value_tech_space_dock, value_tech_space_dock_slot, 2 },
        { "Space Turret", value_tech_space_turret, value_tech_space_turret_slot, 2 },
        { "Orbital Space Station", value_tech_orbital_station, value_tech_orbital_station_slot, 2 },
        { "Meteor Storm", value_tech_meteor_storm, value_tech_meteor_storm_slot, 1 },
    };
    int done = 0;
    for (int j = 0; j < 4; j++) {
        if (k[j].tech == NA || k[j].was == NA) { done++; continue; }
        ee_tech *t = tt ? tech_tree_lookup(tt, (int)k[j].tech) : NULL;
        ee_button *b = t ? tech_get_button(t) : NULL;
        if (!b) continue;
        int to = (int)k[j].was + k[j].rows * (int)value_tech_button_row, s = button_get_slot(b);
        if (s == (int)k[j].was) {
            button_set_slot(b, to);
            log_line("# build menu: the %s's button from slot %d to %d (%s up)\n", k[j].name, s, to, k[j].rows == 1 ? "a row" : "two rows");
        } else if (s != to) log_line("# build menu: the %s's button in slot %d, not the data's %u - left there\n", k[j].name, s, k[j].was);
        done++;
    }
    return done == 4;
}
// a tech's price as the game's own function has it (a hook of it goes on with this: patch_tech_price)
internal inline int tech_price_own(ee_tech *tech, int resource, int maker, float factor) { return fn_ee_tech_tree_node_price(tech, resource, maker, factor); }
// what reaching epoch e costs tt's player of resource r: the epoch's node's price (EETechTreeEpoch::vf3 - the game
// variant's factor and, for the first two a player reaches in the game, its shares) - the node gives the share of the one
// due now whichever epoch is asked for, so a later one's is put right here; and as the data has it
internal inline float epoch_share(const ee_game_variant *v, int nth) { return nth == 0 ? game_variant_get_first_epoch(v) : nth == 1 ? game_variant_get_second_epoch(v) : 1.0f; }
internal inline int epoch_price(ee_tech_tree *tt, int e, int r) {
    ee_game_variant *v = game_variant_by(game_variant_index());
    int had = tech_tree_get_epoch(tt) - tech_tree_get_start_epoch(tt), more = e - tech_tree_get_epoch(tt) - 1;
    float now = v ? epoch_share(v, had) : 1.0f;
    return tech_price((ee_tech *)tech_tree_epoch_rec_at(tt, e), r, 0, more > 0 && now > 0.0f ? epoch_share(v, had + more) / now : 1.0f);
}
internal inline int epoch_list_price(ee_tech_tree *tt, int e, int r) {
    ee_tech_data *d = tt_epoch_get_tech_data(tech_tree_epoch_rec_at(tt, e));
    return d ? tech_data_get_cost(d, r) : 0;
}
#ifdef EE_MOD_NATIVE
// OPENEE64: a function (openee64/api/tech.cpp): an epoch node's child i, NULL past the last
ee_tech *tech_kid_at(const ee_tech *o, int i);
#endif
