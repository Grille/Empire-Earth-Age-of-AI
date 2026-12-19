// THE GAME: its global state and what reads it (game_map(), game_players(), game_mouse() - the objects then have their
// files), settings and tables, its memory, strings, actions, the simulation and the game's run.

// THE SIMULATION ([data_api_world_clock], game_physics(): EEPhysics), THE WORLD ([data_game_ui])

// THE GAME DATA ([data_game_game_data], game_data()): a chat line's time on screen (ms), the unit limits (default, most)
// the damage points of a unit's graphics by state (EEGraphicObject, dmg_model_damage_points' object)

// THE GAME'S DATA (spec/game/game.cs's): its globals read through these, typed - NULL / 0 before they exist
internal inline ee_map *game_map(void) { return *(ee_map **)data_game_map; }                   // +0x1816FC its size in tiles
internal inline ee_physics *game_physics(void) { return *(ee_physics **)data_api_world_clock; }       // EEPhysics: +0xD0 the game time
// the game time in ms (0 before a game) - scripts/build/dup_check.py: three files had their own
internal inline uint32_t game_time(void) { ee_physics *c = game_physics(); return c ? physics_get_time(c) : 0; }
// the simulation steps so far (0 before a game)
internal inline uint32_t game_steps(void) { ee_physics *c = game_physics(); return c ? physics_get_steps(c) : 0; }
// where the game time is for another process (the test server reads it to tell a hung game, testd.py watch): the
// address of the EEPhysics pointer and the time's offset in it
internal inline uintptr_t game_clock_ptr_at(void) { return data_api_world_clock; }
internal inline uint32_t game_clock_offset(void) { return of_physics_time; }
internal inline int phys_substeps(void) { return *(int *)data_game_phys_substeps; }                    // the push's factor on a step (at least 1)
internal inline ee_server *game_server(void) { return *(ee_server **)data_game_server; }                   // the lockstep server (EEServer, EEClient)
internal inline ee_game_data *game_data(void) { return *(ee_game_data **)data_game_game_data; }            // the game data loaded (GAMEDATA)
internal inline ee_world *game_state(void) { return game_game_state_at(); }                 // the world (EEWorld), a static object
internal inline ee_player **game_players(void) { return (ee_player **)data_game_players; }      // [index], game_player_count() of them
internal inline unsigned game_player_count(void) { return *(unsigned *)data_game_players_n; }
// the game's player i, any (the humans and nature too; the world's table the game's own lookup fn_world_player reads), NULL
// past it - game/players.c player_at: the ones the AIs know
internal inline ee_player *game_player(int i) { return i >= 0 && i < PLAYER_SLOTS && (unsigned)i < game_player_count() ? game_players()[i] : NULL; }
internal inline unsigned local_player_index(void) { return *(unsigned *)data_game_local_player; }   // the player on this PC
internal inline ee_player *local_player(void) { return game_players()[local_player_index()]; }   // ... its player object (dup_check.py: the one place)
internal inline uintptr_t local_player_index_at(void) { return data_game_local_player; }       // its address (aim.c's thunk)
internal inline ee_unit_type **type_table(void) { return (ee_unit_type **)data_game_types; }              // [type] its data (world.c type_data)
internal inline int type_table_count(void) { return (int)value_game_types_count; }   // its slots: 0x300, AoC 0x367 (world.c G_TYPES_N)
internal inline int epoch_lists(void) { return (int)value_game_epoch_lists; }   // a computer player's per-epoch lists: 14, AoC 15 (its Space Age)
// the tech data's tables: an epoch's tech lists (0x10 each), the tech effects (0x44 each, Art of Conquest's 0x58)
internal inline ee_epoch_techs *epoch_tech_list(int e) { return (ee_epoch_techs *)((uint8_t *)data_game_epoch_techs + e * 0x10); }
internal inline ee_effect *tech_effect(int id) { return (ee_effect *)((uint8_t *)data_game_effects + id * (int)value_game_effect_size); }
// the combat tables: the hit table (by game mode: the table and its two variants), [attacker class + target class x 6]
// the damage factors, the unit behaviours (stances)
internal inline uint8_t *hit_table(void) { return *(uint8_t **)data_game_hit_table; }
internal inline void *hit_table_a(void) { return *(void **)data_game_hit_table_a; }
internal inline void *hit_table_b(void) { return *(void **)data_game_hit_table_b; }
internal inline float *damage_table(void) { return (float *)data_game_damage_table; }
internal inline void **behaviour_table(void) { return *(void ***)data_game_behaviour_table; }
// the game's settings and state
internal inline int game_mode(void) { return *(int *)data_game_game_mode; }
internal inline int end_epoch(void) { return *(int *)data_game_end_epoch; }                     // the game's last epoch
// a game variant by its index (0 Scenarios, 1 Tournament, 2 Standard: ee_setup.variant), NULL past the list or before
// the data's; the running game's: game_variant_index() - the world's setup's, set after the map is made (0 while a
// random map is made: the setup the map's making is given has the game's own then, mapgen.c)
internal inline ee_game_variant *game_variant_by(int i) {
    ee_game_variant **b = ((ee_game_variant ***)data_game_game_variants)[0], **e = ((ee_game_variant ***)data_game_game_variants)[1];
    return b && i >= 0 && i < (int)(e - b) ? b[i] : NULL;
}
internal inline int game_variant_index(void) { return *(int *)data_game_game_variant; }
#define GAME_VARIANT_TOURNAMENT 1
#define GAME_VARIANT_STANDARD 2
#define GAME_VARIANT_HP_SETS 10   // ee_game_variant.hp_sets, hp_factors
// a game variant more at the list's end, a copy of variant `like`, its name the language's string name_string, listed on
// the setup screen -> its index, -1 none (no such variant, no memory). The list is the game's own vector, deleted with
// its records by its destructor: both from its memory
internal void game_delete(void *p);   // engine_display.c
internal int game_variant_add(int like, int name_string) {
    ee_game_variant ***list = (ee_game_variant ***)data_game_game_variants, **b = list[0], *from = game_variant_by(like);
    int n = b ? (int)(list[1] - b) : 0;
    ee_game_variant **more = from ? game_new(((uintptr_t)n + 1) * sizeof *b) : NULL, *o = more ? game_new(size_ee_game_variant) : NULL;
    if (!o) return -1;
    memcpy(o, from, size_ee_game_variant);
    game_variant_set_index(o, n);
    game_variant_set_name_string(o, name_string);
    game_variant_set_selectable(o, 1);
    memcpy(more, b, (size_t)n * sizeof *b);
    more[n] = o;
    list[0] = more, list[1] = list[2] = more + n + 1;   // (begin, end, capacity)
    game_delete(b);
    return n;
}
// a unit type in one of the game's sets of them (enum unit_set_id)
internal inline int game_type_in_set(int set, int type) {
    ee_type_set *s = type_set_mgr_by_id(game_unit_sets_at(), set);
    return s && type_set_holds(s, type);
}
// the Houses whose morale a Town Center (capitol 0) or a Capitol takes in a game of variant i: its area effect's own
// levels (dbareaeffect.dat, both builds: 2 and 4) and the variant's more (ee_game_variant.morale_houses: Standard 2,
// Tournament and Scenarios 0, read in a running game) - the player 2026-12-07: "its even 6 houses for a capitol,, the
// town center supports 4 ... tournement mode ... reduces houses by 2"
#define GAME_MORALE_TOWN 2
#define GAME_MORALE_CAPITOL 4
internal inline int morale_houses(int variant, int capitol) {
    ee_game_variant *v = game_variant_by(variant);
    return (capitol ? GAME_MORALE_CAPITOL : GAME_MORALE_TOWN) + (v ? game_variant_get_morale_houses(v) : 0);
}
internal inline int pop_limit_setting(void) { return *(int *)data_game_pop_limit; }             // the population limit setting
internal inline int *game_type_var(void) { return (int *)data_game_game_type; }               // 0 random map, 1 scenario, 2 saved ...
internal inline int *difficulty_var(void) { return (int *)data_game_difficulty; }             // the AIs' difficulty (the setup's)
internal inline float *game_speed_var(void) { return (float *)data_game_game_speed; }
internal inline uint8_t game_paused(void) { return *(uint8_t *)data_game_paused; }
internal inline uint8_t *teams_locked_var(void) { return (uint8_t *)data_game_teams_locked; }
internal inline uint8_t *scenario_flag_var(void) { return (uint8_t *)data_game_scenario_flag; }   // a scenario or campaign
internal inline char cheats_on(void) { return *(char *)data_game_cheats_on; }
internal inline unsigned input_msgs_done(void) { return *(unsigned *)data_game_input_msgs_done; }   // user inputs processed so far
// the game's objects: the scenario manager, the string resources, the cheat parser, the sound manager, the colour
// table (its rgb records, begin and end)
internal inline ee_scen_mgr *scenario_manager(void) { return *(ee_scen_mgr **)data_game_sm_mgr; }
internal inline void *string_resources(void) { return *(void **)data_game_resources; }
internal inline void *cheat_parser(void) { return *(void **)data_game_cheat_parser; }
internal inline ee_sound_mgr *sound_manager(void) { return *(ee_sound_mgr **)data_game_sound_manager; }
internal inline uint8_t **color_table(uint8_t ***end) { *end = *(uint8_t ***)data_game_colors_end; return *(uint8_t ***)data_game_colors_begin; }
// the display and the input (engine/): the camera (EECameraControl: +0x78 look-at, +0xE0 zoom), the scroll speed and
// its setting, the window (GEWindow), the rasterizer and the current screen's index, the UI manager, the mouse
// (RTSMouse), the resolution and fullscreen settings, the sound setting, the draw list's counts, the selection's default
// rectangle, the editor's file buttons, the player name (a UWideString)
internal inline ee_camera *game_camera(void) { return (ee_camera *)data_game_camera; }
internal inline float scroll_speed(void) { return *(float *)data_game_scroll_speed; }
internal inline float scroll_setting(void) { return *(float *)data_game_scroll_setting; }
internal inline float grab_setting(void) { return *(float *)data_game_grab_setting; }
// the camera's shape, the game's own values: its far distance and far depth (the normal view's), its field of view
internal inline float *camera_eye_far_at(void) { return (float *)data_game_camera_eye_far; }
internal inline float *camera_far_at(void) { return (float *)data_game_camera_far; }
internal inline float *camera_fov_at(void) { return (float *)data_game_camera_fov; }
// the two .rdata floats written from now on; and a fixed -30 degrees in 0x515611 turned into the camera's pitch
internal inline int camera_shape_open(void) {
    DWORD old;
    return VirtualProtect((void *)data_game_camera_eye_far, 8, PAGE_READWRITE, &old) != 0;
}
// the camera's move puts the look-at on the ground within this reach of the eye (camera.c camera_shape_install)
internal inline int camera_lift_reach_set(float tiles) {
    DWORD old;
    float *at = (float *)data_game_camera_lift_reach;
    if (!VirtualProtect(at, sizeof *at, PAGE_READWRITE, &old)) return 0;
    *at = tiles;
    return 1;
}
internal inline int patch_camera_tilt(void) {
    return patch_code32(data_game_site_camera_tilt, value_game_camera_tilt_was, (uint32_t)data_game_camera_pitch);
}
// the camera's code reads this byte instead of the free camera's and the editor starts in the normal view: the game's
// camera in the editor (engine/editor_camera.c); the number of places changed
// (the eye's floor over 0.4 reads floor_free instead)
internal inline int editor_camera_patches(void) { return (int)(sizeof data_game_free_camera_reads / sizeof *data_game_free_camera_reads) + 2; }
internal inline int patch_editor_camera(const uint8_t *not_free, const uint8_t *floor_free) {
    int n = 0;
    for (int i = 0; i < editor_camera_patches() - 2; i++)
        n += patch_code32(data_game_free_camera_reads[i], data_game_free_camera, (uint32_t)(uintptr_t)not_free);
    n += patch_code32(data_game_site_eye_floor_free_camera, data_game_free_camera, (uint32_t)(uintptr_t)floor_free);
    return n + patch_byte(data_game_site_editor_view + 1, 2, 0);
}
// the ` key's turn (EEUIERotateCamera) reads this byte instead of the free camera's: 1 done
internal inline int patch_rotate_free(const uint8_t *allowed) {
    return patch_code32(data_game_site_rotate_free_camera, data_game_free_camera, (uint32_t)(uintptr_t)allowed);
}
// the scenario editor is on (the free camera's byte)
internal inline int editor_is_on(void) { return *(const uint8_t *)data_game_free_camera != 0; }
// the wheel's zoom would zoom (EEUIEWheelZoom's conditions; else it puts the camera back)
internal inline int wheel_zoom_free(void) {
    return *game_screen_ready_at() && !(!*game_cinematic_at() && camera_get_view(game_camera()) == 3);
}
internal inline ee_window *game_window(void) { return *(ee_window **)data_game_game_window; }
internal inline ee_rasterizer *rasterizer(void) { return *(ee_rasterizer **)data_game_rasterizer; }
internal inline int screen_index(void) { return *(int *)data_game_screen; }
internal inline void *ui_manager(void) { return *(void **)data_game_ui_manager; }
// the UI's screen of that id (UIManager::GetFormByID: 0x1A the game setup screen, the multiplayer lobby)
internal inline void *ui_form(uint32_t id) {
    void *m = ui_manager();
    return m ? ((void *(__thiscall *)(void *, uint32_t))*(void **)data_game_iat_form_by_id)(m, id) : NULL;
}
// this PC hosts the game ([game.server] an EEServer - a single-player game's too) or joined it (an EEClient)
internal inline int net_hosting(void) { ee_server *s = game_server(); return s && *(uintptr_t *)s == data_messages_vt_server; }
internal inline int net_joined(void) { ee_server *s = game_server(); return s && *(uintptr_t *)s == data_messages_vt_client; }
internal inline ee_mouse *game_mouse(void) { return *(ee_mouse **)data_game_mouse; }
internal inline int game_res_w(void) { return *(int *)data_game_game_res_w; }
internal inline int game_res_h(void) { return *(int *)data_game_game_res_h; }
internal inline uint8_t *fullscreen_var(void) { return (uint8_t *)data_game_fullscreen; }
internal inline float sound_percent(void) { return *(float *)data_game_sound_percent; }
internal inline uint32_t draw_count(void) { return *(uint32_t *)data_game_draw_n; }
internal inline uint32_t draw_small_count(void) { return *(uint32_t *)data_game_draw_small_n; }
internal inline const float *select_rect(void) { return (const float *)data_game_select_rect; }
internal inline int32_t *editor_file_buttons(void) { return (int32_t *)data_game_editor_file_buttons; }
internal inline void *player_name_wstring(void) { return (void *)data_game_player_name; }

