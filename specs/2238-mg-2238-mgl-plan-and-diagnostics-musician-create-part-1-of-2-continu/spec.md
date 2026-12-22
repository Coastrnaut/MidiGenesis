# Feature Specification: musician-facing MGL plan recognition and diagnostics (MG-2238)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2238 (CAP-0597), four acceptance criteria:
AC-1 the studio recognises an MGL plan by its content (a COMPOSITION header that parses), not only the .mgl extension
(test backlog.cap_0597.ac01_recognise_mgl_plan_by_content; fail: a plan saved as plan.txt is treated as recorded MIDI);
AC-2 every MGL diagnostic quotes the text that caused it beside its line and column
(test backlog.cap_0597.ac02_diagnostics_quote_offending_text; fail: only a code and position);
AC-3 MGL compile refuses an instrument that does not fit its track's role when the role table forbids it, naming the
instrument and role (test backlog.cap_0597.ac03_compile_refuses_role_incompatible_instrument; fail: compiles with no
diagnostic); AC-4 applying a suggested fix changes only the fix's range and Ctrl+Z restores the text
(test backlog.cap_0597.ac04_apply_fix_in_range_and_undo; fail: text outside the range changes or undo does not restore).

## Context

Today the studio's import treats any `.txt` file as a song text and anything else as MIDI, so an MGL plan saved with
another extension is never read as a plan. Diagnostics print `line:column: error code: message`; most messages name what
is wrong but not the exact text at that position. An instrument whose catalogue role differs from the track's role gives
only a warning (`mgl.arr.instrument_role`), and no table says which instrument is forbidden for which role. Offered fixes
are applied as byte-range edits (MG-750) and the studio editor applies them as one undo step.

## Clarifications

### Session 2026-12-22

- Q: Where does content recognition apply in this feature, given the studio import dialog is GUI code? → A: A Qt-free
  classifier in the core plus the command-line readers that take any plan or song file (`midigenesis mgl validate`,
  `mgl compile` already read MGL; the classifier is used by the song-text and metrics readers that today decide by
  `.txt` only); wiring it into the studio import is a studio window split.
- Q: What exactly is quoted? → A: The source token starting at the diagnostic's line and column (a word, number, string
  literal or single symbol), at most 40 bytes, terminal-safe; nothing for diagnostics without a position or pointer.
- Q: Does the quote change the existing message text or the JSON keys? → A: No: the message stays byte-equal; text output
  inserts the quote after the position, JSON adds the optional `quote` key only.
- Q: Is the role table empty in the shipped build, and how do stored projects behave? → A: Empty (no rows) until the
  ruling in Notes; with no rows nothing new is refused, so stored projects replay unchanged.
- Q: What part of AC-4 is in this feature? → A: The core range guarantee of applying a fix (all bytes outside the range
  equal) over the fix corpus; the Ctrl+Z part is the studio window split.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan saved as text is recognised as a plan (Priority: P1)

**Why this priority**: AC-1's failure loses the person's plan into the wrong importer.

**Independent Test**: `backlog.cap_0597.ac01_recognise_mgl_plan_by_content` (core classifier).

**Acceptance Scenarios**:

1. **Given** a valid MGL plan saved as `plan.txt`, **When** its kind is decided, **Then** it is an MGL plan.
2. **Given** a song text file and a standard MIDI file, **When** their kinds are decided, **Then** they stay song text and
   MIDI, as today.
3. **Given** a `.txt` file starting with an `MGL 1` header whose COMPOSITION does not parse, **When** its kind is decided,
   **Then** it is a song text, as today (content recognition needs a header that parses).

### User Story 2 - Diagnostics quote the text that caused them (Priority: P1)

**Independent Test**: `backlog.cap_0597.ac02_diagnostics_quote_offending_text`.

**Acceptance Scenarios**:

1. **Given** a plan with an unknown instrument `pianno` at line 7 column 15, **When** it is validated on the command line,
   **Then** the diagnostic shows line 7, column 15 and the quoted text `"pianno"`, in text output and in JSON output.
2. **Given** a JSON plan with a bad value at `/tracks/0/engine`, **When** validated, **Then** the diagnostic quotes the
   value at that pointer.
3. **Given** a diagnostic about the whole song (no position), **When** shown, **Then** no quote is invented.

### User Story 3 - A forbidden instrument for a role is refused (Priority: P2)

**Independent Test**: `backlog.cap_0597.ac03_compile_refuses_role_incompatible_instrument` (with a planted table row).

**Acceptance Scenarios**:

1. **Given** a role table row forbidding `choir` for the chords role and a plan with `ROLE CHORDS; INSTRUMENT choir`,
   **When** it is compiled, **Then** compilation is refused with an error naming `choir` and `chords`.
2. **Given** the same plan and no such row, **When** compiled, **Then** the outcome is today's (at most the existing
   warning).

### User Story 4 - Applying a fix touches only its range (Priority: P2)

