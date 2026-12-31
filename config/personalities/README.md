# The personality files

This folder holds the words of eeaimod's computer players: their personalities, the system lines the mod shows
you, and what it tells a language model when the AI voice is on. Every file is plain text (UTF-8) with the
extension `.eeai`; this README is not read by the game. The files are read once, when Empire Earth starts - restart
the game after editing. The folder goes into the mod's folder `ageofai` next to Empire Earth.exe (`ageofai\personalities`, beside ageofai.ini); `ai_dir=` in ageofai.ini's `[general]` reads them from
somewhere else instead (for example where you edit it: `ai_dir=_aimod\config\personalities`, relative to the game folder
or absolute).

**Sharing a folder: `folder.link`.** A folder that holds a file `folder.link` (and nothing else) is the folder named
on that file's first line - absolute, or relative to the folder the link is in. Its subfolders are the target's, and
a subfolder may be a link of its own. So Art of Conquest can read Empire Earth's personalities
(`ageofai\personalities\folder.link` with `..\..\..\Empire Earth\ageofai\personalities`), a game the repository's
(`X:\...\_aimod\config\personalities`), or a mod of its own share only `mod\` (`mod\folder.link`). A link that is
wrong - a file beside it, a target that is no folder, more than 8 links in a row (a circle) - is a mistake the game
tells at its start; the log names every linked folder (`# texts: ... is ... (folder.link)`).

