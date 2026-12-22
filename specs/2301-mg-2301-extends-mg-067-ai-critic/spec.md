# Feature Specification: Keep intentional exception bars in the critique loop (MG-2301)

**Feature Branch**: `feat/r7-g131-roles` (spec directory `2301-mg-2301-extends-mg-067-ai-critic`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Rule-8 addition to the passed MG-067 (AI critic). Ledger AC-1: "keep intentional exception bar @
critique-round-record" (test backlog.r8_028.ac01). The critic's findings drive the durable critique-revision loop
(MG-374), which records every round and may revise any bar a finding names, including a bar the person wrote against
the measured norm on purpose.

## Clarifications

### Session 2026-12-21

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: What happens when a recorded loop is resumed with different exceptions? → A: Refused with `orch.critique.options`
  and nothing written; the recorded exceptions are the loop's.
- Q: Does a round rolled back for an exception count toward stopping for stagnation? → A: Yes, like any rejected round.
- Q: Against which version is "changes a note in an exception bar" judged? → A: The loop's base; kept rounds never change
  those bars, so the base and the current version agree there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The loop leaves a bar the person marked as intentional (Priority: P1)

The person marks one or more bars as intentional exceptions (first bar, number of bars, a short reason) before starting
a critique loop. The loop still measures them, but no kept round changes any note in them; a round whose revision would
change one is rolled back and says which exception it kept. Each round record lists the exceptions in force.

**Why this priority**: it is the whole ask; without it the critic undoes deliberate writing.

**Independent Test**: `backlog.r8_028.ac01`: on a fixture where the loop otherwise revises a bar, mark that bar as an
exception; every kept candidate leaves that bar's notes exactly as in the base, the rolled-back round names the
exception, every record lists it, and the same loop without exceptions writes exactly the records it wrote before.

**Acceptance Scenarios**:

1. **Given** an exception on bar N that round 1 would revise, **When** the loop runs, **Then** round 1 is not kept, its
   reason names bar N and the exception's reason, and no kept candidate differs from the base in bar N.
2. **Given** the same loop interrupted after one round and resumed with the same exceptions, **When** it ends, **Then**
   its records equal those of an uninterrupted run.
3. **Given** no exceptions, **When** the loop runs, **Then** the records carry no exception field and equal those of the
   passed behaviour.

### User Story 2 - Invalid exceptions are refused (Priority: P1)

**Independent Test**: `backlog.r8_028.ac01_refusals`: each invalid exception is refused with `orch.critique.options`
and nothing is written.

**Acceptance Scenarios**:

1. **Given** an exception with first bar 0, 0 bars, a range past the song end, an empty reason or a reason over 200
   bytes, or more than 16 exceptions, **When** the loop starts, **Then** it is refused and the store is unchanged.

### User Story 3 - The check catches the old behaviour (Priority: P2)

**Independent Test**: `backlog.r8_028.ac01_planted`: the candidates of the loop run without exceptions (the passed
behaviour) fail the same bar check that the exception run passes.

### Edge Cases

- A bar named by two overlapping exceptions: both are listed; the bar is kept.
- A revision that changes only bars outside every exception: kept as before.
- An exception on a bar no finding names: listed; it changes nothing else.
- A note that starts before an exception bar and sounds into it counts as in the bar only when it starts in it (bars
  are judged by note start, as the critic localizes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A loop MUST accept up to 16 intentional exceptions, each a first bar (1-based), a bar count and a reason
  of 1..200 bytes.
- **FR-002**: Invalid exceptions MUST be refused with `orch.critique.options` before anything is written.
- **FR-003**: A round whose revision changes, adds or removes any note starting in an exception bar (judged against the
  loop's base) MUST NOT be kept;
  its reason MUST name the first such exception's bars and reason.
- **FR-004**: Every kept candidate MUST have exactly the base's notes in every exception bar.
- **FR-005**: Every round record of a loop with exceptions MUST list them; records of a loop without exceptions MUST be
  byte-identical to the passed behaviour.
- **FR-006**: Resuming a loop with the same exceptions MUST end exactly like an uninterrupted run; resuming with
  different exceptions MUST be refused with `orch.critique.options` and write nothing.
- **FR-006a**: A round rolled back for an exception MUST count toward stagnation like any rejected round.
- **FR-007**: Findings in exception bars MUST still be measured and counted (no finding is hidden).
- **FR-008**: No MCP tool, command or screen element is added; the loop stays offline.

### Key Entities

- **Intentional exception**: first bar, bar count, reason.
- **Round record**: the existing mg.critique.round/1 record plus the exceptions list when there is one.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 kept candidates differ from the base in an exception bar.
- **SC-002**: 100% of the invalid exception cases are refused with 0 records written.
- **SC-003**: The no-exception records are byte-identical to before (0 changed bytes).
- **SC-004**: The planted run (no exceptions honoured) is caught (1 of 1).

## Assumptions

- The fixture is MG-374's offline loop fixture; no provider is used.
- Exceptions belong to the loop's configuration; a resumed loop is given the same exceptions by its caller.
