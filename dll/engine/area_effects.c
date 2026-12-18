// THE AREA EFFECTS' LIST, LOOKED THROUGH WHILE IT IS MADE AGAIN: the game keeps every live area effect (a Temple's
// immunity to calamities, a Hospital's healing ...) in one list and makes it anew every 2 game seconds in its step -
// emptied, then filled from every unit (EEAEManager.rebuild). The frame looks through it too: the preview of a Prophet's
// volcano under the mouse asks for each of its tiles whether a Temple protects it. In the game the two never meet, the
// world's lock keeps frame and step apart; a frame during a step (render_3d.c) passes that lock over, and the preview
// read an entry the rebuild had not written yet - the player's crash 2026-12-18, at 187 minutes with the mouse in the
// volcano's placement (0x663C14, a NULL effect). So the list has a lock of its own: a lookup and a rebuild take turns.
// The preview goes on during a step, it waits at most for the rebuild, a walk over the units.
#ifdef _WIN32
internal CRITICAL_SECTION g_ae_cs;
internal void __thiscall hook_ae_rebuild(ee_area_effects *m) {
    EnterCriticalSection(&g_ae_cs);
    area_effects_rebuild(m);
    LeaveCriticalSection(&g_ae_cs);
}
internal uint32_t __thiscall hook_ae_find(ee_area_effects *m, int32_t kind, float x, float y, int32_t player, uint32_t any_side, void *without) {
    EnterCriticalSection(&g_ae_cs);
    uint32_t found = area_effects_find(m, kind, x, y, player, any_side, without);
    LeaveCriticalSection(&g_ae_cs);
    return found;
}
internal void area_effects_install(void) {
    InitializeCriticalSection(&g_ae_cs);
    int of = 1, n = patch_area_effects_rebuild(hook_ae_rebuild) + patch_area_effects_find(hook_ae_find, &of);
    if (g_log) fprintf(g_log, "# area effects: the list's lookups and its rebuild in turns %d/%d\n", n, of);
}
#else
internal void area_effects_install(void) {}
#endif
