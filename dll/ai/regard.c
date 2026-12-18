// HOW AN AI SEES ANOTHER PLAYER (the player 2026-12-13: "seiing another player as weakling or strong could change their
// opnion alot based on personalithy and stance ... generaly this feels like it could be another layer on top of
// opinion"; "a strong player they have a good relatiosnp with (and earned their trust) might read very difrently to a
// neutral unknown. thsi easily gets complex"). Three plain inputs, one reading: their strength against the AI's own
// (g_ws.power, the texts' them.strength: stronger, about equal, weaker), how it stands with them - liked, unknown,
// disliked: its opinion and its trust (regard_trust) -, and of the two a role by the personality's regard record
// (mod/computer.eeai regard = { stronger, weaker, liked, disliked: the borders; a cell per strength and standing,
// stronger_liked = roles.protector ... }): protector, friend, ward, threat, rival, nobody, danger, enemy, prey. A role
// holds until another was read REGARD_HOLD minutes in a row (armies come and go). Worked out once a minute for every AI
// of the mod (diplo_tick), alike on every PC; shown on the diplomacy screen, by the pipe's diplo why and diplo roles,
// and to the texts (me.role(them), me.trust(them)). The decisions read it (WHAT A ROLE MEANS FOR A DECISION below:
// the betrayal of an ally and a vassal's rebellion, peace and alliances, giving in - a capitulation, vassalage in a
// treaty -, taking a vassal and demanding vassalage, whose land its soldiers go at, and whom it ends a peace with) -
// a switch until 2026-12-14 ([ai_base] regard_decides, off: the roles shown, the rules of before deciding by the
// opinion alone; the player: "we should just drop the old system, it wasnt working well anyways").
// TRUST NEEDS A COMMON CAUSE (the player 2026-12-14, to how alliances broke apart in history - the victors of a war
// fell out once the enemy that held them together was beaten: "yes, start with 4, then 1 and 2"; this is 2). An ally
// trusted was "liked" whatever the AI thought of it, for as long as the alliance lasted - so an alliance made against
// a common enemy outlived that enemy for good. Now the trust a role reads holds while the two have a cause: a player
// both are at war with, or the two are lord and vassal. Without one it lasts the personality's regard.common_cause
// minutes more (eeaimod's 5 + 20 x loyalty) and then counts no longer: the ally is read by the AI's opinion of it
// alone - liked from the border on, else unknown: a stronger one a threat, a weaker one a nobody - with all that
// role means (attitude.betray_nobody ...). A new common enemy brings the trust back at once. Only the roles' trust:
// the ground's (diplo.c trusts - whose land an AI takes for its own side) is as it was. A test's idle observer
// (no member of a block) keeps it: it is at war with no one.
// Included by eeaimod.c after diplo.c.
enum { RG_NONE, RG_PROTECTOR, RG_FRIEND, RG_WARD, RG_THREAT, RG_RIVAL, RG_NOBODY, RG_DANGER, RG_ENEMY, RG_PREY, RG_N };
internal const char *const k_rg_key[RG_N] = { "", "protector", "friend", "ward", "threat", "rival", "nobody", "danger", "enemy", "prey" };
internal const char *const k_rg_word[RG_N] = { "", "role_protector", "role_friend", "role_ward", "role_threat", "role_rival",
                                               "role_nobody", "role_danger", "role_enemy", "role_prey" };
