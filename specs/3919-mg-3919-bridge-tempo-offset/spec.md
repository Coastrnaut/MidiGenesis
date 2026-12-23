# Feature Specification: The bridge keeps its tempo change after a template (MG-3919)

**Feature Branch**: `feat/r7-g093-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3919 is part d of MG-2118 (CAP-0501 AC-5): applying a template keeps a bridge's tempo change at the same offset from
the bridge's start. Test `backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl`. The parts already written for this split
(user story 4, FR-005, SC-005 and the plan row MG-2118d) are in
[specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2](../2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2/spec.md).

Context found in the code (2026-12-22): template adaptation already carries tempo changes with their sections (MG-1585; test
`backlog.cap_0211.ac02_template_keeps_tempo_ramp` covers an outro ritardando). No test names a bridge that moves to a different
bar. This part adds that test; product code changes only if the test finds a gap.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Where does the bridge's tempo return to 100 BPM, inside the bridge or at the next section? → A: Inside the bridge, on beat 1 of its
  last bar, so both changes belong to the bridge and travel with it; the section placed after it keeps its own tempo.
- Q: How is the planted fault `absolute-tick` made? → A: The check takes a tempo map; the test passes a copy of the result's map with
  the bridge's two changes moved back to their source ticks, and the check must refuse it. No product code is changed for the fault.
- Q: Is the new case a new program or a case of the existing template tempo check? → A: A case of the existing program, selected by
  the argument `bridge`; with no argument the program runs its MG-1585 checks unchanged (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The bridge keeps its tempo change (Priority: P1)

A song has a bridge whose tempo drops two beats after it starts and comes back at its end. The person applies a template that
places the bridge at a different bar. The tempo still drops two beats after the placed bridge starts, and sections that the
template places elsewhere keep their own tempo.

**Why this priority**: it is the only acceptance criterion of this part.

**Independent Test**: the `bridge` case of the template tempo check builds the song, applies a template that moves the bridge,
and compares each tempo change's offset from its placed section's start with its offset in the source.

**Acceptance Scenarios**:

1. **Given** a song with intro (bars 1-4), verse (5-8) and bridge (9-12) at 100 BPM, with 84 BPM from beat 3 of bar 9 and 100 BPM
   again from beat 1 of bar 12, **When** a template places intro, verse, a second verse, the bridge at bars 13-16 and a closing verse
   at bars 17-20, **Then** the result has 84 BPM from beat 3 of bar 13 and 100 BPM again from bar 16, 100 BPM everywhere before bar
   13 beat 3, and 100 BPM in the closing verse.
2. **Given** the same result, **When** the check is given a copy of the result's tempo map in which the bridge's changes are moved
   back to their source ticks (bar 9 beat 3 and bar 12), **Then** the check refuses that map (planted fault `absolute-tick`).
3. **Given** a song with no tempo change, **When** the same template is applied, **Then** the result has one tempo point.

### Edge Cases

- The bridge is placed twice: each placed bridge carries its tempo change at the same offset. Covered by the existing MG-1585 test
  (`backlog.cap_0211.ac02_template_keeps_tempo_ramp`, the outro placed twice), not repeated in the new case.
- The template makes the bridge shorter than the change's offset: the change is not placed and the tempo stays as before (the
  existing MG-1585 rule for a cut section, covered by the same test's 6-bar outro).
- The original song's tempo map is unchanged after adaptation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a template is applied, every tempo change of a source section MUST sit at the same tick offset from the start
  of each placed copy of that section as from the source section's start (offset within one tick, the tempo within 0.01 BPM).
- **FR-002**: A tempo change kept at its source tick instead of its offset MUST fail the check (planted fault `absolute-tick`).
- **FR-003**: Songs without tempo changes MUST adapt to a single tempo point, and the source song's tempo map MUST stay unchanged.
- **FR-004**: The existing test `backlog.cap_0211.ac02_template_keeps_tempo_ramp` MUST keep its name, its checks and its output.
- **FR-005**: The test MUST run offline, with no provider call and no spend.

### Key Entities

- **Placed section**: a section of the result with the label of its source section and its own start bar.
- **Tempo offset**: the ticks from a section's start to a tempo change inside it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the bridge fixture, the bridge's tempo change is at the same bar and beat offset after adaptation (1 of 1).
- **SC-002**: The planted fault `absolute-tick` is refused (1 of 1).
- **SC-003**: A song without tempo changes keeps one tempo point; the source map is unchanged.

## Assumptions

- AC-5 is already met by MG-1585; this part adds its named test, as the MG-2118 plan says.
- "Bridge" is a section of type `bridge`; the check does not depend on the label.
- The test lives beside the MG-1585 test in the same program, as a second case selected by an argument.
