# Library Requirements Quality Checklist: MG-2214 Library facts per location

**Purpose**: Review the requirements for per-location library facts before tasks and implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all facts kept per location listed by name (path, head sequence, versions, branches, last commit, interrupted, reason)? [Completeness, Spec §FR-001]
- [x] CHK002 Is the condition for keeping per-location facts (two or more distinct paths) stated? [Completeness, Spec §FR-001]
- [x] CHK003 Are both outputs that show the facts (list text and JSON) named? [Completeness, Spec §FR-003]
- [x] CHK004 Is the fact that last-opened stays per identity stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 Is the text shown for each location defined exactly (line format, interrupted suffix)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "optional field" defined as written only when non-empty, under one named key? [Clarity, Spec §Assumptions]
- [x] CHK007 Is the order of location records defined so output is deterministic? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 Is FR-005 (summary facts from the newest copy unchanged) consistent with FR-001 (per-location facts added)? [Consistency, Spec §FR-005]
- [x] CHK009 Does the schema-name decision (unchanged /1) agree with the compatibility requirement FR-004? [Consistency, Spec §Assumptions]
- [x] CHK010 Is the "never choose a copy" rule (FR-006) consistent with showing per-location facts? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..SC-003 countable (locations kept, byte differences, planted fault)? [Measurability, Spec §SC-001]
- [x] CHK012 Does the older-file acceptance name a fixture written by the earlier code, independent of the new writer? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [x] CHK013 Are the lifecycle transitions covered: ambiguous to ok, missing keeps last known, resolve clears? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is the same path sighted twice covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is a damaged per-location field in a file covered with its error? [Edge Case, Spec §Clarifications]
- [x] CHK016 Are single-location rebuilds required to write no new field? [Coverage, Spec §US2]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 Is it stated that no song content, only paths and counts, is kept (privacy)? [Non-Functional, Plan §Constitution Check]
- [x] CHK018 Is the dependency on MG-334's library and contract named, with that folder left unedited? [Dependency, Contract]