**Independent Test**: `backlog.cap_0597.ac04_apply_fix_in_range_and_undo` (core part: range; undo part: studio window).

**Acceptance Scenarios**:

1. **Given** a diagnostic with an offered fix, **When** the fix is applied to the text, **Then** every byte outside the
   fix's range is unchanged and the range holds the replacement.
2. **Given** the fix applied in the studio editor, **When** the person presses Ctrl+Z, **Then** the original text returns
   (studio window split).

### Edge Cases

- A file with a byte-order mark or leading blank lines and comments before `MGL 1` is still recognised by content.
- A binary file that happens to contain `MGL 1` bytes is MIDI if it starts with the MIDI file header.
- Quoted text is shown terminal-safe (control and bidirectional characters escaped, as diagnostics are today) and clipped
  to 40 bytes with "...".
- A diagnostic at the end of the file quotes `end of file`.
- Plans and stored projects compile exactly as today while the role table has no rows.
- AI repair prompts and the MCP tool outputs are not changed by the quotes (see Notes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST decide an input file's kind by content: MIDI when it starts with the MIDI file header; an
  MGL plan when, after an optional byte-order mark, blank lines and comments, it starts with the `MGL` header and parses
  with a COMPOSITION statement, or when it is an MGL JSON plan that parses; otherwise by today's extension rule.
- **FR-001a**: A reader that takes song text or MIDI and is given an MGL plan MUST refuse it with `input.mgl_plan`
  ("this is an MGL plan; compile it first") rather than read it another way; it never compiles it silently.
- **FR-002**: Every diagnostic of a text plan with a known position MUST carry a quote of the source text at that
  position: the token there (word, number, string literal or symbol), at most 40 bytes, terminal-safe; `end of file`
  at the end.
- **FR-003**: Every diagnostic of a JSON plan with a pointer MUST quote the value at the pointer (compact JSON, same
  clipping); diagnostics with neither position nor pointer carry no quote.
- **FR-004**: `midigenesis mgl validate`, `mgl compile` and `mgl lint` text output MUST print the quote beside line and column
  (`<line>:<col> "<quote>": error <code>: <message>`); their JSON output MUST add an optional `quote` key.
- **FR-005**: Compilation MUST refuse, with error `mgl.arr.instrument_role_forbidden` (name "instrument not allowed for
  this role") naming the instrument and the role, any track whose instrument the role table forbids for its role.
- **FR-006**: The role table ships with no rows in this feature; while it has none, every plan compiles and reports as
  today. Rows are added only after the ruling in Notes.
- **FR-007**: Applying an offered text fix MUST leave every byte outside its edit ranges unchanged; a fix whose edits
  overlap or leave the text is refused as today (`fix.range`).
- **FR-008**: AI repair prompts, MCP tool outputs and stored projects MUST be unchanged.

### Key Entities

- **Input kind**: midi, song text, MGL plan (text), MGL plan (JSON).
- **Diagnostic quote**: the quoted source text of one diagnostic.
- **Role table row**: role, forbidden instrument, the reason shown in the error.

## Success Criteria *(mandatory)*

- **SC-001**: A valid plan saved as `.txt` and as a name with no extension is recognised as a plan in 2 of 2 cases; the
  song text and MIDI fixtures keep their kinds.
- **SC-002**: For at least 10 planted diagnostics across lexer, parser, semantic, arrangement and lint codes, the quote
  equals the expected text at the reported line and column.
- **SC-003**: With a planted role table row the forbidden plan is refused with the new code; with the shipped (empty)
  table the MGL version corpus outcomes are unchanged.
- **SC-004**: For every fix in the fix corpus, the bytes outside the fix range are equal before and after.

## Assumptions

- "Recorded MIDI" in AC-1 means the import path that reads a file as MIDI or as a song text.
- The quote is a display aid for people; agent-facing surfaces keep their current output (Notes).

## Notes

- Needs owner or research ruling (AC-3): which instrument and role pairs the role table forbids, and whether a stored
  project whose plan has such a pair may stop compiling (stored projects must replay unchanged). This feature plans and
  tests only the mechanism with a planted row; it ships no rows.
- Needs research ruling (AC-2): quoting in AI repair prompts, the MCP `mgl.validate` output and the agent studio
  commands changes text seen by models in recorded experiments; this feature covers only the person-facing CLI output.
- Splits for the studio window slot (src/gui): AC-1 wiring of the import dialog to the content classifier
  (src/gui/mainwindow.cpp `importMidiFile`), showing quotes in the studio MGL editor's problem list, and AC-4's Ctrl+Z
  check in the studio editor.
- Proposed split by size (about 4 h without the GUI parts): AC-3's mechanism as its own id (about 1 h) so AC-1, AC-2 and
  AC-4's core part stay within about 3 h.
- No metric registry row and no CHART change. No provider call or spend; tests use planted inputs only.
- When a role table rule matches, the error replaces the existing `mgl.arr.instrument_role` warning for that track.
