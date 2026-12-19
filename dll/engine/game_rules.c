// THE GAME VARIANT "AGE OF AI" (the player 2026-12-19: "an age of ai option for game variant, wich also has an options
// butten than for custom gamerule settings. first include what differs betwen tunier and standard, like a epoch cost
// modifier"): a fourth entry in the game setup's list of variants, its rules the player's ([game_rules]; the screen:
// screens/rule_options.c, opened by the Options button beside the list - mapgen_button.c).
// All the game itself does differently between Standard and Tournament is one record a variant (spec EEGameVariant,
// dbgamevariant.dat): the prices, the hit points, the gathering ... are worked out from the world's variant's record,
// no code asks which variant it is. So the mod's variant is a record more in the game's list, filled from the rules
// before each game's start (the hit points are worked out once, as the world is made or loaded). 100% is Standard, and
// a percentage that is Tournament's rounded (epochs 38%: 1 / 2.64) plays Tournament's number itself: both can be had
// exactly. One thing the record can't say: it has one price factor for one set of unit types - Standard's the Wonders,
// Tournament's the towers; here the Wonders', and the towers' price is the hook's of the price function.
// WHOSE RULES: a new game's are this PC's, in multiplayer the host's: its Start sends them to every PC as the map's
// options go (mapgen.c hook_lobby_check), none came - Standard's. A game keeps its own: the save's block (persist.c),
// text, a rule it doesn't have Standard's.
// Without the mod the setup's variant 3 is none of the game's three: its setup copy and its saves take 0 then
// (Scenarios: every factor 1).
#define GR_FIRST SETTING_FIRST_game_rules
#define GR_LAST SETTING_LAST_game_rules
#define GR_N (GR_LAST - GR_FIRST + 1)
#define GR(key) (SETTING_##key - GR_FIRST)
#define GR_NAME_STRING 0x7A0A1   // its name's number in the language's strings: past 16 bits, none of the file's
internal struct {
    int index;            // the mod's variant in the game's list, 0 not there (0 is Scenarios)
    int v[GR_N];          // the rules in force: a factor's in percent
    int got, host[GR_N];  // a multiplayer host's, for the game that starts next
    int loaded;           // a saved game's came with it
    int priced;           // the price function is hooked
} g_gr;
internal int game_rules_variant(void) { return g_gr.index; }
internal int game_rules_on(void) { return g_gr.index && game_variant_index() == g_gr.index; }   // the running game's variant is ours
internal void game_rules_default(int *v) { for (int i = 0; i < GR_N; i++) v[i] = k_settings[GR_FIRST + i].def; }

// the mod's variant put into the game's list once the game's three are there (asked again until they are: the data may
// be loaded after the mod is), a copy of Standard's until a game starts
internal void game_rules_variant_add(void) {
    if (g_gr.index || g_set.vanilla_compatible || !game_variant_by(GAME_VARIANT_STANDARD)) return;
    if (!game_string_add(GR_NAME_STRING, "map_age_of_ai")) return;
    int i = game_variant_add(GAME_VARIANT_STANDARD, GR_NAME_STRING);
    g_gr.index = i > 0 ? i : 0;
    if (g_log) log_locked("# game rules: the variant \"Age of AI\" %s (%d)\n", i > 0 ? "added to the game's" : "NOT added", i);
}

