// THE QUIT AND THE EDITOR'S SIMULATION (the player 2026-12-26: "game crashed on alt f4", from the scenario editor
// after a test of the map: Empire Earth.exe+1471F8 on the simulation's thread, game.server NULL). The game's quit
// (EEClearGame, WinMain's after its loop) stops the simulation by its message 0x402 and waits until it no longer
// runs (EEPhysics.running), then deletes the communications (game.server) - without the world's lock. In a game that
// is enough: the simulation's steps only run while it runs. In the scenario editor it never runs, the wait ends at
// once, and the simulation's idle (EEPhysics.idle: the free camera on) still drains the queued tick messages under
// the world's lock, reading the communications unchecked - deleted under it by the quit, it read NULL+0x10.
// The quit's last call before the delete (the preloader's wait) now takes the world's lock once and marks the quit
// under it; the idle, the game's own code again, does its work under that lock only while no quit is marked and the
// communications exist. An idle that holds the lock when the quit comes finishes first (the quit waits for the lock),
// one that comes after does nothing. A game was never at risk (no idle work without the free camera).
internal volatile LONG g_cg_quit;   // the quit has begun: the idle leaves the communications alone

internal void __thiscall hook_physics_idle(ee_physics *ph) {
    if (*game_free_camera_at() != 1) return;
    physics_lock(ph);
    if (!g_cg_quit && game_server()) {   // under the lock: the quit marks itself under it too
        physics_drain_input(ph);
        physics_step_end(ph);
    }
    physics_unlock(ph);
}
internal int __thiscall hook_preload_wait(void *preload) {
    int r = preload_wait(preload);
    ee_physics *ph = game_physics();
    if (ph) {
        physics_lock(ph);   // an idle at work finishes before it
        os_atomic_xchg(&g_cg_quit, 1);
        physics_unlock(ph);
    }
    if (g_log) log_line("# quit: the simulation's idle held off before the communications are deleted (free camera %d)\n",
                        *game_free_camera_at());
    return r;
}
internal void clear_game_install(void) {
    int idle = patch_physics_idle(hook_physics_idle), quit = patch_preload_wait(hook_preload_wait);
    if ((!idle || !quit) && g_log)
        fprintf(g_log, "# quit: NOT hooked (the simulation's idle %d, the quit's wait %d) - a quit from the scenario editor may crash\n",
                idle, quit);
}
