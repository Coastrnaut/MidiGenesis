# Feature Specification: First-song task path audit

**Feature Branch**: `round8/mg-1074-1077-taskpaths` (group G17; spec folder `specs/1074-mg-1074-first-song-task-path-audit`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1074 (Round 8, handle F23-1, group G17, wave 3). Plan entry "MG-1074 — F23-1 First-song task path audit"
in `docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §R8F23 ("audit existing
workspaces and shortcuts, reduce redundant steps, preserve professional controls; first song ... export task paths")
and §6 R8F23-AC01 (automated part). Predecessors MG-1055 (inspector findings) and MG-1072 (variant distinctness and
aligned audition). Shared files S19 (studio shell). Implementation starts after MG-1072 is reported converged.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: Which files does Export MIDI on the Compose page write? → A: Exactly what File > Export production MIDI writes
  today (song MIDI file, per-track files, stem metadata, DAW import checklist) into a folder named from the song title
  inside the chosen folder; the task log names the song MIDI file as the exported file.
- Q: What counts as one interaction in the step count? → A: One key press or key chord sent to the window, with typing
  the description counted as one interaction; waiting for the compose job is not an interaction.
- Q: Where is the task log written? → A: As JSON to the path given by the environment variable
  `MG_FIRST_SONG_REPORT` when set (the same pattern as the MG-568 keyboard journey report), and the test prints a short
  summary; nothing is written when the variable is unset.
- Q: Which redundant steps are removed if the audit finds none on a path? → A: Only steps the inventory marks
  "removed" with a reason are removed; an empty removal list is a valid outcome and SC-002 then holds with equal counts.
  Removal is limited to the Simple level and the Compose page; menus and Professional controls are never removed.
- Q: How does a keyboard user reach Export MIDI on the page? → A: As a page button in the Tab order right after the
  primary next action, with no new global shortcut; the keyboard guide names it ("Tab to Export MIDI and press Space")
  and File > Export production MIDI stays the menu path.
  Implementation note 2026-12-10 (lead-style reversible decision, recorded during implement): reaching the button with
  Tab from the description takes several presses, so the page route would cost more interactions than the menu route
  (Alt+F, M) and fail SC-002. The page therefore also gets a page-scoped key, Alt+X, following the existing panel-key
  pattern (MG-527 "Export MIDI... (Alt+X)" in the generator panel): it is active only while the keyboard is in the
  Compose page, listed in the key map with scope `page:composePage` (rebindable, id `compose.export`), and is not a
  window-wide shortcut. The guide names the bound key and the Tab path.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compose, listen and export a first song without leaving Compose (Priority: P1)

A person opens the studio for the first time, with no account, no provider and no saved project. In the Compose
workspace they describe a song, create it on this computer, optionally listen to it, and export a playable MIDI file,
all from the same page. Today the page offers Create song, then Listen, then Open in Edit, and exporting needs the File
menu in another workspace.

**Why this priority**: the first-song path is the product's first impression and the R8F23-AC01 task; a first song that
cannot leave the studio as a file is not a finished task.

**Independent Test**: an automated offscreen run starts the studio window with no song, drives the Compose page with
key events only (describe, create, wait for the job, export to an injected folder), and checks that a MIDI file exists,
parses, and holds the created song's notes; the run writes a task log.

**Acceptance Scenarios**:

1. **Given** a new window with no song and no provider configured, **When** the person describes a song and creates it,
   **Then** after the job is done the page names Listen as the primary next action and offers Export MIDI (a page
   button in the Tab order after the primary action) and Open in Edit as further ways on, and nothing is sent to any provider.
2. **Given** a created song that was never played, **When** the person chooses Export MIDI and confirms a folder,
   **Then** a playable song MIDI file is written there through the existing export path, the page says in words where
   it was written (file name, no full path in the status), and the song, its revision and its locks are unchanged.
3. **Given** a created song that was played (Listened), **When** the person chooses the next action, **Then** Export MIDI
   is still available from the page (listening never blocks export).
4. **Given** the chosen folder already holds an export of the same song name, **When** the person exports again,
   **Then** the existing production export refusal applies (an existing destination is never overwritten): the old
   files stay byte-identical and the page says in words that nothing was written and that another folder or name is
   needed.
5. **Given** the person cancels the folder choice, **Then** nothing is written and the page says the export was
   cancelled.

---

### User Story 2 - A written inventory of the first-song task paths (Priority: P2)

The engineering team and later reviewers need one written inventory of every way a first song is made today (start
screen, File > New song quick-start wizard, Simple Compose page, Simple and Professional levels), listing each step,
whether it is required, its key, and which steps are redundant.

**Why this priority**: redundant-step removal must be traceable to an audit, and the audit must keep professional
controls visible as a list, so nothing is removed by accident.

**Independent Test**: the inventory document exists in the feature folder, each path lists its steps in order, and an
automated check compares the inventory's step counts for the Compose path with the counts measured by the User Story 1
run.

**Acceptance Scenarios**:

1. **Given** the inventory, **When** it is read, **Then** each path lists numbered steps with: action, control or key,
   required or optional, and a disposition (kept, merged, removed with reason).
2. **Given** a step marked removed, **Then** the inventory names the replacement (the step it merged into) and no
   Professional-level control is marked removed.

---

### User Story 3 - Redundant steps removed, professional controls kept (Priority: P2)

Steps the audit marks redundant on the Simple path are removed or merged (for example a confirmation that repeats what
the page already shows), while every Professional-level control, menu action and shortcut remains reachable.

**Why this priority**: fewer steps shorten the first task; keeping every professional control protects existing users.

**Independent Test**: an automated check lists every menu action and dock before and after the change at both levels
and requires the Professional set to be a superset of the set before the change; the Compose-path step count after the
change is lower than or equal to the count before, and the removed steps match the inventory.

**Acceptance Scenarios**:

1. **Given** the Professional level, **When** the action list is compared with the list recorded before the change,
   **Then** no action, dock or shortcut is missing.
2. **Given** the Simple level, **When** the first-song path runs, **Then** its required interaction count equals the
   inventory's "after" count for that path.

---

### User Story 4 - An honest task log (Priority: P3)

Each automated first-song run writes a task log: steps performed, key and pointer event counts, elapsed time per step
and in total, completion, and friction points observed by the software (refusals, unexpected dialogs, focus lost). The
log says the run is automated software evidence on the offscreen platform and records human task time, confusion and
friction as "not evaluated".

**Why this priority**: R8F23-AC01 asks for actual time, completion and friction; the negative case forbids simulated
participants.

**Independent Test**: the run's log is parsed; it has every field, a pointer-event count of 0, and the human fields
read "not evaluated".

**Acceptance Scenarios**:

1. **Given** a completed run, **Then** the log names the exported file, its SHA-256 and its note count, and the elapsed
   times are measured values from the run (no estimates).
2. **Given** any run, **Then** the log contains no participant identity, rating or listening judgement and states
   "not evaluated" for human task time and friction.

### Edge Cases

- The compose job fails or is cancelled: Export MIDI is not offered (nothing to export) and the page names Try again.
- Playback is unavailable (no output device): Export MIDI and Open in Edit remain available; status says why in words.
- The export folder is not writable or the disk is full: the page reports the failure in words and the song is intact
  (detailed recovery wording is MG-1077's scope; this feature only guarantees no partial file is left as the result).
- A song is already open when the wizard is requested: the existing refusal message stays.
- The window is at the Professional level: the Compose page still shows Export MIDI; the File menu exports stay.
- Export is chosen while a compose job is running: refused with a message; the running job is not touched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The first-song flow MUST offer Export MIDI as a next action after a song is created, both before and after
  listening, and after playback was unavailable; it MUST NOT be offered in Empty, Ready, Creating, Failed or Cancelled.
- **FR-002**: Export MIDI from the Compose page MUST write the song through the existing product export path (the same
  writer used by File > Export production MIDI) into a folder the person chooses, keeping that writer's refusal of an
  existing destination (nothing is ever overwritten), and MUST NOT change the song, its revision, selection or locks.
- **FR-003**: The folder choice MUST be injectable for automated runs (a provider replacing the dialog), as the existing
  journeys do for Save. The export writes what File > Export production MIDI writes, into a folder named from the song
  title inside the chosen folder.
- **FR-004**: The whole Compose path (describe, create, optional listen, export) MUST make zero outbound connections
  and MUST work with no account, no provider profile and no prior project.
- **FR-005**: A task-path inventory document MUST list, for the start screen, the quick-start wizard, the Simple
  Compose page and the Simple/Professional levels, every step with action, control/key, required/optional and
  disposition; each removed step names its reason and replacement.
- **FR-006**: Redundant steps marked removed in the inventory MUST be removed from the Simple level and the Compose
  page only; no menu action, Professional action, dock or shortcut may be removed (checked against a recorded "before"
  list). An empty removal list is valid when the audit finds no redundant step. A step is redundant only when another
  step on the same path already achieves its effect, or when one page control replaces a workspace switch plus a menu
  walk for the same effect.
- **FR-007**: The keyboard guide on the Compose page MUST mention the export step ("Tab to Export MIDI and press
  Space", and the page key when bound) and never an unbound key; no new global shortcut is added (the page key
  `compose.export`, default Alt+X, is active only inside the Compose page).
- **FR-008**: An automated offscreen first-song run MUST drive the path with key events only and write a task log with
  steps, event counts, measured elapsed times, completion, software-observed friction, the exported file name, hash and
  note count, and "not evaluated" for human time and friction. One interaction is one key press or chord (typing the
  description counts as one; waiting is not an interaction). The log is JSON written to the path in
  `MG_FIRST_SONG_REPORT` when that variable is set. The run waits at most 120 seconds for the compose job and then
  records the task as not completed instead of waiting longer.
- **FR-009**: The exported file MUST parse as a standard MIDI file whose notes equal the created song's notes (pitch,
  onset, duration, channel) as exported by the existing path.

### Key Entities

- **Task path**: a named way to make a first song; ordered steps.
- **Task step**: action, control or key, required/optional, disposition (kept, merged, removed) and reason.
- **Task log**: one automated run's record (steps, counts, times, completion, friction, export file facts, human fields
  "not evaluated").

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the automated run, a first song goes from an empty window to an exported, parseable MIDI file without
  leaving the Compose workspace, with 0 pointer events and 0 outbound connections.
- **SC-002**: The required interaction count of the Simple Compose first-song path (describe to exported file through
  the page) is lower than or equal to the count of the route it replaces (the same song exported through the File menu
  command), both measured in the same automated run and recorded in the inventory.
- **SC-003**: 100% of Professional actions, docks and shortcuts recorded before the change are still reachable after it.
- **SC-004**: The task log of every run has all fields; human task time and friction read "not evaluated" in 100% of
  logs.

## Assumptions

- "Export" for the first song means the song MIDI file of the existing production export (one song file; stems and
  checklist as that path already writes them); the guided export assistant stays the place for choosing items.
- Human first-task observation (R8F23-AC01 manual part, R8F12-AC06) is out of scope here and belongs to MG-1095; this
  feature records it "not evaluated".
- MG-1055 and MG-1072 change inspector and candidate panels that the Professional action list includes; the "before"
  list is recorded after merging them.
- Timings are measured on the offscreen platform and are software timings, not human task times.
