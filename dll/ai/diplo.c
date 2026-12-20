// AI DIPLOMACY. The game's AI has none: EECPDiplomacyManager (ctor 0x47AB80) is an empty class, so an AI never
// changes its stance. The game's stances are one-way (player +0x9E4 + i*4: 0 allied, 1 enemy towards player i): a
// player who declares war on an AI (EEMSetDiplomaticStance -> 0x52D5D7) is an enemy to the AI's units only in his own
// eyes - the AI stays allied, does not fight back, and its revenge reaction (0x46FFB7: attack + "Sie wollen ein
// Problem?") waits for an enemy stance that never comes. Outside scenarios the mod's relations are TWO-SIDED
// (game/neutral.c, 2026-12-12): war, neutral (peace) or allied, the same both ways - a declaration of war is the war of
// both at once (war_begun_by says who began it), peace and an alliance take both (a treaty: ai/treaty.c; an offer
// accepted: offer_accept); someone setting allied alone asks for it (treaty_requests). A scenario's stances stay one
// way, as below before. Included by eeaimod.c after persona.c.
//
// Stance changes: 0x52D5D7 thiscall(game state 0x918300, from, to, stance) - the call the stance message makes,
// with the team bookkeeping (0x530F24 / 0x52D27F). Locked teams: [0x918E9F] (the diplomacy screen then sends none).
//
// ANSWER WAR ([ai_base] answer_war, default 1): whoever declares war on an AI gets its answer 3-6 s later: the
// personality's line (they_declare_war, or they_betray after 2+ minutes of alliance), then the revenge reaction 0x46FFB7
// thiscall(combat manager player +0xB8C, declaring player): attack on his most attractive object (0x470FF5 ->
// 0x472427) - in a scenario (one-way stances) its own stance turned enemy first, with the stance line. Only changes
// during the game count (the first look takes the stances as they are).
//
// OPINION of every AI about every player (-100..100; ai/memory.c: what is left of what happened between them, each
// kind fading by the personality's memory record): starts at +20 for allies, -10 for enemies; war declared on it
// -40 (betrayal -60, x pride); tribute + value / (20 + 0.8 x (100 - greed)); each minute the other's kills of its
// enemies +0.2 and of its own -0.2 a unit (5 at most). Being allied or at war gives nothing by itself.
//
// PEACE: a treaty with peace in it (ai/treaty.c - also a player setting allied towards an AI at war with him, outside
// scenarios), decided by the same score (treaty_score); peace is the neutral stance, an alliance a step on top. In a
// scenario a player who turns allied towards an AI at war with him offers peace (peace = alliance there).
// 4-8 s later the AI decides (and then every 2 minutes while the offer stands, silently unless it accepts):
//   no peace within pride/20 minutes of his declaration; otherwise
//   score = opinion + 25 x log2(his power / own power) (at most +-40) + 0.4 x (50 - aggression) - 0.3 x (pride - 50)
//           + 15 if he fights the AI's strongest enemy        accept if score > 0.
//   The score is the personality's decide peace_score when it has one (persona.c; the shipped files: this formula
//   in mod/computer.eeai); the pride/20 minutes are the rule's.
// Power = sum of soldier hit points + 30 per building (scan every 10 s).
//
// AI INITIATIVE ([ai_base] ai_diplomacy, default 1; not in scenarios/campaigns, not with locked teams), per AI every
// 60 s from minute 10:
//   alliance: at war with a leader (power > 1.5 x own; decide seek_ally) - offer an alliance to another enemy of
//     the leader it is at war with, the one it likes best (opinion; decide ally_score; plus
//     its attitude.ally_<role> for the one, as its peace score) if above -20: an AI decides like a peace offer (+15 common enemy); a human gets the offer as a
//     line - the AI fights on and turns allied when the player does, whenever that is, as long as the leader is
//     still their common enemy (STANDING OFFERS below).
//   betrayal: allied for 10+ minutes with a player of under half its power, by how it sees the ally (ai/regard.c):
//     its personality's attitude.betray_<role> times the chance per minute (100 - loyalty) x aggression / 100000,
//     0 never - then war (betray line). Never the player it capitulated to.
//   a peace ended (PEACE BROKEN below, peace_break): at peace - neutral, not allied - for 10+
//     minutes with a player it sees in a role its attitude.war_<role> gives a share for: that share times the
//     betrayal's chance per minute - then war (line break_peace).
//     It may threaten first (ai/treaty.c AN AI THREATENS): a tribute - of one far weaker a share of its income - or
//     else war, kept unless a bluff.
//   before all of those, an ally that is allied with its enemy (ALLIES OF ENEMIES below): its opinion of the ally
//     sinks each minute; peace with that enemy when both want it for the ally's sake; else, after its patience, the
//     ultimatum - the ally leaves them, or the AI leaves the ally.
//   Threat: per AI and player, that player's soldiers within 20 tiles of the AI's base, summed over the 10-s scans
//   (x0.8 each scan: ~5 x the soldiers there now). An alliance is never offered to a player whose army is in the
//   AI's base (threat 10+) - the strongest player isn't always the one doing the damage.
//
// CAPITULATION (with ai_diplomacy, from minute 10, at most every 10 minutes per AI): when the writing is on the wall -
// the attacker (highest threat) has 5+ soldiers in its base and threat 15+, the AI has lost over 10% of its peak
// buildings, and the attacker's power is at least 1.5 + pride/20 - caution/50 times its own (Khan 5.0x, a cautious
// AI 2-3x) - it offers the attacker peace and tribute: 20% + caution/4 % + (100 - greed)/4 % of each resource
// (line capitulate, {tribute} = the total). A human accepts by turning allied: the AI turns allied too, pays (as
// far as its stock still has it), says they_accept_capitulation and never betrays the player. Until then it fights on -
// a white flag while the player decided let their army walk in unopposed - and the offer stands as long as the AI
// is still losing (the attacker's power at least 3/4 of the ratio that made it capitulate); once it holds its own
// again it is off (they_refuse_capitulation). An AI conqueror decides at once: peace score + the tribute's worth to it
// (as tribute) > 0. The ratio is divided by its personality's attitude.yield_<role> for
// the attacker (ai/regard.c: 150% - it gives in at two thirds of the superiority; 0 - never to one it sees so),
// never under CAPIT_MIN times its own power - and an AI conqueror decides by what one it sees so is worth to it as a
// vassal: attitude.vassal_<role> + the tribute's worth > 0 (capit_answer: that it is winning is no reason to refuse a
// vassal - by the peace score 2 of 22 capitulations were taken, 2026-12-14).
//
// WHOSE LAND ITS SOLDIERS GO AT is the military's (ai/territories.c THE TARGETS BY ROLE): each
// enemy's buildings count by the role it sees them in (attitude.attack_<role>) where its force stands and where a
// push goes.
//
// VASSALAGE DEMANDED (demand_vassalage): an AI asks it of an enemy itself - one it would have
// as a vassal for nothing (attitude.vassal_<role> above 0) once it is attitude.demand_vassal times as strong. Of a
// human it is a standing offer (below; kind 3): accepted, the human is its vassal - allied, "Your lord" on the
// screen, free again by declaring war on it (a betrayal like any). With it the AI asks a share of what they gather
// (attitude.demand_share; ai/treaty.c INCOME SHARES) - no vassal pays by itself.
//
// STANDING OFFERS: an offer to a human - a capitulation, the language model's peace, peace for an ally's sake,
// a demand to become its vassal (an alliance: OFFER_HUMAN_MS, below) -
// has no time limit: it tells the player the AI would take peace now, and the AI fights on until they accept it (the
// diplomacy screen's Accept, or their stance set allied: offer_accept - an alliance and a capitulation allied, a
// peace neutral), so waiting gains them nothing. It is off when its reason is gone (offer_off: the common enemy is no common enemy
// any more, an ally of the AI vetoes it, the AI holds its own again, the two have no ally in common any more) - a
// capitulation with they_refuse_capitulation, an alliance with the line of its reason (the player 2026-12-15, who had allied
// with Livia and read Brann's "Bore, Grille! Fine, then not!" for Brann's offer against her, 23 minutes old: "is the
// line ... meant that way?" - it was they_ignore_offer, the line of an offer left unanswered, for every reason): the
// player allied with the enemy it was against they_ally_with_enemy, the AI at peace with that enemy itself withdraw_offer
// (Hedda's "Not interested, Grille?" a minute after her offer, when she had allied with Livia herself - and it
// counted as an offer of hers he had ignored); the enemy out, the AI a vassal, an ally in the way: no line.
// And an alliance offer a human leaves unanswered for OFFER_HUMAN_MS is withdrawn with they_ignore_offer, counted as
// ignored (the player, told the above: "maybe the should say it to the human player too after a few minutes?
// rejecting i s possiblke now after all, so ignoring them is a choiﬂe" - the diplomacy screen's Reject). The system
// line does not say how long it waits (the player, the same day: "that the ai (or other human players) might
// withdraw their offers is an implicit detail the player should notice soon enough on their own").
// An offer to an AI is answered by its model within the talk; it runs out after OFFER_AI_MS (they_ignore_offer).
// A peace offered in a quiet war and protection offered at peace stand for a human in the same way (ai/quiet.c:
// g_offer_kind 4 and 5 - the second while the two are at peace, not at war), both withdrawn after OFFER_HUMAN_MS.
//
// PEACE ENDS ATTACKS: an attack keeps its target player from the launch. Whenever an AI's own stance towards a
// player turns allied (peace, alliance, capitulation) - or an attack group still marches on a non-enemy (attack.c
// route hook) - its attacks on that player are called off at the next safe point (diplo_safe_point).
//
// SITUATIONS (personality lines, persona.c): greeting, under attack (5+ enemy soldiers within 20 tiles of the
// base, when it starts), building lost, new age, an enemy a whole age ahead, winning / losing (power x2 / x0.5 against the
// strongest enemy), desperate (buildings under 40% of their peak), a player defeated (+0x467), tribute thanks.
//
// SURRENDER ([ai_base] surrender, default 1; not in scenarios/campaigns): an AI without citizens can't rebuild - instead
// of leaving its last buildings for the player to hunt down, it resigns: no citizens for 60 s and no way to train one
// (no Town Center/Capitol, or not enough to pay a citizen), or no citizens for 3 minutes at all - after THE LAST ATTACK
// (at peace with everyone: at once, and only when it can't train a citizen). It
// gives up to whoever destroyed the most of it in the last 20 minutes (else its strongest enemy) - not to whoever
// happens to be at war with it. Beyond saving (no citizens and no way to train one) it doesn't capitulate either,
// and in a block split it resigns rather than take a side: Hedda, a shell since 118.8 min, capitulated to the
// player at 119.8 (in the very check where she would have resigned - the white flag left her no enemy), sided with
// him against her old ally Brann at 122.8 and surrendered to Brann at 122.9, who mocked her. The game's own resign (EEMResign::vf10 0x4BB906):
// 0x52E2B7 thiscall(game state, 0, index) - out (+0x467), its units removed (0x530C2F) - and 0x55BCEA
// thiscall(player, 2) - lost, "<name> wurde besiegt" for the others. Removing units inside the AI's own update
// would pull them from under its caller, so the resign waits for the next safe point between simulation steps
// (control.c hook_sim_receive).
#define GAME_STATE    (game_state())
#define TEAMS_LOCKED  (*teams_locked_var())
internal int g_answer_war = 1, g_ai_diplomacy = 1;
#define OFFER_AI_MS 120000u   // an offer to an AI (its model answers in the talk): off unanswered after 2 minutes
#define OFFER_HUMAN_MS 300000u   // an alliance offer to a human: withdrawn unanswered after 5 minutes (STANDING OFFERS)
internal int g_diplo_seen[PLAYER_SLOTS];
internal int g_diplo_prev[PLAYER_SLOTS][PLAYER_SLOTS];        // [ai][j]: player j's stance towards the AI at the last look
internal uint32_t g_diplo_due[PLAYER_SLOTS][PLAYER_SLOTS];    // [ai][j]: answer war at this time (0 = nothing pending)
internal uint32_t g_war_since[PLAYER_SLOTS][PLAYER_SLOTS];    // [ai][j]: when j declared war on the AI
internal uint32_t g_ally_since[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: allied (both ways) since
internal uint32_t g_peace_due[PLAYER_SLOTS][PLAYER_SLOTS];    // [ai][j]: decide j's peace offer at this time
internal int g_peace_refused[PLAYER_SLOTS][PLAYER_SLOTS];
internal uint32_t g_offer_t[PLAYER_SLOTS][PLAYER_SLOTS];      // [ai][j]: AI's offer to j stands since (0 none) - STANDING OFFERS
internal uint32_t g_offer_last[PLAYER_SLOTS][PLAYER_SLOTS];
internal int g_offer_ignored[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: alliance offers j left unanswered until they were off, in a row (next offer 10/20/40 min later)
internal uint8_t g_war_betrayal[PLAYER_SLOTS][PLAYER_SLOTS];  // [ai][j]: the pending answer is to a betrayal
internal unsigned g_diplo_answers[PLAYER_SLOTS];
internal float g_pressure[PLAYER_SLOTS][PLAYER_SLOTS];        // [ai][j]: j's soldiers near the AI's base, summed over scans (x0.8 per 10 s)
internal uint8_t g_offer_kind[PLAYER_SLOTS][PLAYER_SLOTS];    // [ai][j]: the pending offer is 0 an alliance (or peace), 1 a capitulation, 2 block peace, 3 its demand that j become its vassal, 4 its peace in a quiet war, 5 its protection at peace (ai/quiet.c)
internal uint8_t g_offer_vs[PLAYER_SLOTS][PLAYER_SLOTS];      // [ai][j]: whom its pending alliance offer to j is against (0: no one - peace)
internal int g_promise[PLAYER_SLOTS][7];            // [ai]: resources offered with a capitulation (food..iron = 2..6)
internal uint8_t g_victory_told_by[PLAYER_SLOTS];   // [lord]: victory over vassals told (below the tribute hook)
internal int g_victory_off, g_victory_claimed;   // auto_victory=0: the mod cleared the end byte / the player ended the game
internal void victory_hint(ee_player *pl, int ai);
internal uint32_t g_capit_last[PLAYER_SLOTS];       // [ai]: last capitulation offer (one per 10 minutes)
internal uint32_t g_demand_last[PLAYER_SLOTS][PLAYER_SLOTS];  // [ai][j]: AI ai's last demand that j become its vassal (one per DEMAND_MS)
internal uint32_t g_peace_since[PLAYER_SLOTS][PLAYER_SLOTS];  // [ai][j]: AI ai at peace with j (neutral both ways) since, as its minute's look found it (0: not) - PEACE BROKEN
internal int g_lord[PLAYER_SLOTS];                  // [ai]: the player it capitulated to (0 none) - never betrayed
internal uint32_t g_lord_since[PLAYER_SLOTS];       // [ai]: its capitulation was accepted at (reputation)
internal uint8_t g_justified[PLAYER_SLOTS][PLAYER_SLOTS];     // [x][y]: x's coming war on y is its side in a block split (reputation)
internal int g_own_prev[PLAYER_SLOTS][PLAYER_SLOTS];          // [ai][j]: the AI's own stance towards j at the last look

// world scan (every 10 s): power, soldiers, buildings per player; enemy soldiers near each AI base
internal struct {
    uint32_t t;
    float power[PLAYER_SLOTS];
    int soldiers[PLAYER_SLOTS], buildings[PLAYER_SLOTS], peak[PLAYER_SLOTS], close[PLAYER_SLOTS], epoch[PLAYER_SLOTS], out[PLAYER_SLOTS], citizens[PLAYER_SLOTS], centers[PLAYER_SLOTS];
    int towers[PLAYER_SLOTS], walls[PLAYER_SLOTS];   // standing towers, wall pieces (the AI voice: "your walls")
    int close_by[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: j's soldiers within 20 tiles of the AI's base
    int bx[PLAYER_SLOTS], by[PLAYER_SLOTS];
} g_ws;
// the same scan's units and buildings by type (X.count): not saved with the game - g_ws_types_t != g_ws.t after a load,
// so the first scan runs at once
internal uint16_t g_ws_types[PLAYER_SLOTS][G_TYPES_N];
internal uint32_t g_ws_types_t;

internal int pidx(void *p) { return (int)(pslot(player_get_index(p))); }
internal int scenario_game(void) { return g_is_scenario != 0; }

// the mod's own change of stance: both ways (TWO-SIDED RELATIONS - in a scenario too: the mod's AIs and scripts
// change pairs), war begun by `from`
internal void set_stance(int from, int to, int s) {
    if (s) relation_war(from, to);
    else relation_pair(from, to, REL_ALLIED);
}

// HISTORY for the texts' values (x_member below): the pairs' stances over time, betrayals, refusals, tributes - every
// 10 s (world scan) and where they happen; saved with the game (persist.c)
internal struct {
    int8_t stance[PLAYER_SLOTS][PLAYER_SLOTS];       // [x][y]: x's stance towards y at the last look (-1: not seen yet)
    uint32_t since[PLAYER_SLOTS][PLAYER_SLOTS];      // [x][y] = [y][x]: the pair's state - war, alliance or neither - since (game time)
    uint32_t war[PLAYER_SLOTS][PLAYER_SLOTS];        // [x][y] = [y][x]: their war since (0: none) - from both enemies until both allied again
    uint16_t betrayals[PLAYER_SLOTS][PLAYER_SLOTS];  // [x][y]: x turned on y while they were allied
    uint16_t refused[PLAYER_SLOTS][PLAYER_SLOTS];    // [x][y]: x refused y's offers of peace or alliance
    uint32_t tribute[PLAYER_SLOTS][PLAYER_SLOTS];    // [x][y]: resources x paid y
    uint8_t neutral[PLAYER_SLOTS][PLAYER_SLOTS];     // [x][y] = [y][x]: the pair was neutral at the last look (peace: a war after it is no betrayal)
} g_hist;
// the same events with their time, for a window in the texts (them.tribute(me, 15): the last 15 minutes) - the last
// HLOG_N of them (rare: tributes, refusals, betrayals), saved with the game
#define HLOG_N 256
enum { HE_TRIBUTE = 1, HE_REFUSED, HE_BETRAYAL };
internal struct { struct { uint32_t t, n; uint8_t kind, a, b, pad; } e[HLOG_N]; uint32_t next; } g_hlog;
internal void hlog_add(int kind, int a, int b, uint32_t n) {
    uint32_t i = g_hlog.next++ % HLOG_N, now = game_time();
    g_hlog.e[i].t = now ? now : 1;
    g_hlog.e[i].n = n;
    g_hlog.e[i].kind = (uint8_t)kind;
    g_hlog.e[i].a = (uint8_t)a;
    g_hlog.e[i].b = (uint8_t)b;
}
internal uint32_t hlog_sum(int kind, int a, int b, uint32_t since) {   // a's events towards b from game time since on
    uint32_t r = 0;
    for (int i = 0; i < HLOG_N; i++)
        if (g_hlog.e[i].kind == kind && g_hlog.e[i].a == a && g_hlog.e[i].b == b && g_hlog.e[i].t >= since) r += g_hlog.e[i].n;
    return r;
}
// THE EVENT A LINE IS ABOUT is not counted in it: in they_betray them.betrayals(me) counts the betrayals before this one,
// in they_send_tribute / they_send_small_tribute them.tribute(me) the tributes before this one - whenever the history counted it.
// Set by the caller around persona_say: a's events of this kind towards b from game time t on are left out (x_relation)
internal struct { int kind, a, b; uint32_t t; } g_tell;
internal void tell_event(int kind, int a, int b, uint32_t t) { g_tell.kind = t ? kind : 0; g_tell.a = a; g_tell.b = b; g_tell.t = t; }
internal uint32_t g_betrayal_t[PLAYER_SLOTS][PLAYER_SLOTS];   // [x][y]: game time of x's last betrayal of y the history counted (its hlog entry; not saved)
// WHAT A HUMAN PRESUMABLY THINKS of an AI - a guess for the texts (them.opinion(me) when them is a human), from what
// the AI did to them: war (-40, a betrayal -60), peace (+10), tribute, a refused offer, their losses, slow drift as an
// AI of middling traits (allied up, at war down, a grudge fading). Never read by the AI's decisions (the blocks read
// g_opinion of every member, a human's 0: neutral). Saved with the game.
internal struct {
    float op[PLAYER_SLOTS][PLAYER_SLOTS];       // [h][ai]: -100..100
    uint32_t seen[PLAYER_SLOTS][PLAYER_SLOTS];  // [ai][h]: h's soldiers, citizens and buildings ai destroyed, counted so far
    uint8_t set[PLAYER_SLOTS][PLAYER_SLOTS];    // [h][ai]: started (as an AI starts: enemy -10, ally 20)
} g_hum;
// an AI the mod's diplomacy decides for: not a vanilla player (game/players.c is_vanilla - the game's own AI, which the
// diplomacy treats as it treats a human: it never answers, the mod never acts for it, and no AI of the mod's offers it
// an alliance or capitulates to it - the game's AI does no diplomacy)
internal int mod_ai(int i) { return i > 0 && i < PLAYER_SLOTS && g_players[i] && !is_vanilla_idx(i); }
internal int hum_pair(int h, int ai) {   // h a human, ai an AI
    return h > 0 && h < PLAYER_SLOTS && ai > 0 && ai < PLAYER_SLOTS && h != ai && !g_players[h] && g_players[ai] && player_at(h);
}
internal void hum_op_add(int h, int ai, float d) {
    if (!hum_pair(h, ai)) return;
    float v = g_hum.op[h][ai] + d;
    g_hum.op[h][ai] = v < -100 ? -100 : v > 100 ? 100 : v;
    if (g_log && (d >= 5 || d <= -5))   // the events, not the drift: for tuning
        fprintf(g_log, "# diplomacy: P%d (human) presumably thinks of P%d %+.0f -> %.0f\n", h, ai, d, g_hum.op[h][ai]);
}
// ai's stance towards human h changed (hist_scan): war - a betrayal when their alliance had held (2 minutes, as the
// AI judges it), little when h is hostile too (an answer: h started it) - or peace
internal void hum_turned(int ai, int h, int hostile, int held, int h_hostile) {
    if (hostile) hum_op_add(h, ai, h_hostile ? -10.0f : held ? -60.0f : -40.0f);
    else hum_op_add(h, ai, 10.0f);
}
internal void hist_reset(void) {
    memset(&g_hist, 0, sizeof g_hist);
    memset(g_hist.stance, 0xFF, sizeof g_hist.stance);
    memset(&g_hlog, 0, sizeof g_hlog);
    memset(&g_hum, 0, sizeof g_hum);
}
internal void hist_tribute(int from, int to, int total) {
    if (from < 0 || from >= PLAYER_SLOTS || to < 0 || to >= PLAYER_SLOTS || from == to || total <= 0) return;
    g_hist.tribute[from][to] += (uint32_t)total;
    hlog_add(HE_TRIBUTE, from, to, (uint32_t)total);
    hum_op_add(to, from, (float)total / 60.0f);   // an AI's tribute to a human: as to an AI of middling greed
}
internal void hist_refused(int x, int y) {
    if (x < 0 || x >= PLAYER_SLOTS || y < 0 || y >= PLAYER_SLOTS || g_hist.refused[x][y] >= 60000) return;
    g_hist.refused[x][y]++;
    hlog_add(HE_REFUSED, x, y, 1);
    hum_op_add(y, x, -5.0f);   // an AI refused a human's offer
}
internal void hist_scan(uint32_t now) {
    for (int x = 1; x < nplayers(); x++)
        for (int y = x + 1; y < nplayers(); y++) {
            void *px = player_at(x), *py = player_at(y);
            if (!px || !py) continue;
            int sx = stance_of(px, y) != 0, sy = stance_of(py, x) != 0, ox = g_hist.stance[x][y], oy = g_hist.stance[y][x];
            int nt = !sx && !sy && (neutral_of(x, y) || neutral_of(y, x)), ont = g_hist.neutral[x][y];
            int state = sx && sy ? 2 : nt ? 3 : !sx && !sy ? 1 : 0;
            uint32_t t = now < 15000 ? 1 : now;
            // a human's guess starts as an AI's opinion does, once the AI is there - and again while the game sets
            // up its stances (the first 15 s: teams, a test's alliances are no events)
            if (hum_pair(x, y) && (!g_hum.set[x][y] || now < 15000)) { g_hum.set[x][y] = 1; g_hum.op[x][y] = sx ? -10.0f : 20.0f; }
            if (hum_pair(y, x) && (!g_hum.set[y][x] || now < 15000)) { g_hum.set[y][x] = 1; g_hum.op[y][x] = sy ? -10.0f : 20.0f; }
            if (ox < 0 || oy < 0) g_hist.since[x][y] = g_hist.since[y][x] = now < 15000 ? 0 : now;   // first seen
            else {
                // a betrayal: an alliance that had held 2 minutes (as the AI judges one - a peace broken at once is war;
                // a neutral pair's peace is no alliance)
                int held = !ox && !oy && !ont && now - g_hist.since[x][y] >= 120000;
                // both turned at once (TWO-SIDED RELATIONS): the war's record says who began it - the other answers
                int both = sx && sy && !ox && !oy, first = !both ? 0 : war_begun_by(x, y) ? x : war_begun_by(y, x) ? y : 0;
                if (sx != ox && now >= 15000) hum_turned(x, y, sx, held, both ? first != x : sy);   // an AI's turn towards a human
                if (sy != oy && now >= 15000) hum_turned(y, x, sy, held, both ? first != y : sx);
                if (held && sx && first != y) { g_hist.betrayals[x][y]++; hlog_add(HE_BETRAYAL, x, y, 1); g_betrayal_t[x][y] = game_time(); }   // allied, and x turned
                if (held && sy && first != x) { g_hist.betrayals[y][x]++; hlog_add(HE_BETRAYAL, y, x, 1); g_betrayal_t[y][x] = game_time(); }
                int old = ox && oy ? 2 : ont ? 3 : !ox && !oy ? 1 : 0;
                if (old != state) g_hist.since[x][y] = g_hist.since[y][x] = now;
            }
            // a war lasts until both are allied or neutral again: a peace offer (one side allied, in a scenario) doesn't end it
            if (state == 2 && !g_hist.war[x][y]) g_hist.war[x][y] = g_hist.war[y][x] = t;
            else if (state == 1 || state == 3) g_hist.war[x][y] = g_hist.war[y][x] = 0;
            g_hist.stance[x][y] = (int8_t)sx;
            g_hist.stance[y][x] = (int8_t)sy;
            g_hist.neutral[x][y] = g_hist.neutral[y][x] = (uint8_t)nt;
        }
}
internal void ws_unit(ee_unit *u, void *ctx) {
    (void)ctx;
    ee_player *owner = unit_get_owner(u);
    if (!owner || !unit_alive(u)) return;
    int o = pidx(owner);
    if (o == 0) return;   // nature (wild animals): hostile to everyone, not an attack
    ee_unit_type *td = unit_get_type_data(u);
    int fam = unit_type_get_class_id(td), type = unit_type_get_id(td);
    if ((unsigned)type < G_TYPES_N) g_ws_types[o][type]++;
    if (is_citizen_type(type)) { g_ws.citizens[o]++; return; }
    if (type == UT(B_TOWN_CENTER) || type == UT(B_CAPITOL)) g_ws.centers[o]++;   // where citizens are trained
    if (is_tower_type(type)) g_ws.towers[o]++;
    else if (is_wall(type)) g_ws.walls[o]++;
    if (class_is_building(fam)) { g_ws.buildings[o]++; g_ws.power[o] += 30; return; }
    if (!is_soldier(td)) return;
    g_ws.soldiers[o]++;
    g_ws.power[o] += (float)unit_get_hp(u);
    int x = unit_get_x(u), y = unit_get_y(u);
    for (int a = 1; a < PLAYER_SLOTS; a++) {
        void *pa = g_players[a];
        if (!pa || a == o || g_ws.bx[a] == -10000 || !stance_of(pa, o)) continue;
        if (ivec2_dist2(iv2(x, y), iv2(g_ws.bx[a], g_ws.by[a])) <= 400) { g_ws.close[a]++; g_ws.close_by[a][o]++; }
    }
}
internal void world_scan(uint32_t now) {
    if (g_ws.t && now - g_ws.t < 10000 && g_ws_types_t == g_ws.t) return;
    unit_types_load();   // the game's data is there: the identifiers and kinds (and the files' unit. names checked)
    g_ws.t = g_ws_types_t = now ? now : 1;
    memset(g_ws_types, 0, sizeof g_ws_types);
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        g_ws.power[i] = 0; g_ws.soldiers[i] = g_ws.buildings[i] = g_ws.close[i] = g_ws.citizens[i] = g_ws.centers[i] = 0;
        g_ws.towers[i] = g_ws.walls[i] = 0;
        g_ws.bx[i] = -10000;
        void *cm = g_players[i] ? player_get_civ_mgr(g_players[i]) : NULL;
        ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
        if (build_mgr_has_base(bm)) { g_ws.bx[i] = build_mgr_get_base_x(bm); g_ws.by[i] = build_mgr_get_base_y(bm); }
    }
    memset(g_ws.close_by, 0, sizeof g_ws.close_by);
    grid_each(ws_unit, NULL);
    for (int a = 0; a < PLAYER_SLOTS; a++)
        for (int j = 0; j < PLAYER_SLOTS; j++) g_pressure[a][j] = g_pressure[a][j] * 0.8f + (float)g_ws.close_by[a][j];
    for (int i = 1; i < nplayers(); i++) {
        void *p = player_at(i);
        if (!p) continue;
        if (g_ws.buildings[i] > g_ws.peak[i]) g_ws.peak[i] = g_ws.buildings[i];
        g_ws.epoch[i] = current_epoch(p);
    }
    hist_scan(now);
}
internal int base_threatened(unsigned idx) {   // econ.c: enemy soldiers in its base (pressure as for capitulation)
    ee_player *pl = player_at((int)pslot(idx));
    for (int j = 1; pl && j < nplayers(); j++)
        if (j != (int)idx && g_pressure[pslot(idx)][j] >= 10 && stance_of(pl, j)) return 1;
    return 0;
}
internal float power_of(int i) { return g_ws.power[i] > 1.0f ? g_ws.power[i] : 1.0f; }

// KILLS BY PAIR: the game keeps only totals per player (statistics, player +0x4A8: 3 units killed, 2 buildings
// destroyed). They are counted in EEUnit::vf28 (0x6172BC, damage) when a unit drops to 0 hit points: at 0x617780 call
// 0x55DBCF thiscall(attacker's player +0x4A8, 3 or 2, 1), the dead unit in ESI (owner +0x18) - not for nature's units
// or one's own. Here also by pair: g_kills[killer][victim][kind] (kill_kind: army, buildings, civilian, airforce,
// marine - by the class at type data +0x4B4, dbobjects.dat) for the whole game, and the same per
// game minute in a ring of KILLS_RING buckets (g_kills_min_t: the minute each holds) for the recent fighting - the
// last KILLS_RECENT_MIN minutes, for the AI. The texts' kills count by type (the kill log, g_kl); all
// saved with the game.
#define KILLS_RECENT_MIN 20
#define KILLS_RING KILLS_RECENT_MIN
enum { K_ARMY, K_BUILDINGS, K_CIVIL, K_AIR, K_NAVY, K_N };
#define K_MILITARY(k) ((k)[K_ARMY] + (k)[K_AIR] + (k)[K_NAVY])
// the class +0x4B4: 6 citizens (and the engineer), 22 fishing boats; 3 aircraft, 7 helicopters and balloons, 17
// transport helicopters; 4 ships, 10 submarines, 18 transports, 21 carriers; the rest on land - priests, heroes, siege
internal int kill_kind(ee_unit_type *td) {
    int c = td ? unit_type_get_class_id(td) : 5;
    if (c == 6 || c == 22 || (td && is_citizen_type(unit_type_get_id(td)))) return K_CIVIL;
    if (c == 3 || c == 7 || c == 17) return K_AIR;
    if (c == 4 || c == 10 || c == 18 || c == 21) return K_NAVY;
    return K_ARMY;
}
internal uint32_t g_kills[PLAYER_SLOTS][PLAYER_SLOTS][K_N];
internal uint16_t g_kills_min[KILLS_RING][PLAYER_SLOTS][PLAYER_SLOTS][K_N];
internal uint32_t g_kills_min_t[KILLS_RING];   // game minute + 1 the bucket holds (0 empty)
internal uint32_t g_nv_boat_kills[PLAYER_SLOTS][PLAYER_SLOTS];     // [killer][victim]: fishing boats (CLS_NAVAL_CITIZEN) - navy.c's log, reset there
internal uint16_t g_nv_lost_type[PLAYER_SLOTS][G_TYPES_N], g_nv_sunk_type[PLAYER_SLOTS][G_TYPES_N];   // navy (K_NAVY) by type: [victim] / [killer] - navy.c's log
internal void kills_recent(int k, int v, uint32_t out[K_N]) {   // k's kills of v in the last KILLS_RECENT_MIN minutes (whole)
    uint32_t m = game_time() / 60000u + 1;
    for (int c = 0; c < K_N; c++) out[c] = 0;
    for (int b = 0; b < KILLS_RING; b++)
        if (g_kills_min_t[b] && g_kills_min_t[b] + KILLS_RECENT_MIN > m)
            for (int c = 0; c < K_N; c++) out[c] += g_kills_min[b][k][v][c];
}
// THE KILL LOG, for the texts' kills (a filter of types, any window): per pair, killer and victim, the totals by type
// for the whole game and a log in the order of the game's minutes, {minute, type, count} - one entry a minute and
// type, so a window walks back from the end over its own minutes' entries only, however long the game. Units and
// buildings alike: which ones a line counts is its filter's (mod/units.eeai: units, buildings ...). A pair's room
// comes with its first kill; saved as a block of its own (kill_log_save). The types' numbers are those of the game's
// loaded data, as in the filters (unitnames.c).
struct kl_entry { uint16_t min, type, n; };
_Static_assert(sizeof(struct kl_entry) == 6, "the saved log's entries are 6 bytes");
internal struct kl_pair { uint32_t *total; struct kl_entry *e; uint32_t n, cap; } g_kl[PLAYER_SLOTS][PLAYER_SLOTS];   // total[type]
internal void kl_add(int k, int v, int type, int d) {
    struct kl_pair *p = &g_kl[pslot(k)][pslot(v)];
    if ((unsigned)type >= G_TYPES_N || d <= 0) return;
    if (!p->total && !(p->total = calloc(G_TYPES_N, sizeof *p->total))) return;
    p->total[type] += (uint32_t)d;
    uint32_t m = game_time() / 60000u;
    if (m > 0xFFFF) m = 0xFFFF;
    for (uint32_t i = p->n; i-- && p->e[i].min == m; )   // this minute's entries are the last ones
        if (p->e[i].type == type && p->e[i].n + d <= 0xFFFF) { p->e[i].n = (uint16_t)(p->e[i].n + d); return; }
    if (p->n == p->cap) {
        uint32_t cap = p->cap ? p->cap * 2 : 64;
        struct kl_entry *e = realloc(p->e, cap * sizeof *e);
        if (!e) return;
        p->e = e;
        p->cap = cap;
    }
    p->e[p->n++] = (struct kl_entry){ (uint16_t)m, (uint16_t)type, (uint16_t)d };
}
// k's units and buildings of v destroyed, of the types in sel (NULL: all) - in the last win minutes (whole, the
// current one counts), win 0: the whole game
internal uint32_t kl_count(int k, int v, const unsigned char *sel, double win) {
    const struct kl_pair *p = &g_kl[pslot(k)][pslot(v)];
    uint32_t r = 0;
    if (!p->total) return 0;
    if (!(win > 0)) {
        for (int t = 0; t < G_TYPES_N; t++) if (!sel || sel[t]) r += p->total[t];
        return r;
    }
    long w = win >= 65536 ? 65536 : (long)(win + 0.999), from = (long)(game_time() / 60000u) - (w < 1 ? 1 : w);
    for (uint32_t i = p->n; i-- && (long)p->e[i].min > from; )
        if (!sel || sel[p->e[i].type]) r += p->e[i].n;
    return r;
}
internal void kl_reset(void) {
    for (int i = 0; i < PLAYER_SLOTS * PLAYER_SLOTS; i++) { struct kl_pair *p = &g_kl[i / PLAYER_SLOTS][i % PLAYER_SLOTS]; free(p->total); free(p->e); }
    memset(g_kl, 0, sizeof g_kl);
}
// the saved game's block: {KL_FORMAT, G_TYPES_N}, then for each pair with kills {killer, victim (a byte each), the
// totals' count (2 bytes), each {type (2), count (4)}, the log's length (4), its entries (6 each)} - malloc'd, *size
// its length (NULL: nothing to keep)
#define KL_FORMAT 2   // 1 (016d0ea): {G_TYPES_N} first, the totals by building and type
internal uint8_t *kill_log_save(uint32_t *size) {
    uint32_t cap = 8, o, head[2] = { KL_FORMAT, G_TYPES_N };
    for (int i = 0; i < PLAYER_SLOTS * PLAYER_SLOTS; i++) if (g_kl[i / PLAYER_SLOTS][i % PLAYER_SLOTS].total) cap += 8 + G_TYPES_N * 6 + g_kl[i / PLAYER_SLOTS][i % PLAYER_SLOTS].n * 6;
    uint8_t *b = cap > 8 ? malloc(cap) : NULL;
    if (!b) { *size = 0; return NULL; }
    memcpy(b, head, 8);
    o = 8;
    for (int i = 0; i < PLAYER_SLOTS * PLAYER_SLOTS; i++) {
        const struct kl_pair *p = &g_kl[i / PLAYER_SLOTS][i % PLAYER_SLOTS];
        if (!p->total) continue;
        b[o++] = (uint8_t)(i / PLAYER_SLOTS);
        b[o++] = (uint8_t)(i % PLAYER_SLOTS);
        uint32_t at = o;
        uint16_t nt = 0;
        o += 2;
        for (uint16_t t = 0; t < G_TYPES_N; t++)
            if (p->total[t]) { memcpy(b + o, &t, 2); memcpy(b + o + 2, &p->total[t], 4); o += 6; nt++; }
        memcpy(b + at, &nt, 2);
        memcpy(b + o, &p->n, 4);
        memcpy(b + o + 4, p->e, p->n * 6);
        o += 4 + p->n * 6;
    }
    *size = o;
    return b;
}
internal void kill_log_load(const uint8_t *b, uint32_t size) {   // (after kl_reset)
    uint32_t head[2], o = 8, pairs = 0, entries = 0;
    if (size < 8 || (memcpy(head, b, 8), head[0] != KL_FORMAT || head[1] != G_TYPES_N)) {
        if (g_log) fprintf(g_log, "# persist: kill_log of another format or type count - left out\n");
        return;
    }
    while (o + 4 <= size) {
        struct kl_pair *p = &g_kl[pslot(b[o])][pslot(b[o + 1])];
        uint16_t nt;
        uint32_t n;
        memcpy(&nt, b + o + 2, 2);
        o += 4;
        if (o + nt * 6u + 4 > size || p->total || !(p->total = calloc(G_TYPES_N, sizeof *p->total))) break;
        for (int j = 0; j < nt; j++, o += 6) {
            uint16_t t;
            memcpy(&t, b + o, 2);
            if (t < G_TYPES_N) memcpy(&p->total[t], b + o + 2, 4);
        }
        memcpy(&n, b + o, 4);
        o += 4;
        if (n > (size - o) / 6 || (n && !(p->e = malloc(n * sizeof *p->e)))) break;
        memcpy(p->e, b + o, n * 6);
        for (uint32_t i = 0; i < n; i++) if (p->e[i].type >= G_TYPES_N) p->e[i].type = 0;   // (a broken file)
        p->n = p->cap = n;
        o += n * 6;
        pairs++;
        entries += n;
    }
    if (g_log) fprintf(g_log, "# persist: kill log restored, %u pairs, %u entries%s\n", pairs, entries, o < size ? " - cut short" : "");
}
__attribute__((used)) ee_unit *g_kill_unit;   // the dead unit: esi at the call site
internal void eco_death(ee_unit *dead, int k, int v);   // ecolog.c: the citizen-loss log (autotest)
internal void fleet_kill(int k, ee_unit *dead, int n);   // fleet.c: which task force had it as its target
internal void fleet_lost(int v, ee_unit *dead);          // fleet.c: an own ship of a task force sunk
internal void mass_death(ee_unit *dead);                 // mass.c: a land soldier killed - who stood by it
internal void cover_death(ee_unit *dead, int k);         // cover.c: a military unit killed - its fight, its hit points
internal void mt_death(ee_unit *dead);                   // metal.c: what killed it (autotest)
internal void rt_death(ee_unit *dead, int k);            // returns.c: what each kind of force kills and loses
internal void bd_fight_death(ee_unit *dead, int v);       // build.c: where a player loses its soldiers
internal void sn_death(ee_unit *dead);                    // stations.c: a soldier of a push killed, by aircraft or not (WITH THE PUSH'S SKY)
internal void fy_death(ee_unit *dead);                    // ferry.c: a transport lost - what it was doing, what sank it
__attribute__((used)) void __thiscall hook_kill_stat(ee_player_stats *stats, int n, int d) {
    ee_player *owner = g_kill_unit ? unit_get_owner(g_kill_unit) : NULL;
    if (stats && owner && (n == 2 || n == 3)) {
        int k = pidx(player_of_stats(stats)), v = pidx(owner);
        uint32_t m = game_time() / 60000u + 1, b = m % KILLS_RING;
        if (g_kills_min_t[b] != m) { memset(g_kills_min[b], 0, sizeof g_kills_min[b]); g_kills_min_t[b] = m; }
        ee_unit_type *td = unit_get_type_data(g_kill_unit);
        int c = n == 2 ? K_BUILDINGS : kill_kind(td);
        g_kills[k][v][c] += (uint32_t)d;
        if (n == 3 && td && unit_type_get_class_id(td) == CLS_NAVAL_CITIZEN) g_nv_boat_kills[k][v] += (uint32_t)d;
        if (n == 3 && c == K_NAVY && td && (unsigned)unit_type_get_id(td) < G_TYPES_N) {
            g_nv_lost_type[pslot(v)][unit_type_get_id(td)] += (uint16_t)d; g_nv_sunk_type[pslot(k)][unit_type_get_id(td)] += (uint16_t)d;
        }
        g_kills_min[b][k][v][c] += (uint16_t)d;
        if (td) kl_add(k, v, unit_type_get_id(td), d);
        contact_hit(k, v);   // (ai/contact.c FIRST CONTACT: a fight is a meeting)
        fleet_kill(k, g_kill_unit, n);
        if (n == 3) fleet_lost(v, g_kill_unit);
        if (n == 3) mass_death(g_kill_unit);
        if (n == 3) cover_death(g_kill_unit, k);
        if (n == 3) bd_fight_death(g_kill_unit, v);
        if (n == 3) sn_death(g_kill_unit);
        if (n == 3) fy_death(g_kill_unit);
        if (n == 3) eco_death(g_kill_unit, k, v);
        if (n == 3) mt_death(g_kill_unit);
        rt_death(g_kill_unit, k);
    }
    player_stats_add(stats, n, d);
}
__attribute__((naked, used)) void kill_stat_thunk(void) {
    X86_THUNK("movl %esi, _g_kill_unit\n\t"
            "jmp _hook_kill_stat");
}
// the strongest player the AI is at war with (or 0)
internal int wn_lead(int ai);   // ai/wonders.c: the enemy about to win by its Wonders
internal int wn_win(int ai, int j);
internal int wn_diplo(ee_player *pl, int ai, uint32_t now);
internal int strongest_enemy(ee_player *pl, int ai) {
    int best = wn_lead(ai);
    if (best) return best;
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        if (!pj || j == ai || is_out(pj) || !stance_of(pl, j) || !have_met(ai, j)) continue;   // (one it has met: ai/contact.c)
        if (!best || g_ws.power[j] > g_ws.power[best]) best = j;
    }
    return best;
}

// log2 from arithmetic only (multiplayer: the C runtime's log2f comes with Windows and may differ between versions;
// every PC must decide the same). Exponent from the bits, the mantissa m in [1,2) by the atanh series
// ln m = 2 (t + t^3/3 + t^5/5 + t^7/7), t = (m-1)/(m+1) <= 1/3: error < 1e-5.

internal const char *regard_role_key(int ai, int j);
internal int regard_attitude(ee_player *pl, int ai, int j, const char *what, double *v);
internal int regard_trust(int ai, int j);
internal int regard_dislikes(int ai, int j);
internal int cause_holds(int ai, int j);         // ai/regard.c TRUST NEEDS A COMMON CAUSE: a common enemy, or one until lately
internal float treaty_vassal_score(int ai, int lord, const char **hard);   // ai/treaty.c
internal int treaty_share_of(int from, int to);   // ai/treaty.c: the percent of its income from gives `to` (INCOME SHARES)
internal int threat_paid(int from, int to, uint32_t now);   // ... `to` gave in to a threat of from's lately
internal int share_asked(int ai, int j, const char *key);   // ... the share AI ai asks of j by its personality (AN AI ASKS A SHARE)
internal void share_ask(int ai, int j, int pct);            // ... its standing demand's, kept for the answer
internal int share_ask_of(int ai, int j);
internal void share_set(int by, int to, int pct);
internal float share_score(int ai, int g, int k, int pct);
internal int threat_open(int ai, int j);         // ai/treaty.c AN AI THREATENS: ai's threat to j stands
internal int threat_may(int ai, int j, uint32_t now);
internal int threat_due(int ai);
internal int threat_make(int ai, int j, uint32_t now, int bluff, const char **why);
internal void threat_dump(char *out, int a, int b);
internal void trade_pass(ee_player *pl, int ai, uint32_t now);   // ai/trade.c TRADE: what it is short of, its offer of the minute
internal void trade_tick(void);
internal int haggle_like(ee_player *pl, int least, int dice);   // ai/haggle.c: what an AI asks where `least` would do
internal void haggle_tick(void);
internal void trade_dump(char *out, int a, int b);
#define LC_ATTACK 2   // ... its territory's enemy buildings count this many times as targets (territories.c)
internal void lc_pass(ee_player *pl, int ai, uint32_t now);      // ai/landclaim.c THE CLAIM ON ANOTHER'S MINE: its minute
internal int lc_demand(ee_player *pl, int ai, uint32_t now);     // ... a demand made of it
internal int lc_res(int ai, int j);                              // ... the resource AI ai claims a mine of from j (0: none)
internal double lc_war(ee_player *pl, int ai, int j, uint32_t now);   // ... what it adds to a broken peace's chance
internal int lc_target(int ai);                                  // ... the territory its pushes go for first (-1)
internal int lc_of(int ai, int *res);                            // ... its claim's holder and resource
internal void lc_deal(int ai, int j, int res);                   // ... a deal that brings it that resource
internal int lc_open(int ai, int j, uint32_t now);               // ... its trade offer to j may name the mine: once a claim
internal void lc_offered(int ai, uint32_t now);                  // ... it does
internal int lc_ask(int ai, int j);                              // ... the resource a threat may ask for it: once a claim (0)
internal void lc_asked(int ai, uint32_t now);                    // ... it does
internal void lc_new_game(void);
internal int lc_cmd(char *out, const char *args);
internal const char *war_quiet_why(int a, int b, uint32_t now);   // ai/quiet.c A QUIET WAR: why the war of a and b is none (NULL: it is)
internal int war_fought(int a, int b);   // ... the two fight: units lost between them lately, soldiers at the other's base
internal float peace_quiet(ee_player *pl, int ai, int j, uint32_t now);   // ... what a quiet war adds to its will for peace
internal int quiet_pass(ee_player *pl, int ai, uint32_t now);    // ... its minute: peace offered where nobody fights, its protection at peace
internal int quiet_cmd(char *out, const char *args);
internal int ultimatum_make(int ai, int a, const int *who, int n, uint32_t now, int bluff, const char **why);   // ai/treaty.c THE ULTIMATUM
internal int leave_due(int ai);
internal void threat_drop(int ai, int j);
internal void tr_leave(int a, int b);
internal int tr_pay(int from, int to, int res, int amount);
internal void diplo_tribute(void *to, void *from, const int *amount);   // below
// what the role AI ai sees j in adds to its will for peace or an alliance with j - its personality's
// attitude.ally_<role>, in the scores' points (0 without a role)
internal float regard_ally(ee_player *pl, int ai, int j) {
    double a;
    return regard_attitude(pl, ai, j, "ally", &a) ? (float)(a * 100) : 0;
}
// would AI pl make peace / an alliance with player j now? (score > 0) - its decide peace_score (me = pl, them = j,
// enemy = its strongest enemy: mod/computer.eeai has the base) and what its role for j adds (regard_ally); the
// cooling-off after j's declaration is the rule's
internal float peace_score(ee_player *pl, int ai, int j, uint32_t now) {
    if (g_war_since[ai][j] && now - g_war_since[ai][j] < (uint32_t)trait(pl, T_PRIDE) * 3000u) return -1000;
    if (wn_win(ai, j)) return -1000;   // about to win by their Wonders (ai/wonders.c)
    int lead = strongest_enemy(pl, ai);
    return (float)persona_decide(pl, D_PEACE_SCORE, player_at(j), lead ? player_at(lead) : NULL) + regard_ally(pl, ai, j);
}

// STANCE LINES ([ai_base] stance_lines): every AI stance change used to show the game's line "<AI> wechselt
// diplomatische Haltung zu Feindselig" - also between AIs, and without saying towards whom. 1 (default): only the
// changes towards you, naming the AI (on your PC); 2: the game's line for all, as before; 0: none (the
// personality lines still speak).
internal int g_stance_lines = 1;
internal void block_line(int to, const char *text);   // below
internal void stance_note(int ai, int j, int rel) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    if (!pl || !pj) return;
    if (g_stance_lines >= 2) { chat_stance_line(pl, rel == REL_ENEMY); return; }
    if (g_stance_lines != 1 || g_players[j]) return;
    const char *l = sysf(rel == REL_ENEMY ? "now_enemy" : rel == REL_NEUTRAL ? "now_neutral" : "now_ally", pl, pj, NULL, NULL);
    block_line(j, l);
    if (g_log) fprintf(g_log, "# diplomacy: line for P%d: %s\n", j, l);
}

