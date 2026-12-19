"""The marches' standing check (the player, 2026-12-19: "a formation first move and first arrival should not be much
slower than a single unit being given the same order"): each movement probe is played twice - as it is (the group, one
order) and as its solo twin (one unit of each of its types, each given that order by itself) - and the group's times
are held against the single units':

  start  half the units of each type move within START_S of when a single one of that type does (the middle unit, not
         the first: in the game this came from the first archer moved at once and 83 stood, 0499ea6e)
  first  the first unit is in within FIRST of the slowest type's single unit (a group stays together: its riders cannot
         match a lone rider)
  last   the last unit is in within LAST of it (the part that feels sluggish - the first arrival says nothing of it)

A unit moves while its speed is above 0.05; it is in when it last moved. Read from `fmove watch`'s lines (every unit,
every step), the first order's leg only. A unit of the group that never moved, or still moves at the leg's end, fails
its case too; units ending more than a tile off their formation spot are counted, not judged - and so is how far the
units trail their places on the march (trail: tiles behind its place, the steered units' mean over the march, from
the `# ffspd` lines): the price a faster march may have, a formation strung out.

usage: python scripts/test/march_check.py [case ...] [-seeds 1,2,3] [-dlls a.dll,b.dll] [-ini k=v,k=v] [-keep]
  the cases: CASES below (a probe of tests/probes, its map); -list names them. Without -dlls the installed build
  plays (or DLL=<path>, as with run_test.py); with it each of the builds plays the groups (`installed`: the installed
  one), the first also the solo twins - a table for each and the builds side by side at the end. The exit code is
  the number of cases that fail (the last build's). The games play through the test server like any run.
  -ini: settings for every game on top of the shipped ones - the player's own where they differ (2026-12-19: his
  `improved_unit_movement=file,formation_wheel=6,formation_keep_facing=1` march another way than the defaults).
"""
import sys, os, re, glob, gzip, subprocess, time, collections, concurrent.futures

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
LAND = 'random_map=Continental,ai_count=1,seed=101,teams=ffa,start_epoch=12,ai_ignore=1'
SEA = 'random_map=Small Islands,ai_count=1,seed=1,teams=ffa,start_epoch=9,ai_ignore=1'
CASES = [   # case (its probe, unless a fourth names one), its map's ini keys or the scenario it plays, what it is
    ('army_march', LAND, '40 tiles, a corridor 4 tiles wide on the way'),
    ('march_gap', LAND, 'a wall with a gap across the way'),
    ('march_bowl', LAND, 'out of a bowl of walls: the way leads back first'),
    ('march_back', LAND, '18 tiles behind the group'),
    ('march_slant', LAND, '18 tiles at 45 degrees to the facing it ends in'),
    ('march_slant6', LAND + ',improved_unit_movement=file,formation_wheel=6', 'the same, keeping its layout on the way (formation_wheel=6)', 'march_slant'),
    ('slow_gap', LAND, 'howitzers and infantry through a gap'),
    ('form_pond', LAND, 'howitzers round a corner to a pond'),
    ('fleet_move', SEA, '16 ships between islands'),
    ('fleet_strait', 'scenario:stuckships', 'a fleet through a strait'),
]
START_S, FIRST, LAST = 1.0, 1.10, 1.25
MOVING = 0.05