internal const char *const k_rg_row[3] = { "stronger", "equal", "weaker" };
internal const char *const k_rg_col[3] = { "liked", "unknown", "disliked" };
#define REGARD_HOLD 3
// [ai][j], saved with the game: the role, the one read instead and for how many minutes in a row, the inputs of the
// last reading (row 0 stronger .. 2 weaker, col 0 liked .. 2 disliked; trust; their strength / its own)
struct regard { uint8_t role, pending, held, row, col; int8_t trust; uint16_t pad; float ratio; };
internal struct regard g_regard[PLAYER_SLOTS][PLAYER_SLOTS];
// [ai]: its record's borders, worked out once a minute (not saved); a cell that is no role, told once
internal struct { uint32_t t; float stronger, weaker, liked, disliked, cause; uint16_t bad, bad_att; } g_rg_par[PLAYER_SLOTS];
internal uint32_t g_cause_last[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: AI ai's last minute's look that found its ally j with a cause (0: no ally) - saved
internal uint8_t g_cause_gone[PLAYER_SLOTS][PLAYER_SLOTS];    // ... its trust counts no longer for the lack of one (the log's line once; not saved)
internal int cause_holds(int ai, int j);  // below

// whether AI ai trusts player j: 1 - allied, its trust earned (diplo.c trusts: the alliance has held long enough, by
// its caution, with betrayals waited out); -1 - j betrayed it once, or another so lately that a betrayal still holds
// its trust back (each TRUST_HI - forgiveness x (TRUST_HI - TRUST_LO): 25 minutes at 0%, 5 at 100%); 0 neither
internal int regard_trust(int ai, int j) {
    if (ai < 1 || ai > PLAYERS_MAX || j < 1 || j > PLAYERS_MAX || ai == j || !player_at(ai) || !player_at(j)) return 0;
    if (g_hist.betrayals[j][ai]) return -1;
    uint32_t now = game_time(), last = 0;
    for (int i = 0; i < HLOG_N; i++)
        if (g_hlog.e[i].kind == HE_BETRAYAL && g_hlog.e[i].a == j && g_hlog.e[i].t > last) last = g_hlog.e[i].t;
    uint32_t each = TRUST_HI - (uint32_t)(TRUST_HI - TRUST_LO) / 100u * (uint32_t)trait(player_at(ai), T_FORGIVENESS);
    if (last && now >= last && now - last < each) return -1;
    return allied_both(ai, j) && trusts(ai, j) && cause_holds(ai, j) ? 1 : 0;
}
// AI ai's last reading of j was "disliked" (its opinion, or a betrayal it still holds against j)
internal int regard_dislikes(int ai, int j) { return ai > 0 && ai < PLAYER_SLOTS && j > 0 && j < PLAYER_SLOTS && g_regard[ai][j].role && g_regard[ai][j].col == 2; }

// AI ai's borders and the minutes its trust outlasts a cause (once a minute; a record without them: 150%, 67%, 25%,
// -15%, 15)
internal void regard_params(int ai) {
    uint32_t now = game_time();
    if (g_rg_par[ai].t && now >= g_rg_par[ai].t && now - g_rg_par[ai].t < 60000) return;
    g_rg_par[ai].t = now ? now : 1;
    static const char *const key[4] = { "regard.stronger", "regard.weaker", "regard.liked", "regard.disliked" };
    static const float def[4] = { 1.5f, 0.67f, 0.25f, -0.15f };
    float v[4];
    for (int k = 0; k < 4; k++) {
        double d = def[k];
        persona_number(player_at(ai), key[k], &d);
        v[k] = (float)d;
    }
    g_rg_par[ai].stronger = v[0], g_rg_par[ai].weaker = v[1], g_rg_par[ai].liked = v[2], g_rg_par[ai].disliked = v[3];
    double c = 15;
    persona_number(player_at(ai), "regard.common_cause", &c);
    g_rg_par[ai].cause = (float)(c < 0 ? 0 : c);
}
// TRUST NEEDS A COMMON CAUSE: whether AI ai and its ally j have one now - a player both are at war with, or lord and
// vassal; a test's idle observer always
internal int cause_shared(int ai, int j) {
    if (g_lord[ai] == j || g_lord[j] == ai || !block_member(j)) return 1;
    for (int e = 1; e < nplayers() && e < PLAYER_SLOTS; e++) {
        ee_player *pe = player_at(e);
        if (e != ai && e != j && pe && !is_out(pe) && at_war(ai, e) && at_war(j, e)) return 1;
    }
    return 0;
}
// ... whether its trust in j still has its cause: one now, or the last no longer ago than its record's common_cause
// minutes (none looked for yet: regard_pass begins the count)
internal int cause_holds(int ai, int j) {
    uint32_t now = game_time(), last = g_cause_last[ai][j];
    if (!last || cause_shared(ai, j)) return 1;
    regard_params(ai);
    return now < last || (float)(now - last) < g_rg_par[ai].cause * 60000.0f;
}
// the minute's look (regard_pass, before the reading): the count begun, kept up or run out - a line in the log
internal void cause_pass(int ai, int j, uint32_t now) {
    if (!allied_both(ai, j)) { g_cause_last[ai][j] = 0, g_cause_gone[ai][j] = 0; return; }
    int tr = trusts(ai, j);   // (the count runs for every ally - diplo.c THE EXIT asks it too; the log's lines are the trust's)
    if (!g_cause_last[ai][j] || cause_shared(ai, j)) {
        if (g_cause_gone[ai][j] && tr && g_log)
            fprintf(g_log, "# regard: P%d at %.1f min: a common enemy with its ally P%d again - its trust counts\n", ai, now / 60000.0, j);
        g_cause_last[ai][j] = now ? now : 1, g_cause_gone[ai][j] = 0;
    } else if (!g_cause_gone[ai][j] && !cause_holds(ai, j)) {
        g_cause_gone[ai][j] = 1;
        if (tr && g_log) fprintf(g_log, "# regard: P%d at %.1f min: no common enemy with its ally P%d for %.0f min - its trust counts no longer "
                           "(opinion %.0f)\n", ai, now / 60000.0, j, (double)g_rg_par[ai].cause, g_opinion[ai][j]);
    }
}

// THE READING (diplo_tick, once a minute): AI ai's role for each other player still in, by its record's cell
internal void regard_pass(ee_player *pl, int ai, uint32_t now) {
    if (ai < 1 || ai > PLAYERS_MAX || !mod_ai(ai) || !pl) return;
    regard_params(ai);
    float mine = g_ws.power[ai];
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        ee_player *pj = player_at(j);
        if (j == ai || !pj) continue;
        if (is_out(pj) || !have_met(ai, j)) { memset(&g_regard[ai][j], 0, sizeof g_regard[ai][j]); continue; }   // (never met: no role - ai/contact.c)
        float theirs = g_ws.power[j], ratio = mine > 0 ? theirs / mine : theirs > 0 ? 100 : 1, op = g_opinion[ai][j];
        cause_pass(ai, j, now);
        int row = ratio >= g_rg_par[ai].stronger ? 0 : ratio <= g_rg_par[ai].weaker ? 2 : 1, tr = regard_trust(ai, j);
        int col = tr < 0 || op <= g_rg_par[ai].disliked * 100 ? 2 : tr > 0 || op >= g_rg_par[ai].liked * 100 ? 0 : 1;
        char e[48], name[32];
        snprintf(e, sizeof e, "regard.%s_%s", k_rg_row[row], k_rg_col[col]);
        int role = RG_NONE;
        if (persona_value(pl, pj, e, NULL, name, sizeof name) == 2)
            for (int k = 1; k < RG_N && !role; k++) role = strcmp(name, k_rg_key[k]) ? RG_NONE : k;
        if (!role && !(g_rg_par[ai].bad & (1u << (row * 3 + col)))) {
            g_rg_par[ai].bad |= (uint16_t)(1u << (row * 3 + col));
            if (g_log) fprintf(g_log, "# regard: P%d's %s is no role (roles.protector ... roles.prey)\n", ai, e);
        }
        struct regard *r = &g_regard[ai][j];
        r->ratio = ratio, r->trust = (int8_t)tr, r->row = (uint8_t)row, r->col = (uint8_t)col;
        if (!role) continue;
        int was = r->role;
        if (role == was) { r->pending = 0, r->held = 0; continue; }
        if (role != r->pending) r->pending = (uint8_t)role, r->held = 0;
        if (was && ++r->held < REGARD_HOLD) continue;
        r->role = (uint8_t)role, r->pending = 0, r->held = 0;
        if (g_log) fprintf(g_log, "# regard: P%d at %.1f min sees P%d as %s%s%s (%s %.2fx, trust %d, opinion %.0f)\n", ai, now / 60000.0, j,
                           k_rg_key[role], was ? ", was " : "", was ? k_rg_key[was] : "", k_rg_row[row], ratio, tr, op);
    }
}

