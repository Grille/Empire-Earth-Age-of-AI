// WHAT AN AI DOES OF ITS OWN ACCORD (the player 2026-12-20: "what do you think on giving the ai a small callback ...
// where with the help of functions like on_step() { if (foo) { me.declare_war(them) } } the ais behavior can be
// scripted?"; "maybe move it to on_second? on_minute could feel to slow to react to certain events"). Each AI's
// personality has a handler on_second(), run once a second (voice/persona.c persona_second); in it - as in any
// handler - the AI acts by four deeds, methods of me:
//   me.declare_war(p)      an ally: its alliance betrayed - war on p and all on its side (line betray); its lord: it
//                          rebels, the same; at peace with p: the peace broken, war on p alone (line break_peace)
//   me.threaten(p [, bluff])   a tribute or war (ai/treaty.c AN AI THREATENS: what it asks, the answer, what follows)
//   me.leave_alliance(p)   the alliance ended, the two at peace (line end_alliance)
//   me.demand_freedom(lord [, threat, bluff])   its lord asked to set it free, the two allied on - or else war (ai/treaty.c A
//                          VASSAL'S FREEDOM: the answer, what follows)
// WHETHER to is the personality's alone: the shipped rules (a weak ally betrayed, a peace broken, a pointless alliance
// left, a vassal's rebellion) are config/personalities/mod/computer.eeai's on_second, not C any more. What the mod keeps
// is what can't be done at all (deed_refused: teams locked, a scenario, a player not met, an offer between the two ...):
// there the method gives false and nothing happens.
// A deed is noted as it is asked for and carried out once the handler is through (the lines it says run handlers and
// expressions of their own): after on_second at once, from another handler at the AI's next update, within the second -
// one towards each player at a time. Towards the player at this PC with the language model deciding a betrayal and a
// rebellion are put to the model as before (llm_propose).
internal struct { uint32_t at[PLAYER_SLOTS]; uint8_t what[PLAYER_SLOTS][PLAYER_SLOTS]; } g_deeds;   // [ai]: on_second last run; [ai][j]: the deed asked for - saved

// why AI ai can't do this deed towards player j now (NULL: it can)
internal const char *deed_refused(int ai, int what, int j, uint32_t now) {
    ee_player *pl = ai > 0 && ai < PLAYER_SLOTS ? player_at(ai) : NULL, *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    if (!pl || !mod_ai(ai) || is_out(pl)) return "no AI of the mod's in the game";
    if (!pj || j == ai || is_out(pj)) return "no other player in the game";
    if (!g_ai_diplomacy || TEAMS_LOCKED || scenario_game()) return "no diplomacy in this game (a scenario, fixed teams, ai_diplomacy off)";
    if (!have_met(ai, j)) return "not met yet";
    int own_lord = g_lord[ai] == j;
    if (what == DEED_FREE || what == DEED_FREE_THREAT || what == DEED_FREE_BLUFF) {
        if (!own_lord || !is_vassal(ai)) return "not its vassal";
        return freedom_may(ai, now) ? freedom_wont(ai, what != DEED_FREE) : "it asked for its freedom lately";
    }
    if (is_vassal(ai) && !own_lord) return "a vassal: its lord decides";
    if (threat_open(ai, j) || (what == DEED_LEAVE && threat_open(j, ai))) return "a threat between the two stands";
    if (what == DEED_LEAVE) {
        if (!allied_with(ai, j)) return "not allied with it";
        return own_lord || g_lord[j] == ai ? "lord and vassal" : NULL;
    }
    if (stance_of(pl, j)) return "at war with it already";
    if (g_offer_t[ai][j] || g_offer_t[j][ai]) return "an offer stands between the two";
    if (what == DEED_WAR) return NULL;
    return threat_may(ai, j, now) ? threat_wont(ai, j) : "it threatened them lately";
}
// asked for by its personality (game_script/relations.c): 1 it will be done, 0 it can't be
internal int deed_ask(int ai, int what, int j) {
    if (deed_refused(ai, what, j, game_time()) || g_deeds.what[ai][j]) return 0;
    g_deeds.what[ai][j] = (uint8_t)what;
    return 1;
}
internal void deed_war(ee_player *pl, int ai, int j, uint32_t now) {
    if (g_lord[ai] == j) {
        if (llm_propose(ai, j, P_REBEL, 0, now)) return;   // the model decides (towards the local player)
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min rebels: loyalty %d, pride %d, opinion of its lord %.0f (of that its service "
                           "%.0f), power %.0f vs its lord's side %.0f, its %s\n", ai, now / 60000.0, trait(pl, T_LOYALTY), trait(pl, T_PRIDE),
                           g_opinion[ai][j], g_mem.part[ai][j][OP_SERVITUDE], power_of(ai), side_power(j, ai), regard_role_key(ai, j));
        rebel_now(pl, ai, now);
    } else if (allied_with(ai, j)) {
        if (llm_propose(ai, j, P_BETRAY, 0, now)) return;
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min betrays P%d (opinion %.0f, power %.0f vs %.0f, its %s)\n",
                           ai, now / 60000.0, j, g_opinion[ai][j], g_ws.power[ai], side_power(j, ai), regard_role_key(ai, j));
        betray_now(pl, ai, j, now);
    } else peace_break(pl, ai, j, now, 0);
}
internal void deeds_do(ee_player *pl, int ai, uint32_t now) {
    for (int j = 1; j < PLAYER_SLOTS; j++) {
        int what = g_deeds.what[ai][j];
        g_deeds.what[ai][j] = 0;
        if (!what || deed_refused(ai, what, j, now)) continue;   // (another deed of this second changed it)
        if (what == DEED_WAR) deed_war(pl, ai, j, now);
        else if (what == DEED_LEAVE) exit_now(pl, ai, j, now);
        else if (what >= DEED_FREE) freedom_make(ai, now, what != DEED_FREE, what == DEED_FREE_BLUFF, NULL);
        else threat_make(ai, j, now, what == DEED_BLUFF, NULL);
    }
}
// AI ai's update (diplo_tick): what its handlers asked for since the last, then its second
internal void deeds_tick(ee_player *pl, int ai, uint32_t now) {
    deeds_do(pl, ai, now);
    uint32_t last = g_deeds.at[ai], gone = now - last;
    if (last && now >= last && now / 1000 == last / 1000) return;   // (the updates come every 0.85 s or so: a second waited for since the last would make it every other one)
    g_deeds.at[ai] = now ? now : 1;
    int lead = strongest_enemy(pl, ai);
    // the time since the last run goes into its chances (chance(10%, 1min)): the updates' rhythm changes nothing
    persona_second(pl, lead ? player_at(lead) : NULL, !last || now < last || gone > 5000 ? 1.0 : gone / 1000.0);
    deeds_do(pl, ai, now);
}
internal void deeds_new_game(void) { memset(&g_deeds, 0, sizeof g_deeds); }
