/// the user interface, [game.ui] (its RTTI's; the spec called it EEWorld until 2026-10-25 - the world is game.world):
/// the action queue, the chat lines, its thread
[c_type("ee_ui"), vtable((ee)0x008359A4, (aoc)0x0084BA40)]
unsafe struct EEUserInterface
{
    /// the queued UI actions: queue_action 0x66192F pushes onto it (0x402314) under actions_lock; the constructor
    /// builds three deques (+0x4, +0x18, +0x2C), the destructor 0x65F156 drains each under its lock
    [offset(0x4), found(c)]
    deque actions;

    /// its thread (TSThread::Post)
    /// +0x1C and +0x5C the same in AoC
    [offset(0x40), found(b)]
    void* thread;

    /// its critical section (TSScheduler::CreateCriticalSection in the constructor; +0x48 and +0x4C the other deques'),
    /// entered by queue_action 0x66192F
    [offset(0x44), found(c)]
    void* actions_lock;

    /// the map's seed
    [offset(0x54), found(b)]
    uint32 seed;

    /// this PC's bar on the multiplayer loading screen (form 0x17): the lobby slot flagged local (+0x34's low byte),
    /// set when the screen opens (EEUIESSEOpen::vf1 0x5D12AC; kept if no slot is) - the loading percentage this PC
    /// sends names it (EEMLoadPercent +0x14, 0x6620A1), every PC's screen indexes its bars with it (0x661793)
    [offset(0x58), found(c)]
    int32 loading_bar;

    [address((ee)0x0066192F, (aoc)0x00678F79)]
    extern void queue_action(void* action);

    [address((ee)0x00661B04, (aoc)0x00679139)]
    extern void screenshot(int32 size, int32 run_on, int32 zero);

    /// thiscall(ui [G_UI], colour, name, line, ms, 0): a chat or system line
    [address((ee)0x00661E91, (aoc)0x006794C6)]
    extern void line(void* rgb, void* name, void* line, int32 ms, int32 zero);

    /// thiscall(ui [G_UI], form): posts 0x419 to its thread, which pops the top screen (UIManager::Pop, form 0) or
    /// down to form (PopTo). The save dialog's action (EEASaveGame::vf1 0x405000) calls it with 0 once the save
    /// succeeded, to close the dialog - a save queued without the dialog (the control pipe's save) closed the game's
    /// own screen instead: the main menu over a game playing on (the player's game 2026-11-22)
    [address((ee)0x00661DB4, (aoc)0x006793E9)]
    [call_site("save_done_pop", (ee)0x00405038, (aoc)0x004046AA)]
    extern void pop(void* form);

    /// thiscall(ui [G_UI], form): posts 0x414 to its thread, whose on_message pushes form over the current one
    /// (UIManager::Push under the UI's locks: a form on the stack already is not pushed again; the form below
    /// deactivated, form's open and activate) - the diplomacy button's EEUIEMGDisplayDiplomacy (0x649A41) opens form 27
    /// so, EEUIFError's dialogs theirs. A form need not be the UI database's: Push takes any UIForm
    [address((ee)0x00661DCD, (aoc)0x00679402)]
    extern void push(UIForm* form);

    /// thiscall(ui, form, result): posts 0x417 - its thread then runs result's callback and deletes form (vf0(1)) when
    /// form is no longer on the stack (UIManager::IsFormOnStack): EEUIFError's close
    [address((ee)0x00661E03, (aoc)0x00679438)]
    extern void dialog_closed(UIForm* form, void* result);

    /// thiscall(ui): posts 0x437 - its thread then sets the game setup screen's controls by the game's options
    /// (0x5CE1EC: the lists' texts, which checkboxes show). The full options message (EEMFullGameOptions::vf10,
    /// 0x4B642F) calls it once it has put its options into the game's: a single-player setup's came with the server's
    /// first communications tick, 250 ms after the click, before the lobby's refresh (measured 2026-12-18)
    [address((ee)0x00662004, (aoc)0x006795C1)]
    [call_site("full_options_posted", (ee)0x004B64E7, (aoc)0x004BE86F)]
    extern void post_setup_options();

    /// thiscall(ui): posts 0x438 - its thread then brings the game setup screen up to date (setup_screen_refresh,
    /// 0x661727). What the lobby's message 0x23 asks of every PC (EEServer's handler of a communications tick's
    /// messages, 0x4C3F1A): a single-player setup's first one came with the server's second tick, 600 ms after the
    /// click (the ticks 344 ms apart), the screen its labels only until then (measured 2026-12-18)
    [address((ee)0x00662073, (aoc)0x00679630)]
    extern void post_setup_refresh();

    /// its thread's message handler: 0x414 push, 0x419 pop (0) or pop_to (a form), 0x40D swap_form, 0x417 a dialog's
    /// end (dialog_closed) ... - the posts above (TSThread::Post through ui.thread) are how the game changes its forms
    [address((ee)0x00660C45, (aoc)0x0067828F)]
    extern void on_message(uint32 msg, void* a, void* b);
}

/// the camera, game.camera (EECameraControl)
[c_type("ee_camera")]
unsafe struct EECameraControl
{
    /// the look-at point after the last move, x
    [offset(0x40), found(c)]
    float32 last_x;

    /// the same, y
    [offset(0x44), found(c)]
    float32 last_y;

    /// the camera's position, +0x34 its last one: 0x51D46C lerps last to it by t; AoC's setter writes it with the
    /// look-at +0x78 and snaps +0x34 when its length is at most 0.001. Read in a game (2026-11-30): 0, -7.36, 0 before
    /// and after a scroll of the look-at by 2 tiles - no place but a turn (angles?); the camera's place goes with the
    /// look-at alone (render_frame.c rf_wreck_frame moves only that)
    [offset(0x6C), found(c), guess]
    vec3 eye;

    /// port_check: 19 reads in the paired camera code, AoC the same
    [offset(0x78), found(c)]
    float32 x;

    /// the look-at point's y (x +0x78)
    [offset(0x7C), found(c)]
    float32 y;

    /// its transformation (a GETransformation, 4x4 floats by rows: the eye's place in the world at +0xC, +0x1C, +0x2C),
    /// made by make_transformation at blend in the camera's step (0x51EE75, AoC 0x529A34) alone, which also sets the
    /// device's view from it: the camera's move (move) only sets where it goes and snap. The step runs in the
    /// simulation thread's loop, between its steps (0x546CAE) - in a light game every few ms, so the move looked as if
    /// it set it at once; in the player's 8000-unit save it stood for up to six frames of 120 (the pipe's picture
    /// camtrace, 2026-11-05). AoC's offset by its other fields' (not looked at)
    [offset(0x84), found(c)]
    block transformation;

    /// the unit the camera goes to and stays with (0x51DDD7, AoC 0x528996: set with its count +0x4 raised when the
    /// move's flag asks; the focus key's EEUIEMGFollowUnit through 0x51F23F); 0x51EE2E drops it, and the camera's move
    /// (move, 0x51E2E6) does at its start - a scroll ends it
    [offset(0xD0), found(c)]
    EEUnit* follow_unit;

    /// the unit the camera's view is locked on (the focus key's follow mode: 0x51DDD7 sets it with +0xFD 1, AoC the
    /// same); 0x51EE45 drops it, the camera's move too
    [offset(0xD4), found(c)]
    EEUnit* lock_unit;

    /// thiscall on game.camera: the camera moved to the unit and with it (follow_unit), locked on it too when lock
    /// (lock_unit: the focus key's follow mode) - the focus key (EEUIEMGFollowUnit: its +0xC the lock) with f 1.0 and
    /// a, b 0 (kept at +0xEC, +0xF0); another player's unit only if 0x51F96F lets it. Both builds the same code
    [address((ee)0x0051F23F, (aoc)0x00529DFE)]
    extern void follow(EEUnit* u, char8 lock, float32 f, float32 a, float32 b);

    /// thiscall on game.camera (d: 3 floats, the turn about the vertical and about the camera's own sideways axis, 0):
    /// the free turn (EEUIERotateCamera, the ` key held, in view 2 with the free camera: the mouse's counts x 0x831130) -
    /// a new move (0x51E79C) to the turned transformation, the eye (+0x6C) and the look-at (+0x78) where they are; not
    /// while a cinematic's path rides (+0xFE)
    [address((ee)0x0051DCBE, (aoc)0x0052887D)]
    [call_site("free_turn", (ee)0x005D5F0F, (aoc)0x005E687B)]
    extern void turn(float32* d);

    /// thiscall on game.camera (dt: the step's seconds): the camera's step - drops a follow_unit / lock_unit that died
    /// or left the map, rides to a followed unit anew (0x51DDD7: the look-at on its place now), moves blend on and makes
    /// the transformation and the device's view. The simulation's step (EEPhysics::step, AoC its vf8) calls it first,
    /// before the units move: the look-at follows the unit a step behind. Both builds the same code
    [address((ee)0x0051EE75, (aoc)0x00529A34)]
    [call_site("camera_step", (ee)0x00546CBA, (aoc)0x005530DA)]
    extern void step(float32 dt);

    /// thiscall on game.camera: drops follow_unit (its count given back). The game form's left click on the map (EE
    /// 0x659656, AoC 0x670D77: no command mode on - a selection) drops it and the lock, so the focus key's follow ended
    /// at every click. Both builds the same code
    [address((ee)0x0051EE2E, (aoc)0x005299ED)]
    [call_site("click_unfollow", (ee)0x006596CE, (aoc)0x00670DEF)]
    /// the unit's death (EEUnit::vf24, EE 0x616C31: its hit points set 0, the death sound) drops it when the camera
    /// follows that unit - not the camera's step, which drops one dead only if it missed that
    [call_site("death_unfollow", (ee)0x00616D85, (aoc)0x006298AB)]
    extern void unfollow();