// peace (rel REL_NEUTRAL) or an alliance (REL_ALLIED) between ai and j, both ways, with the AI's bookkeeping
internal void make_peace(int ai, int j, uint32_t now, int rel) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    if (!pl || !pj) return;
    if (relation_of(ai, j) != rel || relation_of(j, ai) != rel) { relation_pair(ai, j, rel); stance_note(ai, j, rel); }
    g_ally_since[ai][j] = g_ally_since[j][ai] = rel == REL_ALLIED ? (now ? now : 1) : 0;
    g_war_since[ai][j] = g_war_since[j][ai] = 0;
    g_peace_due[ai][j] = 0;
    g_peace_refused[ai][j] = 0;
    op_event(rel == REL_ALLIED ? OP_ALLIANCE : OP_PEACE, ai, j, 10, 0);
}

internal void declare_war(int ai, int j, uint32_t now) {
    ee_player *pl = player_at(ai);
    if (!pl || stance_of(pl, j)) return;
    if (g_lord[ai] == j) {   // a vassal rebels (only the language model, [llm] llm_constrained=0): free
        g_lord[ai] = 0;
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min: rebels against its lord P%d - no longer a vassal\n", ai, now / 60000.0, j);
    }
    set_stance(ai, j, 1);
    stance_note(ai, j, REL_ENEMY);
    g_ally_since[ai][j] = g_ally_since[j][ai] = 0;
    g_war_since[j][ai] = now ? now : 1;   // the other side: war was declared on j
    g_offer_t[ai][j] = 0;
}

// VASSALS have no diplomacy of their own while their lord is in the game and they are allied with him: no offers,
// no betrayal, no capitulation to anyone else; a peace offer gets "talk to my lord" (line refuse_peace_as_vassal, {enemy} = the
// lord, and a system line for a human). They still answer war and take their lord's side in a block split; a lord
// who turns on his vassal sets it free.
internal int is_vassal(int ai) {
    int l = g_lord[ai];
    ee_player *pl = player_at(ai), *pk = l ? player_at(l) : NULL;
    return pk && pl && !is_out(pk) && !stance_of(pl, l);
}
// THE DIPLOMACY SCREEN (form 27; spec EEUIEDSOpen): each other player's row - its name, its civilization's name, its
// stance towards you ... A vassal's says whose in the civilization's column (wide, and empty for most AIs; the stance
// column holds no more than the game's word): mod/system.eeai's diplo_vassal for the vassal (me), its lord ({lord})
// and you (them), after the civilization's name when it has one. The game fills the screen anew each time it opens,
// so the hook on its open is all it takes. Its rows in player order without the local player (the game's own loop, both
// builds: game/api/ui.c diplomacy_row_civ). Returns the labels set; g_ds_said what they say (tests).
internal char g_ds_said[1024];
internal int g_ds_opened;
internal int diplo_screen_vassals(ee_ui_form *form) {
    if (!form || g_texts_missing) return 0;
    int own = (int)local_player_index(), n = (int)game_player_count(), set = 0;
    int a = own == 1 ? 2 : 1, o = 0;
    g_ds_said[0] = 0;
    for (unsigned r = 0; r < diplomacy_rows(); r++) {
        void *label = diplomacy_row_civ(form, r);
        if (a < n && a < PLAYER_SLOTS && is_vassal(a) && label) {
            ee_player *pl = player_at(a);
            const char *civ = wstring_text(player_civ_name_at(pl)), *st = sysf("diplo_vassal", pl, NULL, NULL, NULL);
            char text[256];
            snprintf(text, sizeof text, "%s%s%s", civ ? civ : "", civ && *civ ? ", " : "", st);
            __attribute__((aligned(8))) uint8_t line[GAME_STRING_ROOM];
            wstring_init(line);
            wstring_set(line, text);
            label_set_text(label, line);
            wstring_free(line);
            if (o < (int)sizeof g_ds_said) o += snprintf(g_ds_said + o, sizeof g_ds_said - o, "P%d: %s\n", a, text);
            set++;
        }
        a++;
        if (a == own) a++;
    }
    return set;
}
internal uint32_t __thiscall hook_diplomacy_open(eeuieds_open *ev, ee_ui_form *form, uint32_t arg) {
    uint32_t r = eeuieds_open_execute(ev, form, arg);
    diplo_screen_vassals(form);
    g_ds_opened++;
    return r;
}
internal int block_veto(int ai, int j, uint32_t now, int *own);   // alliance blocks (below)
internal void block_refuse(ee_player *pl, int j, int who, int own);
// THE RULES' MOVES TOWARDS THE LOCAL PLAYER, put to the language model first ([llm] llm_decide=1): an alliance offer, a
// betrayal, a capitulation, a rebellion. llm_propose (llm.c) asks it - 1: it decides (asked, still asking, or it
// declined that move lately), 0: the rules go ahead. Its yes carries the move out with its words (prop_do), its no
// leaves it undone - the player never learns of it; no answer: the rules go ahead after all.
enum { P_ALLY, P_BETRAY, P_CAPIT, P_REBEL, P_N };
internal int g_llm_rules;   // llm.c: the rules decide in the model's place

