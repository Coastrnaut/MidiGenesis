# Feature Specification: Test-suite honesty and end-user failure-path tests

**Feature Branch**: `feat/mg-691-album-export-commands` (feature group of slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-835 (R6-259), theme T33 (End-user reliability); informs paper reasons C20-R4, C06-R4 (inventory.md; moves
no claim reason). Spec Kit prompts: docs/lab/round6/prompts.md#r6-259. Predecessors MG-644, MG-651, MG-652 (pass).
Closes RP-178 F7-01, F7-02 and lead L7-04 (docs/lab/eng-support/bug-audit/area-7-coverage.md) and adds tests for
untested failure flows of that audit. Kind: build (tests, fixtures and one repository check; no product change).

## Clarifications

### Session 2026-12-06

- Q: Does this fix the product defects? → A: No: the other RP-178 features of this block and the RP-178 chores fix
  them; this feature adds the tests that hold them and fixes the suite itself (FR-006, Assumptions).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Error paths check the documented exit code (Priority: P1)

A script or agent that drives the command line relies on the exit codes of the CLI reference (2 usage, 3 I/O, 4 parse,
5 validation). The error-path tests check the exact code and the `error:` or `usage:` line, not just "some failure".

**Independent Test**: `cli.r6_exit_codes_exact` plus the converted error-path tests.

**Acceptance Scenarios**:

1. **Given** each documented error path (no arguments, unknown preset, missing file, unknown strategy id, unknown role,
   malformed strategy, missing campaign, midi-export without arguments, midi-export of a missing file), **When** its
   test runs, **Then** it passes only on the exact recorded exit code and the recorded message.
2. **Given** a planted defect (the command returns another non-zero code, for example 1, or prints no message),
   **When** the same check runs, **Then** it fails.
3. **Given** the nine existing error-path tests that used "any non-zero exit passes", **When** this feature lands,
   **Then** each keeps its name and checks the exact code and message.

---

### User Story 2 - Approval tests fail instead of skipping (Priority: P1)

The approval-flow tests stop skipping (which reports Passed) when their fixture stages nothing; they fail instead.

**Independent Test**: the three studio test programs run; a source scan finds no `QSKIP` with "no staged" or
"no re-staged" text.

**Acceptance Scenarios**:

1. **Given** a fixture that stages no change, **When** an approval test runs, **Then** it fails with "fixture staged no
   change".
2. **Given** the current fixtures, **When** the tests run, **Then** they pass.

---

### User Story 3 - Every regex-only test states why its exit code may be ignored (Priority: P1)

A test that passes on its output pattern alone passes even if its program then exits non-zero. A governance check
lists every such test in the configured suite and requires an explicit reason for each, held in one reviewed reasons
file. A test without a reason, or a reason that matches no test, fails the check.

**Independent Test**: `governance.r6_test_honesty` on the configured suite and its planted cases.

**Acceptance Scenarios**:

1. **Given** the configured suite, **When** the check runs, **Then** every pattern-only test matches exactly one
   reason entry with a non-empty reason, and the check reports the count.
2. **Given** a planted test that runs an unlisted program with a pass pattern and no reason, **When** the check runs,
   **Then** it fails and names the test.
3. **Given** a reason entry that matches no test, **When** the check runs, **Then** it fails (no stale reasons).

---

### User Story 4 - The main failure paths a person meets are tested as the person meets them (Priority: P2)

**Independent Test**: `gui.r6_end_user_failure_paths` and `cli.r6_end_user_failure_paths`.

**Acceptance Scenarios**:

1. **Given** a song workspace open in the main window and one staged change, **When** the person approves it and then
   chooses Edit > Undo in the window, **Then** the song is exactly as before the approval (W7-20).
2. **Given** a song workspace open in the main window, **When** the person chooses the window's AI Vary action, **Then**
   the preview dialog opens saying nothing has been stored or sent, and main is unchanged (W7-44).
3. **Given** an empty folder, **When** the person runs a song command that reads a workspace (`midigenesis_ws info`,
   `history`) on it, **Then** the command exits 3 with `ws.cli.not_workspace`, the folder stays empty, and `create`
   afterwards succeeds.
4. **Given** each SMF edge file (SysEx, unsupported meta, unmatched note-off, dangling note-on, zero tempo), **When**
   the person validates it, **Then** the named import warning is printed and the command exits 0.
5. **Given** a planted defect for each of these (the step withheld, a different exit code, a missing warning),
   **When** the test runs, **Then** it fails; the failure is recorded in the evidence.

### Edge Cases

- A documented code that differs from the observed one (midi-export of a missing file exits 4, the reference lists 3
  for a missing file) is pinned at the observed value and reported as a follow-up; the test still catches crashes and
  any other change.
- Paths already covered by tests of other features (close after a failed save: test_studio_shutdown; File > New with a
  workspace open: test_document_workspace) are mapped in the evidence, not duplicated.
- `midigenesis_ws compose` on an empty folder (RP-178 F8-01) still exits 3 with `ws.service.no_workspace` and leaves
  `workspace.lock` and `workspace.sqlite` behind, so `create` then refuses (observed 2026-12-06 on this build). The
  product fix is outside this feature (Q1); it is reported to the lead as an open defect, and the read-only commands
  that already refuse cleanly are tested instead.
- Implausible SMF values (RP-178 F3-09) produce no warning in the product today; testing them needs a product change
  and is out of scope (follow-up).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The nine existing CLI error-path tests MUST check the exact exit code and message through one shared
  check script, keeping their names; `cli.r6_exit_codes_exact` MUST run all nine cases and a planted case.
- **FR-002**: The five approval-flow skips (test_session_workspace x3, test_composer_session, test_document_workspace)
  MUST become failures with the text "fixture staged no change".
- **FR-003**: `governance.r6_test_honesty` MUST read the configured test list, select every test with a pass pattern,
  and require each to match exactly one entry of tests/r6/end_user_paths/honesty-reasons.json (match by test-name
  pattern or by program name; non-empty reason); unmatched tests and stale entries fail; planted cases MUST be detected.
- **FR-004**: `gui.r6_end_user_failure_paths` MUST cover US4 AS1-AS2 offscreen (`QT_QPA_PLATFORM=offscreen`) with a
  300-second test timeout; `cli.r6_end_user_failure_paths`
  MUST cover US4 AS3-AS4.
- **FR-005**: Every new or changed test MUST be shown to fail on a planted defect once; the runs are recorded in
  .autonomy/evidence/MG-835/planted-defects.md; the named-test run goes to named-tests.log and the governance/docs
  run to governance-docs.log in the same folder. Plants are made in the test harness (an environment switch or a script
  option that withholds the step or substitutes the observed value), never in product sources.
- **FR-006**: No product source changes; offline; 0 USD; no provider.

### Key Entities

- **Reason entry**: `match` (test-name pattern) or `programs` (program keys: the script for cmake and python commands, otherwise the executable), `reason` (text), `count` (tests it
  covers, recomputed by the check and reported).
- **Exit case**: name, command, expected code, expected message pattern.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 9 of 9 converted error-path tests and the 4 named tests pass on the current build.
- **SC-002**: 100% of new or changed tests fail on their planted defect (recorded).
- **SC-003**: 100% of pattern-only tests in the configured suite carry a reason; 0 stale reasons.
- **SC-004**: 0 approval-flow skips remain: a search of tests/gui for `QSKIP` with "staged" finds none (recorded in
  the evidence) and the three studio test programs report 0 skipped.

## Assumptions

- The approval fixtures stage changes today (the audit ran them with 0 skipped).
- The import warnings and the read-only refusals are in the product today; this feature only holds them with tests.
- The honesty check is a C++ repository check (owner tooling rule), not a Python script as the prompt's file list says.
