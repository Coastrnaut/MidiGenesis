# Feature Specification: A person can edit a kept candidate as a child

**Feature Branch**: `fix/history-damage` (the separate writing branch beside fix/studio-faults)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4145 (re-check of passed features, rows 79-85, 2026-12-22; predecessor MG-3578). Ledger: "AC-1: offered in the
Kept candidates tab and on the command line; the parent stays unchanged and the child names it | AC-2: locks and scope hold
for the child | AC-3: a damaged record no longer blocks the whole list". AC-3 is MG-4186 (lead's split, 2026-12-22); this
spec covers AC-1 and AC-2.

## Background (the fault, confirmed at fb5dd0b012)

The candidate flow can keep an edit of a kept candidate as its child (`CandidateFlow::keepEdit`, scope and locks checked by
the candidate store), but nothing a person can reach calls it: the only callers are tests (tests/core/test_mg3012_apply_
answer.cpp:145). In the studio and on the command line a person can keep, apply or discard a candidate, never refine one.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Can the person change locked or out-of-scope notes in the window? → A: The window shows them as the main roll does, and the check runs when Keep as child is pressed (the candidate store's scope and lock check); a refusal keeps nothing and leaves the window's notes as they are so the person can undo.
- Q: How many edit windows can be open? → A: One at a time. Choosing Edit as child while it is open brings it to the front; for another candidate it says which candidate's window is open and opens nothing, so no edit is lost.
- Q: Which branch do the tab and the command use? → A: The tab uses the branch it lists; the command uses `--branch` (default `main`).
- Q: Does the command take the song's lock and the write guard? → A: Yes, as every writing command: refused when the song is open elsewhere (the usual lock refusal) or the write guard finds damage (MG-4050); exit values as for those codes.
- Q: What happens to the window after a successful keep? → A: It stays open on the kept notes with a line naming the new child, so the person can go on refining; the next Keep as child keeps another child of the same parent.

### Session 2026-12-23 (reader W, rechecks/read-w-studio.md; the lead's repairs)

- Q: How does a person on the command line get a kept candidate's notes to edit? → A: `midigenesis_ws candidate export DIR --id ID --out FILE` writes them as a score file (the bytes `export --format json` writes for a version), read-only. A file written from the song instead (`export --format json` of the song) holds the song's notes where the candidate changed them; `candidate edit` refuses it by name (`candidate.not_from_candidate`, naming `candidate export`), so the candidate's changes are never dropped silently.
- Q: Which track does the edit window edit first? → A: The first track of the candidate's scope is the active one; a refusal in the window, and its first line, say that the roll edits the active track, that Alt+Up and Alt+Down switch it and that Ctrl+Alt+Z undoes its latest change (the main window's Ctrl+Z does not reach this window).

### Session 2026-12-23 (reader II)

- Q: How is a file written from the song told from the candidate's own when the candidate added nothing? → A: By what the
  candidate took away: a file that still holds all of it was written from the song and is refused. Controllers and bends
  count like notes, because a kept AI edit may change only those (MG-4133).
- Q: Can a kept AI edit that also changes controllers, bends or its chart text have a child? → A: Yes. The child keeps those
  changes and may change only notes in the scope; a file without them, or with other ones, is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Refine a kept candidate in the studio (Priority: P1)

A person selects a kept candidate in the Kept candidates tab and chooses "Edit as child". A second roll window opens with
the candidate's notes. They change notes and press "Keep as child". A new kept candidate appears in the tab; it names its
parent; the parent and the song are unchanged.

**Independent Test**: keep one candidate, edit it as a child in the window, keep it; compare parent and song before and after.

**Acceptance Scenarios**:

1. **Given** a kept candidate P, **When** the person chooses Edit as child, changes one note inside P's scope and keeps it,
   **Then** the tab lists a new candidate C whose parent is P, P's record and notes are unchanged, and the song is unchanged.
2. **Given** that window, **When** the person changes a locked note or a note outside P's scope and presses Keep as child,
   **Then** nothing is kept, the window says why (the store's code and words), and the person can go on editing or close.
3. **Given** a damaged or legacy kept candidate, or a read-only song, **Then** Edit as child is not offered (button off with
   the reason in its tooltip).

### User Story 2 - Refine a kept candidate on the command line (Priority: P2)

1. **Given** a kept candidate P and a score file F (written by `midigenesis_ws candidate export` and edited), **When** the person
   runs `midigenesis_ws candidate edit DIR --id P --from F`, **Then** it prints the child's id and its parent, exits 0, and
   `midigenesis_ws candidates DIR` lists the child; P and the song are unchanged.
2. **Given** F changes a locked note or a note outside P's scope, **Then** it exits with the refusal's exit value and the
   store's code and words, and nothing is kept.
3. **Given** an unknown id, a damaged id, an unreadable F or a song open elsewhere, **Then** it refuses with a code and keeps
   nothing.

### Edge Cases

- F equal to P's notes: refused as unchanged (`candidate.unchanged`), nothing kept. The store compares a candidate only with the
  song, so this feature adds the rule to the candidate flow's keepEdit (src/orchestration/candidates/candidate_flow.cpp): a
  child whose notes equal its parent's is refused. (Corrected 2026-12-23: this first said it was the store's own rule.)
