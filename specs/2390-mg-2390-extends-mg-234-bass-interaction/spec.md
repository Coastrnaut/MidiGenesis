# Feature Specification: MG-2390 Extends MG-234 Bass interaction

**Feature Branch**: `feat/r7-g110-studio-window` (spec folder `2390-mg-2390-extends-mg-234-bass-interaction`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2390, rule-8 addition to the passed MG-234 (source R8-117, R-IDEA-40405). AC-1: MG-234
covers bass interaction; accompaniment patterns, pads and arpeggio order coverage are independent (residual after
MG-234). Full review: partial."

**Dependency and data ownership**: Extends the passed MG-234 (six bass-interaction strategies). The accompaniment
patterns (MG-235 textures and the existing comping styles), the pads and the arpeggio order strategies (MG-236 and the
existing arpeggios) keep their own suites; this feature changes none of them and no generator.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Should the other families' properties also be checked against the bass strategies (the reverse direction)? →
  A: No; that is those families' own coverage (MG-235, MG-236), which the ledger calls independent. This feature checks
  only that MG-234's evidence does not hold for them.
- Q: Which role does a non-bass strategy get when run on the bass inputs? → A: The bass inputs unchanged (role bass,
  the MG-234 registers), so the separation is measured on exactly the inputs MG-234's evidence uses; a strategy that
  refuses them is counted (FR-002).
- Q: Where does the check live? → A: Beside the MG-234 suite, reusing its property definitions, so the bass properties
  are not copied a second time.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The bass-interaction evidence does not lean on other families (Priority: P1)

A reviewer reads MG-234's claim that each of its six bass lines has a property that tells it apart. Today that is shown
only against other bass strategies. The reviewer needs to know that no bass property also holds for an accompaniment
pattern, a pad or an arpeggio, so that the bass evidence and those families' coverage are independent and one cannot
pass on the other's behalf.

**Why this priority**: AC-1 (the only acceptance item).

**Independent Test**: backlog.r8_117.ac01, with backlog.r8_117.ac01_planted.

**Acceptance Scenarios**:

1. **Given** the six bass-interaction properties and the bass inputs of the MG-234 suite (five contexts, seeds 1..5),
   **When** every accompaniment pattern (6 textures, 5 comping styles), pad (3) and arpeggio (6 extensions, 8 classic
   arpeggios) strategy is run on them, **Then** each property fails for at least one run of every one of those 28
   strategies.
2. **Given** the same runs, **When** a strategy refuses an input or returns no notes, **Then** the refusal is counted and
   reported by strategy, and every strategy has at least one run with notes (no strategy passes by being skipped).
3. **Given** a planted vacuous property that holds for any output, **When** the same separation is applied, **Then** it
   is reported as holding for another family and the planted test passes only because it was caught.

### Edge Cases

- A strategy that refuses the bass register or role on every input fails the check (it would make the separation
  vacuous for that strategy) unless it is listed as refusing with its error code; no strategy is listed today.
- The bass suite's own properties, contexts and seeds are reused unchanged, so the separation tests the same
  evidence MG-234 recorded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the six bass-interaction properties MUST fail for at least one run of each of the 28 accompaniment,
  pad and arpeggio strategies on the MG-234 bass inputs.
- **FR-002**: Every one of those strategies MUST produce notes on at least one input; refusals and empty outputs MUST be
  counted per strategy and named in the failure message.
- **FR-003**: The check MUST report one line naming the families and the counts (properties x strategies x runs).
- **FR-004**: A planted vacuous property MUST be caught by the same separation (planted test).
- **FR-005**: No generator, golden or baseline fingerprint MAY change; the check only reads outputs.

### Key Entities

- **Family**: a named group of strategies (accompaniment patterns, pads, arpeggio order).
- **Property**: one MG-234 rule read from the notes and the context.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 properties x 28 strategies = 168 pairs; 168 of 168 separated.
- **SC-002**: 28 of 28 strategies produce notes on at least one of the 25 runs.
- **SC-003**: The planted vacuous property is caught (1 of 1).

## Assumptions

- "Coverage is independent" is read as: no MG-234 property holds for every run of another family's strategy, and
  every such strategy is exercised; the other families' own property suites (MG-235, MG-236) stay as they are.
- The pad family is the three sustained pad strategies of the registry: pad_voice_led, pad_evolving_sparse and
  drone_fifths (the cellular textures of the pad role are textures, not pads).
