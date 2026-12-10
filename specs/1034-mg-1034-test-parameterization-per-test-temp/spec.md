# Feature Specification: Test parameterization and per-test temp isolation (MG-1034)

**Feature Branch**: `round8/mg-1033-1035-testlayout` (group G8; spec folder
`specs/1034-mg-1034-test-parameterization-per-test-temp`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1034 (Round 8 F24-c, group G8, wave 2). Round 8 plan entry "#### MG-1034" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F24-AC02 (parameterization: equivalent setup with
distinct inputs is combined; exact per-case failures and expected counts; one planted case fails; per-case output)
and R8F24-AC03 (isolation: a crash or recovery test keeps its separate process; the fault is contained and cleanup is
verified; no shared state leaks; fault log) in round8-master-plan.md section 6. Files: the registrations and test
bodies being parameterized. Shared file S7 (test registration lists). Predecessor MG-1033 (the moved capability
folders, same branch).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Where is the family list kept and how does the check read the registered cases? → A: The declaration writes
  `<build>/test-families.tsv` at configure time (family, case, test name, temporary folder); the check compares it with
  the build's own `ctest --show-only=json-v1` list (no test runs), so a case lost after declaration (or a declaration
  edited by hand) is caught.
- Q: Which environment variables form the temporary folder? → A: `TEMP`, `TMP` and `TMPDIR`, all set to
  `<build>/test-temp/<test name>` (dots kept); existing ENVIRONMENT entries of a case are kept after them.
- Q: How does the reset run before the cases, also when one case is selected alone? → A: As one new test
  `governance.r8_test_temp_reset` marked as a setup fixture that every converted case requires; it empties only
  folders under `<build>/test-temp/` and prints the number of removed entries.
- Q: What counts as the "crash" in the isolation self-test? → A: A child process started by the self-test that writes
  files into its own temporary folder and then ends abnormally (non-zero exit without cleaning up); the self-test runs
  it beside a healthy child with a different folder.
- Q: Is the family declaration allowed to change a case's command or pass pattern? → A: No; it builds the same command
  and pass pattern from the case input, proven by the before/after properties comparison of MG-1033's method.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A family of cases is declared once, with its expected count (R8F24-AC02) (Priority: P1)

A maintainer adding a case to a family of tests that share one setup and differ only in their input (for example the
three album checks, the three budget checks, the four multi-key checks) adds one entry to one list, instead of copying
a registration block. The family states how many cases it has; if a case goes missing (a typo, a dropped list item) a
check fails and names the family, rather than the suite quietly running fewer cases. Every case is still its own test
with its own name, result and output, so one failing case is reported by name and the others still pass.

**Why this priority**: copy-pasted registrations are where cases silently disappear; the declared count makes the
family honest.

**Independent Test**: list the registered tests; every family has exactly its declared number of cases and every case
keeps its previous name and pass pattern; plant a wrong expected value in one case and only that case fails.

**Acceptance Scenarios**:

1. **Given** the converted families, **When** the build is configured, **Then** every previous test name is still
   registered once, with the same command and pass pattern, and the family list records each family with its cases.
2. **Given** a family whose declared count differs from its registered cases (planted), **When** the family check runs,
   **Then** it fails and names the family, the declared count and the registered count.
3. **Given** one case of a family made to fail (planted wrong pass pattern), **When** the family runs, **Then** exactly
   that case fails, the others pass, and the output names the failing case.

---

### User Story 2 - Each case has its own temporary folder; a crash does not leak (R8F24-AC03) (Priority: P1)

Two cases running at the same time must not see each other's temporary files, and a case that crashes must not leave
files that change the next run. Each case of a converted family gets its own temporary folder inside the build tree,
emptied before the family runs; a case that crashes still runs as its own process, its failure is reported, and the
leftovers are removed and counted before the next run.

**Why this priority**: shared temporary folders are a known source of flaky parallel runs.

**Independent Test**: the isolation check shows every converted case with a temporary folder used by no other test;
its self-test runs a crashing child process and a healthy one side by side and shows the crash reported, the healthy
case's files untouched and the crashed case's leftovers removed by the reset.

**Acceptance Scenarios**:

1. **Given** the registered tests, **When** the isolation check runs, **Then** every converted case has a temporary
   folder under the build tree and no two tests share one.
2. **Given** two planted cases with the same temporary folder, **When** the check runs, **Then** it fails naming both.
3. **Given** a planted case that writes temporary files and then crashes, **When** it runs beside a healthy case,
   **Then** the crash is a failure (never a pass), the healthy case's files are unchanged, and the reset that runs
   before the family removes the leftovers and reports how many it removed (fault log in the evidence).

### Edge Cases

- A case whose name does not follow the family's pattern (for example `core.r7_mgl_ablate` beside `core.r7_plan_set`):
  the family takes an explicit name per case.
- A case that already sets its own environment (Qt plugin path): the temporary folder variables are added, the
  existing ones kept.
- A family run alone (one case selected by name): the reset still runs first.
- A family that is not built on a preset (Qt-only cases on the core preset): its cases are absent there and the family
  list records the count for that configuration, so the count check still holds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A family declaration MUST register one test per case, each with its own name, command, pass pattern and
  properties, and MUST record the family, its declared count and its case names in a list written at configure time.
- **FR-002**: The converted families MUST keep every previous test name, command and pass pattern; the only property
  changes allowed are the temporary folder variables and the dependency on the reset (FR-005), each listed in the
  evidence.
- **FR-003**: A family check MUST fail when any family's registered cases differ from its declared cases (missing,
  extra or renamed), naming the family; it MUST have a self-test with planted missing and extra cases.
- **FR-004**: Each case of a converted family MUST run with its own temporary folder (the usual temporary-folder
  environment variables of Windows, Linux and macOS) under the build tree, used by no other test.
- **FR-005**: A reset MUST empty every converted case's temporary folder before the cases run, report how many
  leftover entries it removed, and refuse to remove anything outside the build tree's test-temp folder.
- **FR-006**: An isolation check MUST fail when a converted case has no temporary folder, when one lies outside the
  build tree or when two tests share one; its self-test MUST include a crashing child process beside a healthy one and
  show the crash reported as a failure, no change to the healthy case's files and the leftovers removed by the reset.
- **FR-007**: The first converted families are the moved ones of MG-1033 that share one setup: the album checks, the
  re-check gate, the budget checks, the multi-key checks, the smf event model cases and the lab cases.
- **FR-008**: No product source, history document, pinned record or file under `out/` or `.autonomy/evidence` is
  changed.

### Key Entities

- **Family**: name, declared cases (test name and per-case input), shared command and properties.
- **Family list**: written at configure time; one row per case (family, case, test name, temporary folder).
- **Temporary folder**: one per case, under the build tree's test-temp folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of converted cases keep their previous names (0 added, 0 removed among them).
- **SC-002**: The family check catches 100% of planted missing or extra cases in its self-test.
- **SC-003**: A planted failing case makes exactly 1 test fail and leaves the other cases of its family passing.
- **SC-004**: 0 converted cases share a temporary folder; the crash case of the self-test is never reported as a pass
  and its leftovers are removed in 100% of runs.

## Assumptions

- The converted families are those listed in FR-007 (17 cases); other families follow in later changes using the same
  declaration.
- The family check and the isolation check run as one test `governance.r8_test_families` with its self-test
  `governance.r8_test_families_selftest`; the reset is `governance.r8_test_temp_reset`; all three are new names under
  the governance label (additions, not renames).
- Timing is not compared (no timing claim).
