// THE AI'S MEMORY (the player 2026-12-13: "i think opinion isnt enough anymore, a single value that gets added and
// substracted. how about a log? events get added, and fade out over time with their importance?"). An AI's opinion of
// a player (g_opinion[ai][j], -100..100: its decisions and its texts read it) is made of what happened between them:
// every change an event of a kind (op_event), booked into the pair's totals by kind (g_mem.part: the reasons, the
// diplomacy screen's "Why:" and the pipe's diplo why) and into one log of the last MEM_N events (g_mem.e: when, who,
// how much).
// THE OPINION IS WHAT IS LEFT: each kind's total fades every minute to half in its fade, an event counts its points
// times its weight - both from the personality's memory record (mod/computer.eeai memory = { war = { weight = 100%,
// fade = 40 * (150% - forgiveness) }, ... }: by its traits). No points for a stance (being allied, at war, against a
// common enemy: the player 2026-12-13, only deeds count): what the other did - its kills of the AI's enemies (help)
// and of the AI's own (lost_soldiers, lost_citizens, lost_buildings), each minute - and, the one state that counts, an ally that is allied with the AI's
// enemy (ally_of_enemy, each minute it lasts: diplo.c ALLIES OF ENEMIES). The clamp at +-100 on the sum.
// A KIND HOLDS SO MUCH AND NO MORE (the player 2026-12-14: "the values that build up over time maybe should have a
// cap? so they cant overule evrething given enough time"): each kind's total stays within its cap, the record's
// third member (memory = { help = { weight, fade, cap = 50 } }: points, 100 without one). Without it only the sum was
// clamped: a long war's help (5 a minute, half left after an hour: 400 and more), a rich player's one tribute or a
// war's losses went far past 100 unseen - a reserve under the clamp that outweighed whatever came after, a betrayal
// too, and took hours to fade back into sight. A cap is also what a kind can do alone: refusals (12) never reach
// the border of disliked by themselves, a tribute (50) buys goodwill and no forgiveness of a betrayal.
// Until 2026-12-14 this was a switch ([ai_base] opinion_fades) beside the opinion of before - each event's points
// added at once and clamped, points every minute for being allied, at war and against a common enemy, only a grudge
// fading with forgiveness. The player, asked which of the two to balance: "we should just drop the old system, it
// wasnt working well anyways, lets focus on making work what were building now".
// WHAT IT LOSES TO THEM IS THREE KINDS (the player 2026-12-25: "split losses to it betwen military, citezens and
// buildings, each with thgeir own cap" - soldiers fall to friendly fire and in skirmishes, citizens and buildings to
// deliberate aggression): one kind of all three until then, a building 3 units, 0.2 a unit, its cap 50.
// Included by eeaimod.c before diplo.c.
enum {
    OP_START,           // the first look: allied 20, at war -10
    OP_PEACE,           // peace made with it
    OP_ALLIANCE,        // an alliance made with it
    OP_WAR,             // it declared war
    OP_BETRAYAL,        // it declared war after their alliance had held (two minutes)
    OP_TRIBUTE,         // its tribute (n: the resources)
    OP_DEAL,            // a treaty made with it
    OP_REFUSED,         // it refused the AI's proposal or standing offer
    OP_SPARED,          // it accepted the AI's capitulation
    OP_SURRENDER,       // it capitulated to the AI
    OP_BETRAYED_OTHER,  // it broke an alliance with another (reputation; n: whom)
    OP_LORD_BETRAYED,   // its lord turned on it (the AI was its vassal)
    OP_LEFT_ALLIANCE,   // it left their alliance (ai/treaty.c tr_leave: neutral, no war)
    OP_ATTACKED_ALLY,   // it began a war on the AI's ally (n: whom)
    OP_THREATENED,      // it threatened the AI
    OP_GAVE_IN,         // the AI gave in to its threat
    OP_EMPTY_THREAT,    // it didn't carry out its threat
    OP_HELP,            // each minute: its kills of the AI's enemies (n: units)
    OP_LOST_SOLDIERS,   // each minute: the AI's soldiers it killed (n: how many), whether at war with it or not (ai/friendly.c)
    OP_LOST_CITIZENS,   // ... the AI's citizens
    OP_LOST_BUILDINGS,  // ... the AI's buildings (n: 5 each, a farm field or a wall piece 1)
    OP_ALLY_OF_ENEMY,   // each minute: it, the AI's ally, is allied with one the AI is at war with (n: whom)
    OP_SPOILS,          // it, the AI's ally, alone took the vassal the AI fought too (n: whom; diplo.c THE SPOILS)
    OP_IDLE_ALLY,       // each minute: it, the AI's ally, has killed none of the AI's enemies for a while and the AI loses units (n: to whom most; diplo.c THE UNEQUAL BURDEN)
    OP_SERVITUDE,       // each minute: it is the AI's lord (n: the percent of its income the AI pays it; diplo.c A VASSAL'S RESENTMENT)
    OP_FREED,           // its lord set it free (ai/treaty.c A VASSAL'S FREEDOM)
    OP_SERVICE,         // each minute: it is the AI's vassal (n: the percent of its income it pays; diplo.c LOYAL SERVICE)
    OP_MEDIATED,        // it made the peace between the AI and another (n: whom; ai/mediate.c)
    OP_BROKE_MEDIATED,  // it broke a peace the AI had made between it and another (n: whom)
    OP_TRESPASS,        // each minute: at peace, its soldiers and its buildings going up on the AI's ground (n: soldiers + 3 a building; diplo.c TRESPASS)
    OP_IDEALS,          // what it did to others, judged by the AI's ideology (n: the deed << 8 | to whom; ai/ideology.c)
    OP_KINDS
};
internal const char *const k_op_word[OP_KINDS] = {
    "mem_start", "mem_peace", "mem_alliance", "mem_war", "mem_betrayal", "mem_tribute", "mem_deal", "mem_refused",
    "mem_spared", "mem_surrender", "mem_betrayed_other", "mem_lord_betrayed", "mem_left_alliance", "mem_attacked_ally",
    "mem_threatened", "mem_gave_in", "mem_empty_threat", "mem_help", "mem_lost_soldiers",
    "mem_lost_citizens", "mem_lost_buildings", "mem_ally_of_enemy",
    "mem_spoils", "mem_idle_ally", "mem_servitude", "mem_freed", "mem_service",
    "mem_mediated", "mem_broke_mediated", "mem_trespass", "mem_ideals"
};
// the memory record's members (mod/computer.eeai memory = { ... })
internal const char *const k_op_key[OP_KINDS] = {
    "first_impression", "peace", "alliance", "war", "betrayal", "tribute", "treaty", "refused", "spared", "surrender",
    "betrayed_other", "lord_betrayed", "left_alliance", "attacked_ally", "threatened", "gave_in", "empty_threat", "help",
    "lost_soldiers", "lost_citizens", "lost_buildings", "ally_of_enemy", "spoils", "idle_ally", "servitude", "freed", "service",
    "mediated", "broke_mediated", "trespass", "ideals"
};
#define MEM_N 1024
// IDEOLOGIES (ai/ideology.c, after diplo.c): what a player does to another, as the AIs that know both judge it
enum ideology_deed {
    DEED_TAKES_VASSAL, DEED_FREES_VASSAL, DEED_SERVES_LORD, DEED_REBELS, DEED_BREAKS_ALLIANCE, DEED_BREAKS_PEACE,
    DEED_STANDS_BY_ALLY, DEED_THREATENS, DEED_HELPS_WEAKER, DEED_TRADES, DEED_MAKES_PEACE, DEED_SHOWS_MERCY,
    DEED_KILLS_CITIZENS, DEED_BUILDS_WONDER, IDEED_N
};
internal void ideology_deed(enum ideology_deed deed, int x, int y);   // player x has done it to y
internal void ideology_gift(int from, int to, const int *amount);     // a gift: help, when it is one
internal void ideology_pass(uint32_t now);
internal void ideology_read(ee_player *pl, int ai, uint32_t now);
internal void ideology_new_game(void);
internal int ideology_of(int ai);
internal float ideology_shared(int a, int b, int vs);   // what AIs a and b both hold against vs, in points
internal void ideology_reason(char *out, int cap, int ai, int j, float v);
internal void ideology_dump(char *out);
internal void ideology_cmd(char *out, const char *name, int x, int y);
// saved with the game (a save from before it, or of another set of kinds: its opinions go on as "earlier",
// mem_loaded)
// what an AI loses to another, by class (kills_by_class, diplo.c)
enum { KC_SOLDIERS, KC_CITIZENS, KC_BUILDINGS, KC_LIGHT, KC_N };   // KC_LIGHT: farm fields, wall pieces, gates
internal struct {
    float part[PLAYER_SLOTS][PLAYER_SLOTS][OP_KINDS];   // [ai][j]: the points of each kind left in g_opinion[ai][j] (their sum, clamped)
    float earlier[PLAYER_SLOTS][PLAYER_SLOTS];          // ... and of a save's opinion no kind holds (mem_loaded; fades as a first impression)
    struct { uint32_t t; float pts; int32_t n; uint8_t kind, ai, j, pad; } e[MEM_N];   // the log (a ring)
    uint32_t next;
    uint32_t kseen[PLAYER_SLOTS][PLAYER_SLOTS][PLAYER_SLOTS];     // [ai][j][e]: j's kills of e's (units, a building 3) at ai's last minute (help)
    uint32_t lseen[PLAYER_SLOTS][PLAYER_SLOTS][KC_N];             // [ai][j]: j's kills of ai's own at ai's last minute, by class (lost_soldiers ...)
} g_mem;
internal float g_opinion[PLAYER_SLOTS][PLAYER_SLOTS];
// [ai]: its memory record worked out - each kind's weight and what is left of it after a minute (not saved: again at
// the next use, then once a minute)
internal struct { uint32_t t; float w[OP_KINDS], keep[OP_KINDS], cap[OP_KINDS]; } g_mem_par[PLAYER_SLOTS];

