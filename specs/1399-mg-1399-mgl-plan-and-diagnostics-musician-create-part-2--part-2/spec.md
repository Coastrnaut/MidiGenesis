# Feature Specification: A composed song is named after its brief

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1399. A song composed from a brief takes its title from the brief (its stated title, else a
title derived from the brief text) and never carries a fixed reference title; two different briefs give two different
titles."

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: Where can a brief be given? → A: `midigenesis_ws compose` had no brief at all. It gets `--brief` with the text or a
  saved brief record.
- Q: What is a stated title? → A: Text in double quotes after "titled", "called", "named" or "title", or the rest of the
  line after "title:".
- Q: What is the derived title? → A: The first words of the brief, at most 60 bytes. A shortened one gets a short mark
  made from the whole text, so that two long briefs with the same beginning differ.
- Q: And a song composed without a brief? → A: It is named after its preset. Only the reference study itself, composed
  with no options, keeps the reference title.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song has the name I gave it (Priority: P1)

**Independent Test**: compose from a brief with a stated title and from one without, and read the titles.

**Acceptance Scenarios**:

1. **Given** a brief with a stated title, **When** a song is composed, **Then** it has that title.
2. **Given** a brief without one, **When** a song is composed, **Then** its title is made from the brief's first words.
3. **Given** `--title`, **When** a song is composed, **Then** that title wins over the brief.

### User Story 2 - Songs can be told apart (Priority: P1)

**Independent Test**: compose from two different briefs with the same first 60 bytes.

**Acceptance Scenarios**:

1. **Given** two different briefs without a stated title, **When** both are composed, **Then** the titles differ.
2. **Given** a preset and no brief, **When** a song is composed, **Then** its title is not the reference title.

### Edge Cases

- A brief record with fields but no text is named after its genre or mood, with a short mark.
- An empty brief, or one that asks to imitate an artist, is refused with its known error and nothing is written.
- Two briefs that state the same title get that same title. This is what the user asked for.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compose command MUST accept a brief as text or as a saved brief record and compose the song from it.
- **FR-002**: The title MUST be, in this order: the given title option, the title stated in the brief, a title derived
  from the brief's text.
- **FR-003**: Two different brief texts without a stated title MUST give two different titles, apart from case, spaces and
  closing punctuation.
- **FR-004**: No song composed from a brief or a preset MUST carry the title of the reference study.
- **FR-005**: Composing with no options MUST give the reference study unchanged.

### Key Entities

- **Brief**: text with optional tempo, metre, genre, mood and length.

## Success Criteria *(mandatory)*

- **SC-001**: In the test's 6 brief and preset cases, 6 of 6 songs have the expected title and 0 have the reference title.
- **SC-002**: Two briefs with the same first 60 bytes give 2 titles.

## Assumptions

- The studio's composer and `studio song create` name songs on their own and are not changed here.
