# Feature Specification: plan check hints the ASCII accidental and names a too-deep reference chain (MG-2348, extends MG-166)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2348 (R8-075), a rule-8 addition to the passed MG-166 (MGL robustness). AC-1: hint ascii sharp for a
unicode accidental at cli-mgl-validate-output (test `backlog.r8_075.ac01`). AC-2: refuse deeply nested input, naming
it, at cli-mgl-validate-output (test `backlog.r8_075.ac02`). Both fail when MG-166 behaviour is reverted to its passed
state.

## Context

Musicians often paste pitches with the music sharp and flat signs (for example F♯4 or B♭3). The plan language spells
accidentals with ASCII `#` and `b`. Today `midigenesis mgl validate` refuses the sign with `mgl.lex.non_ascii` and the
generic hint "names and keywords are ASCII; put free text in a quoted string", which does not say what to type.

A plan whose themes and phrases refer to each other in a chain deeper than 64 levels is refused today with
`mgl.motif.too_deep` and the message "motif references nest deeper than 64 levels". The message does not name the theme
or phrase, so in a long plan the musician cannot find the chain.

The ledger text "refuse deeply nested input name" is unclear. This spec takes the smallest testable reading: the refusal
of a too-deep reference chain names the theme or phrase where the chain starts and the one where the limit is passed.

## Clarifications

### Session 2026-12-22

- Q: Does a chain declared from the bottom up (theme first, longest phrase last) count as too deep? → A: The depth is
  counted from the theme or phrase where resolution of a not-yet-resolved chain starts, as today; the planted test plan
  declares the longest phrase first. The limit and the counting rule are unchanged; only the message names the chain.
- Q: What does "the chain starts from" name when a section plays the phrase? → A: The theme or phrase at the top of the
  current resolution chain (the first unresolved item), not the section.
- Q: Which form does the hint take for a sign inside a pitch like `F♯4`? → A: A fixed text per sign, for the sharp:
  "write the sharp as '#', as in F#4"; flat: "write the flat as 'b', as in Bb3"; natural: "MGL has no natural sign;
  write the plain letter, as in F4". Double sharp and double flat signs keep today's hint: chord symbols accept only one
  accidental (src/theory/scales_chords.cpp), so a fixed `##` hint could point to a spelling that is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Told to type # or b for a pasted accidental (Priority: P1)

**Independent Test**: `backlog.r8_075.ac01` (planted plans, `mgl validate` text and `--json`).

**Acceptance Scenarios**:

1. **Given** a plan with the pitch `F♯4`, **When** it is validated, **Then** the error is still `mgl.lex.non_ascii` at
   the same line and column, and its hint says to write the sharp as `#` (as in `F#4`).
2. **Given** a plan with `B♭3`, **Then** the hint says to write the flat as `b` (as in `Bb3`).
3. **Given** a plan with the natural sign `♮`, **Then** the hint says the plan language has no natural sign and to write
   the plain letter.
4. **Given** a plan with any other non-ASCII character outside a string (for example `é`), **Then** the hint is the same
   as today.

### User Story 2 - Told which chain is too deep (Priority: P1)

**Independent Test**: `backlog.r8_075.ac02` (planted plan of 70 chained phrases, `mgl validate` text and `--json`).

**Acceptance Scenarios**:

1. **Given** a plan in which phrase P70 refers to P69 and so on down to a theme, more than 64 levels, **When** it is
   validated, **Then** it is refused (exit 5) with `mgl.motif.too_deep`, and the message names the phrase the chain starts
   from and the phrase where the limit is passed.
2. **Given** a chain of exactly 64 levels, **Then** it is accepted as today.
3. **Given** two separate too-deep chains, **Then** each refusal names its own start.

### Edge Cases

- A sign inside a quoted string or a comment stays allowed (as today).
- Several signs in one plan each get the hint; the limit on diagnostics per stage is unchanged.
- A name longer than the diagnostic field limit is shortened by the existing sanitizer (MG-166 FR-004).
- A cycle of references is still reported by its own code, not as too deep.
- Plans without these characters or chains give byte-identical validate output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For the characters U+266F (sharp), U+266D (flat) and U+266E (natural) outside strings and comments, the plan
  check MUST keep the code `mgl.lex.non_ascii` and its location, and MUST give the hint naming the ASCII spelling (`#`,
  `b`, plain letter) with an example.
- **FR-002**: Every other non-ASCII character MUST keep today's hint.
- **FR-003**: A refusal for a reference chain deeper than 64 levels MUST keep the code `mgl.motif.too_deep` and MUST name
  the theme or phrase the chain starts from and the one where the limit is passed; when they are the same item it is
  named once. Theme chains (a THEME derived FROM another) and phrase chains are both covered.
- **FR-004**: Chains of 64 levels or fewer MUST be accepted as today; the limit is unchanged.
- **FR-005**: Valid plans MUST validate and compile exactly as before (MG-166 FR-006); no diagnostic code is added or
  changed and the MGL grammar is unchanged.
- **FR-006**: The text and `--json` outputs of `mgl validate` MUST both show the new hint and message; the MCP
  `mgl_validate` tool, which shares the same check (MG-831), shows them too.

### Key Entities

- **Accidental hint**: character, ASCII spelling, example.
- **Chain refusal**: start name, limit name, limit (64).

## Success Criteria *(mandatory)*

- **SC-001**: For 3 planted plans (one per sign) the hint names the right ASCII spelling, and for `é` the hint is today's.
- **SC-002**: For the 70-level chain the message contains both names; the 64-level chain is accepted.
- **SC-003**: The existing lexer fixture (tests/fixtures/mgl/lex/errors.json), the diagnostic locator baseline
  (tests/r6/mgl/diagnostics/locator-baseline.json) and the MG-166 fuzz and adversarial checks give the same codes and
  locations.

## Assumptions

- "hint ascii sharp" covers the sharp, the flat and the natural sign.
- "deeply nested input name" means naming the chain in the refusal (smallest testable reading, said in Context).

## Notes

- Shared with MG-2724 (unknown engine hint text, same validate output) and MG-2345 (src/mgl/motif.cpp).
- Diagnostic hints reach AI repair turns as content; no prompt template or prompt version changes. No ruling needed.
- No metric registry row, no CHART change, no GUI part, no stored-format change.
- An automatic fix (replace ♯ with #) is not in scope; it would change the offered-fix lists that MG-2708 tests.
- Size about 2 h; no split.