    /// thiscall on game.camera: drops lock_unit (its count given back) - the left click's too (unfollow)
    [address((ee)0x0051EE45, (aoc)0x00529A04)]
    [call_site("click_unlock", (ee)0x006596D5, (aoc)0x00670DF6)]
    extern void unlock();

    /// 0x51EE75 advances it by dt x blend_rate up to 1.0 (snap: at once) and passes it as t to the lerps 0x51D46C /
    /// 0x51D56A and to make_transformation (the view matrix +0x84); 0x51E79C sets it 0 for a new move
    /// (the AoC decompilation: mFraction)
    [offset(0xD8), found(c), guess]
    float32 blend;

    /// blend's speed, per second of the step's dt (0x51E79C: from the distance to go; AoC 0x529A34 the same)
    [offset(0xDC), found(c)]
    float32 blend_rate;

    /// 0x51E79C sets it from its record (the move: 1 - not a ride along a path); the step then puts blend at 1.0 at once
    /// and clears it (AoC 0x529A34 the same)
    [offset(0xFC), found(c)]
    uint8 snap;

    /// thiscall (m, t): the camera's transformation at blend t into m - the eye and look-at lerped from their last
    /// places (+0x34, +0x40) to the new (+0x6C, +0x78), the turn slerped, the eye kept above the ground (0x51CC45, the
    /// map's heights); only the camera's fields and the map read, m written. AoC 0x527EB1 the same code
    [address((ee)0x0051D2F2, (aoc)0x00527EB1)]
    extern void make_transformation(void* m, float32 t);

    /// port_check: 10 reads in the paired camera code, AoC the same
    [offset(0xE0), found(c)]
    float32 zoom;

    /// the view: set by 0x51EE01 (AoC 0x5299C0), which zooms to zoom again; the perspective key
    /// (EEUIEMGTogglePerspective) goes 0 -> 1 -> 2 -> 0, 3 is EEACenterCamera's on a unit of type 0x167 and
    /// 0x5B007C's - while it is 3 and no cinematic runs the wheel's zoom and the keys' put the view back to 0 at zoom 1
    /// (both builds: EEUIEWheelZoom reads game.camera +0xF4 directly). dreXmod's camera (Style 3) starts a game in 3
    [offset(0xF4), found(c)]
    int32 view;

    /// the view set and the camera zoomed to its zoom again (a new move): 0 and 1 give the turn the zoom's pitch at the
    /// default yaw, 2 keeps the turn it has - which the editor's ` key turns (EEUIERotateCamera, only in 2 with the
    /// free camera) and the scroll keeps
    [address((ee)0x0051EE01, (aoc)0x005299C0)]
    extern void view_to(int32 view);

    /// thiscall on game.camera (float dx, float dy)
    [address((ee)0x0051E2E6, (aoc)0x00528EA5)]
    extern void move(float32 dx, float32 dy);

    /// the look-at at blend t into out: lerped from its last (+0x40) to the new (+0x78) - a cinematic's start saves it;
    /// the earthquake's shake (0x4AA52E, AoC's at the call site) takes the camera's place from it at the global blend
    /// 0x918DA8 and moves it from there
    [address((ee)0x0051D56A, (aoc)0x00528129)]
    [call_site("quake_look_at", (ee)0x004AA5CE, (aoc)0x004B09F6)]
    extern void look_at_blend(float32 t, float32* out);

    /// the camera centred on the point (a, b: 1, 1 the earthquake's and the minimap's) - a new move there; the
    /// earthquake's shake calls it every step it shakes (the local player's +0xB48 clear) with the look-at moved by a
    /// random push: the camera itself walks off, nothing brings it back
    [address((ee)0x0051EC85, (aoc)0x00529844)]
    [call_site("quake_center", (ee)0x004AA615, (aoc)0x004B0A3D)]
    extern void center(float32* at, char8 a, char8 b);

    /// the zoom (+0xE0) set and the camera's move to it started (0x51DDD7, AoC 0x528996): the step's blend (+0xD8)
    /// turns and moves the transformation to it a step at a time
    [address((ee)0x0051F2F3, (aoc)0x00529EB2)]
    extern void zoom_to(float32 zoom);
}

/// a graphical effect (a command's circle), [ui.gfx_effects] by its handle (gfx_get)
unsafe struct ee_gfx
{
    /// 0x663138's writes (both builds; order_marks' the same): the player index that sees it
    [offset(0x20), found(c)]
    int32 owner;

    /// 0x663138's writes (both builds; order_marks' the same), 1
    [offset(0x2D), found(c)]
    uint8 shown;

    /// 0x663138's writes (both builds; order_marks' the same), 0
    [offset(0x2E), found(c)]
    uint8 _0x2e;

    /// EEE3DCommandConfirmation vf12 (port_fields 9 votes): the record's +0x1C, x the unit's TD_MARK_SIZE x 1.25
    [offset(0x74), found(c)]
    float32 size;

    /// EEE3DCommandConfirmation vf12 (port_fields 5 votes): the record's +0x18, with a unit its TD_MARK_SIZE x 1.25
    [offset(0x78), found(c)]
    float32 size_2;
}

/// the game cursor, [game.mouse] (RTSMouse) - not the DirectInput device (E_MOUSE)
[c_type("ee_mouse")]
unsafe struct RTSMouse
{
    [offset(0x4), found(c)]
    float32 x;

    [offset(0x8), found(c)]
    float32 y;

    /// clamp 0x510DAD / AoC 0x51B31C: y kept below +0x14 in both
    [offset(0x14), found(c)]
    float32 y_max;

    /// clamp 0x510DAD / AoC 0x51B31C: x kept from +0x18 in both
    [offset(0x18), found(c)]
    float32 x_min;

    /// clamp 0x510DAD / AoC 0x51B31C: x kept below +0x1C in both
    [offset(0x1C), found(c)]
    float32 x_max;

    /// clamp 0x510DAD / AoC 0x51B31C: y kept from +0x20 in both
    [offset(0x20), found(c)]
    float32 y_min;

    /// the cursor's speed factor
    [offset(0x88), found(c)]
    float32 speed;

    /// the screen's height in pixels
    [offset(0x8C), found(c)]
    int32 screen_h;

    /// the screen's width in pixels
    [offset(0x90), found(c)]
    int32 screen_w;

    /// the cursor's picture by number, set by the code that knows what a click would do: the in-game hover 0x65029E
    /// (AoC the same field) from what the selection can do and the unit under the cursor - seen in the editor, each set
    /// and drawn: 0 the arrow, 1 a sword (attack), 2 / 14 / 19 a red cross (not possible), 3 a target, 4 a shovel and
    /// basket (gather), 5 a hammer (build, repair), 8 a cross (heal), 10 / 18 praying hands, 11 a pointing hand (into a
    /// transport or a building: 0x64F128), 13 a lightning bolt, 15 a banner, 16 / 17 shields, 22 a wand; 24 crashed the
    /// game (0x510CA4: past its table)
    [offset(0x98), found(c)]
    int32 cursor;

    /// the wheel's value this frame (0 without a wheel)
    [offset(0x94), found(c)]
    int32 wheel;

    /// the cursor's mode: 0x16 while a minimap flare is being placed - the minimap's button up then drops the flare,
    /// the camera stays (EEUIMiniMap's mouse functions, both builds)
    [offset(0x98), found(c), guess]
    int32 mode;

    [offset(0xA4), found(c)]
    uint8 frozen;

    [address((ee)0x00510E5D, (aoc)0x0051B3CC)]
    // the calls of mouse_update
    [call_site("mouse_update", (ee)0x004B8ABB, (aoc)0x004C11FE)]
    [call_site("mouse_update", (ee)0x0050FEC8, (aoc)0x0051A487)]
    [call_site("mouse_update", (ee)0x005111CF, (aoc)0x0051B73E)]
    [call_site("mouse_update", (ee)0x006618B8, (aoc)0x00678F02)]
    extern void update();

    [address((ee)0x00510DAD, (aoc)0x0051B31C)]
    extern void clamp();
}

/// the object of native_chat_say
unsafe struct ee_native_chat
{
    /// the head of its map line -> the time a line stays muted (the map at +0x4, the constructor 0x484E25): say
    /// 0x484EB3 finds the line's base string id (0x4850B2) against it and skips it while now <= the node's +0x14;
    /// 0x484FD8 inserts now + 5000
    [offset(0x8), found(c), guess]
    void* said_until_head;

    /// uint32 per line group 0..5 (the constructor sizes it to 8 of -1, 0x4D0945): the variant (0..9) said last, so say
    /// picks another
    [offset(0x14), found(c), guess]
    vector last_variant;

    /// say 0x484EB3 / AoC 0x48966C: [+0x20] + 0x438 and + 0x24, the same in both
    [offset(0x20), found(c)]
    EEPlayer* player;

    [address((ee)0x00484EB3, (aoc)0x0048966C)]
    // the calls of native_chat_say (the AI's own lines)
    [call_site("native_chat", (ee)0x00470040, (aoc)0x00472F4C)]
    [call_site("native_chat", (ee)0x004715F8, (aoc)0x00474682)]
    [call_site("native_chat", (ee)0x0047166E, (aoc)0x00474705)]
    [call_site("native_chat", (ee)0x0047280E, (aoc)0x004758D5)]
    [call_site("native_chat", (ee)0x00472B9D, (aoc)0x00475C65)]
    extern char8 say(int32 @base, int32 ms);

    /// its player's update_slot (the constructor copies player +0xCA0): say adds it to the time before % 10 to pick a
    /// variant
    [offset(0x24), found(c)]
    int32 update_slot;
}

/// the scroll action (EEAScroll)
[c_type("ee_scroll")]
unsafe struct EEAScroll
{
    /// elapsed (10 ms)
    [offset(0x40), found(v)]
    uint32 ticks;

    [offset(0x44), found(v)]
    block keys;

    [address((ee)0x004050FC, (aoc)0x0040478E)]
    extern void execute();
}

