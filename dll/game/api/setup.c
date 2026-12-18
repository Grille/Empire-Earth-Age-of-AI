// THE GAME SETUP (game start 0x52599B(state, setup)): its settings and player slots.

// FIELDS: 16 player slots of 0x38, then the game's settings
internal inline ee_setup_slot *setup_slot_at(const ee_setup *setup, int i) { return (ee_setup_slot *)FIELD_AT(setup, i * of_setup_slot_size); }
internal inline void setup_set_unknown_3fc(ee_setup *setup, int v) { FIELD(setup, of_setup_0x3fc, int) = v; }
// +0x400.. option bytes (the registry's Game Options): victory allowed, lock teams, lock speed, reveal map, cheat codes,
// record game, custom civs
internal inline void setup_set_flag(ee_setup *setup, int i, uint8_t v) { FIELD(setup, of_setup_flags + i, uint8_t) = v; }
// the setup screen's "Reveal map" ticked: option byte 3 (its box's event EEUIELEGameRevealMap sets it, ee 0x5CEE29)
internal inline int setup_reveal_map(const ee_setup *setup) { return FIELD(setup, of_setup_flags + 3, uint8_t) != 0; }
// a slot: +0 its type (1 human, 0 computer, 4 closed), +0x20 the player's index, +0x24 its colour, +0x28 team,
// +0x2C citizens, +0x34 flags; +0x4 (3), +0x1C, +0x30 (0) not known
internal inline void setup_slot_set_unknown_4(ee_setup_slot *slot, int v) { FIELD(slot, of_setup_slot_0x4, int) = v; }
internal inline void setup_slot_set_unknown_1c(ee_setup_slot *slot, int v) { FIELD(slot, of_setup_slot_0x1c, int) = v; }
internal inline int setup_slot_get_unknown_1c(const ee_setup_slot *slot) { return FIELD(slot, of_setup_slot_0x1c, int); }   // a lobby's human: the network's slot
internal inline void setup_slot_set_unknown_30(ee_setup_slot *slot, int v) { FIELD(slot, of_setup_slot_0x30, int) = v; }

// MORE MAP SIZES (spec/game/setup.cs, random_map.cs, path.cs): the game's lists of sizes made n long (its own
// map_scales and more), the setup copy letting the scales up to n through, and a map wider than Gigantic given
// Gigantic's script size and pathing sectors. A scale past Gigantic's needs its sides from patch_map_dims's hook and
// its name from the language lookup (map_scale_text + scale). How many of the six went in
internal inline unsigned setup_map_scales(void) { return value_setup_map_scales; }
internal inline int setup_map_scale_text(void) { return (int)value_setup_map_scale_text; }
internal int patch_map_scales(unsigned n) {
    unsigned was = value_setup_map_scales;
    if (n <= was || n > 127) return 0;
    return patch_byte(data_setup_site_scale_limit, (uint8_t)was, (uint8_t)n) + patch_byte(data_setup_site_editor_scales, (uint8_t)was, (uint8_t)n) +
           patch_byte(data_setup_site_editor_scales_end, (uint8_t)was, (uint8_t)n) +
           patch_code32(data_setup_site_setup_scales_end, value_setup_map_scale_text + was - 1, value_setup_map_scale_text + n - 1) +
           patch_code32(data_random_map_site_script_gigantic, value_path_gigantic_width, 0xFFFFFFFFu) +   // ja: never
           patch_code32(data_path_site_sectors_gigantic, value_path_gigantic_width, 0x7FFFFFFFu);        // jg: never
}
#define MAP_SCALES_PATCHES 6

// THE SETUP SCREEN'S ROWS (spec/game/setup.cs rows): the controls of a row it shows below row n instead of row was - all
// SETUP_ROW_SITES of them, how many went in. The screen's code reads them on the UI's thread, which is to call this
internal int patch_setup_rows(unsigned was, unsigned n) {
    const uintptr_t at[] = { data_setup_site_row_ready_box, data_setup_site_row_ready_text, data_setup_site_row_color_button, data_setup_site_row_color_field,
                             data_setup_site_row_team_list, data_setup_site_row_team_text, data_setup_site_row_citizens_list, data_setup_site_row_citizens_text,
                             data_setup_site_row_ping, data_setup_site_row_type_list, data_setup_site_row_type_text };
    int k = 0;
    for (unsigned i = 0; i < sizeof at / sizeof *at; i++) k += patch_byte(at[i], (uint8_t)was, (uint8_t)n);
    return k;
}
#define SETUP_ROW_SITES 11
// the players of a setup: its slots with a computer (0) or a human (1 this PC's or a seated player's, 2 a network one's)
internal int setup_player_count(const ee_setup *setup) {
    int n = 0;
    for (unsigned i = 0; i < value_setup_slots; i++) n += (unsigned)setup_slot_get_type(setup_slot_at(setup, (int)i)) <= 2;
    return n;
}
internal inline unsigned setup_rows(void) { return value_setup_rows; }
// the setup's player slots, the screen's rows of controls: slot i is player i + 1 (spec slots)
internal inline unsigned setup_slots(void) { return value_setup_slots; }
// the setup is a multiplayer game's (option byte 8: the host / join action sets it, the single-player screen clears it)
internal inline int setup_multiplayer(const ee_setup *setup) { return FIELD(setup, of_setup_flags + 8, uint8_t) != 0; }
// row i's list of player types made anew, its slot's type picked, when the screen next shows the row (spec row_lists)
internal inline void setup_row_list_stale(int i) { ((uint32_t *)data_setup_row_lists)[i] = 0; }
