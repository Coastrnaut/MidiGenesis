# Review Checklist: A refused suggestion leaves no draft branch behind (MG-4109)

**Purpose**: Requirements-quality review before implement (atomic write, refusals, store failure, second reader, old leftovers, doors)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Atomic write

- [ ] CHK001 Is "one step stored whole or not at all" defined with the exact parts it covers (branch, its record, the version)? [Clarity, Spec §FR-001, Data model]
- [ ] CHK002 Are the states any reader may see listed explicitly (before / after, never in between)? [Completeness, Spec §FR-004, Data model]

## Refusals and failures

- [ ] CHK003 Are the refusal kinds that must leave nothing named (lock change, locked music, no change, stale base)? [Completeness, Spec §FR-002]
- [ ] CHK004 Is the error the caller sees for the same-named lock move stated? [Clarity, Spec §US1, §Clarifications]
- [ ] CHK005 Is the storage failure outcome defined, including "nothing reported as saved"? [Completeness, Spec §FR-002, §US2]
- [ ] CHK006 Is the uncertain outcome (store wrote but reports failure) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK007 Are "the same numbers" measurable (branches and history records counted)? [Measurability, Spec §SC-001, §SC-002]

## Second reader and leftovers

- [ ] CHK008 Is "a second program" defined so a test can stand in for it? [Clarity, Spec §Clarifications]
- [ ] CHK009 Are old empty drafts' outcomes stated (listed, readable, reused, never deleted)? [Completeness, Spec §FR-005, §US4]
- [ ] CHK010 Is it stated that the early checks stay unchanged (no new or removed refusal)? [Consistency, Spec §Assumptions, §Clarifications]

## Doors and dependencies

- [ ] CHK011 Are all doors that store a suggestion named? [Coverage, Spec §FR-003, Plan §Doors]
- [ ] CHK012 Does each success criterion name a planted fault or a count that the old order fails? [Measurability, Spec §SC-001, Plan §Research R2]
- [ ] CHK013 Is the shared-file dependency with the other agent's approval work recorded? [Dependency, Spec §Assumptions, Plan §Summary]

## Notes

- Items are judged one by one below after generation.
