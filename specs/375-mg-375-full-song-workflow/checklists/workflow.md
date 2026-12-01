# Full Song Workflow Requirements Quality Checklist: MG-375 Full song workflow

**Purpose**: Unit tests for the requirements of the staged full-song workflow and the plan-only versus tool-use
comparison. Standard depth; audience: lead reviewer before merge.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are the study's size (tracks, bars, duration) and section plan quantified exactly? [Completeness, Spec §FR-001, §SC-001]
- [x] CHK002 - Are all stages, their order and their inputs (previous draft) specified? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 - Are all report fields per variant listed, including cost labelled as an estimate? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the comparison's content (metric deltas and resource differences) defined? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "preserve section boundaries" defined operationally (task windows inside one section; sustains at the section end)? [Clarity, Spec §FR-003, research Decision 4]
- [x] CHK006 - Is "repair turn" defined with a bound? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the curated tool offering bounded (read-only, at most 20 tools, which tools)? [Clarity, Spec §FR-004, Clarifications]

## Requirement Consistency

- [x] CHK008 - Are the mock scripts specified identically for both variants so the comparison isolates tool turns? [Consistency, Clarifications, research Decision 2]
- [x] CHK009 - Is the real-run gate consistent with the owner amendment and the constitution (no real model claims)? [Consistency, Spec US3, §FR-006]
- [x] CHK010 - Is the review stage's effect on the final draft stated without contradiction? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Are offline structural criteria measurable (counts and tolerance)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is "0 real provider calls" verifiable from the evidence? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are invalid answers after the last repair and budget exhaustion mid-stage specified? [Exception Flow, Spec Edge Cases]
- [x] CHK014 - Is a main-version change during the run (stale approval) addressed? [Edge Case, Spec Edge Cases]
- [x] CHK015 - Is the person's approval the only path to main, with before/after expectations? [Human control, Spec §FR-008, §SC-004]

## Non-Functional, Privacy and Evidence

- [x] CHK016 - Is it explicit that mock numbers describe scripts, not models, wherever they are reported? [Evidence, Spec §FR-006]
- [x] CHK017 - Is the shared budget's coverage of every provider and tool call stated? [Budget, Spec §FR-007]
- [x] CHK018 - Is it explicit that no listening or quality claim is made from symbolic metrics? [Honesty, Spec Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; classified bounded retries, frozen-base parallel workers with a single writer and shared budget, durable critique iterations, staged full-song variants and the three-mode session gate cross-checked against tests.
