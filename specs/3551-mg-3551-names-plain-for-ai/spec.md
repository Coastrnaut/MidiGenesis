# Feature Specification: names from files are plain names for the AI

**Feature**: MG-3551 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: second reading of the import group (lead, 2026-12-12). Nearest: MG-1657 (title from the file), MG-179 and MG-488 (what is sent).

## Background

Track and section names can come from a MIDI file that somebody else made. The overview of the song that the AI reads has one line per
section and per track. A name with a line break in it can add lines that look like the program's own, for example a made-up track or an
instruction. The title is already cleaned when a file is opened; the other names are not.

## Clarifications

### Session 2026-12-13

Answered with documented, reversible defaults (no owner question needed).

- Q: Is a control character left out or replaced? → A: Replaced by a blank, so that a private word next to it is still found (FR-002)
- Q: Are names cleaned in the song itself? → A: No, only where they enter the text for the AI (FR-004)
- Q: Does this hold for the title too? → A: Yes; a title can also come from a project file (FR-001)

## User Scenarios & Testing

### User Story 1 - A name cannot pose as something else (Priority: P1)

A musician opens a file from the internet and asks the AI about the song.

**Why this priority**: a stranger's file must not be able to speak to the AI in the program's voice.

**Independent Test**: compare the overview of a song with tricky names with that of the same song with plain names.

**Acceptance Scenarios**:

1. **Given** a track name with line breaks and control characters, **When** the AI gets the overview, **Then** the overview has as many lines as with
   a plain name, and the name stands on its own line.
2. **Given** a name of 5000 letters, **When** the AI gets the overview, **Then** at most 200 bytes of it are there.

### User Story 2 - The AI still sees the song (Priority: P1)

**Why this priority**: the AI must see the notes and the names to be of use.

**Independent Test**: look for the notes and the names in what is sent.

**Acceptance Scenarios**:

1. **Given** plain names, **When** the AI gets the overview, **Then** it is the same as before, with the notes.
2. **Given** tricky names, **When** the AI gets the overview, **Then** the song on the disk keeps its names unchanged.

### Edge Cases

- A name of control characters only: a track is named by its role and number; a section name is empty.
- A secret or private word at the place of the cut: it is replaced before the name is cut.
- A name that is not valid UTF-8: it is read as Latin-1.

## Requirements

### Functional Requirements

- **FR-001**: In the overview, the chosen part of a song and the critic's summary, each title, track name, section name and section kind MUST be one
  line without control characters or line breaks, at most 200 bytes long and not cut inside a letter.
- **FR-002**: A control character or line break MUST become a blank, so that two words do not become one.
- **FR-003**: Private words and secrets MUST be replaced before a name is cut.
- **FR-004**: The notes MUST NOT be taken away, and the names in the song MUST NOT change.
- **FR-005**: A track whose name is withheld by the person's choice MUST stay withheld.

### Key Entities

- **Name for the AI**: the cleaned form of a name, made when the text for the AI is made.

## Success Criteria

- **SC-001**: A tricky name adds 0 lines to the overview and to the critic's summary.
- **SC-002**: A song with plain names gives the same overview as before, letter for letter.

## Assumptions

- Answers of the musical tools are JSON, where a line break inside a name cannot end a line; they already have their own length limit.
- A request for a chosen region is JSON as well. Its track names stay exactly as in the song, because the answer of the AI names the tracks by
  them; the person's own words are a field of their own.
- A cleaned name still holds its words. That the AI may take words in a name for a wish is not solved here.