/// the minimap's action (EEAMiniMap, 0x1C bytes; EEUIMiniMap +0xD8 keeps one): queued by the minimap control's mouse
/// (0x65EAFA, AoC 0x6760EC: the point in the minimap's 800 x 600 pixels, kept in game.minimap_bounds) and run by the
/// game's action loop under the world's write lock
[c_type("ee_minimap_action"), size((ee)0x1C, (aoc)0x1C), vtable((ee)0x008358B4, (aoc)0x0084B94C)]
unsafe struct EEAMiniMap
{
    /// the point on the minimap
    [offset(0xC), found(c)]
    float32 x;

    [offset(0x10), found(c)]
    float32 y;

    /// 0: the camera centred on the point (0x40373E: through the minimap's transformation onto the map, kept on it,
    /// camera.center 0x51EC85, zoom_to the zoom, snap); 1: 0x403542 (not looked at)
    [offset(0x14), found(c)]
    int32 kind;

    [slot(1), address((ee)0x0040352C, (aoc)0x00402A94)]
    extern void execute();
}

/// the selection box's and the double-click's action (EEALasso): its constructor's part 0x40337D (AoC 0x4028E5) makes
/// the message by the modifiers - none EEMSelectUnits (0x4E), control EEMAddAndRemoveUnitsFromSelectedGroup (0x50),
/// shift EEMAddUnitsToSelectedGroup (0x4F); a patrol group's (type 0xDF) another - and queues the action
[c_type("ee_lasso"), vtable((ee)0x00824CA0, (aoc)0x00838C74)]
unsafe struct EEALasso
{
    /// the message made, not yet sent (the destructor dereferences one left)
    [offset(0xC), found(c)]
    EEMSelectUnits* message;

    /// sends message - [game.server]'s send (slot 6, to 0xFF) - and clears it; the slot's function is EEABuild's and
    /// EEACalamity's too (one body)
    [slot(1), address((ee)0x0040335C, (aoc)0x004028C4)]
    [vtable_site("lasso_send")]
    extern void send();
}

/// an arrow key's scrolling (EEUIEKeyboardScroll, 0x10 bytes: vtable, refcount, 0, direction): a hotkey's event of the
/// game's form (0x64D0AB), run by the form's input poll on the game thread while the key is down
[c_type("ee_key_scroll"), vtable((ee)0x008348FC, (aoc)0x0084A998)]
unsafe struct EEUIEKeyboardScroll
{
    /// 0 up, 1 down, 2 left, 3 right
    [offset(0xC), found(c)]
    int32 direction;

    /// moves game.camera by (scroll_speed + 0.5) * (scroll_setting + 0.5) * 0.05 in its direction (camera_move:
    /// up is +dy, left -dx). UIEvent's Execute takes two dwords (ret 8 in both builds) this one never reads - a hook
    /// without them crashed the game on the first arrow key (2026-10-28)
    [slot(1), address((ee)0x005C9070, (aoc)0x005D9B6F)]
    [vtable_site("key_scroll_execute")]
    extern uint32 execute(uint32 a, uint32 b);
}

// THE USER INTERFACE: Low-Level Engine.dll's UI classes (UIManager, UIForm, UIControl and its kinds, UIEvent) build
// every screen from the UI database (data.ssa's db/dbui*.dat: dbuiforms one row per form - its id the row, +0xCC -,
// dbuicontrols the controls with their form and rectangle, dbuiback the backgrounds, dbuifonts, dbuicontrolevents /
// dbuiformevents the events by id, dbuihotkey the keys). The exe adds its own: EEUIManager ([game.ui_manager]) makes
// form 11 an EEUIFMainGame and the controls of types 1000.. (the minimap, the status buttons, the unit bars ...), and
// its event creators turn an event id into the exe's event object (EEUIE*: a button's handler, its execute). The
// scenario editor builds its form in code (editor.cs). The classes here, the forms and controls of the exe
// (ui_forms.cs), the events (ui_events.cs) and the DLL's UI functions the exe imports (ui_imports.cs): their vtables,
// constructors and sizes found in both builds by scripts/re/ui_classes.py (--events: the creators' ids), the slots'
// names by the DLL's exported vtables (scripts/re/dll_vtable.py). A layout changes by the control's rectangle
// (set_rectangle, set_location; set_display_mode hides one) once its form is built, a form by a hook on its open or
// its constructor, a button by a hook on its event's execute.

/// the forms of the UI database by their id (dbuiforms.dat: the row, its name there; 0 and 1 empty rows)
[c_prefix("FORM")]
enum ui_form_id : int32
{
    /// "Test form"
    test = 2,
    /// "In Game Scenario & Save Game Screen"
    save_game,
    /// "In Game Scenario & Load Game Screen"
    load_game,
    /// "Game Settings Screen"
    game_settings,
    /// "Single Player Menu"
    single_player,
    /// "CivBuilder Main Form"
    civ_builder,
    /// "Play Campaign Form"
    play_campaign,
    /// "Game Tools Menu"
    game_tools,
    /// "Choose Campaign Screen"
    choose_campaign,
    /// "Scott Main Game Form": the game's screen (EEUIFMainGame)
    main_game,
    /// "Main Menu Screen"
    main_menu,
    /// "Single Player Load Game Screen"
    load_single,
    /// "Campaign Screen"
    campaign,
    /// "CivBuilder New Civilization Form"
    civ_new,
    /// "CivBuilder Save Civilization Form"
    civ_save,
    /// "CivBuilder Load Civilization Form"
    civ_load,
    /// "Chat In Game pop-up dialog"
    chat,
    /// "Scenario Intro Screen(Briefing Screen)"
    scenario_intro,
    /// "Scenario Load Screen"
    scenario_load,
    /// "WON.net Stat Screen"
    won_stats,
    /// "DS Debug Sound Screen"
    debug_sound,
    /// "Splash Screen": also the multiplayer loading screen (EEUserInterface.loading_bar)
    splash,
    /// "Campaign Editor Form"
    campaign_editor,
    /// "Post Game Summary Screen"
    post_game,
    /// "Multi/Single Setup Screen(Lobby)": the game setup screen
    setup,
    /// "Diplomacy Screen"
    diplomacy,
    /// "In-game Options form"
    options,
    /// "Chat Log Form"
    chat_log,
    /// "Multiplayer Menu Form"
    multiplayer,
    /// "Available Rooms (Sierra) Form"
    sierra_rooms,
    /// "Available Games (Sierra) Form"
    sierra_games,
    /// "Campaign Scenario Select Form"
    campaign_scenario,
    /// "Choose Custom Campaign Form"
    custom_campaign,
    /// "Predefined Civ Form"
    predefined_civ,
    /// "Create Sierra Account Form"
    sierra_create_account,
    /// "Update Sierra Account Form"
    sierra_update_account,
    /// "Select Server Form"
    select_server,
    /// "Demo Outro Form"
    demo_outro
}

/// a form (a screen or a dialog), Low-Level Engine.dll's UIForm: made from its row of dbuiforms.dat (UIManager's
/// create_form), the UI manager's current one (UIManager::GetCurrentForm, ui.iat_uim_form). Its vtable is the DLL's;
/// the exe's forms (EEUIFMainGame, EEUIFScenarioEditor ...) derive from it. Its slots: the DLL's export names
/// Its size: the constructors write it up to +0x19C (both builds' engines), EEUIFError's own fields start at +0x1A0
[c_type("ee_ui_form"), size((ee)0x1A0, (aoc)0x1A0)]
unsafe struct UIForm
{
    /// its controls by their index in the form (the single-player menu's name field: entry 8, a UIEditBox); the event
    /// creators read entry 4 (0x65A46D). An array of controls_n (UIForm::AddControl puts a control into the slot of
    /// its index when that is empty, never past it): the game setup screen's 275 - its 272 controls, then empty slots
    /// (read 2026-11-26)
    [offset(0xF8), found(v)]
    uint8** controls;

    /// the controls to draw this frame, by their index (another array of controls_n): UIForm::CopyData puts a control
    /// in while its draw_frames is not 0 (AddDrawControl), DrawPolygons and DrawTextA draw each one there and DrawTextA
    /// empties its slot again, Close empties them all - not a drawing order: what is drawn and in which order comes of
    /// the groups (their controls, the last group first)
    [offset(0xFC), found(c)]
    UIControl** controls_drawn;

    /// the length of both arrays
    [offset(0x170), found(c)]
    uint32 controls_n;

    /// its groups of controls (AddControl's second argument puts a control into one's list - what the mouse and the
    /// drawing go through, not controls), groups_n of them
    [offset(0xF4), found(c)]
    UIEntityGroup** groups;

    [offset(0x174), found(c)]
    uint32 groups_n;

    /// the control that has the keyboard (an edit box clicked into), NULL none: GetKeyboardCaptured, set by
    /// SetKeyboardCaptured from UIControl::CaptureKeyboard / ReleaseCapturedKeyboard; the game runs its own F-key
    /// hotkeys only while it is NULL (EEUIManager::update_keyboard 0x65C99D), not the form's
    [offset(0x108), found(c)]
    UIControl* keyboard_captured;

    /// the mouse in the form's coordinates (those of its controls' rectangles; the scenario editor's the screen's
    /// pixels, y down): GetMouseLocation, set by UpdateMouseLocation every update, which then finds the control under
    /// it by GERectangle::Contains (UIControl +0x18). (Its result, GetMouseOverControl +0x118, waits for a click while
    /// a control has the keyboard)
    [offset(0xE4), found(c)]
    float32 mouse_x;

    [offset(0xE8), found(c)]
    float32 mouse_y;

    /// the control under the mouse, UpdateMouseLocation's find (GetMouseOverControl), NULL none - the scenario editor's
    /// map: its command control (EESEUICCommandUnits) or its selection's
    [offset(0x118), found(c)]
    UIControl* mouse_over;