// the inputs of AI ai's reading of j in words: "stronger, trusted" (numbers: "stronger (2.3x), trusted") - "" none
internal void regard_why(char *out, int cap, int ai, int j, int numbers) {
    out[0] = 0;
    if (ai < 1 || ai > PLAYERS_MAX || j < 1 || j > PLAYERS_MAX || !g_regard[ai][j].role) return;
    static const char *const rw[3] = { "rg_stronger", "rg_equal", "rg_weaker" };
    int tr = g_regard[ai][j].trust, lapsed = !tr && allied_both(ai, j) && trusts(ai, j) && !cause_holds(ai, j);
    char x[24] = "";
    if (numbers) snprintf(x, sizeof x, " (%.1fx)", g_regard[ai][j].ratio);
    snprintf(out, (size_t)cap, "%s%s%s%s", word(rw[g_regard[ai][j].row % 3]), x, tr || lapsed ? ", " : "",
             tr > 0 ? word("rg_trusted") : tr < 0 ? word("rg_distrusted") : lapsed ? word("rg_no_cause") : "");
}
// AI ai's role for j by its key ("ward"; "-" none): the log's
internal const char *regard_role_key(int ai, int j) {
    return ai >= 1 && ai <= PLAYERS_MAX && j >= 1 && j <= PLAYERS_MAX && g_regard[ai][j].role < RG_N && g_regard[ai][j].role ? k_rg_key[g_regard[ai][j].role] : "-";
}
// AI ai's role for j: its word ("" none)
internal const char *regard_word(int ai, int j) {
    return ai >= 1 && ai <= PLAYERS_MAX && j >= 1 && j <= PLAYERS_MAX && g_regard[ai][j].role < RG_N && g_regard[ai][j].role ? word(k_rg_word[g_regard[ai][j].role]) : "";
}
internal void regard_reset(void) {
    memset(g_regard, 0, sizeof g_regard);
    memset(g_rg_par, 0, sizeof g_rg_par);
    memset(g_cause_last, 0, sizeof g_cause_last);
    memset(g_cause_gone, 0, sizeof g_cause_gone);
}
// WHAT A ROLE MEANS FOR A DECISION: the personality's attitude record has a number per
// decision and role (attitude.betray_prey = 100%: how ready the AI is to turn on an ally it sees as prey - times its
// chance a minute, 0 never; attitude.ally_ward = 10%: what seeing them so adds to its will for peace and alliance with
// them, diplo.c regard_ally; attitude.yield_danger = 100%: how readily it gives in to one it sees so - the
// superiority that makes it capitulate divided by it, the strength a demand for vassalage is weighed by times it,
// 0 never, diplo.c capit_need and treaty.c; attitude.vassal_ward = 20%: what one it sees so is worth to it as its
// vassal - its answer to a capitulation with the tribute's worth, and above 0 it demands vassalage itself once it is
// attitude.demand_vassal times as strong, diplo.c capit_answer and demand_vassalage; attitude.attack_prey = 150%:
// what a building of an enemy it sees so counts as a target - where its force stands along its borders and which
// territory a push goes into, 0 no push of its own into their land, regard_attack and territories.c THE TARGETS BY
// ROLE; attitude.war_prey = 200%: how ready it is to end a peace with one it sees so - times the betrayal's chance
// a minute, 0 never, diplo.c PEACE BROKEN; a cell may be worked out with them, opinion ...). AI ai's for player j
// and decision `what` ("betray", "ally", "yield", "vassal", "attack", "war"): 1 and *v - 0 without a role for j
// yet, or a cell that is no number (told once a game per AI).
internal int regard_attitude(ee_player *pl, int ai, int j, const char *what, double *v) {
    *v = 0;
    if (ai < 1 || ai > PLAYERS_MAX || j < 1 || j > PLAYERS_MAX || !pl || !player_at(j)) return 0;
    int role = g_regard[ai][j].role;
    if (!role || role >= RG_N) return 0;
    char e[64];
    snprintf(e, sizeof e, "attitude.%s_%s", what, k_rg_key[role]);
    if (persona_value(pl, player_at(j), e, v, NULL, 0) == 1) return 1;
    *v = 0;
    if (!(g_rg_par[ai].bad_att & (1u << role))) {
        g_rg_par[ai].bad_att |= (uint16_t)(1u << role);
        if (g_log) fprintf(g_log, "# regard: P%d's %s is no number\n", ai, e);
    }
    return 0;
}
// what a building of enemy j counts as a target of AI ai's soldiers, in percent (territories.c THE TARGETS BY ROLE):
// its attitude.attack_<role> for j, 0 to RG_ATTACK_MAX - 100 without a role or a number
#define RG_ATTACK_MAX 300
internal int regard_attack(ee_player *pl, int ai, int j) {
    double a;
    if (!regard_attitude(pl, ai, j, "attack", &a)) return 100;
    return a <= 0 ? 0 : a >= RG_ATTACK_MAX / 100.0 ? RG_ATTACK_MAX : (int)(a * 100 + 0.5);
}
// the pipe: diplo why's line for AI ai's reading of j
internal void regard_dump(char *out, int ai, int j) {
    if (ai < 1 || ai > PLAYERS_MAX || j < 1 || j > PLAYERS_MAX) return;
    const struct regard *r = &g_regard[ai][j];
    REPLY("role: %s (%s %.2fx, %s, trust %d, opinion %.0f; borders stronger %.2f weaker %.2f liked %.0f disliked %.0f)",
          r->role < RG_N && r->role ? k_rg_key[r->role] : "-", k_rg_row[r->row % 3], r->ratio, k_rg_col[r->col % 3], r->trust,
          g_opinion[ai][j], g_rg_par[ai].stronger, g_rg_par[ai].weaker, g_rg_par[ai].liked * 100, g_rg_par[ai].disliked * 100);
    if (r->pending) REPLY(" - read as %s %d of %d minutes", k_rg_key[r->pending % RG_N], r->held, REGARD_HOLD);
    REPLY("\n");
    if (allied_both(ai, j) && trusts(ai, j))   // TRUST NEEDS A COMMON CAUSE
        REPLY("cause: %s (its trust outlasts one by %.0f min)\n", cause_shared(ai, j) ? "a common enemy, or lord and vassal" :
              cause_holds(ai, j) ? "none now - its trust still counts" : "none - its trust counts no longer", (double)g_rg_par[ai].cause);
    double b, al, y, va, at, wr;
    if (regard_attitude(player_at(ai), ai, j, "betray", &b) && regard_attitude(player_at(ai), ai, j, "ally", &al) &&
        regard_attitude(player_at(ai), ai, j, "yield", &y) && regard_attitude(player_at(ai), ai, j, "vassal", &va) &&
        regard_attitude(player_at(ai), ai, j, "attack", &at) && regard_attitude(player_at(ai), ai, j, "war", &wr))
        REPLY("attitude: betray %.0f%%, ally %+.0f, yield %.0f%%, vassal %+.0f, attack %.0f%%, war %.0f%%\n", b * 100, al * 100, y * 100, va * 100,
              at * 100, wr * 100);
}
// the pipe: diplo roles - each AI's role for each player (rows the AIs)
internal void regard_roles(char *out) {
    int n = nplayers() < PLAYER_SLOTS ? nplayers() : PLAYER_SLOTS;
    REPLY("how each AI (row) sees each player (column) - ai/regard.c\n      ");
    for (int j = 1; j < n; j++) REPLY(" P%-8d", j);
    REPLY("\n");
    for (int a = 1; a < n; a++) {
        if (!mod_ai(a)) continue;
        REPLY("  P%-3d", a);
        for (int j = 1; j < n; j++) REPLY(" %-9s", a == j ? "-" : g_regard[a][j].role < RG_N && g_regard[a][j].role ? k_rg_key[g_regard[a][j].role] : ".");
        REPLY("\n");
    }
}
