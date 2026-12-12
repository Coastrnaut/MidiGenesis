# Feature Specification: MG-1201 core test step narrowed to Qt-free-sensitive tests

> **Amendment 001 (2026-12-11, lead decision, build engineer review):** the core filter also keeps
> `^cli\.(version|r6_version_json|reproduce)$` (qt=false build-provenance checks on a real Qt-free binary); 443 dropped,
> 635 run in the core step. See [amendments/001.md](amendments/001.md); it supersedes the filter and counts below.

> **Amendment 002 (2026-12-11, lead decision; build engineer):** the keeps are cli.version and cli.reproduce only,
> filter `^(core|unit|regression|policy|perf)\.|^cli\.(version|reproduce)$`, 444 dropped; new core.version_json_qt_flag.
> See [amendments/002.md](amendments/002.md); it supersedes amendment 001 where they differ.

> **Amendment 003 (2026-12-12, lead correction):** 40 core-tree tests missing from the dropped list are added (484
> dropped; filter, keeps and check unchanged). See [amendments/003.md](amendments/003.md).

**Feature Branch**: `feat/mg-1201-core-step-narrow`

**Created**: 2026-12-11

**Status**: Draft

**Input**: Owner decision relayed by the build engineer, verbatim, 16:52 EST 2026-12-11: "yes to MG-1201, narrow the
core test step". Lead plan C:/GIT/MidiGenesis-tmp/gate-time-plan.md row 5b; ledger entry MG-1201 and
docs/lab/engineering/backlog/plan.md. Predecessor MG-1200 (gate-time plan) is pending; its files are disjoint
(divergence note: this branch touches only the core test step, its list and its two checks).

## Background

The gate runs the test suite twice: once on the full Release build (step test-release) and once on the Qt-free core
build (step core-test-release). The core build registers about 1078 tests. Most of them are the same test, built from
the same sources, that also runs in test-release; running them a second time costs wall time and proves nothing new.
Only tests whose result can differ on the Qt-free build need the second run. By naming convention those are the tests
whose names start with `core.`, `unit.`, `regression.`, `policy.` or `perf.`.

The owner's 2026-12-03 rule "core tests run on the Release core build" is kept: the core build is still configured,
built and tested in every gate; only the set of tests in that step is narrowed.

Names used below:
- **core filter**: the name pattern `^(core|unit|regression|policy|perf)\.`; a test whose name matches it runs in the
  core test step.
- **core inventory**: the tests the core test preset would run on the core build (its own exclusions applied: no
  `governance.`/`docs.` names, no `tier_extended` label).
- **dropped test**: a test in the core inventory whose name does not match the core filter.
- **Release suite**: the tests of the full build's Release test preset (everything but the `tier_extended` label).
- **dropped list**: the committed file docs/lab/engineering/gates/core-step-dropped-tests.tsv.

## Clarifications

### Session 2026-12-11

- Q: Does the change go into the core test preset (CMakePresets.json) or into the gate script? → A: into the gate
  script only. The core test preset is also used by people and by other tools; the plan row changes only the gate's
  step, and CI's core jobs stay as they are (CI's Windows core job builds only; the macOS core job runs its own suite on
  its own list).
- Q: What happens when the gate is run with an explicit test pattern (GATE_TEST_REGEX)? → A: the explicit pattern
  replaces the core filter in the core test step, as it already narrows every test step; the run is a narrowed run by
  the operator's choice and is not a default gate.
- Q: How is the dropped list produced without a core build in an agent slot (agents never configure or build the core
  presets)? → A: from the full build's test registrations: each test's registration site (ctest backtrace) and the
  enclosing `if()` conditions on MIDIGENESIS_BUILD_QT or Qt-only targets decide whether the core build registers it.
  The rule reproduces the last real core gate inventory (MG-769 run 20261210T001944Z, 921 tests) with zero mismatches.
  The core-side check (FR-007) confirms the list on the first gate that runs it.
