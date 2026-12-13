# Review Checklist: A regeneration that cannot be done is refused

**Purpose**: Quality of the requirements: what stays the same, refusals, what the person is told, and whether it can be decided
**Created**: 2026-12-13 with `/speckit-checklist`
**Feature**: [spec.md](../spec.md)

**Note**: An item is ticked when the requirement is well written, not when the work is done.

## Requirement Completeness

- [ ] CHK001 Is it named for which requests the rule holds (window, variants, alternatives), and for which another rule exists? [Completeness, Gap]
- [ ] CHK002 Is the content of the refusal complete: code, track, bars, locks, next step? [Completeness, Spec §FR-001, §FR-005]

## Requirement Clarity

- [ ] CHK003 Is "cannot be met" exact, also for single locked notes and locks for other tracks? [Clarity, Spec §Clarifications]
- [ ] CHK004 Is it stated from which number bars are counted in texts? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK005 Does FR-005 name each request whose result changed? [Consistency, Spec §FR-005]

## Scenario Coverage

- [ ] CHK006 Are partly locked bars, several tracks and an engine that writes nothing covered? [Coverage, Spec §Edge Cases]
- [ ] CHK007 Is it stated what happens when the report itself is wrong? [Exception Flow, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK008 Is each planted fault named? [Measurability, Spec §SC-002]

## Questions added in the run of its own (2026-12-13)

- [ ] CHK009 Is it said what a message tells when locks cover different parts of the bars together? [Clarity, Spec FR-001]
- [ ] CHK010 Is the order of the checks stated, so that a missing track and a locked one do not hide each other? [Gap]
- [ ] CHK011 Is it said which comparison counts as changed: pitch, length, loudness, or only added and removed notes? [Clarity, Spec FR-002]

## Notes

Reviewed on 2026-12-13, each item against spec, plan and contracts. CHK001 was open at first: the assumptions now name the requests, and the limit at key changes. All others were met as written.