def twin(lines, solo):
    """the probe up to its first order's end: the group with the watch on, or (solo) one unit of each spawned type,
    each sent by itself - without spawns the one unit nearest the order's middle. Returns the text, the minute it ends"""
    out, spots, end = [], [], None
    it = iter(lines)
    for l in it:
        if l.startswith('//') or 'fmove watch' in l or 'fmove unify' in l: continue
        m = re.match(r'spawn\((\d+), (unit\.\w+), (\d+), (\d+), (\d+)\)', l)
        if m and solo:
            spots.append((m.group(3), m.group(4)))
            out.append('spawn(%s, %s, %s, %s, 1)' % m.group(1, 2, 3, 4))
            continue
        if solo and l.startswith('hurt('): continue   # a unit taken off its tile again: not there in the twin
        m = re.match(r'cmd\("fmove go (\d+) (\d+) (\d+) (-?\d+) (\d+) (\d+)(.*)"\)', l)
        if not m:
            out.append(l)
            continue
        if solo:
            for i, (x, y) in enumerate(spots or [(m.group(2), m.group(3))]):
                out.append('cmd("fmove %s %s %s %s -1 %s %s%s")' % ('also' if i else 'go', m.group(1), x, y, m.group(5), m.group(6), m.group(7)))
        else:
            out.append(l)
        out.append('cmd("fmove watch 1")')
        for l in it:   # to the leg's end: the wait before its `fmove sum` (the samples and later orders left out)
            m = re.match(r'wait_until\(([0-9.]+)min\)', l)
            if m: end = float(m.group(1))
            if 'fmove sum' in l: break
        if end is None: raise SystemExit('no wait_until before the first fmove sum')
        out += ['wait_until(%.2fmin)' % end, 'cmd("fmove sum")', 'cmd("fmove watch 0")']
        return '\n'.join(out) + '\n', end
    raise SystemExit('no fmove go in the probe')


def read(path):
    """a run's units: id -> type, first moved, last moved (s after the order, -1 never), still moving at the end, tiles
    off its spot at the end (-1 no spot); the types' names; and how far the steered units trailed their places on the
    march, tiles on average (the `# ffspd` lines' along, a unit ahead of its place counted as in it; -1: none steered)"""
    rows, types, names, t0, t1, trail, ticks = collections.defaultdict(list), {}, {}, None, 0, 0.0, 0
    with gzip.open(path, 'rt', errors='replace') as f:
        for line in f:
            if line.startswith('# fmwatch'):
                q = line.split()
                t = int(q[2])
                if t0 is None: t0 = t
                t1 = t
                h = q.index('home')
                rows[q[3]].append((t, float(q[7]), float(q[4]), float(q[5]), float(q[h + 1]), float(q[h + 2])))
                continue
            if line.startswith('# ffspd'):
                q = line.split()
                if len(q) > 14 and q[4] == 'ff' and q[13] == 'along':
                    trail += max(float(q[14]), 0.0)
                    ticks += 1
                continue
            if 'fmove' in line:
                for m in re.finditer(r'fmove ([0-9a-f]{6}) type (\d+) ', line): types[m.group(1)] = int(m.group(2))
            if line.startswith('# setup: spawn '):
                m = re.search(r'type (\d+) \((\w+)\)', line)
                if m: names[int(m.group(1))] = m.group(2)
    units = {}
    for u, rs in rows.items():
        mv = [(r[0] - t0) / 1000.0 for r in rs if r[1] > MOVING]
        e = rs[-1]
        off = ((e[2] - e[4]) ** 2 + (e[3] - e[5]) ** 2) ** 0.5 if e[4] >= 0 else -1.0
        units[u] = (types.get(u, -1), mv[0] if mv else -1.0, mv[-1] if mv else -1.0, bool(mv) and mv[-1] > (t1 - t0) / 1000.0 - 1.0, off)
    return units, names, trail / ticks if ticks else -1.0


def mean(v): return sum(v) / len(v) if v else 0.0


