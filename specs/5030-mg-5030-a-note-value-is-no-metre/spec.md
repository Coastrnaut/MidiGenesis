# Feature Specification: A note value is no metre (MG-5030)

**Feature Branch**: set by the lead
**Created**: 2026-12-26
**Status**: Draft
**Input**: MG-5030: "1/16 synth line", "1/8 delay" and "1/2 time feel" must not set the metre.

## What happens today

Run by research on 2026-12-26 (R309): "techno with a 1/16 synth line" gives metre 1/16 and 8 seconds of music. "1/8 delay on the lead, in
3/4" loses its 3/4. A list of words ("hats", "notes" and others) protects only some note values.

## Clarifications

### Session 2026-12-26

No person was asked. The answers are the lead's rulings.

- Q: May a longer list of words solve this? → A: No. The rule is turned round: a fraction with the upper number 1 is a metre only when the
  text says so.
- Q: Does a note value hide a metre that stands elsewhere? → A: Never.
- Q: Does it have its own reading number? → A: No. It shares number 4 with MG-4310, whose table holds the sentences of both.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Note values describe a part, not the metre (Priority: P1)

A person writes "techno with a 1/16 synth line" and gets a song in 4/4 with the length asked for.

**Why this priority**: the song is ruined from the first bar.

**Independent Test**: the rows with note values in [contracts/words.md of MG-4310](../4310-mg-4310-metre-in-words-is-read-or-warned/contracts/words.md),
on `generate`, `compose`, `studio song create` and the brief editor.

**Acceptance Scenarios**:

1. **Given** "1/16 synth line", "1/8 delay", "1/4 kick" or "1/2 time feel" in a new request, **When** any route reads it, **Then** it sets no
   metre and gives no line.
2. **Given** "1/8 delay on the lead, in 3/4" or "techno in 3/4 with a 1/8 delay on the lead", **When** any route reads it, **Then** the metre
   is 3/4.
3. **Given** "in 1/4 time", **When** any route reads it, **Then** the metre is 1/4.

---

### User Story 2 - Stored requests stay as they are (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a stored request with reading 1, 2 or 3 and "1/16 synth line", **When** it is replayed, **Then** its plan is the earlier one.

### Edge Cases

- "12/8 feel" and "6/8 feel" stay metres; only the upper number 1 is concerned.
- A limit: "in 1/4" without "time" gives no metre and no line. Such a metre is written "in 1/4 time".
- "1/2 time feel" speaks of the groove: "feel" after "time" makes it no metre.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a new request a fraction with the upper number 1 MUST be a metre only when "time", "metre", "meter" or "signature" follows
  it directly and "feel" does not follow that word.
- **FR-002**: A fraction that is no metre by FR-001 MUST NOT hide a metre that stands elsewhere in the text, and gives no line.
- **FR-003**: All routes MUST follow the one table of MG-4310, and the rule MUST belong to its reading number 4; readings 1 to 3 stay.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 9 sentences with a note value or "1/4 time" in the table give the expected metre on 4 of 4 routes; two of them also through
  the three real commands. Planted fault: the upper number 1 counts again.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.
- **SC-002**: A stored request with "1/16 synth line" keeps its metre under readings 2 and 3.

## Assumptions

- Built, tested and recorded together with MG-4310 (its FR-009 and SC-005 say the same in one sentence each).
