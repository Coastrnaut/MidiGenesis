# Provider Requirements Checklist: Cached stable prompt prefix and opt-in batch route

**Purpose**: Review MG-1330 requirements before tasks and analyze
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-writing criterion met.

## Completeness

- [ ] CHK001 Is exactly what gets the cache mark specified (and what does not)? [Completeness, Spec §FR-002]
- [ ] CHK002 Are all batch refusal codes named with their conditions? [Completeness, Spec §US2]
- [ ] CHK003 Is the cap check's comparison (spent plus estimate against each non-zero limit) defined? [Completeness, Clarifications Q3]
- [ ] CHK004 Is the unknown-cost case defined? [Completeness, Spec §FR-006]

## Clarity

- [ ] CHK005 Is the cache option's default stated? [Clarity, Clarifications Q1]
- [ ] CHK006 Is it clear this id does not send on a batch endpoint? [Clarity, Clarifications Q2]
- [ ] CHK007 Is the order of the batch conditions stated? [Clarity, Contract]

## Consistency

- [ ] CHK008 Is byte and hash compatibility of option-off requests stated consistently? [Consistency, Spec §FR-003, §SC-002]
- [ ] CHK009 Are the no-silent-switch and offline-default rules kept? [Consistency, Spec §FR-007]

## Coverage

- [ ] CHK010 Is the local route's handling of the option defined? [Coverage, Spec §US1-4]
- [ ] CHK011 Are empty-prefix and unlimited-limit edges covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is the split of AC-2..AC-4 recorded with a reason? [Scope, Spec §Input]
