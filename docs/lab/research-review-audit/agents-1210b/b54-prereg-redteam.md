# B54: blind red team of the B47 preregistration draft (400 USD tools study, protocol 400-T v2)

Date: 2026-12-10 (EST). Reviewer: research agent B54, acting as an independent methods reviewer. Doc-only. Nothing was
built, run, sent or committed. No existing file was edited. No RC1 outcome is stated.

Method: the draft (b47) was read first and alone. Every finding below was formed from it. The budget table, the
half-width table and the first Newcombe golden row were recomputed by hand-checked arithmetic. Only at the end were
b15 and b19 searched by keyword, to mark which findings are new. Rulings were not opened.

Counts: **2 blockers, 10 majors, 13 minors (25 findings).** 22 are new; 3 overlap earlier work in part (marked).

---

## 1. Recomputations

### 1.1 Half-width table (3.5): correct

h = t(0.975, n-1) x SD_d / sqrt(n) reproduces every cell. n = 60 reaches h <= 0.0625 up to SD_d = 0.2419. Correct.

### 1.2 Confirmatory footnote: correct to the z approximation

(1.960 + 0.842)^2 x 0.15^2 / 0.0625^2 = 45.2. A t-based figure is about 2 higher (see m13).

### 1.3 Newcombe goldens: first row confirmed

(20, 12, 2, 16): method 10 gives 0.056156 to 0.329207; method 8 gives 0.061805 to 0.324162. Both match the draft.

### 1.4 Budget table (3.6): the T per-song cost does not follow the stated assumptions

Stated assumptions: 4 / 20 USD per million input / output tokens, first input 5000 (T 6200), 1200 output per answer,
each extra call adds the prior output plus about 300 returned tokens, calls per attempt P 1, P+ 1.5, T 2.5, attempts
per window P 1.3, P+ 1.2, T 1.15, 16 windows.

| Arm | Draft | Recomputed from stated assumptions | Note |
|---|---|---|---|
| P | 0.92 | 0.915 | matches |
| P+ | 1.32 | 1.325 | matches; context growth applied to call 2 |
| T | 2.25 | 2.466 (context grows each call) or 2.410 (growth not cumulative) | 2.25 equals 2.5 x the first-call cost, so it applies **no** context growth. P+ applies growth, T does not. |
| Triple | 4.49 | 4.71 | |

Effect on the table, with growth applied to T (cumulative):

| Price | Pilot USD | Main room | n fit 3 arms | n fit 2 arms | Draft said |
|---|---|---|---|---|---|
| low | 23.8 | 336.2 | 108 | 134 | 114 / 143 |
| mid | 39.6 | 320.4 | 61 | 76 | 65 / 82 |
| high | 79.2 (cap binds at 50) | 310.0 | 29 | 37 -> 35 | 31 / 39 -> 35 |

The plan category at each price does not change (mid still just reaches 60). The mid margin shrinks from 5 to 1
triple. The draft's own low row also has a rounding slip: 337.4 / 2.9634 = 113.86, so n fit is **113**, not 114.

---

## 2. Blockers

### B1. The per-song cap is arm-differential and is scored as failure in the primary (new)

Where: 3.7, 4.2, 6.2. C = 1.5 x the largest billed arm-T pilot song, one value for every arm. A cap stop makes every
not-yet-accepted window count as not accepted.

Problem: T is the costliest arm by design (about 2 to 2.7 x P). C is set from at most 9 arm-T pilot songs (6 pilot +
3 retest). Song cost is right-skewed (long tool loops, repairs). Over 35-60 main T songs, exceeding 1.5 x the pilot
maximum is a real event, and it happens almost only in T. P and P+ are effectively never capped. So the primary
estimand Y_T - Y_P+ mixes "validity on the first attempt" with "the T song ran out of money". The bias runs one way,
against T. The same applies to S2 (condition (1) "no cap stop"). The draft also states that spend is unequal by design,
which is exactly why one shared cap is not neutral.

