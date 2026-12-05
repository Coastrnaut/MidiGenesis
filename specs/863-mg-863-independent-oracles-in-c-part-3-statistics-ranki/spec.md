# Feature Specification: Independent oracles in C++, part 3: statistics, ranking and small oracles

**Feature Branch**: `feat/mg-863-oracles-part3`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-863 (R6-287). Independent oracles in C++, part 3: statistics, ranking and small oracles. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: every oracle is C++ and independent. Acceptance: each oracle gives identical results (statistics to the stated tolerance) on every case; independence passes; tests/oracles holds no .py file; tests named here pass. Failure that must be detectable: a result differs or independence fails."

## Context

An oracle is a second, separate computation of a product result; its value comes from sharing nothing with the
product. Nine oracles are still Python scripts under `tests/oracles/`: metric calibration (quantiles, bands, held-out
coverage), multi-objective ranking (Pareto dominance and fronts), study statistics (Wilcoxon signed-rank with exact
p-value, rank-biserial correlation, Holm step-down), validity statistics (Spearman rho, Kendall tau-b, Krippendorff
alpha), song fit (melody-chord fit of the eight lab songs against the lab reference computation, plus a 160-bar probe),
the end-to-end reference song check (tempo, meter, sections, roles, energy arc, motif recurrence, preview duration of
the exported bundle), the math reference values (attractors, maps, cellular automata), the Euclidean rhythm reference
and the random-stream reference (SplitMix64 seeding plus xoshiro256**). Part 1 (MG-843) moved the metric-family oracle
to C++ and added the independence rule `governance.oracle_independence`; part 2 (MG-861, built in parallel) moves the
MIDI reader, tempo map, visual and bundle oracles. This feature moves the remaining nine oracles to C++ under the same
independence rule, so that the oracle folder holds no Python file at the end.

## Clarifications

### Session 2026-12-04

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The statistics and ranking oracles run as C++ with the same verdicts (Priority: P1)

A developer or agent changes the calibration, ranking, study-statistics or validity-statistics code and runs the
Release suite. The checks `oracle.metric_calibration`, `oracle.multiobjective_ranking`, `oracle.study_statistics` and
`oracle.validity_statistics` recompute every value with the C++ oracle from the product tool's output on the same
cases as before and report every value that differs beyond the stated tolerance. No Python is needed.

**Why this priority**: These four oracles guard the statistics the paper and the evaluation protocol rely on; they
must keep the same strength after the language change.

**Independent Test**: `ctest --preset windows-msvc-release -R "^oracle\.(metric_calibration|multiobjective_ranking|study_statistics|validity_statistics)$"` and `governance.r6_oracle_stats_parity`.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** each of the four checks runs, **Then** it checks the same number of cases (or
   targets, or candidates x policies) as the Python oracle on the same tree, reports 0 mismatches and passes; the
   counts are recorded in the parity evidence and enforced by `governance.r6_oracle_stats_parity`.
2. **Given** the study-statistics and validity-statistics checks, **When** they build their constructed datasets
   (fixed cases plus seeded random cases), **Then** the datasets are exactly the ones the Python oracle used (same
   values, same order), shown by a side-by-side listing recorded in the parity evidence.
3. **Given** the C++ and Python oracles run side by side on the same tree before the Python files are deleted,
   **When** both finish, **Then** both exit 0 with the same summary line and no defect lines (recorded per oracle).
4. **Given** a planted product value beyond the tolerance (a calibration quantile raised by 1e-6, a ranking front
   changed, a signed-rank p raised by 1e-6, a validity rho raised by 1e-6), **When** the oracle compares it,
   **Then** it prints a defect line naming the case and value, reports at least 1 mismatch and exits 1; the Python
   oracle given the same planted value also fails (both verdicts recorded).
5. **Given** a planted product difference inside the tolerance (1e-12 on a calibration quantile), **When** the
   oracle compares it, **Then** it reports 0 mismatches and exits 0.
6. **Given** a missing or unreadable product output, **When** the oracle runs, **Then** it exits 2 with a message
   naming the file and never reports a pass.

---

### User Story 2 - The song, reference-song and small reference oracles run as C++ (Priority: P1)

The checks `oracle.song_fit`, `e2e.reference_song` and `oracle.rng_reference` run the C++ oracle; the math and
Euclidean reference values are printed by the C++ oracle and checked against their recorded reference text.

