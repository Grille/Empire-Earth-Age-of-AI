/// game's data of the game, places in its code and numbers
static unsafe class game
{
    /// a player's PC changed (its msg_id; cdecl(world player id, msg_id, player index, ?)): when it is this PC, this PC's
    /// player set, the minimap's player and rebuild, its paint_done, the view table refilled (view_sight_copy), the tech
    /// tree's ui_refresh(1), the window told (0x661B3F) - the steps godmode's switch takes (engine/godmode.c)
    [address((ee)0x0053153E, (aoc)0x0053C5AD)]
    static code local_player_switch;

    [address((ee)0x004F80A4, (aoc)0x0050232D)]
    static code call_damage_points;

    /// the unit behaviours (stances)
    [address((ee)0x008D2044, (aoc)0x008E8744)]
    static block behaviour_table;

    /// EECameraControl; +0x78/+0x7C/+0x80 look-at x/y/z (tiles), +0xE0 zoom
    [address((ee)0x00918CD0, (aoc)0x00931710)]
    static EECameraControl camera;

    /// byte: the camera's step (0x51EE75, AoC 0x529A34) makes a fixed view instead of the camera's transformation from
    /// its blend (45 degrees, 40 up) while it is set - not seen set in play
    [address((ee)0x00919461, (aoc)0x009308E2), guess]
    static block camera_fixed;

    /// float in .rdata: the eye's distance from the look-at at zoom 1 in the normal view, -20.5 (read in the camera's move
    /// 0x51DDD7, AoC 0x528996: the distance = (it - 0.1) x zoom + 0.1; view 3 and a cinematic take -42 instead)
    [address((ee)0x0082C700, (aoc)0x00841EA0)]
    static block camera_eye_far;

    /// float in .rdata: 10, the reach in tiles within which the camera's move (0x51E2E6 and 0x51D5AF it calls, AoC 0x528EA5 /
    /// 0x52816E) puts the look-at on the ground, 0.4 (0x82C6D4) above it - the eye's offset from the look-at no longer than
    /// it; further out the look-at keeps its height (4 reads, all in those two)
    [address((ee)0x0082C6D8, (aoc)0x00841E78)]
    static block camera_lift_reach;

    /// float in .rdata: the far depth of the normal view, 35 (0x51CE31, AoC 0x527BC7, every camera step; view 3 and a
    /// cinematic take 58 instead)
    [address((ee)0x0082C704, (aoc)0x00841EA4)]
    static block camera_far;

    /// float: the field of view in radians, given to the map's viewport at every camera step (0x51EE75 calls
    /// GEViewport::SetFieldOfView with it, AoC 0x529A34), 0.5236
    [address((ee)0x0091328C, (aoc)0x00929A34)]
    static block camera_fov;

    /// float: the camera's pitch in radians at zoom 1, -0.6109 (the second of the two the camera's orientation is made from)
    [address((ee)0x009183C8, (aoc)0x00930E08)]
    static block camera_pitch;

    /// the address operand of a fld in 0x515611 (AoC's the same place): a fixed -30 degrees (camera_tilt_was); dreXmod's
    /// camera points it at camera_pitch
    [address((ee)0x0051568B, (aoc)0x0051FCDC)]
    static code site_camera_tilt;

    [value((ee)0x0082C5C4, (aoc)0x00841D60)]
    static uint32 camera_tilt_was;

    [address((ee)0x00918E9A, (aoc)0x009318DA)]
    static block cheats_on;

    /// byte: a cinematic runs - set at its start (0x5A1CDA, which keeps scroll_speed), cleared at its end (0x5A1C33)
    [address((ee)0x00918EA0, (aoc)0x009318E0), guess]
    static block cinematic;

    [address((ee)0x00919858, (aoc)0x009319D4)]
    static EECheatCodes* cheat_parser;

    /// the player colour table (vector begin, end)
    [address((ee)0x008CFA74, (aoc)0x008E610C)]
    static block colors_begin;

    [address((ee)0x008CFA78, (aoc)0x008E6110)]
    static block colors_end;

    /// [attacker class + target class x 6]
    [address((ee)0x008D2050, (aoc)0x008E8750)]
    static block damage_table;

    /// the AIs' difficulty (the setup's)
    [address((ee)0x00918C14, (aoc)0x00931654)]
    static block difficulty;

    /// draw list counts: objects, small objects
    [address((ee)0x00912538, (aoc)0x00928CD8)]
    static block draw_n;

    [address((ee)0x0091253C, (aoc)0x00928CDC)]
    static block draw_small_n;

