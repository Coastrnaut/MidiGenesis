# Requirements Quality Checklist: Factory re-proof (MG-3680)

**Purpose**: Unit tests for the MG-3680 requirements (spec, plan, contract) before tasks and implementation
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Determinism and no model call

- [x] CHK001 - Is it stated that the re-proof makes no model call, network connection or child process? [Completeness, Spec §FR-004]
- [x] CHK002 - Is it stated that the post computation is shared with the post-step rather than copied? [Consistency, Spec §FR-012, Plan R1]
- [x] CHK003 - Is every post-step input that changes the record (dialect, kind, parent attempt, rule set, owner order, credit text, catalogues, parent chart, binding, coverage, pins) named as recorded or supplied by the plan? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK004 - Is the assumption that the post record holds no time- or host-dependent field documented? [Assumption, Spec §Assumptions]

## Comparison rule

- [x] CHK005 - Is the 1e-12 tolerance defined with its scaling for large values? [Clarity, Spec §FR-005]
- [x] CHK006 - Is it unambiguous which values are scores and which are decisions (text, booleans, empty values, key sets, list lengths)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the treatment of catalogue inputs whose keys embed a path defined? [Clarity, Spec §FR-005]
- [x] CHK008 - Is the shape of a recorded difference (path, kind, both values) and any limit on their number specified? [Completeness, Spec §FR-005]
- [x] CHK009 - Are integer-versus-float and type-change cases addressed? [Edge Case, Spec §Edge Cases]

## Build identity

- [x] CHK010 - Are the made, scored and re-proving builds defined for both item kinds, with a stated value for an unknown binary hash? [Completeness, Spec §FR-007, Clarifications]
- [x] CHK011 - Is the build-split rule (made id differs from scored id) defined for steps and for songs? [Clarity, Spec §FR-008]
- [x] CHK012 - Is it stated what clears a build-split quarantine, or that it is out of scope? [Gap, Clarifications]

## Purpose preservation

- [x] CHK013 - Is it stated where each item's purpose comes from and that the re-proof never changes or upgrades it? [Completeness, Spec §FR-009]
- [x] CHK014 - Is the "smoke never becomes study data" rule covered by the no-change requirement and a measurable outcome? [Coverage, Spec §FR-009, §SC-005]

## Quarantine codes

- [x] CHK015 - Does every quarantine case have its own named code, consistent between spec and data model? [Consistency, Spec §FR-002..§FR-008, Data model]
- [x] CHK016 - Is the precedence defined when an input mismatch or record problem prevents the re-run? [Clarity, Spec §US2 scenario 4]
- [x] CHK017 - Are missing or unreadable item files handled without stopping other items? [Exception Flow, Spec §FR-010a]
- [x] CHK018 - Is a step without a fresh verdict defined (quarantined, not passed)? [Coverage, Spec §FR-006]

## Report durability

- [x] CHK019 - Is the report write-once, atomic, and refused into an existing folder or a song folder? [Completeness, Spec §FR-010, §FR-010a]
- [x] CHK020 - Are exit codes defined for all outcomes and consistent between spec and contract? [Consistency, Spec §FR-011, Contract]
- [x] CHK021 - Is it measurable that song folders are unchanged after a re-proof? [Measurability, Spec §SC-003]
- [x] CHK022 - Are plan size limits and holdout-path handling specified? [Edge Case, Spec §FR-010a, §Edge Cases]

## Fixtures

- [x] CHK023 - Is it stated that tests use dev and synthetic fixtures only, with a planted case per quarantine code? [Completeness, Spec §FR-013, §SC-002]
- [x] CHK024 - Is the 1e-15 near-match case specified as a pass? [Measurability, Spec §SC-002]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
