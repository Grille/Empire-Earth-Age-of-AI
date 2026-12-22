// VASSALS FOLLOW THEIR LORD (the player 2026-12-20: "right now the vassals dont copy the stance of their lord towards
// other player right?" - they did not: a peace made with a lord left its vassals fighting on, and they sent whoever asked
// them for peace to the lord; a war of the lord's they sat out. And to whether a human vassal should decide for themselves:
// "id include human player in this too, the price of being a vassal"). Included by eeaimod.c after treaty.c.
// A lord, its vassals and theirs are one side, and its relations to a player outside it - or to another such side - are
// the top lord's (vassal_top):
//  - at war with someone: every vassal is, an alliance of its with them over;
//  - at peace or allied with them: no vassal is at war with them. Allied ones stay allied, the others are at peace, no
//    more: alliances copied would tie ever more players together, and one set free would keep them all;
//  - among themselves they are at peace at least.
// So too from the moment a player becomes a vassal, human or not: it takes its lord's wars and loses its own.
// AN ATTACK ON A VASSAL is one on its lord: a lord or a player that is nobody's vassal which begins a war with a vassal
// is at war with the vassal's lord, as if it had declared it on that (treaty.c tr_declare) - without it the next look
// would undo its war. A war a vassal begins on anyone but its lord is undone: that is the lord's to decide
// (treaty.c treaty_check refuses it on the screen; the game's own screen and a script can still set it). Its war on its
// lord is its rebellion: no vassal from then on (is_vassal), its wars and peaces stay as they are.
// WHAT FOLLOWS FROM IT FOR THE OTHERS: a war a vassal is drawn into has no one who began it (war_by) - it is no
// betrayal and no declaration of the vassal's, to nobody's memory and nobody's reputation; what the lord did counts for
// the lord. Nor does its peace earn it anything.
// Between players that have not met nothing is set (contact.c); they follow from their meeting on. Not in scenarios, not
// with fixed teams, not with ai_diplomacy off - there is no vassal there. A human vassal is told in one line whom it is
// at war or at peace with now (vassal_war, vassal_peace), a human on the other side of it by the stance's line.
// AN AI VASSAL SAYS SO to the one it is at war or at peace with now (the player 2026-12-22: "ai players need line for when
// they are forced to change stance because of becoming a vassal"): war_as_vassal, war_on_ally_as_vassal to one that was
// its ally until then, peace_as_vassal - {enemy} its lord. Without a word it looked like a war of its own.
// Tests: "# vassals:" in the log.
internal struct {
    int seen;   // the last look counts
    uint8_t top[PLAYER_SLOTS], calm[PLAYER_SLOTS][PLAYER_SLOTS];   // at the last look: each one's top lord, [x][y] x < y: had met and not at war
} g_vassals;
internal void vassals_new_game(void) { memset(&g_vassals, 0, sizeof g_vassals); }   // (a load too: nothing that happened before it is news)