    /// the scenario editor's file buttons: 6 of {id, x, y, u0, v0, u1, v1, tooltip}
    [address((ee)0x008AE0A0, (aoc)0x008C47B0)]
    static block editor_file_buttons;

    /// tech effects, effect_size each (2000 of them)
    [address((ee)0x00919E70, (aoc)0x00931FF8)]
    static block effects;

    /// a tech effect's record (dbeffects.dat's, its 2000 loaded as they lie there: 136000 bytes, AoC 176000 - 0x5CA7CF
    /// reads them with `* 0x58`); AoC's five more numbers are at its end, the fields before them where they were
    [value((ee)0x44, (aoc)0x58)]
    static uint32 effect_size;

    /// the game's end epoch
    [address((ee)0x009187F4, (aoc)0x00931234)]
    static block end_epoch;

    /// per epoch 0x10: the tech lists
    [address((ee)0x0093B1B8, (aoc)0x0095CF80)]
    static block epoch_techs;

    /// a byte: the camera free of the fog - the scenario editor's (the AoC decompilation: gFreeCamera): the units'
    /// collection draws unexplored tiles' objects and no doppelgangers with it, and the editor's selection
    [address((ee)0x0091986C, (aoc)0x009319E8), guess]
    static block free_camera;

    /// the address operand of its read in the eye's floor (0x51CC45: the eye kept over 0.4 unless the camera is free or
    /// on a unit - engine_display.call_camera_eye_z): engine/editor_camera.c points it at a byte of its own, 1 in the
    /// ` key's free turn (view 2), whose eye may go under the water
    [address((ee)0x0051CE04, (aoc)0x005279C3)]
    static code site_eye_floor_free_camera;

    /// the address operands of its reads in the camera's code (0x51CE31 twice, 0x51DDD7 three times, 0x51EC85): the
    /// editor's own camera - the near plane, the far depth, the eye's distance, the look-at (engine/editor_camera.c
    /// points them at a byte that stays 0)
    [address((ee)0x0051CFCD, (aoc)0x00527B8C)]
    [address((ee)0x0051CFF8, (aoc)0x00527BB7)]
    [address((ee)0x0051DEBB, (aoc)0x00528A7A)]
    [address((ee)0x0051DFA7, (aoc)0x00528B66)]
    [address((ee)0x0051E150, (aoc)0x00528D0F)]
    [address((ee)0x0051ED71, (aoc)0x00529930)]
    static code free_camera_reads;

    /// the push of 2 in the editor's start (EEUIFScenarioEditor vf18 0x58F363), the view it gives the camera
    [address((ee)0x0058F383, (aoc)0x0059F7B4)]
    static code site_editor_view;

    /// the address operand of free_camera's read in EEUIERotateCamera.execute (cmp byte [free_camera], 0): the ` key's
    /// turn only in the editor - engine/editor_camera.c points it at a byte of its own for the turn in play too
    [address((ee)0x005D5EF4, (aoc)0x005E6860)]
    static code site_rotate_free_camera;

    [address((ee)0x0091945A, (aoc)0x009308DB)]
    static block fullscreen;

    /// game data loaded (unit limit +0x2EC, chat time +0x2CC)
    [address((ee)0x00917BB8, (aoc)0x0092FCA8)]
    static block game_data;

    /// the data files' search path (FSPath*, Low-Level Engine.dll's): every data file the game opens is found through
    /// it (the db tables 0x541734, models, textures, sounds). Set up once at the start (AoC 0x53FE97, the 2017 update
    /// 0x535121's function): AoC's has two roots - its own folder (the startup directory) and the 2017 update's install
    /// folder (the registry's) - a directory Data\ and an archive Data\data.ssa each, FindFile looking in every
    /// directory before any archive
    [address((ee)0x0091978C, (aoc)0x00931908)]
    static block file_path;

    /// AoC's: the 2017 update's install as its settings' read (0x5328DD, the settings object 0x930308 +0x4CC, +0x4DC)
    /// has it - UStrings (the text at +4), upper-cased: HKCU\Software\SSSI\Empire Earth "Installed From Volume" ("D:")
    /// and "Installed From Directory" ("\GAMES\...\EMPIRE EARTH\"). Read before the data files' search path is set up
    /// (its second root: 0x53FFAD the archive, 0x54007C the directory), the music's folder (0x5436C9) and the check for
    /// the original game (0x540F7D: an empty directory - a message box and the end)
    [address((ee)none, (aoc)0x009307D4)]
    static block original_volume;

    [address((ee)none, (aoc)0x009307E4)]
    static block original_directory;

