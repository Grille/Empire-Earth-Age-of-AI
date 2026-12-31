// ageofai.dll - Empire Earth AI mod.
// Loaded automatically: Low-Level Engine.dll LoadLibrary()s every *.dll in the game folder.
//
// This file: the whole DLL put together - every part is a .c file of its folder (base/ the DLL's own helpers, game/
// the game's addresses, objects and types, engine/ fixes and features of the game, ai/ the computer players, script/
// the text language, voice/ what the AI says, test/ the pipe and the tests), #included below in one translation unit
// (README.md). Here: the game start, the AI's update hooks that call every part, install and DllMain.

#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <math.h>
#ifdef _WIN32
#include <tlhelp32.h>
#include <io.h>      // _chsize (log_rotate)
#include <psapi.h>   // types only (K32GetProcessMemoryInfo by GetProcAddress)
#endif

#include "base/lang.h"   // the C the code is written in: internal, PRINTF_LIKE
#include "base/players.h"   // the players' numbers: PLAYERS_MAX, PLAYER_SLOTS (a table by player), pslot(), player_set
#include "base/os.h"     // the operating system: locks, atomics, the clock, threads, files (Win32 itself on Windows)
#include "base/detmath.h"   // sim_sinf, sim_powf ...: the same bits on every PC (OpenEE64; retail: the library)
struct ustring;
#include "base/log.c"
#include "base/patch.c"
#include "base/reply.c"
#include "base/paths.c"
#include "base/texfix.c"          // the textures texfix.eeai lists
#include "base/mistakes.c"
#include "base/notices.c"         // the faults the mod caught and got round: the log, ageofai_notices.txt, the screen
#include "base/words.c"           // language.eeai: the mod's words on the game's screens
#include "base/edits.c"           // an editor's unsaved .eeai texts in place of the files (ageofai_check's language server)
#include "base/math.c"
#include "base/vec.h"             // vec2, vec3, ivec2: positions and tiles as one value
#include "base/list.h"            // list_add: a list that grows, for what is gathered from the map
#include "base/overlay.c"         // the debug overlay's shapes: the AI's plans on the map (the own renderer draws them)
#include "ui/game_art.c"          // the game's own art, read from the player's Data\data.ssa: the map generator's, the rocks'
#include "game/api/api.c"         // the game's code and objects: typed functions, data accessors, hooks (game/api/)
#include "game/players.c"
#include "game/neutral.c"    // the neutral stance: the game's 0 without an ally's privileges
#include "game/tech.c"      // a tech node's children (kept differently by build)
#include "game/random.c"
#include "game/pic_clock.c"   // the time of what is drawn: the real one, or made picture by picture for a recording
#include "voice/say.h"   // the AI's door to what it says (voice/)


internal void autotest_tick(uint32_t now);
internal volatile int g_rm_seen;   // an AI resource manager has ticked (else the sim loop drives autotest_tick)
internal void execute(const char *cmd, char *out);
internal char g_setup_path[MAX_PATH];
internal void autotest_first_tick(ee_player *pl);
internal void settings_apply(ee_player *pl);
internal void econ_tick(ee_player *pl, uint32_t now);
internal void persona_new_game(ee_setup *setup);
internal void personas_game_start(void), personas_old_free(void), personas_loaded(void);   // voice/persona_set.c
internal void modmsg_test_seen(int from, const uint8_t *data, int n);   // testcmd.c: `modmsg`'s messages arriving
internal void scripts_new_game(ee_setup *setup);   // test/scripts.c
#ifdef EE_MOD_NATIVE
internal void game_synced_personalities(void);   // OpenEE64: the game's personalities (below)
#endif
internal void persona_assign(ee_player *pl);
internal void persona_tick(ee_player *pl, unsigned idx, uint32_t now);   // voice/persona.c THE SHOWN NAME
internal void diplo_new_game(void);
internal void treaty_new_game(void);
internal void chat_new_game(void);
internal void llm_new_game(void);
internal void shipturns_new_game(void);   // engine/shiproute.c
internal void collide_new_game(void);      // engine/collide.c
internal void uc_remains_new_game(void);   // engine/collect_remains.c
internal void groupmove_new_game(void);    // engine/groupmove.c
internal void build_retry_new_game(void);  // engine/buildretry.c
internal void work_places_new_game(void);  // engine/work_places.c
internal void walls_new_game(void);        // engine/walls.c
internal void editor_undo_new_game(void);  // engine/editor_undo.c
internal int mapgen_editor_ask(ee_se_random_map *a);  // engine/mapgen_ask.c: the editor's Create Map asks for the options
internal void editor_orders_hide(void);    // engine/editor_orders.c
internal void units_first_new_game(void);  // engine/unitsfirst.c
internal void danger_new_game(void);       // game/danger.c
internal void territory_tick(uint32_t now, int list);   // game/territory.c
internal void persist_load(const char *name);
internal void editor_test_saved(const char *folder, const char *file);   // engine/editor_orders.c
internal void econ_targets(ee_resource_mgr *rm);
internal void econ_rebalance(ee_resource_mgr *rm);
internal void econ_fields(ee_resource_mgr *rm);
internal void food_hunt(ee_resource_mgr *rm);   // food.c
internal void food_pull(ee_resource_mgr *rm);
internal void food_new_game(void);
internal void mine_fill(ee_resource_mgr *rm);   // mines.c
internal void mines_new_game(void);
internal void cz_targets(ee_resource_mgr *rm);   // citizens.c
internal void wf_targets(ee_resource_mgr *rm);   // citizens.c: workforce_plan
internal void wf_tick(ee_player *pl, uint32_t now);
internal void wf_new_game(void);
internal void ap_targets(ee_resource_mgr *rm);   // army.c
internal void citizens_safety(ee_resource_mgr *rm, int game);
internal ee_player *g_grid_viewer;   // game/grid.c: whose turn it is (the others' foundations unseen)
internal int honest_vision_on(void);   // ai/attack.c: [ai_base] honest_vision
internal void raid_list_turn(ee_player *pl);   // ai/attack.c: an AI's turn begins (pl) and ends (NULL)
internal void attack_tick(ee_player *pl, uint32_t now);
internal void vanilla_tick(ee_player *pl, uint32_t now);
internal void ecolog_tick(ee_player *pl, uint32_t now);   // ecolog.c: the economy log (autotest)
internal void ecolog_new_game(void);
internal void cz_tick(ee_player *pl, uint32_t now);   // citizens.c: citizen production
internal void cz_new_game(void);
internal void am_tick(ee_player *pl, uint32_t now);   // army.c: army spending
internal void mt_tick(ee_player *pl, uint32_t now);   // metal.c: gold and iron
internal void mt_install(const char *autotest_ini);
internal void am_new_game(void);
internal void mass_tick(ee_player *pl, uint32_t now);   // mass.c: the army as one
internal void mass_new_game(void);
internal void mass_install(const char *autotest_ini);
internal void cover_tick(ee_player *pl, uint32_t now);   // cover.c: fall back to cover
internal void cover_new_game(void);
internal void cover_install(const char *autotest_ini);
internal void stage_tick(ee_player *pl, uint32_t now);   // stage.c: the army's staging point
internal void stage_new_game(void);
internal void stage_install(const char *autotest_ini);
internal void armies_tick(ee_player *pl, uint32_t now);   // armies.c: the mod's armies in the commander's place
internal void armies_resolve(void);   // armies.c: a loaded save's forces found again, before the tick's first look at them
internal void ai_overlay_tick(ee_player *pl, uint32_t now);   // ai/ai_overlay.c: the AI's tactical map
internal void armies_new_game(int from_save);
internal void garrison_tick(ee_player *pl, uint32_t now);   // garrison.c: settlement upgrades with spare citizens
internal void garrison_new_game(void);
internal void tv_tick(ee_player *pl, unsigned idx, uint32_t now);   // territories.c: the territories as an AI sees them
internal void work_tick(ee_player *pl, ee_resource_mgr *rm, uint32_t now);   // work.c: the citizens' work by territory
internal void explore_tick(ee_player *pl, ee_resource_mgr *rm, uint32_t now);   // explore.c: the food search, the scout
internal void explore_step(ee_player *pl, uint32_t now);   // explore.c: the explorers' next goals between the looks
internal void explore_new_game(void);
internal void founding_tick(ee_player *pl, uint32_t now);   // founding.c: no town - a place sought by sea or on foot and looked at
internal void founding_new_game(void);
internal void savings_new_game(void);   // savings.c
internal void stations_step(ee_player *pl, uint32_t now);   // stations.c: the scouts' next goals between the looks
internal void work_new_game(void);
internal void build_tick(ee_player *pl, ee_resource_mgr *rm, uint32_t now);   // build.c: building by territory
internal void build_new_game(void);
internal void research_tick(ee_player *pl, uint32_t now);   // research.c: research by rank
internal void exits_tick(ee_player *pl, uint32_t now);      // exits.c: a production building's way out kept clear
internal void research_new_game(void);
internal void research_install(void);   // research.c: the unit improvements
internal void wonders_tick(ee_player *pl, uint32_t now);   // wonders.c: the enemies' Wonders, one to bring down
internal void wonders_new_game(void);
internal void wonder_build_tick(ee_player *pl, uint32_t now);   // wonder_build.c: its own Wonders
internal void wonder_build_new_game(void);
internal void stations_tick(ee_player *pl, uint32_t now);   // stations.c: the force by territory
internal void tactics_tick(ee_player *pl, uint32_t now);   // tactics.c: which enemy each soldier goes for in a fight
internal void teleporter_tick(ee_player *pl, uint32_t now, int builds);   // teleporter.c: Art of Conquest's Teleporter built and used
internal void stations_new_game(void);
internal void news_tick(ee_player *pl, unsigned idx, uint32_t now);   // ai/news.c: what the force and the territories give its lines
internal void news_new_game(void);
internal int news_territories(int p);   // ai/news.c: the land territories player p holds (X.territories)
internal void takeover_new_game(void);   // test/takeover.c
internal void takeover_loaded(void);     // test/takeover.c
internal void takeover_install(void);
internal void takeover_tick(ee_player *pl);   // the observer's epoch and population: its stand-in's
internal void airguard_tick(ee_player *pl, uint32_t now);   // airguard.c: anti-air buildings and fighters
internal void returns_tick(ee_player *pl, uint32_t now);    // returns.c: what each kind of force brings back
internal void plans_tick(ee_player *pl, uint32_t now);      // plans.c: the strategy plan, picked and changed on the returns
internal void plans_install(const char *autotest_ini);
internal void airguard_new_game(void);
internal void balloon_tick(ee_player *pl, uint32_t now);    // balloon.c: a balloon over the enemy's land
internal void carriers_new_game(void);
internal void holy_tick(ee_player *pl, uint32_t now);   // holy.c: priests and prophets
internal void holy_new_game(void);
internal void heroes_tick(ee_player *pl, uint32_t now);   // heroes.c: strategists and warriors
internal void heroes_new_game(void);
internal void creep_tick(ee_player *pl, uint32_t now);   // creep.c: towers laid at an enemy's buildings
internal void creep_new_game(void);
internal void shelf_off_tick(ee_player *pl, uint32_t now);   // bunker.c
internal void territories_new_game(void);
internal void watch_new_game(void);   // watch.c
internal void airstrike_tick(ee_player *pl, uint32_t now);   // airstrike.c: bombers at what holds the force's way
internal void airstrike_new_game(void);
internal void atomic_tick(ee_player *pl, uint32_t now);      // atomic.c: the atomic bombers - one planned strike a sortie
internal void atomic_new_game(void);
internal void skirmish_tick(ee_player *pl, uint32_t now);   // skirmish.c: small parties of long-range units at a position the force can't take
internal void skirmish_new_game(void);
internal void armies_install(const char *autotest_ini);
internal void spoils_new_game(void);   // spoils.c: a resigned player's buildings and units
internal void spoils_install(void);
internal void work_install(void);   // work.c: the hunters' next animal (citizen_next_resource)
internal void expand_tick(ee_player *pl, uint32_t now);   // expand.c: other islands
internal void expand_new_game(void);
internal void ferry_new_game(void);   // ferry.c: which lands touch which seas
internal void crossing_new_game(void);   // crossing.c: the threats to transports, where they were sunk
internal void expand_install(const char *autotest_ini);
internal void storm_tick(ee_player *pl, uint32_t now);   // storms.c: ships out of an enemy's storm - after every manager that orders ships
internal void tw_tick(ee_player *pl, uint32_t now);   // transports.c: the transports' script states (a test's log)
internal void tw_new_game(void);
internal void tw_install(const char *autotest_ini);
internal void ap_new_game(void);
internal void mt_new_game(void);   // metal.c
internal void army_plan_tick(ee_player *pl, unsigned idx, uint32_t now);
internal void ap_install(const char *autotest_ini);
internal void early_new_game(void);   // early.c
internal void site_forts_new_game(void);   // defence.c
internal void landing_tick(ee_player *pl, uint32_t now);
internal void navy_tick(ee_player *pl, uint32_t now);
internal void intel_tick(ee_player *pl, uint32_t now);
internal void intel_new_game(int from_save);
internal void econ_new_game(void);
internal void attack_new_game(void);
internal void aim_new_game(void);
internal void landing_new_game(void);
internal void navy_new_game(void);
internal void bunker_new_game(void);
internal void teleporter_new_game(void);   // ai/teleporter.c
internal void defence_new_game(void);
internal void spent_walls_new_game(void);   // ai/spentwalls.c
internal void gate_lock_new_game(void);   // ai/gatelock.c
internal void gate_chains_new_game(void);   // engine/gate_chain.c
internal void wall_posts_new_game(void);   // ai/wallposts.c
internal void wall_posts_tick(ee_player *pl, unsigned idx, uint32_t now);
internal void gate_lock_tick(ee_player *pl, unsigned idx, uint32_t now);
internal void counter_fire_new_game(void);   // ai/counterfire.c
internal void sites_new_game(void);
internal void intel_install(void);
internal void landing_install(void);
internal void navy_install(const char *autotest_ini);
internal PRINTF_LIKE(1, 2) void log_line(const char *fmt, ...);
internal BOOL install_srand(void);
#include "base/ini.c"
#include "settings/settings.c"   // the settings: ageofai.ini's keys as rows, read once into g_set
#include "engine/game_settings.c"   // the game's settings in eesettings.ini (loaded with the engine: early_start)
#include "engine/scenario_ai.c"
#include "game/world.c"
#include "ai/econ_rows.c"

