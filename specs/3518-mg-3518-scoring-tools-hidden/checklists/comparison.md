# Comparison Fairness Checklist: Scoring tools are kept from the writer in a comparison

**Purpose**: Unit tests for the requirements of MG-3518 (offered tool set, planted-tool refusal, default byte identity,
limit marking, option refusals)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact comparison tool set named, in offer order, with the property that qualifies a tool? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all tools that must not be offered named (evaluation tools, metrics catalog, draft check)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the scoring-tool rule stated as both a declared-effect rule and a name rule? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the result fields of a comparison run (comparison flag, offered names) specified? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the system-text change for check-draft in a comparison run specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 - Is "before any send" defined so that it holds for every backend (API loop and CLI loop)? [Clarity, Spec §Edge Cases]
- [x] CHK007 - Is the refusal code, its message text and its before-sending marking stated exactly? [Clarity, Spec §FR-003]
- [x] CHK008 - Is "stopped at the tool limit" defined, including the CLI backend's turn limit? [Clarity, Spec §FR-007]
- [x] CHK009 - Is "comparison run" defined (opt-in flag, not inferred from study options)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 - Do FR-002 (rich-tools makes no difference) and the result's offered-tools field agree on which names are recorded? [Consistency, Spec §FR-002, §FR-005]
- [x] CHK011 - Does the byte-identity requirement name every new field that default runs gain, and nothing else? [Consistency, Spec §FR-008]
- [x] CHK012 - Are the GEN route exclusions the same in the user story, FR-001 and the contract? [Consistency, Spec §US1, §FR-001]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-001 and SC-002 be measured from mock runs without provider spend (request count, tool names)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK014 - Does SC-003 specify planted inputs that distinguish an accepted window that hit the limit from one that did not? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK015 - Are repair attempts after a refusal addressed (do repairs send anything)? [Coverage, Exception Flow, Gap]
- [x] CHK016 - Is the dry-run preview of a comparison run covered? [Coverage, Spec §Clarifications]
- [x] CHK017 - Are native (offline-composed) windows covered for the limit field? [Coverage, Spec §FR-007]

## Edge Case Coverage

- [x] CHK018 - Is a read-named tool with no declared effect covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is a ranker that declares itself read-only covered? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is the planted mock script restricted so it cannot run outside a comparison mock run? [Edge Case, Spec §FR-006]

## Dependencies & Assumptions

- [x] CHK021 - Is the reason for refusing the GEN route recorded (frozen census identities)? [Assumption, Spec §Assumptions]
- [x] CHK022 - Is the statement that no Music-lane number changes explicit? [Dependency, Spec §FR-009]