// the game's operator new: memory the game may free
// a value of the game's table of settings (0x16: the gatherers a site takes)
internal inline unsigned table_value(int key) { return fn_world_table_value((void *)data_game_table_values, key); }
// the unit of an id (a message's: the player in bits 24..31) - its handle's +0x30, as EEMLoadTransport finds its
// transport; NULL unknown - or its player gone: the game's lookup goes through the player object (0x53B889: players
// +0x74 [id >> 24], then its unit table), which the end of a game had already freed while the count still stood (a
// formation's linger asked at the safe point and the game crashed reading a NULL player's table)
internal inline ee_unit *unit_by_id(unsigned id) {
    if (id >> 24 >= game_player_count() || !game_players()[id >> 24]) return NULL;
    ee_unit *h = fn_world_unit_by_id((void *)data_game_game_state, id);
    return h ? FIELD(h, of_unit_physics, ee_unit *) : NULL;
}
// the object of an id as the game's messages find it (EEMGatherResource's target): a unit's moving part (unit_by_id),
// else the object itself - a tree, a mine, which have none (+0x30 NULL) and only the object's own fields: owner, tile,
// type, hit points, amount (up to +0x44; unit_spot for its place)
internal inline ee_unit *object_by_id(unsigned id) {
    if (id >> 24 >= game_player_count() || !game_players()[id >> 24]) return NULL;
    ee_unit *h = fn_world_unit_by_id((void *)data_game_game_state, id);
    return !h ? NULL : FIELD(h, of_unit_physics, ee_unit *) ? FIELD(h, of_unit_physics, ee_unit *) : h;
}
// the stance of player index from towards to (the game's own change, with its message)
internal inline void game_set_stance(int from, int to, int stance) { fn_world_set_stance((void *)data_game_game_state, from, to, stance); }
// the time of day, the hour 0..24 (the daylight-hour effect's way: the game's 0 is 6 o'clock)
internal inline void game_set_hour(float hour) { fn_world_set_time_of_day((void *)data_game_game_state, fmodf(hour + 18, 24) / 24); }
internal inline float game_hour(void) { return fmodf(world_get_daytime((const ee_world *)data_game_game_state) * 24 + 6, 24); }
// player index out of the game (the resign's first step)
internal inline void game_player_out(int flag, int index) { fn_world_player_out((void *)data_game_game_state, flag, index); }
// the local player resigns (the menu's message sent), the exit dialog's confirmation (the originals of diplo.c's hooks)
// the game's rand() (msvcrt's, through its import): the generator every PC of a game shares
internal inline int game_rand(void) { return (*(int (__cdecl **)(void))data_game_iat_rand)(); }
// the seed the game's start message brought every PC (EEMStartLoading: the simulation's generator seeded with it, the
// front end's +0x54 set to it), the same on every PC of a game from its start on - a generator of the mod's seeded
// with it draws alike on every PC (OpenEE64's game_rand is one: openee64/api/world.cpp)
internal inline uint32_t game_start_seed(void) { ee_ui *ui = game_get_ui(); return ui ? ui_get_seed(ui) : 0; }

