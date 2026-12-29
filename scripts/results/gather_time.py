# gather_time.py first|all <logs>: "# gather:" lines (dll/test/ecolog.c GATHERERS' TIME) - per game humans against computer players (first: only the first window after a load), then pooled by resource
import sys, re, gzip, glob, collections
mode = sys.argv[1]; files = [f for a in sys.argv[2:] for f in glob.glob(a)]
R = ["food", "wood", "stone", "gold", "iron"]
pool = collections.defaultdict(lambda: collections.Counter())
for f in files:
    rows = []; first = None
    for l in gzip.open(f, "rt", errors="replace"):
        m = re.match(r"# gather: P(\d+) (\w+) at ([\d.]+) min: (\w+) (.*)", l)
        if not m: continue
        t = float(m[3]); first = first if first is not None else t
        if mode == "first" and t > first: continue
        rows.append((int(m[1]), m[2], t, m[4], {k: float(v) for k, v in (x.split("=") for x in m[5].split())}))
    tag = re.search(r"_(\S+?)\.csv", f); print("==", tag[1] if tag else f, "first window ends at", first)
    for who in ("human", "computer"):
        for r in R:
            c = collections.Counter()
            for p, w, t, res, d in rows:
                if w != who or res != r or d["n"] < 1: continue
                for k in ("dug", "brought", "work", "out", "trip", "back", "wait", "held", "load", "dist", "rate"): c[k] += d[k] * d["n"]
                c["n"] += d["n"]; c["epoch"] += d["epoch"] * d["n"]; c["rows"] += 1
            if not c["n"]: continue
            pool[(who, r)] += c
            n = c["n"]
            print(f"  {who:8} {r:5} n={n/c['rows']:5.1f}x{c['rows']:<3} brought={c['brought']/n:5.1f} dug={c['dug']/n:5.1f} rate={c['rate']/n:5.1f} | work={c['work']/n:3.0f} out={c['out']/n:3.0f} trip={c['trip']/n:3.0f} back={c['back']/n:3.0f} wait={c['wait']/n:3.0f} held={c['held']/n:3.0f} | load={c['load']/n:4.1f} dist={c['dist']/n:4.1f} ep={c['epoch']/n:.1f}")
print("== all, weighted by gatherers")
for r in R:
    for who in ("human", "computer"):
        c = pool.get((who, r)); 
        if not c: continue
        n = c["n"]
        print(f"  {r:5} {who:8} n={n:6.0f} brought={c['brought']/n:5.1f} dug={c['dug']/n:5.1f} rate={c['rate']/n:5.1f} | work={c['work']/n:3.0f} out={c['out']/n:3.0f} trip={c['trip']/n:3.0f} back={c['back']/n:3.0f} wait={c['wait']/n:3.0f} held={c['held']/n:3.0f} | load={c['load']/n:4.1f} dist={c['dist']/n:4.1f} ep={c['epoch']/n:.1f}")

sent = collections.defaultdict(lambda: [0, 0.0])
for f in files:
    first = None
    for l in gzip.open(f, "rt", errors="replace"):
        m = re.match(r"# gather sent: P(\d+) (\w+) at ([\d.]+) min: (\w+) sent=(\d+) tiles=\S+ (.*)", l)
        if not m: continue
        first = first if first is not None else float(m[3])
        if mode == "first" and float(m[3]) > first: continue
        for x in m[6].split():
            k, v = x.split("="); a, b = v.split("/"); e = sent[(m[4], m[2], k)]; e[0] += int(a); e[1] += int(a) * float(b)
print("== sent to a site: count / mean tiles")
for r in ["fish"] + R:
    for who in ("human", "computer"):
        t = [(k, sent.get((r, who, k), (0, 0))) for k in ("alive", "gone", "other", "fresh")]
        if any(v[0] for _, v in t): print(f"  {r:5} {who:8} " + " ".join(f"{k}={v[0]}/{v[1]/max(v[0],1):.0f}" for k, v in t))