- Q: What does the gate do when no test-release inventory is available (for example a gate run with only core steps)?
  → A: it writes the inventory and dropped files, states in the step log that the Release cross-check was not run, and
  does not fail for that reason; the committed checks (FR-006, FR-007) still hold the list to the filter.
- Q: Does the gate script itself compare its run's dropped tests with the committed list? → A: no (lead default,
  autonomous clarify). The comparison is CTest core.gate_core_step_dropped_list, which runs inside the same narrowed
  step on the same build and fails it; one comparison in one place keeps the gate script free of a second copy of the
  rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Shorter core test step (Priority: P1)

The lead runs a batch gate. The core test step runs only the tests whose result can differ on the Qt-free build, so the
gate finishes sooner while every other test still runs once in test-release.

**Why this priority**: it is the time saving the owner approved (about 1.5-2 minutes of gate wall time per run).

**Independent Test**: list the gate's step commands; the core test step carries the core filter. Run the gate's core
test step on a core build; only names matching the filter run.

**Acceptance Scenarios**:

1. **Given** a default gate, **When** the step commands are listed, **Then** the core-test-release command is the core
   test preset with the rerun-once and job options and the core filter, and every other step command is unchanged.
2. **Given** a gate with an explicit test pattern, **When** the core test step runs, **Then** the explicit pattern is
   used and the core filter is not added a second time.

---

### User Story 2 - Nothing silently lost (Priority: P1)

A reviewer wants proof that each test no longer run in the core step still runs in test-release.

**Why this priority**: narrowing a gate step is only acceptable if no test leaves the gate.

**Independent Test**: inspect a gate run folder: it holds the core inventory and the dropped tests, and the step fails
when a dropped test is not in the test-release inventory.

**Acceptance Scenarios**:

1. **Given** a gate run, **When** the core test step starts, **Then** the run folder holds
   `core-test-release-inventory.txt` (the tests that run) and `core-test-release-dropped.txt` (the dropped tests), each
   sorted, one name per line.
2. **Given** a dropped test that is not in the test-release inventory, **When** the core test step starts, **Then** the
   step fails, names the test, and runs no tests.
3. **Given** no test-release inventory (no full build tree), **When** the core test step starts, **Then** the log says
   the Release cross-check was not run and the step goes on.

---

### User Story 3 - The list and the filter cannot drift (Priority: P2)

A developer adds a test to the core build or changes the filter. A check fails until the committed dropped list matches.

**Why this priority**: the committed list is the reviewable record of what the core step no longer runs.

**Independent Test**: plant a list that names a test matching the filter, or omits a dropped test, or names a test not
in the Release suite; the checks fail with the name.

**Acceptance Scenarios**:

1. **Given** the full build, **When** governance.gate_core_step_dropped_list runs, **Then** it passes only if the header
   and every reason are exact, names are unique and sorted, no name matches the gate's core filter, and every name is
   in the build's Release suite.
2. **Given** the Qt-free build, **When** core.gate_core_step_dropped_list runs (inside the narrowed core step), **Then**
   it passes only if the build's dropped tests equal the list's names exactly, naming any missing or extra test.
3. **Given** planted lists (a filter-matching name, a duplicate, a wrong reason, a name absent from the inventory, a
   missing dropped test), **When** the check's self-test runs, **Then** each planted case fails with its own message.

### Edge Cases

- A test matches the filter but the core build does not register it: nothing to do (it is not in the core inventory).
- A dropped test carries the `tier_extended` label: not possible; the core preset already excludes that label, and the
  list holds only core inventory names.
- The waiver mechanism (CR-01) names a test that is dropped: the core step's inventory does not list it, so the waiver
  leaves the core step unchanged (existing rule "a core step that does not list it is left unchanged").
- Linux or macOS preset families: the same filter applies to their core test step; the committed list describes the
  Windows build of record, and the core-side check runs where the gate runs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate's core-test-release step MUST run the core test preset with the core filter
  `^(core|unit|regression|policy|perf)\.` as its include pattern, in addition to its existing options (rerun once,
  24 jobs or GATE_TEST_JOBS, waiver exclusion).
