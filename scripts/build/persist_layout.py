# Layout hashes of the blocks dll/persist.c saves into .ageofai files -> dll/persist_layout.h (run by build.sh).
# A block is one global variable (persist.c k_blocks); its layout is the text of its definition plus the definitions
# of the structs it names (recursively), comments and spacing left out, hashed (FNV-1a). A struct changed to the same
# size (fields reordered, int <-> float) changes the hash: a save's block of the old layout is then not loaded.
# A variable block of one type's entries (persist.c k_var_types: tag, type) is hashed by the type's typedef and the typedefs
# it holds (not those it points to), with the macros of their sizes.
# usage: python scripts/build/persist_layout.py [--check | --show]
#   --check: exit 1 if dll/persist_layout.h is not up to date; --show: print what each hash is made of
import glob, os, re, sys

here = os.path.dirname(os.path.abspath(__file__))
dll = os.path.join(here, '..', '..', 'dll')
BS = chr(92)

def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    return re.sub(r'//[^\n]*', ' ', s)

def statements(s):
    # file-scope statements: to the ';' at brace depth 0, or to a '}' back at depth 0 with nothing after it on its
    # line (a function body); preprocessor lines left out
    out, i, n = [], 0, len(s)
    while i < n:
        while i < n and s[i] in ' \t\r\n':
            i += 1
        if i >= n:
            break
        if s[i] == '#':
            j = s.find('\n', i)
            while j > 0 and s[j - 1] == BS:
                j = s.find('\n', j + 1)
            i = n if j < 0 else j + 1
            continue
        a, depth, j = i, 0, i
        while j < n:
            c = s[j]
            if c == '"' or c == "'":
                k = j + 1
                while k < n and s[k] != c:
                    k += 2 if s[k] == BS else 1
                j = k + 1
                continue
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    e = s.find('\n', j)
                    if e < 0 or not s[j + 1:e].strip():
                        j += 1
                        break
            elif c == ';' and depth == 0:
                j += 1
                break
            j += 1
        out.append(' '.join(s[a:j].split()))
        i = j
    return out

stmts = []
src = {}
for fn in sorted(glob.glob(os.path.join(dll, '**', '*.c'), recursive=True)):
    src[os.path.basename(fn)] = strip_comments(open(fn, 'rb').read().decode('latin-1'))
    stmts += statements(src[os.path.basename(fn)])

def outside_braces(t):
    o, depth = [], 0
    for c in t:
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
        elif depth == 0:
            o.append(c)
    return ''.join(o)

def definition(var):
    # a variable definition: starts with internal, no function (no '(' before its first '{' / its name), names var
    pat = re.compile(r'\b%s\b' % re.escape(var))
    found = [t for t in stmts if t.startswith('internal ') and t.endswith(';') and pat.search(outside_braces(t))
             and '(' not in outside_braces(t).split(var)[0]]
    if len(found) != 1:
        raise SystemExit('persist_layout: %d definitions of %s' % (len(found), var))
    return found[0]

def struct_def(name):
    pat = re.compile(r'^(internal )?struct %s \{' % re.escape(name))
    found = [t for t in stmts if pat.match(t)]
    return found[0] if found else ''

alltext = '\n'.join(src[k] for k in sorted(src))
def macro(name):   # the value of #define NAME (array sizes: two swapped sizes keep the total)
    m = re.search(r'^\s*#define\s+%s\s+([^\n]*)' % re.escape(name), alltext, flags=re.M)
    return ' '.join(m.group(1).split()) if m else None

def typedef_def(name):   # typedef struct { ... } name;
    pat = re.compile(r'^(internal )?typedef struct (\w+ )?\{.*\} %s;$' % re.escape(name))
    found = [t for t in stmts if pat.match(t)]
    if len(found) != 1:
        raise SystemExit('persist_layout: %d definitions of the type %s' % (len(found), name))
    return found[0]

TYPEDEFS = set(m.group(1) for t in stmts for m in [re.match(r'^(?:internal )?typedef struct (?:\w+ )?\{.*\} (\w+);$', t)] if m)

