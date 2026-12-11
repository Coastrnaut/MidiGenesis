"""RP-201 item 2: ST independent re-run of d* for the 120 b103 scenarios, by exact integration.

New code. It imports and copies nothing from b103 dstar_r12.py, b98 stats_r8.py or b113 st_check.py; it reads
b103's printed output only as data (scenario parameters and b103's estimates).
Run from this folder:  python -I st_dstar_exact.py > st_dstar_exact_output.txt   (standard library only)

Model (b103 docstring): per arm a, uncapped success iff Z_a < z(p_a); the song cost X_a has
ln X_a = ln m_a + s * W_a with W_a = rho_a Z_a + sqrt(1 - rho_a^2) e_a ~ N(0, 1); the song stops on the ceiling
(C = 1) iff X_a > 1, i.e. W_a > w_a = -ln(m_a)/s, and a stopped song has Q = 0.
So P(Q_a = 1) = Phi2(z_a, w_a; rho_a), cap share c_a = 1 - Phi(w_a), and
d* = Phi2(z_T, w_T; rho_T) - Phi2(z_P, w_P; rho_P), d = p_T - p_P. The cross-arm latent correlation r does not
enter d*; it only enters b103's sampling variance, computed here to judge b103's Monte Carlo error.
"""
import hashlib
import math
import os

S = 0.55          # b103 cost scale
N_B103 = 60000    # b103 pairs per scenario
INPUT = os.path.join("..", "agents-1210b", "b103", "dstar_r12_output.txt")
SQ2 = math.sqrt(2.0)
LO = -10.0


def cdf(x):
    return 0.5 * (1.0 + math.erf(x / SQ2))


def pdf(x):
    return math.exp(-0.5 * x * x) / math.sqrt(2.0 * math.pi)


def inv_cdf(p):
    lo, hi = -12.0, 12.0
    for _ in range(200):
        mid = 0.5 * (lo + hi)
        if cdf(mid) < p:
            lo = mid
        else:
            hi = mid
    return 0.5 * (lo + hi)


def simpson(f, a, b, n):
    if b <= a:
        return 0.0
    n += n % 2
    h = (b - a) / n
    total = f(a) + f(b)
    for i in range(1, n):
        total += (4 if i % 2 else 2) * f(a + i * h)
    return total * h / 3.0


def phi2(h, k, rho, n=4000):
    """P(Z < h, W <= k) for standard normals with correlation rho."""
    if rho == 0.0:
        return cdf(h) * cdf(k)
    sr = math.sqrt(1.0 - rho * rho)
    return simpson(lambda x: pdf(x) * cdf((k - rho * x) / sr), LO, h, n)


def q_joint(zT, wT, rT, zP, wP, rP, r, n=240):
    """P(Q_T = 1, Q_P = 1): latents (Z_T, Z_P) with correlation r, independent cost noises."""
    sT, sP, sr = math.sqrt(1 - rT * rT), math.sqrt(1 - rP * rP), math.sqrt(1 - r * r)

    def outer(a):
        ga = pdf(a) * cdf((wT - rT * a) / sT)
        if sr == 0.0:
            return 0.0
        top = (zP - r * a) / sr
        inner = simpson(lambda u: pdf(u) * cdf((wP - rP * (r * a + sr * u)) / sP), LO, top, n)
        return ga * inner
    return simpson(outer, LO, zT, n)


def read_rows():
    rows = []
    with open(INPUT, encoding="utf-8") as fh:
        for line in fh:
            t = line.split()
            if len(t) > 16 and t[0].startswith("0.") and t[7] == "|":
                rows.append({
                    "pT": float(t[0]), "pP": float(t[1]), "r": float(t[2]), "rT": float(t[3]), "rP": float(t[4]),
                    "mT": float(t[5]), "mP": float(t[6]), "ds_b": float(t[9]), "cT_b": float(t[12]),
                    "cP_b": float(t[13]), "g1_b": t[18] == "1",
                })
    return rows


def self_check():
    err0 = max(abs(simpson(lambda x: pdf(x) * cdf(k), LO, h, 4000) - cdf(h) * cdf(k))
               for h, k in ((0.3, -0.2), (-1.0, 1.5), (1.2, 0.4)))
    err1 = max(abs(phi2(0.0, 0.0, rho) - (0.25 + math.asin(rho) / (2 * math.pi))) for rho in (-0.6, 0.3, 0.6, 0.8))
    return err0, err1


