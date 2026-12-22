# Feature Specification: MG-2780 the separate macOS CI workflow (extends MG-993)

**Feature Branch**: `feat/r7-g113-build` (folder `specs/2780-mg-2780-extends-mg-993-linux-ci-job-on-dev-fixtures-the-no-registere`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2780, rule-8 addition to the passed MG-993 (source R8-507, units NA-0451, NA-0496, NA-0510, NA-0555). AC-1 and AC-3: separate macos-ci.yml workflow {docs/lab/macos.md:374}, tests backlog.r8_507.ac01 and ac03. AC-2 and AC-4: move the CI Qt pin to a release without AGL (backlog) {docs/lab/macos.md:3235}, tests backlog.r8_507.ac02 and ac04."

## Context

MG-993 (pass) added the Linux CI job beside windows-ci. The Mac's proposal 1 (docs/lab/macos.md:374) asked for a
separate workflow `macos-ci.yml` rather than macOS jobs inside the other workflows; that file now exists (name
`macos-ci`, Apple Silicon runner `macos-26`, Qt 6.8.3 like windows-ci and linux-ci). Nothing checks that the macOS work
stays in its own workflow, so a later edit could fold a macOS job into linux-ci or a Linux job into macos-ci unseen. The
residual of AC-1 and AC-3 is that proof.

The PM's note of 2026-12-07 23:30 EST (docs/lab/macos.md:3235) recorded a lead decision: the CI Qt kit is patched for
now (MAC-CI-003: the AGL link line of Qt 6.8.3's FindWrapOpenGL.cmake is deleted in the CI kit, and the build step
refuses a configured `-framework AGL`), and moving the CI Qt pin to a release without AGL goes to the backlog. That move
is AC-2 and AC-4.

## Clarifications

### Session 2026-12-22

- Q: When does a job count as "running cmake or ctest"? → A: When a non-comment line of the job's text contains the word `cmake` or `ctest` followed by a space or the line end (so `cmake --build`, `ctest -j` count; names such as `cmake_minimum_required` or `MidiGenesisCompilerCache.cmake` do not).
- Q: Which files are workflow files for the name rule? → A: Every `*.yml` and `*.yaml` file directly under `.github/workflows/`; the name must equal the file name without its extension.
- Q: What is the MG-993 passed state planted for AC-3? → A: macOS work folded into another workflow: a job on a `macos-` runner added to the planted `linux-ci.yml`.

## Scope

- **In scope**: AC-1 and AC-3, two checks of the workflow files.
- **Out of scope (deferred, not built here)**: AC-2 and AC-4. Moving the pin means the macOS job installs a different
  Qt release than 6.8.3 (the open-source 6.8 line ends at 6.8.3, so an AGL-free kit is another version), which is a new
  CI download and splits the one Qt version that windows-ci, linux-ci and macos-ci share today. The group brief forbids
  CI edits that add downloads, and the version choice is the owner's. Proposed split for the lead: a new id "Move the
  macOS CI Qt pin to an AGL-free release" carrying AC-2 and AC-4 with tests backlog.r8_507.ac02 and backlog.r8_507.ac04,
  started on an owner decision on the Qt version for all three workflows.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - macOS CI stays a workflow of its own (Priority: P1)

A maintainer editing the CI files learns from a named failing test if the macOS workflow disappears, is renamed, or
starts building or testing on a non-macOS runner.

**Why this priority**: AC-1, the reason for the id.

**Independent Test**: Run `backlog.r8_507.ac01` on the repository (pass) and on planted copies (each fails).

**Acceptance Scenarios**:

1. **Given** the repository, **When** `backlog.r8_507.ac01` runs, **Then** it passes and names the macOS jobs it found
   (`compile`, `core`, `qt`) and the control jobs (`qt-retry`).
2. **Given** a planted tree without `.github/workflows/macos-ci.yml` (the MG-993 passed state), **When** the check runs,
   **Then** it refuses it naming the missing file.
3. **Given** a planted `macos-ci.yml` whose top-level `name:` is not `macos-ci`, **When** the check runs, **Then** it
   refuses it.
4. **Given** a planted `macos-ci.yml` with a job on a non-macOS runner that runs `cmake` or `ctest`, **When** the check
   runs, **Then** it refuses it naming the job.
5. **Given** a planted `macos-ci.yml` whose job calls another workflow file (`uses: ./.github/workflows/...`), **When**
   the check runs, **Then** it refuses it.

---

### User Story 2 - the other workflows stay free of macOS work (Priority: P1)

The same maintainer learns from a second test if windows-ci or linux-ci starts running a macOS runner or a macOS preset,
or if two workflows share a name.

**Why this priority**: AC-3, the other side of the separation.

**Independent Test**: Run `backlog.r8_507.ac03` on the repository (pass) and on planted copies (each fails).

**Acceptance Scenarios**:

1. **Given** the repository, **When** `backlog.r8_507.ac03` runs, **Then** it passes and names the workflows it checked.
2. **Given** a planted `linux-ci.yml` with a job on a `macos-` runner (macOS folded back into another workflow, the
   MG-993 passed shape), **When** the check runs, **Then** it refuses it.
3. **Given** a planted `windows-ci.yml` that runs `--preset macos-appleclang`, **When** the check runs, **Then** it
   refuses it.
4. **Given** a planted workflow whose `name:` repeats another workflow's name or differs from its file name, **When**
   the check runs, **Then** it refuses it.

### Edge Cases

- A control job on another runner (today `qt-retry` on `ubuntu-latest`, which only dispatches a new run through the
  GitHub API) is allowed when its steps run no `cmake` and no `ctest`.
- Runner labels are read from `runs-on:` lines of each job (a plain label; matrix or expression labels are refused as
  unreadable rather than passed).
- Comments (`#` lines) are ignored when looking for `cmake`, `ctest`, presets and runners.
- The checks read files only: no workflow runs, nothing is downloaded, no file under `.github/` changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `backlog.r8_507.ac01` MUST pass only when `.github/workflows/macos-ci.yml` exists, its top-level `name:`
  is `macos-ci`, every job whose steps run `cmake` or `ctest` has a `runs-on:` label starting with `macos-`, every other
  job runs neither, and no job calls another workflow file.
- **FR-002**: `backlog.r8_507.ac03` MUST pass only when no job in `windows-ci.yml` or `linux-ci.yml` has a `runs-on:`
  label starting with `macos-`, neither file names a `macos-` preset, and every workflow file under
  `.github/workflows/` has a unique top-level `name:` equal to its file name without `.yml`.
- **FR-003**: Each check MUST build its planted copies at run time in its scratch folder from the repository files and
  MUST fail if any planted copy is accepted; the MG-993 passed state is one planted copy of each.
- **FR-004**: On success each check MUST print `backlog.r8_507.acNN: OK (...)` with what it found; on a refusal it MUST
  print `FAIL acNN: <file>[ job <job>]: <reason>`.
- **FR-005**: The change MUST NOT edit any file under `.github/`, `CMakePresets.json` or product code; it adds only the
  test script, its registration and the governance side rows the repository's checks require.
- **FR-006**: The script MUST begin with `cmake_minimum_required(VERSION 3.25)` and read the YAML as plain text (no
  YAML library, no download).

### Key Entities

- **Workflow file**: `.github/workflows/<stem>.yml`, with a top-level `name:` and a `jobs:` map.
- **Job**: a two-space-indented key under `jobs:` with a `runs-on:` label and its step text.
- **Control job**: a job whose non-comment lines contain neither the word `cmake` nor `ctest` (Clarifications).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both tests pass on the repository at this feature's revision.
- **SC-002**: 100% of planted copies are refused: 4 for AC-1 (file missing, wrong name, build job on a non-macOS runner,
  call into another workflow) and 3 for AC-3 (macOS runner in linux-ci, macOS preset in windows-ci, duplicate or
  mismatched name).
- **SC-003**: The diff under `.github/`, of `CMakePresets.json` and of `src/` is empty.

## Assumptions

- Owner start: decisions 311 and 323 started group R7-G113; the lead binds the id.
- AC-1 and AC-3 have the same ledger wording; this spec gives AC-1 the macOS side and AC-3 the other side (lead
  default, reversible).
- AC-2 and AC-4 stay open until the owner picks the Qt version (see Scope); this feature cannot be recorded pass on
  its own until they are split off or done.