    /// the AIs' difficulty as the hit tables' choice reads it (EEToHitTable.attack_bonus, its only reader): 0 easy, 1
    /// medium, 2 hard - a random map's test game on easy 0, on hard 2 (2026-11-19, the pipe's peek)
    [address((ee)0x00918808, (aoc)0x00931248)]
    static block game_mode;

    [address((ee)0x009193F8, (aoc)0x00930878)]
    static block game_res_h;

    [address((ee)0x009193FC, (aoc)0x0093087C)]
    static block game_res_w;

    /// float; set like EEMGameSpeed::Apply (0x4B6BD4)
    [address((ee)0x009183C0, (aoc)0x00930E00)]
    static block game_speed;

    /// the world (EEWorld, a static object); its vtable slot 11 called after a speed change
    [address((ee)0x00918300, (aoc)0x00930D40)]
    static EEWorld game_state;

    /// 0 random map, 1 scenario, 2 saved game, 3/4 other
    [address((ee)0x00918BF4, (aoc)0x00931634)]
    static block game_type;

    /// the game's variant, an index into game_variants (0 Scenarios, 1 Tournament, 2 Standard): the world's setup's
    /// (game_state +0x110, ee_setup.variant +0x3E8) - read so by 0x5BE772 (AoC 0x5CEDBE: its game_state +0x4F8) and as
    /// this address by 0x4AA988's callers (the epochs' times 0x5BD5D2, the units' hit points 0x610090)
    [address((ee)0x009187F8, (aoc)0x00931238)]
    static block game_variant;

    /// the game variants, dbgamevariant.dat's records in their order: a std::vector of EEGameVariant* (begin, end -
    /// 0x525763 their count; 0x4AA988 / 0x5BE772 index it, AoC 0x5CEDBE)
    [address((ee)0x008CF52C, (aoc)0x008E7F7C)]
    static block game_variants;

    /// the unit sets: a static object, its vtable first
    [address((ee)0x00917570, (aoc)0x0092F660)]
    static EEUnitSetManager unit_sets;

    /// GEWindow* (+0 HWND)
    [address((ee)0x009197A4, (aoc)0x00931920)]
    static block game_window;

    /// [target family][weapon kind]: 0 = it cannot hit
    [address((ee)0x008D200C, (aoc)0x008E8708)]
    static block hit_table;

    /// the hit table's variants by the difficulty (game_mode), made at the table's load (0x4D5FF9) as hit_table x 0.714
    /// (a) and x 1.4 (b): a's the computer's hits on humans on easy, the humans' on computers on hard, b's the other two
    /// (hooks.damage_table_choice)
    [address((ee)0x008D2008, (aoc)0x008E870C)]
    static block hit_table_a;

    [address((ee)0x008D2010, (aoc)0x008E8710)]
    static block hit_table_b;

    /// the user-input messages processed so far
    [address((ee)0x00919B68, (aoc)0x00931CF0)]
    static block input_msgs_done;

    /// int: index of the player on this PC (the human in single player)
    [address((ee)0x00918E84, (aoc)0x009318C4)]
    static block local_player;

    /// ptr; +0x1816FC = map size in tiles
    [address((ee)0x009183BC, (aoc)0x00930DFC)]
    static block map;

    /// GERectangle (bottom, left, right, top): the minimap's points in its 800 x 600 pixels - a click's point is kept in
    /// it (0x65EAFA, AoC 0x6760EC)
    [address((ee)0x009432D0, (aoc)0x00965318)]
    static block minimap_bounds;

    /// EEMiniMap*: the minimap of this PC's player (rebuilt when its fog changes: the scenario's Visibility-On / Off)
    [address((ee)0x009428A8, (aoc)0x00964888)]
    static block minimap;

    /// RTSMouse
    [address((ee)0x009197A8, (aoc)0x00931924)]
    static block mouse;

    /// byte, toggled by EEAUserPauseGame::Execute (0x4064F1)
    [address((ee)0x00918EA2, (aoc)0x009318E2)]
    static block paused;

    /// int: ceil([0x918DEC] / [0x8ABC80]), at least 1 (0x547AAD) - the push moves a unit by push x step x it
    /// (movement.slot_pm_push)
    [address((ee)0x008ABC84, (aoc)0x008C237C)]
    static block phys_substeps;

    [address((ee)0x00918374, (aoc)0x00930DB4)]
    static block players;

    /// the number of players
    [address((ee)0x009183CC, (aoc)0x00930E0C)]
    static block players_n;

