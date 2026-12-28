# Lock Requirements Quality Checklist: MG-4688

**Purpose**: Unit tests for the requirements of MG-4688 (restore, undo and redo over locked material)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Outside review 2026-12-25: all items judged against spec, plan and contracts and met after the stale undo and redo
histories were written step by step (CHK014). CHK017: both owner decisions stay open, recorded with their defaults.

## Requirement Completeness

- [x] CHK001 - Are restore, undo and redo each covered by their own requirement and scenario? [Completeness, Spec §FR-001..FR-003]
- [x] CHK002 - Is "locked material" defined for every lock kind (note, chord, track, section)? [Completeness, Spec §Key Entities]
- [x] CHK003 - Is the state of the undo and redo stacks after a refusal specified? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK004 - Is the deletion of locked material (going back to a version without it) covered? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "change locked material" defined by a single test that distinguishes lock-mark changes from content changes? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "the person without the override" defined so studio, CLI and agent callers each map to one rule? [Clarity, Contract]
- [x] CHK007 - Is the refusal message content specified and marked as owner wording? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Is the conflict with MG-1226 FR-007 stated, resolved and named as a supersession with the test lines that change? [Consistency, Spec §Background, §Clarifications]
- [x] CHK009 - Is the requirement consistent with MG-391's clarification on lock bypass? [Consistency, Spec §Background]
- [x] CHK010 - Is the MG-3561 heard-as-before exclusion kept consistently in spec, plan and contract? [Consistency, Spec §Clarifications]
- [x] CHK011 - Is the MG-3938 listening-aids allowance kept for going back? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 - Does every FR carry a Given/When/Then and a planted fault naming the test that turns red? [Measurability, Spec §FR-001..FR-007]
- [x] CHK013 - Is "song unchanged" measurable (head token and version count)? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are the stale undo and stale redo histories described step by step so a test can build them? [Coverage, Spec §US2]
- [x] CHK015 - Is the recovery path (unlock first, then go back) specified? [Coverage, Spec §US1 scenario 2]
- [x] CHK016 - Is the precedence of earlier refusals (stale, not_permitted, lock_override_required) over the new one stated? [Edge Case, Spec §Edge Cases]

## Dependencies, Assumptions and Open Decisions

- [x] CHK017 - Are both open owner decisions (override path, heard-as-before) recorded with the chosen default? [Assumption, Spec §Clarifications]
- [x] CHK018 - Is the scope limited to the workspace service, with classic songs stated as unchanged? [Scope, Spec §Edge Cases]

## Recovery and Non-Functional

- [x] CHK019 - Is the person's way forward after a refused undo (no stack change, restore another version) specified so they are never stuck? [Recovery, Spec §Clarifications]
- [x] CHK020 - Is the effect on existing gate tests (the random restore to the empty first version) stated as an intended change? [Dependency, Spec §Background]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
- Ticked by hand on 2026-12-28 from the outside reader's report: C:/GIT/MidiGenesis-tmp/closeout/converge-lostwork-g14.md, "Third reading", (2).
