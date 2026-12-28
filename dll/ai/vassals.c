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
// A VASSAL'S VASSAL (diplo.c lord_above) is at peace with the lords above its own, not allied: should its lord break away,
// so does it - its top lord is the rebel then, and the rebel's wars are its own.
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
// A VASSAL SOMEONE ELSE FIGHTS (the player 2026-12-23: "taking on someone as vassal thats at war with someone else should
// work diferently since its a way to force peace on an atacker, the ai taking on a vassal should be aware that it has to
// devend its vassal and maybe sours relatioships with other players"). In their game Sigrun refused them at 175.1 min and
// was Temur's vassal at 176.5: their war with Sigrun was over without a word, though Temur saw them as a friend for
// fighting it. 20 vassals taken in 14 games ended 28 wars so. A contender is one that is at war with the vassal and fought
// it lately (CONTEST_KILLS in CONTEST_MIN minutes), at peace with its new lord and not on its side:
//  - it chooses: peace with the vassal, or war with both. The lord says so (its line warn_off_vassal). An AI answers at
//    once (contest_fights: its side's strength against the lord's and the vassal's, the enemies it is fighting already
//    with theirs; what it takes is less for an aggressive one, for one that did much of the fighting and dislikes the
//    lord): fight_over_vassal - war with the lord -, or give_up_vassal. A human gets the system line vassal_truce and an
//    AI lord's standing offer (g_offer_kind 6: accepted, peace with the vassal; refused, war with its lord) and fights on
//    for TRUCE_MS until they answer. No answer is peace: their soldiers fire by themselves meanwhile, and that must not
//    make a war with a friend. (g_truce; the pair is left at war by vassals_pass as long.) A war nobody fights is over
//    without a word, as before.
//  - it has its part of the spoils, and holds it against the lord where it gets none (diplo.c THE SPOILS).
//  - the lord looks first (taking_refused: a demand, a capitulation, its protection): not one whose contenders would
//    fight for it and are too strong for its side and the vassal together - the more cautious the sooner -, and
//    not one a friend of its (role friend or protector) fought more than it did: that is the friend's.
// Tests: diplo contest L V (nothing done: who would fight for V were it L's vassal now, and what L says to it).
#define CONTEST_MIN 10
#define CONTEST_KILLS 3
#define TRUCE_MS 180000u
internal uint32_t fought_within(int a, int b, uint32_t minutes);   // ai/quiet.c
// Tests: "# vassals:" in the log.
internal struct {
    int seen;   // the last look counts
    uint8_t top[PLAYER_SLOTS], calm[PLAYER_SLOTS][PLAYER_SLOTS];   // at the last look: each one's top lord, [x][y] x < y: had met and not at war
} g_vassals;
// SERVED WELL OR ILL (the player 2026-12-28, of vassals' grumbling: it "should scale on what they get, does their lord
// protect them well? or are they losing land, citezens and buildings?"). Until then a vassal's resentment grew by its
// service and the share it paid alone, whatever became of it. unprotected(v), 0..1: the part of what v had that it has lost
// lately - its citizens, its buildings, the territories it holds, each against what is left - to those it is at war with.
// What the lord does against them is no part of it: that is memory.c's help - and only as far as v is safe (op_minute's
// helped): a lord winning somewhere every minute excused everything, Livia, stripped of her last territory in a test, thought
// well of hers. What the
// lord itself kills of v is another matter (memory.c's losses). All of it fades by half in SERVE_HALF_MIN minutes; begun anew
// with each lord. What a vassal makes of it is its personality's: me.unprotected, in mod/computer.eeai memory.servitude's
// weight and its line resent_lord. Tests: "# vassals: ... unprotected" in the log, every 10 minutes.
#define SERVE_HALF_MIN 20
internal struct { float civ, bld, land; } g_vs_serve[PLAYER_SLOTS];   // saved; land: the most territories it held, sinking to what it holds
internal void serve_begin(int v) { memset(&g_vs_serve[pslot(v)], 0, sizeof g_vs_serve[0]); }
internal float part_lost(float lost, float left) { return lost > 0 ? lost / (lost + left) : 0; }
internal float unprotected(int v) {
    if (v < 1 || v >= PLAYER_SLOTS || !is_vassal(v)) return 0;
    float held = (float)news_territories(v), gone = g_vs_serve[v].land - held;
    return 1 - (1 - part_lost(g_vs_serve[v].civ, (float)g_ws.citizens[v])) * (1 - part_lost(g_vs_serve[v].bld, (float)g_ws.buildings[v])) *
               (1 - part_lost(gone, held));
}
// AI vassal v's minute: lost its losses to its enemies by class
internal void serve_minute(int v, const int *lost, uint32_t now) {
    const float keep = 1 - 0.693147f / SERVE_HALF_MIN;
    float held = (float)news_territories(v), most = g_vs_serve[v].land;
    g_vs_serve[v].civ = g_vs_serve[v].civ * keep + (float)lost[KC_CITIZENS];
    g_vs_serve[v].bld = g_vs_serve[v].bld * keep + (float)lost[KC_BUILDINGS] + 0.2f * (float)lost[KC_LIGHT];
    g_vs_serve[v].land = held >= most ? held : held + (most - held) * keep;
    if (g_log && now / 60000u % 10 == 0)
        fprintf(g_log, "# vassals: P%d at %.1f min, vassal of P%d: unprotected %.0f%% - lately lost %.0f citizens, %.0f buildings, land %.1f to %.0f; "
                       "opinion %.0f, of it service %.0f\n", v, now / 60000.0, g_lord[v], 100 * unprotected(v),
                g_vs_serve[v].civ, g_vs_serve[v].bld, g_vs_serve[v].land, held, g_opinion[v][g_lord[v]], g_mem.part[v][g_lord[v]][OP_SERVITUDE]);
}
internal void vassals_new_game(void) { memset(&g_vassals, 0, sizeof g_vassals); }   // (a load too: nothing that happened before it is news)

