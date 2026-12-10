# Draft research rulings: Round 8 statistics questions (MG-1048, MG-1083j, MG-1109, MG-1046, paper F1)

Date: 2026-12-10, about 09:00 EST. Author: research agent (doc-only draft for the research lead). Status: **draft**, not
yet a ruling. Nothing was built, run or edited outside this file. Arithmetic was checked with `python -I` (standard
library only; scipy and mpmath are not installed, so 60-digit values were not reproduced; double-precision closed forms
were used instead).

Commits read:
- freeze `3190b5597`;
- `round8/integ-next` `fe5e667ba` (MG-1048 specs and evidence, MG-1046 and MG-1109 specs);
- `round8/mg-1083j-stats-parity` `3ee5ad548`;
- `round8/mg-1042-1110-expkit` `a37e54f48` (MG-1109 plan and goldens, MG-1046 regress code);
- research/paper `9fb36c46a` (design-gap-routes.md last changed at `f7dbb4411`; rulings-2026-12-10.md §18).

Note: `round8/integ` (`463505914`) holds none of these spec folders. Cite the branch heads above.

Classes are those of the MG-1048 Divergence rule (spec.md:80-84 at fe5e667ba): product defect, oracle defect, spec
ambiguity. This draft also uses "reference-data precision" where engineering proposed it.

---

## 1. MG-1048 PD-01: Wilson lower bound at k = 0, n = 300

**Facts.**
- Divergence row: product and stats.py give 8.673617379884035e-19, the oracle gives 0.0
  (`specs/1048-.../evidence/divergences.md:10`, `evidence/parity-proportion.txt:88` at fe5e667ba).
- Product: `src/analysis/stats/experiment_stats_proportion.cpp:65-73` at fe5e667ba (same body at
  `src/analysis/experiment_stats_proportion.cpp:65` at 3190b5597). stats.py: `scripts/experiments/stats.py:61-69` at
  3190b5597. Both compute c = (p + z²/(2n))/d and h = z·sqrt(p(1-p)/n + z²/(4n²))/d, then return (max(0, c-h),
  min(1, c+h)). z = 1.959963984540054 (`include/midigenesis/analysis/experiment_stats.h:45` at fe5e667ba).
- Oracle: `tests/oracles/stats_methods/proportion.cpp:61-70` at fe5e667ba sets `low = 0.0` when k = 0 and
  `high = 1.0` when k = n (line 68).

**Exact value: 0.** At k = 0 (p = 0): h = z·sqrt(z²/(4n²))/d = z·(z/(2n))/d = (z²/(2n))/d = c. So c - h = 0 for every n
and z. The Wilson (1927) score interval's lower limit at zero successes is exactly 0. Likewise the upper limit at k = n
is exactly 1.

**Floating-point source.** c and h follow different rounding paths: c takes z·z/(2n), while h takes
sqrt(z·z/(4n·n)), then multiplies by z. They round to neighbouring doubles. The `max(0, ·)` clamp removes only a
negative residue, so a positive one survives. Reproduced with the product's operation order:

| n | c - h | in ULP of c |
|---|---|---|
| 10, 20, 30, 3000 | 0 | 0 |
| 100 | 3.47e-18 | 1 |
| 300 | 8.673617379884035e-19 = 2^-60 | 1 (c ≈ 6.32e-3 lies in [2^-8, 2^-7), ULP 2^-60) |
| 1000 | 2.17e-19 | 1 |

So the residue is one ULP of the centre, and whether it shows depends on n. The same mechanism appears at the upper
end: k = n = 10 gives a product upper bound of 0.9999999999999999 against the oracle's 1.0
(`parity-proportion.txt:36`). That row passes today only because rel 1e-12 accepts a 1-ULP gap from 1. At an exact-0
reference, a relative tolerance accepts nothing, so k = 0 fails.

