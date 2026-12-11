"""b126: independent ST recomputation of the new v6.3 money figures (b105 part 1 v6.3).
Exact integer micro-USD arithmetic, stdlib only. Run: python -I st_check63.py
"""
from fractions import Fraction as F

TOTAL, PILOT, P = 400_000_000, 40_000_000, 150
rows = []  # (claim, value, ok)


def ng(U, X, r, s=8, pilot=PILOT):
    """n_G = min(P, 10 floor(E_avail / 20U)), E_avail = 400M - pilot - X - D, D = 2 s r U (F8)."""
    e = TOTAL - pilot - X - 2 * s * r * U
    return min(P, 10 * (e // (20 * U))) if e > 0 else 0


def edge(X, r, s=8):
    """Largest integer U with n_G >= 100: (360M - X) >= (200 + 2sr) U."""
    return (TOTAL - PILOT - X) // (200 + 2 * s * r)


def gmax(X, U):
    return 1 + F(X, 20 * U)


def check(claim, value, expect):
    rows.append((claim, value, value == expect))


M = 1_000_000
Us = [1_000_000, 1_100_000, 1_250_000, 1_500_000]
table = {0: [150, 130, 120, 100], 1: [140, 120, 110, 90], 2: [130, 120, 100, 80], 3: [120, 110, 90, 70]}
for r, exp in table.items():
    check(f"n_G X60 r{r} at U 1.00/1.10/1.25/1.50 = {exp}", [ng(U, 60 * M, r) for U in Us], exp)
for X, exp in ((40, [140, 120, 110, 90]), (80, [120, 110, 90, 70])):
    check(f"n_G X{X} r2 at U 1.00/1.10/1.25/1.50 = {exp}", [ng(U, X * M, 2) for U in Us], exp)

edges = {(60, 0): 1_500_000, (60, 1): 1_388_888, (60, 2): 1_293_103, (60, 3): 1_209_677,
         (40, 2): 1_379_310, (80, 2): 1_206_896}
gm = {(60, 0): "3.00", (60, 1): "3.16", (60, 2): "3.32", (60, 3): "3.48", (40, 2): "2.45", (80, 2): "4.31"}
for (X, r), e in edges.items():
    u = edge(X * M, r)
    check(f"floor edge X{X} r{r} = {e:,}", u, e)
    check(f"  n_G at edge >= 100 and at edge+1 < 100 (X{X} r{r})",
          (ng(u, X * M, r) >= 100, ng(u + 1, X * M, r) < 100), (True, True))
    g = gmax(X * M, u)
    check(f"  g_max at edge = {gm[(X, r)]}", f"{float(g):.2f}", gm[(X, r)])

# D and E_avail spot values (sec 14 table)
for U, d, ea in ((1_250_000, 40 * M, 260 * M), (1_500_000, 48 * M, 252 * M)):
    D = 2 * 8 * 2 * U
    check(f"r2 U{U}: D {d // M} USD, E_avail {ea // M} USD", (D, 360 * M - 60 * M - D), (d, ea))
check("sec 13.2 worst case 48U at U 1.50 = 72,000,000", 48 * 1_500_000, 72_000_000)
check("sec 12 pilot reserve at floor 16 x 1,293,103 = 20,689,648", 16 * 1_293_103, 20_689_648)
check("sec 13 g_max X60 at U 1,500,000 = 3", gmax(60 * M, 1_500_000), 3)
check("worst-case dev spend 32 x 1,293,103 = 41,379,296 (41.38 USD)", 32 * 1_293_103, 41_379_296)
check("no r>=1 (s8, X60) funds U 1.50", any(ng(1_500_000, 60 * M, r) >= 100 for r in (1, 2, 3)), False)
check("X60 r2 at U 1.25: n_G 120 unreachable", ng(1_250_000, 60 * M, 2) < 120, True)
u120 = (360 * M - 60 * M) // (240 + 32)  # n_G >= 120 iff E_avail >= 240U
check("claim '120 needs U <= about 1.08' (X60 r2): largest U for 120", u120, 1_080_000)
check("  n_G at U 1,100,000 (X60 r2) = 120 (table)", ng(1_100_000, 60 * M, 2), 120)

# owner options (a)-(d): (n_G at 1.50, n_G at 1.25, g_max at 1.50 or edge)
optA = (ng(1_500_000, 36 * M, 1), ng(1_250_000, 36 * M, 1), gmax(36 * M, 1_500_000))
check("(a) X36 r1: 100 / 120, g_max 2.2", optA, (100, 120, F(11, 5)))
optB = (ng(1_500_000, 48 * M, 1, s=4), ng(1_250_000, 48 * M, 1, s=4), gmax(48 * M, 1_500_000))
check("(b) s4 r1 X48: 100 / 120, g_max 2.6", optB, (100, 120, F(13, 5)))
optC = (ng(1_500_000, 52 * M, 1, pilot=16 * 1_500_000), ng(1_250_000, 52 * M, 1, pilot=16 * 1_250_000),
        f"{float(gmax(52 * M, 1_500_000)):.2f}")
check("(c) pilot 16U r1 X52: 100 / 120, g_max 2.73", optC, (100, 120, "2.73"))
check("(d) r2 X60: g_max 3.32 at edge", f"{float(gmax(60 * M, 1_293_103)):.2f}", "3.32")
for name, u, args in (("a", (324 * M) // 216, dict(X=36 * M, r=1)), ("b", (312 * M) // 208, dict(X=48 * M, r=1, s=4))):
    check(f"  ({name}) edge = 1,500,000 exactly (zero margin), edge+1 fails",
          (u, ng(u + 1, **args) < 100), (1_500_000, True))
check("  (c) edge = 348M/232 = 1,500,000 exactly, +1 fails",
      (348 * M // 232, ng(1_500_001, 52 * M, 1, pilot=16 * 1_500_001) < 100), (1_500_000, True))

# owner packet item 1 / item 4 decimals: U written to 3 decimals must still meet the floor
for X, r, txt in ((60, 2, 1.293), (40, 2, 1.379), (80, 2, 1.207), (60, 3, 1.210)):
    u = round(txt * M)
    check(f"packet 'U <= {txt}' (X{X} r{r}) is feasible at {u:,}", ng(u, X * M, r) >= 100, True)
for X, exp in ((60, (100, 80)), (40, (110, 90)), (80, (90, 70))):
    check(f"packet X{X} r2: n_G at 1.25/1.50 = {exp}", (ng(1_250_000, X * M, 2), ng(1_500_000, X * M, 2)), exp)
check("packet replaced D=0 line: X60 1.50 -> 100, 1.25 -> 120",
      (ng(1_500_000, 60 * M, 0), ng(1_250_000, 60 * M, 0)), (100, 120))

# B2 invariant with pot D (X60 r2 at the edge): caps sum to the operating cap, rounds fit D
U = 1_293_103
D = 32 * U
E = 360 * M - 60 * M - D
check("pots pilot + D + E_avail = 400M - X (operating cap)", PILOT + D + E, TOTAL - 60 * M)
check("rounds 1..r reserve 16U_dev each: 2 rounds = D exactly", 2 * 16 * U, D)
check("E_avail >= n_G x 2U at the edge (core blocks fully reservable)", E >= 100 * 2 * U, True)
# dev round exposure vs the 20U used in g_max: dev block dominates iff 16 U_dev > 20 U
u_low = (16 * U) // 20
check("dev-round exposure 16U_dev <= 20U only while U >= 0.8 U_dev (U >= 1,034,482)", u_low, 1_034_482)

bad = 0
for claim, value, ok in rows:
    bad += not ok
    print(("MATCH   " if ok else "MISMATCH"), claim, "->", value)
print(f"checks {len(rows)}, match {len(rows) - bad}, mismatch {bad}")
