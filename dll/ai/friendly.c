// FRIENDLY FIRE (the player 2026-12-25, after shooting at their own vassal to see what it does - it told them "Your war
// with <the player> is fought on our land": "it should count losses to an ally [...] but it should react to it
// apropriatly"; "losing military units to frindly fire (or skimishes with an enemy) is one thing, while citezens and
// infrastructure are more deliberate agression"). What an AI loses to anyone counts in its memory, soldiers, citizens
// and buildings each a kind of its own (memory.c OP_LOST_SOLDIERS ...: diplo.c's minute). Here it says so to one it is
// not at war with - its ally, lord or vassal, or one at peace with it - within seconds:
// - FRF_SOLDIERS of its soldiers killed by them within FRF_WINDOW_MS: it may have been a mistake - the line
//   protest_friendly_fire, at most every FRF_FIRE_MS for each player;
// - FRF_CITIZENS of its citizens, a building of its, or FRF_LIGHT of its farm fields and wall pieces: no mistake - the line protest_killed_citizens or
//   protest_destroyed_building, one of the two at most every FRF_GRAVE_MS (and no protest_friendly_fire after it for its
//   time).
// What follows is the opinion's, as for all it remembers: an ally it dislikes it leaves (diplo.c THE EXIT), a lord it
// wants to be free of (ai/deeds.c), a peace breaks. What was lost while at war is not counted, nor for FRF_SETTLE_MS
// after: shots still in the air as the peace is made. "that was my favourite building" (building_lost, to its allies)
// stays unsaid when it was one of these who destroyed it (frf_razed).
// Test: tests/probes/friendly_fire.eeai, diplo friendly A; "# friendly fire:" lines.
#define FRF_SOLDIERS 3
#define FRF_CITIZENS 2
#define FRF_LIGHT 3
#define FRF_WINDOW_MS 60000u
#define FRF_FIRE_MS 600000u
#define FRF_GRAVE_MS 300000u
#define FRF_SETTLE_MS 15000u
#define FRF_RAZED_MS 20000u
// [ai][j], saved with the game: j's kills of ai's counted already (kills_by_class), when the ones since
// began (game time, 0 none), when the two were last at war, the last times of a protest and of one over an attack; [ai]: when a friend last destroyed
// a building of its
internal struct {
    uint32_t base[PLAYER_SLOTS][PLAYER_SLOTS][KC_N], since[PLAYER_SLOTS][PLAYER_SLOTS], war[PLAYER_SLOTS][PLAYER_SLOTS];
    uint32_t fire[PLAYER_SLOTS][PLAYER_SLOTS], grave[PLAYER_SLOTS][PLAYER_SLOTS], razed[PLAYER_SLOTS];
} g_frf;
internal void frf_new_game(void) { memset(&g_frf, 0, sizeof g_frf); }
// a save's state is in: what was killed before it is counted already
internal void frf_loaded(void) {
    for (int ai = 1; ai < PLAYER_SLOTS; ai++)
        for (int j = 1; j < PLAYER_SLOTS; j++) {
            kills_by_class(j, ai, g_frf.base[ai][j]);
            g_frf.since[ai][j] = 0;
        }
}
internal int frf_due(uint32_t last, uint32_t now, uint32_t every) { return !last || now - last >= every; }
// a friend destroyed a building of AI ai's just now
internal int frf_razed(int ai, uint32_t now) { return g_frf.razed[ai] && now - g_frf.razed[ai] < FRF_RAZED_MS; }
// AI ai's look at what those it is not at war with have killed of its (each of its updates)
internal void frf_look(ee_player *pl, int ai, uint32_t now) {
    uint32_t t = now ? now : 1;
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        ee_player *pj = player_at(j);
        if (!pj || j == ai) continue;
        uint32_t c[KC_N], *base = g_frf.base[ai][j];
        kills_by_class(j, ai, c);
        int war = at_war(ai, j);
        if (war) g_frf.war[ai][j] = t;
        if (war || is_out(pj) || !have_met(ai, j) || !frf_due(g_frf.war[ai][j], now, FRF_SETTLE_MS)) {
            memcpy(base, c, sizeof c);
            g_frf.since[ai][j] = 0;
            continue;
        }
        unsigned s = c[KC_SOLDIERS] - base[KC_SOLDIERS], z = c[KC_CITIZENS] - base[KC_CITIZENS], b = c[KC_BUILDINGS] - base[KC_BUILDINGS];
        unsigned y = c[KC_LIGHT] - base[KC_LIGHT];
        if (!s && !z && !b && !y) continue;
        if (!g_frf.since[ai][j]) g_frf.since[ai][j] = t;
        if (b || y) g_frf.razed[ai] = t;
        int grave = b || z >= FRF_CITIZENS || y >= FRF_LIGHT;
        int say = grave ? frf_due(g_frf.grave[ai][j], now, FRF_GRAVE_MS) : s >= FRF_SOLDIERS && frf_due(g_frf.fire[ai][j], now, FRF_FIRE_MS);
        if (say) {
            if (grave) g_frf.grave[ai][j] = t;
            g_frf.fire[ai][j] = t;
            if (g_log) fprintf(g_log, "# friendly fire: P%d at %.1f min: P%d, its %s, killed %u soldiers, %u citizens, %u buildings and %u fields or wall pieces of its (the last of type %d) - %s, opinion %.0f\n",
                               ai, now / 60000.0, j, g_lord[ai] == j ? "lord" : g_lord[j] == ai ? "vassal" : allied_with(ai, j) ? "ally" : "neighbour at peace",
                               s, z, b, y, b || y ? g_razed_type[j][ai] : -1, grave ? "an attack" : "maybe a mistake", g_opinion[ai][j]);
            persona_say(pl, !grave ? L_PROTEST_FRIENDLY_FIRE : z >= FRF_CITIZENS ? L_PROTEST_KILLED_CITIZENS : L_PROTEST_DESTROYED_BUILDING, pj, NULL);
        }
        if (say || now - g_frf.since[ai][j] >= FRF_WINDOW_MS) {
            memcpy(base, c, sizeof c);
            g_frf.since[ai][j] = 0;
        }
    }
}
// diplo friendly A
internal int frf_cmd(char *out, const char *args) {
    int a = 0;
    if (sscanf(args, "friendly %d", &a) < 1) return 0;
    if (a < 1 || a >= PLAYER_SLOTS || !player_at(a) || !mod_ai(a)) { REPLY("error: diplo friendly A - A an AI of the mod\n"); return 1; }
    uint32_t now = game_time();
    REPLY("P%d's losses to each (ai/friendly.c): soldiers, citizens, buildings, fields and wall pieces in the whole game; what each has cost them of its opinion\n", a);
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        if (j == a || !player_at(j)) continue;
        uint32_t c[KC_N];
        kills_by_class(j, a, c);
        const float *p = g_mem.part[a][j];
        REPLY("  P%d (%s): %u, %u, %u, %u; %.1f, %.1f, %.1f", j, at_war(a, j) ? "at war" : "no enemy", c[KC_SOLDIERS], c[KC_CITIZENS], c[KC_BUILDINGS], c[KC_LIGHT],
              p[OP_LOST_SOLDIERS], p[OP_LOST_CITIZENS], p[OP_LOST_BUILDINGS]);
        if (g_frf.fire[a][j]) REPLY("; protested %.1f min ago", (now - g_frf.fire[a][j]) / 60000.0);
        if (g_frf.grave[a][j]) REPLY(", over an attack %.1f min ago", (now - g_frf.grave[a][j]) / 60000.0);
        REPLY("\n");
    }
    return 1;
}
