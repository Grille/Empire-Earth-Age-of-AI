"""scripts/test/mixed_fight.sh's games: the price of what is left of P2's army less what is left of the attackers', per
fight, each value of the key against the base's, paired by seed and fight (mean, standard error).
usage: mixed_fight.py <run name> <base value> <value> ..."""
import glob
import re
import statistics as st
import sys

import logs

MIX = ["", "bow+horse", "bow+mace", "bow+spear"]
FOE = ["", "mace", "horse", "bow+horse", "horse+mace", "bow"]


def read(name, v):
    out = {}
    for f in glob.glob(f"local/work/autotest_*_{name}_v{v}_g*.csv*"):
        g = int(re.search(r"_g(\d+)\.csv", f)[1])
        for line in logs.open_log(f):
            m = re.search(r"ping fight (\d) (\d): P2 (\d+) bows \d+ P1 (\d+) s \d+", line)
            if m:
                out[g, int(m[1]), int(m[2])] = (int(m[3]), int(m[4]))
    return out


def mean(d):
    return f"{st.mean(d):+6.0f} ({st.stdev(d) / len(d) ** 0.5:.0f})" if len(d) > 1 else f"{d[0]:+6.0f}"


name, base = sys.argv[1:3]
a = read(name, base)
for v in sys.argv[3:]:
    b = read(name, v)
    keys = [k for k in a if k in b]
    if not keys:
        print(f"{v} against {base}: no fights")
        continue
    diff = {k: b[k][0] - b[k][1] - a[k][0] + a[k][1] for k in keys}
    seeds = sorted({k[0] for k in keys})
    print(f"{v} against {base}, {len(seeds)} seeds: own left less the attackers' left | {base}: own, theirs")
    for m in range(1, 4):
        for f in range(1, 6):
            k = [x for x in keys if x[1:] == (m, f)]
            if k:
                print(f"  {MIX[m]:9} v {FOE[f]:10} {mean([diff[x] for x in k]):13} | {st.mean(a[x][0] for x in k):.0f} {st.mean(a[x][1] for x in k):.0f}")
    print("  all, a fight:", mean([st.mean(diff[k] for k in keys if k[0] == g) for g in seeds]))
