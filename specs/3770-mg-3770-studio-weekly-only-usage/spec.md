# Feature Specification: Studio factory view: weekly-only usage readings recorded as five-hour not reported (MG-3770)

**Feature Branch**: `feat/g-factory-followups`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-3770: src/gui/factory_ask_view.cpp copies reader readings into usage.json; for a
weekly-only report it writes five_hour 0. It records five_hour_percent null and five_hour_reported false instead,
matching the runner (MG-3769 FR-013)."

**Predecessors**: MG-3769 (passed: weekly-only readings in the runner and the reader, owner decision 322).

**Background**: the studio's factory view (the "make N songs" batch, MG-3662) reads usage before every send and keeps
each reading in the run folder's usage.json. The owner's plan reports only weekly figures; MG-3769 taught the reader
and the runner's attempt records to say "five-hour not reported" for such a reading, but the view still writes it to
usage.json as a five-hour figure of 0, which reads as a real 0% measurement.

## Clarifications

### Session 2026-12-20

Autonomous run: reversible lead defaults under CLAUDE.md.

- Q: Which source name does the view's usage.json carry? → A: Unchanged (`entered`, as today); this feature changes
  only the five-hour fields, so a reading with a session figure stays byte-identical (AC-2).
- Q: How does the runner read a usage.json that says five_hour_reported false? → A: As a weekly-only reading: valid
  when the weekly figure is valid, five-hour not reported, so only the 79% weekly stop applies; a usage.json whose
  five_hour_percent is null without five_hour_reported false stays invalid (`factory.usage_unknown`), as today.
- Q: Does the typed command `factory usage` gain a weekly-only form? → A: No; it still needs both figures. Only readings
  from a reader can be weekly-only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A weekly-only reading is kept as such (Priority: P1)

The person makes a batch of songs in the studio on a plan whose usage report has no five-hour figure. The run folder's
usage.json says the five-hour figure was not reported instead of 0%.

**Why this priority**: a record of 0% five-hour usage is a false measurement in the run's evidence.

**Independent Test**: plant a weekly-only reading in the studio factory view, run a 3-song batch, read usage.json.

**Acceptance Scenarios**:

1. **Given** a planted weekly-only reading (weekly 10%), **When** the view runs a batch, **Then** usage.json holds
   five_hour_percent null and five_hour_reported false, and the batch completes (AC-1).
2. **Given** a planted reading with a session figure (five-hour 5%, weekly 10%), **When** the view runs a batch,
   **Then** usage.json holds the same fields and values as before this feature, with no five_hour_reported field
   (AC-2).

---

### User Story 2 - The runner reads it right (Priority: P1)

**Why this priority**: the file is the runner's typed-reading source; it must neither pause on a missing figure nor
invent one.

**Independent Test**: write a weekly-only usage.json for a planted subscription run and run it.

**Acceptance Scenarios**:

1. **Given** a weekly-only usage.json at weekly 20%, **When** the runner reaches a send, **Then** it sends, and the
   attempt's usage_before has five_hour_percent null and five_hour_reported false (AC-3).
2. **Given** a weekly-only usage.json at weekly 79%, **When** the runner reaches a send, **Then** it stops with
   `cli.usage.weekly_stop` and sends nothing (AC-3).
3. **Given** a usage.json with five_hour_percent null and no five_hour_reported false, **Then** the runner pauses with
   `factory.usage_unknown` as before.

### Edge Cases

- A weekly-only reading whose weekly figure is outside 0..100 is refused when written, as any reading.
- Readings with a five-hour figure keep the pause at the arm's limit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio factory view MUST write a weekly-only reading to usage.json with five_hour_percent null and
  five_hour_reported false (AC-1).
- **FR-002**: A reading with a five-hour figure MUST be written exactly as before (same fields, same values, no
  five_hour_reported field) (AC-2).
- **FR-003**: The runner MUST read a usage.json with five_hour_reported false as a reading without a five-hour figure:
  valid when the weekly figure, time and source are valid; the five-hour pause does not apply; the 79% weekly stop does
  (AC-3).
- **FR-004**: A usage.json with five_hour_percent null or missing and no five_hour_reported false MUST stay invalid
  (`factory.usage_unknown`).
- **FR-005**: The typed `factory usage` command is unchanged.

### Key Entities

- **usage.json**: the run folder's latest reading: five_hour_percent (number or null), five_hour_reported (present and
  false only for a weekly-only reading), weekly_percent, read_at, read_at_utc, source, sends_seen.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A weekly-only planted reading yields 1 of 1 usage.json with five_hour_percent null and five_hour_reported
  false, and the 3-song batch sends 3 of 3 songs (AC-1).
- **SC-002**: A reading with a session figure yields a usage.json with exactly the fields it had before this feature
  (AC-2).
- **SC-003**: A weekly-only usage.json at 20% lets the runner send; at 79% it starts 0 sends (AC-3).

## Assumptions

- The reader's weekly-only reading carries five-hour 0 with "not reported" (MG-3769); only the writing to usage.json and
  the reading back from it change here.
- Tests use the fake Claude Code program and planted readings only; nothing is sent to a provider.
