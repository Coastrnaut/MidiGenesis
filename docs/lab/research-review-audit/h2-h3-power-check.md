# Independent power check: F2 primary family H2 and H3 (2026-12-09)

Scope: an independent re-simulation of the power figures that the protocol draft
(rev14-new-study-protocol-draft.md, sections 4, 11 and 12) cites from option3-400-proposal.md section 2.3 (b).
The F2 primary family is H2 and H3 (owner O01: "H2 and H3 (Recommended)"), Holm m = 2, two-sided alpha 0.05.
No RC1 data is used. Assumptions are the source's, not data.

## 1. Method

New code, written from the text of the sources only. It imports no repo code and does not reuse the proposal's
script. Standard-library Python, run as `python -I`. Script `power.py` (sha256
675f67f5fa2cb1ad9e4124f7ea0bfa78bfdf89c0cd8c382402d73492d476c827) and comparison `cmp.py`, in the session
scratchpad, not committed.

Model, as option3-400-proposal.md 2.3 (b) and discordance-yield.md sections 2 and 3.1-3.2 define it:
- Per brief: N_base uniform integer 200-800, N_scope uniform integer 8-64, shared by all arms of the brief.
- A pair is discordant with probability d, else tied (difference 0). Discordant: with probability
  q = (1 + gap / d) / 2 S has E = 0 and the other arm fails; otherwise the other arm has E = 0 and S fails.
- H2 (W - S): d / gap 0.10 / 0.08 (low), 0.30 / 0.10 (central), 0.50 / 0.25 (high); q = 0.90, 0.67, 0.75.
- H3 (S-nolock - S): d / gap 0.05 / 0.02, 0.25 / 0.08, 0.40 / 0.20; q = 0.70, 0.66, 0.75.
- A failing cell's E (section 4.2 of the protocol): scope failure E = N_scope; lock drift alone E uniform 2-32;
  no output E = E_max = N_base + N_scope.
- Failure mixes (scope / drift / no output): same 0.5 / 0.3 / 0.2 in both arms; S refusal-heavy S 0.5 / 0 / 0.5,
  other arm 0.4 / 0.5 / 0.1; other arm fails large S 0.8 / 0 / 0.2, other arm 0.3 / 0.3 / 0.4.

Test, as protocol section 11 and the source state it:
- Wilcoxon signed-rank on per-brief differences, zeros dropped, midranks for tied |differences|.
- Exact null distribution (enumerated over doubled midranks) for m <= 25 non-zero pairs; above that the normal
  approximation with the tie-corrected variance, no continuity correction. Two-sided p = 2 x the smaller tail.
- "Power" = rejection in S's favour. Wrong-direction rejections are counted apart.
- Holm m = 2: the smaller p is tested at 0.025, the other at 0.05 if the first rejects. Rejection is decided on the
  two-sided p; direction is read after.
- H2 alone (sealed rule): H2 at two-sided 0.025. This equals the Holm step-1 single-test power.

Joint model for the family. The source simulates H2 and H3 separately and defines no joint model. Two couplings
are run:
- **independent**: H2 and H3 pairs drawn independently per brief (shares only N_base and N_scope);
- **shared S**: S fails on 40% of briefs, with one S failure E used in both pairs; the other arm's state is drawn
  given S so that each pair's d and q are exactly the source's. This adds the positive correlation a shared S arm
  brings.
Single-test power does not depend on the coupling; family power does, a little.

Runs: 5,000 replicates per cell (Monte Carlo SE at most 0.0071), n in {60, 100, 110, 120, 150}, every case and mix
under both couplings. Seed: base 20261209; each scenario's stream is `random.Random("20261209-<case>-<mix>-<coupling>")`,
run through n = 60, 100, 110, 120, 150 in that order.

## 2. Agreement with the cited figures

Single-test power at two-sided 0.025, mine (independent coupling) against the source (2,000 reps), n = 60 / 100 /
110 / 150. z uses both Monte Carlo errors.

| Test | Case, mix | Cited | This check | Largest abs z |
|---|---|---|---|---|
| H2 | low, same | 0.21 / 0.53 / 0.61 / 0.79 | 0.196 / 0.547 / 0.601 / 0.777 | 1.3 |
| H2 | **central, same** | **0.16 / 0.26 / 0.28 / 0.38** | **0.150 / 0.246 / 0.281 / 0.392** | 1.2 |
| H2 | central, S refusal-heavy | 0.05 / 0.05 / 0.05 / 0.05 | 0.050 / 0.042 / 0.050 / 0.053 | 1.5 |
| H2 | central, other arm fails large | 0.17 / 0.29 / 0.30 / 0.43 | 0.165 / 0.289 / 0.318 / 0.433 | 1.5 |
| H2 | high, same | 0.59 / 0.82 / 0.87 / 0.96 | 0.589 / 0.833 / 0.856 / 0.957 | 1.5 |
| H3 | low, same | 0.00 / 0.03 / 0.03 / 0.07 | 0.003 / 0.024 / 0.026 / 0.074 | 1.5 (0.003 rounds to 0.00) |
| H3 | **central, same** | **0.12 / 0.19 / 0.22 / 0.29** | **0.121 / 0.200 / 0.222 / 0.294** | 0.9 |
| H3 | central, S refusal-heavy | 0.04 / 0.04 / 0.04 / 0.04 | 0.039 / 0.040 / 0.038 / 0.043 | 0.6 |
| H3 | central, other arm fails large | 0.13 / 0.21 / 0.24 / 0.32 | 0.129 / 0.223 / 0.233 / 0.341 | 1.7 |
| H3 | high, same | 0.48 / 0.72 / 0.79 / 0.89 | 0.487 / 0.727 / 0.777 / 0.895 | 1.2 |

