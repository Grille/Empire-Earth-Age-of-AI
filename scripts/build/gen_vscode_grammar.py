"""Writes extensions/eeaimod-texts/syntaxes/eeai.tmLanguage.json - the highlighting of the personalities\\*.eeai files
(personalities, mod/computer.eeai, mod/prompt.eeai, mod/system.eeai; the format: dll/script/expr.c THE TEXT FILES) and of the setup scripts
(tests/scenarios/*.eeai, tests/probes/*.eeai: docs/scripts.md - statements, functions, the commands) - with the names the DLL knows,
read from its sources: the game's values (dll_cs/lang/player.cs, situation.cs, game.cs), the epochs and functions (expr.c), the situations,
traits and decisions (persona.c), the system and prompt keys (texts.c, texts_prompt.h), the style keys (settings.c). A key the DLL
doesn't know in its record shows as an error. Run it after changing one of them, then scripts/build/pack_vscode.py:
local/venv/Scripts/python.exe scripts/build/gen_vscode_grammar.py"""
import json
import glob
import os
import re
import lang_read

root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
def src(name):
    return open(glob.glob(os.path.join(root, 'dll', '**', name), recursive=True)[0], encoding='latin-1').read()   # dll/<folder>/<name>

prio_rows = re.findall(r'\{ "(\w+)",\s+prio_', src('priority.c')) + [r'b_\w+']
expr, persona, texts, tpl, settings = (src(n) for n in ('expr.c', 'persona.c', 'texts.c', 'texts_prompt.h', 'settings.c'))
expr += src('constants.c')   # the game's constants (epoch., resource. ...) in the texts
persona += src('players.c')   # the player colours (game/players.c)
lang = lang_read.read_all()   # the players' values and relations, the texts' own names, the game's members (dll_cs/lang/)
members = [(m.name, lang_read.xm_kind(m)) for m in lang['player'].members]
globals_ = [m.name for m in lang['situation'].members] + [m.name for m in lang['game'].members if m.arity[0] < 0]
member_names = [n for n, k in members if k not in ('XM_REL', 'XM_FILTER', 'XM_DO', 'XM_DEED')]
relations = [n for n, k in members if k in ('XM_REL', 'XM_FILTER', 'XM_DO', 'XM_DEED')]   # called: A.kills(B), A.count(kind.towers), p.win()
game_members = [m.name for m in lang['game'].members]   # game.time ...
# without a player: the globals (opinion, at_war, allied among them: mine with them), my epoch and traits (me.)
bare = globals_ + ['epoch'] + \
       [n for n, k in members if k == 'XM_PLAYER' and n in ('aggression', 'loyalty', 'pride', 'greed', 'forgiveness', 'caution', 'talk', 'allies', 'enemies')]
