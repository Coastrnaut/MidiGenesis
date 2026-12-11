# R7 second review: the written oracle PROTOCOL.md files (MG-1047..1050)

Date: 2026-12-10 (EST). Reviewer: research (doc-only).

- **Target:** origin/round8/mg-1047-1050-oracles at 90fe769c033ab5c14400aade43c77ec8b8adfdc4, read with `git show`. Nothing was built or run.
- **Files:**
  - `tests/oracles/stats_methods/PROTOCOL.md` (52 lines);
  - `tests/oracles/theory/PROTOCOL.md` (85 lines).
- **Measured against:** the first review (`r8-oracle-protocol-review.md`, items S1-S9 and the theory items) and the 400 USD study's methods (`study400-exploratory-design.md` rev c, l. 92-118).

## 1. Stats protocol: status of S1-S9

| Item | Status | Evidence at 90fe769c0 |
|---|---|---|
| S1 (blocker) study methods not in the oracle | **Partly fixed** | Paired Newcombe is now a method (`newcombe_paired_score`, Newcombe 1998 method 10). The Hodges-Lehmann interval is now a method (`hodges_lehmann_ci`, large-sample C, 0.95 only); this matches the study, which takes interval ranks from the normal approximation at n >= 60 (study400:104-106). BCa is still absent, and so is the percentile fallback below 20 non-zero differences. That is allowed only if they are listed as not in the oracle, which is S5, still open. |
| S2 Wilcoxon size limit | **Fixed** | Enumeration up to 25 non-zero differences; a generating-function product over doubled ranks from 26 to 500; refused above 500. The two methods cross-check each other up to 25, and both differ from the product's recursion (R2 case stated). |
| S3 published anchors | **Open (declared)** | "not reached" for all four groups; every golden is hand-worked. See section 3 for what research can supply. |
| S4 divergence ruling | **Fixed** | Section "Divergence": product defect, oracle defect or spec ambiguity; engineering proposes and research rules; an oracle defect is fixed only by a dated deviation and a full rerun; no tolerance widening. |
| **S5 coverage list** | **Open: no "Not in the oracle" section exists** | See section 2 for the text. |
| S6 two-sided convention | **Fixed** | Now cited to Hollander, Wolfe and Chicken 2014 section 3.1. |
| S7 1 + 1e-7 factor | **Fixed** | Labelled "the convention of R, secondary". |
| S8 shared code | **Fixed** | `tests/oracles/metric_family/json.cpp` listed as shared oracle test code. |
| S9 Monte Carlo SE | **Not applicable at this pin** | No Monte Carlo method is in the table. If MG-1048 adds one, the frozen formula and the 0.02 × width floor go in the protocol then. |

**New minors (stats):**

1. **Hodges-Lehmann zeros.** `hodges_lehmann` and `hodges_lehmann_ci` should say explicitly that zero differences are kept in the Walsh list and in n. The study keeps zeros for HL and drops them for the Wilcoxon p (study400:104, 116).
2. **Sources from memory.** The protocol says every method was "written from the author's knowledge of the cited literature" and that no paper was opened. That is honest and acceptable for R2, but it raises S3's weight. A misremembered formula would match a golden worked by the same author.
   - Newcombe method 10 is the most exposed: its interval combines two Wilson limits through a correlation correction.
   - One published worked value per group (section 3) closes this.
3. **The `n` field.** The Wilcoxon and sign-test results report `n` = non-zero differences. Good; the study's report must use the same reading.

## 2. S5: the text the lead asked for (quoted verbatim from the first review, `r8-oracle-protocol-review.md`:70-75)

> **S5. The coverage list is built on the wrong census.** 1048 FR-009 (l. 159) and US3 #4 (l. 113) list the 8 MG-721
> ids not in the oracle, plus BCa. The product has more methods than MG-721 has ids: `pairedRiskDifference`
> (paired Newcombe), `hlExactInterval`, the percentile-bootstrap HL, `bcaCi` (rev10:390, from
> `include/midigenesis/analysis/experiment_stats.h` at main). These would be silently uncovered.
> Fix: build the not-in-oracle list from the product's public statistics header declarations (allowed reading, 1047
> research R10), one line per function, each with a reason.

S1's fix adds: "Until then the coverage list (S5) must name all four as 'not in the oracle', and the study protocol must say the headline is product-only."

