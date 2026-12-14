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
// and of the AI's own (losses), each minute - and, the one state that counts, an ally that is allied with the AI's
// enemy (ally_of_enemy, each minute it lasts: diplo.c ALLIES OF ENEMIES). The clamp at +-100 only on the sum.
// Until 2026-12-14 this was a switch ([ai_base] opinion_fades) beside the opinion of before - each event's points
// added at once and clamped, points every minute for being allied, at war and against a common enemy, only a grudge
// fading with forgiveness. The player, asked which of the two to balance: "we should just drop the old system, it
// wasnt working well anyways, lets focus on making work what were building now".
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
    OP_LOSSES,          // each minute: the AI's losses to it (n: units, a building 3)
    OP_ALLY_OF_ENEMY,   // each minute: it, the AI's ally, is allied with one the AI is at war with (n: whom)
    OP_SPOILS,          // it, the AI's ally, alone took the vassal the AI fought too (n: whom; diplo.c THE SPOILS)
    OP_KINDS
};
internal const char *const k_op_word[OP_KINDS] = {
    "mem_start", "mem_peace", "mem_alliance", "mem_war", "mem_betrayal", "mem_tribute", "mem_deal", "mem_refused",
    "mem_spared", "mem_surrender", "mem_betrayed_other", "mem_lord_betrayed", "mem_left_alliance", "mem_attacked_ally",
    "mem_threatened", "mem_gave_in", "mem_empty_threat", "mem_help", "mem_losses", "mem_ally_of_enemy",
    "mem_spoils"
};
// the memory record's members (mod/computer.eeai memory = { ... })
internal const char *const k_op_key[OP_KINDS] = {
    "first_impression", "peace", "alliance", "war", "betrayal", "tribute", "treaty", "refused", "spared", "surrender",
    "betrayed_other", "lord_betrayed", "left_alliance", "attacked_ally", "threatened", "gave_in", "empty_threat", "help",
    "losses", "ally_of_enemy", "spoils"
};
#define MEM_N 1024
// saved with the game (a save from before it, or of another set of kinds: its opinions go on as "earlier",
// mem_loaded)
internal struct {
    float part[16][16][OP_KINDS];   // [ai][j]: the points of each kind left in g_opinion[ai][j] (their sum, clamped)
    float earlier[16][16];          // ... and of a save's opinion no kind holds (mem_loaded; fades as a first impression)
    struct { uint32_t t; float pts; int32_t n; uint8_t kind, ai, j, pad; } e[MEM_N];   // the log (a ring)
    uint32_t next;
    uint32_t kseen[16][16][16];     // [ai][j][e]: j's kills of e's (units, a building 3) at ai's last minute (help, losses)
} g_mem;
internal float g_opinion[16][16];
// [ai]: its memory record worked out - each kind's weight and what is left of it after a minute (not saved: again at
// the next use, then once a minute)
internal struct { uint32_t t; float w[OP_KINDS], keep[OP_KINDS]; } g_mem_par[16];

internal void mem_reset(void) {
    memset(&g_mem, 0, sizeof g_mem);
    memset(g_opinion, 0, sizeof g_opinion);
    memset(g_mem_par, 0, sizeof g_mem_par);
}
// AI ai's memory record, worked out at most once a minute: weight and fade (minutes to half; 0 never) by kind - a
// member the record hasn't got, or a mistake in it (told in the log): weight 1, fade 30
internal void mem_params(int ai) {
    uint32_t now = game_time();
    if (g_mem_par[ai].t && now >= g_mem_par[ai].t && now - g_mem_par[ai].t < 60000) return;
    g_mem_par[ai].t = now ? now : 1;
    ee_player *pl = player_at(ai);
    for (int k = 0; k < OP_KINDS; k++) {
        double w = 1, fade = 30;
        char e[64];
        if (pl) {
            snprintf(e, sizeof e, "memory.%s.weight", k_op_key[k]);
            persona_number(pl, e, &w);
            snprintf(e, sizeof e, "memory.%s.fade", k_op_key[k]);
            persona_number(pl, e, &fade);
        }
        g_mem_par[ai].w[k] = (float)(w < 0 ? 0 : w);
        // half left after fade minutes: x (1 - ln 2 / fade) a minute (arithmetic only: every PC the same)
        g_mem_par[ai].keep[k] = fade <= 0 ? 1.0f : fade < 1 ? 0.3069f : 1.0f - 0.693147f / (float)fade;
    }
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
    for (int ai = 1; ai < 16; ai++)
        for (int j = 1; j < 16; j++) {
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
// opinion of j changes by d times the kind's weight; in the log only as it begins (first), one entry as an event's
internal void op_lasting(int kind, int ai, int j, float d, int n, int first) {
    if (ai < 1 || ai > 15 || j < 0 || j > 15) return;
    mem_params(ai);
    float got = d * g_mem_par[ai].w[kind];
    g_mem.part[ai][j][kind] += got;
    op_sum(ai, j);
    if (first) mem_log(kind, ai, j, got, n);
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
// THE MINUTE: every kind's total fades, then this minute's deeds come (help, losses: each times its weight; of a
// point or more logged, n their units)
internal void op_minute(int ai, int j, float help, float loss, int help_n, int loss_n) {
    mem_params(ai);
    float *p = g_mem.part[ai][j];
    for (int k = 0; k < OP_KINDS; k++) p[k] *= g_mem_par[ai].keep[k];
    g_mem.earlier[ai][j] *= g_mem_par[ai].keep[OP_START];
    for (int q = 0; q < 2; q++) {
        int kind = q ? OP_LOSSES : OP_HELP;
        float got = (q ? loss : help) * g_mem_par[ai].w[kind];
        if (!got) continue;
        p[kind] += got;
        if (got >= 1 || got <= -1) mem_log(kind, ai, j, got, q ? loss_n : help_n);
    }
    op_sum(ai, j);
}
// WHY: ai's opinion of j in its largest reasons, "Alliance +20, help +12, tribute +6" - those of at least a
// point, at most max, largest first; what a save's opinion had that no kind holds (mem_loaded) as "earlier".
// "" none
internal void mem_why(char *out, int cap, int ai, int j, int max) {
    out[0] = 0;
    if (ai < 1 || ai > 15 || j < 1 || j > 15) return;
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
        o += snprintf(out + o, (size_t)(cap - o), "%s%s %+d", o ? ", " : "", word(best == OP_KINDS ? "mem_earlier" : k_op_word[best]),
                      (int)(bv < 0 ? bv - 0.5f : bv + 0.5f));
    }
}
