# Build Checklist: CLI-GUI service-seam parity map, golden tests and repeat identity

**Purpose**: Requirement-quality review of MG-732 before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Map completeness and rules

- [x] CHK001 - Is the set of items the map must cover defined exactly (which IA kinds, which command list)? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 - Are the entry kinds and the fields each kind requires specified? [Completeness, Spec §Clarifications, §Key Entities]
- [x] CHK003 - Are the exemption classes enumerated, each with a reason? [Completeness, Spec §Clarifications, §Key Entities]
- [x] CHK004 - Is "stale" defined in checkable terms? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the static-scan rule (what counts as "calls") stated, including chains through a helper? [Clarity, Spec §Clarifications, §Edge Cases]

## Honesty about divergence

- [x] CHK006 - Is it required that divergent pairs are recorded with reasons and never counted as parity? [Completeness, Spec §FR-008, §Edge Cases]
- [x] CHK007 - Is the relation to the studio action audit's coverage map (which may disagree) stated? [Consistency, Spec §Clarifications, §Assumptions]
- [x] CHK008 - Is it stated that the checks are verification checks, never claim support? [Completeness, Spec §FR-007]

## Golden and repeat identity

- [x] CHK009 - Is "the direct call of the entry point" defined? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is it defined what is compared for writers, readers and exports? [Clarity, Spec §Edge Cases, §Clarifications]
- [x] CHK011 - Are the fixed clock and seed values of repeat runs stated? [Clarity, Spec §Clarifications]
- [x] CHK012 - Is the dry-run vs committed comparison defined for writing commands? [Completeness, Spec §FR-006, §US3]
- [x] CHK013 - Is the behaviour when a golden-marked command has no case defined? [Edge Case, Spec §US2]

## Tests, evidence, constraints

- [x] CHK014 - Are all four test names and the ctest line stated exactly? [Traceability, Spec §SC-005]
- [x] CHK015 - Are evidence logs named (report and transcripts)? [Traceability, Spec §SC-005]
- [x] CHK016 - Is the behaviour without midigenesis_ws (Qt-free core build) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is GUI automation explicitly out of scope and offline operation stated? [Scope, Spec §Assumptions]
- [x] CHK018 - Are success criteria measurable (counts, 100% rates)? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
