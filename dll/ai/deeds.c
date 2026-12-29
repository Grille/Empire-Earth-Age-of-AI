// WHAT AN AI DOES OF ITS OWN ACCORD (the player 2026-12-20: "what do you think on giving the ai a small callback ...
// where with the help of functions like on_step() { if (foo) { me.declare_war(them) } } the ais behavior can be
// scripted?"; "maybe move it to on_second? on_minute could feel to slow to react to certain events"). Each AI's
// personality has a handler on_second(), run once a second (voice/persona.c persona_second); in it - as in any
// handler - the AI acts by deeds, methods of me:
//   me.declare_war(p)      an ally: its alliance betrayed - war on p and all on its side (line betray); its lord: it
//                          rebels, the same; at peace with p: the peace broken, war on p alone (line break_peace)
//   me.threaten(p [, bluff])   a tribute or war (ai/treaty.c AN AI THREATENS: what it asks, the answer, what follows)
//   me.scheme(p)           a war on p, at peace with me, prepared in secret first (ai/scheme.c THE SCHEME)
//   me.warn_of(p, q)       a human told of the army q gathers against them in secret (ai/scheme.c A FRIEND'S WARNING)
//   me.leave_alliance(p)   the alliance ended, the two at peace (line end_alliance)
//   me.demand_freedom(lord [, threat, bluff])   its lord asked to set it free, the two allied on - or else war (ai/treaty.c A
//                          VASSAL'S FREEDOM: the answer, what follows)
//   me.ask_supplies(lord)  its lord asked for what it can neither mine nor trade for (ai/supplies.c)
//   me.ask_mine(lord)      its lord asked for the right to work a mine of its (ai/mining.c)
//   me.offer_alliance(p, against)   an alliance against a common enemy, or against one it is still at peace with (diplo.c
//                          offer_alliance, AGAINST ONE AT PEACE: an AI answers at once, a human gets a standing offer)
//   me.demand_vassalage(p)  of an enemy (diplo.c AN AI DEMANDS VASSALAGE)
//   me.offer_peace(p)      to an enemy (ai/quiet.c AN AI OFFERS PEACE)
//   me.offer_protection(p)   to one at peace with it: p its vassal (ai/quiet.c PROTECTION OFFERED AT PEACE)
//   me.settle_war(p, q [, paid])   peace between p, who is losing, and q: for p's sake, or for a fee of p's (ai/mediate.c
//                          AN AI IN THE MIDDLE)
// WHETHER to is the personality's alone: the shipped rules (a weak ally betrayed, a peace broken, a pointless alliance
// left, a vassal's rebellion or freedom, an alliance against the strongest enemy, vassalage demanded of the beaten,
// peace where nobody fights, protection for a weaker friend, a peace between two others, war on the holder of Wonders about to win) are
// config/personalities/mod/computer.eeai's on_second, not C any more (until 2026-12-20 the last four were the minute's
// in diplo.c diplo_initiative: one of them a minute, in that order). What the mod keeps is what can't be done at all
// (deed_refused: teams locked, a scenario, a player not met, an offer between the two, the offers' clocks, an ally that
// can't stand them ...): there the method gives false and nothing happens.
// A deed is noted as it is asked for and carried out once the handler is through (the lines it says run handlers and
// expressions of their own): after on_second at once, from another handler at the AI's next update, within the second -
// one towards each player at a time. Towards the player at this PC with the language model deciding a betrayal and a
// rebellion are put to the model as before (llm_propose).
internal struct {   // [ai]: on_second last run; [ai][j]: the deed asked for, against whom (an alliance's) - saved
    uint32_t at[PLAYER_SLOTS];
    uint8_t what[PLAYER_SLOTS][PLAYER_SLOTS], vs[PLAYER_SLOTS][PLAYER_SLOTS];   // (vs: a peace's other side too)
} g_deeds;

// why AI ai can't offer j an alliance against vs now (NULL: it can)
internal const char *ally_refused(int ai, int j, int vs, uint32_t now) {
    static char why[96];
    ee_player *pl = player_at(ai), *pv = vs > 0 && vs < PLAYER_SLOTS ? player_at(vs) : NULL;
    if (!pv || vs == ai || vs == j || is_out(pv)) return "against no other player in the game";
    int calm = !stance_of(pl, vs);   // AGAINST ONE AT PEACE
    if (calm && same_side(ai, vs)) { snprintf(why, sizeof why, "on one side with P%d", vs); return why; }
    if (is_vassal(ai)) return "a vassal: its lord decides";
    if (allied_with(ai, j)) return "allied with it already";
    if (allied_with(j, vs) || (calm && same_side(j, vs))) { snprintf(why, sizeof why, "on P%d's side", vs); return why; }
    // not to one it declared war on lately: as long as its pride holds it from peace after another's declaration
    // (diplo.c peace_score; the player 2026-12-23: a rebel offered its lord an alliance in the second of its war)
    if (g_war_since[j][ai] && now - g_war_since[j][ai] < (uint32_t)trait(pl, T_PRIDE) * 3000u) return "it declared war on them lately";
    if (is_vanilla_idx(j)) return "the game's own computer player";
    if (is_vassal(j)) return "another's vassal";
    const char *w = quiet_between(ai, j);
    if (w) return w;
    if (g_offer_last[ai][j] && now - g_offer_last[ai][j] < quiet_gap(ai, j)) {
        snprintf(why, sizeof why, "its last offer to them under %u minutes ago", quiet_gap(ai, j) / 60000u);
        return why;
    }
    if (surrender_edge(ai, vs, j) > 1) { snprintf(why, sizeof why, "it would give in to P%d beside them too", vs); return why; }
    int veto = block_veto(ai, j, now, NULL);
    if (veto) { snprintf(why, sizeof why, "its ally P%d stands in the way", veto); return why; }
    return NULL;
}

