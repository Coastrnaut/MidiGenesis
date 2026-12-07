# Feature Specification: `studio stats paired` (Wilcoxon, sign and permutation tests, Hodges-Lehmann, MDE and TOST)

**Feature Branch**: `feat/mg-898-902-stats-parity-1` (spec directory `899-mg-899-studio-stats-paired`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-899, Round 7 group G7a (Stats parity I), predecessor MG-898 (the determinism base: Python-equal math,
CPython sum, float printing, the random.Random port and the draw routines). Scope and acceptance:
docs/lab/engineering/rounds/round7/round7-plan.md section 6, MG-899; research conditions (a) and (e) (an entry
migrates only after every method it uses has passed its stats feature: MG-899 covers Wilcoxon, Hodges-Lehmann, TOST,
sign and permutation); docs/lab/paper/v2/equivalence-checklist.md section 1 (conditions 7 and 9). The command
replaces the copies of `one_sided`, `shift`, `mde_at` and `tost_row` in the experiment analyses (e02, e03, e43).

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): each question is answered with the recommended default and
recorded here as a reversible lead decision.

- Q: For which number of pairs is the MDE computed? → A: For the number of finite differences (zeros included), as
  the analyses' `mde_at(len(d))` does; the result names that n (FR-004).
- Q: What does the MDE report when the power is not reached within the search bound? → A: `reached` false, `value`
  the bound 5.0 and the e02 note "power <target> not reached for d <= 5 at n = <n>; the value is the search bound"
  (FR-004).
- Q: With clusters, what do the tests see? → A: The flattened finite values of all clusters in order (as the analyses
  pass them); only the Hodges-Lehmann interval uses the cluster bootstrap (FR-001, FR-003).
- Q: What happens when the permutation test is asked for a one-sided alternative? → A: Exit 2
  `studio.usage.params`: stats.py's permutation test is two-sided only, so a one-sided p would be invented (FR-009).
- Q: How do `--data FILE` and `--params` combine? → A: The file holds a JSON object of the same params; its keys fill
  the ones not given inline, and a key given in both exits 2 (FR-001).
- Q: How are params and result keys declared that the studio catalog schema subset cannot type (null entries, mixed
  shapes, exclusive bounds)? → A: (reversible lead decision, 2026-12-07, after the first full Release suite) The
  subset allows one type per value and no exclusive bounds. Inline `--params` use single-typed schemas (bounds as
  minimum/maximum; the open interval (0, 1) is still enforced by the command, exit 2); null or non-numeric list
  entries go in a `--data FILE`, which is merged after schema validation and handled as stats.py does; nullable or
  mixed-shape result keys are named in the output schema description under "Keys outside the schema subset", and the
  condition 9 key-presence check of the cli test reads that list as well as the declared properties.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One call gives every paired result an analysis needs (Priority: P1)

An experiment script (or a person at the command line) has paired differences between two arms. It needs the paired
test p values, the Hodges-Lehmann shift with its interval, the minimum detectable effect and the TOST outcome, with
exactly the numbers stats.py gives, without carrying its own copy of the helper code.

**Why this priority**: Entries e02, e17, e29, e43, e59 and others migrate only after this command reproduces
stats.py; it removes four duplicated helpers from the analyses.

**Independent Test**: `studio stats paired` on development and synthetic differences returns the same values as the
stats.py functions called on the same input (governance parity) and as the committed real captures (cli test).

**Acceptance Scenarios**:

1. **Given** a list of paired differences, **When** `studio stats paired --params '{"diffs": [...]}' --json` runs,
   **Then** the result holds n, zeros, the two-sided, greater and less p values of the Wilcoxon signed-rank test, the
   validated method id `wilcoxon_signed_rank_exact`, and the full stats.py test output, all equal to
   `stats.wilcoxon_signed_rank` on the same input.
2. **Given** `"test": "sign"` or `"test": "permutation"`, **When** the command runs, **Then** the p values and method
   id (`sign_test`, `permutation_test`) equal `stats.sign_test` and `stats.permutation_test`.
3. **Given** `"hl": true` (or `--hl`), **When** the command runs, **Then** the result holds the Hodges-Lehmann row
   (estimate, percentile bootstrap interval, resamples, seed, zeros) equal to `stats.hodges_lehmann`; with clusters
   the row equals the cluster-bootstrap form.
4. **Given** `"mde_power": 0.8`, **When** the command runs, **Then** the result holds the minimum detectable
   standardised effect of the one-sided Wilcoxon test at that power, equal to
   `stats.mde(lambda e: stats.power_wilcoxon(n, e, alpha)["power"], target)`, or the search bound with a note when the
   power is not reached.