// THE GAME'S STRINGS: its runtime's UWideString and UString (16 bytes, the text at +4; the code gives them 32 bytes,
// aligned 8) through the game's imports - made, set, freed as the game does
internal inline void wstring_init(void *s) { ((void (__thiscall *)(void *))*(void **)data_game_iat_wstring_ctor)(s); }
internal inline void wstring_init_text(void *s, const char *text) { ((void (__thiscall *)(void *, const char *))*(void **)data_game_iat_wstring_ctor_c)(s, text); }
// a UWideString's or UString's text (8-bit characters, at +4), NULL: none
internal inline const char *wstring_text(const void *s) { return FIELD(s, 4, const char *); }
internal inline void *wstring_copy(void *s, const void *from) { return ((void *(__thiscall *)(void *, const void *))*(void **)data_game_iat_wstring_copy)(s, from); }
internal inline void *wstring_set(void *s, const char *text) { return ((void *(__thiscall *)(void *, const char *))*(void **)data_game_iat_wstring_assign)(s, text); }
internal inline void wstring_reserve(void *s, unsigned long n) { ((void (__thiscall *)(void *, unsigned long))*(void **)data_game_iat_wstring_reserve)(s, n); }
#ifdef EE_MOD_NATIVE
// OPENEE64: a function (openee64/api/game.cpp), the macro's call through the import having nothing to call
int wstring_format(void *s, const char *fmt, ...);
#else
#define wstring_format(s, ...) ((int (__cdecl *)(void *, const char *, ...))*(void **)data_game_iat_wstring_format)((s), __VA_ARGS__)
#endif
internal inline void wstring_free(void *s) { ((void (__thiscall *)(void *))*(void **)data_game_iat_wstring_dtor)(s); }
// the game's error box with text, over the UI manager as the game's own calls give it
internal void error_box_text(const char *text) {
    // a struct wstring's 16 bytes are too few: its constructor wrote over the caller's saved registers
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    error_box(ui_manager(), w, 1, 0, NULL, 1);
    wstring_free(w);
}
internal inline void ustring_init(void *s) { ((void (__thiscall *)(void *))*(void **)data_game_iat_ustring_ctor)(s); }
internal inline void *ustring_set(void *s, const char *text) { return ((void *(__thiscall *)(void *, const char *))*(void **)data_game_iat_ustring_assign)(s, text); }
internal inline void ustring_free(void *s) { ((void (__thiscall *)(void *))*(void **)data_game_iat_ustring_dtor)(s); }
// the language file's string id into s (a UWideString), res: the game's string resources
typedef int (__thiscall *resource_string_fn)(void *res, int id, void *s);
internal inline int patch_resource_string(resource_string_fn h, resource_string_fn *orig) {
    return iat_hook(data_game_iat_resource_string, "Low-Level Engine.dll", "?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z", (void *)h, (void **)orig);
}
internal inline int resource_string(void *res, int id, void *s) { return ((int (__thiscall *)(void *, int, void *))*(void **)data_game_iat_resource_string)(res, id, s); }

