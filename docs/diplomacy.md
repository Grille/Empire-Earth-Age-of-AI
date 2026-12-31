# Diplomacy, personalities and the AI voice

## Diplomacy

The original AI has no diplomacy at all: declaring war on it changes nothing on its side, and it never makes
peace or alliances. With the mod:

- **War is answered:** whoever declares war on an AI gets war back, with a revenge attack and a taunt.
- **Peace and alliances:** an AI judges peace offers by its opinion of you, the strength of both sides, how
  recently you attacked it and its character. Tribute buys goodwill. AIs ally against a much stronger enemy,
  and a disloyal one may betray a weak ally. Nothing changes in scenarios or with locked teams.
- **Beside its allies:** before an AI gives in to an enemy - to a demand, or of its own accord when it is beaten - it
  counts the allies that are at war with that enemy too, and the enemy's allies against it. A loyal AI holds out longer
  beside an ally, up to twice as long. An ally that kills nothing of the enemies' while it loses units, or while an
  enemy's army is in its town, counts less by the minute, and after 5 such minutes no more. An AI that would give in even with your help doesn't offer you an alliance against that enemy.
- **A war nobody fights:** everyone begins at war with everyone, so an AI tells a war with fighting from one
  without: units lost between the two in the last 10 minutes, or soldiers at the other's base. It demands
  vassalage only of one it is fighting. In a war that has been quiet for 10 minutes it may offer peace - to those
  it has no quarrel with (its personality's `quiet` row: by default one it likes, or one stronger than itself; a
  calm character an equal too) - and it takes your peace proposal more readily. One it has been at peace with for
  10 minutes and is far stronger than (its `demand_vassal`), and would have as a vassal, it may offer its
  protection: you become its vassal for the share of your income it asks. Both are offers on the diplomacy
  screen, withdrawn after 5 minutes without an answer; refusing the protection costs nothing.
- **Ideologies:** every personality believes in something - order, freedom, faith or progress (`ideology` in its file) - and
  judges by it what players do to each other. Order respects strong lords and loyal vassals and despises rebels and
  broken alliances (an equal who gathers vassals is a rival to it); freedom likes whoever sets a vassal free or helps
  the weak, and resents vassals taken and threats; faith honours allies who stand by each other, mercy, gifts and
  Wonders, and resents betrayal and slaughtered citizens; progress likes trade and brokered peace and resents a broken
  one. You and the computer players are judged alike, by every AI that has met both sides; the numbers are the record `judge` in
  `mod/computer.eeai`. It is one part of its opinion of you, capped and fading, and never
  outweighs a betrayal. What an AI holds against someone by it is a reason for war like land it wants, and it looks for
  its partners first among those who hold the same against that player. Having the same ideology gives nothing by
  itself. The diplomacy screen's relationship shows an AI's ideology and the deed that weighs most ("Freedom: took a
  vassal --"). One of freedom demands no vassals. Not in scenarios or with locked teams (dll/ai/ideology.c).
- **A mine it wants:** an AI that is short of gold, iron or stone and has no mine of it left to settle claims one a
  neighbour holds, beside its land or across the water. The
  diplomacy screen shows it beside how it sees you: "Wants a mine of yours: Iron". It is no part of its opinion of
  you. While it is short of the resource in its bank too, it makes you one trade offer that names the mine; a deal that
  brings it some, or a share of your income, lets the claim rest for 30 minutes. Without one it may, after 10 minutes
  or more, demand the resource once of a neighbour it is at peace with, or else war (its personality's `claim` row: by
  default of an equal rival, of those it dislikes and of the weak) - your minimap flares at the mine then. An ally, and
  an AI that finds you too strong, only offers the trade; one at war with you says nothing. Several AIs' offers and
  demands come at least 5 minutes apart. A claim of 10 minutes or more without a deal also makes it likelier that the
  AI ends its peace with you (`claim_war`), and at war with you its attacks from beside the mine go there first. The
  claim ends when it finds another mine, needs none or you give yours up.
- **Offers to you are messages:** an AI offering you an alliance (or peace inside your block) only says so; it
  stays at war until you set it to allied (2 minutes), and only then turns allied itself. An alliance offer waits
  5 minutes for your answer (Accept or Reject on the diplomacy screen): left unanswered, the AI withdraws it with
  a line of its own and asks later the next time (after 20, then 40 minutes) - as after a refusal.
- **Stance lines** (`stance_lines`): only the AIs' stance changes towards you are shown, naming the AI ("Khan
  Temur is now your enemy"). The game's line for every change - also between AIs, without saying towards whom - is
  `stance_lines=all`; `none` shows none (the personalities still speak).
- **Alliance blocks:** everyone linked by alliances is one block, with peace inside it: two AIs allied with you
  (or with the same AI) don't fight each other. An AI at war with you that joins your block offers you peace.
  Whoever turns on a member breaks the block, and every other AI picks a side (`alliance_blocks`). Joining
  means peace with the whole block, so an AI refuses an alliance when it - or one of its allies - holds a grudge
  against one of yours (and says who stands in the way). Vassals have no say in their lord's alliances - they
  make peace as told, grumbling if they hold a grudge.
- **Capitulation:** when your army is in its base and the fight is lost, an AI offers peace and tribute
  ("set us allied"); accept and it pays and stays loyal. Proud personalities hold out longer. It
  has no time limit but no cease-fire either: the AI fights on until you accept, spending what it needs
  (you get what its stock still holds), and withdraws the offer once it holds its own again.
  You can demand it yourself on the diplomacy screen, with a share of its income: from about four times its
  strength on it listens (beaten in its own town, from the strength it gives in at by itself), and the stronger you
  are, the larger a share it takes. Refusing, it says that it might serve you for less, or that it fights on.
- **Haggling:** on the diplomacy screen an AI says how far off an offer was, not its price, and shows what it thinks
  of you in words and signs. Close to a deal it makes a counter-offer (a card, 3 minutes): more than the least it
  would take, the more the greedier it is, and coming down as you go up. Refused offers annoy it - it asks more for
  a few minutes: little for an offer better than your last, most for an insult or the same again; pride adds,
  forgiveness shortens it. It isn't part of its opinion of you, and a deal ends it. `diplomacy_numbers` shows the
  numbers, for testing.
  A vassal has no diplomacy of its own: no offers, no betrayal, and whoever asks it for peace is sent to its lord.
  Its wars and peaces are its lord's: at war with whoever the lord is at war with, at peace with everyone else, and
  whoever attacks a vassal is at war with its lord. That holds for you as a vassal too. A computer player's vassal
  tells whoever it is drawn into a war or a peace with that its lord is the reason. A vassal that turns on its
  lord is free, and so is one its lord attacks.
- **A vassal someone else is fighting:** whoever fought a player in the last 10 minutes and is at peace with its new
  lord chooses: peace with the vassal, or war with its lord too. An AI decides at once: its side's strength against
  theirs, more willing the more aggressive it is, the more of the fighting was its own and the less it likes the lord. You
  get a message and the lord's proposal (3 minutes: accepted or not answered it is peace, refused it is war with
  both). Before it takes a vassal an AI looks at who would fight for it: too strong for the two of them, and it
  doesn't; nor does it take one that a friend or protector of its fought more than it did.
