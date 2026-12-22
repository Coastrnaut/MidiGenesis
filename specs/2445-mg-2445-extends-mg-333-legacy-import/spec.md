# Feature Specification: Importing a very large project is refused cleanly (extends MG-333)

**Feature Branch**: `feat/r7-g028-song` (no own branch; spec folder `specs/2445-mg-2445-extends-mg-333-legacy-import`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2445, a rule-8 addition to the passed MG-333 (Legacy import), source R8-172, group R7-G028. AC-1: "import
very large project refuse cleanly @ cli-ws-import-output". Test `backlog.r8_172.ac01`, failing when MG-333 behaviour is
reverted. Today a project file over the project size limit is refused with "file exceeds size limit" (the limit is not
named), and a project under that limit whose song is too large to store is read, a new song folder is created, and the
import then fails at the save with a storage error and is undone.

## Clarifications

### Session 2026-12-22

- Q: Which exit status does a too-large refusal give on the command line? → A: The input/output status (3), the same as
  an unreadable source today, so the shared exit table is not changed; the code `ws.import.too_large` tells the two
  apart.
- Q: What is measured against the stored-song limit? → A: The song exactly as it would be stored (its canonical stored
  form), so the check refuses precisely the imports the save would refuse, and nothing that would have saved.
- Q: Do other source formats (MIDI file, plan, song text) get the stored-song check? → A: Yes, every format read by the
  import gets it, because they all become a stored song; the file-limit sentence is for project files, which have the
  project file limit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A project that is too large is refused before anything is created (Priority: P1)

The person imports an old project file into a new song folder from the command line. When the project is too large
(the file itself, or the song it holds once stored), the import stops at once with one plain sentence that says which
limit was passed, nothing is created and the project file is not changed.

**Why this priority**: a late failure after the folder is made wastes time and can leave the person unsure whether
anything was written; a message without the limit leaves them unable to act.

**Independent Test**: import a project file over the file limit, and one under it whose song is over the stored-song
limit; both are refused before the target folder exists, with the limit named and no path printed.

**Acceptance Scenarios**:

1. **Given** a project file larger than the most a project file may hold, **When** the person imports it into a new
   folder, **Then** the import is refused with a "too large" code and one sentence naming the file limit, the target
   folder is not created and the project file is unchanged.
2. **Given** a project file within the file limit whose song is larger than the most a stored song may hold, **When** the
   person imports it, **Then** it is refused the same way (naming the stored-song limit) before the target folder is
   created, not by a storage error after the folder was made.
3. **Given** either refusal with machine-readable output requested, **When** the import is refused, **Then** the output
   carries the same code and sentence and no source or target path.

---

### User Story 2 - Large projects that fit still import, and old projects import as before (Priority: P2)

**Why this priority**: the new checks must not refuse anything that imported before.

**Independent Test**: import a large project that fits both limits and a small ordinary project; both import and their
songs equal the projects' songs.

**Acceptance Scenarios**:

1. **Given** a project with many notes that fits both limits, **When** it is imported, **Then** it succeeds and the stored
   song equals the project's song.
2. **Given** an ordinary small old project, **When** it is imported, **Then** the result (song, fingerprints, report) is
   the same as before this feature.

### Edge Cases

- A project exactly at a limit imports (limits are "larger than", not "at least").
- A missing or unreadable project keeps its existing refusal (not "too large").
- A too-large project given with a journal: refused before the journal or target is touched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A project file larger than the project file limit MUST be refused with the code `ws.import.too_large` and
  one sentence naming that limit in MiB.
- **FR-002**: A project whose song, in its stored form, is larger than the stored-song limit MUST be refused with the
  code `ws.import.too_large` and one sentence naming that limit in MiB, before the target folder is created; the same
  check applies to every import source format.
- **FR-006**: On the command line both refusals MUST exit with the input/output status (3).
- **FR-003**: Both refusals MUST leave no target folder (or leave an existing empty one empty), MUST NOT change the
  source, and MUST NOT print a path.
- **FR-004**: Projects within both limits MUST import exactly as before (song, fingerprints and report unchanged).
- **FR-005**: The acceptance test MUST fail when the MG-333 import is reverted to its passed state (planted control).

### Key Entities

- **Project file limit**: the most bytes a project file may hold (256 MiB today).
- **Stored-song limit**: the most bytes one stored song may hold (64 MiB today).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 too-large cases are refused with the limit named, 0 folders created, source bytes unchanged.
- **SC-002**: 0 refusal outputs contain a path.
- **SC-003**: 2 of 2 fitting projects (one large, one ordinary) import and match their source songs.
- **SC-004**: The test fails on a planted revert of the new checks.

## Assumptions

- The command-line import is the surface; the same reader is used by other import paths, which gain the same refusal.
- The limits themselves are not changed.
- Stored songs are not re-read or changed; the check applies to new imports only.
- The test creates large files only in a temporary folder and removes them; no real disk is filled.
