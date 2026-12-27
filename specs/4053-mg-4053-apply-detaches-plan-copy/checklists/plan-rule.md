# Plan-rule Checklist: A detached plan stays detached after a candidate is applied

**Purpose**: Review the quality of the requirements for one plan rule across every way of applying music (MG-4053)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/apply-rule.md](../contracts/apply-rule.md)

**Note**: `[x]` means the reviewer judged the requirement text to meet the criterion; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all four ways of applying music named (kept candidate, re-imported candidate, MIDI/MusicXML re-import, proposed score from the command line or MCP)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the outcome specified for each starting plan state (none, attached, detached) and for changed versus the same music? [Completeness, Spec §FR-002, Contract]
- [x] CHK003 - Is the presence or absence of the plan text in the new version's music stated for every case? [Completeness, Spec §FR-001, Data model]
- [x] CHK004 - Is the reason recorded on detach specified for each way, including the default when none is given? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK005 - Is what Undo brings back specified (music, plan, state, plan text) and what Redo brings back? [Completeness, Spec §FR-005]
- [x] CHK006 - Is the only way back to an attached plan (explicit attach) named in product terms? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK007 - Is "the same music" defined so that the same-music case is decidable? [Clarity, Spec §Edge Cases, Gap]
- [x] CHK008 - Is "the workbench says the plan is detached" defined by what the person reads (the reason, no proposals)? [Clarity, Spec §FR-003]
- [x] CHK009 - Is "a variant applied" tied to a concrete way of applying (proposed score committed from the command line or MCP)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 - Is the same-music rule consistent between the clarification, the edge case and FR-002? [Consistency, Spec §Clarifications, §Edge Cases]
- [x] CHK011 - Does the contract's case list match FR-002 and the data model's transitions without contradiction? [Consistency, Contract, Data model]
- [x] CHK012 - Is the reason rule (first reason kept on a detached version) consistent with "the reason each way gives today"? [Consistency, Spec §FR-003, Research R3]

## Acceptance Criteria Quality

- [x] CHK013 - Are SC-001..SC-004 countable without reading code (workbench reads, copies of plan text, cases of four, changed versions)? [Measurability, Spec §SC]
- [x] CHK014 - Is the planted fault named and tied to an acceptance test that must fail with it? [Acceptance, Spec §FR-008, Quickstart]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are old stored versions covered: unchanged bytes, same replayed notes, and the one named difference? [Coverage, Spec §FR-006, US3 AC2]
- [x] CHK016 - Are all differences this change makes named (same-music apply stays attached, mirror kept in old versions until the next one, packages of detached versions name no plan)? [Coverage, Research R3, Gap]
- [x] CHK017 - Are locked material and a stale base covered as refusals before anything is stored? [Coverage, Spec §FR-007, §Edge Cases]
- [x] CHK018 - Are a song without a plan and a plan imported with the score but never compiled covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Is the person's-way test described as going through the studio's own panels offscreen, with no provider and no network? [Non-functional, Spec §FR-008, Research R5]
- [x] CHK020 - Are the dependency (MG-320) and the "new songs only, no migration" assumption stated? [Dependency, Spec §Assumptions]

## Notes

- Reviewer-owned. `/speckit-implement` reads this checklist and does not change its markers.
