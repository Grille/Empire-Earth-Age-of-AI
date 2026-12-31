// WHAT THE AI SAYS AND ASKS ITS PERSONALITY: the one door from ai/ to voice/ (scripts/build/layers.py). The situations it
// has a line for, its debug chat, its personality's traits and decisions, diplomacy's system lines and the language
// model's turns - declared here, made in voice/ (persona.c, chat.c, texts.c, llm.c).

// a personality's traits, 0-100 (trait(pl, T_LOYALTY); 50 without a personality)
enum trait { T_AGGRESSION, T_LOYALTY, T_PRIDE, T_GREED, T_FORGIVENESS, T_CAUTION, T_TALK, T_N };

// the situations a personality has a line for (persona_say) - their keys, chance, cooldown and audience: persona.c k_lines
enum line_kind {
    L_GREETING, L_THEY_DECLARE_WAR, L_THEY_BETRAY, L_ACCEPT_PEACE, L_REFUSE_PEACE, L_OFFER_ALLIANCE,
    L_THEY_ACCEPT_ALLIANCE, L_THEY_IGNORE_OFFER, L_BETRAY, L_THEY_SEND_TRIBUTE, L_THEY_SEND_SMALL_TRIBUTE, L_ATTACK,
    L_UNDER_ATTACK, L_BUILDING_LOST, L_EPOCH_UP, L_ENEMY_AHEAD, L_WINNING, L_LOSING, L_DESPERATE, L_ENEMY_DEFEATED,
    L_ALLY_DEFEATED, L_DEFEATED, L_WONDER_THREAT, L_WONDER_HELP, L_WONDER_NOHELP, L_HELP_LAND, L_HELP_AIR, L_HELP_NAVAL,
    L_HELP_NONE, L_SURRENDER, L_CAPITULATE, L_THEY_ACCEPT_CAPITULATION, L_THEY_REFUSE_CAPITULATION, L_ANNOUNCE_ATTACK,
    L_ALL_SUBMITTED, L_OTHER_VICTORY, L_REFUSE_PEACE_THEIR_ALLY, L_REFUSE_PEACE_MY_ALLY, L_GRUMBLE_AT_LORD,
    L_REFUSE_PEACE_AS_VASSAL, L_TERRITORY_TAKEN, L_TERRITORY_LOST, L_TERRITORY_HELD, L_LANDING, L_TITLE,
    L_DEMAND_VASSALAGE, L_ACCEPT_VASSALAGE, L_REFUSE_VASSALAGE, L_THEY_ACCEPT_VASSALAGE, L_BREAK_PEACE, L_THREATEN,
    L_GIVE_IN_TO_THREAT, L_DEFY_THREAT, L_GIVE_ULTIMATUM, L_LEAVE_ALLY_OVER_ENEMY, L_THEY_KEEP_SPOILS, L_PASS_ON_SPOILS,
    L_END_ALLIANCE, L_RESENT_LORD, L_COMPLAIN_TO_ALLY, L_OFFER_TRADE, L_THEY_ALLY_WITH_ENEMY, L_WITHDRAW_OFFER,
    L_OFFER_PEACE, L_OFFER_PROTECTION, L_REFUSE_DEAL_LOW, L_REFUSE_DEAL_INSULTED, L_REFUSE_DEAL_TIRED, L_COUNTER_OFFER,
    L_CLAIM_MINE, L_THREATEN_OVER_MINE, L_ACCEPT_ALLIANCE, L_REFUSE_ALLIANCE,
    L_ASK_FREEDOM, L_DEMAND_FREEDOM, L_THEY_GRANT_FREEDOM, L_THEY_REFUSE_FREEDOM, L_GRANT_FREEDOM, L_REFUSE_FREEDOM,
    L_WAR_AS_VASSAL, L_WAR_ON_ALLY_AS_VASSAL, L_PEACE_AS_VASSAL,
    L_WARN_OFF_VASSAL, L_FIGHT_OVER_VASSAL, L_GIVE_UP_VASSAL,
    L_ACCEPT_MEDIATION, L_REFUSE_MEDIATION, L_ASK_PEACE_FOR_FRIEND, L_SELL_PEACE, L_ARRANGE_PEACE,
    L_WARN_TRESPASS, L_THREATEN_OVER_TRESPASS, L_PROTEST_FRIENDLY_FIRE,
    L_PROTEST_KILLED_CITIZENS, L_PROTEST_DESTROYED_BUILDING, L_EXCUSE_BUILDUP, L_WARN_OF_BUILDUP,
    L_ASK_SUPPLIES, L_THEY_REFUSE_SUPPLIES, L_SEND_SUPPLIES, L_REFUSE_SUPPLIES,
    L_ASK_MINE, L_THEY_GRANT_MINE, L_THEY_REFUSE_MINE, L_GRANT_MINE, L_REFUSE_MINE, L_LEAVE_MINE,
    L_N
};

// what an AI wants, from its personality's texts (persona_decide) - the rules around them are diplo.c's
enum decide { D_PEACE_SCORE, D_N };   // (seek_ally and ally_score until 2026-12-20: on_second's rules now)