def main():
    with open(INPUT, "rb") as fh:
        in_sha = hashlib.sha256(fh.read()).hexdigest()
    rows = read_rows()
    err0, err1 = self_check()
    print("RP-201 ST re-run of d* (exact integration), outcome-blind, standard library only")
    print(f"input {INPUT.replace(os.sep, '/')} sha256 {in_sha}")
    print(f"model: s = {S}, C = 1, Q = 0 on a capped song; b103 n = {N_B103} pairs per scenario")
    print("pT   pP   r   rhoT rhoP mT   mP   |   d     d*_ST    d*-d    | cT     cP     | d*_b103  diff    SE_b103 z     | G1 G1b lem w005")
    out = []
    for x in rows:
        zT, zP = inv_cdf(x["pT"]), inv_cdf(x["pP"])
        wT, wP = -math.log(x["mT"]) / S, -math.log(x["mP"]) / S
        qT, qP = phi2(zT, wT, x["rT"]), phi2(zP, wP, x["rP"])
        cT, cP = 1 - cdf(wT), 1 - cdf(wP)
        d = x["pT"] - x["pP"]
        ds = qT - qP
        qTP = qT * qP if x["r"] == 0.0 else q_joint(zT, wT, x["rT"], zP, wP, x["rP"], x["r"])
        var = qT + qP - 2 * qTP - ds * ds
        se = math.sqrt(max(var, 0.0) / N_B103)
        diff = abs(ds - x["ds_b"])
        z = diff / se if se > 0 else float("inf")
        g1 = cT <= 0.10 and cP <= 0.10
        lem = abs(ds - d) <= max(cT, cP)
        w = diff <= 0.005
        out.append((x, d, ds, cT, cP, diff, se, z, g1, lem, w))
        print(f"{x['pT']:.2f} {x['pP']:.2f} {x['r']:.1f} {x['rT']:+.1f} {x['rP']:+.1f} {x['mT']:.2f} {x['mP']:.2f} |"
              f" {d:+.2f} {ds:+.5f} {ds - d:+.5f} | {cT:.4f} {cP:.4f} | {x['ds_b']:+.4f} {diff:.5f} {se:.5f} {z:5.2f} |"
              f" {int(g1)}  {int(x['g1_b'])}   {int(lem)}   {int(w)}")
    g1rows = [o for o in out if o[8]]
    over = [o for o in out if not o[10]]
    print("\nSUMMARY")
    print(f"rows: {len(out)}")
    print(f"lemma holds: {sum(o[9] for o in out)}/{len(out)} (|d*-d| <= max(cT, cP), exact, no tolerance)")
    print(f"G1 rows (exact): {len(g1rows)}")
    print(f"G1 max |d*-d|: {max(abs(o[2] - o[1]) for o in g1rows):.5f}; within the larger cap share on every G1 row: "
          f"{all(abs(o[2] - o[1]) <= max(o[3], o[4]) for o in g1rows)}; max larger cap share on G1 rows "
          f"{max(max(o[3], o[4]) for o in g1rows):.4f}")
    print(f"G1 class mismatches (exact vs b103 flag): {sum(o[8] != o[0]['g1_b'] for o in out)}")
    print(f"within 0.005: {len(out) - len(over)}/{len(out)}")
    print(f"over 0.005: {len(over)}")
    for o in over:
        x = o[0]
        print(f"  pT {x['pT']:.2f} pP {x['pP']:.2f} r {x['r']:.1f} rhoT {x['rT']:+.1f} rhoP {x['rP']:+.1f} mT {x['mT']:.2f} "
              f"mP {x['mP']:.2f}: diff {o[5]:.5f}, SE_b103 {o[6]:.5f}, z {o[7]:.2f}")
    print(f"max diff: {max(o[5] for o in out):.5f}")
    print(f"max z: {max(o[7] for o in out):.2f}; rows with z > 3: {sum(o[7] > 3 for o in out)}")
    print(f"self-check: rho=0 integral vs closed form max error {err0:.1e}; Owen Phi2(0,0;rho) max error {err1:.1e}")


if __name__ == "__main__":
    main()