// A pending peace offer of j (allied towards the AI while the AI is at war with him: one-way stances, a scenario)
internal void peace_offer(ee_player *pl, int ai, int j, uint32_t now) {
    void *pj = player_at(j);
    if (!have_met(ai, j)) return;   // (ai/contact.c FIRST CONTACT)
    if (is_vassal(ai) && !llm_unbound()) {   // not its decision (unless the model decides, unconstrained)

        if (!g_peace_refused[ai][j]) {
            void *pk = player_at(g_lord[ai]);
            persona_say(pl, L_REFUSE_PEACE_AS_VASSAL, pj, pk);
            if (!g_players[j]) block_line(j, sysf("vassal_ask_lord", pl, pj, NULL, NULL));
            if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min: peace offer of P%d - a vassal, refers to its lord P%d\n",
                               ai, now / 60000.0, j, g_lord[ai]);
        }
        g_peace_refused[ai][j] = 1;
        g_peace_due[ai][j] = now + 120000;
        return;
    }
    float s = peace_score(pl, ai, j, now);
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min: peace offer of P%d, score %.0f (opinion %.0f, power %.0f vs %.0f; its %s %+.0f)\n",
                       ai, now / 60000.0, j, s, g_opinion[ai][j], g_ws.power[j], g_ws.power[ai], regard_role_key(ai, j), regard_ally(pl, ai, j));
    int own = 0, veto = s > 0 && !TEAMS_LOCKED ? block_veto(ai, j, now, &own) : 0;
    if (s > 0 && !TEAMS_LOCKED && !veto) {
        make_peace(ai, j, now, REL_ALLIED);
        persona_say(pl, L_ACCEPT_PEACE, pj, NULL);
        return;
    }
    if (!g_peace_refused[ai][j]) hist_refused(ai, j);
    if (veto) {
        if (!g_peace_refused[ai][j]) block_refuse(pl, j, veto, own);
        g_peace_refused[ai][j] = 1;
        g_peace_due[ai][j] = now + 120000;
        return;
    }
    if (!g_peace_refused[ai][j]) persona_say(pl, L_REFUSE_PEACE, pj, NULL);
    g_peace_refused[ai][j] = 1;
    g_peace_due[ai][j] = now + 120000;
}

// ALLIANCE BLOCKS ([ai_base] alliance_blocks, default 1; with ai_diplomacy, not in scenarios or with locked teams).
// Stances are pairwise, so two AIs can both be allied with the player and at war with each other - and nothing in
// the game can make them stop. A block = the players linked by alliances (allied both ways, through any chain).
// Every 2 s of game time:
//  - a war inside a block splits it: when a member turns hostile towards another, every other AI of the block takes
//    a side - the one it capitulated to; else its direct ally if it is allied with only one of the two; else the
//    one it thinks better of (the attacked +10) - and declares war on the other;
//  - a betrayal is war on the victim's whole block (only if that block has under half the traitor's power, never
//    the block of the one it capitulated to).
// NO PEACE IS FORCED INSIDE A BLOCK since 2026-12-14 (until then: two AIs of one block at war made peace at once,
// "their common ally brokers it" - every alliance and every vassal taken pulled a whole side in, and the AIs' games
// ended with all of them allied): two allies of one player may fight on, and that strains their alliances with the
// one in the middle until peace is made or someone leaves - ALLIES OF ENEMIES below.
// Tests: the idle observer of a test random map (allied with every AI) is no member.
internal int g_blocks = 1;
internal int g_block_observer;            // autotest block_observer=1: the test observer counts (human cases)
internal int g_block_seen;
internal int g_block_of[PLAYER_SLOTS];              // block (its smallest member) at the last pass, 0 = none
internal uint8_t g_mutual_prev[PLAYER_SLOTS][PLAYER_SLOTS];   // allied both ways at the last pass
internal uint32_t g_block_last;

internal int block_member(int i) {
    void *p = player_at(i);
    if (!p || is_out(p)) return 0;
    return !(g_rm.map[0] && !g_block_observer && i >= 1 && i <= g_rm.humans);   // alike on every PC (not the local one)
}
internal int allied_with(int a, int b) {   // allied both ways (stance 0 each way, neither neutral: game/neutral.c)
    void *pa = player_at(a), *pb = player_at(b);
    return pa && pb && !stance_of(pa, b) && !stance_of(pb, a) && !neutral_of(a, b) && !neutral_of(b, a);
}
internal int mutual(int a, int b) { return block_member(a) && block_member(b) && allied_with(a, b); }
internal void blocks_compute(int *blk) {
    int n = nplayers();
    for (int i = 0; i < PLAYER_SLOTS; i++) blk[i] = i < n && i > 0 && block_member(i) ? i : 0;
    for (int changed = 1; changed; ) {   // the smallest index names the block
        changed = 0;
        for (int i = 1; i < n; i++)
            for (int j = i + 1; j < n; j++)
                if (blk[i] && blk[j] && blk[i] != blk[j] && mutual(i, j)) {
                    int lo = blk[i] < blk[j] ? blk[i] : blk[j], hi = blk[i] ^ blk[j] ^ lo;
                    for (int k = 1; k < n; k++) if (blk[k] == hi) blk[k] = lo;
                    changed = 1;
                }
    }
}
internal int blocks_on(void) { return g_blocks && g_ai_diplomacy && !TEAMS_LOCKED && !scenario_game(); }
internal void block_line(int to, const char *text) {   // a system line, only on that player's PC
    if (to != (int)local_player_index()) return;
    ee_game_data *opt = game_data();
    system_line(text, opt ? game_data_get_line_ms(opt) * 2 : 20000);
    char plain[700];
    line_plain(plain, sizeof plain, text);   // (without its colour marks: voice/chat.c A SYSTEM LINE IN COLOURS)
    if (g_log) fprintf(g_log, "# system line: %s\n", plain);
}

// an offer's system line for player `to`: short - what is offered; how to take it is the diplomacy screen's (the player
// 2026-12-15: "trim down the system messages, the details can be read in the diplomacy screen"). With the game's own
// screen ([general] diplomacy_screen = 0) there is no card to read: the line says how then (offer_by_stance)
internal void offer_line(int to, ee_player *pl, const char *text) {
    char l[700];
    if (g_set.diplomacy_screen) { block_line(to, text); return; }
    snprintf(l, sizeof l, "%s %s", text, sysf("offer_by_stance", pl, player_at(to), NULL, NULL));
    block_line(to, l);
}

internal int surrender_instead(ee_player *pl, int ai, uint32_t now);   // below (surrender)
// agg turned hostile towards vic, both of block `old`: every other AI of it takes a side
internal void block_split(int agg, int vic, const int *blk, uint32_t now) {
    int old = blk[vic];
    for (int m = 1; m < nplayers(); m++) {
        void *pm = player_at(m);
        if (m == agg || m == vic || !mod_ai(m) || !block_member(m) || !old || blk[m] != old) continue;
        int side;
        if (g_lord[m] == agg || g_lord[m] == vic) side = g_lord[m];
        else if (mutual(m, vic) != mutual(m, agg)) side = mutual(m, vic) ? vic : agg;
        else side = g_opinion[m][vic] + 10 >= g_opinion[m][agg] ? vic : agg;
        int other = side == vic ? agg : vic;
        if (stance_of(pm, other)) continue;
        if (surrender_instead(pm, m, now)) {   // nothing left to fight with: it gives up rather than take a side
            if (g_log) fprintf(g_log, "# diplomacy: blocks: P%d turned on P%d - P%d, beyond saving, resigns instead of "
                               "siding with P%d\n", agg, vic, m, side);
            continue;
        }
        g_justified[m][other] = 1;
        declare_war(m, other, now);
        g_mutual_prev[m][other] = g_mutual_prev[other][m] = 0;
        persona_say(pm, L_THEY_DECLARE_WAR, player_at(other), NULL);
        if (g_log) fprintf(g_log, "# diplomacy: blocks: P%d turned on P%d - P%d sides with P%d, war on P%d\n",
                           agg, vic, m, side, other);
    }
}

internal void vassal_grumble(int v, int other, uint32_t now);   // below, with the veto
internal void blocks_pass(uint32_t now) {
    if (!blocks_on()) { g_block_seen = 0; return; }
    if (g_block_seen && now - g_block_last < 2000) return;
    g_block_last = now;
    int n = nplayers();
    if (g_block_seen)   // wars inside a block since the last pass
        for (int x = 1; x < n; x++)
            for (int y = x + 1; y < n; y++) {
                if (!g_mutual_prev[x][y] || mutual(x, y) || !block_member(x) || !block_member(y)) continue;
                int xh = stance_of(player_at(x), y), yh = stance_of(player_at(y), x);
                if (!xh && !yh) continue;   // (allied to neutral: no war)
                // both at once (TWO-SIDED RELATIONS): who began it, else the human
                int agg = xh && !yh ? x : !xh && yh ? y : war_begun_by(x, y) ? x : war_begun_by(y, x) ? y : (mod_ai(x) ? y : x);
                if (g_log) fprintf(g_log, "# diplomacy: blocks: P%d turned hostile towards its block's P%d\n", agg, agg == x ? y : x);
                block_split(agg, agg == x ? y : x, g_block_of, now);
            }
    blocks_compute(g_block_of);
    for (int x = 0; x < PLAYER_SLOTS; x++)
        for (int y = 0; y < PLAYER_SLOTS; y++) g_mutual_prev[x][y] = (uint8_t)(x < n && y < n && x != y && mutual(x, y));
    g_block_seen = 1;
}

// BLOCK VETO: peace between ai and j joins their blocks - and whoever of the two blocks is at war then has an ally
// that is allied with its enemy (ALLIES OF ENEMIES: peace, or the one in the middle has to choose). An AI of such a
// pair (other than ai and j themselves) with a real grudge against the other - a war declared on it within pride/20
// minutes, or an opinion below -30 (a stranger at war is -10, a declared war takes 30-70 off) - would never make
// that peace, so the alliance is off: no AI joins a side its own allies can't stand. Returns the player who stands
// in the way, the one the refusal names (*own: an ally of ai's own side objects, else one of j's side), else 0.
// Humans decide their own stances. A vassal whose lord is part of the deal has no say (it grumbles when the peace
// comes).
internal float block_grudge(int x, int y, uint32_t now) {
    void *px = player_at(x);
    if (g_war_since[x][y] && now - g_war_since[x][y] < (uint32_t)trait(px, T_PRIDE) * 3000u) return -1000;
    return g_opinion[x][y];
}
internal int lord_in_deal(int k, int ai, int j, const int *blk) {
    int l = g_lord[k];
    return l && (l == ai || l == j || (blk[l] && (blk[l] == blk[ai] || blk[l] == blk[j])));
}
// a vassal made to make peace with someone it holds a grudge against tells its lord so
internal void vassal_grumble(int v, int other, uint32_t now) {
    if (!mod_ai(v) || !g_lord[v] || block_grudge(v, other, now) >= -30) return;
    persona_say(player_at(v), L_GRUMBLE_AT_LORD, player_at(g_lord[v]), player_at(other));
    if (g_log) fprintf(g_log, "# diplomacy: blocks: P%d (vassal of P%d) grumbles about peace with P%d (grudge %.0f)\n", v, g_lord[v],
                       other, block_grudge(v, other, now));
}
internal int g_veto_quiet;   // peace_terms asks without a log line
internal int block_veto(int ai, int j, uint32_t now, int *own) {
    if (!blocks_on()) return 0;
    int blk[PLAYER_SLOTS], n = nplayers(), who = 0, mine = 0;
    blocks_compute(blk);
    float worst = -30;
    for (int p = 1; p < n; p++) {
        if (p != ai && !(blk[ai] && blk[p] == blk[ai])) continue;
        for (int q = 1; q < n; q++) {
            if (q != j && !(blk[j] && blk[q] == blk[j])) continue;
            if (q == p || (p == ai && q == j) || mutual(p, q) || !block_member(p) || !block_member(q)) continue;
            if (blk[p] && blk[p] == blk[q]) continue;   // already one block
            float g = 1e9f;
            if (mod_ai(p) && !lord_in_deal(p, ai, j, blk)) g = block_grudge(p, q, now);
            if (mod_ai(q) && !lord_in_deal(q, ai, j, blk) && block_grudge(q, p, now) < g) g = block_grudge(q, p, now);
            if (g < worst) { worst = g; who = q == j ? p : q; mine = q == j; }
        }
    }
    if (own) *own = mine;
    if (who && g_log && !g_veto_quiet) fprintf(g_log, "# diplomacy: blocks: no peace between P%d and P%d - P%d (%s side) stands in the way (grudge %.0f)\n",
                              ai, j, who, mine ? "the first one's" : "the other", worst);
    return who;
}
internal void block_refuse(ee_player *pl, int j, int who, int own) {   // the refusal: a line, and a system line for him
    void *pj = player_at(j), *pw = player_at(who);
    persona_say(pl, own ? L_REFUSE_PEACE_MY_ALLY : L_REFUSE_PEACE_THEIR_ALLY, pj, pw);
    if (!g_players[j])
        block_line(j, sysf(own ? "veto_own" : "veto_block", pl, pj, NULL, "ally", player_name(pw), NULL));
}

// ALLIES OF ENEMIES (the player 2026-12-14, to every AI-only game ending with all AIs allied and the rule proposed
// for it, "an alliance made against a common enemy ends when that enemy is beaten": "i wouldt do that, any ideas to
// make it more organic? how did such alliances brerak appart again in history?" - of the ways named, this one first:
// "yes, start with 4"). Until then two AIs with an ally in common made peace at once (blocks_pass), so every
// alliance and every vassal taken pulled a whole side in. Now they fight on, and the one in the middle has to
// choose. Every 60 s, for AI ai and each ally a of its (allied both ways) that is allied with players the AI is at
// war with:
//  - the strain: its opinion of a sinks (memory.c OP_ALLY_OF_ENEMY: -1 a minute times the kind's weight, fading - by
//    and by it sees a as one it dislikes, with all that role means), g_ally_strain[ai][a] counts the minutes;
//  - peace with such an enemy e where both want it: each one's peace_score for the other and its personality's
//    attitude.common_ally on top (worked out with the other; eeaimod's 10% + 20% x loyalty) above 0 - not within its
//    pride's time of the other's declaration. A vassal has no say when its lord is allied with the other (it
//    grumbles). To a human e the AI makes its standing offer (g_offer_kind 2, the system line block_unity: it
//    stands while the two have an ally in common; the next not within 10 minutes of the last);
//  - else, a its vassal (an AI): the vassal leaves e - its lord's order (treaty.c tr_leave: neutral);
//  - else, after its patience - ALLY_PATIENCE_MIN + loyalty / 10 minutes of strain, twice that while it is at war
//    with someone no weaker than itself (it needs its allies) -, the ultimatum (treaty.c THE ULTIMATUM): a leaves
//    its alliances with those enemies, or the AI leaves a. An AI answers at once (treaty_score: what leaving them
//    costs it against the threat's weight - the AI's strength, its record of threats kept, a's yield for the role it
//    sees the AI in), a human has THREAT_ANSWER_MS on the diplomacy screen. Accepted: a leaves them. Refused: the AI
//    leaves a at its next minute (leave_due) - unless it bluffed (attitude.bluff: the share of its threats it
//    doesn't mean), or a has left them by then. An ally that can't leave any of them (its lord, its vassals): the AI
//    leaves it without asking. One to a player per THREAT_AGAIN_MS; a vassal sends none (it can't leave its lord).
//    Lines give_ultimatum, leave_ally_over_enemy ({enemy}: whom it is about), give_in_to_threat and defy_threat the answers.
// Tests: diplo allies A (its allies with its enemies, the minutes, what it would do), diplo ultimatum A B [bluff]
// (now, without the patience).
#define ALLY_PATIENCE_MIN 5
internal uint16_t g_ally_strain[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][a]: the minutes AI ai's ally a has been allied with an enemy of its (0: it isn't) - saved
internal int at_war(int a, int b) { return relation_of(a, b) == REL_ENEMY || relation_of(b, a) == REL_ENEMY; }
// the players AI ai is at war with that its ally a is allied with, into out[PLAYER_SLOTS]: how many
internal int ally_enemies(int ai, int a, int *out) {
    int n = 0;
    for (int e = 1; e < nplayers() && e < PLAYER_SLOTS; e++)
        if (e != ai && e != a && mutual(a, e) && at_war(ai, e) && have_met(ai, e)) out[n++] = e;
    return n;
}
internal int ally_patience(ee_player *pl, int ai) {
    int lead = strongest_enemy(pl, ai), p = ALLY_PATIENCE_MIN + trait(pl, T_LOYALTY) / 10;
    return lead && power_of(lead) >= power_of(ai) ? 2 * p : p;
}
// would AI x make peace with y, its ally's ally? *s: its score (above 0 yes; a vassal 1000 when y is its lord's
// ally, else -1000 - no say)
internal int common_peace_wants(int x, int y, uint32_t now, float *s) {
    ee_player *px = player_at(x), *py = player_at(y);
    double v = 0;
    *s = -1000;
    if (!px || !py || !mod_ai(x)) return 0;
    if (is_vassal(x)) {
        if (mutual(g_lord[x], y)) *s = 1000;
        return *s > 0;
    }
    *s = peace_score(px, x, y, now);
    if (*s > -1000 && persona_value(px, py, "attitude.common_ally", &v, NULL, 0) == 1) *s += (float)(v * 100);
    return *s > 0;
}
// AI ai leaves its alliance with a, allied with its enemy e
internal void ally_leave(ee_player *pl, int ai, int a, int e, uint32_t now, const char *why) {
    if (g_log) fprintf(g_log, "# diplomacy: allies: P%d at %.1f min leaves its alliance with P%d, allied with its enemy P%d (%s; opinion "
                       "%.0f, its %s)\n", ai, now / 60000.0, a, e, why, g_opinion[ai][a], regard_role_key(ai, a));
    persona_say(pl, L_LEAVE_ALLY_OVER_ENEMY, player_at(a), player_at(e));
    tr_leave(ai, a);
}
// AI ai's minute: 1 when it made its move of the minute (an ultimatum, an alliance left)
internal int allies_pass(ee_player *pl, int ai, uint32_t now) {
    if (!blocks_on()) return 0;
    int en[PLAYER_SLOTS], acted = 0, due = leave_due(ai);
    if (due) {   // its ultimatum refused, no bluff: its word - while the reason stands
        if (ally_enemies(ai, due, en)) { ally_leave(pl, ai, due, en[0], now, "its ultimatum refused"); return 1; }
        threat_drop(ai, due);
        if (g_log) fprintf(g_log, "# diplomacy: allies: P%d's ultimatum to P%d is off - no enemy of its among P%d's allies any more\n", ai, due, due);
    }
    for (int a = 1; a < nplayers() && a < PLAYER_SLOTS; a++) {
        int n = a != ai && mutual(ai, a) ? ally_enemies(ai, a, en) : 0;
        if (!n) { g_ally_strain[ai][a] = 0; continue; }
        int first = !g_ally_strain[ai][a], worst = en[0], left = 0;
        for (int i = 1; i < n; i++) if (power_of(en[i]) > power_of(worst)) worst = en[i];
        if (g_ally_strain[ai][a] < 60000) g_ally_strain[ai][a]++;
        op_lasting(OP_ALLY_OF_ENEMY, ai, a, -1, worst, first);
        if (first && g_log) fprintf(g_log, "# diplomacy: allies: P%d at %.1f min: its ally P%d is allied with its enemy P%d (%d such)\n", ai,
                                    now / 60000.0, a, worst, n);
        for (int i = 0; i < n; i++) {   // peace with them, where both want it
            int e = en[i];
            ee_player *pe = player_at(e);
            float s1, s2;
            if (!common_peace_wants(ai, e, now, &s1)) { en[left++] = e; continue; }
            if (mod_ai(e)) {
                if (!common_peace_wants(e, ai, now, &s2)) { en[left++] = e; continue; }
                vassal_grumble(ai, e, now);
                vassal_grumble(e, ai, now);
                make_peace(ai, e, now, REL_NEUTRAL);
                make_peace(e, ai, now, REL_NEUTRAL);
                persona_say(pl, L_ACCEPT_PEACE, pe, NULL);
                if (g_log) fprintf(g_log, "# diplomacy: allies: P%d and P%d make peace at %.1f min (an ally in common: P%d; scores %.0f and "
                                   "%.0f)\n", ai, e, now / 60000.0, a, s1, s2);
                for (int h = 1; h < nplayers(); h++)
                    if (!g_players[h] && h != ai && h != e && (mutual(h, ai) || mutual(h, e)))
                        block_line(h, sysf("block_peace", pl, player_at(h), NULL, "ally", player_name(pe), NULL));
                continue;
            }
            en[left++] = e;
            if (g_players[e] || g_offer_t[ai][e] || !stance_of(pl, e)) continue;   // a human it is at war with, no offer standing:
            if (g_offer_last[ai][e] && now - g_offer_last[ai][e] < 600000) continue;
            vassal_grumble(ai, e, now);
            g_offer_t[ai][e] = now ? now : 1;
            g_offer_kind[ai][e] = 2;
            g_offer_vs[ai][e] = 0;
            offer_line(e, pl, sysf("block_unity", pl, pe, NULL, "ally", player_name(player_at(a)), NULL));
            if (g_log) fprintf(g_log, "# diplomacy: allies: P%d offers P%d (human) peace at %.1f min (an ally in common: P%d; score %.0f)\n",
                               ai, e, now / 60000.0, a, s1);
        }
        if (!left || acted) continue;
        if (g_lord[a] == ai && mod_ai(a)) {   // its vassal: ordered out of them
            for (int i = 0; i < left; i++) {
                if (g_lord[en[i]] == a) continue;   // (its own vassal: not its to leave)
                if (g_log) fprintf(g_log, "# diplomacy: allies: P%d (vassal of P%d) leaves its alliance with P%d at %.1f min - its lord's "
                                   "order\n", a, ai, en[i], now / 60000.0);
                tr_leave(a, en[i]);
            }
            continue;
        }
        if (is_vassal(ai) || g_lord[ai] == a || g_lord[a] == ai || g_ally_strain[ai][a] < ally_patience(pl, ai)) continue;
        if (threat_open(ai, a) || !threat_may(ai, a, now)) continue;
        double bl = 0;
        if (persona_value(pl, player_at(a), "attitude.bluff", &bl, NULL, 0) != 1 || bl < 0) bl = 0;
        acted = ultimatum_make(ai, a, en, left, now, (double)(rnd_game32() % 1000u) < bl * 1000, NULL);
    }
    return acted;
}
// diplo allies A: AI A's allies that are allied with its enemies - nothing done
internal void allies_dump(char *out, int ai) {
    ee_player *pl = ai > 0 && ai < PLAYER_SLOTS ? player_at(ai) : NULL;
    uint32_t now = game_time();
    int en[PLAYER_SLOTS], any = 0;
    if (!pl || !mod_ai(ai)) { REPLY("error: diplo allies A - an AI of the mod\n"); return; }
    REPLY("P%d's allies with its enemies (blocks %s; patience %d min%s):\n", ai, blocks_on() ? "on" : "OFF", ally_patience(pl, ai),
          is_vassal(ai) ? "; a vassal: it sends no ultimatum" : "");
    for (int a = 1; a < nplayers() && a < PLAYER_SLOTS; a++) {
        int n = a != ai && mutual(ai, a) ? ally_enemies(ai, a, en) : 0;
        if (!n) continue;
        any = 1;
        REPLY("  P%d (its %s, opinion %.0f, of that the strain %.1f), %d min:", a, regard_role_key(ai, a), g_opinion[ai][a],
              g_mem.part[ai][a][OP_ALLY_OF_ENEMY], g_ally_strain[ai][a]);
        for (int i = 0; i < n; i++) {
            float s1, s2 = 0;
            int w1 = common_peace_wants(ai, en[i], now, &s1), w2 = mod_ai(en[i]) ? common_peace_wants(en[i], ai, now, &s2) : 0;
            REPLY(" P%d (peace: its score %.0f%s", en[i], s1, w1 ? " yes" : " no");
            if (mod_ai(en[i])) REPLY(", theirs %.0f%s)", s2, w2 ? " yes" : " no");
            else REPLY(", a human: %s)", g_offer_t[ai][en[i]] ? "its offer stands" : "no offer");
        }
        REPLY("\n    %s\n", g_lord[a] == ai ? "its vassal: ordered out of them" : g_lord[ai] == a || is_vassal(ai) ? "a vassal: no ultimatum" :
              threat_open(ai, a) ? "its ultimatum stands" : !threat_may(ai, a, now) ? "an ultimatum or threat to it in the last 10 minutes" :
              g_ally_strain[ai][a] < ally_patience(pl, ai) ? "patience" : "the ultimatum at its next minute");
    }
    if (!any) REPLY("  none\n");
}