internal char __thiscall hook_compute_targets(ee_resource_mgr *rm) {
    log_state(rm, "pre_targets", game_time());
    char changed = resource_mgr_compute_targets(rm);
    if (!is_vanilla(resource_mgr_player(rm))) { econ_targets(rm); mine_fill(rm); cz_targets(rm); wf_targets(rm); ap_targets(rm); }   // mines.c: every mine slot; citizens.c
    log_state(rm, "post_targets", game_time());
    return changed;
}

internal char __thiscall hook_assign_citizens(ee_resource_mgr *rm) {
    if (is_vanilla(resource_mgr_player(rm))) {
        char r = resource_mgr_assign_citizens(rm);
        log_state(rm, "post_assign", game_time());
        return r;
    }
    econ_fields(rm);   // farm fields (econ.c)
    citizens_safety(rm, 1);   // away from known enemy towers (attack.c)
    food_hunt(rm);   // idle citizens to animals (food.c)
    char r = resource_mgr_assign_citizens(rm);
    econ_rebalance(rm);
    food_pull(rm);   // gatherers back to food (food.c)
    log_state(rm, "post_assign", game_time());
    return r;
}

#include "test/memdump.c"


// the player each AI's personality and settings were applied to (reset by hook_game_start: the next game's player
// can sit at the same address - its settings were skipped, a hard AI kept the game's cheat)
internal void *g_settings_done[PLAYER_SLOTS];
// Called every AI tick; logs a heartbeat row per player every 10 s of game time. game: the game's own resource
// manager update in its middle (hook_rm_update) - 0 from cp_update_own, the game's computer player off
internal void work_lists_once(ee_player *pl);   // ai/econ.c, included below
internal void rm_tick(ee_resource_mgr *rm, uint32_t now, int game);
internal void __thiscall hook_rm_update(ee_resource_mgr *rm, uint32_t now) { rm_tick(rm, now, 1); }
internal void rm_tick(ee_resource_mgr *rm, uint32_t now, int game) {
    static uint32_t last[PLAYER_SLOTS];
    static uint8_t dumped[PLAYER_SLOTS];   // bit0: 10 s snapshot taken, bit1: 60 s snapshot taken
    ee_player *pl = resource_mgr_player(rm);
    g_grid_viewer = pl && !is_vanilla(pl) && honest_vision_on() ? pl : NULL;   // its turn: the others' foundations unseen (game/grid.c; honest_vision)
    if (pl) {
        unsigned idx = pslot(player_get_index(pl));
        ctl_note_player(pl);
        if (g_settings_done[idx] != pl) {   // the personality first: its style (ai_style=1) is part of the settings
            g_settings_done[idx] = pl;
            if (!is_vanilla(pl)) {
                persona_assign(pl);
                settings_apply(pl);
                work_lists_once(pl);   // econ.c THE CITIZENS COUNTED TWICE AFTER A LOAD
            }
        }
        if (!is_vanilla(pl)) persona_tick(pl, idx, now);   // its title and civilization's name, every 10 s
        takeover_tick(pl);   // after the first turn's settings: a handover's stand-in paces as it must from its first turn
        if (now < 5000) dumped[idx] = 0;   // new game in the same session

        // Diagnostics: log the managers' one-time setup flags at game start. (An early theory blamed
        // them for the scenario bug - wrong; the real cause is the scenario flag, see hook_cp_update.)
        static uint8_t fixed[PLAYER_SLOTS];
        if (now >= 5000) fixed[idx] = 0;
        void *cm = resource_mgr_get_owner(rm);
        if (now < 2000 && !fixed[idx]) {
            fixed[idx] = 1;
            uint8_t *flags[3] = {
                civ_mgr_setup_done_at(cm),
                build_mgr_initialized_at(civ_mgr_get_build_mgr(cm)),
                research_mgr_initialized_at(civ_mgr_get_research_mgr(cm)),
            };
            if (g_log) {
                os_lock_enter(&g_lock);
                fprintf(g_log, "# start: P%d t=%u flags cm75=%d bm148=%d rs118=%d\n",
                        idx, now, *flags[0], *flags[1], *flags[2]);
                fflush(g_log);
                os_lock_leave(&g_lock);
            }
            autotest_first_tick(pl);   // test overrides (after settings_apply above)
        }
        if (!(dumped[idx] & 1) && now >= 10000) { dumped[idx] |= 1; dump_player(rm, now); }
        if (!(dumped[idx] & 2) && now >= 60000) { dumped[idx] |= 2; dump_player(rm, now); }
        if (now < last[idx] || now - last[idx] >= 10000) {
            last[idx] = now;
            log_state(rm, "tick", now);
        }
    }
    raid_list_turn(pl);   // attack.c THE TURN'S SOLDIERS: from here nothing of the others' changes until its end
    if (game) resource_mgr_update(rm, now);
    if (pl) armies_resolve();
    if (pl && !is_vanilla(pl)) ai_selection_clear(pl);   // game/api/messages.c A COMPUTER PLAYER'S SELECTION EMPTIED (a save's too)
    if (pl && is_vanilla(pl)) vanilla_tick(pl, now);   // the game's own AI: only the mod's log lines (attack.c)
    else if (pl) { intel_tick(pl, now); econ_tick(pl, now); attack_tick(pl, now); landing_tick(pl, now); navy_tick(pl, now);
                wf_tick(pl, now); army_plan_tick(pl, pslot(player_get_index(pl)), now); }
    if (pl) ecolog_tick(pl, now);
    if (pl) cz_tick(pl, now);
    if (pl) am_tick(pl, now);
    if (pl) mt_tick(pl, now);
    if (pl) mass_tick(pl, now);
    if (pl) cover_tick(pl, now);
    if (pl) stage_tick(pl, now);
    if (pl) armies_tick(pl, now);
    if (pl && !is_vanilla(pl)) gate_lock_tick(pl, pslot(player_get_index(pl)), now);   // gatelock.c: its gates locked while an enemy stands before them
    if (pl && !is_vanilla(pl)) garrison_tick(pl, now);
    if (pl && !is_vanilla(pl) && (game || player_ai_toggle(pl, SM_AIT_ATTACK))) airstrike_tick(pl, now);
    if (pl && !is_vanilla(pl) && (game || player_ai_toggle(pl, SM_AIT_ATTACK))) atomic_tick(pl, now);   // (after it: its picture of the anti-air)
    if (pl && !is_vanilla(pl) && !game) airguard_tick(pl, now);   // airguard.c: anti-air buildings and fighters (the game's computer player off)
    if (pl && !is_vanilla(pl) && !game) balloon_tick(pl, now);   // balloon.c: a balloon over the enemy's land
    if (pl && !is_vanilla(pl) && !game) holy_tick(pl, now);   // holy.c: priests and prophets (the game's computer player off)
    if (pl && !is_vanilla(pl) && !game) heroes_tick(pl, now);   // heroes.c: strategists and warriors (the same)
    if (pl && !is_vanilla(pl)) returns_tick(pl, now);   // returns.c: what each kind of force kills and loses for what is fielded
    if (pl && !is_vanilla(pl)) plans_tick(pl, now);     // plans.c: the strategy plan
    if (pl && !is_vanilla(pl)) skirmish_tick(pl, now);
    if (pl && !is_vanilla(pl)) wonders_tick(pl, now);   // before the territories and the stations, which read it
    if (pl && !is_vanilla(pl)) tv_tick(pl, pslot(player_get_index(pl)), now);
    if (pl && !is_vanilla(pl) && !game) shelf_off_tick(pl, now);   // bunker.c: the citizens' shelf (the game's computer player off)
    if (pl && !is_vanilla(pl) && !game) citizens_safety(rm, 0);   // attack.c: back from raiders, out of an overrun base (the game's citizen assignment called it)
    // a scenario's AI toggles (player_ai_toggle; the game's own computer player tests its own the same way): Gather off -
    // nobody is sent to work (those working go on), Build/Repair off - nothing built, no town or outpost founded
    // (expand.c); Attack and Explore: stations.c; Active off: no update of its is called at all
    int gather = pl && player_ai_toggle(pl, SM_AIT_GATHER), builds = pl && player_ai_toggle(pl, SM_AIT_BUILD_REPAIR);
    if (pl && !is_vanilla(pl) && !game && gather) work_tick(pl, rm, now);   // work.c: nobody else sends a citizen to work then
    if (pl && !is_vanilla(pl) && !game) explore_tick(pl, rm, now);   // explore.c: what it hasn't explored (honest_map) - after the work's look it reads
    if (pl && !is_vanilla(pl) && !game && builds) founding_tick(pl, now);   // founding.c: after the explored map's count it reads, before the building it holds
    if (pl && !is_vanilla(pl) && !game && builds) build_tick(pl, rm, now);   // build.c: nor builds anything
    if (pl && !is_vanilla(pl) && !game && builds) creep_tick(pl, now);   // creep.c: towers laid at an enemy's buildings
    if (pl && !is_vanilla(pl) && !game && builds) wonder_build_tick(pl, now);   // wonder_build.c: its own Wonders
    if (pl && !is_vanilla(pl) && !game) exits_tick(pl, now);   // exits.c: before research picks a building - a stuck one it skips
    if (pl && !is_vanilla(pl) && !game) research_tick(pl, now);   // research.c: nor researches, nor reaches an epoch
    if (pl && !is_vanilla(pl) && !game) wall_posts_tick(pl, pslot(player_get_index(pl)), now);   // wallposts.c: behind its walls, before the stations send them out
    if (pl && !is_vanilla(pl) && !game) stations_tick(pl, now);   // stations.c: the soldiers by territory, in place of the one force
    if (pl && !is_vanilla(pl) && !game) tactics_tick(pl, now);   // tactics.c: after the stations sent them, the targets in a fight
    if (pl && !is_vanilla(pl) && !game) teleporter_tick(pl, now, builds);   // teleporter.c: after the stations' look, whose marches it takes
    if (pl && !is_vanilla(pl)) news_tick(pl, pslot(player_get_index(pl)), now);   // news.c: its pushes and territories, for its lines
    if (pl && (game || is_vanilla(pl) || builds)) expand_tick(pl, now);
    if (pl && !is_vanilla(pl) && !game) storm_tick(pl, now);   // storms.c: last, its order the one a ship in a storm carries out
    if (pl) tw_tick(pl, now);
    if (pl) ai_overlay_tick(pl, now);
    if (pl) territory_tick(now, g_set.territories_log);
    g_grid_viewer = NULL;
    raid_list_turn(NULL);
    g_rm_seen = 1;
    autotest_tick(now);
}