    /// the player name (UWideString)
    [address((ee)0x00919308, (aoc)0x00930768)]
    static block player_name;

    /// the population limit game setting
    [address((ee)0x009183D4, (aoc)0x00930E14)]
    static block pop_limit;

    [address((ee)0x00919794, (aoc)0x00931910)]
    static block rasterizer;

    /// the string resources
    [address((ee)0x00919770, (aoc)0x009318EC)]
    static block resources;

    /// byte: game is a scenario/campaign (settings 0x918410 + 0x409)
    [address((ee)0x00918819, (aoc)0x00931259)]
    static block scenario_flag;

    /// the current screen index
    [address((ee)0x00919428, (aoc)0x009308A8)]
    static block screen;

    /// byte: set 1 once the display is set up (0x5C76A2, beside game_res_w / game_res_h), never cleared; the
    /// wheel's zoom and the keys' do nothing without it
    [address((ee)0x0091944D, (aoc)0x009308CD), guess]
    static block screen_ready;

    /// float, settings slider x 0.01
    [address((ee)0x009193A8, (aoc)0x00930828)]
    static block scroll_setting;

    /// float
    [address((ee)0x00918DB0, (aoc)0x009317F0)]
    static block scroll_speed;

    /// float: the middle button's drag speed - EEUIEGrabScroll moves the camera by the mouse's counts x (it + 0.5) x
    /// (scroll_speed + 0.5) x 0.07 (both builds), beside scroll_setting (+4) as the settings' next slider
    [address((ee)0x009193AC, (aoc)0x0093082C), guess]
    static block grab_setting;

    /// a default selection rectangle
    [address((ee)0x008D2778, (aoc)0x008E8F18)]
    static block select_rect;

    /// EEClient/EEServer (lockstep server, slot 6 takes a message); UI checks [+0x10] != 0 and vtable+0x10 before
    /// pausing
    [address((ee)0x0091984C, (aoc)0x009319C8)]
    static block server;

    /// the game settings object
    [address((ee)0x00918EA8, (aoc)0x00930308)]
    static block settings;

    /// the settings' Rasterizer Name (a UString at settings +0x49C: settings_save_game writes its text +0x4A0 to the
    /// registry): the display's start (0x5392E9, AoC 0x5444D0) walks GERasterizer's list, game.rasterizer each one in
    /// turn, and takes the first whose name (+0x54) is equal to it by UString's operator== - else the first of the list
    [address((ee)0x00919344, (aoc)0x009307A4)]
    static block settings_rasterizer_name;

    /// the scenario manager
    [address((ee)0x00918E24, (aoc)0x00931864)]
    static block sm_mgr;

    [address((ee)0x00919848, (aoc)0x009319C4)]
    static block sound_manager;

    [address((ee)0x009193B8, (aoc)0x00930838)]
    static block sound_percent;

    /// table_value_game's table (0x16: the population limit)
    [address((ee)0x00917BB0, (aoc)0x0092FCA0)]
    static EEWorldTable table_values;

    /// the setup's "Unit Improvements Allowed" (EEPWorldHelper; copied from the setup at 0x5688B9): 0 and no
    /// improvement (EEUnitClassUpgrade) can be bought - tested by the button (EEUIBUpgrade.can_buy) and the computer
    /// player, not by EEPlayer.can_buy_improvement
    [address((ee)0x00918E9B, (aoc)0x009318DB)]
    static block improvements_allowed;

    /// a byte of the setup the game start passes to each player's tech tree setup (EETechTree.setup's flag: the calls
    /// 0x52F327 and the start's own, AoC the same)
    [address((ee)0x00918E98, (aoc)0x009318D8)]
    static block tech_setup_flag;

    /// byte, 1: the teams are locked - a scenario's setting (the editor's player screen: 0x56842D shows it, 0x5688B9
    /// sets it and makes the editor's stances mutual); no random map or lobby writes it. The diplomacy screen then
    /// disables its Allied boxes (DS Open 0x5C4C36) and its OK sends no stance message (0x5C5BDE; tributes and the
    /// chat still go); the mod's AI diplomacy makes no stance change either (ai/diplo.c)
    [address((ee)0x00918E9F, (aoc)0x009318DF)]
    static block teams_locked;

    [address((ee)0x009418A0, (aoc)0x009636AC)]
    static block types;

    /// the slots of types the game's own walks of it go through (EE 0x4B7... `< 0x300`, AoC 0x4C1... `< 0x367`: the same
    /// loop; AoC's table ends at 0x964498, the next data) - Art of Conquest has 871, its new types from 768 on
    [value((ee)0x00000300, (aoc)0x00000367)]
    static uint32 types_count;

