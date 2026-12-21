# Test-Safety Checklist: MG-1200 slowest default-tier tests

**Purpose**: Unit tests for the requirements on coverage preservation, the census shards, the catalog shell path, name maps, planted failures and unchanged timeouts/retries
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Are the unchanged elements listed per test (songs and seeds; examples and counts; assertion messages)? [Completeness, Spec §FR-009, FR-012, FR-015]
- [x] CHK003 - Is a unique work folder required for every census shard? [Completeness, Spec §FR-009, Edge Cases]
- [x] CHK004 - Is the old-to-new map required in the same commit as each split, with its location named? [Completeness, Spec §FR-013, Clarifications]
- [x] CHK005 - Are the planted failures listed per assertion family, with how they are produced and recorded? [Completeness, Spec §FR-014, US4]

## Requirement Clarity

- [x] CHK006 - Is the rule that decides which catalog examples keep the shell path stated as a testable criterion? [Clarity, Spec §FR-010]

## Requirement Consistency

- [x] CHK010 - Is the removed journal scope named in one place, with the commit, the check that nothing runs it, and no requirement left that depends on it? [Consistency, Spec §Scope amendment 2026-12-21]
- [x] CHK011 - Does SC-007's list of added names match the registered census and runCommand tests? [Consistency, Spec §SC-007]
- [x] CHK012 - Is the exclusion of the helper-exe swap (#2(c)) consistent across the user story, requirements and plan? [Consistency, Spec §US2, FR-009]

## Acceptance Criteria Quality

- [x] CHK013 - Are the time targets stated as upper bounds with a recorded source, and is the miss stated with its numbers? [Measurability, Spec §SC-002]
- [x] CHK014 - Is "100% of old cases run" defined as countable totals (24 songs, all examples, summed counts)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK016 - Is a failed template copy required to fail visibly? [Exception Flow, Spec §Edge Cases]
- [x] CHK017 - Are concurrent key-ring examples in the catalog pool kept apart? [Coverage, Spec §FR-011]
- [x] CHK018 - Is the per-shard census sensitivity check covered, including the case of a shard without a partial state? [Edge Case, Spec §US2, Edge Cases]

## Non-Functional and Constraints

- [x] CHK019 - Are timeouts, assertion sleeps, retries, fixture content and Windows outputs required to stay unchanged? [Constraint, Spec §FR-015]
- [x] CHK020 - Is the rule that tests stop only the child processes they started (own recorded ids) stated? [Constraint, Spec §FR-015]
- [x] CHK021 - Is the 4-helper-process limit reflected in the pool size? [Constraint, Spec §FR-011]

## Dependencies and Assumptions

- [x] CHK022 - Are the order after MG-1197, the overlap with MG-1198's files and the re-rank before starting stated? [Dependency, Spec §Assumptions]
- [x] CHK023 - Is the out-of-scope list (rows #6-#9, the journal family) explicit? [Scope, Spec §FR-016]

## Build engineer review (2026-12-10)

- [x] CHK027 - Is runCommand's thread safety stated as a requirement (no process-wide state, cwd and environment at child creation) with a named multi-thread test and unchanged outputs for existing callers? [Completeness, Spec §FR-017, FR-018]
- [x] CHK028 - Is the merge order with MG-1198 stated? [Dependency, Spec §Assumptions]

## Removed with the journal family (scope amendment 2026-12-21; not reviewed again, so no checkbox)

- CHK002 - Is the fixture's output (template, labels, reference root, KPT-005 verdict) specified? [Completeness, Spec §FR-001, FR-002, Key Entities]
- CHK007 - Is the 8-shard acceptance condition (repetitions, job count, load) and the 4-shard fallback stated precisely? [Clarity, Spec §FR-005]
- CHK008 - Is the shard-to-name assignment for 8 shards and for the fallback unambiguous? [Clarity, Spec §FR-004, FR-006, contract]
- CHK009 - Is KPT-005's placement (once in the fixture, verdict read by every shard) unambiguous? [Clarity, Spec §FR-002, Clarifications]
- CHK015 - Is the failed-setup path (dependents Not Run, gate fails) required and to be proven? [Exception Flow, Spec §US1]
- CHK024 - Is the KPT-005 failure placed in the setup test (dependents Not Run) with shards only reading the verdict? [Clarity, Spec §FR-002, US1]
- CHK025 - Is exactly one serial shard required, with its point set, its time bound (~170 s) and the split rule (two of ~85 s) stated? [Clarity, Spec §FR-004, FR-006, SC-008]
- CHK026 - Is the template-copy proof defined (freeze manifest hash, HEAD, kept modification times, refused absolute .git paths) with a replanting fallback? [Completeness, Spec §FR-003, Edge Cases]

## Notes

- Re-reviewed 2026-12-21 after the scope amendment, against spec.md, tasks.md and the evidence. CHK001, 003, 010, 011, 013,
  014, 016 and 023 were reworded to the remaining scope. CHK005: the four census mutations and the catalog mutation are
  named in User Story 4 and recorded in evidence/planted.md. CHK006: FR-010 now says what was built (lead decision of
  2026-12-11). CHK013: SC-002 states the bounds, their source and both misses.

- Evaluated by the lead's reviewer agent after generation; `/speckit-implement` reads the markers but does not change them.
