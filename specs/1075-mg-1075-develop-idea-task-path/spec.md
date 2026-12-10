# Feature Specification: Develop-idea task path

**Feature Branch**: `round8/mg-1074-1077-taskpaths` (group G17; spec folder `specs/1075-mg-1075-develop-idea-task-path`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1075 (Round 8, handle F23-2, group G17, wave 3). Plan entry "MG-1075 — F23-2 Develop-idea task path" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F23 and §6 R8F23-AC02 (automated part; shared with
R8F41-AC02 "Scoped work", whose distinct assertion "protected events exact" is kept). Predecessors MG-1060 (proposal
set, reject/undo restores the exact old revision, imported locked hook with bass and drums generated in scope, stale
refusal with a regenerate hint) and MG-1074 (first-song path and Compose page export).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: Which bars does Add bass and drums cover? → A: The hook's bars: from the first bar that holds a note of the locked
  hook track(s) to the end of the last such bar, in whole bars; when no track is locked, the bars of the first imported
  track with notes. Choosing other bars is out of scope here; the scope display shows the range.
- Q: Which track is "the hook" for Lock hook? → A: The track selected in the panel's track list, by default the first
  imported track that has notes; Lock hook uses the existing track lock (the same as the inspector's Lock track).
- Q: How is a proposal accepted when the song is not in a song workspace (legacy document)? → A: As one document change
  after the same base check (the document's current revision token must equal the proposal's base token); with a song
  workspace attached, through the workspace's compare-and-commit acceptance. Both refuse a moved base the same way.
- Q: Which control performs Undo? → A: The window's existing Undo command (Edit > Undo, Ctrl+Z); the panel's Undo
  button runs that same command and is shown only while the accepted proposal's revision is the current one.
- Implementation note (2026-12-10, wording only, no FR/SC change): the File menu entry reads "Im&port MIDI..." (access
  key P) because &M already belongs to Export production &MIDI and &I to Import Portable Archive; the action id
  `actionImportMidi` and every requirement are unchanged.
- Q: Where is the task log written? → A: As JSON (`midigenesis.develop_idea_task/1`) to the path in the environment
  variable `MG_DEVELOP_IDEA_REPORT` when set; nothing is written otherwise.

## User Scenarios & Testing *(mandatory)*

The user is a person who already has a short musical idea of their own as a MIDI file (a hook) and wants the studio to
build around it without touching it.

### User Story 1 - Import an idea, lock it, add bass and drums, keep the hook exact (Priority: P1)

From the Compose workspace the person imports their MIDI file, locks the hook track, asks for bass and drums around it,
sees what the proposal will change and what it protects, and accepts it. The hook is exactly the notes of their file.

**Why this priority**: this is the R8F23-AC02 task; today the studio has no way to bring in a MIDI file at all.

**Independent Test**: an automated offscreen run writes an owned synthetic 4-bar hook as a MIDI file, imports it with key
events only, locks the hook track, requests bass and drums, accepts, and compares every hook note with an independent
reading of the file.

**Acceptance Scenarios**:

1. **Given** a window with no song or a saved song, **When** the person imports a MIDI file, **Then** the file's tracks
   become the song (title from the file name), the song is marked as imported, and the status says how many tracks and
   notes were read.
2. **Given** the imported song, **When** the person locks the hook track and asks for bass and drums, **Then** a
   proposal is shown with a scope display in words: which tracks change, which bars, which tracks are protected and how
   many protected notes stay unchanged; nothing is committed yet.
3. **Given** the proposal, **When** the person accepts it, **Then** the song gains bass and drums in the shown bars and
   every hook note (start, duration, pitch, velocity, channel) equals the imported file's notes.
4. **Given** the proposal, **When** the person rejects it, **Then** the song is unchanged (same revision and content).

---

### User Story 2 - Undo shows what it takes back and restores the exact old song (Priority: P1)

After accepting, the person undoes. The page says what the undo takes back (the same scope) and the song returns to
exactly the imported, locked song.

**Why this priority**: accept is only safe if undo is exact and its effect is visible.

**Independent Test**: after accept, undo; compare the song's canonical event content and lock state with the state
before the proposal.

**Acceptance Scenarios**:

1. **Given** an accepted proposal, **When** the person looks at the page, **Then** it shows "Undo" with the scope it
   will take back.
2. **Given** the undo, **Then** the song content (notes, tracks, locks) equals the content before acceptance and the
   bass and drums added by the proposal are gone.

---

### User Story 3 - A stale proposal is refused with a clear message (Priority: P2)

The person makes a proposal, then changes the song some other way (an edit in another view), then tries to accept the
old proposal. The studio refuses, changes nothing, and says why and what to do.

**Why this priority**: the negative case of R8F23-AC02; a silent merge of an old proposal could overwrite new work.

**Independent Test**: create a proposal, apply an unrelated edit through the document, try to accept; the song after
the attempt equals the song before it, and the message names the cause and the action.

**Acceptance Scenarios**:

1. **Given** a proposal based on revision A, **When** the song has moved to B and the person accepts, **Then** nothing
   changes, the proposal is marked out of date, and the message reads in plain words that the song changed since the
   proposal was made and that a new proposal on the current version is needed, with a button to make it.
2. **Given** the refusal, **Then** nothing is resent, retried or merged automatically.

---

### User Story 4 - Task evidence log (Priority: P3)

The automated run writes a task log (steps, interactions, measured times, completion, software-observed friction,
hook-exact result, stale refusal result) and records human task time and clarity of the scope display as "not
evaluated".

**Why this priority**: R8F23-AC02 evidence; no simulated participant.

**Independent Test**: the log is parsed and every field is present; human fields read "not evaluated".

**Acceptance Scenarios**:

1. **Given** a completed run, **Then** the log names the hook file's SHA-256, the hook note count, the number of hook
   notes equal after accept (all) and after undo (all), and the stale-refusal outcome.

### Edge Cases

- The file is not a MIDI file or is empty: import refuses with a message; the current song is unchanged.
- The current song has unsaved changes: import asks before replacing (Save, Discard, Cancel; Cancel changes nothing).
- The hook track is not locked when bass and drums are requested: the request is allowed but the scope display says
  the hook is not protected and a Lock hook button is offered next to it.
- The imported file already has a bass or a drum track: the proposal regenerates only the new tracks it adds; existing
  tracks are listed as unchanged.
- A compose or proposal job is running: a second request is refused with a message.
- The file holds several tracks: only tracks the person locks are protected; the scope display lists each.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer Import MIDI (in the File menu and on the Compose page) that reads a standard MIDI
  file offline into the song as one undoable change, marks the song as imported, reports in words the tracks, notes and
  the number of import warnings the reader found (for example notes without an end), and refuses non-MIDI or empty
  files with a message and no change.
- **FR-002**: Importing over a song with unsaved changes MUST ask first; Cancel MUST leave the song unchanged.
- **FR-003**: The Compose workspace MUST show a Develop idea panel with: the imported song's tracks and lock state, a
  Lock hook control, Add bass and drums, and the scope display of the current proposal.
- **FR-004**: Add bass and drums MUST add empty bass and drum tracks (only those missing) and create one proposal that
  regenerates only those new tracks over the hook's bars (first to last bar holding a locked hook note, whole bars), using the existing scoped regeneration with its lock and scope
  checks; locked tracks MUST stay unchanged.
- **FR-005**: The scope display MUST state in words the tracks that change, the bar range, the protected tracks and
  their protected note counts, and the strategies used, before anything is committed.
- **FR-006**: Accept MUST commit the proposal as one change through the window's document after the base check; with a
  song workspace attached, the document commits through the workspace's compare-and-commit path (its revision check
  applies again), and in a legacy document it is one document change; Reject MUST leave the song unchanged; Undo after accept
  (the window's Undo command, also offered on the panel while the accepted revision is current) MUST restore the exact
  previous content and show the scope it takes back.
- **FR-007**: Accepting a proposal whose base is no longer the current song MUST be refused with no change, mark the
  proposal out of date, show a plain message (cause and action) and offer to make a new proposal; nothing is resent,
  retried or merged automatically.
- **FR-010**: Every Develop idea panel control (Import MIDI idea, track list, Lock hook, Add bass and drums, scope
  text, Accept, Reject, Undo, Make a new proposal, status) MUST be reachable with Tab, operable with Space or Enter, and
  carry an accessible name equal to its visible text (the track list: "Tracks of the idea").
- **FR-008**: The whole path MUST make zero outbound connections and need no account or provider.
- **FR-009**: An automated offscreen run MUST drive import, lock, add bass and drums, accept, undo and the stale case
  with key events only and write a task log (steps, interactions, measured times, completion, friction, hook file hash,
  hook-exact counts, stale outcome) with human task time and scope clarity "not evaluated", as JSON to the path in
  `MG_DEVELOP_IDEA_REPORT` when set.

### Key Entities

- **Develop-idea proposal**: the scoped proposal (base revision, scope, report, protected tracks) and its state
  (pending, accepted, rejected, out of date).
- **Scope display**: the words shown for a proposal (changed tracks, bars, protected tracks and counts, strategies).
- **Task log**: as in MG-1074, for this path.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the automated run, 100% of hook notes equal the independent reading of the imported file after accept
  and after undo.
- **SC-002**: The stale accept attempt changes 0 notes and 0 revisions and shows a message naming cause and action.
- **SC-003**: The run uses 0 pointer events and 0 outbound connections.
- **SC-004**: Every run's log has all fields; human fields read "not evaluated" in 100% of logs.

## Assumptions

- The hook fixture is synthetic and written by the test (owned; no copied music).
- Human evaluation of the path (R8F23-AC02 manual part) belongs to MG-1095 and is "not evaluated" here.
- Proposal strategies are the role defaults of MG-1059's resolution (bass_root_fifth, drums_rock) unless the person
  chooses otherwise; strategy choice UI is out of scope.
- Rights marking of imported songs (MG-1060 `source.rights`) is unchanged; the panel shows the existing
  study-eligibility note but does not set rights.
