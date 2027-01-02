# Money and Records Checklist: The last request a role can pay for asks for its answer

**Purpose**: Check whether the requirements for the last paid request and for saved replies are complete, clear and consistent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This custom checklist is reviewer-owned. Mark an item `[x]` only when a reviewer determines that the requirements-quality criterion is satisfied. A checked box does not mean implementation work is complete.

## Requirement Completeness

- [ ] CHK001 Is it stated for every amount of tokens left (none, less than one allowance, one, less than two, two or more) whether a request goes out and whether it offers tools? [Completeness, Spec §FR-001, §FR-002, §Edge Cases]
- [ ] CHK002 Is it stated how large the answer to the request without tools may be? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it stated which places tell the person that tools were left out, and with which words? [Completeness, Spec §FR-007]
- [ ] CHK004 Is it stated what must stay as it is for roles with enough tokens? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Are "allowance", "tokens left" and "tool round" defined in words that a new reader understands? [Clarity, Spec §Words]
- [ ] CHK006 Is the limit of two allowances exact, with the case of one token less given? [Clarity, Spec §US1]
- [ ] CHK007 Is it clear what a reply without a token count costs in this rule, and that the missing count alone doesn't take the tools away? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Does FR-003 agree with how the role's own budget counts such a reply? [Consistency, Spec §Clarifications, §FR-003]
- [ ] CHK009 Is it named which sentence of MG-4554 is replaced and which one stays true? [Consistency, Spec §Assumptions]
- [ ] CHK010 Does the rule for saved replies agree with the rule that nothing is sent again? [Consistency, Spec §FR-005, §FR-006]

## Acceptance Criteria Quality

- [ ] CHK011 Can SC-001 to SC-004 be counted without judgement, and is today's value given where it changes? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK012 Is "the model keeps to its allowance" in SC-002 needed and clear, and is the other case described? [Measurability, Spec §SC-002, §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK013 Is a model that uses more than its allowance covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is a run that was stored by an earlier version and is resumed covered, with a tool call that is no longer allowed? [Coverage, Spec §US2]
- [ ] CHK015 Is it said that running out of requests, not tokens, isn't part of this feature, and is that a safe choice for the person's money? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK016 Is it stated that the command line's own role run isn't changed, and why? [Assumption, Spec §Assumptions]
- [ ] CHK017 Does the plan name a planted fault for each rule about money: the minimum, the uncounted reply, the saved reply and tools left out too early? [Traceability, Plan §Planted faults]

## Notes

- `/speckit-implement` reads the state of this checklist and doesn't change its marks.