| File | What it is |
|---|---|
| `fuchs.eeai`, `livia.eeai`, `lucius.eeai` | A family and its children: `fuchs.eeai` (`abstract class fuchs : computer`) holds the schemers' books, rules and lines, no AI gets it itself; `livia.eeai` (`class livia : fuchs`) is Princess Livia - her name, gender, colours and character, the rest the family's -, `lucius.eeai` Prince Lucius, the same family with words, traits and numbers of his own (below, "A family") |
| `eroberer.eeai`, `temur.eeai`, `tomyris.eeai`, `arslan.eeai` | The conquerors, a family the same way: `eroberer.eeai` (`abstract class eroberer : computer`) holds the rules, the tally of conquests and the lines, its children are Khan Temur, Queen Tomyris (no peace with whoever killed many of hers) and Sultan Arslan (his mamluks, the desert, a lighter yoke) - no kin of each other, one family of play |
| `baumeister.eeai`, `hedda.eeai`, `vauban.eeai`, `zheng.eeai` | The builders: walls first, one war at a time; Master Builder Hedda, Engineer Vauban (asks help only against an enemy half again his strength: `ally_at`) and King Zheng of Qin (two wars at a time: `wars_at_once`) |
| `haendler.eeai`, `benedict.eeai`, `amalia.eeai`, `marco.eeai` | The merchants: every war a cost, every friend a customer; Merchant Benedict, Banker Amalia (peace once a war costs as much as it brings: `cost_ratio`) and Captain Marco (a sea trader, fights for his routes until a war costs twice what it brings) |
| `hitzkopf.eeai`, `brann.eeai`, `sigrun.eeai` | The brawlers: a fight is the best of company; Chieftain Brann and Sigrun of the Longship Clans (an axe for the club, picks a fight after 6 minutes of peace, not 10: `restless`) |
| `ritter.eeai`, `gunther.eeai`, `tomoe.eeai` | The knights: an oath kept, an ally never betrayed, the beaten spared; Sir Gunther and Lady Tomoe of the Minamoto (her samurai, the gods; mercy only once an enemy's side is under a third of her strength: `mercy`) |
| `_template.eeai` | An empty personality with every key, to copy |
| `mod/computer.eeai` | No personality but the base of every one (`abstract class computer : prompt`): neutral lines for what must not go unsaid (war, peace, offers, capitulation, victory), the `decide` rules, `this_war`, `many_dead`, `big_tribute`, `peace_base`. AIs without a personality speak with it |
| `mod/prompt.eeai` | What the mod tells the language model (`[llm]` in ageofai.ini): who the AI is, the game as it stands, the situations, the tools - for every personality that doesn't say it its own way |
| `mod/system.eeai` | The system lines the mod shows you (white, from nobody in particular) |

A file of this folder is a personality when it is a class an AI may get - not `abstract` - whose bases reach
`computer`: `class seefahrer : computer`. `mod/` holds the mod's own files: every personality builds on
`mod/computer.eeai`, the base of every one, and that on `mod/prompt.eeai` (see "Classes: building on other files"
below). They are part of the mod like its DLL -
the mod has no texts of its own: a key missing in `mod/system.eeai` or `mod/prompt.eeai` is a mistake, and without
the `mod/` files the mod says nothing (a message at the start): no personalities, no AI voice, no diplomacy of its
own - the computer players play on. A folder without any personality is fine: every AI speaks with
`mod/computer.eeai` then.

## A new personality

Copy `_template.eeai` to a new name in this folder, for example `seefahrer.eeai`, take the `//` from its
`namespace`, `using` and `class` lines (the class named as the file: `class seefahrer : computer`) and fill it in.
Every AI of a game
gets a personality at random, each one once before any repeats, and one of every family (the classes built on one
abstract class, below) before a family's second; on random maps its favoured colour comes first. To
give a player a particular one, set `personality_P2=seefahrer` (the file name without `.eeai`) in ageofai.ini.
`ai_lines=0` in ageofai.ini silences all lines, `ai_names=0` keeps the game's own player and civilization names.

```
namespace aoai.personalities
using aoai.unitkinds
class seefahrer : computer

personality = {
    name = "Ines",
    title => epoch < epoch.renaissance ? "Captain" : "Admiral",
    civilization => "Free Harbours",
    color = [color.lightblue, color.cyan],
    aggression = 40%,
    loyalty = 70%,
    character => "A sea captain: dry humour, proud of her fleet, keeps her word.",
}

// a name of the file's own, for its lines - worked out where it is used (=>)
friend => opinion > 30% ? "old friend" : "captain"

merge lines = {   // its own lines, computer's for the rest
    greeting => ["Fair winds, {them}.", "The tide is with us today."],
    they_declare_war => [
        them.betrayals(me) > 0 ? "Again, {them}? I should have known.",
        "You will regret this, {them}.",
    ],
    accept_peace => [them.kills(me, units) > 100 ? "Fine. I will not forget my dead."] ?? "Peace it is, {friend}.",
}
```

## The format

The same language runs the mod's test scenarios, with commands and statements on top
([docs/scripts.md](../../docs/scripts.md) in the mod's sources) - a personality's file only names values.

A file is made of `name = value` lines, one a line:

- **Records**, `name = { key = value, key => ..., ... }`: a comma after each entry (after the last one too, or
  not), over as many lines as you like, records in records. Those the mod reads hold its keys: a personality has
  `personality`, `lines`, `style`, `priorities`, `decide` and `prompt`; `mod/system.eeai` has `system`. Each key is
  written the way the mod uses it - `=` and `=>` never look alike:
  - `key = value` - **read once**: the personality's `name`, `color`, traits and `character` and its `style`, when
    the AI takes the personality.
  - `key => ...` - **worked out each time it is used**: every line in `lines` (each time it is said), `title` and
    `civilization` (every 10 s), `priorities` (every 10 s), `decide` (at each decision), the texts of `prompt` and
    `system` (each time they are filled). By the key, not the value: `title => "Sir"` too.

  The other one is a mistake when the file is read (`lines.greeting is worked out each time it is used: greeting =>
  ...`).
- **Names outside them** are the file's own (its *vars*): values its lines use, `{friend}` or `friend` - written
  anywhere outside those records, before or after the lines that use them. `name => ...` is worked out where it is
  used (it changes with the game and with who speaks to whom), `name = ...` is data, the same everywhere (see "Names
  of your own" below). A record of your own takes its entries the same way, `colors.dark`, `colors.light` - and
  `colors` the whole record: `colors = { dark = "black", light = "white" }`.
- **`namespace aoai.personalities`**, **`using aoai.unitkinds`**, **`using aoai.situation`**, **`using
  static aoai.game`** and **`class seefahrer : computer`** at its top, in that order and before anything else: its
  namespace, the groups of units it counts with, where its own words come from (below), and its class - the base
  whose lines, names and keys it builds on (see "Classes" below).
- **Where `me`, `them` and `minutes` come from** (the player 2026-12-10: "id like to express in the language where
  all the words like me and them come from"): a file names the classes whose members it uses by their own names,
  with `using` as it does a namespace (C#'s `static` left out: no namespace may have a class's name). `using aoai.situation` - the situation a line is worked out in: `me` (the AI that
  speaks), `them`, `enemy`, `lord`, my relations with them (`opinion`, `at_war`, `allied`), a member of mine
  without `me.` (`epoch`, `aggression`), `language` ...; `using aoai.game` - the game's values: `minutes`,
  `players_in`, `population_limit`, `max_population` (`game.minutes` needs none; `players` is `game.players`, the
  list - the count of those still in is `players_in`), and its methods: `player(2)` is `game.player(2)`. A script
  (docs/scripts.md) brings them in the same way. A file that uses one without its line is told so with its
  line (`them is aoai.situation's - using aoai.situation at the file's top`); a name of the file's own or a
  parameter of that name is the file's. The tables of both: "The game's values" below.

A file sees its own names, its class's bases' (a personality's `mod/computer.eeai` and `mod/prompt.eeai`),
`mod/system.eeai`'s names, and the names of the namespaces it uses - what its lines find when
they are worked out. Another personality's names it doesn't see: a name only `fuchs.eeai` has is "an unknown name" in
`ritter.eeai`, and `mod/computer.eeai` can't use a name only the personalities have (give it one of its own: theirs
replaces it).

**Namespaces** (docs/scripts.md "Namespaces"): `using aoai.unitkinds` at a file's top, before anything else, gives
it the groups of units and buildings (`army`, `units`, `buildings` ... of `mod/units.eeai`) - every shipped
personality has that line; a using is the file's own, its bases' usings don't count in it. A namespace's name by its
whole name needs none: `aoai.unitkinds.army`, `aoai.word.vassal` (the words of `language.eeai`); with `using aoai`,
`unitkinds.army` and `word.vassal`. A pack may put its files into a namespace of its own (`namespace mypack`): they
see each other's names, a file that uses it sees them too. A name two of a file's usings have is a mistake where it
is used, as in C#: write it whole (`mypack.strong`), a function too (`mypack.twice(2)`) - a name of the file's own
wins over both.

Names are case-sensitive - every name: the file's own, the keys and situations, the language's words (`true`,
`if`), the game's (`kind.towers`, `color.red`): `Army` is not `army`, and a name written in another case than its
own is told with the one there is ("an unknown name: Army - army is one"). Texts compare without their case
(`"Red" == "red"`).

A comment runs from `//` to the end of the line, also after a value (not inside a string) - as in the game's own
scripts (.rmv, .tai), where `#` is the preprocessor's (`#define`, `#include`): a `#` is a mistake. A value is an
**expression**; it may go over several lines while a `(`, `[` or `{` is open:

| Value | Meaning |
|---|---|
| `"text"` | A string. `\"` is a quote, `\\` a backslash, `\n` a line break, `\{` `\}` braces that are text (no placeholder). `'text'` works too. |
| `@"text"` | A verbatim string, as C#'s: no escapes and no placeholders - a `\` and a `{` are text, `""` is a quote. For paths: `@"Data\Scenarios\x.scn"` |
| `85`, `0.5` | A number |
| `["a", "b", "c"]` | A list: its items, nothing else. Said - as a line, in a `{placeholder}` - it is one of them, at random; `pick(l)` takes one in an expression. `len`, `first`, `item`, `contains`, `map_range` and the filters (`count`, `kills`) see all of them. A comma after the last item is fine. |
| `allied ? "Welcome back."` | A condition without `:` - nothing when it doesn't hold |
| `opinion > 30% ? "friend" : "stranger"` | One or the other |
| `a ?? b` | `a`, unless it is nothing: then `b` |
| `lord != null` | Something is there (`lord == null`: nothing) - `null` is nothing, compared only with `==` and `!=` |

**Inside a string**, braces hold a placeholder or an expression: `"Hello, {them}!"`,
`"Hello, {opinion > 30% ? "friend" : "you"}!"`. The quotes inside the braces belong to the expression and don't end
the string.

**Long values over several lines.** A line break counts as a space while a `(`, `[` or `{` is open. A string itself
(and a `{...}` inside it) stays on one line - for a long text, put strings side by side in `( )`: they are one
string. That works for every key, also in `prompt` and `system`, which take strings only:

```
offer_text => ("Peace, {them}? "
    "My walls have held so far - "
    "but I would rather build than fight.")

report => (
    allied ? "We stand together." :
    them.kills(me, units) > 10 ? (
        "You have killed {them.kills(me, units)} of mine. "
        "I have not forgotten."
    ) :
    "We are not friends - not yet."
)
```

Only inside `( )`: in a list, `["Hello" "Hi"]` stays a mistake (a missing comma), not one joined string. A text is
built in its string, never with `+` (which adds numbers): `"Gold: {me.gold}"`, `"{greeting}{farewell}"`.

**A mistake** - a missing quote or bracket, an expression that doesn't parse (also in a string's `{placeholder}`), an
unknown key, situation or record, a line outside `lines = { }` - is written to the log (`ageofai_log.csv` in the folder `ageofai`, lines starting with
`# texts:`) with the file and line, and only that key is skipped. The files are checked when the game starts, every
line, not only those that happen to be said. A bad file never stops the game.

**A name nobody knows** (`them.soldirs`, `{foo}`) is found when the file is read too and logged with its file and
line, but the key is kept. Some mistakes can only show while the game runs: `"a" * 2`, a text and a number added or
compared, a division by 0, a player who isn't there used without a check (`lord.soldiers` without a lord). Nothing
is guessed then. The mistake is logged, and what it is in is left out: an item of a list (`[foo > 3 ? "Ha!",
"Hello."]` says "Hello."), else the whole line, which then falls back like a line with nothing to say. A broken `{placeholder}` in a system text or prompt writes nothing.

**Writing texts?** Set `strict_parsing=1` in ageofai.ini (`[general]`): every mistake then comes up at once - those in
the files when the game starts, in a message box; those that only show while playing (`"a" * 2`, a player used who
isn't there) as a line in the game.

The VS Code extension in the mod's sources (`extensions/eeaimod-texts`) highlights these files and marks unknown keys,
situations and `epoch.` names - and shows the mistakes while you type: it starts `ageofai_check --lsp` (below; the
one in a folder above the file, or the setting `eeai.checker`), which checks each open file a moment after the last
change, unsaved, the way the game will read it - and offers what fits where you type (a record's keys with = or =>
as each is written, after a dot the members of what stands before it by its type - `them.`, `game.players[1].`, a
script's variable of a struct -, the values, functions and names the file reaches - its own, its bases', its
namespace's and usings' -, after a namespace's name and a dot its names (`unitkinds.`, `word.`), after `using` the
namespaces, after `class name :` the classes, after `merge` / `override` what the bases have), with what each is
when you point at it (a situation's description and chance, a member's or name's doc, a variable's type). F12 goes
to where a name is defined - a name of `mod/computer.eeai` used in a personality there, `unitkinds.army` in
`mod/units.eeai`, a script's variable to its
`let`, a struct's field to its line - and Shift+F12 lists its uses: a name of `mod/computer.eeai` in every
personality that uses it (and doesn't define its own), a member like `them.soldiers` wherever it is read. Any editor
that speaks the Language Server Protocol can start it the same way.

**Without the game:** `ageofai_check.exe` (next to `Empire Earth.exe`; a download of its own on the release page)
reads the personalities the way the game does at its start and lists every mistake the game would log there, as
`file:line: what`. Started by itself it checks the folder the game reads (`ageofai\personalities`, or `ai_dir`);
`ageofai_check <folder>` another one (a file of it checks its whole folder; a script is checked as a test run reads
it). In VS Code: Terminal > Run Task > "eeai: check this file" puts them into the Problems panel. Unit names
(`unit.b_farm`) are left to the game - only its data knows them - and so is what only shows while playing.

## Lines

Each key of `lines = { ... }` is a **situation**; its value is what the AI says then - usually a string or a list:

```
lines = {
    attack => "My riders are on their way.",
    greeting => ["Hello.", "Greetings, {them}.", "Who are you?"],
}
```

How a line is chosen:

1. The situation happens (the table below). Lines that aren't always said have a **chance** (scaled by the
   personality's `talk`: at talk=100 twice as often as at 50), a **cooldown** per AI, and need 3 seconds since the
   AI's last line.
2. The value is worked out: conditions leave items out, and of a list the line says one of its items, at random. The same text as
   last time is avoided when there is another.
3. **Nothing to say** - no key, `[]`, or a list whose conditions all fail - falls back to a more general situation
   (the fallback column), then to the bases (a pack's, `mod/computer.eeai` last) the same way, else the AI
   stays silent.
   A personality must have a line for what must not go unsaid (war, peace, offers, capitulation, victory, defeat),
   its own or a base's - else it is a mistake, told when the files are read.
4. Only those it is meant for hear it: everyone, the AI's allies, or the player it is said to (`{them}`).
5. With the AI voice on (`[llm]` in ageofai.ini) a language model says the line in the AI's own words, from its
   `character`, its traits and the game as it stands; the chosen line is its example.

**A line about an event doesn't count that event yet**: in `they_betray`, `them.betrayals(me) > 0` means they betrayed
me before - this is the second time; in `they_ignore_offer`, `them.ignored(me)` counts the offers they let run out
before this one; in `they_send_tribute` and `they_send_small_tribute`, `them.tribute(me)` is what they paid before this tribute
(`{tribute}` is this one). To say the count with this one: `{them.ignored(me) + 1} offers without an answer`,
`{them.tribute(me) + tribute_total} in all`.

The lines are English while they still change; translations come with a release - a file per language, in a form
still to be designed (a language needs conditions of its own for its grammar - one listener or several, gender - but
the AI's decisions what to say should stay the same in every language).

### Conditions and variety

```
angry = ["Go away.", "You again?"]

lines = {
    // nothing unless the condition holds - a list leaves it out
    greeting => [allied ? "Good to see you, ally.", "Hello, {them}."],

    // one or the other
    winning => opinion > 0 ? "Let us stay friends." : "You are next, {them}.",

    // the angry lines when they hate it, else the friendly ones
    they_send_tribute => [opinion < -50% ? angry] ?? ["Thank you!", "Most generous."],

    // a list in a list: each of its items counts as one (here a third each)
    refuse_peace => ["No.", angry],

    // now and then
    epoch_up => [chance(30%) ? "Progress, finally.", "A new age begins."],

    // one situation, told apart by how I stand with them: someone else has won
    other_victory => lord == them ? "Long live {them}, my lord!" : allied ? "We won together, {them}!" : "Enjoy it while it lasts.",
}
```

### Situations

A key says what the AI does (`accept_peace`, `offer_alliance`, `threaten`); one that starts with `they_` what the other
player did (`they_betray`, `they_accept_vassalage`).

<!-- situations: generated by scripts/build/gen_eeai_readme.py -->
| Situation | When - "you" is the AI | Heard by | Chance | Cooldown | Without a line |
|---|---|---|---|---|---|
| `greeting` | the game begins - a first word to everyone | everyone | 60% |  |  |
| `they_declare_war` | {them} has just declared war on you | {them} | always | 20 s |  |
| `they_betray` | {them}, your ally until now, has betrayed you and declared war | {them} | always | 20 s | `they_declare_war` |
| `accept_peace` | you accept {them}'s offer of peace (you are allied now) | {them} | always |  |  |
| `refuse_peace` | you refuse {them}'s offer of peace | {them} | always | 60 s |  |
| `offer_alliance` | you offer {them} an alliance against {enemy} | {them} | always |  |  |
| `they_accept_alliance` | {them} has accepted your alliance offer | {them} | always |  |  |
| `they_ignore_offer` | your offer to {them} went unanswered, and you withdraw it | {them} | always |  |  |
| `betray` | you betray {them}, your ally, and declare war on them | {them} | always |  |  |
| `they_send_tribute` | {them} sent you a generous tribute: {tribute} | {them} | always | 20 s |  |
| `they_send_small_tribute` | {them} sent you a tribute - a small one: {tribute} | {them} | always | 60 s |  |
| `attack` | your army sets out to attack {them} | its allies | 40% | 300 s |  |
| `under_attack` | your town is under attack | its allies | 60% | 240 s |  |
| `building_lost` | you lost a building | its allies | 25% | 180 s |  |
| `epoch_up` | you have just reached the {epoch} age | everyone | 50% | 60 s |  |
| `enemy_ahead` | an enemy is a whole age ahead of you | its allies | 40% | 600 s |  |
| `winning` | you are winning against {them} | {them} | 40% | 600 s |  |
| `losing` | you are losing the war | its allies | 50% | 600 s |  |
| `desperate` | you are close to defeat | its allies | always |  |  |
| `enemy_defeated` | {them} has been defeated | everyone | 80% | 30 s |  |
| `ally_defeated` | your ally {them} has been defeated | its allies | 80% | 30 s |  |
| `defeated` | you have been defeated | everyone | always |  |  |
| `wonder_threat` | their wonders are about to win them the game, or will with one more | everyone | always | 60 s |  |
| `wonder_help` | you will help to hold your ally's wonders, which are about to win you both the game | its allies | always | 60 s |  |
| `wonder_nohelp` | you have no help to give for an ally's wonder - only while the game's computer player runs (aoai_enabled = 0) | its allies | always | 60 s |  |
| `help_land` | you send land troops to help an ally - only while the game's computer player runs (aoai_enabled = 0) | its allies | always | 30 s |  |
| `help_air` | you send aircraft to help an ally - only while the game's computer player runs (aoai_enabled = 0) | its allies | always | 30 s |  |
| `help_naval` | you send ships to help an ally - only while the game's computer player runs (aoai_enabled = 0) | its allies | always | 30 s |  |
| `help_none` | you have no troops to send an ally who asked for help - only while the game's computer player runs (aoai_enabled = 0) | its allies | always | 30 s |  |
| `surrender` | you give up the game | everyone | always |  | `defeated` |
| `capitulate` | you capitulate: {them} is beating you, and you offer to PAY them a tribute for peace - you give, they receive; {them} sees the amounts in your offer, you name none | {them} | always |  |  |
| `they_accept_capitulation` | {them} accepted your capitulation: you PAY them the tribute you offered and serve them from now on - you name no amounts | {them} | always |  |  |
| `they_refuse_capitulation` | {them} did not accept your capitulation, and you withdraw it: the war goes on | {them} | always |  |  |
| `announce_attack` | your army is about to attack {them} | {them} | 60% | 300 s |  |
| `all_submitted` | every other player has submitted to {them}, your lord | {them} | always |  |  |
| `other_victory` | {them} has won the game | everyone | always |  |  |
| `refuse_peace_their_ally` | you refuse {them}'s peace offer because {enemy} in their alliance cannot be at peace with your side | {them} | always | 60 s | `refuse_peace` |
| `refuse_peace_my_ally` | you refuse {them}'s peace offer because your own ally {enemy} won't make peace with them | {them} | always | 60 s | `refuse_peace_their_ally` |
| `grumble_at_lord` | your lord {them} forces you to make peace with {enemy}, whom you hate | {them} | always | 60 s |  |
| `refuse_peace_as_vassal` | {them} offers you peace, but you are the vassal of {enemy} and have no diplomacy of your own - they must talk to {enemy} | {them} | always | 60 s | `refuse_peace` |
| `territory_taken` | you have taken a territory from {them}: their buildings there are gone, yours hold it now | {them} | 60% | 180 s |  |
| `territory_lost` | {them} has taken a territory of yours: the buildings that held it for you are gone | {them} | 60% | 180 s |  |
| `territory_held` | {them} attacked a territory of yours and was beaten off: it is still yours | {them} | 50% | 300 s |  |
| `landing` | your army has crossed the water and landed on {them}'s shore | {them} | 70% | 300 s |  |
| `title` | you have just taken a new title: from now on you are called {me} | everyone | always |  |  |
| `demand_vassalage` | you are beating {them} and demand that they become your vassal: they would serve you, and the war between you would end | {them} | always |  |  |
| `accept_vassalage` | {them} demanded that you become their vassal, and you give in: you serve them from now on | {them} | always |  |  |
| `refuse_vassalage` | {them} demanded that you become their vassal, and you refuse: the war goes on | {them} | always |  |  |
| `they_accept_vassalage` | {them} gave in to your demand: they are your vassal from now on, and the war between you is over | {them} | always |  |  |
| `break_peace` | you were at peace with {them}, and you end it now: you declare war on them, by your own choice | {them} | always |  |  |
| `threaten` | you are at peace with {them}, and you threaten them now: they pay you a tribute, or you declare war on them | {them} | always |  |  |
| `give_in_to_threat` | {them} threatened you, and you give in: they get what they demand | {them} | always |  |  |
| `defy_threat` | {them} threatened you, and you refuse: you give them nothing, whatever they do next | {them} | always |  |  |
| `give_ultimatum` | your ally {them} is also allied with {enemy}, whom you are at war with, and you tell {them} to choose now: they end their alliance with {enemy}, or you end yours with them | {them} | always |  |  |
| `leave_ally_over_enemy` | your ally {them} is also allied with {enemy}, whom you are at war with, and you have had enough: you end your alliance with {them} now - no war, but no allies any more | {them} | always |  |  |
| `they_keep_spoils` | your ally {them} has just taken {enemy} as their vassal - you fought {enemy} too, and {them} keeps the prize for themselves: you resent it | {them} | always |  |  |
| `pass_on_spoils` | {enemy} has just become your vassal and paid you a tribute; {them} fought {enemy} too, and you pass their share of the tribute on to them | {them} | always |  |  |
| `end_alliance` | you are allied with {them} and see no reason for it any more - no enemy in common, no liking: you end the alliance now, without a war - the two of you are at peace | {them} | always |  |  |
| `resent_lord` | you are the vassal of {them} and have come to resent it - your service, and what they take of your income, for too little in return: you let them know, without breaking with them yet | {them} | always | 900 s |  |
| `complain_to_ally` | you are losing units to {enemy}, and your ally {them} has not killed a single unit of your enemies for minutes: you carry this war alone, and you tell {them} so | {them} | always | 900 s |  |
| `offer_trade` | you are short of one resource and have another to spare, and you offer {them} a trade now: some of what you can spare for some of what you lack - {them} sees the amounts in your offer | {them} | always |  |  |
| `they_ally_with_enemy` | you offered {them} an alliance against {enemy}, and {them} has allied with {enemy} instead: your offer is off, and you tell {them} what you think of their choice | {them} | always |  |  |
| `withdraw_offer` | you offered {them} an alliance against {enemy}, but you have made peace with {enemy} yourself: you tell {them} that your offer no longer stands - {them} did nothing wrong | {them} | always |  |  |
| `offer_peace` | you are at war with {them} and you offer {them} peace | {them} | always |  |  |
| `offer_protection` | you are at peace with {them}, who is far weaker than you, and you offer {them} your protection: {them} would become your vassal and stand under your shield - an offer made in friendship, not a threat | {them} | always |  |  |
| `refuse_deal_low` | {them} proposes a deal to you, and you refuse it: it is not enough - you name no amount | {them} | always | 15 s |  |
| `refuse_deal_insulted` | {them} proposes a deal to you that is so far from what it would take that you feel insulted: you refuse it | {them} | always | 15 s |  |
| `refuse_deal_tired` | {them} has made you one bad offer after the other: you refuse this one too, and you have had enough of their offers for a while | {them} | always | 30 s |  |
| `counter_offer` | {them} proposes a deal to you: you refuse it and make a counter-offer of your own - {them} sees its terms, you name no amounts | {them} | always | 15 s |  |
| `claim_mine` | you are short of {claim} and have no mine of it left to settle, and {them} holds one beside your land: you offer {them} a trade for some of their {claim} and name that mine - no threat yet; {them} sees the amounts in your offer | {them} | always |  |  |
| `threaten_over_mine` | you are short of {claim} and {them} holds a mine of it beside your land: you demand some of their {claim} now, or there will be war between you | {them} | always |  |  |
| `accept_alliance` | {them} offered you an alliance, and you accept it: you are allies now | {them} | always |  |  |
| `refuse_alliance` | {them} offered you an alliance, and you refuse it | {them} | always | 60 s | `refuse_peace` |
| `ask_freedom` | you are the vassal of {them} and have grown as strong as they are: you ask them to set you free and stay your ally, as equals | {them} | always |  |  |
| `demand_freedom` | you are the vassal of {them} and will not serve any longer: they set you free and stay your ally, or you go to war with them | {them} | always |  |  |
| `they_grant_freedom` | you were the vassal of {them}, and they set you free: you are still allied, as equals now | {them} | always |  |  |
| `they_refuse_freedom` | you asked {them}, your lord, to set you free, and they refuse: you remain their vassal, and you resent it | {them} | always |  |  |
| `grant_freedom` | {them}, your vassal, wants to be free, and you agree: they serve you no longer, you are still allied, as equals now | {them} | always |  |  |
| `refuse_freedom` | {them}, your vassal, wants to be free, and you refuse: they remain your vassal | {them} | always |  |  |
| `war_as_vassal` | you are the vassal of {enemy}, who is at war with {them}, and so you are at war with {them} too, from now on - it was not your choice | {them} | always |  |  |
| `war_on_ally_as_vassal` | you were allied with {them} until now, but you are the vassal of {enemy}, who is at war with {them}, and so you are at war with {them} too - it was not your choice | {them} | always |  | `war_as_vassal` |
| `peace_as_vassal` | you are the vassal of {enemy}, who is not at war with {them}, and so your own war with {them} is over - it was not your choice | {them} | always |  |  |
| `warn_off_vassal` | {enemy} is your vassal now and under your protection, but {them} is still fighting {enemy}: you tell {them} to make peace with {enemy}, or be at war with you too | {them} | always |  |  |
| `fight_over_vassal` | you are fighting {enemy}, and {them} has just taken {enemy} as their vassal and wants you to stop: you refuse, and you are at war with {them} too from now on | {them} | always |  |  |
| `give_up_vassal` | you were fighting {enemy}, and {them} has just taken {enemy} as their vassal and wants you to stop: you make peace, for {them} is too strong for you, but you resent that they took what you fought for | {them} | always |  |  |
| `accept_mediation` | {them} asks you to make peace with {enemy}, with whom you are at war: you agree, if {enemy} agrees too | {them} | always |  |  |
| `refuse_mediation` | {them} asks you to make peace with {enemy}, with whom you are at war: you refuse | {them} | always | 15 s |  |
| `ask_peace_for_friend` | {them} is at war with {enemy}, whom you care for and who is losing: you, at war with neither, ask {them} to make peace with {enemy} | {them} | always |  |  |
| `sell_peace` | {them} is losing a war against {enemy}: you, at war with neither, offer {them} to bring about peace with {enemy} for a fee, paid only once the peace is made | {them} | always |  |  |
| `arrange_peace` | {them} and {enemy} are at war: you, at war with neither, bring {them} terms on which {enemy} would make peace | {them} | always |  |  |
| `warn_trespass` | {them} is at peace with you, yet their soldiers have stood on your land for minutes, or they are building there: you tell {them} you have seen it and are watching - no threat yet | {them} | always |  |  |
| `threaten_over_trespass` | {them} has stayed on your land too long with soldiers or buildings, though you are at peace: you demand they leave it within three minutes, or there will be war between you | {them} | always |  |  |
| `protest_friendly_fire` | {them} is not at war with you, yet their weapons have just killed several of your soldiers - it may have been a mistake: you protest and tell {them} to hold their fire | {them} | always |  |  |
| `protest_killed_citizens` | {them} is not at war with you, yet they have just killed citizens of yours, unarmed people - no mistake: you accuse {them} of it and tell them to stop | {them} | always |  |  |
| `protest_destroyed_building` | {them} is not at war with you, yet they have just destroyed a building of yours - no mistake: you accuse {them} of attacking your towns and tell them to stop | {them} | always |  |  |
| `excuse_buildup` | you are at peace with {them}, but in secret you prepare a war on them, and they can see your army gather on your side of the border: you give {them} a harmless excuse for it - you never admit what it is for, though a sharp ear may doubt you | {them} | always |  |  |
| `warn_of_buildup` | you are at peace or allied with {them} and care for them, and you have seen {enemy} secretly gather an army by the border of {them}, though the two are at peace: you warn {them} of it, without numbers - you only saw the soldiers | {them} | always |  |  |
| `ask_supplies` | you are the vassal of {them}; you have no mines for the resources you lack and nobody trades you any, so you cannot reach the next age, and you ask {them}, your lord, for them - {them} sees the amounts in your request | {them} | always |  |  |
| `they_refuse_supplies` | you asked {them}, your lord, for the resources you lack and cannot get yourself, and they refuse: you resent it | {them} | always |  |  |
| `send_supplies` | {them}, your vassal, lacks resources and asks you for them, and you agree: you send them | {them} | always |  |  |
| `refuse_supplies` | {them}, your vassal, lacks resources and asks you for them, and you refuse | {them} | always |  |  |
| `ask_mine` | you are the vassal of {them} and have no mine left for your citizens; {them}, your lord, has one that nobody works: you ask to let your citizens work it, and promise to leave it when {them} needs it | {them} | always |  |  |
| `they_grant_mine` | you asked {them}, your lord, to let your citizens work a mine that lies idle on their land, and they allow it: you thank them | {them} | always |  |  |
| `they_refuse_mine` | you asked {them}, your lord, to let your citizens work a mine that lies idle on their land, and they refuse | {them} | always |  |  |
| `grant_mine` | {them}, your vassal, asks to work a mine on your land that nobody works, and you allow it until you need it yourself | {them} | always |  |  |
| `refuse_mine` | {them}, your vassal, asks to work a mine on your land, and you refuse | {them} | always |  |  |
| `leave_mine` | your lord {them} let your citizens work one of their mines, and now sends their own citizens there: yours leave it, as agreed | {them} | always |  |  |
<!-- /situations -->

## Expressions

| | |
|---|---|
| Numbers, texts | `85`, `0.5`, `70%` (the same as `0.7` - `%` only right after a number), `"text"`, `'text'` |
| Arithmetic | `+ - * /` on numbers only. A text is built in its string: `"Gold: {me.gold}"`, `"{a}{b}"` - `"a" + b` is a mistake (b added to the text, or the text to each of b's items?). Dividing by 0 is a mistake too; `me.strength * 150%` |
| Comparisons | `< <= > >= == !=` - numbers when both are numbers, else texts (case ignored). A text against a number (`"12" == 12`) is a mistake: logged, and only `!=` holds. A list compared is a mistake - `contains(l, x)`. Values of different types are told when the file is read, as in scripts (docs/scripts.md "Types"): `them == "x"`, `epoch + 1` (`int(epoch) + 1`, `epoch >= epoch.middle`) |
| Logic | `a && b` (both), `a \|\| b` (either), `!a` (not) - as in C#, TypeScript and C; `!=` is a comparison. The words `and`, `or`, `not` are a mistake, a single `&` or `\|` too |
| Choice | `a ? b : c`, `a ? b` (nothing when `a` doesn't hold), `a ?? b` (`b` when `a` is nothing) |
| Lists | `[a, b, c]` - leaving out what is nothing, a list in a list giving its items. A list holds its items only: a line and a `{placeholder}` say one of them at random, `pick(l)` takes one; where one value belongs otherwise (`+`, `<`, a number's place) it is a mistake. A list with items is true, an empty one nothing |
| Functions | `chance(p)` - true with the probability p, 0 to 1: `chance(25%)` or `chance(0.25)` (`chance(25)` is a mistake); `chance(p, time)` - only in `on_second()`, which asks every second: true once within that time with the probability p (`chance(10%, 1min)`); `rnd()` - a random number, 0 up to but not 1 (`rnd() < 25%` is `chance(25%)`); `rnd(n)` - 0 up to n; `min(a, b, ...)`, `max(a, b, ...)`, `abs(a)`, `round(a)`, `floor(a)` (down to a whole number: `floor(me.gold / 4)`), `ceil(a)` (up), `int(a)` (toward 0: `int(-2.5)` is -2; `int(epoch)` its number) - the four give an int, `log2(a)` (of a number above 0: `log2(2)` is 1, `log2(0.5)` is -1 - for ratios: `log2(them.strength / me.strength)`); `cap(t)` - the text t with a capital first letter, for a word at a sentence's start: `"{cap(dear)} {them}, ..."` |
| List functions | `pick(l)` - one of its items at random (`pick([10, 20]) + 5`; a single value is itself); `len(l)` - how many items (a single value 1, nothing 0); `first(l)` - the first item, not a random one (`first([a ? "x", b ? "y", "z"])`: the first that holds); `item(l, i)` - the i-th, from 1 (nothing past the end); `contains(l, x)` - an item equal to x (as `==`); `map_range(x, [limits], [values])` - the value of the first limit x is below, the last value when it is below none: `map_range(ratio, [0.25, 0.67, 1.5, 4], ["much weaker", "weaker", "about as strong", "stronger", "much stronger"])`. A value that is no list counts as a list of one. |
| Text and number | `str(x)` - x as a text only (`str(epoch)` is "Copper Age", `str(epoch) == "Copper Age"`); `number(x)` - x as a number: a value's number, or a text that is one (`number("12") + 1` is 13), else nothing (`number(t) ?? 0`). Rarely needed - for a text that holds a number |
| Vectors | `vec(x, y)`, `vec(x, y, z)`, `vec(x, y, z, w)` - one value of 2 to 4 numbers (a place, a colour - not a list): `home.x`, `.y`, `.z`, `.w` its numbers (of a name holding one, or right after a call or `( )`: `step(home).x`, `(a + b).y`); `+ -` two vectors of as many numbers, `*` a vector and a number, `/` a vector by a number, `== !=` (no `<`); `distance(a, b)`; in a text `(12, 40)`. `rgb(r, g, b)` - a colour, 0 to 255 each as a colour picker shows it: `rgb(128, 64, 0)` is `vec(0.5, 0.25, 0)` (`vec` takes the 0 to 1 itself). Anything else with a vector (`vec(1, 2) + 1`, `abs(v)`) is a mistake |
| Records | `{ a = 1, b = "x", c = { d = 2 } }` - one value of named members, a comma after each: `r.a`, `r.c.d`, also after a call or `( )`; a member it doesn't have is a mistake - `has(r, "a")` checks first. In a text `{a = 1, b = x}`; compared or added it is a mistake (compare its members). A record of the file's own (`colors = { dark = "black", light = "white" }` outside the mod's records) gives the names `colors.dark`, `colors.light` - each worked out where it is used, like any name of the file - and `colors` the whole record. A member such a record hasn't got (`colors.drak`, `roles.wardd`, in a line's `{...}` too) is told when the file is read, with the members it has |
| Grouping | `( )` |

- **True** is a number other than 0 or a text that isn't empty. **Nothing** is false, an empty text in a line, 0 in
  arithmetic, and a comparison with nothing is false (`war_minutes > 5` and `war_minutes < 5` are both false when
  there is no war).
- **Numbers and texts at once:** some values are both - the epoch is 3 and "Copper Age", an opinion is -62% (-0.62) and
  "hostile" (hostile, unfriendly, indifferent, friendly, trusting: `opinion1`..`opinion5` in `mod/system.eeai`). The
  number counts in arithmetic, in comparisons with a number and as true/false; the text counts in a line and in a
  string (`"Age: {epoch}"`). Arithmetic gives a plain number: `{round(opinion * 100)}` writes -62.
- **A string is always a text**, even when it looks like a number: `"12" + 1` is a mistake, and `"12"` is no colour
  number. Write numbers without quotes.
- Only what is chosen is worked out: the other side of `? :`, `??`, `&&`, `||` is not (no random draws, no
  errors from text that isn't said).
- Mistakes are never guessed around: an unknown name, a text where a number belongs, a division by 0 leave out the
  list item they are in, else the whole line (see "A name nobody knows" above). Nothing runs from the top of a file
  and nothing loops - a name's value is worked out where it is used: a text can't hang the game.

### Names of your own (vars)

A name outside the records holds a value or an expression for the texts, written one of two ways:

- `name => ...` - **worked out where it is used**: anything that changes with the game or with who speaks to whom
  (`me`, `them`, `opinion`, `epoch`, a `{placeholder}`, a function's call).
- `name = ...` - **data**, the same wherever it is used: numbers, strings without placeholders, lists and records of
  them, `unit.<id>` / `kind.<kind>`, other data names, `vec()` and `rgb()`. Anything else written with `=` is a
  mistake when the file is read (`pawn = ... changes with the game (them.strength) - ... pawn => ...`): the two never
  look alike.

A personality's own names come first, then
those of its bases (`mod/computer.eeai`'s, `mod/prompt.eeai`'s: `stance`, `power` ...), then those of `mod/system.eeai`. A prompt text
is filled with the names of the file it comes from: `mod/prompt.eeai`'s own `power` in its texts, whatever a
personality calls `power`. A record's key can't be one (`greeting => ...` outside `lines = { }` is a mistake: it
belongs in the record).

```
address => opinion > 30% ? "friend" : opinion < -30% ? "enemy" : "neighbour"
honour => "my lord {them}"
angry = ["Go away.", "You again?"]
```

Then `{address}`, `{title}` in a line, or `angry` in an expression. A name is worked out anew wherever it
is used: `"{angry} {angry}"` picks twice, maybe two different items, and `len(angry)` is 2. A function's parameter
is worked out once, when it is called: given a list, it keeps the list (`len(l)` inside) and the item it picked
(`{l}` is the same item every time).

**Functions:** a name with parameters, written with `=>`, is worked out with the values it is given:

```
losses(minutes) => them.kills(me, minutes, units)
fighting_report(minutes) => "you killed {me.kills(them, minutes, army)} of their soldiers and sank {me.kills(them, minutes, marine)} of their ships; they killed {them.kills(me, minutes, military)} of yours"

lines = {
    under_attack => losses(10) > many_dead / 3 ? "{losses(10)} dead in ten minutes. Enough!",
}
```

- Inside the function its parameters are names like any other; outside it they don't exist. Its other names are the
  game's values and the file's names, as everywhere (a name it uses doesn't see its parameters).
- It is called with exactly as many values as it has parameters (`losses()` or `losses(1, 2)` is a mistake, found
  when the file is read). Up to 8 parameters; none is fine too: `greeting_line() => ...`.
- A parameter may have the name of a value - `minutes`, `them` - and then means the parameter inside its function.
- A function may call others; one that calls itself stops at the nesting limit (a mistake, never a hang).
- Lookup is as for the other names: the personality's own first, then its bases', then `mod/system.eeai`.

### State: what an AI remembers

A personality file is like a class, and every AI that plays it an instance of it - as in a C# class, a
`name = value` at its top is a **field**: each AI's own, two AIs playing the same file count apart. Fields start when
the AI first needs them in a game (a new game starts them afresh), are read anywhere like any name, and change only in
**statements**. What every AI of the class shares, never set, is a **const**:

```
betrayals = 0                              // an int: its type is its value's
mood = "calm"                              // a text
grudges = dict<player, int>()              // a dict: every player starts at 0 (an int's default), see below
traitor: player?                           // a player, or nobody yet: null has no type - it is written
ratio: float = 1                           // a type written where the value's isn't meant (1 is an int)
const patience = 3                         // the class's own, the same in every AI: never set

on_they_betray() {                            // a handler: runs every time the situation happens
    betrayals += 1
    grudges[them] += 1
    mood = "bitter"
    traitor = them
}
remember(p) {                              // a function with statements: called from a handler or another such one
    grudges[p] += 1
}

lines = {
    accept_peace => grudges[them] > 1 ? "Peace - but I remember, {them}." : "Peace, {them}.",
}
```

- A field's type is `int`, `float`, `bool`, `text`, `dict<K, V>` - keys `int`, `text` or `player`, values `int`,
  `float`, `bool` or `text` - or `player?`: the value's (`name = value`), or written (`name: type = value`, and
  `name: type` alone starts as its type's default: `0`, `false`, `""`, `null`, `dict<K, V>()`). It starts as data: a
  number, a bool, a text, `dict<K, V>()` (every key its values' default) or `dict<K, V>(5)` (another one) - not
  something of the game (`them.soldiers`: worked out, `name => ...`). `d[key]` is the key's entry or the default,
  `d[key] = value`, `d[key] += 1` set it. A field's type stays: a text into a number field, 2.5 into an int field are
  mistakes, and a dict field keeps its table (its entries are set, the field isn't).
- **const** `name = value` - data, as a field's - is the class's: the same in every AI, never set, a subclass gives
  its own with `override const name = value`. A file without a class (`mod/units.eeai`, `mod/system.eeai`) has no
  AIs of its own: its `name = value` are all like that, without the word (`const` there is a mistake). A class's
  records (`lines = { ... }`, `personality = { ... }`) are its own too, read once - no field, no `const`.
- A **player field**, `name: player?`, starts as nobody and takes a player or `null`: `traitor = them`.
  Read it after `!= null` - `traitor != null && traitor.alive`, `traitor == them`; a defeated player stays in it
  (`traitor.alive` false). Only players: a list or another of the game's objects can't be a field yet.
- **Handlers** `on_<situation>() { ... }` - any situation of the table above: `on_they_betray`, `on_greeting` ... - with
  `me`, `them`, `enemy` as its lines have them. One runs every time its situation happens, whether a line is said or
  not (none written, its chance, the talk switched off, the language model's words), and after the line - the line
  sees the state from before. The AI's own file's handler counts, else its nearest base's that has one.
- **`on_second() { ... }`** runs once a second for each AI of the class: what it does of its own accord ("What an AI
  does of its own accord", below). Of no situation: there is no `them` in it, `enemy` is the AI's strongest enemy, or nobody.
- **Statements** - `let`, `if`, `for`, `while`, `x = ...`, `x += ...`, `return` - only inside a function's `{ }`
  (docs/scripts.md has them all). A line or a `=>` name never changes anything: a function with statements is a
  mistake there (lines are worked out more often than said - to choose one, for the model's prompts), so state
  changes only where something happened.
- A name is a field or a name of the file, never both; `let` makes a variable inside a function's `{ }` only.
- **Saved with the game** (the `.ageofai` file beside the save): a loaded game's AIs remember what they did - and the
  save holds the personalities themselves, compiled, with their bases: it plays the ones it was made with, whatever the
  files say since ("Editing while a game runs" below takes the files' instead).
- **Editing while a game runs**: `> persona reload` in the game's chat reads the files again, in a loaded game too. All
  or nothing: a mistake in any file is told, and every AI goes on as it was. Else each AI plays its file as it is now -
  lines, decisions, priorities, leanings and style at once; its name and colour stay, and its fields, matched by name:
  one you renamed or removed is left out, a new one starts as written, another type starts afresh (told in the log).
  An AI whose file is gone has no personality. Not in a multiplayer game.
- A whole example: `fuchs.eeai` (Princess Livia's family) keeps books - the slights against her and the favours by player, the
  territories taken and lost, whom she courts, her nemesis - written by her handlers and read by her lines ("That makes
  {lost[them] + 1}. Every one of them is in my book."), and by her title: five lands taken make Princess Livia an
  Empress.

### Classes: building on other files

A personality is a class (the player 2026-11-28: "class hedda : computer; ... override lines = { }"), its base the
class it builds on - eeaimod's `computer` (`mod/computer.eeai`: the lines that must not go unsaid, the `decide`
rules), whose own base is `prompt` (`mod/prompt.eeai`: what the language model is told). One base a class; a pack
puts a base of its own between them:

```
namespace aoai.personalities
using aoai.unitkinds
using aoai.situation
using aoai.game
abstract class knights : computer   // _knights.eeai: abstract - no AI gets it on its own
```

```
namespace aoai.personalities
using aoai.unitkinds
using aoai.situation
using aoai.game
class templar : knights             // templar.eeai: an AI may get it

merge lines = {                      // its own lines first, the knights' and computer's for the rest
    greeting => "Deus vult.",
}
```

A class's names are its **members**; its bases' are its own too. What it writes of a base's:

- **A name or function** the base has: `override name => ...` replaces it - everywhere, the base's lines see it too
  (`many_dead` written so changes what computer's lines count as many). A **const** the same way: `override const
  name = value` (a family's words and numbers: `override const dear = "cousin"`). Without `override` it is a mistake, as is
  `override` where no base has the name.
- **A record** the base has (`lines`, `decide`, `personality`, `style`, `priorities`, `prompt`, a record of its own):
  `merge lines = { ... }` - its entries replace the base's by key, the rest stay the base's; a line with nothing to
  say now falls through to the base's (the situation, then its fallbacks, in each class in turn). `override lines = {
  ... }` - the base's left out whole: then it needs every line that must not go unsaid itself. Neither is a mistake.
  `merge priorities` puts its rows first and the base's others after them; `override priorities` (as before: a list
  of its own replaces the base's) only its own. In a record of the mod's files' own (`attitude`, `regard`, `memory`,
  `trade`, `roles`) an entry no base has is a new one - fine when something reads it (a rule or a line by its name,
  `me.attitude(p, attitude.raid)` for `raid_ward`), a mistake when nothing does: `merge attitude = { betray_wardd =
  25% }` is a misspelt `betray_ward`, not a new cell.
- **A field** of a base's: `override name = value` starts it otherwise, of the base's type (a float field takes
  an int); without `override` it is a mistake, as a name, a const or a record of a field's name.
- `on_<situation>()` handlers are functions: the first in the chain runs - `override on_they_declare_war() { ... }`.

A class an AI may get must reach `computer`; `abstract class` is one no AI gets. Give a pack of your own its own base
(`abstract class knights : computer` in a file of its own name): packs dropped into this folder then never depend
on each other.

**A family**: several characters that play alike, with one set of lines. The abstract base holds the lines, the rules
and the fields; a child is a few lines - its `name`, `gender`, `color`, `character`, a trait or two - and the family's
**words** and **numbers**, consts the lines and rules read, given anew with `override const`. `fuchs.eeai` and
`lucius.eeai`:

```
// fuchs.eeai (abstract class fuchs : computer)
personality = {
    title => (conquered >= 5 ? (female ? "Empress" : "Emperor") : epoch >= epoch.middle ? (female ? "Queen" : "King")
        : (female ? "Princess" : "Prince")),
    civilization => conquered >= 5 ? "{house} Empire" : "{house} Court",
    ...
}
const house = "Silver"     // the court's name
const dear = "darling"     // how the other is addressed
const page = 6             // the family's numbers too: slights before the account is called in (on_second)
female => me.gender == gender.female   // a name: worked out for whoever speaks
lady => female ? "lady" : "gentleman"
merge lines = {
    threaten => "{cap(dear)} {them}, peace is such an expensive habit. A small gift - or must I be cross with you?",
    ...
}
```

```
// lucius.eeai: class lucius : fuchs
merge personality = { name = "Lucius", gender = gender.male, color = [rgb(0, 105, 205), color.blue], aggression = 70%, character => "...", }
override const house = "Iron"
override const dear = "cousin"
override const page = 4       // his account is full sooner
```

A family's children need not be kin: `eroberer.eeai`'s are three conquerors of their own lands, its words their
ranks and armies (`override const khan = "the Sultan"`), and a child may override a rule
of the family too (Tomyris: `override blood_feud(p) => p.kills(me, units) > many_dead`).

A word that may start a sentence is written `{cap(dear)}` there: `cap(t)`, t with a capital first letter. A word that
depends on who speaks follows `me.gender` (`lady`, the titles): a brother says the same lines as his sister.

**The age's words.** A game goes from clubs to starships, and a line about knights sounds wrong among tanks.
`mod/prompt.eeai` has the setting, by the speaker's own epoch: `prehistoric` (Prehistoric, Stone), `modern` (Industrial to
Atomic - Modern; `motorized` from Atomic - WWI on: engines and tanks), `future` (Digital to Space) - and none of them in the
ages between. `by_age(first, old, now, later)` picks one of four texts by it. `mod/computer.eeai` has words made so for every
personality: `{sword}` is a spear, a sword, a rifle, a blaster; also `{the_sword}`, `{drawn}`, `{sheathed}`,
`{swords_down}`, `{steel}`, `{bow}`, `{arrows}`, `{smiths}`, `{a_spear}`, `{banner}`, `{ride}`, `{rides}`, `{rode}`, `{ridden}`. A family has its own, a
child gives them anew:

```
riders => by_age("hunters", "riders", motorized ? "tank crews" : "dragoons", "war machines")   // eroberer.eeai
override riders => by_age("hunters", "mamluks", motorized ? "tank guards" : "mamluks", "steel mamluks")   // arslan.eeai
book => prehistoric ? "cave" : "book"   // fuchs.eeai: before there is writing her little book is a painted cave
```

A word like `{sword}` has picked by the age already - no `by_age` around it. Where only one setting differs, `prehistoric ? a : b`
says it without repeating b.

Where another word is not enough, a line of the age's own:

```
announce_attack => prehistoric ? "{them}, do you hear the drums?" : motorized ? "Do you hear the engines, {them}?" : "{them}, do you hear the hooves?",
```

A word is any of the four in the same line: write around it so that all fit (`a {sword}`; an article that changes, "an
officer", belongs into the word).

## The game's values

A line is said by one AI - **me** - to or about another player - **them**. Some lines also involve a
third player - **enemy** (`{enemy}`): the enemy in an alliance offer, the ally or lord in some lines. **lord** is
my lord - the player I capitulated to - in every line, and nothing while I have none. In `mod/system.eeai` `them` is
you, the local player.

Each of them is a player: in a text its name (`{me}`, `{them}`, `{enemy}`, `{lord}`), in a
comparison itself - `lord == them` holds when the one I talk to is my lord. A player has members - `me.soldiers`,
`them.strength`, `enemy.epoch`, `them.lord` (a player again: `them.lord.name`, `them.lord == me`) - and
**relations**, which name the other player: `me.opinion(them)` is what I think of them, `them.opinion(me)` what they
think of me, `enemy.at_war(them)` whether the enemy is at war with them. A human has no opinion the game could
read: `them.opinion(me)` of a human is a guess from what I did to them - war (a betrayal most), peace, tribute, a
refused offer, their losses - so a line built on it should sound like my impression ("You must hate me by now"),
not a fact.

A player who isn't there - no third player in a greeting, no lord - is nothing. **Check it before you use it:**

```
lines = {
    under_attack => lord ? "My lord {lord} will hear of this!" : "To arms!",
    greeting => [lord && lord.soldiers > 50 ? "My lord's army is mighty, {them}."] ?? "Greetings, {them}.",
    they_send_tribute => "{lord ?? me} thanks you, {them}.",
}
```

A condition (`lord != null ? ...`, `lord ? ...`, `lord && ...`, `!lord`), `??` and a comparison (`lord == them`) check it. Used without
a check - in a text (`{lord}`), a sum, a member (`lord.soldiers`) or a relation (`opinion(lord)`) - it is a
mistake, told when the file is read (the line is skipped): a line that names a lord nobody has makes no sense. A check
holds where it guards - right of `&&`, in the `?` branch, in `if`'s block - and works for a relation's value too
(`me.war_minutes(them) != null ? "{me.war_minutes(them)} minutes of war"`); a name set elsewhere (`long_war =
me.war_minutes(them) > 30`) is no check where it is used. Where the code guarantees a lord - `vassal_ask_lord` and
`diplo_vassal` in `mod/system.eeai` and `terms_vassal` in `mod/prompt.eeai` are only said by a vassal - `{lord}` needs
none.

Shortcuts: my own `epoch`, traits, `allies` and `enemies` without `me.` (`aggression` is `me.aggression`), a relation of mine without
`me.` (`opinion(enemy)` is `me.opinion(enemy)`), and `opinion`, `at_war`, `allied` alone: mine with them
(`me.opinion(them)`). Everything else needs its players: `them.soldiers`, `me.kills(them)`.

<!-- values: generated by scripts/build/gen_eeai_readme.py -->
**Of each player** - `me.`, `them.`, `enemy.`, `lord.`:

| Member | |
|---|---|
| `X.name` | its name - the same as the player itself in a text: {them} = {them.name} (an AI's with its title: "King Brann") |
| `X.title` | an AI's title as its personality's title =&gt; gives it now ("King" - worked out every 10 s) - nothing without one |
| `X.gender` | an AI's gender as its personality's gender = gives it: gender.female, gender.male - none without one (a human, the game's own computer player; "" in a text): {me.gender == gender.female ? "Queen" : "King"}, {me.gender} "female" |
| `X.soldiers` | its soldiers (all numbers of units are counted every 10 seconds) |
| `X.citizens` | its citizens |
| `X.population` | its units: soldiers and citizens - to scale a number to the game's stage: population_limit, max_population |
| `X.buildings` | its buildings |
| `X.towers` | its towers |
| `X.walls` | its wall pieces |
| `X.centers` | its Town Centers and Capitols |
| `X.territories` | the land territories it holds: those where it has the most finished buildings that hold ground - a tower, a Town Center, a Capitol, a production building (game/territory.c's rule, counted every 10 s while an AI of the mod's plays: ai/news.c) - me.territories &gt; them.territories * 2 |
| `X.strength` | its fighting strength (its soldiers' hit points, 30 a building) - to compare: them.strength &gt; me.strength * 2 |
| `X.rank` | its place by strength among the players still in, 1 = the strongest |
| `X.epoch` | its epoch: the name in a text (as the game shows it; in a decision the English name, alike on every PC), 1 (Prehistoric) .. 15 (Space) as a number - compare it with epoch.middle etc. |
| `X.color` | its colour: the name in a text (in the game's language), 1 (blue) .. 17 as a number - compare it with color.red etc. |
| `X.civilization` | its civilization's name, as the game shows it (Karthago in a German game; an AI's personality may give it another: civilization=) - nothing when none is chosen; in a decision the English name, alike on every PC |
| `X.civilization_en` | its civilization in the game's database, in English in every language (Carthage) - for conditions: them.civilization_en == "Carthage" |
| `X.ideology` | an AI's ideology, by which it judges what players do to each other (its personality's ideology): "order", "freedom", "faith" or "progress" - "" without one (a human) |
| `X.alive` | 1 while it is still in the game |
| `X.human` | 1 for the human player at this PC - in a decision 1 for any player a human plays, alike on every PC |
| `X.vassals` | how many have capitulated to it |
| `X.allies` | how many are allied with it (both ways), still in - allies alone: mine |
| `X.enemies` | how many it treats as enemies, still in - enemies alone: mine |
| `X.aggression`, `X.loyalty`, `X.pride`, `X.greed`, `X.forgiveness`, `X.caution`, `X.talk` | its traits, a share: 0% .. 100% (50% without a personality) - aggression &gt; 60%, {pride:%} in a text |
| `X.vassal_minutes` | how long it has served its lord - nothing when it has none |
| `X.unprotected` | how badly its lord protects it: the part of its citizens, buildings and land a vassal lost to its enemies lately - 0 when nothing was lost, or it is nobody's vassal |
| `X.supply_wait` | how many minutes its own gathering needs for what it lacks most - of its next epoch's price when that is due, else of what it plans to buy: 0 when it lacks nothing (or is a human), 1000 when it gathers none of it |
| `X.mines_short` | of the citizens its needs want at the mines, the part that has found no place there for some minutes: 0 when every one has one (or it is a human), 100% when it has no mine at all |
| `X.food`, `X.wood`, `X.stone`, `X.gold`, `X.iron` | its stock - another's too (the AI's spies): them.gold; a script sets it: p.gold = 500, p.food += 100 |
| `X.stock` | the five resources together - to scale amounts: them.tribute(me) &gt; me.stock / 2 |
| `X.unit_limit` | its unit limit: the game's setting and its own share (a scenario's Pop Cap changes that) - a script sets it: p.unit_limit = 300 |
| `X.map_revealed` | 1 while it sees the whole map, no fog (a scenario's Visibility-On) - a script sets it: p.map_revealed = true |
| `X.lord` | its lord, the player it capitulated to - a player: them.lord.name, lord == them; nothing when it has none |
| `X.count(filter)` | its units and buildings of a filter: unit.&lt;identifier&gt; (one type), kind.&lt;kind&gt; (the game's family, every epoch's: kind.towers, kind.citizen), or a list of them - any of them: them.count(kind.towers), me.count([kind.tank, kind.tank_strong]) (docs/units.md: the identifiers and kinds) |

**Relations** of player A with player B - `me.opinion(them)`, `them.opinion(me)`, `enemy.at_war(them)`; without `A.` mine (`opinion(enemy)`). Those that count events - `tribute`, `refusals`, `betrayals`, `kills` - take a time window as a second argument: `them.tribute(me, 15)` counts the last 15 minutes only (`16.5` too), without it (or with 0) the whole game. Older events are the whole game minus the window - `them.betrayals(me) - them.betrayals(me, 20)` counts those more than 20 minutes ago, `me.kills(them, 60, buildings) - me.kills(them, 20, buildings)` those 20 to 60 minutes ago; a negative window is a mistake:

| Relation | |
|---|---|
| `A.opinion(B)` | -100..100: what A thinks of B - in a text in words: hostile, unfriendly, indifferent, friendly, trusting (round(opinion): the number). An AI's opinion; a human's of an AI is a guess from what the AI did to them (war, a betrayal, peace, tribute, a refusal, their losses), nothing of another human |
| `A.at_war(B)` | 1 when A and B are enemies, both of them |
| `A.allied(B)` | 1 when A and B are allied, both of them |
| `A.hostile(B)` | 1 when A treats B as an enemy (whatever B does) |
| `A.trust(B)` | whether AI A trusts B: 1 - allied, its trust earned (the alliance has held long enough, by A's caution); -1 - B betrayed A once, or another so lately that it still counts (by A's forgiveness); 0 neither - nothing for a human A |
| `A.role(B)` | how AI A sees B, by B's strength against A's own and A's opinion and trust (the personality's regard record): "protector", "friend", "ward", "threat", "rival", "nobody", "danger", "enemy" or "prey" - nothing for a human A or before A's first look (a minute into the game) |
| `A.claim(B)` | the resource - "gold", "iron" or "stone" - AI A claims a mine of B's for: it is short of it, has no mine of its own left to settle, and B holds one beside its land or across the water - "" without a claim |
| `A.ideals(B)` | what AI A holds for or against B by its ideology (the memory kind ideals: what B did to others) - a part of its opinion of B; 0 for a human A |
| `A.war_minutes(B)` | how long the war of A and B has lasted: from both enemies until both are allied again (a peace offer doesn't end it; in accept_peace: the war just ended) - nothing without a war |
| `A.alliance_minutes(B)` | how long A and B have been allied - nothing when they are not |
| `A.peace_minutes(B)` | how long A and B have been at peace: neither at war nor allied (one of them an AI) - nothing when they are not |
| `A.same_side(B)` | 1 when A and B are on one side: allied with each other, or through others (an ally's ally) |
| `A.side_strength(B)` | the strength of A and all on its side together, B not counted - whom B would have against it: p.side_strength(me) |
| `A.dislikes(B)` | 1 while AI A dislikes B: its opinion under regard.disliked, or a betrayal it still holds against B - as it is now, where role(p) follows only once it has been so for some minutes |
| `A.common_cause(B)` | 1 while AI A and its ally B have a common enemy - or had one until lately: within regard.common_cause minutes |
| `A.income_share(B)` | the share of what it gathers that A gives B, by a treaty or as its vassal: 25%, 50%, 75% - 0 without one |
| `A.gave_in_minutes(B)` | minutes since A last gave in to a threat of B's - nothing when it never did |
| `A.claim_minutes(B)` | how long AI A has claimed a mine of B's (claim) - nothing without a claim, while a deal for that resource holds it, after A demanded some of it already, and while A has enough of it |
| `A.hemmed_by(B)` | the share of the land round AI A's own that B holds, as far as A knows - of the territories beside what it holds or could still settle, the free ones counted: small while land is left, more as it runs out; me.hemmed_by(p) |
| `A.scheme_minutes(B)` | how long AI A has been preparing a war on B in secret (its deed scheme), its strike of the last minutes too - nothing without a scheme |
| `A.scheme_off_minutes(B)` | minutes since A's last scheme against B was over, called off or struck - nothing when there was none |
| `A.attitude(B)` | what AI A's personality says of B: the number of its attitude record for how A sees B - me.attitude(p, attitude.war) is attitude.war_&lt;role&gt; of p's role, 0 while p has none - or of a row without roles: me.attitude(p, attitude.bluff). The row is written by its name in the record, no text: one the record has not is a mistake when the file is read |
| `A.betrayals(B)` | how often A turned on B while they were allied (an alliance of 2 minutes or more: a peace broken at once is war, not betrayal) - (B, minutes): in the last minutes; in they_betray the betrayals before the one it is about |
| `A.refusals(B)` | how often A refused B's offers of peace or alliance - (B, minutes): in the last minutes |
| `A.ignored(B)` | B's alliance offers A left unanswered until B withdrew them, in a row - in they_ignore_offer those before this one |
| `A.tribute(B)` | resources A has paid B in this game - (B, minutes): in the last minutes, them.tribute(me, 15); in they_send_tribute / they_send_small_tribute what was paid before this tribute |
| `A.near(B)` | A's soldiers within 20 tiles of B's base now, while B treats A as an enemy (an AI's base) |
| `A.in_town(B)` | 1 when A's army is in B's town: its soldiers have stayed near B's base for a while (an AI's base) |
| `A.attack_minutes(B)` | minutes since A's last attack set out against B - nothing if none (an AI's: its pushes, the game's attack waves) |
| `A.kills(B)` | B's units and buildings A has destroyed - (B, minutes): in the last minutes (whole minutes, the current one counts); a filter last picks which, as count's: unit.&lt;identifier&gt;, kind.&lt;kind&gt;, a list of them - or one of mod/units.eeai's lists (units, army, airforce, marine, military, civilians, buildings): them.kills(me, units), me.kills(them, 10, kind.tank), them.kills(me, 20, buildings) |
| `A.fighting(B)` | 1 while A and B fight: 3 units or more lost between them in the last 10 minutes (a building counts 3), or soldiers of one at the other's base |
| `A.fights_others(B)` | 1 while A fights anyone but B (as fighting): its soldiers are taken |
| `A.quiet(B)` | what AI A's quiet war with B adds to its will for peace with it: attitude.quiet_&lt;role&gt; for how A sees B, and 40% more while both lose by a third side's Wonders - nothing while the war is no quiet one (at war and known to each other for 10 minutes, fewer than 3 units lost between them in the last 10, no soldiers at each other's base; or that third side's countdown on) |
| `A.peace_will(B)` | AI A's will for peace with B, as its answers weigh it: its personality's decide.peace_score and attitude.ally_&lt;role&gt; for B - above 0 it would make peace (or an alliance) with B; far below within pride x 5 minutes of B's declaration of war and while B's side is about to win by its Wonders |
| `A.wins_by_wonders(B)` | 1 when B holds Wonders of a side about to win by them - the countdown on - that AI A is not on: A loses the game unless one comes down |

**Deeds** - what I do, only in a handler's `{ }` or a function's with statements ("What an AI does of its own accord"). Each gives whether it can be done now:

| Deed | |
|---|---|
| `me.declare_war(B)` | I go to war with B: on an ally - the alliance betrayed - and on all on its side (my line betray); on my lord - I rebel - the same; at peace with B on B alone (my line break_peace). true: it will be done - towards you, with the language model deciding, a betrayal and a rebellion are put to the model; false: not now - at war with B already, an offer or a threat between us stands, I am another's vassal, not met, fixed teams, a scenario |
| `me.threaten(B)` | I threaten B, at peace with me: a tribute - or a share of what they gather - or war (attitude's threat_tribute and threat_share, my line threaten; refused, I declare the war - not with bluff true). false: as declare_war, or I threatened B in the last 10 minutes, or they have nothing to give |
| `me.scheme(B)` | I prepare a war on B, at peace with me, in secret: my soldiers gather on my side of the border, towers and a Barracks go up there - my line excuse_buildup once B sees them. Strong enough for what I know of them, I break the peace (my line break_peace); on their guard, better thought of, or unable to bring enough I call it off without a word. false: as declare_war, a scheme of mine is under way, my last one against B was over less than 15 minutes ago, no border by land with a place of theirs I know, they pay me, I am at war with someone no weaker than I am |
| `me.warn_of(B)` | I tell B, a human, of the army `whose` gathers against them in secret (its deed scheme): my line warn_of_buildup, and a flare on their minimap where it stands. false: I haven't seen it (a third of the soldiers there at once), no such army, they have been told of it already - by anyone -, B a computer player or at war with me, I am a vassal and B isn't my lord, an ultimatum between us stands |
| `me.leave_alliance(B)` | I end my alliance with B, the two of us at peace from then on (my line end_alliance). false: not allied, my lord or my vassal, a threat between us stands |
| `me.demand_freedom(B)` | as a vassal I ask my lord B to set me free: we stay allied, as equals, and the share of my income I pay B ends (my line ask_freedom) - with threat true or else war (my line demand_freedom; refused, I rebel - not with bluff true). false: B is not my lord, my last request or a threat of mine still stands, or I asked in the last 10 minutes (20 and 40 after refusals) |
| `me.ask_supplies(B)` | as a vassal I ask my lord B for what my next epoch lacks, or else my plans (my line ask_supplies). A computer player answers at once, by its attitude.supplies, and pays what it promises from a quarter of what it gathers; you get the request on the diplomacy screen, with 3 minutes to answer - never more than leaves you as much of it as I have then. false: B is not my lord, I lack nothing, I found somebody to trade with in the last 2 minutes, B, a human, has no more of it than I, B still pays its last promise, a proposal or a threat between us stands, I asked in the last 10 minutes (20 and 40 after refusals) |
| `me.ask_mine(B)` | as a vassal I ask my lord B to let my citizens work one of its mines, one that none of B's works (my line ask_mine): I put a Settlement beside it and nothing else, and leave as soon as citizens of B come. A computer player answers at once, by its attitude.mining_rights; you get the request on the diplomacy screen and a flare at the mine, with 3 minutes to answer. false: B is not my lord, my citizens have places enough at my own mines or I can still settle one, B has no such mine my citizens could walk to (a computer player: none to spare), a proposal or a threat between us stands, or I asked lately (5 minutes after a yes, 10, 20 and 40 after refusals) |
| `me.offer_alliance(B)` | I offer B an alliance against `against`, at war or at peace with me (my line offer_alliance): a computer player answers at once, by its peace_will for me and 15% for the common enemy - at peace with `against` itself its attitude.join for them instead, 0 a no; you get the offer to accept on the diplomacy screen. false: allied already, `against` on my side or on B's, B a vassal or the game's own computer player, an offer, a proposal or a threat between us stands, my last offer to B under 10 minutes ago (20 and 40 after offers not taken), one of my side's allies can't stand B |
| `me.demand_vassalage(B)` | I demand that B, at war with me, become my vassal - with attitude.demand_share of what they gather (my line demand_vassalage): a computer player answers at once, by its strength against mine and how it sees me; you get the demand on the diplomacy screen. false: not at war both ways, B a vassal or the game's own computer player, an offer stands between us, my last demand of B under 10 minutes ago, one of my side's allies can't stand B |
| `me.offer_peace(B)` | I offer B, at war with me, peace (my line offer_peace): a computer player answers as to a treaty's peace, its quiet war counted; you get the offer on the diplomacy screen. false: not at war both ways, B a vassal or the game's own computer player, an offer or a proposal stands between us, my last offer to B under 10 minutes ago (20 and 40 after offers not taken), one of my side's allies can't stand B |
| `me.offer_protection(B)` | I offer B, at peace with me, my protection: B my vassal, allied with me, paying attitude.demand_share of what they gather (my line offer_protection) - a computer player answers as to a treaty's "becomes vassal", and counts its need of protection; you get the offer on the diplomacy screen. false: not at peace both ways, one of us a vassal, B the game's own computer player, an offer, a proposal or a threat between us stands, my last offer or demand to B under 10 minutes ago (20 and 40 after offers not taken), one of my side's allies can't stand B |
| `me.settle_war(B)` | I bring about peace between B and `with`, a war of two others: for B's sake (my lines ask_peace_for_friend to `with`, arrange_peace to a human) - or, with paid true, for attitude.peace_fee of B's (my line sell_peace, arrange_peace when B is winning). Whoever of the two doesn't want the peace gets something for it from the other, as far as the peace is worth that to them; for B's sake I add what is missing, as far as it is worth that to me. You are asked first when you are one of the two (on the diplomacy screen), and it holds once both have agreed. false: the two not at war both ways, one a vassal or the game's own computer player, I am at war with either or haven't met both, a computer player of the two would refuse at any such price, something stands between one of them and me, the two were asked by anyone under 10 minutes ago (20 and 40 after failures), you by any computer player under 5 |

**The situation** (`using aoai.situation`):

| Name | |
|---|---|
| `me` | the AI that speaks - its name in a text; me.soldiers ... |
| `them` | the player it speaks to or about; in a system line you, the local player |
| `enemy` | a third player: the enemy in an alliance offer, the ally or lord in some lines |
| `lord` | my lord (me.lord), the player I capitulated to - in every line; nothing when I have none |
| `opinion` | me.opinion(them): what I think of them |
| `at_war` | me.at_war(them): 1 when we are enemies, both of us |
| `allied` | me.allied(them): 1 when we are allied, both of us |
| `trust` | me.trust(them): whether I trust them: 1 trusted, -1 distrusted, 0 neither |
| `role` | me.role(them): how I see them: protector, friend, ward, threat, rival, nobody, danger, enemy, prey |
| `claim` | me.claim(them): the resource I claim a mine of theirs for: gold, iron, stone - "" without a claim |
| `language` | the game's language: de, en, fr, ... - nothing in a decision, alike on every PC |
| `llm_equal` | 1 when the language model is told nothing of who plays the computer ([llm] llm_equal; 0 in a multiplayer game's decision) |
| `llm_constrained` | 1 when the language model decides within the rules' limits ([llm] llm_constrained; 0 in a multiplayer game's decision) |

**The game** (`using aoai.game`: by their own names, else `game.minutes`):

| Name | |
|---|---|
| `time` | the game time in seconds (a script's time) |
| `minutes` | the game time in whole minutes |
| `players` | every player, in or out: game.players[3] is player 3 |
| `players_in` | the players still in, me among them |
| `population_limit` | the game's unit limit per player (its setting) |
| `max_population` | the largest population of a player still in - kills &gt; max_population / 2: many for this stage of the game |
| `slots` | the players to be, by number: game.slots[2] |
<!-- /values -->

### Epochs

`epoch` is the epoch's name in a line - in the game's language - and its number 1..15 in a comparison. Compare it
with these names, the same in every language (a name in quotes would only match in one):

<!-- epochs: generated by scripts/build/gen_eeai_readme.py -->
| Name | Number | Age |
|---|---|---|
| `epoch.prehistoric` | 1 | Prehistoric |
| `epoch.stone` | 2 | Stone |
| `epoch.copper` | 3 | Copper |
| `epoch.bronze` | 4 | Bronze |
| `epoch.dark` | 5 | Dark |
| `epoch.middle` | 6 | Middle |
| `epoch.renaissance` | 7 | Renaissance |
| `epoch.imperial` | 8 | Imperial |
| `epoch.industrial` | 9 | Industrial |
| `epoch.atomic_wwi` | 10 | Atomic - WWI |
| `epoch.atomic_wwii` | 11 | Atomic - WWII |
| `epoch.atomic_modern` | 12 | Atomic - Modern |
| `epoch.digital` | 13 | Digital |
| `epoch.nano` | 14 | Nano |
| `epoch.space` | 15 | Space |
<!-- /epochs -->

```
    epoch_up => [epoch >= epoch.middle ? "Steel and stone!", "Another age, {them}."]
```

A player's colour works the same way: `them.color` is its name in a line (in the game's language - "dunkelrot" in a
German game) and a number in a comparison. Compare it with `color.blue`, `color.red`, `color.yellow`,
`color.magenta`, `color.orange`, `color.green`, `color.cyan`, `color.darkred`, `color.darkgrey`, `color.purple`,
`color.grey`, `color.silver`, `color.lightyellow`, `color.lime`, `color.lightblue`, `color.pink`, `color.darkgrey2`.
In a line such a constant reads as its name, in every language the English one (`{color.purple}`: "purple").
`them.civilization` is the name of its civilization as the game shows it - a text only, in the game's language.

```
    greeting => them.color == color.red ? "Red banners, {them}? Mine are redder." : "Greetings, {them} of {them.civilization}."
```

### Unit types

Which units and buildings a player has - `X.count(filter)`, counted every 10 seconds: the game's names, the same in
every language (the mod's sources, docs/units.md, list them all):

- `unit.<identifier>` - one type: `unit.b_guard_tower_bronze`, `unit.s02_fishing_boat_stone`;
- `kind.<kind>` - every type of one of the game's families, whatever its epoch: `kind.towers`, `kind.citizen`,
  `kind.tank`, `kind.ship` (warships and fishing boats alike: the families are the game's armour classes);
- a list of them - any of them, lists in lists too: `me.count([kind.citizen, unit.s02_fishing_boat_stone])`.

```
fishing_boats = [unit.s02_fishing_boat_stone, unit.s04_fishing_boat_bronze, unit.s08_fishing_boat_imperial,
                 unit.s11_fishing_boat_modern, unit.s13_digital_fishing_boat]
lines = {
    winning => them.count(kind.towers) == 0 ? "Not a single tower left, {them}." : [],
}
```

The types are the game's own, read from the data it has loaded - a data mod's new types and families count too
(docs/units.md lists the retail game's). A misspelt kind is a mistake when the file is read, a misspelt identifier
once the game has loaded its data (at the start of a game); anything else as a filter (a number, a text) when the
line is worked out.

What `kills` counts - its last argument, after the minutes if any: the same filters, `them.kills(me, 10, kind.tank)`,
`me.kills(them, kind.towers)` - counted by type for the whole game and any window, however long. Without one it
counts everything destroyed, units and buildings alike. The groups the mod's own texts count with are lists of these
in `mod/units.eeai`, namespace `aoai.unitkinds` - every personality's `using aoai.unitkinds` (a name of your own of
the same name comes first):

| Name | Counts |
|---|---|
| `units` | every unit: military and civilians |
| `army` | on land - infantry, cavalry, siege, tanks, mechs, priests, heroes |
| `airforce` | aircraft, helicopters, balloons, the flying mechs |
| `marine` | warships, submarines, transports, carriers |
| `military` | army, airforce and marine |
| `civilians` | citizens and fishing boats |
| `buildings` | every building - towers and walls too |

```
sea_war => them.kills(me, 10, marine) > 3 ? "Leave my ships alone, {them}!"
lines = {
    accept_peace => them.kills(me, this_war, buildings) > 5 ? "{them.kills(me, this_war, buildings)} of my buildings in ruins. Peace.",
}
```

## Placeholders

In a line, `{...}` holds any expression: `{them}`, `{me}`, `{enemy}`, `{epoch}`, `{opinion}`, a name of the file,
`{them.soldiers}`, `{round(me.strength / 100)}`. Personality lines also have two placeholders of their own:
`{tribute}` - what a capitulation pays or a tribute brought (`capitulate...`, `they_send_tribute`, `they_send_small_tribute`), by
resource ("200 gold, 800 iron") - and `{tribute_total}`, the same in all, a number (1000).

A number is written as it is, with up to 2 decimals: `{0.625}` writes 0.63 (a half rounds away from 0). How else, a
format after a `:` says - the last thing in the braces:

| | 0.625 | 1234.5 |
|---|---|---|
| `{x}` | 0.63 | 1234.5 |
| `{x:%}` - as a share | 63% | |
| `{x:.1%}` - a share with 1 decimal | 62.5% | |
| `{x:.0}`, `{x:.2}` - with that many decimals (0 to 6) | 1, 0.63 | 1235, 1234.50 |

`50%` in an expression is only another way to write 0.5 - a value never remembers how it was written: `{aggression}`
writes 0.6, `{aggression:%}` 60%. A choice in front of a format goes in parentheses - `{(opinion > 0 ? opinion : 0):%}`
- since `{opinion > 0 ? opinion : 0:%}` reads as if only the 0 were formatted (the same for `??`); without them it is
a mistake. A format on a text or a player, or one that is no format, is a mistake too.

`mod/system.eeai` and the prompt texts use the same expressions - `{me}` is the AI, `{them}` the one it talks to (in
`mod/system.eeai` you), `{them.epoch}`, `{me.attack_minutes(them)}` - and add a few texts only the mod has: `{stance}`,
`{terms}`, `{tribute}`, `{ally}` ... Each key's are listed above it in the file. None of them has the name of a
value: `{epoch}` is always the speaker's epoch, wherever it stands.

## personality and style

`personality = { ... }`:

| Key | Value |
|---|---|
| `name` | The player's name in the game - who it is: `"Temur"`, or a list in order of preference - the first no other player has: `["Temur", "Batu"]`; all taken (more AIs than personalities), the first with a number: "Temur II", "III" ... An expression worked out once, when the AI takes the personality, like `color` (constants, `chance()`, `pick()`, `language`, the file's names): `pick(["Gunther", "Roland"])`. A loaded game finds the personality again by the name - any text its `name` holds, also with its number, after a title or not |
| `title` | A title before the name: "Khan" makes "Khan Temur". An expression of the game, worked out again every 10 s - written `title => ...`: `epoch < epoch.dark ? "Chieftain" : epoch < epoch.industrial ? "King" : "General"`, `me.territories`, the file's fields (`conquests >= 5 ? "Great Khan" : "Khan"`). A new title is the situation `title` (not the first one, at the start); nothing or `""`: no title. Its draws (`pick()`, `chance()`) are the same each time it is worked out: a title does not flicker. Title and name at most 40 characters together; `X.title` is the title alone |
| `civilization` | The name of its civilization as the game shows it, instead of the one it plays (that one stays in `X.civilization_en`) - an expression of the game like `title`, worked out again every 10 s: `conquests >= 5 ? "Golden Empire" : "Golden Horde"`; nothing or `""`: the name stays as it shows |
| `color` | Favoured colours on random maps, the first that looks like no other player's wins: `[color.blue, color.cyan]` - one of the game's, `color.` blue, red, yellow, magenta, orange, green, cyan, darkred, darkgrey, purple, grey, silver, lightyellow, lime, lightblue, pink, darkgrey2 (a text, `"blue"`, or a number, `2`, is a mistake), or a colour of its own: `rgb(128, 64, 0)` (0 to 255 each) or `vec(0.5, 0.25, 0)` - `[rgb(128, 64, 0), color.orange]`: its brown, orange when another player has one close to it; when all are taken, the game's colour furthest from the others', a grey last. Bright colours stand out best on the ground, and in the chat the name is written in it. The game draws such a colour like the table's everywhere and keeps it in a save; `them.color` of a player with one is nothing (no name, no number). An expression like any other, worked out when the game starts - before there are players, so only constants, `chance()`, `rnd()`, `language` and the file's names: `chance(50%) ? [color.red, color.orange] : [color.grey]`, `language == "de" ? color.yellow : color.blue` |
| `aggression` | 0% to 100% - written with the %: `aggression = 60%` (50% when left out): betrays, refuses peace |
| `loyalty` | keeps its alliances; a vassal under 50% rebels against its lord once it has served 10 minutes and is clearly stronger than its lord's side (1 + 2 x (loyalty + 100% - pride) times: loyalty 35% and pride 80% 2.1 times) - with or without the language model |
| `pride` | how long it holds a grudge and refuses peace after a declaration of war (pride x 5 minutes: 60% 3 minutes), how long it fights on before it capitulates, how soon it rebels as a vassal |
| `greed` | what a tribute is worth to it |
| `forgiveness` | how fast a grudge fades; how much a betrayal (of anyone) costs a player its trust: each adds 25 minutes before it is trusted again at 0%, 15 at 50%, 5 at 100% |
| `caution` | capitulates earlier, pays more; how long an ally gained in the game takes to be trusted (its land taken as its own side, the border beside it no front): 5 minutes at 0%, 15 at 50%, 25 at 100% - an ally from the start is trusted at once |
| `talk` | how often it says the lines that are not always said |
| `air_force`, `navy`, `early_anti_air`, `pressure`, `defences`, `spread` | Its leanings, 0% to 100% like the traits (50% when left out), read with `strategy_plans` in ageofai.ini: what it puts into each - the air force, the warships, the anti-air it builds before any aircraft is seen (0%: only in answer to them), the army's share of the income (high: early pressure, low: the economy first), the towers and walls along its borders (sooner, with less stone in the bank), the claims of empty territories (high: wide, low: compact) - and how likely it picks a plan that puts more into it. Every AI picks a plan at the start (balanced, air power, sea power, guarded, pressure, economy first, fortress, expansion) by its leanings and by chance, and changes it when the fighting shows its plan brings back too little; `hitzkopf.eeai`: `pressure = 85%`, `early_anti_air = 20%` |
| `character` | For the AI voice: who this is, in a few words - the model plays it. Written `character => "..."`: its `{words}` are filled each time the model is told, so it can go with the age: `"A warlord of {riders}: blunt, boastful."` (at most 599 characters as written) |
| `gender` | `gender.female` or `gender.male` (left out: none; a text is a mistake) - `X.gender`, for the lines' words (a family's titles: `female ? "Queen" : "King"`), the language model (told whether it is a woman or a man) and the translations to come |

`style = { ... }` is **experimental** and only read with `ai_style=1` in ageofai.ini (off by default: every AI plays the same,
tested way). Its keys are ageofai.ini settings that replace the difficulty's values for this AI - those the mod's own
AI plays by: the army's share of the income and the epochs' times. Each value is an expression worked out once when
the game starts, like `color` (constants, `chance()`, `rnd()`, `language`, names): shares with `%` -
`military_income_share = 35%`, as ageofai.ini writes it - minutes as numbers: `epoch_min = 45`,
`epoch_max = chance(50%) ? 60 : 75`. A value out of its range (`military_income_share = 35` would be 3500%) is a
mistake: that key keeps the difficulty's value. The attack times and chances were style keys until 2026-11-22: they
set the game's own computer player's values, which nothing reads while it is off (`aoai_enabled = 1`, the default) - the
mod's pushes set out when they are judged to win, not by a clock.

<!-- style: generated by scripts/build/gen_eeai_readme.py -->
`military_start_share`, `military_income_share`, `military_income_share_farms`, `epoch_min`, `epoch_max`
<!-- /style -->

`priorities = { ... }` is **experimental** too (`ai_style=1`): what this AI saves for, worked out every 10 seconds with the
game's values, as in `decide`. A building's identifier with how many it wants (docs/units.md) is an entry: the entries in the
file's order, one at a time, its cost held back from soldiers and from the other buildings that aren't food, houses, towns or
docks, and the game asked to build it. One the game doesn't offer yet is passed over; one that makes no progress for 6 minutes
lets the next have its turn. A row of the list with a condition saves only while the condition holds. A file with no such
record plays the list as it stands, and a file's own record replaces the one of a file it builds on.

```
priorities = {
    b_stable => 2,
    b_archery_range => epoch >= epoch.copper ? 2 : 0,
    navy => me.soldiers > 50,
}
```

The rows:

<!-- priorities: generated by scripts/build/gen_eeai_readme.py -->
`air`, `laid`, `creep`, `research`, `epoch`, `farms`, `wants`, `temples`, `hero`, `scout`, `wonder`, `landing`, `outpost`, `fortress`, `ring`, `towers`, `forest`, `upgrades`, `navy`, `special`
<!-- /priorities -->

## decide: what the AI wants

The AI's answers decide by a number worked out from an expression - the same kind as in its lines, with `me` the AI,
`them` the other player and `enemy` its strongest enemy (there may be none: check it, `enemy && ...`). eeaimod's
is in `mod/computer.eeai`; a personality that writes it in its own `decide = { }` decides that its own way:

| Key | When | The AI ... |
|---|---|---|
| `peace_score` | someone offers peace, or an alliance is weighed (by either side) | accepts when it is above 0 (opinion is -100%..100%: a score on that scale) |

```
decide = {
    // a fox: peace with whoever leads, whatever it thinks of them
    peace_score => them.rank == 1 ? 50% : opinion,
}
```

eeaimod's number has a name of its own, `peace_base` (`mod/computer.eeai`), for a personality's to build on: the
conquerors' (`eroberer.eeai`) is `peace_score => blood_feud(them) ? -100% : peace_base` - eeaimod's, but never with a
blood feud.

Whom it asks for an alliance itself (`seek_ally`, `ally_score` until 2026-12-20) is its `on_second()`'s, below. What
stays the mod's: how long an offer stands, how it is answered - and no peace within pride x 5 minutes of a declaration
of war. A
mistake in one (or a value that is no number) is logged once and the next layer's decides instead - eeaimod's in
`mod/computer.eeai` last; when one of those fails the answer is no (no peace, no ally). `chance()` and random choices here draw from the game's own generator, so every PC of a
multiplayer game decides alike. Every PC must have the same files then.

## memory: what the AI remembers

An AI knows only the players it has met (`[general] first_contact`, on by default): one of the two has had a unit
or building of the other in its sight, they fought, or an ally of the one knows the other. Before that it has no
opinion of them and no role for them (below), books nothing about them, makes them no offer, threat, demand or
trade, and none of its lines reaches them; its first impression is the moment they meet, and it greets a human
it meets with its line `greeting`.

An AI's opinion of a player (`opinion`, -100%..100%) is made of what happened between them: each event is of a kind
(a war declared, a betrayal, a tribute, an alliance, a threat ...), and the diplomacy screen shows the largest kinds
under the relation ("Why: war declared on it -52, first impression +20"). Each kind fades: `memory = { ... }` in
`mod/computer.eeai` gives it a `weight` (times the points the mod gives the event), a `fade` (minutes until half
of it is left; 0: it never fades) and a `cap` (the points the kind holds at most, of 100; without one 100), all
worked out once a minute with the AI's traits - written `=>` when they use them. The cap is what a kind can do
alone, however long it goes on: an hour of help in a war, a huge tribute or many refusals stop counting at their
cap, so no single kind buries everything else (the pipe's `diplo why A B` marks a kind at its cap). Being allied or at war gives nothing by itself: only deeds count - each minute the other's kills of the AI's enemies (`help`)
and of its own soldiers, citizens and buildings (`lost_soldiers`, `lost_citizens`, `lost_buildings`) - and one state: an ally that is allied with a player the AI is at war with
(`ally_of_enemy`, a point each minute it lasts). An ally that alone took a vassal the AI fought too is held to it
as well (`spoils`), a vassal holds its service against its lord (`servitude`, each minute) - and rises
in its lord's opinion by it (`service`) -, and an ally that
has killed none of the AI's enemies for five minutes of the AI's losses (or of an enemy's army in its town) costs a point for each such minute more
(`idle_ally`; the AI says so as it begins, its line `complain_to_ally`), its lord if it is a vassal too. A personality changes some kinds and keeps the rest:

```
merge memory = {
    // never forgets a war, and a tribute counts double
    war = { weight = 150%, fade = 0, cap = 100 },
    tribute = { weight = 200%, fade => 20 * (50% + loyalty), cap = 50 },
}
```

The kinds: `first_impression`, `peace`, `alliance`, `war`, `betrayal`, `tribute`, `treaty`, `refused` (it refused an
offer of theirs), `spared` (they accepted its surrender), `surrender` (they surrendered to it), `betrayed_other` (they
betrayed someone else), `lord_betrayed` (they turned on their vassal), `left_alliance` (they left their alliance with
it), `attacked_ally` (they declared war on its ally), `mediated` (they made the peace between it and an enemy of its),
`broke_mediated` (they broke a peace it had made between them and another), `threatened`, `gave_in` (it gave in to their threat),
`empty_threat` (they did not carry out a threat), `help` (their kills of its enemies), `lost_soldiers`,
`lost_citizens`, `lost_buildings` (what of its they killed or destroyed, in a war or not: to one it is not at war with it says
so, lines `protest_friendly_fire`, `protest_killed_citizens`, `protest_destroyed_building`), `ally_of_enemy` (they, its ally, are allied with its enemy), `spoils` (they, its ally, alone took
the vassal it fought too), `servitude` (it serves them as their vassal), `freed` (they, its lord, set it free),
`service` (they serve it as its vassal), `trespass` (at peace with it, their soldiers and their buildings going up on
ground it holds, each minute: it warns them, line `warn_trespass`, and once this kind has cost them two
thirds of its cap and they stay, it demands they leave within three minutes or it is war, line `threaten_over_trespass`),
`ideals` (what they did to others, by the AI's ideology).

## ideology: how the AI judges what players do to each other

The memory above holds what a player did to the AI itself. What it did to others the AI judges by its ideology:
`override ideology => ideologies.freedom` in a personality, one of `order`, `freedom`, `faith`, `progress` or `none` (it judges
nothing); `me.ideology` reads it. Each deed has a number per ideology in the record `judge` of `mod/computer.eeai`,
`<deed>_<ideology>`, in points of the opinion, worked out with the doer as `them`; it counts as the memory kind `ideals`,
with its weight, fade and cap. An AI judges only between players it has met, and the same deed to the same player once in 10
minutes. A personality changes some and keeps the rest:

```
override ideology => ideologies.freedom
merge judge = {
    // respects a loyal vassal all the same
    serves_lord_freedom = 2%,
}
```

The deeds: `takes_vassal` (someone became their vassal), `frees_vassal`, `serves_lord` (each quarter of an hour as a
vassal), `rebels` (against their lord), `breaks_alliance` (war on an ally), `breaks_peace` (war on one at peace),
`stands_by_ally` (war beside an ally that was at war already), `threatens` (a demand, or else war), `helps_weaker` (a gift worth a
tenth of what they had to a weaker player, not their own vassal), `trades`, `makes_peace` (between two others),
`shows_mercy` (peace with an enemy they were beating, not made a vassal), `kills_citizens` (more of a player's citizens
than of its soldiers within five minutes, and a tenth of them), `builds_wonder`.

What it holds against a player (`grievance(p)`: `me.ideals(p)` below 0) is also a reason for war and for an alliance: it counts in
`quarrel(p)`, beside the land it wants, and it looks for allies among those who hold something against the same player
(`shared_grievance(q, p)`, the rule `seek_fellow()`). The one asked adds `attitude.shared_ideals` (eeaimod's 300%) times what the
milder of the two holds against that player to its will for the alliance.

## regard: how the AI sees a player

On top of the opinion each AI sees each player in a role, from three things: how strong the other is against it
(`me.strength` against `them.strength`: stronger, equal, weaker), what it thinks of it (liked, unknown, disliked)
and whether it trusts it (`trust`: 1 an ally of both sides it trusts, -1 one that betrayed it, or betrayed
anyone lately - 25 minutes, 5 when it forgives easily -, else 0; trust counts before the opinion). Trust needs a
common cause: someone both are at war with, or the two are lord and vassal. Without one it lasts `common_cause`
minutes more (eeaimod's `=> 5 + 20 * loyalty`) and then counts no longer - the ally is read by the opinion alone,
so a stronger ally the AI does not think 25% of turns from protector to threat and a weaker one from ward to
nobody, with what those roles mean below; a new common enemy brings the trust back at once. The nine cells
give the role: `regard = { ... }` in `mod/computer.eeai` holds the borders (`stronger`: the other's strength from
which on it is stronger, `weaker` up to which it is weaker, `liked` and `disliked` on the opinion's scale), `common_cause` and a role
per cell, `<row>_<column>`. The roles: `protector`, `friend`, `ward`, `threat`, `rival`, `nobody`, `danger`,
`enemy`, `prey` - eeaimod's table:

| | liked | unknown | disliked |
|---|---|---|---|
| stronger | protector | threat | danger |
| equal | friend | rival | enemy |
| weaker | ward | nobody | prey |

A role changes after three minutes in a row of reading the same new one. A personality changes cells and borders:

```
merge regard = {
    // a conqueror: only twice its strength is stronger, a weak stranger is prey, a weak friend only while trusted
    stronger = 200%,
    weaker = 50%,
    weaker_unknown = roles.prey,
    weaker_liked => trust > 0 ? roles.ward : roles.prey,
}
```

The diplomacy screen shows it under the opinion ("Sees you as: ward - weaker (0.2x), trusted"), lines can ask for it
(`role`, `trust`; `me.role(them)` a text, nothing for a player the AI doesn't see).

What a role means for what the AI does is the `attitude` record: a number per decision and role,
`<decision>_<role>`. Eight decisions so far, and the threats:

- `betray` - turning on an ally (allied 10 minutes, its side under half the AI's strength): the role's number times
  the AI's chance a minute ((100% - loyalty) x aggression / 10), 0 never. eeaimod's: `betray_prey = 100%`,
  `betray_nobody = 50%`, `betray_enemy = 50%`, the others 0 - a ward, a friend, a protector are safe.
- `rebel` - a vassal turning on its lord: the role's number times its chance a minute ((100% - loyalty) x pride /
  5), 0 never. It must have served 10 minutes, and the moment must be there: the vassal and those already at war
  with its lord that it could ally with (`ally_score` above -20%, as for an alliance - not an enemy of its own it
  hates) are together 1 + (loyalty + 100% - pride) times as strong as its lord's side - a lord in a hard
  war loses its proud vassals first. A lord has its vassal's trust, so it is a protector, a friend or a ward until
  the vassal comes to dislike it: serving costs its opinion a little every minute, and more the larger the share
  of its income the lord takes (`memory.servitude`: 0.25 points a minute and one for every 50% taken, times the
  weight - eeaimod's `=> (25% + pride / 2) * (50% + 400% * me.unprotected)`: `me.unprotected` is the part of its
  citizens, buildings and land it lost to its enemies lately, so a lord that keeps its vassal safe is resented half as
  much and one that lets it bleed many times over, its help counting only for the part not lost); the lord's help in its wars and its gifts earn it back. A vassal that
  dislikes its lord says so (`resent_lord`) before it rebels. eeaimod's: `rebel_danger = 100%`, `rebel_enemy =
  100%`, `rebel_prey = 100%`, `rebel_nobody = 50%`, the others 0.
- `freedom` and `freedom_threat` (one number each, not by role) - a vassal asking its lord to set it free: the two stay
  allied, as equals, and the share of its income ends. After 10 minutes of service, once the vassal is (150% - pride)
  times as strong as its lord's side, with the chance `freedom` a minute (eeaimod's 20%; 0: never). It asks (line
  `ask_freedom`) or, always of a lord it dislikes and else as often as `freedom_threat` says (0; Khan Temur 100%), says
  "or else war" (`demand_freedom`): refused, it rebels within a minute, unless it bluffed. Before any other rebellion it
  says so first, too, unless it hates its lord (opinion under -50%) or was refused lately. It asks again after 10 minutes,
  20 and 40 after refusals. A lord weighs what it loses (the share above all) against the risk: about as strong as its
  vassal it often gives in to a threat, at half the vassal's strength it agrees to a plain request. Lines:
  `they_grant_freedom`, `they_refuse_freedom`, the lord's `grant_freedom`, `refuse_freedom`. Freed for nothing the vassal
  thinks 30 points more of its former lord (`memory.freed`), bought 15, under a threat 10.
- `let_go` (one number, them the vassal) - what a vassal's request without a threat adds to its lord's answer, in
  points: eeaimod's is the lord's liking of it and a point for each minute it has served, 30 at most together, times (150% - greed);
  0 from a lord that dislikes it.
- `supplies` (one number, them the vassal) - a vassal with no mines of its own and nobody to trade with asks its lord for
  what its next epoch lacks, or else its plans (`me.ask_supplies(lord)`): what that is worth to the lord, in points, against
  what the resources are worth to it. eeaimod's is 25 and its opinion of the vassal, times (150% - greed); 0 from a lord
  that dislikes it. An AI lord that would refuse all of it promises a half, a quarter ... and pays what it promised by and by, from a
  quarter of what it gathers of it. Of you it never asks for more than leaves you as much of it as itself. When it asks is `would_ask_supplies()`: 2 minutes in a row in which it found no
  trade, then a chance a minute of `me.supply_wait` percent (the minutes its own mines would need) times (150% - pride);
  again after 10 minutes, 20 and 40 after refusals. Supplies count as a tribute as they arrive (`memory.tribute`; yours with its line `they_send_tribute`), a
  refusal costs the lord 5 points, no answer 3 (`memory.refused`). Lines: `ask_supplies`, `they_refuse_supplies`, the lord's
  `send_supplies`, `refuse_supplies`.
- `mining_rights` (one number, them the vassal) - a vassal whose citizens find no place at mines of its own asks its lord to
  let them work one of the lord's that nobody works (`me.ask_mine(lord)`): what that is worth to the lord, in points - above 0
  it allows it. eeaimod's is 50 and its opinion of the vassal, times (150% - greed); 0 from a lord that dislikes it. While
  the lord has no places at its mines to spare it refuses whatever this says. When it asks is `would_ask_mine()`: a chance a
  minute of half of `me.mines_short`, times (150% - pride). A refusal costs the lord 3 points, no answer 2
  (`memory.refused`). Lines: `ask_mine`, `they_grant_mine`, `they_refuse_mine`, `leave_mine` (the lord's own citizens came:
  its people go), the lord's `grant_mine`, `refuse_mine`.
- `mediate` (one number, them the one who asks) - someone asks the AI to make peace with a player it is at war with (the
  diplomacy screen's "Peace with"): added to its `peace_score` for that enemy, in points. eeaimod's is a quarter of its
  opinion of them. A tribute or a threat in the same offer comes on top. Only when the enemy agrees as well is there
  peace; lines `accept_mediation` and `refuse_mediation`, `{enemy}` the enemy.
- `peacemaker` (by role) - two others fight, the AI is at war with neither, and the one losing is one it sees so: its chance a minute to
  bring about peace for their sake (`me.settle_war(p, q)`, p the one losing). The stronger side is asked with the line
  `ask_peace_for_friend` (`{them}` the one asked, `{enemy}` the friend), a human who is losing with `arrange_peace`. Whoever of the
  two doesn't want the peace gets something for it from the other, and the AI adds what is missing as long as the peace is worth it
  to it. eeaimod's: 20% times (150% - aggression) for a protector, a friend or a ward, 0 for the others.
- `sell_peace`, `peace_fee` (one number each, them one of two others who fight) - they are nobody it would speak up for, nor one it dislikes:
  its chance a minute to offer them the peace for a fee (`me.settle_war(p, q, true)`, line `sell_peace` to one who is
  losing, else `arrange_peace`), and how much the AI asks for itself, on top of what the other side wants. eeaimod's: 10% times
  greed, 300 + 5% of their stock; the merchants sell at 25%, the knights never.
- `ally` - peace and alliances: the role's number is added to the AI's `peace_score` (`decide`, above) and its
  `ally_score` (`on_second`, below) for that player - whom it makes peace with, whose alliance it takes, whom it asks, and its price in a
  deal. eeaimod's: `ally_protector = 20%`, `ally_friend = 10%`, `ally_ward = 10%`, `ally_enemy = -10%`, `ally_prey =
  -20%`, the others 0 (`peace_score` has the other's strength already: this is what the role adds).
- `yield` - giving in: the superiority that makes the AI capitulate to an attacker (1.5 + pride / 20% - caution /
  50% times its own strength) is divided by the role's number - 150% gives in at two thirds of it, 50% holds out to
  twice, 0 never capitulates to one it sees so; never to an attacker under 1.2 times its strength. A demand to
  become a vassal in a treaty weighs the other's strength times the same number, and 0 refuses at any price ("it
  bows to no one it sees this way"). eeaimod's: `yield_protector = 150%`, the weaker ones (`yield_ward`,
  `yield_nobody`, `yield_prey`) 0, the others 100%.
- `vassal` - taking a vassal: what one the AI sees so is worth to it as its vassal, in the points a tribute is
  weighed in. Another AI capitulates to it: it takes it when the role's number plus the tribute's worth is above 0
  (its `peace_score` does not decide here: a winner hardly ever wants peace). Above 0 it also
  demands vassalage of an enemy itself, once it is `demand_vassal` times as strong as they are (one number, not
  by role; 0: it never demands; the same player at most every 10 minutes): line `demand_vassalage`. Another AI
  answers as to the diplomacy screen's "becomes vassal" (the demander four times as strong, by its `yield`), with
  `accept_vassalage` or `refuse_vassalage`. You get the demand as a standing offer - a line in the chat and a card on the
  diplomacy screen with Accept and Reject (or set the AI to allied): accepted, you are its vassal - allied, "Your
  lord" on the screen, and its line `they_accept_vassalage`; declaring war on it frees you again (a betrayal like any). Until then its wars and peaces are
  yours, as they are any vassal's: at war with whom it is at war with, at peace with the others, no war, peace or
  alliance of your own - and whoever attacks a vassal is at war with its lord.
  The war goes on until you accept, and the demand is off once the AI is no longer 3/4 of `demand_vassal` times
  as strong. With the demand it asks `demand_share` of what its vassal gathers from then on (one number: 25%, 50%
  or 75%, 0 none - an income share as the diplomacy screen's, running until a treaty of the two changes it or the
  vassal rebels): another AI weighs the two together, and refused at that price there is no vassal; you get both as
  the offer's two items. Where `forgo_share` is above 0 it asks no share - eeaimod's `=> me.opinion(them) > 30% + 40% *
  greed ? 100% : 0`, only of one it really likes. Its own capitulation offers `surrender_share` of what it gathers
  (eeaimod's 25%) beside the tribute. No vassal pays by itself. eeaimod's:
  `vassal_ward = 20%`, `vassal_friend = 10%`, `vassal_enemy = -10%`, `vassal_prey = -10%`, the others 0,
  `demand_vassal = 300%`, `demand_share = 25%`.
- `quiet` - peace in a war nobody fights. Computer players begin at war with everyone; a war is quiet when the
  two have been at war and have known each other for 10 minutes, fewer than 3 units of either were killed by the
  other in the last 10 (a building counts 3) and no soldiers of one stand at the other's base. The role's number
  is added to the AI's `peace_score` for them when they propose peace, and above 0 the AI offers peace itself
  when the sum is above 0: line `offer_peace`, to the same player every 10 minutes at most (20 and 40 after
  refusals). Another AI answers at once with `accept_peace` or `refuse_peace`; you get a card on the diplomacy
  screen, withdrawn after 5 minutes (`they_ignore_offer`) or as soon as the two of you fight. A demand of vassalage
  needs fighting: without it there is none, whatever the strength. And one the AI has been at peace with for 10
  minutes (not allied), would have as a vassal (`vassal` above 0) and is `demand_vassal` times as strong as, it
  offers its protection instead: line `offer_protection` - they become its vassal, with `demand_share`; another
  AI answers as to a demand, but counts 40 points for the protection while it is at war with someone no weaker
  than itself whom the offerer is not allied with (`accept_vassalage`, or no line); you get a card, and refusing
  costs nothing. eeaimod's: `quiet_protector = 40%`, `quiet_friend = 40%`, `quiet_ward = 40%`, `quiet_threat =>
  30% - 25% * quarrel(them)`, `quiet_rival => 10% - 25% * quarrel(them)`, the others 0 (no peace for the quiet's sake with
  one it means to fight). `quarrel(p)` is what it would fight them for: twice what it holds against them by its ideology (`grievance(p)`) and `hunger(p)`, how much it wants their land: the share of the land round its own that they
  hold, free land counted (`me.hemmed_by(p)`), times 50% + aggression - nothing while it fights someone else.
- `attack` - whose land the AI's soldiers go at: a building of an enemy counts times the role's number. The AI
  shares out its force along its borders by the enemy buildings it knows beside each territory, and a push goes
  into the neighbouring territory with the most of them - each building counted by what its
  owner is to the AI, so more of the force stands towards prey and the push goes there first. 0: the AI starts no
  push into the land of one it sees so (it still fights what comes at it); at most 300%. It is decided territory
  by territory: where two enemies have buildings in one territory, a push there goes at both. eeaimod's: `attack_enemy = 150%`, `attack_prey = 150%`,
  `attack_protector = 50%`, `attack_friend = 50%`, `attack_ward = 50%`, the others 100%.
- `war` - ending a peace: an AI at peace with a player (neutral, not allied) for 10 minutes turns on them by the
  role's number times the betrayal's chance a minute ((100% - loyalty) x aggression / 10), 0 never - war, begun by
  the AI, with its line `break_peace`. Not on one it has an ally in common with (that link ends by a betrayal or
  an alliance left),
  not while an offer stands between the two, not while the peace is paid for (they pay it
  a share of their income, or gave in to its threat in the last 10 minutes), and not while it is at
  war with someone no weaker than itself, and not on a vassal whose lord's side is stronger than the AI (it would be
  at war with the lord too). eeaimod's: `war_prey
  = 200%`, `war_enemy = 100%`, `war_nobody = 50%`, the others 0.
- `land` - ending a peace over land, on top of `war` and under the same conditions: the role's number times aggression /
  4 a minute, whatever its loyalty (a war for land is no breach of faith - but a loyal one demands first, where a
  disloyal one gathers its army in secret: `scheme`, `threaten`). eeaimod's: `land_rival`, `land_enemy`, `land_nobody` and
  `land_prey` `=> quarrel(them) * odds(them)` (`odds(p)`: its side's strength against theirs, 100% at most); `land_threat`
  and `land_danger` `=> 300% * quarrel(them)` once its side is as strong as theirs, else 0; the liked roles 0.
- `join` - siding against one it is at peace with. Another player asks it for an alliance against them: the role's
  number comes on top of its will for peace with the one who asks (in place of the 15 points for a common enemy), 0 is
  always no. And when an ally of its fights them, it goes to war beside that ally, at half its loyalty as the chance a
  minute, while the number is above 0. The AI asks others itself (line `offer_alliance`) against one that is too strong
  for it, whose land it wants, and that its side and those it could ask are a match for together - you too: the offer is
  a card on the diplomacy screen, and the third learns nothing of it. eeaimod's: `join_threat => 20% + 25% *
  quarrel(them)`, `join_danger = 40%`, `join_enemy = 30%`, `join_prey = 30%`, `join_rival` and `join_nobody` `=> 50% *
  quarrel(them)`, the liked roles 0.
- `leave` - ending an alliance without a war: an AI allied with a player for 10 minutes leaves by the role's number
  times its chance a minute ((100% - loyalty) / 10), 0 never - the two are at peace from then on, with its line
  `end_alliance`; the one left thinks worse of it (`memory.left_alliance`). Not its lord or its vassal, not one
  that gives it a share of their income, not while a threat between the two stands, and not while both are at war
  with someone no weaker than the AI (it needs the ally, whatever it thinks of them). An ally it does not
  dislike it leaves only once the two have had no common enemy for its `regard.common_cause` minutes - a young
  alliance against someone, its trust not earned yet, is not left for that; one it dislikes (its opinion, a
  betrayal) it may leave with a common enemy too. eeaimod's: `leave_rival = 100%`, `leave_enemy = 100%`, `leave_prey = 100%`, `leave_nobody = 50%`,
  `leave_threat` and `leave_danger` `=> 100% - caution` (the cautious stay beside a stronger ally they fear), as
  is `leave_rival` for a rival that is the stronger of the two, the liked roles 0.
- `claim` - another's mine: an AI short of gold, iron or stone - its citizens wanting places at the mines for 4
  minutes - with no mine of it left to settle claims one another player holds beside its land or across the water. It
  speaks of it only with something to answer, and only while it is short of the resource in its bank too: a trade
  offer for that resource to the holder (line `claim_mine`; `{claim}` is the resource), one a claim, to an ally as
  well, never at war; and once the claim is 10 minutes old (20 with a human it could not offer a trade) it may demand
  the resource of them or else war, one demand a claim - a threat like any other (below: `threat_tribute` or
  `threat_share`, `bluff`), with the line `threaten_over_mine` and a flare at the mine on a human's minimap: at the role's
  number times the betrayal's chance a minute ((100% - loyalty) x aggression / 10) - twice that once the claim is 20
  minutes old, three times after 30 -, 0 never. Only of one it is at peace with, not allied, and never where it
  wouldn't end a peace either (`war`, above: paid for, an ally in common, at war with someone no weaker). A human
  hears of two claims at least 5 minutes apart. A treaty that brings it some of the resource lets the claim rest for
  30 minutes; then it may offer and demand once again. It is no part of the opinion; the diplomacy screen shows it,
  and the texts have it as `claim` (`"iron"`, `""` without one). eeaimod's: `claim_rival = 200%` (100% for one stronger
  than itself), `claim_nobody = 200%`, `claim_enemy = 300%`, `claim_prey = 300%`, `claim_threat` and `claim_danger` 100%
  once its side is as strong as theirs, else 0; the liked roles 0.
- `claim_war` - one number, not by role: a claim of 10 minutes or more that no deal holds, the resource short in its bank and not demanded yet, adds this share of the
  role's `claim` to its `war` - so it ends a peace with the holder it would otherwise keep (with its threat first,
  as `threaten` says; line `break_peace`, where `claim` is the resource). At war with the holder its pushes go for
  the mine's territory before any other beside it, and its buildings count double where the force is shared out -
  not with `attack` 0 for them. eeaimod's: `claim_war = 50%`.
- `threaten`, `threat_tribute`, `threat_share`, `bluff` - four numbers, not by role: where the AI would end a peace
  (`war`, above) it may threaten first. `threaten` is the share of such peaces it announces (100%: always; 0: it
  ends them without a word), `threat_tribute` what it asks, once, of the resource the other has most of - or of the
  one it claims a mine of theirs for (`claim`), when they have enough of it (worked out with them: eeaimod's `=> 500
  + them.stock / 10`, rounded up to 10, and no more than their stock of it pays - who has nothing to give gets no
  warning) - or else war. `threat_share`, where it is above 0 with them, is asked
  instead: that share of what they gather from then on (25%, 50% or 75%) - a raw deal without a lord's
  protection, so eeaimod's asks it only of one it is four times as strong as (`=> me.strength >= 4 * max(1,
  them.strength) ? 25% : 0`). Its line `threaten`, one threat to a player in 10 minutes. Another AI answers at once
  by its rules (below), with `give_in_to_threat` or `defy_threat`; you have 3 minutes (the diplomacy screen's card, or
  the AI set to allied), and no answer is a refusal. Accepted: the peace holds for 10 minutes, then the AI may ask
  again - with a share, while it runs.
  Refused: it declares the war at its next minute (line `break_peace`) - but for `bluff`, the share of its threats
  it doesn't mean: those run out empty, and the next is believed less. With a `bluff` above 0 the AI also
  threatens where it couldn't afford the war (at war with someone no weaker than itself): those are never meant.
  eeaimod's: `threaten = 100%`, `bluff = 0`.
- `scheme` - one number, not by role: where the AI would end a peace (`war`, above) it may prepare the war in secret
  first, without a threat: the share of such peaces (eeaimod's `=> 100% - loyalty`). Two thirds of its army gather on its
  own side of the border, by the way to the nearest place of theirs it knows, with towers and, far from its other
  production, a Barracks; soldiers come before its savings while it has too few, and it starts no attack elsewhere. Once
  they see its soldiers there, or it is two thirds as strong as it wants to be, it says `excuse_buildup`, once. With 1.5
  times what it knows of them there - 1.2 times once it has got no stronger for 5 minutes - and an army no weaker than
  theirs, it breaks the peace (line `break_peace`, `me.scheme_minutes(them)` is a number then). It calls it off without a
  word when that is not enough after 5 minutes without gain, `war` for them has become 0, they pay it, it gave in to a
  threat of theirs, or it is at war with someone no weaker than itself; then none against them for 15 minutes. Only over
  land.
- `warn` (by role) - they are a human, and another player gathers an army against them in secret (`scheme`, above): the AI's
  chance a minute to tell them (`me.warn_of(p, q)`, line `warn_of_buildup`, `{enemy}` the schemer; a flare on their
  minimap shows where). Only once it has seen the army itself - a third of the soldiers there at once -, and only the first
  one tells. eeaimod's: its loyalty for a protector, a friend or a ward, 0 for the others; never of someone it likes
  better than them, and of someone on its own side only that times (100% - loyalty).
- `common_ally` - one number, not by role: an ally of the AI is allied with a player it is at war with. Nothing
  makes the two make peace: this is what the AI adds to its `peace_score` for that enemy for their ally's sake
  (worked out with them; eeaimod's `=> 10% + 20% * loyalty`), and when both are above 0 with it they make peace -
  an AI at war with you offers it to you (set it to allied to accept). Else its opinion of the ally sinks, a point
  a minute (`memory`: `ally_of_enemy`), and after 5 minutes and one more for each 10% of its loyalty - twice that
  while it is at war with someone no weaker than itself: it needs its allies - it tells the ally to choose, with
  its line `give_ultimatum`: the ally ends its alliances with the AI's enemies, or the AI ends theirs. That is a
  threat like any other (answered as below; `bluff` is the share it doesn't mean): accepted, the ally leaves them;
  refused, the AI leaves the ally at its next minute, no war, with its line `leave_ally_over_enemy`. An ally that could not
  leave them - they are its lord or its vassals - it leaves without asking; its own vassal it orders out of them.
  One ultimatum to a player in 10 minutes; a vassal sends none.
- `share_spoils` - one number, not by role: someone becomes the AI's vassal (a capitulation taken, a demand given in
  to, a treaty), and others fought it too: allies of the AI at war with the vassal, and players at peace with the AI that
  fought it lately. Each of them ("ally" below) has a part: its
  kills of the vassal's and its losses to it, of the whole side's (units, a building 3; 5 at least). Of the tribute
  the vassal pays with it, the AI passes this share of each ally's part on at once (worked out with the ally;
  eeaimod's `=> 100% - greed`), with its line `pass_on_spoils` - you read "... sends you your share of the
  tribute". What the lord keeps, an AI ally holds against it: 40 points times its part, less what was shared
  (`memory`: `spoils`, weighed by its greed), with its line `they_keep_spoils` where it got nothing and did a tenth of
  the fighting or more. With
  nothing paid there is nothing to share - a vassal taken by a demand is the lord's alone. As the lord you are
  told which ally resents it; a tribute mends it as any tribute does.

**Trade.** What a resource is worth to an AI depends on what it has of it - the `trade` record:

```
trade = {
    short = 200%, spare = 50%, cushion = 3,
    margin => max(100%, min(150%, 120% - 40% * opinion + 20% * (greed - 50%))),
    rate = 70%,
}
```

Under what its plans hold of a resource - the buildings it wants, its research, the next epoch, the units it saves
for - the AI is short of it, and a unit counts `short` (200%: double). Well over that - by more than `cushion`
minutes of what it gathers of that resource, 300 at least - the rest is spare, and a unit counts `spare` (50%).
Between the two a unit counts 100%. A treaty's tributes are weighed so, along the way its stock would go: the
first units of what it lacks count double, the rest of a large delivery less, and what it gives counts with the
game's tribute fee on top (it pays that too). So an AI pays well for what it lacks, lets spare stock go cheaply and
wants a lot for what it needs itself - 100 food for 300 gold is a good offer to an AI out of food and sitting on
gold, and a bad one to an AI that saves its gold for the next epoch.

`margin` is what it wants back for what it gives, by that worth (worked out with the other player: eeaimod's is an
even trade for one it likes well, 120% from a stranger, up to 150% from one it dislikes, and more the greedier it
is; never under 50%). What comes out is in the points every treaty is weighed in (20 to 100 resources a point,
fewer the greedier it is), so resources still buy a peace or pay for a war declared - more of them from a rich AI
than from a poor one. An AI at war with you gives you nothing in a treaty, whatever you offer - but for peace or
an alliance in the same treaty, or under a threat ("no trade with an enemy"). Asked what it would take, it names
the resource you can pay of which the least does it: what it is short of.

`rate` makes its own offers: an AI that has been short of a resource for 2 minutes (by 100 or more) and has
another to spare offers a spare one for it - as much as it can spare, no more than fills the gap, in steps of
50, and `rate` of what it gives asked back (70%: with the tribute fee of 40% you then pay about what you get; 0:
it makes no offers of its own). It asks the players it is not at war with and does not dislike, the one it thinks
most of first: another AI that would say yes by these same rules (to the whole, a half or a quarter of it),
else you, cut to what you can pay - its line
`offer_trade` and a card on the diplomacy screen, with 3 minutes to answer. No answer and a refusal cost nothing.
It asks the same AI again after 5 minutes at the earliest. You are asked less: nothing under 200, one AI's offer
in 5 minutes, the same AI's after 10 - and 20, 30, 40 once you refused or ignored one, two, three of its offers in
a row. Of what it can spare it offers what the other has least of (another AI: least beyond its own plans), and
another AI that refuses is offered its other spare resources in turn. You are offered a trade only if it evens out
your stock: after it, with the fee, you still have at least as much of what you give as of what you get.

How an AI answers a threat - yours from the diplomacy screen ("... or else war", "... or else the alliance ends")
or another AI's: the threat adds to what the deal is worth to it, belief x cost x yield. Belief is the
threatener's record of threats refused, (1 + kept) / (2 + kept + empty) - a half before the first, two thirds after
one kept, a third after one left empty; a threat to someone else counts half. Cost is what the war would cost it,
by the two's strength: 20 points at equal strength, 40 against twice its strength, 60 at most, nothing from half
its strength down, and 10 more while it is at war with someone no weaker than itself (an alliance left: half of
that). Yield is the `yield` row above. A point is what a tribute is weighed
in (20 to 100 resources, fewer the greedier it is), and what the AI gives counts by its `trade` record (above: more
of what it is short of, less of what it can spare, times its `margin`) - so an AI of your strength that believes
you by half gives up to about 7 or 8 points' worth of resources it neither lacks nor has to spare. Having given in, it thinks worse of
the threatener (`memory`: `threatened`, `gave_in`), and for 10 minutes no second threat weighs with it.

How an AI weighs an income share (the diplomacy screen's item, a threat's, a demand's): as a tribute of what the
giver gathers a minute (all resources, over the last five minutes; 200 at least) times the share, for ten minutes.
What it gives counts one and a half times - half as much again from 50%, two and a half
times at 75%; what it gets counts 0.7 times (it may end) less the tribute fee, and a share it gets and would lose
counts in full.

The numbers of `betray`, `war`, `land`, `leave`, `rebel`, `claim_war`, `threaten` and `bluff` are read by the AI's own rules in
`on_second()`, next.

```
merge attitude = {
    // even a ward only as long as it suits him
    betray_ward = 25%,
    betray_prey = 150%,
    // no peace with what is his to take
    ally_prey = -40%,
    // hardly bows to one he hates
    yield_danger = 50%,
    // submit or be destroyed: he asks, and takes who kneels
    vassal_prey = 10%,
    demand_vassal = 250%,
    // the weak first
    attack_prey = 200%,
    // and no peace lasts that stands between him and them
    war_prey = 300%,
}
```

## on_second: what an AI does of its own accord

Once a second each AI's `on_second()` runs. eeaimod's (`mod/computer.eeai`, at the end) is the rules of the `attitude`
record above - when it betrays an ally, ends a peace or threatens first, leaves an alliance, rebels against its lord
or asks it for its freedom, whom it asks for an alliance against its strongest enemy, of whom it demands vassalage,
to whom it offers peace or its protection, and its war on the holder of Wonders about to win. Change a number in
`attitude` and they follow it; or write rules of your own:

```
darling: player?   // fields: the one I stand by, and the promises I have broken for them
broken = 0

on_they_accept_alliance() { darling = them }
override on_second() {
    if minutes >= 10 && darling != null && darling.alive && me.allied(darling) {
        for p in players {   // whoever is at war with my darling is at war with me - within a few minutes
            if p != me && p.alive && p.at_war(darling) && me.peace_minutes(p) != null && !p.same_side(me)
                && chance(30%, 1min) && me.declare_war(p) {
                broken += 1
            }
        }
    }
    by_attitude()   // and eeaimod's rules as before
}
```

- **The deeds** are methods of `me`: `me.declare_war(p)`, `me.threaten(p)`, `me.leave_alliance(p)`, `me.demand_freedom(lord)`,
  `me.ask_supplies(lord)`, `me.ask_mine(lord)`,
  `me.offer_alliance(p, against)`, `me.demand_vassalage(p)`, `me.offer_peace(p)`, `me.offer_protection(p)`,
  `me.settle_war(p, q)`, `me.scheme(p)`, `me.warn_of(p, q)` (the
  table "Deeds" above). `me.declare_war(p)` is one for all: on a player I am at peace with it breaks the peace, on an ally it is the
  betrayal, on my lord the rebellion - with the line (`break_peace`, `betray`), the war on those on their side and the
  memory of it that go with each. They work in every handler (`on_refuse_peace() { me.threaten(them) }`) and in the
  functions with statements a handler calls; in a line or a `=>` name they are a mistake.
- **Each gives true or false**: true, it will be done - when the handler is through, so `me.at_war(p)` holds from the next
  second on. false, it can't be now, and nothing happens: the table says when. One deed towards a player at a time.
- **When is yours to say.** Nothing holds a deed back but what the table names - no minute 10, no ten minutes of peace:
  those are eeaimod's own rules. Without a chance or a condition that passes, the AI acts in the first second it can.
- **A chance is asked every second**: `chance(10%)` there comes true within ten seconds or so. `chance(10%, 1min)` is
  meant for the minute: 10% of the minutes, whenever in them.
- **A field remembers**: what it did, whom it warned, since when (`warned = dict<player, int>()`, `warned[p] = minutes`).
- `by_attitude()` is eeaimod's rules whole; its parts are functions of their own - `would_betray(p)`, `would_leave(p)`,
  `would_rebel(l)`, `would_ask_freedom(l)`, `would_ask_supplies()`, `would_ask_mine()`, `end_peace(p)`, `hunger(p)`, `grievance(p)`, `shared_grievance(q, p)`, `quarrel(p)`, `seek_fellow()`, `odds(p)`, `join_wars()`, `seek_partner()`, `second_front()`, `seek_ally()` with `need_ally()` and
  `ally_score(p)`, `demand_submission()` with `may_demand(p)`, `offer_quiet_peace()` with `quiet_peace_score(p)` (above 0:
  peace offered - by its name in a quiet war, but an override may offer it in any war), `protect_weaker()`,
  `make_peace_between()`,
  `could_be_my_vassal(p)`, `fighting_anyone()` -, each to be replaced with `override`. The offers and demands are one a minute (the field `last_offer`), in that order: each asks its candidates the best first
  (`by_score(players, scores)`), and one the mod refuses (asked lately, an ally of its can't stand them) passes the
  question to the next.
- Each of eeaimod's personalities has rules of its own at the end of its file, a few overrides each: the builders
  (Hedda, Vauban, Zheng) wage one war at a time (`second_front()`: `wars_at_once` fought - Zheng two) and seek allies
  against an enemy as strong as they are (`ally_at` - Vauban one half again as strong); the
  conquerors (Temur, Tomyris, Arslan) ask help only against one twice their strength and never of a weakling, demand
  the knee of every weakling at war with them, fought or not, and make peace only with the worthy - Tomyris never with
  one who killed many of hers; the merchants (Benedict, Amalia, Marco) court those who paid them and
  offer peace in a war that costs more than it brings (`cost_ratio`); the brawlers (Brann, Sigrun), once nobody has
  fought them for 10 minutes, declare war on the biggest they have been at peace with for `restless` minutes, and offer
  peace after a good brawl; the knights (Gunther, Tomoe) never betray or leave an ally, offer the beaten peace
  (`mercy`) and an oathbreaker nothing; Livia and Lucius go by their books - and where Livia
  offers the weak her protection, Lucius makes war on them, as Amalia sells hers for a share.
- What stays the mod's own, once a minute: what an AI says about Wonders, a refused threat carried out, and an ally
  allied with its enemy (the ultimatum).

Every PC of a multiplayer game runs it alike. A mistake in it ends that second's run - told in the log, with the code it stopped at.

## mod/system.eeai and mod/prompt.eeai

`mod/system.eeai` holds the lines the mod shows you itself, `system = { ... }`, in English. `mod/prompt.eeai`
holds everything the language model is told, `prompt = { ... }`, in English (the model is told which language to
answer in); its pieces are joined with a space. Both files have every key the mod asks for, with its placeholders
listed above it. The names in `mod/system.eeai` serve the system lines and
every personality's lines. `mod/prompt.eeai` is the last base of every personality: a personality's own `merge prompt
= { ... }` (or a base's before it) replaces single texts for its AI - `nature = "You speak in short, proud sentences."` -
and its names serve the prompts and, after their own, the personalities' lines.

`mod/prompt.eeai` comes with names of its own: the pieces of `game_state_other`, what the AI is told about the one it
talks to - `stance`, `power` (from `strength_ratio`), `town`, `attacks`, `fighting` and `fighting_recent` (with the
functions `destroyed(by, of, minutes)` and `fought(minutes)`, `recent_minutes = 20`) and `bond` (lord or vassal).
Change one by writing it anew in the file; take one out of `game_state_other` by leaving its `{name}` out. A
function's parameter can be a player: `destroyed(me, them, 0)` uses `by.kills(of, ...)`.

## Trying things out

The control pipe (for developers, see `docs/testing.md` in the sources) has `texts eval P Q <expression>` - what an
expression gives with player P speaking to Q in the running game - and `texts line P <situation> [Q]` - the line P
would say now.
