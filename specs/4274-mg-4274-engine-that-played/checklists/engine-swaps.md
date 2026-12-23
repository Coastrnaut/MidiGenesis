# Engine Swaps Checklist: Every reply names the engine that played (MG-4274)

**Purpose**: Judge the wording of the requirements: honest answers, unchanged bytes, clear scope
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an independent reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it said which facts each entry must hold, also for a silent section? [Completeness, Spec §FR-002]
- [ ] CHK002 Are all places that must give the list named one by one? [Completeness, Spec §FR-003, FR-005 to FR-009]
- [ ] CHK003 Is it said what happens to a swap when a later step writes the section again? [Completeness, Spec §FR-007, Edge Cases]

## Requirement Clarity

- [ ] CHK004 Are "asked", "played" and "swap" defined before they are used? [Clarity, Spec §Input]
- [ ] CHK005 Is it clear which swaps an answer to an edit lists and which it leaves out? [Clarity, Spec §FR-004]
- [ ] CHK006 Is it clear why the asked engine stays in a search entry beside the one that played? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 Do the rule "no byte changes without a swap" and the new field in the tool descriptions agree? [Consistency, Spec §FR-010, SC-002]
- [ ] CHK008 Do the rule about saved songs and the rule about the generator's report agree? [Consistency, Spec §FR-009, FR-012]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be judged by a test without knowing the code? [Measurability, Spec §SC-001 to SC-004]
- [ ] CHK010 Does each user story have a Given/When/Then for the case without a swap? [Acceptance Criteria, Spec §User Stories 1 to 3]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are the refused edit, the silent section, equal section names and a partly written section covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is it said what a tool does with a very long list, so that nothing is cut without a word? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK013 Is the border to MG-4278 and MG-4262 stated, and that they can use the same list? [Scope, Spec §FR-001, Assumptions]
- [ ] CHK014 Is the open question about the text in saved songs written down with its reason? [Assumption, Spec §Assumptions]
- [ ] CHK015 Is it said that the order of versions does not change because of a swap? [Clarity, Spec §FR-011]

## Notes

- The boxes stay open for the independent reader.
