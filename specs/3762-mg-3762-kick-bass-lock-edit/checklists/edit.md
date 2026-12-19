# Requirements Quality Checklist: kick/bass lock edit

**Purpose**: Unit tests for the requirements of MG-3762
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the inputs (MIDI, project, chart) and outputs (by extension) all specified? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 Is the selection rule for which bass note moves to which kick fully defined, including ties and shared candidates? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the report content specified for both text and JSON forms? [Completeness, Spec §FR-005, contracts/kick-lock-cli.md]

## Requirement Clarity

- [ ] CHK004 Is "window" defined with a unit, a default and a valid range? [Clarity, Spec §FR-001, §Edge Cases]
- [ ] CHK005 Is "on a kick" defined (exact tick equality with a kick onset)? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is the length rule for moved notes unambiguous in both directions? [Clarity, Spec §FR-004, US2 scenario 3]

## Requirement Consistency

- [ ] CHK007 Do the exit codes in the spec agree with the CLI contract? [Consistency, Spec §FR-007, contracts/kick-lock-cli.md]
- [ ] CHK008 Is "never drops notes" consistent across the stories, FR-003 and SC-002? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Does the planted groove name exact offsets and window so AC-1..AC-3 are deterministic? [Measurability, Spec §US1]
- [ ] CHK010 Is byte-identical rerun output a stated criterion? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are refusals (missing tracks, no kicks, bad window, output = input, importer refusal) all covered with "nothing written"? [Coverage, Spec §Edge Cases, §FR-007, §FR-008]
- [ ] CHK012 Is the order-preservation rule (no move past a neighbour onset) stated? [Edge Case, Spec §US2 scenario 2]

## Dependencies and Assumptions

- [ ] CHK013 Is the dependency on the MG-3714 importer for chart output and its consequence (literal notes) documented? [Dependency, Spec §Assumptions]
- [ ] CHK014 Is the absence of a share/amount control recorded as a decision? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