    /// its place on the screen, a GERectangle (bottom, left, right, top - pixels, y down), set as it opens (the window's
    /// size for a screen): UIManager::SwapForm compares the new form's with the old one's and redraws what the new one
    /// leaves uncovered (AddClippedForms, AddDirtyRectangle with it - 0x10078EE0 in the engine), UIManager::AddDirtyRectangle
    /// takes it for a form's whole redraw
    [offset(0xC0), found(c)]
    float32 bottom;

    [offset(0xC4), found(c)]
    float32 left;

    [offset(0xC8), found(c)]
    float32 right;

    [offset(0xCC), found(c)]
    float32 top;

    /// its row in the UI database (dbuiforms.dat; the menus' forms are plain UIForms, told apart only by it):
    /// GetFormID, both builds' engines
    [offset(0x180), found(c)]
    ui_form_id id;

    /// its layout (UILayoutUtility, 0x20 bytes): the left, right, top and bottom values (floats +0 .. +0xC), then their
    /// kinds (+0x10 .. +0x1C: 0 from the left / top edge, 1 the centre plus, 2 the centre minus, 3 from the right /
    /// bottom edge, 4 a fraction of the window, 5 relative) - open and relayout_form make the rectangle (bottom ..
    /// top) of it against the window (UILayoutUtility::CalculateRectangle). EEUIFError's: fractions 0.2885, 0.7129,
    /// 0.3412, 0.6589 - a box in the middle
    [offset(0x90), found(c)]
    block layout;

    /// its backgrounds (UIBackground*), sorted by their +0x38 (AddBackground; a background's constructor adds itself)
    [offset(0x38), found(c)]
    vector backgrounds;

    /// its manager (UIControl::GetRasterizer and GetScreenIndex read the rasterizer and the screen through it)
    [offset(0x104), found(c)]
    UIManager* manager;

    /// the help text's label (a UITextLabel; SetHelpTextLabel): SetMouseOverControl puts the control's get_help_string
    /// in it, UpdateHelpText shows it after help_delay - a popup at the mouse with use_tool_tips
    [offset(0x11C), found(c)]
    UIControl* help_label;

    /// what runs at its close and its open (UIEvent*)
    [offset(0x120), found(c)]
    UIEvent* close_event;

    [offset(0x124), found(c)]
    UIEvent* open_event;

    /// run by every copy_data - every frame of the interface while it is shown (SetFormUpdateEvent)
    [offset(0x158), found(c)]
    UIEvent* update_event;

    /// the size the UI database designed it for (dbuiforms +0xE8 / +0xEC; GetDesignedWidth / Height): its rows'
    /// rectangles and fonts are scaled from it to the window. A form made in code is 0 here: it scales itself
    /// (EEUIFError from game_window's height)
    [offset(0x184), found(c)]
    uint32 designed_width;

    [offset(0x188), found(c)]
    uint32 designed_height;

    /// ms the mouse rests on a control before its help text shows (SetHelpTextTimeDelay)
    [offset(0x18C), found(c)]
    uint32 help_delay;

    /// the help text as a popup at the mouse (SetUseToolTips), else in help_label where it stands
    [offset(0x198), found(c)]
    uint8 tool_tips_on;

    /// its texts drawn by GDI (the constructor's last argument; GetUseGDIForText) - else by glyph textures
    [offset(0x19B), found(c)]
    uint8 gdi_text;

    /// the code's constructor: thiscall(memory, controls_n, groups_n, UIManager*, id, gdi_text) - no row of the UI
    /// database: EEUIFError's (7, 1, manager, 0xFFFFFFFF, 1) in 0x1BC bytes of game_new, then its own vtable. Its
    /// controls and groups arrays as long as given (Init); never in the manager's forms (GetFormByID doesn't find it),
    /// shown by EEUserInterface.push. A database form makes its controls anew at each open and destroys them at each
    /// close, this one keeps those added to it
    [export("Low-Level Engine.dll", "??0UIForm@@QAE@KKPAVUIManager@@K_N@Z")]
    extern void* init(uint32 controls_n, uint32 groups_n, UIManager* manager, uint32 id, char8 gdi_text);

    [export("Low-Level Engine.dll", "?AddBackground@UIForm@@QAEXPAVUIBackground@@@Z")]
    extern void add_background(UIBackground* b);

    [export("Low-Level Engine.dll", "?RemoveBackground@UIForm@@QAEXPAVUIBackground@@@Z")]
    extern void remove_background(UIBackground* b);

    [export("Low-Level Engine.dll", "?SetFormUpdateEvent@UIForm@@QAEXPAVUIEvent@@@Z")]
    extern void set_form_update_event(UIEvent* e);

    /// the label help texts show in (a UITextLabel; the DLL's code is UITextLabel::SetAlignment's, folded: it writes
    /// the form's +0x11C)
    [export("Low-Level Engine.dll", "?SetHelpTextLabel@UIForm@@QAEXPAVUITextLabel@@@Z")]
    extern void set_help_text_label(UIControl* label);

    [export("Low-Level Engine.dll", "?SetHelpTextTimeDelay@UIForm@@QAEXK@Z")]
    extern void set_help_text_time_delay(uint32 ms);

    [export("Low-Level Engine.dll", "?SetUseToolTips@UIForm@@QAEX_N@Z")]
    extern void set_use_tool_tips(char8 on);

    // VIRTUAL FUNCTIONS (slot 0 the destructor)

    [slot(1)]
    extern void activate();

    [slot(2)]
    extern void add_ime_result_string(void* text);

    [slot(3)]
    extern int32 change_ime_composition_string(void* text, void* attributes, uint32 cursor);

    [slot(4)]
    extern int32 close_ime_composition_string();

    [slot(5)]
    extern void deactivate();

    /// a GERectangle
    [slot(6)]
    extern int32 draw_background(void* rect);

    [slot(7)]
    extern int32 open_ime_composition_string();

    /// the form laid out anew in rect (a GERectangle: the screen)
    [slot(8)]
    extern void relayout_form(void* rect);

    [slot(9)]
    extern void set_help_text_popup_location();

    [slot(10)]
    extern void update_information();

    [slot(11)]
    extern int32 update_keyboard();

    [slot(12)]
    extern int32 update_mouse();

    /// a typed key (its text, its flags)
    [slot(13)]
    extern int32 update_translated_key(char8* key, int16 flags);

    [slot(14)]
    extern void close();

    [slot(15)]
    extern int32 copy_data();

    [slot(16)]
    extern int32 draw_polygons();

    [slot(17)]
    extern int32 draw_text();

    /// the form opened (shown): where a form of the exe places what it builds itself (EEUIFScenarioEditor's lays out
    /// its panels, dll/game/api/editor_layout.h)
    [slot(18)]
    extern void open();

    [slot(19)]
    extern void set_rectangle(void* rect);
}

/// a group of a form's controls, Low-Level Engine.dll's UIEntityGroup: UIForm::UpdateMouseLocation goes through the
/// form's groups from the last, each one's controls from the first, the first one shown under the mouse taken
[c_type("ee_ui_group")]
unsafe struct UIEntityGroup
{
    /// its controls (a vector: the first, the end)
    [offset(0x4), found(c)]
    UIControl** controls;

    [offset(0x8), found(c)]
    UIControl** controls_end;

    /// not 0: the group hidden (its controls neither under the mouse nor drawn) - a form made in code has its group
    /// hidden (1, read 2026-12-10): ui_form_new shows it
    [offset(0x10), found(c)]
    uint32 hidden;
}

/// a control of a form, Low-Level Engine.dll's UIControl (UIEntity's): made from its row of dbuicontrols.dat - the
/// DLL's own kinds (UIButton, UITextLabel, UIEditBox, UIComboBox, a list box ...) or, for types 1000.., EEUIManager's
/// create_control. Its vtable is the DLL's; its slots by the DLL's export names (17 and 18 one empty function there:
/// by their order). Coordinates are floats in the form's design resolution (dbuiforms +0xE8 / +0xEC: 800x600 or
/// 1024x768), rectangles GERectangles, points GE2DPoints
[c_type("ee_ui_control")]
unsafe struct UIControl
{
    /// what set_display_mode set (UIControl::SetDisplayMode: 0 hides it)
    [offset(0x8), found(c)]
    uint32 mode_now;

    /// its place in the form, the GERectangle it was made with: bottom, left, right, top (the editor's panels put a
    /// control's next one below its bottom and right of its right, 0x58A70E; the units list's made as {y + h - 1, x,
    /// x + w - 1, y}, 0x5898C7)
    [offset(0x18), found(c)]
    float32 bottom;

    [offset(0x1C), found(c)]
    float32 left;

    [offset(0x20), found(c)]
    float32 right;

    [offset(0x24), found(c)]
    float32 top;

    /// the form it is in (UIControl::CaptureKeyboard captures it there)
    [offset(0x68), found(c)]
    UIForm* form;

    /// its index in its form (UIControl's constructor; the form's controls[index] is it - AddControl puts it there
    /// when that slot is empty -, SetRectangle and SetLocation mark its old place to be drawn again only then)
    [offset(0x7C), found(c)]
    uint32 index;

    /// its id (the constructor's second argument, UIButton's first; the game setup screen's 2680 ..): its form finds
    /// its group by it (UIForm::GetEntityGroupById - SetDisplayMode, SetLocation ask it)
    [offset(0x80), found(c)]
    uint32 id;

    /// its bevel's width in pixels, the constructor's last argument: DrawPolygons has DrawBorder draw it round the
    /// control, light at the top and left, dark at the bottom and right (the other way round while +0x78 is set: a
    /// button held down). A button's pictures go inside it. The game setup screen's Start and Cancel buttons: 2, no
    /// pictures (2026-11-27)
    [offset(0x88), found(c)]
    uint32 border;

    /// its bevel's way: 0 sunken (dark at the top and left - the constructor's, a label's, an edit box's), 1 raised (a
    /// button's until it is held down); CopyData copies it to +0x78, which DrawBorder reads
    [offset(0x74), found(c)]
    uint32 border_type;