- **A lord's protection:** an AI lord sends soldiers when enemies on its vassal's land are more than the vassal can deal
  with, over land and while its own land is safe. A lord - you too - that kills none of its vassal's enemies for 5 minutes in
  which the vassal loses units costs itself the vassal's goodwill, minute by minute.
- **A vassal's freedom:** a vassal that has grown about as strong as its lord asks to be set free - the two stay allied,
  and the share it paid ends. If it dislikes its lord it threatens war and rebels when refused. You can free a vassal as a
  gift or for a price, and ask your own lord for your freedom, on the diplomacy screen.
- **A vassal asks for supplies:** a vassal that has no mines for what its next epoch lacks, and finds nobody to trade
  with, asks its lord for it - you too, on the diplomacy screen, with 3 minutes to answer. It never asks for more than would
  leave you with less of it than it has. An AI lord promises what it can spare and pays it by and by, from a quarter of what
  it gathers: more to a vassal it likes, less the greedier it
  is. Supplies earn the vassal's goodwill; refused, it thinks less of its lord and waits longer before it asks again.
- **A vassal asks for a mine:** a vassal whose citizens find no place at mines of its own asks its lord for the right to work
  one of the lord's, one nobody works - one mine a request. You get it on the diplomacy screen, with a flare at the
  mine and 3 minutes to answer. With your leave it sends its citizens and puts a Settlement beside the mine, no tower and
  nothing else. As soon as you send a citizen to the mine its own leave; a minute after the last of yours is gone they come
  back, and once yours have been there for 3 minutes the right is over and its Settlement is taken down. An AI lord agrees
  while it has places at its mines to spare and doesn't dislike the vassal, and ends it when it is short of places itself.
- **Peace between others:** the diplomacy screen's "Peace with" asks a player for peace with someone it is at war with, who
  isn't part of the deal. An AI weighs it as a peace that enemy offers itself, and adds a quarter of its opinion of you
  (`attitude.mediate`); a tribute or a threat in the same offer comes on top. The enemy has to agree too and is asked at
  once. If it refuses, the first one's word stands for 5 minutes: any deal in which the other agrees closes both, and what
  was promised is paid only then. You can give the same yourself: your peace with a friend of theirs, for a price. A vassal
  leaves it to its lord, and an ally with a grudge can stand in the way, as with any peace. Of whoever made the peace an AI
  thinks better, the more the stronger its enemy's side was (not if it was threatened into it); whoever breaks one an AI
  made within 30 minutes loses that AI's goodwill too, and a human who made it is told.
