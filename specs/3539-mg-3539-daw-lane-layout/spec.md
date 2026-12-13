# Feature Specification: DAW lane layout

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3539: a reusable, named layout file describes the lanes of one DAW set: number, name, role, colour, note range, note map and key switches.

The owner, 2026-12-12: "i want to be able to build large comprehesive multlayered songs for an album in ableton ... export like 20 layers for each midi file ... 20 or 30 reusable instrutment configs in ableton ... i also need the midis to have more channels".

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where do the musician's own layouts live? → A: In files that the musician names. The program has no hidden folder for them; `list` shows the shipped ones and, with a folder, the files in it.
- Q: What holds the words that recognise a part? → A: Each lane has a list of phrases. A phrase fits when all its words are in the part's name, in any order and in any letter case.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One layout for every song (Priority: P1)

A musician keeps one DAW set with 26 instrument tracks. The layout file describes these lanes once, and every song is later exported to them.

**Why this priority**: without a fixed layout each song arrives with other tracks in another order.

**Independent Test**: list, show, copy and check the shipped layouts.

**Acceptance Scenarios**:

1. **Given** a fresh installation, **When** the musician lists the layouts, **Then** "industrial-26" with 26 lanes and "general-14" with 14 lanes are shown.
2. **Given** a shipped layout, **When** it is copied to a file and the file is checked, **Then** the check finds no problem and shows the same lanes.
3. **Given** a layout file with two lanes of the same number, **When** it is checked, **Then** the check refuses it and names both lanes.

### User Story 2 - Change a layout (Priority: P1)

The musician renames a lane, gives it a range, a colour or words to recognise its parts by, adds a lane or removes one.

**Why this priority**: the instruments differ from set to set.

**Independent Test**: change one lane of a copied file and compare the others.

**Acceptance Scenarios**:

1. **Given** a copied layout file, **When** lane 12 gets another name and the range C1 to E5, **Then** only these two values of lane 12 differ afterwards.
2. **Given** a change that would make the layout invalid, **When** it is asked for, **Then** it is refused and the file keeps its bytes.

### Edge Cases

- A layout name that is neither shipped nor a file: refused with the list of shipped names.
- An unknown field in the file: refused by name, so that a typing error is not ignored.
- A copy onto an existing file: refused unless replacing is asked for.
- A colour is information for the musician: a MIDI file has no field for a track colour.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A layout MUST hold a name, a title and 1 to 64 lanes; each lane MUST have a unique number from 1 to 99 and a unique name, and MAY have a description, roles, drum groups, words to recognise parts, a colour, a note range, a note map and key switches.
- **FR-002**: Two layouts MUST be shipped: "industrial-26" with the 26 lanes of the owner's album list, and "general-14". Neither may name a product.
- **FR-003**: Commands MUST list, show, check and copy layouts.
- **FR-004**: Commands MUST change one lane, add a lane and remove a lane of a layout file; every other value MUST stay as it was.
- **FR-005**: A wrong layout MUST be refused with the lane, the field and the allowed values; a refused change MUST leave the file unchanged.
- **FR-006**: A layout MUST have one written form: copying or changing without effect gives the same bytes.
- **FR-007**: No command MUST contact a network or change a song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both shipped layouts pass their own check.
- **SC-002**: One command changes one lane; 0 other values change.

## Assumptions

- The musician loads the instruments in the DAW; the layout holds lane names and roles, not sounds.
- Colours are entered by hand in the DAW.
