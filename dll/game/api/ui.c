// THE UI: the game's mouse (ee_mouse), the camera and scroll, forms and screens, chat lines and colours, cheats:
// fields, functions, hooks.

// FIELDS
// THE CAMERA ([data_game_camera], game_camera()) AND THE SCROLL ACTION (EEAScroll)
internal inline float *camera_look_at(const ee_camera *cam) { return (float *)FIELD_AT(cam, of_camera_x); }   // +0x78 x, y, z
// +0x44 .. +0x47 the keys held: left, right, down, up
internal inline uint8_t scroll_get_key(const ee_scroll *s, int k) { return FIELD(s, of_scroll_keys + k, uint8_t); }
internal inline void scroll_set_key(ee_scroll *s, int k, uint8_t v) { FIELD(s, of_scroll_keys + k, uint8_t) = v; }
// the UI: the in-game form's top bar mode (0 age, 1 clock, 2 FPS), a single-player screen's controls, the native chat's player

// THE GAME'S MOUSE (game_mouse(): the cursor in the game's coordinates)
// +0xA4 frozen: the update then only reads the wheel

// FUNCTIONS
// THE INTERFACE'S LOCK (UIManager.lock, a TSCriticalSection: its CRITICAL_SECTION at +0, the engine's Enter / Leave keep
// a count and the owner beside it) taken without waiting: 1 held (left with ui_lock_leave), 0 another thread holds it,
// -1 no interface yet
typedef void (__thiscall *ts_cs_fn)(void *cs);
internal inline ts_cs_fn ts_cs_import(const char *name) {
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
    return lle ? (ts_cs_fn)(void *)GetProcAddress(lle, name) : NULL;
}
internal inline int ui_lock_try(void) {
    static ts_cs_fn enter;
    ee_uim *m = (ee_uim *)ui_manager();
    void *cs = m ? uim_get_lock(m) : NULL;
    if (!enter) enter = ts_cs_import("?Enter@TSCriticalSection@@QAEXXZ");
    if (!cs || !enter) return -1;
    if (!TryEnterCriticalSection((CRITICAL_SECTION *)cs)) return 0;
    enter(cs);   // its own count, at once (held already)
    LeaveCriticalSection((CRITICAL_SECTION *)cs);
    return 1;
}
internal inline void ui_lock_leave(void) {
    static ts_cs_fn leave;
    if (!leave) leave = ts_cs_import("?Leave@TSCriticalSection@@QAEXXZ");
    ee_uim *m = (ee_uim *)ui_manager();
    if (m && leave) leave(uim_get_lock(m));
}
// THE UI AND THE PLAYERS' LINES (voice/)
// a chat or system line on ui: the sender's colour (rgb floats), name and the line (UWideStrings), shown ms
internal inline void ui_show_line(void *ui, const void *rgb, void *name, void *line, int ms) { fn_ui_line(ui, (void *)rgb, name, line, ms, 0); }
// who reads along with every player: engine/godmode.c's god_on (set at its installing), asked by what the AIs say
internal int (*g_reads_along)(void);
internal inline int reads_along(void) { return g_reads_along && g_reads_along(); }
// a typed line read as a cheat by the parser: its code and argument (0: no cheat)
// the colour table's rgb of a colour index (the original of persona.c's hook)
// one of the game's own AI lines (base: its string block, ms shown; the original of persona.c's hook)
internal inline void *camera_action_alloc(void) { return game_new(value_ui_size_camera_action); }
// the camera's move to a tile (EEACenterCamera): made, then set (it queues itself)
// the scroll action executed (the original of camera.c's hook), the camera moved by dx, dy; a scroll action object
// made by hand (camera.c's test: vtable, then its fields)
internal inline void camera_pan(float dx, float dy) { fn_camera_move((void *)data_game_camera, dx, dy); }
// the camera's step makes a fixed view, not its transformation by blend (game.camera_fixed)
internal inline int camera_fixed_view(void) { return *game_camera_fixed_at() != 0; }
internal inline void scroll_action_init(ee_scroll *obj) { *(uint32_t *)obj = data_ui_vt_scroll; }
// the arrow keys' scrolling (display.c gives it to the editor, which has none): an EEUIEKeyboardScroll event (vtable,
// refcount 1, 0, the direction: 0 up, 1 down, 2 left, 3 right - its Execute moves the camera) made in the game's
// memory, and a form's hotkey for a DIK key code given as the game's own form does (0x64D0AB): any modifiers
// (0x7FFF), the event the second of the four, the last flag set
internal inline void *key_scroll_new(int dir) {
    uint32_t *ev = game_new(value_ui_size_key_scroll);
    if (!ev) return NULL;
    ev[0] = vt_eeuie_keyboard_scroll;
    ev[1] = 1;
    ev[2] = 0;
    ev[3] = (uint32_t)dir;
    return ev;
}
// UIForm::AddHotKey takes the caller's reference to its events over (it releases each once it has stored its own,
// 0x1007009A): the caller releases none of them after - the diplomacy screen's Escape did and crashed the game on
// the key (2026-12-12: the event freed at once, the key ran freed memory)
internal inline void ui_form_add_hotkey(void *form, unsigned long key, void *ev) {
    typedef void (__thiscall *AddHotKeyFn)(void *, unsigned long, unsigned long, unsigned long, unsigned long, void *, void *, void *, void *, unsigned long, char);
    (*(AddHotKeyFn *)data_ui_iat_uiform_add_hotkey)(form, key, 0x7FFF, 0x7FFF, 0x7FFF, NULL, ev, NULL, NULL, 0, 1);
}
// a key's press, as the game's form registers its F keys (0x64C8B0: the event the first of the four, no repeat)
internal inline void ui_form_add_press_hotkey(void *form, unsigned long key, void *ev) {
    typedef void (__thiscall *AddHotKeyFn)(void *, unsigned long, unsigned long, unsigned long, unsigned long, void *, void *, void *, void *, unsigned long, char);
    (*(AddHotKeyFn *)data_ui_iat_uiform_add_hotkey)(form, key, 0x7FFF, 0x7FFF, 0x7FFF, ev, NULL, NULL, NULL, 0, 0);
}
// the perspective key's event (EEUIEMGTogglePerspective: the view 0 -> 1 -> 2 -> 0, its name on the screen), made as 0x64C8B0 makes it
internal inline void *toggle_perspective_new(void) {
    uint32_t *ev = game_new(12);
    if (!ev) return NULL;
    ev[0] = vt_eeuiemg_toggle_perspective;
    ev[1] = 1;
    ev[2] = 0;
    return ev;
}
// the mouse's position kept in its range, its update (the original of display.c's hook)
// the UI manager's current form, an edit box's text, the settings saved to the registry (as the options screens do)
internal inline ee_ui_form *ui_current_form(void *uim) { return ((ee_ui_form *(__thiscall *)(void *))*(void **)data_ui_iat_uim_form)(uim); }
// the game screen's bottom panel built again at its next update - the buttons of the unit it shows (godmode's switch)
internal inline void ui_panel_again(void) {
    void *uim = ui_manager();
    ee_ui_form *f = uim ? ui_current_form(uim) : NULL;
    ee_main_group *g = f && *(const uintptr_t *)f == vt_eeuif_main_game ? main_form_get_main_group((ee_main_form *)f) : NULL;
    if (g) main_group_again(g);
}
// a form with the 3D view to scroll: the game's screen (EEUIFMainGame) or the scenario editor's
internal inline int ui_form_has_view(const ee_ui_form *f) {
    return f && (*(const uintptr_t *)f == vt_eeuif_main_game || *(const uintptr_t *)f == vt_eeuif_scenario_editor);
}
// the game's screen itself (EEUIFMainGame)
internal inline int ui_form_is_game(const ee_ui_form *f) { return f && *(const uintptr_t *)f == vt_eeuif_main_game; }
internal inline const char *edit_text(void *edit) { return ((const char *(__thiscall *)(void *, unsigned long))*(void **)data_ui_iat_edit_get_text)(edit, 0); }
// a text label's text (UITextLabel::SetText(const UWideString &, bool) - the game passes 1: the diplomacy screen)
internal inline void label_set_text(void *label, void *wstr) {
    ((void (__thiscall *)(void *, void *, char))*(void **)data_ui_imports_iat_text_label_set_text)(label, wstr, 1);
}
// THE GAME'S DIPLOMACY SCREEN (form 27, ui.ds_row_first ...): its rows, one per other player by index (the local one
// left out), and a row's civilization label (NULL: none)
internal inline unsigned diplomacy_rows(void) { return (value_ui_ds_rows_end - value_ui_ds_row_first) / value_ui_ds_row; }
internal inline void *diplomacy_row_civ(ee_ui_form *f, unsigned row) {
    uint8_t **ctl = f ? ui_form_get_controls(f) : NULL;
    return ctl && row < diplomacy_rows() ? ctl[value_ui_ds_row_first + row * value_ui_ds_row + value_ui_ds_row_civ] : NULL;
}
// THE SCENARIO EDITOR'S CONTROLS (engine/editor_search.c): an edit box made as the trigger screen makes its own
// (0x57ED81: UIEditBox's constructor with the editor's font, then the exe's UIEditBox vtable) - rect a GERectangle
// {bottom, left, right, top} in the form's coordinates, index the form's running control index (the box takes one);
// NULL: no memory. A control into the form, shown with group's controls; into the editor's units panel (its group)
internal inline ee_ui_control *edit_box_make(unsigned id, unsigned long chars, char multi_line, const float rect[4], ee_ui_form *form, int *index) {
    ee_ui_control *box = game_new(size_ui_edit_box);
    if (!box) return NULL;
    typedef void *(__thiscall *ctor_fn)(void *, unsigned long, void *, unsigned long, char, const float *, ee_ui_form *,
                                        unsigned long, unsigned long, char, char);
    (*(ctor_fn *)data_ui_iat_edit_ctor)(box, id, ui_get_font_edit(), chars, 0, rect, form, (unsigned long)*index, 2, multi_line, 0);
    *(uint32_t *)box = vt_ui_edit_box;
    (*index)++;
    return box;
}
internal inline ee_ui_control *edit_box_new(unsigned id, const float rect[4], ee_ui_form *form, int *index) { return edit_box_make(id, 5, 1, rect, form, index); }
// one line, of at most chars characters: Enter starts no new one
internal inline ee_ui_control *edit_box_line_new(unsigned id, unsigned long chars, const float rect[4], ee_ui_form *form, int *index) { return edit_box_make(id, chars, 0, rect, form, index); }
// a check box as the editor makes its own (text a UWideString), not added to its form yet
internal inline ee_ui_control *check_box_new(unsigned id, const void *text, const float rect[4], ee_ui_form *form, int *index) {
    ee_ui_control *box = game_new(size_ui_check_box);
    if (!box) return NULL;
    typedef void *(__thiscall *ctor_fn)(void *, unsigned long, const void *, void *, const float *, ee_ui_form *, unsigned long, unsigned long, char);
    (*(ctor_fn *)data_ui_iat_check_box_ctor)(box, id, text, ui_get_font_label(), rect, form, (unsigned long)*index, 0, 0);
    *(uint32_t *)box = vt_ui_check_box;
    (*index)++;
    return box;
}
// a text label as the terrain panel makes its titles (text a UWideString), not added to its form yet; yellow
internal inline ee_ui_control *text_label_new(unsigned id, const void *text, void *font, const float rect[4], ee_ui_form *form, int *index) {
    ee_ui_control *label = game_new(size_ui_text_label);
    if (!label) return NULL;
    typedef void *(__thiscall *ctor_fn)(void *, const void *, void *, unsigned long, const float *, ee_ui_form *, unsigned long, unsigned long, unsigned long);
    (*(ctor_fn *)data_ui_iat_text_label_ctor)(label, text, font, id, rect, form, 0, (unsigned long)*index, 0);
    *(uint32_t *)label = vt_ui_text_label;
    (*index)++;
    ee_ui_label_text *t = ui_label_get_text((ee_ui_label *)label);
    ui_label_text_set_r(t, 0.99607843f);
    ui_label_text_set_g(t, 0.96862745f);
    ui_label_text_set_b(t, 0.1254902f);
    ui_label_text_set_transparent(t, 1);
    return label;
}
// an edit box's place and size: its rectangle, then its width again (UIEditBox::ChangeWidth) - the text's own
// rectangle inside it (+0xC8, its border in) follows the constructor, SetLocation and ChangeWidth, not SetRectangle:
// a box made somewhere else and moved drew its text where it was made
internal inline void edit_box_set_rectangle(ee_ui_control *box, const float rect[4]) {
    ui_control_set_rectangle(box, (void *)rect);
    ((void (__thiscall *)(ee_ui_control *, unsigned long))*(void **)data_ui_imports_iat_edit_box_change_width)(box, (unsigned long)(rect[2] - rect[1] + 1.0f));
}
// a one-line edit box's text in the middle of its height, as a button's, and as far in from its left (the box draws
// its first line at its text rectangle's top left, the border in): after edit_box_set_rectangle - its font's height
// read from its text
internal inline void edit_box_center_text(ee_ui_control *box) {
    ui_edit_box *e = (ui_edit_box *)box;
    ee_text *t = ui_edit_box_get_text(e);
    ee_font *f = t ? text_get_font(t) : NULL;
    if (!f || font_get_height(f) <= 0) return;
    float top = ui_control_get_top(box), h = ui_control_get_bottom(box) - top, in = (h - (float)font_get_height(f)) / 2;
    float border = (float)ui_control_get_border(box);
    in = in > border ? (float)(int)in : border;
    ui_edit_box_set_text_top(e, top + in);
    ui_edit_box_set_text_left(e, ui_control_get_left(box) + in);
}
// Enter down now (UIControl::EnterKeyPressed: the keyboard device's, as the edit boxes ask it)
internal inline int ui_enter_key_pressed(void) { return ((char (__cdecl *)(void))*(void **)data_ui_imports_iat_control_enter_key_pressed)() != 0; }
// a drop-down list as the map panel makes its own, without lines (combo_box_append): not added to its form yet. The
// constructor takes the vector of lines by value and frees it: an empty one is all zeroes
internal inline ee_ui_control *combo_box_new(unsigned id, void *font, const float rect[4], ee_ui_form *form, int *index) {
    ui_combo_box *box = game_new(size_ui_combo_box);
    if (!box) return NULL;
    typedef struct { uint32_t allocator; void *first, *last, *end; } lines_t;
    typedef void *(__thiscall *ctor_fn)(void *, unsigned long, unsigned long, lines_t, void *, const float *, unsigned long, ee_ui_form *, unsigned long, unsigned long, unsigned long);
    lines_t none = { 0, NULL, NULL, NULL };
    (*(ctor_fn *)data_ui_iat_combo_box_ctor)(box, id, 1, none, font, rect, 300, form, (unsigned long)*index, 255, 0);
    *(uint32_t *)box = vt_ui_combo_box;
    (*index)++;
    ui_combo_box_set_fixed_lines(box, 1);
    return (ee_ui_control *)box;
}
// the look of the map panel's lists: yellow text, blue for the line selected
internal inline void combo_box_style(ui_combo_box *box) {
    ee_ui_label_text *t = ((ee_ui_label_text *(__thiscall *)(ui_combo_box *))*(void **)data_ui_imports_iat_combo_box_get_ge_text)(box);
    ui_label_text_set_r(t, 0.99607843f);
    ui_label_text_set_g(t, 0.96862745f);
    ui_label_text_set_b(t, 0.1254902f);
    ui_label_text_set_transparent(t, 1);
    const float blue[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
    ((void (__thiscall *)(ui_combo_box *, const float *))*(void **)data_ui_imports_iat_combo_box_set_list_box_selected_bg_color)(box, blue);
}
internal inline void combo_box_append(ui_combo_box *box, void *wstr) {
    ((void (__thiscall *)(ui_combo_box *, void *))*(void **)data_ui_imports_iat_combo_box_append_line)(box, wstr);
}
// its lines all taken out
internal inline void combo_box_clear(ui_combo_box *box) {
    ((void (__thiscall *)(ui_combo_box *))*(void **)data_ui_imports_iat_combo_box_delete_all_entries)(box);
}
// its width (its text box's and its list's; the height stays the font's at its making), its place by ui_control_set_location
internal inline void combo_box_change_width(ui_combo_box *box, unsigned long w) {
    ((void (__thiscall *)(ui_combo_box *, unsigned long))*(void **)data_ui_imports_iat_combo_box_change_width)(box, w);
}
internal inline void combo_box_select(ui_combo_box *box, unsigned line) {
    ((void (__thiscall *)(ui_combo_box *, unsigned long))*(void **)data_ui_imports_iat_combo_box_set_current_selection)(box, line);
}
internal inline void edit_box_set_text(ee_ui_control *box, const void *wstr) {
    ((void (__thiscall *)(ee_ui_control *, const void *))*(void **)data_ui_imports_iat_edit_box_set_text)(box, wstr);
}
internal inline void ui_check_box_check(ui_check_box *box, int on) {
    ((void (__thiscall *)(ui_check_box *, char))*(void **)data_ui_imports_iat_check_box_set_checked)(box, (char)on);
}
// the yellow of the editor's own labels
internal inline void ui_check_box_label_yellow(ui_check_box *box) {
    ee_ui_label_text *t = ui_label_get_text(ui_check_box_get_label(box));
    ui_label_text_set_r(t, 0.99607843f);
    ui_label_text_set_g(t, 0.96862745f);
    ui_label_text_set_b(t, 0.1254902f);
    ui_label_text_set_transparent(t, 1);
}
// a control's event for a trigger (UIControl::GetTriggerEvent: its map by code - ui.trigger_select, trigger_button_up
// ...), NULL none
internal inline void *ui_control_trigger_event(ee_ui_control *c, unsigned long code) {
    return ((void *(__thiscall *)(ee_ui_control *, unsigned long))*(void **)data_ui_imports_iat_control_get_trigger_event)(c, code);
}
internal inline void ui_control_set_trigger_event(ee_ui_control *c, unsigned long code, void *ev) {
    ((void (__thiscall *)(ee_ui_control *, unsigned long, void *))*(void **)data_ui_imports_iat_control_set_trigger_event)(c, code, ev);
}
// what a list's selection runs, what a button's click runs (NULL none)
internal inline void *ui_control_select_event(ee_ui_control *c) { return ui_control_trigger_event(c, value_ui_trigger_select); }
internal inline void *ui_control_click_event(ee_ui_control *c) { return ui_control_trigger_event(c, value_ui_trigger_button_up); }
internal inline void *ui_control_right_click_event(ee_ui_control *c) { return ui_control_trigger_event(c, value_ui_trigger_right_button_up); }   // (a dual button's)
// a list's selection or a button's click as the player's (UIControl::FireTriggerEvent: its event queued, the UI runs it)
internal inline void ui_control_fire(ee_ui_control *c, unsigned long code) {
    ((void (__thiscall *)(ee_ui_control *, unsigned long))*(void **)data_ui_imports_iat_control_fire_trigger_event)(c, code);
}
internal inline void ui_control_fire_select(ee_ui_control *c) { ui_control_fire(c, value_ui_trigger_select); }
internal inline void ui_control_fire_click(ee_ui_control *c) { ui_control_fire(c, value_ui_trigger_button_up); }
// a button's click (released over it) runs ev (an event: ui_event_own)
internal inline void ui_button_on_click(ee_ui_control *b, void *ev) { ui_control_set_trigger_event(b, value_ui_trigger_button_up, ev); }
// ... its right click (a dual_button_new's only)
internal inline void ui_button_on_right_click(ee_ui_control *b, void *ev) { ui_control_set_trigger_event(b, value_ui_trigger_right_button_up, ev); }
// a form's controls (UIForm.controls: an array by their index, controls_n long - the game setup screen's 272 controls
// then empty slots): how many slots, the i-th (NULL an empty one)
internal inline unsigned ui_form_control_count(const ee_ui_form *f) { return f && ui_form_get_controls(f) ? ui_form_get_controls_n(f) : 0; }
internal inline ee_ui_control *ui_form_control_at(const ee_ui_form *f, unsigned i) { return (ee_ui_control *)ui_form_get_controls(f)[i]; }
// a control more in the form's own slot, at the end (its index there; its constructor's index): both arrays (by index,
// as drawn) made one longer - copies, the old ones left as they are (the drawing may be going through them) - and the
// control into the drawn one; UIForm::AddControl then puts it into its slot and its group. -1: no memory
internal inline int ui_form_grow(ee_ui_form *f, ee_ui_control *c) {
    unsigned n = ui_form_get_controls_n(f);
    uint8_t **slots = game_new((n + 1) * sizeof *slots);
    ee_ui_control **drawn = game_new((n + 1) * sizeof *drawn);
    if (!slots || !drawn) return -1;
    memcpy(slots, ui_form_get_controls(f), n * sizeof *slots);
    memcpy(drawn, ui_form_get_controls_drawn(f), n * sizeof *drawn);
    slots[n] = NULL;
    drawn[n] = c;
    ui_form_set_controls(f, slots);
    ui_form_set_controls_drawn(f, drawn);
    ui_form_set_controls_n(f, n + 1);
    return (int)n;
}
// the group of the form's whose list holds control c (UIForm.groups' index, AddControl's group), -1 none
internal inline int ui_form_group_of(const ee_ui_form *f, const ee_ui_control *c) {
    for (unsigned g = 0, n = ui_form_get_groups_n(f); g < n && ui_form_get_groups(f); g++) {
        ee_ui_group *grp = ui_form_get_groups(f)[g];
        for (ee_ui_control **p = grp ? ui_group_get_controls(grp) : NULL; p && p < ui_group_get_controls_end(grp); p++)
            if (*p == c) return (int)g;
    }
    return -1;
}
// the form's first control whose event for code is the exe's of that vtable, NULL none (or the form's not built yet:
// a screen of the UI database gets its events after its controls)
internal inline ee_ui_control *ui_form_control_by_event(const ee_ui_form *f, unsigned long code, uintptr_t vt) {
    for (unsigned i = 0, n = f ? ui_form_control_count(f) : 0; i < n; i++) {
        ee_ui_control *c = ui_form_control_at(f, i);
        void *ev = c ? ui_control_trigger_event(c, code) : NULL;
        if (ev && *(const uintptr_t *)ev == vt) return c;
    }
    return NULL;
}
// THE GAME SETUP SCREEN (form 26 - the lobby too: built from the UI database, its controls by their index): its map
// type list, its list of game variants and its Cancel button, found by their events (EEUIELEGameMapType,
// EEUIELEGameVariant, EEUIELECancel)
internal inline ee_ui_control *setup_screen_map_list(const ee_ui_form *f) { return ui_form_control_by_event(f, value_ui_trigger_select, vt_eeuiele_game_map_type); }
internal inline ee_ui_control *setup_screen_variant_list(const ee_ui_form *f) { return ui_form_control_by_event(f, value_ui_trigger_select, vt_eeuiele_game_variant); }
internal inline ee_ui_control *setup_screen_cancel(const ee_ui_form *f) { return ui_form_control_by_event(f, value_ui_trigger_button_up, vt_eeuiele_cancel); }
// a button (Low-Level Engine.dll's UIButton, its vtable) with its three pictures (GEBitmaps, NULL none: the pressed
// one the normal one), not added to its form yet: id its id (ui_control.id: the form finds its group by it), index
// its index in the form (a slot of its own: ui_form_grow), border its bevel's width (ui_control.border; 0 none).
// Its memory the game's: the exe and the engine share msvcrt.dll's heap, its destructor may free it
internal inline ee_ui_control *button_new(unsigned long id, void *normal, void *focused, void *pressed, const float rect[4], ee_ui_form *form, unsigned long index,
                                          unsigned long border) {
    ee_ui_control *b = game_new(size_ui_button);
    if (!b) return NULL;
    typedef void *(__thiscall *ctor_fn)(void *, unsigned long, void *, void *, void *, const float *, ee_ui_form *, unsigned long, unsigned long);
    (*(ctor_fn *)data_ui_iat_button_ctor)(b, id, normal, focused, pressed, rect, form, index, border);
    return b;
}
// a button without pictures that takes a right click too (UIDualButton: a UIButton in all else)
internal inline ee_ui_control *dual_button_new(unsigned long id, const float rect[4], ee_ui_form *form, unsigned long index, unsigned long border) {
    void *b = game_new(size_ui_dual_button);
    if (b) ui_dual_button_init(b, id, NULL, NULL, NULL, (void *)rect, form, index, border);
    return b;
}
// a control's background: its colour (a GEColor: r, g, b floats) and opacity, by UIControl::GetBgColor and
// GetBgOpacity - the engine keeps them in its rhombus' vertices; the exe imports neither. 0 not found
internal inline int ui_control_bg(const ee_ui_control *c, float color[3], float *opacity) {
    static void (__thiscall *get_color)(const ee_ui_control *, float *);
    static float (__thiscall *get_opacity)(const ee_ui_control *);
    if (!get_color || !get_opacity) {
        HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
        if (!lle) return 0;
        get_color = (void (__thiscall *)(const ee_ui_control *, float *))(void *)GetProcAddress(lle, "?GetBgColor@UIControl@@QBEXAAVGEColor@@@Z");
        get_opacity = (float (__thiscall *)(const ee_ui_control *))(void *)GetProcAddress(lle, "?GetBgOpacity@UIControl@@QBEMXZ");
        if (!get_color || !get_opacity) return 0;
    }
    get_color(c, color);
    *opacity = get_opacity(c);
    return 1;
}
// the keyboard given to an edit box of a form shown, as the Tab key gives it (UIEditBox::TabbedTo: its caret's timer
// started, its background opaque, the keyboard captured - SetupKeyboardForCapture, as a click into it), and its caret
// put after col characters of its line (SetCaretLocation(column, line); a click puts it where the mouse is)
internal inline void edit_box_tabbed_to(ee_ui_control *box) { ((void (__thiscall *)(ee_ui_control *))*(void **)data_ui_imports_iat_edit_box_tabbed_to)(box); }
internal inline void edit_box_set_caret(ee_ui_control *box, unsigned long col) {
    ((void (__thiscall *)(ee_ui_control *, unsigned long, unsigned long))*(void **)data_ui_imports_iat_edit_box_set_caret_location)(box, col, 0);
}
// its text (a UWideString) in font
internal inline void button_set_text(ee_ui_control *b, const void *wstr, void *font) {
    ((void (__thiscall *)(ee_ui_control *, const void *, void *))*(void **)data_ui_imports_iat_button_set_text)(b, wstr, font);
}
internal inline void ui_form_add_control(ee_ui_form *form, ee_ui_control *c, unsigned long group) {
    ((void (__thiscall *)(ee_ui_form *, ee_ui_control *, unsigned long))*(void **)data_ui_imports_iat_form_add_control)(form, c, group);
}
// A FORM OF THE MOD'S OWN, made as the game makes its message boxes (EEUIFError.init): UIForm's code constructor - no
// row of the UI database, so no id (all ones, as theirs) - in the game's heap, UIForm's own bytes and extra more of
// the caller's after them (zeroed), controls_n control slots in groups groups (group 0 shown, the others hidden:
// ui_form_group_hide), its texts by GDI as theirs. The manager
// never lists it (GetFormByID): shown by ui_form_show, its controls kept from one showing to the next; its maker keeps
// it (the UI may still hold it). NULL: no memory
internal inline ee_ui_form *ui_form_new(unsigned extra, unsigned controls_n, unsigned groups) {
    ee_uim *m = (ee_uim *)ui_manager();
    ee_ui_form *f = m ? game_new(size_ui_form + extra) : NULL;
    if (!f) return NULL;
    memset(f, 0, size_ui_form + extra);
    ui_form_init(f, controls_n, groups ? groups : 1, m, 0xFFFFFFFFu, 1);
    ee_ui_group *g = ui_form_get_groups(f) ? ui_form_get_groups(f)[0] : NULL;
    if (g) ui_group_set_hidden(g, 0);   // made hidden: its controls neither drawn nor under the mouse
    return f;
}
// its place on the screen as fractions of the window (UILayoutUtility kind 4, as the message boxes have theirs): the
// form's rectangle made of it at each showing and each new resolution
internal inline void ui_form_place(ee_ui_form *f, float left, float right, float top, float bottom) {
    struct { float v[4]; uint32_t kind[4]; } *l = (void *)ui_form_layout_at(f);
    l->v[0] = left, l->v[1] = right, l->v[2] = top, l->v[3] = bottom;
    for (int i = 0; i < 4; i++) l->kind[i] = 4;
}
// its place set to the window's pixels left, top, right, bottom (the right and bottom ones inclusive, as a control's):
// its fractions for the next layout and, shown, its rectangle at once. A form's rectangle is what the forms below it
// leave out of their texts (UIManager reset_clipped_forms; the game reckons that only as forms open and close): a form
// of the whole window let no text of the screen behind it be drawn (the player 2026-12-18) - and one the form on top
// covers whole as that opens is closed (UIManager::RemoveClippedForms)
internal inline void ui_form_cover(ee_ui_form *f, float left, float top, float right, float bottom) {
    ee_window *win = game_window();
    float w = win ? (float)window_get_width(win) : 0, h = win ? (float)window_get_height(win) : 0;
    if (!f || w <= 0 || h <= 0) return;
    ui_form_place(f, left / w, (right + 1) / w, top / h, (bottom + 1) / h);
    if (ui_form_get_left(f) == left && ui_form_get_top(f) == top && ui_form_get_right(f) == right && ui_form_get_bottom(f) == bottom)
        return;
    static ts_cs_fn enter, leave;
    if (!enter) enter = ts_cs_import("?Enter@TSCriticalSection@@QAEXXZ"), leave = ts_cs_import("?Leave@TSCriticalSection@@QAEXXZ");
    ee_uim *m = (ee_uim *)ui_manager();
    void *lock = m && enter && leave ? uim_get_draw_lock(m) : NULL;   // (the drawing reads the clip rectangles: Push's)
    if (lock) enter(lock);
    ui_form_set_left(f, left), ui_form_set_top(f, top), ui_form_set_right(f, right), ui_form_set_bottom(f, bottom);
    if (lock && ui_current_form(m) == f) uim_reset_clipped_forms(m);
    if (lock) leave(lock);
}
// the size it is designed for: the window's own (its controls are in the window's pixels). A panel's open
// (EEUIBGenericBackground 0x63EFEC, ui_panel_new) scales its frame by the window over it - 0, a form made in code's,
// draws it black
internal inline void ui_form_set_design_size(ee_ui_form *f, int w, int h) {
    ui_form_set_designed_width(f, (uint32_t)w);
    ui_form_set_designed_height(f, (uint32_t)h);
}
// a GETextureDescription as the interface's own pictures are loaded with (UIManager::LoadTexture's, the editor's)
struct ui_texture_desc { uint32_t kind, zero, value, zero2; uint8_t flag[4]; };
internal inline struct ui_texture_desc ui_texture_desc_of(ee_ui_form *f) {
    return (struct ui_texture_desc){ 1, 0, uim_get_texture_desc_value(ui_form_get_manager(f)), 0, { 0, 0, 1, 1 } };
}
// A PANEL OF THE GAME'S behind a form's controls (EEUIBGenericBackground, as the message boxes and the setup screen's
// options have it): rgb at opacity over its rectangle, then parts of its texture's frame (1 the edges, 2 the corner
// ornaments: 3 theirs) - textures\EEGenericBack the setup screen's, textures\EEGenericBack_Gold the message boxes'
// (in ui_dialog_tint). The background's constructor adds it to the form; its place the form's whole layout until
// ui_panel_place. NULL: no memory
internal inline ee_dialog_back *ui_panel_new(ee_ui_form *f, const char *texture, const float *rgb, float opacity, uint32_t parts) {
    ee_dialog_back *b = game_new(size_eeuib_generic_background);
    if (!b) return NULL;
    struct ui_texture_desc desc = ui_texture_desc_of(f);
    __attribute__((aligned(8))) uint8_t name[GAME_STRING_ROOM] = { 0 };
    float rgb3[3] = { rgb[0], rgb[1], rgb[2] };
    uint32_t op, one;
    float f1 = 1;
    memcpy(&op, &opacity, 4), memcpy(&one, &f1, 4);
    ustring_init(name);
    ustring_set(name, texture);
    dialog_back_init(b, 0, name, &desc, ui_form_layout_at(f), f, 0, rgb3, 1, op, one, one, parts);
    ustring_free(name);
    return b;
}
// its place in window pixels (its layout's four offsets from the window's left and top edge, kind 0): its rectangle
// made of it now and at every open and new resolution, as the form's
internal inline void ui_panel_place(ee_dialog_back *b, float left, float top, float right, float bottom) {
    struct { float v[4]; uint32_t kind[4]; } *l = (void *)dialog_back_layout_at(b);
    l->v[0] = left, l->v[1] = right, l->v[2] = top, l->v[3] = bottom;
    for (int i = 0; i < 4; i++) l->kind[i] = 0;
    ui_background_relayout_background((ee_ui_background *)b);
}
// THE SCENARIO EDITOR'S PARCHMENT for a form of the mod's: the picture as the editor has it, over the whole window - a
// part of it drawn lies on the editor's own without a seam. Nothing loaded yet. NULL: no memory
internal inline ui_full_background *ui_parchment_new(ee_ui_form *f) {
    ui_full_background *b = game_new(size_ui_full_background);
    if (!b) return NULL;
    __attribute__((aligned(8))) uint8_t name[GAME_STRING_ROOM] = { 0 };
    ustring_init(name);
    ustring_set(name, "textures\\Scenfull");
    ui_full_background_init(b, name, 4, 3, f, 800, 600);
    ustring_free(name);
    return b;
}
internal inline void ui_parchment_load(ui_full_background *b, ee_ui_form *f) {
    struct ui_texture_desc desc = ui_texture_desc_of(f);
    ui_full_background_load_background(b, &desc);
}
// a panel's open, close and draw the mod's: its class's vtable copied (a background's has 7 slots), its RTTI pointer
// before it, into vt - the first time, own's functions put in and the class's kept in orig - and made the panel's
#define UI_BACK_VT_ROOM 12
struct ui_panel_calls { ui_background_open_fn open; ui_background_close_fn close; ui_background_draw_background_fn draw; };
internal inline void ui_panel_own(void **vt, ee_dialog_back *b, const struct ui_panel_calls *own, struct ui_panel_calls *orig) {
    if (!orig->open) {
        memcpy(vt, *(void ***)b - 1, UI_BACK_VT_ROOM * sizeof *vt);
        void **open = &vt[1 + slot_ui_background_open], **close = &vt[1 + slot_ui_background_close], **draw = &vt[1 + slot_ui_background_draw_background];
        *orig = (struct ui_panel_calls){ (ui_background_open_fn)*open, (ui_background_close_fn)*close, (ui_background_draw_background_fn)*draw };
        *open = (void *)own->open, *close = (void *)own->close, *draw = (void *)own->draw;
    }
    *(void ***)b = vt + 1;
}
// drawn anew in the next frame - with what lies over it: a menu draws only where something changed (its form's dirty
// rectangles: the backgrounds there, then its controls), over the last picture. The scale its frame is drawn at (open
// sets the window over the form's designed size: 1 for a form designed at the window's)
internal inline void ui_panel_redraw(ee_dialog_back *b, ee_ui_form *f, float scale) {
    dialog_back_set_scale_x(b, scale), dialog_back_set_scale_y(b, scale);
    float r[4] = { dialog_back_get_bottom(b), dialog_back_get_left(b), dialog_back_get_right(b), dialog_back_get_top(b) };
    ((void (__thiscall *)(void *, const float *, ee_ui_form *))*(void **)data_ui_imports_iat_manager_add_dirty_rectangle)(ui_form_get_manager(f), r, f);
}
// a control into a form made in code: into its slot (its index) and the form's group 0 (drawn and under the mouse
// in the group's order: the later over the earlier)
internal inline void ui_form_put(ee_ui_form *f, ee_ui_control *c) { ui_form_add_control(f, c, 0); }
// into group g of a form of the mod's own (UIForm::AddControl: its slot by the control's index, the group's list)
internal inline void ui_form_put_in(ee_ui_form *f, ee_ui_control *c, unsigned g) { ui_form_add_control(f, c, g); }
// a group's controls hidden (neither drawn nor under the mouse) or shown
internal inline void ui_form_group_hide(ee_ui_form *f, unsigned g, int hidden) {
    ee_ui_group *grp = f && g < ui_form_get_groups_n(f) && ui_form_get_groups(f) ? ui_form_get_groups(f)[g] : NULL;
    if (grp) ui_group_set_hidden(grp, hidden ? 1 : 0);
}
// shown over the screen there is (EEUserInterface.push: on the UI's thread, the game goes on), taken down (the top
// form popped - ours when it is the top)
internal inline void ui_form_show(ee_ui_form *f) { ui_push(game_get_ui(), f); }
internal inline void ui_form_hide_top(void) { ui_pop(game_get_ui(), NULL); }
// a font of the interface's table: of the kind id (the portrait's 0x36, the main group's numbers' 0x1C - 0x64AB3B), the
// closest to height pixels (UIFontTable::CreateClosestFont; the table keeps it)
internal inline ee_font *ui_font(unsigned long id, unsigned long height) {
    return ((ee_font *(__cdecl *)(unsigned long, unsigned long))*(void **)data_ui_imports_iat_font_table_create_closest_font)(id, height);
}
internal inline ee_font *ui_font_numbers(unsigned long height) { return ui_font(value_ui_font_numbers, height); }
internal inline ee_font *ui_font_title(unsigned long height) { return ui_font(value_ui_font_title, height); }
// UIForm::DrawClippedText: the text drawn at its corner (text_get_x, _y), clipped to rect (bottom, left, right, top), for
// the control - in its draw_text (the attributes' numbers, 0x651215)
internal inline void ui_form_draw_clipped_text(ee_ui_form *form, const float rect[4], ee_text *text, void *control) {
    ((long (__thiscall *)(ee_ui_form *, const float *, ee_text *, void *))*(void **)data_ui_imports_iat_form_draw_clipped_text)(form, rect, text, control);
}
// THE UNIT CARDS (engine/cards.c): their refresh sent to hook at its start (push ebp; mov ebp, esp; sub esp, 0x28 - both
// builds), *orig the original; 0 code not as expected
internal inline int patch_icon_bar_refresh(icon_bar_refresh_fn hook, icon_bar_refresh_fn *orig) {
    static const uint8_t pro[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x28 };
    void *o = NULL;
    if (!fn_icon_bar_refresh || !patch_entry((uintptr_t)fn_icon_bar_refresh, pro, 6, (void *)hook, &o)) return 0;
    *orig = (icon_bar_refresh_fn)o;
    return 1;
}
internal inline void editor_units_add_control(ee_ui_form *form, ee_ui_control *c) { ui_form_add_control(form, c, value_editor_group_units); }
internal inline void editor_elevation_add_control(ee_ui_form *form, ee_ui_control *c) { ui_form_add_control(form, c, value_editor_group_elevation); }
internal inline void editor_terrain_add_control(ee_ui_form *form, ee_ui_control *c) { ui_form_add_control(form, c, value_editor_group_terrain); }
// the terrain panel's colour types (EEUIFSETerrain.color_types: an MSVC vector of pointers, its allocator first), an
// item of its colour list each: how many; one more at the end (the game's push_back); the last off (nothing to free)
internal inline unsigned se_terrain_color_type_count(const ee_se_terrain *p) {
    uint8_t *v = se_terrain_color_types_at(p);
    ee_color_type **first = FIELD(v, 4, ee_color_type **), **end = FIELD(v, 8, ee_color_type **);
    return first ? (unsigned)(end - first) : 0;
}
internal inline ee_color_type *se_terrain_color_type_at(const ee_se_terrain *p, unsigned i) {
    return i < se_terrain_color_type_count(p) ? FIELD(se_terrain_color_types_at(p), 4, ee_color_type **)[i] : NULL;
}
internal inline void se_terrain_color_type_push(ee_se_terrain *p, ee_color_type *t) {
    void *item = t;
    ptr_vector_push(se_terrain_color_types_at(p), &item);
}
internal inline void se_terrain_color_type_pop(ee_se_terrain *p) {
    if (se_terrain_color_type_count(p)) FIELD(se_terrain_color_types_at(p), 8, ee_color_type **)--;
}
// an item more in the colour list: n colours (3 floats each) of the caller's, copied (an MSVC vector of GEColor)
internal inline void se_color_list_add_colors(ee_se_color_list *list, float (*colors)[3], unsigned n) {
    void *v[4] = { NULL, colors, colors + n, colors + n };
    se_color_list_add(list, v);
}
// an edit box of the mod's own kind: UIEditBox's vtable with its RTTI pointer before it copied into vt (room entries:
// ui.edit_box_slots + 1) - the box's vtable is then vt + 1; the copy's UpdateKeyboard slot (called for the box while
// it has the keyboard) for the caller's hook, NULL: no room
internal inline void **edit_box_vtable_copy(void **vt, int room) {
    int n = (int)value_ui_edit_box_slots + 1;
    if (room < n) return NULL;
    memcpy(vt, (void **)(uintptr_t)vt_ui_edit_box - 1, (size_t)n * sizeof *vt);
    return &vt[1 + slot_ui_control_update_keyboard];
}
// the left mouse button's release's slot in such a copy, and the box's whole text selected (what is typed next replaces it)
internal inline void **edit_box_vtable_mouse_up(void **vt) { return &vt[1 + slot_ui_control_mouse_l_button_up]; }
// A PICTURE OF THE MOD'S OWN PIXELS on the interface (screens/map_options.c: the map's preview; screens/terrain_colour.c:
// the colour picker's parts): a texture of side x side made as the engine makes a font's (GEFontBitmap::
// CreateNewFontTexture: the screen's surface, a texture of it), 32 bits a pixel, with the interface's pictures' settings
// (UIManager::LoadTexture), and a GEBitmap that draws it - a button's picture. NULL: not made. Filled (w x h pixels,
// 0x00RRGGBB, the top row first) into its top left corner, then drawn that corner alone, shown_w x shown_h pixels
internal inline ee_bitmap *ui_picture_new(ee_ui_form *f, uint32_t side, ee_texture **texture) {
    ee_uim *m = ui_form_get_manager(f);
    ee_rasterizer *r = m ? uim_get_rasterizer(m) : NULL;
    ee_texture_mgr *tm = r ? rasterizer_get_texture_manager(r, uim_get_screen(m)) : NULL;
    ee_screen *scr = tm ? texture_mgr_get_screen(tm) : NULL;
    uint32_t desc[9] = { 5, 0, 0, side, side, 0, 0, 32, 0 };   // (a texture, ARGB)
    ee_surface *s = NULL;
    if (!scr || screen_create_surface(scr, desc, &s) || !s) return NULL;
    ee_texture *t = texture_mgr_make_texture(tm, s);
    ee_bitmap *b = t ? game_new(size_ge_bitmap) : NULL;
    if (!b) return NULL;
    texture_set_stage_alpha_mode(t, 2, 0xFFFFFFFFu);
    texture_set_stage_color_mode(t, 2, 0xFFFFFFFFu);
    texture_set_stage_min_filter_mode(t, 1, 0xFFFFFFFFu);
    texture_set_stage_mag_filter_mode(t, 1, 0xFFFFFFFFu);
    bitmap_init(b);
    bitmap_set_texture(b, t, uim_get_screen(m));
    *texture = t;
    return b;
}
internal inline int ui_picture_fill_wh(ee_bitmap *b, ee_texture *t, uint32_t side, const uint32_t *px, uint32_t w, uint32_t h, float shown_w, float shown_h) {
    void *at = NULL;
    uint32_t pitch = 0;
    if (!b || !t || w > side || h > side || texture_lock(t, &at, &pitch) || !at) return 0;
    for (uint32_t y = 0; y < h; y++) {
        uint32_t *o = (uint32_t *)((uint8_t *)at + y * pitch);
        for (uint32_t x = 0; x < w; x++) o[x] = px[y * w + x] | 0xFF000000u;
    }
    texture_unlock(t);
    float ex = (float)w / (float)side, ey = (float)h / (float)side, c[4][2] = { { 0, 0 }, { ex, 0 }, { 0, ey }, { ex, ey } };
    bitmap_set_texture_coordinates(b, c[0], c[1], c[2], c[3]);
    bitmap_set_xy_scale(b, shown_w / (float)side, shown_h / (float)side);
    return 1;
}
// ... a square one, n x n shown shown pixels wide and high
internal inline int ui_picture_fill(ee_bitmap *b, ee_texture *t, uint32_t side, const uint32_t *px, uint32_t n, float shown) {
    return ui_picture_fill_wh(b, t, side, px, n, n, shown, shown);
}
// A CONTROL'S DRAWING CUT TO A RECTANGLE (the mod's screens: a column scrolled by pixels, its rows cut at its edges):
// set around a control's draw_polygons and draw_text - left, top, right, bottom in the interface's pixels. The own
// renderer cuts what is drawn meanwhile (engine/render_3d.c: a scissor; it sets able), the text hook a text's rectangle
// (engine/display_text.c: GDI's text); seq counts the changes (the renderer binds its states anew at one). Set and
// read on the interface's drawing thread
internal struct { int on, able; LONG seq; float rc[4]; } g_ui_clip;
internal inline void ui_clip_set(float left, float top, float right, float bottom) {
    g_ui_clip.rc[0] = left, g_ui_clip.rc[1] = top, g_ui_clip.rc[2] = right, g_ui_clip.rc[3] = bottom;
    g_ui_clip.on = 1, g_ui_clip.seq++;
}
internal inline void ui_clip_off(void) { g_ui_clip.on = 0, g_ui_clip.seq++; }
// any control's vtable copied, its RTTI pointer before it, into vt (UI_VT_ROOM entries: more than the interface's
// controls have - what follows a shorter one is copied along, never called); the control draws through the copy
// (vt + 1) once it is its vtable. Its draw functions' slots in the copy
#define UI_VT_ROOM 80
internal inline void ui_control_vtable_copy(void **vt, const ee_ui_control *c) { memcpy(vt, *(void ***)c - 1, UI_VT_ROOM * sizeof *vt); }
internal inline void **ui_vt_draw_polygons(void **vt) { return &vt[1 + slot_ui_control_draw_polygons]; }
internal inline void **ui_vt_draw_text(void **vt) { return &vt[1 + slot_ui_control_draw_text]; }
// THE SCENARIO EDITOR'S UNDO (engine/editor_undo.c): a unit taken off as the editor's Delete takes one (the action's vf1, of an
// action on the stack: not queued, nothing but the id read), made as EESEAPlaceUnit makes one; the ground's corner colour by its slot
#define UI_DELETE_ROOM 0x20      // for an EESEADeleteUnit
internal inline void se_unit_delete_by_id(int id, int player) {
    __attribute__((aligned(8))) uint8_t a[UI_DELETE_ROOM] = { 0 };
    se_delete_set_unit_id((ee_se_delete *)a, id);
    se_delete_set_player((ee_se_delete *)a, player);
    eesea_delete_unit_run((ee_se_delete *)a);
}
internal inline ee_unit *se_unit_make(ee_unit_type *t, float *m, int player) {
    ee_unit *h = unit_type_place_at(t, m, player, 0, 0);
    return h ? unit_get_physics(h) : NULL;
}
internal inline void mesh_set_color_index(void *mesh, unsigned long x, unsigned long y, uint8_t i) {
    static void *f;
    if (!f) { HMODULE lle = GetModuleHandleA("Low-Level Engine.dll"); f = lle ? (void *)GetProcAddress(lle, "?SetColorFromColorTableIndex@GETerrainMesh@@QAEXKKE@Z") : NULL; }
    if (f) ((void (__thiscall *)(void *, unsigned long, unsigned long, uint8_t))f)(mesh, x, y, i);
}
internal inline void ground_tell(int x_lo, int x_hi, int y_hi, int y_lo) {
    ee_minimap *mm = *(ee_minimap **)game_minimap_at();
    if (mm) minimap_redraw_tiles(mm, x_lo, x_hi, y_hi, y_lo);
    ground_changed(*(void **)editor_ground_listeners_at(), x_lo, y_hi, x_hi, y_lo);
    if (mm) minimap_paint_done(mm);
}
// THE SCENARIO EDITOR'S SELECTION (engine/editor_formation.c): its units (EEUnit*, a vector of the form: begin, end)
internal inline int editor_selection_n(const ee_editor_form *f) {
    ee_unit **const *v = (ee_unit **const *)(const void *)editor_form_selection_at(f);   // v[0] begin, v[1] end
    return v[0] && v[1] > v[0] ? (int)(v[1] - v[0]) : 0;
}
internal inline ee_unit *editor_selection_unit(const ee_editor_form *f, int i) { return (*(ee_unit **const *)(const void *)editor_form_selection_at(f))[i]; }
// the unit under the cursor as the editor's right-click picks the one it deletes (EESEUICCommandUnits::mouse_r_button_up:
// the units' pick list at the cursor's point): its id, UNIT_NONE none (the pick's reference given back; the world
// player's first unit is id 0)
#define UNIT_NONE 0xFFFFFFFFu
internal inline unsigned editor_unit_under_mouse(void) {
    ee_mouse *m = game_mouse();
    ee_unit *u = m ? pick_list_pick_unit((ee_pick_list *)(uintptr_t)data_engine_display_pick_list, mouse_x_at(m), 0) : NULL;
    if (!u) return UNIT_NONE;
    unsigned id = (unsigned)unit_get_serial(u);
    object_release(u);
    return id;
}
// the action the Undo or Redo button queues, of the mod's own making (a hotkey's)
internal inline void se_undo_queue(int redo) {
    uint32_t *a = game_new(value_ui_size_key_scroll);
    if (!a) return;
    a[0] = redo ? vt_eea_redo : vt_eea_undo;
    a[1] = 1;
    a[2] = 0;
    ui_queue_action(game_get_ui(), a);
    action_release(a);
}
// a hotkey's event of the mod's own: vt room for UI_EVENT_SLOTS, the arrow key's event's (the destructor, Initialize ...
// the engine calls) with exec(event, form, arg) as what it does
#define UI_EVENT_SLOTS 8
internal inline void *ui_event_own(void **vt, void *exec) {
    uint32_t *ev = game_new(value_ui_size_key_scroll);
    if (!ev) return NULL;
    memcpy(vt, (void *)(uintptr_t)vt_eeuie_keyboard_scroll, UI_EVENT_SLOTS * sizeof *vt);
    vt[1] = exec;
    ev[0] = (uint32_t)(uintptr_t)vt;
    ev[1] = 1;
    ev[2] = 0;
    ev[3] = 0;
    return ev;
}
// an action of the mod's own queued on the UI (the game runs it from its main loop, outside the UI's event handling,
// as it runs its own actions - the game's error boxes come from those): vt room for
// UI_ACTION_SLOTS, the pause action's (its destructor, the engine's slot 2) with exec(action), thiscall and no
// arguments as an action's Execute is, in slot 1; the queue keeps its own reference
#define UI_ACTION_SLOTS 4
internal inline void ui_action_queue_own(void **vt, void *exec) {
    uint32_t *a = game_new(12);
    if (!a) return;
    memcpy(vt, (void *)(uintptr_t)data_game_vt_pause_action, UI_ACTION_SLOTS * sizeof *vt);
    vt[1] = exec;
    a[0] = (uint32_t)(uintptr_t)vt;
    a[1] = 1;
    a[2] = 0;
    ui_queue_action(game_get_ui(), a);
    action_release(a);
}
// Ctrl + key: the event the first of the four, its pressing (the editor's own Ctrl+S has it the third, the key's release)
internal inline void ui_form_add_ctrl_hotkey(void *form, unsigned long key, void *ev) {
    typedef void (__thiscall *AddHotKeyFn)(void *, unsigned long, unsigned long, unsigned long, unsigned long, void *, void *, void *, void *, unsigned long, char);
    (*(AddHotKeyFn *)data_ui_iat_uiform_add_hotkey)(form, key, 0xE0, 0x7FFF, 0x7FFF, ev, NULL, NULL, NULL, 0, 0);
}
internal inline void edit_box_select_text(ee_ui_control *box) { ((void (__thiscall *)(ee_ui_control *))*(void **)data_ui_imports_iat_edit_box_select_text)(box); }
// the form's pixel x, y within the control's rectangle (GERectangle::Contains, as UIForm::UpdateMouseLocation finds
// the control under the mouse)
internal inline int ui_control_contains(const ee_ui_control *c, float x, float y) {
    float t = ui_control_get_top(c), b = ui_control_get_bottom(c);
    return x >= ui_control_get_left(c) && x <= ui_control_get_right(c) && y >= (t < b ? t : b) && y <= (t < b ? b : t);
}
internal inline int ui_control_under_mouse(const ee_ui_control *c, const ee_ui_form *f) {
    return ui_control_contains(c, ui_form_get_mouse_x(f), ui_form_get_mouse_y(f));
}
// the minimap's point (its 800 x 600 pixels) under the form's pixel x, y, as its mouse finds it (0x65EAFA): by the
// scale its code reads (hooks.minimap_fx_ops / fy_ops - the mod's own resolution's when display.c redirected them),
// kept in game.minimap_bounds
internal inline void minimap_point(const eeui_mini_map *c, float x, float y, float p[2]) {
    ee_window *w = game_window();
    float fx = *(const float *)(uintptr_t)*(const uint32_t *)data_hooks_minimap_fx_ops[0];
    float fy = *(const float *)(uintptr_t)*(const uint32_t *)data_hooks_minimap_fy_ops[0];
    const float *r = (const float *)game_minimap_bounds_at();   // bottom, left, right, top
    p[0] = (x - eeui_mini_map_get_origin_x(c)) / ((float)(unsigned)window_get_width(w) * fx);
    p[1] = (y - eeui_mini_map_get_origin_y(c)) / ((float)(unsigned)window_get_height(w) * fy);
    if (p[0] < r[1]) p[0] = r[1];
    if (p[0] > r[2]) p[0] = r[2];
    if (p[1] < r[3]) p[1] = r[3];
    if (p[1] > r[0]) p[1] = r[0];
}
// an EEAMiniMap of the caller's (0x1C bytes) that centres the camera on the minimap's point p when run
internal inline ee_minimap_action *minimap_action_init(void *mem, const float p[2]) {
    memset(mem, 0, size_eea_mini_map);
    *(uint32_t *)mem = vt_eea_mini_map;
    ((uint32_t *)mem)[1] = 1;   // its reference count
    ee_minimap_action *a = mem;
    minimap_action_set_x(a, p[0]);
    minimap_action_set_y(a, p[1]);
    return a;
}
// every edit box's UpdateKeyboard (the exe's import: its vtables reach it through it, the mod's copy too) - the
// original into *orig
internal inline int patch_edit_box_keyboard(ui_control_update_keyboard_fn h, ui_control_update_keyboard_fn *orig) {
    return iat_hook(data_ui_iat_edit_keyboard, "Low-Level Engine.dll", "?UpdateKeyboard@UIEditBox@@UAEJXZ", (void *)h, (void **)orig);
}
// a control event of the UI database by its id, made by the event creator that knows it (ui.event_creators: the
// index in that list) for form; NULL: none
internal inline ee_ui_event *ui_event_new(int creator, ee_ui_form *form, int id) {
    return ((ee_ui_event *(__cdecl *)(ee_ui_form *, int))(uintptr_t)data_ui_event_creators[creator])(form, id);
}
// A COMMAND'S CIRCLES (transports.c): the graphical effects' kinds by their ids (gfx_kind_game's records; the same in
// both builds) - what the code that draws them shows them for
enum gfx_kind {
    GFX_ORDER_ON = 0xB8,       // the circle at a unit's goal, drawn with the unit (order_marks, per unit); its colour the unit's order's - yellow an unload, else purple (seen with a load)
    GFX_ORDER_ATTACK = 0xB9,   // the attack-ground command's (order_marks)
    GFX_ORDER_AT = 0xBA,       // the yellow circle at a goal (order_marks: one for the group); with a unit it is drawn on the unit (seen), its size scaled by the unit's - without, the record's size ends it before it is grown (seen): gfx_mark sizes it
    GFX_CLICK = 0xD1,          // the click confirmation on the ground (the mouse click, 0x404A26; 0x663138)
    GFX_CLICK_ON = 0xD3,       // the click confirmation on the unit clicked
    GFX_GOAL_0 = 0x60, GFX_GOAL_1 = 0x62, GFX_GOAL_2 = 0xD2,   // the selected units' goal markers (the graphical goal
    GFX_GOAL_3 = 0xD4, GFX_GOAL_4 = 0xD5, GFX_GOAL_5 = 0xD6,   // manager 0x4FCDF9, its six kinds 0..5: 0x4FCB50)
    // a wreck's float breaking on the ground and touching it (collect_remains_physics.c): the data's "Explosion -
    // Small" and "Dust - Effect" (dbgfxeffects.dat: 232-byte records, the id the record's second field - its index;
    // the same in Art of Conquest's)
    GFX_EXPLOSION_SMALL = 226,
    GFX_DUST = 171,
};
// a graphical effect's kind (its record: effect_mgr_add_at's), NULL one the data hasn't got
internal inline void *gfx_kind(enum gfx_kind k) { return fn_gfx_kind_game((unsigned)k); }
enum { ORDER_MARKS_GOALS = 0xBB };   // order_marks' how: a GFX_ORDER_ON at each unit's goal (the group's unload's)
// graphical effects by handle - added (the original of the click's hook), gone already (they fade) or taken away (as
// the game's area effects end theirs); a command's circles as the game draws them (every PC, seen by owner - a player
// index): of kind k at a tile's centre on the ground, or at each of a group's units' goals
internal inline int gfx_alive(int handle) { return fn_effect_mgr_get(*(void **)data_ui_gfx_effects, handle) != NULL; }
internal inline void gfx_remove(int handle) { if (gfx_alive(handle)) fn_effect_mgr_remove(*(void **)data_ui_gfx_effects, handle); }
// - sized as for a unit of type size_of (NULL: the record's own size): drawn without the unit (with one it is drawn on
// the unit, coloured by its order), then the size the effect's set-up (vf12, run once in effect_mgr_add) gives a unit's
internal inline void gfx_mark(enum gfx_kind k, const ee_unit_type *size_of, int x, int y, int owner) {
    void *fx = *(void **)data_ui_gfx_effects, *rec = fn_gfx_kind_game((unsigned)k);
    ee_map *map = game_map();
    unsigned n = map ? map_get_size(map) : 0;
    if (!fx || !rec || x < 0 || y < 0 || (unsigned)x >= n || (unsigned)y >= n) return;
    ee_tile *t = map_get_tiles(map)[(unsigned)y * n + (unsigned)x];
    float pos[3] = { (float)x + 0.5f, (float)y + 0.5f, t && tile_get_height(t) > 0.0f ? tile_get_height(t) : 0.0f };
    int h = 0;
    fn_effect_mgr_add(fx, NULL, pos, rec, &h, 0);
    ee_gfx *e = h ? fn_effect_mgr_get(fx, h) : NULL;
    if (!e) return;
    if (size_of) {
        float s = FIELD(size_of, of_unit_type_mark_size, float) * 1.25f;   // vf12's factor (0x827588)
        FIELD(e, of_gfx_size, float) *= s;
        FIELD(e, of_gfx_size_2, float) = s;
    }
    FIELD(e, of_gfx_shown, uint8_t) = 1;
    FIELD(e, of_gfx_owner, int) = owner;
    FIELD(e, of_gfx_0x2e, uint8_t) = 0;
}

// the command circle's texture's DirectDraw surface, as DX7Rasterizer::SetTexture finds it (with the own renderer one
// of its surfaces: render_overlay.c rings the orders with it), NULL while there is none
internal inline void *circle_texture_dds(void) {
    ee_texture *t = ui_get_circle_texture();
    t = t ? texture_get_draw_texture(t) : NULL;
    t = t ? texture_get_card_texture(t) : NULL;
    ee_surface *s = t ? texture_get_surface(t) : NULL;
    return s ? surface_get_dds(s) : NULL;
}

// HOOKS
// the camera's scroll action (camera.c), and its timer's period: push 25 (AoC 10) ms -> value
typedef void (__thiscall *scroll_hook)(ee_scroll *self);
internal inline int patch_scroll_execute(scroll_hook h) { return patch_vtable(data_ui_vt_scroll, value_ui_slot_scroll_execute, (uintptr_t)fn_scroll_execute, (void *)h); }
// the windowed mode's input (display.c): the mouse's update (its 4 calls), the cooperative level of Low-Level Engine's
// input (push 5 -> push 6, exclusive -> non-exclusive: the mouse's Resume and the device setup), no minimize on focus
// loss (je -> jmp)
// the scroll action's timer (camera.c): its push old_ms -> ms
internal inline int patch_scroll_timer(uint8_t old_ms, uint8_t ms) {
    uint8_t *p = (uint8_t *)data_ui_site_scroll_timer;
    if (p[-1] != 0x6A || p[0] != old_ms) return 0;
    DWORD old;
    VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &old);
    *p = ms;
    VirtualProtect(p, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 1);
    return 1;
}
// the exe's calls of UIManager's Push, SwapForm, PopTo (thiscall(manager, form)) and Pop (thiscall(manager)), through its
// import slots, to hooks; the originals into orig (display.c: the menu view)
typedef long (__fastcall *ui_form_op_fn)(void *uim, void *edx, ee_ui_form *form);
typedef long (__fastcall *ui_form_pop_fn)(void *uim, void *edx);
internal inline int patch_ui_form_ops(ui_form_op_fn push, ui_form_op_fn swap, ui_form_op_fn pop_to, ui_form_pop_fn pop, void *orig[4]) {
    uintptr_t at[4] = { (uintptr_t)ui_imports_iat_manager_push_at(), (uintptr_t)ui_imports_iat_manager_swap_form_at(),
                        (uintptr_t)ui_imports_iat_manager_pop_to_at(), (uintptr_t)ui_imports_iat_manager_pop_at() };
    void *hooks[4] = { (void *)push, (void *)swap, (void *)pop_to, (void *)pop };
    int ok = 0;
    for (int i = 0; i < 4; i++) {
        orig[i] = *(void **)at[i];
        ok += patch_vtable(at[i], 0, (uintptr_t)orig[i], hooks[i]);
    }
    return ok;
}
// the single-player menu's six buttons (playername.c): their handlers (vtable slot 1) -> hooks[i], the originals into orig
internal inline int patch_sp_buttons(void *const hooks[6], void *orig[6]) {
    int ok = 0;
    for (int i = 0; i < 6; i++) {
        orig[i] = (void *)data_ui_sp_fns[i];
        ok += patch_vtable(data_ui_sp_vtables[i], value_ui_slot_sp_button, data_ui_sp_fns[i], hooks[i]);
    }
    return ok;
}
// the editor's main form built (display.c)
// a command's circle (transports.c): the mouse click's one effect (on: the unit clicked, its id +0x24; NULL the ground)
internal inline int click_mark_on_id(const void *on) { return FIELD(on, of_unit_serial, int); }
// the group's unload order's circles (transports.c: the spread comes first)
// the players' colours (voice/persona.c)
