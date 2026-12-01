# Energy Curve Requirements Quality Checklist: MG-441 Energy curve

**Purpose**: Reviewer-owned audit of the MG-441 requirements: target-only edits, generation only on explicit request, lock invariants, honest measurement, privacy, keyboard access and evidence.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. It does not mean the implementation is done.
The items are generated unchecked because checkbox state belongs to the lead reviewer. `/speckit-implement` reads these markers and never edits them.
No answers were collected, so these defaults apply: standard depth, a PR reviewer as the audience, and a focus on edit scope and generation control.

## Requirement Completeness

- [x] CHK001 - Are the sources of the intended and measured values both specified? [Completeness, Spec §Dependency, FR-001]
- [x] CHK002 - Are the per-section outputs (target, mean, difference, wording) specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the content of a generation request (section, bars, target) defined? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 - Is "changes only target values" stated as a measurable invariant? [Clarity, Spec §FR-004, SC-002]
- [x] CHK005 - Is the relative nature of the measurement stated where users see it? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 - Is target precision (two decimals, 0..1) defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the lock rule consistent with MG-437 section locks? [Consistency, Clarifications]
- [x] CHK008 - Is the measurement consistent with the existing evaluation view (one measurement in the studio)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Can "no generation without explicit request" be measured, for example as a request count? [Measurability, Spec §SC-003]
- [x] CHK010 - Can curve correctness be measured against the existing measurement? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the following covered: no sections, no notes, overlapping sections, unchanged values, out-of-range values, and locked sections? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is behaviour after the song changes (rebuild of the curve) addressed? [Coverage, Gap]

## Non-Functional Requirements

- [x] CHK013 - Are no-network and no-GUI requirements for the computation stated? [Non-Functional, Spec §FR-006]
- [x] CHK014 - Are keyboard access and accessible names for the chart and list required, including a non-colour cue for the two lines? [Accessibility, Spec §FR-007, Gap]
- [x] CHK015 - Is the privacy statement present? [Privacy, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK016 - Is it explicit that generation is fulfilled by other features and is a non-goal here? [Scope, Spec §Assumptions, Clarifications]

## Notes

- Items left unchecked for the lead's review (worktree agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; preview-then-commit section edits, two-step track removal, version-checked chord references, read-only motif relations and target-only energy edits cross-checked against tests.
