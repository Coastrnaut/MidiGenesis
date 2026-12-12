# Research Record Checklist: RP-239 (children RP-331, RP-332)

**Purpose**: Unit tests for the requirements of this research record: evidence, traceability to the child items,
owner questions, the rules file and the safety rules.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality item met. It does not mean the analysis is done.
Per the analysis brief, the record's agent reviews these items before analyze and fixes the spec or plan for any item not met.

## Requirement Completeness

- [x] CHK001 Does the spec define the outcome file's columns and require one line per findings row with the same key? [Completeness, Spec §FR-001]
- [x] CHK002 Are the evidence needs for each of the four outcomes stated separately? [Completeness, Spec §FR-003..FR-006]
- [x] CHK003 Does the spec require the three analysis parts the parent ledger entry names (matched design, contrary literature, owner question)? [Completeness, Spec §FR-007]
- [x] CHK004 Does the spec require the RP-332 parts (gatekeeping per role profile, per-role budget split) to be answered from the code, with any measured rate marked as needing a run? [Completeness, Spec §FR-012]
- [x] CHK005 Does the spec require a proposed ledger status for each child, checked against its acceptance line, without editing ledger.json? [Completeness, Spec §FR-013]
- [x] CHK006 Are the rules file's format limits (rule count, Why/From, checklist and prompt sections, size) stated? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK007 Is "budget-matched" defined in terms the design can hold fixed (calls, output tokens, tool turns, model, briefs)? [Clarity, Plan research.md R6]
- [x] CHK008 Is it clear which rows belong to RP-331, which to RP-332 and which row was dropped by the split? [Clarity, Spec scope note, FR-013]
- [x] CHK009 Is it clear that a local Qwen arm, though 0 USD, is an owner question here? [Clarity, Spec Clarifications]

## Requirement Consistency

- [x] CHK010 Is the outcome file path the same in the spec, the plan, the data model and the quickstart? [Consistency]
- [x] CHK011 Do the clarifications and the edge cases agree on how duplicates and Codex "is it a product ask?" rows are answered? [Consistency, Spec §Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 Can every success criterion be checked by counting lines or bytes, with no judgement call? [Measurability, Spec §SC-001..SC-006]
- [x] CHK013 Does each proposed ask require an offline acceptance test that needs no paid call? [Measurability, Spec §FR-004, User Story 2]

## Scenario and Edge Case Coverage

- [x] CHK014 Is the case "no recorded run exists for the comparison" addressed, so rows are not closed on absent evidence? [Coverage, Spec §Assumptions]
- [x] CHK015 Is the case of a reopen_if event that cannot happen in the product addressed? [Edge Case, Spec §Edge Cases]

## Safety and Scope

- [x] CHK016 Are the holdout, no-build, no-paid-call and edit-scope limits stated as requirements? [Non-Functional, Spec §FR-009]
- [x] CHK017 Is the no-attribution and commit-per-step rule stated or referenced? [Non-Functional, Spec §FR-010, Gap]

## Dependencies and Assumptions

- [x] CHK018 Are the read-only inputs (findings table, code, recorded results, literature files) listed as assumptions? [Assumption, Spec §Assumptions]
- [x] CHK019 Is the dependency on the RP-257 shuffled-pairing baseline for cross-part measures recorded? [Dependency, Plan research.md R6]

## Notes

- `/speckit-implement` reads checklist state but does not change it.
