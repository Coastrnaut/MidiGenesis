# Feature Specification: The two-clean-builds comparison stays a manual CI job (policy check)

**Feature Branch**: `feat/g-tooling-checks` (ledger id MG-3064, rule-8 additions to the passed MG-1012)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3064 acceptance from .autonomy/ledger.json. AC-1: no test builds twice and compares binaries
(byte-equality left to a manual CI repro job); /Brepro not used, only /d1trimfile and -ffile-prefix-map. AC-2 and AC-3:
the two-clean-builds comparison is a manual workflow_dispatch CI job, never run on push or in CTest; no recorded
equal-manifest result on main. Started under owner decision 323.

## Background

MG-1012 added the release-folder manifest tool `cmake/repro_manifest.cmake` and the manual job `repro-release` of
`.github/workflows/windows-ci.yml`: when a person starts the workflow by hand and ticks the boolean input `repro`
(default off), the job checks the commit out in two folders of different length, builds Release in each without a
compiler cache and with `MIDIGENESIS_REPRODUCIBLE_PATHS=ON`, writes a manifest per folder, scans for leaked roots and
compares the two manifests. Since then every MSVC compile and link carries `/Brepro`
(`cmake/MidiGenesisCompilerFlags.cmake`), and the opt-in path block adds `/d1trimfile` (MSVC) and `-ffile-prefix-map`
(GCC, Clang).

The full review found three residuals. Two clean builds take 2-4 hours, so the byte comparison is deliberately not a
CTest test and not a push job; that is the design, not a gap. What is missing is a guard: nothing fails when someone
makes the comparison run on push, on pull requests or on a schedule, turns its input on by default, copies the compare
into another job, workflow or CTest file, drops `/Brepro`, turns the compiler cache on in the job or builds only one
folder. And no equal-manifest result of a run has been recorded on main.

## Clarifications

### Session 2026-12-21

Autonomous defaults (reversible lead decisions under owner decision 323; nobody was asked).

- Q: Does this feature add a CTest test that builds twice? → A: No. AC-2 and AC-3 say the comparison is never run in
  CTest. The new test only reads text files (the workflows, the CMake flag file and the test registrations).
- Q: Does it change the workflow, the job or any trigger? → A: No. The job already has the asked shape; the feature
  guards it. Any workflow edit would also start new CI behaviour, which the lead brief forbids.
- Q: How is "no recorded equal-manifest result on main" closed? → A: It needs one manual dispatch of windows-ci with
  `repro` ticked (2-4 h of CI). Agents never start CI runs, so it stays an open point: the lead or the owner starts the
  run and records the job's `repro/compare.txt` verdict as ledger evidence of MG-3064. No new documentation file is
  added (the tracked docs cap of 40).
- Q: AC-1 says "/Brepro not used". → A: That was true at the review; it is used now. The check makes it a rule: `/Brepro`
  must stay on every MSVC compile and on every MSVC link or archive, and the path block must keep `/d1trimfile` and
  `-ffile-prefix-map`.
- Q: Which workflows are read? → A: every `*.yml` file of `.github/workflows`. Only the `repro-release` job of
  windows-ci may run `repro_manifest.cmake` with `MODE=compare`.
- Q: May linux-ci and macos-ci keep their own `workflow_dispatch` trigger? → A: Yes. Only the manifest compare is
  limited to the windows-ci job; their manual triggers are untouched and not checked (FR-005).
