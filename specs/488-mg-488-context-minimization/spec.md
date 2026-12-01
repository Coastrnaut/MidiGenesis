# Feature Specification: MG-488 Context minimization

**Feature Branch**: `488-mg-488-context-minimization`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-488 Context minimization: Share only the required selected music, constraints and summaries with a provider; wider context is opt-in. Acceptance: locked/private region and metadata tests; the model gets no raw audio or files by default."

**Dependency and divergence**: The predecessor MG-487 (payload inspector) is done in this branch. Like it, MG-488 was moved ahead of MG-485 (budget ledger, which waits for workspace persistence). It builds on MG-179 (redaction and the whole-song `minimalScoreContext`), MG-220 (context compression for the orchestration) and MG-482 (the factory, whose privacy layer applies to every outbound request).

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (round 3 agent rule); no owner blocker.

- Q: Are locked notes outside the selection shared so the model can avoid them? → A: No. Locks inside the selection are shared with their content, marked locked. Outside the selection only lock references are shared (locked track references and section labels), without notes. A model edits only within its scope anyway, and the transaction layer enforces locks independently (MG-155+).
- Q: Does the wider-context opt-in also share the title and track names? → A: No. Those remain separate toggles (MG-179). Wider context adds only musical summaries.
- Q: Which raw-media forms count? → A: `data:` URIs of any type, `file:` URIs, runs of 256 or more base64 characters, the signatures `RIFF` followed by `WAVE`, `MThd`, `ID3`, `OggS` and `fLaC`, and NUL bytes. The guard checks the system prompt, every turn's text and tool-result content. Tool definitions are product constants and are not checked.
- Q: Is the raw-media refusal retryable? → A: No. It is a local policy refusal (failure kind PolicyRefused). Nothing was sent, and the caller must remove the content.
- Q: How are tracks referred to without names? → A: By role and a running number per role in track order (for example "bass 1"), as in the MG-179 summary. Constraint and lock references use the same labels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only the selected music is shared (Priority: P1)

The musician asks a model to rework bars 9-16 of the bass track. The request carries exactly what that task needs: tempo, meter, key, the selected tracks' notes within the selected bars, the chords and section labels in those bars, the locks that apply there (as constraints the model must respect), and the musician's constraints. It carries nothing else from the song.

**Why this priority**: The Round 3 rules require "context minimization by scope". Sending the whole song for a scoped task discloses unreleased music for no benefit.

**Independent Test**: Build the context for a selection from a fixture song with several tracks and sections. Only the selected tracks and bars appear. Notes outside the range or on unselected tracks are absent. The counts reported match.

**Acceptance Scenarios**:

1. **Given** a song with drums, bass and lead over 32 bars, **When** the bass, bars 9-16, are selected, **Then** the context contains only bass notes that start in bars 9-16, the chords and section labels overlapping those bars, and no drum or lead notes.
2. **Given** locked notes, chords, a locked section or a locked track inside the selection, **When** the context is built, **Then** they appear marked as locked constraints (do not change).
3. **Given** no wider-context opt-in, **When** the context is built, **Then** unselected tracks and sections contribute nothing, not even a summary.

---

### User Story 2 - Private material and metadata never leave (Priority: P1)

The musician marks a track or a region (track and bars) as private. Private material is never shared, whether it is selected, whether wider context is on, or whether it is locked. The context says only how much was withheld. Song metadata (author, comments, file locations, anything in the metadata map) is never shared. The title and track names are shared only when the musician turns on their sharing toggles.

**Why this priority**: The acceptance asks for "locked/private region and metadata tests".

**Independent Test**: A fixture puts recognisable values in private notes, metadata, title and track names. With default settings none of them appear in the context or the final request body. Only the counts of withheld private material appear.

**Acceptance Scenarios**:

1. **Given** a private track that is also selected, **When** the context is built, **Then** none of its notes appear and the private-track count is 1.
2. **Given** a private region (track, bars 10-12) inside the selection, **When** the context is built, **Then** that track's notes starting in bars 10-12 are absent, other notes of the track remain, and the withheld-notes count matches.
3. **Given** metadata with an author and a file path, **When** the context is built with any options, **Then** no metadata key or value appears.
4. **Given** title and track-name sharing off (the default), **When** the context is built, **Then** neither the title nor any track name appears; tracks are referred to by role and number.

---

### User Story 3 - Wider context only by opt-in (Priority: P2)

The musician opts into wider context for a task that benefits from it, such as a transition. The context then also includes a short summary of the rest of the song: every section (label, bars, energy), and every other non-private track by role, note count and pitch range. It never includes the notes of unselected tracks.