Fix (pick one, write it before the pilot):
1. Arm-specific caps: C_a = k x the largest pilot song of arm a, with k large (for example 3), so a cap stop is rare in
   every arm; or
2. Keep one C but set it from a high quantile model, not a pilot maximum, and add a pre-registered sensitivity: Y
   computed over windows reached before any cap stop, plus cap-stop counts per arm beside the primary; and
3. In any case, add a rule: if cap stops in any arm exceed a pre-set count (for example 2), the primary is reported
   with the sensitivity side by side and the result category of 5.5 is not assigned.

### B2. "First attempt" is not isolated from later failures, so Y is not the estimand of 1.3 (new)

Where: 1.3, 4.2. "Windows never reached (halt, cap stop) count as not accepted."

Problem: the draft does not say what the route does when a window fails its first attempt and both repairs. If the
route halts the song there (as "model-side halt" in 5.6 suggests), every later window is "never reached" and scores
0. Then Y for a song depends on the repair outcome of the first hard window, not on first-attempt acceptance of each
window. Arms with weaker repair (P, which gets only codes and one call) lose many later windows at once. Y_P+ - Y_P
and Y_T - Y_P then partly measure "did the song survive", and the research question in 1.3 ("inside one attempt")
does not match the analysed variable.

Fix: state the route's behaviour after a window exhausts its repairs (continue with the next window, or halt). If it
halts, either (a) change the route setting so it continues (frozen in 2.3), or (b) redefine the primary as A1 /
windows reached, report the reached count per arm, and keep A1 / 16 as a sensitivity. Write the rule in 4.2 and test it
on a planted failing window in NE7.

---

## 3. Majors

### M1. n is sized so the result categories are almost unreachable (new)

Where: 3.5, 5.5. n is chosen so h is about delta. "Above delta" needs the lower limit > 0.0625, so the estimate must
be about 2 x delta = 0.125. "Within plus or minus delta" needs |estimate| + h < 0.0625; with h near 0.0625 this needs
an estimate of about 0. Under a true difference of 0, the chance of "within" is near 0; under a true difference of
delta, the chance of "above" is near 0.025. The likely category is "unresolved" whatever the truth.

Fix: either size for h <= delta / 2 (needs n about 4x, not affordable) or change the categories to ones the design can
reach: "excludes 0 upward / downward", "excludes +/- delta" (that is, lower limit > -delta or upper < delta as one-sided
statements), and "unresolved". State in advance the probability of each category under d = 0 and d = delta at the
funded n.

### M2. The delta category rule is applied to S2, which is on a different scale (new)

Where: 5.5 ("one category per interval"), 5.3. delta = 1/16 is "one window per song". S2 is a difference in the share
of whole acceptable songs. 0.0625 there means about 4 songs in 60, a different and unjustified threshold.

Fix: apply the categories to the primary only, or state a separate S2 threshold with its own reason. S1 contrasts are on
the Y scale and can keep delta.

### M3. High-price branch: the pilot cap makes the funding rule fail, contrary to the table (new)

Where: 3.6 high row, 6.2, 6.3. At high price the pilot costs about 75 USD (79 recomputed), above the 50 cap. The pilot
stops after about two-thirds of its 24 songs. The retest songs and the last triples are cut. T3'' needs the retest SD
and the paired SD; "fewer than 3 complete triples makes T1'' and T3'' unknown", and "unknown is not met". Even with 3-4
complete triples, a retest of fewer than 3 pairs leaves T3'' undefined. So the high row's "2 arms, n 35" is not what
the rules produce: the study is released.

Fix: order the pilot so the retest pairs run interleaved early (for example, after triple 3), and state the minimum
pilot content for each trigger; or let the pilot cap scale with the pre-pilot cost (for example, cap = min(75,
1.1 x pre-pilot estimate)), drawn from the reserve, written now. Correct the "Plan at that price" cell to match.