    /// its kind, the constructor's first argument (UIBitmap 10, UIListBox 5)
    [offset(0x70), found(c)]
    uint32 kind;

    /// the resource string its help text is (SetStringTableID; UIControl's get_help_string reads it from the
    /// manager's resource file)
    [offset(0x8C), found(c)]
    uint32 help_string_id;

    /// frames it is still to be drawn in: its copy_data sets it to its manager's draw_frames, its draw_text counts it
    /// down; UIForm::CopyData puts it into the frame's controls_drawn while it is not 0
    [offset(0x84), found(c)]
    int32 draw_frames;

    /// to be drawn again: UIForm::CopyData adds a shown control's rectangle as dirty while it is set and calls its
    /// copy_data, which clears it unless always_dirty - the interface draws only what is dirty
    [offset(0x98), found(c)]
    uint8 dirty_now;

    /// drawn every frame (SetAlwaysDirty): for content that moves
    [offset(0x9E), found(c)]
    uint8 always_dirty_on;

    [export("Low-Level Engine.dll", "?SetAlwaysDirty@UIControl@@QAEX_N@Z")]
    extern void set_always_dirty(char8 on);

    [export("Low-Level Engine.dll", "?SetStringTableID@UIControl@@QAEXK@Z")]
    extern void set_string_table_id(uint32 id);

    /// the rasterizer it draws through: its form's manager's +0xA4
    [export("Low-Level Engine.dll", "?GetRasterizer@UIControl@@QBEPAVGERasterizer@@XZ")]
    extern DX7Rasterizer* get_rasterizer();

    /// the screen it draws on (the rasterizer's screen index): its form's manager's +0x11C
    [export("Low-Level Engine.dll", "?GetScreenIndex@UIControl@@QBEKXZ")]
    extern uint32 get_screen_index();

    /// UIControl's own DrawPolygons (what a derived control's draw_polygons calls first): its background (a GERhombus,
    /// the rasterizer's draw_rhombus) and draw_border
    [export("Low-Level Engine.dll", "?DrawPolygons@UIControl@@UAEJXZ")]
    extern int32 control_draw_polygons();

    // VIRTUAL FUNCTIONS (slot 0 the destructor)

    [slot(1)]
    extern void add_ime_result_string(void* text);

    [slot(2)]
    extern int32 change_ime_composition_string(void* text, void* attributes, uint32 cursor);

    /// a GEFont
    [slot(3)]
    extern void change_font(void* font);

    [slot(4)]
    extern int32 close_ime_composition_string();

    [slot(5)]
    extern int32 copy_data();

    [slot(6)]
    extern int32 draw_polygons();

    [slot(7)]
    extern int32 draw_text();

    /// its help text into a UWideString; 0: none
    [slot(8)]
    extern uint8 get_help_string(void* text);

    [slot(9)]
    extern uint8 get_ime_enabled();

    [slot(10)]
    extern uint8 get_tabable();

    [slot(11)]
    extern uint32 get_type();

    [slot(12)]
    extern void hide_control();

    [slot(13)]
    extern int32 mouse_l_button_down();

    [slot(14)]
    extern int32 mouse_l_button_up();

    [slot(15)]
    extern int32 mouse_l_button_double_pressed();

    /// a GE2DPoint
    [slot(16)]
    extern int32 mouse_move(void* at);

    [slot(17)]
    extern int32 mouse_r_button_down();

    [slot(18)]
    extern int32 mouse_r_button_up();

    [slot(19)]
    extern int32 mouse_wheel_turned(int32 amount);

    [slot(20)]
    extern int32 open_ime_composition_string();

    [slot(21)]
    extern void release_captured_keyboard();

    [slot(22)]
    extern void release_captured_mouse();

    /// a GEColor
    [slot(23)]
    extern void set_bg_color(void* color);

    [slot(24)]
    extern void set_bg_opacity(float32 opacity);

    /// to be drawn again
    [slot(25)]
    extern void set_dirty(uint8 dirty);

    /// shown, hidden ... (the DLL's display modes)
    [slot(26)]
    extern void set_display_mode(uint32 mode);

    /// its top left corner (a GE2DPoint)
    [slot(27)]
    extern void set_location(void* at);

    /// its place and size (a GERectangle)
    [slot(28)]
    extern void set_rectangle(void* rect);

    [slot(29)]
    extern void tabbed_to();

    [slot(30)]
    extern void tabbed_from();

    [slot(31)]
    extern int32 update_keyboard();

    [slot(32)]
    extern int32 update_translated_key(char8* key, int16 flags);

    [slot(33)]
    extern int32 draw_border(void* rect, uint32 flags);
}

/// a button, Low-Level Engine.dll's UIButton (its vtable the DLL's): the slots it adds. Its size: its constructor's
/// last field +0x102 (the editor's Create Map, a subclass, takes 0x108 with one of its own at +0x104)
[@base(typeof(UIControl)), size((ee)0x104, (aoc)0x104), c_type("ee_ui_button")]
unsafe struct UIButton
{
    /// its pictures, GEBitmaps (the constructor's: normal, focused, pressed - pressed the normal one without its
    /// own), CopyData takes the one of its state. The Cancel button's, given to a button the form did not load
    /// itself, drew white (2026-11-26)
    [offset(0xBC), found(c)]
    void* normal_bitmap;

    [offset(0xC0), found(c)]
    void* focused_bitmap;

    [offset(0xB8), found(c)]
    void* pressed_bitmap;

    /// its text (a GEText: SetText makes it with the font given; GetGEText), NULL none
    [offset(0xF8), found(c)]
    ee_ui_label_text* text;

    /// its text's colour while the mouse is on it (r, g, b floats at +0xE4 .. +0xEC; the engine's code is
    /// UIEditBox::SetCursorColor's, folded) - the message boxes' buttons have the brown 0.61, 0.46, 0 (EEUIFEBOK's
    /// constructor)
    [export("Low-Level Engine.dll", "?SetFocusedTextColor@UIButton@@QAEXABVGEColor@@@Z")]
    extern void set_focused_text_color(float32* rgb);

    [slot(34)]
    extern void button_down();

    [slot(35)]
    extern void button_up();

    [slot(36)]
    extern void mouse_over();
}

/// a button a right click presses too (Low-Level Engine.dll's, nothing of its own but the two mouse functions: a right
/// button released over it fires trigger_right_button_up - the diplomacy screen's tribute buttons, the setup screen's
/// colours)
[@base(typeof(UIButton)), size((ee)0x104, (aoc)0x104)]
unsafe struct UIDualButton
{
    /// as UIButton's constructor (iat_button_ctor)
    [export("Low-Level Engine.dll", "??0UIDualButton@@QAE@KPAVGEBitmap@@00ABVGERectangle@@PAVUIForm@@KK@Z")]
    extern void* init(uint32 id, void* normal, void* focused, void* pressed, void* rect, UIForm* form, uint32 index, uint32 border);
}

/// the game's dialog made in code (EEUIFError, 0x1BC bytes: the error and OK / Cancel boxes) - the pattern of a form of
/// the mod's own: UIForm.init (7 controls, 1 group, no row), its layout fractions, an EEUIBGenericBackground, its
/// texts and buttons; shown by EEUserInterface.push, its OK (EEUIFEBOK) pops it, its close posts dialog_closed
[@base(typeof(UIForm)), size((ee)0x1BC, (aoc)0x1BC), c_type("ee_ui_dialog"), vtable((ee)0x008346C4, (aoc)0x0084A770)]
unsafe struct EEUIFError
{
    /// its buttons: one pressed (+0x10C on the first, +0x110 on the others) gives its result (their +0x104, +0x108)
    [offset(0x1A0), found(c)]
    UIButton* button_ok;

    [offset(0x1A4), found(c)]
    UIButton* button_2;

    [offset(0x1A8), found(c)]
    UIButton* button_3;

    /// thiscall(memory of game_new(0x1BC), UIManager*): UIForm.init(7, 1, manager, 0xFFFFFFFF, 1), its vtable, its
    /// texts' font CreateClosestFont(0x1C, the window's height x a factor)
    [address((ee)0x0064AAB7, (aoc)0x00660FFB)]
    extern void* init(UIManager* manager);

    /// its result to its caller: dialog_closed(this, result of the pressed button), then UIForm's close
    [address((ee)0x0064B708, (aoc)0x00661C4C), overrides(typeof(UIForm))]
    extern void close();
}

/// EEUIFError's OK button: its button_up sets +0x10C, UIButton's ButtonUp, then EEUserInterface.pop(0)
[@base(typeof(UIButton)), c_type("ee_ui_dialog_ok"), vtable((ee)0x00834594, (aoc)0x0084A640)]
unsafe struct EEUIFEBOK
{
    [address((ee)0x0064A95A, (aoc)0x00660E9E), overrides(typeof(UIButton))]
    extern void button_up();
}

/// a form's background, Low-Level Engine.dll's UIBackground (dbuiback.dat's rows; EEUIManager's create_background
/// makes the exe's of type 0x65)
[c_type("ee_ui_background")]
unsafe struct UIBackground
{
    /// its layout (a UILayoutUtility, 0x20 bytes, the form's layout's kinds - spec UIForm.layout), the constructor's
    /// copy: open and relayout_background make its rectangle of it against the window
    [offset(0x4), found(c)]
    block layout;

    /// its rectangle (a GERectangle: bottom, left, right, top - window pixels), made of the layout at open and
    /// relayout_background (UILayoutUtility::CalculateRectangle); the form draws it where a dirty rectangle meets it
    [offset(0x24), found(c)]
    float32 bottom;

    [offset(0x28), found(c)]
    float32 left;

    [offset(0x2C), found(c)]
    float32 right;

    [offset(0x30), found(c)]
    float32 top;

    [slot(1)]
    extern void close();

    [slot(2)]
    extern void open();

