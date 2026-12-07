# Feature Specification: Linux CI job on dev fixtures, the no-registered-inputs guard, Linux build docs and the Track B runbook

**Feature Branch**: `feat/mg-992-993-linux-ci` (Round 7 group L4, spec directory `specs/993-mg-993-linux-ci-job`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-993: a GitHub Actions Linux job (GCC, Release, ctest on the linux-gcc preset) beside windows-ci on GitHub-hosted ubuntu-latest only, sccache only if already installed, build dependencies installed inside the job only, windows-ci unchanged, a note-hash comparison step and a windows_only skip report step; `governance.r7_linux_dev_only` refuses a Linux job or test that names registered evaluation inputs, out/r6-holdout or a registered entry run before the Windows record exists, with a planted case; docs/guides/build.md Linux section and the Track B runbook (frozen commit unchanged, after the Windows run of record, `mg_evidence bundle compare` and `equiv compare`, outputs to the private MidiGenesis-out repository, reproduction-rules.md as the comparison rules, run of record Windows only), checked by `docs.r7_track_b_runbook`. The Linux job's first green run on main is confirmed by the lead after merge."

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md: no blocking questions); each answer is the recommended option, a reversible lead decision.

- Q: Which part of the presets file does the guard scan, only the Linux presets or the whole file? → A: The whole CMakePresets.json (stricter and simpler; no preset names any forbidden input today).
- Q: How does the guard decide that a workflow is a Linux workflow? → A: A workflow file with any `runs-on:` value containing `ubuntu` or `linux`, or a file name starting with `linux`; such a file is scanned whole, comments included.
- Q: Should the Linux job also build the Qt-free core presets? → A: No, only `linux-gcc` Release with tests, as the plan entry says; the core and Clang variants stay for a later change.
- Q: Should Linux test failures be allowed to pass the job while Linux is new (continue-on-error)? → A: No; a failing test makes the job red, so the first run reports Linux defects honestly; the lead confirms the first green run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every push to main is also built and tested on Linux (Priority: P1)

A maintainer pushes to main. Beside the Windows workflow, a Linux workflow builds the project with GCC in Release
on a GitHub-hosted Ubuntu runner and runs the Release test suite on dev fixtures, so Linux portability defects show
up on the next push instead of during the reproduction.

**Why this priority**: Linux is the second platform (owner amendment 2026-12-06); without a Linux job none of the
Round 7 Linux work is ever exercised.

**Independent Test**: the workflow file parses as valid YAML, declares one job on `ubuntu-latest`, configures with
the `linux-gcc` preset, builds `linux-gcc-release`, runs `ctest --preset linux-gcc-release`; its first run on main
is the end-to-end proof (lead confirms after merge).

**Acceptance Scenarios**:

1. **Given** a push to main that touches more than docs, **When** CI starts, **Then** both the Windows workflow (byte
   unchanged) and the Linux workflow start; docs-only pushes start neither (same path filters).
2. **Given** the Linux job, **When** it runs, **Then** it installs build tools inside the job only, uses a compiler
   cache only when one is already installed on the runner, and never uses a paid or self-hosted runner.
3. **Given** the Linux job, **When** the build finishes, **Then** a separate step runs the dev-fixture note-hash
   comparison (`core.r7_note_identity`) before the full suite, so a sort-tie or library difference is visible on
   its own.
4. **Given** the Linux job, **When** tests run, **Then** a step lists every `windows_only` test with its reason
   (MG-992), and the suite's result is the job's result.

---

### User Story 2 - Linux CI never touches registered evaluation material (Priority: P1)

A maintainer (or a later feature) edits the Linux workflow or a Linux test. The guard `governance.r7_linux_dev_only`
refuses any Linux job or Linux test that names the sealed evaluation set (out/r6-holdout, its backup, the holdout
fixtures or prompts), a registered-mode entry run, or the private results repository, because the run of record
stays on Windows and Linux uses dev fixtures only.