- **An AI in the middle:** at war with neither of two others who fight, an AI brings about peace when the one losing is its
  protector, friend or ward (`attitude.peacemaker`); one it doesn't care for, and doesn't dislike, may buy it
  (`sell_peace`, `peace_fee`). In a fought war one side wants the peace and the other rarely does, so the one that wants it
  pays the other's price, of all its resources and as far as the peace is worth that to it; the payment goes straight
  across as the peace is made (in the proposal: "900 Food - Engineer Vauban"). The fee comes on top. For a friend there is no fee, and the AI in the middle adds what is
  missing, as far as the peace is worth that to it. Whoever paid thanks it half as much. It speaks up only where it
  expects a yes from the computer players among the two, so what reaches you is a real offer - with half of what the peace is
  worth to the other side, when that side wants it. You are asked first, the other side after your yes. The same two are asked
  again after 10 minutes, 20 and 40 after failures; you by any AI no sooner than after 5. You have 3 minutes to answer;
  only refusing a plea for a friend costs a little goodwill.
- **Reputation:** breaking an alliance is seen by every AI - each thinks worse of the traitor, the more loyal it
  is (twice as much if the victim is its own ally). Attacking your own vassal is three times as bad, and right after
  accepting its capitulation (taking the tribute, then attacking) five times.
- **Victory over vassals:** your vassals are at peace with each other, not allied, which would keep the game running for ever. Once every
  other player has capitulated to you, you are told so; play on as long as you like, and type `sieg` (or
  `victory`) in the chat to end the game as the winner. Resigning or exiting from the menu then counts as
  a victory too.
- **Ending the game yourself** (`auto_victory=0`): the game no longer ends on its own when one alliance is left;
  once nobody stands against you, a hint says so, and `sieg`/`victory`, Resign or Exit ends it as a victory.
- **Saved games:** the AIs remember across save and load - grudges, alliances, capitulations, pending offers
  (a small `.ageofai` file next to each save; `save_state`).
- **Surrender:** an AI that has lost all its citizens and can't train new ones resigns (with a last line),
  instead of leaving its last buildings for you to hunt down (`surrender`, not in scenarios). It gives up to
  whoever destroyed the most of it lately, and doesn't capitulate or take sides in a war once it is beyond saving.
- **Capitulating in time:** an AI is beaten when an enemy's army stays by its main town, or stands on its built-up land with
  more soldiers than it has left, and a tenth of its buildings are gone. How many times stronger the enemy must be
  follows its pride, caution and how it sees that enemy (`attitude.yield_<role>`), and sinks the fewer
  soldiers it has left against theirs on its land.

## Personalities and texts

- **Personalities** (optional folder [`config/personalities`](../config/personalities)): every AI gets a name, a favoured
  colour on random maps, character traits (aggression, loyalty, pride, greed, forgiveness, caution, talk) and
  its own lines for situations of the game: greetings, attacks, being attacked, new ages, winning and losing,
  diplomacy. Six personalities are included, in English (other languages: at the release, a file each). A saved
  game finds its personalities again.
  A file is a personality when its class builds on computer (`class fuchs : computer`). `_template.eeai` is an
  empty personality with every key explained: copy it to a new name to make your own.
- **The mod's own texts** are in its subfolder `mod/`: `computer.eeai` is no personality (an abstract class) but
  the base every personality's class names: neutral lines for what must not go unsaid (war, peace, offers waiting for your answer,
  capitulation, victory), the diplomacy's rules and a few shared values. A personality without a line for such a
  situation uses its line, and AIs without any personality speak only these lines. `prompt.eeai` holds everything
  the mod tells the language model (the AI voice: who the AI is, the rules, the game as it stands, the situations,
  the tools) - every personality's last layer, so a personality can say any of it its own way
  (`prompt = { ... }`). `system.eeai` holds the system lines it shows you (offers waiting for your answer, chat
  hints, victory) in English. Placeholders in braces are filled in. The mod has no texts of its own: these files
  belong to it like the DLL - without them it says nothing (no personalities, no AI voice, no diplomacy of its own;
  a message at the start tells so).
- **The format** of all these files is the scripts' language ([scripts.md](scripts.md)), without the
  commands: the keys the mod reads in records - `personality = { ... }`, `lines = { greeting => ... }` - and names
  of the file's own outside them (`weakling = them.strength * 2 < me.strength`), each `name = value`, where a
  value is an expression - a `"string"` with `{placeholders}` and `{expressions}` in it, a
  `["list", "of", "strings"]` (one at random), conditions
  (`allied ? "Welcome back."`), fallbacks (`a ?? b`) - over the game as it stands: what the AI thinks of you, how
  strong each side is, how long the war has lasted, whether you betrayed it before, what you paid it, its epoch.
  Everything - the format, the expressions, every value, every situation - is in
  [`config/personalities/README.md`](../config/personalities/README.md), which goes into the folder with the files. A mistake is
  logged with the file and line and only that key is skipped; `strict_parsing=1` in ageofai.ini shows every mistake
  at once (for whoever writes texts).
