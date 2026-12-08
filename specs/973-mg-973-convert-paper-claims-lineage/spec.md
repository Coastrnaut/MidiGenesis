# Feature Specification: Convert the paper harnesses (claims, drift, lineage, tables) to C++/CTest

**Feature Branch**: `feat/mg-970-973-evidence-harnesses` (group HB; spec directory `specs/973-mg-973-convert-paper-claims-lineage`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-973 (Round 7 group HB): convert the paper harnesses claims, drift, lineage and tables
(tests/r6/paper; citations stays Python because citations.py is retained) to C++/CTest after their subjects moved to
mg_evidence (claims and tables MG-911, lineage MG-910, release MG-955), with T3 exact assertions for the four
claim-table tests, and apply the OK-line rule to the three evidence.py verdict tests that this feature re-points to
mg_evidence (results registry, validity summary, validity cards)."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, acceptance item (h), group row HB and the MG-973
entry. Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6 (T1, T2, T3, T4, 6.5). Shared base:
MG-966 (`specs/966-mg-966-harness-conversion-base`). Siblings: MG-971 provides the test-only Python-compatible seeded
generator; MG-970 the planted-root helper.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default.

- Q: How are the three re-pointed verdict tests built, given that `evidence.py results test` and `validity test` also run planted self-test cases before the repository check? → A: Each becomes a cmake -P driver under tests/r6/paper/verdicts/ that runs the `mg_evidence` results or cards check on every planted failing input of the old self-test (each must give a failing verdict) and then on the repository (must be ok), and prints the unchanged OK line only when both hold; registration adds `FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL "` (a line starting with `FAIL `), keeps name, label, timeout and guard; `docs.r6_validity_summary`, which had no self-test, gains one planted stale-count input.
- Q: What happens to the residual Holm application-count check when evidence.py no longer contains the Python claims code? → A: The residual file fails loudly (`FAIL residual: evidence.family_table not found`), never skips, so the change that removes the code (MG-964 or MG-965) must re-express the assertion as an observable before it can pass; the residual file's header names this hand-over.
- Q: How does the tables test keep its independent half-even decimal rendering in C++? → A: A test-only decimal routine works on the decimal text of the planted values in scenario.json (digit strings, exact half-even rounding to the spec's places), never on binary floating point or the product formatter.
- Q: How are JSON outputs compared with the goldens (golden-lineage.json, report-golden.json)? → A: Through the HA canonical JSON comparison (its own test-only reader), reporting the first differing path; byte comparisons are kept where the old test compared bytes (second writes, CRLF checks, golden Markdown).

## User Scenarios & Testing *(mandatory)*

The "users" are the engineers, gate runs and the research reviewer who rely on these CTests to guard the Paper v2
claim table (frozen rules, Holm once per family, weights, no instrument backing), the per-table lineage records, the
Results v2 tables and the manuscript drift check, and on the three registry and validity verdict tests.

### User Story 1 - The four claim-table guards keep their exact assertions (Priority: P1)

The claim-table tests encode the frozen claim-table rules and the multiplicity rulings (T3). They become C++ test
programs that run `mg_evidence claims holm|table` as a subprocess on the same planted roots and copy every condition
exactly: the same constants, reason strings, tolerances (1e-12 where the old test uses it) and expected values, with
the reference Holm written independently in the test, as today. The one assertion that rests on an internal call (the
count of Holm applications observed by patching the Python module in process) cannot be copied exactly; it stays in a
small residual Python file that the converted test runs as a subprocess, so the CTest still checks it.

**Why this priority**: these assertions guard registered behaviour; an inexact copy would weaken a frozen rule.

**Independent Test**: run `governance.r6_claim_table_rules`, `governance.r6_family_holm_once`,
`governance.r6_claim_table_weights` and `governance.r6_claim_table_no_instrument_backing`; each prints its OK line;
the assertion maps list 17, 17, 11 and 10 rows, all of kind `exact`; the mutation log shows both sides failing on
every planted case.

**Acceptance Scenarios**:

1. **Given** the planted root of the old Holm test (families C01-R1 and C01-R2, unrun members, instruments and
   family-less entries), **When** `governance.r6_family_holm_once` runs, **Then** families, m (never reduced), adjusted
   p within 1e-12 of the independent reference, the members named with p = 1, the round level (m 6, threshold 6), the
   byte-identical second write and the unchanged result files all hold, and the residual check of one Holm application
   per family and one at round level passes.
2. **Given** the rules scenario, **When** `governance.r6_claim_table_rules` runs, **Then** every status, refusal and
   exit code equals the old expectation, including the frozen rules hash check.
3. **Given** a planted change to any T3 condition's input, **When** the mutation run executes, **Then** both old and
   new fail.

---

### User Story 2 - The lineage, tables and drift guards keep their verdicts (Priority: P1)

`governance.r6_lineage_(chain|check|prov_schema)`, `governance.r6_tables_(render|deterministic|all_outcomes)` and
`governance.r6_drift_(clean|planted|unmarked)` become C++ test programs that run `mg_evidence lineage`, `tables render`
and `tables drift` as subprocesses. The tables test keeps an independent re-parser and an independent half-even decimal
rendering of the planted values; the drift study keeps its 8 x 40 planted and 4 x 40 benign edits drawn with the same
seeds, using the test-only Python-compatible generator, and compares with report-golden.json.

**Why this priority**: they guard the numbers that reach the paper.

**Independent Test**: the nine CTests pass with their OK lines; the drift study's counts equal report-golden.json.

**Acceptance Scenarios**:

1. **Given** the committed synthetic run folder, **When** the lineage tests run, **Then** the records, the chain, the
   broken-chain cases and the PROV schema checks equal the old expectations and golden-lineage.json.
2. **Given** scenario.json, **When** the tables tests run, **Then** every fragment re-parses, every cell equals the
   independent rendering, two renders are byte-identical, every outcome renders, and golden/results-summary.md matches.
3. **Given** the fixture manuscript built from a read-only copy of docs/lab/paper/manuscript.md and the synthetic
   fragments, **When** the drift tests run, **Then** the clean copy is clean, the planted study's detected, misplaced
   and alarm counts equal report-golden.json, and unmarked numbers are reported as the old test required.

---

### User Story 3 - The registry and validity verdicts cannot pass silently (Priority: P1)

`governance.r6_results_registry`, `docs.r6_validity_summary` and `governance.r6_validity_cards_cite_results` run
evidence.py verdict commands today. This feature re-points them to `mg_evidence results check` and `cards check`
(MG-912), keeping each name, label, timeout, guard and pass pattern; the OK line is printed only on an ok verdict, a
FAIL pattern is added, and each has a planted failing case proving it cannot pass silently.

**Why this priority**: the brief's OK-line rule covers every CTest that runs an `mg_evidence` verdict once re-pointed.

**Independent Test**: the three CTests pass on the tree and fail on their planted failing inputs.

**Acceptance Scenarios**:

1. **Given** the committed registry and cards, **When** each re-pointed test runs, **Then** it prints the same OK line as
   today only because the verdict was ok.
2. **Given** a planted failing input (a registry row missing, a stale summary count, an edited card), **When** the test
   runs on it, **Then** the OK line is absent, `FAIL` is printed and the exit is non-zero.

---

### User Story 4 - The conversion is provably equivalent and leaves no gap (Priority: P1)

Per converted file the `evidence/` folder holds the assertion map, the mutation case file and log and the T2 property
snapshots; the citations harness and its fixtures stay untouched.

**Independent Test**: the allow-list check, the map lint and the property comparison pass for all thirteen converted
names and the three re-pointed names (property comparison: only the added FAIL pattern differs for the three, as the
OK-line rule requires, recorded in the evidence).

**Acceptance Scenarios**:

1. **Given** the registrations, **When** the allow-list check runs, **Then** none includes or links `mg_evidence` code
   or the stats port.
2. **Given** the maps, **When** linted, **Then** each covers at least the inventory count and the four T3 maps contain
   only `exact` rows (the residual row names its residual file and is exact there).

### Edge Cases

- The drift test reads docs/lab/paper/manuscript.md read-only, so a manuscript edit can change the base; the old and
  new tests read the same copy, and the study counts are compared with report-golden.json in both.
- The residual Holm-count check patches evidence.py in process; it is valid only while evidence.py holds the Python
  claims code. When MG-964 turns evidence.py into a thin wrapper, the residual file fails loudly, so MG-964 (or MG-965)
  must re-express it (for example as an observable count) before removing that code; recorded here and in the file.
- `governance.r6_validity_cards_cite_results` is registered only when Python and midigenesis_ws exist; the guard stays.
- claims_common.py and lineage_common.py are deleted with their last importer; tests/r6/paper/citations is untouched.
- Planted roots need entry hashes for result files: setup may use the freeze writer (not the subject); the claim-table
  rules hash is computed in the test as the sha256 of the LF-normalised rules file, an independent rule.
- Python absent at configure time: every converted and re-pointed registration stays inside the same guards as on main
  (`Python3_FOUND`, and midigenesis_ws where it applies), so the tests are not registered, exactly as today.
- A mutation case whose old side cannot be reached without editing tracked files reaches both sides through their
  inputs or a mirrored subtree in the test's work folder (MG-970 research R7); a case that cannot reach the old side at
  all is recorded in the mutation log with its reason and does not count as passed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The thirteen CTests `governance.r6_claim_table_rules`, `governance.r6_family_holm_once`,
  `governance.r6_claim_table_weights`, `governance.r6_claim_table_no_instrument_backing`,
  `governance.r6_lineage_{chain,check,prov_schema}`, `governance.r6_tables_{render,deterministic,all_outcomes}` and
  `governance.r6_drift_{clean,planted,unmarked}`
  MUST be backed by C++ test programs with the same name, labels, RUN_SERIAL, timeout, working directory, skip
  condition and pass condition as on main at implement time.
- **FR-002**: Each converted test MUST be registered through the HA helper with its subject and allow-lists; none MAY
  include or link `mg_evidence` code or the C++ stats port.
- **FR-003**: Expected values MUST come only from hand-written constants, sha256-pinned fixtures (golden-lineage.json,
  fixtures/, report-golden.json, golden/results-summary.md, scenario.json) or independent test-only references (the
  reference Holm, the half-even decimal renderer and re-parser, the seeded generator): code in tests/ that implements
  a reviewable rule itself and never calls, includes or links the subject or the C++ stats port.
- **FR-004**: The four T3 tests MUST copy every condition exactly (constants, reason strings, tolerances, expected
  values); their maps MUST hold only `exact` rows; an assertion that cannot be copied exactly MUST stay in a residual
  Python file that the converted test runs as a subprocess in the same CTest; its rows are `exact` rows naming the
  residual file (the condition is copied verbatim), and a residual that exits non-zero or prints no OK line makes the
  converted test print a `FAIL` line naming the file and exit non-zero.
- **FR-005**: The drift study MUST draw its planted and benign edits with the same seeds and draw rules as the old test
  through the test-only Python-compatible generator (8 edit classes and 4 benign classes, 40 positions each; seed
  20261203 + k for edit class k and 20261203 + 8 + k for benign class k), and MUST compare its counts with
  report-golden.json.
- **FR-006**: For each converted file an assertion map MUST list one row per old assertion site, never below the
  inventory count; every planted case MUST exist with the same inputs and planted count.
- **FR-007**: A mutation run with the HA driver MUST show old and new both failing every mutation case and both passing
  the baseline, logged per case.
- **FR-008**: The OK-line rule for converted tests: OK only when every assertion held and the expected verdict was seen;
  otherwise `FAIL` and non-zero exit; each has a planted failing case.
- **FR-009**: `governance.r6_results_registry`, `docs.r6_validity_summary` and
  `governance.r6_validity_cards_cite_results` MUST be re-pointed to cmake -P drivers that run the `mg_evidence`
  results or cards check on every planted failing input of the old self-test (each must fail; the summary check gains
  one planted stale count) and then on the repository (must be ok), keeping names, labels, timeouts, guards and pass
  patterns; each MUST print its OK line only when both hold and carry a FAIL_REGULAR_EXPRESSION.
- **FR-009a**: The residual Holm application-count file MUST fail (never skip) when evidence.py no longer holds the
  Python claims code, so its replacement by an observable is forced on the change that removes that code.
- **FR-009b**: The tables test's independent rendering MUST round the decimal text of the planted values half-even
  without binary floating point or the product formatter; golden JSON comparisons MUST use the HA canonical comparison.
- **FR-010**: Pinned fixtures under tests/r6/paper MUST stay byte-unchanged; tests/r6/paper/citations MUST be untouched.
- **FR-011**: An old harness MUST be deleted only with its replacement, map and mutation log; honesty-reasons.json MUST
  follow the additions and removals so `governance.r6_test_honesty` passes.
- **FR-012**: Inputs D, S and P only; never registered mode, out/r6-holdout or its backup; no provider calls; mg_core
  stays Qt-free; no network (local subprocesses only); no product source (src/, include/, tools/) changes; the
  manuscript and the repository are only read.

### Key Entities

- **Converted test**, **assertion inventory**, **assertion map**, **mutation log**, **property snapshots**: as MG-970.
- **Residual Python file**: tests/r6/paper/claims residual file with the Holm application-count assertion.
- **Re-pointed verdict test**: one of the three registry and validity CTests, with its planted failing input.

### Assertion inventory (old files, counted on main 2026-12-07, rule of MG-970)

| Old file | Sites | CTest | T3 |
|---|---:|---|---|
| tests/r6/paper/claims/test_claim_table_rules.py | 17 | governance.r6_claim_table_rules | yes |
| tests/r6/paper/claims/test_family_holm_once.py | 17 | governance.r6_family_holm_once | yes |
| tests/r6/paper/claims/test_claim_table_weights.py | 11 | governance.r6_claim_table_weights | yes |
| tests/r6/paper/claims/test_claim_table_no_instrument_backing.py | 10 | governance.r6_claim_table_no_instrument_backing | yes |
| tests/r6/paper/drift/test_drift.py | 28 | governance.r6_drift_{clean,planted,unmarked} | no |
| tests/r6/paper/lineage/test_lineage_chain.py | 18 | governance.r6_lineage_chain | no |
| tests/r6/paper/lineage/test_lineage_check.py | 12 | governance.r6_lineage_check | no |
| tests/r6/paper/lineage/test_lineage_prov_schema.py | 6 | governance.r6_lineage_prov_schema | no |
| tests/r6/paper/lineage/lineage_common.py | 3 | (helper; mapped with the chain test) | no |
| tests/r6/paper/tables/test_tables.py | 37 | governance.r6_tables_{render,deterministic,all_outcomes} | no |
| helper: claims_common.py | 0 | (setup and reference Holm) | - |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(governance\.r6_claim_table_rules|governance\.r6_family_holm_once|governance\.r6_claim_table_weights|governance\.r6_claim_table_no_instrument_backing|governance\.r6_lineage_chain|governance\.r6_lineage_check|governance\.r6_lineage_prov_schema|governance\.r6_drift.*|governance\.r6_tables.*|governance\.r6_results_registry|docs\.r6_validity_summary|governance\.r6_validity_cards_cite_results)$"`
  passes.
- **SC-002**: 100% of the 159 old assertion sites are mapped; the four T3 maps (55 rows) are 100% `exact`.
- **SC-003**: 100% of mutation cases fail on both sides; 100% of baselines pass on both sides.
- **SC-004**: Zero property differences for the thirteen converted names; for the three re-pointed names the only
  difference is the added FAIL pattern.
- **SC-005**: Each of the three re-pointed tests fails on its planted failing input (3 of 3).
- **SC-006**: Zero converted tests include or link the code they check; zero name the holdout.

## Assumptions

- The converted tests call `mg_evidence` directly; evidence.py's thin-wrapper form is MG-964's to test.
- MG-912 has passed before implement (it is a predecessor of MG-955), so the results and cards checks exist.
- MG-966, MG-970's planted-root helper and MG-971's seeded generator are on the branch before implement.
- Python stays available at test time for the residual file and the old side of the mutation run.
