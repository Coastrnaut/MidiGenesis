"""b85r6 parts 7-8: Newcombe paired intervals and money feasibility (outcome-blind; assumed parameters only).

Run: python -I stats_r6.py [reps]   Standard library only. Seeds: 20261210 (interval grid), 20261211 (money).
Nothing here reads a run, a result or a log; every input is a stated assumption.
"""
import math, random, sys
from statistics import NormalDist

Z95 = 1.959964
Z90 = 1.644854


def wilson(x, n, z):
    p = x / n
    c = z * z
    mid = (2 * x + c) / (2 * (n + c))
    half = z * math.sqrt(c + 4 * x * (1 - p)) / (2 * (n + c))
    return mid - half, mid + half


def newcombe(e, f, g, h, z=Z95, method=10):
    """Paired difference p1 - p2, p1 = (e+f)/n (T qualified), p2 = (e+g)/n (P+ qualified). Rulings §36."""
    n = e + f + g + h
    p1, p2 = (e + f) / n, (e + g) / n
    l1, u1 = wilson(e + f, n, z)
    l2, u2 = wilson(e + g, n, z)
    prod = (e + f) * (g + h) * (e + g) * (f + h)
    if prod == 0:
        phi = 0.0
    else:
        num = e * h - f * g
        if method == 10 and e * h > f * g:
            num = max(e * h - f * g - n / 2, 0.0)
        phi = num / math.sqrt(prod)
    d = p1 - p2
    lo = d - math.sqrt(max(0.0, (p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2))
    hi = d + math.sqrt(max(0.0, (u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2))
    return lo, hi


def goldens():
    rows = [((20, 12, 2, 16), Z95), ((35, 14, 0, 1), Z95), ((1, 98, 0, 1), Z95), ((27, 0, 0, 27), Z95),
            ((54, 0, 0, 0), Z95), ((0, 30, 0, 0), Z95), ((2, 97, 1, 0), Z95), ((20, 12, 2, 16), Z90)]
    print("GOLDENS (method 10 | method 8)")
    for r, z in rows:
        a, b = newcombe(*r, z=z, method=10)
        c, d = newcombe(*r, z=z, method=8)
        print(f"  {r} z={z}: m10 {a:.6f} {b:.6f} | m8 {c:.6f} {d:.6f}")
    a, b = newcombe(20, 12, 2, 16)
    assert (round(a, 6), round(b, 6)) == (0.056156, 0.329207), (a, b)
    c, d = newcombe(20, 12, 2, 16, method=8)
    assert (round(c, 6), round(d, 6)) == (0.061805, 0.324162), (c, d)
    print("  first golden reproduced (m10 0.056156..0.329207, m8 0.061805..0.324162)")


def grid(reps):
    rng = random.Random(20261210)
    print(f"\nGRID reps={reps} seed=20261210; cells both=(1-D)/2, T-only=(D+d)/2, P+only=(D-d)/2, neither=(1-D)/2")
    print("n,D,delta,m10_mean_hw,m10_median_hw,m10_P(L>0),m10_P(U<0),m8_mean_hw,m8_P(L>0),normal_hw")
    out = []
    for n in (60, 90, 100, 120, 150):
        for D in (0.1, 0.2, 0.3, 0.4):
            for dl in (0.0, 0.05, 0.10, 0.15, 0.20):
                if dl > D + 1e-12:
                    continue
                w = [(1 - D) / 2, (D + dl) / 2, (D - dl) / 2, (1 - D) / 2]
                cum = [w[0], w[0] + w[1], w[0] + w[1] + w[2], 1.0]
                hw10 = []; pos10 = neg10 = 0; hw8 = []; pos8 = 0
                for _ in range(reps):
                    draws = rng.choices(range(4), cum_weights=cum, k=n)
                    c = [0, 0, 0, 0]
                    for x in draws:
                        c[x] += 1
                    lo, hi = newcombe(*c, method=10)
                    hw10.append((hi - lo) / 2); pos10 += lo > 0; neg10 += hi < 0
                    lo8, hi8 = newcombe(*c, method=8)
                    hw8.append((hi8 - lo8) / 2); pos8 += lo8 > 0
                hw10.sort()
                normal = Z95 * math.sqrt((D - dl * dl) / n)
                row = (n, D, dl, sum(hw10) / reps, hw10[reps // 2], pos10 / reps, neg10 / reps, sum(hw8) / reps, pos8 / reps, normal)
                out.append(row)
                print("%d,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f" % row)
    return out


def lognormal_params(mean, cv):
    s2 = math.log(1 + cv * cv)
    return math.log(mean) - s2 / 2, math.sqrt(s2)


def money(reps):
    rng = random.Random(20261211)
    E = 300.0
    scen = {  # per-song mean booked USD (P+, T); assumed planning values, not F16 measurements
        "b47-low": (0.795, 1.480), "b47-mid": (1.325, 2.466), "b47-high": (2.650, 4.932),
        "aisong-like": (0.56, 0.81),
    }
    print(f"\nMONEY reps={reps} seed=20261211; E=300; song cost lognormal(mean, CV) censored at C; "
          "pair k starts only if E - spent >= 2C (whole-pair reservation, no contingency)")
    print("scenario,CV,C,n_guar,P(T capped),P(P+ capped),n_E(true means),P(complete n_E),mean pairs done|target n_E,n95")
    for name, (mP, mT) in scen.items():
        for cv in (0.5, 1.0):
            pP = lognormal_params(mP, cv); pT = lognormal_params(mT, cv)
            for C in (1.0, 1.25, 1.5, 2.0, 2.5, 3.0, 5.0, 10.0):
                n_guar = min(150, 10 * math.floor(E / (20 * C) + 1e-9))
                n_E = min(150, 10 * math.floor(E / (10 * (mP + mT)) + 1e-9))
                capT = capP = 0
                done_at = []  # pairs completed when target is 150 (records spend path)
                comp = {}
                for _ in range(reps):
                    spent = 0.0; k = 0
                    while k < 150 and E - spent >= 2 * C - 1e-12:
                        a = min(C, rng.lognormvariate(*pP)); b = min(C, rng.lognormvariate(*pT))
                        capP += a >= C; capT += b >= C
                        spent += a + b; k += 1
                    done_at.append(k)
                # with target t the study completes t pairs iff the uncapped-target run reached >= t pairs
                songs = sum(done_at)
                pc = lambda t: sum(1 for k in done_at if k >= t) / reps
                n95 = 0
                for t in range(10, 151, 10):
                    if pc(t) >= 0.95:
                        n95 = t
                mean_done = sum(min(k, n_E) for k in done_at) / reps
                print(f"{name},{cv},{C},{n_guar},{capT / songs:.3f},{capP / songs:.3f},{n_E},"
                      f"{pc(n_E) if n_E else float('nan'):.3f},{mean_done:.1f},{n95}")


if __name__ == "__main__":
    reps = int(sys.argv[1]) if len(sys.argv) > 1 else 5000
    goldens()
    grid(reps)
    money(4000)
