// THE NEUTRAL STANCE (the player 2026-12-10: "having only war and alliance is to limiting ... no shared view, ai
// dosnt trust, war instead of betrayl"). The game knows two stances, EEPlayer.stance[] 0 allied and 1 enemy, one way,
// and about 100 places of its code ask only "0 or not". Neutral is the mod's third: in the game's array it is 0 - no
// unit fights a neutral's, and none can be ordered to (a right click on an ally's unit gives friendly orders, the
// attack goal takes none: a neutral must be at war first) - and what only allies get is taken back where the game
// decides it:
//   TEAMS    - the game's victory is the last team standing, a team being players mutually allied (EETeam records):
//              set_stance joins and splits them, teams_build (a game's start) and team_refit (a player out, a split)
//              make them from the stances. Neutral pairs read as enemies there, so a neutral is no team mate and
//              still stands in the way of a victory.
//   SIGHT    - shared sight asks EEPlayer.allied_both (11 callers in the sight grid, a loaded game's, an area
//              effect's friends): false for a pair with a neutral stance either way.
//   GATES    - a gate shuts out a player its owner is neutral towards, and no unit of a neutral opens it, nor counts
//              as an enemy that keeps it shut (lets_pass, gate_passer_near, gate_enemies_near).
//   HEALING  - healers don't heal a neutral's units (unit_healable: the search and the right click; the heal goal's
//              work).
// Not taken back: seeing a neutral's cloaked units (0x631A70, 0x631B64, EEComplexUnit vf16), units making way for
// them, a scenario's Diplomacy condition (it reads neutral as allied - neutral is not set in scenarios), the chat to
// allies (screens/diplomacy.c's own chat comes instead), the game's computer player's gate and route planning.
//
// THE FLIP: the hooks' functions read the stance inline, deep inside. While one runs, every neutral pair's stance in
// the game's array is 1 - the function sees the pair as enemies - and 0 again when it returns (nested hooks: the
// outermost does it). Only on the simulation's thread (the safe point's, g_nt_thread): the flip writes game state the
// simulation reads, and every PC of a multiplayer game must see the same; a hook called on another thread runs the
// original as it is (counted: the pipe's `neutral`) - a game's start and a save's load run on another thread than the
// steps (a loaded test game: 23 such calls before its first safe point, none after; its teams and sight as saved).
//
// A CHANGE OF STANCE goes through set_stance's hook (the game's stance message, a scenario's effect, the mod's AIs):
// allied or enemy, and the pair's neutral mark gone. relation_set(from, to, REL_NEUTRAL) sets one: the table first,
// then set_stance run on what the change means for an ally's privileges - the pair 1 (neutral or enemy) or 0
// (allied), the others flipped - so it joins and splits teams and turns sight as the game does for allies, then the
// pair's stance written as the units need it (neutral 0). Enemy to neutral or back changes nothing set_stance acts on
// (not allied either way): the stance alone is written.
//
// Saved with the game (persist.c: g_neutral), cleared at a new game. A save loaded without its .ageofai keeps the
// game's 0 and its split teams: the pair is allied without a team.
//
// TWO-SIDED RELATIONS (the player 2026-12-12: "one player being allied while the other is at war is a quirk that
// dosnt needs our support with the proposal system"): outside scenarios two players are at war, neutral or allied,
// the same both ways (g_rel_two_sided, set by ai/diplo.c at its safe point). War is one-sided to begin and mutual at
// once: relation_war(by, on) sets both ways and keeps who began it (war_by, while the war lasts - the AIs' reaction,
// the reputation and the history read it). Peace and an alliance take both: relation_pair. A one-way change from
// elsewhere through set_stance's hook (the game's diplomacy screen and its stance message, a script of the game's)
// on the simulation's thread: enemy - the war of both, begun by `from`; allied while the two are not allied - one
// side asking, which changes nothing here: marked in `asked` for ai/treaty.c to make a proposal of (or the answer
// to the other's proposal or offer: both asked). A scenario's stances stay the game's, one way (its triggers set
// them so on purpose). A pair still one-way when they turn on (a save from before, the pipe's one-way neutral) is
// made two-sided at the next safe point (relation_normalize): at war if either is.

