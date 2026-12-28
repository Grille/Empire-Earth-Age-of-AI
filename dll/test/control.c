// Remote control channel: a local named pipe \\.\pipe\eeaimod, one text command per connection, the reply
// is written back and the pipe closed. Game-state commands are executed on the simulation thread between
// steps (see hook_sim_receive), whether the game is running or paused. peek/poke use Read/WriteProcessMemory
// on the pipe thread so a bad address returns an error instead of crashing the game.
// Included by eeaimod.c (shares FIELD, game_time, apply_game_speed, g_auto).


internal void watch_set(uintptr_t addr, int len);
internal void cmd_threat(char *out, const char *args);
internal void cmd_territories(char *out, const char *args);   // game/territory.c
internal void cmd_nullmember(char *out, const char *args);
internal void cmd_attacknow(char *out, const char *args);
internal void cmd_attacks(char *out, const char *args);
internal void cmd_asgtrace(char *out, const char *args);
internal void cmd_train(char *out, const char *args);
internal void cmd_enqueue(char *out, const char *args);
internal void cmd_give(char *out, const char *args);
internal void cmd_playas(char *out, const char *args);   // engine/godmode.c
internal void cmd_godmode(char *out, const char *args);  // engine/godmode.c
internal void cmd_godview(char *out, const char *args);  // engine/godmode.c
internal void cmd_continent(char *out, const char *args);
internal void cmd_lands(char *out, const char *args);
internal void cmd_aigroup(char *out, const char *args);
internal void cmd_rprobe(char *out, const char *args);   // engine/render_3d.c
internal void cmd_shadows(char *out, const char *args);  // engine/render_shadows.c
internal void cmd_water(char *out, const char *args);    // engine/render_water.c
internal void cmd_picture(char *out, const char *args);  // engine/render_fxaa.c
internal void cmd_wreck(char *out, const char *args);    // engine/collect.c
internal void cmd_palette(char *out, const char *args);  // engine/terrain_palette.c
internal void cmd_record(char *out, const char *args);   // engine/render_record.c
internal void cmd_landing(char *out, const char *args);
internal void cmd_vis(char *out, const char *args);
internal void cmd_intel(char *out, const char *args);
internal void cmd_calloff(char *out, const char *args);
internal void cmd_aitoggle(char *out, const char *args);
internal void cmd_scentarget(char *out, const char *args);   // scen_targets.c
internal void cmd_wonders(char *out, const char *args);   // wonders.c
internal void cmd_handover(char *out, const char *args);     // takeover.c
internal void cmd_vistrack(char *out, const char *args);
internal void cmd_terrain(char *out, const char *args);
internal void cmd_board(char *out, const char *args);
internal void cmd_transports(char *out, const char *args);
internal void cmd_clickwork(char *out, const char *args);   // engine/work_places.c
internal void cmd_bunker(char *out, const char *args);
internal void cmd_teleporter(char *out, const char *args);   // ai/teleporter.c
internal void cmd_fogwatch(char *out, const char *args);   // ai/watch.c
internal void cmd_firerate(char *out, const char *args);
internal void cmd_targets(char *out, const char *args);
internal void cmd_army(char *out, const char *args);
internal void cmd_minecheck(char *out, const char *args);   // sites.c
internal void cmd_texts(char *out, const char *args);       // texts.c
internal void cmd_wave(char *out, const char *args);
internal void cmd_charge(char *out, const char *args);
internal void cmd_hunter(char *out, const char *args);
internal void cmd_screen(char *out, const char *args);   // landop.c
internal void cmd_seaop(char *out, const char *args);   // testopp.c
internal void cmd_count(char *out, const char *args);
internal void cmd_gridcheck(char *out, const char *args);
internal void cmd_objs(char *out, const char *args);
internal void cmd_sndstate(char *out, const char *args);
internal void cmd_sndchan(char *out, const char *args);
internal void cmd_seltest(char *out, const char *args);
internal void cmd_drawcount(char *out, const char *args);
internal void cmd_sightcount(char *out, const char *args);
internal void cmd_offmap(char *out, const char *args);   // testcmd.c (engine/offmap.c)
internal void cmd_textlog(char *out, const char *args);
internal void cmd_textstate(char *out, const char *args);
internal void cmd_llm(char *out, const char *args);
internal void cmd_watchtech(char *out, const char *args);
internal void cmd_watchtype(char *out, const char *args);
internal void cmd_techs(char *out, const char *args);
internal void cmd_build(char *out, const char *args);
internal void cmd_sitecheck(char *out, const char *args);
internal void cmd_found(char *out, const char *args);
internal void cmd_wall(char *out, const char *args);
internal void cmd_wallfit(char *out, const char *args);
internal void cmd_wallghost(char *out, const char *args);
internal void cmd_wallplace(char *out, const char *args);
internal void cmd_gate(char *out, const char *args);
internal void cmd_bqadd(char *out, const char *args);
internal void cmd_plan(char *out, const char *args);
internal void cmd_hurt(char *out, const char *args);
internal void cmd_drops(char *out, const char *args);
internal void cmd_huntcheck(char *out, const char *args);   // testcmd.c: the hunt list's filters on the animals at a spot
internal void cmd_bqueue(char *out, const char *args);
internal void cmd_canbuild(char *out, const char *args);
internal void cmd_tech(char *out, const char *args);
internal void cmd_epochup(char *out, const char *args);
internal void cmd_lineup(char *out, const char *args);
internal void cmd_rlist(char *out, const char *args);
internal void cmd_basemap(char *out, const char *args);
internal void cmd_ringmap(char *out, const char *args);   // defence.c: the ground round a base for a picture
internal void cmd_defence(char *out, const char *args);
internal void cmd_tinfo(char *out, const char *args);
internal void cmd_placemap(char *out, const char *args);   // testcmd.c: where a building of a type could stand round a spot
internal void cmd_navy(char *out, const char *args);
internal void cmd_chat(char *out, const char *args);
internal void cmd_say(char *out, const char *args);
internal void cmd_chatme(char *out, const char *args);
internal void cmd_trig(char *out, const char *args);
internal void cmd_explored(char *out, const char *args);
internal void cmd_stats(char *out, const char *args);
internal float speed_steps_set(float s);   // voice/chat.c: the + key's speed s on this PC - the game's own speed to set
internal float speed_shown(void);
internal void cmd_diplo(char *out, const char *args);
internal void cmd_persona(char *out, const char *args);
internal void cmd_cast(char *out, const char *args);     // testcmd.c: a prophet casts a power
internal void cmd_spawn(char *out, const char *args);
internal void cmd_airraid(char *out, const char *args);   // testcmd.c
internal void cmd_modmsg(char *out, const char *args);   // testcmd.c: the mod's own message
internal void cmd_spawnline(char *out, const char *args);
internal void herds_make(char *out, size_t cap);   // engine/herds.c: the map's animals into herds now
internal void cmd_script(char *out, const char *args);   // scripts.c: script dryrun <file> <out>
internal volatile int g_turbo;           // autotest turbo: the simulation loop skips its timer wait
internal void cmd_scrolltest(char *out, const char *args);
internal void cmd_camtrace(char *out, const char *args);
internal int rd_lean_end(void);   // engine/render.c A TEST'S LEAN PICTURE
internal void cmd_arrows(char *out, const char *args);
internal float camera_zoom_max(void), camera_zoom_now(void);
internal void camera_zoom_pipe(float z);
internal void camera_zoom_at_mouse(float z);   // engine/camera.c
internal void rw_eye(float *e);   // engine/render_water.c: the eye drawn this frame
internal void __thiscall hook_ec_free_turn(ee_camera *cam, float *d);   // engine/editor_camera.c
internal void cmd_aim(char *out, const char *args);     // aim.c
internal void cmd_lob(char *out, const char *args);     // lob.c
internal void cmd_behind(char *out, const char *args);  // attack.c
internal void cmd_uinfo(char *out, const char *args);
internal void cmd_selected(char *out, const char *args);   // testcmd.c: what the player has selected
internal void cmd_camera_follow(char *out, int x, int y);   // testcmd.c
internal int rf_follow_cmd(char *out, const char *args);   // render_frame.c
internal void cmd_move(char *out, const char *args);
internal void cmd_fmove(char *out, const char *args);    // fleetmove.c
internal void aim_tick(void);
internal void cmd_ddinfo(char *out, const char *args);
internal void cmd_topbar(char *out, const char *args);
internal void cmd_form(char *out, const char *args);
internal void cmd_edmap(char *out, const char *args);   // engine/mapgen_ask.c
internal void cmd_mptake(char *out, const char *args);   // engine/mp_settings.c
internal void cmd_controls(char *out, const char *args);   // below
internal void cmd_uifire(char *out, const char *args);     // below
internal void cmd_mapoptions(char *out, const char *args); // screens/map_options.c
internal void cmd_ruleoptions(char *out, const char *args);   // screens/rule_options.c
internal void cmd_terraincolour(char *out, const char *args);   // screens/terrain_colour.c
internal void cmd_playercolour(char *out, const char *args);    // screens/player_colour.c
internal void cmd_rules(char *out, const char *args);       // engine/game_rules.c
internal void cmd_mapkeep(char *out, const char *args);    // engine/mapgen_button.c
internal void cmd_dscreen(char *out, const char *args);    // screens/diplomacy.c
internal void cmd_treaty(char *out, const char *args);     // ai/treaty.c
internal void cmd_ddpoke(char *out, const char *args);
internal void cmd_headless(const char *verb, const char *args, char *out);
#ifdef _WIN32
internal BOOL CALLBACK close_own_window(HWND w, LPARAM lp);
#endif
internal void cmd_profile(const char *args, char *out);
internal void mem_command(const char *verb, const char *args, char *out);
internal struct {
    char cmd[512];
    char out[REPLY_CAP];
    volatile LONG state;            // 0 idle, 1 pending, 2 running, 3 done, 4 cancelled
    os_event done;
} g_req;

internal PRINTF_LIKE(1, 2) void ctl_log(const char *fmt, ...) {
    if (!g_log) return;
    os_lock_enter(&g_lock);
    fputs("# control: ", g_log);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
    os_lock_leave(&g_lock);
}



internal void queue_action(void *act) {
    ui_queue_action(game_get_ui(), act);
    action_release(act);
}

