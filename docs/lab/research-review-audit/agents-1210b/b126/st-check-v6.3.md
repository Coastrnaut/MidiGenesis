# b126: ST independent check of the v6.3 money figures (b105 part 1)
Doc-only research review, 2026-12-10 (EST). Reviewer: ST (statistics and money), did not write the design. Inputs:
`b105/part-1-design-v6.3.md` (§11-§14.1, §23a, §26) and `b105/part-1-v6.3-changes.md`. Outcome-blind: no run output,
no rulings file. Arithmetic: `b126/st_check63.py` (new code, `python -I`, stdlib, exact integers and `Fraction`),
output `b126/st_check63.out.txt`. **53 checks: 50 match, 3 mismatch** (1 substantive, 2 rounding). Plus 2 notes.

## Formulas used (from the design, re-derived)
- F8: D = 2 s r U_dev; E_avail = 400,000,000 - 40,000,000 - X - D = 360,000,000 - X - D.
- n_G = min(150, 10 floor(E_avail / (20U))) (integer floor). n_G >= 100 iff E_avail >= 200U.
- Floor edge (largest integer U with n_G >= 100 when U = U_dev): floor((360,000,000 - X)/(200 + 2sr)). The check
  confirms n_G >= 100 at the edge and < 100 at edge + 1.
- g_max = 1 + X/(20U), exact fraction, shown to 2 decimals.

## Results
| # | Claim (design / changes) | ST value | Status |
|---|---|---|---|
| 1 | n_G X 60, r 0, U 1.00/1.10/1.25/1.50: 150/130/120/100 | same | match |
| 2 | r 1: 140/120/110/90 | same | match |
| 3 | r 2: 130/120/100/80 | same | match |
| 4 | r 3: 120/110/90/70 | same | match |
| 5 | X 40, r 2: 140/120/110/90; X 80, r 2: 120/110/90/70 | same | match (2) |
| 6 | edges 1,500,000 / 1,388,888 / 1,293,103 / 1,209,677 (X 60, r 0..3) | same; each edge passes, edge+1 fails | match (8) |
| 7 | edges X 40: 1,379,310; X 80: 1,206,896 (r 2) | same; edge+1 fails | match (4) |
| 8 | g_max at edge 3.00 / 3.16 / 3.32 / 3.48 / 2.45 / 4.31 | same | match (6) |
| 9 | r 2: D 40, E_avail 260 USD at 1.25; D 48, E_avail 252 at 1.50 | same | match (2) |
| 10 | §13.2 worst case 48U = 72,000,000 at U 1.50 | 72,000,000 | match |
| 11 | §12 pilot reserve at the floor <= 20,689,648 | 16 x 1,293,103 = 20,689,648 | match |
| 12 | §13 g_max 3 at U 1,500,000 (X 60) | 3 exactly | match |
| 13 | worst-case dev spend 32U_dev <= 41,379,296 (41.38 USD) | 41,379,296 | match |
| 14 | no r >= 1 at s 8, X 60 funds U 1.50; 120 unreachable at 1.25 (r 2) | confirmed | match (2) |
| 15 | changes file: "120 needs U <= about 1.08" (X 60, r 2) | **1,102,941** (E_avail >= 240U: 300,000,000/272) | **mismatch** |
| 16 | (a) X 36, r 1: 100 / 120, g_max 2.2 | 100 / 120, 11/5 | match |
| 17 | (b) s 4, r 1, X 48: 100 / 120, g_max 2.6 | 100 / 120, 13/5 | match |
| 18 | (c) pilot pot 16U, r 1, X 52: 100 / 120, g_max 2.73 | 100 / 120, 2.733 | match |
| 19 | (d) r 2, X 60: g_max 3.32 | 3.32 | match |
| 20 | (a)-(c) keep U 1.50 | yes, each edge is exactly 1,500,000; 1,500,001 fails | match (3), see note 1 |
| 21 | packet item 1 A: 100 at 1.25, 80 at 1.50, floor U <= 1.293 | same; 1,293,000 feasible | match (2) |
| 22 | packet item 1 B: 110 / 90, floor U <= 1.379, 2.45x | same; 1,379,000 feasible | match (2) |
| 23 | packet item 1 C: 90 at 1.25, "floor U <= 1.207" | 90 ok; **edge 1,206,896; U 1,207,000 gives n_G 90** | **mismatch** (rounded up) |
| 24 | packet item 4: "r = 3 needs U <= 1.210" | **edge 1,209,677; U 1,210,000 gives n_G 90** | **mismatch** (rounded up) |
| 25 | packet: replaced D = 0 line 100 at 1.50, 120 at 1.25 | same | match |
| 26 | B2: pilot + D + E_avail = 400,000,000 - X (operating cap 340,000,000 at X 60) | equal | match |
| 27 | dev containment: rounds 1..r reserve 16U_dev each; r 2 -> 32U_dev = D | equal (41,379,296) | match |
| 28 | core blocks fully reservable at the edge (E_avail >= n_G x 2U) | yes | match |