enum { REL_ALLIED = 0, REL_ENEMY = 1, REL_NEUTRAL = 2,
       REL_LORD = 3, REL_VASSAL = 4 };   // only as shown (ai/diplo.c relation_shown): relation_of says allied of both
// a relation's colour wherever the mod shows one - the diplomacy screen's dots, legend and items, a system line's
// marked words (voice/chat.c), one colour everywhere: green allied, red at war, yellow neutral and peace, purple a
// lord, teal a vassal (the player 2026-12-20: "i have the idea to use purple for lord and teal for a vassal" - teal
// was neutral's before, grey before that, which read as dimmed in a white line). The yellow a lemon's, away from a
// tribute's gold 1, 0.75, 0 beside it; the purple light, a dark one can't be read on the screen's dark; the teal
// darker and greener than the game's cyan player's 0, 1, 1
internal void relation_rgb(int rel, float *rgb) {
    static const float k[5][3] = { [REL_ALLIED] = { 0.3f, 0.85f, 0.3f }, [REL_ENEMY] = { 1.0f, 0.3f, 0.3f }, [REL_NEUTRAL] = { 1.0f, 0.95f, 0.3f },
                                   [REL_LORD] = { 0.75f, 0.5f, 1.0f }, [REL_VASSAL] = { 0.2f, 0.75f, 0.7f } };
    memcpy(rgb, k[rel >= 0 && rel < 5 ? rel : REL_NEUTRAL], sizeof k[0]);
}

internal struct {
    uint8_t pair[PLAYER_SLOTS][PLAYER_SLOTS];   // [a][b]: a's stance towards b is neutral (the game's stance 0)
    int n;                  // pairs marked: 0 - every hook passes straight through
    uint8_t war_by[PLAYER_SLOTS][PLAYER_SLOTS];   // [a][b]: a began the war between a and b (kept while it lasts)
    uint32_t asked[PLAYER_SLOTS][PLAYER_SLOTS];   // [a][b]: a set allied towards b at this game time, b not allied with it (0 none)
} g_neutral;
internal int g_rel_two_sided;     // TWO-SIDED RELATIONS: on (not in a scenario)
internal int g_nt_depth;          // flips in the call chain: the outermost writes
internal int g_nt_inner;          // relation_set's own call of the original set_stance
internal uint32_t g_nt_thread;    // the simulation's thread: its safe point, a change of stance
internal unsigned g_nt_off;       // flips refused on another thread (diagnostic)
internal int g_nt_ok;             // every hook in: neutral can be set

internal world_set_stance_fn g_nt_set_stance;
internal world_teams_build_fn g_nt_teams_build;
internal world_team_refit_fn g_nt_team_refit;
internal player_allied_both_fn g_nt_allied_both;
internal unit_lets_pass_fn g_nt_lets_pass;
internal gate_enemies_near_fn g_nt_gate_enemies;
internal gate_passer_near_fn g_nt_gate_passer;
internal unit_healable_fn g_nt_healable;

internal int neutral_of(int a, int b) { return a >= 0 && a < PLAYER_SLOTS && b >= 0 && b < PLAYER_SLOTS && g_neutral.pair[a][b]; }
// a's relation towards b: allied (the game's 0, no neutral mark), neutral, enemy
internal int relation_of(int a, int b) {
    ee_player *pa = game_player(a);
    if (!pa || b < 0 || b >= PLAYER_SLOTS) return REL_ENEMY;
    return player_get_stance(pa, b) ? REL_ENEMY : neutral_of(a, b) ? REL_NEUTRAL : REL_ALLIED;
}

// o is pl's ally: pl allied towards o and neither neutral towards the other - the AI's own side (its eyes, its cover,
// its walls). is_enemy (game/players.c) is the game's stance: at war - a neutral is neither
internal int is_ally(ee_player *pl, ee_player *o) {
    if (!pl || !o || o == pl) return 0;
    int a = player_get_index(pl), b = player_get_index(o);
    return b >= 0 && b < PLAYER_SLOTS && !player_get_stance(pl, b) && !neutral_of(a, b) && !neutral_of(b, a);
}