def layout(var, first=None):
    seen, todo, parts = set(), [first or definition(var)], []
    while todo:
        t = todo.pop(0)
        parts.append(t)
        for n in re.findall(r'\bstruct (\w+)', t):
            if n not in seen:
                seen.add(n)
                b = struct_def(n)
                if b and b not in parts and b not in todo:
                    todo.append(b)
        # a typedef'd struct it holds (not one it points to: a pointer's bytes are not its target's)
        for n in (re.findall(r"\b(\w+) (?!\*)\w", t) if first is not None else []):
            if n in TYPEDEFS and n not in seen:
                seen.add(n)
                b = typedef_def(n)
                if b not in parts and b not in todo:
                    todo.append(b)
    names, todo = set(), re.findall(r'\b[A-Z][A-Z0-9_]+\b', '\n'.join(parts))
    while todo:   # with the macros their values name
        m = todo.pop()
        if m in names or macro(m) is None:
            continue
        names.add(m)
        todo += re.findall(r'\b[A-Z][A-Z0-9_]+\b', macro(m))
    parts += ['%s=%s' % (m, macro(m)) for m in sorted(names)]
    # the game's objects typed (game/api/types.h: ee_unit * ...) are the same pointers the blocks held as uint8_t * before -
    # the same bytes, the same hash: a save of before the typing still loads them; likewise internal (base/lang.h) is
    # the static the definitions were written with before
    text = re.sub(r'^internal ', 'static ', '\n'.join(parts), flags=re.M)
    return re.sub(r'\bee_\w+ \*', 'uint8_t *', text)

def fnv(s):
    h = 0x811C9DC5
    for b in s.encode('latin-1'):
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h

# EARLIER ERAS OF THE PLAYERS' NUMBER: a table by player is sized PLAYER_SLOTS (dll/base/players.h), and a save made
# while it was another size holds its blocks in that size. For each era the block's old type is made again (the
# definition with PLAYER_SLOTS the era's number; what holds no player table the same type as now, by typeof) and a
# copy element by element into the new one (players.h: the entries a smaller table had; the rest keep their reset
# values) - dll/persist.c reads a block of an era's hash and size through it. An era: (its slots, literal) - literal
# when the definitions wrote the number itself (the saves before PLAYER_SLOTS: 16, the numbers 0 .. 15), else they
# wrote PLAYER_SLOTS as now and only its value was another (the same hash, another size). A change of PLAYERS_MAX
# adds the old PLAYER_SLOTS here: (17, False) for the saves of 16 players.
ERAS = [(16, True)]
SLOTS = 'PLAYER_SLOTS'
# A field widened with the players in a block's definition (a set of them by bits: uint16_t held 0 .. 15) - its text
# then, so the literal era's hash is the old one and its old type the narrower one: copied value by value
WIDENED = {
    'g_contact': [('player_set hit[', 'uint16_t hit[')],   # ai/contact.c: who killed whose since the last look
}

def tokens(s):
    return re.findall(r'[A-Za-z_]\w*|\d\w*|->|\.\.\.|[^\sA-Za-z_\d]', s)

class P:   # a definition's declarations: [(type, [(stars, name, [dim texts])])], a type ('plain', text) or ('struct', tag, fields | None)
    def __init__(self, t):
        self.t, self.i = t, 0
    def peek(self, k=0):
        return self.t[self.i + k] if self.i + k < len(self.t) else ''
    def take(self, want=None):
        v = self.peek()
        if want is not None and v != want:
            raise SystemExit('persist_layout: expected %r at %r' % (want, ' '.join(self.t[self.i:self.i + 12])))
        self.i += 1
        return v
    def until(self, stops):   # a balanced run of tokens up to one of stops at depth 0
        out, depth = [], 0
        while True:
            v = self.peek()
            if not v:
                raise SystemExit('persist_layout: unbalanced %r' % ' '.join(self.t))
            if depth == 0 and v in stops:
                return ' '.join(out)
            depth += v in '([{'
            depth -= v in ')]}'
            out.append(self.take())
    def type_(self):
        while self.peek() in ('static', 'internal', 'const', 'volatile'):
            self.take()
        if self.peek() == 'struct':
            self.take()
            tag = self.take() if self.peek() != '{' else None
            if self.peek() != '{':
                return ('struct', tag, None)
            self.take('{')
            fields = []
            while self.peek() != '}':
                fields.append(self.decl())
            self.take('}')
            return ('struct', tag, fields)
        words = []
        while not (words and (self.peek() == '*' or self.peek(1) in ('[', ',', ';', '=', ')'))):
            words.append(self.take())
        return ('plain', ' '.join(words))
    def decl(self):
        ty, ds = self.type_(), []
        while True:
            stars = 0
            while self.peek() == '*':
                self.take()
                stars += 1
            name, dims = self.take(), []
            while self.peek() == '[':
                self.take('[')
                dims.append(self.until([']']))
                self.take(']')
            if self.peek() == '=':
                self.take()
                self.until([',', ';'])
            ds.append((stars, name, dims))
            if self.take() == ';':
                return (ty, ds)