**Classification: product defect (numerical, no decision effect).**
- The defining formula gives exactly 0, and the product reports a value the formula does not have.
- The 6-decimal rounding in reports (`pyRound6`) hides it. No interval or decision changes.
- It is not an oracle defect: the oracle returns the analytic value.
- It is not a spec gap in the sense of PD-03. There the product's clamp was deliberate and the formula is undefined
  at the boundary. Here the formula is defined and the residue is unintended.

**Rule (no tolerance change, FR-018).** The endpoints at k = 0 and k = n are exact contract values, compared exactly.
Relative tolerances apply only to interior bounds. Do not add an absolute floor: that would widen the tolerance.

**Contract sentence (MG-721 / MG-903 Wilson contract and the oracle PROTOCOL.md):**
> "For `wilson_ci`, the lower bound at k = 0 is exactly 0 and the upper bound at k = n is exactly 1 (the score
> interval's limits at the boundary, Wilson 1927); implementations return these values directly, not as centre ±
> half-width, and parity compares them exactly."

**Fix route.**
- Product and stats.py change together, in Round 8 after the run window: add the two boundary branches. stats.py is
  a frozen RC1 input until then.
- Add goldens for (0, 300), (300, 300), (0, 100) and (10, 10) to the contract.
- PD-01 stays KNOWN until that lands.
- Also record the k = n row as PD-01b. Under the exact rule it fails too, so it must not appear later as a surprise.

**Check for the lead.** List any RC1 result field holding a Wilson low in (0, 1e-15) or a high in (1 - 1e-15, 1).
Research expects only report-level 6-decimal values, which print 0 and 1. Use the standard holdout prune in any search
under out/.

---

## 2. MG-1048 PD-02: exact binomial p at n = 0

**Facts.**
- Product and stats.py return null for all three p values with reason "no trials". Product:
  `experiment_stats_proportion.cpp:94-104` at fe5e667ba. stats.py: `stats.py:1960-1963` at 3190b5597.
- The oracle returns 1.0 (`proportion.cpp:117-124`, `parity-proportion.txt:98-100`).
- `wilson_ci` and `rule_of_three` at n = 0 are null in all three programs (`parity-proportion.txt:103-104`), and so is
  the oracle's own `ruleOfThree` (`proportion.cpp:106-115`).

**Mathematics.** Binomial(0, p0) is a point mass at 0, so P(X ≥ 0) = P(X ≤ 0) = 1 and the two-sided sum over
outcomes no more likely than the observed one is also 1. The oracle's 1.0 is therefore the value of the degenerate
distribution. It is not an "empty sum": the sum has exactly one term. The test has no power at all, and no data
exist.

**Ruling: spec ambiguity, resolved for null with a reason.**
1. Every other proportion method in the contract treats n = 0 as "no units": the Wilson interval, the rule of three
   and Clopper-Pearson all return null (`proportion.cpp:74-77, 87-90`).
2. The multiplicity layer already reserves "not run" for a missing p. Holm counts a None member as p = 1 with
   `run: false`, never rejected (`stats.py:246-260` at 3190b5597). A real p = 1.0 would be marked `run: true` and
   would count as an observed result. Null keeps "no trials" separate from "tested, no evidence".
3. Common reference implementations refuse n = 0. From memory, not opened in this session: R `binom.test` stops with
   "'n' must be a positive integer >= 'x'", and SciPy `binomtest` requires n ≥ 1. Treat this as supporting context
   only.

The oracle adopts the stated rule. This is the PD-03 pattern: independence covers the algorithm, not the contract's
input-domain rule (rulings-2026-12-10.md §18).

**Contract sentence (MG-721 `exact_binomial`, MG-1047 PROTOCOL.md):**
> "When n = 0 (or k is outside 0..n) `exact_binomial` returns null for `p_two_sided`, `p_greater` and `p_less` with
> reason `no trials`; no p-value is defined without trials, and a null p enters a multiplicity family only as a
> not-run member (p = 1, never rejected)."

**Related item, no change asked.** `mcnemar_exact` with b + c = 0 returns 1.0 (`stats.py:75-77`). In that case pairs
exist and only the conditional test is empty. Research accepts the asymmetry, but it should be stated beside the
sentence above: "`exact_mcnemar` with no discordant pairs returns p = 1 (no evidence of a difference among observed
pairs)". The oracle's `exactMcnemar` also gives 1 there.