    [slot(3)]
    extern void relayout_background();

    /// draws its part in rect (a GERectangle, a dirty rectangle of the form's: UIForm::DrawBackground gives it to every
    /// visible background it meets, not cut to the background's own)
    [slot(5)]
    extern int32 draw_background(void* rect);
}

/// what a control or a form does, Low-Level Engine.dll's UIEvent (a UReferenceCounter: vtable, refcount, 0): the
/// DLL runs a control's events when it is used (a button pressed), a form's when it opens or closes; the exe's are
/// made by EEUIManager's event creators from their id (ui_events.cs)
[size(0xC), c_type("ee_ui_event")]
unsafe struct UIEvent
{
    /// thiscall(event, the form, ?), ret 8 in both builds: what the event does (the single-player menu's buttons
    /// read the form: dll/engine/playername.c); slot 0 the destructor
    [slot(1)]
    extern uint32 execute(UIForm* form, uint32 arg);

    [slot(2)]
    extern int32 initialize_event();

    [slot(3)]
    extern int32 uninitialize_event();
}

/// the UI's manager, Low-Level Engine.dll's UIManager: the forms (by id: UIManager::GetFormByID, the stack of open
/// ones: Push / Pop / SwapForm - ui_imports.cs), the UI database. Its slots by the DLL's export names
[c_type("ee_uim")]
unsafe struct UIManager
{
    /// the interface's lock (a TSCriticalSection*, its CRITICAL_SECTION at +0): EEGraphics.update_objects holds it
    /// across the render objects' update (0x4FED8C, AoC 0x50989F), the game's main thread over its input - the
    /// world's write lock taken inside it
    [offset(0x4), found(c)]
    void* @lock;

    /// its second lock, the drawing's (a TSCriticalSection*): Push and Pop take both; the interface's update and draw
    /// (EEROUserInterface) this one - a control's draw reads what its copy_data took, not the game
    [offset(0x8), found(c)]
    void* draw_lock;

    /// the stack of open forms (UIForm*; Push onto it, Pop off it - only the top one gets the keyboard and the mouse)
    /// and the forms shown (those the forms above don't cover: RemoveClippedForms)
    [offset(0x2C), found(c)]
    vector stack;

    [offset(0x4C), found(c)]
    vector shown;

    /// the rasterizer and the screen the interface draws on (UIControl::GetRasterizer, GetScreenIndex)
    [offset(0xA4), found(c)]
    DX7Rasterizer* rasterizer;

    [offset(0x11C), found(c)]
    uint32 screen;

    /// the scroll bars' pictures, 20 x 20 cells of textures\UIControls its constructor cuts (0x10078EE4): the arrows
    /// down and up, normal and pressed (UIScrollBar's constructor gives its top button the up pair, its bottom one
    /// the down pair, 0x1007A04E), and the ball UISlider draws on its track (its constructor scales a copy to the
    /// bar's width: create_bitmap_for_scaled_control). Both builds' DLLs (AoC's decompilation the same fields)
    [offset(0xB8), found(c)]
    GEBitmap* sb_down_normal;

    [offset(0xBC), found(c)]
    GEBitmap* sb_down_pressed;

    [offset(0xD0), found(c)]
    GEBitmap* sb_up_normal;

    [offset(0xD4), found(c)]
    GEBitmap* sb_up_pressed;

    [offset(0xD8), found(c)]
    GEBitmap* drag_bar;

    /// the check boxes' pictures, cells of the same texture with their own bevel (UICheckBox::SetChecked gives its button
    /// the pair of its state; the pressed ones at +0xE0, +0xE8). The same in both builds' DLLs. The third pair, a red X
    /// (+0xEC, pressed +0xF0), is UITriStateCheckBox's state 2 (SetCheckState, 0x1007DADA)
    [offset(0xDC), found(c)]
    GEBitmap* check_box_off;

    [offset(0xE4), found(c)]
    GEBitmap* check_box_on;

    [offset(0xF0), found(c)]
    GEBitmap* check_box_not_pressed;

    /// a new picture of bitmap's part of its texture, its scale bitmap's times rect's size / 20 (the UI's pictures are
    /// 20 x 20 cells): a control's picture at the control's size (rect a GERectangle: bottom, left, right, top)
    [export("Low-Level Engine.dll", "?CreateBitmapForScaledControl@UIManager@@QAEPAVGEBitmap@@PAV2@ABVGERectangle@@@Z")]
    extern GEBitmap* create_bitmap_for_scaled_control(GEBitmap* bitmap, void* rect);

    /// each shown form's clip rectangles made anew (its vector at +0x7C): the rectangles (UIForm +0xC0) of the forms
    /// shown above it, which UIForm::DrawClippedText leaves out of its texts - a text under a form above is not drawn,
    /// its polygons are. Push, Pop, SwapForm and RelayoutAllForms call it; a form's rectangle changed meanwhile keeps
    /// the old clipping until it is called. Private, exported (both builds' engines: 0x10078C07, AoC 0x1007B147)
    [export("Low-Level Engine.dll", "?ResetClippedForms@UIManager@@AAEXXZ")]
    extern void reset_clipped_forms();

    /// the frames a change is drawn in (a control's draw_frames: one per buffer the screen flips through)
    [offset(0x118), found(c)]
    uint32 draw_frames;

    /// the third value of the texture description its textures are loaded with (UIManager::LoadTexture: {1, 0, it, 0,
    /// then the bytes 0, 0, 1, 1} to GETextureManager.load_texture) - EEUIFError's gold panel takes the same
    [offset(0x120), found(c)]
    uint32 texture_desc_value;

    [slot(1)]
    extern int32 change_ime_candidate_window(void* list);

    [slot(2)]
    extern int32 change_ime_composition_string(void* text, void* attributes, uint32 cursor);

    [slot(3)]
    extern int32 close_ime_candidate_window();

    [slot(4)]
    extern int32 close_ime_composition_string();

    /// a background of a type the DLL doesn't know (its row of dbuiback.dat); the DLL's: none
    [slot(5)]
    extern UIBackground* create_user_defined_background(void* row);

    /// a control of a type the DLL doesn't know (its row of dbuicontrols.dat); the DLL's: none
    [slot(6)]
    extern UIControl* create_user_defined_control(void* row);

    /// a form from its row of dbuiforms.dat (a UIDbDataForms)
    [slot(7)]
    extern UIForm* create_form(void* row);

    [slot(8)]
    extern int32 open_ime_candidate_window();

    [slot(9)]
    extern int32 open_ime_composition_string();

    /// a GE2DPoint: the mouse
    [slot(10)]
    extern int32 update_ui(void* mouse);

    [slot(11)]
    extern int32 update_keyboard();

    [slot(12)]
    extern int32 update_mouse(void* mouse);
}

/// the game's UI manager, [game.ui_manager] (an object there, not a pointer): the DLL's UIManager with the exe's
/// forms, controls and event creators
[@base(typeof(UIManager)), vtable((ee)0x00834DE4, (aoc)0x0084AE90)]
unsafe struct EEUIManager
{
    /// the event creators (ui.event_creators), a list of cdecl(form, id) -> UIEvent* or 0: the constructor pushes
    /// each (0x65DD92 onto +0x1C, both builds)
    [offset(0x1C), found(c)]
    vector event_creators;

    /// its constructor: the DLL's UIManager with the sound manager and the resources, then the event creators
    [address((ee)0x00659CDD, (aoc)0x00671319)]
    extern void* init(uint32 p1, uint32 p2, uint32 p3);

    // VIRTUAL FUNCTIONS

    /// type 0x65 (row +0x68): an EEUIBGenericBackground of the form +0x64
    [address((ee)0x0065BE8F, (aoc)0x00674564), overrides(typeof(UIManager))]
    extern UIBackground* create_user_defined_background(void* row);

    /// by the row's type (+0x110; its form +0x108): 1000 EEUIFMGStatusButton, 1001 EEUIMiniMap, 1003 EEUIFMGErrorLog,
    /// 1004 EEUIFMGStatusBar, 1005 EEUIFMGAttribute, 1007 EEUICSelectUnits, 1008 EEUICCommandUnits, 1009 EEUICPortrait,
    /// 1010 EEUICChatLine, 1011 EECBUIListBox, 1013 EEUICWonNetStatBox, 1014 EEUICUnitIconBar, 1015 EEUIBSavedGroup,
    /// 1016 EEUIPGSLineGraph, 1017 EEUICPing, 1018 EEUICWonNetRoomsBox, 1019 EEUICWonNetGamesBox
    [address((ee)0x0065BF72, (aoc)0x00674647), overrides(typeof(UIManager))]
    extern UIControl* create_user_defined_control(void* row);

    /// form 11 (row +0xCC) an EEUIFMainGame (0x64C8B0), every other the DLL's
    [address((ee)0x0065C5B3, (aoc)0x00674C94), overrides(typeof(UIManager))]
    extern UIForm* create_form(void* row);

    [address((ee)0x0065C99D, (aoc)0x006750A9), overrides(typeof(UIManager))]
    extern int32 update_keyboard();

    [address((ee)0x0065CA9F, (aoc)0x006751AB), overrides(typeof(UIManager))]
    extern int32 update_mouse(void* mouse);
}

/// the save-game action (EEASaveGame)
[c_type("ee_save_action"), vtable((ee)0x00825084, (aoc)0x00839060)]
unsafe struct EEASaveGame
{
    [address((ee)0x00404FA1, (aoc)0x00404613)]
    extern void* init(ustring* path, int32 flag, ustring dir);
}

