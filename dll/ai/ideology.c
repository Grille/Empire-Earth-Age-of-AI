// IDEOLOGIES (the player 2026-12-31: "what do you think on introduce idiologies or something like that? something to
// naturaly from aliances or conflicts over?"). An AI's opinion of a player came from what that player did to it alone;
// two that never dealt with each other stayed near 0, and alliances followed from strength and common enemies only. An
// ideology gives an AI an eye for what players do to OTHERS: order, freedom, faith, progress - its personality's
// `ideology` (none: it judges nothing). Whoever takes a vassal has the respect of the AIs of order and those of freedom
// against it. Only deeds count, as everywhere in the memory (ai/memory.c): there are no points for having the same one.
// A DEED (enum ideology_deed) is judged by every AI of the mod still in that has met both sides - they tell each other,
// so no more than having met is needed -, but for the two themselves, whose own kinds of the memory hold it: the number
// judge.<deed>_<ideology> of its personality (mod/computer.eeai; worked out with the doer as them, so an AI of order
// can think otherwise of a strong lord than of an equal who wants to lead as it does) goes into its opinion of the doer as
// the memory kind `ideals` (OP_IDEALS): its cap keeps it under what makes a friend by itself, a betrayal or a war weighs
// more; it fades. The same deed between the same two counts once in IDO_AGAIN_MS (small gifts, a war begun and ended),
// a trade once with whomever: computer players trade all the time.
// Where they come from: ideology_pass looks at what has changed since the last look - vassals, wars, peaces, kills,
// Wonders -, for humans and AIs alike however it came about; what leaves no such trace is told by where it happens:
// a threat, a gift, a trade, a vassal set free, a peace made between others (ai/treaty.c, ai/mediate.c, ai/supplies.c).
// What it holds against a player also counts where it looks for wars and partners (mod/computer.eeai quarrel: beside the land it
// wants): the opinion alone moved no alliance - the same pairs were allied 42% of the time with it and 41% without
// (6 games on a save, 2026-12-31). Those who hold something against the same player ally over it (seek_fellow there; the one
// asked counts it in its answer: diplo.c alliance_answer, attitude.shared_ideals).
// The diplomacy screen shows an AI's ideology and, among the reasons, the deed that weighs most (ideology_reason).
// Not with locked teams or in scenarios. Test: diplo ideology, diplo deed D X Y; "# ideology:" lines.
// Included by eeaimod.c after diplo.c; the deeds' names and what others call: memory.c.
#define IDO_AGAIN_MS 600000u
#define IDO_SERVICE_MS 900000u   // a vassal's service counts anew after each quarter of an hour
#define IDO_KILLS_MS 300000u     // the citizens killed are looked at over so long
enum { IDO_NONE, IDO_ORDER, IDO_FREEDOM, IDO_FAITH, IDO_PROGRESS, IDO_N };
internal const char *const k_ido_key[IDO_N] = { "", "order", "freedom", "faith", "progress" };
internal const char *const k_ido_word[IDO_N] = { "", "ido_order", "ido_freedom", "ido_faith", "ido_progress" };
internal const char *const k_deed_key[IDEED_N] = {
    "takes_vassal", "frees_vassal", "serves_lord", "rebels", "breaks_alliance", "breaks_peace", "stands_by_ally", "threatens",
    "helps_weaker", "trades", "makes_peace", "shows_mercy", "kills_citizens", "builds_wonder"
};
internal const char *const k_deed_word[IDEED_N] = {
    "ido_takes_vassal", "ido_frees_vassal", "ido_serves_lord", "ido_rebels", "ido_breaks_alliance", "ido_breaks_peace", "ido_stands_by_ally",
    "ido_threatens", "ido_helps_weaker", "ido_trades", "ido_makes_peace", "ido_shows_mercy", "ido_kills_citizens", "ido_builds_wonder"
};
// saved with the game: each AI's ideology; what the last look saw (seen: there was one) - each player's lord, the
// relations, the finished Wonders (the most it had), the citizens and soldiers killed -, and when each deed last counted
internal struct {
    uint8_t of[PLAYER_SLOTS], seen;
    uint8_t lord[PLAYER_SLOTS], wonders[PLAYER_SLOTS], rel[PLAYER_SLOTS][PLAYER_SLOTS];
    uint32_t serve_t[PLAYER_SLOTS], kills_t, kills[PLAYER_SLOTS][PLAYER_SLOTS][2];
    uint32_t at[PLAYER_SLOTS][PLAYER_SLOTS][IDEED_N];
} g_ido;
internal int wn_of(uint32_t side, int built);   // ai/wonders.c: the finished Wonders of a side
internal uint32_t g_ido_read[PLAYER_SLOTS];   // when each AI's was last read of its personality (not saved)