// THE SPOILS (the player 2026-12-14, to how alliances broke apart in history: "yes, start with 4, then 1 and 2" -
// this is 1). A player becomes another's vassal - a capitulation taken, a demand given in to, a treaty's item - and
// the lord alone has the prize: the vassal, its tribute, a share of its income. The lord's allies (allied both ways)
// that are at war with the vassal and fought it hold that against the lord, each by its part of the fighting: its
// kills of the vassal's and its losses to it (units, a building 3; SPOILS_MIN at least) of the whole side's, the
// lord's own included. An AI ally's opinion of the lord sinks by SPOILS_POINTS times its part (memory.c OP_SPOILS,
// the kind's weight by its greed); from a tenth of the fighting on, and with nothing shared, it says so (line
// they_keep_spoils, {enemy}: the vassal), and a human lord reads why (the system line spoils_resented) - a tribute mends it as any tribute does.
// AN AI LORD SHARES by its personality: attitude.share_spoils (worked out with the ally; eeaimod's 100% - greed) of
// the ally's part of the tribute the vassal paid goes on to the ally at once (treaty.c tr_pay: with the tribute's
// fee, as far as the lord's stock pays it; an AI ally takes it as any tribute - its opinion, its thanks; a human
// reads the system line spoils_share), line pass_on_spoils, and the ally's resentment is less by that share.
// Nothing paid, nothing to share: a vassal taken by a demand is the lord's alone.
// What follows is the others' business: the ally still at war with the vassal has an ally allied with its enemy
// (ALLIES OF ENEMIES: peace for the lord's sake, or it leaves the lord), and one that thinks ill enough of the lord
// sees it in another role. Tests: diplo spoils L V (nothing done: each ally's part, what it would get and think).
#define SPOILS_POINTS 40
#define SPOILS_MIN 5
internal uint32_t kills_weighed(int k, int v) {   // k's kills of v's: units, a building 3
    const uint32_t *r = g_kills[pslot(k)][pslot(v)];
    return K_MILITARY(r) + r[K_CIVIL] + 3 * r[K_BUILDINGS];
}
// v is lord's vassal now; paid[7] (may be NULL): what v paid the lord with it. out: the dry run (diplo spoils)
internal void spoils_taken(int lord, int v, const int *paid, char *out) {
    ee_player *pl = player_at(lord), *pv = player_at(v);
    if (!pl || !pv || !g_ai_diplomacy || TEAMS_LOCKED || scenario_game()) return;
    uint32_t f[PLAYER_SLOTS] = { 0 }, total = kills_weighed(lord, v) + kills_weighed(v, lord);
    int paid_total = 0, n = nplayers() < PLAYER_SLOTS ? nplayers() : PLAYER_SLOTS;
    for (int r = 2; r < 7 && paid; r++) paid_total += paid[r] > 0 ? paid[r] : 0;
    for (int o = 1; o < n; o++) {
        if (o == lord || o == v || !mutual(o, lord) || !at_war(o, v)) continue;
        f[o] = kills_weighed(o, v) + kills_weighed(v, o);
        if (f[o] < SPOILS_MIN) f[o] = 0;
        total += f[o];
    }
    if (out) REPLY("P%d takes P%d as its vassal, %d resources paid; the fighting (kills and losses, a building 3): its own %u of %u\n", lord, v,
                   paid_total, total ? kills_weighed(lord, v) + kills_weighed(v, lord) : 0, total);
    for (int o = 1; o < n; o++) {
        if (!f[o]) continue;
        ee_player *po = player_at(o);
        float part = (float)f[o] / (float)total, s = 0;
        int got[7] = { 0 }, got_total = 0;
        double sh = 0;
        if (mod_ai(lord) && paid_total > 0 && persona_value(pl, po, "attitude.share_spoils", &sh, NULL, 0) == 1 && sh > 0) {
            s = sh > 1 ? 1 : (float)sh;
            for (int r = 2; r < 7; r++) {
                int amount = paid[r] > 0 ? (int)((float)paid[r] * part * s) : 0;
                if (amount > 0 && (out || tr_pay(lord, o, r, amount))) got[r] = amount, got_total += amount;
            }
            if (!got_total) s = 0;
        }
        float d = -SPOILS_POINTS * part * (1 - s);
        if (out) {
            REPLY("  P%d (%s): %u, %.0f%% of the fighting - gets %d resources (the lord shares %.0f%%), opinion %+.1f times its weight\n", o,
                  mod_ai(o) ? "AI" : "human", f[o], part * 100, got_total, s * 100, mod_ai(o) ? d : 0);
            continue;
        }
        if (got_total) {
            persona_say(pl, L_PASS_ON_SPOILS, po, pv);
            if (mod_ai(o)) diplo_tribute(po, pl, got);
            else {
                char what[96];
                tribute_text(got, what, sizeof what);
                block_line(o, sysf("spoils_share", pl, po, pv, "tribute", what, NULL));
            }
        }
        if (mod_ai(o) && d < 0) {
            op_event(OP_SPOILS, o, lord, d, v);
            if (part >= 0.1f && !got_total) {   // (one that got a share has said its thanks)
                persona_say(po, L_THEY_KEEP_SPOILS, pl, pv);
                if (!g_players[lord]) block_line(lord, sysf("spoils_resented", po, pl, pv, NULL));
            }
        }
        if (g_log) fprintf(g_log, "# diplomacy: spoils: P%d took P%d as its vassal - its ally P%d did %.0f%% of the fighting (%u of %u): gets %d "
                           "of the %d resources paid (shared %.0f%%), opinion of P%d %.0f\n", lord, v, o, part * 100, f[o], total, got_total,
                           paid_total, s * 100, lord, mod_ai(o) ? g_opinion[o][lord] : 0);
    }
}

// PEACE TERMS (the AI voice, llm.c): what AI ai would take for peace with j right now, by the rules of peace_offer -
// the tribute that lifts its peace score above 0 through the opinion it buys (diplo_tribute: total of all resources /
// (20 + 0.8 x (100 - greed))), rounded up to 50, or why no price would do (fixed teams, a vassal, its pride's time
// after his declaration, a block veto, an opinion that can't rise far enough). 0 = not at war with him.
internal int peace_terms(int ai, int j, char *out, int cap) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    out[0] = 0;
    if (!pl || !pj || !stance_of(pl, j)) return 0;
    uint32_t now = game_time();
    if (TEAMS_LOCKED) { tsub(out, cap, "terms_teams", pl, pj, NULL); return 1; }
    if (is_vassal(ai)) {
        tsub(out, cap, "terms_vassal", pl, pj, NULL);
        return 1;
    }
    uint32_t hold = (uint32_t)trait(pl, T_PRIDE) * 3000u;
    if (g_war_since[ai][j] && now - g_war_since[ai][j] < hold) {
        unsigned m = (hold - (now - g_war_since[ai][j]) + 59999u) / 60000u;
        char n[16];
        tsub(out, cap, "terms_pride", pl, pj, "minutes_left", tnum(n, (int)m), NULL);
        return 1;
    }
    int own = 0;
    g_veto_quiet = 1;
    int veto = block_veto(ai, j, now, &own);
    g_veto_quiet = 0;
    if (veto) {
        tsub(out, cap, own ? "terms_veto_own" : "terms_veto_block", pl, pj, "ally", player_name(player_at(veto)), NULL);
        return 1;
    }
    float s = peace_score(pl, ai, j, now) + peace_quiet(pl, ai, j, now);   // (as a treaty's peace is answered: ai/quiet.c)
    if (s > 0) {
        tsub(out, cap, "terms_free", pl, pj, NULL);
        return 1;
    }
    float need = 1.0f - s, room = op_room(OP_TRIBUTE, ai, j, 1);   // what a tribute can still add (memory.c: its cap)
    if (need > room) {
        tsub(out, cap, "terms_none", pl, pj, NULL);
        return 1;
    }
    int price = ((int)(need * tribute_worth(pl)) + 49) / 50 * 50;
    char n[16];
    tsub(out, cap, "terms_price", pl, pj, "price", tnum(n, haggle_like(pl, price, 5)), NULL);   // (what it asks, not the least: it names it)
    return price;
}

// what AI ai would offer in a capitulation: a share of each resource by its caution and greed (out: [2..6])
internal int capit_offer(ee_player *pl, int *out) {
    int total = 0;
    float share = capit_share(pl);
    for (int r = 2; r < 7; r++) {
        int have = player_get_stock(pl, r);
        total += out[r] = have > 0 ? (int)((float)have * share) : 0;
    }
    return total;
}
// AI ai offers player best an alliance against lead (diplo_initiative; tests: diplo offer)
internal void offer_alliance(int ai, int best, int lead, uint32_t now) {
    ee_player *pl = player_at(ai);
    void *pj = player_at(best);
    g_offer_last[ai][best] = now;
    persona_say(pl, L_OFFER_ALLIANCE, pj, player_at(lead));
    if (mod_ai(best) && llm_ai_deciding() && llm_ai_offer(ai, best, 0, lead)) {   // the model answers (llm.c)
        g_offer_t[ai][best] = now ? now : 1;   // as to a human: it stands (OFFER_AI_MS); acceptance = allied
        g_offer_kind[ai][best] = 0;
        g_offer_vs[ai][best] = (uint8_t)lead;
        if (g_log) fprintf(g_log, "# diplomacy: P%d offers P%d (AI, the model decides) an alliance against P%d\n", ai, best, lead);
    } else if (mod_ai(best)) {   // an AI decides at once (its turn of peace_offer)
        float s = peace_score(pj, best, ai, now) + 15;
        if (g_log) fprintf(g_log, "# diplomacy: P%d offers P%d (AI) an alliance against P%d: score %.0f (P%d its %s, P%d its %s %+.0f)\n", ai, best, lead, s,
                           best, regard_role_key(ai, best), ai, regard_role_key(best, ai), regard_ally(pj, best, ai));
        if (s > 0) {
            make_peace(ai, best, now, REL_ALLIED);
            make_peace(best, ai, now, REL_ALLIED);
            persona_say(pj, L_ACCEPT_ALLIANCE, pl, player_at(lead));
        } else persona_say(pj, L_REFUSE_ALLIANCE, pl, player_at(lead));
    } else {                 // a human: the offer as a line; the AI fights on and turns allied when they do (it stands)
        g_offer_t[ai][best] = now ? now : 1;
        g_offer_kind[ai][best] = 0;
        g_offer_vs[ai][best] = (uint8_t)lead;
        offer_line(best, pl, sysf("alliance_offer", pl, player_at(best), player_at(lead), NULL));
        if (g_log) fprintf(g_log, "# diplomacy: P%d offers P%d (human) an alliance against P%d\n", ai, best, lead);
    }
}
// the rebellion of vassal ai: its line, war on its lord's side, free
internal void rebel_now(ee_player *pl, int ai, uint32_t now) {
    int l = g_lord[ai], blk[PLAYER_SLOTS];
    if (!l) return;
    persona_say(pl, L_BETRAY, player_at(l), NULL);
    if (blocks_on()) blocks_compute(blk);
    declare_war(ai, l, now);   // free
    if (blocks_on() && blk[l])   // the lord's whole block
        for (int k = 1; k < nplayers(); k++)
            if (k != ai && k != l && blk[k] == blk[l]) {
                declare_war(ai, k, now);
                g_mutual_prev[ai][k] = g_mutual_prev[k][ai] = 0;
            }
}
// A VASSAL'S RESENTMENT (the player 2026-12-15, of the ways alliances broke apart in history - 6, the allies turned
// into subjects: "yes, start with the exit, then 6 and 3"): serving costs a vassal's opinion of its lord each minute
// (the tick's minute: memory.c OP_SERVITUDE, 0.25 points and the percent of its income it pays / 50 - times the
// personality's memory.servitude.weight, its pride; to its cap), and what its lord does for it earns it back (its
// kills of the vassal's enemies: help; its gifts: tribute). One it has come to dislike it tells so once in a while
// (its line resent_lord) - a lord can lower the share, give, or fight its vassal's wars.
// A VASSAL'S REBELLION (every 60 s, in diplo_initiative): a vassal turns on its lord once it has served 10 minutes,
// by how it sees its lord - its personality's attitude.rebel_<role> (0 never: a lord it likes or trusts; a stronger
// one only when it dislikes it, the resentment's work) - and when the moment is there: it and those already at war
// with its lord are together 1 + (loyalty + 100 - pride) / 100 times as strong as its lord's side (the lord and its
// block) - loyalty 35 and pride 80 (Temur) 1.55 times, loyalty 0 and pride 100 once. Until 2026-12-15 it had to be
// that much stronger alone (and twice the margin), loyal under 50 and its lord in a role of the betray row - a lord
// was trusted and so a protector, a friend or a ward, none of them betrayed: 7 vassals in 8 games and never a
// rebellion. Then each minute with a chance of (100 - loyalty) x pride / 50000 (Temur 10%) times the role's cell:
// war on the lord's side, free (declare_war). Its traits, so it happens with or without the language model;
// constrained=0 lets the model rebel whenever it likes. Returns why not (NULL: it rebelled); dice 0: without the
// chance (diplo rebel A, tests).
internal const char *vassal_rebellion(ee_player *pl, int ai, uint32_t now, int dice) {
    static char why[120];
    int l = g_lord[ai], loy = trait(pl, T_LOYALTY), pride = trait(pl, T_PRIDE);
    void *pk = player_at(l);
    if (!is_vassal(ai) || !pk) return "no vassal";
    if (dice && regard_dislikes(ai, l) && g_mem.part[ai][l][OP_SERVITUDE] <= -5) persona_say(pl, L_RESENT_LORD, pk, NULL);   // (its cooldown)
    if (now - g_lord_since[ai] < 600000) return "served under 10 minutes";
    double share = 1;
    if (!regard_attitude(pl, ai, l, "rebel", &share) || share <= 0) {
        os_sprintf(why, "not a lord it sees as %s (rebel 0)", regard_role_key(ai, l));
        return why;
    }
    int blk[PLAYER_SLOTS] = { 0 };
    float side = power_of(l), with = power_of(ai), need = 1.0f + (float)(loy + 100 - pride) / 100.0f;
    if (blocks_on()) {
        blocks_compute(blk);
        if (blk[l]) {
            side = 0;
            for (int k = 1; k < nplayers(); k++) if (k != ai && blk[k] == blk[l]) side += power_of(k);
        }
    }
    for (int k = 1; k < nplayers() && k < PLAYER_SLOTS; k++) {   // those already at war with its lord: the moment
        ee_player *po = player_at(k);
        if (k != ai && k != l && po && !is_out(po) && !(blk[l] && blk[k] == blk[l]) && at_war(k, l)) with += power_of(k);
    }
    if (with < need * side) {
        os_sprintf(why, "too weak (power %d, with its lord's enemies %d, its lord's side %d, needs %d.%d times)", (int)power_of(ai),
                  (int)with, (int)side, (int)need, (int)(need * 10) % 10);
        return why;
    }
    if (dice && (double)(rnd_game32() % 100000u) >= (100 - loy) * pride * 2 * share) return "not this minute (chance)";
    if (dice && llm_propose(ai, l, P_REBEL, 0, now)) return "the model decides";
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min rebels: loyalty %d, pride %d, opinion of its lord %.0f (of that its service "
                       "%.0f), power %.0f, with its lord's enemies %.0f, vs its lord's side %.0f (needs %.1f times), its %s\n", ai, now / 60000.0,
                       loy, pride, g_opinion[ai][l], g_mem.part[ai][l][OP_SERVITUDE], power_of(ai), with, side, need, regard_role_key(ai, l));
    rebel_now(pl, ai, now);
    return NULL;
}
// the betrayal of ally j: its line, war on j - and with blocks on j's whole block (no one left to take sides)
internal void betray_now(ee_player *pl, int ai, int j, uint32_t now) {
    persona_say(pl, L_BETRAY, player_at(j), NULL);
    int blk[PLAYER_SLOTS];
    if (blocks_on()) blocks_compute(blk);
    declare_war(ai, j, now);
    if (blocks_on())
        for (int k = 1; k < nplayers(); k++)
            if (k != ai && k != j && blk[k] && blk[k] == blk[j]) {
                declare_war(ai, k, now);
                g_mutual_prev[ai][k] = g_mutual_prev[k][ai] = 0;
            }
}
// PEACE BROKEN (the player 2026-12-14, to "an AI never ends a peace: it declares war
// only by betraying an ally": "the peace-breaking rule first"). Peace is the neutral stance (a treaty's, a block's,
// an alliance left), and nothing ended one: the two were at peace for the rest of the game unless the other side
// declared war. Now, every 60 s in diplo_initiative: an AI turns on a player it has been at peace with - not allied -
// for PEACE_HOLD_MS by how it sees them: its personality's attitude.war_<role> (prey 200%, an enemy 100%, a nobody
// 50%, the others 0) times the betrayal's chance a minute, (100 - loyalty) x aggression / 100000. Not one of its own
// block (allies in common: it doesn't turn on its allies' allies; that link ends by a betrayal or an alliance left),
// not while an offer stands between the two, not while the peace is paid for (they pay it a tribute each
// minute or a share of their income - a treaty's -, or gave in to a threat of its THREAT_AGAIN_MS ago at most), and
// not while it is at war with someone no weaker than itself (no second front it can't afford). War on
// that player alone, begun by the AI (declare_war: the other side's record, the victim's opinion and answer as for
// any declaration - no betrayal, they were not allied); line break_peace. g_peace_since is read off the relations
// once a minute (peace_track: whoever made the peace - a treaty, a block, a save from before - it counts from the
// look that found it). peace_break_why: why not (NULL: it would - *chance per 100000 a minute; *front: nothing but
// the second front holds it back, the chance set all the same - what a bluffer threatens at). A claim on a mine of
// theirs adds to the share (ai/landclaim.c THE WAR FOR IT). Tests: diplo peace A
// (its peaces and why it keeps each), diplo break A B (now, without the dice).
// THE THREAT BEFORE IT (ai/treaty.c AN AI THREATENS): where the dice fall the AI may first ask for a tribute - of
// one far weaker a share of its income - "or else war" (attitude.threaten: the share of its peaces it ends so; one
// threat to a player per
// THREAT_AGAIN_MS) - accepted, the peace is paid for; refused, it declares the war at its next minute (threat_due,
// before anything else it does: its word), a bluff (attitude.bluff) lets the time run out. No end of the peace while
// its threat stands.
#define PEACE_HOLD_MS 600000u
internal void peace_track(int ai, uint32_t now) {
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        int at = j != ai && player_at(j) && relation_of(ai, j) == REL_NEUTRAL && relation_of(j, ai) == REL_NEUTRAL;
        if (!at) g_peace_since[ai][j] = 0;
        else if (!g_peace_since[ai][j]) g_peace_since[ai][j] = now ? now : 1;
    }
}
// what keeps AI ai's peace with j whatever it thinks of them (NULL: nothing)
internal const char *peace_kept(int ai, int j, uint32_t now) {
    static char why[64];
    ee_player *pj = j > 0 && j < PLAYER_SLOTS ? player_at(j) : NULL;
    if (!pj || j == ai || is_out(pj)) return "no player in the game";
    if (relation_of(ai, j) != REL_NEUTRAL || relation_of(j, ai) != REL_NEUTRAL) return "not at peace with it (peace is the neutral stance)";
    if (is_vassal(ai)) return "a vassal: its lord decides";
    if (!g_peace_since[ai][j] || now - g_peace_since[ai][j] < PEACE_HOLD_MS) {
        os_sprintf(why, "at peace under %d minutes", (int)(PEACE_HOLD_MS / 60000));
        return why;
    }
    if (blocks_on()) {
        int blk[PLAYER_SLOTS];
        blocks_compute(blk);
        if (blk[ai] && blk[ai] == blk[j]) return "of its own block (allies in common)";
    }
    if (g_offer_t[ai][j] || g_offer_t[j][ai]) return "an offer stands between the two";
    if (threat_open(ai, j)) return "its threat to them stands";
    if (treaty_share_of(j, ai)) return "paid for: they give it a share of their income";
    if (threat_paid(ai, j, now)) return "paid for: they gave in to its threat";
    return NULL;
}
// the second front it can't afford: at war with someone no weaker than itself (NULL: it isn't)
internal const char *peace_front(ee_player *pl, int ai) {
    static char why[128];
    int lead = strongest_enemy(pl, ai);
    if (!lead || power_of(lead) < power_of(ai)) return NULL;
    os_sprintf(why, "at war with P%d, no weaker than itself (power %d vs %d)", lead, (int)power_of(lead), (int)power_of(ai));
    return why;
}
internal const char *peace_break_why(ee_player *pl, int ai, int j, uint32_t now, double *chance, int *front) {
    static char why[96];
    double share;
    *chance = 0;
    *front = 0;
    const char *kept = peace_kept(ai, j, now), *busy;
    if (kept) return kept;
    if (!regard_attitude(pl, ai, j, "war", &share) || share < 0) share = 0;
    share += lc_war(pl, ai, j, now);   // a mine of theirs it claims (ai/landclaim.c THE WAR FOR IT)
    if (share <= 0) {
        os_sprintf(why, "not one it sees as %s (war 0)", regard_role_key(ai, j));
        return why;
    }
    busy = peace_front(pl, ai);
    *front = busy != NULL;
    *chance = (100 - trait(pl, T_LOYALTY)) * trait(pl, T_AGGRESSION) * share;
    return busy;
}
// kept: the war of its threat refused (threat_due), else the peace ended by itself
internal void peace_break(ee_player *pl, int ai, int j, uint32_t now, int kept) {
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min %s P%d (at peace since %.1f min, its %s, opinion %.0f, power %.0f vs %.0f)%s\n",
                       ai, now / 60000.0, kept ? "keeps its threat: war on" : "breaks its peace with", j, g_peace_since[ai][j] / 60000.0,
                       regard_role_key(ai, j), g_opinion[ai][j], power_of(ai), power_of(j), lc_res(ai, j) ? " - it claims a mine of theirs" : "");
    persona_say(pl, L_BREAK_PEACE, player_at(j), NULL);
    declare_war(ai, j, now);
    g_peace_since[ai][j] = 0;
}
// AN AI DEMANDS VASSALAGE (every 60 s in diplo_initiative when it has done nothing
// else that minute, of one player at most every DEMAND_MS): of an enemy it would have as a vassal for nothing
// (attitude.vassal_<role> above 0) once it is attitude.demand_vassal times as strong as they are (0: it never
// demands) - the weakest such first; not one its side can't stand (block_veto), not while an offer stands between
// the two, and only of one it is fighting (ai/quiet.c A QUIET WAR, war_fought: Livia demanded it four times of a
// player she had never fought - in a war nobody fights it offers peace, and at peace its protection). The asked
// AI answers as to the diplomacy screen's "becomes vassal" (treaty.c treaty_vassal_score: the
// demander's strength against its own, times its yield for the role it sees the demander in; above 0 yes): yes -
// allied, its vassal from now on, no tribute; no - the war goes on, and it thinks worse of the demander
// (OP_THREATENED). Lines demand_vassalage, accept_vassalage, refuse_vassalage. A human gets it as a standing
// offer (g_offer_kind 3; the system line vassal_demand, the diplomacy screen's card with Accept and Reject): the
// war goes on until they accept (offer_accept: allied, its vassal; line they_accept_vassalage), it is off without a line
// once the AI is no longer 3/4 of demand_vassal times as strong (offer_off). Tests: diplo demand A B.
// THE SHARE WITH IT (the player 2026-12-14: an income share "fits well with vassals, i wouldt put it in directly
// but make it a common demand from the ai for vassalage"): the demander asks attitude.demand_share of what they
// gather too (treaty.c share_asked; eeaimod's 25%). An AI weighs both together (the vassal's score and the share's:
// treaty.c share_score) - one that would be the vassal but not at that price becomes it without the share: the
// demander wanted the vassal for nothing. A human's standing offer carries it (the system line vassal_demand_share,
// the card's second item; offer_accept sets it). It runs as any share: until a treaty of the two sets another, or a
// war - the vassal's rebellion.
#define DEMAND_MS 600000u
internal void demand_vassalage(int ai, int j, uint32_t now) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    const char *hard = NULL;
    if (!pl || !pj) return;
    g_demand_last[ai][j] = now ? now : 1;
    persona_say(pl, L_DEMAND_VASSALAGE, pj, NULL);
    int share = share_asked(ai, j, "attitude.demand_share");   // THE SHARE WITH IT
    if (!mod_ai(j)) {   // a human: it stands (STANDING OFFERS)
        char pct[8];
        snprintf(pct, sizeof pct, "%d%%", share);
        g_offer_t[ai][j] = now ? now : 1;
        g_offer_kind[ai][j] = 3;
        g_offer_vs[ai][j] = 0;
        share_ask(ai, j, share);
        offer_line(j, pl, share ? sysf("vassal_demand_share", pl, pj, NULL, "share", pct, NULL) : sysf("vassal_demand", pl, pj, NULL, NULL));
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min demands vassalage of P%d (human), with %d%% of what it gathers: power %.0f vs "
                           "%.0f, its %s - it stands\n", ai, now / 60000.0, j, share, power_of(ai), power_of(j), regard_role_key(ai, j));
        return;
    }
    float s = treaty_vassal_score(j, ai, &hard), with = share ? s + share_score(j, j, ai, share) : s;
    if (s > 0 && block_veto(j, ai, now, NULL)) s = -1;   // its side and the demander's can't be one block
    if (s <= 0 || with <= 0) share = 0;   // (the vassal alone, when it would be that)
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min demands vassalage of P%d (AI): power %.0f vs %.0f, its %s; P%d answers: "
                       "score %.0f%s%s, with the share asked %.0f - %d%% of what it gathers (P%d its %s)\n", ai, now / 60000.0, j, power_of(ai),
                       power_of(j), regard_role_key(ai, j), j, s, hard ? ", " : "", hard ? hard : "", with, share, ai, regard_role_key(j, ai));
    if (s > 0) {
        make_peace(j, ai, now, REL_ALLIED);
        make_peace(ai, j, now, REL_ALLIED);
        g_offer_t[ai][j] = g_offer_t[j][ai] = 0;
        g_lord[j] = ai;
        g_lord_since[j] = now ? now : 1;
        if (share) share_set(j, ai, share);
        op_event(OP_SURRENDER, ai, j, 10, 0);
        persona_say(pj, L_ACCEPT_VASSALAGE, pl, NULL);
        spoils_taken(ai, j, NULL, NULL);   // (THE SPOILS: its allies that fought j too)
    } else {
        op_event(OP_THREATENED, j, ai, -5, 0);
        persona_say(pj, L_REFUSE_VASSALAGE, pl, NULL);
    }
}
// whom AI ai would demand vassalage of now (0 no one): see demand_vassalage
internal int demand_whom(ee_player *pl, int ai, uint32_t now) {
    int best = 0;
    for (int j = 1; j < nplayers(); j++) {
        ee_player *pj = player_at(j);
        double at, v;
        if (!pj || j == ai || is_out(pj) || !stance_of(pl, j) || !stance_of(pj, ai) || is_vanilla_idx(j) || is_vassal(j)) continue;
        if (g_offer_t[ai][j] || g_offer_t[j][ai]) continue;
        if (g_demand_last[ai][j] && now - g_demand_last[ai][j] < DEMAND_MS) continue;
        if (!war_fought(ai, j)) continue;   // no fighting between the two: nothing won to demand it by (ai/quiet.c)
        if (persona_value(pl, pj, "attitude.demand_vassal", &at, NULL, 0) != 1 || at <= 0) continue;
        if (power_of(ai) < (float)at * power_of(j)) continue;
        if (!regard_attitude(pl, ai, j, "vassal", &v) || v <= 0) continue;
        if (block_veto(ai, j, now, NULL)) continue;
        if (!best || power_of(j) < power_of(best)) best = j;
    }
    return best;
}
// THE EXIT (the player 2026-12-15: "yes, start with the exit, then 6 and 3"): an AI ends an alliance it sees no reason
// for any more - no war: the two at peace (treaty.c tr_leave; the other thinks worse of it, memory.c
// OP_LEFT_ALLIANCE). Until then an ally was left only over an ally of an enemy (ALLIES OF ENEMIES) or turned on in a
// betrayal, which takes a victim under half the AI's strength: an AI whose trust had run out (regard.c TRUST NEEDS A
// COMMON CAUSE) saw its ally as a rival or a threat and stayed - 21 times in 8 games, and not one alliance ended for
// it. By how it sees the ally: its personality's attitude.leave_<role> (0 never: the liked roles) times its chance a
// minute, (100 - loyalty) / 10 percent. An ally it doesn't dislike only once their cause is gone (cause_holds: no
// common enemy for its regard.common_cause minutes - a young alliance against someone, its trust not earned yet,
// is a rival's too and is not left for that). Not within EXIT_ALLIED_MS of the alliance, not its lord or vassal, not
// one that pays it a share of its income, not while a threat between the two stands, and not while both are at war
// with someone no weaker than the AI itself (it needs the ally, whatever it thinks of it). Its line end_alliance.
// What comes after is the peace's own business (PEACE BROKEN, the alliances against a leader).
// Tests: diplo exit A (each ally: would it leave, why not), diplo exit A B (now, without the chance).
#define EXIT_ALLIED_MS 600000u
// THE UNEQUAL BURDEN (the player 2026-12-15: "yes, start with the exit, then 6 and 3" - 3 of the ways alliances broke
// apart in history, the ally that lets the other do the fighting): an ally's kills of the AI's enemies earn it the
// AI's opinion (memory.c help) - one that kills none while the AI bleeds earned nothing and lost nothing. Now
// (the tick's minute) g_ally_idle[ai][j] counts the minutes in which the AI lost BURDEN_BLEED units or more (a
// building 3) to its enemies and its ally j killed none of them; any kill of j's ends the count. Past
// BURDEN_IDLE_MIN each such minute costs j a point of the AI's opinion (memory.c OP_IDLE_ALLY, times the
// personality's memory.idle_ally.weight, to its cap), and as it begins the AI says so (its line complain_to_ally, {enemy}:
// to whom it loses the most). Not a lord or vassal (a vassal pays, a lord is served), not a seat outside the
// blocks, not an ally under a quarter of the AI's strength (it has nothing to send). What follows is the opinion's:
// an ally it comes to dislike it leaves (THE EXIT) once it no longer needs it, or turns on.
#define BURDEN_BLEED 2
#define BURDEN_IDLE_MIN 5
internal uint8_t g_ally_idle[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: the minutes AI ai has bled with its ally j killing none of its enemies - saved
internal void burden_minute(ee_player *pl, int ai, int j, int help, int bleed, int foe, uint32_t now) {
    if (!allied_with(ai, j) || !block_member(j) || g_lord[ai] == j || g_lord[j] == ai || power_of(j) * 4 < power_of(ai)) {
        g_ally_idle[ai][j] = 0;
        return;
    }
    if (help) { g_ally_idle[ai][j] = 0; return; }
    if (bleed < BURDEN_BLEED || !foe) return;
    if (g_ally_idle[ai][j] < 250) g_ally_idle[ai][j]++;
    if (g_ally_idle[ai][j] <= BURDEN_IDLE_MIN) return;
    int began = g_ally_idle[ai][j] == BURDEN_IDLE_MIN + 1;
    op_lasting(OP_IDLE_ALLY, ai, j, -1, foe, began);
    if (!began) return;
    if (g_log) fprintf(g_log, "# diplomacy: burden: P%d at %.1f min: its ally P%d has killed none of its enemies for %d minutes of its "
                       "losses (this minute %d, most to P%d) - opinion %.0f\n", ai, now / 60000.0, j, BURDEN_IDLE_MIN, bleed, foe, g_opinion[ai][j]);
    persona_say(pl, L_COMPLAIN_TO_ALLY, player_at(j), player_at(foe));
}
// may AI ai leave its alliance with j? NULL yes (*chance: a minute's, per 100000), else why not
internal const char *exit_why(ee_player *pl, int ai, int j, uint32_t now, double *chance) {
    static char why[120];
    ee_player *pj = player_at(j);
    double share = 0;
    *chance = 0;
    if (!pj || j == ai || is_out(pj) || !allied_with(ai, j)) return "no ally";
    if (g_lord[ai] == j || g_lord[j] == ai) return "lord and vassal";
    if (!g_ally_since[ai][j] || now - g_ally_since[ai][j] < EXIT_ALLIED_MS) return "allied under 10 minutes";
    if (treaty_share_of(j, ai)) return "they give it a share of their income";
    if (threat_open(ai, j) || threat_open(j, ai)) return "a threat between the two stands";
    for (int e = 1; e < nplayers() && e < PLAYER_SLOTS; e++) {
        ee_player *pe = player_at(e);
        if (e == ai || e == j || !pe || is_out(pe) || !at_war(ai, e) || !at_war(j, e) || power_of(e) < power_of(ai)) continue;
        os_sprintf(why, "it needs them against P%d (power %d, its own %d)", e, (int)power_of(e), (int)power_of(ai));
        return why;
    }
    if (!regard_dislikes(ai, j) && cause_holds(ai, j)) return "a common enemy (or one until lately), and no grudge";
    if (!regard_attitude(pl, ai, j, "leave", &share) || share <= 0) {
        os_sprintf(why, "an ally it sees as %s (leave 0)", regard_role_key(ai, j));
        return why;
    }
    *chance = (100 - trait(pl, T_LOYALTY)) * 100.0 * share;
    return NULL;
}
internal void exit_now(ee_player *pl, int ai, int j, uint32_t now) {
    if (g_log) fprintf(g_log, "# diplomacy: exit: P%d at %.1f min ends its alliance with P%d (its %s, opinion %.0f, trust %d, power %.0f vs "
                       "%.0f)\n", ai, now / 60000.0, j, regard_role_key(ai, j), g_opinion[ai][j], regard_trust(ai, j), power_of(ai), power_of(j));
    persona_say(pl, L_END_ALLIANCE, player_at(j), NULL);
    tr_leave(ai, j);
}
// AI ai's minute: 1 when it left an alliance
internal int exit_pass(ee_player *pl, int ai, uint32_t now) {
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        double chance;
        if (exit_why(pl, ai, j, now, &chance) || (double)(rnd_game32() % 100000u) >= chance) continue;
        exit_now(pl, ai, j, now);
        return 1;
    }
    return 0;
}
// diplo exit A: AI A's allies and what it would do - nothing done
internal void exit_dump(char *out, int ai) {
    ee_player *pl = ai > 0 && ai < PLAYER_SLOTS ? player_at(ai) : NULL;
    if (!pl || !mod_ai(ai)) { REPLY("error: diplo exit A [B] - an AI of the mod\n"); return; }
    REPLY("P%d's allies (loyalty %d):\n", ai, trait(pl, T_LOYALTY));
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        double chance;
        if (j == ai || !player_at(j) || !allied_with(ai, j)) continue;
        const char *why = exit_why(pl, ai, j, game_time(), &chance);
        if (why) REPLY("  P%d (its %s, opinion %.0f): stays - %s\n", j, regard_role_key(ai, j), g_opinion[ai][j], why);
        else REPLY("  P%d (its %s, opinion %.0f): would leave, %.1f%% a minute\n", j, regard_role_key(ai, j), g_opinion[ai][j], chance / 1000);
    }
}

