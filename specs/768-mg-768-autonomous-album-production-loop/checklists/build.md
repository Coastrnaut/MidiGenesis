# Build Requirements Quality Checklist: Autonomous album production loop

**Purpose**: Validate that the MG-768 requirements for the album loop and `studio auto album` are complete, clear and testable before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/auto-album.md](../contracts/auto-album.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are the album loop phases (per-track song loops, album checks, locate, repair, re-check, stop) each specified with inputs and recorded outputs? [Completeness, Spec §FR-002..FR-006]
- [x] CHK002 - Is every album check named with the predecessor feature that computes it, and is reimplementation excluded? [Completeness, Spec §FR-003]
- [x] CHK003 - Is every repair reason (`accepted`, `held_broken`, `lock`, `not_better`) defined in the spec, not only in the contract? [Completeness, Contract, Gap]
- [x] CHK004 - Do all three stories have Given/When/Then scenarios, including the rejected-repair and max-passes cases? [Coverage, Spec §US1-US3]

## Requirement Clarity

- [x] CHK005 - Is "the located track" defined for a seam fault (later track first, earlier if locked, else `lock`)? [Clarity, Spec §Edge Cases, §US2-2]
- [x] CHK006 - Is "constraint that held" defined by when the held set is fixed (after the first album check) and how it is compared? [Clarity, Spec §FR-004, §US2-4]
- [x] CHK007 - Is the budget split rule (equal shares, remainder to the last, recorded before the first track) stated with its fields? [Clarity, Spec §FR-005, §US1-3]
- [x] CHK008 - Is "byte-identical on rerun" defined by what is compared (result JSON and decision log) and how seeds derive per repair? [Clarity, Spec §FR-007, Plan §Design 5]

## Requirement Consistency

- [x] CHK009 - Do the outcome lists agree between spec FR-005, US3 and the contract (including `budget_evaluations`)? [Consistency]
- [x] CHK010 - Do the clarifications (order, palette call, provider, patience) agree with the FRs and plan defaults (passes 3, patience 1)? [Consistency, Spec §Clarifications]
- [x] CHK011 - Does the seam guard rule (seam metrics re-checked, never optimised) agree between Edge Cases and the plan's design? [Consistency, Spec §Edge Cases, Plan §Constraints]

## Error and Exit-Code Semantics

- [x] CHK012 - Does every CLI refusal map to an R6-061 class, with verdicts in `result.outcome` and exit 0? [Spec §FR-008, Contract]

## Edge Cases

- [x] CHK013 - Are the fewer-than-2-tracks case and the empty-album case (`no_tracks`) both specified? [Edge Case, Spec §Edge Cases, §FR-005]
- [x] CHK014 - Is the behaviour for a track whose own song loop is unsatisfied defined? [Edge Case, Spec §Edge Cases]

## Traceability

- [x] CHK015 - Does each story map to one named test and an evidence location? [Traceability, Spec §SC-004]

## Constraints

- [x] CHK016 - Are Qt-free placement, offline only, zero outbound connections, no promotion and no credentials stated? [Spec §FR-001, §FR-009, §FR-010]

## Dependencies and Assumptions

- [x] CHK017 - Are all predecessors named, and is the wait for MG-703, MG-746, MG-759, MG-765 and MG-767 stated? [Dependency, Spec §Assumptions, Plan §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

- Review 2026-12-06: CHK003 needed the four repair reasons defined in FR-004 (`not_better` and `lock` were contract-only); CHK008 needed the repair seed derivation and no wall clock in FR-007; CHK013 needed the empty-album `no_tracks` edge case. All 17 items met after those fixes.