// Same as clicking the pause button (EEUIEMGPauseGame::Execute 0x649F9A); the action toggles the pause.
internal int queue_pause_toggle(void) {
    ee_server *client = game_server();
    if (!client || !((uint32_t *)client)[4]) return 0;
    if (!((char (__thiscall *)(void *))(*(void ***)client)[4])(client)) return 0;
    uint8_t *act = pause_action_alloc();
    if (!act) return 0;
    queue_action(pause_action_init(act));
    return 1;
}

// save <name>: same as the save dialog (EEUIESLESaveFile::vf1 0x5D60CD) - queues an EEASaveGame
// action (ctor 0x404FA1: thiscall(const UString &file, bool, UString folder by value), 0x30 bytes) for
// <game>\data\Saved Games\<name>.ees; the file can then be started with run_test.ps1 -Save <name>.ees.
// NO DIALOG TO CLOSE: the action's run (vf1 0x405000) closes the top screen once it has saved (ui_pop), the dialog
// it was queued from - queued from here that was the game's own screen: the player's game of 2026-11-22 went to the
// main menu while it played on underneath (another session's "save" through the pipe). So the pipe's action runs
// through a copy of the class's table whose run marks the save as the pipe's, and the pop after it is skipped.
internal void *g_ctl_save_vt[9];         // [0] the RTTI locator (vtable - 4), [1..8] the slots, slot 1 ours
internal void (__thiscall *g_ctl_save_run)(void *);
internal volatile LONG g_ctl_saving;     // the pipe's save action runs (the action queue's thread)
internal int g_ctl_save_hooked;          // hook_save_done_pop in (ctl_start)
internal void __thiscall ctl_save_run(void *act) {
    os_atomic_xchg(&g_ctl_saving, 1);
    g_ctl_save_run(act);
    os_atomic_xchg(&g_ctl_saving, 0);
}
internal void __thiscall hook_save_done_pop(ee_ui *ui, void *form) {
    if (g_ctl_saving) { ctl_log("save: the pipe's save done - no dialog to close"); return; }
    ui_pop(ui, form);
}
internal void cmd_save(char *out, const char *args) {
    char name[96] = "", path[MAX_PATH];
    int n = 0;
    sscanf(args, "%95s %n", name, &n);
    if (!name[0] || strpbrk(name, "\\/:-")) { REPLY("error: usage: save <name> (no \\ / : -)\n"); return; }
    (void)n;
    // bare file name; 0x540B4A joins <startup dir> + folder + file
    os_sprintf(path, "%s%s", name, strstr(name, ".ees") ? "" : ".ees");
    struct ustring upath, udir;
    ustring_init(&upath); ustring_set(&upath, path);
    ustring_init(&udir); ustring_set(&udir, "data" OS_SEP "Saved Games" OS_SEP);   // relative to the game folder
    ee_save_action *act = save_action_alloc();
    if (!act) { ustring_free(&upath); ustring_free(&udir); REPLY("error: out of memory\n"); return; }
    // the ctor takes the folder by value and destroys its copy: ownership passes with the bytes
    save_action_init(act, &upath, 1, udir);
    ustring_free(&upath);
    if (!g_ctl_save_hooked) {   // without the hook its pop would close the game's screen: no save from here then
        REPLY("error: save not hooked (its pop would close the game's screen)\n");
        OBJ_DELETE(act);   // vf0: the destructor, freed
        return;
    }
    void **vt = *(void ***)act;
    if (!g_ctl_save_run) {
        memcpy(g_ctl_save_vt, vt - 1, sizeof g_ctl_save_vt);
        g_ctl_save_run = (void (__thiscall *)(void *))vt[1];
        g_ctl_save_vt[2] = (void *)ctl_save_run;
    }
    *(void ***)act = &g_ctl_save_vt[1];
    queue_action(act);
    REPLY("ok: saving %s\n", path);
    ctl_log("save queued: %s", path);
}

internal void cmd_status(char *out) {
    REPLY("time_ms=%u speed=%.2f paused=%d game_type=%d\n", game_time(), *game_speed_var(),
        game_paused(), *game_type_var());
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        ee_player *pl = g_players[i];
        if (!pl) continue;
        void *tt = ((void *)player_get_tech_tree(pl));
        REPLY("P%d @%p epoch=%d difficulty=%d cheat=%d popcap=%d (own %d, game %d) citizen_share=%.2f stock(food,wood,stone,gold,iron)=", i, pl,
            tt ? tech_tree_get_epoch(tt) : -1, player_get_difficulty(pl), player_get_cheat(pl),
            unit_limit(pl), player_get_pop_cap(pl), pop_limit_setting(),
            player_get_citizen_share(pl));
        for (int r = 2; r < 7; r++) REPLY("%d%s", player_get_stock(pl, r), r < 6 ? "," : "");
        void *cm = player_get_civ_mgr(pl);
        void *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
        if (rm) {
            REPLY(" workers=");
            for (int r = 2; r < 7; r++) REPLY("%d%s", (int)deque_count(resource_mgr_list_at(rm, r)), r < 6 ? "," : "");
            REPLY(" targets=");
            for (int r = 2; r < 7; r++) REPLY("%u%s", resource_mgr_get_target(rm, r), r < 6 ? "," : "");
            REPLY(" demand=");
            for (int r = 2; r < 7; r++) REPLY("%d%s", resource_mgr_get_demand(rm, r), r < 6 ? "," : "");
        }
        REPLY("\n");
    }
}

// overlay [layers | off]: the debug overlay's layers shown (base/overlay.c; the own renderer draws them) - a comma
// list, all, or off; without one the layers known and which are on
internal void ro_counts(int *last, int *cap, int *cut);   // engine/render_overlay.c
internal int ro_detail_now(float *ppt);
internal void cmd_overlay(char *out, const char *args) {
    int vn, vcap, vcut;
    ro_counts(&vn, &vcap, &vcut);
    while (*args == ' ') args++;
    if (!strcmp(args, "ground on") || !strcmp(args, "ground off")) {   // the shapes on the map in the ground's picture or as ribbons (render_overlay.c)
        g_ov.flat = !strcmp(args, "ground off");
        REPLY("overlay ground %s\n", g_ov.flat ? "off: ribbons on the ground's heights" : "on: in the ground's picture");
        return;
    }
    // one name: that layer on or off, the others as they are; a comma list: those layers alone; off: none
    if (*args && strcmp(args, "off") && strcmp(args, "all") && !strpbrk(args, ", ")) REPLY("%s %s - ", args, overlay_toggle(args) ? "on" : "off");
    else if (*args) overlay_show(strcmp(args, "off") ? args : "");
    REPLY("overlay:%s", g_ov.n_layers ? "" : " no layer has drawn yet");
    for (int i = 0; i < g_ov.n_layers; i++) REPLY(" %s=%d", g_ov.names[i], overlay_on(i));
    REPLY(" (asked: %s; the own renderer draws them) - shapes %d of %d (refused %u), vertices the last frame %d (room %d, cut %d)",
          g_ov.want[0] ? g_ov.want : "none", g_ov.n, OV_SHAPES, g_ov.dropped, vn, vcap, vcut);
    float ppt;
    int level = ro_detail_now(&ppt);
    REPLY("; the zoom's detail: %s (%.1f pixels a tile)\n", level == OVD_NEAR ? "near, everything" : level == OVD_MID ? "middle" : "far, the least", (double)ppt);
}
internal void cmd_camera(char *out, const char *args) {
    float *cam = camera_look_at(game_camera());   // current look-at; +0x40 = previous (interpolated per frame)
    int x, y;
    if (!game_map()) { REPLY("error: no map\n"); return; }   // in the menus and while a game loads (its size read through NULL)
    float dx, dy;
    if (sscanf(args, "pan %f %f", &dx, &dy) == 2) {   // moved at once, as the render thread's scrolling does (camera.c)
        camera_pan(dx, dy);
        REPLY("ok: camera moved by %.2f %.2f\n", (double)dx, (double)dy);
        return;
    }
    if (sscanf(args, "zoom %f", &dx) == 1) {   // as the wheel does: there at once (camera.c camera_zoom_pipe)
        // the wheel keeps it in 0 .. 1 (EEUIEHotKeyZoom 0x5C913C clamps it); at 3 the step's turn went NaN and the
        // engine's UMCos, which adds 2 pi until the angle is above -pi, never returned
        if (!(dx >= 0 && dx <= camera_zoom_max())) { REPLY("error: zoom %.2f outside 0 .. %.2f, the wheel's range\n", (double)dx, (double)camera_zoom_max()); return; }
        camera_zoom_pipe(dx);
        REPLY("ok: camera zoomed to %.2f\n", (double)dx);
        return;
    }
    if (sscanf(args, "zoomat %f", &dx) == 1) {   // as the wheel with the own renderer: at the mouse (camera.c camera_zoom_at_mouse)
        if (!(dx >= 0 && dx <= camera_zoom_max())) { REPLY("error: zoom %.2f outside 0 .. %.2f, the wheel's range\n", (double)dx, (double)camera_zoom_max()); return; }
        camera_zoom_at_mouse(dx);
        REPLY("ok: camera zoomed to %.2f at the mouse\n", (double)dx);
        return;
    }
    if (sscanf(args, "follow %d %d", &x, &y) == 2) { cmd_camera_follow(out, x, y); return; }   // testcmd.c
    if (rf_follow_cmd(out, args)) return;   // render_frame.c: followsmooth, followtrace
    if (sscanf(args, "view %d", &x) == 1 && x >= 0 && x <= 2) {   // the perspective key's views (F2: 0 -> 1 -> 2), as it sets them
        camera_view_to(game_camera(), x);
        REPLY("ok: camera view %d\n", x);
        return;
    }
    if (sscanf(args, "turn %f %f", &dx, &dy) == 2) {   // the free turn (the ` key and the mouse): view 2 as the key puts it, turned
        ee_camera *c = game_camera();
        if (camera_get_view(c) != 2) camera_view_to(c, 2);
        float d[3] = { dx, dy, 0 };
        hook_ec_free_turn(c, d);   // as the key's turn: its stop at the eye's floor (editor_camera.c)
        REPLY("ok: camera turned by %.3f %.3f\n", (double)dx, (double)dy);
        return;
    }
    if (sscanf(args, "%d %d", &x, &y) == 2) {
        uint32_t size = map_get_size(game_map());
        if (x < 0 || y < 0 || (uint32_t)x >= size || (uint32_t)y >= size) { REPLY("error: tile outside map (size %u)\n", size); return; }
        void *act = camera_action_alloc();
        if (!act) { REPLY("error: alloc\n"); return; }
        act = center_camera_init(act);
        center_camera_set(act, x, y);
        action_release(act);
        REPLY("ok: camera queued to tile %d %d\n", x, y);
        return;
    }
    ee_camera *c = game_camera();
    float e[3];
    rw_eye(e);
    REPLY("x=%.2f y=%.2f z=%.2f zoom=%.3f map_size=%u view %d, the eye drawn at %.2f %.2f %.2f%s%s\n", cam[0], cam[1], cam[2],
        camera_zoom_now(), map_get_size(game_map()), camera_get_view(c), (double)e[0], (double)e[1], (double)e[2],
        camera_get_follow_unit(c) ? " following a unit" : "", camera_get_lock_unit(c) ? ", locked on it" : "");
}

