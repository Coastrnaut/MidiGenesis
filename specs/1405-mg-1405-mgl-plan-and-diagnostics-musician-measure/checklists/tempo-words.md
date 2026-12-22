# Tempo Words Requirements Quality Checklist: MG-1405

**Purpose**: Validate the AC-4 requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is a numeric range given for each of slow, fast and upbeat? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK002 Is the rule for choosing a value inside the range stated (clamp of the preset value)? [Completeness, Spec §FR-001..FR-003, Edge Cases]
- [ ] CHK003 Is the tempo note content defined (word, range, preset)? [Completeness, Spec §FR-004, contracts/tempo-words.md]
- [ ] CHK004 Are the goldens whose output changes named? [Completeness, Spec §FR-006, Plan]

## Requirement Clarity

- [ ] CHK005 Are the words of each kind listed exactly? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "new brief" defined by the commands that take the new route? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the route field named with its allowed values and the meaning of a missing field? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK008 Do the spec, contract and data model agree on the ranges and on "upbeat" being its own kind? [Consistency]
- [ ] CHK009 Is the treatment of moderate words consistent between Edge Cases, contract and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Can SC-001..SC-003 be measured over every preset? [Measurability, Spec §SC]
- [ ] CHK011 Is a planted fault defined for core.brief.tempo_words? [Acceptance Criteria, Spec §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are stated-number-wins, --tempo override and several-words cases covered? [Coverage, Spec §User Story 1, Edge Cases]
- [ ] CHK013 Are presets whose band lies outside a range addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the replay of stored requests and recorded lab prompts specified? [Coverage, Spec §User Story 2, FR-005]

## Dependencies and Scope

- [ ] CHK015 Are AC-1, AC-2 and AC-6 named as a proposed split with their test names? [Scope, Spec §Scope]
- [ ] CHK016 Are offline and Qt-free constraints stated? [Non-Functional, Spec §Assumptions]