// every marked pair's stance in the game's array set to v
internal void nt_write(int v) {
    int left = g_neutral.n;
    for (int a = 0; a < PLAYER_SLOTS && left > 0; a++) {
        ee_player *pa = game_player(a);
        for (int b = 0; b < PLAYER_SLOTS; b++)
            if (g_neutral.pair[a][b]) {
                left--;
                if (pa) player_set_stance(pa, b, v);
            }
    }
}
// the flip begun (1: end it after the call), or not - no pair marked, or not the simulation's thread
internal int nt_begin(void) {
    if (!g_neutral.n) return 0;
    if (os_thread_id() != g_nt_thread) { g_nt_off++; return 0; }
    if (g_nt_depth++ == 0) nt_write(1);
    return 1;
}
internal void nt_end(void) {
    if (--g_nt_depth == 0) nt_write(0);
}

internal void relation_set(int from, int to, int rel) {
    ee_player *pf = game_player(from);
    if (!pf || !game_player(to) || from == to || to == 0 || from == 0) return;
    if (!g_nt_ok) {   // not hooked: the game's two
        if (rel != REL_NEUTRAL) game_set_stance(from, to, rel == REL_ENEMY);
        return;
    }
    g_nt_thread = os_thread_id();
    int was = g_neutral.pair[from][to], now = rel == REL_NEUTRAL;
    // as the game sees it for an ally's privileges: allied (0) or not (1)
    int priv_old = player_get_stance(pf, to) != 0 || was, priv_new = rel != REL_ALLIED;
    g_neutral.pair[from][to] = (uint8_t)now;
    g_neutral.n += now - was;
    if (!g_neutral.n && !was) {   // no neutral anywhere: the game's own call
        g_nt_inner = 1;
        g_nt_set_stance(game_state(), from, to, rel == REL_ENEMY);
        g_nt_inner = 0;
        return;
    }
    if (g_nt_depth++ == 0) nt_write(1);
    if (priv_old != priv_new) {
        player_set_stance(pf, to, priv_old);
        g_nt_inner = 1;
        g_nt_set_stance(game_state(), from, to, priv_new);
        g_nt_inner = 0;
    }
    if (--g_nt_depth == 0) nt_write(0);
    player_set_stance(pf, to, rel == REL_ENEMY);
}

// TWO-SIDED RELATIONS: both ways at once (the stances' change from either side - the game's own, as the units need it)
internal void relation_pair(int a, int b, int rel) {
    if (!game_player(a) || !game_player(b) || a == b || !a || !b || a >= PLAYER_SLOTS || b >= PLAYER_SLOTS) return;
    relation_set(a, b, rel);
    relation_set(b, a, rel);
    if (rel != REL_ENEMY) g_neutral.war_by[a][b] = g_neutral.war_by[b][a] = 0;
}
// player `by` goes to war with `on`: both ways, `by` the one who began it (a war of both already: as it was)
internal void relation_war(int by, int on) {
    if (!game_player(by) || !game_player(on) || by == on || !by || !on || by >= PLAYER_SLOTS || on >= PLAYER_SLOTS) return;
    if (relation_of(by, on) == REL_ENEMY && relation_of(on, by) == REL_ENEMY) return;
    relation_pair(by, on, REL_ENEMY);
    g_neutral.war_by[by][on] = 1;
    g_neutral.war_by[on][by] = 0;
    g_neutral.asked[by][on] = g_neutral.asked[on][by] = 0;
}
// a began the war between a and b (TWO-SIDED RELATIONS; 0: b did, they aren't at war, or one-way stances)
internal int war_begun_by(int a, int b) { return a > 0 && a < PLAYER_SLOTS && b > 0 && b < PLAYER_SLOTS && g_neutral.war_by[a][b]; }
// pairs one way made two-sided (at the safe point while on): at war if either is (the one at war began it), else
// neutral if either is, else allied
internal void relation_normalize(void) {
    int n = (int)game_player_count();
    for (int a = 1; a < n && a < PLAYER_SLOTS; a++)
        for (int b = a + 1; b < n && b < PLAYER_SLOTS; b++) {
            int ra = relation_of(a, b), rb = relation_of(b, a);
            if (ra == rb || !game_player(a) || !game_player(b)) continue;
            if (ra == REL_ENEMY || rb == REL_ENEMY) relation_war(ra == REL_ENEMY ? a : b, ra == REL_ENEMY ? b : a);
            else relation_pair(a, b, REL_NEUTRAL);
        }
}

