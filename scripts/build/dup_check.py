"""Basic things live in one place (run by build.sh: a violation fails the build).

The player 2026-12-05: "i tough we alredy had rules that basic stuff like this lives in one common place?" - the
layers (layers.py) keep a part from reaching up, but nothing kept a file from writing its own copy of what a lower
part has or should have: a building's footprint taken round its position in one file and read off the tiles in
another put fields "under" a Capitol 195 times in one game; 53 walks of a player's units stopped at three different
counts. Three rules:

- COPIES: no function whose body is another file's (comments and spacing aside, its parameters by position): the
  one goes where both may use it - base/ for what knows no game, game/ (game/api/ for the game's objects) for what does.
- BASICS: outside game/api/, none of these written by hand - each has its one function there:
    the map's tile table indexed       map_tile_at(x, y)                          (game/api/map.c)
    a building's finished flag          unit_is_built(u)                           (game/api/unit.c)
    the building classes tested (a set   class_is_building(c), class_is_structure(c) (game/api/unit_type.c)
    of them: one alone is that class)
    a player's unit list walked         FOR_PLAYER_UNITS(u, pl)                    (game/api/player.c)
    a unit alive (hp above 0)           unit_alive(u)                              (game/api/unit.c)
    a unit on the map (not aboard)      unit_on_map(u)                             (game/api/unit.c)
    a unit's owner's index              unit_owner_index(u) (-1 none)              (game/api/player.c)
    the player on this PC               local_player()                             (game/api/game.c)
    a player's base point set           build_mgr_has_base(bm)                     (game/api/ai_managers.c)
    a unit's type id                    unit_type_id(u) (-1 none)                  (game/api/unit_type.c)
  A line that must do it itself (the map generator's own map before the game has it, a hot loop over a whole row
  that keeps its row) says why in a comment `// BASIC: <why>`.
- LISTS (the player 2026-12-20): in ai/, no list filled up to a bare number (`if (n < 64) seen[n++] = u;`) - what
  doesn't fit is left out unnoticed, and in long games it was: list_add(seen, n, u) grows (base/list.h). Where the
  number is right (the 64 nearest, a record a save holds, a log's) the line says why: `// LIMIT: <why>`. A named
  limit has its reason at its #define.

    python scripts/build/dup_check.py [--all]     the check (exit 1 on a violation; --all lists every one, not 40)
"""
import collections, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DLL = os.path.join(ROOT, 'dll')

ARG = r'[^()]*(?:\([^()]*\)[^()]*)*'   # a call's argument, one level of parentheses in it
BASICS = [
    (re.compile(r'\bmap_get_tiles\s*\('), 'the tile table indexed by hand: map_tile_at(x, y)'),
    (re.compile(r'\bunit_get_finished\s*\('), 'a finished flag read by hand: unit_is_built(u)'),
    (re.compile(r'\bCLS_BUILDING\b.*\bCLS_FORTRESS\b|\bCLS_FORTRESS\b.*\bCLS_BUILDING\b'), 'the building classes tested by hand: class_is_building / class_is_structure'),
    (re.compile(r'\bplayer_get_units\s*\('), 'a player\'s units walked by hand: FOR_PLAYER_UNITS(u, pl)'),
    (re.compile(r'\bunit_get_hp\s*\(' + ARG + r'\)\s*(?:>|<=)\s*0(?![\w.])'), 'a unit alive tested by hand: unit_alive(u)'),
    (re.compile(r'\bunit_get_x\s*\(' + ARG + r'\)\s*(?:>=\s*0|<\s*0|[!=]=\s*-10000)(?![\w.])'), 'a unit on the map tested by hand: unit_on_map(u)'),
    (re.compile(r'\bplayer_get_index\s*\(\s*unit_get_owner\s*\('), 'a unit\'s owner\'s index read by hand: unit_owner_index(u)'),
    (re.compile(r'\blocal_player_index\s*\(\s*\)\s*\]'), 'the local player looked up by hand: local_player()'),
    (re.compile(r'\bbuild_mgr_get_base_x\s*\(' + ARG + r'\)\s*[!=]=\s*-10000'), 'a base point tested by hand: build_mgr_has_base(bm)'),
    (re.compile(r'\bunit_type_get_id\s*\(\s*unit_get_type_data\s*\('), 'a unit\'s type id read by hand: unit_type_id(u)'),
]
CAP = re.compile(r'([A-Za-z_][\w.>\-]*)\s*(?:<|>=|==)\s*\d+\b(?!\s*\*)')   # n < 64, n >= 64 ...
HDR = re.compile(r'^internal\s+(?:inline\s+)?[\w\s\*]+?\b(\w+)\s*\(([^)]*)\)\s*\{(.*)$')