// AI ai's own initiative (every 60 s)
internal void diplo_initiative(ee_player *pl, int ai, uint32_t now) {
    if (!g_ai_diplomacy || TEAMS_LOCKED || scenario_game() || now < 600000) return;
    if (is_vassal(ai)) { vassal_rebellion(pl, ai, now, 1); return; }
    int due = threat_due(ai);   // its threat refused, no bluff: the war, before anything else (ai/treaty.c AN AI THREATENS)
    if (due) { peace_break(pl, ai, due, now, 1); return; }
    if (wn_diplo(pl, ai, now)) return;   // another side about to win by its Wonders (ai/wonders.c)
    int lead = strongest_enemy(pl, ai);
    // alliance against the leader (decide seek_ally: me = pl, enemy = the leader; ally_score: them = the candidate)
    ee_player *pe = lead ? player_at(lead) : NULL;
    if (lead && persona_decide(pl, D_SEEK_ALLY, NULL, pe) != 0) {
        int best = 0;
        double bs = -20;
        for (int j = 1; j < nplayers(); j++) {
            void *pj = player_at(j);
            if (!pj || j == ai || j == lead || is_out(pj) || !stance_of(pl, j) || !stance_of(pj, lead) || is_vanilla_idx(j) || !have_met(ai, j)) continue;
            if (g_pressure[ai][j] >= 10) continue;   // not the one whose army is in its base right now
            if (g_offer_t[ai][j] || (g_offer_last[ai][j] &&
                                     now - g_offer_last[ai][j] < (600000u << (g_offer_ignored[ai][j] < 2 ? g_offer_ignored[ai][j] : 2))))
                continue;
            double sc = persona_decide(pl, D_ALLY_SCORE, pj, pe) + regard_ally(pl, ai, j);
            if (sc <= bs || block_veto(ai, j, now, NULL)) continue;   // not with someone its side can't stand
            bs = sc; best = j;
        }
        if (best) {
            if (!llm_propose(ai, best, P_ALLY, lead, now)) offer_alliance(ai, best, lead, now);
            return;
        }
    }
    // betrayal of a weak ally
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        if (!pj || j == ai || is_out(pj) || stance_of(pl, j) || !g_ally_since[ai][j] || now - g_ally_since[ai][j] < 600000) continue;
        if (g_rel_two_sided && !allied_with(ai, j)) continue;   // at peace only (neutral): no ally to betray - PEACE BROKEN's
        if (g_lord[ai] == j) continue;   // capitulated to j: keeps its word
        if (treaty_share_of(j, ai)) continue;   // j gives it a share of its income: paid for, as a peace (PEACE BROKEN)
        // with blocks: the victim's whole block (everyone the AI is linked with through j) - its power, its lord
        int blk[PLAYER_SLOTS], lord_in = 0;
        float bpow = power_of(j);
        if (blocks_on()) {
            blocks_compute(blk);
            bpow = 0;
            for (int k = 1; k < nplayers(); k++)
                if (k != ai && blk[k] && blk[k] == blk[j]) { bpow += power_of(k); if (g_lord[ai] == k) lord_in = 1; }
        }
        if (lord_in || bpow * 2 > power_of(ai)) continue;
        // whom it would turn on: the one it sees in a role its attitude record gives a share for (times its chance;
        // a ward, a friend: none)
        double share = 1;
        if (!regard_attitude(pl, ai, j, "betray", &share) || share <= 0) continue;
        double chance = (100 - trait(pl, T_LOYALTY)) * trait(pl, T_AGGRESSION) * share;   // per 100000
        if ((double)(rnd_game32() % 100000u) >= chance) continue;
        if (llm_propose(ai, j, P_BETRAY, 0, now)) return;   // the model decides (towards the local player)
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min betrays P%d (opinion %.0f, power %.0f vs %.0f, its %s)\n",
                           ai, now / 60000.0, j, g_opinion[ai][j], g_ws.power[ai], bpow, regard_role_key(ai, j));
        betray_now(pl, ai, j, now);
        return;

    }
    if (exit_pass(pl, ai, now)) return;   // THE EXIT: an alliance it sees no reason for any more
    for (int j = 1; j < nplayers(); j++) {   // PEACE BROKEN, and THE THREAT BEFORE IT
        double chance, th = 0, bl = 0;
        int front;
        ee_player *pj = player_at(j);
        if (peace_break_why(pl, ai, j, now, &chance, &front) && !front) continue;
        if (persona_value(pl, pj, "attitude.bluff", &bl, NULL, 0) != 1 || bl < 0) bl = 0;
        if (front) chance *= bl > 1 ? 1 : bl;   // a war it can't afford: threatened only, and only by one who bluffs
        if ((double)(rnd_game32() % 100000u) >= chance) continue;
        if (persona_value(pl, pj, "attitude.threaten", &th, NULL, 0) != 1) th = 0;
        if (threat_may(ai, j, now) && (front || (double)(rnd_game32() % 1000u) < th * 1000)
            && threat_make(ai, j, now, front || (double)(rnd_game32() % 1000u) < bl * 1000, NULL)) return;
        if (front) continue;
        peace_break(pl, ai, j, now, 0);
        return;
    }
    int whom = demand_whom(pl, ai, now);
    if (whom) { demand_vassalage(ai, whom, now); return; }
    quiet_pass(pl, ai, now);   // A QUIET WAR (ai/quiet.c): peace offered where nobody fights, its protection to a weaker friend at peace
}

// situations worth a line (every 10 s, after the scan)
internal struct {   // per AI: what it has said / seen (reset by diplo_new_game)
    int last_epoch[PLAYER_SLOTS], last_buildings[PLAYER_SLOTS], said_desperate[PLAYER_SLOTS], said_greeting[PLAYER_SLOTS], said_defeat[PLAYER_SLOTS], was_out[PLAYER_SLOTS];
    int hurt[PLAYER_SLOTS][2];   // the damage it had taken from the other players at the last two looks (diplo_hurt)
    int attacked[PLAYER_SLOTS], was_ahead[PLAYER_SLOTS];
    int mood[PLAYER_SLOTS];   // -1 losing, 0, 1 winning (lines when it changes)
    uint32_t last_min[PLAYER_SLOTS], last_sit[PLAYER_SLOTS];
} g_sit;
// the damage the player has taken from the other players over the game (the game adds every hit's by the hitter's
// index: damage_by, the world's 0 left out)
internal int diplo_hurt(const ee_player *pl, int ai) {
    int n = 0;
    for (int j = 1; j < PLAYER_SLOTS; j++) if (j != ai) n += player_get_damage_by(pl, j);
    return n;
}
internal int g_sit_looked;   // AIs past their first look (bits; reset by diplo_new_game, not saved)
internal void diplo_situations(ee_player *pl, int ai, uint32_t now) {
    if (!g_sit.said_greeting[ai] && now >= 20000 + (uint32_t)ai * 4000u) {   // at the start only, not after a load
        g_sit.said_greeting[ai] = 1;
        if (now < 90000) persona_say(pl, L_GREETING, NULL, NULL);
    }
    int e = current_epoch(pl);
    if (g_sit.last_epoch[ai] >= 0 && e > g_sit.last_epoch[ai]) persona_say(pl, L_EPOCH_UP, NULL, NULL);
    g_sit.last_epoch[ai] = e;
    if (g_ws.close[ai] >= 5 && !g_sit.attacked[ai]) persona_say(pl, L_UNDER_ATTACK, NULL, NULL);   // when it starts
    g_sit.attacked[ai] = g_ws.close[ai] >= 3;
    // a building lost: fewer than at the last look, and hit by another player since the one before - the AI takes
    // its own down too (clearing ground, spent walls, a town's unbuilt, a Settlement too many), and an ally mourned
    // those in peace (GitHub issue 13: "That was my favourite building" with no fight anywhere)
    int hurt = diplo_hurt(pl, ai);
    if (!g_sit.last_buildings[ai]) g_sit.hurt[ai][0] = g_sit.hurt[ai][1] = hurt;   // the first look (a new game, a load)
    if (g_sit.last_buildings[ai] && g_ws.buildings[ai] < g_sit.last_buildings[ai] && hurt > g_sit.hurt[ai][1])
        persona_say(pl, L_BUILDING_LOST, NULL, NULL);
    g_sit.hurt[ai][1] = g_sit.hurt[ai][0], g_sit.hurt[ai][0] = hurt;
    g_sit.last_buildings[ai] = g_ws.buildings[ai];
    if (!g_sit.said_desperate[ai] && g_ws.peak[ai] >= 10 && g_ws.buildings[ai] * 10 < g_ws.peak[ai] * 4) {
        g_sit.said_desperate[ai] = 1;
        persona_say(pl, L_DESPERATE, NULL, NULL);
    }
    int lead = strongest_enemy(pl, ai);
    if (lead) {
        float r = power_of(ai) / power_of(lead);
        int m = r > 2.0f ? 1 : r < 0.5f ? -1 : (g_sit.mood[ai] == 1 && r > 1.5f) ? 1 : (g_sit.mood[ai] == -1 && r < 0.67f) ? -1 : 0;
        if (m != g_sit.mood[ai] && m) persona_say(pl, m > 0 ? L_WINNING : L_LOSING, player_at(lead), NULL);
        g_sit.mood[ai] = m;
        int ahead = g_ws.epoch[lead] > e;   // when the strongest enemy gets ahead
        if (ahead && !g_sit.was_ahead[ai]) persona_say(pl, L_ENEMY_AHEAD, player_at(lead), NULL);
        g_sit.was_ahead[ai] = ahead;
    }
    // the first look after the game start or a load only notes who is out: a save without its .ageofai (g_sit not
    // restored) had every AI announce the old defeats
    int quiet = !(g_sit_looked >> ai & 1);
    g_sit_looked |= 1 << ai;
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        int out = is_out(pj);
        if (out && !quiet && !(g_sit.was_out[ai] & (1 << j)) && pj && j != ai)
            persona_say(pl, stance_of(pl, j) ? L_ENEMY_DEFEATED : L_ALLY_DEFEATED, pj, NULL);
        if (out) g_sit.was_out[ai] |= 1 << j;
    }
}

// capitulation (every 10 s, after the scan; see the header)
// the tribute stays in its stock while the offer stands: the AI fights on and spends what it needs (holding it back
// would starve an offer that stands for good), so whoever waits gets what is left of it
#define CAPIT_MIN 1.2f     // never to an attacker under this many times its own power
#define CAPIT_NEVER 1e9f   // ... and to one it sees in a role its attitude record has 0 for, at no superiority
// the power of attacker a over AI ai's own that makes it capitulate: pride holds out, caution gives in -
// divided by what it would yield to one it sees as it sees a (attitude.yield_<role>)
internal float capit_need(ee_player *pl, int ai, int a) {
    float need = 1.5f + (float)trait(pl, T_PRIDE) / 20.0f - (float)trait(pl, T_CAUTION) / 50.0f;
    if (need < 1.5f) need = 1.5f;
    double y;
    if (!regard_attitude(pl, ai, a, "yield", &y)) return need;   // no role for a yet: its traits alone
    if (y <= 0) return CAPIT_NEVER;
    need /= (float)y;
    return need < CAPIT_MIN ? CAPIT_MIN : need;
}
internal int pay_promise(int ai, int j, int *paid) {   // what was offered, as far as the stock still has it
    ee_player *pl = player_at(ai), *pj = player_at(j);
    int total = 0;
    if (paid) memset(paid, 0, 7 * sizeof *paid);
    if (pl && pj) {
        for (int r = 2; r < 7; r++) {   // the stock by index: OpenEE64 keeps it as longs
            int have = player_get_stock(pl, r), n = g_promise[ai][r] < have ? g_promise[ai][r] : have;
            if (n <= 0) continue;
            player_set_stock(pl, r, player_get_stock(pl, r) - n);
            player_set_stock(pj, r, player_get_stock(pj, r) + n);
            total += n;
            if (paid) paid[r] = n;
        }
    }
    memset(g_promise[ai], 0, sizeof g_promise[ai]);
    hist_tribute(ai, j, total);
    return total;
}
// AI conqueror a's answer to the capitulation of ai with `total` resources - above 0 it takes it: what one it sees
// as it sees ai is worth to it as a vassal (attitude.vassal_<role>) plus the tribute's worth to it (*gain), the
// same points; without a role for ai yet its peace score instead
internal float capit_answer(ee_player *pa, int a, int ai, int total, uint32_t now, float *gain) {
    double v;
    *gain = (float)total / tribute_worth(pa);
    if (regard_attitude(pa, a, ai, "vassal", &v)) return (float)(v * 100) + *gain;
    return peace_score(pa, a, ai, now) + *gain;
}
internal void capitulate(ee_player *pl, int ai, int a, uint32_t now) {
    void *pa = player_at(a);
    int total = capit_offer(pl, g_promise[ai]);
    float share = capit_share(pl);
    g_capit_last[ai] = now ? now : 1;
    memcpy(g_say_tribute, g_promise[ai], sizeof g_say_tribute);
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min capitulates to P%d (%s): %d resources (%.0f%%), power %.0f vs %.0f "
                       "(needs %.1f times, its %s), %d of its soldiers at home, buildings %d of %d at the peak\n", ai, now / 60000.0, a,
                       g_players[a] ? "AI" : "human", total, share * 100, g_ws.power[ai], g_ws.power[a], capit_need(pl, ai, a),
                       regard_role_key(ai, a), g_ws.close_by[ai][a],
                       g_ws.buildings[ai], g_ws.peak[ai]);
    persona_say(pl, L_CAPITULATE, pa, NULL);
    if (mod_ai(a) && llm_ai_deciding() && llm_ai_offer(ai, a, 1, 0)) {   // the model answers: as to a human (below)
        g_offer_t[ai][a] = now ? now : 1;
        g_offer_kind[ai][a] = 1;
        g_offer_vs[ai][a] = 0;
        return;
    }
    if (mod_ai(a)) {   // an AI conqueror decides at once: peace score + what the tribute is worth to it
        float gain, s = capit_answer(pa, a, ai, total, now, &gain);
        if (s > 0 && block_veto(ai, a, now, NULL)) s = -1;   // its side and the capitulating side can't be one block
        if (g_log) fprintf(g_log, "# diplomacy: P%d answers: score %.0f (tribute worth %.0f; a vassal it sees as %s)\n", a, s, gain,
                           regard_role_key(a, ai));
        if (s > 0) {
            int paid[7];
            make_peace(ai, a, now, REL_ALLIED);
            make_peace(a, ai, now, REL_ALLIED);
            pay_promise(ai, a, paid);
            op_event(OP_SURRENDER, a, ai, gain, 0);
            g_lord[ai] = a;
            g_lord_since[ai] = now ? now : 1;
            persona_say(pa, L_ACCEPT_PEACE, pl, NULL);
            spoils_taken(a, ai, paid, NULL);   // (THE SPOILS: the conqueror's allies that fought it too)
        } else {
            memset(g_promise[ai], 0, sizeof g_promise[ai]);
            persona_say(pa, L_REFUSE_PEACE, pl, NULL);
        }
        return;
    }
    g_offer_t[ai][a] = now ? now : 1;   // a human: it fights on until they turn allied (STANDING OFFERS)
    g_offer_kind[ai][a] = 1;
    g_offer_vs[ai][a] = 0;
    char what[96];
    tribute_text(g_promise[ai], what, sizeof what);
    offer_line(a, pl, sysf("capitulation", pl, player_at(a), NULL, "tribute", what, NULL));
}
// j accepts AI ai's standing offer (STANDING OFFERS): the diplomacy screen's Accept (ai/treaty.c), j's stance set
// allied (treaty_requests), an AI's model (llm.c) or the rules in its place - a capitulation: allied, ai its vassal,
// its tribute paid; an alliance (against someone): allied; a peace (the model's, a block's, a quiet war's): neutral;
// its protection offered at peace (ai/quiet.c): as its demand given in to, but a deal made to the AI's memory - no
// surrender
internal void offer_accept(int ai, int j, uint32_t now) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    if (!pl || !pj || !g_offer_t[ai][j]) return;
    int capit = g_offer_kind[ai][j] == 1, unity = g_offer_kind[ai][j] == 2, vs = g_offer_vs[ai][j];
    int protect = g_offer_kind[ai][j] == 5, demand = g_offer_kind[ai][j] == 3 || protect, calm = g_offer_kind[ai][j] == 4;
    g_offer_t[ai][j] = 0;
    g_offer_ignored[ai][j] = 0;
    if (demand) {   // j gives in to its demand: allied, j its vassal - with the share of its income the demand asked
        int share = share_ask_of(ai, j);
        make_peace(ai, j, now, REL_ALLIED);
        g_lord[j] = ai;
        g_lord_since[j] = now ? now : 1;
        g_war_since[ai][j] = g_war_since[j][ai] = 0;
        if (share > treaty_share_of(j, ai)) share_set(j, ai, share);
        share_ask(ai, j, 0);
        op_event(protect ? OP_DEAL : OP_SURRENDER, ai, j, protect ? 5 : 10, 0);
        persona_say(pl, L_THEY_ACCEPT_VASSALAGE, pj, NULL);
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min: P%d %s - its vassal, %d%% of what it gathers\n", ai,
                           now / 60000.0, j, protect ? "takes its protection" : "gives in to its demand", treaty_share_of(j, ai));
        spoils_taken(ai, j, NULL, NULL);
    } else if (capit) {
        make_peace(ai, j, now, REL_ALLIED);   // it fought on until now
        int paid_total = pay_promise(ai, j, g_say_tribute);
        g_lord[ai] = j;
        g_lord_since[ai] = now ? now : 1;
        g_war_since[ai][j] = g_war_since[j][ai] = 0;
        op_event(OP_SPARED, ai, j, 20, 0);
        persona_say(pl, L_THEY_ACCEPT_CAPITULATION, pj, NULL);
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min: P%d accepts the capitulation, %d resources paid\n", ai, now / 60000.0, j, paid_total);
        int paid[7];   // (g_say_tribute is the lines')
        memcpy(paid, g_say_tribute, sizeof paid);
        spoils_taken(j, ai, paid, NULL);
    } else {   // an alliance against vs, else a peace
        make_peace(ai, j, now, vs ? REL_ALLIED : REL_NEUTRAL);
        // {enemy}: whom the alliance is against (a peace: no line - the system line says they are at peace)
        if (vs && !calm) persona_say(pl, L_THEY_ACCEPT_ALLIANCE, pj, player_at(vs));
        if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min: P%d accepts the %s\n", ai, now / 60000.0, j,
                           unity ? "block peace" : vs ? "alliance" : "peace");
    }
    if (j == own_player()) { char e[300]; tsub(e, sizeof e, "ev_accepted_offer", pl, pj, NULL); llm_happened(ai, "%s", e); }
}
// AN AI'S OFFER TO AN AI, ANSWERED BY THE MODEL ([llm] llm_ai_decide): it stands like an offer to a human (g_offer_t,
// OFFER_AI_MS; accepted: offer_accept). Refused: it runs out now.
internal void offer_refused(int from, int to) {
    uint32_t now = game_time();
    hist_refused(to, from);
    if (g_offer_t[from][to]) {   // run out at the next look: now - t past OFFER_AI_MS (unsigned: early in a game too -
        uint32_t t = now - OFFER_AI_MS - 1u;   // 1 stood 2 more minutes there)
        g_offer_t[from][to] = t ? t : 0xFFFFFFFFu;   // 0 = no offer
    }
}
// STANDING OFFERS (see the header): why AI ai's pending offer to j is off now, NULL while it stands; *quiet: it ends
// without a line (the two are allied by another way, j is out, or the block it was about is gone); *line: an
// alliance offer's line by its reason - they_ignore_offer (no answer: j let it run out), they_ally_with_enemy (j sided with
// the enemy it was against), withdraw_offer (the AI's own peace with that enemy: nothing j did)
internal const char *offer_off(int ai, int j, uint32_t now, int *quiet, int *line) {
    ee_player *pl = player_at(ai), *pj = player_at(j);
    int vs = g_offer_vs[ai][j];
    *quiet = 1, *line = L_THEY_IGNORE_OFFER;
    if (!pl || !pj || is_out(pj)) return "out of the game";
    if (g_offer_kind[ai][j] == 5) {   // its protection, offered at peace (ai/quiet.c): while the two are at peace and it is still that far ahead
        double at;
        if (g_lord[j] == ai) return "its vassal already";
        if (relation_of(ai, j) != REL_NEUTRAL || relation_of(j, ai) != REL_NEUTRAL) return "no longer at peace";
        if (is_vassal(ai) || is_vassal(j)) return "a vassal now";
        if (persona_value(pl, pj, "attitude.demand_vassal", &at, NULL, 0) != 1 || at <= 0) return "it takes no vassals any more";
        if (power_of(ai) < 0.75f * (float)at * power_of(j)) return "no longer far enough ahead";
        *quiet = 0;
        return now - g_offer_t[ai][j] > OFFER_HUMAN_MS ? "no answer" : NULL;
    }
    if (!stance_of(pl, j)) return "allied already";
    *quiet = 0;
    if (mod_ai(j)) return now - g_offer_t[ai][j] > OFFER_AI_MS ? "no answer" : NULL;
    if (g_offer_kind[ai][j] == 2) {   // peace for an ally's sake (ALLIES OF ENEMIES): while the two have an ally in common
        *quiet = 1;
        if (!blocks_on()) return "no blocks";
        for (int a = 1; a < nplayers() && a < PLAYER_SLOTS; a++)
            if (a != ai && a != j && mutual(ai, a) && mutual(a, j)) return NULL;
        return "no ally in common any more";
    }
    if (is_vassal(ai)) { *quiet = 1; return "a vassal now"; }   // (its lord's business now: said when it submitted)
    if (g_offer_kind[ai][j] == 4) {   // its peace in a quiet war (ai/quiet.c): while nobody fights
        if (war_quiet_why(ai, j, now)) { *quiet = 1; return "no quiet war any more"; }
        return now - g_offer_t[ai][j] > OFFER_HUMAN_MS ? "no answer" : NULL;
    }
    if (g_offer_kind[ai][j] == 3) {   // its demand: while it is still that far ahead (3/4 of the ratio it demands at)
        double at;
        *quiet = 1;
        if (is_vassal(j)) return "a vassal of another now";
        if (persona_value(pl, pj, "attitude.demand_vassal", &at, NULL, 0) != 1 || at <= 0) return "it demands no longer";
        return power_of(ai) < 0.75f * (float)at * power_of(j) ? "no longer far enough ahead" : NULL;
    }
    if (g_offer_kind[ai][j] == 1)   // a capitulation: while it is still losing (3/4 of the ratio that made it give in)
        return power_of(j) < 0.75f * capit_need(pl, ai, j) * power_of(ai) ? "holds its own again" : NULL;
    if (!vs) return NULL;   // the model's peace: it stands
    if (is_out(player_at(vs))) { *quiet = 1; return "the common enemy is out"; }
    if (!stance_of(pl, vs)) { *line = L_WITHDRAW_OFFER; return "at peace with the common enemy"; }
    if (!stance_of(pj, vs)) { *line = L_THEY_ALLY_WITH_ENEMY; return "allied with the common enemy"; }
    g_veto_quiet = 1;
    int veto = block_veto(ai, j, now, NULL);
    g_veto_quiet = 0;
    if (veto) { *quiet = 1; return "an ally stands in the way"; }
    return now - g_offer_t[ai][j] > OFFER_HUMAN_MS ? "no answer" : NULL;   // a human's choice too: Reject is one click
}
// no answer from the model: the rules decide, as they did at once before
internal void ai_offer_rules(int from, int to) {
    void *pf = player_at(from), *pt = player_at(to);
    uint32_t now = game_time();
    if (!pf || !pt || !g_offer_t[from][to] || is_out(pt)) return;
    float s, gain;
    if (g_offer_kind[from][to] == 1) {
        int total = 0;
        for (int r = 2; r < 7; r++) total += g_promise[from][r];
        s = capit_answer(pt, to, from, total, now, &gain);
    } else s = peace_score(pt, to, from, now) + 15;
    if (s > 0 && block_veto(to, from, now, NULL)) s = -1;
    if (g_log) fprintf(g_log, "# diplomacy: P%d answers the %s of P%d by the rules: score %.0f\n", to,
                       g_offer_kind[from][to] == 1 ? "capitulation" : "alliance offer", from, s);
    if (s > 0) offer_accept(from, to, now);
    else offer_refused(from, to);
}

