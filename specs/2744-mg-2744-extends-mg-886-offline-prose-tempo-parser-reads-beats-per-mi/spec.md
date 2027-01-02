# Feature Specification: A stated tempo is read, and a default tempo is announced

**Feature Branch**: `feat/specs-done-b-0101`

**Created**: 2027-01-01

**Status**: Done earlier as a fix to MG-064 and under MG-886; this spec was written afterwards

**Input**: MG-2744, AC-1: "Finish the prompt tempo-parser fix branch (red phase only, excluded from Round 6)" [fail:
planted: MG-886 behaviour reverted to its passed state, so this ask fails].

## Background

Nothing is built under this id. The branch that AC-1 speaks of began on 2026-12-03 with a failing test (commit e0ccb5c0bd:
9 of 30 stated tempos read). The fix is on main under MG-064 (`specs/064-mg-064-prompt-compiler`) and that test passes.
MG-886 (`specs/886-mg-886-offline-prose-tempo-parser-reads-beats-per-minute`) did the same for the second reader, the one
for song briefs. The fault named in AC-1 can't apply: MG-886 in its passed state already holds its part.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: When is the fix branch finished? → A: When the test that it began with passes on main: all its phrasings are read, and nothing that isn't a tempo is read as one.
- Q: Does the brief reader of MG-886 belong to this? → A: Yes, as the predecessor. Its test is named, but nothing new is asked of it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Say the tempo in everyday words (Priority: P1)

A musician writes the tempo into a prompt in the way people write it. The song gets that tempo. If the prompt has none, the
program says which tempo it took.

**Why this priority**: a tempo that is stated and ignored gives the wrong song, and the person isn't told.

**Independent Test**: read a list of prompts with known tempos and a list without any.

**Acceptance Scenarios**:

1. **Given** a prompt with "92 beats per minute", "124BPM", "tempo 140" or "BPM: 128", **When** it is read, **Then** the
   tempo is that number.
2. **Given** a range ("90-100 bpm"), **When** it is read, **Then** the tempo is the middle and the notice says so.
3. **Given** a prompt without a tempo, **When** the song is planned, **Then** the preset's default is used and a notice
   says "tempo not stated" with the number.

### Edge Cases

- Numbers that aren't a tempo ("1990s", "808", "120 bars", "track 12"): no tempo is read.
- A tempo above the limit of the composer (200; for example 250 is stated): the limit is used and the notice says so.
- Two tempos in one prompt: the first is used and the conflict is reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The tempo MUST be read from each documented phrasing: number with "bpm", "beats per minute" or "beats a
  minute", "tempo" or "bpm" before the number, and ranges.
- **FR-002**: A number that isn't a tempo MUST NOT be read as one.
- **FR-003**: If no tempo is stated, the default MUST be announced with its number. If the stated tempo is changed, the
  notice MUST say so.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 30 of 30 test prompts with a stated tempo are read right (9 of 30 before the fix), and so are 22 of 22
  further phrasings.
- **SC-002**: In 17 of 17 prompts without a tempo none is read.
- **SC-003**: For 30 of 30 prompts without a stated tempo the notice names the default tempo.

## Assumptions

- No fault is planted: this is none of the five areas that still need one (decision 494). The failing run of the red phase
  stands in the commit named above.
- Later changes to the reader (number words, corrections, slow and fast) have ids of their own.
