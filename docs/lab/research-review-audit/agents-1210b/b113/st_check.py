"""b113 ST check of b105 part-1-design-v6.1 numeric claims.

Independent code (does not import or copy b98/stats_r8.py or b103/dstar_r12.py).
Run: python -I st_check.py > st_check_output.txt
Exact arithmetic with fractions; one Monte Carlo (G3 coupling), seed 20261210.
"""
from fractions import Fraction as F
from math import comb, ceil, floor
import random

SEED = 20261210


def pmf(n, k, p):
    return comb(n, k) * p ** k * (1 - p) ** (n - k)


def cdf(n, k, p):
    return sum(pmf(n, j, p) for j in range(0, k + 1))


def r3(x):
    return f"{float(x):.4f}"


def check(name, got, claim, tol):
    ok = abs(float(got) - float(claim)) <= tol
    print(f"  {name}: computed {float(got):.6f} claim {claim} -> {'MATCH' if ok else 'MISMATCH'}")
    return ok


results = []

print("== 1. G2(a) operating characteristic, 8 songs per arm, both arms rate p, independent ==")
print("   v6 rule: no-go iff >=2 of 8 stops in either arm; v6.1 rule: >=3 of 8")
claims = {  # p: (v6 2+, v6.1 3+, joint G1&G2a GO)
    F(5, 100): (0.111, 0.012, 0.896),
    F(10, 100): (0.339, 0.075, 0.366),
    F(15, 100): (0.568, 0.199, 0.056),
    F(25, 100): (0.865, 0.540, 0.000),
}
for p, (c2, c3, cj) in claims.items():
    ng2 = 1 - cdf(8, 1, p) ** 2
    ng3 = 1 - cdf(8, 2, p) ** 2
    g1 = cdf(40, 4, p) ** 2           # G1: <=4 of 40 per arm, both arms
    joint = g1 * (1 - ng3)
    print(f" p={float(p):.2f}: P(G1 pass)={float(g1):.6f}")
    results.append(check(f"p={float(p):.2f} v6 2+ no-go", ng2, c2, 0.0005))
    results.append(check(f"p={float(p):.2f} v6.1 3+ no-go", ng3, c3, 0.0005))
    results.append(check(f"p={float(p):.2f} joint G1 and G2(a) GO", joint, cj, 0.0005))
print("   single-arm view (only one arm at rate p, other arm 0): P(3+ of 8) =",
      {float(p): r3(1 - cdf(8, 2, p)) for p in claims})
print("   asymmetric arms, P(no-go 3+) at (0.05,0.25)=", r3(1 - cdf(8, 2, F(5, 100)) * cdf(8, 2, F(25, 100))))

print("\n== 2. Pooled band (c): qualified count in 2..14 of 16 ==")
for q in (F(1, 10), F(9, 10), F(1, 2)):
    inb = sum(pmf(16, k, q) for k in range(2, 15))
    print(f" q={float(q):.2f} homogeneous: P(in band)={float(inb):.6f}")
inb10 = sum(pmf(16, k, F(1, 10)) for k in range(2, 15))
inb50 = sum(pmf(16, k, F(1, 2)) for k in range(2, 15))
results.append(0.47 <= float(inb10) <= 0.49 and print("  q=0.10 in 0.47-0.49 -> MATCH") is None)
results.append(float(inb50) >= 0.994 and print("  q=0.50 >= 0.994 -> MATCH") is None)


def band_split(a, b):  # 8 cells at rate a (GEN), 8 at rate b (P+)
    dist = [sum(pmf(8, i, a) * pmf(8, k - i, b) for i in range(max(0, k - 8), min(8, k) + 1)) for k in range(17)]
    return sum(dist[2:15])


for a, b in ((F(5, 100), F(15, 100)), (F(0), F(2, 10)), (F(85, 100), F(95, 100))):
    print(f" split arms ({float(a):.2f},{float(b):.2f}) mean {float((a+b)/2):.2f}: P(in band)={float(band_split(a, b)):.6f}")

