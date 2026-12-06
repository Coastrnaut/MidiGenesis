# Build Checklist: Album arc check command and order-profile catalogue

**Purpose**: Requirement-quality review of MG-702 before tasks (merge gate depth)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then scenarios, negative cases included (unknown profile, no album, Qt-free host)? [Completeness, Spec §US1-US3]
- [x] CHK002 - Are all fields of the scored result listed (profile, rule, observed order and score, orders, method, seed, distribution, best/worst, percentile)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the content of the catalogue specified (profiles, rules, percentile rule, limits, seed)? [Completeness, Spec §FR-007]
- [x] CHK004 - Are the freeze record fields and every governance failure condition specified? [Completeness, Spec §FR-008]
- [x] CHK005 - Are the boundary cases 0 tracks, 1 track, exactly 8 and 9 tracks specified? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 - Is the percentile formula stated exactly, including the direction (lower score is better) and ties? [Clarity, Spec §FR-003]
- [x] CHK007 - Are the "known best and worst orders" of the fixtures defined by construction with numeric expectations? [Clarity, Spec §SC-001]
- [x] CHK008 - Is "registered run" defined in a checkable way? [Clarity, Spec §Assumptions]
- [x] CHK009 - Is the meaning of `--album` defined, given a workspace holds one album? [Ambiguity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 - Is the no-profile behaviour consistent between Clarifications (explicit parameter, no default), FR-004 and the stored-profile scenario? [Consistency, Spec §FR-004]
- [x] CHK011 - Do plan Assumptions agree with the spec (stored profile informational only, fixture readings planned)? [Consistency, Plan §Assumptions]

## Error and Exit-Code Semantics

- [x] CHK012 - Are verdicts (`scored`, `no_profile_chosen`) placed in `result.outcome` with exit 0? [Consistency, Spec §FR-001, §FR-004]
- [x] CHK013 - Are only existing error codes used and is it stated that no new code or exit code is introduced? [Completeness, Spec §FR-005]

## Acceptance Criteria and Traceability

- [x] CHK014 - Does every acceptance scenario map to a named test (`cli.r6_studio_album_arc` or `governance.r6_order_profiles_frozen`)? [Traceability]
- [x] CHK015 - Are the evidence files and the exact ctest line named? [Traceability, Spec §FR-011]
- [x] CHK016 - Are all success criteria measurable with a number or a byte comparison? [Measurability, Spec §SC-001-SC-005]

## Constraints

- [x] CHK017 - Is offline-only behaviour (no provider, no network, no process launch) stated? [Non-Functional, Spec §FR-009]
- [x] CHK018 - Is it stated that mg_core is not changed or stays Qt-free and how the Qt-free host behaves? [Constraint, Spec §US2, Plan §Constitution]
- [x] CHK019 - Is it stated that the command writes nothing and puts no credentials or personal data in its output or evidence? [Gap]
- [x] CHK020 - Are the catalogue regeneration duties (command catalogue, action audit) stated? [Completeness, Spec §FR-010]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