def sources():
    for dp, dn, fn in os.walk(DLL):
        rel = os.path.relpath(dp, DLL).replace(os.sep, '/')
        if rel.endswith('gen') or rel.startswith('game/api'):
            continue
        for f in sorted(fn):
            if f.endswith(('.c', '.h')):
                yield (rel + '/' + f if rel != '.' else f), os.path.join(dp, f)


def all_sources():
    for dp, dn, fn in os.walk(DLL):
        rel = os.path.relpath(dp, DLL).replace(os.sep, '/')
        if rel.endswith('gen'):
            continue
        for f in sorted(fn):
            if f.endswith(('.c', '.h')):
                yield (rel + '/' + f if rel != '.' else f), os.path.join(dp, f)


def read(p):
    return open(p, 'rb').read().decode('latin-1').splitlines()


def params_of(args):
    out = []
    for a in args.split(','):
        a = a.strip()
        m = re.search(r'(\w+)\s*(?:\[[^\]]*\])?$', a) if a and a != 'void' else None
        if m:
            out.append(m.group(1))
    return out


def copies():
    groups = collections.defaultdict(list)
    for rel, p in all_sources():
        lines = read(p)
        i = 0
        while i < len(lines):
            m = HDR.match(lines[i])
            if not m:
                i += 1
                continue
            name, args, rest = m.groups()
            body, depth, j = [rest], rest.count('{') - rest.count('}') + 1, i
            while depth > 0 and j + 1 < len(lines):
                j += 1
                body.append(lines[j])
                depth += lines[j].count('{') - lines[j].count('}')
            t = re.sub(r'\s+', ' ', '\n'.join(re.sub(r'//.*', '', b) for b in body)).strip()
            for k, q in enumerate(params_of(args)):
                t = re.sub(r'\b%s\b' % re.escape(q), 'P%d' % k, t)
            types = ','.join(re.sub(r'\b\w+\s*(\[[^\]]*\])?$', '', a.strip()) for a in args.split(','))
            if len(t) >= 40:
                groups[types + '|' + t].append((rel, i + 1, name))
            i = j + 1
    out = []
    for g in groups.values():
        if len({x[0] for x in g}) > 1:
            out.append('a copy: ' + ', '.join('dll/%s:%d %s' % x for x in g))
    return sorted(out)


def basics():
    out = []
    for rel, p in sources():
        for n, line in enumerate(read(p), 1):
            code = re.sub(r'//.*', '', line)
            if '// BASIC:' in line:
                continue
            for rx, what in BASICS:
                if rx.search(code):
                    out.append('dll/%s:%d: %s' % (rel, n, what))
    return out


def lists():
    out = []
    for rel, p in sources():
        if not rel.startswith('ai/'):
            continue
        for n, line in enumerate(read(p), 1):
            if 'LIMIT:' in line:
                continue
            code = re.sub(r'//.*', '', line)
            for m in CAP.finditer(code):
                if re.search(r'\[\s*%s\s*\+\+\s*\]' % re.escape(m.group(1)), code):
                    out.append('dll/%s:%d: a list that stops at a number: list_add (base/list.h), or // LIMIT: <why>' % (rel, n))
                    break
    return out


def main():
    found = copies() + basics() + lists()
    if not found:
        return 0
    show = found if '--all' in sys.argv else found[:40]
    for f in show:
        print(f)
    if len(show) < len(found):
        print('... and %d more (--all)' % (len(found) - len(show)))
    print('dup_check: %d - basic things live in one place (scripts/build/dup_check.py)' % len(found))
    return 1


if __name__ == '__main__':
    sys.exit(main())