values = bare
epochs = re.findall(r'"(\w+)"', re.search(r'k_epoch_const\[15\] = \{(.*?)\};', expr, re.S).group(1))
colors = re.findall(r'\{ "(\w+)", "', re.search(r'k_color_names\[17\]\[3\] = \{(.*?)\};', persona, re.S).group(1))   # the English names
resources = re.findall(r'"(\w+)"', re.search(r'k_resource_const\[5\] = \{(.*?)\};', expr, re.S).group(1)) + ['all']
# the language's functions: expr.c k_x_fns ({ "chance", 1, 1, 1 }: name, arguments from..to, number), k_x_script_fns
funcs = sorted(set(re.findall(r'\{ "(\w+)", -?\d+, -?\d+, \d+ \}', re.search(r'k_x_fns\[\] = \{(.*?)\};', expr, re.S).group(1))))
script_funcs = re.findall(r'\{ "(\w+)", \d \}', re.search(r'k_x_script_fns\[\] = \{(.*?)\};', expr, re.S).group(1))
script_funcs += [m.name for m in lang['game'].members if m.arity[0] >= 0]   # player(2), timer(...): the game's (using aoai.game)
commands = re.findall(r'"(\w+)"', open(os.path.join(root, 'dll', 'test', 'cmd_verbs.h'), encoding='utf-8').read())
unit_names = open(os.path.join(root, 'dll', 'game', 'unit_names.h'), encoding='utf-8').read()
unit_ids = re.findall(r'^\| \d+ \| `(\w+)` \|', open(os.path.join(root, 'docs', 'units.md'), encoding='utf-8').read(), re.M)   # the retail data's
kind_ids = re.findall(r'"(\w+)"', re.search(r'k_kind_ident\[UNIT_KINDS\] = \{(.*?)\};', unit_names, re.S).group(1))
situations = re.findall(r'\{ "(\w+)", \d+, \d+, A_\w+ \}', persona)
traits = re.findall(r'"(\w+)"', re.search(r'k_trait_keys\[T_N\] = \{(.*?)\};', persona).group(1))
decisions = re.findall(r'"(\w+)"', re.search(r'k_decide_keys\[D_N\] = \{(.*?)\};', persona).group(1))
sys_keys = re.findall(r'\{ "(\w+)", "', texts[texts.index('k_sys[] = {'):texts.index('#define N_SYS')])
tpl_keys = re.findall(r'\{ "(\w+)", "', tpl[tpl.index('k_tpl[] = {'):])
style_keys = re.findall(r'\{ "(\w+)", offsetof', settings)
assert len(colors) == 17, colors
assert len(script_funcs) >= 6 and len(commands) > 50 and len(unit_ids) > 500, (script_funcs, len(commands), len(unit_ids))
assert len(values) > 15 and len(relations) > 12 and len(epochs) == 15 and 'chance' in funcs and len(situations) >= 40 and len(traits) == 7
assert len(sys_keys) > 20 and len(tpl_keys) > 100 and len(style_keys) >= 5, (len(sys_keys), len(tpl_keys), len(style_keys))

def words(ws):
    return r'\b(?:' + '|'.join(sorted(ws, key=len, reverse=True)) + r')\b'

