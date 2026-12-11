# Feature Specification: Runner family D Python tests converted (MG-1083 slice B)

**Feature Branch**: `round8/mg-1083bcd-famd` (spec folder `specs/1083b-mg-1083b-runner-family-d-tests-converted`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083b, follow-up slice B of MG-1083 (Round 8 F35-B), id allotted by the lead under cycle-time rule 7
(2026-12-10, reversible). Scope: the row MG-1083b of `tests/governance/r8/family_d_slices.tsv` (area tests/r6/runner;
tests governance.r6_deviation_planted, governance.r6_deviation_report, governance.r6_runner_refuses_unvalidated_method,
governance.r6_stats_parity (runner side); every assertion compared one to one before removal; hand expected values in
the case files; the stats parity oracle stays, owner Q1 option A) and the `tests/governance/r8/family_d.tsv` rows that
name MG-1083b. Acceptance R8F35-AC02 (an old test still imported by a harness is ported with its assertions compared;
the native caller and the expected values are retained independently; no deletion while imported).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: How is the native report given each planted fixture's inputs? → A: one run folder per fixture (manifest.json,
  result.json, attempts.jsonl from the fixture) and one planted root per fixture holding the fixture's declarations,
  committed in its own git history at the fixture's analysis-commit time (no commit when the time is null).
- Q: How is "the statistics call log keeps outermost calls only" checked without importing the oracle in the test? →
  A: a planted analysis calls spearman, spearman_bootstrap_ci and median through the retained oracle and returns the
  rank correlation; the run's attempt `stats` lines must equal a hand-written list and the returned value 0.8.
- Q: How is "a nested cluster resample is recorded once with 5 clusters" checked? → A: a planted analysis per method
  (hodges_lehmann, bca_ci, rank_biserial_row) with a planted validated minimum of 5; the run's cluster_count check
  step must read `1 cluster bootstrap(s), smallest 5 >= 5`.
- Q: What is the side-by-side proof for the planted mode, whose old side needs the oracle runner export? → A: the old
  CTest runs with its export fixture in the slot build before the deletion commit; its log and the new log are kept in
  evidence/ together with a mutation log of the new cases.
- Q: Must the MG-721 evidence record be byte-identical? → A: same keys (test, failures, runs) and values; whitespace
  may differ (it is regenerated on each run and is not a pinned file).

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who merges and gates the slice, QA and research reviewers, who must see that no
runner assertion was lost when its Python test was removed, and the census check, which must stay green.

### User Story 1 - Deviation report tests run without their Python harness (Priority: P1)

A reviewer runs governance.r6_deviation_planted and governance.r6_deviation_report and gets the same verdicts as
before, from a compiled test program, with each old assertion traceable to a new one through an assertion map.

**Why this priority**: these are active governance checks of the MG-706 deviation report that the live runs write.

**Independent Test**: run the two tests on the real tree (pass), and on planted mutations (a fixture whose expected
class is changed, a deviation section with a dropped finding) each fails naming the assertion id.

**Acceptance Scenarios**:

1. **Given** the 12 planted deviation fixtures (D1..D10, extras X1..X6, clean), **When** governance.r6_deviation_planted
   runs, **Then** each fixture yields exactly its hand-written expected classes and severities, its counts match, the
   registry statement is present, and the union of classes is D1..D10 and X1..X6.
2. **Given** a planted runner root, **When** governance.r6_deviation_report runs, **Then** the clean section, the D1
   finding beside an unchanged outcome, the kept hand notes, the restored finding, the appended section, the named
   missing files, the round summary and the exit codes 0/2/3 are all checked as before, and the runner still opens no
   network connection.
3. **Given** a planted change that breaks any one of these, **When** the test runs, **Then** it fails with the
   assertion id of the map.

---

### User Story 2 - Unvalidated-method refusal test runs without its Python harness (Priority: P1)

A reviewer runs governance.r6_runner_refuses_unvalidated_method and gets the same refusals (an unlisted method id
before the analysis, a cluster bootstrap below the validated cluster count after it, the minimum accepted) and the
same MG-721 evidence record shape.

**Why this priority**: the method gate protects the preregistered analyses of the runs of record.

**Independent Test**: real tree passes; a planted wrong expected id list, a wrong refusal reason or a gate that lets
the below-minimum run through makes it fail.

**Acceptance Scenarios**:

1. **Given** the repository's validated-method list, **When** the test runs, **Then** its ids equal a hand-written list
   and the statistics command's own list.
2. **Given** an entry naming `bca_ci`, **When** it runs dry, **Then** it is refused with exit 7 and reason
   `method_not_validated: bca_ci` and no primary result.
