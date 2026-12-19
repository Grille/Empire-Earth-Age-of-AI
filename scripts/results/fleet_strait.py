# A fleet's move through a narrow, from a run's `# fmwatch` lines (tests/probes/fleet_strait.eeai): for each order
# (`fmove go`) when its ships are in (the last time each moved), the ship-seconds below half the march's speed and
# standing while under way, the degrees each ship turned, the ship-seconds two ships' middles were nearer than 1.5 and
# 0.8 tiles (a heap), and how many ended more than a tile off their spots.
# usage: python scripts/results/fleet_strait.py [--march <tiles/s, default 0.5>] <log.csv.gz> ...
import collections, math, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logs


def leg(name, rows, march):
    if not rows:
        return
    ends, slow, stand, turn = [], 0.0, 0.0, 0.0
    for rs in rows.values():
        end = max((r[0] for r in rs if r[4] > 0.05), default=0)
        ends.append(end)
        dt = rs[1][0] - rs[0][0] if len(rs) > 1 else 0
        under = [r for r in rs if r[0] <= end]
        slow += sum(dt for r in under if r[4] < march / 2)
        stand += sum(dt for r in under if r[4] < 0.05)
        turn += sum(abs((b[3] - a[3] + 180) % 360 - 180) for a, b in zip(under, under[1:]))
    ids = list(rows)
    n = min(len(r) for r in rows.values())
    close = deep = 0
    for i in range(0, n, 10):
        for a in range(len(ids)):
            for b in range(a + 1, len(ids)):
                d = math.hypot(rows[ids[a]][i][1] - rows[ids[b]][i][1], rows[ids[a]][i][2] - rows[ids[b]][i][2])
                close += d < 1.5
                deep += d < 0.8
    step = rows[ids[0]][10][0] - rows[ids[0]][0][0] if n > 10 else 0
    off = sum(1 for rs in rows.values() if math.hypot(rs[-1][1] - rs[-1][5], rs[-1][2] - rs[-1][6]) > 1)
    print('%s: %d ships, first in %.1f s, last %.1f, mean %.1f; below half the march %.0f ship-s, standing %.0f; '
          'turned %.0f degrees a ship; two within 1.5 tiles %.0f ship-s, within 0.8 %.0f; off their spots %d'
          % (name, len(rows), min(ends), max(ends), sum(ends) / len(ends), slow, stand, turn / len(rows), close * step, deep * step, off))


def main():
    args = sys.argv[1:]
    march = 0.5
    if args[:1] == ['--march']:
        march = float(args[1])
        args = args[2:]
    for path in logs.log_paths(args):
        rows, t0, n = collections.defaultdict(list), None, 0
        for line in logs.open_log(path):
            if line.startswith('# setup: fmove go'):
                leg('%s leg %d' % (os.path.basename(path), n), rows, march)
                rows, t0, n = collections.defaultdict(list), None, n + 1
            if not line.startswith('# fmwatch'):
                continue
            p = line.split()
            t = int(p[2])
            if t0 is None:
                t0 = t
            h = p.index('home')
            rows[p[3]].append(((t - t0) / 1000.0, float(p[4]), float(p[5]), float(p[6]), float(p[7]), float(p[h + 1]), float(p[h + 2])))
        leg('%s leg %d' % (os.path.basename(path), n), rows, march)


if __name__ == '__main__':
    main()