5. **Given** `"tost_margin": m`, **When** the command runs, **Then** the result holds the paired TOST row equal to
   `stats.tost_paired(diffs, m)` (p_lower, p_upper, p_tost, the exact HL 90% and 95% intervals, outcome label).

---

### User Story 2 - The port reproduces the validation fixtures before anything uses it (Priority: P1)

The research reviewer needs proof that the C++ functions give the MG-721 reference values with the same method ids
before any script or entry calls the command.

**Why this priority**: Research condition (a): no window in which a bound method id lacks a validated function.

**Independent Test**: `core.r7_stats_paired` checks the C++ library against every case of the reference files
wilcoxon_signed_rank_exact, sign_test, permutation_test, hodges_lehmann and tost (tests/r6/stats/reference/*.json)
with the stats.py tolerance rule; `governance.r6_stats_parity` compares the command with stats.py on every one of
those cases plus synthetic cases.

**Acceptance Scenarios**:

1. **Given** the five reference files, **When** `core.r7_stats_paired` runs, **Then** every expected output is met
   within the case tolerance (closed 1e-6 unless the case names another) and the method ids match VALIDATED_METHODS.
2. **Given** the same reference cases and the synthetic cases, **When** `governance.r6_stats_parity` runs, **Then**
   every field of the command result equals the stats.py output exactly (same value bits, same int/float type,
   NaN and infinities as null).
3. **Given** a planted perturbation of one stats.py output, **When** the comparison runs, **Then** it is reported.

---

### User Story 3 - Bad input is refused, not guessed (Priority: P2)

A caller who passes an unknown test name, a non-positive TOST margin or no differences gets a clear usage error or
the stats.py "not estimable" result, never a made-up number.

**Why this priority**: The no-fabrication rule; analyses depend on the reason text.

**Independent Test**: cli cases with exit 2 and the empty and all-zero inputs.

**Acceptance Scenarios**:

1. **Given** `"test": "ttest"`, **When** the command runs, **Then** it exits 2 with `studio.usage.params` (unknown
   test) on both hosts.
2. **Given** an empty list, **When** the command runs, **Then** it exits 0 with `estimable: false`, the reason
   "no units" (the stats.py reason of an empty bootstrap) and the stats.py results of the empty input (p values 1.0,
   n 0).
3. **Given** only zero differences, **When** the command runs, **Then** it exits 0 with `estimable: false`, the reason
   "no non-zero differences" and the stats.py results (Wilcoxon n 0, p 1.0).
4. **Given** a margin of 0, a negative or a non-numeric margin, **When** the command runs, **Then** it exits 2 with
   the stats.py message "margin must be a positive number".

### Edge Cases

- More than 300 non-zero differences: the Wilcoxon normal approximation (tie and continuity corrected) as stats.py.
- The Pratt zero method above 300 differences: stats.py raises TypeError; the command reports exit 1
  `studio.stats.oracle_error` with that message instead of inventing a value (a stats.py defect, reported to
  research).
- More than 16 non-zero differences in the permutation test: 9,999 seeded random sign flips from the random.Random
  port, p = (1 + hits) / (flips + 1).
- Non-finite and non-numeric entries in the differences: dropped, as stats.py `_finite` does; booleans count as
  numbers as in Python.
- A one-difference input: no random draw in the bootstrap (stats.py `_draw` rule).
- An n too small for any exact HL interval: (-inf, inf) written as [null, null] with hl_order 0.
- Clusters given with empty clusters: empty clusters are dropped before the cluster bootstrap.
- Registered constants changed on the command line (`--resamples`, `--seed`, `--reps`): computed with the given value
  and listed in an `overrides` object (MG-898 FR-011).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats paired` MUST accept paired differences either as `diffs` (list of numbers) or as
  `clusters` (list of lists of numbers) through `--params` or a `--data FILE` JSON object, on both studio hosts
  (midigenesis_ws and midigenesis_studio_core), without a song. The `--data` object's keys fill the params not given
  inline; a key given in both exits 2. With clusters the tests use the flattened finite values in order.
- **FR-002**: The command MUST run the test named by `test` (wilcoxon, the default; sign; permutation) with the
  `zero_method` of stats.py (wilcox or pratt for Wilcoxon, drop or pratt for sign) and return n, zeros, p_two_sided,
  p_greater, p_less (null for the permutation test, which is two-sided only), `p` for the chosen `alternative`
  (two-sided, greater, less), the validated method id and the full stats.py test output under `test_result`. The permutation test draws its sign
  flips with `seed` (default MULTIVERSE_SEED 20261203, its own registered constant beside the bootstrap seed).
- **FR-003**: With `hl`, the command MUST return the stats.py `hodges_lehmann` row (percentile bootstrap, or cluster
  bootstrap when clusters are given) using `resamples` (default 10,000), `seed` (default 20261203) and `level`
  (default 0.95).
- **FR-004**: With `mde_power`, the command MUST return the stats.py MDE of the one-sided Wilcoxon test for the
  number of finite differences n (`alpha` default 0.05, `reps` default 10,000, power seed 20261203, search bound 5.0,
  tolerance 0.005), with `reached` false, the bound as value and the note "power <target> not reached for d <= 5 at
  n = <n>; the value is the search bound" when the power is not reached.
- **FR-005**: With `tost_margin`, the command MUST return the stats.py `tost_paired` row.
- **FR-006**: Every number MUST equal its stats.py counterpart bit for bit on the primary platform (the MG-898 base:
  Python-equal math, CPython sum, the random.Random port, the RandomStream draws); int and float types MUST match;
  NaN and infinities MUST be written as null.
- **FR-007**: The library functions MUST reproduce every case of the reference files wilcoxon_signed_rank_exact,
  sign_test, permutation_test, hodges_lehmann and tost with the stats.py check rule (`core.r7_stats_paired`).
- **FR-008**: `governance.r6_stats_parity` MUST compare the command result with stats.py on every reference case of
  these five methods and on synthetic cases (ties, zeros, Pratt, more than 300 pairs, more than 16 permutation pairs,
  clusters, TOST margins, MDE), field by field, and report a planted perturbation.
- **FR-009**: Missing input (neither diffs nor clusters, or both), a key given both inline and in the `--data`
  file, unknown `test`, `alternative` or `zero_method` values, a one-sided alternative for the permutation test,
  unknown params and a non-positive or non-numeric margin MUST exit 2 `studio.usage.params`; an unreadable or
  non-object `--data` file MUST exit 2 `studio.usage.data`; an empty or all-zero input MUST give `estimable: false` with the reason (FR text in User
  Story 3).
- **FR-010**: A registered constant given another value (resamples, seed, reps) MUST be listed in `overrides` (name,
  registered value, given value); the key is absent otherwise.
- **FR-011**: The command MUST be in the studio catalog for both hosts (closed params schema, result schema
  mg.stats.paired/1, side effect read, exit codes 0, 1 and 2, executed examples), with the catalog docs and the
  studio.py client wrapper regenerated by their generators.
- **FR-012**: (equivalence-checklist condition 9) every result key the command emits MUST appear in at least one
  committed capture from the real studio on development or synthetic input; the key-presence check of
  `cli.r7_stats_paired` fails for a schema key that no capture contains.
- **FR-013**: stats.py and its method bindings MUST stay unchanged (parity oracle until MG-905); the code stays in
  the Qt-free, network-free core and uses no standard-library random distribution.

### Key Entities

- **Paired input**: diffs or clusters, test, zero_method, alternative, hl, resamples, seed, level, mde_power, alpha,
  reps, tost_margin.
- **Paired result** (mg.stats.paired/1): test, method, n, pairs, zeros, p values, p, alternative, test_result,
  estimable and reason, hl, mde, tost, overrides.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the reference cases of the five methods pass in `core.r7_stats_paired`.
- **SC-002**: 100% of compared fields are identical between the command and stats.py in
  `governance.r6_stats_parity` (reference plus synthetic cases), and the planted perturbation is reported.
- **SC-003**: Both hosts give the same result as the committed captures for every captured case, every catalog
  result key appears in a capture, and every refusal case exits 2.
- **SC-004**: A call with HL and MDE on 50 differences finishes in under 30 seconds on the development machine.
- **SC-005**: `ctest -R "^(core\.r7_stats_paired|cli\.r7_stats_paired|governance\.r6_stats_parity)$"` passes.

## Assumptions

- The MG-898 base (python_math, pySum, PyRandom, drawIndices) is on the branch and passes its pins.
- Data enters through `--params` or `--data FILE`; the plan's `--input diffs.json` is spelled `--data` because
  `--input` is the studio's song option (MG-898 decision D6).
- The not-estimable reasons are the stats.py texts where stats.py has one ("no units"); "no non-zero differences" is
  a new descriptive reason beside unchanged stats.py numbers.
- Only development, synthetic and planted inputs are used; never registered inputs or out/r6-holdout.