// surrender (every 10 s, after the scan): queued here, carried out at the next safe point (diplo_safe_point). Its
// citizens are those that can still work (expand.c citizens_useful): stranded ones without a drop site, a Settlement's
// wood or a transport to fetch them don't keep a beaten AI in the game for the player to hunt down island by island.
internal int citizens_useful(ee_player *pl, unsigned idx, int *stranded);   // expand.c
internal int g_surrender = 1;
internal uint32_t g_no_citizens_since[PLAYER_SLOTS];
internal volatile LONG g_resign_queue;   // bit per player
internal int citizen_trainable(ee_player *pl, int ai) {   // a Town Center/Capitol and enough to pay a citizen
    if (g_ws.centers[ai] <= 0) return 0;
    for (int r = 2; r < 7; r++) {
        int c = unit_cost(pl, UT(CITIZEN), r);
        if (c > 0 && player_get_stock(pl, r) < c) return 0;
    }
    return 1;
}
internal int beyond_saving(ee_player *pl, int ai) { return citizens_useful(pl, (unsigned)ai, NULL) <= 0 && !citizen_trainable(pl, ai); }
internal int victor_of(ee_player *pl, int ai) {   // whoever destroyed the most of it lately, else its strongest enemy
    int best = 0;
    uint32_t most = 0;
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        uint32_t r[K_N];
        if (!pj || j == ai || is_out(pj)) continue;
        kills_recent(j, ai, r);
        if (K_MILITARY(r) + r[K_BUILDINGS] + r[K_CIVIL] > most) { most = K_MILITARY(r) + r[K_BUILDINGS] + r[K_CIVIL]; best = j; }
    }
    return best ? best : strongest_enemy(pl, ai);
}
internal void surrender_now(ee_player *pl, int ai) {
    int v = victor_of(pl, ai);
    uint32_t r[K_N] = {0};
    if (v) kills_recent(v, ai, r);
    persona_say(pl, L_SURRENDER, v ? player_at(v) : NULL, NULL);
    g_sit.said_defeat[ai] = 1;
    os_atomic_or(&g_resign_queue, 1 << ai);
    if (g_log) fprintf(g_log, "# surrender: P%d gives up to P%d (who destroyed %u buildings, %u citizens, %u soldiers of it "
                       "in %d minutes)\n", ai, v, r[K_BUILDINGS], r[K_CIVIL], K_MILITARY(r), KILLS_RECENT_MIN);
}
// a block split: an AI the scan has seen without citizens and without a way to train one resigns at once
internal int surrender_instead(ee_player *pl, int ai, uint32_t now) {
    (void)now;
    if (!g_surrender || scenario_game() || !pl) return 0;
    if (g_resign_queue & (1 << ai)) return 1;
    if (!g_no_citizens_since[ai] || !beyond_saving(pl, ai)) return 0;
    surrender_now(pl, ai);
    return 1;
}
internal int being_beaten(int ai, int a) {   // a's army is in ai's base, and stays, and it is losing buildings (treaty.c A SURRENDER too)
    return g_ws.close_by[ai][a] >= 5 && g_pressure[ai][a] >= 15 && g_ws.peak[ai] >= 5 && g_ws.buildings[ai] * 10 < g_ws.peak[ai] * 9;
}
internal void check_capitulation(ee_player *pl, int ai, uint32_t now) {
    if (!g_ai_diplomacy || TEAMS_LOCKED || scenario_game() || now < 600000 || is_vassal(ai)) return;
    if (g_surrender && beyond_saving(pl, ai)) return;   // nothing left to keep: it resigns instead (surrender)
    if (g_capit_last[ai] && now - g_capit_last[ai] < 600000) return;
    int a = 0;   // the attacker: whose soldiers have been in its base the most lately
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        if (!pj || j == ai || is_out(pj) || !stance_of(pl, j) || !stance_of(pj, ai) || is_vanilla_idx(j) || !have_met(ai, j)) continue;
        if (g_offer_t[ai][j] && (g_offer_kind[ai][j] || mod_ai(j))) continue;   // a standing alliance offer gives way (below)
        if (!a || g_pressure[ai][j] > g_pressure[ai][a]) a = j;
    }
    if (!a || !being_beaten(ai, a)) return;
    if (power_of(a) < capit_need(pl, ai, a) * power_of(ai)) return;
    if (g_offer_t[ai][a]) {   // its alliance offer to the player who is beating it now: a capitulation instead
        g_offer_t[ai][a] = 0;
        if (g_log) fprintf(g_log, "# diplomacy: P%d withdraws its alliance offer to P%d to capitulate\n", ai, a);
    }
    if (llm_propose(ai, a, P_CAPIT, 0, now)) return;   // the model decides (towards the local player)
    capitulate(pl, ai, a, now);
}
// a move put to the model: still possible when its answer comes? (the game went on meanwhile)
internal int prop_valid(int ai, int h, int kind, int third) {
    ee_player *pl = player_at(ai), *ph = player_at(h);
    if (!pl || !ph || is_out(pl) || is_out(ph) || g_offer_t[ai][h] || !have_met(ai, h)) return 0;
    int war = stance_of(pl, h) && stance_of(ph, ai), ally = !stance_of(pl, h) && !stance_of(ph, ai);
    switch (kind) {
    case P_ALLY: return stance_of(pl, h) && !is_vassal(ai) && third && player_at(third) && !is_out(player_at(third));
    case P_BETRAY: return ally && g_lord[ai] != h && !is_vassal(ai);
    case P_CAPIT: return war && !is_vassal(ai);
    case P_REBEL: return is_vassal(ai) && g_lord[ai] == h;
    }
    return 0;
}
// carry the move out, as the rules would (its line: the model's words when persona_say has them, g_say_instead)
internal void prop_do(int ai, int h, int kind, int third, uint32_t now) {
    ee_player *pl = player_at(ai);
    if (g_log) fprintf(g_log, "# diplomacy: P%d at %.1f min: %s P%d%s\n", ai, now / 60000.0, kind == P_ALLY ? "offers an alliance to" :
                       kind == P_BETRAY ? "betrays" : kind == P_CAPIT ? "capitulates to" : "rebels against its lord",
                       h, g_llm_rules ? " (the rules: no answer from the model)" : " (the model's decision)");
    if (kind == P_ALLY) offer_alliance(ai, h, third, now);
    else if (kind == P_BETRAY) betray_now(pl, ai, h, now);
    else if (kind == P_CAPIT) capitulate(pl, ai, h, now);
    else rebel_now(pl, ai, now);
}

// THE LAST ATTACK (the player 2026-11-29: "fully drop the ods check, if it has no way to continue the game it commits
// evrething it has into a final attack and resigns after"). Before, an AI without citizens stayed in while its army had
// half the power of its strongest enemy's - in three scripted Stone Age stalemates two shells of 2-3 soldiers and 3-9
// boats kept each other in for 50 to 90 minutes, their soldiers guarding nothing (creep.c THE MODE) and the boats unable
// to reach a building. Now every unit of it that fights - land soldiers, siege, warships - is claimed (claims.c, the
// highest rank: nothing calls it back) and attack-moves at the nearest enemy building or unit it knows (seen or
// remembered; a land unit on its own land, a warship the nearest warship first), again every look while it is idle;
// it resigns when none is left, none has anything left to go for, or LA_MAX after the start. A citizen of its again
// (trained, or out of a building) ends it. "# surrender:" lines.
#define LA_MAX 600000
internal ee_goal *ar_goal_at(ivec2 d, int k, int fight);   // armies.c
internal int land_soldier(int type);
internal uint32_t g_last_attack[PLAYER_SLOTS];
internal unsigned g_la_orders[PLAYER_SLOTS];
internal int last_attack(ee_player *pl, int ai, uint32_t now) {   // 1: fighting on
    static struct { ivec2 p; unsigned land; uint8_t ship; } *foe;
    int nf = 0, left = 0, sent = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && list_room(foe, nf + 1); ) {
        ee_player *o = unit_get_owner(it.u);
        int fam = unit_type_get_class_id(it.td);
        if (!o || o == pl || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(it.u) || !unit_on_map(it.u) || !seen_by(it.u, pl)) continue;
        if (!class_is_building(fam) && fam != CLS_LAND && fam != CLS_NAVAL) continue;
        foe[nf].p = unit_get_tile(it.u); foe[nf].land = area_id(foe[nf].p, 2); foe[nf++].ship = fam == CLS_NAVAL;
    }
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
        int t = unit_type_get_id(td), fam = unit_type_get_class_id(td);
        int ship = fam == CLS_NAVAL && !is_transport(t) && !is_fishing_boat(t) && unit_type_get_attack(td) > 0;
        if (!ship && !(fam == CLS_LAND && (land_soldier(t) || is_siege(t) || is_ram(t)))) continue;
        ivec2 p = unit_get_tile(u);
        unsigned land = ship ? 0 : area_id(p, 2);
        int b = -1, bd = 0x7FFFFFFF, bs = 0;
        for (int k = 0; k < nf; k++) {
            if (!ship && land && foe[k].land != land) continue;
            int d = ivec2_dist2(p, foe[k].p), s = ship && foe[k].ship;
            if (s > bs || (s == bs && d < bd)) { b = k; bd = d; bs = s; }
        }
        if (b < 0) continue;   // nothing for it to go for
        left++;
        if (!cl_take(u, CLP_SURVIVE, CLW_LAST, 15000)) continue;
        ee_goal *g = unit_get_goal(u);
        if (g && goal_is_attack(g)) continue;   // at it
        ee_goal *ng = ar_goal_at(foe[b].p, 0, 1);
        if (ng && unit_goal(u, ng, 0, 0x1F40)) sent++;
    }
    g_la_orders[ai] += (unsigned)sent;
    if (g_log && sent) fprintf(g_log, "# surrender: P%d at %.1f min: the last attack - %d units at the enemy, %d ordered now (%u so far)\n", ai, now / 60000.0, left, sent, g_la_orders[ai]);
    return left > 0 && now - g_last_attack[ai] < LA_MAX;
}
internal void check_surrender(ee_player *pl, int ai, uint32_t now) {
    if (!g_surrender || scenario_game() || (g_resign_queue & (1 << ai))) return;
    int stranded = 0;
    if (citizens_useful(pl, (unsigned)ai, &stranded) > 0) {   // not g_ws.citizens first: the scan's are the map's, those aboard aren't on it
        if (g_last_attack[ai] && g_log) fprintf(g_log, "# surrender: P%d at %.1f min: a citizen again - the last attack is over, it plays on\n", ai, now / 60000.0);
        g_no_citizens_since[ai] = 0; g_last_attack[ai] = 0;
        return;
    }
    if (!g_no_citizens_since[ai] || now < g_no_citizens_since[ai]) { g_no_citizens_since[ai] = now ? now : 1; g_last_attack[ai] = 0; return; }
    int can_train = citizen_trainable(pl, ai);
    if (now - g_no_citizens_since[ai] < (can_train ? 180000u : 60000u)) return;
    int lead = strongest_enemy(pl, ai);
    if (!lead && can_train) return;   // at peace: rebuilds
    if (lead) {
        if (!g_last_attack[ai]) {
            g_last_attack[ai] = now ? now : 1; g_la_orders[ai] = 0;
            if (g_log) fprintf(g_log, "# surrender: P%d at %.1f min: no citizens that can work for %.1f min, %s - the last attack (power %.0f vs P%d %.0f)\n", ai, now / 60000.0,
                               (now - g_no_citizens_since[ai]) / 60000.0, can_train ? "could still train" : g_ws.centers[ai] ? "can't pay a citizen" : "no Town Center", g_ws.power[ai], lead, g_ws.power[lead]);
        }
        if (last_attack(pl, ai, now)) return;
    }
    if (g_log) fprintf(g_log, "# surrender: P%d at %.1f min: no citizens that can work for %.1f min (%d stranded), %s, power %.0f vs P%d %.0f\n", ai,
                       now / 60000.0, (now - g_no_citizens_since[ai]) / 60000.0, stranded,
                       can_train ? "could still train" : g_ws.centers[ai] ? "can't pay a citizen" : "no Town Center",
                       g_ws.power[ai], lead, lead ? g_ws.power[lead] : 0.0f);
    surrender_now(pl, ai);
}
// Attacks on a player who is no enemy any more: EEComputerPlayer::vf22 (0x43033E) thiscall(player, target player,
// 1) -> 0x46FD01 (combat manager) -> 0x4510F2 (attack commander cbm+0x48): every attack group whose target (+0x48) is
// that player sends its units home, hands them back and is deleted. (The game itself calls it only with 0 - freeze -
// from the scenario trigger that sets a stance.) Queued, because it deletes subgroups: at the next safe point.
internal volatile LONG g_cancel_queue[PLAYER_SLOTS];   // [ai]: bit per target player
internal volatile LONG g_cancel_cit_queue[PLAYER_SLOTS];   // [ai]: bit per target player - attacks made of citizens (attack.c)
internal void cancel_citizen_attack(int ai, int target) {
    if (ai > 0 && ai < PLAYER_SLOTS && target > 0 && target < PLAYER_SLOTS) os_atomic_or(&g_cancel_cit_queue[ai], 1 << target);
}
internal void diplo_cancel_attacks(int ai, int j) {
    if (ai > 0 && ai < PLAYER_SLOTS && j > 0 && j < PLAYER_SLOTS && mod_ai(ai)) os_atomic_or(&g_cancel_queue[ai], 1 << j);
}
internal int attack_groups(ee_player *pl) {   // the attack commander's deque count
    ee_combat_mgr *cbm = player_get_combat_mgr(pl); ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    return cmd ? attack_cmd_get_group_count(cmd) : -1;
}

internal void victory_off_pass(void);   // below, with the victory
// The landing skips the updates of the subgroups it leads: before the game's call-off (0x43033E) winds
// them down, they are the game's again (the crash first blamed on this was the game's own - g_in_calloff, attack.c)
internal void leads_release(int ai) {
    if (ai <= 0 || ai >= PLAYER_SLOTS) return;
    if (g_ld[ai].phase) ld_release((unsigned)ai, "its attack is called off - back to the game", g_ld[ai].last);
}
internal void treaty_threats(void);    // (treaty.c)
internal void treaty_shares(void);     // (treaty.c INCOME SHARES)
internal void treaty_requests(void);
// A SAVE'S STATE IS IN (persist.c, with memory.c mem_loaded): kills the memory has not seen - a save whose g_mem was
// not read - are seen now, not the next minute's deeds (help, losses: the minute's 5 points at once)
internal void mem_kills_loaded(void) {
    for (int ai = 1; ai < PLAYER_SLOTS; ai++)
        for (int j = 1; j < PLAYER_SLOTS; j++)
            for (int e = 1; e < PLAYER_SLOTS; e++) {
                const uint32_t *k = g_kills[j][e];
                if (!g_mem.kseen[ai][j][e]) g_mem.kseen[ai][j][e] = K_MILITARY(k) + k[K_CIVIL] + 3 * k[K_BUILDINGS];
            }
}
internal void diplo_safe_point(void) {
    victory_off_pass();
    g_rel_two_sided = !scenario_game();   // TWO-SIDED RELATIONS (game/neutral.c)
    if (g_rel_two_sided) {
        relation_normalize();   // one-way pairs from before (a save, the pipe)
        treaty_requests();      // a stance set allied by one side: a proposal (on every PC alike)
    }
    contact_pass();     // FIRST CONTACT: who has met by now (ai/contact.c)
    haggle_tick();      // an AI's counter-offers a human left unanswered: gone (ai/haggle.c; before trade_tick: no trade offers)
    treaty_threats();   // the threats refused: kept or empty
    treaty_shares();    // the income shares: ended by a war, the minutes' marks
    trade_tick();       // an AI's trade offer a human left unanswered: gone (ai/trade.c)
    for (int i = 1; i < PLAYER_SLOTS; i++) {   // attacks made of citizens: called off whatever the stance
        if (!g_cancel_cit_queue[i]) continue;
        LONG q = os_atomic_xchg(&g_cancel_cit_queue[i], 0);
        void *p = player_at(i);
        if (!p || !mod_ai(i) || is_out(p)) continue;
        for (int j = 1; j < PLAYER_SLOTS; j++) {
            void *pj = player_at(j);
            if (!(q & (1 << j)) || !pj) continue;
            int before = attack_groups(p);
            breach_forget(p);
            asg_purge_all(p);   // members without their unit: the call-off reads them first (attack.c)
            leads_release(i);   // subgroups the landing leads: back to the game before the call-off
            g_in_calloff = 1;   // attack.c: no unit offered to the groups being freed
            player_call_off_attacks(p, pj, 1);
            g_in_calloff = 0;
            if (g_log) fprintf(g_log, "# attack: P%d calls off its %s on P%d (attack groups %d -> %d)\n", i,
                               g_cancel_why[i][j] ? g_cancel_why[i][j] : "citizen attack", j, before, attack_groups(p));
            g_cancel_why[i][j] = NULL;
        }
    }
    for (int i = 1; i < PLAYER_SLOTS; i++) {
        if (!g_cancel_queue[i]) continue;
        LONG q = os_atomic_xchg(&g_cancel_queue[i], 0);
        void *p = player_at(i);
        if (!p || !mod_ai(i) || is_out(p)) continue;
        for (int j = 1; j < PLAYER_SLOTS; j++) {
            void *pj = player_at(j);
            if (!(q & (1 << j)) || !pj || stance_of(p, j)) continue;   // enemies again: the attack stays
            int before = attack_groups(p);
            breach_forget(p);
            asg_purge_all(p);   // members without their unit: the call-off reads them first (attack.c)
            leads_release(i);   // subgroups the landing leads: back to the game before the call-off
            g_in_calloff = 1;   // attack.c: no unit offered to the groups being freed
            player_call_off_attacks(p, pj, 1);
            g_in_calloff = 0;
            if (g_log) { fprintf(g_log, "# diplomacy: P%d calls off its attacks on P%d (attack groups %d -> %d)\n", i, j, before,
                                 attack_groups(p)); fflush(g_log); }
        }
    }
    if (!g_resign_queue) return;
    LONG q = os_atomic_xchg(&g_resign_queue, 0);
    for (int i = 1; i < PLAYER_SLOTS; i++) {
        void *p = player_at(i);
        if (!(q & (1 << i)) || !p || is_out(p)) continue;
        game_player_out(0, i);
        player_resign(p, 2);
        if (g_log) { fprintf(g_log, "# surrender: P%d resigned (out %d)\n", i, player_get_out(p)); fflush(g_log); }
    }
}

// REPUTATION: breaking an alliance is seen by everyone. When a player turns hostile towards someone it was allied
// with both ways, every other AI thinks worse of him, by its loyalty: -15 x loyalty/100 (x2 when the victim is its
// own ally); betraying one's own vassal x3, within 10 minutes of accepting its capitulation (taking the tribute,
// then attacking) x5 - and the vassal itself -40 on top of its own reaction (war declared on it: -40, betrayal -60,
// x pride). Not counted: answering a war (the pair wasn't allied any more), an AI withdrawing an unanswered offer
// (never allied both ways), taking a side in a block split (g_justified).
internal uint8_t g_rep_prev[PLAYER_SLOTS][PLAYER_SLOTS];   // [x][y]: allied both ways at the last look
internal uint8_t g_rep_war_prev[PLAYER_SLOTS][PLAYER_SLOTS];   // [x][y]: x at war with y, begun by x, at the last look
internal int g_rep_seen;


internal int allied_both(int x, int y) {   // allied both ways, both still in
    return allied_with(x, y) && !is_out(player_at(x)) && !is_out(player_at(y));
}
// TRUST (the player 2026-12-02: "ai should keep a trust value for other players, right now the ai mix with each other
// imeadiatly after an aliance, sharing their bases and all, that should omly happen if they start allied or if they
// where alredy allied for a while in the current game, and betrayls (even to other players) should also lower their
// trust to these players, casuning their territories neigboring them to still threat them as front"): ai trusts j while
// allied both ways - from the start of the game (the history's first look) and j never betrayed anyone, or for
// a wait set by its caution and that long again for each betrayal j committed in this game, set by its forgiveness (of
// anyone; of ai itself counting twice), counted from the alliance or j's last betrayal, the later. BY ITS PERSONALITY
// (the player, the same day: "it shoudl scale with personality, but im not sure loyalty is the right value" - loyalty
// is keeping its own alliances; his choice of caution and forgiveness): the wait TRUST_LO + caution x (TRUST_HI -
// TRUST_LO) - 5 minutes at 0%, 15 at 50%, 25 at 100% -, a betrayal TRUST_HI - forgiveness x (TRUST_HI - TRUST_LO) -
// 25 minutes unforgiving, 5 at 100%. An ally not trusted is still an ally - nobody fights it -
// but the AI's ground does not take it for its own side: territories.c counts its buildings as an enemy's (a front
// beside them, no friendly land), the town ring keeps halfway to them and takes no wall of its (defence.c, ringfit.c).
// Kept a few seconds a pair (asked for every unit of a pass); a change in the log.
#define TRUST_LO 300000
#define TRUST_HI 1500000
#define TRUST_KEEP 5000
internal uint8_t g_trust[PLAYER_SLOTS][PLAYER_SLOTS], g_trust_ok[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][j]: trusted; worked out at all this game
internal uint32_t g_trust_t[PLAYER_SLOTS][PLAYER_SLOTS];
internal int trusts(int ai, int j) {
    if (ai <= 0 || j <= 0 || ai >= PLAYER_SLOTS || j >= PLAYER_SLOTS || ai == j) return ai == j;
    uint32_t now = game_time();
    if (g_trust_ok[ai][j] && now >= g_trust_t[ai][j] && now - g_trust_t[ai][j] < TRUST_KEEP) return g_trust[ai][j];
    int t = 0, n = 0;
    uint32_t last = 0;
    ee_player *pa = player_at(ai);   // BY ITS PERSONALITY
    uint32_t wait = TRUST_LO + (uint32_t)(TRUST_HI - TRUST_LO) / 100u * (uint32_t)trait(pa, T_CAUTION);
    uint32_t each = TRUST_HI - (uint32_t)(TRUST_HI - TRUST_LO) / 100u * (uint32_t)trait(pa, T_FORGIVENESS);
    if (allied_both(ai, j)) {
        for (int y = 1; y < PLAYER_SLOTS; y++) n += g_hist.betrayals[j][y] + (y == ai ? g_hist.betrayals[j][y] : 0);
        for (int i = 0; i < HLOG_N; i++)
            if (g_hlog.e[i].kind == HE_BETRAYAL && g_hlog.e[i].a == j && g_hlog.e[i].t > last) last = g_hlog.e[i].t;
        uint32_t since = g_hist.since[ai][j], from = since > last ? since : last;
        // from the start: allied within the game's first 15 s, as hist_scan takes them (the teams, a test's alliances
        // are set up then - an alliance of second 2 waited out its caution, 8-23 minutes)
        t = (since < 15000 && !n) || (now >= from && now - from >= wait + each * (uint32_t)n);
    }
    if (g_log && g_trust_ok[ai][j] && g_trust[ai][j] != t && mod_ai(ai))
        fprintf(g_log, "# diplomacy: P%d at %.1f min %s P%d (allied since %.1f min, %d betrayals of its counted; it waits %.1f min and %.1f more a betrayal)\n", ai,
                now / 60000.0, t ? "trusts" : "no longer trusts", j, g_hist.since[ai][j] / 60000.0, n, wait / 60000.0, each / 60000.0);
    g_trust[ai][j] = (uint8_t)t; g_trust_ok[ai][j] = 1; g_trust_t[ai][j] = now ? now : 1;
    return t;
}
internal int ally_untrusted(ee_player *pl, ee_player *o) {   // TRUST: an ally (no enemy) of pl's it doesn't trust yet
    int a = (int)(pslot(player_get_index(pl))), j = o ? player_get_index(o) : 0;
    return o && o != pl && j > 0 && j < PLAYER_SLOTS && !is_enemy(pl, o) && !trusts(a, j);
}
internal void reputation_pass(uint32_t now) {
    int n = nplayers();
    if (g_rep_seen)
        for (int x = 1; x < n; x++)
            for (int y = 1; y < n; y++) {
                void *px = player_at(x), *py = player_at(y);
                // a side taken in a block split: used up by the war itself, allied both ways before or not (a one-way
                // chain in the block: the flag stayed and excused a later real betrayal)
                if (g_justified[x][y] && px && stance_of(px, y)) { g_justified[x][y] = 0; continue; }
                if (x == y || !g_rep_prev[x][y] || !px || !py || is_out(px) || is_out(py) || !stance_of(px, y)) continue;
                // both at once: whoever began it (the war's record: TWO-SIDED RELATIONS), else the human
                if (stance_of(py, x) && (war_begun_by(y, x) || (!war_begun_by(x, y) && mod_ai(x) && !mod_ai(y)))) continue;
                int vassal = g_lord[y] == x, fresh = vassal && g_lord_since[y] && now - g_lord_since[y] < 600000;
                for (int o = 1; o < n; o++) {
                    void *po = player_at(o);
                    if (o == x || o == y || !mod_ai(o) || !po || is_out(po)) continue;
                    float d = -15.0f * (float)trait(po, T_LOYALTY) / 100.0f;
                    if (allied_both(o, y)) d *= 2;
                    if (vassal) d *= fresh ? 5 : 3;
                    op_event(OP_BETRAYED_OTHER, o, x, d, y);
                }
                if (vassal && mod_ai(y)) op_event(OP_LORD_BETRAYED, y, x, -40, 0);
                if (g_log) fprintf(g_log, "# diplomacy: reputation: P%d broke its alliance with P%d%s - every AI thinks worse of it\n",
                                   x, y, fresh ? " (its vassal, right after accepting the capitulation)" : vassal ? " (its vassal)" : "");
            }
    // AN ALLY ATTACKED (memory.c OP_ATTACKED_ALLY): x began a war on y, not out of an alliance (a betrayal,
    // above) - every AI allied with y thinks worse of x
    for (int x = 1; x < n && g_rep_seen; x++)
        for (int y = 1; y < n; y++) {
            void *px = player_at(x), *py = player_at(y);
            if (x == y || g_rep_war_prev[x][y] || g_rep_prev[x][y] || !px || !py || is_out(px) || is_out(py)) continue;
            if (!stance_of(px, y) || (g_rel_two_sided && !war_begun_by(x, y))) continue;
            for (int o = 1; o < n; o++) {
                void *po = player_at(o);
                if (o != x && o != y && mod_ai(o) && po && !is_out(po) && allied_both(o, y)) op_event(OP_ATTACKED_ALLY, o, x, -10, y);
            }
        }
    for (int x = 0; x < PLAYER_SLOTS; x++)
        for (int y = 0; y < PLAYER_SLOTS; y++) {
            void *px = x > 0 && x < n ? player_at(x) : NULL;
            g_rep_prev[x][y] = (uint8_t)(x > 0 && y > 0 && x < n && y < n && x != y && allied_both(x, y));
            g_rep_war_prev[x][y] = (uint8_t)(px && y > 0 && y < n && x != y && stance_of(px, y) && (!g_rel_two_sided || war_begun_by(x, y)));
        }
    g_rep_seen = 1;
}