---

## 3. MG-1048: the `mg.stats.indices/1` index format

**What it is.** Defined at fe5e667ba in `specs/1048-.../research.md:71-93` (R10), `tests/oracles/stats_methods/
PROTOCOL.md:36-38` and `contract/README.md:11-14`. Examples are `contract/indices/pb_six.txt` and `cb_unequal.txt`.
- Header: `mg.stats.indices/1 resamples=<B> units=<n>` for the unit bootstraps and BCa, or `... clusters=<k>` for the
  cluster bootstrap.
- Then B rows of 0-based indices. A unit row has n space-separated indices. A cluster row has k groups
  `<cluster>: <unit> ...` separated by ` | `, each with as many unit indices as that cluster has units. This is
  two-stage resampling.
- `#` lines are comments.
- Exit 5 on a bad header, a wrong row count or length, an out-of-range index or an empty cluster.

**How it came about.** The spec clarification (spec.md:25-27) required "exactly the format MG-1042 fixes; ... no
provisional format is invented". R10 then found that MG-1042 fixes no index export and that the product exports none
(`studio stats bootstrap` reports only the interval row). The agent invented the format as a reversible lead decision.

**Research view: accept as the oracle's input format, with conditions.**
1. **Record it as a spec change.** A research.md note is not enough, because it reverses a clarification. Make it a
   dated amendment or deviation entry naming R10. Without that, the clarification and the implementation contradict
   each other.
2. **Product coverage gap, stated plainly.** AC05 ("bootstrap exact on exported indices") is met only on hand
   matrices. Product bootstrap bounds are not checked on the product's own draws: parity compares estimates only
   (divergences.md:13-14). Until the product exports indices, its percentile, cluster and BCa bounds are checked only
   through stats.py's exact-distribution mass check, which is not independent. No report may call them
   "oracle-checked".
   - Follow-up: a product `--export-indices FILE` in this format, written from the same draws as the interval, before
     any bootstrap bound is a primary.
3. **Pin the index space.**
   - stats.py drops empty clusters before resampling (`stats.py:445`). So a cluster index points into the list of
     non-empty clusters in input order, and k counts that list.
   - Unit indices inside a group point into that cluster's own unit list.
   - Add one sentence: "cluster indices refer to the non-empty clusters in input order; an input with empty clusters
     is mapped by dropping them first, as the product does". Without it, the oracle's empty-cluster refusal and the
     product's silent drop would read as a disagreement.
4. **Undefined resamples.** stats.py drops resamples whose statistic is undefined and counts them (`stats.py:411-422`).
   The format carries draws, not statistics, so the consumer applies the method's own undefined rule. The PROTOCOL
   should say so in one line.
5. **Bind the matrix to its data (recommended).** Add a header key `data_sha256=<hex of the canonical units JSON>`.
   Today only the row length links a matrix to its input, so a matrix for different data of the same size is accepted
   without a message. The format has no product consumer yet, so the key can still go into `/1`. Otherwise it waits
   for `/2`.
6. **Canonical bytes.** Require LF, single spaces and no trailing space, so a matrix file can be hashed into an
   evidence manifest.

Research supports BCa's Monte Carlo consistency check through the same format (spec.md:53-57).

---

## 4. MG-1083j F1: `cluster_mean_t` reference `clusters_0`

**Facts.**
- Finding text: `specs/1083j-.../evidence/findings.md:28-36` at 3ee5ad548.
- Reference file: `tests/r6/stats/reference/cluster_mean_t.json` (same at 3190b5597). Case `clusters_0` is
  clusters [[0.2, 0.5, 0.1], [0.9, 1.4], [0.3, 0.6, 0.8, 0.2], [1.1, 0.7]] with mu 0. It gives t = 3.486369304930058,
  df 3, p_greater 0.01993562117733318 and p_two_sided 0.03987124235466636.
- File-level `"tolerance": "closed"`.

