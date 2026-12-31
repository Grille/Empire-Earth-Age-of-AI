// THE MOD'S WORDS: what it writes on the game's screens (the editor's boxes and dialogs, the diplomacy screen) in the
// game's language: language.eeai beside ageofai.ini, a record per word - vassal = { en = "Vassal", de = "Vasall" }. Read
// by voice/texts.c (the language's parser is above base/), kept here for the parts that may not use it (engine/). en is
// a must, any other language may be left out: English then. k_words: every word the mod asks for - a word of the file
// that isn't here, or one here that the file lacks, is a mistake, told when it is read.
internal const char *const k_words[] = {
    "vassal", "vassal_of",                                                 // the diplomacy screen (mod/system.eeai)
    "sanity_check", "rows", "columns",                                     // editor_place.c
    "formation", "form_rotate", "form_short_line", "form_long_line", "form_loose_line", "form_staggered_line",
    "form_deep_wedge", "form_shallow_wedge", "form_inward_circle", "form_outward_circle",
    "mode_placement", "mode_orders", "clear_orders",                       // editor_place.c, editor_orders.c
    "cliff_rock_1", "cliff_rock_2", "cliff_color", "water_color",          // terrain_cliffs.c
    "min_height", "max_height", "min_slope", "max_slope", "water_at",      // terrain_filter.c
    "cliffs", "cliffs_any", "cliffs_none", "cliffs_only",
    "ok", "cancel", "delete", "colour_new", "colour_edit", "colour_kind", "colour_flat",   // terrain_colour.c
    "colour_ramp", "colour_each", "colour_blend", "blend_srgb", "blend_linear", "blend_oklab", "colour_slots", "recent",
    "slots_short",
    "colour_player",         // player_colour.c
    "multiplayer_blocked",                                                 // mp_block.c
    "mp_start_refused", "mp_pc", "mp_other_build", "mp_other_personalities", "mp_other_settings", "mp_no_fingerprint", "mp_take_button", "mp_taken",   // mp_settings.c
    "map_age_of_ai",                                                       // mapgen.c: the mod's map type in the game's list
    "map_options", "map_layout", "map_rotation", "map_land", "map_climate", "map_climate_range", "map_climate_zones", "map_rain", "map_rain_range",    // map_options.c: its options
    "map_biome_size", "map_mountains", "map_mountain_size", "map_plateaus", "map_plateau_size", "map_plateau_tiers", "map_hills", "map_hill_size", "map_rivers", "map_lakes", "map_islands", "map_fjords", "map_erosion", "map_forests", "map_forest_rain", "map_forest_size", "map_group_forests", "map_group_climate", "map_group_geography", "map_group_mountains", "map_group_plateaus", "map_group_hill_lands", "map_group_water","map_group_resources", "map_mines", "map_forage",
    "map_group_starting_resources", "map_start_resources", "map_start_forage", "map_start_gold", "map_start_iron", "map_start_stone", "map_start_herds", "map_start_forests",
    "map_new_seed", "map_keep_seed", "map_options_button", "map_start", "map_v_capitol", "map_v_town", "map_v_nomads", "map_v_landfall", "map_v_planetfall", "map_start_citizens", "map_v_per_player",
    "map_v_two_continents", "map_v_deg_0", "map_v_deg_90", "map_v_deg_180", "map_v_deg_270", "map_v_random", "map_v_small", "map_v_normal", "map_v_large", "map_v_cold", "map_v_cool", "map_v_warm",
    "map_v_hot", "map_v_arid", "map_v_dry", "map_v_wet", "map_v_lush", "map_v_none", "map_v_one", "map_v_two", "map_v_three", "map_v_four", "map_v_strong", "map_v_moderate", "map_v_even", "map_v_wide", "map_v_narrow", "map_v_uniform", "map_v_very_few", "map_v_few","map_v_many",
    "map_v_lots", "map_v_north_south", "map_v_poles", "map_v_mixed", "map_v_tiny", "map_v_huge", "map_v_one_continent", "map_v_old_new_world", "map_v_donut", "map_v_archipelago", "map_v_landlocked", "map_v_lakeland", "map_v_planets", "map_v_new_planet", "map_v_nothing", "map_v_food", "map_v_food_metal", "map_v_standard", "map_v_island", "map_v_custom",
    "rule_options", "rule_hint", "rule_as_standard", "rule_as_tournament", "rule_group_epochs", "rule_group_economy", "rule_group_strength", "rule_epoch_cost", "rule_first_epoch",   // rule_options.c: the game variant's rules
    "rule_second_epoch", "rule_gathering_speed", "rule_wonder_cost", "rule_tower_cost", "rule_morale_houses", "rule_building_hp", "rule_tower_hp", "rule_wall_hp", "rule_earthquake_damage", "rule_group_units", "rule_priests", "rule_prophets",
    "map_size_enormous", "map_size_colossal", "map_size_titanic",          // map_sizes.c: the sizes past Gigantic
    "diplomacy", "close",                                                  // screens/diplomacy.c
    "ds_opinion", "ds_send", "ds_talk_empty", "allied", "neutral", "at_war", "defeated", "your_vassal", "your_lord", "your_subvassal", "your_overlord",
    "ds_allied_with", "ds_neutral_with", "ds_at_war_with", "ds_nobody", "op_hostile", "op_unfriendly", "op_indifferent", "op_friendly", "op_trusting",
    "ds_you", "ds_propose", "ds_ask", "ds_clear",
    "ds_tr_hint", "ds_tr_full", "ds_tr_proposed", "ds_tr_asked", "ds_tr_added", "ds_tr_not_sent", "res_food", "res_wood",
    "res_stone", "res_gold", "res_iron", "ds_ti_peace", "ds_ti_alliance", "ds_ti_war_on", "ds_ti_leave_with", "ds_ti_vassal", "ds_ti_free", "ds_tr_r_free", "ds_free_unanswered", "ds_supplies_unanswered", "ds_ti_mine", "ds_tr_r_mine", "ds_mine_unanswered",
    "ds_ti_peace_with", "ds_line_peace_you", "ds_line_peace", "ds_tr_r_no_war", "ds_tr_r_one_peace", "ds_tr_agrees_if", "ds_tr_word_off", "ds_offer_expired", "mem_mediated", "mem_broke_mediated",   // ai/mediate.c
    "mem_ideals", "ds_ideology", "ido_order", "ido_freedom", "ido_faith", "ido_progress", "ido_takes_vassal", "ido_frees_vassal", "ido_serves_lord",   // ai/ideology.c
    "ido_rebels", "ido_breaks_alliance", "ido_breaks_peace", "ido_stands_by_ally", "ido_threatens", "ido_helps_weaker", "ido_trades", "ido_makes_peace", "ido_shows_mercy", "ido_kills_citizens", "ido_builds_wonder",
    "ds_tr_accepted", "ds_tr_refused", "ds_tr_impossible", "ds_tr_would_accept", "ds_tr_price", "ds_tr_yields_at", "ds_tr_fights_on", "ds_h_almost", "ds_h_more", "ds_h_far", "ds_h_never", "ds_h_insult", "ds_h_short", "ds_h_tired",
    "ds_h_less", "ds_h_wavers", "ds_h_unmoved", "ds_h_annoyed", "ds_tr_r_player", "ds_tr_r_empty",
    "ds_tr_r_teams", "ds_tr_r_amount", "ds_tr_r_pay", "ds_tr_r_peace", "ds_tr_r_allied", "ds_tr_r_at_war", "ds_tr_r_not_allied", "ds_tr_r_vassal", "ds_tr_r_leave_vassal", "ds_tr_r_subvassal", "ds_tr_r_human",
    "ds_tr_r_lord", "ds_tr_r_never", "ds_tr_r_yield", "ds_tr_r_block", "ds_tr_r_soon", "ds_accept", "ds_reject", "ds_tr_rejected", "ds_tr_thinking", "ds_in_proposes", "ds_in_demands", "ds_in_protects", "ds_in_truce", "ds_in_proposes_stance", "ds_in_proposes_see", "ds_in_offers_vs",
    "ds_ti_war", "ds_ti_leave", "ds_ti_tribute", "ds_tr_gives_all", "ds_give", "ds_threaten", "ds_tr_given", "ds_tr_gift", "ds_tr_declared", "ds_tr_left",
    "ds_ti_or_war", "ds_ti_or_leave", "ds_tr_r_gift_war", "ds_threat_left", "ds_threat_left_leave", "ds_threat_empty", "ds_tr_you_threaten", "ds_in_threatens",
    "ds_in_threatens_stance", "ds_in_threatens_see", "ds_threat_unanswered", "ds_tsp_ultimatum", "ds_tsp_time", "ds_tsp_stayed", "ds_tsp_left", "ds_relation", "ds_rel_back", "ds_tr_r_war_trade", "ds_trade_expired", "ds_tr_r_unmet", "ds_tr_r_unmet_third", "ds_unknown_player", "ds_met",
    "ds_ti_share", "ds_line_give_you", "ds_line_give", "ds_line_war_you", "ds_line_war", "ds_line_leave_you", "ds_line_leave", "ds_line_share_you", "ds_line_share", "ds_amt_get", "ds_amt_pay", "ds_amt_fee", "ds_tr_r_share_same", "ds_tr_r_share_max", "ds_tr_r_share_war", "ds_share_ended", "ds_share_in", "ds_share_out",
    "mem_start", "mem_peace", "mem_alliance", "mem_war", "mem_betrayal", "mem_tribute", "mem_deal", "mem_refused", "mem_spared", "mem_surrender", "mem_betrayed_other", "mem_lord_betrayed", "mem_left_alliance", "mem_servitude", "mem_freed", "mem_service", "mem_idle_ally", "mem_trespass", "ds_sees_you_as", "ds_claims", "role_protector", "role_friend", "role_ward", "role_threat", "role_rival", "role_nobody", "role_danger", "role_enemy", "role_prey", "rg_stronger", "rg_equal", "rg_weaker", "rg_trusted", "rg_distrusted", "rg_no_cause", "mem_earlier", "mem_attacked_ally", "mem_ally_of_enemy", "mem_spoils", "mem_threatened", "mem_gave_in", "mem_empty_threat", "mem_help", "mem_lost_soldiers", "mem_lost_citizens", "mem_lost_buildings", "ds_counter", "ds_declare_war", "ds_war_sure", "ds_declares_war", "ds_leaves_alliance", "ds_your_offer", "ds_tr_you_propose", "ds_mark_vassal", "ds_lord",
    "size", "amount",                                                      // shared: others are it (map_forest_size, map_forests)
};
#define N_WORDS (int)(sizeof k_words / sizeof *k_words)
internal char *g_word[N_WORDS];