### M4. T cost arithmetic inconsistent (section 1.4) (new)

Fix: recompute T with the same growth rule as P+, or state the reason T calls do not grow (for example, tool-call
turns output far fewer than 1200 tokens) and give that output figure. Correct low n fit to 113. Since the 0 USD
pre-pilot replaces these numbers, this is major only because the table is quoted as the plan of record and the mid
margin falls to 1 triple.

### M5. T and P+ do not have the same number of check opportunities (partly overlaps b15 F8)

Where: 2.2, 2.3. N = 3 in both. In P+ every call is a draft and is checked automatically (up to 2 checks, plus a final
answer). In T the MG-1101 final turn without tools takes one of the 3 calls, so T has at most 2 tool rounds. Any read
call (`score_*`) uses a round that could have been a check. A T model that reads once and checks once gets one check;
P+ always gets two. Also: (a) the number of tool calls inside one turn (parallel tool use) is not capped; (b) in T the
final answer is written after the check and may differ from the checked draft, while in P+ an accepted draft is final.
The primary contrast is described as "read access plus deciding when to check", but it also includes "fewer
guaranteed checks" and "the final answer is not the checked draft".

Fix: state max checks per attempt per arm; cap tool calls per turn (or forbid parallel calls) in 2.3; record per
attempt whether T's final answer is byte-equal to its last checked draft and report it; name the turn-structure
difference in the primary's label and in 1.5.

### M6. Exclusion after the root seal is an open forking path (new)

Where: 5.6. "A brief is excluded only for a hard overlap flag found after the root seal." Nothing says when such a
search may happen. An overlap audit run after outcomes are visible could exclude briefs selectively, even if each flag
is "hard".

Fix: all overlap audits finish before the main set opens. A flag found later is not an exclusion; it is reported with
a sensitivity excluding it. Log the date of every audit run.

### M7. Timeouts and `uncertain` requests can be caused by model behaviour (overlaps b15 F9 on rate, new on classification)

Where: 5.7. Timeouts and `uncertain` requests are classed provider-side and earn a full-song rerun. A long output or a
long tool loop makes a timeout more likely, and T produces longer contexts. So the rerun decision partly depends on the
model's behaviour in the arm, and replaces a song that was going badly with a fresh draw. That is an outcome-adjacent
rerun.

Fix: define a timeout as provider-side only when no output token was streamed, or when the elapsed time is under a
fixed bound well below the model's normal latency at 3000 max tokens; otherwise class it model-side. Report
provider-side halts per arm and per class beside the primary, and keep attempt-1 ITT as the named sensitivity.

### M8. Guard picker rule not yet written (new)

Where: 4.5. "If fewer than 3 guards survive, a picker ... chooses from the catalog by a written rule (Annex G)." The
rule does not exist yet. The guard bands come from a list sealed for other forms, which may put S2 near 0 on F16.

Fix: write the fallback rule in this protocol now (for example: the first k catalog metrics in id order that pass the
static map, with bands from the same sealed source). Add a pilot-free check that each surviving band is reachable on F16
mock songs (not on outcomes), and state what happens if S2 is at floor in all arms (report counts, no interval).

### M9. A private git commit is weak as a preregistration (overlaps b15 option for the confirmatory path)

Where: 1.2. The repository is private and the authors control its history. A reviewer cannot verify the timestamp.

Fix: at minimum publish the protocol sha256 publicly (OSF or another timestamped registry) before the pilot, even for
the exploratory label; the text can stay embargoed. Have the independent statistics reviewer named and reading
**before** freeze, not "later".

### M10. Process fields can leak outcomes to the operator (new)

Where: 2.7, 7.4, 10.2 L47. "Process fields" is not defined. Billed USD per song, repair turns, provider calls and
check calls are all strongly correlated with acceptance. If the operator sees per-song cost and calls by arm, they see
the outcome direction, and the operator decides restarts after driver faults and writes deviation entries.