**Exact value (checked).** The df = 3 closed form is P(T ≥ t) = 1/2 - (1/π)[atan(x) + x/(1 + x²)], with x = t/√3. The
Abramowitz and Stegun 26.7 series for odd ν gives the same value; the equation number was not checked against the
book in this session. In double precision:
- p_greater = 0.019935621184917263 and p_two_sided = 0.039871242369834525.
- These agree with engineering's 60-digit 0.019935621184917242 to about 1e-15.
- The reference is low by relative 3.8043e-10 (absolute 7.58e-12).

**Where 3.8e-10 comes from (fully explained).** The reference generator does not take the value from stats.py. It
integrates the density by Simpson's rule on [|t|, |t| + 200] with 200,000 steps. It then adds the far tail as
f(b)·b/df, the leading asymptotic term only (`tests/r6/stats/stats_reference.py:86-94`, used at :312, at 3190b5597).

At b = 203.49, df = 3:

| | value |
|---|---|
| Exact tail beyond b | 1.308570e-7 |
| Approximation | 1.308494e-7 |
| Error | -7.584e-12 absolute = -3.8043e-10 relative to p |

That matches the observed gap to 4 digits, so the Simpson error is negligible.

For `clusters_1` (df 4, t = 0.07598) the same term gives -3.3e-13 relative. Engineering's note says 3e-12. Research
gets 3.3e-13 (closed form for even ν: A = sinθ(1 + cos²θ/2), θ = atan(t/2)). Please recheck that figure.

**Consistent with the stated precision? Yes.** "closed" means |got - want| ≤ 1e-6 absolute: `TOLERANCE = {"closed":
1e-6, ...}` at `stats.py:1946`, applied as an absolute difference in `_close` (`stats.py:2095-2101`) through
`check_reference` (`stats.py:2125`). The error of 7.6e-12 is about five orders of magnitude inside that tolerance.

**Classification: reference-data precision (no product, stats.py or oracle defect).**
- Do not restate the reference value. MG-721 fixture hashes are preserved under the CLAUDE.md fixture rule, and the
  value is correct to its stated precision.
- Do not change its tolerance.

**Tolerances.**
- Three-way parity (product, stats.py, oracle): keep the declared rel 1e-10 for Student-t p values (data-model.md:8 at
  3ee5ad548). All three agree to 1e-15 today. It may be tightened later, never widened.
- Against MG-721 generated values (not published ones): use the file's stated class, 1e-6 absolute, never a relative
  tolerance tighter than the generator's accuracy. Published anchors keep their own tolerance (student_sleep_data:
  5e-5).
- Oracle Student-t goldens: hand values from the closed forms for small df at rel 1e-12, or the declared rel 1e-10.
  Never take an MG-721 generated tail as a golden.

**Contract sentence (oracle PROTOCOL.md, reference provenance):**
> "MG-721 reference values marked `closed` are accurate to their stated tolerance, 1e-6 absolute (stats.py TOLERANCE);
> Student-t tail values generated by `stats_reference.py` use Simpson integration plus a leading-order far tail and
> are accurate to about 1e-11 absolute. Parity and oracle goldens compare against exact closed forms or against the
> other programs, and compare against such generated values only at the stated 1e-6."

---

## 5. MG-1083j: spec decision on TOST and `equivalence_outcome` coverage

**What exists at 3190b5597.**

stats.py definitions:
- `ALPHA_TOST = 0.05` (:699).
- `equivalence_outcome` (:702-708) has 4 labels: "difference", `"equivalent within +/-" + %g margin`, "difference but
  within margin", "inconclusive".
- `_inside` (:724-725): the open interval, -m < low and high < m.
- `tost_paired` (:750-766): Wilcoxon one-sided tests on d + m and d - m. p_tost is the larger p. Equivalent iff
  p_tost < 0.05 **and** the exact HL 90% interval lies inside (-m, m). Different iff the two-sided Wilcoxon p < 0.05.
- `tost_proportions` and `tost_paired_proportions` (:777-791): equivalent iff the Newcombe 90% interval lies inside
  (-m, m); different iff the 95% interval excludes 0; no p values.