// ACTIONS AND MESSAGES (test/, voice/, diplo.c): what the UI queues or sends - its memory (game_new of its size), then
// made with its _init
internal inline void *pause_action_alloc(void) { return game_new(value_game_size_pause_action); }
internal inline void *save_action_alloc(void) { return game_new(value_game_size_save_action); }
// the multiplayer menu's host or join action (mode 0 host the game named game, 2 join the address in game) for the
// player of that name - the names copied; NULL: out of memory
internal inline ee_join_action *join_action_new(int mode, const char *player, const char *game) {
    ee_join_action *act = game_new(value_game_size_join_action);
    if (!act) return NULL;
    // as the game's code gives them (voice/chat.c)
    __attribute__((aligned(8))) uint8_t p[GAME_STRING_ROOM], g[GAME_STRING_ROOM];
    wstring_init_text(p, player);
    wstring_init_text(g, game);
    join_action_init(act, mode, (struct wstring *)p, (struct wstring *)g);
    wstring_free(p);
    wstring_free(g);
    return act;
}
internal inline void *new_unit_msg_alloc(void) { return game_new(value_game_size_new_unit_msg); }
// an action's reference given back (after ui_queue_action(game_get_ui(), act) - the UI's queue keeps its own)
internal inline void action_release(void *act) { (*(void (__thiscall **)(void *))data_game_iat_release)(act); }
// the pause button's action (EEAUserPauseGame: vtable, refcount 1, a byte - it toggles the pause)
internal inline uint8_t *pause_action_init(uint8_t *mem) {
    *(uint32_t *)mem = data_game_vt_pause_action;
    *(uint32_t *)(mem + 4) = 1;
    mem[8] = 0;
    return mem;
}
// the pause action's vtable (its 3 slots: destructor, Execute, one more; [-1] its RTTI locator) - an action of the
// mod's own is one with another Execute (test/netgame.c)
internal inline void **pause_action_vtable(void) { return (void **)(uintptr_t)data_game_vt_pause_action; }
// the save action: path a UString, the folder by value (the constructor destroys its copy)
// a new unit of type for player at xy (EEMHackANewUnit, a network message)