**Why this priority**: custody and no-peek rules: a CI job must not read registered inputs before the Windows record
exists.

**Independent Test**: the guard passes on the current tree and refuses planted Linux workflows and tests that name a
forbidden input, while a Windows-only workflow is out of its scope.

**Acceptance Scenarios**:

1. **Given** a planted Linux workflow that names out/r6-holdout, **When** the guard runs, **Then** it fails naming the
   file, line and pattern.
2. **Given** a planted Linux workflow that runs an experiment entry in registered mode (a bin root), **When** the guard
   runs, **Then** it fails.
3. **Given** a planted Linux test file that names the holdout prompts, **When** the guard runs, **Then** it fails.
4. **Given** the current tree, **When** the guard runs, **Then** it passes.

---

### User Story 3 - A person can build on Linux and knows how Track B will run (Priority: P2)

A developer reads the build guide and finds a Linux section (prerequisites, presets, build, test, what is and is not
verified). A researcher reads the Track B runbook and knows Track B builds the frozen commit unchanged on Linux, runs
only after the Windows run of record, uses the named comparators, writes outputs to the private results repository,
follows reproduction-rules.md, and that the run of record is Windows only.

**Why this priority**: documentation that the reproduction plan relies on; cheaper than the CI job but needed before
the freeze.

**Independent Test**: `docs.r7_track_b_runbook` passes on the runbook and refuses a planted runbook that omits the
comparison rules or the Windows-only statement; the docs link checks pass.

**Acceptance Scenarios**:

1. **Given** the runbook, **When** the docs check runs, **Then** it finds a working link to reproduction-rules.md, the
   statement that the run of record is Windows only, the no-patch rule, the order (after the Windows run of record),
   both comparators and the private results repository.
2. **Given** a planted runbook missing the reproduction-rules.md link, **When** the check runs, **Then** it fails.

### Edge Cases

- The runner has no compiler cache installed (the normal case on hosted Ubuntu): the job compiles without a cache and
  says so in its log; it never downloads one.
- Qt 6.5+ is not available from the Ubuntu archive of the hosted runner: Qt is acquired in the job from the official
  Qt archives by the same action and pinned version family the Windows job uses (6.8.3), cached.
- A Windows-only test: disabled with a reason on Linux (MG-992), listed by the skip report, never counted as passed.
- A Linux test failure caused by a portability defect: the job is red; the defect is fixed in a scoped follow-up
  (MG-994..MG-999 reserved for freeze-critical fixes), never by weakening a Windows test.
- The comparators `mg_evidence bundle compare` and `equiv compare` arrive with groups G1/G2 (MG-906..MG-912); the
  runbook names them as the Track B comparators and says Track B does not start before they and the Windows record
  exist.
- A result that depends on library behaviour: reported library_unspecified (reproduction-rules.md), never a pass.
- The guard's scope: Linux workflows (any workflow with a Linux runner), the Linux presets file and Linux test folders;
  the Windows workflow and the guard's own planted cases are outside its scope.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new workflow `.github/workflows/linux-ci.yml` MUST define one job on GitHub-hosted `ubuntu-latest` with
  GCC, configuring with preset `linux-gcc`, building `linux-gcc-release` and running `ctest --preset linux-gcc-release`; test failures fail the job (no continue-on-error); no other preset
  is built.
- **FR-002**: The Linux workflow MUST use the same triggers and docs-only path filters as windows-ci, read-only
  repository permissions, no secrets, one run per ref at a time, and a job time limit (180 minutes).
- **FR-003**: Build dependencies MUST be installed inside the job only (Ubuntu packages through apt, Qt 6.8.3 for
  Linux GCC x64 through the same Qt install action as windows-ci, cached); nothing is installed on any developer
  machine and the build itself downloads nothing.
- **FR-004**: The job MUST use a compiler cache only when sccache is already installed on the runner, and MUST say in
  its log which case applied.
- **FR-005**: The job MUST run `core.r7_note_identity` (and the two portable-source scans) as a separate step before
  the full suite, and MUST print the `windows_only` tests with their reasons as a separate step.