// daynight [on | off] [hour <0..24>]: the game's day/night cycle (EEPhysics.day_cycle, as the scenario effect Day/Night
// Cycle Time switches it: a day in 600 s of game time) and the hour it is at (as the effect Daylight Hour sets it);
// without arguments both read. Between steps, as every command: the time of day only lights the world
internal void cmd_daynight(char *out, const char *args) {
    ee_physics *ph = game_physics();
    if (!ph || !game_map()) { REPLY("error: no game\n"); return; }
    char w[16] = "";
    int n = 0;
    while (sscanf(args, "%15s %n", w, &n) == 1) {
        args += n;
        if (!strcmp(w, "on") || !strcmp(w, "off")) physics_set_day_cycle(ph, w[1] == 'n');
        else if (!strcmp(w, "hour")) {
            float h = -1;
            if (sscanf(args, "%f %n", &h, &n) < 1 || !(h >= 0 && h < 24)) { REPLY("error: usage: daynight hour <0..24>\n"); return; }
            args += n;
            game_set_hour(h);
        } else { REPLY("error: usage: daynight [on | off] [hour <0..24>]\n"); return; }
    }
    REPLY("day/night cycle %s, %.2f o'clock (a day in 600 s of game time)\n", physics_get_day_cycle(ph) ? "on" : "off", (double)game_hour());
}

// sites <player>: resource sites the AI knows per town (EECP town 0x28 bytes at player+0xB50[i]: +0x18 active,
// +8/+0xC vector of sites; site: +0x38 resource type, +0x40 amount left, +0x1C/+0x20 position). The
// gatherer count is the world's per-site map (0x52E5F7 on 0x918300) that the AI compares against the
// cap from table 0x917BB0 entry 0x16 (0x48E817) when it picks a mine.
internal void cmd_sites(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no AI player %d (AI players are registered on their first update)\n", p); return; }
    unsigned cap = table_value(0x16);
    REPLY("P%d cap(table 0x16)=%u\n", p, cap);
    ee_zone **tb = player_get_zones_begin(pl); ee_zone **te = player_get_zones_end(pl);
    for (int t = 0; tb && tb + t < te; t++) {
        ee_zone *town = tb[t];
        if (!town) continue;
        REPLY(" town %d active=%d\n", t, zone_get_active(town));
        void **sb = zone_get_sites_begin(town), **se = zone_get_sites_end(town);
        for (int s = 0; sb && sb + s < se; s++) {
            ee_unit *site = sb[s];
            if (!site) continue;
            unsigned n = site_gatherers(site);
            REPLY("  site %p type=%d amount=%d pos=%d,%d gatherers=%u\n", (void *)site, unit_get_resource(site),
                  unit_get_amount(site), unit_get_x(site), unit_get_y(site), n);
        }
    }
}

// foodcheck <player>: evaluates FindFoodSite's (0x48BBA8) conditions for the first food site of every
// zone (0x4886F2(2)), relative to the AI's base (build manager +0x12C/+0x130).
internal void cmd_foodcheck(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    if (!cm) { REPLY("error: no AI player %d\n", p); return; }
    void *bm = civ_mgr_get_build_mgr(cm);
    ivec2 base = build_mgr_get_base(bm);
    int r = player_get_dropoff_distance(pl);
    short base_region = (short)map_area(base, 2);
    unsigned cap = table_value(0x16);
    REPLY("P%d base=%d,%d region=%d radius=%d (pass1 d2<%d, pass3 d2<%d) cap=%u\n", p, base.x, base.y,
          base_region, r, r * r * 4, r * r * 36, cap);
    ee_zone **tb = player_get_zones_begin(pl); ee_zone **te = player_get_zones_end(pl);
    for (int t = 0; tb && tb + t < te; t++) {
        ee_zone *zone = tb[t];
        ee_unit *s = zone ? zone_site(zone, 2) : NULL;
        if (!s) continue;
        ivec2 pos = unit_get_tile(s);
        REPLY(" zone %2d active=%d site %d,%d class=%#x region=%d explored=%d gatherers=%u amount=%d state=%d"
              " zone+14=%d enemy=%d d2=%d\n", t, zone_get_active(zone), pos.x, pos.y, unit_type_id(s),
              (short)map_area(pos, 2),
              explored_by(s, pl),
              site_gatherers(s),
              unit_get_amount(s), unit_vis_get_flag(unit_get_vis(s)), zone_get_drop(zone),
              build_mgr_enemy_near(bm, pos.x, pos.y), ivec2_dist2(pos, base));
    }
}

// costs <player> [unit type ...]: next epoch tech cost (tech tree +8 + epoch*0x54 record, +8 -> data,
// costs at +0x24.. food,wood,stone,gold,iron) and unit costs (object data 0x9418A0[type], same layout).
internal void print_costs(char *out, const char *tag, ee_tech_data *data) {
    if (!data) { REPLY("%s: no data\n", tag); return; }
    REPLY("%s: data=%p cost(f,w,s,g,i)=%d,%d,%d,%d,%d\n", tag, (void *)data, tech_data_get_cost(data, 2), tech_data_get_cost(data, 3),
          tech_data_get_cost(data, 4), tech_data_get_cost(data, 5), tech_data_get_cost(data, 6));
}
internal void cmd_costs(char *out, const char *args) {
    int p = 0, n = 0;
    sscanf(args, "%d %n", &p, &n);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no AI player %d\n", p); return; }
    ee_tech_tree *tt = player_get_tech_tree(pl);
    int ep = tech_tree_get_epoch(tt);
    for (int e = ep + 1; e <= ep + 2 && e <= 13; e++) {
        ee_tt_epoch *rec = tech_tree_epoch_rec_at(tt, e);
        char tag[48];
        os_sprintf(tag, "epoch %d tech (req %d)", e, tt_epoch_get_needed(rec));
        print_costs(out, tag, tt_epoch_get_tech_data(rec));
    }
    const char *a = args + n;
    int type, k;
    while (sscanf(a, "%d%n", &type, &k) == 1) {
        char tag[32];
        os_sprintf(tag, "unit %d", type);
        ee_unit_type *obj = type_data(type);
        ee_tech *tech = obj ? tech_tree_lookup(tt, unit_type_get_tech(obj)) : NULL;
        print_costs(out, tag, tech ? tech_get_data(tech) : NULL);   // costs live in the unit's tech
        a += k;
    }
}



// units <player>: the AI's citizens per resource list (rm+0xA4 + i*0x14, deque: +0xC first offset,
// +0x10 count), grouped by current goal (unit+0x1EC) and gather target (EEUGGather+0x38).
internal void cmd_units(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    if (!rm) { REPLY("error: no AI player %d\n", p); return; }
    static const char *names[7] = { "list0", "list1", "food", "wood", "stone", "gold", "iron" };
    for (int i = 0; i < 7; i++) {
        uint8_t *dq = resource_mgr_list_at(rm, i);
        unsigned first = deque_front(dq), n = deque_count(dq);
        if (!n) continue;
        REPLY("%s: %u units\n", names[i], n);
        struct { const char *goal; void *target; int count, x, y; } g[48];
        int ng = 0;
        for (unsigned k = 0; k < n; k++) {
            ee_unit *u = deque_at(dq, first + k);
            if (!u) continue;
            ee_goal *goal = unit_get_goal(u);
            const char *gn = rtti_name(goal);
            void *tgt = (goal && !strcmp(gn, "EEUGGather@@")) ? goal_get_site(goal) : NULL;
            int j = 0;
            while (j < ng && !(g[j].goal == gn && g[j].target == tgt)) j++;
            if (j == ng) {
                if (ng == 48) continue;
                g[ng].goal = gn; g[ng].target = tgt; g[ng].count = 0;
                g[ng].x = unit_get_x(u); g[ng].y = unit_get_y(u);
                ng++;
            }
            g[j].count++;
        }
        for (int j = 0; j < ng; j++)
            REPLY("  %3d x %-24s target=%p (first unit at %d,%d)\n", g[j].count, g[j].goal, g[j].target, g[j].x, g[j].y);
    }
}