/// the multiplayer menu's host or join action (EEAJoinOrHostAGame, 0x38 bytes): its Execute (slot 1, 0x402BB8) checks
/// the player's name (+0x10) and the game's (+0x24: no control characters, ' " \ @, no space first, last or twice -
/// else an error box), makes [game.server] - host (mode 0): an EEServer that publishes the game; join by address
/// (mode 2): an EEClient that connects to the address in +0x24 - and opens the game setup screen (0x1A). The
/// command line's -hostgame / -joinbyip queue one too (parse_cmdline 0x5227E4 / 0x52290D), but then replace the
/// server they made with another client: the game hangs in the menus
[c_type("ee_join_action"), vtable((ee)0x00824C34, (aoc)0x00838C08)]
unsafe struct EEAJoinOrHostAGame
{
    /// EEAJoinOrHostAGame(mode, player name, game name or address) - both UWideStrings, copied
    [address((ee)0x00402B1E, (aoc)0x00402086)]
    extern void init(int32 mode, wstring* player, wstring* game);

    /// 0 host, 1 join a detected game, 2 / 3 join by address, 4 host (another kind of server)
    [offset(0xC), found(c)]
    int32 mode;
}

/// the centre-the-camera action (EEACenterCamera)
[c_type("ee_center_camera"), vtable((ee)0x0082D2F0, (aoc)0x00842BA0)]
unsafe struct EEACenterCamera
{
    /// EEACenterCamera ctor (0x1C bytes)
    [address((ee)0x00560179, (aoc)0x0056FAD4)]
    extern void* init();

    /// thiscall (tile x, tile y): set target + queue (only if tile valid)
    [address((ee)0x00401F3E, (aoc)0x00401EE0)]
    extern void set(int32 x, int32 y);
}

/// the cheat codes' parser, [game.cheat_parser] (EECheatCodes)
[c_type("ee_cheat_codes"), vtable((ee)0x0082C744, (aoc)0x00841EE4)]
unsafe struct EECheatCodes
{
    /// thiscall([game.cheat_parser], UWideString *, int *code, int *arg)
    [address((ee)0x00520A17, (aoc)0x0052B5D6)]
    extern void parse(void* wtext, int32* code, int32* arg);
}

/// the graphical effects (a command's circles), [ui.gfx_effects]: handle -> effect (EEEffectManager)
[c_type("ee_effect_mgr"), vtable((ee)0x0082C164, (aoc)0x008411C0)]
unsafe struct EEEffectManager
{
    /// thiscall([ui.gfx_effects], unit or 0, float pos[3], kind, int *handle, 0): a graphical effect added (0: done)
    [address((ee)0x004FB6D4, (aoc)0x00506038)]
    // EEAMouseClick::vf3's gfx_add: the command's circle
    [call_site("click_mark", (ee)0x00404A26, (aoc)0x0040416B)]
    extern int32 add(void* on, float32* pos, void* kind, int32* handle, int32 arg);

    /// thiscall([ui.gfx_effects], handle): NULL gone
    [address((ee)0x004FBE3E, (aoc)0x00506852)]
    extern ee_gfx* get(int32 handle);

    /// thiscall([ui.gfx_effects], handle)
    [address((ee)0x004FBEB2, (aoc)0x005068C6)]
    extern int32 remove(int32 handle);

    /// thiscall([ui.gfx_effects], unit, effect, int *handle or 0, keeps the unit (a bool, pushed as a dword), tag point,
    /// goal index): an effect on a unit - each step it reads the unit's matrix itself (its complex unit's +0x130); none
    /// (0) when the effect's detail (+0x80) is above the setting's ([0x91941C])
    [address((ee)0x004FAE07, (aoc)0x0050562C)]
    // a crashing airplane's and helicopter's death effect (the unit type's impact_gfx) on reaching the ground, in their
    // physics models' crash steps (EEPMAirplane 0x54B540, EEPMHelicopter 0x54CC8C: vf12), each step it is under the
    // ground's height
    [call_site("air_crash_effect", (ee)0x0054B9FA, (aoc)0x00558165)]
    [call_site("heli_crash_effect", (ee)0x0054D11A, (aoc)0x00559992)]
    // the same death effect as a unit is taken off the map (EEUnit::vf24, EE 0x616C31, AoC 0x62975A: with its death
    // sound, when not taken off quietly) - a crashed helicopter's where the game's copy reaches the ground (rot time 0)
    [call_site("unit_remove_effect", (ee)0x00616CC7, (aoc)0x006297ED)]
    extern int32 add_on_unit(EEUnit* unit, void* effect, int32* handle, int32 keeps_unit, int32 tag_point, int32 goal);

    /// thiscall([ui.gfx_effects], float pos[3], effect, int *handle or 0): an effect at a place (the same detail gate)
    [address((ee)0x004FB842, (aoc)0x005061E9)]
    // the same steps' splash (the unit type's ground_gfx) where the crashing aircraft comes down through z 0 over a tile
    // under the water (pos: x, y, 0)
    [call_site("air_crash_splash", (ee)0x0054B954, (aoc)0x0055811C)]
    [call_site("heli_crash_splash", (ee)0x0054D07A, (aoc)0x005598F5)]
    extern int32 add_at(float32* pos, void* effect, int32* handle);

    /// thiscall([ui.gfx_effects]): every effect's step (its vf +0x4C; 7 ends it), the goal markers first, the ended ones
    /// destroyed - what an effect on a unit reads of it, it reads here (the unit's matrix: the damage smoke's puffs,
    /// the fire, the trails)
    [address((ee)0x004FC94E, (aoc)0x00507450)]
    // EEPhysics::step's (0x546C63): the simulation's step of the effects
    [call_site("effects_step", (ee)0x00546D76, (aoc)0x0055322A)]
    extern void step();
}

/// ui's data of the game, places in its code and numbers
static unsafe class ui
{
    /// the tint of the game's dialogs' gold panel (EEUIFError's EEUIBGenericBackground: its rgb), three floats - 0.91,
    /// 0.85, 0.73, set by a static initializer (EE 0x64A815)
    [address((ee)0x009425B8, (aoc)0x00964598)]
    static block dialog_tint;

    /// THE DIPLOMACY SCREEN (form 27, dbuiforms: 1024 x 768, 200 control slots, 1 group, tool tips on; its background
    /// dbuiback row 18 "textures\EEGenericBack"): 188 controls - 0 its title (string 11003 "Alliances & Tributes", font
    /// 18), 1 .. 5 the columns' titles (Chat, the name, the civilization, "Disposition", "Ally"), 6 .. 10 the
    /// resources' icons, 11 .. 18 the local player's line (11 its status, 12 its name, 13 its civilization, 14 .. 18 its
    /// stock of food, wood, stone, gold, iron as numbers), from 19 a row per other player (ds_row_first, ds_row
    /// controls each, 15 rows: the players by index, the local one left out), 184 OK, 185 Clear Tributes, 186 Cancel,
    /// 187 the help line. A row: +0 its status (a UIBitmap of textures\Network: its cell normal, no connection, out,
    /// lost), +1 the chat box (UICheckBox), +2 the name, +3 the civilization (UITextLabels in the player's colour), +4
    /// its stance towards you (0x7349 "Friendly" / 0x734A "Hostile"), +5 your Allied box, +6 .. +10 the tribute
    /// buttons (UIDualButtons, the amount their text: a left click +100, +500 with Shift, a right click as much less)
    [value(19)]
    static uint32 ds_row_first;

    [value(11)]
    static uint32 ds_row;

    /// in a row: the civilization's label
    [value(3)]
    static uint32 ds_row_civ;

    /// the first control past the rows (OK)
    [value(184)]
    static uint32 ds_rows_end;

    /// the graphical effects (a command's circles): handle -> effect
    [address((ee)0x00918E1C, (aoc)0x0093185C)]
    static EEEffectManager* gfx_effects;

    /// the command circle's texture (64 x 64, ARGB 4444: a bevelled white ring, the circle's colour tints it):
    /// EEE3DCommandConfirmation::vf4 (EE 0x4E2B9C, AoC 0x4EA201) gives its model's material this one for most circles
    /// (the one before it, the same picture, for others; the one after it, a crosshair of 3 frames, for its kind 3) and
    /// turns the model by the camera's angle less 45 degrees - loaded with the game, there in the scenario editor too
    [address((ee)0x00912D34, (aoc)0x009294E4)]
    static GETexture* circle_texture;

    /// UIEditBox::GetText
    [import_slot("Low-Level Engine.dll", "?GetText@UIEditBox@@QBEPBDK@Z")]
    [address((ee)0x00823328, (aoc)0x00837EE0)]
    static block iat_edit_get_text;

    /// UIEditBox::UIEditBox(id, GEFont *, K, bool, const GERectangle &, UIForm *, the form's control index, K, bool,
    /// bool) - the first K the most characters of a single line, the first bool a filter of what is typed, the bool
    /// after the second K multi-line (else Enter adds no line: the engine's +0x1D7, ProcessEnterKey) - the trigger
    /// screen's (0x57ED81): (id, ui.font_edit, 5, 0, rect, form, index, 2, 1, 0) into 0x1E0 bytes,
    /// then the exe's vtable (UIEditBox's)
    [import_slot("Low-Level Engine.dll", "??0UIEditBox@@QAE@KPAVGEFont@@K_NABVGERectangle@@PAVUIForm@@KK11@Z")]
    [address((ee)0x00823D48, (aoc)0x00837D4C)]
    static block iat_edit_ctor;

    /// UIEditBox::UpdateKeyboard - the slot every edit box's vtable of the exe reaches (the vtables' slot 31 a jmp
    /// through it: the trigger screen's boxes, the chat line, the mod's): a form calls it for the box that has the
    /// keyboard
    [import_slot("Low-Level Engine.dll", "?UpdateKeyboard@UIEditBox@@UAEJXZ")]
    [address((ee)0x00823C50, (aoc)0x00837C4C)]
    static block iat_edit_keyboard;

    /// UICheckBox::UICheckBox(id, const UWideString &, GEFont *, const GERectangle &, UIForm *, the form's control
    /// index, K, bool) - the editor's (0x56575B): (id, text, ui.font_label, rect, form, index, 0, 0) into 0x10C bytes,
    /// then the exe's vtable (UICheckBox's)
    [import_slot("Low-Level Engine.dll", "??0UICheckBox@@QAE@KABVUWideString@@PAVGEFont@@ABVGERectangle@@PAVUIForm@@KK_N@Z")]
    [address((ee)0x00823E58, (aoc)0x00837E60)]
    static block iat_check_box_ctor;

