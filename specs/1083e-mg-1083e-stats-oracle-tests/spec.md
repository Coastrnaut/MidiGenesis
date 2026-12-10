# Feature Specification: Family D slice e: stats oracle tests disposed and their parity coverage recorded

**Feature Branch**: `round8/mg-1083efh-famd` (slice e of MG-1083; spec folder `specs/1083e-mg-1083e-stats-oracle-tests`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083e (Round 8, slice e of MG-1083, allotted by the lead under cycle-time rule 7 on 2026-12-10). Scope: row
MG-1083e of `tests/governance/r8/family_d_slices.tsv` and its 10 map rows in `tests/governance/r8/family_d.tsv`: the
tests/r6/stats Python tests test_construct_stats.py, test_effects.py, test_multiplicity.py, test_multiverse.py,
test_null_wording.py, test_power.py, test_tost.py, test_validation.py and the helpers power_reference.py and
stats_reference.py. Goal: convert every test that is not a test of the stats parity oracle with a one-to-one assertion
map, keep the oracle tests, and record which methods the native parity test covers.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Where do the disposition and coverage records live and which check reads the coverage record? → A: Disposition in
  the spec's `evidence/disposition.md` (review record); coverage in `tests/governance/r8/stats_oracle_coverage.tsv`, read
  by a new repo check `stats-oracle-coverage` (CTest governance.r8_stats_oracle_coverage and its `_selftest`).
- Q: What counts as an assertion site? → A: One site per `check(` call (the files' own counter) or `assert` statement,
  counted per source line; a site inside a loop counts once.
- Q: Which calls count as stats.py functions? → A: `S.<name>(` or `stats.<name>(` in the eight test files where `<name>`
  is a top-level `def` of scripts/experiments/stats.py; the helpers power_reference.py and stats_reference.py import
  nothing from scripts/experiments and have no coverage rows.
- Q: Do the slice row and census rows change? → A: The census rows stay; the slice row's assertions column records the
  outcome ("kept under T4 until r6_stats_parity covers every method; see stats_oracle_coverage.tsv"), which changes no
  map rule.
- Q: How is a covered function told from an uncovered one when names differ? → A: The parity column holds the parity
  case method name chosen by the reviewer; the check only verifies it exists in the parity cases (Edge Cases).

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who schedules the retirement of family D, and the QA and research reviewers, who
must see for every slice-e test what it checks, why it stays or goes, and how far the native three-way parity test
reaches into the statistics the oracle tests check, so that the stats parity oracle (scripts/experiments/stats.py) keeps
its tests until the native parity covers every method.

### User Story 1 - Per-group disposition of the slice-e tests (Priority: P1)

A reviewer opens one disposition record and finds, for each of the 10 files and each of its assertion groups, the
subject under test (stats.py, a retained pipeline module such as freeze.py, evidence.py or the runner, an independent
reference written in the test, or something else), the route (kept as a stats-oracle test under lead rule T4, part of a
retained-pipeline test that retires with its module under MG-1084, or converted), and the evidence (file and line).

**Why this priority**: the lead cannot plan MG-1084 or the stats.py retirement without knowing which tests block it;
the rules forbid converting oracle tests, so the route of each group must be explicit.

**Independent Test**: the record names every assertion site of the eight test files (one site per `check(` or assert
call) exactly once with a route, and its per-file counts equal a recount of the sources.

**Acceptance Scenarios**:

1. **Given** the eight test files, **When** the reviewer reads the record, **Then** every assertion site has one row
   with its subject and route, and the per-file totals match a recount.
2. **Given** an assertion group whose subject is not retained Python, **When** the record is written, **Then** that group
   is routed "converted" and has a native successor with a one-to-one map; a group of retained Python is never routed
   "converted".

---

### User Story 2 - Parity coverage record that cannot drift (Priority: P1)

The lead and research read one committed coverage record that names, for each stats.py function the slice-e tests
call, the native parity method that covers it (from the cases of governance.r6_stats_parity_native) or "-" when none
does, and a native check fails when the record and the sources disagree.

**Why this priority**: CLAUDE.md keeps stats.py and its tests until governance.r6_stats_parity covers every method;
without a checked record nobody can tell when that point is reached.

**Independent Test**: the coverage check passes on the real tree and reports the covered and uncovered counts; a
planted test call of an unrecorded function, a stale row, a parity method name not present in the parity cases and a
duplicate row and a wrong tests column each fail it.

**Acceptance Scenarios**:

1. **Given** the real tree, **When** the coverage check runs, **Then** it passes and prints the number of functions
   covered and not covered and whether every method is covered.
2. **Given** a slice-e test that calls a stats.py function with no row, **When** the check runs, **Then** it fails naming
   the function (coverage-unknown).
3. **Given** a row for a function no slice-e test calls, **When** the check runs, **Then** it fails (coverage-stale).
4. **Given** a row naming a parity method absent from the parity cases, **When** the check runs, **Then** it fails
   (coverage-method).
5. **Given** two rows for one function, **When** the check runs, **Then** it fails (coverage-duplicate).
6. **Given** a row whose tests column omits a calling file, **When** the check runs, **Then** it fails (coverage-tests).

---

### User Story 3 - Kept files stay mapped and the census stays green (Priority: P2)

Files that stay Python keep their census and map rows; the slice row records the outcome, and the Python census check
stays green.

**Why this priority**: removing a map or census row while the file stays would break governance.r8_python_census.

**Independent Test**: governance.r8_python_census and its self-test pass after the change; no slice-e Python file is
deleted unless its every assertion is mapped and proven equal.

**Acceptance Scenarios**:

1. **Given** the change, **When** the census check runs, **Then** it passes with the 10 slice-e rows still classed
   pending MG-1083 and mapped to MG-1083e.

### Edge Cases

- A test file whose groups have mixed subjects (stats.py in-process and a retained module run as a subprocess) stays
  whole while any group imports retained Python in-process (rule T4); its subprocess groups are recorded, not split out.
- A function called through an alias (`S.` and `stats.`) or as a private helper (leading underscore) counts once by name.
- `S.py`-style attribute reads that are not function calls (for example a path attribute) are not stats.py functions;
  only names defined at top level in stats.py count.
- A parity case row may cover a function under a different name (wilson → wilson_ci); the mapping is recorded, not
  inferred.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A disposition record MUST list, per slice-e file, each assertion site (`check(` call or assert statement)
  with its line, subject (stats.py, retained pipeline module, test-side reference, other) and route (kept-T4,
  retires-with-MG-1084, converted).
- **FR-002**: An assertion group whose subject is retained Python (stats.py, freeze.py, evidence.py, the runner, plant.py)
  MUST NOT be converted; one whose subject is not retained Python MUST be converted with a one-to-one map and proven equal
  on dev, synthetic and planted inputs before its Python goes.
- **FR-003**: A coverage record MUST hold one row per stats.py top-level function called by a slice-e test: function,
  calling test files, parity method (one of the parity case methods) or `-`.
- **FR-004**: A native coverage check MUST fail on coverage-unknown (a called function with no row), coverage-stale (a
  row for a function no slice-e test calls), coverage-method (a parity name absent from the parity cases),
  coverage-duplicate (two rows for one function) and coverage-tests (a row whose tests column differs from the computed
  calling files), and MUST report the covered and uncovered counts and "every method covered: yes|no", where yes means
  every row names a parity method (a necessary condition only: the CLAUDE.md retirement of stats.py also needs
  governance.r6_stats_parity itself to cover them, which the record does not claim).
- **FR-005**: The coverage check MUST run offline, read committed files only, start no process and need no Python.
- **FR-006**: Kept files MUST keep their census rows (pending MG-1083) and map rows (MG-1083e); governance.r8_python_census
  MUST stay green.
- **FR-008**: The coverage record MUST live at `tests/governance/r8/stats_oracle_coverage.tsv` and be checked by
  governance.r8_stats_oracle_coverage (with a self-test, governance.r8_stats_oracle_coverage_selftest).
- **FR-007**: No registration, deviation, frozen record, evidence_registry/frozen.json, gated spec or pinned paper file
  changes.

### Key Entities

- **Disposition row**: file, line, assertion, subject, route.
- **Coverage row**: function, tests, parity method or `-`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the assertion sites of the eight test files have one disposition row; per-file counts equal a
  recount.
- **SC-002**: 100% of the stats.py functions called by slice-e tests have one coverage row; each of the 5 planted
  coverage defects is caught.
- **SC-003**: 0 retained-Python assertion groups converted; every non-retained group converted or none exists (stated).
- **SC-004**: The Python census check and its self-test pass; 0 slice-e Python files deleted without a full map.

## Assumptions

- "Retained Python" is what the census classes exception (stats-oracle, citations, theory-reference) or pending a later
  MG id (freeze.py, evidence.py, the runner pending MG-1084); tests/r6/runner/plant.py is family D test support.
- The native parity cases (tests/oracles/stats_methods/parity/cases.json) are the source of the parity method names.
- The stats.py retirement and the stats-oracle exception are unchanged by this slice.
