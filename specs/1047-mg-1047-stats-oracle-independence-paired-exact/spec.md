# Feature Specification: Independent statistics oracle, part a: independence guard, paired exact methods and proportions (MG-1047, F33-a)

**Feature Branch**: `round8/mg-1047-1050-oracles` (group G12 agent, plan group G11; spec folder
`specs/1047-mg-1047-stats-oracle-independence-paired-exact`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze now; implement waits until the lead reports MG-1026 done and names the
commit to merge)

**Input**: User description: "MG-1047 (Round 8 F33-a, group G11, Wave 2): independent native statistics oracle, part
a. Acceptance R8F33-AC01 (independence: planted product include or link rejected by the configure/build guard,
separate authorship documented, no portable_math.h), R8F33-AC02 (paired exact: hand-worked paired sample with ties
and zeros, Wilcoxon signed-rank and sign test exact p and Hodges-Lehmann estimate; planted wrong tie handling caught;
goldens), R8F33-AC03 (proportions: zero/all successes and small contingency tables, Wilson, Clopper-Pearson, rule of
three, exact binomial, exact McNemar, Fisher exact; invalid n/count refused; goldens)."

Plan entry: `docs/lab/engineering/rounds/round8/round8-plan.md` MG-1047 (Dependency MG-1015, MG-1026; files
`tests/oracles/stats_methods/**`, `cmake/OracleIndependence.cmake`; shared file order S18, first writer). Master
plan: R8F33 and the F33 acceptance references (`round8-master-plan.md` section 6). Research rules R1-R7:
`docs/lab/round8/oracle-independence.md`. The F33 planning note (round8/plan-g3-f19,
`docs/lab/engineering/rounds/round8/planning/F33-native-stats-oracle.md`) is folded into this spec and the plan; it
is not copied anywhere permanent.

## Background

The project's experiment statistics (the C++ port of `scripts/experiments/stats.py`, Round 7) are checked today
only against `stats.py`, from which they were translated line by line. An oracle that shares the algorithm of the
code it checks tends to be wrong in the same way. Round 8 replaces that Python oracle with an independent native one
that shares no code, no tables and no derivation with the product: written from the cited statistical literature
and hand calculation, using a different algorithm wherever one exists, and anchored by small hand-checked goldens
that both the oracle and the product must reproduce.