#include "test/autotest.c"


// Game start: EEGameState::Start(setup, ?) 0x52599B, thiscall on 0x917588, called once at 0x4CEC14.
// setup+0x3D8 = mode (0 random map, 3 editor test-play, 2 saved game, 4 campaign, other = scenario from
// Scenarios\), setup+0x3A8 = UString file name (char* at +0x3AC). With scenario_mode=1 a -loadgame start
// is switched to the scenario path, loading Scenarios\<name>.scn - the path where editor scenarios break.

// ageofai_log.csv in normal play: over 20 MB at the start of a session or a game (a long game writes ~10 MB), it
// becomes ageofai_log.old.csv (the older one deleted) and a new log starts - it was appended to forever. Autotest
// keeps the whole log (the tests and scripts parse it). At a game start the log is open and other threads write to
// it (the render and window threads, the pipe, the crash handler - not all under g_lock): it is copied and cut to 0
// in place, the FILE stays the same (closed and reopened, a writer without the lock wrote into a freed FILE). The
// CRT locks the stream for each call; _lock_file keeps the others out between the copy and the cut.
#define LOG_ROTATE_BYTES (20u << 20)
internal char g_log_path[MAX_PATH];
internal BOOL log_copy(const char *from, const char *to) {   // CopyFile can't: the log is open for writing
#ifdef _WIN32
    HANDLE a = CreateFileA(from, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (a == INVALID_HANDLE_VALUE) return FALSE;
    HANDLE b = CreateFileA(to, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    BOOL ok = b != INVALID_HANDLE_VALUE;
    static char buf[65536];
    DWORD got, put;
    while (ok && ReadFile(a, buf, sizeof buf, &got, NULL) && got) ok = WriteFile(b, buf, got, &put, NULL) && put == got;
    if (b != INVALID_HANDLE_VALUE) CloseHandle(b);
    CloseHandle(a);
    return ok;
#else   // Linux/macOS: a file open for writing reads as any other (no share modes)
    FILE *a = os_fopen(from, "rb");
    if (!a) return FALSE;
    FILE *b = os_fopen(to, "wb");
    BOOL ok = b != NULL;
    static char buf[65536];
    size_t got;
    while (ok && (got = fread(buf, 1, sizeof buf, a)) > 0) ok = fwrite(buf, 1, got, b) == got;
    if (b && fclose(b)) ok = FALSE;
    fclose(a);
    return ok;
#endif
}
internal void log_rotate(void) {
    os_file_data fa;
    if (g_autotest || !g_log_path[0] || !os_file_info(g_log_path, &fa)
        || (!fa.nFileSizeHigh && fa.nFileSizeLow < LOG_ROTATE_BYTES)) return;
    char old[MAX_PATH];
    os_strcpyn(old, g_log_path, sizeof old - 8);
    char *dot = strrchr(old, '.');
    if (!dot) return;
    os_strcpy(dot, ".old.csv");
    os_lock_enter(&g_lock);
    BOOL ok;
    if (!g_log) ok = os_file_move(g_log_path, old);   // the session start: not open yet
    else {
#ifdef _WIN32
        _lock_file(g_log);
        fflush(g_log);
        ok = log_copy(g_log_path, old) && !_chsize(_fileno(g_log), 0);   // "a": the next write goes to the (new) end
        _unlock_file(g_log);
#else
        flockfile(g_log);
        fflush(g_log);
        ok = log_copy(g_log_path, old) && !ftruncate(fileno(g_log), 0);   // "a": the next write goes to the (new) end
        funlockfile(g_log);
#endif
    }
    if (g_log) {
        fprintf(g_log, "# log: %lu MB moved to %s%s\n", (unsigned long)(fa.nFileSizeLow >> 20), old,
                ok ? "" : " - FAILED");
        fflush(g_log);
    }
    os_lock_leave(&g_lock);
}

internal int unit_types_load(void);   // unitnames.c
internal void crash_box_again(void);   // engine/crash_box.c
internal void day_night_new_game(int mode);   // engine/day_night.c
internal void game_ai_new_game(int mode, int loading);   // ai/econ.c: the game's computer player in a scenario
internal void game_rules_new_game(int mode, const ee_setup *setup, int loading);   // engine/game_rules.c: the Age of AI variant's rules
internal void civ_powers_new_game(int mode, int loading);   // engine/civ_powers.c: AoC's civilization powers in a skirmish
internal char __thiscall hook_game_start(ee_game_state *state, ee_setup *setup, void *p2) {
    char *name = (char *)string_text(setup_map_name_at(setup));   // the UString's characters
    int mode = setup_get_mode(setup);
    log_rotate();
    crash_box_again();   // the crash box's filter in front again (a filter set since replaced)
    if (g_log) {
        os_lock_enter(&g_lock);
        fprintf(g_log, "# game start: mode=%d name=\"%s\" game_type=%d\n", mode, name ? name : "(null)", *game_type_var());
        // raw setup struct (16 player slots of 0x38 bytes, then game settings up to ~0x410)
        for (int o = 0; o < 0x420; o += 32) {
            fprintf(g_log, "# setup +%03x:", o);
            for (int k = 0; k < 32; k++) fprintf(g_log, "%s%02x", (k & 3) ? "" : " ", ((uint8_t *)setup)[o + k]);
            fputc('\n', g_log);
        }
        for (int i = 0; i < (int)setup_slots(); i++) {   // the slot's name: a UString (string_text: its characters)
            const char *pn = string_text(setup_slot_name_at(setup_slot_at(setup, i)));
            fprintf(g_log, "# setup slot %d type=%d name=\"%s\"\n", i, setup_slot_get_type(setup_slot_at(setup, i)), pn ? pn : "");
        }
        fprintf(g_log, "# setup seed(world+0x54)=%u\n", game_get_ui() ? ui_get_seed(game_get_ui()) : 0);
        fflush(g_log);
        os_lock_leave(&g_lock);
    }
    // a test's random map: from the -loadgame start's setup, or (multiplayer, test/netgame.c) the lobby's
    // - a fresh game now (mode 0) under a new name: the name's old characters are freed by its ustring_set, so both are
    // read again, else the save's paths below ran for it (intel's and the armies' after-load passes: the AIs remembered
    // every enemy building at minute 1; persist_load on the freed name)
    if (g_autotest && g_rm.map[0] && (mode == 2 || g_net.mode)) {
        randmap_rewrite(setup);
        name = (char *)string_text(setup_map_name_at(setup));
        mode = setup_get_mode(setup);
    }
    if (g_autotest) mp_game_start();
    if (g_autotest && g_auto.scenario_mode && mode == 2 && name) {
        size_t n = strlen(name);
        if (n > 4 && !os_strcmpi(name + n - 4, ".ees")) memcpy(name + n - 4, ".scn", 4);   // same length, in place
        setup_set_mode(setup, 1);
        mode = 1;   // a scenario's start from here on, as one from the menu: no save's paths
        log_line("# game start: switched to scenario mode, loading Scenarios\\%s\n", name);
    }
    unit_types_load();   // the game's types by name (UT(B_FARM) ...) before any AI code runs - the data is loaded by now
    // the last game's AI players are gone: a second game in one session (loading capittest after an autosave)
    // crashed in world_scan on a stale g_players entry for a slot the new game has no AI in
    memset(g_players, 0, sizeof g_players);
    memset(g_settings_done, 0, sizeof g_settings_done);
#ifdef EE_MOD_NATIVE
    game_synced_personalities();   // the game's own (the host's in multiplayer), before anything plans with them
#endif
    personas_game_start();   // a saved game's personalities go with it: the files' again (the save below may bring its own)
    scripts_new_game(setup);   // a test's scripts: their game.setup blocks choose for the planning below
    personas_old_free();
    persona_new_game(setup);   // personalities and their colours, before the game creates the players
    if (!g_set.vanilla_compatible) {   // (vanilla_compatible: a PC without the mod knows no such message)
        mod_msg_register();        // the mod's own message (game/api/messages.c), on every PC before a message can come
        mod_msg_on(MOD_MSG_TEST, modmsg_test_seen);
    }
    diplo_new_game();
    treaty_new_game();
    gate_chains_new_game();
    chat_new_game();
    llm_new_game();
    intel_new_game(mode == 2);
    // the systems' per-game state: game times start over and the units, subgroups and players are new objects that
    // can reuse the last game's addresses (the "time went backwards" checks in the ticks stay as a fallback)
    econ_new_game();
    ecolog_new_game();
    attack_new_game();
    aim_new_game();
    shipturns_new_game();
    collide_new_game();
    uc_remains_new_game();   // engine/collect_remains.c: a load's wrecks not yet put in let go
    groupmove_new_game();
    build_retry_new_game();
    work_places_new_game();
    walls_new_game();
    os_atomic_inc(&g_game_starts);
    editor_undo_new_game();
    overlay_clear();        // the last game's shapes (base/overlay.c)
    editor_orders_hide();   // the editor's selected units' orders not drawn over a game (the editor's panel draws them again)
    units_first_new_game();
    danger_new_game();
    neutral_new_game();
    landing_new_game();
    navy_new_game();
    bunker_new_game();
    teleporter_new_game();
    early_new_game();
    site_forts_new_game();
    food_new_game();
    mines_new_game();
    cz_new_game();
    wf_new_game();
    am_new_game();
    mass_new_game();
    cover_new_game();
    stage_new_game();
    armies_new_game(mode == 2);
    garrison_new_game();
    territories_new_game();
    wonders_new_game();
    wonder_build_new_game();
    watch_new_game();
    work_new_game();
    explore_new_game();
    founding_new_game();
    savings_new_game();
    build_new_game();
    research_new_game();
    stations_new_game();
    news_new_game();
    takeover_new_game();
    airguard_new_game();
    carriers_new_game();
    holy_new_game();
    heroes_new_game();
    creep_new_game();
    airstrike_new_game();
    atomic_new_game();
    skirmish_new_game();
    spoils_new_game();
    expand_new_game();
    ferry_new_game();
    crossing_new_game();
    tw_new_game();
    ap_new_game();
    mt_new_game();
    defence_new_game();
    spent_walls_new_game();
    gate_lock_new_game();
    wall_posts_new_game();
    counter_fire_new_game();
    sites_new_game();
    int sim = !g_set.vanilla_compatible;   // (vanilla_compatible: the game's own)
    if (sim) game_rules_new_game(mode, setup, 1);
    if (sim) civ_powers_new_game(mode, 1);   // civ_powers.c: the same - a saved game's from its file
    if (sim) game_ai_new_game(mode, 1);   // econ.c: the game's computer player in a scenario (game_ai_scenarios) - a save's from its file:
    if (mode == 2) { persist_load(name); personas_loaded(); takeover_loaded(); }   // a saved game: the mod's state from its .ageofai file
    if (sim) game_ai_new_game(mode, 0);
    if (sim) civ_powers_new_game(mode, 0);
    if (sim) game_rules_new_game(mode, setup, 0);   // ... in force before the world is made: its units' hit points
    char r = game_state_start(state, setup, p2);
    day_night_new_game(setup_get_mode(setup));   // a random map's light at its first step (a test's random map: mode 0 now)
    // counted again once the new world is there: the render thread can draw the old one between the load's steps and
    // keep what it made then (the bent objects, the kept records) under the count from above - and the new map often
    // takes the old one's address, so that check passes too (the player's game of 2026-11-13: a save loaded from
    // inside another game, bent copies of the last game's models drawn with the new ones' vertex counts)
    os_atomic_inc(&g_game_starts);
    log_line("# game start returned %d\n", r);
    return r;
}

#include "game/unitnames.c"
#include "game/roles.c"
#include "test/control.c"
#include "game/grid.c"
#include "game/reachmap.c"   // the terrain as a coarse graph: who can walk from where to where (fronts)
#include "game/packing.c"    // the rules a packed building keeps, over a view of the ground (the AI's, the town start's)
#include "game/territory.c"  // the map split into territories: the ground an AI reasons on (read only so far)
#include "game/danger.c"     // each player's map of enemy reach (danger_routes): the AI fills it, the route search reads it
#include "base/watch.c"
#include "test/trace.c"
#include "ai/settings.c"
#include "voice/chat.c"
#include "test/scen.c"
#include "ai/sites.c"
#include "ai/packing.c"
#include "ai/priority.c"
#include "ai/econ.c"
#include "ai/savings.c"       // THE SAVINGS: each pool's one saving - the soldiers', the warships'
#include "ai/claims.c"   // orders by priority: who may give a unit an order, a claim's stance (ships, citizens)
#include "ai/attack.c"
#include "ai/stats.c"
#include "ai/defence.c"
#include "ai/ringfit.c"       // the town ring's line fitted to the ground: a smallest cut, gates where its ways cross it
#include "ai/counterfire.c"
#include "ai/forces.c"
#include "ai/landing.c"
#include "ai/bunker.c"
#include "ai/early.c"
#include "ai/food.c"
#include "ai/mines.c"
#include "ai/citizens.c"
#include "ai/army.c"
#include "ai/intel.c"
#include "script/expr.c"
#include "game_script/constants.c"
#include "ai/contact.c"   // FIRST CONTACT: who has met whom (no diplomacy between strangers)
#include "voice/persona.c"
#include "voice/texts.c"
#include "voice/persona_set.c"   // the personalities in a saved game, and read again from their files
#include "ai/memory.c"   // the AIs' memory: their opinions of the players, made of events
#include "ai/diplo.c"
#include "ai/ideology.c" // IDEOLOGIES: what players do to others, as each AI judges it by its own
#include "ai/regard.c"   // how each AI sees each player: protector, threat, prey ... (strength, opinion, trust)
#include "ai/treaty.c"
#include "ai/trade.c"
#include "ai/supplies.c"  // A VASSAL ASKS FOR SUPPLIES: what it can neither mine nor trade for, of its lord
#include "ai/vassals.c"   // VASSALS FOLLOW THEIR LORD: its wars and peaces are theirs
#include "ai/haggle.c"   // HAGGLING: hints instead of prices, annoyance by bad offers, the AI's counter-offers
#include "ai/quiet.c"    // A QUIET WAR: no demands where nobody fights - peace offered there, protection at peace
#include "ai/mediate.c"  // PEACE BETWEEN OTHERS: a player's peace with one who is not in the treaty, both asked
#include "game_script/relations.c"
#include "game_script/units.c"
#include "game_script/texfix.c"   // texfix.eeai
#include "test/scripts.c"
#include "ai/navy.c"
#include "ai/fleet.c"
#include "ai/mass.c"
#include "ai/expand.c"
#include "ai/towns.c"
#include "ai/fronts.c"
#include "ai/transports.c"
#include "ai/metal.c"
#include "ai/cover.c"
#include "ai/stage.c"
#include "ai/army_view.c"
#include "ai/armies.c"
#include "ai/garrison.c"
#include "ai/territories.c"   // the territories as an AI sees them: the citizens of one being lost
#include "ai/spentwalls.c"    // spent walls: its wall pieces on no plan that close nothing taken down, those under enemy towers up
#include "ai/gatelock.c"      // its gates locked while an enemy stands before them and it doesn't want to go through
#include "ai/work.c"          // the citizens' work by territory: the mod's own, while the game's computer player is off
#include "ai/produce.c"       // production by territory: which production building, in which territory (build.c lays it)
#include "ai/watch.c"         // its own ground out of its sight: patrols' patches (stations.c), watch towers' places (build.c)
#include "ai/clearing.c"      // clearing ground: buildings no longer of use taken down where a wanted one finds no spot (build.c)
#include "ai/build.c"         // building by territory: fields, a Settlement and a tower by every mine - the same
#include "ai/landclaim.c"     // THE CLAIM ON ANOTHER'S MINE: no mine left to settle, so it wants a neighbour's - said, traded for, demanded
#include "ai/mining.c"        // MINING RIGHTS: a vassal asks to work a mine of its lord's, and leaves it when the lord's own citizens come
#include "ai/friendly.c"      // FRIENDLY FIRE: losses to an ally, a lord, a vassal or one at peace protested against
#include "ai/trespass.c"      // THE TRESPASSER TOLD: soldiers at peace on an AI's ground warned off, then an ultimatum
#include "ai/scheme.c"        // THE SCHEME: a war on one at peace prepared in secret - army, towers, a Barracks by the border
#include "ai/deeds.c"         // what an AI does of its own accord: its personality's on_second, and the deeds it asks for there
#include "ai/research.c"      // research by rank: the Town Center's, University's and Hospital's, the fielded lines', the epoch, the rest
#include "ai/exits.c"         // the exits: a production building's way out kept clear of the AI's idle units
#include "ai/scen_targets.c"   // a scenario's attack and defend targets (the trigger Modify AI Military Target)
#include "ai/wonders.c"       // the answer to enemy Wonders: one of them brought down before they win the game
#include "ai/explore.c"       // exploring what it hasn't explored: the food search, the base scout, the scouts' goals
#include "ai/founding.c"      // the founding: no town, citizens aboard or on foot - the sea and the lands explored for a place before the town
#include "ai/stations.c"      // the force by territory: stations by the shares, giving, pushes, scouts
#include "ai/tactics.c"       // in the fight: which enemy each soldier goes for
#include "ai/wallposts.c"     // its soldiers behind a wall, those that fire over it by it, while an enemy stands beyond
#include "ai/crossing.c"      // the crossing: what a transport risks on its way over, and the way it takes
#include "ai/ferry.c"         // the ferry service: soldiers and citizens to the lands across the water that want them
#include "ai/teleporter.c"    // Art of Conquest's Teleporter: one built, far marches and soldiers for other lands through it
#include "ai/news.c"          // the news: its pushes and territories as situations of its lines (attack, territory_lost ...)
#include "ai/convoy.c"        // the transports at sea: to a beach under fire (lifeboat), escorts asked of the squadrons
#include "ai/squadrons.c"     // the warships by sea: main squadrons by zone, scouts and raiders, submarine hunters
#include "ai/storms.c"        // ships out of an enemy's storm (the prophet's hurricane)
#include "ai/airstrike.c"
#include "ai/atomic.c"        // the atomic bombers: a blast worth its price, none of its own side in it, a way it survives
#include "ai/atomic_mass.c"   // ... and many of them in together at what stands behind guns
#include "ai/airguard.c"      // the air guard: anti-air buildings and fighters while the game's computer player is off
#include "ai/balloon.c"       // the balloon: a look at the enemy's land from the air - the airports above all
#include "ai/wingmen.c"       // the wingmen: a bombers' wing's escort - pure fighters over its position, at the enemy's aircraft
#include "ai/carriers.c"      // the carriers: behind the fleets, their planes at enemy aircraft and ships (navy.c NR_CARR)
#include "ai/returns.c"       // the returns: what each kind of force kills and loses for what it fields (the strategy plans' step 1)
#include "ai/wonder_build.c"  // its own Wonders: for what they give, and to win by them
#include "ai/plans.c"         // the strategy plans: the levers by the plan, picked by the leanings and changed on the returns
#include "ai/holy.c"          // priests and prophets while the game's computer player is off
#include "ai/heroes.c"        // strategists and warriors, the same
#include "ai/creep.c"         // tower creep: towers laid at an enemy's buildings, the same
#include "ai/skirmish.c"
#include "ai/spoils.c"
#include "test/takeover.c"   // `handover`: the human player's empire to a new computer player
#include "ai/ai_overlay.c"   // the AI's tactical map (the overlay's layer "ai")
#include "engine/civ_powers.c"   // AoC's civilization powers off in skirmishes ([general] skirmish_civ_powers) - its flag is saved
#include "engine/energy_walls.c"   // AoC's space walls' energy fields where the game left them out (a scenario's walls)
#include "engine/build_menu.c"   // AoC's space buildings' buttons off the sea ones' slots in the citizens' build menu
#include "engine/type_fixes.c"   // AoC's type data set right: the Robotic Farm gets the slope rule (it levels its ground)
#include "persist.c"
#include "engine/aim.c"
#include "engine/ground_change.c"   // the ground changed: who keeps what is made of it asks where
#include "engine/camera.c"
#include "engine/godmode.c"   // godmode: the whole map, any player's units and buildings as this PC's own (playas)
#include "base/headless_win.c"
#include "engine/pop_limit.c"   // [general] population_limit_max: the setup's most raised in the game data (display.c's frame hook)
#include "engine/damage.c"   // [ai_base] damage_to_humans, damage_to_ais: the difficulty's damage tables
#include "engine/mp_block.c"   // [general] multiplayer: the main menu's Multiplayer button
#include "engine/mp_settings.c"   // a multiplayer game: every PC's mod and settings alike before the host's Start
#include "engine/day_night.c"   // [display] skirmish_day_night, skirmish_start_hour
#include "engine/clear_game.c"   // the quit holds off the scenario editor's simulation before the communications go
#include "engine/ship_masts.c"   // a ship's model taken apart: its hull, its masts with their rigging
#include "engine/ground_climate.c"   // the map's climate and rock, kept and saved: the cliffs' rock and frost by them
#include "engine/display.c"
#include "engine/quake_shake.c"    // an earthquake shakes the view, not the camera ([camera] quake_shake)
#include "engine/crash_box.c"   // [general] crash_dialog: a crash stays open in a box, a memory dump of it
#include "engine/hold_profile.c"
#include "engine/playername.c"
#include "engine/sound.c"
#include "engine/area_effects.c"   // the area effects' list: looked through and made again in turns
#include "engine/music_guard.c"   // the music thread's segment lookup checked: a freed segment state is left alone
#include "engine/stat_graphs.c"
#include "engine/select.c"
#include "engine/cards.c"
#include "engine/shiproute.c"
#include "engine/turns.c"
#include "engine/collide.c"
#include "engine/meat.c"
#include "engine/groupmove.c"
#include "engine/buildretry.c"
#include "engine/work_places.c"   // a click on a silo or a mine: only as many citizens as it has places for
#include "engine/unitsfirst.c"
#include "engine/herds.c"         // the pipe's and scripts' herds: the map's animals into herds (their AI: walking, breeding)
#include "engine/herd_area.c"     // a herd's area set to its animals' before each of its turns ([patches] herd_area)
#include "engine/drawlist.c"
#include "engine/collect.c"
#include "engine/sight.c"
#include "engine/asg_queue.c"
#include "engine/foundation_check.c"   // a foundation whose tech its player's tree lacks: not looked at again (a crash)
#include "engine/offmap.c"
#include "engine/reload.c"
#include "engine/queue_refund.c"   // the last order of a queue refunded too ([patches] queue_refund)
#include "engine/lob.c"
#include "engine/gate_chain.c"   // a gate whose five pieces no longer hang together taken down before the step reads through it
#include "engine/data_order.c"
#include "engine/walls.c"
#include "engine/editor_place.c"
#include "engine/editor_formation.c"
#include "engine/editor_undo.c"
#include "engine/editor_orders.c"
#include "engine/editor_search.c"
#include "engine/editor_camera.c"
#include "engine/game_strings.c"    // the mod's words for numbers of the game's language file
#include "engine/terrain_cliffs.c"
#include "engine/terrain_palette.c"
#include "engine/terrain_dialog.c"   // the terrain colour screen's type (its screen: screens/terrain_colour.c)
#include "engine/terrain_filter.c"
#include "engine/map_file.c"
#include "engine/setup_rows.c"     // the skirmish setup: 16 players, and the last one's players again
#include "engine/mapgen.c"         // the mod's own map types in the game's list, their maps made here whole
#include "engine/game_rules.c"     // the mod's own game variant, its rules ([game_rules])
#include "engine/map_sizes.c"      // map sizes past Gigantic in the game's lists
#include "engine/mapgen_ask.c"     // the mod's map type's options asked for, in the editor and on the game setup screen
#include "engine/mapgen_button.c"  // ... and on the game setup screen: its options button
#include "voice/llm.c"
#include "screens/screen.c"      // what the mod's own screens are made of: their controls, scale, scrolling columns
#include "screens/diplomacy.c"   // the mod's own diplomacy screen
#include "screens/options.c"     // a screen of options: a section's keys in rows
#include "screens/map_options.c" // the Age of AI map's options with their preview
#include "screens/rule_options.c"   // the Age of AI game variant's rules
#include "screens/colour_pick.c"    // the colour screens' picker: square, hues, fields, the colours used last
#include "screens/terrain_colour.c" // the scenario editor's terrain colours: a type of the map's own
#include "screens/player_colour.c"  // the setup's colour square: the player's own colour
#include "test/testcmd.c"
#include "test/testopp.c"
#include "test/landop.c"   // LAND OPPONENT: archers with a horse screen (tests)
#include "test/fleetmove.c"
#include "test/ecolog.c"
#include "test/dxprobe.c"


// No ageofai\ageofai.ini in the game folder: tell the player and stop, instead of running on built-in defaults nobody
// tested as a whole (the defaults in the code are only for keys missing from an existing, older file).
// Runs inside DllMain: the engine loads its DLLs at runtime (user32 is up), and TerminateProcess skips the
// other DLLs' detach handlers, which would run under the loader lock.
internal void config_missing(const char *ini) {
    char msg[MAX_PATH + 512];
    os_sprintf(msg, "Empire Earth: Age of AI (ageofai.dll) needs its settings file:\n\n%s\n\n"
                   "Copy ageofai.ini from the mod's config folder into the folder ageofai next to Empire Earth.exe, or "
                   "delete ageofai.dll to play without the mod.\n\nEmpire Earth will close now.", ini);
    if (!g_autotest)   // a headless test has nobody to click the box: it quits at once (run_test.ps1 checks first)
#ifdef _WIN32
        MessageBoxA(NULL, msg, "Empire Earth: Age of AI - ageofai.ini missing", MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND);
#else   // Linux/macOS: no message box of the mod's - the terminal's error output
        fprintf(stderr, "%s\n", msg);
#endif
    os_exit_now(1);
}

// Autotest: [autotest] config = the ageofai.ini to play with, ai_dir = the personality folder, each absolute or
// relative to the game folder; unset = ageofai.ini in <game>\ageofai\ and <game>\ageofai\personalities\ as in
// normal play. Every reader of the settings
// goes through g_aimod_ini / g_ai_dir, so the whole file ([general], [ai_base], the difficulties, [display], [llm] ...)
// comes from the chosen one. The personality folder otherwise: ageofai.ini [general] ai_dir (the same path rules), so a
// developer's game reads the repository's files (ai_dir = _aimod\config\personalities) instead of a copy. A folder that
// isn't there: <game>\ageofai\personalities\, told in the log (g_ai_dir_why). config_paths picks the file, config_ai_dir
// the folder once the settings are read.
internal char g_ai_dir_why[MAX_PATH + 64];
internal void game_path(const char *v, char *out, int cap) {   // absolute, or relative to the game folder; '/' as '\'
#ifdef _WIN32
    if (v[1] == ':' || (v[0] == '\\' && v[1] == '\\')) os_strcpyn(out, v, cap);
    else snprintf(out, cap, "%s%s", g_game_dir, v);
    for (char *c = out; *c; c++) if (*c == '/') *c = '\\';
#else   // absolute from /; a path written on Windows (..\..\x) read with this system's separator
    if (v[0] == '/') os_strcpyn(out, v, cap);
    else snprintf(out, cap, "%s%s", g_game_dir, v);
    for (char *c = out; *c; c++) if (*c == '\\') *c = '/';
#endif
}
// THE GAME'S COMPUTER PLAYER OFF ([ai_base] aoai_enabled = 1; [autotest] v_game_ai for the variant players). The player,
// 2026-11-14: "can we disabel the ingame ai flat now? even if many thing wont work directly, i wnat a clean slate, we
// have neough systems in place to rebuild now". EEComputerPlayer::update (0x43F91A) is all the game's AI: its first
// update's setups (the resource zones, the managers' own), the attention, the expansion, the civilization manager
// with every manager under it (citizens' work, building, research and epochs, unit requests, walls), the combat
// manager (attacks, defence, groups) and the explorers. With aoai_enabled on it runs once for one of the mod's players -
// the first update, for the setups the mod's code reads - and never again: the mod's own ticks (rm_tick, without the
// game's resource manager update in their middle) are all that plays it. What the mod did by vetting or feeding the
// game's decisions (the hooks inside that update: targets, assignment, sites, placement, the request walk) is silent
// with it; what it does by itself goes on - docs/game-ai-routines.md "The game's computer player off".
// Not played either: the game's reload step (the zones rebuilt after a load), its list of units to delete, and an
// out player's update (the game's then, as before). What that first update places of the game's build list is
// refused (econ.c hook_place_game: a Barracks with every AI).
// What it is today (2 games, 45 min, Continental from epoch 5, 2 of the 4 AIs with it off): the AIs without it stand
// still - their citizens idle (2.8 working against 152), the stock as at the start, 3 soldiers trained from it, no
// building, half of them dead by minute 45. The economy was the game's whole: who works where and what is built.
// OFF by default all the same, by his call - the slate he asked for; aoai_enabled=0 is the AI as it was.
internal int cp_update_own(ee_player *pl, uint32_t now) {
    static uint8_t told[PLAYER_SLOTS];
    static uint32_t seen[PLAYER_SLOTS];
    unsigned idx = pslot(player_get_index(pl));
    if (now < seen[idx]) told[idx] = 0;   // a new game
    seen[idx] = now;
    if (GAME_AI(idx) || !player_get_first_update_done(pl) || is_out(pl)) return 0;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!rm) return 0;
    if (!told[idx] && g_log) { told[idx] = 1; log_locked("# game ai: P%u at %.1f min: the game's computer player is off for it (aoai_enabled=1) - only the mod's own code plays it\n", idx, now / 60000.0); }
    pop_cap_tick(pl, now);   // ai/econ.c: the cap's minute, part of the update not played
    rm_tick(rm, now, 0);
    return 1;
}
// THE AI'S QUICK STEPS (engine/walls.c's step end calls it, every simulation step - the same step on every PC): what
// can't wait for a player's next update (every second or two): the explorers' and scouts' next goals the moment one
// is reached (the player 2026-11-20: "exploring is very slow, with much idle time")
internal void ai_step_end(void) {
    uint32_t now = game_time();
    civ_powers_step();   // engine/civ_powers.c: the powers out of the players' civilizations, once they are there
    game_rules_step();   // engine/game_rules.c: the units a rule leaves out, their techs switched off once the trees are there
    energy_walls_step();   // engine/energy_walls.c: each second, the space walls without their field given it
    build_menu_step();   // engine/build_menu.c: the space buildings' buttons two rows up, once they are there
    type_fixes_step();   // engine/type_fixes.c: the Robotic Farm's slope rule, once the types are there
    wall_next_step();   // ai/defence.c ALONG THE WALL: the wall builders noted this step sent on to the next piece
    for (unsigned i = 1; i < game_player_count() && i < PLAYER_SLOTS; i++) {
        ee_player *pl = game_players()[i];
        if (!pl || is_out(pl) || GAME_AI(i)) continue;
        explore_step(pl, now);
        stations_step(pl, now);
    }
}
internal void config_paths(void) {
    char v[MAX_PATH];
    if (g_autotest) {
        os_ini_get("autotest", "config", "", v, sizeof v, g_ini);
        if (v[0]) game_path(v, g_aimod_ini, MAX_PATH);
    }
}
internal void config_ai_dir(void) {
    if (!g_set.ai_dir[0]) return;
    const char *from = settings_section(SETTING_ai_dir);
    char dir[MAX_PATH];
    game_path(g_set.ai_dir, dir, MAX_PATH - 1);
    size_t n = strlen(dir);
    while (n > 3 && (dir[n - 1] == OS_SEP_C || dir[n - 1] == ' ')) dir[--n] = 0;
    DWORD a = os_file_attr(dir);
    if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) {
        snprintf(g_ai_dir_why, sizeof g_ai_dir_why, "[%s] ai_dir %s: no such folder", from, dir);
        return;
    }
    os_strcat(dir, OS_SEP);
    os_strcpy(g_ai_dir, dir);
}