- **FR-006**: `.github/workflows/windows-ci.yml` MUST stay byte-unchanged.
- **FR-007**: `governance.r7_linux_dev_only` MUST refuse, in every Linux workflow (a `runs-on:` value containing `ubuntu`
  or `linux`, or a file name starting with `linux`), in the whole CMakePresets.json and in the Linux test folders
  (tests/r7/linux*), any mention of: out/r6-holdout or its backup folder, the holdout fixtures
  (tests/fixtures/r6/holdout), the holdout prompts (protocol/prompts/holdout.json), a registered-mode run (`--bin-root`,
  `--mode registered`), or the private results repository (MidiGenesis-out). Each refusal names file, line and pattern.
- **FR-008**: The guard MUST refuse at least three planted cases (holdout path in a Linux workflow, registered run in a
  Linux workflow, holdout prompts in a Linux test) and accept a Windows-only workflow and the clean tree.
- **FR-009**: The guard applies unconditionally in this feature; lifting any part of it after the Windows run of record
  is a later explicit change (Track B runs by the runbook, outside CI).
- **FR-010**: docs/guides/build.md MUST gain a Linux section: prerequisites (GCC or Clang, CMake 3.25+, Ninja, Qt 6.5+
  for Linux), the presets (linux-gcc, linux-clang and their core variants), build and test commands, offscreen Qt for
  tests, Windows-only tests skipped with reasons, and the status (unverified until the Linux CI job is green; the run
  of record stays on Windows).
- **FR-011**: docs/lab/engineering/rounds/round7/track-b-runbook.md MUST state: Track B builds the frozen commit
  unchanged on Linux and any patch invalidates the track; it runs only after the Windows run of record; the
  comparators are `mg_evidence bundle compare` and `equiv compare`; outputs go to the private MidiGenesis-out
  repository; the comparison rules are reproduction-rules.md (linked); the run of record is Windows only; mismatches
  use the closed cause list of reproduction-rules.md including library_unspecified.
- **FR-012**: `docs.r7_track_b_runbook` MUST check FR-011's required statements and the link, and refuse a planted
  runbook without the reproduction-rules.md link and one without the Windows-only statement.
- **FR-013**: The new checks MUST be mg_repo_check subcommands with CMake drivers (C++ tooling rule); no Python.
- **FR-014**: No paid runner, no self-hosted runner, no secret; no registered input, out/r6-holdout or its backup is
  read by this feature's tests or job.

### Key Entities

- **Linux workflow**: a workflow file with at least one job whose runner is Linux.
- **Forbidden reference**: one of the patterns of FR-007.
- **Runbook statement**: one required sentence or link of FR-011.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The Linux workflow's first run on main completes green (confirmed by the lead after merge; not
  measurable on this host).
- **SC-002**: windows-ci.yml has zero changed bytes.
- **SC-003**: `ctest --preset windows-msvc-release -R "^(governance\.r7_linux_dev_only|docs\.r7_track_b_runbook)$"`
  passes, refusing every planted case (at least 3 for the guard and 2 for the runbook, as FR-008 and FR-012 require).
- **SC-004**: The docs link checks (`docs.*`) pass with the new and edited pages.
- **SC-005**: The workflow file parses as YAML and names exactly one job, on `ubuntu-latest`, with a 180-minute limit.

## Assumptions

- The development host has no Linux toolchain and cannot push; the Linux job is first run on GitHub after the lead
  merges and pushes; until then every Linux statement is unverified.
- `ubuntu-latest` is GitHub-hosted and free for this repository (no paid runner, as the plan says).
- The Qt install action already used by windows-ci supports Linux GCC x64 kits of Qt 6.8.3 (same action, same version).
- `mg_evidence` (groups G1/G2) is not yet on main; the runbook names its commands as the planned comparators.
- reproduction-rules.md (docs/lab/paper/v2/) is research-owned and is linked, not edited.
