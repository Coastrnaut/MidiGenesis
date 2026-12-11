"""b103: independent at-cap estimand (d*) check, pilot band and m2 counter (13.R12, B1).

Written fresh; it shares no code with b98/stats_r8.py. Run: python -I dstar_r12.py > dstar_r12_output.txt
Standard library only. Seeds: 20261210 (d* grid), 20261211 (pilot band).

Model (Gaussian copula, unlike b98's mean-preserving lognormal split):
  per pair, outcome latents (Z_T, Z_P) are bivariate normal with correlation r (r high = concordant arms,
  few discordant pairs). Uncapped success Q0_a = [Z_a < z(p_a)].
  Cost of the song's full workflow (C = 1 unit): log X_a = log(m_a) + s * (rho_a * Z_a + sqrt(1 - rho_a^2) * e_a),
  e_a independent N(0,1). rho_a > 0: failing songs cost more; rho_a < 0: successful songs cost more.
  The song stops on the ceiling when X_a > 1, and a stopped song scores Q = 0.
  d   = p_T - p_P (nominal, uncapped);  d* = P(Q_T = 1) - P(Q_P = 1) at the cap (the assigned-workflow estimand).
Exact identity checked on every row: d* - d = L_P - L_T with L_a = P(Q0_a = 1, X_a > 1) in [0, c_a],
so |d* - d| <= max(c_T, c_P), c_a = the arm's cap-stop share.
"""
import math
import random
from statistics import NormalDist

N01 = NormalDist()


def scenario(rng, n, pT, pP, r, rhoT, rhoP, mT, mP, s=0.55):
    zT, zP = N01.inv_cdf(pT), N01.inv_cdf(pP)
    sr = math.sqrt(1 - r * r)
    qT = qP = q0T = q0P = cT = cP = lT = lP = f = g = 0
    for _ in range(n):
        a = rng.gauss(0, 1)
        b = r * a + sr * rng.gauss(0, 1)
        xT = mT * math.exp(s * (rhoT * a + math.sqrt(1 - rhoT * rhoT) * rng.gauss(0, 1)))
        xP = mP * math.exp(s * (rhoP * b + math.sqrt(1 - rhoP * rhoP) * rng.gauss(0, 1)))
        s0T, s0P = a < zT, b < zP
        capT, capP = xT > 1.0, xP > 1.0
        sT, sP = s0T and not capT, s0P and not capP
        q0T += s0T; q0P += s0P; qT += sT; qP += sP; cT += capT; cP += capP
        lT += s0T and capT; lP += s0P and capP
        f += sT and not sP; g += sP and not sT
    d = pT - pP
    dstar = (qT - qP) / n
    ident = abs((dstar - d) - ((lP - lT) / n + ((q0T - q0P) / n - d)))
    return d, dstar, cT / n, cP / n, f / n, g / n, ident


def dstar_grid():
    rng = random.Random(20261210)
    n = 60000
    print(f"1. D* GRID  n={n} pairs per row, seed 20261210, s=0.55 (cost CV about 0.6), C = 1")
    print("   pT   pP   r    rhoT  rhoP  mT   mP  |  d     d*      d*-d   | capT  capP | f*    g*    | G1ok G3flag | ident")
    rows = []
    for pT, pP in ((0.50, 0.40), (0.45, 0.45)):
        for r in (0.0, 0.5, 0.8):
            for rhoT, rhoP in ((0.0, 0.0), (0.6, 0.6), (-0.6, -0.6), (0.6, -0.6), (-0.6, 0.6)):
                for mT, mP in ((0.40, 0.30), (0.50, 0.40), (0.80, 0.60), (1.00, 0.70)):
                    d, ds, cT, cP, f, g, ident = scenario(rng, n, pT, pP, r, rhoT, rhoP, mT, mP)
                    g1 = cT <= 0.10 and cP <= 0.10
                    g3 = cT > 0.20 or cP > 0.20 or abs(cT - cP) > 0.10
                    rows.append((d, ds, cT, cP, g1, g3))
                    print(f"   {pT:.2f} {pP:.2f} {r:.1f} {rhoT:+.1f} {rhoP:+.1f} {mT:.2f} {mP:.2f} | {d:+.2f} {ds:+.4f} {ds-d:+.4f} |"
                          f" {cT:.3f} {cP:.3f} | {f:.3f} {g:.3f} | {int(g1)}    {int(g3)}      | {ident:.1e}")
    print("\n   Summary by guard class:")
    for lab, test in (("all rows", lambda x: True), ("G1 both arms <= 0.10", lambda x: x[4]),
                      ("G1 fails, G3 not flagged", lambda x: not x[4] and not x[5]), ("G3 flagged", lambda x: x[5])):
        sel = [x for x in rows if test(x)]
        if not sel:
            print(f"   {lab}: none"); continue
        dev = [x[1] - x[0] for x in sel]
        bound_ok = all(abs(x[1] - x[0]) <= max(x[2], x[3]) + 0.01 for x in sel)
        print(f"   {lab}: rows {len(sel)}, d*-d min {min(dev):+.4f} max {max(dev):+.4f}, |d*-d| <= max cap share (+0.01 MC): {bound_ok}")