// base (Standard's) x pct, or other (Tournament's) itself where pct is its percentage of base
internal float gr_times(float base, float other, int pct) { return base > 0 && setting_pct(other / base) == pct ? other : base * (float)pct / 100.0f; }
internal int gr_clamp(int rule, int v) {
    const struct setting_row *r = &k_settings[GR_FIRST + rule];
    if (r->kind == SETK_FLAG) return v != 0;
    return v < r->a ? r->a : v > r->b ? r->b : v;
}
// which rule a set of types' hit points follow, -1 none
internal int gr_hp_rule(int set) { return set == USET_TOWERS ? GR(rule_tower_hp) : set == USET_WALLS ? GR(rule_wall_hp) : set == USET_BUILDINGS ? GR(rule_building_hp) : -1; }
// the record from the rules: the game's own two beside it
internal void gr_fill(ee_game_variant *o, const int *rules) {
    const ee_game_variant *s = game_variant_by(GAME_VARIANT_STANDARD), *t = game_variant_by(GAME_VARIANT_TOURNAMENT);
    if (!o || !s || !t) return;
    int v[GR_N];
    for (int i = 0; i < GR_N; i++) v[i] = gr_clamp(i, rules[i]);
    game_variant_set_epoch_cost(o, gr_times(game_variant_get_epoch_cost(s), game_variant_get_epoch_cost(t), v[GR(rule_epoch_cost)]));
    game_variant_set_first_epoch(o, (float)v[GR(rule_first_epoch)] / 100.0f);
    game_variant_set_second_epoch(o, (float)v[GR(rule_second_epoch)] / 100.0f);
    float ws = game_variant_get_work_time(s), wt = game_variant_get_work_time(t);   // (a time: the speed's inverse)
    game_variant_set_work_time(o, setting_pct(ws / wt) == v[GR(rule_gathering_speed)] ? wt : ws * 100.0f / (float)v[GR(rule_gathering_speed)]);
    game_variant_set_cost_set(o, USET_WONDERS);   // (Standard's; Tournament's Wonders: 1)
    game_variant_set_cost_set_factor(o, gr_times(game_variant_get_cost_set_factor(s), 1.0f, v[GR(rule_wonder_cost)]));
    game_variant_set_earthquake(o, gr_times(game_variant_get_earthquake(s), game_variant_get_earthquake(t), v[GR(rule_earthquake_damage)]));
    game_variant_set_morale_houses(o, v[GR(rule_morale_houses)] - GAME_MORALE_TOWN);
    for (int i = 0; i < GAME_VARIANT_HP_SETS; i++) {   // (Tournament's sets: Standard has none)
        int set = game_variant_get_hp_sets(t, i), rule = gr_hp_rule(set);
        float f = game_variant_get_hp_factors(t, i);
        game_variant_set_hp_sets(o, i, rule < 0 ? -1 : set);
        game_variant_set_hp_factors(o, i, rule < 0 ? 0 : setting_pct(1 + f) == v[rule] ? f : (float)v[rule] / 100.0f - 1);
    }
}
// the rules one of the game's variants plays (the screen's "As Tournament"): the other way round
internal int game_rules_of(int variant, int *v) {
    const ee_game_variant *s = game_variant_by(GAME_VARIANT_STANDARD), *o = game_variant_by(variant);
    if (!s || !o) return 0;
    game_rules_default(v);
    v[GR(rule_epoch_cost)] = setting_pct(game_variant_get_epoch_cost(o) / game_variant_get_epoch_cost(s));
    v[GR(rule_first_epoch)] = setting_pct(game_variant_get_first_epoch(o));
    v[GR(rule_second_epoch)] = setting_pct(game_variant_get_second_epoch(o));
    v[GR(rule_gathering_speed)] = setting_pct(game_variant_get_work_time(s) / game_variant_get_work_time(o));
    int set = game_variant_get_cost_set(o);
    float f = game_variant_get_cost_set_factor(o);
    v[GR(rule_wonder_cost)] = setting_pct((set == USET_WONDERS ? f : 1) / game_variant_get_cost_set_factor(s));
    v[GR(rule_tower_cost)] = set == USET_TOWERS_PRICE ? setting_pct(f) : 100;
    v[GR(rule_earthquake_damage)] = setting_pct(game_variant_get_earthquake(o) / game_variant_get_earthquake(s));
    v[GR(rule_morale_houses)] = game_variant_get_morale_houses(o) + GAME_MORALE_TOWN;
    for (int i = 0; i < GAME_VARIANT_HP_SETS; i++) {
        int rule = gr_hp_rule(game_variant_get_hp_sets(o, i));
        if (rule >= 0) v[rule] = setting_pct(1 + game_variant_get_hp_factors(o, i));
    }
    return 1;
}

