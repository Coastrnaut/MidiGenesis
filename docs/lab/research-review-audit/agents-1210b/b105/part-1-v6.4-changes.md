# b105 part 1: v6.3 -> v6.4 changes (design draft, not sealed)
Doc-only research draft, 2026-12-10 (EST). Source: `part-1-design-v6.3.md`, the two notes in `b126/st-check-v6.3.md`
and the last line of `part-1-v6.3-changes.md`. Outcome-blind: no run output, cells, RC1 result or rulings file read.
Arithmetic: `python -I` stdlib scratch (exact integers, Fraction; not committed), V. Registers, seals, spends nothing.
File: `part-1-design-v6.4.md`. Upper bounds on U truncated or in micro-USD; g_max truncated to 2 decimals.

| Id | Closes | Sections |
|---|---|---|
| GM | b126 note 2: g_max = 1 + X/max(20U, 16U_dev, 16U_pilot), stated with each term; §11 headroom line adds "dev round 16 at U_dev" | 11, 13, 23a, 24 |
| ZM | b126 note 1: options (a)-(c) sit on the 1,500,000 edge with zero margin; margin variants (a')-(c') at edge 1,550,000 with cost; (c) amends §13.1 E_avail | 13.1, 14, 23, 23a, 24 |

## Recomputed g_max (X 60,000,000 unless stated)
| Case | v6.3 | v6.4 |
|---|---|---|
| r 0, U = U_dev 1,500,000 | 3.00 | 3.00 (20U dominates) |
| r 2 default, U = U_dev 1,293,103 | 3.32 | 3.32 (20U dominates) |
| r 2, §14.1 picks U_k <= 1,034,482 (e.g. 1,000,000) | 4.00 | **3.90** (16U_dev = 20,689,648 dominates) |
| other edges (r 1 / r 3 / X 40 / X 80, U = U_dev) | 3.16 / 3.48 / 2.45 / 4.31 | unchanged |

## Options at U 1.50 (n_G 100 at 1.50, 120 at 1.25 in every row; one micro-USD above the edge gives 90)
| Option | edge (micro-USD) | X | g_max at 1.50 | cost vs plain |
|---|---|---|---|---|
| (a) / (a') s 8, r 1 | 1,500,000 / 1,550,000 | 36,000,000 / 25,200,000 | 2.20 / 1.84 | X -10,800,000 |
| (b) / (b') s 4, r 1 | 1,500,000 / 1,550,000 | 48,000,000 / 37,600,000 | 2.60 / 2.25 | X -10,400,000 |
| (c) / (c') pilot 16U, r 1 | 1,500,000 / 1,550,000 | 52,000,000 / 40,400,000 | 2.73 / 2.34 | X -11,600,000 |
(c)/(c'): E_avail = 400,000,000 - 16U - X - D (§13.1), edge = floor((400,000,000 - X)/232).

## Not changed
All v6.3 n_G, edge, D and worst-case figures; OWED cells; option (d) research default; pilot pot 40 unless (c)/(c').
