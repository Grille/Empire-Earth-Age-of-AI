"""Writes config/personalities/_template.eeai - an empty personality with every key explained - from the DLL's sources:
the situations (persona.c k_lines: who hears them, how often, their fallbacks), their descriptions (mod/prompt.eeai
sit_<key>). Run it after changing one of them:
local/venv/Scripts/python.exe scripts/build/gen_persona.py"""
import glob
import os
import re
from eeai_prompt import prompt_texts
from eeai_comments import convert_line

root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
def src(name):
    return open(glob.glob(os.path.join(root, 'dll', '**', name), recursive=True)[0], encoding='latin-1').read()   # dll/<folder>/<name>

pers = src('persona.c')
prompt = prompt_texts(root)
lines = re.findall(r'\{ "([a-z_]+)", (\d+), (\d+), (A_ALL|A_ALLIES|A_NAME) \}', pers)
assert len(lines) >= 40
game_ai_only = set(re.search(r'// GAME AI ONLY: ([a-z_ ]+)', pers).group(1).split())   # raised by the game's computer player alone
style_keys = re.findall(r'\{ "(\w+)", offsetof', src('settings.c'))   # settings.c k_style_keys
assert style_keys

def sit(key):
    # an expression in it ({lord == them ? ...}) left out: the plain words describe the situation
    return re.sub(r'\{[^{}]*[ ?][^{}]*\}', '', prompt.get('sit_' + key, key))

FORMAT_HELP = [   # the rest is in README.md
    '#',
    '# key = value or key => ..., a value is an expression: "a string" ({placeholders} and {expressions} in it), ["a',
    '# list", "of strings"] (one at random), allied ? "a condition", a ?? b, numbers ... The keys the mod reads stand in',
    '# records (lines = { ... }, a comma after each entry): key = ... what it reads once (name, colour, traits, style),',
    '# key => ... what it works out each time it uses it (a line each time it is said, a title every 10 s, a decision,',
    '# the priorities, a prompt). A name outside them is the file\'s own: name => ... worked out where it is used (me,',
    '# them, opinion ...), name = ... data, the same everywhere - a record of your own too (colors = { dark = ..., light',
    '# = ... }: colors.dark). The format, the expressions and every',
    '# value of the game (opinion, them.soldiers, epoch.middle, ...): README.md in this folder.',
]

aud = {'A_ALL': 'everyone', 'A_ALLIES': 'its allies', 'A_NAME': '{them} only'}
fb = re.search(r'internal int line_fallback\(int k\) \{(.*?)\n\}', pers, re.S).group(1)
fallback = {a.lower(): b.lower() for a, b in re.findall(r'case L_(\w+): return L_(\w+);', fb)}

out = []
w = out.append
w('# _template.eeai - a template for a new AI personality (eeaimod). Not a personality itself: its class below is')
w('# abstract. Copy it to a new name in this folder (e.g. seefahrer.eeai), make its class line class seefahrer :')
w('# computer; (the file\'s name, without abstract), fill it in, and the AIs of the next game may get it (picked at')
w('# random, a matching colour first).')
w('#')
w('# A situation\'s key says what the AI does (accept_peace, threaten); one that starts with they_ what the other player')
w('# did (they_betray).')
w('# Each situation below gets a line: a string, or a list of them (one at random), with conditions if you like:')
w('#   greeting => [allied ? "Welcome back, {them}.", opinion < -50% ? ["Go away.", "You again?"]] ?? "Greetings, {them}."')
w('# A situation without a line stays silent - unless it must be said (war, peace, offers, capitulation, victory): then')
w('# a more general situation speaks (noted below) or a layer - mod/computer.eeai. The lines are English.')
for ln in FORMAT_HELP:
    w(ln)
