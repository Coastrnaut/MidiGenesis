# Performance Gate Requirements Quality Checklist: MG-551 Performance gate

**Purpose**: Validate that the gate requirements are complete, clear, measurable and honest about hardware before implementation
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not
mean implementation is complete. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Does the manifest requirement name every benchmark report (MG-542..MG-550) that the gate covers? [Completeness, Spec §FR-001]
- [x] CHK002 Are the fields a run must record (commands, revision, host, load, exit codes) listed completely? [Completeness, Spec §FR-002]
- [x] CHK003 Are the blockers enumerated, including operations that failed outright in a recorded report? [Completeness, Spec §Clarifications]
- [x] CHK004 Is the content of the summary (value, baseline, regression, target result, host, load) defined for every metric? [Completeness, Spec §US1]

## Requirement Clarity

- [x] CHK005 Are the regression allowances quantified separately for time and memory metrics? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "same host" defined by explicit host attributes rather than by name? [Clarity, Gap]
- [x] CHK007 Is "met on this host" distinguished from a reference-host claim for the section 7 targets? [Clarity, Spec §NFR-002]
- [x] CHK008 Is the quick mode defined, including how its reduced results are labelled? [Ambiguity, contracts/gate.md]

## Requirement Consistency

- [x] CHK009 Are the baselines in the manifest consistent with the reports cited in the Assumptions section? [Consistency, Spec §Assumptions]
- [x] CHK010 Is the rule that a loaded-host regression is flagged, not suppressed, consistent with the edge case for a different host? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 Can SC-001 (100% of metrics with a value or reason) be checked mechanically from the summary? [Measurability, Spec §SC-001]
- [x] CHK012 Are the negative fixtures named for each refusal rule (no host, missing metric, false target, hidden regression)? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 Are requirements defined for a benchmark that fails, times out or writes no report? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is the behaviour defined when a run folder already exists? [Edge Case, contracts/gate.md]

## Non-Functional and Dependencies

- [x] CHK015 Is the exclusion of benchmark execution from CTest and CI stated with its reason? [Non-Functional, Spec §Clarifications]
- [x] CHK016 Is the dependency on a Release build and on the owner-pending reference host documented? [Dependency, Spec §Non-goals]

## Notes

- Items stay unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured on a loaded host with labels; misses reported as misses; the 1M .mgproj import failure is a recorded defect (fix in progress)