// why AI ai can't do this deed towards player j now (NULL: it can) - vs: an alliance's enemy, whom a warning is of
internal const char *deed_refused(int ai, int what, int j, int vs, uint32_t now) {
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
    if (what == DEED_MINE) return !own_lord || !is_vassal(ai) ? "not its vassal" : mr_wont(ai);
    if (what == DEED_SUPPLIES) return !own_lord || !is_vassal(ai) ? "not its vassal" : supply_wont(ai);
    if (is_vassal(ai) && !own_lord) return "a vassal: its lord decides";
    if (lord_above(j, ai) && g_lord[j] != ai) return "its vassal's vassal: goes where its vassal goes";   // (diplo.c A VASSAL'S VASSAL)
    if (threat_open(ai, j) || ((what == DEED_LEAVE || what == DEED_PROTECT) && threat_open(j, ai))) return "a threat between the two stands";
    if (what == DEED_ALLY) return ally_refused(ai, j, vs, now);
    if (what == DEED_DEMAND) return demand_refused(ai, j, now);
    if (what == DEED_PEACE) return peace_offer_refused(ai, j, now);
    if (what == DEED_PROTECT) return sch_on(ai, j) ? "it schemes against them" : protect_refused(ai, j, now);
    if (what == DEED_ASK_PEACE || what == DEED_SELL_PEACE) return mediate_refused(ai, j, vs, what == DEED_SELL_PEACE, now);
    if (what == DEED_LEAVE) {
        if (!allied_with(ai, j)) return "not allied with it";
        return own_lord || g_lord[j] == ai ? "lord and vassal" : NULL;
    }
    if (what == DEED_WARN) return sch_warn_refused(ai, j, vs);
    if (stance_of(pl, j)) return "at war with it already";
    if (g_offer_t[ai][j] || g_offer_t[j][ai]) return "an offer stands between the two";
    if (what == DEED_WAR) return NULL;
    if (what == DEED_SCHEME) return sch_refused(ai, j, now);
    return threat_may(ai, j, now) ? threat_wont(ai, j) : "it threatened them lately";
}
// asked for by its personality (game_script/relations.c): 1 it will be done, 0 it can't be
internal int deed_ask(int ai, int what, int j, int vs) {
    if (deed_refused(ai, what, j, vs, game_time()) || g_deeds.what[ai][j] || say_waits(ai, j)) return 0;   // (the last one's words are being written)
    g_deeds.what[ai][j] = (uint8_t)what;
    g_deeds.vs[ai][j] = (uint8_t)vs;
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
internal void deed_do(ee_player *pl, int ai, int what, int j, int vs, uint32_t now) {
    if (what == DEED_WAR) deed_war(pl, ai, j, now);
    else if (what == DEED_SCHEME) sch_begin(pl, ai, j, now);
    else if (what == DEED_WARN) sch_warn(pl, ai, j, vs, now);
    else if (what == DEED_LEAVE) exit_now(pl, ai, j, now);
    else if (what == DEED_ALLY) { if (!stance_of(pl, vs) || !stance_of(pl, j) || !llm_propose(ai, j, P_ALLY, vs, now)) offer_alliance(ai, j, vs, now); }   // (the model decides: towards the local player, in a war)
    else if (what == DEED_DEMAND) demand_vassalage(ai, j, now);
    else if (what == DEED_PEACE) peace_propose(pl, ai, j, now);
    else if (what == DEED_PROTECT) protect_offer(pl, ai, j, now);
    else if (what == DEED_ASK_PEACE || what == DEED_SELL_PEACE) mediate_make(pl, ai, j, vs, what == DEED_SELL_PEACE, now);
    else if (what == DEED_SUPPLIES) supply_make(ai, now, NULL);
    else if (what == DEED_MINE) mr_make(ai, 0, now, NULL);
    else if (what >= DEED_FREE) freedom_make(ai, now, what != DEED_FREE, what == DEED_FREE_BLUFF, NULL);
    else threat_make(ai, j, now, what == DEED_BLUFF, NULL);
}
internal void deed_again(ee_player *pl, const int *arg, uint32_t now) {   // its words are here: does it still stand?
    int ai = pslot(player_get_index(pl));
    const char *no = deed_refused(ai, arg[0], arg[1], arg[2], now);
    if (!no) deed_do(pl, ai, arg[0], arg[1], arg[2], now);
    else if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min leaves a deed towards P%d undone, its words written: %s\n", ai, now / 60000.0, arg[1], no);
}
internal void deeds_do(ee_player *pl, int ai, uint32_t now) {
    for (int j = 1; j < PLAYER_SLOTS; j++) {
        int what = g_deeds.what[ai][j], vs = g_deeds.vs[ai][j];
        g_deeds.what[ai][j] = g_deeds.vs[ai][j] = 0;
        if (!what || deed_refused(ai, what, j, vs, now)) continue;   // (another deed of this second changed it)
        deed_do(pl, ai, what, j, vs, now);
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
