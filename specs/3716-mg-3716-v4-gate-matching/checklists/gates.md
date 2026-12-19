# Gate Correctness Checklist: MG-3716 edit gates

**Purpose**: Requirements quality for the onset_shift and note_count gates (matching, band, section map, fixtures,
unchanged scores)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (here the feature agent, reviewing on the lead's explicit brief) judged the
requirement text satisfactory; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the pairing order for several candidate child notes within the tolerance specified (same pitch, then nearer onset, then nearer pitch)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is what still counts as a shift after onset pairing defined, including the bar length used? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the note-count failure condition stated as an exact inequality including the slack? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the source of the section map and of the tick positions for both songs specified? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the bar-line window for humanized attacks quantified? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [x] CHK006 - Is "slack 0 means no extra allowance" resolved without ambiguity about rounding? [Clarity, Clarifications Q1, Assumptions]
- [x] CHK007 - Is "position" defined as the onset alone, independent of pitch, length and velocity? [Clarity, Clarifications Q3, Spec §FR-001]
- [x] CHK008 - Is "lane-section" defined? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK009 - Do the user story acceptance scenarios agree with the literal band (2 of 16 passes, 3 of 16 fails)? [Consistency, Spec §US2, §FR-003]
- [x] CHK010 - Is the window (half tolerance) consistent between FR-005, the clarification and the assumptions? [Consistency]
- [x] CHK011 - Does FR-006 (unchanged other gates, scores, schema) agree with the contract's unchanged commands and exit codes? [Consistency, contracts/edit-gates.md]

## Acceptance Criteria Quality

- [x] CHK012 - Are AC-1..AC-3 of the ledger each mapped to a user story with Given/When/Then? [Acceptance Criteria, Spec §US1-US3]
- [x] CHK013 - Is each success criterion tied to named evidence (test name or evidence folder)? [Measurability, Spec §SC-006]
- [x] CHK014 - Is "scores unchanged" measurable against a named reference (the 165 v1 parents with the locked RnB rules)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are the empty parent lane-section and notes outside every section addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is a chord with one removed note and jittered neighbours addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is a genuine move (an eighth) still required to fail, so the fix does not open a gaming path? [Coverage, Spec §US1 scenario 2, §SC-003]
- [x] CHK018 - Is a pickup a sixteenth before the bar line required to stay in the previous section? [Edge Case, Spec §US2 scenario 3]

## Fixtures, Dependencies and Assumptions

- [x] CHK019 - Are the fixtures required to reproduce both pilot false positives with the real chart builder, and are they original? [Dependency, Spec §SC-001, §SC-002, research.md R3]
- [x] CHK020 - Is the assumption that parent and child share a resolution documented? [Assumption, Spec §Assumptions]
- [x] CHK021 - Is the humanizer jitter magnitude that the window relies on documented with its source? [Assumption, Spec §Assumptions, research.md R1]
- [x] CHK022 - Are the Qt-free core constraint and read-only use of the pilot logs and lock rules stated? [Constraint, Spec §FR-007, Background]

## Notes

- Reviewed 2026-12-18 against spec, plan and contract; CHK002 and CHK013 needed spec edits (bar length in FR-002,
  SC-006 evidence), made before ticking.