- `tost_correlation` (:793-813): Fisher z with SE 1/sqrt(n - 3) (Pearson) or sqrt((1 + r²/2)/(n - 3)) (Spearman,
  Bonett and Wright 2000); equivalent iff p_tost < 0.05; margin in (0, 1); not estimable at n ≤ 3 or |r| = 1.

MG-721 reference (`tests/r6/stats/reference/tost.json`): 2 `tost_paired` cases only. They expect p_lower, p_upper,
p_tost and interval90. There is no reference for `equivalent`, `different`, `outcome` or the three other variants.

**Recommendation.**

1. **Spec decision: adopt the product's conventions as the written contract**, as in PD-03, rather than redesign
   them. They follow the standard two one-sided tests: equivalence at level α iff the 1 - 2α interval lies inside the
   margin (Schuirmann 1987). The contract must state these choices explicitly:
   - **Margin:** in the estimate's own units (difference of proportions, rho, paired-difference units). It must be
     finite and greater than 0. A correlation margin must be below 1 and is transformed by atanh.
   - **Boundaries:** inside means strictly inside (-m, m). An interval end equal to ±m is not equivalent. p < 0.05 is
     strict.
   - **Paired:** equivalent requires both p_tost < 0.05 and HL90 inside. When the two disagree, the row is not
     equivalent. Recommended: record a `criteria_disagree` flag so the disagreement is visible.
   - **"Different":** two-sided Wilcoxon p < 0.05 (paired), the 95% interval excluding 0 (proportion kinds), or the
     Fisher z two-sided p < 0.05 (correlation).
   - **Not estimable:** equivalent = false and different = false. The label is "inconclusive" with a `reason`, which
     separates "no data" from "inconclusive". Parity compares the reason's presence.
   - **Label:** the four strings exactly, with the margin formatted by C `%g` (6 significant digits).
2. **Coverage order** ("oracle before first primary use", r8-oracle-coverage-ruling.md:36):
   - (a) `equivalence_outcome`, now: a 4-row truth table with exact strings plus %g cases (0.1, 0.05, 1e-07). No
     arithmetic, under 0.5 h.
   - (b) `tost_proportions`, `tost_paired_proportions`, now: interval inclusion on the oracle's Newcombe methods, which
     already exist (`newcombe_unpaired_score` was added in MG-1083j, `newcombe_paired_score` in MG-1048). Goldens
     should include an interval end exactly at ±m.
   - (c) `tost_correlation`, now: closed form. Add a property row: equivalent ⇔ the 90% tanh interval lies inside
     (-m, m). For this symmetric z test that equivalence holds by construction, and it is the cheapest check that the
     p and interval code agree.
   - (d) `tost_paired`, with the exact HL interval follow-up (`hlExactInterval`, not in the oracle today), and before
     E63 runs (sealed) or any entry registers a paired TOST as a primary.
   - Engineering estimates 3-4 h for all of them together (findings.md:54).
3. **RC1 is not blocked.** E02, E17 and E31 use TOST in secondary off-target rows only. No support rule reads a TOST
   outcome (r8-oracle-coverage-ruling.md:36).
4. **Sources** (from memory, not opened in this session; confirm before citing in the PROTOCOL):
   - Schuirmann 1987, J Pharmacokinet Biopharm 15(6):657-680.
   - Bonett and Wright 2000, Psychometrika 65(1):23-28 (Spearman Fisher-z variance (1 + r²/2)/(n - 3)).
   - Newcombe 1998, Stat Med 17:873-890 (unpaired) and 17:2635-2650 (paired).
   - Wellek, *Testing Statistical Hypotheses of Equivalence and Noninferiority*, 2nd ed. 2010 (nonparametric paired
     equivalence).

