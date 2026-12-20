# Compatibility Checklist: Older songs and portable archives open unchanged (MG-1834)

**Purpose**: Unit tests for the requirements of MG-1834 (older format, newer refusal, classic project, archive on a
second root, altered archive, test naming)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the older format under test named (which version) and how its file is produced? [Completeness, Clarifications]
- [ ] CHK002 - Is "same notes" defined by a comparable value per version (score hash)? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is "same MIDI" defined as byte equality of a named export? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK004 - Are both refusal modes (writable and read-only) required for a newer format? [Completeness, Spec §FR-002]
- [ ] CHK005 - Is the classic project path covered, or its absence explained? [Completeness, Spec §FR-003, Assumptions]

## Requirement Clarity

- [ ] CHK006 - Is "second machine" defined concretely enough to test? [Clarity, Assumptions]
- [ ] CHK007 - Is "canonical hashes" spelled out (content hash and score hash of every version)? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "clear refusal" tied to a named error and a plain message? [Clarity, Spec §FR-002, §FR-005]

## Requirement Consistency

- [ ] CHK009 - Do the stories, requirements and success criteria name the same two ledger tests? [Consistency, Spec §SC-001, §SC-003]
- [ ] CHK010 - Is the statement that this is a proof feature (no product change unless a defect appears) consistent across spec and plan? [Consistency, Assumptions, Plan]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the success criteria countable (100% of versions, 0 bytes changed, 0 folders left)? [Measurability, Spec §SC]
- [ ] CHK012 - Is there a planted case showing the comparison can fail? [Measurability, Spec §FR-006, Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are songs with more than one branch covered for the archive case? [Coverage, Spec §US2]
- [ ] CHK014 - Are the edge cases already owned by earlier features named with their owner? [Coverage, Edge Cases]
- [ ] CHK015 - Is leaving no partial target folder after a refusal required? [Coverage, Spec §FR-005]

## Dependencies and Assumptions

- [ ] CHK016 - Are the features this proof relies on (MG-352, MG-353/354, MG-333) named? [Dependency, Assumptions]
- [ ] CHK017 - Is the merged id that is not carried named with the reason? [Scope, Assumptions]
- [ ] CHK018 - Is it stated that no stored fixture or music from elsewhere is used? [Constraint, Plan]

## Notes

- `/speckit-implement` reads this state but does not change markers.
