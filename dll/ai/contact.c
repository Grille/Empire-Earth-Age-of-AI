// FIRST CONTACT (the player 2026-12-15: "what do you think of keeping other player hidden in diplomacy until thex have
// seen each other?" - told that it should then be a rule of the game and not rows hidden on a screen, two players
// without any diplomacy until they have met, the AIs bound by it too: "yes"). [general] first_contact.
// WHO HAS MET (have_met(a, b), both ways alike, for good):
//   sight - a unit or building of the one stands where the other sees it now (the tile's sight count of 2 or more,
//     the game's own count for every player: a computer player is handed the map explored, not seen - 1);
//   a fight - a unit of the one killed by the other's (a shot from beyond its sight is a meeting too);
//   allies - two allies know each other, and each knows everyone the other knows (they share their sight; and an
//     alliance block has no strangers in it): the players allied at the start so from the first look.
// Looked for every CONTACT_MS of the game's time (contact_pass: diplo_safe_point, every PC alike - the sight counts
// are the simulation's - and each AI's diplo_tick before it reads anyone).
// WHAT IT GATES, for a pair that has not met:
//   no treaty between them, and none that names a third player one of the two has not met (ai/treaty.c treaty_check:
//     ds_tr_r_unmet, ds_tr_r_unmet_third) - a proposal, a gift, a threat, a declaration; no war declared (tr_declare);
//   an AI has no opinion of the other, books nothing about it and sees it in no role (ai/memory.c op_lasting,
//     op_minute; ai/regard.c regard_pass: every decision by role is off without one - a betrayal, a peace broken, a
//     demand, a threat), offers it no peace, alliance or trade, does not count it as its strongest enemy and does not
//     capitulate to it (ai/diplo.c, ai/trade.c); its first look at the other - the first impression - is the meeting's
//     (diplo.c contact_event);
//   an AI's lines are not shown to a player who has not met it (voice/persona.c line_heard); met, it greets him;
//   the mod's diplomacy screen shows the other as "Unknown player", not to be selected (screens/diplomacy.c).
// Their stance stays what the game began with - computer players begin at war with each other: a war with
// strangers, fought as before (the soldiers go by what they see).
// Not in a scenario or campaign (their players are the author's), not with fixed teams (no diplomacy there at all).
// A game from before the rule - a save without this state, or one past its first minute when the rule first looks
// - goes on with everyone met.
// Tests: diplo met (who has met whom, when and how), diplo meet A B (the two meet now), diplo unmeet A B (the two
// have not met - until they meet again: at the next look if they are allied or in sight).
#define CONTACT_MS 2000u   // the look for new meetings, in the game's time
enum { CONTACT_NONE, CONTACT_SIGHT, CONTACT_FIGHT, CONTACT_ALLY, CONTACT_EARLIER, CONTACT_TEST, CONTACT_HOWS };
internal const char *const k_contact_how[CONTACT_HOWS] = { "-", "sight", "a fight", "an ally", "before the rule", "the pipe" };
internal struct contact_st {
    uint32_t at[PLAYER_SLOTS][PLAYER_SLOTS];   // when [a] and [b] met, in the game's ms (1 at least; 0: not yet) - both ways alike
    uint8_t how[PLAYER_SLOTS][PLAYER_SLOTS];   // ... and how (CONTACT_*)
    player_set hit[PLAYER_SLOTS];   // [a]: the players a unit of whom a's killed since the last look (bits)
    uint32_t pass;         // the last look
    uint8_t init;          // looked once in this game
} g_contact;   // (saved with the game)
internal int scenario_game(void);    // ai/diplo.c
internal int allied_with(int a, int b);
internal int mutual(int a, int b);   // ... allied, both members of the alliance blocks (not a test's idle observer)
internal void contact_event(int a, int b, uint32_t now, int how);   // ai/diplo.c: the meeting's moment