3. **Given** analyses drawing k-1 and k clusters (k the validated minimum), **When** they run, **Then** the first is
   refused with `method_not_validated: cluster_bootstrap_ci below <k> clusters` and logged in deviations.md, and the
   second passes with outcome support.
4. **Given** a cluster resample made inside hodges_lehmann, bca_ci or rank_biserial_row on 5 clusters, **When** the
   runner checks the cluster counts, **Then** exactly one cluster bootstrap of 5 clusters is recorded.

---

### User Story 3 - Census and family D map stay accurate (Priority: P1)

The lead opens the census and the family D map and sees no row for a removed file, the stats oracle's own test and pin
writer classed with the stats oracle exception, the runner fixture analyses classed with the per-entry analyses, the
oracle loader moved to the slice of its remaining active importers, and slice B closed.

**Independent Test**: governance.r8_python_census and its self-test pass.

**Acceptance Scenarios**:

1. **Given** the converted tree, **When** the census check runs, **Then** it reports OK with no family D row naming
   MG-1083b and no slice row MG-1083b, and a completion comment records the slice.

### Edge Cases

- A fixture whose analysis-commit time is later than the run start must still give D6 through the native report (the
  commit date comes from a planted git history).
- The planted mode's subject was the pre-MG-963 Python report function; its native successor is the report command the
  runner now forwards to. Expected classes stay the fixtures' hand-written values, never output of the code under test.
- Assertions about the statistics oracle's internal call logs are checked end to end through the retained runner and
  oracle, never by re-implementing the oracle.
- The MG-721 evidence file is rewritten on every run of the refusal test, as before; it is never deleted.
- The stats parity test and pin writer are not converted (they leave with the oracle under R8-07).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: governance.r6_deviation_planted, governance.r6_deviation_report and
  governance.r6_runner_refuses_unvalidated_method MUST keep their names, labels, timeouts and pass lines and MUST run a
  compiled test program instead of a Python test file.
- **FR-002**: Every assertion of tests/r6/runner/test_deviation.py and test_unvalidated_method.py MUST map one to one
  to an assertion id of the new cases, recorded in an assertion map per old test in this spec's evidence/ folder; an
  assertion whose subject moved MUST name the native successor.
- **FR-003**: Expected values MUST be hand-written in the test source or taken from the committed fixtures' `expect`
  fields, never computed by the code under test.
- **FR-004**: Before the Python files are deleted, old and new tests MUST be run side by side on the real (dev) tree,
  on synthetic inputs and on planted mutations, with each new assertion whose subject reads a planted input shown to
  catch at least one planted defect (the tool-constant ids are named in the assertion maps, SC-003); the logs MUST be
  kept in evidence/.
- **FR-005**: The refusal test MUST keep writing its evidence record (test name, failures, runs) to the path given by
  `--evidence`.
- **FR-006**: The census MUST class test_stats_parity.py and make_pins.py as exception stats-oracle, the runner fixture
  analyses (e90..e97 and their `_common.py`) as pending MG-1085, and drop the rows of the deleted files; the family D
  map MUST drop those rows and move oracle_runner.py to MG-1083c; the slice plan MUST drop MG-1083b with a completion
  comment; the MG-965 reconciliation consumers MUST equal the tree.
- **FR-007**: No registration or deviation file, frozen record, evidence_registry/frozen.json, gated spec, pinned doc or
  live scripts/experiments Python is changed; no holdout path is read.

### Key Entities

- **Assertion map**: old file, old line/assertion, new assertion id, subject (old and new), expected-value source.
- **Planted deviation fixture**: run inputs (manifest, result, attempts, declarations, analysis-commit time) and the
  hand-written expected classes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 tests pass on the converted tree; 0 Python test files remain for them.
- **SC-002**: 100% of the old assertions (test_deviation.py planted and report, test_unvalidated_method.py) appear in an
  assertion map with a new id; 0 dropped without a recorded reason.
- **SC-003**: Every new assertion id whose subject reads a planted input is caught by at least one planted mutation in
  the evidence log, with old and new agreeing on every case; the ids that guard fixed output of a native tool (no
  planted input can change it) are listed by name in the assertion maps.
- **SC-004**: The census check reports OK; family D has 0 rows naming MG-1083b.

## Assumptions

- The repository's runner forwards `deviations` and `deviation-summary` to its native successor (MG-963/MG-915), so the
  native report is the live subject.
- The Python runner host and stats.py stay (retained under lead rule T4 and owner Q1); the C++ test runs them as
  subprocesses like the MG-972 cases do.
- MG-1085 accepts the runner fixture analyses as part of the per-entry analysis migration (reversible lead decision).