This feature delivers the first part: the separate oracle program with the paired exact methods and the proportion
methods, the goldens for them, and extensions of the oracle independence guard for the oracle-to-product direction
(the product-to-oracle direction is MG-1026's `governance.r8_oracle_contamination`). Multiplicity adjustments,
bootstrap and the three-way parity against the product and `stats.py` are MG-1048. Nothing in the product statistics
or in `stats.py` changes.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (lead decision under the owner's standing rule),
to be confirmed by research's R7 review before implement.

- Q: How is the two-sided exact p of the Wilcoxon signed-rank and sign tests formed? → A: Twice the smaller one-sided
  tail, capped at 1 (FR-004, FR-005); this is the convention the MG-721 case argument/expect layout shows
  (p_two_sided = 2 x p_greater in `wilcoxon_signed_rank_exact.json` case diffs_0), taken from the case files only.
  (Amended, research protocol review 2026-12-09 via PM, S6: the convention is cited to Hollander, Wolfe and Chicken
  2014 §3.1; the MG-721 case file is a consistency check only, since it belongs to the checked side.)
- Q: Do zero differences enter the Hodges-Lehmann estimate? → A: Yes. The estimate uses every difference, zeros
  included, and for an even number of Walsh averages it is the mean of the two middle values (FR-006).
- Q: What happens to Wilcoxon samples above the enumeration limit? → A: (superseded by the research protocol review
  answer below) Refused above 25 non-zero differences.
- Q: How precisely must the bisection intervals (Clopper-Pearson) converge so the 1e-12 tolerance is meaningful? →
  A: Bisection runs until the bracket is no wider than 1e-15 relative (or 200 halvings), so the stated 1e-12
  tolerance leaves margin and is never widened (FR-007, FR-010).
- Q: Which tolerance applies to the "same p" comparison inside the two-sided small-p-value method (binomial,
  Fisher)? → A: A probability counts as "no larger than the observed one" when it is at most the observed probability
  times (1 + 1e-7), the convention of the cited R `binom.test`/`fisher.test` documentation; the factor is a cited
  constant on the allow-list (FR-007). (Amended, research protocol review 2026-12-09 via PM, S7: the protocol labels
  it "convention of R, secondary source", not a primary definition.)

### Session 2026-12-09 (research objection 2026-12-09 via PM, NS-10-1)

- Q: Must the oracle cover the paired Newcombe interval? → A: Yes (research objection 2026-12-09 via PM): new method
  `newcombe_paired_score`, Newcombe 1998 method 10 (hybrid score, no continuity correction), the headline method of the
  new study; derived from the paper only, never from product code (FR-017).
- Q: Must the Hodges-Lehmann interval be covered, and which variant? → A: Yes (research objection 2026-12-09 via PM):
  new method `hodges_lehmann_ci`, the Wilcoxon-inverted interval from normal-approximation ranks with zeros kept
  (Hollander and Wolfe, large-sample form), no tie correction, level 0.95 only (FR-018); the estimate itself stays
  `hodges_lehmann` (FR-006).
- Q: Is Pratt's zero handling kept? → A: Yes (research objection 2026-12-09 via PM, unchanged): `pratt` beside `wilcox`
  in FR-004, with explicit goldens for both rules.
- Q: Which extra goldens does NS-10-1 require here? → A: (research objection 2026-12-09 via PM) a Wilcoxon all-ties
  case (every |d| equal), a Hodges-Lehmann interval case whose interval is [0, 0] (all differences zero), at least 4
  Newcombe cases (no discordance, one-sided discordance, a zero marginal giving phi = 0, a general table), and one
  planted wrong value for each new method (FR-009, FR-012).
- Q: What does the oracle do for a level other than 0.95 or a too-small sample in the new interval methods? → A: Level
  other than 0.95 is refused (exit 5, field `level`) since both use the cited 97.5% quantile; `hodges_lehmann_ci`
  with C < 1 (n too small) gives null bounds with reason "n too small for the normal-approximation interval";
  `newcombe_paired_score` with n = 0 gives null bounds with reason "n is 0" (FR-017, FR-018).

### Session 2026-12-09 (research protocol review 2026-12-09 via PM)

- Q: Does this feature cover review item S1 (paired Newcombe, HL interval)? → A: Yes: `newcombe_paired_score`
  (FR-017) and `hodges_lehmann_ci` (FR-018, the Wilcoxon-inverted interval, not only the estimate) are here; BCa with
  the below-20 percentile fallback is in MG-1048 (its FR-015).
- Q: How does the oracle handle Wilcoxon samples larger than 25 non-zero differences, since study contrasts have n of
  60 or more? → A: (S2) A second exact method: the null distribution of W+ by direct polynomial multiplication over
  the doubled ranks (each rank multiplies the generating function by (1 + x^(2r)) / 2), cited to Hollander, Wolfe and
  Chicken 2014 §3.1 and Wilcoxon 1945, for 26 to 500 non-zero differences; full enumeration stays the method up to 25
  and is the cross-check: for every golden with at most 25 non-zero differences the contract also runs the polynomial
  method and requires agreement within relative 1e-12. Above 500 the sample is refused (exit 5, `diffs`). Result field
  `algorithm` (`enumeration` or `polynomial`) (FR-004, FR-010).
- Q: How are the goldens anchored outside the oracle author's own working? → A: (S3) At least one golden per method
  group (paired, Hodges-Lehmann, proportions, paired Newcombe) carries a cited published value with source and table
  or page in `citation`; a published value is cited only from a source the author actually read; where none was read
  the golden says `"published_anchor": "not reached"` and the gap is listed in the protocol and reported to research.
  Large-n Wilcoxon goldens also hold checkable invariants (the two tails add to 1 plus the point mass, symmetry about
  n(n+1)/4) (FR-009).
- Q: Who rules on a difference between the oracle and the product or a golden? → A: (S4) The protocol's Divergence
  section: engineering classifies by the written definition (product defect, oracle defect, spec ambiguity) and
  proposes; research rules; an oracle defect is fixed only under a dated deviation entry with all legs rerun; no
  silent golden or oracle edit; no tolerance widening (FR-019).
- Q: Which shared code and build paths does the protocol declare? → A: (S8 and research interim criteria note,
  provisional) The protocol names `tests/oracles/metric_family/json.cpp` as shared oracle test code (allowed under
  R1); the oracle's sources and target use no product compile definitions, forced includes or product include
  directories and read no product data files (FR-020). The guard hardening for those gaps is a separate backlog row.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A contaminated oracle cannot pass the independence guard (Priority: P1)

A reviewer wants proof that the new statistics oracle cannot quietly start sharing product code or numbers. The
independence guard reads every oracle program's build description and sources and rejects a product library link, a
product include folder, an include of a product header (by path, or by the name of a product statistics or
portable-math header wherever it lives), and a critical numeric constant copied from the product statistics sources.
Planted cases prove each rule fires. The oracle's authorship record says who wrote it, from which cited sources,
and which product and Python files were not read.

**Why this priority**: R8F33-AC01 and research rules R1, R5 and R7. Without it the oracle's values carry no weight.

**Independent Test**: Run the independence check (CTest `governance.oracle_independence`) on the repository: the
real oracle list (now including the statistics methods oracle) is clean and every planted case is reported.

**Acceptance Scenarios**:

1. **Given** the real oracle targets, **When** the guard runs, **Then** it reports 0 defects and counts the new
   statistics methods oracle among the checked targets.
2. **Given** a planted oracle target that links a product library, **When** the guard runs, **Then** it reports a
   product link defect naming the target and the library.
3. **Given** a planted oracle source that includes the product portable-math header by its file name from a local
   copy (not through the `midigenesis/` path), **When** the guard runs, **Then** it reports a forbidden product
   header name defect naming the source and the header.
4. **Given** a planted oracle source containing a long numeric literal that also appears in the product statistics
   sources and is not on the cited-constant allow-list, **When** the guard runs, **Then** it reports a shared
   constant defect naming the source, the literal and the product file.
5. **Given** the authorship record of the statistics methods oracle, **When** the guard runs, **Then** it fails if
   the record is missing or lacks the author, the sources read, the files not read or the date.

---

### User Story 2 - Paired exact methods reproduce hand-worked goldens, including ties and zeros (Priority: P1)

A statistician gives the oracle small paired samples with tied absolute differences and zero differences and checks
the exact Wilcoxon signed-rank result (positive rank sum and exact one- and two-sided p), the exact sign test, and
the Hodges-Lehmann estimate against values worked out by hand and written into the golden table before the code
existed. A planted defect in tie handling must make a golden fail.

**Why this priority**: R8F33-AC02. Paired exact tests are the main decision rule of the experiments.

**Independent Test**: Run the oracle contract check (CTest `oracle.stats_methods_contract`): every paired golden
matches exactly; the planted tie-handling defect run fails at least one golden; every planted wrong expectation is
rejected.

**Acceptance Scenarios**:

1. **Given** a hand-worked sample with no ties and no zeros, **When** the oracle computes the Wilcoxon signed-rank
   test, **Then** the positive rank sum and the exact p values equal the golden exactly (they are rationals with a
   power-of-two denominator).
2. **Given** a sample with tied absolute differences, **When** the oracle computes the test, **Then** tied values get
   their average (mid) rank and the exact p values come from the permutation distribution of those mid-ranks, equal
   to the golden.
3. **Given** a sample containing zero differences, **When** the oracle computes the test under each zero rule
   (zeros dropped before ranking, or zeros ranked and then given no sign), **Then** the results equal the goldens for
   that rule.
4. **Given** the same samples, **When** the oracle computes the sign test (zeros dropped), **Then** the counts and the
   exact binomial p values equal the goldens.
5. **Given** a sample, **When** the oracle computes the Hodges-Lehmann one-sample estimate, **Then** it equals the
   golden median of the pairwise (Walsh) averages; **and When** it computes the Hodges-Lehmann interval, **Then** the
   bounds equal the golden Walsh order statistics, including the all-zero sample whose interval is [0, 0].
6. **Given** the oracle run with the planted tie-handling defect switched on (ordinal instead of mid ranks), **When**
   the contract check compares it with the goldens, **Then** at least one tie golden fails and the check reports the
   defect as caught.

---

### User Story 3 - Proportion methods reproduce boundary goldens and refuse invalid counts (Priority: P1)

A statistician checks intervals and exact tests for proportions at their boundaries: zero successes, all successes,
small two-by-two tables, and discordant-pair counts. Invalid counts are refused with a named field instead of
producing a number.

**Why this priority**: R8F33-AC03. Proportion intervals and exact tests decide many experiment claims, and their
boundary cases are where implementations differ.

**Independent Test**: Run `oracle.stats_methods_contract`: every proportion golden matches within its declared
tolerance, and every invalid-input case is refused with exit code 5 naming the field.

**Acceptance Scenarios**:

1. **Given** 0 of n and n of n successes, **When** the oracle computes the Wilson score interval, the
   Clopper-Pearson exact interval and the rule-of-three upper bound, **Then** the bounds equal the goldens (exact 0
   or 1 at the closed boundary; the open boundary within the declared tolerance).
2. **Given** k of n successes and a null proportion, **When** the oracle computes the exact binomial test, **Then**
   the one-sided and two-sided p values equal the goldens.
3. **Given** discordant counts b and c, **When** the oracle computes the exact McNemar test (one- and two-sided),
   **Then** the p values equal the goldens, including b = c = 0.
4. **Given** a small two-by-two table, **When** the oracle computes Fisher's exact test, **Then** the one- and
   two-sided p values equal the goldens.
5. **Given** a negative count, a success count above n, or a table cell that is negative or not an integer, **When**
   the oracle is asked for any proportion method, **Then** it exits with code 5 and names the offending field.
6. **Given** n = 0, **When** the oracle computes the Wilson interval or the rule of three, **Then** it reports the
   result as undefined (null bounds with a reason) rather than inventing a number.
7. **Given** a paired two-by-two table (a, b, c, d), **When** the oracle computes the paired Newcombe interval, **Then**
   the difference (b - c) / n and both bounds equal the hand-worked goldens within relative 1e-12, including a table
   with a zero marginal (phi = 0) and a table with no discordant pairs.

---

### Edge Cases

- Empty paired sample, or a sample whose differences are all zero: Wilcoxon and sign test report n = 0 with p = 1
  for every alternative and the HL estimate undefined (null), never a division by zero.
- A Wilcoxon sample with 26 to 500 non-zero differences: the polynomial exact method (FR-004); above 500 refused with
  exit code 5 naming `diffs` and the limit, never silently switched to a normal approximation.
- Non-finite or non-numeric input values (JSON has no NaN token, so a string such as "NaN" or a non-number in a
  numeric field, and a literal that overflows to infinity such as 1e999): refused with exit code 5 naming the field
  (for example `diffs[3]`); a file that is not JSON at all is exit code 3.
- A golden or expected file that is missing or not valid JSON, or whose sha256 differs from the manifest: the
  contract check fails and names the file.
- A planted wrong expectation that the check accepts: the check fails (the planted row must be rejected).
- A method name the oracle does not know: exit code 2 (usage) naming the method.

### Acceptance-to-test map

| Acceptance | Test (CTest) | Evidence |
|---|---|---|
| R8F33-AC01 independence | `governance.oracle_independence` (6/6 planted) | check output naming each planted defect |
| R8F33-AC02 paired exact | `oracle.stats_methods_contract` (paired goldens, tie defect run, planted rows) | golden table + check log |
| R8F33-AC03 proportions | `oracle.stats_methods_contract` (proportion goldens, refusal cases, planted rows) | golden table + check log |

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A separate statistics oracle program (`mg_oracle_stats_methods`) MUST exist under
  `tests/oracles/stats_methods/`, built from standard-library-only sources registered through the existing oracle
  target function, and MUST link no product target and include no product header (rule R1).
- **FR-002**: The oracle MUST take a method id and a case file and print one result per case as JSON, with exit codes
  0 ok, 1 internal error, 2 usage, 3 input/output, 5 validation (the field named on standard error), the same table
  as the other oracles. It MUST accept the MG-721 reference case layout (`{"cases": [{"name", "args", ...}]}`, the
  argument names of `tests/r6/stats/reference/*.json`) so MG-1048 can run it on those files unchanged.
- **FR-003**: Method ids in this feature (11): `wilcoxon_signed_rank_exact`, `sign_test`, `hodges_lehmann`,
  `hodges_lehmann_ci`, `wilson_ci`, `clopper_pearson_ci`, `rule_of_three`, `exact_binomial`, `exact_mcnemar`,
  `fisher_exact`, `newcombe_paired_score`. Ids equal to MG-721
  validated method ids where one exists. Arguments and result fields per method are listed in data-model.md; result
  names equal the MG-721 names (`w_plus`, `p_greater`, `p_less`, `p_two_sided`, `estimate`, `low`, `high`, `upper`,
  `p`) where they exist.
- **FR-004**: The exact Wilcoxon signed-rank p values MUST be computed by full enumeration of all 2^n sign
  assignments over the (mid-)ranks (rule R2: a different algorithm from the product's recursion), for n up to 25
  non-zero differences, with exact rational results reported as decimal numbers, and for 26 to 500 non-zero
  differences by the polynomial method (the W+ generating function as the product over doubled ranks of
  (1 + x^(2r)) / 2, coefficients in double; research protocol review S2), refused above 500; field `algorithm`; mid-ranks for tied absolute values;
  two-sided p = twice the smaller one-sided tail, capped at 1; two zero rules: `wilcox` (zeros dropped before
  ranking, the default) and `pratt` (zeros ranked, then excluded from the signed sum).
- **FR-005**: The sign test MUST drop zeros and compute exact binomial(n, 1/2) tail probabilities by integer
  enumeration; the two-sided p is twice the smaller tail, capped at 1.
- **FR-006**: The Hodges-Lehmann one-sample estimate MUST be the median of all n(n+1)/2 Walsh averages
  (d_i + d_j)/2 for i <= j over every difference (zeros included), computed by listing and sorting them (rule R2);
  for an even count it is the mean of the two middle values.
- **FR-007**: Wilson score interval at z = 1.959963984540054 (the 97.5% normal quantile, cited), Clopper-Pearson
  exact interval at a given level (default 0.95) by bisection on the exact binomial tail sums until the bracket is at
  most 1e-15 relative wide (at most 200 halvings), rule of three (upper = 3/n), exact binomial test (two-sided by
  the method of small p-values: the sum of the probabilities no larger than the observed one times 1 + 1e-7, cited),
  exact McNemar (the binomial test on b of b + c at 1/2; two-sided by the same small-p-value rule, which at 1/2
  equals twice the smaller tail capped at 1), Fisher's exact test on a two-by-two table by hypergeometric
  enumeration (two-sided by the method of small p-values). Every formula MUST cite its source in the source file.
- **FR-008**: Invalid inputs (negative counts, k > n, non-integer counts, non-finite numbers, a level outside (0, 1))
  MUST be refused with exit code 5 and one standard-error line `oracle stats methods: <case>: <field>: <reason>`.
  Empty but valid inputs are undefined, not refused: n = 0 for Wilson, Clopper-Pearson and rule of three gives null
  bounds with `reason: "n is 0"`; exact binomial with n = 0, McNemar with b = c = 0 and Fisher with an all-zero
  table give p = 1 for every alternative.
- **FR-009**: A golden table (`tests/oracles/stats_methods/contract/goldens/*.json`) MUST hold at least 6 paired
  cases (including at least two with ties, one all-ties, two with zeros under each zero rule, one empty, one all-zero),
  at least 2 large-n Wilcoxon cases (26 to 500 non-zero, with invariants), at least 3 Hodges-Lehmann interval cases
  (including the [0, 0] case), at least 12 proportion cases (including 0/n, n/n, b = c = 0 and at least two Fisher
  tables) and at least 4 paired Newcombe cases, with at least one cited published value per method group or a
  `published_anchor: "not reached"` note (research protocol review S3), each with its expected values worked out by hand or
  taken from a cited published table, the working or citation written in the case, before the oracle code exists
  (rule R3). The goldens MUST be pinned by a sha256 manifest checked by the contract test.
- **FR-010**: Every expected field of a golden MUST carry a declared tolerance (a field without one is a check error,
  so a comparison can never pass vacuously), declared in the golden file before the first run (rule R6), in one of
  four classes: exact (counts, rank sums, enumeration p values, decisions, rational p values), relative 1e-12
  (interval bounds from closed forms, square roots or bisection, and enumeration-versus-polynomial agreement),
  relative 1e-10 (polynomial-method p values for 26 to 500 non-zero differences: rounding accumulates over up to 500
  multiply-add passes), or the rounding of a cited published table (absolute
  half a unit of its last digit). Tolerances are never widened after a failure.
- **FR-011**: The oracle MUST have a planted-defect switch for tie handling (ordinal ranks) used only by the contract
  check; at least two tie goldens MUST be built so that ordinal ranks change their W+ or p (stated in their
  `working`); the check MUST show that with the switch on at least one tie golden fails, and with it off all pass.
- **FR-012**: The contract check MUST also hold planted wrong expectations (one field changed per row, at least one
  per method group) and fail unless every one is rejected.
- **FR-013**: The independence guard MUST be extended with (a) a forbidden product header name rule, applied to every
  oracle: an include whose file name is one of the product statistics or portable-math headers (`portable_math.h`,
  `python_math.h`, `experiment_stats.h`, `paired_stats.h`, `py_random.h`, `py_sum.h`) is a defect wherever the
  included file lives; and, for strict oracle folders only (a folder ending in `tests/oracles/stats_methods` or
  `tests/oracles/theory`, or under `tests/oracles/planted/strict_`; older oracles keep only the existing rules),
  (b) a shared constant rule: a decimal floating literal with 8 or more significant digits (normalised: suffix,
  sign, leading zeros, decimal point and trailing zeros removed) in a strict-folder source that also appears in a
  product statistics file (`src/analysis/experiment_stats*.cpp`, `src/analysis/paired_stats.cpp`,
  `src/core/portable_math.cpp`, `include/midigenesis/core/portable_math.h`, `include/midigenesis/core/python_math.h`,
  `include/midigenesis/analysis/experiment_stats.h`, `include/midigenesis/analysis/paired_stats.h`) is a defect
  unless listed, with its citation, on the folder's cited-constant allow-list; (c) an authorship record rule: the
  folder MUST hold a protocol file with non-empty author, date, sources read and files not read, and a table of the
  rule R2 case per method; the guard fails if it is missing or a field is empty.
- **FR-014**: Each new guard rule MUST have a planted case that the independence test reports; the test's pass line
  MUST state the number of planted cases detected out of the number planted, and the existing three planted cases
  MUST still be detected.
- **FR-015**: No file under `src/`, `include/`, `scripts/experiments/` (including `stats.py`) or the product test
  programs changes; MG-1026's product-to-oracle guard and its exception list are not edited.
- **FR-017**: `newcombe_paired_score` (Newcombe 1998, method 10): args `a, b, c, d` (both, first only, second only,
  neither; non-negative integers), n = a + b + c + d; theta = (b - c) / n; (l1, u1) and (l2, u2) the Wilson limits
  (FR-007) of p1 = (a + b) / n and p2 = (a + c) / n; phi = (a d - b c) / sqrt((a + b)(c + d)(a + c)(b + d)), and
  phi = 0 when that product is 0; delta = sqrt((p1 - l1)^2 - 2 phi (p1 - l1)(u2 - p2) + (u2 - p2)^2), epsilon =
  sqrt((u1 - p1)^2 - 2 phi (u1 - p1)(p2 - l2) + (p2 - l2)^2); low = theta - delta, high = theta + epsilon; result
  fields `diff`, `low`, `high`, `phi`; tolerance relative 1e-12.
- **FR-018**: `hodges_lehmann_ci`: args `diffs`, `level` (0.95 only); every difference kept (zeros included); W the
  sorted n(n+1)/2 Walsh averages; C = floor(n(n+1)/4 - z sqrt(n(n+1)(2n+1)/24) + 0.5) with z of FR-007 and no tie
  correction (Hollander and Wolfe, large-sample approximation); low = W_(C), high = W_(M + 1 - C) (1-based, M the Walsh
  count); result fields `estimate`, `low`, `high`, `c`, `walsh_count`; exact tolerance (order statistics of halves of
  input sums).
- **FR-019**: The protocol file MUST carry a Divergence section (research protocol review S4): classes product defect,
  oracle defect, spec ambiguity; engineering proposes with the written definition; research rules; an oracle defect
  is fixed only under a dated deviation entry and every leg is rerun; no silent golden or oracle edit; no tolerance
  widening. It also cites the two-sided convention to HWC 2014 §3.1 (S6) and labels the 1 + 1e-7 factor "convention
  of R, secondary" (S7).
- **FR-020**: The oracle's sources and CMake target MUST use no product compile definitions, forced includes or
  product include directories and read no product data files; the protocol names `tests/oracles/metric_family/json.cpp`
  as shared oracle test code (S8; research interim criteria note).
- **FR-016**: The oracle author MUST NOT read the bodies of the product statistics sources
  (`src/analysis/experiment_stats_*.cpp`, `paired_stats.cpp`, `portable_math.cpp`) or of `stats.py` while writing
  the oracle; the protocol file records what was read (cited literature, the MG-721 case argument names, the product
  header declarations already seen while planning) and what was not.
  The product lines research named for the paired Newcombe interval and the Hodges-Lehmann interval (research
  objection 2026-12-09 via PM) are not opened; FR-017 and FR-018 come from Newcombe 1998 and Hollander, Wolfe and
  Chicken 2014 only.

### Key Entities

- **Oracle method**: a method id, its arguments, its result fields, its algorithm, its cited source.
- **Golden case**: method id, arguments, expected result fields, per-field tolerance (exact or relative 1e-12),
  working or citation.
- **Planted case**: for the guard, a target or source that breaks one rule; for the contract, an expectation with one
  wrong field, or the tie-handling defect switch.
- **Authorship record (protocol file)**: author, date, sources read, files not read, rule R2 case per method.
- **Cited-constant allow-list**: literal, source citation, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The independence test reports 0 defects on the real oracle list and detects 6 of 6 planted cases (the
  existing 3 plus product header name, shared constant and missing authorship record).
- **SC-002**: The contract test passes with 100% of paired and proportion goldens matching (at least 27 cases), every enumeration-versus-polynomial Wilcoxon cross-check agreeing within relative
  1e-12, and
  100% of planted wrong expectations rejected.
- **SC-003**: With the tie-handling defect switched on, at least one golden fails and the contract test reports it
  caught.
- **SC-004**: Every invalid-input case (at least 6: negative n, k > n, non-integer count, NaN, level outside (0,1),
  Wilcoxon sample over 500 non-zero differences) exits with code 5 and names the field.
- **SC-005**: No product source, product header, `stats.py` or MG-1026 guard file changes (checked by the diff of the
  feature branch).
- **SC-006**: The contract test finishes within its 300-second test timeout (expected well under 60 seconds); no
  timing measurement is taken or reported (machine-load rule during the run window).

## Assumptions

- MG-1026 (merged on the lead's word) provides the product-to-oracle contamination guard; this feature only covers the
  oracle-to-product direction and does not duplicate it.
- Research's final oracle-independence criteria note is still owed; rules R1-R7 of `oracle-independence.md` are the
  criteria in force. The 8-digit threshold and the header name list are reversible defaults recorded for research
  review (R7) before implement.
- The oracle's JSON reader is the oracle family's own (`tests/oracles/metric_family/json.cpp`), recorded as shared
  oracle-side infrastructure, not product code.
- The Wilson z value and other true constants are written from the cited standard reference and placed on the
  cited-constant allow-list if they also occur in product sources.
- Exact p values are rationals k / 2^n (or hypergeometric ratios of integers); they are printed as shortest
  round-trip decimals so equal values print equally.
- Builds and tests run only through the build and test token wrappers, below normal priority, `-j 8`; no full ctest.