// Runs on the game thread.
internal double g_step_load_ms;   // the pipe's stepload (hook_phys_step)
internal int g_step_tools;   // hook_phys_step's test tools (a test run, the pipe's stepload): without them it checks the gates alone
internal void __thiscall hook_phys_step(ee_physics *phys);
internal void gate_chains_check(void);   // engine/gate_chain.c: before each step (every 5 s)
internal void execute(const char *cmd, char *out) {
    char verb[32] = "";
    int n = 0;
    sscanf(cmd, "%31s %n", verb, &n);
    const char *args = cmd + n;
    char targs[512];   // a type's identifier in its place: its number (unitnames.c)
    const char *bad;
    int bad_n, ta = type_args(verb, args, targs, sizeof targs, &bad, &bad_n);
    if (ta < 0) { REPLY("error: %s: '%.*s' is no type (the identifiers: docs/units.md)\n", verb, bad_n, bad); return; }
    if (ta > 0) args = targs;
    // the renderer asked about or for pictures: a test's lean picture ends (engine/render.c A TEST'S LEAN PICTURE)
    if (!strcmp(verb, "shadows") || !strcmp(verb, "water") || !strcmp(verb, "picture") || !strcmp(verb, "record") || !strcmp(verb, "camtrace")) rd_lean_end();
    if (!strcmp(verb, "ping")) REPLY("pong\n");
    else if (!strcmp(verb, "status")) cmd_status(out);
    else if (!strcmp(verb, "camera")) cmd_camera(out, args);
    else if (!strcmp(verb, "daynight")) cmd_daynight(out, args);
    else if (!strcmp(verb, "overlay")) cmd_overlay(out, args);
    else if (!strcmp(verb, "rprobe")) cmd_rprobe(out, args);
    else if (!strcmp(verb, "shadows")) cmd_shadows(out, args);
    else if (!strcmp(verb, "water")) cmd_water(out, args);
    else if (!strcmp(verb, "picture")) cmd_picture(out, args);
    else if (!strcmp(verb, "wreck")) cmd_wreck(out, args);
    else if (!strcmp(verb, "palette")) cmd_palette(out, args);
    else if (!strcmp(verb, "record")) cmd_record(out, args);
    else if (!strcmp(verb, "sites")) cmd_sites(out, args);
    else if (!strcmp(verb, "minecheck")) cmd_minecheck(out, args);
    else if (!strcmp(verb, "texts")) cmd_texts(out, args);
    else if (!strcmp(verb, "units")) cmd_units(out, args);
    else if (!strcmp(verb, "foodcheck")) cmd_foodcheck(out, args);
    else if (!strcmp(verb, "explored")) cmd_explored(out, args);
    else if (!strcmp(verb, "costs")) cmd_costs(out, args);
    else if (!strcmp(verb, "threat")) cmd_threat(out, args);
    else if (!strcmp(verb, "nullmember")) cmd_nullmember(out, args);
    else if (!strcmp(verb, "attacknow")) cmd_attacknow(out, args);
    else if (!strcmp(verb, "attacks")) cmd_attacks(out, args);
    else if (!strcmp(verb, "asgtrace")) cmd_asgtrace(out, args);
    else if (!strcmp(verb, "train")) cmd_train(out, args);
    else if (!strcmp(verb, "enqueue")) cmd_enqueue(out, args);
    else if (!strcmp(verb, "give")) cmd_give(out, args);
    else if (!strcmp(verb, "playas")) cmd_playas(out, args);
    else if (!strcmp(verb, "godmode")) cmd_godmode(out, args);
    else if (!strcmp(verb, "godview")) cmd_godview(out, args);
    else if (!strcmp(verb, "continent")) cmd_continent(out, args);
    else if (!strcmp(verb, "lands")) cmd_lands(out, args);
    else if (!strcmp(verb, "territories")) cmd_territories(out, args);
    else if (!strcmp(verb, "aigroup")) cmd_aigroup(out, args);
    else if (!strcmp(verb, "landing")) cmd_landing(out, args);
    else if (!strcmp(verb, "vis")) cmd_vis(out, args);
    else if (!strcmp(verb, "intel")) cmd_intel(out, args);
    else if (!strcmp(verb, "calloff")) cmd_calloff(out, args);
    else if (!strcmp(verb, "aitoggle")) cmd_aitoggle(out, args);
    else if (!strcmp(verb, "scentarget")) cmd_scentarget(out, args);
    else if (!strcmp(verb, "wonders")) cmd_wonders(out, args);
    else if (!strcmp(verb, "handover")) cmd_handover(out, args);
    else if (!strcmp(verb, "vistrack")) cmd_vistrack(out, args);
    else if (!strcmp(verb, "terrain")) cmd_terrain(out, args);
    else if (!strcmp(verb, "board")) cmd_board(out, args);
    else if (!strcmp(verb, "transports")) cmd_transports(out, args);
    else if (!strcmp(verb, "clickwork")) cmd_clickwork(out, args);
    else if (!strcmp(verb, "bunker")) cmd_bunker(out, args);
    else if (!strcmp(verb, "teleporter")) cmd_teleporter(out, args);
    else if (!strcmp(verb, "fogwatch")) cmd_fogwatch(out, args);
    else if (!strcmp(verb, "firerate")) cmd_firerate(out, args);
    else if (!strcmp(verb, "targets")) cmd_targets(out, args);
    else if (!strcmp(verb, "army")) cmd_army(out, args);
    else if (!strcmp(verb, "wave")) cmd_wave(out, args);
    else if (!strcmp(verb, "charge")) cmd_charge(out, args);
    else if (!strcmp(verb, "hunter")) cmd_hunter(out, args);
    else if (!strcmp(verb, "screen")) cmd_screen(out, args);
    else if (!strcmp(verb, "seaop")) cmd_seaop(out, args);
    else if (!strcmp(verb, "count")) cmd_count(out, args);
    else if (!strcmp(verb, "gridcheck")) cmd_gridcheck(out, args);
    else if (!strcmp(verb, "objs")) cmd_objs(out, args);
    else if (!strcmp(verb, "sndstate")) cmd_sndstate(out, args);
    else if (!strcmp(verb, "sndchan")) cmd_sndchan(out, args);
    else if (!strcmp(verb, "seltest")) cmd_seltest(out, args);
    else if (!strcmp(verb, "drawcount")) cmd_drawcount(out, args);
    else if (!strcmp(verb, "sightcount")) cmd_sightcount(out, args);
    else if (!strcmp(verb, "offmap")) cmd_offmap(out, args);
    else if (!strcmp(verb, "textlog")) cmd_textlog(out, args);
    else if (!strcmp(verb, "textstate")) cmd_textstate(out, args);
    else if (!strcmp(verb, "llm")) cmd_llm(out, args);
    else if (!strcmp(verb, "watchtech")) cmd_watchtech(out, args);
    else if (!strcmp(verb, "watchtype")) cmd_watchtype(out, args);
    else if (!strcmp(verb, "techs")) cmd_techs(out, args);
    else if (!strcmp(verb, "build")) cmd_build(out, args);
    else if (!strcmp(verb, "sitecheck")) cmd_sitecheck(out, args);
    else if (!strcmp(verb, "found")) cmd_found(out, args);
    else if (!strcmp(verb, "wall")) cmd_wall(out, args);
    else if (!strcmp(verb, "wallfit")) cmd_wallfit(out, args);
    else if (!strcmp(verb, "wallghost")) cmd_wallghost(out, args);
    else if (!strcmp(verb, "wallplace")) cmd_wallplace(out, args);
    else if (!strcmp(verb, "gate")) cmd_gate(out, args);
    else if (!strcmp(verb, "bqadd")) cmd_bqadd(out, args);
    else if (!strcmp(verb, "plan")) cmd_plan(out, args);
    else if (!strcmp(verb, "hurt")) cmd_hurt(out, args);
    else if (!strcmp(verb, "drops")) cmd_drops(out, args);
    else if (!strcmp(verb, "huntcheck")) cmd_huntcheck(out, args);
    else if (!strcmp(verb, "bqueue")) cmd_bqueue(out, args);
    else if (!strcmp(verb, "canbuild")) cmd_canbuild(out, args);
    else if (!strcmp(verb, "tech")) cmd_tech(out, args);
    else if (!strcmp(verb, "epochup")) cmd_epochup(out, args);
    else if (!strcmp(verb, "lineup")) cmd_lineup(out, args);
    else if (!strcmp(verb, "rlist")) cmd_rlist(out, args);
    else if (!strcmp(verb, "basemap")) cmd_basemap(out, args);
    else if (!strcmp(verb, "ringmap")) cmd_ringmap(out, args);
    else if (!strcmp(verb, "defence")) cmd_defence(out, args);
    else if (!strcmp(verb, "tinfo")) cmd_tinfo(out, args);
    else if (!strcmp(verb, "placemap")) cmd_placemap(out, args);
    else if (!strcmp(verb, "navy")) cmd_navy(out, args);
    else if (!strcmp(verb, "chat")) cmd_chat(out, args);
    else if (!strcmp(verb, "say")) cmd_say(out, args);
    else if (!strcmp(verb, "chatme")) cmd_chatme(out, args);
    else if (!strcmp(verb, "trig")) cmd_trig(out, args);
    else if (!strcmp(verb, "stats")) cmd_stats(out, args);
    else if (!strcmp(verb, "diplo")) cmd_diplo(out, args);
    else if (!strcmp(verb, "persona")) cmd_persona(out, args);
    else if (!strcmp(verb, "spawn")) cmd_spawn(out, args);
    else if (!strcmp(verb, "herds")) herds_make(out, REPLY_CAP);
    else if (!strcmp(verb, "cast")) cmd_cast(out, args);
    else if (!strcmp(verb, "airraid")) cmd_airraid(out, args);
    else if (!strcmp(verb, "modmsg")) cmd_modmsg(out, args);
    else if (!strcmp(verb, "spawnline")) cmd_spawnline(out, args);
    else if (!strcmp(verb, "script")) cmd_script(out, args);
    else if (!strcmp(verb, "save")) cmd_save(out, args);
    else if (!strcmp(verb, "scrolltest")) cmd_scrolltest(out, args);
    else if (!strcmp(verb, "camtrace")) cmd_camtrace(out, args);
    else if (!strcmp(verb, "arrows")) cmd_arrows(out, args);
    else if (!strcmp(verb, "aim")) cmd_aim(out, args);
    else if (!strcmp(verb, "lob")) cmd_lob(out, args);
    else if (!strcmp(verb, "behind")) cmd_behind(out, args);
    else if (!strcmp(verb, "uinfo")) cmd_uinfo(out, args);
    else if (!strcmp(verb, "selected")) cmd_selected(out, args);
    else if (!strcmp(verb, "move")) cmd_move(out, args);
    else if (!strcmp(verb, "fmove")) cmd_fmove(out, args);
    else if (!strcmp(verb, "ddinfo")) cmd_ddinfo(out, args);
    else if (!strcmp(verb, "topbar")) cmd_topbar(out, args);
    else if (!strcmp(verb, "form")) cmd_form(out, args);
    else if (!strcmp(verb, "edmap")) cmd_edmap(out, args);
    else if (!strcmp(verb, "mptake")) cmd_mptake(out, args);
    else if (!strcmp(verb, "controls")) cmd_controls(out, args);
    else if (!strcmp(verb, "uifire")) cmd_uifire(out, args);
    else if (!strcmp(verb, "mapoptions")) cmd_mapoptions(out, args);
    else if (!strcmp(verb, "mapkeep")) cmd_mapkeep(out, args);
    else if (!strcmp(verb, "ruleoptions")) cmd_ruleoptions(out, args);
    else if (!strcmp(verb, "terraincolour")) cmd_terraincolour(out, args);
    else if (!strcmp(verb, "playercolour")) cmd_playercolour(out, args);
    else if (!strcmp(verb, "rules")) cmd_rules(out, args);
    else if (!strcmp(verb, "dscreen")) cmd_dscreen(out, args);
    else if (!strcmp(verb, "treaty")) cmd_treaty(out, args);
    else if (!strcmp(verb, "neutral")) cmd_neutral(out, args);
    else if (!strcmp(verb, "ddpoke")) cmd_ddpoke(out, args);
    else if (!strcmp(verb, "watch")) { unsigned a = 0; int l = 4; sscanf(args, "%x %d", &a, &l); watch_set(a, l); REPLY("ok: watching %08x len %d\n", a, l); }
    else if (!strcmp(verb, "speed")) {
        float s = (float)atof(args[0] == 'x' ? args + 1 : args);
        if (args[0] == 'x' && s > 0) s = speed_steps_set(s);   // xN: the + key's speeds - above 2.5 more steps of 2.5
        if (s > 0) { g_auto.speed = s; apply_game_speed(s); }   // also keeps autotest from reverting it
        REPLY("speed=%.2f (shown x%g)\n", *game_speed_var(), (double)speed_shown());
    }
    else if (!strcmp(verb, "turbo")) {
        if (*args) g_turbo = atoi(args);
        REPLY("turbo=%d\n", g_turbo);
    }
    else if (!strcmp(verb, "stepload")) {
        if (*args) g_step_load_ms = atof(args);
        // the step hook is every game's (ctl_start), its test tools a test run's: in a normal game (the console,
        // control_pipe) they go on now; the hook put in here only if ctl_start's failed - a vtable slot, set between steps
        if (g_step_load_ms > 0) g_step_tools = 1;
        if (g_step_load_ms > 0 && !phys_step_hooked_by(hook_phys_step) && !patch_phys_step(hook_phys_step))
            REPLY("error: the step hook could not be put in - stepload does nothing\n");
        REPLY("stepload: each step at least %.1f ms (a heavy late game's steps for the renderer's tests; 0 off)\n", g_step_load_ms);
    }
    else if (!strcmp(verb, "pause") || !strcmp(verb, "resume")) {
        int want = verb[0] == 'p';
        if (game_paused() == want) REPLY("ok: already %s\n", want ? "paused" : "running");
        else REPLY(queue_pause_toggle() ? "ok: %s queued\n" : "error: game refused %s\n", verb);
    }
    else if (!strcmp(verb, "wmclose")) {
        // WM_CLOSE to the game's windows - the game's own way out, with its teardown (quit and the autotest's end
        // terminate the process and never run it)
#ifdef _WIN32
        struct { DWORD pid; int n; } c = { GetCurrentProcessId(), 0 };
        EnumWindows(close_own_window, (LPARAM)&c);
        REPLY("ok: WM_CLOSE posted to %d windows\n", c.n);
#else
        REPLY("error: wmclose is Windows' (Linux/macOS have no WM_CLOSE to post)\n");
#endif
    }
    else if (!strcmp(verb, "quit")) {
        os_lock_enter(&g_lock);   // the LLM worker and the pipe thread write the log too
        if (g_log) { fprintf(g_log, "# control: quit\n"); fclose(g_log); g_log = NULL; }
        os_lock_leave(&g_lock);
        os_exit_now(0);
    }
    else REPLY("error: unknown command '%s' (ping status camera [x y] speed [s] pause resume quit peek poke)\n", verb);
}