def expand(e):   # a size's text with the macros it names put in (a size SLOTS through a macro: the macro's value)
    for _ in range(8):
        n = re.sub(r'\b[A-Z][A-Z0-9_]+\b', lambda m: '(%s)' % macro(m.group(0)) if m.group(0) != SLOTS and macro(m.group(0)) else m.group(0), e)
        if n == e:
            break
        e = n
    return e

def is_slots(d):
    return SLOTS in expand(d)

def resolve(ty):   # a struct named without its body: its definition's
    if ty[0] == 'struct' and ty[2] is None:
        b = struct_def(ty[1])
        if b:
            return P(tokens(b)).type_()
    return ty

def players_in(ty):
    ty = resolve(ty)
    return ty[0] == 'struct' and any(players_in(ft) or any(s == 0 and any(map(is_slots, dims)) for s, _, dims in fds) for ft, fds in ty[2])

def old_dim(d, slots):
    return '(%s)' % expand(d).replace(SLOTS, str(slots)) if is_slots(d) else d

def widened(ty, oty):   # a plain type the era had another of (WIDENED)
    return oty is not None and ty[0] == 'plain' and oty[0] == 'plain' and ty[1] != oty[1]

def fields(ty, oty):   # a struct's fields now and in the era, side by side: (type, era's type, stars, name, dims)
    ty = resolve(ty)
    oty = resolve(oty) if oty is not None else None
    olds = [(oft, od) for oft, ofds in oty[2] for od in ofds] if oty is not None else []
    out = [(ft, d) for ft, fds in ty[2] for d in fds]
    if olds and [d[1] for _, d in olds] != [d[1] for _, d in out]:
        raise SystemExit('persist_layout: WIDENED changed more than a field\'s type')
    return [(ft, olds[k][0] if olds else None, s, name, dims) for k, (ft, (s, name, dims)) in enumerate(out)]

def changed(ty, oty):
    if widened(ty, oty):
        return True
    ty = resolve(ty)
    return ty[0] == 'struct' and any(changed(ft, oft) for ft, oft, _, _, _ in fields(ty, oty)) if oty is not None else False

def old_type(ty, oty, expr, slots):   # the C type of an element of type ty in the era, expr one of it now
    if widened(ty, oty):
        return oty[1]
    ty = resolve(ty)
    if not players_in(ty) and not changed(ty, oty):
        return 'typeof(%s)' % expr
    out = []
    for ft, oft, s, name, dims in fields(ty, oty):
        fe = '(%s).%s' % (expr, name)
        if s or not (players_in(ft) or changed(ft, oft) or any(map(is_slots, dims))):
            out.append('typeof(%s) %s;' % (fe, name))
        else:
            out.append('%s %s%s;' % (old_type(ft, oft, fe + '[0]' * len(dims), slots), name, ''.join('[%s]' % old_dim(d, slots) for d in dims)))
    return 'struct { %s }' % ' '.join(out)

def copy_code(o, n, ty, oty, dims, stars, depth, out):   # the era's o into the new n, an element at a time where sizes differ
    if stars or not (players_in(ty) or changed(ty, oty) or any(map(is_slots, dims))):
        out.append('memcpy(&%s, &%s, sizeof %s);' % (n, o, n))
    elif dims:
        i = 'i%d' % depth
        out.append('for (size_t %s = 0; %s < sizeof %s / sizeof %s[0] && %s < sizeof %s / sizeof %s[0]; %s++) {' % (i, i, o, o, i, n, n, i))
        copy_code('%s[%s]' % (o, i), '%s[%s]' % (n, i), ty, oty, dims[1:], 0, depth + 1, out)
        out.append('}')
    elif widened(ty, oty):
        out.append('%s = %s;' % (n, o))
    else:
        for ft, oft, s, name, fdims in fields(ty, oty):
            copy_code('%s.%s' % (o, name), '%s.%s' % (n, name), ft, oft, fdims, s, depth, out)