print("\n== 3. G3 bound |d*-d| <= max(t_GEN, t_P+) ==")
print(" Lemma: if Q*_a = Q_a*(1-S_a) pointwise (stopped run = prefix of the unstopped run, Q*=0 when stopped,")
print(" Q*=Q otherwise), then P(Q*_a=1) = P(Q_a=1) - P(Q_a=1,S_a=1), so d*-d = P(Q_P=1,S_P=1) - P(Q_G=1,S_G=1)")
print(" lies in [-t_G, t_P]; |d*-d| <= max(t_G, t_P). Same algebra holds for any stopping rule (ceiling,")
print(" deadline or both) as long as the coupling holds. Monte Carlo check on the realized sample, seed", SEED)
rng = random.Random(SEED)
worst = 0.0
for rep in range(2000):
    n = rng.choice([100, 120, 150])
    qg, qp = rng.random(), rng.random()
    sg, sp = rng.random() * 0.3, rng.random() * 0.3
    rho = rng.uniform(-1, 1)  # stop/quality dependence
    QG = [];
    QP = [];
    SG = [];
    SP = []
    for i in range(n):
        g = rng.random() < qg
        p = rng.random() < qp
        # stop prob depends on Q (e.g. long successful songs hit the cap more often)
        sgi = min(1, max(0, sg * (1 + rho * (1 if g else -1))))
        spi = min(1, max(0, sp * (1 + rho * (1 if p else -1))))
        QG.append(g); QP.append(p); SG.append(rng.random() < sgi); SP.append(rng.random() < spi)
    d = (sum(QG) - sum(QP)) / n
    ds = (sum(q and not s for q, s in zip(QG, SG)) - sum(q and not s for q, s in zip(QP, SP))) / n
    tg, tp = sum(SG) / n, sum(SP) / n
    worst = max(worst, abs(ds - d) - max(tg, tp))
print(f" 2000 samples: max(|d*-d| - max(t)) = {worst:.6f} (<= 0 means the bound held every time)")
results.append(worst <= 1e-12)

print(" Deadline counterexample (coupling broken: remaining time visible to the model or a deadline-")
print(" dependent per-request timeout). P+ unaware: Q=1 w.p. 0.60; GEN unaware: Q=1 w.p. 0.60 (d = 0).")
print(" GEN with remaining time in its fact block shortens answers: Q=1 w.p. 0.40 on unstopped songs, stops 0.02.")
tG, tP = F(2, 100), F(0)
dstar = F(40, 100) * (1 - tG) - F(60, 100)
d = F(0)
print(f"  d = {float(d):.3f}, d* = {float(dstar):.3f}, |d*-d| = {float(abs(dstar-d)):.3f}, max(t) = {float(max(tG,tP)):.3f}"
      f" -> bound {'holds' if abs(dstar-d) <= max(tG,tP) else 'FAILS'}; G3 would not fire (t<=0.10, gap 2 pts)")
print(" Misclassification counterexample: 0.15 of P+ songs have a final request in flight at the deadline;")
print(" if the harness books them as 'timeout after send' (provider-side), t_P+ = 0 while")
qa = F(70, 100)
shift = F(15, 100) * qa
print(f"  d*-d shift = 0.15*0.70 = {float(shift):.3f} > max(t)=0 -> bound FAILS unless double-halt order books deadline first")

print("\n== 4. Overspend bound and g_max ==")
X, U = 60_000_000, 1_500_000
gmax = 1 + F(X, 20 * U)
print(f" X={X} U={U}: 20U={20*U}, g_max = 1 + X/(20U) = {gmax}")
results.append(gmax == 3 and print("  g_max = 3 -> MATCH") is None)
for g in (F(2), F(3), F(31, 10)):
    total = (400_000_000 - X) + (g - 1) * 20 * U
    print(f"  g={float(g):.1f}: worst liability = (400M - X) + (g-1)*20U = {float(total):,.0f} {'<=' if total <= 400_000_000 else '>'} 400,000,000")