**Contract sentence (MG-721 TOST contract, oracle PROTOCOL.md):**
> "Equivalence is declared iff the 90% interval of the estimate lies strictly inside (-m, m) (and, for
> `tost_paired`, the larger one-sided Wilcoxon p is below 0.05 as well); difference is declared by the two-sided
> test or 95% interval named per variant; `equivalence_outcome` maps (different, equivalent) to the four fixed labels,
> margin printed with %g; a non-estimable input gives equivalent = different = false, outcome `inconclusive`, with a
> reason."

---

## 6. MG-1109 FR-005 ("T_W = T_S minus scope", P06) and MG-1046 counting units

### 6a. MG-1109 FR-005

**Facts.**
- FR-005 says "T_W = T_S minus its `"scope":""` member byte for byte" (`specs/1109-.../spec.md:183` at fe5e667ba and
  a37e54f48).
- The clarification (spec.md:34-35) and FR-009 (:191) put the lock-refusal repair line in T_S only.
- The goldens (`tests/fixtures/scoped/T_S.golden`, `T_W.golden` at a37e54f48) have:
  - line 1: the canonical `{"system_sha256", "user"}` object with slots blanked;
  - then one JSON-string line per registered repair text: T_S has 2 (compile error, lock refusal), T_W has 1 (compile
    error).
- Engineering's reading (plan.md:94-101; open task T024, tasks.md:70): FR-005 holds for line 1 only.

**Ruling: engineering's reading is correct, and it is what research designed.**
- design-gap-routes.md 6.3 (lines 449-454 on research/paper) states both rules. Removing the one member from blanked
  T_S gives blanked T_W exactly. The repair text is part of the template, and "W registers the compile-error text
  only".
- FR-005 as written is literally false for the whole template file. That is a wording defect, a spec ambiguity with no
  FR or SC id change, so it needs an `mg_ledger wording` note (cycle-time rule 4), not a re-gate.

Checked on the goldens:
- Sorted keys put `"scope":""` last in the user object, so the removed bytes are exactly `,"scope":""` (with the
  leading comma). The rest of line 1 is equal.
- T_W's repair line equals T_S's first repair line.

Two notes for P06:
1. The template carries the system turn as its sha256, not its text (plan.md:95-97). Research accepts this: the hash
   binds the text, and it keeps the single-source schema hash rule. But design-gap-routes 2.1 said "system and user
   turn". P06 must therefore register the system text's sha256 (4539a655…229c) and the text itself, and
   `first_request_sha256` must stay over the full system text (plan.md:94).
2. S-nolock records T_S, including the lock-refusal line it can never use. This is correct, because S-nolock sends
   S's stored bytes (design-gap-routes S9-9).

**Replacement FR-005 (wording note):**
> "FR-005: T_S and T_W goldens MUST be checked in. Line 1 of T_W (the blanked first request) equals line 1 of T_S
> with the bytes `,"scope":""` removed, byte for byte; the repair lines follow line 1: T_S carries the compile-error
> line and then the lock-refusal line, T_W carries only the compile-error line, byte-equal to T_S's."

### 6b. MG-1046 counting units

**Facts.**
- The diagnostics are defined per event (spec.md:27-30 at fe5e667ba): `boundary_crossing` counts melody **notes** and
  `offgrid_at_boundary` counts drum **onsets**. The MG-1045 `import_failed` check counts **artifacts**
  (`tools/evidence/kit/promote/regress.cpp:1-14` at a37e54f48).
- `regress` sums each over every attempt of every arm and seed into one `count` per run, plus a per-brief map
  (regress.cpp:83-137; data-model.md:10-11). One note or onset per section per attempt gives "144 per diagnostic =
  24 sections x 3 seeds x 2 arms" (plan.md:99-102).
- `kit report` uses planned units = brief x seed (24 for v1, 30 for v2; spec.md:131-132, SC-004).

**Problem.** One report mixes three counting units: notes, onsets and artifacts. Its numbers also scale with the
number of arms, because the two identical test arms double every count, and that doubling has nothing to do with the
corpus. A reader may take 144 for a number of units or briefs. The counts serve as 0-versus-greater-than-0 detectors,
so no decision is wrong today, but the record cannot be read on its own.