    /// the epochs a computer player's per-epoch lists hold (its build, research and unit managers': one an epoch) - 14 in
    /// the 2017 update (the Prehistoric to the Nano Age), 15 in Art of Conquest (its Space Age; the save stream's 0.234+,
    /// docs/engine-notes.md) - the epoch an AI is in indexes them
    [value((ee)0x0000000E, (aoc)0x0000000F)]
    static uint32 epoch_lists;

    [address((ee)0x009197A0, (aoc)0x0093191C)]
    static block ui_manager;

    /// UIManager::GetFormByID's import slot - thiscall([game.ui_manager], uint32 id): the screen of that id (0x1A the
    /// game setup screen, the lobby; 0xC the main menu)
    [import_slot("Low-Level Engine.dll", "?GetFormByID@UIManager@@QBEPAVUIForm@@K@Z")]
    [address((ee)0x00823B4C, (aoc)0x00837AE0)]
    static block iat_form_by_id;

    /// the user interface: the action queue's owner, the chat lines'
    [address((ee)0x0091977C, (aoc)0x009318F8)]
    static EEUserInterface* ui;

    /// cos (the game's)
    [import_slot("Low-Level Engine.dll", "?UMCos@@YAMM@Z")]
    [address((ee)0x00823304, (aoc)0x00837340)]
    static block iat_cos;

    /// the game's rand
    [import_slot("msvcrt.dll", "rand")]
    [address((ee)0x00824648, (aoc)0x0083863C)]
    static block iat_rand;

    /// imported refcount release, thiscall on the action
    [import_slot("Low-Level Engine.dll", "?Dereference@UReferenceCounter@@QAEXXZ")]
    [address((ee)0x008231AC, (aoc)0x008371A8)]
    static block iat_release;

    /// the game's string resource (a language entry)
    [import_slot("Low-Level Engine.dll", "?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z")]
    [address((ee)0x0082319C, (aoc)0x00837198)]
    static block iat_resource_string;

    [import_slot("Low-Level Engine.dll", "?Receive@TSThread@@QAEJAAKAAPAX1@Z")]
    [address((ee)0x008236B0, (aoc)0x0083765C)]
    static block iat_ts_receive;

    [import_slot("Low-Level Engine.dll", "?Wait@TSEvent@@QAEJK@Z")]
    [address((ee)0x00823688, (aoc)0x00837634)]
    static block iat_ts_wait;

    /// UString::operator=(const char *)
    [import_slot("Low-Level Engine.dll", "??4UString@@QAEAAV0@PBD@Z")]
    [address((ee)0x00823228, (aoc)0x00837224)]
    static block iat_ustring_assign;

    /// UString::UString()
    [import_slot("Low-Level Engine.dll", "??0UString@@QAE@XZ")]
    [address((ee)0x008231E4, (aoc)0x008371E0)]
    static block iat_ustring_ctor;

    /// UString::~UString()
    [import_slot("Low-Level Engine.dll", "??1UString@@UAE@XZ")]
    [address((ee)0x008245BC, (aoc)0x008385B0)]
    static block iat_ustring_dtor;

    /// UWideString::operator=(const char *)
    [import_slot("Low-Level Engine.dll", "??4UWideString@@QAEAAV0@PBD@Z")]
    [address((ee)0x00823224, (aoc)0x00837220)]
    static block iat_wstring_assign;

    /// UWideString::UWideString()
    [import_slot("Low-Level Engine.dll", "??0UWideString@@QAE@XZ")]
    [address((ee)0x008231A4, (aoc)0x008371A0)]
    static block iat_wstring_ctor;

    /// UWideString::operator=(const UWideString &) (the slots' names: they share their text)
    [import_slot("Low-Level Engine.dll", "??4UWideString@@QAEAAV0@ABV0@@Z")]
    [address((ee)0x008231D0, (aoc)0x008371CC)]
    static block iat_wstring_copy;

    /// UWideString::UWideString(const char *)
    [import_slot("Low-Level Engine.dll", "??0UWideString@@QAE@PBD@Z")]
    [address((ee)0x008232C4, (aoc)0x008372C0)]
    static block iat_wstring_ctor_c;

    /// UWideString::~UWideString()
    [import_slot("Low-Level Engine.dll", "??1UWideString@@UAE@XZ")]
    [address((ee)0x00823AEC, (aoc)0x00837194)]
    static block iat_wstring_dtor;

