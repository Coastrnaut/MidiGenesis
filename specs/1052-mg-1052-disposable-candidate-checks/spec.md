# Feature Specification: Disposable candidate checks (MG-1052)

**Feature Branch**: `round8/mg-1036-1052-select-release`
**Created**: 2026-12-09
**Status**: Draft
**Input**: Round 8 F41-B (round8-plan.md MG-1052): disposable candidate checks; acceptance R8F42-AC02, R8F42-AC04,
R8F42-AC06 (round8-master-plan.md section 8 and Part B section 6).

## Context

MG-1051 gives the release a typed checklist whose evidence is bound to one exact candidate. Three of its areas need
evidence that only a run on the candidate can give:

- **R8F42-AC02 (No docs/Python)**: a disposable copy of the candidate without docs/ and without a Python interpreter
  must still configure, build and pass its native paths; a planted docs or Python dependency must fail. Evidence: a
  trace.
- **R8F42-AC04 (Coverage)**: after the test moves, the critical mutation groups must still be caught by passing tests
  of the run; a critical group that is missing or not caught blocks. Evidence: a report.
- **R8F42-AC06 (Performance, shared with R8F28-AC06)**: every performance target is measured or reported as not
  measured, misses are disclosed, and no check was lost (every baseline test still exists or is retired with a
  reason). Evidence: timings.

The predecessors supply the inputs: MG-1009 `coverage-denominator` writes the per-group mutation status
(`coverage-mutation.tsv`) from a mutation map and the run's results, and `timing-summary` writes the per-step medians
(`summary.tsv`) from MG-1008 timing samples; MG-1007 lists the tests per capability.

## Clarifications

### Session 2026-12-09

- Q: Does this feature run the disposable build of the real candidate now? → A: No. Paid and offline runs hold the
  machine; the feature delivers the tooling, proves it on planted projects and leaves the real run to the release
  operator. Until then the related checklist areas stay `not_run` (reversible lead default; brief: no timing
  measurements, targeted tests only).
- Q: Are performance misses blockers? → A: No. The acceptance asks that misses are disclosed; a miss is listed with
  its median and target and the record note carries the count, so the owner decides (MG-1098). A target that was not
  measured makes the record `not_run`; a lost check is a `blocker` (reversible default).
- Q: Where do the critical mutation groups and performance targets come from? → A: Two tracked data files under
  tools/release/ (critical groups, performance targets). Round 8 ships them with their schema and no rows yet (F24 and
  F28 add rows); an empty list makes the result `not_run` ("nothing defined"), never a pass (reversible default).
- Q: How is "no Python" enforced on Windows, where a launcher may live in the system folder? → A: The disposable run
  removes every PATH folder holding a python or python3 program and tells the configure step that the Python
  packages are unavailable; the trace states that the system `py` launcher folder is not removed (a disclosed limit),
  and any Python found by the configure step fails the run (reversible default).
- Q: MG-1007/MG-1008/MG-1009 are on the base; MG-1051 is in this group. → A: Used as they are, no change to them.
- Q: Which tests does the disposable run execute by default? → A: The MG-1014 gate tier (label `tier_gate`), the full
  default suite, so "native full paths" means everything a gate runs; the operator may narrow it with a test regex,
  and the trace records the selection so a narrowed run is visible (reversible default).
