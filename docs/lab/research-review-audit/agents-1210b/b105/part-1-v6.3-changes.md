# b105 part 1: v6.2 -> v6.3 changes (design draft, not sealed)
Doc-only research draft, 2026-12-10 (EST). Source: `part-1-design-v6.2.md`, b120 actions, b121 research notes, b98 part 1
v5 §4. Outcome-blind: no run output, cells, RC1 result or rulings file read. Arithmetic: `python -I` stdlib scratch
script (not committed), V. Registers, seals and spends nothing. File: `part-1-design-v6.3.md` (480 lines).

| Id | Closes | Sections |
|---|---|---|
| DF | dev-round funding: own pot **D inside the 400**, booked before n_G; F8 D = 2 s r U_dev (s 8, research r 2, r <= K); C_dev = largest grid C the floor funds with D booked; dev round = block of 16 cells reserving 16U_dev, starts iff D's free capacity >= 16U_dev (rounds 1..r guaranteed, r+1..K on realized headroom); unfunded or halted round = F0b-2/3 FAIL unless both arms passed; unspent D never moves; G1 after the dev pass on the final binary; F1-F4 before the first dev dispatch | 12, 13, 13.1, 13.2, 14, 14.1, 20, 21, 23, 23a, 26 |
| CT | b120 actions: (1) one-sided 95% CP limit 0.164 (already v6.2a, kept); (2) exact conditional McNemar cited as McNemar 1947 + Fagerland et al. 2013 (§16, §18), min(f, g) <= 2 labelled the study's own rule, coverage caveat numbers sourced to b98 part 2 §3; (3) d* bound labelled the study's own lemma (ST b113), Horowitz-Manski 2000 and Rubin 1976 only in §17; (4) "no-go probability", not "power" (already v6.2a, kept) | 1, 12, 16, 17, 18 |
| ON | onset rule defined: four aligned spans (bars 1-8, 9-16, 17-24, 25-32), each >= 1 note-on (velocity > 0, any role or channel) at tick 32 PPQ (j-1) <= t < 32 PPQ j; held notes do not count; yes/no stays owner-OWED; fixtures in §25 | 4, 23, 23a, 25, 26 |
| SR | study lane (pilot, dev, core, extension): a spend or key refusal is a stop (block truncated, administrative missing for unstarted or uninitiated cells), never a rerun on any key; the per-lane same-cell rerun applies to exploratory lanes only | 11, 20, 21, 23, 23a, 26 |

## Recomputed n_G (§14), n_G = min(150, 10 floor((360,000,000 - X - 16 r U)/(20 U))), U = U_dev, s = 8
| X (USD) | r | n_G at U 1.00 / 1.10 / 1.25 / 1.50 | floor edge U_dev (micro-USD) | g_max at edge |
|---|---|---|---|---|
| 60 | 0 (v6.2) | 150 / 130 / 120 / 100 | 1,500,000 | 3.00 |
| 60 | 1 | 140 / 120 / 110 / 90 | 1,388,888 | 3.16 |
| 60 | **2 (default)** | 130 / 120 / **100 / 80** | **1,293,103** | 3.32 |
| 60 | 3 (K = 3 pre-funded) | 120 / 110 / 90 / 70 | 1,209,677 | 3.48 |
| 40 | 2 | 140 / 120 / 110 / 90 | 1,379,310 | 2.45 |
| 80 | 2 | 120 / 110 / 90 / 70 | 1,206,896 | 4.31 |

Floor check: at the default (X 60, r 2) U = 1.25 is feasible (n_G 100; 120 needs U <= 1,102,941 micro-USD, about 1.10 [b126 M1]) and U = 1.50 is not
(80, no-go). No r >= 1 at s = 8, X = 60 keeps 1.50 fundable. Owner options that keep it (n_G at 1.50 / 1.25; g_max at
1.50): (a) X 36, r 1: 100 / 120; 2.2. (b) s = 4 dev briefs (pass >= 1 of 4), r 1, X 48: 100 / 120; 2.6. (c) pilot pot =
16U, r 1, X 52: 100 / 120; 2.73. (d) research default: accept the lower edge (§14.1 picks a smaller C, more G1 stop risk).
Worst-case dev spend under the default: 32 U_dev <= 41,379,296 micro-USD (v6.2 open item: 48U = 72 USD at U 1.50).

## Revised owner-packet figures (b121; that file is not edited here)
- Item 1 (X), under the default r = 2: **A 60 USD**: E_avail = 300 - D (D = 32U); n_G 100 at U 1.25, **80 at U 1.50
  (no-go)**; floor needs U <= 1.293. **B 40**: 110 at 1.25, 90 at 1.50 (no-go); floor U <= 1.379; covers ~2.45x at the
  edge. **C 80**: 90 at 1.25 (no-go); floor U <= 1,206,896 micro-USD (1.206) [b126 M2]. Replaces "n_G = 100 at U 1.50, 120 at U 1.25" (that was D = 0).
- New sub-choice with item 1 (before the F0b-4 receipt and H1): dev pot option (a)-(d) above; H1 literal
  `Dev pot = F8, s = 8, r = 2 (option d); recorded <date time EST>`.
- Item 4 (K): last bullet now reads: dev rounds are paid from pot D (§13.2); K = 3 with r = 2 means the third round
  runs only on realized headroom; K = 3 fully pre-funded (r = 3) needs U <= 1,209,677 micro-USD (1.209) [b126 M3].
- Item 6 (onset): the literal can cite the §4 definition (four aligned 8-bar spans, >= 1 note-on each).
- Item 9 (retry): v6.3 §11 SR states the rule; the owner still confirms it.

## Not changed
OWED cells (X, X exposure, content refusal, K, clustering, onset yes/no, floor exposure) stay OWED; N = 3; G1-G3; pilot
pot 40 (unless option c); all v6.2 V figures at D = 0 stand as the r = 0 row.

- b126 ST check (2026-12-10 ~16:15 EST): 53 checks, 50 match; M1-M3 corrected above (upper bounds on U are rounded down or given in micro-USD). For v6.4: g_max = 1 + X/max(20U, 16U_dev, 16U_pilot), and the 11 headroom line adds "dev round 16"; options (a)-(c) sit exactly on the 1,500,000 edge (no margin), and (c) needs the 13.1 E_avail formula amended.
