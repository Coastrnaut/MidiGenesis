# Assistant Privacy Checklist: MCP tools give names and chart text only cleaned and with the right to read (MG-4328)

**Purpose**: is it specified so that an assistant gets only what it may, and the song isn't damaged by that?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write the
specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all answers and fields named that hold a name or a text of the song? [Completeness, Spec §FR-003, data-model.md]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009, §Assumptions]
- [ ] CHK003 Are the whole contents that stay as they are named one by one, with the reason? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 Is it clear when a call needs `score.read` and when not? [Clarity, Spec §FR-001]
- [ ] CHK005 Is "cleaned" defined by one existing rule? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 Do comments that stay here and comments that go in MG-4315 and MG-4410 contradict each other? [Consistency, Spec §Assumptions]
- [ ] CHK007 Do FR-010 and FR-011 leave roles and command line as they are? [Consistency, Spec §FR-010, §FR-011]

## Acceptance Criteria Quality

- [ ] CHK008 Can the 27 planted values be listed, and is "every tool" countable? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK009 Is it covered how an assistant addresses a thing whose name was cleaned? [Coverage, Spec §FR-007]
- [ ] CHK010 Is it covered that cleaned text comes back as a change? [Coverage, Spec §FR-008]
- [ ] CHK011 Are error texts covered? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK012 Is it said which hosts notice the stricter right? [Assumption, plan.md]
- [ ] CHK013 Is the lead's answer on root folders entered in requirement, contract, criterion and test, and is it said that ids stay? [Consistency, Spec §FR-013, §SC-005]