internal int vassal_top(int p) {   // the lord of p's side: its lord's lord ... (itself: nobody's vassal)
    int t = p;
    for (int k = 0; k < PLAYER_SLOTS; k++) {
        if (!is_vassal(t)) return t;
        t = g_lord[t];
    }
    return p;   // (lords in a ring: never made - treaty_check)
}
// x and y, one of them a vassal at least, set as their lords are: war or peace
internal void vassal_set(int x, int y, int war, uint32_t now) {
    int s[2] = { x, y }, ally = allied_with(x, y);
    if (war) {
        if (ally) {
            g_justified[x][y] = g_justified[y][x] = 1;   // (REPUTATION: nobody's betrayal)
            g_hist.neutral[x][y] = g_hist.neutral[y][x] = 1;   // (nor the history's: hist_scan)
        }
        relation_pair(x, y, REL_ENEMY);   // (nobody began it)
        g_ally_since[x][y] = g_ally_since[y][x] = 0;
        g_offer_t[x][y] = g_offer_t[y][x] = 0;
        g_diplo_prev[x][y] = g_diplo_prev[y][x] = 1;   // (the tick's look: no declaration to answer)
    } else tr_relation(x, y, REL_NEUTRAL, now);
    g_mutual_prev[x][y] = g_mutual_prev[y][x] = 0;   // (no split of a block: blocks_pass)
    for (int i = 0; i < 2; i++) {
        int v = s[i], o = s[1 - i];
        if (!is_vassal(v)) continue;
        if (g_log) fprintf(g_log, "# vassals: P%d at %.1f min %s P%d, as its lord P%d\n", v, now / 60000.0, war ? "is at war with" : "makes peace with", o,
                           vassal_top(v));
        if (!war && mod_ai(v)) vassal_grumble(v, o, now);
        if (mod_ai(v) && o != g_lord[v])
            persona_say(player_at(v), !war ? L_PEACE_AS_VASSAL : ally ? L_WAR_ON_ALLY_AS_VASSAL : L_WAR_AS_VASSAL, player_at(o), player_at(g_lord[v]));
        if (!g_players[o] && !is_vassal(o)) stance_note(v, o, war ? REL_ENEMY : REL_NEUTRAL);
    }
}
internal void vassals_pass(uint32_t now) {
    int n = nplayers(), top[PLAYER_SLOTS] = { 0 }, any = 0;
    player_set drawn[2][PLAYER_SLOTS] = { { 0 } };   // [war][h]: whom human vassal h is at peace / at war with now by its lord
    if (n > PLAYER_SLOTS) n = PLAYER_SLOTS;
    for (int i = 1; i < n; i++)
        if (block_member(i)) {
            top[i] = vassal_top(i);
            any |= top[i] != i;
        }
    if (!any || !g_rel_two_sided || !g_ai_diplomacy || TEAMS_LOCKED || scenario_game()) { g_vassals.seen = 0; return; }
    for (int x = 1; x < n && g_vassals.seen; x++)   // AN ATTACK ON A VASSAL since the last look
        for (int y = x + 1; y < n; y++) {
            if (!top[x] || !top[y] || top[x] == top[y] || !g_vassals.calm[x][y] || !at_war(x, y) || at_war(top[x], top[y])) continue;
            if (g_vassals.top[x] != top[x] || g_vassals.top[y] != top[y]) continue;   // (another side's by now)
            int by = war_begun_by(x, y) ? x : war_begun_by(y, x) ? y : 0, on = by == x ? y : x;
            if (!by || by != top[by]) continue;   // (a vassal's own: undone below)
            if (g_log) fprintf(g_log, "# vassals: P%d at %.1f min attacks P%d, vassal of P%d - war with its lord\n", by, now / 60000.0, on, top[on]);
            g_mutual_prev[x][y] = g_mutual_prev[y][x] = 0;
            tr_declare(by, top[on]);
        }
    for (int x = 1; x < n; x++)
        for (int y = x + 1; y < n; y++) {
            if (!top[x] || !top[y] || (x == top[x] && y == top[y]) || !have_met(x, y) || !have_met(top[x], top[y])) continue;
            int war = top[x] != top[y] && at_war(top[x], top[y]);
            if (war == at_war(x, y)) continue;
            vassal_set(x, y, war, now);
            if (x != top[x]) drawn[war][x] |= (player_set)1 << y;
            if (y != top[y]) drawn[war][y] |= (player_set)1 << x;
        }
    for (int h = 1; h < n; h++)
        for (int war = 1; war >= 0; war--) {
            char names[400] = "";
            if (g_players[h] || !drawn[war][h]) continue;
            for (int o = 1, k = 0; o < n; o++)
                if (drawn[war][h] >> o & 1 && k < (int)sizeof names) k += snprintf(names + k, sizeof names - (size_t)k, "%s%s", k ? ", " : "", player_name(player_at(o)));
            block_line(h, sysf(war ? "vassal_war" : "vassal_peace", player_at(h), NULL, NULL, "names", names, NULL));
        }
    for (int x = 1; x < n; x++) {
        g_vassals.top[x] = (uint8_t)top[x];
        for (int y = x + 1; y < n; y++) g_vassals.calm[x][y] = (uint8_t)(have_met(x, y) && !at_war(x, y));
    }
    g_vassals.seen = 1;
}