internal void mem_reset(void) {
    memset(&g_mem, 0, sizeof g_mem);
    memset(g_opinion, 0, sizeof g_opinion);
    memset(g_mem_par, 0, sizeof g_mem_par);
}
// AI ai's memory record, worked out at most once a minute: weight, fade (minutes to half; 0 never) and cap (the
// points the kind holds at most, 0..100) by kind - a member the record hasn't got, or a mistake in it (told in the
// log): weight 1, fade 30, cap 100
internal void mem_params(int ai) {
    uint32_t now = game_time();
    if (g_mem_par[ai].t && now >= g_mem_par[ai].t && now - g_mem_par[ai].t < 60000) return;
    g_mem_par[ai].t = now ? now : 1;
    ee_player *pl = player_at(ai);
    for (int k = 0; k < OP_KINDS; k++) {
        double w = 1, fade = 30, cap = 100;
        char e[64];
        if (k == OP_IDEALS && !ideology_of(ai)) { g_mem_par[ai].cap[k] = 20, g_mem_par[ai].w[k] = 1, g_mem_par[ai].keep[k] = 0.985f; continue; }   // (a save from before the ideologies has no such member)
        if (pl) {
            snprintf(e, sizeof e, "memory.%s.weight", k_op_key[k]);
            persona_number(pl, e, &w);
            snprintf(e, sizeof e, "memory.%s.fade", k_op_key[k]);
            persona_number(pl, e, &fade);
            snprintf(e, sizeof e, "memory.%s.cap", k_op_key[k]);
            persona_number(pl, e, &cap);
        }
        g_mem_par[ai].cap[k] = (float)(cap < 0 ? 0 : cap > 100 ? 100 : cap);
        g_mem_par[ai].w[k] = (float)(w < 0 ? 0 : w);
        // half left after fade minutes: x (1 - ln 2 / fade) a minute (arithmetic only: every PC the same)
        g_mem_par[ai].keep[k] = fade <= 0 ? 1.0f : fade < 1 ? 0.3069f : 1.0f - 0.693147f / (float)fade;
    }
}
// a kind's total within its cap
internal float op_capped(int ai, int kind, float v) {
    float c = g_mem_par[ai].cap[kind];
    return v > c ? c : v < -c ? -c : v;
}
// the points an event of a kind can still add to AI ai's opinion of j (d: its sign): to the kind's cap and to the
// opinion's end - what a tribute can buy at most (diplo.c the terms of a peace)
internal float op_room(int kind, int ai, int j, float d) {
    mem_params(ai);
    float p = g_mem.part[ai][j][kind], c = g_mem_par[ai].cap[kind], o = g_opinion[ai][j];
    float k = d < 0 ? p + c : c - p, s = d < 0 ? o + 100 : 100 - o;
    float r = k < s ? k : s;
    return r > 0 ? r : 0;
}
// the opinion as the sum of what is left, clamped
internal void op_sum(int ai, int j) {
    float s = g_mem.earlier[ai][j];
    for (int k = 0; k < OP_KINDS; k++) s += g_mem.part[ai][j][k];
    g_opinion[ai][j] = s < -100 ? -100 : s > 100 ? 100 : s;
}
// A SAVE'S STATE IS IN (persist.c): an opinion its totals don't make - a save from before the memory, or of another
// set of kinds (its g_mem not read) - goes on as "earlier", so a game played on keeps what its AIs thought
internal void mem_loaded(void) {
    for (int ai = 1; ai < PLAYER_SLOTS; ai++)
        for (int j = 1; j < PLAYER_SLOTS; j++) {
            float s = g_mem.earlier[ai][j];
            for (int k = 0; k < OP_KINDS; k++) s += g_mem.part[ai][j][k];
            s = s < -100 ? -100 : s > 100 ? 100 : s;
            if (fabsf(g_opinion[ai][j] - s) >= 0.5f) g_mem.earlier[ai][j] += g_opinion[ai][j] - s;
        }
}
internal void mem_log(int kind, int ai, int j, float pts, int n) {
    uint32_t i = g_mem.next++ % MEM_N, now = game_time();
    g_mem.e[i].t = now ? now : 1;
    g_mem.e[i].pts = pts;
    g_mem.e[i].n = n;
    g_mem.e[i].kind = (uint8_t)kind, g_mem.e[i].ai = (uint8_t)ai, g_mem.e[i].j = (uint8_t)j;
}
// WHAT LASTS (each minute while it does - an ally allied with the AI's enemy, diplo.c ALLIES OF ENEMIES): AI ai's
// opinion of j changes by d times the kind's weight, as far as the kind's cap leaves room; in the log only as it
// begins (first), one entry as an event's - with the points it did add
internal void op_lasting(int kind, int ai, int j, float d, int n, int first) {
    if (ai < 1 || ai > PLAYERS_MAX || j < 0 || j > PLAYERS_MAX) return;
    if (!have_met(ai, j)) return;   // FIRST CONTACT (ai/contact.c): nothing is held against, or for, one never met
    mem_params(ai);
    float *p = &g_mem.part[ai][j][kind], was = *p;
    *p = op_capped(ai, kind, was + d * g_mem_par[ai].w[kind]);
    op_sum(ai, j);
    if (first) mem_log(kind, ai, j, *p - was, n);
}
// AN EVENT: AI ai's opinion of j changes by d times the kind's weight (n: its size - a tribute's resources)
internal void op_event(int kind, int ai, int j, float d, int n) { op_lasting(kind, ai, j, d, n, 1); }
// the first look: the opinion set, its totals begun anew
internal void op_start(int ai, int j, float v) {
    g_opinion[ai][j] = v;
    memset(g_mem.part[ai][j], 0, sizeof g_mem.part[ai][j]);
    g_mem.earlier[ai][j] = 0;
    g_mem.part[ai][j][OP_START] = v;
}
// THE MINUTE: every kind's total fades (and is within its cap: a save from before the caps), then this minute's
// deeds come (help_n units of its enemies killed by j, lost: j's kills of its own by class - each kind's points a unit,
// MEM_MINUTE a minute at most, times its weight, to its cap; of a point or more logged). A citizen counts more than a
// soldier, a building the most: those are no accident - a farm field or a wall piece a fifth of one. helped: the part of
// the help that counts - a vassal's lord winning elsewhere is no help to one it lets lose its towns (ai/vassals.c SERVED
// WELL OR ILL), else 1
#define MEM_MINUTE 5.0f
internal float op_units(int n, float each) { return n * each > MEM_MINUTE ? MEM_MINUTE : n * each; }
internal void op_minute(int ai, int j, int help_n, float helped, const int *lost) {
    if (!have_met(ai, j)) return;   // (FIRST CONTACT)
    mem_params(ai);
    float *p = g_mem.part[ai][j];
    for (int k = 0; k < OP_KINDS; k++) p[k] = op_capped(ai, k, p[k] * g_mem_par[ai].keep[k]);
    g_mem.earlier[ai][j] *= g_mem_par[ai].keep[OP_START];
    const struct { int kind, n; float each; } deed[] = {
        { OP_HELP, help_n, 0.2f }, { OP_LOST_SOLDIERS, lost[KC_SOLDIERS], -0.2f }, { OP_LOST_CITIZENS, lost[KC_CITIZENS], -0.3f },
        { OP_LOST_BUILDINGS, 5 * lost[KC_BUILDINGS] + lost[KC_LIGHT], -0.2f },
    };
    for (int q = 0; q < (int)(sizeof deed / sizeof *deed); q++) {
        int kind = deed[q].kind;
        float d = op_units(deed[q].n, fabsf(deed[q].each)) * (kind == OP_HELP ? helped : 1), was = p[kind], got = (deed[q].each < 0 ? -d : d) * g_mem_par[ai].w[kind];
        if (!got) continue;
        p[kind] = op_capped(ai, kind, was + got);
        got = p[kind] - was;
        if (got >= 1 || got <= -1) mem_log(kind, ai, j, got, deed[q].n);
    }
    op_sum(ai, j);
}
// WHY: ai's opinion of j in its largest reasons, "Alliance +20, help +12, tribute +6" - those of at least a
// point, at most max, largest first; what a save's opinion had that no kind holds (mem_loaded) as "earlier".
// "" none. numbers 0: how much each weighs in signs, "Alliance +++, refused -" (16 points, 6, under it)
// sep between them (mem_why: ", "; the diplomacy screen's relationship a line each: "\n")
internal void mem_why_sep(char *out, int cap, int ai, int j, int max, int numbers, const char *sep) {
    out[0] = 0;
    if (ai < 1 || ai > PLAYERS_MAX || j < 1 || j > PLAYERS_MAX) return;
    const float *p = g_mem.part[ai][j];
    float rest = g_mem.earlier[ai][j];
    int used[OP_KINDS + 1] = { 0 }, o = 0;
    for (int shown = 0; shown < max; shown++) {
        int best = -1;
        float bv = 0;
        for (int k = 0; k <= OP_KINDS; k++) {
            float v = k == OP_KINDS ? rest : p[k];
            if (!used[k] && fabsf(v) >= 0.5f && fabsf(v) > fabsf(bv)) best = k, bv = v;
        }
        if (best < 0 || o >= cap - 8) break;
        used[best] = 1;
        const char *name = word(best == OP_KINDS ? "mem_earlier" : k_op_word[best]);
        char ideals[160];
        if (best == OP_IDEALS) ideology_reason(ideals, sizeof ideals, ai, j, bv), name = ideals;
        if (numbers) o += snprintf(out + o, (size_t)(cap - o), "%s%s %+d", o ? sep : "", name, (int)(bv < 0 ? bv - 0.5f : bv + 0.5f));
        else o += snprintf(out + o, (size_t)(cap - o), "%s%s %.*s", o ? sep : "", name, fabsf(bv) >= 16 ? 3 : fabsf(bv) >= 6 ? 2 : 1, bv < 0 ? "---" : "+++");
    }
}
internal void mem_why(char *out, int cap, int ai, int j, int max, int numbers) { mem_why_sep(out, cap, ai, j, max, numbers, ", "); }