// THE SIMULATION (test/control.c, trace.c): the originals of the simulation thread's patched calls
internal inline long ts_receive(void *thread, void *a, void *b, void *c) {
    return (*(long (__thiscall **)(void *, void *, void *, void *))data_game_iat_ts_receive)(thread, a, b, c);
}
internal inline long ts_wait(void *ev, unsigned long ms) { return (*(long (__thiscall **)(void *, unsigned long))data_game_iat_ts_wait)(ev, ms); }
// one simulation step (EEPhysics vf8), the game start message executed

// THE ENGINE (engine/: the fixes' originals and what they ask)
// the game's cos (UMCos, its own math DLL through its import: the same bits on every PC - the C runtime's may differ)
internal inline float game_cos(float a) { return (*(float (__cdecl **)(float))data_game_iat_cos)(a); }
// the input devices (Low-Level Engine's ISMouse, ISKeyboard through the exe's imports), NULL before they exist
internal inline ee_input_mouse *input_mouse(void) { ee_input_mouse **p = *(ee_input_mouse ***)data_game_imp_is_mouse; return p ? *p : NULL; }
// the wheel's notches of this update: the mouse's Z axis, as the wheel's event reads it (0: none)
internal inline int mouse_wheel_notches(void) {
    void **m = (void **)input_mouse(), **axis = NULL;
    if (!m) return 0;
    ((void (__thiscall *)(void *, int, void ***))(*(void ***)m)[0])(m, 2, &axis);
    return axis ? ((int (__thiscall *)(void *))(*(void ***)axis)[2])(axis) : 0;
}
internal inline uint8_t *input_keyboard(void) { uint8_t **p = *(uint8_t ***)data_game_imp_is_keyboard; return p ? *p : NULL; }
// a resolution switch (the original of display.c's editor hooks), the editor's main form built
internal inline void settings_save(void) { fn_settings_save_game((void *)data_game_settings); }

