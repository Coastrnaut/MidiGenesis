# Feature Specification: A failed compose leaves no files behind

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1630 (CAP-0228 AC-1): a compose that fails in a folder that is not a workspace leaves no files behind, so
a later create in that folder works. Test backlog.cap_0228.ac01_failed_compose_leaves_no_files [fail: an empty
workspace database is left and blocks create].

**On main today (met)**: MG-878 made `compose` (and `album set`) refuse a missing, an empty or an unrelated folder
before opening anything, with a message that says nothing was created and names create; the folder is left exactly as
it was and a following create works (src/cli_ws/ws_cli.cpp:636-648 `openExistingForWrite`, used by `cmdCompose` at
:2040; test cli.r6_compose_empty_folder, tests/cli/CMakeLists.txt:948-956, script
tests/cli/ws_paths/compose_empty_folder.cmake). What is missing is the AC's own test name, so the acceptance can be
recorded, and a check that names the AC's failure (no workspace database is left).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Does the AC get a new test or a second name on the existing one? → A: A second registration of the same MG-878
  script under the AC's name, with its own work folder, so the two never share files
- Q: Which other compose routes are in scope? → A: Only the song tool's compose on a folder; the studio window and the
  studio commands never compose into an arbitrary folder (they work on an open song)
- Q: What counts as "no files behind"? → A: The full folder listing, hidden files included, is the same before and
  after, and the song database file name is absent

### Session 2026-12-23

Independent reader acc0 found the reason for the story's priority missing; answered with the reader's sentence.

- Q: Why does this story have priority P1? → A: A refused compose that leaves a database behind blocks the create the
  person runs next.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start over after a compose in the wrong folder (Priority: P1)

A musician runs compose on a folder by mistake (it does not exist yet, or it is empty, or it holds other files). The
compose is refused with a message that says nothing was created and that create comes first. The folder is as it was:
no song database, no lock file. Creating a song there afterwards works (for a missing or empty folder).

**Why this priority**: a refused compose that leaves a database behind blocks the create the person runs next.

**Independent Test**: compose on a missing, an empty and an unrelated folder: each refused (exit 3) with the reason;
the folder listing is unchanged, including hidden files; no song database file exists; create then succeeds in the
missing and empty cases.

**Acceptance Scenarios**:
1. **Given** a folder that does not exist, **When** compose runs on it, **Then** it is refused, the folder still does
   not exist, and a create there succeeds.
2. **Given** an empty folder, **When** compose runs on it, **Then** it is refused, the folder stays empty (no song
   database, no lock file), and a create there succeeds.
3. **Given** a folder with other files, **When** compose runs on it, **Then** it is refused and the folder holds
   exactly the same files.

### Edge Cases

- A folder with other files: create still refuses it afterwards, by design (a song is created only in a new or empty
  folder); the AC's "later create works" applies to the missing and empty cases.
- `album set` on such a folder: the same refusal (already covered by the same script).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A compose on a folder that holds no song MUST be refused before anything is written there.
- **FR-002**: After the refusal the folder MUST hold exactly what it held before (no song database, no lock file, no
  other file), and the refusal MUST say that nothing was created and that create comes first.
- **FR-003**: A create on the missing or empty folder afterwards MUST succeed.
- **FR-004**: The acceptance MUST be checked under the AC's own test name, with an explicit check that no song
  database file exists after the refusal.

### Key Entities

- None new.

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 folder kinds are refused and unchanged; 0 song database files exist after the refusals.
- **SC-002**: 2 of 2 creates (missing and empty folders) succeed afterwards.

## Assumptions

- Song kinds: workspace songs (compose writes into a workspace); a classic `.mgproj` file is not a compose target.
- Offline; compose's product route is offline only; no provider calls or spend; no metric rows.
- No product change is expected; if the new database check fails on main, the fix is a separate routine change.
