"""b98 part 2: independent statistics for design draft v5 (outcome-blind; every input is a stated assumption).

Run: python -I stats_r8.py [reps]   Standard library only. Default reps 2000.
Seeds: 20261212 (grid, coverage, asymmetric concordance), 20261213 (extension options A/B/C),
       20261214 (pilot band). Nothing here reads a run, a result, a log or a cost record.
Written independently of b85r6/stats_r6.py (no import); the goldens are Newcombe 1998, Stat Med 17:2635-2650,
Table III pp. 2641-2642 (as transcribed in agents-1210b/b11), methods 8 and 10.
"""
import math, random, sys

Z95 = 1.959964


def wilson(x, n, z=Z95):
    if n == 0:
        return 0.0, 1.0
    p = x / n
    den = 1 + z * z / n
    mid = (p + z * z / (2 * n)) / den
    half = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / den
    return mid - half, mid + half


def newcombe(e, f, g, h, method=10, z=Z95):
    """Difference theta = (f - g)/n; e both +, f first only, g second only, h both -."""
    n = e + f + g + h
    p1, p2 = (e + f) / n, (e + g) / n
    l1, u1 = wilson(e + f, n, z)
    l2, u2 = wilson(e + g, n, z)
    den = (e + f) * (g + h) * (e + g) * (f + h)
    if den == 0:
        phi = 0.0
    else:
        num = e * h - f * g
        if method == 10 and e * h > f * g:
            num = max(e * h - f * g - n / 2.0, 0.0)
        phi = num / math.sqrt(den)
    dl1, du1, dl2, du2 = p1 - l1, u1 - p1, p2 - l2, u2 - p2
    t = p1 - p2
    lo = t - math.sqrt(max(0.0, dl1 * dl1 - 2 * phi * dl1 * du2 + du2 * du2))
    hi = t + math.sqrt(max(0.0, du1 * du1 - 2 * phi * du1 * dl2 + dl2 * dl2))
    return max(-1.0, lo), min(1.0, hi)


def mcnemar_exact(f, g):
    """Two-sided exact (conditional binomial) McNemar p-value: 2 x min tail, capped at 1."""
    m = f + g
    if m == 0:
        return 1.0
    k = min(f, g)
    tail = sum(math.comb(m, i) for i in range(k + 1)) / 2.0 ** m
    return min(1.0, 2 * tail)


# Table III rows: (e,f,g,h), printed m8 (lo,hi), printed m10 (lo,hi). (1,97,1,1) m10 lower 0.8736 is a print slip (b11).
TABLE_III = [
    ((36, 12, 2, 0), (0.0569, 0.3404), (0.0569, 0.3404)),
    ((20, 12, 2, 16), (0.0618, 0.3242), (0.0562, 0.3292)),
    ((18, 12, 2, 18), (0.0618, 0.3239), (0.0562, 0.3290)),
    ((36, 14, 0, 0), (0.1528, 0.4167), (0.1528, 0.4167)),
    ((35, 14, 0, 1), (0.1573, 0.4149), (0.1461, 0.4175)),
    ((18, 14, 0, 18), (0.1504, 0.3910), (0.1441, 0.3963)),
    ((2, 97, 1, 0), (0.8721, 0.9854), (0.8721, 0.9854)),
    ((1, 97, 1, 1), (0.8737, 0.9850), (0.8736, 0.9850)),
    ((0, 29, 1, 0), (0.6666, 0.9882), (0.6666, 0.9882)),
    ((2, 98, 0, 0), (0.9178, 0.9945), (0.9178, 0.9945)),
    ((1, 98, 0, 1), (0.9174, 0.9916), (0.9171, 0.9916)),
    ((0, 30, 0, 0), (0.8395, 1.0), (0.8395, 1.0)),
    ((54, 0, 0, 0), (-0.0664, 0.0664), (-0.0664, 0.0664)),
    ((53, 0, 0, 1), (-0.0640, 0.0640), (-0.0729, 0.0729)),
    ((30, 0, 0, 24), (-0.0074, 0.0074), (-0.0358, 0.0358)),
    ((29, 0, 0, 25), (-0.0049, 0.0049), (-0.0354, 0.0354)),
    ((28, 0, 0, 26), (-0.0025, 0.0025), (-0.0352, 0.0352)),
    ((27, 0, 0, 27), (0.0, 0.0), (-0.0351, 0.0351)),
]


