# Feature Specification: MG-2497 Key source beside the note margin (extends MG-425)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-425 scale and chord guides (source R8-224, unit CX013-0052). AC-1: show key provenance beside the note margin, at the key-fit details (test backlog.r8_224.ac01). AC-2: a live chord-lane edit updates the guides in the roll; covered elsewhere (RR03-0020), no work here.

## What already exists on main

- MG-425 draws scale guides behind the notes for the key in force (the song's key, then each key change from its bar) and writes a text label "Key: C major" at the start of each key region. The roll's spoken guide text reads "Guides: key C major; ..." at the note cursor or the view's left edge.
- Neither the drawn label nor the spoken text says **where** that key comes from. When the view is scrolled past a key change, the label of the region is off screen and the musician cannot tell whether the marked rows follow the song's key or a later key change, or from which bar.
- The guides are recomputed from the song every time the roll is drawn, so a chord or key edit shows at once (AC-2, covered by RR03-0020; this id adds no work for it).

## Smallest testable reading

"Key provenance" is read as the source of the key the scale guide uses at the left edge of the view: either **the song's key** or **the key change at bar N**. "Beside the note margin" is read as the bottom-left corner of the roll, directly to the right of the piano keyboard strip (the top-left already holds the key and chord labels, the multi-track banner and the isolation line), so the text stays in view however far the roll is scrolled. "Key-fit details" names the place where the scale guide's fit is explained; the smallest reading is this pinned line plus the same words in the spoken guide text. No key estimation from the notes is added (the guides never estimate a key; that would be a new feature).

## Clarifications

### Session 2026-12-22

- Q: Is the line its own setting, or shown whenever the scale guide is on? → A: Whenever the scale guide is on (one switch, K, as today); the chord guide alone does not show it. With the scale guide off the drawing stays exactly as today.
- Q: Which point in time does the line describe? → A: The pinned line describes the view's left edge (it is a view heading). The spoken guide text keeps MG-425's point: the note cursor when there is one, else the left edge.
- Q: What does the line say for an unknown scale name? → A: The guide's own label for that region followed by the source, in the same words the spoken guide text already uses, e.g. "Key D no_such_scale (unknown scale), from the key change at bar 5".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which key the scale guide follows (Priority: P1)

A musician turns the scale guide on and scrolls to bar 9 of a song in C major with a key change to A minor at bar 3. Beside the keyboard strip they read "Key A minor, from the key change at bar 3". Scrolled back to bar 1 it reads "Key C major, the song's key".

**Why this priority**: The only ask of this id.

**Independent Test**: For a song with key changes, the pinned line at each scroll position names the key in force at the view's left edge and its source, and equals an independent reading of the song's key and key changes.

**Acceptance Scenarios**:

1. **Given** C major with a change to A minor at bar 3 and the scale guide on, **When** the view's left edge is in bar 1 or 2, **Then** the line reads "Key C major, the song's key".
2. **Given** the same song, **When** the left edge is in bar 3 or later, **Then** it reads "Key A minor, from the key change at bar 3".
3. **Given** two key changes at the same bar, **When** the left edge is in that bar, **Then** the line names the later one (as the guide does).
4. **Given** the scale guide is off, **When** the roll is drawn, **Then** no line is shown and the drawing is identical to today's.
5. **Given** MG-425 as passed (no line), **When** the test runs, **Then** it fails.

### User Story 2 - Hear it too (Priority: P2)

A screen-reader user moves the note cursor; the spoken guide text ends with one more sentence naming the key and its source, in the same words as the line.

**Acceptance Scenarios**:

1. **Given** the scale guide on and the cursor on a note in bar 5 of the song above, **When** the guide text is read, **Then** it ends with "Key A minor, from the key change at bar 3."
2. **Given** the scale guide off, **When** the text is read, **Then** it is unchanged ("Guides off.").

### Edge Cases

- An unknown scale name: the line still names the source, with the key shown as the guide shows it (Clarifications Q3).
- A key change at bar 1: it is the key change at bar 1 (the stored change wins over the song's key, as in the guide).
- A drum lane view: the guides follow the same switch there as today, so the line shows whenever the scale guide is drawn; this id does not change when guides are drawn.
- Very narrow roll: the line is cut at the roll's edge; its full text stays in the spoken guide text and the tooltip.
- Classic `.mgproj` songs and song-workspace songs: both carry the same key and key changes; the line reads them the same way. Nothing is edited, so no lock or edit path is involved.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the scale guide on, the roll MUST show one line in its bottom-left corner, beside the keyboard strip, naming the key in force at the view's left edge (Clarifications Q2) and its source: "the song's key" or "from the key change at bar N" (N 1-based).
- **FR-002**: The key and source MUST follow the same rule as the scale guide (the latest change at or before the tick; a later change at the same bar wins). The bar number shown is the bar number the studio shows to people (the first bar is bar 1).
- **FR-003**: The line MUST be drawn as text in the same label style as the existing guide labels (the theme's text colour, on top of the guides and notes); its meaning is in its words, not its colour.
- **FR-004**: The roll's spoken guide text MUST end with one more sentence in the line's words (key and source) when the scale guide is on; the existing guide sentence before it is unchanged, and with guides off the text is unchanged.
- **FR-005**: With the scale guide off, the drawing MUST be identical to today's (the same draw list).
- **FR-006**: Nothing in the song changes; stored songs and projects open and replay unchanged.
- **FR-007**: The test MUST fail on MG-425 as passed (no line) and on a planted source reading that always says "the song's key".

## Success Criteria *(mandatory)*

- **SC-001**: For at least 1,000 random songs with random key changes and random scroll positions, the line's key and source equal an independent reading in 100% of cases.
- **SC-002**: 0 differences in the drawing with the scale guide off.
- **SC-003**: The spoken text names the same source as the line in 100% of the fixed cases.
- **SC-004**: Each planted fault fails the test.

## Assumptions

- No provider is involved; nothing is sent. No metric registry rows, and nothing the CHART reads.
- GUI parts belong to the studio window slot; the line is part of the roll's drawing, which both roll hosts (the studio window roll and the extra roll window) use.
- About 2 h; no split.
