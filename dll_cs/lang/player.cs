// A PLAYER: me, them, player(3), game.players[3] - its values, its relations with another player (A.opinion(B)), a
// script's effects on it. Its text is its name; it equals only itself (lord == them). Nothing where a value doesn't
// apply (a relation with oneself, a war that isn't): a T? - checked before it is used (docs/scripts.md "Types").
namespace ageofai.lang;

[numbered]
class player
{
    /// its name - the same as the player itself in a text: {them} = {them.name} (an AI's with its title: "King Brann")
    text name;
    /// an AI's title as its personality's title => gives it now ("King" - worked out every 10 s) - nothing without one
    text? title;
    /// an AI's gender as its personality's gender = gives it: gender.female, gender.male - none without one (a human, the
    /// game's own computer player; "" in a text): {me.gender == gender.female ? "Queen" : "King"}, {me.gender} "female"
    gender gender;
    /// its soldiers (all numbers of units are counted every 10 seconds)
    int soldiers;
    /// its citizens
    int citizens;
    /// its units: soldiers and citizens - to scale a number to the game's stage: population_limit, max_population
    int population;
    /// its buildings
    int buildings;
    /// its towers
    int towers;
    /// its wall pieces
    int walls;
    /// its units and buildings of a filter: unit.<identifier> (one type), kind.<kind> (the game's family, every
    /// epoch's: kind.towers, kind.citizen), or a list of them - any of them: them.count(kind.towers),
    /// me.count([kind.tank, kind.tank_strong]) (docs/units.md: the identifiers and kinds)
    [method]
    extern int count(filter of);
    /// its units and buildings on the map now, by id - of a filter (as count's: p.units(kind.tank)) or all (p.units())
    [method, script]
    extern unit[] units(filter of = default);
    /// its Town Centers and Capitols
    int centers;
    /// the land territories it holds: those where it has the most finished buildings that hold ground - a tower, a
    /// Town Center, a Capitol, a production building (game/territory.c's rule, counted every 10 s while an AI of the
    /// mod's plays: ai/news.c) - me.territories > them.territories * 2
    int territories;
    /// its fighting strength (its soldiers' hit points, 30 a building) - to compare: them.strength > me.strength *
    /// 2
    int strength;
    /// its place by strength among the players still in, 1 = the strongest
    int rank;
    /// its epoch: the name in a text (as the game shows it; in a decision the English name, alike on every PC),
    /// 1 (Prehistoric) .. 15 (Space) as a number - compare it with epoch.middle etc.
    [mine]
    epoch epoch;
    /// its colour: the name in a text (in the game's language), 1 (blue) .. 17 as a number - compare it with
    /// color.red etc.
    color color;
    /// its civilization's name, as the game shows it (Karthago in a German game; an AI's personality may give it
    /// another: civilization=) - nothing when none is chosen; in a decision the English name, alike on every PC
    text? civilization;
    /// its civilization in the game's database, in English in every language (Carthage) - for conditions:
    /// them.civilization_en == "Carthage"
    text? civilization_en;
    /// an AI's ideology, by which it judges what players do to each other (its personality's ideology): "order", "freedom",
    /// "faith" or "progress" - "" without one (a human)
    text ideology;
    /// 1 while it is still in the game
    bool alive;
    /// 1 for the human player at this PC - in a decision 1 for any player a human plays, alike on every PC
    bool human;
    /// how many have capitulated to it
    int vassals;
    /// how many are allied with it (both ways), still in - allies alone: mine
    [mine]
    int allies;
    /// how many it treats as enemies, still in - enemies alone: mine
    [mine]
    int enemies;
    /// its traits, a share: 0% .. 100% (50% without a personality) - aggression > 60%, {pride:%} in a text
    [mine]
    float aggression;
    [mine]
    float loyalty;
    [mine]
    float pride;
    [mine]
    float greed;
    [mine]
    float forgiveness;
    [mine]
    float caution;
    [mine]
    float talk;
    /// its lord, the player it capitulated to - a player: them.lord.name, lord == them; nothing when it has none
    player? lord;
    /// how long it has served its lord - nothing when it has none
    int? vassal_minutes;
    /// how badly its lord protects it: the part of its citizens, buildings and land a vassal lost to its enemies lately - 0
    /// when nothing was lost, or it is nobody's vassal
    float unprotected;
    /// how many minutes its own gathering needs for what it lacks most - of its next epoch's price when that is due, else of
    /// what it plans to buy: 0 when it lacks nothing (or is a human), 1000 when it gathers none of it
    float supply_wait;
    /// of the citizens its needs want at the mines, the part that has found no place there for some minutes: 0 when every one
    /// has one (or it is a human), 100% when it has no mine at all
    float mines_short;
    /// its stock - another's too (the AI's spies): them.gold; a script sets it: p.gold = 500, p.food += 100
    [set]
    int food;
    [set]
    int wood;
    [set]
    int stone;
    [set]
    int gold;
    [set]
    int iron;
    /// the five resources together - to scale amounts: them.tribute(me) > me.stock / 2
    int stock;
    /// its unit limit: the game's setting and its own share (a scenario's Pop Cap changes that) - a script sets it:
    /// p.unit_limit = 300
    [set]
    int unit_limit;
    /// 1 while it sees the whole map, no fog (a scenario's Visibility-On) - a script sets it: p.map_revealed = true
    [set]
    bool map_revealed;
    /// -100..100: what A thinks of B - in a text in words: hostile, unfriendly, indifferent, friendly, trusting
    /// (round(opinion): the number). An AI's opinion; a human's of an AI is a guess from what the AI did to them
    /// (war, a betrayal, peace, tribute, a refusal, their losses), nothing of another human
    [relation]
    public extern float opinion(player b);
    /// 1 when A and B are enemies, both of them
    [relation]
    public extern bool at_war(player b);
    /// 1 when A and B are allied, both of them
    [relation]
    public extern bool allied(player b);
    /// 1 when A treats B as an enemy (whatever B does)
    [relation]
    extern bool hostile(player b);
    /// whether AI A trusts B: 1 - allied, its trust earned (the alliance has held long enough, by A's caution); -1 - B
    /// betrayed A once, or another so lately that it still counts (by A's forgiveness); 0 neither - nothing for a human A
    [relation]
    public extern int? trust(player b);
    /// how AI A sees B, by B's strength against A's own and A's opinion and trust (the personality's regard record):
    /// "protector", "friend", "ward", "threat", "rival", "nobody", "danger", "enemy" or "prey" - nothing for a human A
    /// or before A's first look (a minute into the game)
    [relation]
    public extern text? role(player b);
    /// the resource - "gold", "iron" or "stone" - AI A claims a mine of B's for: it is short of it, has no mine of its
    /// own left to settle, and B holds one beside its land or across the water - "" without a claim
    [relation]
    public extern text claim(player b);
    /// what AI A holds for or against B by its ideology (the memory kind ideals: what B did to others) - a part of its
    /// opinion of B; 0 for a human A
    [relation]
    public extern float ideals(player b);
    /// how long the war of A and B has lasted: from both enemies until both are allied again (a peace offer doesn't
    /// end it; in accept_peace: the war just ended) - nothing without a war
    [relation]
    extern int? war_minutes(player b);
    /// how long A and B have been allied - nothing when they are not
    [relation]
    extern int? alliance_minutes(player b);
    /// how long A and B have been at peace: neither at war nor allied (one of them an AI) - nothing when they are not
    [relation]
    extern int? peace_minutes(player b);
    /// 1 when A and B are on one side: allied with each other, or through others (an ally's ally)
    [relation]
    extern bool same_side(player b);
    /// the strength of A and all on its side together, B not counted - whom B would have against it: p.side_strength(me)
    [relation]
    extern int side_strength(player b);
    /// 1 while AI A dislikes B: its opinion under regard.disliked, or a betrayal it still holds against B - as it is now,
    /// where role(p) follows only once it has been so for some minutes
    [relation]
    extern bool dislikes(player b);
    /// 1 while AI A and its ally B have a common enemy - or had one until lately: within regard.common_cause minutes
    [relation]
    extern bool common_cause(player b);
    /// the share of what it gathers that A gives B, by a treaty or as its vassal: 25%, 50%, 75% - 0 without one
    [relation]
    extern float income_share(player b);
    /// minutes since A last gave in to a threat of B's - nothing when it never did
    [relation]
    extern int? gave_in_minutes(player b);
    /// how long AI A has claimed a mine of B's (claim) - nothing without a claim, while a deal for that resource
    /// holds it, after A demanded some of it already, and while A has enough of it
    [relation]
    extern int? claim_minutes(player b);
    /// the share of the land round AI A's own that B holds, as far as A knows - of the territories beside what it holds or
    /// could still settle, the free ones counted: small while land is left, more as it runs out; me.hemmed_by(p)
    [relation]
    extern float hemmed_by(player b);
    /// how long AI A has been preparing a war on B in secret (its deed scheme), its strike of the last minutes too - nothing
    /// without a scheme
    [relation]
    extern int? scheme_minutes(player b);
    /// minutes since A's last scheme against B was over, called off or struck - nothing when there was none
    [relation]
    extern int? scheme_off_minutes(player b);
    /// what AI A's personality says of B: the number of its attitude record for how A sees B - me.attitude(p,
    /// attitude.war) is attitude.war_<role> of p's role, 0 while p has none - or of a row without roles: me.attitude(p,
    /// attitude.bluff). The row is written by its name in the record, no text: one the record has not is a mistake
    /// when the file is read
    [relation]
    extern float attitude(player b, text row);
    /// how often A turned on B while they were allied (an alliance of 2 minutes or more: a peace broken at once is
    /// war, not betrayal) - (B, minutes): in the last minutes; in they_betray the betrayals before the one it is about
    [relation]
    extern int betrayals(player b, float minutes = 0);
    /// how often A refused B's offers of peace or alliance - (B, minutes): in the last minutes
    [relation]
    extern int refusals(player b, float minutes = 0);
    /// B's alliance offers A left unanswered until B withdrew them, in a row - in they_ignore_offer those before this one
    [relation]
    extern int ignored(player b);
    /// resources A has paid B in this game - (B, minutes): in the last minutes, them.tribute(me, 15); in
    /// they_send_tribute / they_send_small_tribute what was paid before this tribute
    [relation]
    extern int tribute(player b, float minutes = 0);
    /// A's soldiers within 20 tiles of B's base now, while B treats A as an enemy (an AI's base)
    [relation]
    extern int near(player b);
    /// 1 when A's army is in B's town: its soldiers have stayed near B's base for a while (an AI's base)
    [relation]
    extern bool in_town(player b);
    /// minutes since A's last attack set out against B - nothing if none (an AI's: its pushes, the game's attack waves)
    [relation]
    extern int? attack_minutes(player b);
    /// B's units and buildings A has destroyed - (B, minutes): in the last minutes (whole minutes, the current one
    /// counts); a filter last picks which, as count's: unit.<identifier>, kind.<kind>, a list of them - or one of
    /// mod/units.eeai's lists (units, army, airforce, marine, military, civilians, buildings): them.kills(me,
    /// units), me.kills(them, 10, kind.tank), them.kills(me, 20, buildings)
    [relation]
    extern int kills(player b, float minutes = 0, filter of = default);
    /// 1 while A and B fight: 3 units or more lost between them in the last 10 minutes (a building counts 3), or
    /// soldiers of one at the other's base
    [relation]
    extern bool fighting(player b);
    /// 1 while A fights anyone but B (as fighting): its soldiers are taken
    [relation]
    extern bool fights_others(player b);
    /// what AI A's quiet war with B adds to its will for peace with it: attitude.quiet_<role> for how A sees B, and 40%
    /// more while both lose by a third side's Wonders - nothing while the war is no quiet one (at war and known to each
    /// other for 10 minutes, fewer than 3 units lost between them in the last 10, no soldiers at each other's base; or
    /// that third side's countdown on)
    [relation]
    extern float? quiet(player b);
    /// AI A's will for peace with B, as its answers weigh it: its personality's decide.peace_score and attitude.ally_<role>
    /// for B - above 0 it would make peace (or an alliance) with B; far below within pride x 5 minutes of B's declaration of
    /// war and while B's side is about to win by its Wonders
    [relation]
    extern float peace_will(player b);
    /// 1 when B holds Wonders of a side about to win by them - the countdown on - that AI A is not on: A loses the game
    /// unless one comes down
    [relation]
    extern bool wins_by_wonders(player b);
    /// I go to war with B: on an ally - the alliance betrayed - and on all on its side (my line betray); on my lord - I
    /// rebel - the same; at peace with B on B alone (my line break_peace). true: it will be done - towards you, with the
    /// language model deciding, a betrayal and a rebellion are put to the model; false: not now - at war with B
    /// already, an offer or a threat between us stands, I am another's vassal, not met, fixed teams, a scenario
    [deed]
    extern bool declare_war(player b);
    /// I threaten B, at peace with me: a tribute - or a share of what they gather - or war (attitude's threat_tribute and
    /// threat_share, my line threaten; refused, I declare the war - not with bluff true). false: as declare_war, or
    /// I threatened B in the last 10 minutes, or they have nothing to give
    [deed]
    extern bool threaten(player b, bool bluff = false);
    /// I prepare a war on B, at peace with me, in secret: my soldiers gather on my side of the border, towers and a Barracks
    /// go up there - my line excuse_buildup once B sees them. Strong enough for what I know of them, I break the peace
    /// (my line break_peace); on their guard, better thought of, or unable to bring enough I call it off without a word.
    /// false: as declare_war, a scheme of mine is under way, my last one against B was over less than 15 minutes ago, no
    /// border by land with a place of theirs I know, they pay me, I am at war with someone no weaker than I am
    [deed]
    extern bool scheme(player b);
    /// I tell B, a human, of the army `whose` gathers against them in secret (its deed scheme): my line warn_of_buildup, and a
    /// flare on their minimap where it stands. false: I haven't seen it (a third of the soldiers there at once), no such
    /// army, they have been told of it already - by anyone -, B a computer player or at war with me, I am a vassal
    /// and B isn't my lord, an ultimatum between us stands
    [deed]
    extern bool warn_of(player b, player whose);
    /// I end my alliance with B, the two of us at peace from then on (my line end_alliance). false: not allied, my lord or
    /// my vassal, a threat between us stands
    [deed]
    extern bool leave_alliance(player b);
    /// as a vassal I ask my lord B to set me free: we stay allied, as equals, and the share of my income I pay B ends (my line
    /// ask_freedom) - with threat true or else war (my line demand_freedom; refused, I rebel - not with bluff true). false: B is
    /// not my lord, my last request or a threat of mine still stands, or I asked in the last 10 minutes (20 and 40 after
    /// refusals)
    [deed]
    extern bool demand_freedom(player b, bool threat = false, bool bluff = false);
    /// as a vassal I ask my lord B for what my next epoch lacks, or else my plans (my line ask_supplies). A computer player
    /// answers at once, by its attitude.supplies, and pays what it promises from a quarter of what it gathers; you get the request on the
    /// diplomacy screen, with 3 minutes to answer - never more than leaves you as much of it as I have then. false: B is not my lord, I lack nothing, I found somebody to trade with in
    /// the last 2 minutes, B, a human, has no more of it than I, B still pays its last promise, a proposal or a threat between us stands, I asked in the last 10
    /// minutes (20 and 40 after refusals)
    [deed]
    extern bool ask_supplies(player b);
    /// as a vassal I ask my lord B to let my citizens work one of its mines, one that none of B's works (my line ask_mine): I put a
    /// Settlement beside it and nothing else, and leave as soon as citizens of B come. A computer player answers at once, by its
    /// attitude.mining_rights; you get the request on the diplomacy screen and a flare at the mine, with 3 minutes to answer.
    /// false: B is not my lord, my citizens have places enough at my own mines or I can still settle one, B has no such mine my
    /// citizens could walk to (a computer player: none to spare), a proposal or a threat between us stands, or I asked lately (5
    /// minutes after a yes, 10, 20 and 40 after refusals)
    [deed]
    extern bool ask_mine(player b);
    /// I offer B an alliance against `against`, at war or at peace with me (my line offer_alliance): a computer player answers
    /// at once, by its peace_will for me and 15% for the common enemy - at peace with `against` itself its attitude.join for
    /// them instead, 0 a no; you get the offer to accept on the diplomacy screen. false: allied already, `against` on my
    /// side or on B's, B a vassal or the game's own computer player, an offer, a proposal or a
    /// threat between us stands, my last offer to B under 10 minutes ago (20 and 40 after offers not taken), one of my
    /// side's allies can't stand B
    [deed]
    extern bool offer_alliance(player b, player against);
    /// I demand that B, at war with me, become my vassal - with attitude.demand_share of what they gather (my line
    /// demand_vassalage): a computer player answers at once, by its strength against mine and how it sees me; you get the
    /// demand on the diplomacy screen. false: not at war both ways, B a vassal or the game's own computer player, an offer
    /// stands between us, my last demand of B under 10 minutes ago, one of my side's allies can't stand B
    [deed]
    extern bool demand_vassalage(player b);
    /// I offer B, at war with me, peace (my line offer_peace): a computer player answers as to a treaty's peace, its quiet
    /// war counted; you get the offer on the diplomacy screen. false: not at war both ways, B a vassal or the game's own
    /// computer player, an offer or a proposal stands between us, my last offer to B under 10 minutes ago (20 and 40 after
    /// offers not taken), one of my side's allies can't stand B
    [deed]
    extern bool offer_peace(player b);
    /// I offer B, at peace with me, my protection: B my vassal, allied with me, paying attitude.demand_share of what they
    /// gather (my line offer_protection) - a computer player answers as to a treaty's "becomes vassal", and counts its need
    /// of protection; you get the offer on the diplomacy screen. false: not at peace both ways, one of us a vassal, B the
    /// game's own computer player, an offer, a proposal or a threat between us stands, my last offer or demand to B under
    /// 10 minutes ago (20 and 40 after offers not taken), one of my side's allies can't stand B
    [deed]
    extern bool offer_protection(player b);
    /// I bring about peace between B and `with`, a war of two others: for B's sake (my lines ask_peace_for_friend to `with`,
    /// arrange_peace to a human) - or, with paid true, for attitude.peace_fee of B's (my line sell_peace, arrange_peace when B is
    /// winning). Whoever of the two doesn't want the peace gets something for it from the other, as far as the peace is worth
    /// that to them; for B's sake I add what is missing, as far as it is worth that to me. You are asked first when you are
    /// one of the two (on the diplomacy screen), and it holds once both have agreed. false: the two not at war both ways, one a
    /// vassal or the game's own computer player, I am at war with either or haven't met both, a computer player of the two would
    /// refuse at any such price, something stands between one of them and me, the two were asked by anyone under 10
    /// minutes ago (20 and 40 after failures), you by any computer player under 5
    [deed]
    extern bool settle_war(player b, player with, bool paid = false);
    /// a script's: p.win() - the player is victorious, as a scenario's Victory: the game is over, the others lose
    [effect]
    extern void win();
    /// a script's: p.lose() - the player is defeated, as a scenario's Defeat
    [effect]
    extern void lose();
    /// a script's: A.war(B) - A treats B as an enemy (one way, as the game's stances: B's towards A stays; an AI
    /// may change its mind later)
    [effect]
    extern void war(player b);
    /// a script's: A.ally(B) - A treats B as an ally (one way)
    [effect]
    extern void ally(player b);
    /// a script's: p.flare(vec(40, 40)) - a flare on its minimap at a place (as a scenario's Minimap-Flare), seen where
    /// p plays
    [effect, script]
    extern void flare(vec2 at);
    /// a script's: p.spawn(unit.inf10_doughboy, vec(40, 40), 10) - new units of one type at a place (2 tiles apart, in
    /// a square), as a scenario's Create makes them, at the game's next step: returned at once, the script goes on and
    /// holds only when it first uses one of them or asks the map (p.units(), game.unit(id)); a trigger's are there at
    /// once
    [effect, script]
    extern unit[] spawn(unit_type type, vec2 at, int count = 1);
}
