# Power-loss Testing Requirements Checklist: MG-351 Power-loss testing

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (oracle, kill-point coverage, evidence honesty)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Is "acknowledged" defined precisely (after the commit returned and the line was flushed)? [Completeness, Clarifications]
- [ ] CHK002 - Are all kill points enumerated (each statement, before and after, plus between saves)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the per-kill checks listed (acked present and equal, in-flight all-or-nothing, integrity, next save)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 - Is the allowed "+1 version" case limited to a kill after the commit statement? [Clarity, data-model.md]
- [ ] CHK005 - Is "simulated write failure" distinguished from process termination in requirements and evidence? [Clarity, Spec §FR-003, FR-005]

## Requirement Consistency

- [ ] CHK006 - Are the no-claim statements about hardware power cuts consistent across spec, plan, research and evidence? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK007 - Can SC-001..SC-003 be computed from the test output without interpretation? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [ ] CHK008 - Are repeated terminations on one file (cumulative damage) covered with a count? [Edge Case, Spec §FR-004]
- [ ] CHK009 - Is termination during store opening addressed or explicitly out of scope? [Edge Case, Spec Edge Cases]

## Dependencies and Assumptions

- [ ] CHK010 - Is the assumption that process termination does not model drive caches documented? [Assumption, Spec Assumptions]
- [ ] CHK011 - Is the optional owner power-cut procedure documented with what it would record? [Dependency, research.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