**Ruling: spec ambiguity, resolved by naming units, without changing the counts.**
1. Each diagnostic row carries `unit` (`note`, `onset` or `artifact`) and `attempts` (the number of attempts
   scanned).
2. Each row also carries `attempts_affected`: the attempts with at least one finding. That is the only count a rate
   may ever be built on, with the planned attempts as denominator.
3. Arms are counted per arm and never pooled.
4. The report's group denominator stays planned units (brief x seed). Attempts are listed beside it, as plan.md:101-102
   already says.

**Contract sentence (MG-1046 FR-004 / `mg.kit.regress/1`):**
> "Each diagnostic reports raw event counts in its named unit (`note`, `onset`, `artifact`) per arm, with the number
> of attempts scanned and the number of attempts with at least one finding; counts are detectors, not rates, and any
> rate uses attempts with a finding over planned attempts, never events over units; arms are never pooled."

---

## 7. Paper v1 F1: `studio stats paired` has no rank-biserial r

**Facts.**
- The `mg.stats.paired/1` output schema (`src/cli/studio_stats.cpp:206-221` at 3190b5597) has `test_result` (the full
  stats.py Wilcoxon output, which includes `w_plus`, `w_minus`, `zeros` and `n`: `stats.py:167-175`), `hl`, `mde` and
  `tost`. It has no `rank_biserial` field.
- The product does compute r: `rankBiserial` in `src/analysis/experiment_stats_paired.cpp:318-321` and
  `src/analysis/paired_stats.cpp:115-118`. The study paths emit it: `comparative_benchmark.cpp:876`,
  `metric_validity.cpp:629`, `human_study.cpp:537`.
- The paper's §4.4 rule: "Paired tests are exact Wilcoxon signed-rank with rank-biserial r" (manuscript.md:458-459
  at research/paper). Its only r values come from earlier studies run on the paths that emit r: manuscript.md:854 and
  technical-report.md:1031 and 1319, from the MG-285 benchmark and the metric study.
- The RC1 fill crosswalk's `studio stats paired` row lists no r (rc1-fill-crosswalk.md:81).

**Does the paper need it?**
- **For v1 as written: no new number is needed.** Every r it prints comes from a path that emits r.
- **For v2 / RC1: yes, wherever a paired Wilcoxon result is reported under the §4.4 rule.** Either add r with its zero
  count, or have §4.4 say that RC1 tables give HL and W instead.
- r can be derived exactly from the command's own output: r = (w_plus - w_minus)/(w_plus + w_minus). This is the same
  expression as stats.py `rank_biserial` (:219-223) and the product. So the fill step can compute it without a product
  change.
- Research prefers a product field, so that the number is emitted and oracle-checked rather than computed in a script:
  `rank_biserial` plus `zeros` beside it in `mg.stats.paired/1`. This is a Round 8 change after the run window, with a
  parity row. The old `mg_oracle_stats` already has rank-biserial (rev10-fidelity-and-oracles.md:390). It is **not** a
  blocker.

**Formula.** The matched-pairs rank-biserial by the simple difference formula (Kerby 2014): r = f - u, the share of the
total rank sum on favourable minus unfavourable differences. With zeros dropped, W+ + W- = n(n+1)/2 = S (midranks keep
the sum), so r = (W+ - W-)/S = (W+ - W-)/(W+ + W-).

The rules the paper must state:
- (a) zeros dropped, the `wilcox` zero method; the zero count reported beside r (Round 6 plan MG-710 rule);
- (b) r = 0 when there is no non-zero difference is a convention (stats.py :221-223; register S116 "Decision"). Research
  prefers "not estimable" in prose for that case;
- (c) under `zero_method: "pratt"` the command's w_plus and w_minus are sums of Pratt ranks, so the same expression is
  **not** Kerby's r. The paper reports r only from `wilcox` runs, or names the variant.

**Primary source details and what is unverified.**
- Dave S. Kerby (2014), "The Simple Difference Formula: An Approach to Teaching Nonparametric Correlation",
  *Comprehensive Psychology* 3, article 11.IT.3.1, doi:10.2466/11.IT.3.1. The bibliographic record was checked through
  Crossref per source-register.md S116 (:434-440).