- Q: What counts as "docs" to remove? → A: The docs/ folder (all prose and research material); extra paths may be
  listed by the operator and are recorded in the trace. Top-level README/LICENSE files stay: they are package files,
  not docs inputs (reversible default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Disposable candidate without docs and Python (Priority: P1)

The release operator runs one command on a candidate checkout. It makes a disposable copy of the candidate commit,
removes docs/, hides Python, configures, builds and runs the chosen tests there, writes a trace and reports a status
for the checklist.

**Why this priority**: AC02 is the native-independence proof the other features share (R8F07-AC04, R8F35-AC04,
R8F44-AC06, R8F29-AC05).

**Independent Test**: on a planted git project: a clean project gives `technical_pass`; the same project with a test
that reads a docs file, or with a configure step that needs Python, gives `blocker` with the step named.

**Acceptance Scenarios**:

1. **Given** a planted candidate that needs neither docs nor Python, **When** the disposable run finishes, **Then**
   the trace shows docs removed, Python hidden, every step exit 0, and the status is `technical_pass`.
2. **Given** a planted test that reads docs/, **Then** the test step fails and the status is `blocker`.
3. **Given** a planted configure step that requires Python, **Then** the configure step fails and the status is
   `blocker`.
4. **Given** any run, **Then** the source checkout (HEAD, refs, work tree) is unchanged and the copy is outside it.
5. **Given** an evidence folder, **Then** the trace is bound as MG-1051 evidence (area native_kit, kind
   candidate_run) for the candidate HEAD.

### User Story 2 - Critical mutation groups after moves (Priority: P1)

The operator checks the run's mutation status against the tracked list of critical groups.

**Independent Test**: planted coverage and list files.

**Acceptance Scenarios**:

1. **Given** every listed critical group present and covered, **Then** the status is `technical_pass`.
2. **Given** a listed group missing from the run's report, **Then** the status is `blocker` ("missing group").
3. **Given** a listed group present but not covered, **Then** the status is `blocker` ("critical regression").
4. **Given** an empty critical list, **Then** the status is `not_run` ("no critical groups defined").

### User Story 3 - Performance targets and lost checks (Priority: P2)

The operator checks the timing summary against the tracked targets and the candidate's test list against the
baseline's.

**Independent Test**: planted summary, targets, listings and retired list.

**Acceptance Scenarios**:

1. **Given** every target measured and met, and every baseline test present, **Then** `technical_pass`.
2. **Given** a target measured and missed, **Then** the miss is listed (median, target) and the status stays
   `technical_pass` with the miss count in the result.
3. **Given** a target with no measurement, **Then** `not_run` naming the target.
4. **Given** a baseline test absent from the candidate and not retired with a reason, **Then** `blocker` ("lost
   check").
5. **Given** an empty target list, **Then** `not_run` ("no targets defined").

### Edge Cases

- The candidate commit cannot be checked out (bad commit, no git): refused with a message, nothing bound.
- A step is skipped by the operator's options (no test step): the trace says so and the status is `not_run`.
- Malformed data files (wrong schema line, repeated group or target): input error naming file and line.
- A retired entry without a reason: input error.
- The disposable folder exists from an earlier run: removed first, so no earlier result is reused.
- A work folder inside the source checkout: refused before anything is copied (it would make the checkout dirty).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A disposable-run script MUST copy the candidate commit (default the checkout's HEAD) into a work folder
  outside the checkout, remove docs/ (and any operator-listed extra paths) there, and run configure, build and test steps with Python hidden (PATH folders
  holding python or python3 removed; the configure step told Python is unavailable).
- **FR-002**: The script MUST write a trace with the candidate commit, the removed paths, the PATH folders removed,
  the disclosed limits, the test selection (default label `tier_gate`, or the operator's regex), each step with its
  exit code, and the test counts (passed, failed, not run).
- **FR-003**: A `candidate-checks trace` mode MUST derive the status from a trace: `technical_pass` when docs were
  removed, Python hidden and every step ran with exit 0; `blocker` naming each failed step; `not_run` when a step was
  not run. Tests skipped by the run are counted and listed but do not change the status (an environment skip is not a
  docs or Python read).
- **FR-004**: A `candidate-checks mutation` mode MUST read the run's mutation status report and the tracked critical
  group list and give `blocker` for a missing or uncovered group, `not_run` for an empty list, else `technical_pass`.
- **FR-005**: A `candidate-checks performance` mode MUST read the timing summary and the tracked targets and list each
  target as met, missed (median and target) or not measured; and compare the baseline and candidate test lists, where
  a baseline test absent from the candidate and not in the retired list is a lost check.
- **FR-006**: Performance status: `blocker` on any lost check, else `not_run` when any target is not measured or the
  target list is empty, else `technical_pass`; misses never change the status and are always listed.
- **FR-007**: Every mode MUST print one final line `candidate-checks <mode>: status=<status> ...` and, given an output
  file, write its report there (rewritten each run); input errors exit 2.
- **FR-008**: The typed checklist MUST gain the kinds candidate_run (area native_kit), mutation_map (area
  tests_build) and performance (area speed_readability), recorder engineering; the disposable-run script binds its
  trace through the MG-1051 binding script when an evidence folder is given and the copied commit is the checkout's
  HEAD; for any other commit it reports "not bound (commit is not HEAD)".
- **FR-009**: Planted checks MUST cover every status of every mode and the clean, docs-read and Python-needed
  disposable runs, and check that the source checkout is unchanged.
- **FR-010**: Nothing here reads docs as a build or test step, takes timing samples, changes MG-1007/1008/1009 or the
  MG-571 tool, or touches the frozen bin-root, out/ or the run folders.

### Key Entities

- **Disposable trace**: candidate, removed paths, hidden-Python facts and limits, steps with exit codes, test counts.
- **Critical group list**: tracked, schema line, one group per row with a note.
- **Performance target list**: tracked, schema line, kind, step, target seconds, note.
- **Retired test list**: schema line, test name, reason.
- **Check result**: mode, status, findings (missing/uncovered groups, met/missed/unmeasured targets, lost checks).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted docs-read and Python-needed runs give `blocker`; the planted clean run gives
  `technical_pass`.
- **SC-002**: 100% of planted missing or uncovered critical groups give `blocker`.
- **SC-003**: 100% of planted lost checks give `blocker`; 100% of planted misses are listed with median and target.
- **SC-004**: 0 planted cases where an empty data list or an unmeasured target yields `technical_pass`.
- **SC-005**: The source checkout's HEAD, refs and work tree are identical before and after every planted
  disposable run.

## Assumptions

- The real disposable run on a release candidate is an operator step after the paid window; this feature does not
  run it.
- Timing samples and the mutation report come from MG-1008/MG-1009 tools; this feature only reads their outputs.
- The disposable copy uses only git and CMake on the operator's machine (no network).