internal void ideology_new_game(void) {
    memset(&g_ido, 0, sizeof g_ido);
    memset(g_ido_read, 0, sizeof g_ido_read);
}
internal int ideology_of(int ai) { return ai > 0 && ai < PLAYER_SLOTS && g_ido.of[ai] < IDO_N ? g_ido.of[ai] : IDO_NONE; }
internal const char *ideology_key(int ai) { return k_ido_key[ideology_of(ai)]; }   // "order" ... ("" none)
internal const char *ideology_word(int ai) { return ideology_of(ai) ? word(k_ido_word[ideology_of(ai)]) : ""; }
// AI ai's ideology by its personality, once a minute (persona reload, a rule of its own that changes it)
internal void ideology_read(ee_player *pl, int ai, uint32_t now) {
    if (!mod_ai(ai) || (g_ido_read[ai] && now >= g_ido_read[ai] && now - g_ido_read[ai] < 60000)) return;
    g_ido_read[ai] = now ? now : 1;
    char name[32] = "";
    int was = g_ido.of[ai], is = IDO_NONE;
    if (persona_knows(pl, "ideology") && persona_value(pl, NULL, "ideology", NULL, name, sizeof name) == 2)
        for (int k = 1; k < IDO_N && !is; k++) is = strcmp(name, k_ido_key[k]) ? IDO_NONE : k;
    if (is == was) return;
    g_ido.of[ai] = (uint8_t)is;
    if (g_log) fprintf(g_log, "# ideology: P%d at %.1f min: %s%s%s\n", ai, now / 60000.0, is ? k_ido_key[is] : "none", was ? ", was " : "", k_ido_key[was]);
}
internal float ideology_shared(int a, int b, int vs) {
    float x = -g_mem.part[a][vs][OP_IDEALS], y = -g_mem.part[b][vs][OP_IDEALS];
    float s = x < y ? x : y;
    return ideology_of(a) && ideology_of(b) && s > 0 ? s : 0;
}
// player x has done `deed` to y (0: to nobody): every AI that knows both thinks of x by its ideology
internal void ideology_deed(enum ideology_deed deed, int x, int y) {
    uint32_t now = game_time();
    if (!g_ai_diplomacy || TEAMS_LOCKED || scenario_game() || deed < 0 || deed >= IDEED_N || x < 1 || x > PLAYERS_MAX || y < 0 || y > PLAYERS_MAX || x == y) return;
    ee_player *px = player_at(x);
    if (!px || is_out(px)) return;
    uint32_t *at = &g_ido.at[x][deed == DEED_TRADES ? 0 : y][deed];   // (trades are many: once, whoever with)
    if (*at && now >= *at && now - *at < IDO_AGAIN_MS) return;
    *at = now ? now : 1;
    char heard[400];
    int o = 0;
    heard[0] = 0;
    for (int ai = 1; ai < nplayers() && ai < PLAYER_SLOTS; ai++) {
        ee_player *pl = player_at(ai);
        if (ai == x || ai == y || !pl || !mod_ai(ai) || is_out(pl) || !ideology_of(ai) || !have_met(ai, x) || !have_met(ai, y)) continue;
        char e[64];
        double v = 0;
        snprintf(e, sizeof e, "judge.%s_%s", k_deed_key[deed], ideology_key(ai));
        if (persona_value(pl, px, e, &v, NULL, 0) != 1 || v == 0) continue;
        op_event(OP_IDEALS, ai, x, (float)v * 100, (int)deed << 8 | y);
        if (o < (int)sizeof heard - 40) o += snprintf(heard + o, sizeof heard - (size_t)o, " P%d (%s) %+.0f to %.0f", ai, ideology_key(ai), v * 100, g_opinion[ai][x]);
    }
    if (g_log) fprintf(g_log, "# ideology: at %.1f min P%d %s P%d:%s\n", now / 60000.0, x, k_deed_key[deed], y, o ? heard : " nobody judges it");
}
// a gift of player from's reached to: to a weaker one, and a tenth of what the giver had or more (what it can spare
// without noticing impresses nobody) - but its own vassal: who feeds the one that pays it is no friend of the weak
// (promised supplies every 10 minutes made up for taking the vassal, to the AIs of freedom above all)
internal void ideology_gift(int from, int to, const int *amount) {
    ee_player *pf = player_at(from);
    if (!pf || !player_at(to) || from == to || g_lord[to] == from || power_of(from) <= power_of(to)) return;
    double given = 0, left = 0;
    for (int r = 2; r < 7; r++) given += amount[r] > 0 ? amount[r] : 0, left += player_get_stock(pf, r);
    if (given > 0 && given * 10 >= given + left) ideology_deed(DEED_HELPS_WEAKER, from, to);
}
// whether x begins its war on y beside an ally: one that was at war with y before it
internal int ideology_beside(int x, int y) {
    for (int a = 1; a < nplayers() && a < PLAYER_SLOTS; a++)
        if (a != x && a != y && g_ido.rel[x][a] == REL_ALLIED && g_ido.rel[a][y] == REL_ENEMY && allied_with(x, a) && at_war(a, y)) return a;
    return 0;
}
// THE LOOK (each AI's tick, before reputation_pass: it uses g_justified up): what has changed since the last one
internal void ideology_pass(uint32_t now) {
    int n = nplayers() < PLAYER_SLOTS ? nplayers() : PLAYER_SLOTS, seen = g_ido.seen;
    if (!g_ai_diplomacy || !g_rel_two_sided || TEAMS_LOCKED || scenario_game()) { g_ido.seen = 0; return; }
    int in[PLAYER_SLOTS] = { 0 }, lord[PLAYER_SLOTS] = { 0 };
    for (int x = 1; x < n; x++) in[x] = player_at(x) && !is_out(player_at(x)), lord[x] = in[x] && is_vassal(x) ? g_lord[x] : 0;
    for (int x = 1; x < n && seen; x++) {
        if (!in[x]) continue;
        if (lord[x] && lord[x] != g_ido.lord[x]) {
            g_ido.serve_t[x] = now;
            ideology_deed(DEED_TAKES_VASSAL, lord[x], x);
        } else if (lord[x] && now - g_ido.serve_t[x] >= IDO_SERVICE_MS) {
            g_ido.serve_t[x] = now;
            ideology_deed(DEED_SERVES_LORD, x, lord[x]);
        }
        for (int y = 1; y < n; y++) {
            if (y == x || !in[y] || !have_met(x, y)) continue;
            int was = g_ido.rel[x][y], is = relation_of(x, y);
            if (is == REL_ENEMY && was != REL_ENEMY && war_begun_by(x, y) && !g_justified[x][y] && !lord[x]) {
                int beside = ideology_beside(x, y);
                if (g_ido.lord[x] == y) ideology_deed(DEED_REBELS, x, y);
                else if (was == REL_ALLIED) ideology_deed(DEED_BREAKS_ALLIANCE, x, y);
                else if (beside) ideology_deed(DEED_STANDS_BY_ALLY, x, beside);
                else ideology_deed(DEED_BREAKS_PEACE, x, y);
            }
            // peace given to one it was beating: a war with fighting, no vassal of either's made or following its lord
            if (was == REL_ENEMY && is != REL_ENEMY && !lord[x] && !lord[y] && !g_ido.lord[x] && !g_ido.lord[y]
                && kills_weighed(x, y) + kills_weighed(y, x) && power_of(x) >= 1.5f * power_of(y)) ideology_deed(DEED_SHOWS_MERCY, x, y);
        }
    }
    // more citizens killed than soldiers, and a tenth of those the player had
    int kills = !seen || now < g_ido.kills_t || now - g_ido.kills_t >= IDO_KILLS_MS;
    for (int x = 1; x < n && kills; x++)
        for (int y = 1; y < n; y++) {
            uint32_t k[KC_N], *was = g_ido.kills[x][y];
            if (x == y) continue;
            kills_by_class(x, y, k);
            uint32_t c = k[KC_CITIZENS] - was[0], s = k[KC_SOLDIERS] - was[1];
            if (seen && in[x] && in[y] && c > s && c * 10 >= c + (uint32_t)g_ws.citizens[y]) ideology_deed(DEED_KILLS_CITIZENS, x, y);
            was[0] = k[KC_CITIZENS], was[1] = k[KC_SOLDIERS];
        }
    if (kills) g_ido.kills_t = now;
    for (int x = 1; x < n; x++) {
        int w = wn_of((uint32_t)1 << x, 1);
        if (w > g_ido.wonders[x] && seen && in[x]) ideology_deed(DEED_BUILDS_WONDER, x, 0);
        if (w > g_ido.wonders[x]) g_ido.wonders[x] = (uint8_t)w;
        g_ido.lord[x] = (uint8_t)lord[x];
        if (!seen) g_ido.serve_t[x] = now;
        for (int y = 1; y < n; y++) g_ido.rel[x][y] = (uint8_t)(x == y ? REL_ALLIED : relation_of(x, y));
    }
    g_ido.seen = 1;
}
// what the kind `ideals` is called among AI ai's reasons for its opinion of j (v: its points now): "Freedom: took a
// vassal" - of the deeds its log still has the one that weighed most to that side, else its ideology alone
internal void ideology_reason(char *out, int cap, int ai, int j, float v) {
    int deed = -1;
    float most = 0;
    for (int i = 0; i < MEM_N; i++) {
        if (!g_mem.e[i].t || g_mem.e[i].kind != OP_IDEALS || g_mem.e[i].ai != ai || g_mem.e[i].j != j) continue;
        float p = v < 0 ? -g_mem.e[i].pts : g_mem.e[i].pts;
        if (p > most && g_mem.e[i].n >> 8 < IDEED_N) most = p, deed = g_mem.e[i].n >> 8;
    }
    const char *w = ideology_of(ai) ? ideology_word(ai) : word("mem_ideals");
    snprintf(out, (size_t)cap, "%s%s%s", w, deed >= 0 ? ": " : "", deed >= 0 ? word(k_deed_word[deed]) : "");
}
// diplo ideology: each AI's, and what it holds for or against the others by it
internal void ideology_dump(char *out) {
    for (int ai = 1; ai < nplayers() && ai < PLAYER_SLOTS; ai++) {
        if (!mod_ai(ai) || !player_at(ai)) continue;
        REPLY("P%d %s: %s;", ai, player_name(player_at(ai)), ideology_of(ai) ? ideology_key(ai) : "none");
        for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++)
            if (fabsf(g_mem.part[ai][j][OP_IDEALS]) >= 0.5f) REPLY(" P%d %+.0f", j, g_mem.part[ai][j][OP_IDEALS]);
        REPLY("\n");
    }
}
// diplo deed D X Y: player X has done D (takes_vassal ...) to Y, for the judges alone
internal void ideology_cmd(char *out, const char *name, int x, int y) {
    for (int d = 0; d < IDEED_N; d++)
        if (!strcmp(name, k_deed_key[d])) {
            if (x > 0 && x < PLAYER_SLOTS && y >= 0 && y < PLAYER_SLOTS) g_ido.at[x][d == DEED_TRADES ? 0 : y][d] = 0;
            ideology_deed((enum ideology_deed)d, x, y);
            ideology_dump(out);
            return;
        }
    REPLY("error: no such deed: %s (", name);
    for (int d = 0; d < IDEED_N; d++) REPLY("%s%s", d ? " " : "", k_deed_key[d]);
    REPLY(")\n");
}
