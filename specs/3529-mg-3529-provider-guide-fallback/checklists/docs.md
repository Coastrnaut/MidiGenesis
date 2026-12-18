# Documentation Requirements Checklist: Provider guide says that no switch is silent (MG-3529)

**Purpose**: Unit tests for the requirements of a documentation-only change
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that the work is done. Reviewed by the
feature agent on 2026-12-18 under the lead's standing rule (checklists reviewed before analyze).

## Requirement Completeness

- [x] CHK001 Are both rules of AC-1 (announced fallback, no automatic switch) each covered by a requirement? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Is the "names the code or test" half of AC-1 covered with a named file, symbol and test for each rule? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK003 Is the ledger's scope (an automatic change to a local model) covered by a requirement? [Completeness, Spec §FR-005]
- [x] CHK004 Is the target location of the statements named (which guide, which section)? [Completeness, Spec §Clarifications, Plan §Summary]

## Requirement Clarity

- [x] CHK005 Is "remote provider" disambiguated (remote and local both covered)? [Clarity, Spec §Clarifications Q1, §FR-002]
- [x] CHK006 Is the test reference form defined (`<file>::<function>`, with the runner CTest named)? [Clarity, Spec §Clarifications Q2]
- [x] CHK007 Is the refusal code that the switch row names given exactly? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 Are the spec's rules consistent with the constitution's Principle III wording (announced fallback, only the person switches with consent)? [Consistency, Plan §Constitution Check]
- [x] CHK009 Do the edge cases (person's own switch, pause choices, next key-file account) avoid contradicting FR-002? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 Is each success criterion countable (2 of 2 rules, 2 rows, 0 findings, 0 sentences)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 Are the checks that prove the criteria named? [Measurability, Plan §Technical Context, Quickstart]

## Scope, Dependencies and Assumptions

- [x] CHK012 Is the no-code boundary stated? [Scope, Spec §FR-006]
- [x] CHK013 Is the docs-count cap addressed (no new file)? [Assumption, Spec §Assumptions, Plan §Constitution Check]
- [x] CHK014 Is the dependency on the existing guide fact check (rather than a new check) stated? [Dependency, Spec §Assumptions]

## Notes

- 14/14 items reviewed and met; no spec change was needed.