player = r'\b(?:me|them|enemy|lord)(?:\.lord)*'   # a player: them.lord.lord ...
# a type as written: int, player?, dict<text, int>, seq<seq<point>>, aoai.x.point (docs/scripts.md "Types")
type_inner = r'[\w.,<>? ]*'
type_re = r'[A-Za-z_][\w.]*(?:<' + type_inner + r'>)?\??'
expression = [
    {'include': '#string_verbatim'},   # @"a\path": before the plain one
    {'include': '#string'},   # strings in an expression, also inside {...}: their own {placeholders} nest
    {'include': '#string_single'},
    {'name': 'support.constant.epoch.eeaimod', 'match': r'\bepoch\.(?:' + '|'.join(epochs) + r')\b(?!\.)'},
    {'name': 'invalid.illegal.unknown-epoch.eeaimod', 'match': r'\bepoch\.[A-Za-z_][\w.]*'},
    {'name': 'support.constant.color.eeaimod', 'match': r'\bcolor\.(?:' + '|'.join(colors) + r')\b(?!\.)'},
    {'name': 'invalid.illegal.unknown-color.eeaimod', 'match': r'\bcolor\.[A-Za-z_][\w.]*'},
    {'name': 'support.constant.gender.eeaimod', 'match': r'\bgender\.(?:female|male)\b(?!\.)'},
    {'name': 'invalid.illegal.unknown-gender.eeaimod', 'match': r'\bgender\.[A-Za-z_][\w.]*'},
    {'name': 'support.constant.resource.eeaimod', 'match': r'\bresource\.(?:' + '|'.join(resources) + r')\b(?!\.)'},
    {'name': 'invalid.illegal.unknown-resource.eeaimod', 'match': r'\bresource\.[A-Za-z_][\w.]*'},
    {'name': 'support.constant.unit-type.eeaimod', 'match': r'\bunit\.(?:' + '|'.join(unit_ids) + r')\b(?!\.)'},   # docs/units.md
    {'name': 'invalid.illegal.unknown-unit-type.eeaimod', 'match': r'\bunit\.[A-Za-z_][\w.]*'},
    {'name': 'support.constant.unit-kind.eeaimod', 'match': r'\bkind\.(?:' + '|'.join(kind_ids) + r')\b(?!\.)'},   # docs/units.md
    {'name': 'invalid.illegal.unknown-unit-kind.eeaimod', 'match': r'\bkind\.[A-Za-z_][\w.]*'},
    # dict<player, int>(0), list<text>(): a type's name and its types (teal, as C#'s)
    {'match': r'\b(dict|list|seq)(<' + type_inner + r'>)(?=\s*\()',
     'captures': {'1': {'name': 'entity.name.type.eeaimod'}, '2': {'patterns': [{'include': '#type'}]}}},
    # (a: int, b: float) => ...: a function's parameters with their types
    {'match': r'(\()((?:\s*[A-Za-z_]\w*\s*:\s*' + type_re + r'\s*,)*\s*[A-Za-z_]\w*\s*:\s*' + type_re + r'\s*)(\))(?=\s*=>)',
     'captures': {'1': {'name': 'punctuation.parenthesis.eeaimod'}, '2': {'patterns': [{'include': '#typed_name'}]}, '3': {'name': 'punctuation.parenthesis.eeaimod'}}},
    {'match': r'\b(struct|interface)\s+([A-Za-z_]\w*)', 'captures': {'1': {'name': 'storage.type.eeaimod'}, '2': {'name': 'entity.name.type.eeaimod'}}},
    # the words as C# colours them (VS Code's Dark Modern): what declares blue, what steers purple
    {'name': 'keyword.control.eeaimod', 'match': r'\b(?:return|if|else|while|for|in|break|continue)\b'},
    {'name': 'storage.type.eeaimod', 'match': r'\b(?:let|struct|interface|class)\b'},
    {'name': 'storage.modifier.eeaimod', 'match': r'\b(?:ref|abstract|override|merge|const)\b'},
    {'name': 'keyword.other.eeaimod', 'match': r'\b(?:namespace|using)\b'},
    {'name': 'variable.language.this.eeaimod', 'match': r'\bthis\b'},
    {'name': 'storage.type.function.arrow.eeaimod', 'match': r'=>'},
    {'name': 'support.function.script.eeaimod', 'match': words(script_funcs) + r'(?=\s*\()'},   # scripts: wait, at, every ...
    {'name': 'support.function.command.eeaimod', 'match': words(commands) + r'(?=\s*\()'},   # scripts: the pipe's commands
    {'name': 'constant.language.script.eeaimod', 'match': r'\b(?:stop|time)\b(?![.\w(])'},
    {'name': 'support.function.eeaimod', 'match': words(funcs) + r'(?=\s*\()'},
    {'name': 'constant.language.boolean.eeaimod', 'match': r'\b(?:true|false)\b'},
    {'name': 'constant.language.null.eeaimod', 'match': r'\bnull\b'},
    {'name': 'invalid.illegal.operator.eeaimod', 'match': r'\b(?:and|or|not)\b'},   # the words: && || ! (since 2026-11-21)
    # me.kills(them): the player, the relation - also a function's parameter that is a player: by.kills(of)
    {'match': r'(?:(' + player + r'|\b[A-Za-z_]\w*)(\.))?(' + words(relations) + r')(?=\s*\()',
     'captures': {'1': {'name': 'variable.language.game-value.eeaimod'}, '2': {'name': 'punctuation.accessor.eeaimod'},
                  '3': {'name': 'support.function.relation.eeaimod'}}},
    {'name': 'variable.language.game-value.eeaimod', 'match': r'\bgame\.' + words(game_members) + r'|\bgame\b(?![.\w(])'},   # the game object
    {'name': 'invalid.illegal.unknown-member.eeaimod', 'match': r'\bgame\.[A-Za-z_]\w*'},
    {'name': 'variable.language.game-value.eeaimod', 'match': player + r'\.' + words(member_names) + r'(?![.\w(])'},
    {'name': 'invalid.illegal.unknown-member.eeaimod', 'match': player + r'\.[A-Za-z_][\w.]*'},
    {'name': 'variable.language.game-value.eeaimod', 'match': words(values) + r'(?!\.)'},
    {'name': 'constant.numeric.eeaimod', 'match': r'(?<![\w.])(?:\d+(?:\.\d+)?|\.\d+)(?:%|s\b|min\b)?'},   # 70% = 0.7, 20s, 19.5min
    {'name': 'keyword.operator.logical.eeaimod', 'match': r'&&|\|\||!(?!=)'},   # a && b, a || b, !a
    {'name': 'invalid.illegal.operator.eeaimod', 'match': r'[&|%]'},   # a single & or | is no operator; % only right after a number
    {'name': 'keyword.operator.eeaimod', 'match': r'\?\?|\.\.|<=|>=|==|!=|[-+*/<>?:]'},   # ..: a for's range
    {'name': 'punctuation.separator.comma.eeaimod', 'match': ','},
    {'name': 'punctuation.parenthesis.eeaimod', 'match': r'[()]'},
    {'name': 'variable.other.eeaimod', 'match': r'[A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*'},
]
value = [{'include': '#comment'}, {'include': '#string_verbatim'}, {'include': '#string'}, {'include': '#list'}, {'include': '#group'}, {'include': '#block'}] + expression
# a statement (a script's, a function's block): let name = value, name = value, name += value ...
assignment = {
    # override x = ...: a base's name (CLASSES); let x: player? = ...: with its type; const x = ..., override const x = ...
    'begin': r'^\s*(?:((?:let|override|const)(?:\s+const)?)\s+)?([A-Za-z_]\w*)\s*(?:(:)\s*(' + type_re + r'))?\s*([-+*/]?=)(?![=>])',
    'beginCaptures': {'1': {'patterns': [{'name': 'storage.type.eeaimod', 'match': r'\blet\b'},
                                         {'name': 'storage.modifier.eeaimod', 'match': r'\b(?:override|const)\b'}]},
                      '2': {'name': 'variable.other.assignment.eeaimod'},
                      '3': {'name': 'keyword.operator.eeaimod'}, '4': {'patterns': [{'include': '#type'}]},
                      '5': {'name': 'keyword.operator.assignment.eeaimod'}},
    'end': r'$',
    'patterns': [{'include': '#value'}],
}