internal int contact_rule(void) { return g_set.first_contact && !*teams_locked_var() && !scenario_game(); }
// have players a and b met? (without the rule everyone has)
internal int have_met(int a, int b) {
    if (a == b || a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX || !contact_rule()) return 1;
    return g_contact.at[a][b] != 0;
}
internal void contact_make(int a, int b, uint32_t now, int how) {
    if (a == b || a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX || g_contact.at[a][b]) return;
    g_contact.at[a][b] = g_contact.at[b][a] = now ? now : 1;
    g_contact.how[a][b] = g_contact.how[b][a] = (uint8_t)how;
    if (g_log) fprintf(g_log, "# contact: P%d and P%d meet at %.1f min (%s)\n", a, b, now / 60000.0, k_contact_how[how % CONTACT_HOWS]);
    contact_event(a, b, now, how);
}
// a unit of v's killed by k's (the kill's hook): a meeting, at the next look
internal void contact_hit(int k, int v) {
    if (k > 0 && k < PLAYER_SLOTS && v > 0 && v < PLAYER_SLOTS && k != v) g_contact.hit[k] |= (player_set)1 << v;
}
internal void contact_pass(void) {
    uint32_t now = game_time();
    int n = nplayers();
    if (!contact_rule() || n < 2) return;
    if (!g_contact.init) {
        g_contact.init = 1;
        if (now > 60000) {   // a game from before the rule (no state of it): everyone has met
            for (int a = 1; a < PLAYER_SLOTS; a++)
                for (int b = 1; b < PLAYER_SLOTS; b++)
                    if (a != b && !g_contact.at[a][b]) g_contact.at[a][b] = 1, g_contact.how[a][b] = CONTACT_EARLIER;
            if (g_log) fprintf(g_log, "# contact: a game from before the rule (%.1f min, no state of it) - everyone has met\n", now / 60000.0);
        }
    }
    if (g_contact.pass && now >= g_contact.pass && now - g_contact.pass < CONTACT_MS) return;
    g_contact.pass = now ? now : 1;
    player_set open[PLAYER_SLOTS] = { 0 };   // [a]: the players still in that a, still in, has not met
    int any = 0;
    for (int a = 1; a < n; a++)
        for (int b = a + 1; b < n; b++) {
            ee_player *pa = player_at(a), *pb = player_at(b);
            if (!pa || !pb || is_out(pa) || is_out(pb) || g_contact.at[a][b]) continue;
            open[a] |= (player_set)1 << b, open[b] |= (player_set)1 << a, any = 1;
        }
    for (int a = 1; a < n && any; a++) {   // a fight
        for (int b = 1; b < n; b++)
            if ((g_contact.hit[a] >> b & 1) && (open[a] >> b & 1)) contact_make(a, b, now, CONTACT_FIGHT);
    }
    memset(g_contact.hit, 0, sizeof g_contact.hit);
    for (int o = 1; o < n && any; o++) {   // sight: o's units where p sees them
        ee_player *po = player_at(o);
        unsigned slot[PLAYER_SLOTS];
        if (!open[o]) continue;
        for (int p = 1; p < n; p++) slot[p] = player_at(p) ? pslot(player_get_index(player_at(p))) : 0;
        FOR_PLAYER_UNITS(u, po) {
            if (!unit_alive(u) || !unit_on_map(u)) continue;
            ee_unit_vis *v = unit_get_vis(u);
            uint16_t *seen = v ? unit_vis_get_seen(v) : NULL;
            if (!seen) continue;
            for (int p = 1; p < n; p++)
                if ((open[o] >> p & 1) && !g_contact.at[o][p] && sight_count(seen[slot[p]]) >= 2) contact_make(p, o, now, CONTACT_SIGHT);
        }
    }
    for (int a = 1; a < n; a++)   // allies: each other, and everyone the other knows (their allies' at the next looks)
        for (int b = 1; b < n; b++) {
            ee_player *pa = player_at(a), *pb = player_at(b);
            if (a == b || !pa || !pb || is_out(pa) || is_out(pb) || !allied_with(a, b)) continue;
            contact_make(a, b, now, CONTACT_ALLY);
            if (!mutual(a, b)) continue;   // (a test's idle observer is allied with every AI: it introduces nobody)
            for (int c = 1; c < n; c++) {
                ee_player *pc = player_at(c);
                if (c != a && c != b && pc && !is_out(pc) && g_contact.at[b][c] && !g_contact.at[a][c]) contact_make(a, c, now, CONTACT_ALLY);
            }
        }
}
internal void contact_new_game(void) { memset(&g_contact, 0, sizeof g_contact); }
// diplo met: who has met whom - the minute, and how
internal void contact_dump(char *out) {
    int n = nplayers();
    REPLY("first contact %s (first_contact %d, teams locked %d, scenario %d) - the minute two met: s sight, f a fight, a an ally, e before the rule, t the pipe; . not yet\n",
          contact_rule() ? "on" : "OFF: everyone has met", g_set.first_contact, *teams_locked_var(), scenario_game());
    REPLY("     ");
    for (int b = 1; b < n; b++) REPLY("     P%-2d", b);
    REPLY("\n");
    for (int a = 1; a < n; a++) {
        if (!player_at(a)) continue;
        REPLY("  P%-2d", a);
        for (int b = 1; b < n; b++) {
            if (a == b || !player_at(b)) REPLY("       -");
            else if (!g_contact.at[a][b]) REPLY("       .");
            else REPLY(" %5.1f %c", g_contact.at[a][b] / 60000.0, "-sfaet"[g_contact.how[a][b] % CONTACT_HOWS]);
        }
        REPLY("\n");
    }
}