    /// UITextLabel::UITextLabel(text, GEFont *, id, GERectangle &, UIForm *, K, the form's control index, K) - the
    /// terrain panel's titles (0x59B710): (text, font, id, rect, form, 0, index, 0) into 0x124 bytes, then the exe's vtable
    [import_slot("Low-Level Engine.dll", "??0UITextLabel@@QAE@ABVUWideString@@PAVGEFont@@KABVGERectangle@@PAVUIForm@@KKK@Z")]
    [address((ee)0x00823D50, (aoc)0x008385C0)]
    static block iat_text_label_ctor;

    /// UIComboBox::UIComboBox(id, K, a vector of UWideString by value, GEFont *, GERectangle &, K, UIForm *, the form's
    /// control index, K, K) - the map panel's (0x59198C): (id, 1, lines, font, rect, 300, form, index, 255, 0) into 0xE0
    /// bytes, then the exe's vtable. 300: as far as its list opens
    [import_slot("Low-Level Engine.dll", "??0UIComboBox@@QAE@KKV?$vector@VUWideString@@V?$allocator@VUWideString@@@std@@@std@@PAVGEFont@@ABVGERectangle@@KPAVUIForm@@KKK@Z")]
    [address((ee)0x00823E14, (aoc)0x00837E1C)]
    static block iat_combo_box_ctor;

    /// UIButton::UIButton(id, normal, focused, pressed GEBitmap *, const GERectangle &, UIForm *, the form's control
    /// index, K) - its pictures' inset (the last K: their rectangle the button's that many pixels in; the engine's
    /// 0x64D16). The editor's Create Map (0x59198C) into 0x108 bytes, then its own vtable
    [import_slot("Low-Level Engine.dll", "??0UIButton@@QAE@KPAVGEBitmap@@00ABVGERectangle@@PAVUIForm@@KK@Z")]
    [address((ee)0x00823D3C, (aoc)0x00837D3C)]
    static block iat_button_ctor;

    /// a control's trigger codes (UIControl::FireTriggerEvent's; SetTriggerEvent hangs an event on one): a list's
    /// selection changed (UIListBox::ChangeSelectionIndex - the setup screen's lists' events) ...
    [value(0x3EB)]
    static uint32 trigger_select;

    /// ... a button released over itself (UIButton::MouseLButtonUp - the setup screen's buttons' events)
    [value(0x3F0)]
    static uint32 trigger_button_up;

    /// ... the right button released over a UIDualButton (its MouseRButtonUp; the setup screen's colour goes back by it)
    [value(0x3F6)]
    static uint32 trigger_right_button_up;

    /// the font of the scenario editor's check boxes and radio buttons
    [address((ee)0x009197B8, (aoc)0x00931934)]
    static void* font_label;

    /// the font of the scenario editor's lists and edit boxes (the units list, the trigger screen's edit boxes)
    [address((ee)0x009197B4, (aoc)0x00931930)]
    static void* font_edit;

    /// the font of the scenario editor's pages (Arial 14: the instructions' captions, lists and buttons; made at the
    /// game's start with 8, 9, 10, 12, 16, 18 ..., 0x53792F)
    [address((ee)0x009197BC, (aoc)0x00931938)]
    static void* font_page;

    /// ... and of their headings (Arial 18: the player page's two columns', 0x567346)
    [address((ee)0x009197C4, (aoc)0x00931940)]
    static void* font_page_heading;

    /// UIEditBox's vtable (the exe's): its slots, 0..35
    [value(36)]
    static uint32 edit_box_slots;

    /// the font kind of the main group's numbers: UIFontTable::CreateClosestFont's first argument there (0x64AB39,
    /// AoC 0x66107D); the unit cards' numbers take it too (engine/cards.c)
    [value(0x1C)]
    static uint32 font_numbers;

    /// the font kind of the screens' titles (dbuifonts row 18, Times New Roman: the diplomacy screen's "Alliances &
    /// Tributes", its control 0)
    [value(18)]
    static uint32 font_title;

    /// UIForm::AddHotKey(key, 3 masks, 4 events, K, bool)
    [import_slot("Low-Level Engine.dll", "?AddHotKey@UIForm@@QAEXKKKKPAVUIEvent@@000K_N@Z")]
    [address((ee)0x00824048, (aoc)0x00837BE0)]
    static block iat_uiform_add_hotkey;

    /// the UI manager's current form
    [import_slot("Low-Level Engine.dll", "?GetCurrentForm@UIManager@@QBEPAVUIForm@@XZ")]
    [address((ee)0x00823D60, (aoc)0x00837B44)]
    static block iat_uim_form;

    /// operand of push 0x19 (timer period in ms)
    [address((ee)0x004050C2, (aoc)0x00404734)]
    static code site_scroll_timer;

    /// camera_action_init
    [value(28)]
    static uint32 size_camera_action;

    /// EEUIEKeyboardScroll: vtable, refcount, 0, direction
    [value(16)]
    static uint32 size_key_scroll;

    /// ui.vt_scroll: Execute
    [value(1)]
    static uint32 slot_scroll_execute;

    /// ui.sp_vtables: a button's handler
    [value(1)]
    static uint32 slot_sp_button;

    /// their slot 1
    [address((ee)0x005D80D5, (aoc)0x005E8A41)]
    [address((ee)0x005D812B, (aoc)0x005E8B10)]
    [address((ee)0x00628E89, (aoc)0x0067CF38)]
    [address((ee)0x005D8156, (aoc)0x005E8B44)]
    [address((ee)0x005D88C0, (aoc)0x005E8B68)]
    [address((ee)0x005D817A, (aoc)0x005E8B86)]
    static code sp_fns;

    /// the single player screens' vtables (playername.c)
    [address((ee)0x00835740, (aoc)0x0084B814)]
    [address((ee)0x00835754, (aoc)0x0084B828)]
    [address((ee)0x00835768, (aoc)0x0084B83C)]
    [address((ee)0x00835560, (aoc)0x0084B65C)]
    [address((ee)0x0083577C, (aoc)0x0084B850)]
    [address((ee)0x00835790, (aoc)0x0084B864)]
    static vftable sp_vtables;

    [address((ee)0x00825098, (aoc)0x0083907C)]
    static vftable vt_scroll;

    /// the UI manager's event creators (EEUIManager.event_creators), in its constructor's order (the fourth twice):
    /// cdecl(form, id) -> the UIEvent of a control event id they know (dbuicontrolevents.dat's rows, 0..251), else 0.
    /// Which makes which: each event's comment in ui_events.cs (scripts/re/ui_classes.py --events runs them for every
    /// id) - 0x65A1A5 the forms' open and close (1..10), 0x65A46D save and load (11..20), 0x65AF3A the game screen's
    /// buttons (22..27, 138..143, 241..249 ...), 0x65B496 the main menu (28..33), 0x65BCBD the single-player menu
    /// (35..40), 0x65B7DA the post-game summary (144..184) ...
    [address((ee)0x0065A9E6, (aoc)0x006726B3)]
    [address((ee)0x0065ABE0, (aoc)0x00672AB1)]
    [address((ee)0x0065AC0D, (aoc)0x00672ADE)]
    [address((ee)0x00659F31, (aoc)0x00671598)]
    [address((ee)0x0065A46D, (aoc)0x00671F5D)]
    [address((ee)0x0065AF3A, (aoc)0x00672DE6)]
    [address((ee)0x0065B496, (aoc)0x006734C5)]
    [address((ee)0x0065B684, (aoc)0x00673836)]
    [address((ee)0x0065B7DA, (aoc)0x00673A89)]
    [address((ee)0x0065BA24, (aoc)0x00673EAC)]
    [address((ee)0x0065BBE6, (aoc)0x0067406E)]
    [address((ee)0x0065BCBD, (aoc)0x00674200)]
    [address((ee)0x0065BDB8, (aoc)0x006743D2)]
    [address((ee)0x00659F31, (aoc)0x00671598)]
    [address((ee)0x0065C5EE, (aoc)0x00674CCF)]
    [address((ee)0x0065A81E, (aoc)0x006724EB)]
    [address((ee)0x0065A1A5, (aoc)0x00671A10)]
    static code event_creators;
}

/// the game's functions ui.c wraps, by the names the C side gives them
[c_prefix("")]
static unsafe class ui_functions
{
    /// UIFontTable::GetFont(id): a font of the UI database (dbuifonts.dat's row) at its own size - CreateClosestFont
    /// (ui_imports) takes the nearest size to pixels instead, scaled by the screen's DPI
    [export("Low-Level Engine.dll", "?GetFont@UIFontTable@@SAPAVGEFont@@K@Z"), cdecl]
    static extern GEFont* font_table_get_font(uint32 id);

    [address((ee)0x00526B85, (aoc)0x005318BD), cdecl]
    [call_site("player_color", (ee)0x005262E4, (aoc)0x00531057)]
    static extern void* game_color_rgb(uint32 idx);

    /// a graphical effect's record by its id (enum gfx_kind)
    [address((ee)0x00404C83, (aoc)0x0040432F), cdecl]
    static extern void* gfx_kind_game(uint32 p1);

    /// cdecl(group, 0, owner (a player's +0x45C), how (0xBB: a GFX_ORDER_ON circle at each unit's goal), 0): a
    /// command's circles
    [address((ee)0x004B12A2, (aoc)0x004B86CD), cdecl]
    // the group's unload order (0x5DB641): order_marks
    [call_site("unload_marks", (ee)0x005DCDBD, (aoc)0x005ED592)]
    static extern void order_marks(void* grp, void* on, int32 owner, int32 how, uint32 goal);

}