// THE TEXT LANGUAGE'S HOST (script/host.h): what it asks the game - its values and relations (diplo.c), constants
// (game_script/constants.c), the players as objects, the two generators and the function files (persona.c), the code's
// placeholders (texts.c), the commands a script may call (scripts.c). Set before any text or setting is read.
internal void x_host_install(void) {
    g_x_host.value = x_builtin;
    g_x_host.is_value = x_is_value;
    g_x_host.name_valid = x_name_valid;
    g_x_host.method = x_method;
    g_x_host.constant = ee_constant;
    g_x_host.rnd_show = rnd;
    g_x_host.rnd_decide = rnd_game;
    g_x_host.scan_functions = x_fn_scan_dir;
    g_x_host.placeholders = x_code_placeholders;
    g_x_host.command = x_command_verb;
    g_x_host.code_record = x_code_record;
    g_x_host.entry_arrow = x_code_arrow;
    g_x_host.kind = x_kind_of;
    g_x_host.root_kind = x_root_kind;
    g_x_host.member = x_obj_member_of;
    g_x_host.set = x_obj_set;
    g_x_host.const_type = x_const_type;
    g_x_host.name_type = x_name_type;
    g_x_host.name_class = x_name_class;
    g_x_host.object = x_player_n;
    g_x_host.has = x_code_has;
    g_x_host.obj_key = x_unit_key;
    g_x_host.field_get = persona_field_get;
    g_x_host.field_set = persona_field_set;
    g_x_host.value_kind = XK_PLAYER;
    g_x_host.get = x_obj_get;
    g_x_host.deed = x_is_deed;
    g_x_host.named_row = x_named_row;
    g_x_host.row_cell = x_row_cell;
    g_ini_eval = x_const_eval;
    g_ini_eval_vec2 = x_const_vec2;
}

