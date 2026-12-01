"""The sweep's steps between neighbouring positions, by door and band (dry), from results2-LABEL.md.
python -I sweepsteps.py LABEL [LABEL ...]"""
import sys, re, os
D = os.path.dirname(os.path.abspath(__file__))
for lab in sys.argv[1:]:
    rows = {}
    for line in open(os.path.join(D, f"results2-{lab}.md"), encoding="utf-8"):
        m = re.match(r"\| (planks|iron) \| (-?[\d.]+) \| (-?[\d.]+) \| (-?[\d.]+) \| (-?[\d.]+) \|", line)
        if m: rows.setdefault(m.group(1), []).append((float(m.group(2)), [float(m.group(i)) for i in (3, 4, 5)]))
    print(f"== {lab}")
    for door, r in rows.items():
        r.sort()
        worst = [(0, 0)] * 3
        for (a, ga), (b, gb) in zip(r, r[1:]):
            for k in range(3):
                d = abs(gb[k] - ga[k])
                if d > worst[k][0]: worst[k] = (d, (a + b) / 2)
        print(door, "worst step low/mid/high:", " / ".join(f"{d:.1f} at {x:+.3f}" for d, x in worst))
        print("   ", " ".join(f"{x:+.3f}:{g[0]:.1f}/{g[1]:.1f}/{g[2]:.1f}" for x, g in r if 0.25 <= x <= 1.25))