def judge(name, what, solo, group, names, trail, out):
    """a case's rows and verdict into out; returns (fails, first in, half in, last in, half the units' start, the
    slowest single unit's time, the tiles its units trailed their places by)"""
    types = sorted({u[0] for r in group for u in r.values()})
    s_start = {t: mean([u[1] for r in solo for u in r.values() if u[0] == t]) for t in types}
    s_in = {t: mean([u[2] for r in solo for u in r.values() if u[0] == t]) for t in types}
    slowest = max(s_in.values())
    why, res = [], None
    for t in types + [None]:
        pick = lambda r: [u for u in r.values() if (t is None or u[0] == t) and u[1] >= 0]
        st = [sorted(u[1] for u in pick(r)) for r in group if pick(r)]
        en = [sorted(u[2] for u in pick(r)) for r in group if pick(r)]
        n = mean([len(x) for x in st])
        half, last = mean([x[len(x) // 2] for x in st]), mean([x[-1] for x in st])
        f, h, l = mean([x[0] for x in en]), mean([x[len(x) // 2] for x in en]), mean([x[-1] for x in en])
        label = 'all' if t is None else names.get(t, 'type %d' % t)
        alone = t is not None and any(u[0] == t for r in solo for u in r.values())   # the scenario's twin is one unit: one type only
        single = '%5.1f / %5.1f' % (s_start[t], s_in[t]) if alone else '      / %5.1f' % slowest if t is None else ''
        out.append('%-13s %-28s %16s  %4.0f: %6.1f / %6.1f  %8.1f / %6.1f / %6.1f' % (name if t == types[0] else '', label, single, n, half, last, f, h, l))
        if alone and half > s_start[t] + START_S: why.append('start: half the %s move after %.1f s, a single one after %.1f s' % (label, half, s_start[t]))
        if t is None:
            if f > slowest * FIRST: why.append('first in %.1f s, %+.0f%% on the slowest single unit (%.1f s)' % (f, (f / slowest - 1) * 100, slowest))
            if l > slowest * LAST: why.append('last in %.1f s, %+.0f%% on the slowest single unit (%.1f s)' % (l, (l / slowest - 1) * 100, slowest))
            res = (f, h, l, half, slowest, trail)
    never = mean([sum(1 for u in r.values() if u[1] < 0) for r in group])
    still = mean([sum(1 for u in r.values() if u[3]) for r in group])
    off = mean([sum(1 for u in r.values() if u[4] > 1.0) for r in group])
    if never: why.append('%.1f units a run never moved' % never)
    if still: why.append('%.1f units a run still moving at the end' % still)
    notes = (['%.1f units a run end more than a tile off their spots' % off] if off else []) + (['on the march its units trail their places by %.2f tiles' % trail] if trail >= 0 else [])
    out.append('%-13s %s: %s%s' % ('', what, 'FAILS - ' + '; '.join(why) if why else 'passes', ' (%s)' % '; '.join(notes) if notes else ''))
    return (bool(why),) + res


def main():
    args = sys.argv[1:]
    if '-list' in args:
        for c in CASES: print('%-14s %s' % (c[0], c[2]))
        return 0
    seeds, keep, dlls = [1, 2, 3], '-keep' in args, [os.environ.get('DLL', 'installed')]
    if '-seeds' in args:
        i = args.index('-seeds')
        seeds = [int(x) for x in args[i + 1].split(',')]
        del args[i:i + 2]
    if '-dlls' in args:
        i = args.index('-dlls')
        dlls = args[i + 1].split(',')
        del args[i:i + 2]
    extra = ''
    if '-ini' in args:
        i = args.index('-ini')
        extra = ',' + args[i + 1]
        del args[i:i + 2]
    want = [a for a in args if not a.startswith('-')]
    cases = [c for c in CASES if not want or c[0] in want]
    if len(cases) < len(want): raise SystemExit('no such case: %s (-list)' % ' '.join(w for w in want if w not in [c[0] for c in CASES]))
    stamp = time.strftime('%H%M%S')
    os.makedirs(os.path.join(ROOT, 'local', 'work', 'march_check'), exist_ok=True)
    py = os.path.join(ROOT, 'local', 'venv', 'Scripts', 'python.exe')
    jobs = []   # (case, variant, build, seed, the run's tag, its command, its environment)
    for c in cases:
        name, where = c[0], c[1]
        lines = open(os.path.join(ROOT, 'tests', 'probes', (c[3] if len(c) > 3 else name) + '.eeai'), encoding='utf-8').read().split('\n')
        for v in ('group', 'solo'):
            text, end = twin(lines, v == 'solo')
            rel = 'local/work/march_check/%s_%s.eeai' % (name, v)
            open(os.path.join(ROOT, rel), 'w', encoding='utf-8', newline='\n').write(text)
            for b in range(len(dlls) if v == 'group' else 1):
                env = dict(os.environ)
                env.pop('DLL', None)
                if dlls[b] != 'installed': env['DLL'] = dlls[b]
                for s in (seeds if not where.startswith('scenario:') else [0]):
                    tag = '_mc%s_%s_%s%d_%d' % (stamp, name, v, b, s)
                    ini = 'headless=1,turbo=1,setup=%s,quit_minutes=%.2f%s' % (rel, end + 0.15, extra)
                    cmd = [py, os.path.join(ROOT, 'scripts', 'test', 'run_test.py'), '-Quiet', '-TimeoutSec', '2400', '-Tag', tag]
                    if where.startswith('scenario:'): cmd += ['-Scenario', where[9:]]
                    else: ini = '%s,%s,game_seed=%d' % (where, ini, s)
                    jobs.append((name, v, b, s, tag, cmd + ['-IniExtra', ini], env))
    print('march_check: %d games (%d cases; the groups on %s, the solo twins on the first)' % (len(jobs), len(cases), ', '.join(dlls)), flush=True)
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get('JOBS', '12'))) as pool:
        list(pool.map(lambda j: subprocess.run(j[5], cwd=ROOT, env=j[6], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL), jobs))
    runs = collections.defaultdict(list)   # (case, variant, build) -> each run's units
    trails = collections.defaultdict(list)   # -> each run's tiles trailed
    names = {}
    for name, v, b, s, tag, _, _ in jobs:
        logs = glob.glob(os.path.join(ROOT, 'local', 'work', 'autotest_*%s.csv.gz' % tag))
        if not logs:
            print('%s %s seed %d on %s: no log (the run failed)' % (name, v, s, dlls[b]))
            continue
        units, nm, tr = read(logs[0])
        names.update(nm)
        if units and tr >= 0: trails[(name, v, b)].append(tr)
        if units: runs[(name, v, b)].append(units)
        else: print('%s %s seed %d on %s: no unit took the order (%s)' % (name, v, s, dlls[b], os.path.basename(logs[0])))
        if not keep: os.remove(logs[0])
    failed, side = 0, collections.defaultdict(dict)
    for b, dll in enumerate(dlls):
        failed = 0
        print()
        if len(dlls) > 1: print('== %s' % dll)
        print('%-13s %-28s %14s  %22s  %26s' % ('case', 'type', 'single: start/in', 'group: start half/last', 'group: in first/half/last'))
        for name, what in [(c[0], c[2]) for c in cases]:
            solo, group = runs.get((name, 'solo', 0)), runs.get((name, 'group', b))
            if not solo or not group:
                print('%-13s no result' % name)
                failed += 1
                continue
            out = []
            res = judge(name, what, solo, group, names, mean(trails[(name, 'group', b)]) if trails[(name, 'group', b)] else -1.0, out)
            print('\n'.join(out))
            failed += res[0]
            side[name][b] = res
        print()
        print('march_check: %d of %d cases pass (start: half of a type within %.0f s of a single unit; first in within %.0f%%, last in within %.0f%% of the slowest single unit)'
              % (len(cases) - failed, len(cases), START_S, (FIRST - 1) * 100, (LAST - 1) * 100))
    if len(dlls) > 1:   # side by side: a line a case, a column a build
        print()
        print('%-13s %8s  %s' % ('case', 'single', '  '.join('%-41s' % os.path.basename(d)[:41] for d in dlls)))
        print('%-13s %8s  %s' % ('', '', '  '.join('%-41s' % 'start   first    half    last  trail' for d in dlls)))
        for name in [c[0] for c in cases]:
            if not side[name]: continue
            cols = ['%5.1f  %6.1f  %6.1f  %6.1f  %5.2f %s' % (r[4], r[1], r[2], r[3], r[6], 'FAIL' if r[0] else 'ok  ') if r else '%-41s' % '-' for r in (side[name].get(b) for b in range(len(dlls)))]
            print('%-13s %8.1f  %s' % (name, next(iter(side[name].values()))[5], '  '.join(cols)))
    return failed


if __name__ == '__main__':
    sys.exit(main())