Fix: list the allowed operator fields in Annex F (for example: cell id, attempt, exit code, elapsed time, key index,
running block spend total). Per-song cost, calls, repairs and check calls go to result files only. Extend the L47 grep
test to those names.

---

## 4. Minors

- **m1. C set after the pilot is not listed as a post-pilot change (new).** 6.3 says only n and the fallback change.
  Fix: add C to that list.
- **m2. Start rule and funding rule disagree (new).** n is funded from per-arm c sums; the start rule requires 3 x C
  (C from the T arm). The last funded triples may not start. Fix: one rule for both, and state whether the 10%
  allowance and the room are billed or booked USD.
- **m3. Cache credit makes cost order-dependent (new).** P and P+ first requests are byte-equal, so the second of them
  in a triple gets a cache read. If C is on billed USD, cap-stop risk depends on arm order. Fix: apply C to booked,
  uncached-equivalent USD.
- **m4. Pilot SD from 6 triples is too noisy for 1.25 x inflation (new).** With 5 df, the 80% upper limit of an SD is
  about 1.76 x the estimate. Fix: use an upper confidence limit of the SD (for example 80%) or accept and state the
  chance that h > delta at the funded n.
- **m5. Retest SD and paired-difference SD estimate different things (new).** Taking the larger is conservative but
  not stated as such. Fix: say why, and say how the retest SD from 3 pairs is computed.
- **m6. Analysed n below 30 has no rule (new).** Missing pairs (5.6) can take the analysed n below the method minimum
  of 3.5. Fix: state what is reported then (bootstrap only, or descriptive only).
- **m7. `--tool-turns` value is conditional (new).** "3, or 2 if MG-1101 adds a call" is a fork. Fix: fix the value at
  freeze from a recorded mock run and quote it.
- **m8. What the seed controls is not stated (new).** Temperature is the provider default and there is no native
  fill, so the per-brief seed may not affect the model's output. Fix: state what the seed drives; if nothing, say the
  pairing is by brief only.
- **m9. Pilot stream vs main set overlap not checked (new).** Pilot briefs come from a separate RNG stream of the
  same grid. Fix: run the A1 attribute rule between pilot and main sets too.
- **m10. Two-arm fallback changes the abstract (new).** S1 disappears and the multiplicity count drops to 2. Fix:
  write the two-arm version of 5.4 and 5.5 now.
- **m11. Descriptive by-arm comparisons invite post hoc reading (new).** 4.4 lists many per-arm variables (cost per
  accepted window, failures by window order). Fix: state that no text claim of a difference is made from them.
- **m12. Driver-fault reruns not specified (new).** 5.6 mentions "a same-cell rerun" for driver faults, but 5.7 allows
  reruns only for provider-side halts. Fix: say whether a driver fault earns a rerun and how many.
- **m13. Confirmatory footnote uses z (new).** The t-based n is about 47, still rounded to 50. Fix: use t, or say z.

---

## 5. Things checked and found sound

- Paired t at n >= 30 with ties kept; bootstrap with fixed seed and parity test.
- Newcombe method 10 formula and first golden row.
- Arm-order rotation: balanced for 3 arms at n a multiple of 6, and 3/3 for P+ vs T in the two-arm fallback.
- Grid briefs with no authored text; custodian and salt separation; analyst blinding to briefs and per-arm values.
- Matched-request rule with a planted one-character test.
- Four unadjusted 95% intervals, labelled, for an exploratory study.

## 6. Overlap with earlier work

Marked new: B1, B2, M1, M2, M3, M4, M6, M8, M10, m1-m13 (22). Partly earlier: M5 (b15 F8 turn cap, but not the
check-count asymmetry), M7 (b15 notes timeouts scale with calls; the behaviour-caused classification is new), M9 (b15
and b19 raise OSF for the confirmatory path only). The cap rule itself is in b19 (2.x "a cap stop counts as not
accepted"); its arm-differential bias is not discussed there.
