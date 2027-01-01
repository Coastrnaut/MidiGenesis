# Feature Specification: engine limits in the song's own context, linted before compile (MG-1976)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1976, AC-3: "Lint flags an engine limit that the song's own chords and section lengths would hit,
before compile. Test mgl.lint_engine_limits_in_context [fail: The limit is found only at compile.]" Nearest MG-735.

## Context

MG-3793 added `lint.engine.precondition`: when asked (CLI `mgl validate --lint`, MCP `mgl.lint`), the lint runs one compile
with the per-section fallback and reports every engine cell whose engine refuses its input. That already uses the song's
own chords and section lengths. What is missing for this acceptance criterion:

1. No test proves the two named causes (a section too short for its engine; chords the engine cannot work with) are
   flagged by the lint before the person compiles.
2. The finding repeats the engine's refusal text but does not say which of the song's facts caused it, so the person
   cannot tell whether to lengthen the section or change the chords.

This feature closes both, without changing which plans are valid and without new default behaviour.

## Clarifications

### Session 2026-12-22

- Q: How does the cause appear in the lint JSON without breaking readers? → A: As one new optional key `cause` on
  `lint.engine.precondition` findings only ("section_length" | "chords" | "other"); existing keys and their values stay,
  so the lint JSON stays version 1 (readers ignore unknown keys, as the MG-3793 additions did).
- Q: Does the AI plan flow or the studio start using engine cells? → A: No. Only the surfaces that already ask for engine
  cells (CLI `--lint`, MCP `mgl.lint`) show the cause; the default lint and the AI flow are unchanged, so recorded runs
  replay the same.
- Q: How much extra time may the cause check add? → A: At most two extra engine runs per refusing cell (one longer, one with the fixture chords) plus one cached length measurement per engine found too long for its section, and the whole
  lint with engine cells on the planted plans stays within 2 seconds of the same lint without the cause check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A section too short for its engine is flagged before compile (Priority: P1)

**Why this priority**: section length is the commonest in-context limit (measured minimum bars per engine).

**Independent Test**: `mgl.lint_engine_limits_in_context` (case section_length).

**Acceptance Scenarios**:

1. **Given** a plan where an engine plays a section shorter than the engine's measured minimum length in a song, **When**
   the plan is linted with engine cells on, **Then** one finding names the track, the section, its length, the engine's
   minimum ("section 'bridge' is 1 bar; engine E needs at least 2 bars in a song") and suggests lengthening the section or
   another engine, and no compile has been run by the person.
2. **Given** the same plan with the section lengthened to the minimum, **When** linted, **Then** no such finding.

### User Story 2 - Chords the engine cannot work with are flagged before compile (Priority: P1)

**Why this priority**: the acceptance criterion names the song's own chords.

**Independent Test**: `mgl.lint_engine_limits_in_context` (case chords).

**Acceptance Scenarios**:

1. **Given** a plan whose section harmony makes a chord-dependent engine refuse (it succeeds on the same section with the
   catalogue fixture's chords), **When** linted with engine cells on, **Then** one finding names the track, section and
   engine and says the refusal comes from the section's chords, quoting the engine's own refusal code.
2. **Given** the same plan with chords the engine accepts, **When** linted, **Then** no such finding.

### Edge Cases

- A cell refused for both reasons: one finding, naming section length first (lengthening may suffice).
- A cell already reported as `lint.register.engine_minimum` is not reported again (MG-3793 FR-002 stays).
- A refusal that is neither section length nor chords (for example a parameter or register): the finding keeps today's
  text with cause "other".
- Lint called without engine cells: no change from today (no compile, no new finding).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When engine cells are asked for, each `lint.engine.precondition` finding MUST name its cause as one of
  "section length", "chords" or "other", in its message and in the JSON finding.
- **FR-002**: The cause is "section length" when the section's bar count is below the engine's measured minimum length in
  the song situation; the message MUST give both numbers.
- **FR-003**: The cause is "chords" when the same engine with the same section length, register and parameters succeeds
  on the measurement fixture's chords but refuses the section's chords.
- **FR-004**: Otherwise the cause is "other" and the message is today's.
- **FR-005**: Lint without engine cells MUST be unchanged; rule names, codes, severities and the set of plans with errors
  MUST be unchanged.
- **FR-007**: The cause MUST appear in JSON as an optional key `cause` on `lint.engine.precondition` findings only; other keys and the default lint, AI flow and studio stay unchanged.
- **FR-008**: The cause check MUST add at most two engine runs per refusing cell, plus one cached length measurement per engine whose cause is section length.
- **FR-006**: The test MUST plant one plan per cause and show each is flagged by the lint alone, before any compile the
  person starts.

### Key Entities

- **Engine cell finding**: track, section, engine, cause (section length / chords / other), numbers for section length.

## Success Criteria *(mandatory)*

- **SC-001**: On the two planted plans, the lint reports exactly one finding each, with the right cause.
- **SC-002**: On the version corpus and MGL fixtures, lint error counts with and without the feature are equal.
- **SC-003**: The planted fault "the cause is not computed (all 'other')" fails the test.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

## Assumptions

- The measured minimum length in a song is the MG-3789 song-situation measurement.
- The cause check reuses the cell's own engine input with at most two extra engine runs.

## Notes

- Estimated about 2 h; no split proposed.
- No metric registry row and no change to what the CHART reads.