#ifdef EE_MOD_NATIVE
internal char g_mod_dir[MAX_PATH];   // OpenEE64: the mod's folder, absolute, with its trailing '\' (ageofai_start)
// OPENEE64: THE GAME'S PERSONALITIES (mod.ini's Sync: ageofai/personalities/*.eeai, its mod/*.eeai; OpenEE64's
// ee/EEModSync.h). Every AI runs on every PC of a game, and its personality's files decide what it does: as a game is
// made the engine puts its synced files together - the host's in a multiplayer game, sent to each player as he joins,
// this PC's own otherwise - and every PC plays those, whatever its own folder holds. At every game's start they are
// mounted where the mod reads its personalities (base/os.h MOUNTED FOLDERS: that folder lists them alone, its disk
// unread), and read again - every game, the same files too: what a PC worked out before (the texts' cache, expr.c
// x_compiled_drop) must not make its game differ, so each starts as a program that read only them (persona.c
// persona_reload). No set (-1: the engine made no game since the last, or the mod has no Sync): what is loaded stays.
long ageofai_synced_count(void);                             // openee64/api/main.cpp
int ageofai_synced_name(long index, char *out, int cap);
long ageofai_synced_read(long index, void *out, long cap);
internal void game_synced_personalities(void) {
    long n = ageofai_synced_count();
    if (n < 0) { log_line("# synced files: none for this game - the personalities loaded stay\n"); return; }
    char dir[MAX_PATH], sub[MAX_PATH], rel[MAX_PATH], path[MAX_PATH];
    snprintf(dir, sizeof dir, "%sageofai" OS_SEP "personalities" OS_SEP, g_mod_dir);
    snprintf(sub, sizeof sub, "%smod" OS_SEP, dir);
    os_mount_begin();
    int left = !os_mount_dir(dir) || !os_mount_dir(sub);
    for (long i = 0; i < n; i++) {   // each by its path below the mod's folder, '/' between its parts
        rel[0] = 0;
        long size = ageofai_synced_name(i, rel, sizeof rel) ? ageofai_synced_read(i, NULL, 0) : -1;
        char *bytes = size >= 0 ? malloc((size_t)size + 1) : NULL;
        if (bytes && ageofai_synced_read(i, bytes, size) != size) { free(bytes); bytes = NULL; }
        for (char *c = rel; *c; c++) if (*c == '/') *c = OS_SEP_C;
        int fits = snprintf(path, sizeof path, "%s%s", g_mod_dir, rel) < (int)sizeof path;
        if (!bytes || !fits || !os_mount_add(path, bytes, (size_t)size)) {   // (no memory: this PC's alone)
            left++;
            log_line("# synced files: %ld (%s) not mounted - left out\n", i, rel);
        }
        free(bytes);
    }
    int changed = os_mount_end();
    log_line("# synced files: %ld mounted in %s%s%s\n", n, dir, left ? " - some left out" : "",
             changed ? ", not the last game's" : "");
    if (left)   // (each such game: the log has every one, the screen the session's first, the notices' file 5)
        notice("the game's synced files not all mounted",
               "%d left out in %s - this PC may play its AIs otherwise than the others (the log's # synced files: "
               "which)", left, dir);
    x_compiled_drop();   // (before they are read: nothing worked out in earlier games or menus kept)
    persona_reload(dir);
}
#endif
internal void install(HMODULE self) {
    x_host_install();
    g_ov_player_rgb = player_rgb;   // the overlay's shapes in the players' own colours
    // The engine may FreeLibrary() DLLs that aren't render plugins; our hooks must outlive that.
#ifdef _WIN32
    HMODULE pinned;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                       (LPCSTR)&install, &pinned);
