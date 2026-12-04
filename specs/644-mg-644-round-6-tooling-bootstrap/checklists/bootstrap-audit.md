# Bootstrap Audit Checklist: MG-644 Round 6 tooling bootstrap

**Purpose**: Requirements-quality review (research-only domain set) before tasks and merge
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are requirements defined for both ledger states (pre-extend 643 records and extended 827 records)? [Completeness, Spec §US4, FR-006]
- [x] CHK002 - Does the spec state which plan revision is the byte-identity source for the Round 5 archive? [Completeness, Spec §Assumptions, FR-001]
- [x] CHK003 - Are the contents of the Round 6 active plan (header, rules, index, entries) enumerated? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the refusal conditions of `extend --round 6` listed exhaustively (second run, missing round5, manifest or plan mismatch)? [Completeness, Spec §US2, FR-004]
- [x] CHK005 - Are the proposal-only keys moved into notes named individually, with their order and format? [Completeness, Spec §FR-012, Clarifications]
- [x] CHK006 - Are the steps this feature does NOT perform (real extend, CLAUDE.md, evidence index regeneration) stated with their owner? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK007 - Is "byte-identical" defined with its newline-normalization rule for Windows checkouts? [Clarity, Spec §US1-1]
- [x] CHK008 - Is "maps every R6 id to exactly one MG id and back" expressed as a measurable bijection over a named range? [Clarity, Spec §US3-1, SC-003]
- [x] CHK009 - Is the sha256 freeze reference defined over a checkout-independent byte sequence? [Clarity, Spec §FR-013]
- [x] CHK010 - Are the Round 6 path rules (retired path, active-plan references, engineering output location) stated precisely enough to decide each reference? [Clarity, Spec §US4-4]
- [x] CHK011 - Are exit codes of the migration audit defined (0, 1, 2)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK012 - Do FR-012 (notes) and the Clarification Q1 answer agree (one line each, speckit_prompts kept)? [Consistency, Spec §FR-012]
- [x] CHK013 - Is the treatment of proposal-only notes in the owner review consistent between spec and plan Assumptions? [Consistency, Spec §FR-012, Plan §Assumptions]
- [x] CHK014 - Are the counts (643/184/827) consistent across spec, plan, data model and contract? [Consistency]
- [x] CHK015 - Do the offline/0 USD statements agree between Clarification Q3, FR-010 and the plan constraints? [Consistency, Spec §FR-010]

## Existence and Traceability

- [x] CHK016 - Does every named command (`ledger.py extend --round 6`, `--write-manifest`, `--check-manifest`, `round6_migration_check.py check`) exist or get created by this feature per the plan? [Existence, Plan §Design]
- [x] CHK017 - Does every named file (archive, active plan, ledger-append.json, id-map.json) exist or get created here? [Existence, Plan §Files]
- [x] CHK018 - Are the new ctests named (`governance.ledger_extend_round6`, `governance.round6_migration`) and the existing prefixes (`governance.`, `docs.`) stated? [Existence, Plan §Design 8]
- [x] CHK019 - Does each acceptance scenario map to an evidence file named in the plan? [Traceability, Plan §Evidence]
- [x] CHK020 - Is traceability to the ledger record (MG-644 / R6-001) and the proposal stated, with inventory.md rows declared not applicable (paper reasons none)? [Traceability, Spec §Input]

## Scenario and Edge Coverage

- [x] CHK021 - Are negative scenarios specified for every audit dimension (archive drift, entry drift, id map duplicate, sha mismatch, historical record change, retired path)? [Coverage, Spec §US1-4, US3-3, US4-3, US4-4, SC-005]
- [x] CHK022 - Is the unsupported-round behaviour specified with its exit code? [Edge Case, Spec §Edge Cases]
- [x] CHK023 - Is the fallback for older fixtures without the Round 5 archive specified? [Edge Case, Spec §Edge Cases]

## Constraints

- [x] CHK024 - Is "no product change beyond test registration" stated (no src/, C++ or CMake product change; Qt-free core untouched)? [Constraint, Spec §FR-010, Plan §Technical Context]
- [x] CHK025 - Is the `python -I`, standard-library-only rule stated for every tool? [Constraint, Spec §FR-010]

## Notes

- Review per preamble S4.1 before `/speckit-tasks`.
