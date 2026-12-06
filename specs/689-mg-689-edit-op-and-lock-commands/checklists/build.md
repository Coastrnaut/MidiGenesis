# Build Requirements Quality Checklist: Edit-op and lock commands

**Purpose**: Merge-gate review of how the MG-689 requirements are written (completeness, clarity, consistency, exit-code semantics, traceability, constraints)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/studio-edit.md](../contracts/studio-edit.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 Does every command (edit apply, lock add, lock remove, lock list) have at least one Given/When/Then acceptance scenario? [Completeness, Spec §US1-US2]
- [x] CHK002 Are negative scenarios written for each failure line of the input (op outside its target, locked unit changed, stale edit committed)? [Completeness, Spec §US1 sc.2-4]
- [x] CHK003 Is every op type (add, remove, modify, move, quantize, transpose) defined with its fields and bounds? [Completeness, Data model §Op file]
- [x] CHK004 Is every lock kind (track, section, bar region, note, chord) defined for add and remove with its options? [Completeness, Contract §lock add|remove]
- [x] CHK005 Is the result content of each command specified (changed ids, revision, hashes, lock list fields)? [Completeness, Contract]
- [x] CHK006 Are file-level failures (missing, unreadable, over 1 MiB, not JSON, empty, over 512 ops) specified? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK007 Is "changes only its target notes" defined measurably (diff of head and new version by note id)? [Clarity, Spec §SC-001]
- [x] CHK008 Is "modified note" defined (any field differs)? [Clarity, Spec §FR-005]
- [x] CHK009 Is "the studio edit path" named precisely enough to compare versions (same edits, one gesture, the person, same label)? [Clarity, Spec §FR-006, Plan §Assumptions]
- [x] CHK010 Is the order and atomicity of several ops in one file stated? [Clarity, Spec §Edge Cases]
- [x] CHK011 Are the success criteria measurable (counts, 100% targets, named fixtures)? [Measurability, Spec §SC-001-SC-004]

## Requirement Consistency

- [x] CHK012 Do the clarification answers (host, dry run, op format, 512 bound, offline) agree with FR-002, FR-010 and FR-012? [Consistency, Spec §Clarifications]
- [x] CHK013 Do the plan Assumptions (who may lock, studio edit path, region scope, flag name) agree with the spec? [Consistency, Plan §Assumptions]
- [x] CHK014 Does the contract's error table agree with the spec's codes and exits for every case? [Consistency, Contract §Errors]
- [x] CHK015 Is the lock-removal override rule stated the same way in spec, plan and contract? [Consistency, Spec §FR-008]

## Error and Exit-Code Semantics

- [x] CHK016 Does every error use an exit code of the R6-061 table and no new exit number? [Spec §FR-011]
- [x] CHK017 Is the parse-vs-validation split (4 vs 5) for op files stated? [Clarity, Contract §Errors]
- [x] CHK018 Is it stated that no command reports a verdict (`result.outcome` unused)? [Spec §FR-011]
- [x] CHK019 Is the dry-run exit code required to equal the real run's? [Spec §FR-010]

## Traceability

- [x] CHK020 Does every acceptance scenario map to a named test (`core.r6_studio_edit_ops`, `core.r6_studio_locks`, `cli.r6_studio_edit`)? [Traceability, Plan §Test mapping]
- [x] CHK021 Is the evidence location and content named (`.autonomy/evidence/MG-689/`, the cli transcript)? [Traceability, Plan §Test mapping]
- [x] CHK022 Is the op-file schema location named and tied to the command's own validation? [Traceability, Spec §FR-002, Plan §Design]

## Constraints

- [x] CHK023 Is the Qt-free command logic constraint stated? [Constraint, Plan §Constraints]
- [x] CHK024 Is offline-only (no provider, no network, 0 USD) stated? [Constraint, Spec §FR-012]
- [x] CHK025 Is privacy of outputs specified (file name only, no paths, no credentials)? [Constraint, Spec §FR-012, Contract]
- [x] CHK026 Is "refusals write nothing" stated as a requirement rather than only in scenarios? [Constraint, Spec §FR-013]

## Notes

- Items are evaluated in the checklist review (preamble S4.1) before /speckit-tasks.