// what a tower costs: the price function's factor, where the record's goes in for its set
internal int __thiscall hook_gr_price(ee_tech *tech, int resource, int maker, float factor) {
    int pct = g_gr.v[GR(rule_tower_cost)];
    if (pct != 100 && game_rules_on()) {
        ee_tech_data *d = tech_get_data(tech);
        if (d && tech_data_get_is_object(d) && game_type_in_set(USET_TOWERS_PRICE, tech_data_get_unit_type(d))) factor *= (float)gr_clamp(GR(rule_tower_cost), pct) / 100.0f;
    }
    return tech_price_own(tech, resource, maker, factor);
}

// UNITS NOBODY HAS (rule_priests, rule_prophets; the player 2026-12-19: "next two toggles to disable/enable the
// religeus units (priest and propheat) aswell as the tech linked to them"): the unit's tech and those that are only for
// it are switched off in every player's tree, as a scenario's designer switches a player's techs off - the game's own
// test (EETechTreeNode::vf1) refuses them then to the panel, to the players and to the computer players. With the
// priests go Art of Conquest's other converters, with the prophets the Temple's larger area, which keeps nothing out
// but their calamities. The trees are there a step or more after the game's start (civ_powers.c civ_powers_step) and
// a loaded one may hold the flags already: at each step's end, asked by the unit's tech
internal const int k_gr_priests[] = {
    TECH_PRIEST, TECH_CEREMONIAL_BURIAL, TECH_MYTHOLOGY, TECH_POLYTHEISM, TECH_EXCOMMUNICATION, TECH_INQUISITION, TECH_INDULGENCES, TECH_PRINTING_PRESS,
    TECH_REFORMATION, TECH_MISSIONARIES, TECH_RELIGIOUS_TOLERANCE, TECH_RADIO_SERVICES, TECH_TELEVANGELISM, TECH_RELIGIOUS_RESURGENCE,
    TECH_VIRTUAL_SERVICES, TECH_MIND_CONTROL, TECH_FAITH_HEALING, TECH_EMISSARY, TECH_PRIEST_TOWER,
};
internal const int k_gr_prophets[] = {
    TECH_PROPHET, TECH_MYSTICISM, TECH_SANDALS, TECH_SHAMANISM, TECH_ORACLE, TECH_SAINTHOOD, TECH_PROPHECY, TECH_TAROT, TECH_ASTROLOGY, TECH_OCCULTISM,
    TECH_QUANTUM_THEOLOGY, TECH_ANCESTOR_WORSHIP, TECH_MONOTHEISM, TECH_CRUSADES, TECH_SUNDAY_SCHOOL,
};
internal void gr_techs_off(int player, const char *what, const int *ids, int n) {
    ee_player *pl = game_player(player);
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    ee_tech *unit = tt ? tech_tree_lookup(tt, ids[0]) : NULL;
    if (!unit || tech_get_disabled(unit)) return;
    int off = 0;
    for (int i = 0; i < n; i++) {
        ee_tech *t = tech_tree_lookup(tt, ids[i]);
        if (t) tech_set_disabled(t, 1), off++;
    }
    log_line("# game rules: no %s for P%d: %d techs switched off\n", what, player, off);
}
internal void game_rules_step(void) {   // eeaimod.c ai_step_end: the same step on every PC
    if (!game_rules_on() || (g_gr.v[GR(rule_priests)] && g_gr.v[GR(rule_prophets)])) return;
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        if (!g_gr.v[GR(rule_priests)]) gr_techs_off(i, "priests", k_gr_priests, (int)(sizeof k_gr_priests / sizeof *k_gr_priests));
        if (!g_gr.v[GR(rule_prophets)]) gr_techs_off(i, "prophets", k_gr_prophets, (int)(sizeof k_gr_prophets / sizeof *k_gr_prophets));
    }
}

