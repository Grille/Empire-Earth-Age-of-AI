import sys, gzip, collections
for path in sys.argv[1:]:
    rows = collections.defaultdict(list); t0 = None
    for line in gzip.open(path, 'rt', errors='replace'):
        if line.startswith('# fmwatch'):
            q = line.split(); t = int(q[2])
            if t0 is None: t0 = t
            h = q.index('home')
            rows[q[3]].append(((t - t0) / 1000.0, float(q[7]), float(q[4]), float(q[5]), float(q[h+1]), float(q[h+2])))
    def stats(v): v = sorted(v); return '%5.1f %5.1f %5.1f' % (v[0], v[len(v)//2], v[-1])
    near = []; still = []; top = []
    for rs in rows.values():
        ex, ey = rs[-1][4], rs[-1][5]
        near.append(next((r[0] for r in rs if ((r[2]-ex)**2 + (r[3]-ey)**2) ** .5 < 1.0), 99))
        mv = [r[0] for r in rs if r[1] > 0.05]
        still.append(mv[-1] if mv else -1)
        top.append(max(r[1] for r in rs))
    # how long units go on moving after they first reached their spot
    churn = sum(max(0, s - n) for s, n in zip(still, near)) / len(near)
    print('%-22s within a tile of its spot: first/half/last %s | last moved: %s | moving on after reaching: %.1f s a unit | top speeds %.2f-%.2f' % (path[-22:], stats(near), stats(still), churn, min(top), max(top)))