    /// UWideString::Format(const char *, ...)
    [import_slot("Low-Level Engine.dll", "?sprintf@@YAJAAVUWideString@@PBDZZ")]
    [address((ee)0x008232C8, (aoc)0x008372C4)]
    static block iat_wstring_format;

    [import_slot("Low-Level Engine.dll", "??0UWideString@@QAE@K@Z")]
    [address((ee)0x008235D0, (aoc)0x00837574)]
    static block iat_wstring_reserve;

    /// import: &ISKeyboard* in Low-Level Engine.dll
    [import_slot("Low-Level Engine.dll", "?gISKeyboard@@3PAVISKeyboard@@A")]
    [address((ee)0x00823AF8, (aoc)0x00837AE8)]
    static uint8** imp_is_keyboard;

    /// import: &ISMouse* in Low-Level Engine.dll
    [import_slot("Low-Level Engine.dll", "?gISMouse@@3PAVISMouse@@A")]
    [address((ee)0x008235CC, (aoc)0x00837570)]
    static ISMouse** imp_is_mouse;

    /// new_unit_msg_init
    [value(32)]
    static uint32 size_new_unit_msg;

    /// EEAUserPauseGame: vtable, refcount, byte
    [value(12)]
    static uint32 size_pause_action;

    /// save_action_init
    [value(48)]
    static uint32 size_save_action;

    /// join_action_init
    [value(0x38)]
    static uint32 size_join_action;

    /// EEPhysics vtable slot 8: one simulation step
    [address((ee)0x0082CB7C, (aoc)0x00842324)]
    static block vtbl_phys_step;

    /// EEAUserPauseGame vtable (0xC bytes: vtable, refcount, byte)
    [address((ee)0x00830E94, (aoc)0x00846790)]
    static vftable vt_pause_action;
}

/// the game's functions game.c wraps, by the names the C side gives them
[c_prefix("")]
static unsafe class game_functions
{
    /// the game paused while a screen is open (the chat log 0x5C2E1A, the in-game settings 0x5C66F6, the options
    /// 0x5D0BBF ...; not the diplomacy screen): on the PC that hosts (a single-player game's server too) and not paused
    /// already, NESynchronousServer::PauseGame and a post of 0x427 (1) to the UI's thread; 2 when the server says it
    /// can't, else 0. The game screen's activate (EEUIFMainGame vf1) unpauses it again unless game.paused is set
    [address((ee)0x0052F7F6, (aoc)0x0053A7E8), cdecl]
    static extern int32 pause_for_screen();

    [address((ee)0x005D0B4F, (aoc)0x005E145B), cdecl]
    static extern void exit_confirm();

    /// thiscall(the data preloader [EE 0x919784, AoC 0x931900], EEDataPreLoading): its queue's end waited for (0x40C
    /// posted, the reply waited) - the quit's (EEClearGame, EE 0x535FCC, AoC 0x5411A2: WinMain's after its loop ended, its
    /// only call) calls it last before it deletes the communications (game.server) without the world's
    /// lock: engine/clear_game.c takes them away under it after this call
    [address((ee)0x004CEF0F, (aoc)0x004D473E), thiscall]
    [call_site("preload_wait", (ee)0x0053603E, (aoc)0x00541214)]
    static extern int32 preload_wait(void* self);

    /// the highest epoch of the players player.slot_player_human says are human, 0 without
    [address((ee)0x0046D436, (aoc)0x0047005A), cdecl]
    static extern int32 highest_human_epoch();

    /// the camera's pitch in radians for a zoom (0 .. 1) in a view (EECameraControl.view): 0 the angle at 0x913288 (-5
    /// degrees) at zoom 0 to the one at 0x913284 (-35) at 1 in a straight line; 1 (the epic view) the same two angles by
    /// 1 - (1 - zoom)^0.3 (0x82C728, a double) - steep at its end, -22.8 degrees at 0.95 and -35 at 1; 2 the turn's own;
    /// 3 by its own angles (0x91327C / 0x913280) and ^0.5. Called in 0x51D95F, the zoom (0x51DDD7) and the move (0x51E2E6)
    [address((ee)0x0051DA2D, (aoc)0x005285EC), cdecl]
    [call_site("view_pitch", (ee)0x0051D983, (aoc)0x00528542)]
    [call_site("view_pitch", (ee)0x0051E179, (aoc)0x00528D38)]
    [call_site("view_pitch", (ee)0x0051E1C1, (aoc)0x00528D80)]
    [call_site("view_pitch", (ee)0x0051E3C5, (aoc)0x00528F84)]
    static extern float32 view_pitch(float32 zoom, int32 view);

