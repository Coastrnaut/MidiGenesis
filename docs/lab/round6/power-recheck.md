# Round 6 power recheck (RP-175)

Research recheck of the power statements in `docs/lab/round6/experiments-r6.md` (42 entries). It covers every `contrast`
entry (18) and every `reanalysis` entry (3). Every number below comes from
`python -I docs/lab/round6/tools/power_recheck.py`. The script uses the standard library only and fixed seeds from the
20261203 family; two runs give byte-identical output. It prints JSON and writes no files.

This document proposes changes only. The lead applies the fixes in `docs/lab/round6/tools/r6_experiments.py`; no
round6 file was edited here.

## Conventions used

- Alpha 0.05. Every primary is tested one-sided in its registered direction.
- Holm worst case: the first step of the step-down, alpha / m.
- Family level: m_family = 1 for every family except C13-R1, which has two members (E43 and E59), so alpha 0.025.
- Round level: m_round = 18, the number of registered primaries with a claim family (17 families). The first-step
  threshold is 0.05 / 18 = 0.00278.
- Effect sources:
  - docs/lab/paper/experiments.md: X2 ceiling, X3 rho values, X4 80/80, X6 misassigned metrics, X7 non-dominated share.
  - docs/lab/paper/exp/x8-results.md: P-text key 20/30, tempo 1/30.
  - Where no source exists, the MDE is reported instead of a power.
- Signed-rank power is simulated with normal paired differences (20,000 replicates) against exact null critical
  values.
- Binomial and McNemar power is computed by exact enumeration.

## Table

| Entry | n, test | Assumed effect (source) | Power or MDE, family / round | Flags | Generator-level fix |
|---|---|---|---|---|---|
| E02 | 24 briefs, exact Wilcoxon | d 0.55 (power sentence) | 0.81 / 0.37 | trivial | The flat single SECTION sets the realised section count to 1. Every brief with more than one target section then misses its target, so all 24 differences are positive and p = 2^-24 by construction. Fix: score form adherence with a notes-only segmentation of the realised song (recurrence boundaries, plan section tags ignored). If none is available before the freeze, set the flat arm to weight `by_construction` and register THEME-stripped as the primary. |
| E03 | 8 songs x 33 points x 5 parameters, permutation test of rho = 0 | rho >= 0.9 (X3: density 0.97, energy 0.26-0.89) | per-song critical rho at the round level is 0.47 by permutation (0.49 by normal approximation) | trivial, support-without-test, inconsistent | Any weak parameter rejects rho = 0 (X3 energy does). Support is decided by the point estimate (median rho >= 0.9), and five parameters give five primaries. Fix: one-sided exact Wilcoxon of (rho - 0.9) over songs, raising songs from 8 to 24: with 8 songs the smallest p is 1/256 = 0.0039, above 0.00278. Use one primary p per entry by intersection-union (max over the 5 parameters). Keep the permutation test as a secondary. |
| E04 | 12 test songs, cluster t vs 0.8 | none; the power sentence is a Wilson half-width over cases | MDE d 0.76 / 1.24 (recall 0.88 / 0.92 at SD 0.10); power at d 0.8: 0.83 / 0.32 | inconsistent, underpowered | The primary uses the shipped threshold, so it needs no calibration split. Run it on all 24 songs (MDE d 0.53 / 0.80) and keep the split for the calibrated-threshold secondary. Replace the power sentence with the cluster MDE. |
| E06 | "300 per condition", exact binomial vs 0.10 | about 0 (X4) | power at true rate 0.05: 0.95 / 0.67 | inconsistent | The primary population has no defined n. Name it, for example adjacent pairs with locks on, both principals pooled, n = 300 (critical count 21 at the family level, 16 at the round level). |
| E08 | 400 kills, exact binomial vs 0.01 | 0 losses | minimum p 0.99^400 = 0.018: never passes at the round level; one loss fails at the family level | underpowered, inconsistent | Raise n to 1,000 kills: with 0 losses p = 4.3e-5, and power at a true rate of 0.001 is 0.996 / 0.92. Reach the round level needs at least 586 kills. Make the support predicate `loss_count == 0`, to match the falsifier "any loss". |
| E10 | 24 songs, exact binomial vs 0.05 | unknown (X7: the composite is nearly uncorrelated with the objectives) | MDE share 0.22 / 0.31 | inconsistent, underpowered | The 0.05 null ignores the registered random-search arm: noise alone can exceed 0.05. Fix: primary = per-song exploit share (unguarded) minus the random-search share, one-sided exact Wilcoxon, n = 24 (MDE d 0.55 / 0.85). |
| E11 | 48 pools, exact McNemar | discordance about 0 (X2 ceiling; plan-level fields do not vary with the seed) | p = 1 by construction; at 20% discordance 0.33 / 0.04 | trivial, underpowered | Pools are seeds of one plan, so the pass value of the R6-007 primary is the same for every candidate in a pool. Fix: weight `census`, or a note-level field over mutated-candidate pools; n = 96 still gives only 0.66 at 20% discordance. |
| E29 | 24 briefs, exact Wilcoxon | d 0.55 (power sentence); X2 ceiling | O = best-of-12 is satisfied with probability 0.986 when the single-seed rate is 0.3, so L - O is mostly tied | underpowered, inconsistent | Primary = anytime AUC of best-so-far note-level satisfaction over evaluations 1-12, L minus O; it does not saturate. Keep end-of-budget satisfaction as a secondary, or lower the budget from 12 to 3. |
| E31 | 12 album briefs, exact Wilcoxon | d 0.8 (power sentence) | 0.81 / 0.28; round MDE d 1.4 | underpowered, inconsistent | The diversity conjunct uses the same R6-019 fingerprint as the primary, so more links means less distance. Fix: measure diversity on a disjoint representation (pitch-class or onset profiles), make it a secondary check, and raise album briefs from 12 to 24. |
| E32 | 12 test songs, cluster t vs 0.8; false-flag Wilson upper bound <= 0.1 over 60 | none | MDE recall 0.91 / 0.99 at SD 0.15 (simulated power at recall 0.9: 0.70 / 0.20); the conjunct passes with probability 0.19 at a true false-flag rate of 0.05 | underpowered, inconsistent | Use 2-fold cross-fitting so all 24 songs are test songs; raise positives per song from 5 to 10 and intended-reuse negatives from 60 to 200. The conjunct then passes with probability 0.70 at a rate of 0.05 and 0.98 at 0.03. |
| E50 | reachable codes (unstated), code-level t | 5 points (an item-level McNemar sentence at alpha 0.0167) | 25 codes: MDE d 0.51 / 0.78 | inconsistent | State the number of codes (at least 25) and replace the McNemar sentence with the code-level MDE. |
| E52 | 10 seed clusters, t vs 0.90 | Krumhansl-Kessler accuracy on clear 8-bar passages near 1 | If every seed scores 1.0 the t test is undefined. The sign-test fallback gives 10/10 p = 0.00098, but 9/10 gives p = 0.011 | inconsistent, support-without-test | Primary = one-sided exact binomial on the 240 clear-class passages vs 0.90 (critical count 229 at the round level; power 0.94 at an accuracy of 0.97). The `chord_following_upper` conjunct is 0 by construction for notes_only: name `shipped` or move it to the secondaries. |
| E59 | 24 vs 72 per generator, permutation test of AUC = 0.5, intersection-union | none | AUC 0.61 already rejects at the family level (0.69 at the round level) | trivial | Use H0: AUC <= 0.75 per generator (one-sided bootstrap lower bound > 0.75, intersection-union), in line with the entry's 0.1 precision sentence. |
| E63 | 22 held-out vs 30 tuning prompts, non-inferiority margin 0.10 | true difference 0 (X8) | 0.37 / 0.07 at the entry's own precision | underpowered, inconsistent | See below: margin 0.15, sealed briefs raised from 12 to 30, and the same attribute set in both prompt sets. |
| E05 | 600, exact binomial vs 0.05 | about 0 (X4 80/80) | power at a true rate of 0.02: 0.99 / 0.85 | OK | - |
| E17 | 24, exact Wilcoxon | d 0.55 | 0.81 / 0.37 (round MDE d 0.85) | OK at the family level | - |
| E43 | 12, exact Wilcoxon vs 0.8, alpha 0.025 | d 0.8; X6 suggests the true value is below the threshold | 0.67 / 0.28 | OK (a likely null is a finding, not a power defect) | - |
| E47 | 24, exact Wilcoxon | d 0.55; d >= 1 is plausible against a random locator | 0.81 / 0.37 (0.94 at d 1) | OK | - |
| E56, E57, E58 | 30 / 30 / 183, descriptive | - | no p | OK (no family; they move no claim) | - |