**Why this priority**: These oracles guard the song-level fit metrics, the end-to-end acceptance song and the
deterministic random stream every generator depends on.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(oracle\.song_fit|e2e\.reference_song|oracle\.rng_reference)$"` and `governance.r6_oracle_stats_parity`.

**Acceptance Scenarios**:

1. **Given** the eight lab songs and the 160-bar probe, **When** `oracle.song_fit` runs, **Then** for every pitched
   non-drum track chord-tone time, strong-beat chord tones and in-scale time agree with the oracle's own computation
   of the lab reference within 0.02, the range, note count and role agree exactly, the single-melody song values agree
   within 0.02, the probe's section contrast is known with confidence above 0, and it prints `song_fit_oracle: OK`;
   the compared-value count and worst delta equal the Python oracle's on the same tree.
2. **Given** a planted fit difference above 0.02 in one track, **When** the oracle compares it, **Then** it reports
   the track and value and fails.
3. **Given** the exported CLI bundle, **When** `e2e.reference_song` runs, **Then** it checks SMF format 1, a constant
   128 BPM tempo, 4/4, D minor, the six sections and 160 bars, 300 s, seven roles with notes, the energy arc, the hard
   gate, motif and theme recurrence above 0, a motif record and a 16-bit stereo preview of 300 to 302 s, and passes with
   no problem; a bundle with one property broken (planted) fails naming that property.
4. **Given** seed 0, **When** `oracle.rng_reference` runs, **Then** it prints the first three outputs as
   `0x99ec5f36cb75f2b4 ...`, identical to the Python oracle's text for seeds 0, 1 and 2026.
5. **Given** the math and Euclidean reference oracles, **When** they print their reference values, **Then** the text
   is identical to the Python oracles' output (recorded) and equal to the reference text checked by
   `governance.r6_oracle_stats_parity`.

---

### User Story 3 - Independence holds, the folder is Python-free and test names are stable (Priority: P2)

The lead merges the feature and runs the batch gate. `governance.oracle_independence` passes with the new oracle
target registered; `tests/oracles/` holds no `.py` file from this feature; the CTest name list is the previous list
plus `governance.r6_oracle_stats_parity`.

**Why this priority**: The oracles are worthless if they share code with the product, and gates refer to test names.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.oracle_independence$"`; `ctest -N` diff.

**Acceptance Scenarios**:

1. **Given** the registered oracle targets, **When** `governance.oracle_independence` runs, **Then** the new oracle
   target is listed, has no product library, include directory or header include, and the check passes; the planted
   cases are still detected.
2. **Given** the test list before the change, **When** the list is taken after it, **Then** the only difference is the
   added `governance.r6_oracle_stats_parity` (diff recorded).
3. **Given** the commit that switches a check to C++, **When** it is inspected, **Then** the Python oracle it replaces
   is deleted in the same commit and no CTest registration, harness or script still runs it.
4. **Given** the end of the feature, **When** `tests/oracles/` is listed, **Then** it holds no `.py` file, except the
   five part-2 oracles if MG-861 has not merged yet.

### Edge Cases

- A study dataset of all zeros (n = 0) gives p = 1 and r = 0; a single-sign dataset gives the extreme p.
- Holm with "na" p-values: treated as p = 1, never rejected.
- Correlation with a constant vector or fewer than 3 values: unknown (null) in both product and oracle.
- Krippendorff alpha with fewer than 2 pairable units or zero expected disagreement: unknown.
- Calibration targets with fewer than 5 known values: no band; a band reported there is a defect.
- Ranking with unknown objective values under the `incomparable` and the penalising policy.
- A song whose fit reference has no strong beats: the value is unknown in both.
- A product tool that fails or prints unparsable output: the check fails naming the step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The nine oracles (calibration, ranking, study statistics, validity statistics, song fit, reference
  song, math, Euclid, xoshiro) MUST be C++20 programs using only the standard library, recomputing their results with
  the same documented formulas as the Python oracles.
- **FR-002**: Comparison tolerances MUST be the Python oracles' (stated tolerance): calibration 1e-9 absolute; ranking
  exact (fronts, front index, dominated-by counts); study statistics exact for n, zeros, W+ and W-, 1e-9 for p and r,
  1e-12 for Holm adjusted values and exact rejection decisions; validity statistics 1e-9, with unknown equal only to
  unknown; song fit 0.02 (range, note count and role exact); reference song the fixed acceptance predicates; math,
  Euclid and xoshiro identical text.
