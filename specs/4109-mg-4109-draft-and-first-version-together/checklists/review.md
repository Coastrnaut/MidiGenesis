# Review Checklist: A refused suggestion leaves no draft branch behind (MG-4109)

**Purpose**: Requirements-quality review before implement (atomic write, refusals, store failure, second reader, old leftovers, doors)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Atomic write

- [x] CHK001 Is "one step stored whole or not at all" defined with the exact parts it covers (branch, its record, the version)? [Clarity, Spec §FR-001, Data model]
  - met: FR-001 names branch, its "branch created" record and the version; data-model table lists the three writes.
- [x] CHK002 Are the states any reader may see listed explicitly (before / after, never in between)? [Completeness, Spec §FR-004, Data model]
  - met: FR-004 and data-model "States seen by any reader: before or after".

## Refusals and failures

- [x] CHK003 Are the refusal kinds that must leave nothing named (lock change, locked music, no change, stale base)? [Completeness, Spec §FR-002]
  - met: FR-002 lists lock change, locked music, no change, stale base and storage failure.
- [x] CHK004 Is the error the caller sees for the same-named lock move stated? [Clarity, Spec §US1, §Clarifications]
  - met: US1 scenario 1 names ws.service.not_permitted; Clarifications Q2.
- [x] CHK005 Is the storage failure outcome defined, including "nothing reported as saved"? [Completeness, Spec §FR-002, §US2]
  - met: FR-002 "the caller MUST get the error, never a saved candidate"; US2.
- [x] CHK006 Is the uncertain outcome (store wrote but reports failure) addressed? [Edge Case, Spec §Edge Cases]
  - met: Edge Cases third bullet (reported as not saved; a branch only with its version).
- [x] CHK007 Are "the same numbers" measurable (branches and history records counted)? [Measurability, Spec §SC-001, §SC-002]
  - met: SC-001/SC-002 count branches and records (fixed now: SC-002 also names the planted old order).

## Second reader and leftovers

- [x] CHK008 Is "a second program" defined so a test can stand in for it? [Clarity, Spec §Clarifications]
  - met: Clarifications Q1 (a second independent opening of the song file).
- [x] CHK009 Are old empty drafts' outcomes stated (listed, readable, reused, never deleted)? [Completeness, Spec §FR-005, §US4]
  - met: FR-005 and US4 scenario 1.
- [x] CHK010 Is it stated that the early checks stay unchanged (no new or removed refusal)? [Consistency, Spec §Assumptions, §Clarifications]
  - met: Assumptions first bullet and Clarifications Q2.

## Doors and dependencies

- [x] CHK011 Are all doors that store a suggestion named? [Coverage, Spec §FR-003, Plan §Doors]
  - met: FR-003 lists the doors; plan Doors names each call site.
- [x] CHK012 Does each success criterion name a planted fault or a count that the old order fails? [Measurability, Spec §SC-001, Plan §Research R2]
  - met after the fix: SC-001..SC-003 name the planted old order, SC-004 a planted removal.
- [x] CHK013 Is the shared-file dependency with the other agent's approval work recorded? [Dependency, Spec §Assumptions, Plan §Summary]
  - met: Assumptions last bullet; plan Summary (a907 owns the approval part of the service file).

## Notes

- Items are judged one by one below after generation.