- **Unverified:** the register says "article text not read". The matched-pairs form above is stated from standard
  usage and from the algebra in this section, not from Kerby's page. Before the paper cites Kerby for this exact form,
  someone must read the article (it is open access as far as research recalls) and record the page or section of the
  Wilcoxon example. The algebraic identity for the zeros-dropped case is verified here. The attribution of the
  matched-pairs form to Kerby is not.

**Contract sentence (`mg.stats.paired/1`, when the field is added):**
> "`rank_biserial` = (W+ - W-)/(W+ + W-) over the non-zero differences with mid-ranks (matched-pairs simple difference
> formula, Kerby 2014), reported with `zeros`; null with reason `no non-zero differences` when W+ + W- = 0; under
> `zero_method: pratt` the field is `rank_biserial_pratt` and named as a variant."

The null case breaks the 0 convention of stats.py. If research's preference is accepted, stats.py and the product
change together after the window, with a wording note. Otherwise keep 0 and state it as a convention.

---

## Summary

| Item | Value or finding | Class | Action |
|---|---|---|---|
| PD-01 Wilson low at k = 0, n = 300 | Exactly 0 (c = h analytically). The product's 2^-60 is 1 ULP of the centre, from different rounding paths; max(0, ·) clamps only negatives. The same 1-ULP gap at k = n gives 0.9999999999999999. | product defect (numerical, no decision effect) | Exact boundary sentence; product and stats.py fix after the window; goldens; PD-01 stays KNOWN until then; add PD-01b (k = n); no tolerance change |
| PD-02 binomial p at n = 0 | Degenerate Binomial(0, p0) gives 1, but no data exist | spec ambiguity | Null with "no trials" (matches Wilson, rule of three, Clopper-Pearson and Holm's not-run rule); oracle adopts the rule; McNemar b + c = 0 → 1 stated beside it |
| `mg.stats.indices/1` | Invented by the lead's R10 decision, contrary to clarification spec.md:25-27 | spec change | Accept for the oracle; record a dated amendment; pin the non-empty-cluster index space, the undefined-resample rule, canonical bytes and an optional data_sha256; product bounds not oracle-checked until a product export exists |
| MG-1083j F1 | Exact p_greater 0.0199356211849173; reference low by rel 3.80e-10 (7.6e-12 abs), fully explained by the generator's leading-order far-tail term; within "closed" = 1e-6 abs | reference-data precision | Leave the reference unchanged; parity keeps rel 1e-10; compare MG-721 generated values only at 1e-6 abs; recheck the "3e-12" for clusters_1 (research gets 3.3e-13) |
| TOST / equivalence_outcome | Product conventions are standard (Schuirmann) but unwritten; reference covers tost_paired p values only | spec decision | Write the conventions as contract; oracle (a) outcome table, (b) proportion TOSTs, (c) correlation TOST now; (d) tost_paired with the HL exact interval, before E63 or any primary use; RC1 not blocked |
| MG-1109 FR-005 | Engineering's reading (line 1 only; lock-refusal line in T_S only) matches design-gap-routes 6.3 | spec wording | Wording note with the replacement FR-005; P06 registers the system text and its sha256 |
| MG-1046 counting units | One report mixes notes, onsets and artifacts, summed over arms | spec ambiguity | Add unit, attempts, attempts_affected; no pooling of arms; rates only per attempt |
| Paper F1 rank-biserial | v1's r values come from paths that emit r; RC1 `studio stats paired` gives w_plus and w_minus, so r is derivable exactly | paper wording plus Round 8 product field (not a blocker) | State zeros-dropped r with its zero count; add a product field after the window; read Kerby 2014 before citing the matched-pairs form (unverified) |

Unverified items, all flagged above:
- R and SciPy behaviour at n = 0;
- the A&S equation numbers;
- the Schuirmann, Bonett-Wright, Newcombe and Wellek page details;
- the Kerby 2014 article text.

None of them changes a classification.