- The child of a child: allowed; it names its own parent only.
- Closing the window without keeping: nothing kept, nothing asked about saving the song.
- The window never edits the song: its notes are a copy.
- One edit window at a time; Edit as child for another candidate while it is open opens nothing and names the open one.
- After a keep the window stays open on its notes and names the new child.
- A score file written from the song (`export --format json`), not from the candidate: `candidate edit` refuses it with
  `candidate.not_from_candidate` and names `candidate export` (FR-003). This holds as well for a candidate that only removes
  notes, and for one that changes only controllers or bends.
- A candidate that changes controllers, bends or its chart text besides notes: its child keeps them (FR-002).
- F is not JSON: refused with `ws.cli.usage`, naming `candidate export` with this song and candidate as the way to write one.
- A candidate for another track than the song's first: the window opens with that track active; after Alt+Up or Alt+Down
  to a track outside the scope, Keep as child is refused and the window names the keys (FR-002, FR-005).
- The song is open in another session, or its history is damaged: `candidate edit` is refused with `ws.cli.in_use` or
  `ws.health.corrupt` and keeps nothing (FR-008).
- Keyboard only: Edit as child, Keep as child and Close are reached by Tab and their mnemonics (FR-009).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Kept candidates tab MUST offer "Edit as child" for a readable kept candidate of a writable song; it opens a
  second roll window holding a copy of that candidate's notes.
- **FR-002**: The window's "Keep as child" MUST keep the window's notes as a child of that candidate through the candidate
  flow's existing child keep, with scope and locks checked against the parent (AC-2); on success the tab lists the child.
  What the parent changed besides notes (controllers, bends, its chart text) MUST stay in the child, here and in FR-003.
- **FR-003**: `midigenesis_ws candidate edit DIR --id ID --from FILE [--branch B] [--note TEXT] [--json]` MUST do the same
  from a score file; text output names the child and its parent; JSON gives `child`, `parent` and `branch`.
  `midigenesis_ws candidate export DIR --id ID --out FILE [--branch B] [--overwrite] [--json]` MUST write the kept
  candidate's notes as such a score file without changing the song; a FILE that holds the song's notes where the
  candidate changed them (none of the notes it added and a note it replaced; for a candidate that only adds, none of the
  notes it added; for a candidate that only removes notes, all the notes it removed; controllers and bends count like
  notes) MUST be refused with `candidate.not_from_candidate`, naming `candidate export`, and nothing kept. A FILE that is
  not JSON MUST be refused naming `candidate export` as the way to write one.
- **FR-004**: The parent's record and notes and the song MUST stay unchanged in every case (AC-1); a refusal keeps nothing.
- **FR-005**: Refusals MUST show the store's code and words (studio: in the window; command line: `error: CODE: words`, the
  usual exit value for the code).
- **FR-006**: The child MUST be recorded as a person's edit: tool `person.edit`, parameter `surface` = `studio` or
  `command line`, and no other content than the person's note (`--note`).
- **FR-007**: Edit as child MUST NOT be offered for damaged (MG-4186) or legacy candidates or on a read-only song.
- **FR-008**: The command MUST take the song's lock and pass the write guard like every writing command; `--branch` defaults to `main`.
- **FR-009**: "Edit as child", "Keep as child" and "Close" MUST be reachable by keyboard (focus order and a mnemonic) and carry
  accessible names; notes in the window are edited with the roll's existing keyboard editing.

### Key Entities

- **Child candidate**: a kept candidate whose parent is another kept candidate; same base version and scope as the parent.

## Success Criteria *(mandatory)*

- **SC-001**: In 2 of 2 places (tab and command line) a person keeps a child that names its parent, with the parent and song
  byte-identical before and after.
- **SC-002**: 2 of 2 places refuse a locked-note change and an out-of-scope change, keeping 0 records.
- **SC-003**: Each scenario has a test on the person's way that fails when the child is not kept or the checks are skipped
  (planted faults).

## Assumptions

- The candidate store (candidate_record.cpp) keeps its scope and lock check; one thing in its child keep changes: the child
  is compared with the parent's controllers and other song data instead of the song's, so that a child of an AI edit can
  be kept (reader II, 2026-12-23; before it, every such child was refused as "outside the scope"). The candidate
  flow (candidate_flow.cpp) gains one rule in keepEdit, the refusal of a child equal to its parent (see Edge Cases);
  nothing else in it changes. (Corrected 2026-12-23: this first said both files are called, not changed.)
- The MGL schema and grammar are unchanged; the score file is the existing JSON score form.
