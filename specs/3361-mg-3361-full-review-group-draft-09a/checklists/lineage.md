# Take Lineage Requirements Checklist: MG-3361

**Purpose**: Review the requirements for take lineage before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/take-lineage.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Kind rules

- [ ] CHK001 Are the four kinds defined by observable inputs (attempt count, plan hash, seed, build), with no case left without a kind? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the comparison target of a replay and of a re-render stated (any earlier take vs the newest take)? [Clarity, Clarifications Q2]
- [ ] CHK003 Is "the same build" defined by named fields? [Clarity, Clarifications Q1]

## Regenerate

- [ ] CHK004 Are the preconditions, the refused option combinations, their code and exit, and "nothing saved" stated? [Completeness, Edge Cases, contract]
- [ ] CHK005 Is the default seed of a regenerate stated? [Clarity, Spec §FR-003]
- [ ] CHK006 Is "contacts no provider" stated with how it is observed (calls 0)? [Measurability, Spec §FR-003, US2]
- [ ] CHK007 Are the output files of a regenerate defined consistently with generate? [Consistency, Clarifications Q4]

## Approval and older flows

- [ ] CHK008 Is the approval rule per take stated, including what a regenerate does to it? [Clarity, Clarifications Q3, Edge Cases]
- [ ] CHK009 Is the start of takes for a flow made before this feature defined, including an unknown seed? [Edge Case, Clarifications Q5]

## Status and outputs

- [ ] CHK010 Are the status listing, the `--lineage` filter values and the refusal of another value defined? [Completeness, Spec §FR-004, contract]
- [ ] CHK011 Are the changed schemas, the MCP tools and the regenerated golden named? [Completeness, Spec §FR-006, contract]
- [ ] CHK012 Is MIDI byte identity stated for flows that never regenerate? [Completeness, Spec §FR-005]

## Scope

- [ ] CHK013 Is the AC-3 split stated with its reason and the work it needs? [Traceability, Assumptions, research.md R3]
- [ ] CHK014 Is the shared-file dependency on MG-3352 stated with an order? [Dependency, plan Design]

## Fixtures and planted faults

- [ ] CHK015 Are the fixtures precise (offline flow, seeds, attempts 3, local-model mock with counted calls)? [Measurability, Spec §US1, §US2]
- [ ] CHK016 Are the four planted faults named with the observable that catches each? [Measurability, plan Tests]
- [ ] CHK017 Is each source ask traced, and the size with its splits stated? [Traceability, AC table, plan Complexity]

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-002 covers first take (selection or fresh_draw) and every regenerate (replay or re_render).
- CHK002: Clarifications Q2, FR-002. CHK003: Q1. CHK004: Edge Cases now name the code, exit and `--resume`.
- CHK005: FR-003. CHK006: FR-003 now says `calls` is 0; US2 counts mock calls. CHK007: Q4.
- CHK008: Q3 and Edge Cases. CHK009: Q5 and Edge Cases. CHK010: FR-004 now lists values and the refusal.
- CHK011: FR-006, contract. CHK012: FR-005. CHK013: Assumptions, research R3. CHK014: plan Design.
- CHK015: US1, US2. CHK016: plan Tests. CHK017: AC table, plan Complexity.
