# Feature Specification: MG-3616 · F09 Catalogue verification matrix

**Feature Branch**: `speckit/f-catalogue-b` (implemented on `feat/f04-f09-catalogue`, gated in batch gate 20261217T051341Z
at source 4e3baefae)
**Created**: 2026-12-17
**Status**: Implemented (spec written after the gate, describing the feature as built and as accepted in the ledger)
**Input**: Ledger MG-3616 "F09 Catalogue verification matrix": a matrix of every catalogue ID against its tests,
fixtures and dispositions. Acceptance: every ID has a verification status and named tests or an explicit gap.
Programme row F09 (takeover plan, owner decision 115): table-driven tests for the audited contracts, deterministic
replay on existing fixtures, state isolation, serial versus concurrent runs, unsupported and untestable cases recorded
separately; publish per-ID test links, the coverage denominator, reproducible failures and exceptions; every gap needs
an explicit disposition; a catalogue sign-off does not grant music selection authority. Predecessors: MG-3614 (F07
overlap and gaps), MG-3615 (F08 parameter contracts).

## Clarifications

### Session 2026-12-17

Resolved autonomously with documented defaults (CLAUDE.md autonomy rule; reversible lead decisions).

- Q: Does each matrix entry need one explicit verification status, or is the set of checks enough? → A: One explicit
  status per entry, derived from its checks and gaps: "verified" (every check passes or is refused with a code, no
  gaps), "verified with gaps" (checks pass, gaps listed), "not executed" (disabled). A failing entry fails the check,
  so it is never committed.
- Q: Do refused edge contexts lower an ID's coverage? → A: No. A refusal with a named code is a recorded unsupported
  context, listed per entry by context with its code and counted in total, not a failure and not a gap.
- Q: Where is "a catalogue sign-off does not grant music selection authority" recorded? → A: In the matrix itself, a
  top-level "scope" statement, so every reader of the file sees it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the verification state of every catalogue ID (Priority: P1)

A reviewer opens one committed matrix and finds every registered catalogue ID, disabled ones included, with its class,
its checks (fixture, replay, state isolation, serial versus concurrent, eleven edge contexts), the named tests that
exercise it and any gap with its disposition. The matrix states its denominator, so coverage is a count of IDs, not
an impression.

**Why this priority**: the catalogue objective and every later consolidation decision rest on knowing what is verified.

**Independent Test**: read tests/catalog/verification-matrix.json; it has one entry per registered ID (292), each with
checks, at least one named test, and a gap list that is empty or names each gap.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the matrix is derived, **Then** it has exactly one entry per registered ID, sorted
   by ID, and its denominator equals the number of registered IDs.
2. **Given** an ID, **When** its entry is read, **Then** it names the tests that exercise it (the catalogue
   integration, CLI reachability, census, metadata, matrix and parameter tests for every ID; the profile test for
   profiles; the policy probes for selectors and actions).
3. **Given** an ID without a committed fixture, a disabled ID or a known source-only defect, **When** the matrix is
   derived, **Then** the entry carries an explicit gap naming the reason, and the gap count is printed.

---

### User Story 2 - Determinism and isolation are checked per ID (Priority: P1)

**Why this priority**: a strategy whose output depends on run order or threads cannot be reviewed or reproduced.

**Independent Test**: catalog.f09_matrix passes with 0 failures.

**Acceptance Scenarios**:

1. **Given** an enabled ID, **When** it is run on its catalogue fixture input, **Then** the output fingerprint equals
   the committed fixture (tests/catalog/fixtures.json) and a second run gives the same output (replay).
2. **Given** all enabled IDs, **When** they are run forward, in reverse order and on four threads over disjoint slices,
   **Then** each ID's output is identical in all three (state isolation, serial versus concurrent).
3. **Given** the eleven edge contexts (C major, 2/4, 3/4, 6/8, 12/8, power chords, single-pitch-class chords, no
   chords, one bar, narrow register, wide register), **When** each enabled ID runs in each, **Then** it passes, is
   refused with a named code (recorded separately as unsupported), or matches a declared exception.

---

### User Story 3 - Failures and exceptions are reproducible and declared (Priority: P2)

