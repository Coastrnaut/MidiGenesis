# Feature Specification: MG-2213 Lock warning on tempo or key edits

**Feature Branch**: `feat/r7-g026-workspace`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2213 RS-012 residual: no lock warning on tempo or key edits. When the musician changes the tempo or key and a locked region would be affected, the studio shows a warning naming the locked regions before the change is committed, and the musician can cancel."

## Context

MG-443 (region locks), MG-829 (locks by track identity) and MG-3558/MG-3561 (locks checked before saving, locked bars
heard as before) protect locked material from agents and command-line paths. In the studio the musician owns the locks
and may change anything, but a tempo or key change silently alters how locked bars sound: a locked chorus plays at
another speed or in another key with no word about it. The musician should be told, before the change is made, which
locked regions it reaches, and be able to back out.

## Clarifications

### Session 2026-12-21

- Q: Is the warning shown when the change comes from undo, redo or restoring an older version? → A: No; those go back to a state the musician already had (as MG-3561 exempts them); only new edits through the document's edit path ask.
- Q: Does "Change anyway" also lift the save-time lock refusals of MG-3558/MG-3561? → A: No change to them; the studio's manual edits are the musician's own and were never refused by those agent and command-line checks, so the commit behaves exactly as before the warning existed.
- Q: Where is the musician told before the commit dialog, too? → A: Only the dialog is required; the harmony lane keeps its preview text unchanged (no golden or panel text changes).
- Q: In which order are the affected regions named? → A: Locked sections in song order, then region locks by id, then locked tracks in track order; each region once.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A key change over a locked section asks first (Priority: P1)

The musician sets a key change at bar 5 in a song whose chorus (bars 9-16) is locked. Before anything is committed the
studio shows a warning that names the locked chorus and what would change ("its key would change from bar 9"). The
musician chooses Cancel: the song, the undo history and the saved versions are unchanged.

**Why this priority**: it is the ledger acceptance (AC-1) and the failure it names (no warning).

**Independent Test**: open a song with a locked section, apply a key change that reaches it through the studio's edit
path with a confirmation that answers Cancel; the warning text named the section, and the song and history are
byte-identical to before.

**Acceptance Scenarios**:

1. **Given** a song whose section "Chorus" (bars 9-16) is locked, **When** the musician commits a key change at bar 5,
   **Then** the studio shows a warning naming "Chorus", its bars and that its key would change, before anything is
   committed.
2. **Given** that warning, **When** the musician chooses Cancel, **Then** nothing is committed: the song, its undo
   history and its version list are unchanged, and the studio says the change was cancelled.
3. **Given** that warning, **When** the musician chooses Change anyway, **Then** the change is committed as one undo
   step, exactly as without the warning.

---

### User Story 2 - A tempo change over a region lock or a locked track asks first (Priority: P1)

The musician changes the tempo from bar 3 in a song with an MG-443 region lock on bars 4-6 and a locked Bass track.
The warning names the region lock (with its reason) and the locked Bass track and says the tempo would change.

**Why this priority**: the ledger names tempo as well as key; region locks and locked tracks are the other lock forms.

**Independent Test**: apply a tempo change through the studio's edit path; the warning lists the region lock id and
reason and the locked track; Cancel leaves everything unchanged.

**Acceptance Scenarios**:

1. **Given** a region lock on bars 4-6 with reason "approved riff" and a locked Bass track, **When** the tempo changes
   from bar 3, **Then** the warning names the region lock, its bars and reason, and the Bass track, and says the tempo
   would change.
2. **Given** a tempo change only after the last locked bar, **When** it is committed, **Then** no warning is shown.

---

### User Story 3 - No warning when no locked region is affected (Priority: P2)

Edits that change neither tempo, metre nor key in locked material (note edits, a key change after every locked bar, a
song without locks) are committed as before, with no prompt.

**Why this priority**: the warning must not interrupt ordinary editing.

**Independent Test**: commit a note edit and a key change after the locked bars; no confirmation is asked.

**Acceptance Scenarios**:

1. **Given** a song with locks, **When** the musician edits notes only, **Then** no warning is shown.
2. **Given** a song without locks, **When** the tempo changes, **Then** no warning is shown.

### Edge Cases

- A change that lies before the locked bars and still holds inside them counts; one taken back before them does not
  (the MG-3558 timing rule).
- A metre change that moves the bar grid inside locked bars counts as affecting them (named "metre").
- Several locked regions affected: all are named, in song order (sections, then region locks, then tracks), each once.
- A locked track with no notes is not affected (nothing of it sounds).
- Unreadable stored region locks (`region.malformed`): the warning names "stored region locks (unreadable)" so the
  musician is still told.
- Automated paths (agents, command line, tests without a confirmation) keep their existing behaviour: no prompt is
  shown when no one is there to answer; the save-time lock checks still apply where they did.
- The warning is plain text, readable by a screen reader, and the choice works from the keyboard (Escape cancels).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST list, for a proposed change, every locked section, region lock and locked track in which
  the tempo, metre or key in force differs between the song before and after the change.
- **FR-002**: Each listed item MUST name the region (section label, region lock id and reason, or track name), its bars
  (1-based) and what would change (tempo, metre, key) and from which bar.
- **FR-003**: In the studio, a change that gives a non-empty list MUST show a warning with that list before anything is
  committed, offering Change anyway and Cancel; Cancel MUST be the default and Escape MUST cancel.
- **FR-004**: Cancel MUST leave the song, the undo history, the dirty state and the stored versions unchanged, and the
  studio MUST say the change was cancelled.
- **FR-005**: Change anyway MUST commit the change exactly as without the warning (one undo step, same version).
- **FR-006**: Changes that give an empty list MUST be committed without a prompt.
- **FR-007**: The warning MUST apply to every studio edit that goes through the document's edit path (harmony lane key
  changes, section edits, any later tempo editor), not to one panel only.
- **FR-008**: The listing MUST be part of the composition core (no user interface, no network) so other hosts can use it.

### Key Entities

- **Lock warning item**: kind (section, region, track), name, reason (region locks), first and last bar, what changes
  (tempo, metre, key) and the first bar where it changes.
- **Lock warning**: the ordered items and one plain-text summary shown to the musician.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test songs, 100% of tempo or key changes that reach a locked region show the warning before
  commit, naming every affected region.
- **SC-002**: After Cancel, the song bytes, the undo count and the version count are identical to before (0 changes).
- **SC-003**: 0 prompts appear for note-only edits, songs without locks, and tempo/key changes outside locked bars.
- **SC-004**: The planted fault (a change committed with the confirmation never asked) fails the test.

## Assumptions

- "Locked region" means a locked section, an MG-443 region lock or a locked track; single locked notes and chords are
  covered by their own refusals and are not listed here.
- The timing rule is the one of MG-3558 (`timing change` in force at the lock start and every change point inside).
- The studio installs the confirmation; hosts without one keep today's behaviour, so CLI, MCP and agent paths and their
  goldens are unchanged.
- The confirmation is a standard warning message box (no new panel); its buttons carry accessible names.