**Why this priority**: Some roles need the surrounding form. The choice stays with the musician (opt-in).

**Independent Test**: Build the same selection with and without the opt-in. Only the opt-in version has the summary block, and it contains no notes of unselected tracks and nothing private.

**Acceptance Scenarios**:

1. **Given** the wider-context opt-in, **When** the context is built, **Then** a summary of all sections and of the other non-private tracks is present, and no notes of unselected tracks appear.

---

### User Story 4 - No raw audio or files by default (Priority: P1)

Whatever a caller puts into a provider request, the shared privacy layer refuses requests that carry raw media or file content before anything is sent: embedded data URIs, file URIs, long base64 runs, or the signatures of audio and MIDI files. The musician can lift this only with an explicit opt-in in the privacy policy (none of the current studio paths do).

**Why this priority**: Acceptance: "model gets no raw audio/files by default". The redaction already hides file paths. This also blocks file content.

**Independent Test**: Send requests containing each raw-media form through a factory chain with a counting mock adapter. Each is refused (`privacy.raw_media`) with zero adapter calls. A normal musical request passes.

**Acceptance Scenarios**:

1. **Given** a request containing a base64 run of 256 or more characters, a `data:audio/...` URI, a `file://` URI, or WAV/MIDI/MP3 signatures (`RIFF....WAVE`, `MThd`, `ID3`), **When** it is sent through a chain, **Then** it is refused before the adapter, and nothing is sent.
2. **Given** an ordinary musical prompt with chord symbols such as C/G and a 4/4 meter, **When** sent, **Then** it is not refused.

### Edge Cases

- An empty selection with no tracks is refused (`context.empty_selection`). An unknown track id is refused (`context.unknown_track`). A bar range outside the song is clipped to the song length.
- A selection larger than the note cap (default 2000 notes) is truncated deterministically (by start time, then pitch, then id) and marked truncated, never silently cut.
- A section that only partially overlaps the selection is listed with its full bounds, so the model knows the form.
- Free-text constraints are redacted (paths, e-mails, secrets) and capped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A scoped context MUST contain only global musical facts (tempo, meter, key), the selected tracks' notes starting within the selected bars, the overlapping chords and sections, the applicable locks as constraints, and the musician's constraints.
- **FR-002**: Private tracks and private regions MUST never be shared, under any option, and only counts of withheld material MAY appear.
- **FR-003**: Metadata MUST never be shared. The title and track names are shared only when their sharing toggles are on.
- **FR-004**: Wider context MUST be off by default. When it is on, it adds only summaries (sections, plus the other non-private tracks' role, note count and range), never their notes.
- **FR-005**: The shared privacy layer MUST refuse requests carrying raw media or file content (data URIs, file URIs, base64 runs of 256 or more characters, audio/MIDI file signatures, NUL bytes) with `privacy.raw_media` before anything is sent, unless the privacy policy explicitly allows raw media (off by default).
- **FR-006**: The context MUST be deterministic, structured (JSON) and bounded (note cap, constraint text cap), and report counts (shared tracks, shared notes, locked items, withheld private tracks and notes, truncated).
- **FR-007**: The context MUST be usable as a request turn and shown in the payload inspector (MG-487) like any other request text.

### Non-Functional Requirements

- **NFR-001**: The context builder and the raw-media guard are Qt-free and I/O-free (core).
- **NFR-002**: Existing requests that carry no raw media are unchanged by the guard.

### Key Entities

- **Context scope**: selected track ids, bar range, constraint texts, wider-context flag, sharing toggles, private tracks and regions, note cap.
- **Scoped context**: the JSON context and its counts.
- **Raw-media violation**: the kind found (data URI, file URI, base64, signature, binary).

### Non-goals

- Choosing the selection automatically for each role (the task DAG, MG-357+, will pass its scope).
- UI for marking private regions (the shell and piano roll, MG-392+). The contract and its tests come first.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For fixture selections, 100% of shared notes lie inside the selected tracks and bars, and 0 notes from outside appear.
- **SC-002**: 0 private notes, metadata values, titles or track names (when not opted in) appear in the context or the final request body across the fixture set.
- **SC-003**: 100% of raw-media fixtures are refused with 0 adapter calls, and 0 ordinary musical prompts are refused.
- **SC-004**: The same scope gives a byte-identical context on every run.

## Assumptions

- Bars are 0-based indices, as in sections (`startBar`). A selection is `startBar` plus `bars` (0 means to the end).
- A note belongs to a bar by its start tick.
- Private marks are supplied by the caller (the workspace stores them later).
