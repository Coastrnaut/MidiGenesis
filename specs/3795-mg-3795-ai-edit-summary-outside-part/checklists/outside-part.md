# Outside Part Requirements Checklist: MG-3795

**Purpose**: Unit tests for the requirements of this feature
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is it specified which of section, lane and bars each outside entry names? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the summary defined for "all changes inside" and for "no part named"? [Completeness, Spec §FR-003, FR-004]

## Requirement Clarity

- [ ] CHK003 - Is the way a part is read from a sentence fixed by a checkable rule and word list? [Clarity, Spec §Clarifications, Contract]
- [ ] CHK004 - Is "inside" defined for a section and an instrument named together? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK005 - Do the requirements agree that the list informs and never refuses? [Consistency, Spec §FR-005]
- [ ] CHK006 - Is the relation to refused section edits stated? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK007 - Can both directions (all outside listed, no inside listed) be measured? [Measurability, Spec §SC-001]
- [ ] CHK008 - Is the unchanged request measurable? [Measurability, Spec §SC-002]

## Edge Case Coverage

- [ ] CHK009 - Are controller changes and unknown instrument words addressed? [Coverage, Spec §Edge Cases, Clarifications]