internal void __thiscall nt_hook_set_stance(ee_world *w, int from, int to, int stance) {
    if (g_nt_inner) { g_nt_set_stance(w, from, to, stance); return; }
    // TWO-SIDED RELATIONS: a change of the running game (its steps' thread - not a game's start or a load)
    if (g_rel_two_sided && g_nt_ok && os_thread_id() == g_nt_thread && from > 0 && to > 0 && from < PLAYER_SLOTS && to < PLAYER_SLOTS && from != to &&
        game_player(from) && game_player(to)) {
        if (stance) relation_war(from, to);
        else if (relation_of(from, to) != REL_ALLIED || relation_of(to, from) != REL_ALLIED)
            g_neutral.asked[from][to] = game_time() ? game_time() : 1;   // one side: a proposal (ai/treaty.c)
        return;
    }
    if (!g_neutral.n) { g_nt_set_stance(w, from, to, stance); return; }
    relation_set(from, to, stance ? REL_ENEMY : REL_ALLIED);
}
internal void __thiscall nt_hook_teams_build(ee_world *w) {
    int f = nt_begin();
    g_nt_teams_build(w);
    if (f) nt_end();
}
internal void __thiscall nt_hook_team_refit(ee_world *w, void *team) {
    int f = nt_begin();
    g_nt_team_refit(w, team);
    if (f) nt_end();
}
// no flip: decided here, on any thread
internal int __thiscall nt_hook_allied_both(ee_player *a, ee_player *b) {
    if (g_neutral.n && a != b && a && b) {
        int i = player_get_index(a), j = player_get_index(b);
        if (neutral_of(i, j) || neutral_of(j, i)) return 0;
    }
    return g_nt_allied_both(a, b);
}
// only a gate's owner neutral towards the unit's asks: the rest passes straight through (called for every tile a
// path search looks at)
internal int8_t __thiscall nt_hook_lets_pass(ee_unit *o, ee_unit *u) {
    if (!g_neutral.n || !u || !neutral_of(unit_owner_index(o), unit_owner_index(u))) return g_nt_lets_pass(o, u);
    int f = nt_begin();
    int8_t r = g_nt_lets_pass(o, u);
    if (f) nt_end();
    return r;
}
internal char __stdcall nt_hook_gate_enemies(ee_unit *gate) {
    int f = nt_begin();
    char r = g_nt_gate_enemies(gate);
    if (f) nt_end();
    return r;
}
internal char __stdcall nt_hook_gate_passer(ee_unit *gate) {
    int f = nt_begin();
    char r = g_nt_gate_passer(gate);
    if (f) nt_end();
    return r;
}
internal int __cdecl nt_hook_healable(ee_unit *healer, ee_unit *u) {
    if (!g_neutral.n || !u || !healer || !neutral_of(unit_owner_index(u), unit_owner_index(healer))) return g_nt_healable(healer, u);
    int f = nt_begin();
    int r = g_nt_healable(healer, u);
    if (f) nt_end();
    return r;
}
internal void __thiscall nt_hook_heal_work(ee_heal_goal *g, ee_unit *u) {
    int f = nt_begin();
    heal_goal_work(g, u);
    if (f) nt_end();
}

internal void neutral_new_game(void) {
    memset(&g_neutral, 0, sizeof g_neutral);
    g_nt_depth = 0;
}
// the safe point between the simulation's steps (test/control.c), on its thread - the game's start is not
internal void neutral_safe_point(void) { g_nt_thread = os_thread_id(); }