// ai/regard.c (after this file): how each AI sees each player
internal void regard_pass(ee_player *pl, int ai, uint32_t now);
internal void regard_reset(void);
internal void regard_dump(char *out, int ai, int j);
internal void regard_roles(char *out);
internal void tv_targets_dump(char *out, int ai);   // ai/territories.c
// FIRST CONTACT's moment (ai/contact.c contact_make): each AI of the two takes its first look at the other - its first
// impression by the stance it finds, as the game's first look was for everyone until then; a human of the two is
// told on his PC (not of the allies he begins with), and an AI he has met greets him (said on every PC alike, as
// every line: its dice and its gaps are the game's - who reads it is line_heard's)
internal void talk_note_for(int a, int b, const char *text);   // ai/treaty.c
internal void contact_event(int a, int b, uint32_t now, int how) {
    (void)how;
    for (int s = 0; s < 2; s++) {
        int ai = s ? b : a, j = s ? a : b;
        ee_player *pl = player_at(ai), *pj = player_at(j);
        if (!pl || !pj) continue;
        if (mod_ai(ai) && g_diplo_seen[ai]) {   // (before its first tick: that tick's first look)
            int mine = stance_of(pl, j);
            op_start(ai, j, mine ? -10.0f : 20.0f);
            g_own_prev[ai][j] = mine, g_diplo_prev[ai][j] = stance_of(pj, ai);
        }
        if (g_players[j] || now < 5000) continue;   // (j a computer player; the start's allies)
        block_line(j, sysf("first_contact", pl, pj, NULL, NULL));
        talk_note_for(ai, j, word("ds_met"));
        if (mod_ai(ai) && !is_out(pl)) persona_say(pl, L_GREETING, pj, NULL);
    }
}
internal void diplo_tick(ee_player *pl, unsigned ai, uint32_t now) {
    persona_assign(pl);
    contact_pass();    // FIRST CONTACT: who has met by now, before anyone is read
    x_errors_show();   // strict parsing: a mistake in the texts at once
    hist_scan(now);    // the history up to date before anything is said (a betrayal: them.betrayals(me))
    reputation_pass(now);
    if (player_get_out(pl)) {   // defeated: last words once
        if (!g_sit.said_defeat[ai]) { g_sit.said_defeat[ai] = 1; persona_say(pl, L_DEFEATED, NULL, NULL); }
        return;
    }
    int n = nplayers();
    for (int j = 1; j < n; j++) {
        void *pj = player_at(j);
        if (!pj || j == (int)ai) continue;
        int s = stance_of(pj, (int)ai), mine = stance_of(pl, j);
        if (!have_met((int)ai, j)) { g_own_prev[ai][j] = mine, g_diplo_prev[ai][j] = s; continue; }   // FIRST CONTACT: nothing between the two yet (its first look: contact_event)
        if (!g_diplo_seen[ai]) {
            op_start((int)ai, j, mine ? -10.0f : 20.0f);
            if (!mine && !s && !neutral_of((int)ai, j) && !neutral_of(j, (int)ai)) g_ally_since[ai][j] = now ? now : 1;
        }
        if (g_diplo_seen[ai] && !mine && g_own_prev[ai][j]) diplo_cancel_attacks((int)ai, j);   // the AI made peace
        g_own_prev[ai][j] = mine;
        // j turned hostile - not the AI's own war, both ways at once (TWO-SIDED RELATIONS: the war's record)
        int turned = g_diplo_seen[ai] && s && !g_diplo_prev[ai][j] && !war_begun_by((int)ai, j);
        if (turned && g_lord[j] == (int)ai) {   // its vassal (a human: an AI's rebellion is declare_war's) turned on it: a vassal no longer
            g_lord[j] = 0;
            if (g_log) fprintf(g_log, "# diplomacy: P%u at %.1f min: its vassal P%d turned on it - no longer its vassal\n", ai, now / 60000.0, j);
        }
        if (turned && g_lord[ai] == j) {   // its lord turned on it: free
            g_lord[ai] = 0;
            if (g_log) fprintf(g_log, "# diplomacy: P%u at %.1f min: its lord P%d turned on it - no longer a vassal\n", ai, now / 60000.0, j);
        }
        if (turned) {
            int betrayal = g_ally_since[ai][j] && now - g_ally_since[ai][j] > 120000;
            op_event(betrayal ? OP_BETRAYAL : OP_WAR, (int)ai, j, (betrayal ? -60.0f : -40.0f) * (0.5f + trait(pl, T_PRIDE) / 100.0f), 0);
            g_war_since[ai][j] = now ? now : 1;
            g_ally_since[ai][j] = 0;
            g_peace_due[ai][j] = 0;
            g_offer_t[ai][j] = 0;
            if (g_answer_war) {
                g_diplo_due[ai][j] = now + 3000 + (uint32_t)((ai * 7 + (unsigned)j * 3) % 4) * 1000;
                g_war_betrayal[ai][j] = (uint8_t)betrayal;
            }
            if (g_log) fprintf(g_log, "# diplomacy: P%u at %.1f min: P%d declared war on it%s\n", ai, now / 60000.0, j,
                               betrayal ? " (betrayal)" : "");
            if (j == own_player()) { char e[300]; tsub(e, sizeof e, "ev_war_on_you", player_at((int)ai), pj, NULL); llm_happened((int)ai, "%s", e); }
        }
        if (g_diplo_seen[ai] && !s && g_diplo_prev[ai][j] && mine && !g_rel_two_sided) {   // j offers peace (a scenario)
            g_peace_due[ai][j] = now + 4000 + (uint32_t)((ai * 5 + (unsigned)j) % 5) * 1000;
            g_peace_refused[ai][j] = 0;
        }
        if (!s && !mine && !g_ally_since[ai][j] && !neutral_of((int)ai, j) && !neutral_of(j, (int)ai)) g_ally_since[ai][j] = now ? now : 1;   // (a neutral pair: no alliance - a war is no betrayal)
        g_diplo_prev[ai][j] = s;
        if (g_diplo_due[ai][j] && now >= g_diplo_due[ai][j]) {
            g_diplo_due[ai][j] = 0;
            if (!s || is_out(pj)) continue;   // peace again
            if (!stance_of(pl, j)) {   // one-way stances (a scenario): its own war too
                relation_set((int)ai, j, REL_ENEMY);
                stance_note((int)ai, j, REL_ENEMY);
            }
            // a betrayal: counted by the history when the stances changed (hist_scan) - not in its line. One counted in
            // the last minute is this one (an earlier one needs an alliance of 2 minutes in between); none there (the
            // history's 2 minutes not reached): nothing left out
            if (g_war_betrayal[ai][j] && g_betrayal_t[j][ai] && now - g_betrayal_t[j][ai] <= 60000)
                tell_event(HE_BETRAYAL, j, (int)ai, g_betrayal_t[j][ai]);
            persona_say(pl, g_war_betrayal[ai][j] ? L_THEY_BETRAY : L_THEY_DECLARE_WAR, pj, NULL);
            tell_event(0, 0, 0, 0);
            ee_combat_mgr *cbm = player_get_combat_mgr(pl);
            if (cbm) combat_mgr_revenge(cbm, pj);
            g_diplo_answers[ai]++;
            if (g_log) fprintf(g_log, "# diplomacy: P%u at %.1f min answers war: now enemy of P%d (stance %d)\n",
                               ai, now / 60000.0, j, stance_of(pl, j));
        }
        if (g_peace_due[ai][j] && now >= g_peace_due[ai][j]) {
            g_peace_due[ai][j] = 0;
            if (!s && stance_of(pl, j) && !is_out(pj)) peace_offer(pl, (int)ai, j, now);
        }
        if (g_offer_t[ai][j]) {   // the AI's alliance offer, capitulation or block peace (STANDING OFFERS)
            int capit = g_offer_kind[ai][j] == 1, unity = g_offer_kind[ai][j] == 2, demand = g_offer_kind[ai][j] == 3, quiet, line;
            int vs = g_offer_vs[ai][j];
            const char *off;
            if (!s && !g_rel_two_sided) offer_accept((int)ai, j, now);   // one-way stances (a scenario): his allied stance
            else if ((off = offer_off((int)ai, j, now, &quiet, &line)) != NULL) {
                g_offer_t[ai][j] = 0;
                if (capit) memset(g_promise[ai], 0, sizeof g_promise[ai]);
                if (g_log) fprintf(g_log, "# diplomacy: P%u at %.1f min: its %s to P%d is off: %s\n", ai, now / 60000.0,
                                   capit ? "capitulation" : unity ? "block peace" : demand ? "demand for vassalage" : g_offer_kind[ai][j] == 4 ?
                                   "peace offer" : g_offer_kind[ai][j] == 5 ? "offer of protection" : "alliance offer", j, off);
                if (!quiet) {   // {enemy}: whom the alliance was against
                    persona_say(pl, capit ? L_THEY_REFUSE_CAPITULATION : (enum line_kind)line, pj, capit || line == L_THEY_IGNORE_OFFER ? NULL : player_at(vs));
                    // after its line: them.ignored(me) there counts the offers before. Not the AI's own change of mind
                    if (!capit && !unity && line != L_WITHDRAW_OFFER) g_offer_ignored[ai][j]++;
                }
            }
        }
    }
    g_diplo_seen[ai] = 1;
    blocks_pass(now);
    // once a minute: the memory fades, the minute's deeds; the AI's own moves
    if (!g_sit.last_min[ai] || now - g_sit.last_min[ai] >= 60000) {
        int first = !g_sit.last_min[ai];
        g_sit.last_min[ai] = now ? now : 1;
        world_scan(now);
        int bleed = 0, foe = 0, foe_k = 0;   // THE UNEQUAL BURDEN: the AI's own losses of this minute, and to whom the most
        for (int e = 1; e < n && e < PLAYER_SLOTS && !first; e++) {
            ee_player *pe = player_at(e);
            if (!pe || e == (int)ai || is_out(pe)) continue;
            const uint32_t *k = g_kills[e][ai];
            uint32_t all = K_MILITARY(k) + k[K_CIVIL] + 3 * k[K_BUILDINGS], seen = g_mem.kseen[ai][e][ai];   // (the loop below moves it on)
            int dk = all > seen ? (int)(all - seen) : 0;
            bleed += dk;
            if (dk > foe_k) foe_k = dk, foe = e;
        }
        for (int j = 1; j < n && !first; j++) {
            void *pj = player_at(j);
            if (!pj || j == (int)ai || is_out(pj)) continue;
            {   // THE MEMORY'S MINUTE (memory.c op_minute): the totals faded, this minute's deeds added - no points
                // for a stance (the player 2026-12-13: "maybe passive income/loss for stance should go away? only
                // fighting and doing demage counts than, or hurting a common enemy of the alliance"): j's kills of the
                // AI's enemies (help) and of the AI's own (losses), a building 3 units
                int help = 0, lost = 0;
                for (int e = 1; e < PLAYER_SLOTS; e++) {
                    const uint32_t *k = g_kills[j][e];
                    uint32_t all = K_MILITARY(k) + k[K_CIVIL] + 3 * k[K_BUILDINGS], *seen = &g_mem.kseen[ai][j][e];
                    int dk = all > *seen ? (int)(all - *seen) : 0;
                    *seen = all;
                    if (e == (int)ai) lost = dk;
                    else if (e != j && player_at(e) && stance_of(pl, e)) help += dk;
                }
                float h = help * 0.2f > 5 ? 5 : help * 0.2f, l = lost * 0.2f > 5 ? -5 : -(lost * 0.2f);   // 0.2 a unit, 5 a minute at most
                op_minute((int)ai, j, h, l, help, lost);
                if (g_lord[ai] == j && is_vassal((int)ai)) {   // A VASSAL'S RESENTMENT: its service, and what it pays
                    int pct = treaty_share_of((int)ai, j), began = g_mem.part[ai][j][OP_SERVITUDE] == 0;
                    op_lasting(OP_SERVITUDE, (int)ai, j, -(0.25f + (float)pct / 50.0f), pct, began);
                }
                burden_minute(pl, (int)ai, j, help, bleed, foe, now);   // THE UNEQUAL BURDEN
            }
            if (hum_pair(j, (int)ai) && have_met(j, (int)ai)) {   // what the human presumably thinks of this AI: the same drift, middling traits
                float h = 0;
                if (!stance_of(pl, j) && !stance_of(pj, (int)ai)) h += 0.5f;
                if (stance_of(pj, (int)ai)) h -= 0.25f;
                const uint32_t *k = g_kills[ai][j];   // their losses to this AI since the last minute
                uint32_t lost = K_MILITARY(k) + k[K_CIVIL] + 3 * k[K_BUILDINGS], *seen = &g_hum.seen[ai][j];
                float l = lost > *seen ? 0.3f * (float)(lost - *seen) : 0;
                h -= l > 10 ? 10 : l;
                *seen = lost;
                if (g_hum.op[j][ai] < 0) h -= g_hum.op[j][ai] * 50 / 2000.0f;
                hum_op_add(j, (int)ai, h);
            }
        }
        if (!first) regard_pass(pl, (int)ai, now);   // how it sees each player now (ai/regard.c)
        peace_track((int)ai, now);                    // whom it is at peace with, since when (PEACE BROKEN)
        if (!first) lc_pass(pl, (int)ai, now);       // the mine it claims of another (ai/landclaim.c)
        if (!first && !allies_pass(pl, (int)ai, now) && !lc_demand(pl, (int)ai, now)) diplo_initiative(pl, (int)ai, now);   // (ALLIES OF ENEMIES, a claim's demand: its move of the minute)
        if (!first) trade_pass(pl, (int)ai, now);   // what it is short of, and its trade offer (ai/trade.c TRADE)
    }
    if (!g_sit.last_sit[ai] || now - g_sit.last_sit[ai] >= 10000) {
        g_sit.last_sit[ai] = now ? now : 1;
        world_scan(now);
        diplo_situations(pl, (int)ai, now);
        check_capitulation(pl, (int)ai, now);
        check_surrender(pl, (int)ai, now);
        victory_hint(pl, (int)ai);
    }
}

// a new game (the game start hook): forget everything about the last one
internal void diplo_new_game(void) {
    lc_new_game();
    memset(g_diplo_seen, 0, sizeof g_diplo_seen);
    memset(g_diplo_prev, 0, sizeof g_diplo_prev);
    memset(g_diplo_due, 0, sizeof g_diplo_due);
    memset(g_war_since, 0, sizeof g_war_since);
    memset(g_ally_since, 0, sizeof g_ally_since);
    memset(g_peace_due, 0, sizeof g_peace_due);
    memset(g_peace_refused, 0, sizeof g_peace_refused);
    memset(g_offer_t, 0, sizeof g_offer_t);
    memset(g_offer_last, 0, sizeof g_offer_last);
    memset(g_offer_ignored, 0, sizeof g_offer_ignored);
    memset(g_betrayal_t, 0, sizeof g_betrayal_t);
    mem_reset();
    contact_new_game();
    regard_reset();
    memset(g_kills, 0, sizeof g_kills);
    memset(g_kills_min, 0, sizeof g_kills_min);
    memset(g_kills_min_t, 0, sizeof g_kills_min_t);
    kl_reset();
    memset(g_war_betrayal, 0, sizeof g_war_betrayal);
    memset(g_diplo_answers, 0, sizeof g_diplo_answers);
    memset(&g_ws, 0, sizeof g_ws);
    hist_reset();
    memset(g_trust_ok, 0, sizeof g_trust_ok);
    memset(&g_sit, 0, sizeof g_sit);
    g_sit_looked = 0;
    memset(g_no_citizens_since, 0, sizeof g_no_citizens_since);
    memset(g_last_attack, 0, sizeof g_last_attack);
    memset(g_pressure, 0, sizeof g_pressure);
    memset(g_offer_kind, 0, sizeof g_offer_kind);
    memset(g_offer_vs, 0, sizeof g_offer_vs);
    memset(g_promise, 0, sizeof g_promise);
    memset(g_victory_told_by, 0, sizeof g_victory_told_by);
    g_victory_off = g_victory_claimed = 0;
    memset(g_capit_last, 0, sizeof g_capit_last);
    memset(g_demand_last, 0, sizeof g_demand_last);
    memset(g_peace_since, 0, sizeof g_peace_since);
    memset(g_ally_idle, 0, sizeof g_ally_idle);
    memset(g_lord, 0, sizeof g_lord);
    memset(g_own_prev, 0, sizeof g_own_prev);
    g_block_seen = 0; g_block_last = 0;
    g_rep_seen = 0;
    memset(g_justified, 0, sizeof g_justified); memset(g_lord_since, 0, sizeof g_lord_since);
    memset(g_block_of, 0, sizeof g_block_of); memset(g_mutual_prev, 0, sizeof g_mutual_prev);
    for (int i = 0; i < PLAYER_SLOTS; i++) g_cancel_queue[i] = g_cancel_cit_queue[i] = 0;
    g_resign_queue = 0;
    for (int i = 0; i < PLAYER_SLOTS; i++) g_sit.last_epoch[i] = -1;
}

// Tribute (EEMPayTribute::vf10 0x4BA6BE, vtable 0x8289C0 slot 10): sender id +0xA (0x52E6EF), receiver index
// +0x24, amounts +0x10 food, +0x14 gold, +0x18 iron, +0x1C stone, +0x20 wood.
// a tribute reached AI to: amount by resource (stock index 2..6) - its opinion, its thanks ({tribute} in them)
internal void diplo_tribute(void *to, void *from, const int *amount) {
    int total = 0;
    for (int r = 2; r < 7; r++) total += amount[r] > 0 ? amount[r] : 0;
    if (!to || !from || to == from || !mod_ai(pidx(to)) || total <= 0) return;
    int ai = pidx(to), j = pidx(from);
    float gain = (float)total / tribute_worth(to);
    op_event(OP_TRIBUTE, ai, j, gain, total);
    if (g_log) fprintf(g_log, "# diplomacy: P%d receives %d tribute from P%d: opinion +%.0f -> %.0f\n", ai, total, j, gain, g_opinion[ai][j]);
    if (j == own_player()) { char n[16], e[300]; tsub(e, sizeof e, "ev_tribute_in", to, from, "total", tnum(n, total), NULL); llm_happened(ai, "%s", e); }
    tell_event(HE_TRIBUTE, j, ai, game_time() ? game_time() : 1);   // this tribute not in its line (counted before or after)
    int keep[7];   // {tribute}: this one (a capitulation's terms may be in g_say_tribute)
    memcpy(keep, g_say_tribute, sizeof keep);
    memcpy(g_say_tribute, amount, sizeof keep);
    persona_say(to, gain >= 5 ? L_THEY_SEND_TRIBUTE : L_THEY_SEND_SMALL_TRIBUTE, from, NULL);
    memcpy(g_say_tribute, keep, sizeof keep);
    tell_event(0, 0, 0, 0);
    if (!stance_of(from, ai) && stance_of(to, j)) g_peace_due[ai][j] = game_time() + 3000;   // ask again now
}
internal void __thiscall hook_tribute(ee_tribute_msg *msg) {
    int total = tribute_msg_get_food(msg) + tribute_msg_get_gold(msg) + tribute_msg_get_iron(msg) + tribute_msg_get_stone(msg) + tribute_msg_get_wood(msg);
    int amount[7] = { 0, 0, tribute_msg_get_food(msg), tribute_msg_get_wood(msg), tribute_msg_get_stone(msg), tribute_msg_get_gold(msg), tribute_msg_get_iron(msg) };
    void *to = player_at(tribute_msg_get_to(msg));
    void *from = game_player((int)tribute_msg_get_from(msg));
    tribute_msg_execute(msg);
    if (from && to) hist_tribute(pidx(from), pidx(to), total);
    diplo_tribute(to, from, amount);
}

// VICTORY OVER VASSALS: the game ends only when everyone still in is allied with everyone else (0x531913 every step:
// one alliance group left -> its members win; the end is final, the simulation stops). Vassals at war with each
// other keep it running for ever. Once every other player still in has capitulated to a human (and both sides
// are allied), one of them tells him - its handler on every PC, the line and the system line on his; he can play
// on and end it whenever he types "sieg" or "victory" in the chat: the vassals resign (the surrender path, next safe
// point) and he wins alone.
// Chat: EEMInGameChat::vf10 (0x4B78C7, vtable 0x82936C slot 10), sender = the player whose +0x464 is msg+0xA,
// text = UWideString msg+0x10 (char * at +4, as every UWideString here); sent by EEUIECESendMessage::vf1 (0x5C28D6, after the cheat codes):
// 0x5C2A2F thiscall(new(0x24), UWideString *) and [0x91984C] vtable +0x18 (message, 0xFF).
// g_victory_told_by[lord]: the hint was given to that human (once a game, again after loading). Every PC tells every
// human lord alike - the vassal's all_submitted runs its personality's handler, whose fields the AI's decisions read -
// and only the lord's own PC shows the system line (the line itself is heard by him alone, A_NAME). Until 2026-12-05
// only the PC whose player was the lord raised it: in multiplayer the handler's state differed from PC to PC.
// AUTO VICTORY ([general] auto_victory, default 1 = the game's own end). The standard victory is the world's
// standard_victory (from the game settings +0x408 at the game start, the editor's flag): 0x531913 ends the game every step
// once one alliance group is left, and takes out every player without units (+0xB14 = its unit count). With
// auto_victory=0 the mod clears the byte (every pass, so saved games too) and takes out unit-less players itself
// (next safe point); the game goes on until the player ends it - "sieg"/"victory" in the chat, Resign or Exit - once
// everyone still in is allied with him (vassals or allies) or nobody is left: his vassals resign, the byte comes
// back and the game's own check ends it at the next step, his side winning. A hint says when.
internal int g_auto_victory = 1;

internal int can_claim(int me) {   // everyone else still in is allied with me (vassals included), or nobody is left
    void *pm = player_at(me);
    if (!pm || me < 1 || me > PLAYERS_MAX || is_out(pm)) return 0;
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        if (j != me && pj && !is_out(pj) && !allied_with(me, j)) return 0;
    }
    return 1;
}
internal int vassals_of(int me) {   // how many vassals, if every other player still in is one of me; else 0
    void *pm = player_at(me);
    int n = 0;
    if (!pm || me < 1 || me > PLAYERS_MAX) return 0;
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        if (j == me || !pj || is_out(pj)) continue;
        if (!g_players[j] || g_lord[j] != me || stance_of(pj, me) || stance_of(pm, j)) return 0;
        n++;
    }
    return n;
}
internal void victory_hint(ee_player *pl, int ai) {   // every 10 s per AI, after the scan (every PC alike)
    int me = g_lord[ai];
    if (me < 1 || me > PLAYERS_MAX || g_victory_told_by[me] || !vassals_of(me) || !player_is_human(player_at(me))) return;
    g_victory_told_by[me] = 1;
    persona_say(pl, L_ALL_SUBMITTED, player_at(me), NULL);   // in character; the how in a system line after it
    if (g_log) fprintf(g_log, "# victory: P%d at %.1f min: every other player is a vassal of P%d - \"sieg\" ends the game\n",
                       ai, game_time() / 60000.0, me);
    if (me != own_player()) return;
    ee_game_data *opt = game_data();
    system_line(sysf("victory_vassals", NULL, NULL, NULL, NULL), opt ? game_data_get_line_ms(opt) * 3 : 30000);
}
internal int victory_word(const char *t) {
    char w[16];
    int n = 0;
    while (*t == ' ') t++;
    while (*t && n < 15) w[n++] = *t++;   // LIMIT: a word
    if (*t) return 0;
    while (n && (w[n - 1] == ' ' || w[n - 1] == '!' || w[n - 1] == '.')) n--;
    w[n] = 0;
    return !os_strcmpi(w, "sieg") || !os_strcmpi(w, "victory");
}
// the vassals of `me` resign (next safe point) and `me` wins alone - if every other player still in is one
internal int claim_victory(int me, const char *how) {
    void *pm = player_at(me);
    int ok = can_claim(me) && (g_victory_off || vassals_of(me)), n = 0;
    for (int j = 1; ok && j < nplayers(); j++) { void *pj = player_at(j); n += pj && j != me && !is_out(pj) && g_lord[j] == me; }
    if (g_log) fprintf(g_log, "# victory: P%d claims victory at %.1f min (%s): %d vassals%s\n", me, game_time() / 60000.0, how,
                       n, ok ? " resign" : ", but not everyone has submitted - refused");
    if (ok && g_victory_off) { g_victory_claimed = 1; world_set_standard_victory(GAME_STATE, 1); }   // the game's own check ends it
    for (int j = 1; ok && j < nplayers(); j++) {   // every other AI still in has a word (other_victory: lord == them, allied)
        void *pj = player_at(j);
        if (j == me || !pj || is_out(pj) || !g_players[j]) continue;
        persona_say(pj, L_OTHER_VICTORY, pm, NULL);
        if (g_lord[j] != me) continue;   // allies stay and win with him
        g_sit.said_defeat[j] = 1;
        os_atomic_or(&g_resign_queue, 1 << j);
    }
    return ok;
}
internal void victory_off_pass(void) {   // auto_victory=0, every pass between simulation steps
    if (g_auto_victory || g_victory_claimed || !game_physics()) return;
    if (world_get_standard_victory(GAME_STATE)) {
        world_set_standard_victory(GAME_STATE, 0);
        if (!g_victory_off && g_log) fprintf(g_log, "# victory: automatic end off - the game goes on until the player ends it\n");
        g_victory_off = 1;
    }
    if (!g_victory_off) return;
    for (int i = 1; i < nplayers(); i++) {   // the game's elimination: no units left
        void *p = player_at(i);
        if (p && !is_out(p) && player_get_objects(p) < 1 && !(g_resign_queue & (1 << i))) {
            if (g_log) fprintf(g_log, "# victory: P%d has no units left - out\n", i);
            os_atomic_or(&g_resign_queue, 1 << i);
        }
    }
    // every human who can end the game now, on every PC alike (the passes before each step see that step's world);
    // the system line on his own PC only
    for (int me = 1; me < nplayers() && me < PLAYER_SLOTS; me++) {
        if (g_victory_told_by[me] || !can_claim(me) || !player_is_human(player_at(me))) continue;
        g_victory_told_by[me] = 1;
        for (int j = 1; j < nplayers(); j++)   // a vassal says it in character, if there is one
            if (g_players[j] && g_lord[j] == me && !is_out(player_at(j))) {
                persona_say(player_at(j), L_ALL_SUBMITTED, player_at(me), NULL);
                break;
            }
        if (g_log) fprintf(g_log, "# victory: P%d at %.1f min: no opponent left - \"sieg\" ends the game\n", me,
                           game_time() / 60000.0);
        if (me != own_player()) continue;
        ee_game_data *opt = game_data();
        system_line(sysf("victory_none", NULL, NULL, NULL, NULL), opt ? game_data_get_line_ms(opt) * 3 : 30000);
    }
}
// Leaving a won game counts too. The menu's Resign (EEUIEMGOEResign::vf1 0x5D0578, confirmed: 0x5D05CC) sends
// EEMResign (vtable 0x828820 slot 10, 0x4BB906: the sender (+0xA as for chat) resigns and loses); a human whose
// every opponent has submitted gets the victory instead. Exit Game (EEUIEMGOEExitGame::vf1 0x5D0AFB, confirmed:
// 0x5D0B4F, pushed at 0x5D0B2B) leaves without any result - in that situation it resigns instead, which ends the
// game with the victory screen, the statistics and then the menu as usual.
internal void __thiscall hook_resign(ee_resign_msg *msg) {
    int8_t from = resign_msg_get_from(msg);
    for (int i = 1; i < nplayers(); i++) {
        void *p = player_at(i);
        if (p && player_get_msg_id(p) == from && !g_players[i] && !is_out(p) && (g_victory_off ? can_claim(i) : vassals_of(i))) {
            claim_victory(i, "resign");
            return;
        }
    }
    resign_msg_execute(msg);
}
internal void __cdecl hook_exit_confirm(void) {
    int me = own_player();
    void *pm = player_at(me);
    if (pm && !is_out(pm) && (g_victory_off ? can_claim(me) : vassals_of(me))) {
        if (g_log) { fprintf(g_log, "# victory: P%d leaves a won game - resigns instead (victory)\n", me); fflush(g_log); }
        resign_send();
        return;
    }
    exit_confirm();
}

