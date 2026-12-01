# Reviewer Dashboard Requirements Quality Checklist: MG-480

**Purpose**: Unit tests for the requirements of MG-480 (traceable counts, measured findings, coverage, honesty, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Depth: standard; audience: lead reviewer (autonomous defaults, no interactive answers).

## Requirement Completeness

- [x] CHK001 - Are all finding fields to be shown (metric, kind, bars, track, measured and typical value, deviation, sections) listed? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all coverage statuses and their precedence defined? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK003 - Is the treatment of metrics that cannot be measured specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the "no longer flagged" rule for earlier critique rounds defined, including the matching key? [Completeness, Spec §FR-004, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "traceable" defined as each count equalling the size of a listed set of ids? [Clarity, Spec §FR-005]
- [x] CHK006 - Is "this version" defined (branch head; task base equal to head)? [Clarity, Spec §Assumptions, §Clarifications]
- [x] CHK007 - Are the critic settings used for measurement stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the measurement basis wording consistent with the existing critique loop's basis statement? [Consistency, Spec §FR-006]
- [x] CHK009 - Are section and bar numbering conventions (1-based bars) consistent between findings and coverage? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [x] CHK010 - Can "counts traceable to measured findings" be verified by independent re-measurement? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 - Is the absence of score and taste wording measurable (a wording scan)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are the empty song, no sessions, section-less song and cross-section findings addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the handling of damaged critique records specified? [Exception Flow, Spec §Edge Cases]
- [x] CHK014 - Are review tasks on other branches excluded explicitly? [Coverage, Spec §Clarifications]

## Non-Functional: Network, Durability, Locks, Accessibility, Privacy

- [x] CHK015 - Is it explicit that building the dashboard writes nothing and contacts no provider? [Coverage, Spec §FR-007, §SC-004]
- [x] CHK016 - Are keyboard access, text rows and a persistent basis sentence required? [Accessibility, Spec §FR-008, §FR-006]
- [x] CHK017 - Is it stated that provider-stated findings are out of scope (not mixed with measured findings)? [Assumption, Spec §Assumptions]

## Dependencies, Evidence

- [x] CHK018 - Is the relation to the parallel MG-472 findings feature (not merged) documented as a divergence rather than a dependency? [Dependency, Gap]
- [x] CHK019 - Are regression runs (critic, critique loop, sessions) and evidence logs listed? [Traceability, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. CHK018 is answered in tasks.md and the evidence README.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