def record(names, keys, key_scope):
    """names = { up to its }: its known keys, anything else an error"""
    lines = [{'include': '#comment'}]
    if keys:
        lines.append(key_line(r'(?:' + '|'.join(sorted(keys, key=len, reverse=True)) + r')', key_scope))
    lines.append(key_line(r'[\w:.-]+', 'invalid.illegal.unknown-key.eeaimod'))
    return {
        'begin': r'^\s*(?:(merge|override)\s+)?(' + names + r')\s*(=)\s*(\{)\s*(?=$|//)',   # merge lines = { (CLASSES)
        'beginCaptures': {'1': {'name': 'storage.modifier.eeaimod'},
                          '2': {'name': 'entity.name.section.eeaimod' if keys else 'invalid.illegal.unknown-record.eeaimod'},
                          '3': {'name': 'keyword.operator.assignment.eeaimod'},
                          '4': {'name': 'punctuation.definition.record.begin.eeaimod'}},
        'end': r'^\s*(\})',
        'endCaptures': {'1': {'name': 'punctuation.definition.record.end.eeaimod'}},
        'patterns': lines,
    }

# a name of the file's own with parameters: name(a, b) => ..., name(a, b) { statements }
function_def = {
    'begin': r'^\s*(?:(override)\s+)?([A-Za-z_]\w*)\s*(\()([^)]*)(\))\s*(=>|(?=\{))',
    'beginCaptures': {'1': {'name': 'storage.modifier.eeaimod'}, '2': {'name': 'entity.name.function.eeaimod'}, '3': {'name': 'punctuation.definition.parameters.begin.eeaimod'},
                      '4': {'name': 'variable.parameter.eeaimod'}, '5': {'name': 'punctuation.definition.parameters.end.eeaimod'},
                      '6': {'name': 'keyword.operator.assignment.eeaimod'}},
    'end': r'$',
    'patterns': [{'include': '#value'}],
}

# a name of the file's own worked out where it is used: name => ... (name = ... is data: the assignment below)
computed_def = {
    'begin': r'^(?:(override)\s+)?([A-Za-z_]\w*)\s*(=>)',
    'beginCaptures': {'1': {'name': 'storage.modifier.eeaimod'}, '2': {'name': 'entity.name.function.eeaimod'}, '3': {'name': 'storage.type.function.arrow.eeaimod'}},
    'end': r'$',
    'patterns': [{'include': '#value'}],
}