**Verdict: agree.** All 40 cited cells match within Monte Carlo error (every abs z below 2, after rounding).
No difference in scenario definition, tie rule or test was found. The protocol's figures (H2 0.26 / 0.38, H3
0.19 / 0.29 at n = 100 / 150 central; H3 0.72 / 0.79 / 0.89 high) are reproduced.

The normal-approximation figures in protocol section 12 also check by hand: d_z 0.3, efficiency 0.955, n = 100,
two-sided 0.025 gives 0.755 (cited 0.76); at 0.05 it gives 0.834 (cited 0.83).

## 3. Family power, Holm m = 2 (two-sided 0.05), n = 100 / 110 / 120 / 150

"H2 alone" is H2 at 0.025 with H3 not run. "Holm H2" and "Holm H3" are each hypothesis's rejection in S's favour
within the Holm family. "Any" is at least one S-favour rejection; "both" is both. Independent / shared-S coupling.

| Case, mix | H2 alone (0.025) | H3 at 0.025 | Holm H2 | Holm H3 | Any | Both |
|---|---|---|---|---|---|---|
| **central, same** | 0.25 / 0.28 / 0.31 / 0.39 | 0.20 / 0.22 / 0.23 / 0.29 | 0.27 / 0.30 / 0.34 / 0.43 | 0.22 / 0.25 / 0.26 / 0.34 | 0.40 / 0.45 / 0.47 / 0.57 | 0.09 / 0.11 / 0.13 / 0.19 |
| (shared S) | 0.25 / 0.29 / 0.30 / 0.38 | 0.20 / 0.22 / 0.24 / 0.30 | 0.28 / 0.31 / 0.33 / 0.42 | 0.23 / 0.25 / 0.27 / 0.35 | 0.38 / 0.42 / 0.44 / 0.54 | 0.13 / 0.14 / 0.16 / 0.23 |
| central, S refusal-heavy | 0.04 / 0.05 / 0.05 / 0.05 | 0.04 / 0.04 / 0.04 / 0.04 | 0.04 / 0.05 / 0.05 / 0.05 | 0.04 / 0.04 / 0.04 / 0.05 | 0.08 / 0.09 / 0.09 / 0.09 | 0.01 / 0.00 / 0.00 / 0.01 |
| (shared S) | 0.05 / 0.05 / 0.05 / 0.05 | 0.04 / 0.04 / 0.04 / 0.04 | 0.05 / 0.05 / 0.06 / 0.06 | 0.04 / 0.04 / 0.04 / 0.05 | 0.08 / 0.08 / 0.09 / 0.09 | 0.01 / 0.01 / 0.01 / 0.01 |
| central, other arm fails large | 0.29 / 0.32 / 0.34 / 0.43 | 0.22 / 0.23 / 0.26 / 0.34 | 0.31 / 0.34 / 0.37 / 0.48 | 0.25 / 0.26 / 0.29 / 0.39 | 0.44 / 0.48 / 0.50 / 0.63 | 0.12 / 0.13 / 0.16 / 0.23 |
| high, same | 0.83 / 0.86 / 0.91 / 0.96 | 0.73 / 0.78 / 0.80 / 0.90 | 0.88 / 0.90 / 0.94 / 0.98 | 0.80 / 0.84 / 0.87 / 0.94 | 0.95 / 0.97 / 0.98 / 0.99 | 0.73 / 0.77 / 0.83 / 0.92 |
| (shared S) | 0.83 / 0.87 / 0.89 / 0.95 | 0.73 / 0.77 / 0.82 / 0.90 | 0.87 / 0.90 / 0.92 / 0.97 | 0.80 / 0.84 / 0.87 / 0.93 | 0.92 / 0.94 / 0.96 / 0.99 | 0.75 / 0.80 / 0.83 / 0.92 |
| low, same | 0.55 / 0.60 / 0.65 / 0.78 | 0.02 / 0.03 / 0.04 / 0.07 | 0.55 / 0.60 / 0.66 / 0.78 | 0.04 / 0.05 / 0.07 / 0.12 | 0.56 / 0.61 / 0.67 / 0.79 | 0.03 / 0.04 / 0.06 / 0.11 |

Wrong-direction rejections (S-nolock or W favoured) stay at or below 0.008 in every cell. They are largest in the
refusal-heavy mix, where the two directions nearly cancel and the S-favour rate sits near the null rate.

## 4. Plain answers

- The cited H2 and H3 power figures are right for the model the source states.
- H2 alone at 0.025, central: 0.25 (n = 100), 0.28 (110), 0.31 (120), 0.39 (150). Same as Holm step 1.
- Holm adds little at central: H2 gains about 0.02-0.04, H3 about 0.02-0.05, because H3 seldom rejects first.
- **No funded n gives H3 power of 0.5 or more under central assumptions.** The best is n = 150: 0.29 at 0.025, and
  0.34-0.35 inside Holm. This holds for the "same" and "other arm fails large" mixes (at most 0.39); the
  refusal-heavy mix gives about 0.04.
- Even the family's "at least one rejection" stays below 0.5 at n = 100-120 under central assumptions (0.38-0.47),
  and reaches 0.54-0.57 only at n = 150.
- Only the high case gives H3 power of 0.8 or more within the funded range (Holm: about 0.80 at n = 100).
- Limits: the tie model treats both-arms-fail pairs as zero differences, so these are lower bounds, as the source
  says. The joint coupling is this check's own assumption; it moves family power by at most about 0.04.