def goldens():
    print("1. GOLDENS: Newcombe 1998 Table III, 95%, four printed digits")
    ok8 = ok10 = 0
    for cells, m8, m10 in TABLE_III:
        a = newcombe(*cells, method=8)
        b = newcombe(*cells, method=10)
        r8 = (round(a[0], 4) == m8[0] or abs(a[0] - m8[0]) < 6e-5) and abs(a[1] - m8[1]) < 6e-5
        r10 = abs(b[0] - m10[0]) < 6e-5 and abs(b[1] - m10[1]) < 6e-5
        ok8 += r8; ok10 += r10
        p = mcnemar_exact(cells[1], cells[2])
        print(f"  {cells}: m8 {a[0]:.6f} {a[1]:.6f} {'ok' if r8 else 'DIFF'} | m10 {b[0]:.6f} {b[1]:.6f} "
              f"{'ok' if r10 else 'DIFF'} | exact McNemar p {p:.4f}")
    print(f"  method 8 rows matched {ok8}/18; method 10 rows matched {ok10}/18 (expected 17: (1,97,1,1) print slip)")
    a = newcombe(20, 12, 2, 16)
    assert (round(a[0], 6), round(a[1], 6)) == (0.056156, 0.329207)


def cells_draw(rng, n, pb, pt, pp):
    e = f = g = 0
    for _ in range(n):
        u = rng.random()
        if u < pb: e += 1
        elif u < pb + pt: f += 1
        elif u < pb + pt + pp: g += 1
    return e, f, g, n - e - f - g


def grid(reps):
    rng = random.Random(20261212)
    print(f"\n2. GRID reps={reps} seed=20261212. Symmetric concordance: both = neither = (1-D)/2; T-only=(D+d)/2,"
          " P+-only=(D-d)/2.")
    print("   n D d | m10 mean hw, P(L>0), P(U<0), coverage | m8 mean hw, coverage | exact McNemar P(p<.05) |"
          " P(CI inside (-.10,.10)) | normal hw 1.96*sqrt((D-d^2)/n)")
    for D in (0.10, 0.20, 0.30, 0.40, 0.50):
        for d in (0.0, 0.05, 0.10, 0.15, 0.20):
            if d > D:
                continue
            for n in (60, 90, 100, 120, 150):
                pb = (1 - D) / 2; pt = (D + d) / 2; pp = (D - d) / 2
                hw10 = lp = up = cov10 = hw8 = cov8 = mc = inside = 0.0
                for _ in range(reps):
                    e, f, g, h = cells_draw(rng, n, pb, pt, pp)
                    lo, hi = newcombe(e, f, g, h, 10)
                    lo8, hi8 = newcombe(e, f, g, h, 8)
                    hw10 += (hi - lo) / 2; hw8 += (hi8 - lo8) / 2
                    lp += lo > 0; up += hi < 0
                    cov10 += lo <= d <= hi; cov8 += lo8 <= d <= hi8
                    mc += mcnemar_exact(f, g) < 0.05
                    inside += (lo > -0.10 and hi < 0.10)
                nh = 1.96 * math.sqrt((D - d * d) / n)
                print(f"   {n:3d} {D:.2f} {d:.2f} | {hw10/reps:.3f} {lp/reps:.3f} {up/reps:.3f} {cov10/reps:.3f} |"
                      f" {hw8/reps:.3f} {cov8/reps:.3f} | {mc/reps:.3f} | {inside/reps:.3f} | {nh:.3f}")