// RTSPhysics::Main (0x5532FB) is the simulation thread's loop; each pass, running or paused, starts with
// TSThread::Receive (imported, thiscall, 3 args) through `call [0x8236B0]` at 0x553348. Pending control
// commands run right before it: between simulation steps, on the thread that owns the game state.

internal void diplo_safe_point(void);   // diplo.c: queued surrenders
internal void upgrade_stragglers(void); // defence.c: towers/walls/gates finished after their upgrade
internal void sound_tick(uint32_t now);  // sound.c: sound_log
internal void llm_tick(void);           // llm.c: the language model's answers
internal void script_triggers(uint32_t now);   // scripts.c: the setup scripts' triggers
internal void fm_tick(void);            // fleetmove.c: `fmove trace`
internal void ff_linger_tick(void);     // groupmove.c: units of an arrived formation back to their spots
internal void build_retry_tick(void);   // buildretry.c: citizens that stopped a tile off a building site sent again
internal void work_places_tick(void);   // work_places.c: citizens that gave up their way into a building to populate sent again
internal void walls_safe_point(void);   // walls.c: the scenario editor's walls, after its place actions
internal void units_first_tick(void);   // unitsfirst.c: a unit shooting a building looks for an enemy unit between shots
internal void mapgen_safe_point(int running);  // mapgen.c: a start's citizens taken aboard (THE START)
internal void answer_fire_tick(void);   // unitsfirst.c: an idle unit shot from beyond its reply range goes for its attacker
internal void nearest_first_tick(void);   // unitsfirst.c: a unit walking after its own pick turns on a nearer enemy
internal void spoils_tick(void);        // spoils.c: a resigned player's buildings and units
internal void system_line(const char *text, int ms);   // voice/chat.c
internal void notices_show(void);   // voice/chat.c: the faults the mod caught, on the screen (base/notices.c)

// THE CONSOLE IN THE CHAT: a chat line of the local player that begins with '>' is a command of the pipe ("> status",
// ">spawn 2 knight 40 40"), run at the pipe's own place (hook_sim_receive, between steps) and its reply shown in the
// chat as white lines - CONSOLE_LINES of them, wrapped at CONSOLE_WIDTH, the whole reply in the log. The chat
// message's execute hands it over (diplo.c hook_ingame_chat, through g_chat_console: set by the wiring). Only where
// the pipe is open (control_pipe, test runs) and with one human: a command on one PC desyncs a multiplayer game.
// The pipe thread's own commands (peek / poke aside: safe anywhere) need the pipe: profile samples the simulation
// thread, the window commands wait for the window's.
// Lines of one tick arrive together: CONSOLE_QUEUE of them wait, one runs at each hook_sim_receive (the chat's
// execute and that hook are both the simulation thread's).
enum { CONSOLE_LINES = 16, CONSOLE_WIDTH = 110, CONSOLE_QUEUE = 8 };
internal int g_console_on;            // ctl_start: the pipe's own switch
internal char g_console_cmd[CONSOLE_QUEUE][512];
internal unsigned g_console_head, g_console_tail;
internal int chat_console(const char *text) {   // the simulation thread; 1: the line was a command
    if (*text != '>') return 0;
    if (!g_console_on || g_mp) {
        system_line(g_mp ? "console: not in a multiplayer game (a command on one PC desyncs it)"
                         : "console: closed - ageofai.ini [general] control_pipe=1 opens it", 10000);
        return 1;
    }
    while (*++text == ' ') {}
    if (!*text) return 1;
    if (g_console_tail - g_console_head >= CONSOLE_QUEUE) {
        system_line("console: too many commands at once - this one is dropped", 10000);
        return 1;
    }
    os_strcpyn(g_console_cmd[g_console_tail++ % CONSOLE_QUEUE], text, sizeof g_console_cmd[0]);
    return 1;
}
internal void console_run(void) {
    static char out[REPLY_CAP];
    const char *cmd = g_console_cmd[g_console_head % CONSOLE_QUEUE];
    char verb[16] = "";
    int n = 0;
    sscanf(cmd, "%15s %n", verb, &n);
    out[0] = 0;
    if (!strcmp(verb, "peek") || !strcmp(verb, "poke")) mem_command(verb, cmd + n, out);
    else if (!strcmp(verb, "profile") || !strcmp(verb, "uipost") || !strcmp(verb, "vmouse") || !strcmp(verb, "vclick")
             || !strcmp(verb, "vdrag") || !strcmp(verb, "vwheel") || !strcmp(verb, "vmini") || !strcmp(verb, "wclick") || !strcmp(verb, "wtype") || !strcmp(verb, "shot")
             || !strcmp(verb, "mapshot"))
        REPLY("error: %s works through the pipe only (scripts/test/eectl.py)\n", verb);
    else execute(cmd, out);
    ctl_log("console '%s': %s", cmd, out);
    g_console_head++;
    if (!out[0]) REPLY("ok\n");
    ee_game_data *opt = game_data();
    int ms = opt ? game_data_get_line_ms(opt) * 3 : 30000, shown = 0, more = 0;
    for (char *p = out; *p; ) {
        size_t len = strcspn(p, "\n");
        char *next = p + len + (p[len] == '\n');
        while (len) {   // wrapped at a space where there is one
            size_t take = len;
            if (take > CONSOLE_WIDTH) {
                take = CONSOLE_WIDTH;
                for (size_t k = CONSOLE_WIDTH; k > CONSOLE_WIDTH / 2; k--) if (p[k] == ' ') { take = k; break; }
            }
            if (shown < CONSOLE_LINES) {
                char line[CONSOLE_WIDTH + 1];
                os_strcpyn(line, p, (int)take + 1);
                for (char *t = line; *t; t++) if (*t == '\t' || *t == '\r') *t = ' ';
                system_line(line, ms);
                shown++;
            } else more++;
            p += take;
            len -= take;
            while (len && *p == ' ') { p++; len--; }
        }
        p = next;
    }
    if (more) {
        char line[80];
        snprintf(line, sizeof line, "... %d more lines in ageofai_log.csv (# control: console)", more);
        system_line(line, ms);
    }
}