// the hooks (eeaimod.c, once): a missing one leaves its privilege to neutrals - named in the log
internal void neutral_install(FILE *log) {
    const char *miss = !patch_set_stance(nt_hook_set_stance, &g_nt_set_stance) ? "set_stance"
                     : !patch_teams_build(nt_hook_teams_build, &g_nt_teams_build) ? "teams_build"
                     : !patch_team_refit(nt_hook_team_refit, &g_nt_team_refit) ? "team_refit"
                     : !patch_allied_both(nt_hook_allied_both, &g_nt_allied_both) ? "allied_both"
                     : !patch_lets_pass(nt_hook_lets_pass, &g_nt_lets_pass) ? "lets_pass"
                     : !patch_gate_scans(nt_hook_gate_enemies, &g_nt_gate_enemies, nt_hook_gate_passer, &g_nt_gate_passer) ? "gate scans"
                     : !patch_healable(nt_hook_healable, &g_nt_healable) ? "healable"
                     : !patch_heal_work(nt_hook_heal_work) ? "heal work" : NULL;
    g_nt_ok = !miss;
    if (miss && log) fprintf(log, "# neutral: %s not hooked - the neutral stance is off\n", miss);
}

// pipe: neutral [A B allied|neutral|enemy [one|game]] - sets the relation of A and B (both ways; `one`: A's towards B
// alone - two-sided relations make it two-sided at the next safe point; `game`: A's stance as the game's diplomacy
// screen sets it, through set_stance's hook - allied or enemy), then the players' relations by row
internal void cmd_neutral(char *out, const char *args) {
    int a = 0, b = 0;
    char w[16] = "", one[8] = "";
    if (sscanf(args, "%d %d %15s %7s", &a, &b, w, one) >= 3) {
        int rel = !strcmp(w, "allied") ? REL_ALLIED : !strcmp(w, "neutral") ? REL_NEUTRAL : !strcmp(w, "enemy") ? REL_ENEMY : -1;
        if (rel < 0 || !game_player(a) || !game_player(b) || a == b || !a || !b) { REPLY("error: neutral A B allied|neutral|enemy\n"); return; }
        if (rel == REL_NEUTRAL && !g_nt_ok) { REPLY("error: the neutral stance is not hooked (the log says which)\n"); return; }
        g_nt_thread = os_thread_id();   // (the pipe's commands run between the steps)
        if (!strcmp(one, "game") && rel != REL_NEUTRAL) game_set_stance(a, b, rel == REL_ENEMY);
        else if (one[0]) relation_set(a, b, rel);
        else if (rel == REL_ENEMY) relation_war(a, b);
        else relation_pair(a, b, rel);
    }
    unsigned n = game_player_count();
    REPLY("relation of row towards column (A allied, N neutral, E enemy, e: at war, begun by the row); %d neutral, flips refused off "
          "the thread %u, hooked %d, two-sided %d, thread %s\n    ", g_neutral.n, g_nt_off, g_nt_ok, g_rel_two_sided,
          os_thread_id() == g_nt_thread ? "the simulation's" : "NOT the simulation's");
    for (unsigned j = 1; j < n && j < PLAYER_SLOTS; j++) REPLY(" P%-2u", j);
    REPLY("\n");
    for (unsigned i = 1; i < n && i < PLAYER_SLOTS; i++) {
        REPLY("P%-2u ", i);
        for (unsigned j = 1; j < n && j < PLAYER_SLOTS; j++) {
            int r = relation_of((int)i, (int)j);
            REPLY("  %c ", i == j ? '-' : r == REL_ALLIED ? 'A' : r == REL_NEUTRAL ? 'N' : war_begun_by((int)i, (int)j) ? 'e' : 'E');
        }
        REPLY("\n");
    }
    REPLY("shared sight (allied_both, as the sight grid asks):");
    for (unsigned i = 1; i < n && i < PLAYER_SLOTS; i++)
        for (unsigned j = i + 1; j < n && j < PLAYER_SLOTS; j++)
            if (game_player((int)i) && game_player((int)j) && player_allied_both(game_player((int)i), game_player((int)j))) REPLY(" P%u-P%u", i, j);
    REPLY("\n");
}
