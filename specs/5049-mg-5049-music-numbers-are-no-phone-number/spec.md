# Feature Specification: Numbers of the music are no phone number (MG-5049)

**Feature Branch**: set by the lead
**Created**: 2026-12-26
**Status**: Draft
**Input**: MG-5049: the check for personal details takes "1 5 6 4 1 5 6 4" and "60 62 64 65 67" for a phone number, and Sanitise replaces
them.

## What happens today

Before an AI send the text of the song is searched for personal details (MG-3450). A run of 7 to 15 digits with spaces, dots or dashes
counts as contact details, except a span of years. Scale degrees, MIDI notes and accent patterns are such runs. The person is asked about a
phone number that isn't there, and Sanitise puts "[contact details]" where the notes were.

## Clarifications

### Session 2026-12-26

No person was asked. The rule is the lead's; the last answer is the writer's careful default.

- Q: Which runs are music? → A: Those whose digit groups all have one or two digits, with spaces only.
- Q: Which of these stay flagged? → A: Those that start with "+" or "(", those with a dash or a dot, five or more pairs of digits that
  start with 0 (a common way to write phone numbers), and exactly four pairs (ruling 529, 2026-12-29).
- Q: Is a missed phone number in single digits ("5 5 5 0 1 0 0") accepted? → A: Yes. It can't be told from scale degrees, and the person
  still sees the whole text before each send.
- Q: Are phone numbers in pairs that don't start with 0 ("22 34 56 78", usual in Denmark and Norway) also missed now? → A: No (ruling 529,
  2026-12-29). Four pairs stay flagged as today. Four MIDI notes ("60 62 64 65") look the same and are asked about too; the person can keep
  them. A number that leaves without a question is worse than one question too many.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The notes of the song stay in the text (Priority: P1)

A person writes "a bass riff on the degrees 1 5 6 4 1 5 6 4" and sends it. Nobody asks about a phone number, and the degrees reach the AI.

**Why this priority**: Sanitise removed the musical content of the request.

**Independent Test**: the sentences below give no finding.

**Acceptance Scenarios**:

1. **Given** "1 5 6 4 1 5 6 4", "60 62 64 65 67" or "12 8 12 8 12 8" in the text, **When** it is checked, **Then** there is no finding, and
   Sanitise would change nothing.

---

### User Story 2 - Phone numbers are still found (Priority: P1)

**Acceptance Scenarios**:

1. **Given** "555-123-4567", "+1 212 555 0100", "(212) 555 0100", "06 12 34 56 78" or "22 34 56 78", **When** the text is checked, **Then** the run is
   flagged as contact details, as before.
2. **Given** small groups with a plus sign or a dash ("+1 5 5 5 0 1 0 0", "55-51-23-45"), **When** the text is checked, **Then** they are
   flagged.

### Edge Cases

- A full stop after the last number ends the sentence; it is no dot inside the run.
- One group of three or more digits is enough for the earlier rule ("212 5 5 5 0 1").
- Four pairs are flagged whatever they are, also four MIDI notes ("60 62 64 65"), as before; five notes aren't.
- A phone number of five or more pairs that doesn't start with 0, for example four pairs behind a country code without a plus sign, is no
  longer found (a named loss).
- Degrees written with dashes ("1-5-6-4-1-5-6-4") hold dashes and stay flagged; written with spaces they don't.
- MIDI notes above 99 ("96 98 100 101") form such a group and are flagged as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A run of digits MUST NOT count as contact details when each of its groups has one or two digits, unless FR-002 applies.
- **FR-002**: Such a run MUST still count when it starts with "+" or "(", when it holds a dash or a dot, when it has five or more groups
  of exactly two digits and the first starts with 0, or when it has exactly four groups of two digits.
- **FR-003**: Every other rule of the check MUST stay as it is, among them the 7 to 15 digits, the span of years, the kinds, the words of
  the question and what is logged.
- **FR-004**: Tests and documents MUST use invented numbers only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 sentences with musical numbers give no finding. Planted fault: the new rule is left out.
- **SC-002**: 7 of 7 sentences with invented phone numbers are flagged as contact details, and every earlier sentence of the check gives its
  earlier result.

## Assumptions

- MG-3450 is finished; its specification isn't changed. This one adds an exception to its rule for contact details.
- MIDI notes above 99 stay a known limit.
