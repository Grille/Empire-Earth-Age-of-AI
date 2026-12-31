"""scripts/test/screen_fight.sh's games: the price of what is left of each army and of the archers with their horse screen
it met (2360 each), over seeds and rounds (mean, standard error of the difference).
usage: screen_fight.py <run name>"""
import glob
import re
import statistics as st
import sys

import logs

MIX = ["", "bowmen", "slingers", "horsemen", "macemen", "spearmen", "bow+horse", "bow+mace", "horse+mace",
       "bronze cav", "catapult+mace", "stone thr+mace"]
got = {}
files = glob.glob(f"local/work/autotest_*_{sys.argv[1]}_g*.csv*")
for f in files:
    for line in logs.open_log(f):
        m = re.search(r"ping fight (\d+) (\d+): P2 (\d+) P1 (\d+) s (\d+)", line)
        if m:
            got.setdefault(int(m[2]), []).append((int(m[3]), int(m[4]), int(m[5])))
print(f"{len(files)} games")
for m, v in sorted(got.items(), key=lambda x: -st.mean(a - b for a, b, _ in x[1])):
    d = [a - b for a, b, _ in v]
    se = st.stdev(d) / len(d) ** 0.5 if len(d) > 1 else 0
    print(f"  {MIX[m]:14} own left {st.mean(a for a, _, _ in v):5.0f}  theirs {st.mean(b for _, b, _ in v):5.0f}  "
          f"difference {st.mean(d):+6.0f} ({se:.0f})  won {sum(x > 0 for x in d)}/{len(d)}  {st.mean(s for _, _, s in v):3.0f} s")
