# Feature Specification: MG-570 Regression and CI

**Feature Branch**: `570-mg-570-regression-and-ci`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-570 Regression and CI: Run existing and new gates on native Windows, Qt-free core and hosted CI. Acceptance: Evidence hashes, exact source commit, no pass on missing tests."

**Dependency and divergence**: Depends on MG-569. Builds on the MG-007 native gate runner (`scripts/run-gates.ps1`,
per-run `manifest.json` with step commands, exit codes and log SHA-256), the MG-006 ledger validator, the MG-142 CI
evidence recorder (`scripts/ci_evidence.py`) and the hosted `windows-ci` workflow (Qt 6.11.1, owner decision; Qt 6.8 is
no longer tested). Per the lead's rules, the lead runs the native full gates; this feature verifies their evidence and
the hosted CI state, and does not run `run-gates.ps1` itself.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker; the
hosted CI state is external and is reported as found.

- Q: Should the offline CTest check also compare against a registered test list? → A: No; producing a list needs a configure at the gated commit (minutes, not hermetic), so CTest runs the manifest/log checks offline and the self-test; the full `verify` (list + CI) is run by the lead after a gate and its report is kept as evidence.
- Q: Which CI run counts when a commit has several (re-runs, cancellations)? → A: The newest completed run of `windows-ci` for that exact head commit; the others are listed in the report; an in-progress run alone is refused as unfinished.
- Q: What if CI never ran for the gated commit (batched pushes cancel queued runs)? → A: Refused ("no windows-ci run for commit"); the lead may verify against the newest commit that has both a gate and a CI run; there is no fallback to another commit inside the check.
- Q: Does a Debug gate step count for the core requirement? → A: Either core Debug or core Release presets satisfy "core build/tests ran" (the lead's gate uses core Debug; worktrees use core Release); the command must name a `windows-msvc-core-` preset.
- Q: Where does `ctest-list` build its temporary tree? → A: In a new temporary folder (system temp, or `--build-root`), deleted afterwards; the working tree and its build folders are never touched.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The lead can prove a recorded gate is genuine and complete (Priority: P1)

After a batch gate, the lead (or a reviewer) runs one read-only check on the recorded gate evidence. It confirms that
the gate tested an exact commit that exists in the repository, from a clean tree, that every step passed with a log
whose hash matches the record, that both the full Release suite and the Qt-free core suite ran, and that every test
listed in the logs passed with nothing skipped or not run.

**Why this priority**: The acceptance names evidence hashes and the exact source commit.

**Independent Test**: Run the check on the latest recorded gate; plant defects (edited log, short commit, dirty tree,
missing core step, skipped test) in a copy and see each refused.

**Acceptance Scenarios**:

1. **Given** the latest recorded gate, **When** the check runs, **Then** it reports the feature, run, commit and test counts and passes only if every rule holds.
2. **Given** a log edited after recording, **When** the check runs, **Then** it refuses with the step named.
3. **Given** a gate without the Qt-free core build or tests, **When** the check runs, **Then** it refuses.

---

### User Story 2 - No pass when tests are missing (Priority: P1)

The check compares the tests that ran in each suite with the list of tests registered at the same commit for the same
preset. A test that is registered but absent from the log, or present in the log but not registered, is a refusal. A
test list taken at a different commit is refused rather than compared.

**Why this priority**: "No pass on missing tests" is the acceptance.

**Independent Test**: Produce the registered list for the gated commit (configure only, nothing built) and compare;
planted extra or missing names are refused.

**Acceptance Scenarios**:

1. **Given** the registered list at the gated commit, **When** the log has every listed test, **Then** the comparison passes.
2. **Given** a listed test missing from the log, **When** compared, **Then** the check refuses and names it.
3. **Given** a list made at another commit, **When** compared, **Then** the check refuses without comparing.
4. **Given** no list at all, **When** verifying, **Then** the result is "refused: missing tests cannot be ruled out", never a pass.

---

### User Story 3 - The hosted CI state of the same commit is part of the verdict (Priority: P1)

The check looks up the hosted `windows-ci` run for the exact gated commit (read-only) and requires it to be completed
and successful, with every job and the Release test step successful. If the run is missing, unfinished or failed, the
verdict says so.

**Independent Test**: Saved run data with failure, other commit, in-progress or missing test step is refused.

### Edge Cases

- The CI run of the gated commit was cancelled or superseded: refused as not successful; other runs for the commit are listed.
- CI fails before tests (for example the Qt install step): refused, with the failing step named.
- Old ledger checks that are not run-gates manifests (hosted CI records, notes): skipped when choosing the latest gate.
- A test name contains dots or underscores: names are compared exactly.
- The gate log contains test output: only ctest result lines count as tests.
- Network or `gh` unavailable: exit 2 (tool failure), never pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST find the latest recorded native gate from passing ledger records (or take named manifests).
- **FR-002**: It MUST refuse a manifest whose commit is not an exact 40-hex commit present in the repository history, or whose tree was dirty.
- **FR-003**: It MUST refuse a step with a non-zero exit code, a missing log, or a log whose SHA-256 differs from the record.
- **FR-004**: It MUST require configure, Release build, Release tests, Qt-free core configure, core build and core tests (each with the expected preset).
- **FR-005**: It MUST refuse a test log whose summary is not 100 % passed, whose distinct result lines differ from the summary count, or which has a not-run, skipped, disabled, failed or timeout line.
- **FR-006**: It MUST compare each test log with the registered test list of the same preset at the same commit, refuse missing and extra tests, and refuse a list made at another commit or the absence of a list.
- **FR-007**: It MUST be able to produce that registered list for any commit without building and without touching the working tree.
- **FR-008**: It MUST read the hosted CI run of the exact commit read-only and refuse when it is missing, not completed, not successful, a job failed, or the Release test step is missing or failed.
- **FR-009**: It MUST write a machine-readable report with manifest, commit, steps and hashes, test counts, list hash, CI run and every finding.
- **FR-010**: Offline CTest MUST run a negative self-test (synthetic fixtures for every refusal class) and an offline check of the latest recorded gate; CTest MUST NOT contact the network.
- **FR-011**: The live verification of the latest recorded gate and of the hosted CI state MUST be recorded as evidence with its actual verdict.

### Key Entities

- **Gate manifest**: feature, run ID, source commit, dirty flag, steps (name, command, exit code, log, log hash).
- **Registered test list**: commit, preset sections with test names, file hash.
- **CI run record**: run ID, head commit, status, conclusion, jobs and steps.
- **Verification report**: the above plus findings and verdict (verified or refused).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 % of planted defect classes are refused by the self-test; a clean synthetic gate is accepted.
- **SC-002**: The latest recorded gate is checked offline in CTest on every Release test run.
- **SC-003**: 0 verified verdicts without a same-commit test list and a successful same-commit CI run.
- **SC-004**: The recorded evidence states the real CI state of the gated commit at the time of checking.

## Assumptions

- The lead keeps running `run-gates.ps1`; manifests stay in their current format.
- `gh` is authenticated on the lead's machine; it is used read-only.
- The hosted CI runs Release tests only (Debug compiled, not tested) and does not run the Qt-free core preset; the core suite evidence comes from the native gate.
- Producing a registered list needs a configure at that commit (a few minutes); nothing is built.
