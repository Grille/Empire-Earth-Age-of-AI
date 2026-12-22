// THE GAME'S CONSTANTS in the text language: epoch.copper, resource.gold, color.red, gender.female, kind.towers, unit.citizen
// (script/host.h constant) - the language itself has none.
// epoch.<name>: an epoch's number, in every language the same (the names the game's own are in another language)
internal const char *const k_epoch_const[15] = { "prehistoric", "stone", "copper", "bronze", "dark", "middle", "renaissance",
    "imperial", "industrial", "atomic_wwi", "atomic_wwii", "atomic_modern", "digital", "nano", "space" };
// resource.<name>: a resource's number 1..5 (food, wood, stone, gold, iron - the game's order), its text its name;
// resource.all 0 (give: each of them)
internal const char *const k_resource_const[5] = { "food", "wood", "stone", "gold", "iron" };
// 0: no constant, 1: one, 2: one that stays the same - kept where it is named, in the code (expr.c xop_name: all but a
// personality's file and a unit type before the game's types are there - filters must be quick, AI code)
internal const char *persona_file_of(const char *file);   // voice/persona.c
internal int ee_constant(const char *name, struct xval *v) {
    if (!strncmp(name, "persona.", 8)) {   // persona.fuchs: a personality by its file (fuchs.eeai in the personality folder) - its name
        const char *f = persona_file_of(name + 8);
        if (!f) return 0;
        xstr(v, f);
        return 1;
    }
    if (!strncmp(name, "color.", 6)) {   // color.red: a colour's number 1..17, as X.color has it, and "red" - in every language the same
        int k = x_isalpha((unsigned char)name[6]) ? color_index_exact(name + 6) : -1;
        if (k < 0) return 0;
        xdual_kept(v, k + 1, k_color_names[k][0]);
        return 2;
    }
    if (!strncmp(name, "gender.", 7)) {   // gender.female: 1 (and "female"), gender.male: 2 - as X.gender has it
        static const char *const g[2] = { "female", "male" };
        for (int k = 0; k < 2; k++) if (x_name_eq(name + 7, g[k])) { xdual_kept(v, k + 1, g[k]); return 2; }
        return 0;
    }
    if (!strncmp(name, "resource.", 9)) {   // resource.gold: 4 (and "gold"); resource.all: 0 - each of them
        if (x_name_eq(name + 9, "all")) { xdual_kept(v, 0, "all"); return 2; }
        for (int k = 0; k < 5; k++) if (x_name_eq(name + 9, k_resource_const[k])) { xdual_kept(v, k + 1, k_resource_const[k]); return 2; }
        return 0;
    }
    if (!strncmp(name, "kind.", 5)) {   // kind.towers: one of the game's families (docs/units.md) - its number and "kind.towers"
        for (int k = 0; k < UNIT_KINDS; k++)
            if (k_kind_ident[k] && x_name_eq(name + 5, k_kind_ident[k])) {
                static char text[UNIT_KINDS][48];   // "kind.towers" as it stays (a constant's text kept where it is named: xop_name)
                if (!text[k][0]) os_sprintf(text[k], "kind.%s", k_kind_ident[k]);
                xdual_kept(v, k, text[k]);
                return 2;
            }
        return 0;
    }
    if (!strncmp(name, "unit.", 5)) {   // unit.b_guard_tower_bronze: a unit or building type - its number and identifier
        int t = unit_type_named(name + 5, (int)strlen(name + 5));
        if (t < 0 && !g_unit_types_n && g_x_check_file) {   // the game hasn't loaded its data yet: checked when it has
            unit_name_later(name + 5, g_x_check_file, g_x_check_line);
            xdual(v, -1, name + 5);
            return 1;
        }
        if (t < 0) return 0;
        xdual_kept(v, t, unit_ident(t));   // the game's text, as it stays
        return 2;
    }
    if (strncmp(name, "epoch.", 6)) return 0;
    for (int e = 0; e < 15; e++) if (x_name_eq(name + 6, k_epoch_const[e])) { xnum(v, e + 1); return 2; }
    return 0;
}