    [address((ee)0x00521F94, (aoc)0x0052CB90), cdecl]
    // call LoadSavedGameFromCmdline(UString *) 0x521F94
    [call_site("load_saved", (ee)0x00522BF8, (aoc)0x0052D8F9)]
    static extern int32 load_saved(void* name);

    /// the game's operator new
    [address((ee)0x00683718, (aoc)0x0069D178), cdecl]
    static extern void* game_new(nuint n);

    [address((ee)0x00522A36, (aoc)0x0052D703), cdecl]
    // call ParseCommandLine(const char *) 0x522A36
    [call_site("parse_cmdline", (ee)0x00535EF2, (aoc)0x005410C8)]
    static extern char8 parse_cmdline(cstr cmd);

    [address((ee)0x005D05CC, (aoc)0x005E0E7F), cdecl]
    static extern void resign_send();

    [address((ee)0x00540ACA, (aoc)0x0054D066), cdecl]
    static extern int32 save_game(void* file, int32 a, int32 b, ustring folder);

    /// a scenario's or a save's contents written: the header (EEPSaveGameHeader, its table of lump types) into header,
    /// then the lumps, an FSChunk each, into file - the same file at both calls; 0 = written. Its two calls: the save
    /// to disk (0x540DA3, under save_game; the editor's Save too) and the editor's quicksave into memory (EEAQuickSaveLoad
    /// 0x5952D3: the scenario its test play starts from)
    [address((ee)0x0054086A, (aoc)0x0054CE06), cdecl]
    [call_site("save_write", (ee)0x00540E9D, (aoc)0x0054D445)]
    [call_site("save_write", (ee)0x00595491, (aoc)0x005A571A)]
    static extern int32 save_write(void* objects, uint32 time, FSFile* header, FSFile* file);

    /// a game loaded from a file - a scenario, a saved game, the editor's test play (EEGameState::start; 0x540F55, the
    /// quickload's): thiscall(?, the file) -> 1 loaded. It reads the whole file into an FSMemoryFile (iat_memfile_load),
    /// then the header and the lumps its table lists, and nothing after them (2026-10-22: a lump appended unlisted is
    /// never read, the game plays as from the file without it)
    [address((ee)0x0053DEE3, (aoc)0x0054A3EB), thiscall]
    [call_site("load_file", (ee)0x00525DA6, (aoc)0x00530B19)]
    [call_site("load_file", (ee)0x00540F69, (aoc)0x0054D511)]
    static extern uint8 load_file(void* self, FSFile* file);

    /// thiscall(memory file, FSFile *): the whole file into the memory file (its position then at the start) - the load's
    /// (load_file), the header's check before it (0x54139E), a single lump's read (0x53E117)
    [import_slot("Low-Level Engine.dll", "?Load@FSMemoryFile@@QAEJAAVFSFile@@@Z")]
    [address((ee)0x00823B6C, (aoc)0x00837B54)]
    static block iat_memfile_load;

    /// every setting into the registry: game.settings, a URegistry (an engine DLL's class, RTTI in a running game -
    /// the function the exe's own, not one of the class's)
    [address((ee)0x0052AA81, (aoc)0x00535943), thiscall]
    static extern void settings_save_game(void* p1);

    /// the game's error box, an EEUIFError (0x1BC bytes) made and shown - thiscall([game.ui_manager]: its parent, as
    /// every call of the game's gives it; a UWideString*:
    /// its text, a, b, on_ok: called on its button, c); 87 calls. A headless test logs each: it waits for a click
    [address((ee)0x0065C6A9, (aoc)0x00674DB5), thiscall]
    static extern void error_box(void* parent, void* text, int32 a, int32 b, void* on_ok, int32 c);

    /// a vector's dtor (the game's delete)
    [address((ee)0x0061ABEC, (aoc)0x006002C7), thiscall]
    static extern void vector_free(void* v);

}

/// Low-Level Engine.dll's file - FSFileSpec on disk, FSMemoryFile in memory ... -: its virtual functions, in the same
/// slots in both builds' engines (scripts/re/dll_vtable.py on FSFile and FSMemoryFile); each returns 0 when done
[c_type("ee_fs_file")]
unsafe struct FSFile
{
    /// Read(unsigned char *, K, K &): n bytes into buf, the count read into *got
    [slot(25)]
    extern int32 read(uint8* buf, uint32 n, uint32* got);

    /// Write(unsigned char const *, K, K &)
    [slot(39)]
    extern int32 write(uint8* buf, uint32 n, uint32* put);

    /// GetLength(K &): its bytes
    [slot(45)]
    extern int32 get_length(uint32* n);

