# Feature Specification: What a MusicXML score lost

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2117: AC-2: re-importing an exported score and comparing it with the song lists every loss (notes, ties, dynamics, tempo).

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where is the list shown? → A: By a new command, `midigenesis score-check SONG`, as text or with `--json`.
- Q: Does it write the score? → A: No. It makes the score in memory.
- Q: When is a note lost? → A: When the score has no note of the same pitch within 1/32 note of its start. A moved start or another length is listed as a change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What did the score lose? (Priority: P1)

A musician wants to know before sending a score what it does not say.

**Why this priority**: the score looks complete even when it is not.

**Independent Test**: check a song with one loss of each kind.

**Acceptance Scenarios**:

1. **Given** a song with overlapping notes, a fractional tempo and fine velocities, **When** it is checked, **Then** the shortened notes, the rounded tempo and the number of changed velocities are listed with bar and track.
2. **Given** a score from which a note was removed, **When** it is compared with the song, **Then** that note is listed as missing.

### Edge Cases

- A song without notes has nothing to lose; its F1 is 1.
- A song with thousands of losses: the text shows the first five of each kind in each part and how many more there are; `--json` lists all.
- Metre, key and chord names are not compared. Chord names are written only with `--chord-symbols`, and the export itself names the ones it leaves out.
- A `.musicxml` file has no source to compare with; its notation mistakes and unread markings are listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST list missing, added, moved and changed notes and broken ties with part and bar, and tempo changes with the bar. Velocities, articulations and controller events are counted once per part, without a bar.
- **FR-002**: It MUST state how many notes were kept and the note F1: twice the kept notes, divided by the notes of the song plus the notes of the score. A note is kept when pitch, start and length are the same.
- **FR-003**: It MUST NOT write a file or change the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 % of the planted losses are listed.
- **SC-002**: An unchanged simple song lists 0 lost notes.

## Assumptions

- The score writer stays as it is; the list makes its limits visible.