- Q: Does a `pull_request` trigger of windows-ci count as a fault? → A: No; windows-ci runs on pull requests today. The
  job's own condition is what keeps the comparison manual, so the condition is checked, not the workflow's triggers
  (FR-002), except `schedule`, which has no reason to exist there (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The comparison cannot quietly become a push or CTest step (Priority: P1) [AC-2, AC-3]

A maintainer edits a workflow or a test file. If the edit would make the two-clean-builds comparison run without a
person starting it, or put it into the test suite, a named check fails and says which rule was broken.

**Why this priority**: it is the asked guarantee; a 2-4 hour job on every push would block all CI.

**Independent Test**: CTest `build.repro_dispatch_policy` on the real tree passes; on planted copies each fault fails
with its reason.

**Acceptance Scenarios**:

1. **Given** the repository as it is, **When** the check runs, **Then** it passes and prints one line per rule.
2. **Given** a copy in which the job's condition also allows `push`, **When** the check runs, **Then** it fails with
   reason `job-condition`.
3. **Given** a copy in which the `repro` input defaults to `true`, **When** the check runs, **Then** it fails with
   reason `input-default`.
4. **Given** a copy in which windows-ci gains a `schedule` trigger, **When** the check runs, **Then** it fails with
   reason `schedule-trigger`.
5. **Given** a copy in which another job of windows-ci, or linux-ci or macos-ci, runs the manifest compare, **When** the
   check runs, **Then** it fails with reason `compare-elsewhere` and names the file.
6. **Given** a copy in which a CTest file under `tests/` runs `repro_manifest.cmake` other than the planted-folder test,
   **When** the check runs, **Then** it fails with reason `compare-in-ctest` and names the file.

### User Story 2 - The job keeps comparing two clean builds (Priority: P1) [AC-1]

The manual job must stay a real two-clean-builds comparison: two folders, no compiler cache, reproducible paths on, a
manifest each and one compare.

**Independent Test**: planted copies of the job without these parts fail.

**Acceptance Scenarios**:

1. **Given** a copy in which the job turns the compiler cache on, **When** the check runs, **Then** it fails with
   reason `job-cache`.
2. **Given** a copy in which the job checks out or builds only one folder, **When** the check runs, **Then** it fails
   with reason `job-two-folders`.
3. **Given** a copy in which the job's configure lacks `MIDIGENESIS_REPRODUCIBLE_PATHS=ON` or the job has no compare
   step, **When** the check runs, **Then** it fails with reason `job-steps`.

### User Story 3 - The reproducibility flags stay in place (Priority: P2) [AC-1]

**Independent Test**: planted copies of the flag file fail.

**Acceptance Scenarios**:

1. **Given** a copy without `/Brepro` on the MSVC compile options, **When** the check runs, **Then** it fails with
   reason `brepro-compile`.
2. **Given** a copy without `/Brepro` on the MSVC link options, **When** the check runs, **Then** it fails with reason
   `brepro-link`.
3. **Given** a copy whose path block lacks `/d1trimfile` or `-ffile-prefix-map`, **When** the check runs, **Then** it
   fails with reason `path-flags`.

### Edge Cases

- A named file is missing (no windows-ci.yml, no flag file): the check stops with an input error (exit code 2 style
  FATAL message), never a pass.
- Several faults in one copy: every broken rule is listed in one run.
- The job block cannot be found (renamed job or other indentation): the check fails with reason `job-missing` and skips
  the job rules (FR-002, FR-007), so a reformatted workflow is never a silent pass.
- Comment lines in the workflow that mention `push` or `schedule` are ignored; only YAML keys and the job's `if:` value
  count.
- The planted-folder test `tests/cmake/repro_manifest_test.cmake` and its registration in `tests/build.cmake` run the
  manifest tool on small planted folders only; they are allowed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST only read files under the given root; it MUST change no file, start no build, compiler,
  network call or Python, and download nothing.
- **FR-002**: The `repro-release` job of windows-ci MUST run only when `github.event_name == 'workflow_dispatch'` and the
  `repro` input is set; any other event name in its condition fails (`job-condition`).
- **FR-003**: The `repro` input MUST be a boolean with default `false` (`input-default`).
- **FR-004**: windows-ci, the only workflow that holds the job, MUST have no `schedule`
  key (`schedule-trigger`).
- **FR-005**: Only the `repro-release` job of windows-ci MAY run `repro_manifest.cmake` with `MODE=compare`; any other
  job or workflow file doing so fails (`compare-elsewhere`).
- **FR-006**: Under `tests/`, only `tests/cmake/repro_manifest_test.cmake` and the registration of `build.repro_manifest`
  MAY name `repro_manifest.cmake`; another `.cmake` or `CMakeLists.txt` file naming it fails (`compare-in-ctest`).
- **FR-007**: The job MUST configure with `MIDIGENESIS_SCCACHE=OFF` and without any compiler-cache action
  (`job-cache`), MUST use two checkout folders and build both (`job-two-folders`), and MUST configure with
  `MIDIGENESIS_REPRODUCIBLE_PATHS=ON` and run `MODE=write` and `MODE=compare` (`job-steps`).
- **FR-008**: `cmake/MidiGenesisCompilerFlags.cmake` MUST keep `/Brepro` in the MSVC compile options (`brepro-compile`)
  and in the MSVC link and static-library options (`brepro-link`), and the MG-1012 path block MUST keep `/d1trimfile`
  and `-ffile-prefix-map` (`path-flags`).
- **FR-009**: The check MUST print `repro_policy: OK (11 rules)` on success (the 11 reasons other than `job-missing`), and one `repro_policy: FAIL <reason>: <text>`
  line per broken rule followed by a fatal message otherwise.
- **FR-010**: CTest `build.repro_dispatch_policy` MUST run the check on the real tree and on one planted copy per fault
  of US1-US3 under its scratch folder, and MUST pass only when the real tree passes and every planted copy fails with
  exactly its planted reason. It prints `repro_dispatch_policy_test: OK` on success.
- **FR-011**: No workflow, job, trigger, build flag or product file changes; Windows outputs stay byte-identical.

### Key Entities

- **Policy rule**: a reason word (FR-002..FR-008) and the text that names the file and what is wrong.
- **Planted copy**: a scratch copy of the files the check reads with one text replaced.

## Success Criteria *(mandatory)*

- **SC-001**: On the real tree the check passes with all rules counted.
- **SC-002**: 12 of 12 planted faults (job-condition, input-default, schedule-trigger, compare-elsewhere in windows-ci,
  compare-elsewhere in linux-ci, compare-in-ctest, job-cache, job-two-folders, job-steps, brepro-compile, brepro-link,
  path-flags) are caught with their own reason.
- **SC-003**: The test finishes in under 60 seconds and never starts a compiler.
- **SC-004**: The diff changes no workflow file and no build flag.

## Assumptions

- The equal-manifest record on main needs one manual run of windows-ci with `repro` ticked, started by the lead or the
  owner; it is reported as an open point and recorded as ledger evidence, never by an agent.
- `governance.cmake_script_policy` asks every new `cmake -P` script to start with `cmake_minimum_required(VERSION 3.25)`.
- The new test is registered in `tests/build.cmake` beside `build.repro_manifest`; it is a build-independent script
  test and runs in the Release suite.
