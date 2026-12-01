import itertools, time
import enclosure_v3 as E
P = E.build_parts()
names = list(P.keys())
bb = {n: P[n]["m"].bounding_box() for n in names}
def bb_near(a, b, pad=0.5):
    A, B = bb[a], bb[b]
    return all(A[i] - pad <= B[i + 3] and B[i] - pad <= A[i + 3] for i in range(3))
t0 = time.time()
rows = []
for a, b in itertools.combinations(names, 2):
    if not bb_near(a, b):
        continue
    ov = (P[a]["m"] ^ P[b]["m"]).volume()
    gap = P[a]["m"].min_gap(P[b]["m"], 1.0)
    if ov > 0.01 or gap < 0.15:
        rows.append((a, b, ov, gap))
for a, b, ov, gap in sorted(rows, key=lambda r: -r[2]):
    print(f"{a:20s} {b:20s} overlap={ov:9.3f} gap={gap:5.2f}")
print("time", round(time.time() - t0, 1))
