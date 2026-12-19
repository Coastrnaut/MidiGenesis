# Export Requirements Quality Checklist: MG-3747 SOUND programs

**Purpose**: Unit tests for the requirements of program changes in chart exports
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the exports that write programs, and those that do not, named explicitly? [Completeness, Spec §Clarifications, FR-007]
- [ ] CHK002 - Is the position of the Program Change in the track (tick, order, channel) specified? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the precedence between LANE, a lane's own SOUND and SOUND KIT defined? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Are the summary and standard error texts for programs written, none applying and the opt-out all given? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is it unambiguous whether LANE-line programs survive the opt-out? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "drum lane" for SOUND KIT tied to a defined set of lanes? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Is the shared-channel warning's code, text and count rule specified? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 - Are the CLI and MCP outputs required to stay byte-identical, consistent with MG-3634 parity? [Consistency, Spec §FR-004]
- [ ] CHK009 - Is the `--reader-check` behaviour consistent with FR-007 (internal compiles unchanged)? [Consistency, Spec §Clarifications]
- [ ] CHK010 - Is the CHART 3 "SOUND writes nothing" warning rule consistent with what is actually written? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Are AC-1..AC-3 mapped to measurable success criteria (counts, pinned hash)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are SOUND lines without a program, repeated SOUND lines and LANE+SOUND on one lane covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the case of lanes sharing a channel covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK014 - Is the reason factory delivery/reproof keep their bytes stated (archived proofs)? [Assumption, Spec §Clarifications]
- [ ] CHK015 - Are planted fixtures and the test names stated? [Traceability, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