def edge_cases(reps):
    rng = random.Random(20261212 + 1)
    print("\n3. ZERO AND EXTREME DISCORDANCE (fixed tables, then coverage at small D)")
    for cells in ((50, 0, 0, 50), (100, 0, 0, 0), (0, 0, 0, 100), (0, 100, 0, 0), (0, 50, 50, 0), (40, 10, 0, 50),
                  (0, 60, 0, 0), (30, 0, 0, 30), (59, 1, 0, 0), (0, 1, 0, 59)):
        a = newcombe(*cells, method=10); b = newcombe(*cells, method=8)
        print(f"   {cells}: m10 {a[0]:+.4f} {a[1]:+.4f} | m8 {b[0]:+.4f} {b[1]:+.4f} | McNemar p "
              f"{mcnemar_exact(cells[1], cells[2]):.4f}")
    print("   coverage at small D (both=neither):  n D d | m10 cov | m8 cov | share of tables with f=g=0")
    for n in (60, 100, 150):
        for D, d in ((0.01, 0.0), (0.02, 0.0), (0.05, 0.0), (0.05, 0.05), (0.02, 0.02)):
            c10 = c8 = z = 0
            for _ in range(reps):
                e, f, g, h = cells_draw(rng, n, (1 - D) / 2, (D + d) / 2, (D - d) / 2)
                lo, hi = newcombe(e, f, g, h, 10); lo8, hi8 = newcombe(e, f, g, h, 8)
                c10 += lo <= d <= hi; c8 += lo8 <= d <= hi8; z += (f + g == 0)
            print(f"   {n:3d} {D:.2f} {d:.2f} | {c10/reps:.3f} | {c8/reps:.3f} | {z/reps:.3f}")


def asymmetric(reps):
    rng = random.Random(20261212 + 2)
    print("\n4. ASYMMETRIC CONCORDANCE: both=(1-D)a, neither=(1-D)(1-a); n=100")
    print("   D d a | m10 mean hw, coverage, P(L>0) | m8 coverage")
    for D in (0.30, 0.50):
        for d in (0.0, 0.15):
            for a in (0.05, 0.25, 0.50, 0.75, 0.95):
                hw = cov = lp = cov8 = 0.0
                for _ in range(reps):
                    e, f, g, h = cells_draw(rng, 100, (1 - D) * a, (D + d) / 2, (D - d) / 2)
                    lo, hi = newcombe(e, f, g, h, 10); lo8, hi8 = newcombe(e, f, g, h, 8)
                    hw += (hi - lo) / 2; cov += lo <= d <= hi; lp += lo > 0; cov8 += lo8 <= d <= hi8
                print(f"   {D:.2f} {d:.2f} {a:.2f} | {hw/reps:.3f} {cov/reps:.3f} {lp/reps:.3f} | {cov8/reps:.3f}")