**What the stats PROTOCOL.md needs now** (one section, like the theory protocol's "Not in the oracle"):
- one row per public function declared in `experiment_stats.h` and `paired_stats.h` that the oracle does not compute, each with a reason;
- at least `bcaCi`, the percentile fallback below 20 non-zero differences, the percentile-bootstrap HL and `hlExactInterval`, unless the oracle's large-sample `hodges_lehmann_ci` is stated as the counterpart.

The study's report then labels the BCa mean-E interval "product only, not in the oracle". The headline is now covered (paired Newcombe), so the "headline product-only" sentence is no longer needed once that row exists.

## 3. Anchors research can supply (S3)

This is research work, doc-only, done before the study and not before T6. Research will propose one published value per group, with table and page, for engineering to add as cited goldens under an amendment:
- **Paired:** an exact Wilcoxon signed-rank critical value or tail probability from a published table.
- **Hodges-Lehmann:** a worked example from Hollander, Wolfe and Chicken 2014 section 3.2.
- **Proportions:** a Wilson and Clopper-Pearson example.
- **Newcombe:** the worked paired example in Newcombe 1998 (Statistics in Medicine 17:2635-2650).

Each value is read from the primary text and cited by page. None is used before the text is read.

## 4. Theory protocol

| Check | Status |
|---|---|
| Authorship, sources read, files not read | Present and specific. The product theory code and key-estimate code are listed as not read. |
| "Not in the oracle" table | Present: `bass_weight`, `final_root_boost`, the chord labeller, profile `as`, each with a reason. |
| `as` retirement | Present verbatim with exit 2, matching research's interim ruling. |
| Divergence | Present, with the same rule as stats. |
| Guard limits | Present. It states honestly that the guard cannot see the hand-typed profile table or an algorithm copied by reading. |
| Port fidelity | 3438/3438 against the Python reference on 573 dev fixtures, correctly called "port fidelity, not correctness". |

**Ruling on the `key.estimate` R2 exception: accepted, with three conditions.** The oracle uses the same Krumhansl-Schmuckler Pearson procedure and the same profile values as the product. So it is not an independent algorithm for that rule, only an independent implementation. That is acceptable because:
- the procedure is a short published one;
- its failure modes (rotation, correlation, ties, argmax) are what the hand goldens 12a, 12c and 12d and the planted rotation switch test;
- the profile values were cross-checked 48/48 against music21, Essentia and partitura.

The conditions:
1. No primary claim rests on product-oracle agreement for `key.estimate` alone. E52 judges key accuracy against labelled ground truth, not against the oracle.
2. The exception and these conditions are recorded in the protocol's Divergence section.
3. The upgrade stays open: read the primary tables (Krumhansl 1990 p. 30; Temperley 2007 Table 6.1, p. 86) and cite them beside the profile table.

**Minor (theory):** "Port fidelity" says the outputs were byte-identical, while "Known input-handling differences" says parity compares LF-normalised bytes. Say "byte-identical after LF normalisation" in the Port fidelity paragraph.

## 5. Verdict

- **Theory protocol: PASS**, with the `key.estimate` ruling above and one wording minor.
- **Stats protocol: NOT YET:**
  - S5 must be added (section 2);
  - S1's remainder (BCa and the fallback) is then covered by that list;
  - the three minors in section 1 are needed;
  - S3 stays open, with research supplying the anchors (section 3) before the 400 USD study.
- **No re-review needed for the S5 section.** If its rows are built from the two headers with a reason each, research checks the list at the next gate record.

## 6. Addendum (2026-12-10): S5 closure check at 6000b4aa0

- **Method.** I listed every function declared in `experiment_stats.h` and `paired_stats.h` at 6000b4aa0 (a declaration scan) and checked each name against the new "Not in the oracle (research second review S5)" table. **All declared names appear**, each with a covering oracle method or a reason. S5 is **closed**.
- **Coverage of the 400 USD study's three estimates:**
  - **Paired Newcombe** (`pairedRiskDifference`): covered by `newcombe_paired_score`.
  - **BCa and the percentile fallback below 20:** named as not in the oracle until MG-1048's `bca_ci` lands.
  - **HL interval:** correctly separated. `hlExactInterval` (exact interval, default level 0.90, experiment_stats.h:167) is not covered, and `hodges_lehmann_ci` is the normal-approximation interval at 0.95.
- **One item for the study's readiness, not for the oracle.** The study text uses the Wilcoxon-inverted interval with ranks from the normal approximation, at 95% (study400:104-106). That matches the oracle's `hodges_lehmann_ci`, but no product function is named for it.
  - Before the study, its analysis must name the product function it calls for the HL interval, and its level.
  - If that is `hlExactInterval`, the text (normal approximation, 95%) and the code (exact, 0.90 default) disagree, and the interval has no oracle.
  - **Fix, by the study's amendment:** either use `hlExactInterval` at level 0.95 and add an exact HL interval to the oracle, or state the normal-approximation interval and the product function that computes it.
  - This goes on the study400 readiness list (`study400-readiness.md`) as a check before the funding decision.
- **Still open:** S3 (published anchors; research supplies them before the study). The other items are closed.

## 7. Correction (2026-12-10, rulings §36 and its update)

- Line 15 calls the oracle's `newcombe_paired_score` "Newcombe 1998 method 10". Line 97 says the product's
  `pairedRiskDifference` is "covered by `newcombe_paired_score`". Both readings are wrong for method 10.
- At 90fe769c0 and at 6000b4aa0, tests/oracles/stats_methods/proportion.cpp (about lines 145-176) computes phi as
  `(a d - b c) / sqrt(product)`, a plain phi. That is Newcombe's method 8. The product function uses the same plain
  phi. So the oracle agrees with the product by repeating the same mislabel. It is not an independent check of
  method 10, and its goldens (newcombe_paired_score.json) hold method-8 values.
- This is the risk the S3 note in section 1 (item 2) named: a misremembered formula matched a golden worked by the
  same author. S3 therefore stays open, and the oracle's goldens must be replaced with the §36 goldens:
  (20,12,2,16), (35,14,0,1), (1,98,0,1), (27,0,0,27), margin-zero (54,0,0,0) and (0,30,0,0), negative phi (2,97,1,0).
- S1's Newcombe part is reopened: "partly fixed" holds for method 8 only. S5's closure stands for the declaration
  scan, but the Newcombe coverage row reads "covered for method 8; method 10 not in the oracle until MG-1129".
- The 400 USD study's oracle row stays blocked until the oracle is fixed (§36 update).