#endif   // Linux/macOS: OpenEE64 keeps its module loaded while the game runs

    char path[MAX_PATH], dir[MAX_PATH];
#ifdef EE_MOD_NATIVE
    os_strcpy(path, g_mod_dir);   // OpenEE64: the mod's folder holds what the game folder holds on retail (ageofai\)
#else
    GetModuleFileNameA(NULL, path, MAX_PATH);   // the game folder: the exe's (a test run's own DLL is elsewhere)
#endif
    char *slash = strrchr(path, OS_SEP_C);
    if (slash) {
        slash[1] = 0;
        os_strcpy(g_game_dir, path);
        os_sprintf(g_ai_dir, "%sageofai" OS_SEP "personalities" OS_SEP, path);
        os_strcpy(dir, path);
        slot_dir(dir);   // the test ini, the log and the dumps: <game>\ageofai\, a test slot's own folder
        os_sprintf(g_dump_dir, "%sageofai_dumps", dir);
        os_sprintf(path, "%sageofai_autotest.ini", dir);
        load_autotest(path);
        os_strcpy(g_ini, path);
        os_sprintf(g_aimod_ini, "%sageofai" OS_SEP "ageofai.ini", g_game_dir);
        config_paths();
        // required: missing -> error and quit; [general] enabled=0 -> no hooks
        if (os_file_attr(g_aimod_ini) == INVALID_FILE_ATTRIBUTES) config_missing(g_aimod_ini);
        settings_read(g_aimod_ini, g_autotest ? g_ini : NULL);
        config_ai_dir();
        os_sprintf(g_log_path, "%sageofai_log.csv", dir);
        os_sprintf(g_notice_path, "%sageofai_notices.txt", dir);
        os_sprintf(g_sr_path, "%sskirmish.ini", dir);
        if (!g_set.enabled) {
            FILE *f = os_fopen(g_log_path, "a");
            if (f) { fputs("# eeaimod: switched off in ageofai.ini (enabled=0) - nothing installed\n", f); fclose(f); }
            return;
        }
        g_fix_scenario_ai = g_set_ai[1].scenario_ai;   // [ai_base]: its Skirmish Mode, the medium AI's value
        g_mem_dumps = g_autotest || g_set.memory_dumps;
        if (g_mem_dumps || g_autotest || g_set.control_pipe)
            os_mkdir(g_dump_dir);   // memory dumps, shot / ddinfo pictures
    }
    g_session = os_ticks();
    os_lock_init(&g_lock);
    log_rotate();
    g_log = os_fopen(g_log_path, "a");
    if (g_log) {
        SYSTEMTIME st;
        os_local_time(&st);
        fprintf(g_log, "# session %04d-%02d-%02d %02d:%02d:%02d\n",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        log_header();
        ini_flush();   // a setting's mistakes found before the log was open
        settings_log(g_log);
        api_log(g_log);
        fprintf(g_log, "# config: %s (personalities: %s%s%s)\n", g_aimod_ini, g_ai_dir, g_ai_dir_why[0] ? " - " : "", g_ai_dir_why);
        texfix_read();
        char me[MAX_PATH];
#ifdef _WIN32
        WIN32_FILE_ATTRIBUTE_DATA fa;
        SYSTEMTIME bt;   // the file's time, not __DATE__ / __TIME__: the same source builds the same bytes (scripts/build/build.sh REPRO)
        if (os_getenv("EEAIMOD_DLL", me, sizeof me) && GetModuleFileNameA(self, me, sizeof me)
            && GetFileAttributesExA(me, GetFileExInfoStandard, &fa) && FileTimeToSystemTime(&fa.ftLastWriteTime, &bt))
            fprintf(g_log, "# dll: %s (the test run's own, written %04d-%02d-%02d %02d:%02d:%02d UTC)\n", me,
                    bt.wYear, bt.wMonth, bt.wDay, bt.wHour, bt.wMinute, bt.wSecond);
#else   // Linux/macOS: the module EEAIMOD_DLL names, its time from stat (no module handle to ask)
        (void)self;
        struct stat ms;
        struct tm bt;
        if (os_getenv("EEAIMOD_DLL", me, sizeof me) && !stat(me, &ms) && gmtime_r(&ms.st_mtime, &bt))
            fprintf(g_log, "# dll: %s (the test run's own, written %04d-%02d-%02d %02d:%02d:%02d UTC)\n", me,
                    bt.tm_year + 1900, bt.tm_mon + 1, bt.tm_mday, bt.tm_hour, bt.tm_min, bt.tm_sec);
#endif
        if (g_slot) fprintf(g_log, "# slot: %d (pipe eeaimod%d, ports %d/%d, files in %s)\n", g_slot, g_slot,
                            33334 + 2 * g_slot, 33335 + 2 * g_slot, dir);
        // the game's settings: eesettings.ini when ageofai.dll is loaded with the engine (engine/game_settings.c), else
        // the registry
        char gs[MAX_PATH + 64];
        if (!os_getenv("EEAIMOD_SETTINGS_FILE", gs, sizeof gs)) os_strcpy(gs, "registry (ageofai.dll not loaded with the engine: ageofai_config.exe, Game)");
        fprintf(g_log, "# game settings: %s\n", gs);
    }

    // [general] vanilla_compatible: nothing of the mod that changes the game for everyone - the game as a PC without the mod
    // plays it, in multiplayer too. The keys that switch such a part are at the game's own already (settings.c, rows.h
    // SETTING_VANILLA); here what no key switches stays out: the mod's AI (every computer player plays the game's own),
    // the engine fixes that change the simulation (crash fixes too: a PC without the mod would crash or part ways
    // there all the same), the mod's own message, its map types. What only this PC sees or does is installed as ever.
    int sim = !g_set.vanilla_compatible;
    BOOL a = sim && patch_rm_compute_targets(hook_compute_targets);
    BOOL b = sim && patch_rm_assign_citizens(hook_assign_citizens);
    BOOL c = sim && patch_rm_update(hook_rm_update);
    BOOL f = sim && patch_cp_update(hook_cp_update);
    g_game_ai = sim ? !g_set_ai[1].aoai_enabled : 1;
    if (g_autotest) g_v_game_ai = ini_int("autotest", "v_game_ai", -1, g_ini);
    g_cp_update_own = cp_update_own;
    BOOL gs = patch_game_start(hook_game_start);   // also personalities: always
    if (g_log) {
        if (!sim) fprintf(g_log, "# vanilla_compatible: the game as without the mod - its AI, its fixes and changes of the simulation, its map types and message left out\n");
        fprintf(g_log, "# eeaimod loaded: hook targets=%s assign=%s update=%s\n",
                a ? "ok" : sim ? "FAILED" : "-", b ? "ok" : sim ? "FAILED" : "-", c ? "ok" : sim ? "FAILED" : "-");
        fprintf(g_log, "# fix scenario_ai: %s (hook %s)\n", g_fix_scenario_ai ? "on" : "off", f ? "ok" : "FAILED");
        fprintf(g_log, "# game ai: the game's computer player %s for the mod's players (aoai_enabled; v_game_ai %d for the variant players)\n", g_game_ai ? "runs" : "is OFF", g_v_game_ai);
        BOOL d = patch_parse_cmdline(hook_parse_cmdline);
        BOOL e = patch_load_saved(hook_load_saved);
        fprintf(g_log, "# game start hook: %s\n", gs ? "ok" : "FAILED");
        fprintf(g_log, "# cmdline hooks: parse=%s load=%s\n", d ? "ok" : "FAILED", e ? "ok" : "FAILED");
        if (g_autotest)
            fprintf(g_log, "# autotest: skip_intro=%s quit_minutes=%g cmdline=%s\n",
                    g_auto.skip_intro ? (skip_intro_movies() ? "ok" : "FAILED") : "off",
                    g_auto.quit_minutes, os_command_line());
        if (g_vanilla_mask) {
            fprintf(g_log, "# vanilla: players");
            for (int i = 1; i < PLAYER_SLOTS; i++) if (is_vanilla_idx(i)) fprintf(g_log, " %d", i);
            fprintf(g_log, " play the game's own AI (difficulty %d, cheat %d; -1: as the others)\n", g_rm.v_difficulty, g_rm.v_cheat);
        }
        fflush(g_log);
    }
    // normal play: ageofai.ini [general] skip_intro = 1 skips the intro movies (autotest has its own key)
    if (!g_autotest && g_set.skip_intro) {
        BOOL ok = skip_intro_movies();
        if (g_log) fprintf(g_log, "# skip_intro: %s\n", ok ? "ok" : "FAILED");
    }
    if (sim) {   // the mod's AI (ai/)
    econ_install(g_autotest ? g_ini : NULL);
    food_install(g_autotest ? g_ini : NULL);
    mines_install(g_autotest ? g_ini : NULL);
    cz_install(g_autotest ? g_ini : NULL);
    ap_install(g_autotest ? g_ini : NULL);
    mt_install(g_autotest ? g_ini : NULL);
    mass_install(g_autotest ? g_ini : NULL);
    cover_install(g_autotest ? g_ini : NULL);
    stage_install(g_autotest ? g_ini : NULL);
    armies_install(g_autotest ? g_ini : NULL);
    garrison_install();
    research_install();
    takeover_install();
    territories_install(g_autotest ? g_ini : NULL);
    watch_install(g_autotest ? g_ini : NULL);
    stations_install(g_autotest ? g_ini : NULL);
    tactics_install(g_autotest ? g_ini : NULL);
    airstrike_install(g_autotest ? g_ini : NULL);
    teleporter_install(g_autotest ? g_ini : NULL);
    build_install();
    airguard_install(g_autotest ? g_ini : NULL);
    balloon_install(g_autotest ? g_ini : NULL);
    plans_install(g_autotest ? g_ini : NULL);
    skirmish_install(g_autotest ? g_ini : NULL);
    spoils_install();
    work_install();   // work.c: the hunters' next animal
    expand_install(g_autotest ? g_ini : NULL);
    tw_install(g_autotest ? g_ini : NULL);
    attack_install();
    holy_install();   // holy.c: after a cast the mod's players' casters not handed to the game's AI
    landing_install();
    navy_install(g_autotest ? g_ini : NULL);
    intel_install();
    defence_install(g_autotest ? g_ini : NULL);
    counter_fire_install();
    diplo_install(g_autotest ? g_ini : NULL);
    treaty_install();
    }
    chat_install();
    persona_install(g_autotest ? g_ini : NULL);
    persist_install();
    aim_install(g_autotest ? g_ini : NULL);
    mp_block_install();   // the Multiplayer button (mp_block.c)
    g_mps_persona_hash = persona_files_hash;
    mps_install();        // every PC's mod and settings alike in a multiplayer game (mp_settings.c)
    day_night_install();  // a random map's day and night (day_night.c)
    clear_game_install();   // a quit from the scenario editor (clear_game.c)
    if (sim) damage_install();   // the difficulty's damage (damage.c)
    pop_limit_install();   // the setup screen's population steps (pop_limit.c)
    display_install(g_autotest ? g_ini : NULL);
    hold_profile_install();   // after it: the own renderer or not (g_rd_on)
    camera_install();   // after it: the own renderer or not (g_rd_on)
    quake_shake_install();
    sound_install();
    music_guard_install();
    area_effects_install();
    stat_graphs_install();
    select_install();   // the selection message's packer (big_selection off: the game's) - with vanilla_compatible
                        // too: the game's own select and add messages, unpacked by an unmodded game without a limit
    cards_install();
    if (sim) godmode_install();   // (it hooks the selection messages' execution)
    turns_install();   // before ship_turns: it finds the models by their slot 7, which ship_turns replaces
    collide_install();
    if (sim) meat_install();
    groupmove_install();
    if (sim) g_build_done_also = wall_built_by;   // ai/defence.c ALONG THE WALL: an AI's wall builder noted, sent on at the step's end
    build_retry_install();
    work_places_install();
    players_install();   // a computer player the game deletes out of g_players (the pipe runs in the menus too)
    units_first_install();
    if (sim) shiproute_install(g_autotest ? g_ini : NULL);   // also the naval step's guard
    drawlist_install();
    draw_many_install();
    collect_install();
    if (g_rd_on) shadow_reach_install();   // the own renderer's shadows: casters off the screen in the larger draw list
    sight_install();
    if (sim) {   // the simulation's crash fixes
        asg_queue_install();
        foundation_check_install();
        offmap_install();
    }
    reload_install();
    queue_refund_install();
    herd_area_install();
    lob_install();
    data_order_install();
    if (sim) {
        civ_powers_install();
        energy_walls_install();
        g_step_end_also = ai_step_end;   // before walls_install: it hooks the step's end for it too
    }
    walls_install();
    editor_search_install();
    editor_camera_install();
    editor_undo_install();
    editor_formation_install();
    editor_orders_install();
    terrain_palette_install();
    map_file_install();
    if (sim) {
        if (g_log) fprintf(g_log, "# messages: the mod's own kind %s\n", mod_msg_install() ? "put in after the game's table is filled (hooked)" : "- the table's fill NOT hooked: only from a game's start on");
        mapgen_install();
        game_rules_install();
        mapgen_button_install();
        map_options_install();
        rule_options_install();
        sr_colour_install();
        player_colour_install();
    }
    terrain_colour_install();
    if (!g_set.vanilla_compatible) neutral_install(g_log);
    diplomacy_screen_install();
    map_sizes_install();
    llm_install();
    ctl_start(g_autotest || g_set.control_pipe);
    g_chat_console = chat_console;   // '>' lines of the chat: the pipe's commands (diplo.c -> test/control.c)
    g_notice.minute = game_time;     // a notice's game time (base/notices.c)
    if (g_autotest && g_auto.game_seed) {
        BOOL ok = install_srand(), start = start_hook();
        if (g_log) fprintf(g_log, "# autotest: game_seed=%d (srand hook %s, start message hook %s)\n", g_auto.game_seed,
                           ok ? "ok" : "FAILED", start ? "ok" : "FAILED");
    }
    if (g_autotest && g_log)   // the test server reads it from outside: a hung game is one whose time stands still (testd.py watch)
        fprintf(g_log, "# autotest: game clock at [%08lx]+%lx\n", (unsigned long)game_clock_ptr_at(), (unsigned long)game_clock_offset());
    if (g_autotest) { watch_start(g_ini); trace_start(g_ini); sync_trace_start(g_ini); mp_start(); dx_probe_start(g_ini); }
#ifdef _WIN32   // Linux/macOS: no crash log of the mod's (base/watch.c)
    AddVectoredExceptionHandler(1, crash_handler);   // logs the first exceptions (module+offset, backtrace) - also in normal play
    memory_check();   // the address space: 2 GB without the exe's 4 GB flag - a notice (base/watch.c)
#endif
    crash_box_install(g_log_path);   // [general] crash_dialog (not in test runs)
}