def key_line(key, scope):
    return {
        'begin': r'^\s*(' + key + r')\s*(=>|=(?!=))',   # key = a value read once, key => worked out each time (persona.c x_code_arrow)
        'beginCaptures': {'1': {'name': scope}, '2': {'name': 'keyword.operator.assignment.eeaimod'}},
        'end': r'$',
        'patterns': [{'include': '#value'}],
    }

grammar = {
    '$schema': 'https://raw.githubusercontent.com/martinring/tmlanguage/master/tmlanguage.json',
    'name': 'eeaimod texts',
    'scopeName': 'source.eeai',
    'comment': 'generated by scripts/build/gen_vscode_grammar.py - edit that, not this',
    'patterns': [
        {'include': '#comment'},
        {'match': r'^\s*(using)\s+(aoai\.(?:situation|game))(?=\s*(?://|$))', 'captures': {'1': {'name': 'keyword.other.eeaimod'}, '2': {'name': 'entity.name.type.eeaimod'}}},   # using aoai.situation: a class (expr.c USING A CLASS)
        {'match': r'^\s*(namespace|using)\s+([A-Za-z_][\w.]*)(?=\s*(?://|$))', 'captures': {'1': {'name': 'keyword.other.eeaimod'}, '2': {'name': 'entity.name.namespace.eeaimod'}}},   # namespace aoai.personalities, using aoai.unitkinds
        {'match': r'^\s*(?:(abstract)\s+)?(class)\s+([A-Za-z_]\w*)\s*(?:(:)\s*([A-Za-z_][\w.]*))?(?=\s*(?://|$))', 'captures': {'1': {'name': 'storage.modifier.eeaimod'}, '2': {'name': 'storage.type.class.eeaimod'}, '3': {'name': 'entity.name.type.class.eeaimod'}, '4': {'name': 'punctuation.separator.colon.eeaimod'}, '5': {'name': 'entity.name.type.eeaimod'}}},   # [abstract] class fuchs : computer
        record('personality', ['name', 'title', 'civilization', 'character', 'color', 'colour', 'farbe'] + traits, 'support.type.property-name.eeaimod'),
        record('style', style_keys, 'support.type.property-name.eeaimod'),
        record('priorities', prio_rows, 'support.type.property-name.eeaimod'),
        record('lines', situations, 'support.type.property-name.situation.eeaimod'),
        record('decide', decisions, 'support.type.property-name.eeaimod'),
        record('system', sys_keys, 'support.type.property-name.eeaimod'),
        record('prompt', tpl_keys, 'support.type.property-name.eeaimod'),
        record(r'[A-Za-z_]\w*', [], ''),
        {'name': 'invalid.illegal.section.eeaimod', 'match': r'^\[[^\]]*\]'},   # the old [sections]
        {'match': r'^\s*([A-Za-z_]\w*\s*:\s*' + type_re + r')(?=\s*(?://|$|=(?![=>])))', 'captures': {'1': {'patterns': [{'include': '#typed_name'}]}}},   # a struct's field, a personality's: x: int, mood: text = "calm"
        function_def,
        computed_def,
        assignment,   # a name of the file's own (vars), a script's statements
        {'include': '#value'},
    ],
    'repository': {
        'comment': {'patterns': [{'name': 'comment.line.eeaimod', 'match': r'//.*$'},
                                 {'name': 'invalid.illegal.comment.eeaimod', 'match': r'[;#].*$'}]},   # comments start with // only (the game's style)
        'value': {'patterns': value},
        # a type as written (type_re): its names teal, as C#'s
        'type': {'patterns': [{'name': 'entity.name.type.eeaimod', 'match': r'[A-Za-z_][\w.]*'},
                              {'name': 'punctuation.definition.typeparameters.eeaimod', 'match': r'[<>]'},
                              {'name': 'keyword.operator.optional.eeaimod', 'match': r'\?'},
                              {'name': 'punctuation.separator.comma.eeaimod', 'match': ','}]},
        # name: type (a parameter, a field)
        'typed_name': {'patterns': [{'match': r'([A-Za-z_]\w*)\s*(:)\s*(' + type_re + r')',
                                     'captures': {'1': {'name': 'variable.parameter.eeaimod'}, '2': {'name': 'punctuation.separator.colon.eeaimod'},
                                                  '3': {'patterns': [{'include': '#type'}]}}},
                                    {'name': 'punctuation.separator.comma.eeaimod', 'match': ','}]},
        # "text {placeholder or expression} \n"
        'string': {
            'begin': '"',
            'beginCaptures': {'0': {'name': 'punctuation.definition.string.begin.eeaimod'}},
            'end': r'"|$',
            'endCaptures': {'0': {'name': 'punctuation.definition.string.end.eeaimod'}},
            'name': 'string.quoted.double.eeaimod',
            'patterns': [
                {'name': 'constant.character.escape.eeaimod', 'match': r'''\\["'\\n{}]'''},   # as the files' reader: \" \' \\ \n
                {'name': 'invalid.illegal.unknown-escape.eeaimod', 'match': r'\\.'},
                {'include': '#placeholder'},
            ],
        },
        'placeholder': {
            'begin': r'\{',
            'beginCaptures': {'0': {'name': 'punctuation.definition.template-expression.begin.eeaimod'}},
            'end': r'\}',
            'endCaptures': {'0': {'name': 'punctuation.definition.template-expression.end.eeaimod'}},
            'contentName': 'meta.embedded.expression.eeaimod',
            # {x:%} {x:.1%} {x:.2}: the format, after a ':' right before the }
            'patterns': [{'include': '#placeholder'},
                         {'name': 'constant.other.placeholder-format.eeaimod', 'match': r':\s*(?:\.[0-6])?%?\s*(?=\})'}] + expression,
        },
        # @"folder\file": no escapes, no placeholders, "" a quote
        'string_verbatim': {
            'begin': '@"',
            'beginCaptures': {'0': {'name': 'punctuation.definition.string.begin.eeaimod'}},
            'end': r'"(?!")|$',
            'endCaptures': {'0': {'name': 'punctuation.definition.string.end.eeaimod'}},
            'name': 'string.quoted.double.verbatim.eeaimod',
            'patterns': [{'name': 'constant.character.escape.eeaimod', 'match': '""'}],
        },
        'string_single': {
            'begin': "'",
            'beginCaptures': {'0': {'name': 'punctuation.definition.string.begin.eeaimod'}},
            'end': r"'|$",
            'endCaptures': {'0': {'name': 'punctuation.definition.string.end.eeaimod'}},
            'name': 'string.quoted.single.eeaimod',
            'patterns': [
                {'name': 'constant.character.escape.eeaimod', 'match': r'''\\["'\\n{}]'''},
                {'name': 'invalid.illegal.unknown-escape.eeaimod', 'match': r'\\.'},
                {'include': '#placeholder'},
            ],
        },
        # a function's statements: (i) => { ... }
        'block': {
            'begin': r'\{',
            'beginCaptures': {'0': {'name': 'punctuation.definition.block.begin.eeaimod'}},
            'end': r'\}',
            'endCaptures': {'0': {'name': 'punctuation.definition.block.end.eeaimod'}},
            'patterns': [assignment, {'include': '#value'}],
        },
        # [ "a", allied ? "b", ] and ( ... ) - over several lines
        'list': {
            'begin': r'\[',
            'beginCaptures': {'0': {'name': 'punctuation.definition.list.begin.eeaimod'}},
            'end': r'\]',
            'endCaptures': {'0': {'name': 'punctuation.definition.list.end.eeaimod'}},
            'patterns': [{'include': '#value'}],
        },
        'group': {
            'begin': r'\(',
            'beginCaptures': {'0': {'name': 'punctuation.parenthesis.eeaimod'}},
            'end': r'\)',
            'endCaptures': {'0': {'name': 'punctuation.parenthesis.eeaimod'}},
            'patterns': [{'include': '#value'}],
        },
    },
}
out = os.path.join(root, 'extensions', 'eeaimod-texts', 'syntaxes', 'eeai.tmLanguage.json')
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, 'w', encoding='utf-8', newline='\n') as f:
    json.dump(grammar, f, indent=2)
    f.write('\n')
print('%s: %d values, %d epochs, %d functions, %d situations, %d system keys, %d prompt keys, %d style keys' % (
    out, len(values), len(epochs), len(funcs), len(situations), len(sys_keys), len(tpl_keys), len(style_keys)))
