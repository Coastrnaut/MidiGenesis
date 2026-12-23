# Theme Entry Requirements Checklist: Theme recurrence respects the theme track's entry energy

**Purpose**: Validate the quality of the MG-3844 requirements (byte-identity, change listing, old packages, planted fault)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are the theme track and the theme sections defined precisely enough to recompute them? [Completeness, Spec §Key Entities, What already exists]
- [x] CHK002 - Is the section a note belongs to defined, including notes humanized slightly early? [Completeness, Spec §US1 scenario 1]
- [x] CHK003 - Are the goldens to be listed defined (which tests, which values)? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "only theme-track notes in the named sections changed" stated as a comparison that can be computed (same request, earlier route)? [Clarity, Spec §US1 scenario 3, FR-003]
- [x] CHK005 - Is the threshold boundary (energy equal to the minimum) specified? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is the scope of FR-001 clear about the opt-in theme reuse route, which copies notes rather than stating the theme? [Clarity, Spec §FR-001, Edge Cases]

## Requirement Consistency

- [x] CHK007 - Do FR-002 (statements unchanged) and the dropping rule in Clarifications agree? [Consistency, Spec §FR-002, Clarifications]
- [x] CHK008 - Is the MG-2964 check's declared exemption consistent with this change (kept, unused)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Are the counts measurable (0 notes below threshold, 1 of 1 planted, 100% listed)? [Measurability, Spec §SC-001..003]
- [x] CHK010 - Is the expected number of changed profiles tied to a computable rule? [Measurability, Spec §US2 scenario 1]

## Scenario Coverage

- [x] CHK011 - Is reproduction of a package written before the change specified, including its stated reason? [Coverage, Recovery, Spec §US2 scenario 2, FR-004]
- [x] CHK012 - Are recipes (explicit role specs) and AI-plan songs covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is it stated that stored songs are never re-composed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Is the CHART lock and Music folder boundary stated, and the reporting of a changed CHART-read metric? [Coverage, Spec §FR-007]
- [x] CHK015 - Is the new package key required to be written only when on, so existing package bytes stay the same? [Coverage, Spec §FR-004, Clarifications]

## Edge Case Coverage

- [x] CHK016 - Are zero-threshold theme tracks and arrangement-excluded sections covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the planted-fault behaviour (what is rejected, what is named) specified? [Exception Flow, Spec §US3]

## Dependencies & Assumptions

- [x] CHK018 - Is the predecessor MG-2964 and the default-song definition recorded? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