Of the 21 entries, 14 are flagged and 7 are OK (4 contrast, 3 reanalysis).

## E63 margin check

The design compares 22 held-out prompts with 30 tuning prompts at a 0.10 non-inferiority margin. Power when the
true difference is 0:

| Prompt-level SD | Normal, family | Normal, round | Bootstrap, family | With a 0.15 margin |
|---|---|---|---|---|
| 0.10 | 0.97 | 0.79 | - | 1.00 |
| 0.15 | 0.77 | 0.35 | 0.82 | 0.97 |
| 0.20 | 0.55 | 0.16 | 0.59 | 0.85 |
| 0.25 | 0.41 | 0.09 | - | 0.69 |

- The entry's own precision sentence (bootstrap half-width 0.15) implies an SE of 0.077. Power is then **0.37** at the
  family level and **0.07** at the round level.
- At SD 0.20, power 0.8 would need 141 held-out prompts.
- Raising the sealed briefs from 12 to 30 (40 held-out prompts) gives 0.66 at margin 0.10 and 0.93 at margin 0.15.
  A 0.15 margin is still well below the 0.40 key gap that the parser fix closed.
- Two confounds:
  - Tempo is only a hint for P001-P040: it is not in the prompt text, so P-text misses it by construction. The sealed
    briefs state tempo in their text.
  - The held-out rate therefore moves with the mix of sources and with the state of the tempo parser, not with
    generalisation. Score only the attributes stated in the text, the same set in both prompt sets.

## Round-level Holm implication

The first-step threshold is 0.05 / 18 = 0.00278.

- **E08 cannot pass at any outcome.**
- At the round level, the signed-rank entries with n = 24 have power 0.37 at d 0.55. Those with n = 12 have 0.28.

A Holm step-down simulation over scenario p models (each scenario is listed in the JSON) gives:

- 10.6 expected rejections of 18.
- 3 of those come from trivial nulls (E02, E03, E59).
- Non-trivial rejections: 7.6 expected. P(at least 10) = 0.08.

A round-level statement such as "at least ten reasons newly backed" is therefore unlikely as registered. Realistically
about 6-8 primaries can pass: E05, E06, E47, E50, E52 and about half of E04, E10, E17, E31, E32. Once the trivial nulls
are fixed they no longer relax the Holm steps for the other entries.
