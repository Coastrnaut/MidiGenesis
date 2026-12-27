# Announcements Checklist: Results and limits of the AI windows are announced

**Purpose**: Judge whether the requirements on announced results, refusals, the cost limit and Alt+R are complete, clear and testable
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the reviewer. `[x]` means that the requirement's quality is approved, not that code is finished.

## Requirement Completeness

- [ ] CHK001 Are the four AI windows named, so that no window is in doubt? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it specified for each window which outcomes are announced? [Completeness, Spec §US1]
- [ ] CHK003 Is a requirement stated for a pressed button that does nothing? [Completeness, Spec §FR-003]
- [ ] CHK004 Are the new keys and the new sentence listed for the owner? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK005 Is it clear which outcomes interrupt and which wait? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "announced once" defined where two windows share one result? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is "refusal" defined without relying on its first words? [Clarity, Spec §FR-005, §Key Entities]
- [ ] CHK008 Is it clear which underlined letters stay on R, and why? [Clarity, Spec §Clarifications, §FR-007]

## Requirement Consistency

- [ ] CHK009 Do the requirements for a request that the person stopped agree in the scenarios, the edge cases and the requirements? [Consistency, Spec §FR-002, §Edge Cases]
- [ ] CHK010 Is the handling of a reached cost limit consistent between the panel's result and the status bar's state? [Consistency, Spec §US1.2, §US3.1]
- [ ] CHK011 Do the scenarios for Alt+R agree with the requirement about it? [Consistency, Spec §US4, §FR-007]

## Acceptance Criteria Quality

- [ ] CHK012 Can each success criterion be measured by a count? [Measurability, Spec §SC-001 to §SC-003]
- [ ] CHK013 Has each functional requirement at least one acceptance scenario or edge case? [Traceability, Spec §FR-001 to §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are requirements given for a window that is closed or gone when the result comes? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the same refusal given twice in a row addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is it specified what the studio says when nothing was stored? [Coverage, Spec §FR-004]

## Dependencies and Assumptions

- [ ] CHK017 Is the limit of the proof stated, namely that no screen reader is run? [Assumption, Spec §Assumptions]
- [ ] CHK018 Are the neighbouring features named that own the closing questions and the send window? [Dependency, Spec §Assumptions]

## Notes

- Boxes are ticked by an outside judge only.
