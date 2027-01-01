# Feature Specification: Corrupt switcher preference with a pending project (MG-2483, extends MG-393)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2483, rule-8 addition to the passed MG-393 (workspace switcher). AC-1: the switcher tests do not cover a corrupt saved preference combined with a pending project. Owner-start.

"Pending project" means the studio restores the saved workspace and level before any song is open (the project is still being chosen or opened, so nothing is published yet).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: When is the damaged saved value replaced? → A: As today: applying the restored state saves the applied workspace and level, so the damaged text is replaced by the fallback at startup; the studio test records this and does not change it (FR-005).
- Q: Which damaged values are tested? → A: Five kinds: an unknown name ("mixer"), a wrong case ("Arrange"), a number ("3"), a value of 300 characters, and a control character ("arrange\n"); saved ids are the exact lower-case ids (compose, edit, arrange, analyze, history; levels simple, professional). Empty stays a first run (FR-001).
- Q: Is the level checked with the dispatcher too? → A: No; the level is applied directly, not through a command; only workspace selection goes through the dispatcher (FR-002).

### Session 2026-12-31

- Q: Is the window's part (FR-005, planned as the split MG-2483-gui) built here? → A: Yes: the test `test_mg2483_damaged_switcher` (offscreen) covers it. No product change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A damaged setting never blocks or bends startup (Priority: P1)

A person whose saved workspace or level setting is damaged starts the studio and then opens a song. They see Compose and
Simple, are told once that the saved workspace was not recognised, can switch workspaces before and after the song opens, and the
song opens unchanged.

**Why this priority**: AC-1, the only acceptance item.

**Independent Test**: With nothing published, restore each damaged value (empty is not damaged; the five kinds listed in Clarifications) for the workspace, the level, and both: the result is Compose and Simple, flagged
as not recognised for each damaged value only. Selecting a workspace then works with no song open; then the song is published, and
the workspace stays as selected, the song's revision, serial and read-only flag are those the publish gave, and every
workspace can still be selected in one interaction.

**Acceptance Scenarios**:

1. **Given** a damaged saved workspace and no open song, **When** the saved state is restored, **Then** the workspace is Compose, it is flagged as not recognised, and no refusal is raised.
2. **Given** a damaged saved level and a valid saved workspace, **When** restored with no open song, **Then** the workspace is the saved one, the level is Simple, and only the level is flagged.
3. **Given** the restored state and no open song, **When** the person selects any workspace, **Then** it is accepted (workspace selection needs no song), while a command that needs a song is still refused as "needs an open song".
4. **Given** that state, **When** a song is then opened, **Then** the selected workspace is kept and the song's revision, serial and read-only flag are exactly those published.

### Edge Cases

- Both values damaged: both flagged; Compose and Simple.
- The damaged value is the name of a future workspace: treated as damaged (falls back, flagged).
- An empty value is a first run, not damage: not flagged (as MG-393).
- The song fails to open after the restore: the workspace stays selected and nothing is published.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Restoring a damaged saved workspace or level with no open song MUST give Compose and Simple respectively, flag only the damaged value, and raise no refusal.
- **FR-002** (AC-1): Selecting a workspace with no open song MUST be accepted from every command source; commands that need a song MUST still be refused with the existing "needs an open song" refusal.
- **FR-003** (AC-1): Opening the song after such a restore MUST keep the selected workspace and change no published song state.
- **FR-004**: The saved setting MUST stay outside the song; nothing about the restore is written into the song.
- **FR-005** (split MG-2483-gui): The studio window MUST show the existing notice "The saved workspace was not recognised; showing Compose." once at startup when the workspace value was damaged, before and independent of any song opening; the fallback replaces the damaged saved text when the restored state is applied (current behaviour, recorded by the test).

### Key Entities

- **Saved switcher setting**: workspace and level text under the per-user keys (existing, MG-393).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All damaged-value cases (the 5 kinds of Clarifications x workspace, level, both) give the fallback and the right flags with no open song (test `backlog.r8_210.ac01_corrupt_preference_pending_project`).
- **SC-002**: Workspace selection succeeds from all five command sources before the song opens, and 0 song-state fields change when it opens (same test).
- **SC-003**: The gated MG-393 switcher test still passes unchanged (rerun `^core\.shell_switcher$`).

## Assumptions

- Test-only in the core: the existing restore and dispatcher behaviour is expected to pass; a failing case is a finding fixed with the smallest change in src/shell.
- The studio window part (FR-005) belongs to the studio window slot and is a separate split.