Counts by line in the output: 53 checks (rows 5-9, 14, 20-22 hold several checks each).

## Corrected text for the mismatches
- **M1 (changes file, "Floor check" paragraph)**: "U = 1.25 is feasible (n_G 100; 120 needs U <= about 1.08)" ->
  "U = 1.25 is feasible (n_G 100; 120 needs U <= 1,102,941, about 1.10)". The design's own table already shows n_G 120
  at U 1.10 for r 2, so the 1.08 figure contradicts it. (The design §14 text says only "120 unreachable", which is
  correct.)
- **M2 (changes file, packet item 1 C)**: "floor U <= 1.207" -> "floor U <= 1.206 (1,206,896 micro-USD)".
- **M3 (changes file, packet item 4)**: "K = 3 fully pre-funded (r = 3) needs U <= 1.210" -> "needs U <= 1.209
  (1,209,677 micro-USD)". Rule for the packet: truncate, never round, an upper bound on U (or quote micro-USD).

## B2 invariant with pot D: holds, with one gap in the g_max statement
- Per pot and global: kappa(S_p + H_p) + R_p <= Cap_p, with Cap_D = D and the operating sum pilot + D + E_avail =
  400,000,000 - X exactly (row 26). D is a separate pot with no transfer in or out (§13.2), so no pot borrows.
- Dev round = block of 16 cells, reserve 16U_dev, start iff Cap_D - [kappa(S_D + H_D) + R_D] >= 16U_dev. Each cell's
  stop keeps kappa x committed <= kappa x C_dev <= U_dev, so a started round is fundable to completion and total dev
  liability <= D = 32U_dev <= 41,379,296 at the default. Round 1 always fits (free = D). Round 2 always fits: after
  round 1 ends its kappa(S + H) <= 16U_dev and R is released, so free >= 16U_dev (unresolved H stays encumbered but is
  bounded by its own reservation). Round 3 (K = 3) starts only if rounds 1-2 together used <= 16U_dev: "realized
  headroom" is correct. The invariant holds.
- **Note 2 (gap, minor)**: g_max = 1 + X/(20U) assumes the largest unchecked block exposure is 20U. A dev round exposes
  16U_dev at C_dev >= C, so it dominates when U < 0.8 U_dev (U < 1,034,482 at the default edge). §14.1 step (1) can
  pick a C_k with U_k below that when the grid step in U is coarse. Suggested text for §13 (ii): "g_max = 1 + X /
  max(20U, 16U_dev, 16U_pilot), stated in the registration with each term". At the default edge (U = U_dev) it is
  unchanged (3.32). §11's headroom line lists "m = 20, pilot 16"; add "dev round 16 (U_dev)" for consistency with §13.2.
- **Note 1 (options (a)-(c))**: each keeps U 1.50 with zero margin (edge exactly 1,500,000; one micro-USD more gives
  n_G 90), so an m17 price rise of any size at U 1.50 halts. Option (c) also changes the §13.1 formula
  E_avail = 400,000,000 - 40,000,000 - X - D (pilot pot becomes 16U), which must be amended if (c) is chosen.

## Verdict
All F8, n_G, floor-edge, g_max, option and worst-case figures in the design file are correct (no mismatch in
`part-1-design-v6.3.md`). Three text errors in `part-1-v6.3-changes.md` (M1 substantive, M2-M3 rounding direction),
two notes for v6.4 (g_max term for dev rounds, zero margin of (a)-(c)). The B2 invariant and dev-round containment hold.