internal int vassal_top(int p) {   // the lord of p's side: its lord's lord ... (itself: nobody's vassal)
    int t = p;
    for (int k = 0; k < PLAYER_SLOTS; k++) {
        if (!is_vassal(t)) return t;
        t = g_lord[t];
    }
    return p;   // (lords in a ring: never made - treaty_check)
}
// whether o is a contender for v, lord's vassal now or soon (A VASSAL SOMEONE ELSE FIGHTS)
internal void vassal_set(int x, int y, int war, uint32_t now);
internal int contends(int o, int lord, int v) {
    if (o == lord || o == v || !block_member(o) || vassal_top(o) != o || !have_met(o, lord)) return 0;
    return at_war(o, v) && !at_war(o, lord) && !same_side(o, lord) && fought_within(o, v, CONTEST_MIN) >= CONTEST_KILLS;
}
internal uint32_t fought_all(int a, int b) { return kills_weighed(a, b) + kills_weighed(b, a); }
// whether contender o goes to war with the lord for v (a human: as middling traits would) - and by how much: *odds, its
// side's strength against theirs, and *need, what it takes
internal int contest_fights(int o, int lord, int v, float *odds, float *need) {
    ee_player *po = player_at(o);
    float theirs = side_power(lord, v) + power_of(v), a = (float)fought_all(o, v), b = (float)fought_all(lord, v);
    for (int k = 1; k < nplayers() && k < PLAYER_SLOTS; k++)
        if (k != o && k != v && k != lord && player_at(k) && !is_out(player_at(k)) && at_war(o, k) && !same_side(k, lord) &&
            fought_within(o, k, CONTEST_MIN) >= CONTEST_KILLS) theirs += power_of(k);
    *odds = side_power(o, 0) / theirs;
    *need = 1.6f - 0.6f * (float)trait(po, T_AGGRESSION) / 100 + 0.4f * (float)trait(po, T_CAUTION) / 100 - (a > 0 ? 0.4f * a / (a + b) : 0) +
            (mod_ai(o) ? g_opinion[o][lord] / 200 : 0);
    return *odds >= *need;
}
// why AI lord doesn't take v as its vassal, for those who fight v (NULL: it may)
internal const char *taking_refused(int lord, int v) {
    static char why[120];
    float risk = 0, odds, need, nerve = 1.5f - (float)trait(player_at(lord), T_CAUTION) / 100;
    int worst = 0;
    for (int o = 1; o < nplayers() && o < PLAYER_SLOTS; o++) {
        if (!contends(o, lord, v)) continue;
        const char *role = regard_role_key(lord, o);
        if ((!strcmp(role, "friend") || !strcmp(role, "protector")) && fought_all(o, v) > fought_all(lord, v)) {
            snprintf(why, sizeof why, "it leaves them to P%d, its %s, who fought them more", o, role);
            return why;
        }
        if (!contest_fights(o, lord, v, &odds, &need)) continue;
        risk += side_power(o, 0);
        if (!worst || power_of(o) > power_of(worst)) worst = o;
    }
    if (risk <= nerve * (side_power(lord, v) + power_of(v))) return NULL;
    snprintf(why, sizeof why, "it would have to defend them against P%d, too strong for it", worst);
    return why;
}
// AI lord's offer to human o, at war with v, its vassal now: peace with v, or war with both (STANDING OFFERS)
internal int truce_open(int x, int y, uint32_t now);   // below
internal void truce_offer(ee_player *pl, int lord, int o, int v, uint32_t now);
internal void truce_again(ee_player *pl, const int *arg, uint32_t now) {   // arg: o, v
    int lord = pslot(player_get_index(pl));
    if (g_lord[arg[1]] == lord && truce_open(arg[0], arg[1], now)) truce_offer(pl, lord, arg[0], arg[1], now);
}
internal void truce_offer(ee_player *pl, int lord, int o, int v, uint32_t now) {
    if (say_first(pl, L_WARN_OFF_VASSAL, player_at(o), player_at(v), truce_again, o, v, 0)) return;
    g_offer_t[lord][o] = now ? now : 1;   // (in place of any other of its)
    g_offer_kind[lord][o] = 6;
    g_offer_vs[lord][o] = (uint8_t)v;
    block_line(o, sysf("vassal_truce", pl, player_at(o), player_at(v), NULL));
}
// v is lord's vassal since now: its contenders choose
internal void vassal_contested(int v, int lord, uint32_t now) {
    ee_player *pl = player_at(lord), *pv = player_at(v);
    if (!pl || !pv || !g_ai_diplomacy || TEAMS_LOCKED || scenario_game() || !g_rel_two_sided) return;
    for (int o = 1; o < nplayers() && o < PLAYER_SLOTS; o++) {
        ee_player *po = player_at(o);
        float odds, need;
        if (!contends(o, lord, v)) continue;
        int fights = contest_fights(o, lord, v, &odds, &need);
        if (mod_ai(lord) && mod_ai(o)) persona_say(pl, L_WARN_OFF_VASSAL, po, pv);
        if (g_log) fprintf(g_log, "# vassals: P%d at %.1f min fights P%d, P%d's vassal now: %.2f times as strong as both, war from %.2f - %s\n", o,
                           now / 60000.0, v, lord, odds, need, !mod_ai(o) ? "asked" : fights ? "war with both" : "gives way");
        if (mod_ai(o)) {
            persona_say(po, fights ? L_FIGHT_OVER_VASSAL : L_GIVE_UP_VASSAL, pl, pv);
            if (fights) tr_declare(o, lord);
            continue;   // (the peace: vassals_pass)
        }
        g_truce[o][v] = now ? now : 1;
        if (mod_ai(lord)) truce_offer(pl, lord, o, v, now);
        else block_line(o, sysf("vassal_truce", pl, po, pv, NULL));
    }
}
// x and y are still at war though the lord of one of them is at peace: one is a human asked for peace with the other
internal int truce_open(int x, int y, uint32_t now) {
    int open = 0;
    for (int i = 0; i < 2; i++) {
        int h = i ? y : x, v = i ? x : y;
        if (!g_truce[h][v]) continue;
        if (is_vassal(v) && !is_vassal(h) && at_war(h, v) && !at_war(h, vassal_top(v)) && now - g_truce[h][v] < TRUCE_MS) open = 1;
        else g_truce[h][v] = 0;
    }
    return open;
}
// human h's answer to AI lord's offer of kind 6: peace with v, or war with its lord (and so with both)
internal void truce_answer(int h, int lord, int v, int peace, uint32_t now) {
    g_truce[h][v] = 0;
    if (g_log) fprintf(g_log, "# vassals: P%d at %.1f min chooses %s P%d, P%d's vassal\n", h, now / 60000.0, peace ? "peace with" : "war over", v, lord);
    if (!peace) tr_declare(h, lord);
    else if (is_vassal(v) && at_war(h, v)) vassal_set(h, v, 0, now);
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
            if (war == at_war(x, y) || (!war && truce_open(x, y, now))) continue;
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