// the debug chat's kinds (ai_say), each with its cooldown (chat.c)
enum chat_kind { CHAT_SAY, CHAT_EPOCH, CHAT_ATTACK, CHAT_ROUTE, CHAT_TOWER, CHAT_WALL, CHAT_SIEGE, CHAT_COUNTER,
                 CHAT_GUARD, CHAT_STATUS, CHAT_KINDS };

internal int g_say_tribute[7];   // {tribute}, {tribute_total}: amounts by resource (stock index 2..6), set by the caller (diplo.c)
internal int g_texts_missing;   // the mod's files aren't there (mod/system.eeai, prompt.eeai, computer.eeai, units.eeai): it says nothing

internal PRINTF_LIKE(3, 4) int ai_say(ee_player *pl, enum chat_kind kind, const char *fmt, ...);   // a debug chat line (ageofai.ini chat)
internal int chat_level(void);
internal void chat_tick(ee_player *pl, unsigned idx, uint32_t now);
internal void chat_stance_line(ee_player *pl, int stance);   // the game's own line on a change of stance
internal void system_line(const char *text, int ms);
internal void line_plain(char *out, size_t cap, const char *text);   // a system line's text without its colour marks (chat.c)
internal int persona_say(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third);   // a situation's line
// A DEED WAITS FOR ITS WORDS (the player 2026-12-23: "maybe watever action or offer the ai want to do only activates once
// the text is written? (or it failed and the fixed line is used)" - with a language model the system message of an offer
// or a declaration came seconds before the AI's own words for it). What an AI does towards the player at this PC says its line by
// say_first, before anything of it is done: 1 - its words are being written, the caller leaves without a trace; as
// they come, or fail to (the fixed line then), again(pl, arg, now) looks whether the deed still stands and does it
// anew, and say_first says them there. 0 - said (or the line's own chance says nothing), go on: no model, another player's ear,
// multiplayer (each PC has words of its own: a deed can't wait for them).
typedef void (*say_again_fn)(ee_player *pl, const int *arg, uint32_t now);
internal int say_first(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third, say_again_fn again, int a, int b, int c);
internal int say_waits(int ai, int to);   // a deed of ai's towards player to waits for its words (voice/llm.c)
internal int say_may_wait(int ai, int to);   // ... would, asked now
internal int say_written(enum line_kind k);   // in say_first's `again`: the words written for situation k are to be said now
internal void persona_second(ee_player *pl, ee_player *enemy, double seconds);   // its on_second(): what it does of its own accord (ai/deeds.c)
internal void persona_attack(ee_player *pl, ee_player *target);   // the game's attack wave sets out (attack.c's route hook)
internal void persona_attack_launched(unsigned ai);
internal void persona_attack_on(ee_player *pl, ee_player *target);   // an attack sets out: announce_attack and attack (ai/news.c: a push)
internal void persona_assign(ee_player *pl);
internal double persona_decide(ee_player *pl, int k, ee_player *them, ee_player *enemy);
// a number of AI pl's personality: an expression of its names worked out with the AI as me ("memory.war.fade": its
// record's member) - its own names, its layers' after them; 0 none (a mistake: told), *out untouched
internal int persona_number(ee_player *pl, const char *expr, double *out);
// ... worked out with them as them (NULL: none) - a number into *num, or (num NULL) a text into text (cap bytes): 1 a
// number, 2 a text, 0 none (a mistake: told)
internal int persona_value(ee_player *pl, ee_player *them, const char *expr, double *num, char *text, int cap);
// whether AI pl's personality (its bases, too) has a name at all: a save plays its own, one made before the name hasn't
internal int persona_knows(ee_player *pl, const char *name);
internal const char *player_name(ee_player *pl);
internal int trait(ee_player *pl, enum trait t);
internal float capit_share(ee_player *pl);
internal float tribute_worth(ee_player *pl);
internal void tribute_text(const int *amount, char *buf, int cap);
internal void x_errors_show(void);   // strict parsing: the mistakes in the texts as system lines
// the system texts (mod/system.eeai): one filled, by its key
internal const char *sysf(const char *key, ee_player *pl, ee_player *other, ee_player *third, ...);
internal int tsub(char *out, int cap, const char *key, ee_player *pl, ee_player *other, ...);
internal const char *tnum(char *buf, int n);
// the language model ([llm]): it decides, answers, remembers
internal int llm_ai_deciding(void);
internal int llm_ai_offer(int from, int to, int kind, int third);
internal PRINTF_LIKE(2, 3) void llm_happened(int ai, const char *fmt, ...);
internal void llm_player_chat(const char *text);
internal void talk_note(int with, const char *text);   // a line of the mod's in the talk with player `with` (grey: a treaty's answer)
internal void talk_chat(int from, const char *text);   // a chat line player `from` sent (every PC): into the talk logs
internal int llm_propose(int ai, int h, int kind, int third, uint32_t now);
internal int llm_unbound(void);
// the local player's treaty proposal to AI ai (ai/treaty.c): 1 its model decides it (treaty_llm_done), 0 the rules do
internal int llm_treaty(int ai, int h, const char *what, const char *verdict);
