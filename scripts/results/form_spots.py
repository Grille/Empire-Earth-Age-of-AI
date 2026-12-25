"""A formation's spots as laid out (tests/probes/form_houses.eeai; the player, 2026-12-26: moved off a building they
"could be packed tighter", and "should never end up before the direction drag arrow"): from a run's first
`fmove march` dump (# ffmarch ... end x,y facing fx,fy / unit ... spot x y) and its `# formation:` lines -

  moved    spots the layout moved onto ground its units can enter (the log's count)
  before   spots more than FRONT tiles forward of the order's point (`-at x,y`, default the probe's 30.5,44.5), and
           how far the foremost is (most)
  apart    the spots' nearest neighbour, tiles: the least, the mean
  a tile   spots per tile of the box they take along the facing and across it
  off      units more than half a tile from their spots in the run's last dump (the march over)

usage: python scripts/results/form_spots.py <log.csv.gz> ... [-at x,y]
"""
import sys, gzip, re

FRONT = 0.05


def read(path):
    spots, facing, moved, dump, off = [], None, 0, None, {}
    with gzip.open(path, 'rt', errors='replace') as f:
        for line in f:
            if line.startswith('# formation:') and 'spots lay off the ground' in line:
                moved = int(line.split()[2])
            if not line.startswith('# ffmarch'): continue
            m = re.match(r'# ffmarch (\d+): .* at (\d+) ms;.* facing (-?[\d.]+),(-?[\d.]+);', line)
            if m:
                if dump is None:
                    dump = m.group(2)
                    facing = (float(m.group(3)), float(m.group(4)))
                last = m.group(2)
                continue
            m = re.search(r' unit ([0-9a-f]+) at (-?[\d.]+) (-?[\d.]+) .* spot (-?[\d.]+) (-?[\d.]+) ', line)
            if not m or dump is None: continue
            x, y, sx, sy = (float(v) for v in m.group(2, 3, 4, 5))
            if last == dump: spots.append((sx, sy))   # the layout: the first dump's
            off[m.group(1)] = ((x - sx) ** 2 + (y - sy) ** 2) ** 0.5 if last != dump else -1.0
    return spots, facing, moved, off


def main():
    args = sys.argv[1:]
    at = (30.5, 44.5)
    if '-at' in args:
        i = args.index('-at')
        at = tuple(float(v) for v in args[i + 1].split(','))
        del args[i:i + 2]
    print('%-44s %5s %5s %6s %6s %12s %11s %9s %5s' % ('run', 'spots', 'moved', 'before', 'most', 'apart: least', 'mean', 'a tile', 'off'))
    for path in args:
        spots, f, moved, off = read(path)
        if not spots or not f:
            print('%-44s no march dump' % path[-44:])
            continue
        fw = [(x - at[0]) * f[0] + (y - at[1]) * f[1] for x, y in spots]
        ac = [(x - at[0]) * f[1] - (y - at[1]) * f[0] for x, y in spots]
        nn = [min(((x - a) ** 2 + (y - b) ** 2) ** 0.5 for j, (a, b) in enumerate(spots) if j != i) for i, (x, y) in enumerate(spots)]
        box = (max(fw) - min(fw) + 1) * (max(ac) - min(ac) + 1)
        print('%-44s %5d %5d %6d %6.2f %12.2f %11.2f %9.2f %5s' % (path[-44:], len(spots), moved, sum(1 for v in fw if v > FRONT), max(fw), min(nn), sum(nn) / len(nn), len(spots) / box,
            '-' if any(v < 0 for v in off.values()) else str(sum(1 for v in off.values() if v > 0.5))))
    return 0


if __name__ == '__main__':
    sys.exit(main())
