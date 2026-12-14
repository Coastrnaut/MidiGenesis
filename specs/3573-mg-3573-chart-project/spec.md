# Feature Specification: Studio project from an MG Chart

**Feature Branch**: `feat/mg-3570-3574-chart-parity`

**Created**: 2026-12-14

**Status**: Draft

**Input**: User description: "MG-3573 Studio project from an MG Chart. Open an effective MG Chart source as a durable workspace version through the existing workspace service (versions, locks, undo; no second store). Make one occurrence-local edit and save it, keeping every untouched byte of the text identical; reopen, re-export to MIDI; undo restores the base score hash. Owner addition 23:30: notes imported from a chart carry AI-written provenance (writer, source hash, event ID); the workspace refuses any engine regeneration, refine or seeded revision that would write over them unless it arrives as a proposal the person has accepted, with a named diagnostic; a test (written, not run) covers the refusal and the accepted-proposal path. The AI generation-tool design stays with Codex."

## Context

An AI writes a song as MG Chart text; MG-3570..3572 read it, rebuild it and prove the rebuild. This feature lets the
person keep working on that song in MidiGenesis. The chart becomes a version in the one song workspace (the same
history, locks and undo as every other song), with its exact text kept beside the score. The person edits one
placement of a pattern without touching the rest of the text, and can always undo back to the song as the AI wrote
it. The owner's rule of 13 Dec 23:30 applies from the first version: notes the AI wrote are never silently replaced by
an engine's notes. An engine change that would alter them is refused with a named reason unless the person accepted it
as a proposal. How the AI itself uses the generation tools is a separate design (Codex) and is not built here.

## Clarifications

### Session 2026-12-14

- Q: Which callers may still change AI-written notes by hand, outside an accepted proposal? → A: The person working interactively (a manual or lock edit by the person in the studio, not through a script or command line) and the person's chart edit (US2); agents, the system, every non-interactive caller (command lines, scripts, engine runs) and the kinds agent patch and MGL compile are refused. This keeps hand editing in the piano roll and stops every engine path.
- Q: How is the private copy of a pattern named? → A: `<pattern>_<n>` with the smallest n from 2 upward that no pattern already uses.
- Q: Is the writer label required on import? → A: Yes; an empty writer is refused with `chart.project.writer` and nothing is stored.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Open a chart as a song version (Priority: P1)

The person opens an effective MG Chart source; it becomes a version of the song with the score rebuilt by MG-3571, the
source text kept byte for byte with its SHA-256, and each note marked as written by the AI.

**Why this priority**: Without a version nothing else (edit, undo, export, protection) has anything to work on.

**Independent Test**: Import the industrial 035 fixture into a new workspace; the head version's score has 26 tracks,
the kept text equals the fixture bytes, its hash equals the fixture's SHA-256, and every note names the writer, the
source hash and its event.

**Acceptance Scenarios**:

1. **Given** a chart text, **When** it is imported, **Then** a new version holds the rebuilt score, the exact text and the text's SHA-256, recorded as an import by the person.
2. **Given** an imported version, **When** the workspace is reopened, **Then** the head version has the same content hash and the same text.
3. **Given** a chart whose build stops, **When** it is imported, **Then** nothing is stored and the build's diagnostic code is returned.

---

### User Story 2 - Edit one placement and keep the rest of the text (Priority: P1)

The person changes one placement of a pattern (transposes it or changes its loudness), or makes a private copy of a
shared pattern for that one placement; the new version's text differs only where that placement or the copy is
written, and the music changes only in that placement.

**Why this priority**: It is the editing promise of the format: local changes stay local, in the text and in the music.

**Independent Test**: Transpose one placement of a pattern used more than once in the 035 fixture by 2 semitones;
every note of that placement rises by 2, every other note is unchanged, the text before and after the edited placement
is byte-identical, and the new version is saved.

**Acceptance Scenarios**:

1. **Given** a placement id, **When** a placement option (`up` or `vel`) is set, **Then** only that placement's text changes (the option is added or its value replaced) and the bytes before and after it are identical.
2. **Given** a placement of a pattern used elsewhere, **When** the person makes a private copy for it, **Then** a copy of the pattern's definition is inserted directly after the original under a new unique name, only that placement names the copy, and the music is unchanged.
3. **Given** an edited version, **When** the workspace is reopened and the song re-exported to MIDI, **Then** the exported file equals the rebuild of the saved text.
4. **Given** an edited version, **When** the person undoes, **Then** the head's score content hash equals the base version's again.

---

### User Story 3 - AI-written notes are never silently overwritten (Priority: P1)

An engine regeneration, refine or seeded revision that would change, move or remove a note the AI wrote is refused
with `ws.service.ai_notes_protected`; the same change arriving as a proposal the person accepted is stored.

**Why this priority**: Owner's direct rule (13 Dec 23:30).