internal void gr_log(const char *whose) {
    char line[600];
    int at = snprintf(line, sizeof line, "# game rules: Age of AI, %s -", whose);
    for (int i = 0; i < GR_N && at > 0 && at < (int)sizeof line - 48; i++)
        at += snprintf(line + at, sizeof line - (size_t)at, " %s %d%s", k_settings[GR_FIRST + i].key + 5, g_gr.v[i], k_settings[GR_FIRST + i].kind == SETK_FACTOR ? "%" : "");
    log_locked("%s\n", line);
}
// a game's start, before the game's (eeaimod.c hook_game_start; loading: before a saved game's file is read - its block
// sets the rules then)
internal void game_rules_new_game(int mode, const ee_setup *setup, int loading) {
    game_rules_variant_add();
    if (!g_gr.index) return;
    if (loading) {
        int mp = mg_multiplayer(setup);
        if (mp && !g_gr.got) game_rules_default(g_gr.v);
        else for (int i = 0; i < GR_N; i++) g_gr.v[i] = mp ? g_gr.host[i] : setting_whole(GR_FIRST + i);
        g_gr.loaded = 0;
        return;
    }
    gr_fill(game_variant_by(g_gr.index), g_gr.v);
    if (g_log && (g_gr.loaded || (mode != 2 && setup_get_variant(setup) == g_gr.index)))
        gr_log(g_gr.loaded ? "the saved game's" : !mg_multiplayer(setup) ? "this PC's" : g_gr.got ? "the host's" : "none came from the host: Standard's");
    g_gr.got = 0;   // this game's (the next one's come with its own Start)
}

// THE HOST'S RULES at its Start (mapgen.c hook_lobby_check). The payload: a format byte (1), the rules' count, each 16
// bits, little-endian
internal void game_rules_host_send(const ee_setup *lobby) {
    if (!g_gr.index || setup_get_variant(lobby) != g_gr.index) return;
    uint8_t b[2 + 2 * GR_N];
    b[0] = 1, b[1] = GR_N;
    for (int i = 0; i < GR_N; i++) {
        int v = gr_clamp(i, setting_whole(GR_FIRST + i));
        b[2 + 2 * i] = (uint8_t)v, b[3 + 2 * i] = (uint8_t)(v >> 8);
    }
    int sent = mod_msg_send(MOD_MSG_GAME_RULES, b, (int)sizeof b);
    if (g_log) log_locked("# game rules: the host's %s to every PC\n", sent ? "sent" : "NOT sent (no server, the message not registered)");
}
internal void gr_host_seen(int from, const uint8_t *data, int n) {   // on every PC, the host's too; only from the host (0xFE)
    if (from != 0xFE || n != 2 + 2 * GR_N || data[0] != 1 || data[1] != GR_N) {
        if (g_log) log_locked("# game rules: a message left out (from slot %d, %d bytes) - another build's?\n", from, n);
        return;
    }
    for (int i = 0; i < GR_N; i++) g_gr.host[i] = data[2 + 2 * i] | data[3 + 2 * i] << 8;
    g_gr.got = 1;
    if (g_log) log_locked("# game rules: the host's came\n");
}
internal void game_rules_host_forget(void) { g_gr.got = 0; }   // a lobby set up: an earlier one's are not this game's