def pilot_band():
    rng = random.Random(20261211)
    reps = 20000
    print(f"\n2. PILOT BAND 2..14 of 16 qualified (8 pairs), reps={reps}, seed 20261211; arms equal p, latent corr r")
    print("   p     r    | P(in band) | exact binomial (r=0)")
    for p in (0.05, 0.10, 0.20, 0.50, 0.80, 0.90, 0.95):
        exact = sum(math.comb(16, k) * p ** k * (1 - p) ** (16 - k) for k in range(2, 15))
        for r in (0.0, 0.5, 0.8):
            z = N01.inv_cdf(p); sr = math.sqrt(1 - r * r); hit = 0
            for _ in range(reps):
                k = 0
                for _ in range(8):
                    a = rng.gauss(0, 1); b = r * a + sr * rng.gauss(0, 1)
                    k += (a < z) + (b < z)
                hit += 2 <= k <= 14
            print(f"   {p:.2f} {r:.1f}  | {hit/reps:.3f}      | {exact:.3f}")


def m2_counter():
    E = 300_000_000
    print("\n3. m2 COUNTER: unused fundable pairs = floor(E/(2U)) - n_G, n_G = min(150, 10 floor(E/(20U))), E = 300,000,000")
    worst = (-1, 0)
    for U in range(1_000_001, 2_500_001):  # n_G < 150 region up to the 60-pair step
        nG = min(150, 10 * (E // (20 * U)))
        unused = E // (2 * U) - nG
        if unused > worst[0]:
            worst = (unused, U)
    U = worst[1]
    print(f"   max unused pairs = {worst[0]} (first at U = {U:,}: fundable {E // (2 * U)}, n_G {min(150, 10 * (E // (20 * U)))})")
    for U in (1_363_637, 1_500_000, 1_666_666, 1_666_667):
        nG = min(150, 10 * (E // (20 * U)))
        print(f"   U = {U:>9,}: fundable pairs {E // (2 * U)}, n_G {nG}, unused {E // (2 * U) - nG}")
    print("   general: floor(10y) - 10 floor(y) takes every value 0..9 (y = E/(20U)), so the bound is 9, not 8.")


def pilot_reserve():
    print("\n4. PILOT RESERVE 16U <= 40,000,000 micro-USD")
    for floor_n, U in ((150, 1_000_000), (120, 1_250_000), (100, 1_500_000), (90, 1_666_666), (60, 2_500_000)):
        print(f"   floor {floor_n}: U <= {U:,} -> 16U = {16 * U:,} (unspent remainder of 40,000,000: {40_000_000 - 16 * U:,})")
    print(f"   16U <= 40,000,000 iff U <= {40_000_000 // 16:,}")


def dispatch_counts():
    print("\n5. DISPATCH BOUND 16 windows x 3 attempts x N")
    for N in (3, 4):
        print(f"   N = {N}: max requests per song {16 * 3 * N}; rho at 1 micro per request = {16 * 3 * N} micro-USD")


if __name__ == "__main__":
    dstar_grid()
    pilot_band()
    m2_counter()
    pilot_reserve()
    dispatch_counts()