**Independent Test**: catalog.f09_matrix fails on any undeclared throw or output defect and on any declared exception
that no longer reproduces; catalog.f05_defect_regressions reproduces each F05 defect fix.

**Acceptance Scenarios**:

1. **Given** an edge run that throws or produces an out-of-contract note (pitch or velocity out of range, non-positive
   duration, onset outside the requested bars), **When** it is not declared, **Then** the check fails and names the ID,
   context and reason.
2. **Given** a declared exception (throws, output, skipped, source-only) in tests/catalog/verification-exceptions.json,
   **When** it no longer reproduces, **Then** the check fails until the row is removed with the fix.
3. **Given** the F05 defects (empty registers, empty sieve, tintinnabuli in major, attack-template engines on
   power and single-pitch-class chords, rhythm grammars in short meters, weighted grammar range), **When** the defect
   regressions run, **Then** each reproducer refuses with its named code or runs cleanly.

### Edge Cases

- Skipped (undefined-behaviour) exceptions are never executed; source-only ones stay as gaps with their reproducer.
- Refused edge runs are not failures; they are recorded with their refusal code, separately from passes.
- The committed matrix must equal a fresh derivation; a stale file fails the check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One check derives the matrix from the live registry; the committed file is regenerated only by its
  explicit write mode and must equal the derivation otherwise.
- **FR-002**: The matrix names its schema (midigenesis.catalog-verification-matrix, version 1), the denominator, the
  edge contexts and the exceptions file.
- **FR-003**: Each entry carries ID, class, enabled flag, status (verified, verified with gaps, not executed), checks
  (fixture, replay, state_isolation, serial_vs_concurrent, edges by context), named tests and gaps.
- **FR-004**: Fixture, replay, state-isolation and concurrency checks run on every enabled ID as in User Story 2.
- **FR-005**: Every enabled ID runs in all eleven edge contexts unless a declared skipped exception applies; verdicts
  are pass, refused with code, declared throw, declared output defect or skipped.
- **FR-006**: Undeclared throws, undeclared output defects, fixture differences, replay, isolation or concurrency
  differences, declared exceptions that no longer reproduce and a stale file are failures.
- **FR-007**: Gaps are listed per entry and counted, each with a fixed disposition: "disabled: not executed" (kept
  as a census row, never run, status "not executed", which takes precedence over other gaps); "no committed fixture"
  (a fixture must be committed before the ID can be consolidated or changed); "source-only defect: <reason>" (stays
  until the fix lands and the exception row is removed with it).
- **FR-008**: The F05 defect reproducers run as their own regression test.
- **FR-009**: Generator output and fixture hashes are unchanged; inputs are synthetic (no chart, song or MIDI file).
- **FR-010**: The matrix verifies catalogue behaviour only; it records no music quality judgement and grants no
  music selection authority, and says so in a top-level "scope" statement.
- **FR-011**: The check prints the number of entries per status and the number of refused (unsupported) edge runs.

### Key Entities

- **Matrix entry**: ID, class, enabled, checks, tests, gaps.
- **Declared exception**: ID, context, kind (throws, output, skipped, source-only), reason and reproducer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: catalog.f09_matrix passes with "0 failures, matrix fresh".
- **SC-002**: 292 of 292 IDs have an entry with a status and named tests; every gap is named (currently 0 gaps, 0 declared
  exceptions).
- **SC-003**: Every enabled ID passes fixture, replay, state isolation and serial versus concurrent checks.
- **SC-004**: catalog.f05_defect_regressions passes with 0 failures.
- **SC-005**: tests/catalog/fixtures.json and generator output are unchanged.
- **SC-006**: catalog.f09_matrix completes within its 15-minute limit and catalog.f05_defect_regressions within
  2 minutes on the Windows machine of record.

## Assumptions

- The catalogue fixture input is the one of catalog.integration (D minor, 128 BPM, 4/4, i-VI-III-VII, 8 bars,
  seed 2026, the strategy's first role and register).
- Four threads over disjoint slices are enough to expose shared mutable state between strategies.
- The F05 source review (MG-3612) is the source of the declared exceptions; after its fixes the list is empty.