#ifdef EE_MOD_NATIVE
// OPENEE64: the game starts the mod's module (EEModMain, openee64/api/main.cpp), which calls this once with the mod's
// folder (EEMod::mDirectory: the game's form, relative to the game folder or absolute). No exe to recognise: the build
// is the game's own, Empire Earth's column of the spec's (the names are OpenEE64's functions, not its addresses).
// Returns 0 when the mod is installed.
int ageofai_mod_setting(const char *key, char *out, int cap);   // openee64/api/main.cpp: a key of the Mods page
int ageofai_start(const char *mod_dir) {
    g_set_mod = ageofai_mod_setting;
    if (!os_full_path(mod_dir, sizeof g_mod_dir, g_mod_dir)) os_strcpyn(g_mod_dir, mod_dir, sizeof g_mod_dir);
    size_t n = strlen(g_mod_dir);
    if (n && g_mod_dir[n - 1] != '\\' && g_mod_dir[n - 1] != '/' && n + 1 < sizeof g_mod_dir)
        os_strcat(g_mod_dir, OS_SEP);
    g_exe_build = 0;
    install(NULL);
    return 0;
}
#else
// A test run's own DLL (run_test.ps1 -Dll; docs/testing.md): EEAIMOD_DLL names a copy outside the game folder (the
// engine loads every DLL in there, so it can't sit beside this one). The game folder's ageofai.dll then loads that
// file and installs nothing itself; the copy pins itself in install() and takes the game folder from the exe. A copy
// that doesn't load: nothing installed, one log line (the runner stops a game that doesn't report autotest mode) -
// never this DLL in its place, which would test the wrong build. Normal play never sets the variable.
internal int run_other_dll(HINSTANCE self) {
    char want[MAX_PATH], full[MAX_PATH], me[MAX_PATH];
    if (!GetEnvironmentVariableA("EEAIMOD_DLL", want, sizeof want) || !want[0]) return 0;
    if (!GetFullPathNameA(want, sizeof full, full, NULL)) lstrcpyA(full, want);
    if (GetModuleFileNameA(self, me, sizeof me) && !lstrcmpiA(me, full)) return 0;   // this is the copy
    // LoadLibrary inside DllMain: the loader lock is the same thread's (re-entrant); the copy's own DllMain runs now
    if (LoadLibraryA(full)) return 1;
    DWORD err = GetLastError();
    char dir[MAX_PATH], path[MAX_PATH + 32];
    if (GetEnvironmentVariableA("EEAIMOD_DLL_TOLD", dir, sizeof dir)) return 1;   // logged once (loaded several times)
    SetEnvironmentVariableA("EEAIMOD_DLL_TOLD", "1");
    GetModuleFileNameA(NULL, dir, MAX_PATH);
    char *slash = strrchr(dir, '\\');
    if (slash) slash[1] = 0; else dir[0] = 0;
    slot_dir(dir);
    wsprintfA(path, "%sageofai_log.csv", dir);
    FILE *f = os_fopen(path, "a");
    if (f) { fprintf(f, "# eeaimod: EEAIMOD_DLL %s didn't load (error %lu) - nothing installed\n", full, err); fclose(f); }
    return 1;
}