// The world's turns only while the simulation runs: the loop (RTSPhysics::Main 0x5532FB) calls Receive on every pass,
// a game or not - on the statistics screen and in the menus it idles round it (Sleep(1)) - so at a game's end its
// players and units were read here while the main thread freed them (a tester's crash 2026-11-29, quitting a
// 52-minute skirmish: spoils_tick's player_get_out on a freed EEPlayer). running is the game's own test for its step,
// which follows in the same pass, and only this thread writes it (vf6 0x5534F8 handles the 0x402 / 0x403 / 0x404
// messages after Receive; the main thread posts the stop and waits for it before it changes the world, as
// EEGraphics::vf1 0x4FEEC9 does): what runs here while it is set has the world the step has - freed under it, the
// step would fault too. A pause is the lockstep server's (game.paused) and keeps it set. Not the world's, so always:
// the pipe's commands and the chat's console (menus too), the scenario editor's walls (its own test), the notices on
// the screen, the sound log, a random map's start at sea (mapgen.c: a game's or the editor's).
// UNDER THE WORLD'S LOCK (the player's crash 2026-12-15, the frame a vassal's treaty was accepted): this ran at the
// Receive, before the loop takes the world's write lock for its steps - and changes the world as a step does. The
// alliance shared the vassal's sight, the game dropped the trees the player remembered there, and the next frame drew
// them from the copy made at the last step's end (engine/collect_copy.c: as good as the world while nobody writes it
// without the lock) - one whose tree had been felled long ago was freed memory. So while the simulation runs it is
// called once the steps have the lock (render_3d.c g_rwl_step_in), still before them, and the copy at their end holds
// what it changed. At the Receive as before: no game running (no lock is taken then), and without the own renderer
// (its hooks of the lock; a frame there copies the world itself, at its start).
// OpenEE64 has no such loop to hook: its tick_end event (ee/EEModEvents.h: after each tick's flush, on the simulation's
// thread, under the world's write lock) calls the same safe point - only while a game runs, so the menus' and the
// editor's parts there have no pass (the editor's hooks are not there either).
internal int sim_started(void);
internal void god_orders_step(void);   // engine/editor_orders.c
internal void safe_point(void) {
    if (sim_started()) {
        neutral_safe_point();   // the simulation's thread noted: the neutral stance's flips (game/neutral.c)
        god_orders_step();   // IN GODVIEW TOO: the one selected unit's orders drawn - paused too
        diplo_safe_point();
        upgrade_stragglers();
        aim_tick();
        ff_linger_tick();
        build_retry_tick();
        work_places_tick();
        units_first_tick();
        answer_fire_tick();
        nearest_first_tick();
        spoils_tick();
        fm_tick();
        llm_tick();
        if (!g_rm_seen && game_time() > 0) autotest_tick(game_time());   // games without AI (scenarios)
        script_triggers(game_time());
    }
    walls_safe_point();
    mapgen_safe_point(sim_started());   // (a game's once it runs, the editor's once it drew the map: its own test)
    sound_tick(game_time());
    notices_show();
    if (g_req.state == 1 && os_atomic_cas(&g_req.state, 2, 1) == 1) {
        execute(g_req.cmd, g_req.out);
        g_req.state = 3;
        os_event_set(g_req.done);
    }
    if (g_console_head != g_console_tail) console_run();
}

#ifdef EE_MOD_NATIVE
int ageofai_on_tick_end(void (*fn)(void));   // openee64/api/main.cpp: a handler of OpenEE64's tick_end
internal BOOL patch_sim_loop(void) { return ageofai_on_tick_end(safe_point); }
#else
internal void (*g_rwl_step_in)(void);   // engine/render_3d.c: called once the steps have the world's lock ...
internal int g_rwl_step_seen;           // ... which its hook has seen
internal void safe_point_locked(void) { if (sim_started()) safe_point(); }
internal long __thiscall hook_sim_receive(void *thread, void *a, void *b, void *c) {
    if (g_rwl_step_seen) g_rwl_step_in = safe_point_locked;   // from this pass's lock on
    if (!g_rwl_step_in || !sim_started()) safe_point();
    return ts_receive(thread, a, b, c);
}

// the simulation loop's `call [TSThread::Receive]` -> hook_sim_receive
internal BOOL patch_sim_loop(void) { return patch_sim_receive(hook_sim_receive); }
#endif

// Turbo (autotest): each pass of the simulation loop first waits for a TMTimer (thread +0x48, period +0x54 =
// 22 ms) to set an event - TSEvent::Wait(3000) through `call [0x823688]` at 0x5533C5 (0 = signalled, 0x11 =
// timeout) - then runs up to 2 steps of 1000 * speed / 44 ms game time each. So the game speed only makes the
// steps coarser; the sim thread itself idles most of the time. With turbo the wait returns at once and the
// steps follow each other as fast as the CPU allows, same step size, same results.
internal long __thiscall hook_sim_wait(void *ev, unsigned long ms) {
    // only while steps are granted: otherwise a real (short) wait, so the client, server and pathfinding threads
    // the simulation waits for get the CPU instead of a spinning loop
    ee_physics *phys = game_physics();
    if (pic_clock_on() && pic_clock_hold()) return phys && physics_get_steps_granted(phys) ? 0 : ts_wait(ev, 1);   // a recording's time
    if (g_turbo && phys && physics_get_steps_granted(phys)) return 0;
    return ts_wait(ev, g_turbo ? 1 : ms);
}


// Turbo, part 2: the steps themselves are granted by the lockstep server (EEServer [0x91984C], a
// NESynchronousServer in low-level engine.dll): its Send thread sends a "communications tick" every
// SendInterval ms (+0x198, 350) granting PTs-per-CT physics steps (+0x1F9, 15) - about 43 steps a second, the
// real limit. Its wait is `call [WaitForMultipleObjects]` at module+0x55DF5 (3 events, timeout = next tick).
// With turbo the wait times out as soon as the simulation has processed every tick sent (+0x10 processed in
// physics == +0x190 current tick) and used up its steps (EEPhysics [0x919774] +0xB8 == 0): the next tick follows
// at once. Ticks are thereby sent at the same points of the simulation as at normal pace, where the simulation
// always finishes a tick long before the next one - player and AI inputs land in the same ticks. "Used up" means out
// of the last step too: +0xB8 is 0 already while the last step runs, and the AI hands its messages to the server
// during a step (the last one's too) - sent before it ends, the next tick went out without them and they landed a
// tick late, now and then (game_seed runs parted: docs/testing.md). g_in_step: hook_phys_step around each step.
// And the messages travel: the server's send (slot 6) hands each to its communications layer, and another thread puts
// it into the list the next tick takes (+0x84, its count +0x94, under the lock +0x15C; rva 0x54D3F) - a message handed
// in a tick's 14th of 15 steps missed the next tick in 1 of 8 runs (2026-10-22). So the next tick also waits until the
// list holds every message handed since the last one (g_handed, counted in hook_srv_send) - 200 ms at most, then it goes
// as before (logged).
internal volatile LONG g_in_step, g_handed, g_handed_at_tick;
internal server_send_fn g_srv_send_next;
internal void __thiscall hook_srv_send(ee_server *srv, ee_msg *msg, int to) {
    os_atomic_inc(&g_handed);
    g_srv_send_next(srv, msg, to);
}
internal void hook_server_send(void) {   // the server's send slot (with trace.c's sync_srv_send: whichever comes second calls the first)
    void *srv = game_server();
    if (g_srv_send_next || !srv) return;
    g_srv_send_next = patch_server_send(srv, hook_srv_send);
}
internal void (*g_step_after)(void *phys);   // trace.c: the sync trace's line after each step
internal void sr_step_timed(double ms);    // shiproute.c: each step's time (a slow one's line, its searches)
internal int is_game_code(uintptr_t a);    // display.c
internal int is_own_code(uintptr_t a);
internal int is_return_address(uintptr_t a);
internal void crash_addr(char *buf, size_t cap, uintptr_t a);   // base/watch.c

// A slow step's samples (test runs): a step that runs past STEP_WATCH_MS is sampled every few ms by step_watch's
// thread till it ends - where it is (the top frame) and the innermost return address into the game's code and into
// the mod's - and the step's end logs them (# slow step samples). One step in minutes ran 180 ms beside its 25 ms of
// route searches (the player's autosave, 2026-10-28): a sampling profiler over seconds can't catch that one.
#define STEP_WATCH_MS 60
enum { STEP_SAMPLES = 64 };
internal volatile LONGLONG g_step_t0;
internal volatile DWORD g_step_thread;
internal volatile LONG g_step_n;
internal struct { uintptr_t eip, game, own; } g_step_smp[STEP_SAMPLES];
#ifdef _WIN32
internal DWORD WINAPI step_watch(void *arg) {
    (void)arg;
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    HANDLE h = NULL;
    DWORD h_id = 0;
    static uintptr_t stack[2048];
    for (;;) {
        Sleep(4);
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        LONGLONG t0 = g_step_t0;
        if (!g_in_step || !t0 || (now.QuadPart - t0) * 1000 < (LONGLONG)STEP_WATCH_MS * f.QuadPart || g_step_n >= STEP_SAMPLES
            || g_step_load_ms > 0) continue;   // stepload's steps are slow by its wait
        if (h_id != g_step_thread) {
            if (h) CloseHandle(h);
            h_id = g_step_thread;
            h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, h_id);
        }
        if (!h || SuspendThread(h) == (DWORD)-1) continue;
        CONTEXT c = { .ContextFlags = CONTEXT_CONTROL };
        SIZE_T got = 0;
        BOOL ok = GetThreadContext(h, &c);
        if (ok && !ReadProcessMemory(GetCurrentProcess(), (void *)(uintptr_t)c.Esp, stack, sizeof stack, &got))
            ReadProcessMemory(GetCurrentProcess(), (void *)(uintptr_t)c.Esp, stack, 2048, &got);
        ResumeThread(h);
        if (!ok || !g_in_step) continue;
        uintptr_t game = 0, own = 0;
        for (size_t i = 0; i < got / sizeof *stack && (!game || !own); i++) {
            if (!is_return_address(stack[i])) continue;
            if (!game && is_game_code(stack[i])) game = stack[i];
            if (!own && is_own_code(stack[i])) own = stack[i];
        }
        LONG k = g_step_n;
        g_step_smp[k].eip = c.Eip; g_step_smp[k].game = game; g_step_smp[k].own = own;
        g_step_n = k + 1;
    }
    return 0;
}
#else
// Linux/macOS have no thread suspend and context read: no slow step's samples (g_step_n stays 0)
internal OS_THREAD(step_watch, arg) { (void)arg; return 0; }
#endif
internal void step_samples_log(void) {
    int n = (int)g_step_n;
    if (!n || !g_log) { g_step_n = 0; return; }
    char line[4096];
    int len = snprintf(line, sizeof line, "# slow step samples (%d, every ~5 ms past %d ms; top / game / mod):", n, STEP_WATCH_MS);
    for (int k = 0; k < n && len < (int)sizeof line - 200; k++) {
        char a[64], b[64], c[64];
        crash_addr(a, sizeof a, g_step_smp[k].eip);
        if (g_step_smp[k].game) crash_addr(b, sizeof b, g_step_smp[k].game); else os_strcpy(b, "-");
        if (g_step_smp[k].own) crash_addr(c, sizeof c, g_step_smp[k].own); else os_strcpy(c, "-");
        len += snprintf(line + len, sizeof line - (size_t)len, " [%s / %s / %s]", a, b, c);
    }
    log_locked("%s\n", line);
    g_step_n = 0;
}

