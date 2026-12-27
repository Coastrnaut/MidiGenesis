# Feature Specification: Recovery listing, explicit last branch, one-move section history, reported dropped notes

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1643 (ledger, source CAP-0231, owner-start). AC-1 (AC-5 merged into it): recovery lists the last verified
version, any restored backup beside its original (labelled with the backup id and openable), and the later work that
is missing (`backlog.cap_0231.ac01_recovery_listing`). AC-2: returning to the studio shows the last viewed branch
explicitly and does not apply a candidate to main (`backlog.cap_0231.ac02_last_branch_explicit`). AC-3: moving a
section is reported in history as one move, not as deletes and inserts (`backlog.cap_0231.ac03_section_move_one_change`).
AC-4: notes dropped because they overlap a replaced region are reported, not dropped silently
(`backlog.cap_0231.ac04_replace_region_reports_dropped`).

Already on main: startup recovery scan (MG-346); restore as a new song with a `workspace.restored` record (MG-349);
per-branch view state (MG-404) and branch switching as view state (MG-382); section move with a note policy (MG-437);
version diff and history summaries (MG-383, MG-387); MGL patch region replacement, which drops a new note that would
overlap a kept note of the same pitch (MG-159) without saying so. MG-1642 part b adds the restored-copy label and the
history comparison that AC-1 reuses.

Smallest testable readings: "beside its original" means a song folder next to the original's folder (same parent
folder) holding the same song id; "the later work that is missing" means the versions of the original that the copy
lacks; the "last verified version" is the newest version on main that still reads completely and matches its
recorded fingerprints; the "replaced region" is the MGL patch region replacement (retile, regenerate, adjust).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Where is the last viewed branch recorded? → A: As a song-wide view preference (view state, beside the per-branch
  view of MG-404), written when the person switches branches; it is never a version, head or checkpoint.
- Q: How is a section move recognised in history? → A: When the order of section labels changed by exactly one section
  leaving one place and entering another, with the same length and content, and every note shift of the version is
  explained by that reorder; anything else is listed as today. The stored version and the two-version comparison
  output are unchanged; only the history entry's wording groups the move.
- Q: Does the dropped-note report change the patch result for existing callers? → A: No: it is an added list in the
  patch receipt; the music, diagnostics and revision strings are identical.
- Q: Does recovery look further than the original's parent folder for copies? → A: No; only the folders directly
  beside the original, at most 200 entries checked (the recovery list limit).

### Session 2026-12-23