- **FR-002**: When GATE_TEST_REGEX is set, the core-test-release step MUST use that pattern instead of the core filter
  (one include pattern per step).
- **FR-003**: Before the core-test-release step runs, the gate MUST write `core-test-release-inventory.txt` (core
  inventory names matching the step's include pattern) and `core-test-release-dropped.txt` (core inventory names not
  matching it) into the run folder, sorted, one name per line.
- **FR-004**: The gate MUST fail the core-test-release step without running tests when a dropped name is absent from
  the test-release inventory of the same checkout, naming each such test; when the test-release inventory is empty or
  unavailable it MUST log that the cross-check was not run and continue.
- **FR-005**: The repository MUST hold docs/lab/engineering/gates/core-step-dropped-tests.tsv with the header
  `test<TAB>reason<TAB>in_release_suite` and one row per dropped test of the Windows core build at this revision:
  the reason exactly `same test, same sources, runs in test-release` and in_release_suite exactly `yes`, rows sorted by
  name, names unique.
- **FR-006**: CTest governance.gate_core_step_dropped_list (full build, label governance) MUST read the core filter
  from cmake/gate.cmake and fail when the list's header or any reason or in_release_suite value is not exact, a name is
  duplicated or out of order, a name matches the core filter, or a name is not in the build's Release suite.
- **FR-007**: CTest core.gate_core_step_dropped_list MUST be registered only when MIDIGENESIS_BUILD_QT is OFF and fail
  unless the build's core inventory less the core filter equals the list's names exactly, naming missing and extra
  tests.
- **FR-008**: The check MUST have a self-test over planted lists and inventories covering at least: a filter-matching
  name, a duplicate, an unsorted pair, a wrong header, a wrong reason, a name absent from the Release suite, a missing dropped test, an
  extra listed test, and a good list.
- **FR-009**: The core test preset in CMakePresets.json, CI workflows, governance.qt_free_core and the configure-time
  mg_core link check MUST stay unchanged.
- **FR-010**: The default step commands fixture of the gate workflow test MUST be updated so the recorded
  core-test-release command carries the core filter; no other recorded command changes.
- **FR-012**: `mg_repo_check gate-evidence verify` with a ctest -N list MUST compare a step whose recorded command
  carries an include pattern (`-R <rx>`) with the preset's list narrowed by that pattern, so the narrowed core step is
  not reported as missing the dropped tests; its self-test MUST hold a narrowed step that passes and one with a missing
  filter-matching test that is refused.
- **FR-011**: The CLAUDE.md gate-steps wording is not edited on this branch; the spec records that it needs an
  owner-amendment note written by the lead only after the owner confirms in the lead session.

### Key Entities

- **Dropped list** (core-step-dropped-tests.tsv): test, reason, in_release_suite.
- **Gate run files**: core-test-release-inventory.txt, core-test-release-dropped.txt.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The core test step runs 632 tests instead of 1078 at this revision (446 dropped), each dropped test
  running once in test-release.
- **SC-002**: 100% of names in the dropped list are in the Release suite and 0 match the core filter (governance check).
- **SC-003**: The derived core inventory matches the last real core gate inventory (MG-769, 921 tests) with 0
  mismatches.
- **SC-004**: Every planted self-test case (at least 8) gives its expected result.
- **SC-005**: The gate's projected wall time drops by about 1.5-2 minutes per run (plan row 5b estimate; measured on the
  next gate, not claimed here).

## Assumptions

- Test names follow the prefix convention: a test whose result can differ on the Qt-free build is named `core.`,
  `unit.`, `regression.`, `policy.` or `perf.` (owner-approved scope; a test outside these prefixes is the same test
  with the same sources in both builds).
- The core build of record is Windows (windows-msvc family); other families use the same filter.
- Agents do not configure the core presets (B6), so the core-side check (FR-007) is first exercised by the lead's gate.
- CLAUDE.md gate-steps wording: needs an owner-amendment note, written by the lead only after the owner confirms in the
  lead session; not part of this branch.