def eras_code(tags):
    out, rows = [], []
    for t in tags:
        text = layout(t)
        if SLOTS not in text and not any(SLOTS in (macro(m) or '') for m in re.findall(r'\b[A-Z][A-Z0-9_]+\b', text)):
            continue
        ty, ds = P(tokens(definition(t))).decl()
        stars, name, dims = next(d for d in ds if d[1] == t)
        for slots, literal in ERAS:
            oty, otext = None, text
            if literal:   # the definitions as they were written: the number itself, its macros' lines alike
                d = definition(t)
                for now, then in WIDENED.get(t, []):
                    if now not in d:
                        raise SystemExit('persist_layout: WIDENED %r is not in %s' % (now, t))
                    d, otext = d.replace(now, then), otext.replace(now, then)
                oty = P(tokens(d)).decl()[0] if t in WIDENED else None
                h = fnv(otext.replace(SLOTS, str(slots)))
            else:
                h = fnv(text)
            fn = 'persist_era%d_%s' % (slots, t)
            out.append('typedef %s %s_t%s;' % (old_type(ty, oty, t + '[0]' * len(dims), slots) if not stars else 'typeof(%s)' % t,
                                               fn, ''.join('[%s]' % old_dim(d, slots) for d in dims) if not stars else ''))
            body = []
            copy_code('(*o)', t, ty, oty, dims, stars, 0, body)
            out.append('internal void %s(const uint8_t *p) {' % fn)
            out.append('    %s_t *o = malloc(sizeof *o);' % fn)
            out.append('    if (!o) return;')
            out.append('    memcpy(o, p, sizeof *o);')
            depth = 1
            for b in body:
                depth -= b == '}'
                out.append('    ' * depth + b)
                depth += b.endswith('{')
            out.append('    free(o);')
            out.append('}')
            rows.append('    { "%s", %d, 0x%08XU, sizeof(%s_t), %s },' % (t, slots, h, fn, fn))
    head = ['', '// EARLIER ERAS OF THE PLAYERS\' NUMBER (persist_layout.py ERAS): a block saved while PLAYER_SLOTS was another',
            '// number - its type then, and its copy into the table now (the entries it had; the rest keep their reset values)']
    return head + out + ['internal const struct { const char *tag; int slots; uint32_t hash; uint32_t size; void (*load)(const uint8_t *p); } k_layout_era[] = {'] + \
        (rows or ['    { "", 0, 0, 0, NULL },']) + ['};']

per = src['persist.c']
blk = per[per.index('k_blocks[] = {'):]
blk = '\n'.join(l for l in blk[:blk.index('};')].split('\n') if not l.lstrip().startswith('#'))
tags = re.findall(r'\bB\((\w+)\)', blk)
# the variable blocks of one type's entries (k_var_types: tag, type) - hashed by the type's typedef
vt = per[per.index('k_var_types[] = {'):]
vtypes = re.findall(r'\{\s*"(\w+)",\s*"(\w+)"\s*\}', vt[:vt.index('};')])
if '--show' in sys.argv:
    for t in tags:
        print('== %s %08X' % (t, fnv(layout(t))))
        print(layout(t))
    for t, ty in vtypes:
        print('== %s (%s) %08X' % (t, ty, fnv(layout(None, typedef_def(ty)))))
        print(layout(None, typedef_def(ty)))
    sys.exit(0)
lines = ['// generated by scripts/build/persist_layout.py (build.sh): the layout hash of each block dll/persist.c saves',
         'internal const struct { const char *tag; uint32_t hash; } k_layout[] = {']
for t in tags:
    lines.append('    { "%s", 0x%08XU },' % (t, fnv(layout(t))))
for t, ty in vtypes:
    lines.append('    { "%s", 0x%08XU },   // (its entries: %s)' % (t, fnv(layout(None, typedef_def(ty))), ty))
lines.append('};')
lines += eras_code(tags)
out = '\n'.join(lines) + '\n'
path = os.path.join(dll, 'persist_layout.h')
old = open(path, 'rb').read().decode('latin-1') if os.path.exists(path) else ''
if '--check' in sys.argv:
    sys.exit(0 if old == out else 1)
if old != out:
    open(path, 'wb').write(out.encode('latin-1'))
    print('persist_layout.h: %d blocks' % len(tags))
