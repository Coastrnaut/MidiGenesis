# RP-201 item 2: ST independent re-run of d* (B1, CR-15)

Doc-only research record, 2026-12-10 (EST). Spec: `specs/rp-201-b1-study-method-closure/`. Role: ST, taken by the
RP-201 feature agent, which wrote none of b103 `dstar_r12.py`, b113, b98, MG-1079 003 or MG-1152. Outcome-blind: no RC1
or lane result, cells file, MidiGenesis-out folder or rulings file was read; no money, no provider, no build.

## Inputs

- Scenarios and b103 estimates: `agents-1210b/b103/dstar_r12_output.txt` (6470ba5b5; sha256 printed in the output
  header), 120 rows = 2 (pT, pP) x 3 (r) x 5 (rhoT, rhoP) x 4 (mT, mP); model from the b103 docstring (s = 0.55, C = 1).
- Lemma: `agents-1210b/b113/st-check-v6.1.md` §4-5 (0be704f28). Literal: design v6.5 §25 Guards (f8ed5578f):
  "abs(dstar_ST - dstar_r12) <= 0.005 on each of the 120 b103 scenarios". Bound: steer §8 (844e3741f), "at most 0.046
  where G1 holds".

## Method (independent)

New code `st_dstar_exact.py` (standard library, `python -I`); it imports and copies nothing from b103, b98 or b113 and
reads b103's output only as data. Under b103's model each arm's at-cap success is the event {Z_a < z(p_a), W_a <= w_a}
with corr(Z_a, W_a) = rho_a and w_a = -ln(m_a)/s, so d* = Phi2(z_T, w_T; rho_T) - Phi2(z_P, w_P; rho_P) and the cap
share is c_a = 1 - Phi(w_a). These are computed by Simpson integration (4,000 intervals): **no Monte Carlo on the ST
side**. d* does not depend on r. To judge b103's own sampling error, the script also computes b103's Monte Carlo
standard error SE = sqrt(Var(Q_T - Q_P)/60,000), with the joint term P(Q_T = 1, Q_P = 1) from a 2-D integral over the
(Z_T, Z_P) latent pair (correlation r). Self-checks: integral vs closed form at rho = 0, max error 8.2e-14; Owen's
identity Phi2(0, 0; rho) = 1/4 + asin(rho)/(2 pi), max error 2.2e-13 (FR-002 bound 1e-6).

Output: `st_dstar_exact_output.txt`, sha256 `ef395dc741293aaef08e60161eb160878255d75285fa74e9c7fba898483f2e51`.
Script sha256 `b5b2a43f9757e5b4804538a2d8c254800b5d31087cdf5cf426ef41d8f1e48d88`.

## Results (FR-003)

| | Result |
|---|---|
| (a) Lemma \|d* - d\| <= max(c_T, c_P), exact values, no tolerance | 120/120 rows |
| (b) G1 rows (both exact cap shares <= 0.10) | 30 rows (0 class mismatches with b103's flag); max \|d* - d\| = **0.04451** (<= 0.046); \|d* - d\| <= larger cap share on 30/30; largest cap share on G1 rows 0.0479 |
| exact d* - d over all 120 rows | -0.32176 .. +0.08002 (b103 MC: -0.3250 .. +0.0830) |
| (c) \|d*_ST - d*_b103\| <= 0.005 | **117/120**; max difference 0.00535 |
| rows over 0.005 | (0.50, 0.40, r 0.0, rho +0.6/-0.6, m 1.00/0.70): 0.00535, SE 0.00257, z 2.08; (0.50, 0.40, r 0.5, rho 0/0, m 1.00/0.70): 0.00527, SE 0.00237, z 2.22; (0.45, 0.45, r 0.8, rho -0.6/-0.6, m 0.50/0.40): 0.00516, SE 0.00215, z 2.40 |
| b103 sampling error | z = diff/SE: max 2.40, 0 rows above 3, root mean square z over 120 rows 0.96 (pure sampling noise gives about 1) |

## Verdicts

- `lemma: PASS` (120/120, exact).
- `G1 bound 0.046: PASS` (0.04451; every G1 row within its larger cap share).
- `literal 0.005 per scenario: FAIL (117/120)`.

Reading: the three misses are b103's own Monte Carlo error (b103's SE per row is 0.0021-0.0029, so a per-row tolerance
of 0.005 is about 2 SE and about 120 x 5% = 6 misses are expected by chance; 3 occurred, all with z < 2.5). No row
shows a model disagreement. The literal as written cannot be met reliably by any exact or independent re-run against
b103's n = 60,000 estimates; the fix belongs to the design text (RP-190), see
`specs/rp-201-b1-study-method-closure/handoff-rp190.md`. Item 2 therefore stays **OPEN** (not FAIL: the lemma and the
G1 bound hold; only the acceptance literal is mis-set).

RT review: to be done by a non-writer reviewer (this ST re-run's writer records no PASS on it).