internal void mod_start(HINSTANCE inst) {   // the mod, when the engine's DLL scan loads this file
    if (run_other_dll(inst)) return;
    uint32_t hash;
    int build = game_build(&hash);
    if (build > 0) install(inst);
    else if (build < 0) build_unknown(hash);
}

// LOADED WITH THE ENGINE: ageofai_config.exe (Game: the settings in a file) adds this DLL to Low-Level Engine.dll's
// imports - then Windows loads it at the process start, before the engine runs and reads the game's settings, and the
// redirect into eesettings.ini goes in (engine/game_settings.c). The rest of the mod waits for the moment it has
// without the import: the engine's DLL scan LoadLibrary()s every DLL of the game folder, this one too (Windows hands
// back the one loaded, its DllMain doesn't run again) - the engine's LoadLibraryA / LoadLibraryExA watched for it,
// mod_start() then, and the two imports given back. The import names this export (a test can read the file in use).
__declspec(dllexport) const char *ageofai_settings(void) { return g_gs_on ? g_gs_file : NULL; }
internal HINSTANCE g_self;
internal uintptr_t *g_scan_slot[2], g_scan_real[2];   // the engine's LoadLibraryA, LoadLibraryExA imports and theirs
internal int scan_is_me(const char *name) {   // the file the engine loads: this DLL (by its file name)
    char me[MAX_PATH];
    if (!name || !GetModuleFileNameA(g_self, me, sizeof me)) return 0;
    const char *a = strrchr(name, '\\'), *b = strrchr(me, '\\'), *s = strrchr(name, '/');
    if (s > a) a = s;
    return !lstrcmpiA(a ? a + 1 : name, b ? b + 1 : me);
}
internal void scan_found(void) {   // this DLL's turn in the scan: the imports given back, the mod started
    for (int i = 0; i < 2; i++) if (g_scan_slot[i]) gs_slot_write(g_scan_slot[i], g_scan_real[i]);
    mod_start(g_self);
}
internal HMODULE WINAPI scan_load(LPCSTR name) {
    if (scan_is_me(name)) scan_found();
    return ((HMODULE (WINAPI *)(LPCSTR))g_scan_real[0])(name);
}
internal HMODULE WINAPI scan_load_ex(LPCSTR name, HANDLE file, DWORD flags) {
    if (scan_is_me(name)) scan_found();
    return ((HMODULE (WINAPI *)(LPCSTR, HANDLE, DWORD))g_scan_real[1])(name, file, flags);
}
internal void early_start(HINSTANCE inst) {
    g_self = inst;
    game_settings_start(inst);
    char hl[4];   // a test (run_test.ps1): its windows hidden from the start, before the display DLLs load
    if (GetEnvironmentVariableA("EEAIMOD_HEADLESS", hl, sizeof hl) == 1 && hl[0] == '1') headless_windows();
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
    static const char *const k_fn[2] = { "LoadLibraryA", "LoadLibraryExA" };
    static void *const k_hook[2] = { (void *)scan_load, (void *)scan_load_ex };
    int put = 0;
    for (int i = 0; i < 2 && lle; i++) {
        g_scan_slot[i] = gs_iat_slot(lle, "KERNEL32.dll", k_fn[i]);
        if (!g_scan_slot[i]) continue;
        g_scan_real[i] = *g_scan_slot[i];   // whatever is there (another program's hook too): called on
        put += gs_slot_write(g_scan_slot[i], (uintptr_t)k_hook[i]);
    }
    if (!put) mod_start(inst);   // no scan to wait for (not the engine's import): as without it, now
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        if (reserved) early_start(inst);   // loaded by Windows with the engine (an import: reserved set), not by its scan
        else mod_start(inst);
    } else if (reason == DLL_PROCESS_DETACH) game_settings_end();
    return TRUE;
}
#endif
