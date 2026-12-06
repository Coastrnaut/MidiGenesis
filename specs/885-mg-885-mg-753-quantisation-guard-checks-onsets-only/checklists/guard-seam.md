# Requirements Quality Checklist: quantisation guard and seam deviation 2 (MG-885)

**Purpose**: Unit tests for the requirements of the onset-only guard, version 1 identity and seam deviation 2
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the version 2 on-grid rule stated with both grids, the snap window size and its inclusiveness? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the tie rule of the snap helper stated? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are all fields of the deviation 2 entry listed? [Completeness, Spec §FR-008]
- [ ] CHK004 - Is the owner approval text for deviation 2 specified, including that it names MG-885? [Completeness, Spec §FR-008]
- [ ] CHK005 - Is the update of the MG-756 red-team disposition B2 required? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK006 - Is the exact guard record value and where it appears (realised, chord-map, seam report) specified? [Clarity, Spec §FR-005, §FR-007]
- [ ] CHK007 - Is "version 1 results stay byte-identical" defined as no new field and same bytes for default options? [Clarity, Spec §FR-005, US3]
- [ ] CHK008 - Is it explicit that note ends never count under version 2, however far off the grid? [Clarity, Spec §FR-003, Edge Cases]

## Requirement Consistency

- [ ] CHK009 - Is the seam report's `cadence_theory` "v1" consistent with the version 2 guard (guard only, cadence rules v1)? [Consistency, Spec §Assumptions, Clarifications]
- [ ] CHK010 - Do the spec's snap rule and contracts/theory-definitions-v2.md `pre/1` agree (PPQ/16, PPQ/4 first on tie)? [Consistency, Spec §Context]
- [ ] CHK011 - Is the self-test count (53) consistent between FR-009, SC-004 and the plan? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 - Are SC-001..SC-004 each measurable by a named test? [Measurability, Spec §SC]
- [ ] CHK013 - Is the planted off-grid fixture's distance specified beyond the snap window? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are the snap-window boundary cases (inside, exactly at PPQ/16, beyond) covered by scenarios? [Coverage, Spec §US1, §US2]
- [ ] CHK015 - Is the refusal case (deviation 2 without owner approval) a stated scenario? [Coverage, Spec §US4]
- [ ] CHK016 - Are PPQ values not divisible by 16/4/6 addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 - Is the Qt-free, offline, deterministic constraint stated? [Non-Functional, Spec §FR-010]
- [ ] CHK018 - Is the reason metric_seam.cpp changes (inside the approved deviation scope) documented, with no other seam change? [Assumption, Spec §Assumptions]
- [ ] CHK019 - Is the dependency on MG-877 reusing the snap helper documented? [Dependency, Spec §FR-004]
- [ ] CHK020 - Are the evidence logs named? [Traceability, Spec §Assumptions]
- [ ] CHK021 - Are privacy, no-resend and no-silent-switch rules stated or declared not applicable? [Non-Functional, Spec §Assumptions]
