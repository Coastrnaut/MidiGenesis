# Library Requirements Quality Checklist: MG-2214 Library facts per location

**Purpose**: Review the requirements for per-location library facts before tasks and implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all facts kept per location listed by name (path, head sequence, versions, branches, last commit, interrupted, reason)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the condition for keeping per-location facts (two or more distinct paths) stated? [Completeness, Spec §FR-001]
- [ ] CHK003 Are both outputs that show the facts (list text and JSON) named? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the fact that last-opened stays per identity stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 Is the text shown for each location defined exactly (line format, interrupted suffix)? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "optional field" defined as written only when non-empty, under one named key? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is the order of location records defined so output is deterministic? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 Is FR-005 (summary facts from the newest copy unchanged) consistent with FR-001 (per-location facts added)? [Consistency, Spec §FR-005]
- [ ] CHK009 Does the schema-name decision (unchanged /1) agree with the compatibility requirement FR-004? [Consistency, Spec §Assumptions]
- [ ] CHK010 Is the "never choose a copy" rule (FR-006) consistent with showing per-location facts? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-003 countable (locations kept, byte differences, planted fault)? [Measurability, Spec §SC-001]
- [ ] CHK012 Does the older-file acceptance name a fixture written by the earlier code, independent of the new writer? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are the lifecycle transitions covered: ambiguous to ok, missing keeps last known, resolve clears? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is the same path sighted twice covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is a damaged per-location field in a file covered with its error? [Edge Case, Spec §Clarifications]
- [ ] CHK016 Are single-location rebuilds required to write no new field? [Coverage, Spec §US2]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 Is it stated that no song content, only paths and counts, is kept (privacy)? [Non-Functional, Plan §Constitution Check]
- [ ] CHK018 Is the dependency on MG-334's library and contract named, with that folder left unedited? [Dependency, Contract]