// Each step of every game: the gates first (engine/gate_chain.c - a gate cut short, or dying in a loaded save, would
// be read through in this step). Until 2026-12-07 the hook was a test run's alone, so that check never ran in a
// player's game: his save with a dying gate crashed at its first steps (0x60383B) while every test of it passed.
// The rest (turbo's step flag, the slow step's samples, the step's time, the sync trace) only with the test tools.
internal void __thiscall hook_phys_step(ee_physics *phys) {
    gate_chains_check();
    pic_clock_step(phys, 0);
    if (!g_step_tools) {
        physics_step(phys);
        pic_clock_step(phys, 1);
        if (g_step_after) g_step_after(phys);
        return;
    }
    if (!g_srv_send_next) hook_server_send();
    static int watching;
    if (!watching) { watching = 1; os_thread_close(os_thread_new(step_watch, NULL)); }
    LARGE_INTEGER t0, t1, f;
    os_perf_count(&t0);
    g_step_thread = os_thread_id();
    g_step_t0 = t0.QuadPart;
    os_atomic_xchg(&g_in_step, 1);
    physics_step(phys);
    if (g_step_load_ms > 0) {   // the pipe's stepload: the step held that long at least, as a heavy game's (no game change)
        LARGE_INTEGER n, fq;
        os_perf_freq(&fq);
        do os_perf_count(&n); while ((double)(n.QuadPart - t0.QuadPart) * 1000.0 / (double)fq.QuadPart < g_step_load_ms);
    }
    pic_clock_step(phys, 1);
    os_atomic_xchg(&g_in_step, 0);
    os_perf_count(&t1);
    os_perf_freq(&f);
    sr_step_timed((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart);
    step_samples_log();
    if (g_step_after) g_step_after(phys);
}

internal int sim_drained(void) {
    ee_server *srv = game_server(); ee_physics *phys = game_physics();
    return srv && phys && server_get_sent(srv) == server_get_done(srv) && physics_get_steps_granted(phys) == 0 &&
           !g_in_step;
}
// The simulation has been started (physics.running): until then nothing is held - a loaded game's clock is at the save's
// time from the first moment and its physics comes back with steps granted, which only the started simulation uses up;
// the server's go-ahead that starts it (engine message 0x2D) waited behind them here: every loaded save in a test stood
// at its first moment, "Loading complete" on the screen (2026-11-02 .. 11-16, turbo or not).
internal int sim_started(void) { ee_physics *phys = game_physics(); return phys && physics_get_running(phys); }

// At normal pace (turbo 0) the tick is due by the clock - and under load (8 large games at a time) the simulation falls
// behind it now and then: the tick went out while the simulation was still in the last one's steps, and a message
// handed in them missed it (1 of 8 Small Islands runs parted at minute 0.8, 2026-10-22). So a due tick waits the same
// way: for the simulation to have used up every tick sent and for the messages handed since the last one. A test game
// slower than real time then runs slower instead of moving its inputs.
#ifdef _WIN32
internal DWORD WINAPI hook_send_wait(DWORD n, const HANDLE *h, BOOL all, DWORD ms) {
    if (!sim_started()) return WaitForMultipleObjects(n, h, all, ms);   // the game's own wait till the simulation runs
    if (!(g_turbo || pic_clock_on()) || !game_time()) {   // (a recording's time: as turbo, the steps held by the picture)
        // turbo off (or switched off over the pipe): the real wait, in slices so "turbo 1" takes effect at once
        DWORD t0 = GetTickCount();
        for (;;) {
            DWORD spent = GetTickCount() - t0, left = ms == INFINITE ? 50 : spent >= ms ? 0 : ms - spent;
            DWORD r = WaitForMultipleObjects(n, h, all, left < 50 ? left : 50);
            if (r != WAIT_TIMEOUT) return r;
            if (ms != INFINITE && left <= 50) {
                if (!game_time()) return r;
                break;   // the tick is due: as with turbo
            }
            if ((g_turbo || pic_clock_on()) && game_time()) break;
        }
    }
    DWORD since = 0;   // when the simulation was drained but a message not in the list yet
    for (;;) {   // 1 ms waits, no spinning: the client thread must answer each tick before the next carries steps
        if (sim_drained()) {
            ee_server *srv = game_server();
            LONG handed = g_handed, waiting = handed - g_handed_at_tick;
            if (!g_srv_send_next || waiting <= 0 || server_get_waiting(srv) >= waiting) {
                g_handed_at_tick = handed;
                return WAIT_TIMEOUT;
            }
            if (!since) since = GetTickCount();
            else if (GetTickCount() - since > 200) {
                EnterCriticalSection(&g_lock);   // the server's thread: the simulation writes the log too
                if (g_log) fprintf(g_log, "# tick: at %u ms sent with %ld of %ld messages in the server's list\n", game_time(),
                                   server_get_waiting(srv), waiting);
                LeaveCriticalSection(&g_lock);
                g_handed_at_tick = handed;
                return WAIT_TIMEOUT;
            }
        }
        DWORD r = WaitForMultipleObjects(n, h, all, 1);
        if (r != WAIT_TIMEOUT) return r;
    }
}
#else
// Linux/macOS have no WaitForMultipleObjects of the server's thread to stand in for (patch_send_wait puts in nothing)
internal DWORD WINAPI hook_send_wait(DWORD n, const HANDLE *h, BOOL all, DWORD ms) {
    (void)n; (void)h; (void)all; (void)ms;
    return WAIT_TIMEOUT;
}
#endif


internal void run_on_game_thread(const char *cmd, char *reply, size_t cap) {
    // one still running from an earlier request (timed out after 15 s) reads g_req.cmd and writes g_req.out until it
    // ends: the next one waits for it - written over, the old command ran on with the new text and replied to it
    if (g_req.state == 2 && os_event_wait(g_req.done, 15000) != WAIT_OBJECT_0) {
        ctl_log("command '%s' refused: the one before still running", cmd);
        snprintf(reply, cap, "error: the previous command is still running\n");
        return;
    }
    os_strcpyn(g_req.cmd, cmd, sizeof g_req.cmd);
    g_req.out[0] = 0;
    os_event_reset(g_req.done);
    g_req.state = 1;
    if (os_event_wait(g_req.done, 5000) != WAIT_OBJECT_0) {
        if (os_atomic_cas(&g_req.state, 4, 1) == 1) {
            snprintf(reply, cap, "error: simulation loop not running (menu or loading screen?)\n");
            return;
        }
        if (os_event_wait(g_req.done, 10000) != WAIT_OBJECT_0) {   // already running: give it a bit more
            ctl_log("command '%s' still running after 15 s", cmd);
            snprintf(reply, cap, "error: command still running after 15 s\n");
            return;
        }
    }
    os_strcpyn(reply, g_req.out, (int)cap);
}

#ifndef _WIN32
// Linux/macOS have no Read/WriteProcessMemory: the bytes go through a pipe of the process's own - the kernel copies
// them and says EFAULT where a page isn't there (or isn't writable), where a plain copy would fault. 1: all copied
internal int mem_copy_safe(void *to, const void *from, unsigned len) {
    int fd[2];
    if (pipe(fd)) return 0;
    int ok = write(fd[1], from, len) == (ssize_t)len && read(fd[0], to, len) == (ssize_t)len;   // <= 4096: one write
    close(fd[0]);
    close(fd[1]);
    return ok;
}
#endif

// peek <hexaddr> <len>      -> hex dump (16 bytes per line)
// poke <hexaddr> <hexbytes> -> writes bytes
internal void mem_command(const char *verb, const char *args, char *out) {
    unsigned addr = 0;
    int n = 0;
    if (sscanf(args, "%x %n", &addr, &n) < 1) { REPLY("error: usage %s <hexaddr> ...\n", verb); return; }
#ifdef _WIN32
    HANDLE self = GetCurrentProcess();
#endif
    if (verb[1] == 'e') {
        unsigned len = (unsigned)atoi(args + n);
        if (len == 0) len = 64;
        if (len > 4096) len = 4096;
        uint8_t buf[4096];
#ifdef _WIN32
        SIZE_T got = 0;
        if (!ReadProcessMemory(self, (void *)(uintptr_t)addr, buf, len, &got) || got != len) { REPLY("error: unreadable\n"); return; }
#else
        if (!mem_copy_safe(buf, (void *)(uintptr_t)addr, len)) { REPLY("error: unreadable\n"); return; }
#endif
        for (unsigned i = 0; i < len; i += 16) {
            REPLY("%08x:", addr + i);
            for (unsigned j = i; j < i + 16 && j < len; j++) REPLY(" %02x", buf[j]);
            REPLY("\n");
        }
    } else {
        uint8_t buf[256];
        unsigned len = 0, b;
        const char *p = args + n;
        int k;
        while (len < sizeof buf && sscanf(p, "%2x%n", &b, &k) == 1) { buf[len++] = (uint8_t)b; p += k; while (*p == ' ') p++; }
#ifdef _WIN32
        SIZE_T put = 0;
        if (!len || !WriteProcessMemory(self, (void *)(uintptr_t)addr, buf, len, &put) || put != len) { REPLY("error: write failed\n"); return; }
#else
        if (!len || !mem_copy_safe((void *)(uintptr_t)addr, buf, len)) { REPLY("error: write failed\n"); return; }
#endif
        REPLY("ok: wrote %u bytes at %08x\n", len, addr);
    }
}

#ifdef _WIN32
internal BOOL CALLBACK close_own_window(HWND w, LPARAM lp) {   // wmclose: the game's own top-level windows
    struct { DWORD pid; int n; } *c = (void *)lp;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid == c->pid && PostMessageA(w, WM_CLOSE, 0, 0)) c->n++;
    return TRUE;
}

