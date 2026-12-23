# What became of the shots (`aim shots 1`, dll/engine/aim.c): the hits by shooter and by what the target did as it was
# shot at - stood, walked on the flat, downhill or uphill (over 1 step in 20 of its way to the aim) - and how far it was
# from the aim as the shot came down.
# usage: aim_shots.py <autotest_*.csv.gz> ...
import collections, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from logs import open_log

def point(t): return tuple(map(float, t.split(',')))

rows = collections.defaultdict(list)
for path in sys.argv[1:]:
    with open_log(path) as f:
        for line in f:
            if '# shot: ' not in line: continue
            w = line.split('# shot: ')[1].split()
            s = {w[i]: w[i + 1] for i in range(2, len(w) - 1, 2)}
            if s['alive'] != '1': continue
            to, now, aim = point(s['to']), point(s['now']), point(s['aim'])
            way = math.hypot(aim[0] - to[0], aim[1] - to[1])
            climb = (float(s['gaim']) - to[2]) / way if way > 0.01 else 0
            did = 'stood' if float(s['v']) <= 0.01 else 'uphill' if climb > 0.05 else 'downhill' if climb < -0.05 else 'flat'
            off = math.hypot(now[0] - aim[0], now[1] - aim[1])
            for who in ('all', w[0]): rows[who, did].append((w[-1], off))
for (who, did), v in sorted(rows.items()):
    n = len(v)
    print('shooter %-4s target %-8s %6d shots: hit %5.1f%%, another %4.1f%%, the ground %5.1f%%; target %.2f tiles off the aim'
          % (who, did, n, *(100 * sum(x[0] == k for x in v) / n for k in ('HIT', 'other', 'ground')), sum(x[1] for x in v) / n))
