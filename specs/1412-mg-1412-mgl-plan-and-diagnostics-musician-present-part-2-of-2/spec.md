# Feature Specification: The plan editor offers the plan's own values, and a conflict comes with a repair that works

**Feature Branch**: `feat/g-musician-tools`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-1412 (CAP-0112, AC-2 and AC-7): "Completion in the MGL editor offers context values from the plan: bar numbers that
exist in the current section, legal durations at the cursor, and role and track names already declared." and "A diagnostic for a
conflicting token names the token or field and gives a repair that validates in its context."

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: What already works? → A: Declared names of sections, tracks, themes, phrases and harmonies are offered, and three kinds of
  conflict (a name used twice, a statement given twice, two programs on one channel) have a repair. Bar numbers, durations and the
  repair of the other conflicts are missing.
- Q: A new track may take any role. Are only declared roles offered? → A: No. All roles are offered; those the plan uses already come
  first.
- Q: Which token of a conflict is repaired? → A: The later one. The earlier one stays as the musician wrote it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pick a value that fits (Priority: P1)

A musician writes a plan and does not want to count bars or remember how a dotted eighth is written. At the place where a bar
number, a duration, a role or a track belongs, the editor offers the values that are valid there.

**Why this priority**: the editor offers words of the language today, but no values.

**Independent Test**: a plan with a 4-bar and an 8-bar section; ask for completion at each place and check every offered value in the
plan.

**Acceptance Scenarios**:

1. **Given** the cursor after `BAR` inside a section of 4 bars, **When** completion is asked for, **Then** 1, 2, 3 and 4 are offered.
2. **Given** the cursor after `BAR` in a tempo change of a song of 12 bars, **When** completion is asked for, **Then** 1 to 12 are
   offered in number order.
3. **Given** the cursor after `BARS 2..` in a section of 4 bars, **When** completion is asked for, **Then** 2, 3 and 4 are offered.
4. **Given** the cursor where a duration belongs, **When** completion is asked for, **Then** only durations that are whole ticks in
   this plan are offered; for a pickup only those shorter than a bar.
5. **Given** a plan with a bass and a lead, **When** a role is completed in a third track, **Then** bass and lead come first, and
   after `FOLLOW TRACK` the other declared tracks are offered.

### User Story 2 - Repair a conflict with one step (Priority: P1)

A plan says something twice: the same item in a block, the same section changed twice in a track, a phrase with the name of a theme,
two key changes in one bar. The message names what is in conflict and offers one repair. After the repair the plan is valid.

**Why this priority**: a repair that does not work costs more trust than no repair.

**Independent Test**: one plan per kind of conflict; apply the offered repair and validate again.

**Acceptance Scenarios**:

1. **Given** a plan with one conflict, **When** it is validated, **Then** the message names the word or field in conflict and has one
   repair.
2. **Given** that repair, **When** it is applied, **Then** the plan validates without errors, and only the later of the two places
   has changed.
3. **Given** a conflict for which no safe repair is found, **When** it is validated, **Then** the message has no repair.

### Edge Cases

- The text is incomplete or has errors elsewhere: values are offered from what can be read.
- A plan without a section: no bar numbers are offered.
- More than 200 values match: the first 200 are offered; typing a digit narrows the list.
- A half-typed duration such as `1/` is replaced as a whole.
- Inside a comment or a text in quotes nothing is offered.
- Plans written as JSON have no repair by text for these conflicts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After `BAR`, `BARS` and `BARS a..`, completion MUST offer the bar numbers that exist there: in a section block and in a
  track's block for one section the bars of that section; in a patch its own bars; in a harmony block its bars; elsewhere the bars of
  the song.
- **FR-002**: Bar numbers MUST be in number order. The end of a range MUST NOT be before its start. A bar that already has the
  same kind of item in that block (a level in a section, a MODULATE in a harmony, a TEMPO or a METER) MUST NOT be offered, and
  the end of a range MUST stop before the next such bar.
- **FR-003**: Where a duration belongs (`REST`, `RHYTHM`, `PICKUP`, `LENGTH`), completion MUST offer durations that are whole ticks at
  the plan's resolution; for a pickup only those shorter than the first bar and not a tuplet.
- **FR-004**: At a role, the roles that other tracks of the plan have MUST come first, then all others, each group in
  alphabetical order. At a track reference the declared tracks MUST be offered. Durations MUST be offered from long to short.
- **FR-005**: Every offered bar number and duration MUST be accepted by validation at that place.
- **FR-006**: The conflicts "item twice in a block", "one section changed twice in a track", "phrase named like a theme" and "two key
  changes in one bar" MUST have a repair, as the three known conflicts have.
- **FR-007**: Applied alone, each repair MUST leave a plan without that error and without a new one, and MUST change only the later
  place.
- **FR-008**: Each conflict message MUST name the word or field in conflict.
- **FR-009**: The words and codes of existing messages MUST stay as they are.

### Key Entities

- **Completion value**: text, kind (bar, duration, role, track, ...).
- **Repair**: a reason in words and the text changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every value offered at 8 or more places of a test plan validates there; a planted value outside the section does not.
- **SC-002**: For each of the seven conflict kinds, at least 95 percent of 20 or more test plans get a repair, and all applied
  repairs validate.
- **SC-003**: With completion that knows only words and roles, or with a repair that leaves the error, the tests fail.

## Assumptions

- The older parts AC-1, AC-4, AC-6 and AC-8 of this backlog entry belong to MG-3775 and MG-3776.
- The editor window needs no new control: Ctrl+Space and the Complete button show the new values, Fix applies the new repairs.
- Offline; no provider is contacted. Completion and validation never change the plan; only Fix or choosing a value does.
