# Power-loss Testing Requirements Checklist: MG-351 Power-loss testing

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (oracle, kill-point coverage, evidence honesty)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Is "acknowledged" defined precisely (after the commit returned and the line was flushed)? [Completeness, Clarifications]
- [x] CHK002 - Are all kill points enumerated (each statement, before and after, plus between saves)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the per-kill checks listed (acked present and equal, in-flight all-or-nothing, integrity, next save)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is the allowed "+1 version" case limited to a kill after the commit statement? [Clarity, data-model.md]
- [x] CHK005 - Is "simulated write failure" distinguished from process termination in requirements and evidence? [Clarity, Spec §FR-003, FR-005]

## Requirement Consistency

- [x] CHK006 - Are the no-claim statements about hardware power cuts consistent across spec, plan, research and evidence? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK007 - Can SC-001..SC-003 be computed from the test output without interpretation? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [x] CHK008 - Are repeated terminations on one file (cumulative damage) covered with a count? [Edge Case, Spec §FR-004]
- [x] CHK009 - Is termination during store opening addressed or explicitly out of scope? [Edge Case, Spec Edge Cases]

## Dependencies and Assumptions

- [x] CHK010 - Is the assumption that process termination does not model drive caches documented? [Assumption, Spec Assumptions]
- [x] CHK011 - Is the optional owner power-cut procedure documented with what it would record? [Dependency, research.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; snapshot-not-copy backups with verified manifests, safe rotation, restore-as-new, honest disk-fault handling and process-kill power-loss evidence cross-checked against tests.