// THE SAVED GAME'S (persist.c): a line a rule, "key value" - only a game of the mod's variant has them
internal uint8_t *game_rules_save(uint32_t *size) {
    if (!game_rules_on()) return NULL;
    char *t = malloc(GR_N * 48);
    int n = 0;
    for (int i = 0; t && i < GR_N; i++) n += snprintf(t + n, (size_t)(GR_N * 48 - n), "%s %d\n", k_settings[GR_FIRST + i].key, g_gr.v[i]);
    *size = (uint32_t)n;
    return (uint8_t *)t;
}
internal void game_rules_load(const uint8_t *p, uint32_t size) {
    game_rules_default(g_gr.v);   // (a rule newer than the save: as its game was, Standard's)
    for (uint32_t a = 0, b; a < size; a = b + 1) {
        for (b = a; b < size && p[b] != '\n'; b++) {}
        char line[80], key[48];
        int v;
        snprintf(line, sizeof line, "%.*s", (int)(b - a), (const char *)p + a);
        if (sscanf(line, "%47s %d", key, &v) != 2) continue;
        for (int i = 0; i < GR_N; i++) if (!strcmp(k_settings[GR_FIRST + i].key, key)) g_gr.v[i] = v;
    }
    g_gr.loaded = 1;
}

internal void game_rules_install(void) {
    mod_msg_on(MOD_MSG_GAME_RULES, gr_host_seen);
    g_gr.priced = patch_tech_price(hook_gr_price);
    game_rules_variant_add();
    if (g_log) fprintf(g_log, "# game rules: the towers' price %s, the variant %s\n", g_gr.priced ? "hooked" : "NOT hooked",
                       g_gr.index ? "in the game's list" : "added once the game's are loaded");
}

// rules [P [TYPE ...]]: the game's variants with what each plays (their records), the running game's marked; with a
// player: the next epochs' prices, as the data has them and as P pays them, and for each type its price and hit points
internal void cmd_rules(char *out, const char *args) {
    ee_game_variant *o;
    for (int i = 0; (o = game_variant_by(i)); i++) {
        REPLY("%s%d: epochs x%.3f first %.2f second %.2f, work time x%.3f, set %d costs x%.2f, quake x%.2f, houses +%d, deposits x%.2f, hp", i == game_variant_index() ? "*" : " ", i,
              game_variant_get_epoch_cost(o), game_variant_get_first_epoch(o), game_variant_get_second_epoch(o), game_variant_get_work_time(o), game_variant_get_cost_set(o),
              game_variant_get_cost_set_factor(o), game_variant_get_earthquake(o), game_variant_get_morale_houses(o), game_variant_get_deposit(o));
        for (int k = 0; k < GAME_VARIANT_HP_SETS; k++) if (game_variant_get_hp_sets(o, k) >= 0) REPLY(" %d:%+.2f", game_variant_get_hp_sets(o, k), game_variant_get_hp_factors(o, k));
        REPLY("\n");
    }
    int p = 0, n = 0, type, k;
    if (sscanf(args, "%d %n", &p, &n) != 1) return;
    ee_player *pl = game_player(p);
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (!tt) { REPLY("error: no player %d\n", p); return; }
    for (int e = tech_tree_get_epoch(tt) + 1, last = e + 2; e <= last && e < epoch_lists() && e <= end_epoch(); e++) {
        REPLY("epoch %d: food %d gold %d iron %d, P%d pays food %d gold %d iron %d\n", e, epoch_list_price(tt, e, 2), epoch_list_price(tt, e, 5), epoch_list_price(tt, e, 6), p,
              epoch_price(tt, e, 2), epoch_price(tt, e, 5), epoch_price(tt, e, 6));
    }
    for (const char *a = args + n; sscanf(a, "%d%n", &type, &k) == 1; a += k) {
        ee_unit_type *td = type_data(type);
        ee_tech *tech = td ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
        if (!tech) { REPLY("%d: no such type\n", type); continue; }
        REPLY("%d %s: costs", type, unit_ident(type));
        for (int r = 2; r < 7; r++) REPLY(" %d", tech_price(tech, r, type, 1.0f));
        ee_unit_stats **st = type_stats(pl, type);
        REPLY(", hp %d (data %d), a tower's price %d\n", st && *st ? unit_stats_get_hp(*st) : -1, unit_type_get_hp(td), game_type_in_set(USET_TOWERS_PRICE, type));
    }
}
