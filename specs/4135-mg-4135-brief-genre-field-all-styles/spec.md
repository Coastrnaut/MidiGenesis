# Feature Specification: The genre field of a brief accepts every style the program lists (MG-4135)

**Feature Branch**: `fix/brief-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: The genre field of a brief accepts 10 of the 59 styles and refuses "rock", although the same program lists "rock" as available
and plays it. Seen on fb5dd0b012 (the brief's genre check, the studio's brief genre list and the command line's brief option read the ten
earliest presets only). Source: research page rp409-rp760-briefs-and-workflows.md, ledger row MG-4135 (AC-1..AC-3).

## Clarifications

### Session 2026-12-22

Nobody was asked (autonomous run); each answer is the recommended default and can be changed later.

- Q: Which list is "the program's style list"? → A: The genre profiles the program plays and reports as "available" (59 ids, the ten
  earliest first, each once).
- Q: Does the refusal list every accepted id, even if the line is long? → A: Yes, every id, separated by ", " (FR-004); a shortened list
  would hide the styles a person is looking for.
- Q: Do the other style lists of the program (the simple compose page, the composer session window, the planner's prompt, the song
  templates) change too? → A: No; this fault is the brief's field. They are named as out of scope in the Assumptions.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A listed style works in a brief (Priority: P1)

A musician writes a brief file with the genre "rock", or picks Rock in the studio's brief, or passes it on the command line. The brief is
accepted and the song is planned in that style.

**Why this priority**: today a style the program offers is refused in the one place a person states it.

**Independent Test**: for every style the program lists, write a brief with that genre and read it through the file, the command line and
the studio's list.

**Acceptance Scenarios**:

1. **Given** a brief file with `"genre": "rock"`, **When** it is read, **Then** it has no issue and its request uses the rock style.
2. **Given** each of the styles in the program's list, **When** a brief names it (any letter case), **Then** the brief is accepted.
3. **Given** the studio's brief, **When** its genre list is opened, **Then** it holds every listed style, in the list's order, after "Not set".
4. **Given** the command line's brief option with `--preset rock`, **When** the brief is made, **Then** its genre is rock.
   (Planted: today's list of ten; scenarios 1, 2 and 4 fail.)

### User Story 2 - An unknown style is named with the list (Priority: P1)

**Why this priority**: a refusal must say what is accepted.

**Acceptance Scenarios**:

1. **Given** a brief with `"genre": "polka-trance"`, **When** it is read, **Then** it is refused and the message names the style and gives
   the list of accepted styles. (Planted: the refusal without the list.)

### User Story 3 - One list (Priority: P1)

**Why this priority**: two lists drift apart again.

**Acceptance Scenarios**:

1. **Given** the styles the brief accepts, the studio's brief list and the "available" styles the song flow reports, **When** compared,
   **Then** they are the same styles in the same order. (Planted: a second list that misses one style.)

### Edge Cases

- A style named by its display name instead of its id ("Rock" in a file): letter case is ignored; display names other than the id are
  not part of this change.
- The ten earliest styles keep their ids and their order at the head of the list.
- A brief stored before this change keeps its bytes and its request: every style it could name is still accepted the same way.
- An empty genre is still refused with "Choose a genre or leave it unset."

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A brief's genre MUST be accepted when it is, ignoring letter case, the id of any style in the program's style list.
- **FR-002**: The studio's brief genre list MUST show every style of that list, in its order, after "Not set".
- **FR-003**: The command line's brief option MUST accept every style of that list as the brief's genre.
- **FR-004**: An unknown style MUST be refused with a message that names it and lists every accepted id, separated by ", ".
- **FR-005**: The brief check, the studio's brief list, the command line's brief option and the song flow's "available" list MUST read the
  one style list.
- **FR-006**: Stored briefs and their requests MUST keep their bytes. Nothing is sent and no provider is contacted.

### Key Entities

- **Style list**: the program's genre styles, the ten earliest first; each has an id and a display name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 59 of 59 listed styles are accepted from a file, the command line and the studio; the planted list of ten fails at least 49.
- **SC-002**: An unknown style gives exactly one issue, which names the style and every accepted id.
- **SC-003**: The four readers give the same list, item for item.
- **SC-004**: 0 recorded brief hashes change.
- **SC-005**: Each way a person states a genre has a check on that way, with its planted fault: a brief file through `midigenesis_ws
  compose`, `midigenesis generate --preset` with a brief option, and the studio's brief window.

## Assumptions

- The style list is the one the program already plays and reports as available (59 ids); no style is added or removed.
- Out of scope: the style lists of the simple compose page, the composer session window, the planner's prompt and the song templates.
- Display names in the studio are the styles' own names; the stored value stays the id.
- Predecessor MG-3948 on the same branch (same files); no reading mark is needed, because no stored brief changes.
