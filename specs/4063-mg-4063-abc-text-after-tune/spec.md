# Feature Specification: ABC text after the end of a tune is not read as notes

**Feature Branch**: `fix/recheck-import-1`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4063 (dependency MG-1600; re-check report MG-1600 G1). In the ABC import, plain text after the empty line
that ends a tune is read as notes: the import skips empty lines, so a sentence such as "Learned at the old band" after the
tune adds ten notes (its letters a to g) and the only sign is "decoration(s) left out" (its other letters).

## Clarifications

### Session 2026-12-22

- Q: Does an empty line straight after `K:`, before any music, end the tune? → A: Yes, as ABC 2.1 says; the tune then has no
  music and the import refuses it as an empty tune with that line, as it refuses a tune without notes today (recommended:
  the standard's rule, and never half an import).
- Q: Which lines count as empty? → A: A line with nothing but spaces or tabs. A line that holds only a `%` comment or is a
  `%%` formatting line is not empty and does not end the tune (recommended: the standard counts a comment as a line).

### Session 2026-12-23

- Q: What exact text does the import report print for lines after the tune? → A: (reader acac, import.md CHK006/CHK008) mgl.import.left_out: <n> line(s) of text after the tune left out, first in line <L>; the spec and contracts/abc-tune-end.md now say the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Notes after a tune's end are never imported (Priority: P1)

A musician imports an ABC file found on the web or written by hand. Such files often carry a remark, a source or a
transcriber's note after the tune, separated from it by an empty line. The ABC standard (2.1, sections 2.2.1 and 2.2.3)
ends a tune at the first empty line and lets free text follow. Today that text becomes extra notes at the end of the song.

**Why this priority**: the song is silently wrong; the person may never notice ten extra notes at the end of a tune.

**Independent Test**: import a valid tune followed by an empty line and the line `Learned at the old band` with the
`mgl import` command; the written plan holds only the tune's notes and the report names the text left out.

**Acceptance Scenarios**:

1. **Given** a valid tune (`X:`, `T:`, `M:`, `L:1/4`, `K:` and two bars of notes), an empty line and the line
   `Learned at the old band`, **When** it is imported, **Then** the song holds exactly the tune's notes and the report
   says "1 line(s) of text after the tune left out", naming the first such line by its number.
2. **Given** the same tune with no text after it, **When** it is imported, **Then** the result is the same as today
   (the same plan text and the same notes).
3. **Given** a tune with a comment-only line (`% a remark`) between two lines of music, **When** it is imported,
   **Then** the comment line does not end the tune and the music after it is read as today.

---

### User Story 2 - A file with several tunes follows the documented rule (Priority: P2)

A file holds two tunes, each starting with `X:`. The import reads one tune per file and refuses a second one.

**Why this priority**: the rule exists today; the change to how a tune ends must not turn the refusal into a silent
import of the first tune only.

**Independent Test**: import a file with two tunes separated by an empty line; the import is refused with the line of the
second `X:` and nothing is written.

**Acceptance Scenarios**:

1. **Given** a tune, an empty line and a second tune starting with `X:2`, **When** it is imported, **Then** the import is
   refused as "a second tune starts here; import one tune per file", naming the line of `X:2`, and no file is written.
2. **Given** a tune, an empty line, a line of free text and then `X:2`, **When** it is imported, **Then** it is refused in
   the same way (the free text does not hide the second tune).

### Edge Cases

- An empty line before `K:` (inside the header): the header goes on, as today; only an empty line after `K:` ends the
  tune.
- A line holding only spaces or tabs after `K:` counts as empty and ends the tune.
- Several empty lines and several text lines after the tune: every non-empty line after the end is counted; the report
  gives the count and the first line's number.
- Text after the end that looks like a field (`T:Another title`, `W:words`): left out with the text count, not read as a
  field, except `X:`, which is refused (User Story 2).
- A `%%` formatting line or a `%` comment line after the end: left out as today's formatting/comment rules say; they do
  not count as text.
- A file whose last line of music is followed only by empty lines: no text note at all.
- An empty line straight after `K:`: the tune ends there with no music and the import is refused, naming that line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In an ABC import, the first empty line (nothing but spaces, tabs or the carriage return of a Windows line end) after the `K:` field MUST end the tune;
  nothing after it is read as notes, rests, bar lines, decorations or fields. A tune that ends before any music is refused
  as a tune without notes, with the line of the empty line.
- **FR-002**: Each non-empty line after the end of the tune, other than comment or formatting lines and other than `X:`,
  MUST be left out and counted; the report MUST print `mgl.import.left_out: <n> line(s) of text after the tune left out,
  first in line <L>`.
- **FR-003**: An `X:` line after the end of the tune MUST be refused as a second tune, with its line, as today; nothing is
  written.
- **FR-004**: A line that is empty only because it is a comment (`% ...`) MUST NOT end the tune.
- **FR-005**: Tunes with no text after their end MUST import exactly as before (the same plan text and notes); other
  import inputs (the published note list) are unchanged.
- **FR-006**: The rule MUST be stated in the import's user reference (docs/mgl/README.md, the ABC import section).
- **FR-007**: The checks run offline, with no provider call and no spend, and include one test through the real
  `midigenesis mgl import` command, with the planted fault `text-as-notes` refused: the check is given the result the old
  rule gives for the User Story 1 input (the tune's notes plus the ten notes of "Learned at the old band") and must fail on it.

### Key Entities

- **End of tune**: the first empty line after `K:`.
- **Text after the tune**: the non-empty, non-comment lines after the end of the tune.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the input of User Story 1, scenario 1, the song has exactly the tune's notes (0 extra notes) and the
  report has 1 text-left-out note naming the line.
- **SC-002**: Imports of tunes without text after them give the same plan text as before (100% of the existing import
  test inputs).
- **SC-003**: Both multi-tune inputs of User Story 2 are refused with the line of `X:2` (2 of 2), and no file is written.
- **SC-004**: The planted fault `text-as-notes` (ten extra notes accepted) is refused by the check (1 of 1).

## Assumptions

- "Empty line" follows ABC 2.1 section 2.2.1 (a line with nothing but white space). A comment line is not empty.
- The text after a tune is not imported anywhere (not as a title, words or notes); only its count and first line are
  reported. Keeping it as song notes is a possible later feature, not this one.
- The import keeps its rule of one tune per file (MG-1600 contract); this feature does not add multi-tune import.
- MG-1600's spec folder is gated and is not edited; the changed rule is described in this folder's contract and in the
  user reference.
- The person reaches this through `midigenesis mgl import` (the command line); that is the user's way tested.