def extension(reps):
    """Options A (fixed core primary), B (core + cost-only extension pooled as primary), C (no extension).
    Pair outcomes from the symmetric-concordance model. Song cost for arm a given its outcome Q:
    lognormal with mean m_a * (1 + beta) if Q = 0 else m_a * (1 - beta * k) (k keeps arm mean fixed), CV 0.6;
    a song whose cost reaches U stops: booked = U and Q is forced to 0 (the cap fails the song).
    Reserve 2U per pair; core n_G = min(150, 10 floor(300/(20U))); extension: blocks of 10 while
    300 - spent >= 20U and n < 150. Truth (the estimand at the cap) from a 200,000-pair reference draw."""
    rng = random.Random(20261213)
    print(f"\n5. EXTENSION OPTIONS reps={reps} seed=20261213 (U = C enforced; CV 0.6; failed songs cost x(1+beta); 'opp' = P+ uses -beta)")
    print("   U  mean P+/T  D d beta | n_G, mean n_B | truth d* | A/C: bias, cov, hw | B: bias, cov, hw |"
          " corr(core d_hat, extra blocks) | corr(core qualified songs, extra blocks)")

    def song(rng, q, m, beta, U, p):
        # mean-preserving split: E[cost] = m when P(Q=1)=p
        if q:
            mu = m * (1 - beta * (1 - p) / max(p, 1e-9)) if beta >= 0 else m * (1 - beta * (1 - p) / max(p, 1e-9))
        else:
            mu = m * (1 + beta)
        mu = max(mu, 0.02)
        s = math.sqrt(math.log(1 + 0.36))
        c = math.exp(math.log(mu) - s * s / 2 + s * rng.gauss(0, 1))
        if c >= U:
            return U, 0
        return c, q

    def pair(rng, D, d, mP, mT, beta, U, opp=False):
        u = rng.random(); pb = (1 - D) / 2
        if u < pb: qt, qp = 1, 1
        elif u < pb + (D + d) / 2: qt, qp = 1, 0
        elif u < pb + D: qt, qp = 0, 1
        else: qt, qp = 0, 0
        pT = pb + (D + d) / 2; pP = pb + (D - d) / 2
        ct, qt = song(rng, qt, mT, beta, U, pT)
        cp, qp = song(rng, qp, mP, -beta if opp else beta, U, pP)
        return ct + cp, qt, qp

    def table(rows):
        e = sum(1 for t, p in rows if t and p); f = sum(1 for t, p in rows if t and not p)
        g = sum(1 for t, p in rows if p and not t); return e, f, g, len(rows) - e - f - g

    for U, mP, mT, D, d in ((1.50, 0.55, 0.80, 0.40, 0.10), (1.50, 1.00, 1.30, 0.40, 0.10),
                            (1.50, 1.10, 1.40, 0.40, 0.0), (1.25, 0.90, 1.10, 0.30, 0.15),
                            (2.50, 1.80, 2.20, 0.50, 0.10)):
      for opp in (False, True):
        for beta in ((-0.6, 0.0, 0.6) if not opp else (-0.6, 0.6)):
            ref = random.Random(7)
            tt = tp = 0
            for _ in range(200000):
                _, qt, qp = pair(ref, D, d, mP, mT, beta, U, opp); tt += qt; tp += qp
            truth = (tt - tp) / 200000
            nG = min(150, 10 * math.floor(300 / (20 * U) + 1e-9))
            ba = ca = ha = bb = cb = hb = nb = 0.0
            xs = []; ys = []; ws = []
            for _ in range(reps):
                rows = []; spent = 0.0
                for _ in range(nG):
                    c, qt, qp = pair(rng, D, d, mP, mT, beta, U, opp); spent += c; rows.append((qt, qp))
                core = table(rows); lo, hi = newcombe(*core); est = (core[1] - core[2]) / nG
                ba += est - truth; ca += lo <= truth <= hi; ha += (hi - lo) / 2
                blocks = 0
                while len(rows) < 150 and 300 - spent >= 20 * U:
                    for _ in range(10):
                        c, qt, qp = pair(rng, D, d, mP, mT, beta, U, opp); spent += c; rows.append((qt, qp))
                    blocks += 1
                allt = table(rows); lo2, hi2 = newcombe(*allt); est2 = (allt[1] - allt[2]) / len(rows)
                bb += est2 - truth; cb += lo2 <= truth <= hi2; hb += (hi2 - lo2) / 2; nb += len(rows)
                xs.append(est); ys.append(blocks); ws.append(core[0] * 2 + core[1] + core[2])
            mx = sum(xs) / reps; my = sum(ys) / reps
            sxy = sum((x - mx) * (y - my) for x, y in zip(xs, ys))
            sxx = sum((x - mx) ** 2 for x in xs); syy = sum((y - my) ** 2 for y in ys)
            corr = sxy / math.sqrt(sxx * syy) if sxx > 0 and syy > 0 else 0.0
            mw = sum(ws) / reps
            swy = sum((w - mw) * (y - my) for w, y in zip(ws, ys)); sww = sum((w - mw) ** 2 for w in ws)
            corr2 = swy / math.sqrt(sww * syy) if sww > 0 and syy > 0 else 0.0
            print(f"   {U:.2f} {mP:.2f}/{mT:.2f} {D:.2f} {d:.2f} {beta:+.1f}{'opp' if opp else '   '} | {nG}, {nb/reps:.1f} | {truth:+.4f} |"
                  f" {ba/reps:+.4f} {ca/reps:.3f} {ha/reps:.3f} | {bb/reps:+.4f} {cb/reps:.3f} {hb/reps:.3f} |"
                  f" {corr:+.3f} | {corr2:+.3f}")