**Independent Test**: On an imported chart version, a change by an agent or a seeded engine revision that alters one
chart note is refused with that code and nothing is stored; the same proposed score committed as an accepted proposal
(kind approval) is stored.

**Acceptance Scenarios**:

1. **Given** an imported chart version, **When** an engine or agent change alters an AI-written note, **Then** it is refused with `ws.service.ai_notes_protected` naming the count and the first note's event, and nothing is stored.
2. **Given** the same change, **When** it arrives as an accepted proposal, **Then** it is stored.
3. **Given** a change that leaves every AI-written note as it is (for example adds a new track), **When** it is committed by any caller, **Then** the protection does not refuse it.
4. **Given** a person's chart edit (US2) or an undo, redo or restore, **When** it is committed, **Then** the protection does not refuse it.

### Edge Cases

- An unknown placement id: refused with `chart.project.no_occurrence`; the text is unchanged.
- A placement option value outside the reader's accepted range: refused with the reader's own diagnostic after the edit; nothing is saved.
- A copy name that would collide: the next n is taken until the name is unused.
- An empty writer label on import: refused with `chart.project.writer`; nothing is stored.
- A version without chart text: the edit functions refuse with `chart.project.no_source`.
- A song without AI-written notes is never affected by the protection.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Importing a chart MUST store one version through the existing workspace service whose score is the MG-3571 score and whose metadata holds the exact source text, its SHA-256, the dialect, the timing-rules name and the writer.
- **FR-002**: Every imported note MUST carry AI-written provenance: the writer, the source SHA-256 (at song level) and its event and placement id (per note); derived notes name `derived`.
- **FR-003**: An import that does not build MUST store nothing and return the build's diagnostic code.
- **FR-004**: The placement edit MUST change only the edited placement's text (set or replace one `up=` or `vel=` option), leaving every other byte of the text identical.
- **FR-005**: The private copy MUST insert a verbatim copy of the pattern's definition directly after the original, under the name `<pattern>_<n>` (smallest unused n from 2), and rename only the edited placement's pattern word; no other byte changes, and the rebuilt music is unchanged.
- **FR-006**: An edit MUST be saved as a new version (a person's manual edit) holding the re-expanded score and the new text, through the same service checks (locks, stale base, scope).
- **FR-007**: Reopening a workspace MUST give back the same head content hash and text; re-export MUST equal the rebuild of the saved text.
- **FR-008**: Undo MUST restore the previous version's score content hash.
- **FR-009**: The workspace MUST refuse with `ws.service.ai_notes_protected` any change that alters, moves or removes an AI-written note unless it is an accepted proposal (kind approval, or a merge the person makes of a branch); an undo, redo or restore; a person's chart edit that re-expands edited chart text (the new version keeps chart provenance and its text hash differs); or an interactive person's manual or lock edit. Changes by agents, the system or any non-interactive caller, and changes of kind agent patch, MGL compile or constraints that alter such a note, are refused. A note counts as altered when, by note id, it is missing from the new version or differs in start, length, pitch, loudness or provenance.
- **FR-010**: The refusal message MUST name the number of protected notes the change touches and the first one's event id, and nothing is stored.
- **FR-010a**: Removing or changing the version's AI-writer provenance (`mgchart.writer`) counts as altering every AI-written note, under the same allowed callers as FR-009; a note that keeps its content but moves to another track counts as altered.
- **FR-011**: The protection MUST NOT affect songs without AI-written notes or changes that leave every AI-written note unchanged.
- **FR-012**: Everything runs offline, Qt-free, with no provider call; the generation-tool design is out of scope.

### Key Entities

- **Chart version**: a workspace version whose score metadata holds `mgchart.source`, `mgchart.source_sha256`, `mgchart.dialect`, `mgchart.timing`, `mgchart.writer`.
- **AI-written note**: a note of a chart version whose motif id is `chart:<event>@<placement>` or `chart:derived`.
- **Placement edit**: a placement id with an option (`up` or `vel`) and value, or a private-copy request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After an edit, 100% of the text outside the edited placement (and the inserted copy) is byte-identical to the base text.
- **SC-002**: After an edit, only notes of the edited placement differ from the base score; undo returns the exact base content hash.
- **SC-003**: 100% of engine or agent changes that alter AI-written notes outside an accepted proposal are refused with the named code; 0 are refused when no AI-written note changes.
- **SC-004**: Reopen and re-export give byte-identical MIDI to the rebuild of the saved text.

## Assumptions

- Writer is the label of the AI that wrote the chart (for the corpus: `claude-opus-5-5`); the caller supplies it.
- "Durable" means the workspace service's store; the test uses the memory store, the studio uses its persistent store, and both go through the same service code.
- Engine regenerations and refines reach the workspace as agent patches, manual edits or seeded revisions; an accepted proposal reaches it as an approval.
- Lane handling stays inside MG-3571's score conversion (lead note: group 1b's lane table will replace it in one file).
- Tests are written and compiled, not run (BUILD-1000).