internal int word_index(const char *key) {
    for (int i = 0; i < N_WORDS; i++) if (!strcmp(k_words[i], key)) return i;
    return -1;
}
internal void word_set(int i, const char *text) {
    free(g_word[i]);
    g_word[i] = os_strdup(text);
}
// a word in the game's language (its key when the file has none - told when it was read)
internal const char *word(const char *key) {
    int i = word_index(key);
    return i >= 0 && g_word[i] ? g_word[i] : key;
}
// out (cap bytes) = the word with {1} and {2} written as these texts (names)
internal void word_names(char *out, int cap, const char *key, const char *a, const char *b) {
    int o = 0;
    for (const char *s = word(key); *s && o < cap - 1; s++) {
        if (s[0] == '{' && (s[1] == '1' || s[1] == '2') && s[2] == '}') {
            o += snprintf(out + o, (size_t)(cap - o), "%s", s[1] == '1' ? a : b);
            if (o > cap - 1) o = cap - 1;
            s += 2;
        } else out[o++] = *s;
    }
    out[o] = 0;
}
// ... as these numbers
internal void word_fill(char *out, int cap, const char *key, unsigned a, unsigned b) {
    char na[12], nb[12];
    snprintf(na, sizeof na, "%u", a), snprintf(nb, sizeof nb, "%u", b);
    word_names(out, cap, key, na, nb);
}