    /// GetPosition(J &)
    [slot(48)]
    extern int32 get_position(int32* at);

    /// SetPosition(J, K, bool): origin 0 offset bytes from the start, 1 back from the end, 2 on from here
    /// (FSMemoryFile's 0x100237CD)
    [slot(52)]
    extern int32 set_position(int32 offset, uint32 origin, int8 p3);
}

/// sets of unit types by their ids (game.unit_sets, dbunitset.dat's records) the variants' values are for
[c_prefix("USET")]
enum unit_set_id : int32
{
    /// the towers, as Tournament's price (EEGameVariant.cost_set) is for them
    towers_price = 108,
    /// the Wonders: Standard's
    wonders = 132,
    /// the towers, the buildings and the walls of Tournament's hit points (EEGameVariant.hp_sets)
    towers = 141,
    buildings = 143,
    walls = 144,
}

/// the unit sets (game.unit_sets)
[vtable((ee)0x0082C838, (aoc)0x00841FD4), c_type("ee_type_set_mgr")]
unsafe struct EEUnitSetManager
{
    /// the set of that id, null none
    [address((ee)0x0040DD73, (aoc)0x0040D150)]
    extern EEUnitSet* by_id(int32 id);
}

/// a set of unit types: a family's, one type's, another set's, less a set's
[c_type("ee_type_set")]
unsafe struct EEUnitSet
{
    /// a unit type in it
    [address((ee)0x0052BFA4, (aoc)0x00536EA5)]
    extern char8 holds(int32 type);
}

/// a game variant (game.game_variants: Scenarios, Tournament, Standard - dbgamevariant.dat's records): what a game of
/// that variant plays with. All the game does differently between its variants is read from here: no code asks which
/// variant it is. The exe's readers get the world's variant's (0x5BE772) as they need a value - the hit points only
/// when a game starts or is loaded (0x610090: each unit type's). [autotest] `rules` prints them (test/control.c)
[size((ee)0x84, (aoc)0x84), vtable((ee)0x00825AC0, (aoc)0x0083E51C), c_type("ee_game_variant")]
unsafe struct EEGameVariant
{
    /// the hit points of a set of unit types (sets below, the same place): x 1 + this (Standard 0; Tournament -0.5
    /// towers, -0.7 walls, -0.4 buildings)
    [offset(0x4), found(v)]
    fixed float32 hp_factors[10];

    /// x a resource deposit's amount (1 in every variant)
    [offset(0x2C), found(c)]
    float32 deposit;

    /// x every epoch's price (Standard 2.64, Tournament 1)
    [offset(0x30), found(c)]
    float32 epoch_cost;

    /// x the time a load of food, wood, gold or iron takes to gather (Standard 1.66, Tournament 1)
    [offset(0x34), found(c)]
    float32 work_time;

    /// the first epoch's price, a share of the full one (Standard 0.5, Tournament 0.2)
    [offset(0x38), found(c)]
    float32 first_epoch;

    /// ... and the second's (0.8, 0.5)
    [offset(0x3C), found(c)]
    float32 second_epoch;

    /// x the price of the types of cost_set (Standard 2: the Wonders; Tournament 1.2: the towers)
    [offset(0x40), found(c)]
    float32 cost_set_factor;

    /// x an earthquake's damage (Standard 2.86, Tournament 1)
    [offset(0x44), found(c)]
    float32 earthquake;

    /// the sets of unit types hp_factors are for, by their ids (0 none)
    [offset(0x48), found(v)]
    fixed int32 hp_sets[10];

    /// its place in game_variants
    [offset(0x70), found(v)]
    int32 index;

    /// the Houses a Town Center's and a Capitol's morale takes beyond its area effect's own levels: the effect's
    /// constructor (EEAEMoraleFromBuildings, 0x6641CA, AoC 0x67B911) sets its most (+0x20) to its data's +0x3C
    /// (dbareaeffect.dat "TC Morale Bonus Rng 10" 2, "Capitol Morale Bonus Rng 10" 4) plus this, the world's
    /// variant's (0x5BE772)
    [offset(0x74), found(c)]
    int32 morale_houses;

    /// its name's number in the language's strings (31254 Standard, 31255 Tournament)
    [offset(0x78), found(v)]
    int32 name_string;

    /// the set of unit types cost_set_factor is for (132 the Wonders, 108 the towers)
    [offset(0x7C), found(c)]
    int32 cost_set;

    /// listed on the game setup screen (Scenarios isn't)
    [offset(0x80), found(v)]
    uint8 selectable;
}