print("  two-block exposure (a block starts while the previous billed check is open < T_b):")
print(f"  g_max would be 1 + X/(40U) = {float(1 + F(X, 40*U)):.2f}, not 3")

print("\n== 5. n_G = min(P, 10*floor(E/(20U))), E = 300,000,000 ==")
E = 300_000_000
claims14 = {150: 1_000_000, 140: 1_071_428, 130: 1_153_846, 120: 1_250_000, 110: 1_363_636, 100: 1_500_000}


def nG(U, E=E, P=150):
    return min(P, 10 * (E // (20 * U)))


for n, u in claims14.items():
    ok = nG(u) >= n and nG(u + 1) < n
    print(f"  n_G>={n} iff U<={u}: nG({u})={nG(u)} nG({u+1})={nG(u+1)} -> {'MATCH' if ok else 'MISMATCH'}")
    results.append(ok)
ok = nG(1_666_666) == 90 and nG(1_666_667) == 80
print(f"  1,666,666 -> {nG(1_666_666)}, 1,666,667 -> {nG(1_666_667)} -> {'MATCH' if ok else 'MISMATCH'}")
results.append(ok)
print("  E_avail = 400M - 40M - X; U threshold for n_G>=100 = E_avail/200:",
      {x: (360_000_000 - x) // 200 for x in (40_000_000, 60_000_000, 80_000_000)})

print("\n== 6. Section 14.1 grid C_k = k*50,000; U_k = ceil(kappa*C_k) + rho ==")
for N, rho in ((3, 144), (4, 192)):
    for kappa in (F(1), F(5, 4), F(2)):
        out = []
        for target in (120, 100):
            Umax = max(u for n, u in claims14.items() if n == target)
            k = 0
            while ceil(kappa * (k + 1) * 50_000) + rho <= Umax:
                k += 1
            out.append(f"n_G>={target}: largest k={k} C={k*50_000} U={ceil(kappa*k*50_000)+rho}")
        print(f"  N={N} rho={rho} kappa={float(kappa)}: " + "; ".join(out))
print("  (C rule also needs C_k <= first C_k >= W and the G1 pass; W is F0b-4-owed, not checked here)")

print("\n== 7. Pilot bound ==")
ok = 40_000_000 // 16 == 2_500_000 and 16 * 1_500_000 == 24_000_000
print(f"  40,000,000/16 = {40_000_000/16:,.0f}; 16*1,500,000 = {16*1_500_000:,} -> {'MATCH' if ok else 'MISMATCH'}")
results.append(ok)

print("\n== 8. m2 bound: unused fundable pairs < 10 ==")
mx = 0
for U in range(100_000, 2_000_001, 997):
    rem = E - 20 * U * (E // (20 * U))
    mx = max(mx, rem // (2 * U))
print(f"  max over U grid of floor(remainder/(2U)) = {mx} (remainder < 20U => <= 9) -> {'MATCH' if mx == 9 else 'MISMATCH'}")
results.append(mx == 9)

print("\n== 9. Small counts ==")
for name, got, want in (("requests/song N=3 16*3*3", 16 * 3 * 3, 144), ("requests/song N=4", 16 * 3 * 4, 192),
                        ("pool 150+8+20", 150 + 8 + 20, 178), ("G1 profile p50+p90+p99", 16 + 16 + 8, 40),
                        ("paths >= p90 (p90+p99)", 16 + 8, 24)):
    print(f"  {name}: {got} vs {want} -> {'MATCH' if got == want else 'MISMATCH'}")
    results.append(got == want)

print(f"\nSUMMARY: {sum(1 for r in results if r)} of {len(results)} scripted checks match")