- **Editing them in VS Code:** [`extensions/eeaimod-texts`](../extensions/eeaimod-texts) highlights the `.eeai`
  files - records, keys, strings, placeholders, expressions; an unknown key, situation or epoch name shows as an
  error - and the checker's mistakes while typing (`ageofai_check --lsp`, dll/check/lsp.c: the open files'
  unsaved texts checked a moment after each change; completion and hover from the game's tables and the files' names:
  dll/check/lsp_know.c; definitions, uses and the types - a hover's, the members after a dot - from the checker's
  record of each name it passes: dll/check/lsp_refs.c, expr.c "THE LANGUAGE SERVER'S RECORD"; extension.js its client). `python scripts/build/pack_vscode.py`,
  then `code --install-extension local/work/eeaimod-texts.vsix` and reload the window. The grammar takes the names from the DLL's sources (`scripts/build/gen_vscode_grammar.py`).
- **Play style** (experimental, `ai_style=1`, off by default): a personality can also change how its AI plays
  (attack timing, army share, home guard). Off, every AI plays the same, tested way.

## The AI voice

- **AI voice** (optional, `[llm] llm_enabled=1`): a language model on your PC (LM Studio, Ollama, llama.cpp - any
  server with the OpenAI chat API) speaks for the AIs. Their lines come in their own words, knowing the game's
  state (who is at war with whom, who is stronger, what they think of you, how many soldiers, citizens and buildings each of you has destroyed of the other's - in the whole game and in the last 20 minutes), and they answer when you write to them
  in the chat - the game's chat filter decides who gets your line (everyone, allies, enemies or the players you
  chose); of those, the one you name answers ("Temur, ..." - a typo or the first letters will do), else the last one
  you heard, else the only one that got it. In single player a line nobody will answer gets a system line saying
  why (no AI named, the filter reaches none or not the one you named, the model can't be reached; with the AI voice
  off, once a game: the AIs don't read the chat). Words only: the model decides
  nothing, and an AI can't be talked into anything - it knows its terms for peace (the tribute it asks - somewhat
  more than the rules that decide would take -, or why no price would: its pride after your declaration, an ally's veto, a
  grudge too deep), so it can name its price and its words match what it will do. Tribute amounts and names must survive the rewording, else the fixed line is shown;
  without a server (or too slow, `timeout`) the fixed lines show as before. Only on your PC - in multiplayer each
  player's own model (or none). `character =>` in a personality file adds a few words about it for the model.
  - **The model decides** (`decide=1`, single player, a model with tool calls): your peace offers are answered by
    the model, and in the chat it can make peace, declare war on you or send you a tribute - real deals ("pay me
    1000 and we have peace" holds if it says so). The rules only limit it: what isn't possible right now (its
    pride after your declaration, an ally's veto, being a vassal, war within 5 minutes of an alliance, more than a
    quarter of its stock as tribute) is never offered to it, and without an answer in time the rules decide. Its
    nature and the rules' verdict are its advice. Everything else (answering war, capitulations, alliances between
    the AIs, betrayal) stays with the rules.
  - **The AIs talk to each other** (`llm_ai_talk=1`, single player): when one AI says something to another (a
    declaration of war, a betrayal, an alliance offer, a capitulation), they talk it over - a few messages, each
    pair with its own memory of what they told each other (and what one tells another, you don't learn - it may tell
    you something else). Words only, their decisions stay with the rules. One exchange at a time, at most one a minute
    (`ai_talk_gap`), your own conversations go to the model first; `ai_talk_show=1` lets you read along.
  - **The model decides between the AIs too** (`ai_decide=1`, single player): an AI's alliance offer or capitulation
    to another AI is answered by the other's model (accept or refuse - and haggle: "an alliance against Gunther?
    250 gold first"), and in their talks an AI can offer peace, declare war on an ally or send a tribute. The rules
    still limit what is possible (an ally's veto, a vassal, war only after 5 minutes of alliance) and decide when
    the model doesn't answer; answering war, betrayal and taking sides in a split alliance stay with the rules.
  - **Nobody is special** (`equal=1`): the model isn't told who is human - you are another leader like the AIs, and
    no AI is told it is played by the computer.

## Debugging

The AIs can also explain themselves in the chat (`ai_debug_chat=debug`, a debug aid): attacks, new ages, towers, walls,
siege, home guard.