w('')
w('# eeaimod\'s base, mod/computer.eeai (and its own base, the language model\'s texts, mod/prompt.eeai), is the base of')
w('# every personality: the lines that must not go unsaid, the names this_war, many_dead, big_tribute, the decide')
w('# rules, the prompts - each counts where this file has none of its own. A name of the base written here again:')
w('# override many_dead => ...; a record the base has: merge lines = { ... } (its entries, the base\'s for the rest) or')
w('# override lines = { ... } (the base\'s left out). A pack\'s own base: abstract class knights : computer')
w('# (README.md "Classes"). At the file\'s top, before anything else: its namespace, the groups of units and buildings')
w('# it counts with - army, units, buildings ... (mod/units.eeai) -, where its own words come from - me, them, enemy,')
w('# lord and the relations with them (aoai.situation), minutes and the game\'s values (aoai.game) - and its class. In')
w('# your copy, class and its file\'s name: class seefahrer : computer (this one is abstract - no AI gets it)')
w('namespace aoai.personalities')
w('using aoai.unitkinds')
w('using aoai.situation')
w('using aoai.game')
w('abstract class _template : computer')
w('')
w('personality = {')
w('    # the name in the game (the player name in the scores and the chat) - a list: the first no other player has')
w('    # (all taken: the first with a number, "Temur II"): ["Temur", "Batu"], pick([...]) a random one. Chosen once:')
w('    # a loaded game finds the personality by it')
w('    name = "",')
w('    # a title before the name ("Khan Temur"), worked out again every 10 s from the game: epoch < epoch.dark ?')
w('    # "Chieftain" : "King" - me.territories, its fields too; a new one is the situation title (empty: none)')
w('    #title => "",')
w('    # its civilization\'s name as the game shows it, instead of the one it plays - worked out like the title')
w('    # (empty: keep the name it shows)')
w('    #civilization => "",')
w('    # favoured player colours on random maps, the first free one wins: one of the game\'s - color.blue, red, yellow,')
w('    # magenta, orange, green, cyan, darkred, darkgrey, purple, grey, silver, lightyellow, lime, lightblue, pink,')
w('    # darkgrey2 - or one of its own: rgb(128, 64, 0), 0 to 255 each')
w('    #color = [rgb(128, 64, 0), color.orange],')
w('    # traits 0% to 100% (50% when left out). aggression: betrays, refuses peace; loyalty: keeps its alliances (a vassal')
w('    # under 50% rebels against a clearly weaker lord, the sooner the prouder); pride: how long it holds a grudge and')
w('    # refuses peace after a declaration of war (pride x 5 minutes), how long it fights on before it capitulates, how')
w('    # weak a lord it serves; greed: what a tribute is worth to it; forgiveness: how fast a grudge fades, how little')
w('    # a betrayal costs a player its trust; caution: capitulates earlier, pays more, trusts a new ally later; talk: how')
w('    # often it says the lines that are not always said')
for t in ['aggression', 'loyalty', 'pride', 'greed', 'forgiveness', 'caution', 'talk']:
    w('    %s = 50%%,' % t)
w('    # leanings 0% to 100% (50% when left out), with strategy_plans in ageofai.ini: what it puts into each, and how')
w('    # likely it picks a plan that puts more - air_force: the aircraft; navy: the warships; early_anti_air: anti-air before')
w('    # any aircraft is seen (0%: only in answer to them); pressure: the army\'s share of the income (high: early pressure,')
w('    # low: the economy first); defences: towers and walls along its borders; spread: claims of empty territories')
w('    # (high: wide, low: compact)')
for t in ['air_force', 'navy', 'early_anti_air', 'pressure', 'defences', 'spread']:
    w('    %s = 50%%,' % t)
w('    # for the AI voice: who this is, in a few words (the model plays it)')
w('    character => "",')
w('    # gender.female or gender.male (left out: none): X.gender - for words in the lines (female ? "Queen" : "King"), the model')
w('    #gender = gender.female,')
w('}')
w('')
w('style = {')
w('    # EXPERIMENTAL - only with ai_style=1 in ageofai.ini (default off: every AI plays the same, tested way). The same')
w('    # keys as in ageofai.ini; they replace the difficulty\'s values for this AI: the army\'s share of the income, the')
w('    # epochs\' times. Uncomment what it should change. Each an expression worked out at the game start (like color =):')
w('    # shares with % (military_income_share = 35%), minutes as numbers - chance(50%) ? 20 : 30 works too.')
for k in style_keys:
    w('    #%s = ,' % k)
w('}')
w('')
w('priorities = {')
w('    # EXPERIMENTAL - only with ai_style=1 in ageofai.ini. What this AI saves for, worked out every 10 seconds with the')
w('    # game\'s values (me.soldiers, epoch ...). A building and how many it wants: entries in this order, one at a time, its')
w('    # cost held back from soldiers and other buildings. A row of the list with a condition: that saving only while it')
w('    # holds. Uncomment or add. Without this record the AI plays the list as it stands. For example:')
w('    #b_stable => 2,')
w('    #b_archery_range => epoch >= epoch.copper ? 2 : 0,')
w('    #navy => me.soldiers > 50,')
w('}')
w('')
w('# names of your own (vars) for its lines, before those of mod/system.eeai - anywhere outside the records. For example:')
w('#address => opinion > 30% ? "my friend" : opinion < -30% ? "you dog" : "neighbour"')
w('')
w('merge lines = {   # its own lines first, mod/computer.eeai\'s for the rest')
w('    # [] or a list with nothing left: no line (a more general situation or mod/computer.eeai speaks, or nobody)')
for key, chance, cooldown, a in lines:
    note = '    # %s - heard by %s' % (sit(key), aud[a])
    extra = []
    if int(chance) < 100: extra.append('%s%% of the time at talk=50' % chance)
    if int(cooldown): extra.append('at most every %s s' % cooldown)
    if key in fallback: extra.append('without a line: %s' % fallback[key])
    if key in game_ai_only: extra.append('only while the game\'s computer player runs: aoai_enabled = 0')
    if extra: note += ' (' + ', '.join(extra) + ')'
    w(note)
    w('    %s => [],' % key)
w('}')
w('')
w('# what the language model is told for this AI (ageofai.ini [llm]), instead of mod/prompt.eeai\'s text - every key and')
w('# its placeholders are there. For example:')
w('#merge prompt = {')
w('#    nature => "You speak in short, proud sentences.",')
w('#}')
out = [convert_line(o.encode('utf-8'))[0].decode('utf-8') for o in out]   # the comments: # written above, // in the file
path = os.path.join(root, 'config', 'personalities', '_template.eeai')
open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
print(path, len(lines), 'situations')
