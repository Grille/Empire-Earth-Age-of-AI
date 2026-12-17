// THE AGE OF AI MAP'S OPTIONS ASKED FOR: the two places that open their screen (screens/map_options.c, through mapgen.c
// g_mapgen_options_open: engine/ knows no screen) and what each does with the answer, which comes later - the game's
// interface goes on while the screen is open.

// THE SCENARIO EDITOR'S CREATE MAP (editor_undo.c's hook of EESEACreateRandomMap.run, before the map is made): with the
// mod's type chosen the options first - the map's size the action's, its players the scenario's (its Players screen's
// count: before run the game's 17 slots all look alike), the seed the editor's. No map then (0); OK makes the action
// anew and queues it, the editor's seed the one of the screen (New seed's, or typed in) - that one runs (1): the
// preview shown is the map made (mapgen_preview: how alike)
internal struct { int size, type, go; } g_ask_editor;   // the action asked about; go: the next one is OK's, not asked again
internal void ask_editor_done(int ok, uint32_t seed, int keep) {
    (void)keep;
    if (!ok) return;
    ee_ui *ui = game_get_ui();
    if (ui) ui_set_seed(ui, seed);
    g_ask_editor.go = 1;
    if (!se_random_map_new((uint32_t)g_ask_editor.size, (uint32_t)g_ask_editor.type)) g_ask_editor.go = 0;   // (no memory; made, it has queued itself)
}
internal int mapgen_editor_ask(ee_se_random_map *a) {
    int i = se_random_map_get_map_type(a), np = editor_get_world_player_count() - 1;   // the world is one of them: not a start
    int go = g_ask_editor.go;
    g_ask_editor.go = 0;
    if (i < 0 || (unsigned)i >= map_types_count() || !mapgen_is_ours(map_type_name_text(map_types_at((unsigned)i)))) return 1;
    if (!go) {
        ee_ui *ui = game_get_ui();
        g_ask_editor.size = se_random_map_get_map_scale(a), g_ask_editor.type = i;
        if (g_mapgen_options_open && g_mapgen_options_open(map_scale_tiles(g_ask_editor.size), np > 0 ? np : 1, ui ? ui_get_seed(ui) : 0, 0, ask_editor_done)) return 0;
    }   // (not opened - no memory: the map made from the options as they are)
    g_mg_editor = 1;   // (the map made next is the editor's: mapgen_make THE BOARDING)
    return 1;
}

// THE GAME SETUP SCREEN'S OPTIONS BUTTON (mapgen_button.c): its map, seed an example - "play this map" keeps it for the
// next single-player game's map (g_mg_keep). Only with the setup's map revealed (the player 2026-11-27): else a game on
// a map seen in the preview would know what its fog hides - greyed then
internal void ask_setup_done(int ok, uint32_t seed, int keep) {
    if (!ok) return;
    g_mg_keep.on = keep;
    if (keep) g_mg_keep.seed = seed;
}
internal void mapgen_setup_ask(int n, int np, uint32_t seed, int revealed) {
    if (g_mapgen_options_open) g_mapgen_options_open(n, np, seed, revealed ? 1 : 2, ask_setup_done);
}

// edmap [size [type]]: the editor's Create Map as its button makes it - the map size's index in its list (default 1,
// small) and a map type by its name (default the mod's) - for a test's way to the options without the panel's clicks.
// Queued by its constructor: run with the editor's next actions, the seed the one the editor's last map had
internal void cmd_edmap(char *out, const char *args) {
    int size = 1;
    char name[64] = MG_NAME;
    sscanf(args, "%d %63[^\n]", &size, name);
    unsigned i = 0, n = map_types_count();
    while (i < n && os_strcmpi(map_type_name_text(map_types_at(i)), name)) i++;
    if (i == n) { REPLY("error: no map type \"%s\" (%u types)\n", name, n); return; }
    if (!se_random_map_new((uint32_t)size, i)) { REPLY("error: no memory\n"); return; }
    REPLY("ok: Create Map queued - size %d, type %u \"%s\"\n", size, i, name);
}
