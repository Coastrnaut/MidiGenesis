# Export Pair Integrity and Reader Contract Checklist: MG-3524

**Purpose**: Unit tests for the requirements of the take names, the planted cuts and `studio export verify`
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the take hash defined completely (what it is computed from)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is it specified how the MIDI names its take without changing its bytes? [Completeness, Spec §FR-002, FR-003]
- [x] CHK003 - Are the report fields that name the take and the MIDI hash specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Are every verdict of the reader and its exit code defined? [Completeness, Spec §FR-005, contract]
- [x] CHK005 - Is the test-only report-save fault defined, with the statement that no product host sets it? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "a kill at any point between the two files" mapped to named cut points that a test can plant? [Clarity, Spec §US2]
- [x] CHK007 - Is "refuses the pair" defined with a code and a reason list? [Clarity, Spec §FR-005]
- [x] CHK008 - Is "the same take" defined so that equal inputs give equal takes and any changed option changes it? [Clarity, Spec §FR-001, SC-004]

## Requirement Consistency

- [x] CHK009 - Is the byte-identity of exports without --export-report consistent between FR-003, SC-003 and US1 scenario 3? [Consistency]
- [x] CHK010 - Do the edge cases (unmarked report, not a MIDI file) agree with the verdict table of the contract? [Consistency, Spec §Edge Cases]

## Acceptance Criteria and Coverage

- [x] CHK011 - Does each cut point have a stated expected folder state (old, refused, new)? [Measurability, Spec §SC-001]
- [x] CHK012 - Are both planted mismatch kinds (old report, edited MIDI) covered? [Coverage, Spec §US3, SC-002]
- [x] CHK013 - Are the cases with nothing to compare (no report, unmarked report) covered and stated as not refusals? [Edge Case, Spec §US3 scenario 3, Edge Cases]
- [x] CHK014 - Are parse and I/O failures of the reader given exit classes? [Edge Case, Spec §Edge Cases]

## Constraints, Dependencies and Scope

- [x] CHK015 - Is the rule "never kill processes; plant through the fault switch or by copying files" a requirement? [Constraint, Spec §FR-008]
- [x] CHK016 - Are MusicXML and package exports stated as out of scope? [Scope, Spec §Edge Cases]
- [x] CHK017 - Is the relation to MG-2119 AC-4 (one file) and MG-2570 (resend) stated? [Dependency, Spec header, Edge Cases]
- [x] CHK018 - Is the reader stated as read-only and offline? [Constraint, Assumptions]

## Notes

- Review 2026-12-21: 18/18 met by the spec, clarifications and contract (CHK010: the unmarked-report and not-a-MIDI cases are in both the edge cases and the contract table). Re-reviewed after the analyze change (content-hash take): still 18/18.
- `/speckit-implement` reads this state; it does not change the markers.