internal int (*g_chat_console)(const char *text);   // test/control.c chat_console, set by the wiring: 1 if a command
internal void __thiscall hook_ingame_chat(ee_chat_msg *msg) {
    // chat runs on every PC: the claim goes by the sender (+0xA, as hook_resign), so every PC ends the game alike
    // (only the local player's own word claimed before - a multiplayer desync); the refusal line is the sender's only
    int me = (int)local_player_index(), from = 0;
    void *pm = me < nplayers() ? game_players()[me] : NULL;   // (a spectator's console too)
    const char *text = chat_msg_get_text(msg);
    int refused = 0, local = pm && player_get_msg_id(pm) == chat_msg_get_from(msg);
    for (int i = 1; text && !from && i < nplayers(); i++) {
        void *p = player_at(i);
        if (p && !g_players[i] && player_get_msg_id(p) == chat_msg_get_from(msg)) from = i;
    }
    if (local && text && *text == '>' && g_chat_console) {   // the console: the player's line shown, the command run
        chat_msg_execute(msg);
        g_chat_console(text);
        return;
    }
    if (from && text && victory_word(text))
        refused = !claim_victory(from, "the chat word");
    chat_msg_execute(msg);
    if (text) {   // the talk with each player: what this PC's player saw of it (the game's filter)
        int sender = local ? me : 0;
        for (int i = 1; !sender && i < nplayers(); i++) {
            void *p = player_at(i);
            if (p && player_get_msg_id(p) == chat_msg_get_from(msg)) sender = i;
        }
        if (sender) talk_chat(sender, text);
    }
    if (local && text && !refused && own_player()) llm_player_chat(text);
    if (!refused || from != me) return;
    // not yet: a system line under the player's own, naming who still holds out
    char names[200] = "", line[320];
    for (int j = 1; j < nplayers(); j++) {
        void *pj = player_at(j);
        if (j == me || !pj || is_out(pj)) continue;
        if (allied_with(me, j) && (g_victory_off || (g_players[j] && g_lord[j] == me))) continue;
        if (names[0] && os_strlen(names) < 150) os_strcat(names, ", ");
        if (os_strlen(names) < 150) os_strcat(names, player_name(pj));
    }
    os_strcpyn(line, sysf("victory_not_yet", NULL, NULL, NULL, "names", names, NULL), sizeof line);

    ee_game_data *opt = game_data();
    system_line(line, opt ? game_data_get_line_ms(opt) * 2 : 20000);
    if (g_log) fprintf(g_log, "# victory: refusal shown: %s\n", line);
}

// diplo: the stance matrix; diplo why A B: AI A's opinion of B by its reasons (memory.c); diplo A B S: player A takes stance S (0 allied, 1 enemy) towards B, as the stance
// message does (tests: what a human's declaration does)
internal void cmd_diplo(char *out, const char *args) {
    int a = -1, b = -1, s = -1;
    if (!strcmp(args, "exit") || !strcmp(args, "resign")) {   // diplo exit / resign: the menu's confirmed action (tests)
        if (args[0] == 'e') hook_exit_confirm(); else resign_send();
        REPLY("done\n");
        return;
    }
    if (!strcmp(args, "screen")) {   // diplo screen: the diplomacy screen opened as the game screen's button does (event
        // 23, EEUIEMGDisplayDiplomacy, of the creator ui.event_creators[5]) and the vassal rows of its last opening (tests)
        void *uim = ui_manager();
        ee_ui_form *cur = uim ? ui_current_form(uim) : NULL;
        ee_ui_event *ev = cur ? ui_event_new(5, cur, 23) : NULL;
        if (!ev) { REPLY("error: no game screen\n"); return; }
        ui_event_execute(ev, cur, 0);   // (the screen's own open runs at the UI's next update: ask again for its rows)
        REPLY("opened %d times so far; the last opening's vassal rows:\n%s", g_ds_opened, g_ds_said);
        return;
    }
    if (!strncmp(args, "chat ", 5)) {   // diplo chat TEXT: the local player sends TEXT to everyone (tests)
        chat_send(args + 5);
        REPLY("sent\n");
        return;
    }
    if (sscanf(args, "observer %d", &a) == 1) {   // diplo observer 0|1: the test observer counts in blocks (tests)
        g_block_observer = a;
        REPLY("block_observer=%d\n", a);
        return;
    }
    if (sscanf(args, "surrender %d", &a) == 1) {   // diplo surrender P: AI P resigns at the next safe point (tests)
        if (!g_players[pslot(a)] || !player_at(a)) { REPLY("error: P%d is no AI player\n", a); return; }
        os_atomic_or(&g_resign_queue, 1 << a);
        REPLY("P%d resigns; citizens %d, centers %d, no citizens since %.1f min\n", a, g_ws.citizens[a], g_ws.centers[a],
              g_no_citizens_since[a] / 60000.0);
        return;
    }
    if (sscanf(args, "offer %d %d %d", &a, &b, &s) == 3) {   // diplo offer A B C: AI A offers B an alliance against C (tests)
        if (!g_players[pslot(a)] || !player_at(b) || !player_at(s)) { REPLY("error: P%d is no AI or no P%d / P%d\n", a, b, s); return; }
        offer_alliance(a, b, s, game_time());
        REPLY("P%d offers P%d an alliance against P%d (pending %d)\n", a, b, s, g_offer_t[a][b] != 0);
        return;
    }
    if (sscanf(args, "capit %d %d", &a, &b) == 2) {   // diplo capit A B: AI A capitulates to B (tests)
        if (!g_players[pslot(a)] || !player_at(b)) { REPLY("error: P%d is no AI or no P%d\n", a, b); return; }
        capitulate(player_at(a), a, b, game_time());
        REPLY("P%d capitulates to P%d (pending %d, lord %d)\n", a, b, g_offer_t[a][b] != 0, g_lord[a]);
        return;
    }
    char mv[16];
    if (sscanf(args, "propose %d %15s %d", &a, mv, &b) >= 2) {   // diplo propose A move [C]: put a move of the rules to A's model
        static const char *const k[P_N] = { "alliance", "betray", "capitulate", "rebel" };   // (towards the local player, C: the third)
        int kind = 0;
        while (kind < P_N && strcmp(mv, k[kind])) kind++;
        if (kind == P_N || !g_players[pslot(a)]) { REPLY("error: diplo propose A alliance|betray|capitulate|rebel [C]\n"); return; }
        int h = own_player();
        REPLY("P%d: %s to P%d %s\n", a, k[kind], h, llm_propose(a, h, kind, b > 0 ? b : 0, game_time()) ? "put to the model" :
              "not asked (no decide mode, or a job is open)");
        return;
    }
    if (!strcmp(args, "met")) { contact_dump(out); return; }   // diplo met: who has met whom, when, how (ai/contact.c FIRST CONTACT)
    if (sscanf(args, "unmeet %d %d", &a, &b) == 2) {   // diplo unmeet A B: the two have not met (a test's strangers)
        if (a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX || a == b) { REPLY("error: diplo unmeet A B\n"); return; }
        g_contact.at[a][b] = g_contact.at[b][a] = 0, g_contact.how[a][b] = g_contact.how[b][a] = 0;
        REPLY("P%d and P%d have not met\n", a, b);
        return;
    }
    if (sscanf(args, "meet %d %d", &a, &b) == 2) {   // diplo meet A B: the two meet now
        if (a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX || a == b || !player_at(a) || !player_at(b)) { REPLY("error: diplo meet A B - two players in the game\n"); return; }
        if (have_met(a, b)) { REPLY("P%d and P%d have met (diplo met)\n", a, b); return; }
        contact_make(a, b, game_time(), CONTACT_TEST);
        REPLY("P%d and P%d meet\n", a, b);
        return;
    }
    if (lc_cmd(out, args)) return;      // diplo claim A [B RES] (ai/landclaim.c)
    if (quiet_cmd(out, args)) return;   // diplo quiet A [B], diplo protect A B (ai/quiet.c A QUIET WAR)
    if (!strncmp(args, "trade ", 6)) {   // diplo trade A [B]: AI A's view of its resources, the trade it would offer (ai/trade.c TRADE)
        a = b = 0;
        sscanf(args + 6, "%d %d", &a, &b);
        trade_dump(out, a, b);
        return;
    }
    if (sscanf(args, "exit %d %d", &a, &b) == 2) {   // diplo exit A B: AI A ends its alliance with B now, without the chance (THE EXIT)
        double chance;
        if (!mod_ai(a) || b < 1 || b > PLAYERS_MAX) { REPLY("error: diplo exit A B - A an AI of the mod, B a player\n"); return; }
        const char *why = exit_why(player_at(a), a, b, game_time(), &chance);
        if (!why) exit_now(player_at(a), a, b, game_time());
        if (why) REPLY("P%d doesn't leave: %s\n", a, why);
        else REPLY("P%d ends its alliance with P%d (now %s)\n", a, b, allied_with(a, b) ? "STILL ALLIED" : "not allied");
        return;
    }
    if (sscanf(args, "burden %d", &a) == 1) {   // diplo burden A: AI A's allies and the minutes each has let it bleed alone (THE UNEQUAL BURDEN)
        if (!mod_ai(a)) { REPLY("error: diplo burden A - an AI of the mod\n"); return; }
        REPLY("P%d's allies (the opinion's point a minute past %d minutes of its losses, %d units or more, without a kill of theirs):\n", a,
              BURDEN_IDLE_MIN, BURDEN_BLEED);
        for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++)
            if (j != a && player_at(j) && allied_with(a, j))
                REPLY("  P%d: %d min, its part of the opinion %.1f%s\n", j, g_ally_idle[a][j], g_mem.part[a][j][OP_IDLE_ALLY],
                      !block_member(j) ? " (outside the blocks: not counted)" : g_lord[a] == j || g_lord[j] == a ? " (lord and vassal: not counted)" :
                      power_of(j) * 4 < power_of(a) ? " (under a quarter of its strength: not counted)" : "");
        return;
    }
    if (sscanf(args, "exit %d", &a) == 1) { exit_dump(out, a); return; }   // diplo exit A: its allies, would it leave each (THE EXIT)
    if (sscanf(args, "rebel %d", &a) == 1) {   // diplo rebel A: AI A's rebellion against its lord, now, without the dice
        if (!g_players[pslot(a)]) { REPLY("error: P%d is no AI\n", a); return; }
        const char *why = vassal_rebellion(player_at(a), a, game_time(), 0);
        REPLY("P%d %s%s\n", a, why ? "doesn't rebel: " : "rebels", why ? why : "");
        return;
    }
    if (sscanf(args, "peace %d", &a) == 1) {   // diplo peace A: whom AI A is at peace with, since when, and why it keeps each (PEACE BROKEN) - nothing done
        if (!mod_ai(a)) { REPLY("error: P%d is no AI of the mod\n", a); return; }
        REPLY("P%d's peaces (diplo.c PEACE BROKEN):\n", a);
        for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
            double chance;
            if (j == a || !player_at(j) || relation_of(a, j) != REL_NEUTRAL || relation_of(j, a) != REL_NEUTRAL) continue;
            int front;
            const char *why = peace_break_why(player_at(a), a, j, game_time(), &chance, &front);
            REPLY("  with P%d since %.1f min, its %s: ", j, g_peace_since[a][j] / 60000.0, regard_role_key(a, j));
            if (why) REPLY("keeps it - %s\n", why);
            else REPLY("would end it, %.1f%% a minute\n", chance / 1000.0);
        }
        return;
    }
    if (sscanf(args, "threaten %d %d", &a, &b) == 2) {   // diplo threaten A B [bluff]: AI A threatens B now, without the dice (ai/treaty.c AN AI THREATENS)
        if (!mod_ai(a)) { REPLY("error: P%d is no AI of the mod\n", a); return; }
        const char *why = NULL;
        if (!threat_make(a, b, game_time(), strstr(args, "bluff") != NULL, &why)) { REPLY("P%d doesn't threaten P%d: %s\n", a, b, why ? why : "?"); return; }
        REPLY("P%d threatens P%d%s - %s\n", a, b, strstr(args, "bluff") ? " (a bluff)" : "",
              threat_open(a, b) ? (mod_ai(b) ? "refused: the war still to declare" : "it waits for the answer") : "accepted");
        return;
    }
    if (sscanf(args, "spoils %d %d", &a, &b) == 2) {   // diplo spoils L V: were V L's vassal now - L's allies' parts (THE SPOILS), nothing done
        int paid[7] = { 0 };
        if (a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX || a == b || !player_at(a) || !player_at(b)) { REPLY("error: diplo spoils L V - two players in the game\n"); return; }
        if (mod_ai(b)) capit_offer(player_at(b), paid);   // (what its capitulation would pay)
        spoils_taken(a, b, paid, out);
        return;
    }
    if (sscanf(args, "allies %d", &a) == 1) { allies_dump(out, a); return; }   // diplo allies A: its allies with its enemies (ALLIES OF ENEMIES)
    if (sscanf(args, "ultimatum %d %d", &a, &b) == 2) {   // diplo ultimatum A B [bluff]: AI A's ultimatum to its ally B now, without the patience
        int en[PLAYER_SLOTS], n;
        const char *why = NULL;
        if (!mod_ai(a) || b < 1 || b > PLAYERS_MAX || !player_at(b)) { REPLY("error: diplo ultimatum A B - A an AI of the mod, B a player\n"); return; }
        if (!mutual(a, b) || !(n = ally_enemies(a, b, en))) { REPLY("P%d sends P%d no ultimatum: no ally of its that is allied with an enemy of its\n", a, b); return; }
        if (!ultimatum_make(a, b, en, n, game_time(), strstr(args, "bluff") != NULL, &why)) { REPLY("P%d sends P%d no ultimatum: %s\n", a, b, why ? why : "?"); return; }
        REPLY("P%d's ultimatum to P%d%s (%d of its enemies, P%d first) - %s\n", a, b, strstr(args, "bluff") ? " (a bluff)" : "", n, en[0],
              !mutual(a, b) ? "it has left the alliance (nothing B could leave)" :
              threat_open(a, b) ? (mod_ai(b) ? "refused: it leaves at its next minute" : "it waits for the answer") : "accepted");
        return;
    }
    if (sscanf(args, "threat %d %d", &a, &b) == 2) { threat_dump(out, a, b); return; }   // diplo threat A B: what B makes of a threat of A's
    if (sscanf(args, "break %d %d", &a, &b) == 2) {   // diplo break A B: AI A ends its peace with B, now, without the dice - or why not
        if (!mod_ai(a)) { REPLY("error: P%d is no AI of the mod\n", a); return; }
        double chance;
        int front;
        const char *why = peace_break_why(player_at(a), a, b, game_time(), &chance, &front);
        if (why) { REPLY("P%d doesn't end its peace with P%d: %s\n", a, b, why); return; }
        peace_break(player_at(a), a, b, game_time(), 0);
        REPLY("P%d ends its peace with P%d (by itself: %.1f%% a minute) - now %s\n", a, b, chance / 1000.0, relation_of(a, b) == REL_ENEMY ? "at war" : "NOT at war");
        return;
    }
    if (sscanf(args, "terms %d %d", &a, &b) == 2) {   // diplo terms P H: AI P's terms for peace with H (the AI voice)

        char t[400];
        int r = peace_terms(a, b, t, sizeof t);
        REPLY("P%d -> P%d: %s (%d; score %.0f, opinion %.0f)\n", a, b, r ? t : "not at war", r, player_at(a) ?
              peace_score(player_at(a), a, b, game_time()) : 0.0f, a > 0 && a < PLAYER_SLOTS && b >= 0 && b < PLAYER_SLOTS ? g_opinion[a][b] : 0.0f);
        return;
    }
    if (!strcmp(args, "kills")) {   // diplo kills: units / buildings each player destroyed of each other one
        for (int k = 1; k < nplayers(); k++)
            for (int v = 0; v < nplayers(); v++)
                if (K_MILITARY(g_kills[k][v]) || g_kills[k][v][K_CIVIL] || g_kills[k][v][K_BUILDINGS]) {
                    uint32_t r[K_N], *row = g_kills[k][v];
                    kills_recent(k, v, r);
                    REPLY("P%d killed of P%d: army %u, airforce %u, marine %u, civilian %u, buildings %u (last %d min: %u, "
                          "%u, %u, %u, %u)\n", k, v, row[K_ARMY], row[K_AIR], row[K_NAVY], row[K_CIVIL], row[K_BUILDINGS],
                          KILLS_RECENT_MIN, r[K_ARMY], r[K_AIR], r[K_NAVY], r[K_CIVIL], r[K_BUILDINGS]);
                }
        REPLY("done\n");
        return;
    }
    if (sscanf(args, "offer %d %d", &a, &b) == 2) {   // diplo offer P H: AI P offers human H an alliance now (tests)
        if (!g_players[pslot(a)] || g_players[pslot(b)] || !player_at(a) || !player_at(b)) { REPLY("error: P%d no AI or P%d no human\n", a, b); return; }
        g_offer_t[a][b] = game_time() ? game_time() : 1;
        g_offer_kind[a][b] = 0;
        g_offer_vs[a][b] = 0;
        g_offer_last[a][b] = game_time();
        REPLY("P%d offers P%d an alliance; its stance towards P%d stays %d\n", a, b, b, stance_of(player_at(a), b));
        return;
    }
    if (sscanf(args, "demand %d %d", &a, &b) == 2) {   // diplo demand A B: AI A demands that B become its vassal, now (tests)
        if (a == b || !mod_ai(a) || !player_at(b) || is_vanilla_idx(b) || is_vassal(a) || is_vassal(b)) { REPLY("error: P%d one of the mod's AIs, P%d one of them or a human, neither a vassal\n", a, b); return; }
        int would = demand_whom(player_at(a), a, game_time());
        demand_vassalage(a, b, game_time());
        REPLY("P%d demands vassalage of P%d: %s (by itself now: %s%d)\n", a, b, g_lord[b] == a ? "it submits" : g_offer_t[a][b] ? "it stands" : "refused",
              would ? "of P" : "of no one ", would);
        return;
    }
    if (sscanf(args, "capitulate %d %d", &a, &b) == 2) {   // diplo capitulate P A: AI P capitulates to A now (tests)
        if (!g_players[pslot(a)] || !player_at(a) || !player_at(b) || a == b) { REPLY("error: P%d is no AI player or bad P%d\n", a, b); return; }
        capitulate(player_at(a), a, b, game_time());
        REPLY("P%d capitulates to P%d: %d %d %d %d %d offered%s\n", a, b, g_promise[a][2], g_promise[a][3], g_promise[a][4],
              g_promise[a][5], g_promise[a][6], g_lord[a] == b ? " - accepted" : "");
        return;
    }
    if (!strcmp(args, "roles")) { regard_roles(out); return; }   // diplo roles: how each AI sees each player (ai/regard.c)
    if (sscanf(args, "targets %d", &a) == 1) { tv_targets_dump(out, a); return; }   // diplo targets A: whose land AI A's soldiers go at (territories.c)
    if (sscanf(args, "why %d %d", &a, &b) == 2) {   // diplo why A B: AI A's opinion of B by kind, its role, the pair's last events
        if (a < 1 || a > PLAYERS_MAX || b < 1 || b > PLAYERS_MAX) { REPLY("error: diplo why A B (players 1-%d)\n", PLAYERS_MAX); return; }
        REPLY("P%d's opinion of P%d: %.2f\n", a, b, g_opinion[a][b]);
        mem_params(a);
        for (int k = 0; k < OP_KINDS; k++)
            if (g_mem.part[a][b][k] != 0)
                REPLY("  %-18s %+8.2f%s\n", k_op_word[k] + 4, g_mem.part[a][b][k],
                      fabsf(g_mem.part[a][b][k]) >= g_mem_par[a].cap[k] - 0.005f ? "   (its cap)" : "");
        if (g_mem.earlier[a][b] != 0) REPLY("  %-18s %+8.2f\n", "earlier", g_mem.earlier[a][b]);
        char why[300];
        mem_why(why, sizeof why, a, b, 3, 1);
        REPLY("why: %s\n", why);
        regard_dump(out, a, b);
        if (lc_res(a, b)) REPLY("claim: it wants a mine of theirs - diplo claim %d\n", a);
        REPLY("the last events:\n");
        for (uint32_t q = 0, shown = 0; q < MEM_N && q < g_mem.next && shown < 20; q++) {
            uint32_t i = (g_mem.next - 1 - q) % MEM_N;
            if (g_mem.e[i].ai != a || g_mem.e[i].j != b) continue;
            shown++;
            REPLY("  %6.1f min  %-16s %+7.2f  n %d\n", g_mem.e[i].t / 60000.0, k_op_word[g_mem.e[i].kind < OP_KINDS ? g_mem.e[i].kind : OP_START] + 4, g_mem.e[i].pts, g_mem.e[i].n);
        }
        return;
    }
    if (sscanf(args, "tribute %d %d %d", &a, &b, &s) == 3) {   // diplo tribute A B N: A's tribute of N gold reaches AI B
        int amount[7] = { 0, 0, 0, 0, 0, s, 0 };
        diplo_tribute(player_at(b), player_at(a), amount);
        hist_tribute(a, b, s);
        REPLY("P%d -> P%d: tribute %d, opinion %.0f\n", a, b, s, b > 0 && b < PLAYER_SLOTS && a > 0 && a < PLAYER_SLOTS ? g_opinion[b][a] : 0.0f);
        return;
    }
    sscanf(args, "%d %d %d", &a, &b, &s);
    if (player_at(a) && player_at(b) && a != b && (s == 0 || s == 1)) {
        set_stance(a, b, s);
        REPLY("P%d -> P%d: %d\n", a, b, stance_of(player_at(a), b));
        return;
    }
    int n = nplayers();
    REPLY("stance of row towards column (0 allied, 1 enemy) / opinion; teams locked %d, scenario %d\n    ", TEAMS_LOCKED, scenario_game());
    for (int j = 1; j < n; j++) REPLY("      P%-2d", j);
    REPLY("  power  wars answered\n");
    for (int i = 1; i < n; i++) {
        void *pi = player_at(i);
        if (!pi) continue;
        REPLY("P%-2d ", i);
        for (int j = 1; j < n; j++) {
            if (i == j) REPLY("        -");
            else if (g_players[i]) REPLY("  %d/%5.0f", stance_of(pi, j), g_opinion[i][j]);
            else REPLY("  %d      ", stance_of(pi, j));
        }
        REPLY("  %6.0f  %u%s", g_ws.power[i], g_diplo_answers[i], is_out(pi) ? " (out)" : "");
        if (g_lord[i]) REPLY("  capitulated to P%d", g_lord[i]);
        for (int j = 1; j < n; j++) if (g_pressure[i][j] >= 1) REPLY("  threat P%d %.0f", j, g_pressure[i][j]);
        REPLY("\n");
    }
}

internal void diplo_install(const char *test_ini) {
    g_answer_war = g_set_ai[1].answer_war;
    g_ai_diplomacy = g_set_ai[1].ai_diplomacy;
    g_surrender = g_set_ai[1].surrender;
    g_blocks = g_set_ai[1].alliance_blocks;
    g_stance_lines = g_set_ai[1].stance_lines;
    g_auto_victory = g_set.auto_victory;
    if (test_ini) {
        g_block_observer = ini_int("autotest", "block_observer", 0, test_ini);
    }
    if (g_texts_missing) g_ai_diplomacy = g_surrender = g_blocks = g_stance_lines = g_auto_victory = 0;   // they speak (texts.c)
    int ok = patch_msg_pay_tribute(hook_tribute);
    int chat = patch_msg_ingame_chat(hook_ingame_chat);
    BOOL kills = patch_kill_stat(kill_stat_thunk);
    if (g_log) fprintf(g_log, "# diplomacy: kills by pair %s\n", kills ? "ok" : "FAILED");
    int leave = patch_msg_resign(hook_resign) + patch_exit_confirm(hook_exit_confirm);
    int screen = patch_diplomacy_open(hook_diplomacy_open);
    if (g_log) fprintf(g_log, "# diplomacy: answer_war=%d ai_diplomacy=%d surrender=%d alliance_blocks=%d auto_victory=%d, tribute hook %d, chat hook %d, leave hooks %d/2, screen hook %d\n",
                       g_answer_war, g_ai_diplomacy, g_surrender, g_blocks, g_auto_victory, ok, chat, leave, screen);
}