// THE GAME'S RUN (the originals of the wiring's hooks: eeaimod.c, persist.c, test/autotest.c)
// a game started from setup (EEGameState::Start, on the game state object)
// the command line read (1: on to the main menu), a -loadgame save loaded
// the game saved as file in folder (0: saved; the folder is passed by value and destroyed)
// the highest epoch of the human players, 0 without
// a model's damage points (the original of defence.c's guard)
// a wall of type from a to b (int[2] each) by the wall manager
internal inline void build_wall(void *wall_mgr, int *a, int *b, int type) { fn_wall_mgr_build_wall(wall_mgr, a, b, type, 0); }
// the shore an idle transport unloads at (the original of landing.c's hook)
// a vector the game made (its memory freed with the game's delete)

// HOOKS
// one simulation step (EEPhysics' vtable slot 8): the hook, and whether it is in place
typedef void (__thiscall *phys_step_hook)(ee_physics *phys);
internal inline int patch_phys_step(phys_step_hook h) { return patch_code32(data_game_vtbl_phys_step, (uintptr_t)fn_physics_step, (uint32_t)(uintptr_t)h); }
internal inline int phys_step_hooked_by(phys_step_hook h) { return *(uint32_t *)data_game_vtbl_phys_step == (uint32_t)(uintptr_t)h; }
// a model's damage points (the guard: defence.c - a thunk)
internal inline int patch_damage_points(thunk_fn thunk) { return patch_call(data_game_call_damage_points, (uintptr_t)fn_dmg_model_damage_points, (void *)thunk); }
// the whole of a file read into an engine memory file (data_iat_memfile_load: the exe's import of FSMemoryFile::Load -
// a game's load, the header's check before it, a single lump's read) - the original into *orig
typedef int (__thiscall *memfile_load_fn)(ee_fs_file *mem, ee_fs_file *from);
internal inline int patch_memfile_load(memfile_load_fn h, memfile_load_fn *orig) {
    return iat_hook(data_iat_memfile_load, "Low-Level Engine.dll", "?Load@FSMemoryFile@@QAEJAAVFSFile@@@Z", (void *)h, (void **)orig);
}
