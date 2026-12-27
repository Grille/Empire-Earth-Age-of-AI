// THE TRESPASSER TOLD (the player 2026-12-25, after "do the ai alredy have lines to complain?" - to a warning and an
// ultimatum as proposed: "yes, build both"). diplo.c TRESPASS counts, for each AI and each player it is at peace with,
// that player's soldiers and buildings going up on the AI's own ground; its opinion pays for it (memory.trespass) and
// its soldiers come to guard where they stay (territories.c THE WATCH). Here it also says so, once a minute (diplo.c's
// minute, alike on every PC):
// - THE WARNING: their soldiers there (TSP_SOLDIERS or more) TSP_STAY minutes running, or a building of theirs going up
//   there - the line warn_trespass to them, at most every TSP_WARN_MS for each player (a line's own cooldown is the
//   AI's, for everyone it speaks to). A human hears it only once met (voice/persona.c line_heard).
// - THE ULTIMATUM: the trespass has cost them two thirds of what it can (its personality's memory.trespass.cap: 20 of
//   eeaimod's 30), or its warning went unheeded - their soldiers still there TSP_IGNORED minutes running after it (a
//   personality of little pride never gets to 20 against a dozen soldiers parked by its Capitol for half an hour: the
//   first probe's merchant levelled off at 15) - and they are still there: it demands they leave its ground within
//   TSP_ULT_MS, or war (line
//   threaten_over_trespass; the deed waits for its words, voice/say.h A DEED WAITS FOR ITS WORDS). No treaty to accept:
//   leaving is the answer. At the end of the time still TSP_STILL there (a soldier 1, a building going up 3, a wall's
//   piece 1): refused - a refused threat like any (ai/treaty.c AN AI THREATENS: the war at its next minute, unless it
//   was a bluff, attitude.bluff; and at war with someone no weaker than itself - PEACE BROKEN's second front - only a
//   bluff threatens), else they left: that buys them THREAT_AGAIN_MS of its peace, as a threat given in to does (diplo.c
//   peace_kept: threat_paid - in the first probe the dice of PEACE BROKEN ended the peace two minutes after they
//   complied), and the next threat comes no sooner.
//   Its move of the minute (after a claim's demand). Not between lord and vassal, not with diplomacy off, in a
//   scenario or with the teams locked. Tests: diplo trespass A [B warn|ultimatum [bluff]]; "# trespass:" lines.
#define TSP_SOLDIERS 2
#define TSP_STAY 2              // minutes
#define TSP_IGNORED 12          // minutes running after the warning (before the next warning, 15 minutes after it)
#define TSP_WARN_MS 900000u
#define TSP_ULT_MS 180000u
#define TSP_STILL 3
// [ai][j], saved with the game: its last warning to j (game time, 0 never), its ultimatum's end (0 none), the minutes
// running j's soldiers stood on its ground; [ai]: warnings, ultimatums, ultimatums met and refused (the pipe)
internal struct {
    uint32_t warned[PLAYER_SLOTS][PLAYER_SLOTS], until[PLAYER_SLOTS][PLAYER_SLOTS];
    uint8_t stay[PLAYER_SLOTS][PLAYER_SLOTS];
    uint16_t n_warn[PLAYER_SLOTS], n_ult[PLAYER_SLOTS], n_left[PLAYER_SLOTS], n_stayed[PLAYER_SLOTS];
} g_tsp;
internal void tsp_new_game(void) { memset(&g_tsp, 0, sizeof g_tsp); }
// AI ai's ultimatum to j: its end (game time; 0 none) - the diplomacy screen's time left
internal uint32_t tsp_until(int ai, int j) {
    return ai > 0 && ai < PLAYER_SLOTS && j > 0 && j < PLAYER_SLOTS ? g_tsp.until[ai][j] : 0;
}
// ai and j are two the trespass is counted for: at peace (neutral both ways), not lord and vassal (A VASSAL'S VASSAL neither), met
internal int tsp_pair(int ai, int j) {
    return ai > 0 && ai < PLAYER_SLOTS && j > 0 && j < PLAYER_SLOTS && ai != j && g_tresp_rel[ai][j] && player_at(j) && !is_out(player_at(j))
           && relation_of(ai, j) == REL_NEUTRAL && relation_of(j, ai) == REL_NEUTRAL && !lord_and_vassal(ai, j) && have_met(ai, j);
}
// the points of its opinion of j the trespass has cost, and the most it can (its memory's cap)
internal float tsp_weight(int ai, int j, float *cap) {
    mem_params(ai);
    *cap = g_mem_par[ai].cap[OP_TRESPASS];
    return -g_mem.part[ai][j][OP_TRESPASS];
}
// why AI ai gives j no ultimatum now (NULL: it may); force: whatever the trespass weighs (a test's)
internal const char *tsp_why(int ai, int j, uint32_t now, int force) {
    static char why[128];
    float cap = 0, w = ai > 0 && ai < PLAYER_SLOTS && j >= 0 && j < PLAYER_SLOTS ? tsp_weight(ai, j, &cap) : 0;
    if (!mod_ai(ai)) return "no AI of the mod";
    if (!g_ai_diplomacy || TEAMS_LOCKED || scenario_game()) return "no diplomacy of its own (ai_diplomacy off, the teams locked or a scenario)";
    if (is_vassal(ai)) return "a vassal: its lord decides";
    if (!tsp_pair(ai, j)) return "not at peace with them, its lord or its vassal, or never met";
    if (g_tsp.until[ai][j]) return "its ultimatum to them stands";
    if (threat_open(ai, j) || threat_due(ai) || leave_due(ai)) return "a threat of its stands";
    if (!threat_may(ai, j, now)) return "threatened them within 10 minutes";
    if (g_tresp[ai][j] <= 0) return "none of theirs on its ground now";
    if (!force && (cap <= 0 || w < cap * 2 / 3) && g_tsp.stay[ai][j] < TSP_STAY + TSP_IGNORED) {
        snprintf(why, sizeof why, "the trespass weighs %.1f of its %.0f points, under two thirds; its soldiers there %d minutes running", w, cap, g_tsp.stay[ai][j]);
        return why;
    }
    return NULL;
}
// AI ai gives j its ultimatum now: 1 given, 2 its words are being written, 0 not - *why (may be NULL)
internal int tsp_make(int ai, int j, uint32_t now, int bluff, int force, const char **why);
internal void tsp_again(ee_player *pl, const int *arg, uint32_t now) {   // arg: whom, a bluff, forced
    tsp_make(pslot(player_get_index(pl)), arg[0], now, arg[1], arg[2], NULL);
}
internal int tsp_make(int ai, int j, uint32_t now, int bluff, int force, const char **why) {
    const char *no = tsp_why(ai, j, now, force);
    if (why) *why = no;
    if (no) return 0;
    ee_player *pl = player_at(ai), *pj = player_at(j);
    if (say_first(pl, L_THREATEN_OVER_TRESPASS, pj, NULL, tsp_again, j, bluff, force)) return 2;
    g_tsp.until[ai][j] = now + TSP_ULT_MS;
    g_tr_made.last[ai][j] = now ? now : 1;
    g_tr_made.bluff[ai][j] = (uint8_t)(bluff != 0);
    if (g_tsp.n_ult[ai] < 60000) g_tsp.n_ult[ai]++;
    float cap, w = tsp_weight(ai, j, &cap);
    if (g_log) fprintf(g_log, "# trespass: P%d at %.1f min gives P%d (%s) an ultimatum: off its ground within %u s, or war%s - %d soldiers, %d of buildings going up there; it weighs %.1f of %.0f\n",
                       ai, now / 60000.0, j, mod_ai(j) ? "AI" : "human", TSP_ULT_MS / 1000, bluff ? " (a bluff)" : "", g_tresp_s[ai][j], g_tresp[ai][j] - g_tresp_s[ai][j], w, cap);
    char line[200];
    snprintf(line, sizeof line, "%s %s", player_name(pl), word("ds_tsp_ultimatum"));
    talk_note_for(ai, j, line);
    return 1;
}
// its minute with j (every j - the counts of the minutes running begin anew where nothing stays): its warning, its
// ultimatum's end
internal void tsp_minute(ee_player *pl, int ai, int j, uint32_t now) {
    if (!mod_ai(ai) || j < 1 || j >= PLAYER_SLOTS) return;
    if (!tsp_pair(ai, j)) {
        g_tsp.stay[ai][j] = 0;
        if (g_tsp.until[ai][j] && g_log) fprintf(g_log, "# trespass: P%d's ultimatum to P%d void at %.1f min: no longer at peace\n", ai, j, now / 60000.0);
        g_tsp.until[ai][j] = 0;
        return;
    }
    int s = g_tresp_s[ai][j], b = g_tresp[ai][j] - s;
    g_tsp.stay[ai][j] = (uint8_t)(s < TSP_SOLDIERS ? 0 : g_tsp.stay[ai][j] < 255 ? g_tsp.stay[ai][j] + 1 : 255);
    if (g_tsp.until[ai][j]) {
        if (now < g_tsp.until[ai][j]) return;
        g_tsp.until[ai][j] = 0;
        int stayed = g_tresp[ai][j] >= TSP_STILL;
        if (stayed) {   // refused: the war at its next minute (a bluff lets the time run out: ai/treaty.c treaty_threats)
            g_tr_threat.until[ai][j] = now + THREAT_MS;
            g_tr_threat.leave[ai][j] = 0;
            if (g_tsp.n_stayed[ai] < 60000) g_tsp.n_stayed[ai]++;
        } else {   // met: its peace paid for (threat_paid)
            g_tr_made.gave[ai][j] = now ? now : 1;
            if (g_tsp.n_left[ai] < 60000) g_tsp.n_left[ai]++;
        }
        if (g_log) fprintf(g_log, "# trespass: P%d's ultimatum to P%d %s at %.1f min - %d soldiers, %d of buildings going up on its ground\n", ai, j,
                           stayed ? (g_tr_made.bluff[ai][j] ? "refused (its bluff: no war)" : "refused: war") : "met: they left", now / 60000.0, s, b);
        talk_note_for(ai, j, word(stayed ? "ds_tsp_stayed" : "ds_tsp_left"));
        return;
    }
    if ((g_tsp.stay[ai][j] >= TSP_STAY || b > 0) && (!g_tsp.warned[ai][j] || now - g_tsp.warned[ai][j] >= TSP_WARN_MS)) {
        g_tsp.warned[ai][j] = now ? now : 1;
        if (g_tsp.n_warn[ai] < 60000) g_tsp.n_warn[ai]++;
        if (g_log) fprintf(g_log, "# trespass: P%d warns P%d at %.1f min - %d soldiers (%d min running), %d of buildings going up on its ground\n", ai, j,
                           now / 60000.0, s, g_tsp.stay[ai][j], b);
        persona_say(pl, L_WARN_TRESPASS, player_at(j), NULL);
    }
}
// its move of the minute (1: an ultimatum given, or its words being written): to the one the trespass weighs most with
internal int tsp_demand(ee_player *pl, int ai, uint32_t now) {
    int best = 0;
    float bw = 0, cap;
    for (int j = 1; j < PLAYER_SLOTS; j++) {
        if (tsp_why(ai, j, now, 0)) continue;
        float w = tsp_weight(ai, j, &cap);
        if (w > bw) bw = w, best = j;
    }
    if (!best) return 0;
    double bl = 0;
    if (persona_value(pl, player_at(best), "attitude.bluff", &bl, NULL, 0) != 1) bl = 0;
    int bluff = (double)(rnd_game32() % 1000u) < bl * 1000;
    if (peace_front(pl, ai)) {   // (a war it can't afford: only a bluff threatens)
        if (bl <= 0) return 0;
        bluff = 1;
    }
    return tsp_make(ai, best, now, bluff, 0, NULL) != 0;
}
// diplo trespass A; diplo trespass A B warn; diplo trespass A B ultimatum [bluff]
internal int tsp_cmd(char *out, const char *args) {
    int a = 0, b = 0;
    char what[16] = "";
    int n = sscanf(args, "trespass %d %d %15s", &a, &b, what);
    uint32_t now = game_time();
    if (n < 1) return 0;
    ee_player *pl = a > 0 && a < PLAYER_SLOTS ? player_at(a) : NULL;
    if (!pl || !mod_ai(a)) { REPLY("error: diplo trespass A [B warn|ultimatum [bluff]] - A an AI of the mod\n"); return 1; }
    if (n == 3 && !strcmp(what, "warn")) {
        if (!tsp_pair(a, b)) { REPLY("P%d doesn't warn P%d: not at peace with them, its lord or its vassal, or never met\n", a, b); return 1; }
        g_tsp.warned[a][b] = now ? now : 1;
        persona_say(pl, L_WARN_TRESPASS, player_at(b), NULL);
        REPLY("P%d warns P%d\n", a, b);
        return 1;
    }
    if (n == 3 && !strcmp(what, "ultimatum")) {
        const char *why = NULL;
        int made = tsp_make(a, b, now, strstr(args, "bluff") != NULL, 1, &why);
        if (!made) REPLY("P%d gives P%d no ultimatum: %s\n", a, b, why ? why : "?");
        else REPLY("P%d %s P%d its ultimatum\n", a, made == 2 ? "is writing the words of" : "gives", b);
        return 1;
    }
    if (n == 3) { REPLY("error: diplo trespass A B warn|ultimatum [bluff]\n"); return 1; }
    REPLY("P%d (ai/trespass.c): %d warnings, %d ultimatums - %d met, %d refused\n", a, g_tsp.n_warn[a], g_tsp.n_ult[a], g_tsp.n_left[a], g_tsp.n_stayed[a]);
    for (int j = 1; j < PLAYER_SLOTS; j++) {
        if (j == a || !player_at(j) || (n == 2 && j != b)) continue;
        float cap, w = tsp_weight(a, j, &cap);
        const char *why = tsp_why(a, j, now, 0);
        REPLY("  P%d: %d soldiers (%d min running), %d of buildings going up on its ground; weighs %.1f of %.0f; ", j, g_tresp_s[a][j], g_tsp.stay[a][j],
              g_tresp[a][j] - g_tresp_s[a][j], w, cap);
        if (g_tsp.warned[a][j]) REPLY("warned %.1f min ago; ", (now - g_tsp.warned[a][j]) / 60000.0);
        if (g_tsp.until[a][j]) REPLY("its ultimatum ends in %d s\n", (int)((g_tsp.until[a][j] - now) / 1000));
        else REPLY("%s%s\n", why ? "no ultimatum: " : "an ultimatum may come", why ? why : "");
    }
    return 1;
}