internal DWORD WINAPI pipe_thread(LPVOID unused) {
    (void)unused;
    static char cmd[512], reply[sizeof g_req.out];
    for (;;) {
        char name[32] = "\\\\.\\pipe\\eeaimod";
        if (g_slot) wsprintfA(name + lstrlenA(name), "%d", g_slot);   // a test slot's own (base/paths.c, TEST SLOTS)
        HANDLE p = CreateNamedPipeA(name, PIPE_ACCESS_DUPLEX,
                                    PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
                                    1, sizeof reply, sizeof cmd, 0, NULL);
        if (p == INVALID_HANDLE_VALUE) return 1;
        if (ConnectNamedPipe(p, NULL) || GetLastError() == ERROR_PIPE_CONNECTED) {
            DWORD got = 0, total = 0;
            while (total < sizeof cmd - 1 && ReadFile(p, cmd + total, sizeof cmd - 1 - total, &got, NULL) && got) {
                total += got;
                if (memchr(cmd, '\n', total)) break;
            }
            cmd[total] = 0;
            ctl_log("request '%.*s'", (int)strcspn(cmd, "\r\n"), cmd);
            char *nl = strpbrk(cmd, "\r\n");
            if (nl) *nl = 0;
            reply[0] = 0;
            char verb[8] = "";
            int n = 0;
            sscanf(cmd, "%7s %n", verb, &n);
            if (!strcmp(verb, "peek") || !strcmp(verb, "poke")) {
                char *out = reply;
                mem_command(verb, cmd + n, out);
            } else if (!strcmp(verb, "profile")) {
                char *out = reply;
                cmd_profile(cmd + n, out);
            } else if (!strcmp(verb, "vmouse") || !strcmp(verb, "vclick") || !strcmp(verb, "vdrag") || !strcmp(verb, "vwheel") || !strcmp(verb, "vmini") || !strcmp(verb, "wclick") || !strcmp(verb, "wtype") || !strcmp(verb, "shot") || !strcmp(verb, "mapshot")) {
                char *out = reply;
                cmd_headless(verb, cmd + n, out);
            } else if (!strcmp(verb, "uipost")) {
                // uipost <hex msg> [hex p1]: post to the UI thread's queue (TSThread [0x91977C]+0x40), works in the
                // menus where no simulation runs - e.g. 413 opens the scenario editor from the main menu
                unsigned msg = 0, p1 = 0;
                sscanf(cmd + n, "%x %x", &msg, &p1);
                ee_ui *ui = game_get_ui();
                void *thread = ui ? ui_get_thread(ui) : NULL;
                typedef long (__thiscall *PostFn)(void *, unsigned long, void *, void *, int);
                PostFn post = (PostFn)GetProcAddress(GetModuleHandleA("Low-Level Engine.dll"), "?Post@TSThread@@QAEJKPAX0_N@Z");
                if (thread && post && msg) wsprintfA(reply, "ok: posted %x (result %ld)\n", msg, post(thread, msg, (void *)(uintptr_t)p1, NULL, 1));
                else lstrcpyA(reply, "error: no UI thread\n");
            } else {
                run_on_game_thread(cmd, reply, sizeof reply);
            }
            DWORD put;
            WriteFile(p, reply, (DWORD)strlen(reply), &put, NULL);
            FlushFileBuffers(p);
            ctl_log("replied %u bytes", (unsigned)strlen(reply));
            DisconnectNamedPipe(p);
        }
        CloseHandle(p);
    }
}
#else
// Linux/macOS have no named pipe \\.\pipe\eeaimod (eectl.py's): the console in the chat ('>' lines) is the way in
internal OS_THREAD(pipe_thread, unused) {
    (void)unused;
    ctl_log("pipe: none on Linux/macOS (the console in the chat takes the commands)");
    return 0;
}
#endif

// Autotest: when the game is decided (local player +0xA30 != 0, set when a game ends - 1 won, 2 lost; the end
// screen then pauses the lockstep server, so the simulation never reaches quit_minutes), log it and exit.
internal OS_THREAD(gameover_watch, unused) {
    (void)unused;
    for (;;) {
        os_sleep(500);
        unsigned me = local_player_index();
        ee_player *pl = me < PLAYER_SLOTS ? game_players()[me] : NULL;
        if (!pl || !game_time() || !player_get_result(pl)) continue;
        if (g_log) {
            os_lock_enter(&g_lock);
            fprintf(g_log, "# autotest: game over at %.1f min:", game_time() / 60000.0);
            for (int i = 1; i < PLAYER_SLOTS; i++) {
                ee_player *p = game_players()[i];
                if (p) fprintf(g_log, " P%d=%d", i, player_get_result(p));
            }
            fputc(10, g_log);
            fclose(g_log);
            g_log = NULL;
            os_lock_leave(&g_lock);
        }
        os_exit_now(0);
    }
}

// The pipe (peek/poke/spawn/give... - a command on one PC of a multiplayer game desyncs it) only under autotest or
// with ageofai.ini [general] control_pipe=1 (scripts/test/eectl.py, the MCP server scripts/test/ee_mcp.py on a normal game).
internal void ctl_start(int pipe) {
    ctl_log("sim loop hook %s", patch_sim_loop() ? "ok" : "FAILED");
    g_ctl_save_hooked = patch_save_done_pop(hook_save_done_pop);
    ctl_log("save's dialog pop hook %s", g_ctl_save_hooked ? "ok" : "FAILED (the pipe's save refused)");
    if (g_autotest) os_thread_close(os_thread_new(gameover_watch, NULL));
    int step = patch_phys_step(hook_phys_step);   // every game's: the gates' check before each step
    ctl_log("step hook %s (the gates' check before each step)", step ? "ok" : "FAILED");
    if (g_autotest) {
        g_turbo = g_auto.turbo;
        g_step_tools = 1;
        int a = patch_sim_wait(hook_sim_wait), b = patch_send_wait(hook_send_wait);
        g_pclk.hooked = a && b;
        ctl_log("turbo hooks: sim wait %s, tick send %s; turbo %d", a ? "ok" : "FAILED", b ? "ok" : "FAILED", g_turbo);
    }
    g_req.done = os_event_new(TRUE, FALSE);
    g_console_on = pipe;
    ctl_log("pipe %s", pipe ? "on (and the console in the chat: '>' lines)" : "off (ageofai.ini [general] control_pipe=0)");
    if (pipe) os_thread_close(os_thread_new(pipe_thread, NULL));
}

// controls [from]: the current form's controls from that index on (as many as the reply holds) - each its class, its
// rectangle (left top right bottom, the form's coordinates), its display mode (0 hidden), its id and group and the exe's
// events a list's selection and a button's click run (the game setup screen's map type list: EEUIELEGameMapType);
// an empty slot of the form's array of them a line with its index alone
// an event's class: the exe's by its RTTI, one of the mod's own (ui_event_own: its vtable a copy, no RTTI before it) so named
internal const char *ui_event_name(void *ev) { return !ev ? "-" : spec_in_image(*(uint32_t *)ev, 4) ? rtti_name(ev) : "the mod's own"; }
internal void cmd_controls(char *out, const char *args) {
    void *uim = ui_manager();
    ee_ui_form *form = uim ? ui_current_form(uim) : NULL;
    if (!form) { REPLY("form 0 none\n"); return; }
    unsigned n = ui_form_control_count(form), from = (unsigned)atoi(args);
    REPLY("form %d %s: %u controls, %u groups\n", (int)ui_form_get_id(form), rtti_name(form), n, ui_form_get_groups_n(form));
    for (unsigned i = from; i < n && strlen(out) < REPLY_CAP - 200; i++) {
        ee_ui_control *c = ui_form_control_at(form, i);
        if (!c) { REPLY("%3u -\n", i); continue; }   // an empty slot
        void *sel = ui_control_select_event(c), *click = ui_control_click_event(c);
        REPLY("%3u %-22s %6.0f %6.0f %6.0f %6.0f mode %u id %u group %d  select %s  click %s\n", i, rtti_name(c), ui_control_get_left(c), ui_control_get_top(c),
              ui_control_get_right(c), ui_control_get_bottom(c), ui_control_get_mode_now(c), ui_control_get_id(c), ui_form_group_of(form, c), ui_event_name(sel),
              ui_event_name(click));
    }
}
// uifire <index> select <line> | click: the player's choice of a list's line or a button's click on the current form's
// control (controls: its index) - the line selected (UIComboBox::SetCurrentSelection) and the list's event fired, or
// the button's; queued, the UI runs it at its next update (a menu's clicks by the mouse often don't take headless)
internal void cmd_uifire(char *out, const char *args) {
    unsigned i = 0, line = 0;
    char what[16] = "";
    void *uim = ui_manager();
    ee_ui_form *form = uim ? ui_current_form(uim) : NULL;
    if (sscanf(args, "%u %15s %u", &i, what, &line) < 2 || (strcmp(what, "select") && strcmp(what, "click"))) { REPLY("usage: uifire <index> select <line> | click\n"); return; }
    if (!form || i >= ui_form_control_count(form) || !ui_form_control_at(form, i)) { REPLY("error: no control %u\n", i); return; }
    ee_ui_control *c = ui_form_control_at(form, i);
    // (another screen over the one meant has another control there: a line of it selected crashed the game; the
    // lists' classes: UIComboBox, the editor's EESETSEComboBox, EESECBMaxPlayer ...)
    if (!strcmp(what, "select") && !strstr(rtti_name(c), "ComboBox") && !strstr(rtti_name(c), "CB")) { REPLY("error: control %u is no list (%s)\n", i, rtti_name(c)); return; }
    if (!strcmp(what, "select")) { combo_box_select((ui_combo_box *)c, line); ui_control_fire_select(c); }
    else ui_control_fire_click(c);
    REPLY("ok: %s %u (%s) fired\n", what, i, rtti_name(c));
}
