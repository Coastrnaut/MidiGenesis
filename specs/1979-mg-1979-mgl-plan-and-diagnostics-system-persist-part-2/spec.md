# Feature Specification: CRLF and LF MGL files compile to the same song (MG-1979)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1979, AC-2: "LF and CRLF versions of one MGL file compile to identical songs, with a test. Test
mgl.crlf_compile_equal [fail: A CRLF file gives a different song or line numbers.]"

## Context

MGL files are edited on Windows (CRLF line endings), Linux and macOS (LF), and AI replies may use either. The MGL reader
already treats a carriage return before a line feed as part of the line break, but nothing proves that every reader of
MGL text agrees: diagnostics positions, offered fixes (which work on byte ranges and line starts), the lint report and the
compiled song. A file saved with old-Mac line endings (CR only) is read by the lexer as line breaks but some helpers count
only line feeds.

## Clarifications

### Session 2026-12-22

- Q: What does "identical songs" mean in the test? → A: The same composition digest (every track, note, controller and
  tempo/metre event) and byte-equal exported MIDI for the same seed.
- Q: Does formatting keep the input's line endings? → A: No; the formatter writes LF as today, so the formatted text of
  every form is the LF text (unchanged behaviour).
- Q: Are AI replies with CRLF in scope? → A: Yes through the same reader: a plan taken from a reply compiles to the same
  song whatever its line endings; the reply text and its stored hash are kept as received.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same song from either line ending (Priority: P1)

A musician edits a plan on Windows and a collaborator on Linux; both compile it and get the same song.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: `mgl.crlf_compile_equal` (song case).

**Acceptance Scenarios**:

1. **Given** each plan in the test corpus saved with LF and the same plan with every LF replaced by CRLF, **When** both are
   compiled with the same seed, **Then** the songs are identical (same notes, tracks and tempo map) and the exported MIDI
   bytes are equal.
2. **Given** the same pair, **When** they are formatted, **Then** the formatted text is equal and uses LF.

### User Story 2 - The same diagnostics at the same lines (Priority: P1)

**Why this priority**: the acceptance criterion's failure case names line numbers.

**Independent Test**: `mgl.crlf_compile_equal` (diagnostics case).

**Acceptance Scenarios**:

1. **Given** plans with planted errors and warnings (lexer, parser, semantic and lint), **When** the LF and CRLF versions
   are validated and linted, **Then** each diagnostic has the same code, severity, message, line and column in both.
2. **Given** a diagnostic with an offered fix, **When** the fix is applied to each version, **Then** the results are
   equal after the line endings are made the same, and the CRLF result uses CRLF for any line the fix adds.

### Edge Cases

- CR-only line endings: same song, same lines and columns as LF.
- Mixed endings in one file: same song and the same lines as the LF version.
- A carriage return inside a line (not followed by a line feed) is a line break, as the lexer already treats it.
- The last line without a line ending.
- Stored plan text and its hashes are not rewritten: a file read from disk or an AI reply keeps its bytes; only reading
  and fix application treat the endings as equal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Compiling an MGL plan MUST give the same song for LF, CRLF, CR-only and mixed line endings of the same text.
- **FR-002**: Diagnostics MUST report the same line and column for every line-ending form; columns MUST NOT count the
  carriage return.
- **FR-003**: Every helper that finds a line from a diagnostic position (offered fixes, lint locations) MUST count line
  breaks the same way as the reader (CRLF, LF and lone CR).
- **FR-004**: A fix that adds a line MUST use the line ending of the file it edits (CRLF when the file's first line break
  is CRLF, otherwise LF).
- **FR-005**: Stored text, its hashes and LF files MUST behave exactly as today (LF results byte-identical before and
  after this feature).
- **FR-007**: A plan extracted from an AI reply MUST compile to the same song for any line-ending form; the stored reply
  text is not changed.
- **FR-006**: No grammar change and no new diagnostic code.

### Key Entities

- **Line-ending form**: LF, CRLF, CR-only, mixed; applied to a test plan by replacing its line breaks.

## Success Criteria *(mandatory)*

- **SC-001**: For every plan in the test corpus (at least 12, including the MGL version corpus examples), the four forms
  compile to identical songs and equal MIDI bytes.
- **SC-002**: For at least 8 planted-diagnostic plans, codes, lines and columns are equal across the four forms.
- **SC-003**: LF outputs of the existing MGL tests are unchanged.

## Assumptions

- The test makes the CRLF, CR-only and mixed forms at run time from LF fixtures, so no CRLF file is committed
  (the repository may normalise line endings).
- No provider calls are involved.

## Notes

- Estimated about 2 h; no split needed.
- No metric registry row and no CHART change.
