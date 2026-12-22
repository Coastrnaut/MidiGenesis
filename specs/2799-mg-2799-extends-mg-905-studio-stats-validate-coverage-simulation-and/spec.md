# Feature Specification: stats.py retirement tied to per-entry parity coverage

**Feature Branch**: `feat/g-tooling-checks` (ledger id MG-2799, extends MG-905)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2799 acceptance from .autonomy/ledger.json. AC-1: "Retire stats.py once C++ parity covers every method";
test `backlog.r8_526.ac01`, which must fail when the guard is reverted (planted). AC-2: "no assertion ties an entry's
migration to parity coverage of the methods it uses (per-entry ordering unchecked)". Started under owner decision 323.
Lead rule: by CLAUDE.md the stats Python in scripts/experiments stays as the parity oracle until parity covers every
method; Python is deleted only if the new check proves every method is covered.

## Background

The experiment entries run in C++ (tools/evidence/entries/eNN.cpp, MG-905 bound 20 validated method ids in
scripts/experiments/validated_methods.json). The parity oracle compares the C++ methods with scripts/experiments/stats.py
on the cases of tests/oracles/stats_methods/parity/cases.json. MG-1083e records which stats.py functions the oracle
tests call and which have a parity method (tests/governance/repo_structure/stats_oracle_coverage.tsv). Nothing says
which entry relies on a method that has no parity case, and nothing stops stats.py from being removed early.

## Clarifications

### Session 2026-12-21

Autonomous defaults (reversible lead decisions under owner decision 323; nobody was asked).

- Q: How is "the methods an entry uses" found? → A: A validated method id that the entry's source names as a quoted
  string. Entries log each statistics call as {function, method} with these ids, so the quoted id is the static trace of
  a use. No entry is run.
- Q: When is a method "covered"? → A: When its id is a `"method"` value of the parity cases. No alias is assumed (for
  example `permutation_test` is not covered by `permutation_test_exact`); an alias needs its own parity case or a
  recorded decision.
- Q: What does the check fail on? → A: (1) the committed per-entry record differs from the computed one (row missing,
  stale or with other methods); (2) stats.py is absent while any entry uses an uncovered method, any validated method
  lacks a case or the MG-1083e record has an uncovered row ("retired early"). With stats.py present and gaps open it
  passes and lists them.
- Q: Is any Python retired now? → A: No. Measured 2026-12-21: 3 validated ids have no parity case (kendall_tau_b,
  permutation_test, tost) and 41 of 64 oracle rows are uncovered. The check is delivered alone.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - stats.py cannot be retired early (Priority: P1) [AC-1]

**Independent Test**: `backlog.r8_526.ac01` (planted trees).

**Acceptance Scenarios**:

1. **Given** a planted tree with an uncovered method and no stats.py, **When** the check runs, **Then** it fails with a
   `retired-early` defect naming the open methods.
2. **Given** the same tree with stats.py present, **When** the check runs, **Then** it passes and says every method
   covered: no.
3. **Given** a planted tree where every method is covered and stats.py is absent, **When** the check runs, **Then** it
   passes and says every method covered: yes.

### User Story 2 - each entry's migration names its parity gaps (Priority: P1) [AC-2]

**Independent Test**: `backlog.r8_526.ac01` (planted) and `backlog.r8_526.ac02` (the real tree).

**Acceptance Scenarios**:

1. **Given** an entry that names an uncovered method, **When** its record row omits that method from `uncovered`,
   **Then** the check fails (`entry-record`).
2. **Given** an entry without a record row, or a row for an entry that names no method, **When** the check runs, **Then**
   it fails (`entry-unknown`, `entry-stale`).
3. **Given** the real repository, **When** the check runs, **Then** it passes and lists the uncovered methods per entry.

### Edge Cases

- An unreadable input exits 2 with `ERROR cannot read <file>`.
- A validated id that no entry names still counts toward "every method covered".
- An entry file that names no validated id has no row.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new `mg_repo_check stats-entry-parity` check MUST compute, for each tools/evidence/entries/eNN.cpp, the
  sorted validated ids it names and those of them without a parity case.
- **FR-002**: It MUST compare the result with tests/governance/repo_structure/stats_entry_parity.tsv (entry, methods,
  uncovered; `-` for none) and report `entry-record`, `entry-unknown`, `entry-stale` and `entry-duplicate` defects.
- **FR-003**: It MUST report `retired-early` when scripts/experiments/stats.py is absent and any entry uses an uncovered
  method, any validated id has no parity case, or stats_oracle_coverage.tsv has a row with parity `-`.
- **FR-004**: On success it MUST print the counts and `every method covered: yes|no`, and one `UNCOVERED <id>: <entries>`
  line per validated id without a case.
- **FR-005**: It MUST read files only (no process, no network, no Python) and never edit them.
- **FR-006**: No file under scripts/experiments is deleted by this feature unless FR-004 prints yes (it prints no).

### Key Entities

- **Entry parity row**: entry id, methods, uncovered methods.

## Success Criteria *(mandatory)*

- **SC-001**: Every planted fault (retired early, wrong row, missing row, stale row, duplicate, unreadable input) is
  caught by the self-test; the guard-removed mutant (stats.py absent, gaps open, passing) is refused.
- **SC-002**: The real tree passes with 28 entries recorded and the uncovered ids listed.
- **SC-003**: No Python file is removed.

## Assumptions

- The MG-1083e check and record stay as they are; this check reads its record only.
- The lead names any later retirement; this feature only gates it.