- **FR-003**: The study- and validity-statistics oracles MUST use exactly the constructed datasets of the Python
  oracles (fixed cases plus the cases drawn from the seeded generator with seed 20261130, same values and order).
- **FR-004**: The oracle MUST NOT link any product library, use a product include directory, include a product header
  or copy product code; it is registered for `governance.oracle_independence`, which MUST require it in the real list.
- **FR-005**: The existing check names `oracle.metric_calibration`, `oracle.multiobjective_ranking`,
  `oracle.study_statistics`, `oracle.validity_statistics`, `oracle.song_fit`, `e2e.reference_song` and
  `oracle.rng_reference` MUST keep their names and pass expressions, run the C++ oracle and need no Python. Oracle exit
  codes: 0 no mismatch, 1 at least one mismatch or failed predicate, 2 usage error or unreadable input; no new product
  diagnostic codes.
- **FR-006**: Every defect MUST be printed as one line naming the case and the value, with oracle and product values.
- **FR-007**: `governance.r6_oracle_stats_parity` MUST check the recorded case counts of the four statistics oracles
  with 0 mismatches, the detection of one planted beyond-tolerance defect per statistics oracle and per song-fit and
  reference-song oracle, the acceptance of a planted within-tolerance difference, exit 2 on a missing product output,
  the math, Euclid and xoshiro text against the recorded reference text, and the absence of the nine former Python
  oracle files from `tests/oracles/`.
- **FR-008**: Before each Python oracle is deleted, the C++ and Python oracles MUST run side by side on the current
  tree and on the planted negative cases, with both verdicts (exit code and defect lines) recorded in
  `.autonomy/evidence/MG-863/parity.md`; the deletion and the CTest switch MUST happen in one commit.
- **FR-009**: The CTest name list MUST be unchanged apart from the added `governance.r6_oracle_stats_parity`; the diff
  is recorded in the evidence. `tests/oracles/` MUST hold no `.py` file of this feature at the end.
- **FR-010**: The new code and its scripts MUST be portable: standard C++20, CMake and CTest only; no Windows-only
  headers or calls, no `cmd` or `powershell`; programs are run through CMake script mode; offline, no download,
  Qt-free, no product source change. Evidence holds only commands, exit codes, counts, defect lines, hashes and
  revisions: no credentials or private data.
- **FR-011**: Any oracle step that cannot run (tool failure, unparsable output) MUST fail the check with a message naming
  the step; it never counts as a pass.

### Key Entities

- **Oracle target**: the build target holding the nine C++ oracles, registered for the independence check.
- **Case plan**: the list of product tool invocations an oracle needs, written by the oracle and run by the driver.
- **Parity baseline**: the recorded case counts and reference text checked by `governance.r6_oracle_stats_parity`.
- **Parity record**: `.autonomy/evidence/MG-863/parity.md`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the current tree each C++ statistics oracle checks the same count as its Python oracle (four counts
  recorded) with 0 mismatches; the song-fit compared-value count matches.
- **SC-002**: 100% of the planted negative cases (one per statistics, song-fit and reference-song oracle, missing
  output) are detected; the within-tolerance case is accepted.
- **SC-003**: The CTest name list differs from the previous list by exactly 1 added name.
- **SC-004**: 0 `.py` files of this feature remain under `tests/oracles/`, and no registration, harness or script runs
  one of the nine deleted files.
- **SC-005**: `governance.oracle_independence`, `governance.r6_oracle_stats_parity` and the seven switched
  checks pass in the Release suite.

## Assumptions

- No harness under `tests/scripts/` drives these nine oracles (the scripts inventory's "via harness" column and a
  repository search list none), so there is no harness to fold in; their negative coverage is new and lives in the
  parity test.
- The math and Euclid oracles had no CTest registration (they produced reference values for unit tests); their C++
  output is checked by the parity test against the recorded text, which adds no test name.
- The song-fit reference computation of the research lab (`docs/lab/songs/fit.py`) stays in place as a research file;
  the C++ oracle reimplements its documented computation independently and its equality with it is recorded in the
  parity evidence.
- Product metric descriptions that cite an oracle file path are product data and stay unchanged; the stale paths are a
  known issue for a later documentation pass. Documentation and test comments outside product data are updated.
- Offline only, zero outbound connections, 0 USD; no provider is contacted.