- Q: Which acceptance items does MG-1643 build (independent reader aa4d)? → A: Scope: MG-1643 builds AC-1 to AC-4; the
  proposed size split into MG-1643b is withdrawn (the window's display stays the GUI split MG-1643-gui).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recovery shows what is safe and what is missing (Priority: P1)

After a crash and a restore, the musician opens recovery. It shows the last version that verifies, the restored copy
next to the original labelled with its backup id (and that it opens), and the versions made after the backup that the
copy lacks.

**Why this priority**: AC-1; a restored copy that silently replaces the original loses work.

**Independent Test**: back up, add 3 versions, restore the backup next to the original: the listing names the last
verified version, the copy with its backup id and "opens", and the 3 missing versions.

**Acceptance Scenarios**:

1. **Given** an original and a restored copy beside it, **When** recovery lists, **Then** both appear as separate
   entries; the copy is labelled with its backup id and marked openable; the original is unchanged.
2. **Given** 3 versions made after the backup, **When** recovery lists, **Then** they are listed as missing from the
   copy.
3. **Given** a damaged newest version in the original, **When** recovery lists, **Then** the last verified version is
   the newest version that still verifies.
4. **Given** no copy beside the original, **When** recovery lists, **Then** only the original appears.

---

### User Story 2 - Return to the branch last viewed (Priority: P1)

The musician closes the studio while viewing the "Bridge idea" draft, with a candidate waiting there. On return the
studio says "Opened on Bridge idea (last viewed)"; main is unchanged and the candidate still waits.

**Why this priority**: AC-2; opening main with the candidate applied is the named fail.

**Independent Test**: record "last viewed: draft D" with a pending candidate, reopen: branch D is reported explicitly,
main's head equals its head before, the candidate is still pending.

**Acceptance Scenarios**:

1. **Given** the last viewed branch was D, **When** the song is reopened, **Then** D is the reported branch with the
   words "last viewed".
2. **Given** a pending candidate on D, **When** the song is reopened, **Then** main's head and D's head are as before
   and the candidate is still pending.
3. **Given** D was archived since, **When** the song is reopened, **Then** main is opened and the message says D is
   archived.
4. **Given** no branch was recorded, **When** the song is reopened, **Then** main is opened and said so.

---

### User Story 3 - A section move is one change in history (Priority: P2)

The musician moves the chorus after the bridge. History shows one entry, "Moved section 'Chorus' from bar 9 to bar
17", not dozens of note changes.

**Why this priority**: AC-3.

**Independent Test**: move one section of a 4-section song: the history entry of that version names one move and no
note list.

**Acceptance Scenarios**:

1. **Given** a section move, **When** history is read, **Then** the entry names one move with label, old and new bar.
2. **Given** a move plus a pitch change in the same version, **When** history is read, **Then** it names the move and
   the one note change.
3. **Given** a version that only shifts notes without moving a section, **When** history is read, **Then** the entry is
   as today.

---

### User Story 4 - Dropped notes are reported (Priority: P2)

A region replacement writes new notes; one would overlap a kept, locked note of the same pitch and is dropped. The
result lists that note (track, bar, pitch) and why.

**Why this priority**: AC-4; a silent drop hides a change.

**Independent Test**: replace a region whose new notes include one same-pitch overlap with a locked note: the result
lists exactly that note.

**Acceptance Scenarios**:

1. **Given** a replacement with one overlapping new note, **When** it is applied, **Then** the result lists it with
   track, bar, beat, pitch and the reason "overlaps a kept note of the same pitch".
2. **Given** no overlap, **When** it is applied, **Then** the list is empty and the result is as today.
3. **Given** a dry run, **When** it runs, **Then** nothing is listed (no notes are placed in a dry run).

### Edge Cases

- A copy beside the original that does not open (damaged): listed, marked "does not open", with the error code.
- A folder beside the original with another song id: not listed.
- Two moves in one version: both named.
- A move of a locked section is refused by the section edit already; nothing new.
- Song kinds: AC-1..AC-3 cover workspace songs only; AC-4 covers every song that takes MGL patches (workspace songs and
  classic `.mgproj` projects alike), because the replacement acts on the score itself.
- Nothing in this feature sends anything or contacts a provider.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recovery MUST list the last verified version of the original, each restored copy beside it (backup id,
  openable or not with its error code) as a separate entry, and the versions of the original the copy lacks.
- **FR-002**: Recovery MUST never replace, move or change the original or the copy.
- **FR-003**: Reopening a workspace song MUST report the last viewed branch explicitly ("Opened on <name> (last
  viewed)."); when it is archived, main is opened with "<name> is archived; main is open."; when none is recorded or it
  no longer exists, main is opened with "No branch was recorded; main is open."
- **FR-004**: Reopening MUST NOT change any branch head and MUST NOT apply, accept or reject a pending candidate.
- **FR-005**: A version made by moving a section MUST appear in history as one move per moved section (label, old start
  bar, new start bar, notes moved), with other changes of that version listed as usual.
- **FR-006**: A region replacement MUST report every new note it drops for overlapping a kept note of the same pitch
  (track, bar, beat, pitch, reason); with none dropped the result is unchanged.
- **FR-007**: Stored songs and patches replay unchanged: the music produced is identical to today; only the report is
  added.

### Key Entities

- **Recovery listing**: last verified version, copies (backup id, openable, error code), missing versions.
- **Last view record**: branch id of the last viewed branch (view state, not song history).
- **Section move**: label, old start bar, new start bar, notes moved.
- **Dropped note**: track, bar, beat, pitch, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song the listing has 2 entries (original, copy), the copy's backup id, and exactly 3
  missing versions.
- **SC-002**: Reopen reports draft D; main's head and D's head unchanged; 1 candidate still pending.
- **SC-003**: The moved-section version's history entry names 1 move and 0 note changes.
- **SC-004**: The planted replacement lists exactly 1 dropped note; the score equals today's result.

## Assumptions

- The window's display of the listing, the reopen message and the dropped-note list is the GUI split MG-1643-gui
  (studio window slot).
- Depends on MG-1642 part b (restored-copy label and history comparison) for AC-1.
- Scope: MG-1643 builds AC-1 to AC-4 (no size split; Clarifications 2026-12-23). Test names keep their ledger names.