def pilot_band(reps):
    """Pilot: 8 pairs, 16 songs; pass iff 2 <= k <= 14 qualified songs (pooled, direction-free)."""
    rng = random.Random(20261214)
    print(f"\n6. PILOT BAND 2..14 of 16 reps={reps} seed=20261214; D = discordance among the 8 pairs")
    print("   pT pP D | P(pass) | P(pass) with arms swapped")
    for pT, pP in ((0.02, 0.02), (0.05, 0.05), (0.10, 0.10), (0.20, 0.20), (0.50, 0.50), (0.80, 0.80),
                   (0.90, 0.90), (0.95, 0.95), (0.98, 0.98), (0.30, 0.05), (0.60, 0.10), (0.95, 0.70)):
        for D in (None, 0.40):
            def run(a, b):
                # pair model: concordance fixed by D (if given) else independent arms
                cnt = 0
                for _ in range(reps):
                    k = 0
                    for _ in range(8):
                        if D is None:
                            k += (rng.random() < a) + (rng.random() < b)
                        else:
                            dd = a - b; Dd = max(D, abs(dd))
                            pb = (a + b - Dd) / 2
                            if pb < 0 or pb + Dd > 1:
                                return None
                            u = rng.random()
                            if u < pb: k += 2
                            elif u < pb + Dd: k += 1
                    cnt += 2 <= k <= 14
                return cnt / reps
            x = run(pT, pP)
            if x is None:
                continue
            y = run(pP, pT)
            lab = 'indep' if D is None else f'{D:.2f}'
            print(f"   {pT:.2f} {pP:.2f} {lab} | {x:.3f} | {y:.3f}")


def sizing():
    print("\n7. n_G = min(150, 10 floor(300/(20U))) and R7's normal half-widths 1.96 sqrt(D/n)")
    for U in (1.00, 1.25, 1.50, 5 / 3, 1.67, 1.875, 2.00, 2.1428, 2.50, 2.51, 5.00):
        nG = min(150, 10 * math.floor(300 / (20 * U) + 1e-9))
        hws = " / ".join(f"{1.96*math.sqrt(D/nG):.3f}" if nG else "-" for D in (0.30, 0.40, 0.50))
        print(f"   U {U:.4f}: n_G {nG:3d}  hw D .30/.40/.50 = {hws}")
    print("   80%-power n (normal, two-sided .05) = [1.96 sqrt(D) + 0.8416 sqrt(D - d^2)]^2 / d^2:")
    for D in (0.2, 0.3, 0.4, 0.5):
        print("   D %.1f: " % D + ", ".join(
            f"d {d:.2f} -> {math.ceil((1.96*math.sqrt(D)+0.8416*math.sqrt(D-d*d))**2/(d*d))}" for d in (0.10, 0.15, 0.20)))
    print("   smallest d with 80% power at n (solve numerically):")
    for D in (0.3, 0.4, 0.5):
        out = []
        for n in (60, 90, 100, 120, 150):
            d = 0.001
            while (1.96 * math.sqrt(D) + 0.8416 * math.sqrt(max(D - d * d, 0))) ** 2 / (d * d) > n:
                d += 0.001
            out.append(f"n {n} -> {d:.3f}")
        print(f"   D {D:.1f}: " + ", ".join(out))


if __name__ == "__main__":
    reps = int(sys.argv[1]) if len(sys.argv) > 1 else 2000
    goldens(); sizing(); grid(reps); edge_cases(reps); asymmetric(reps); pilot_band(reps); extension(max(400, reps // 2))
