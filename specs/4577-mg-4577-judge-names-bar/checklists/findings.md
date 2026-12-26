# Findings checklist (MG-4577)

**Purpose**: Check that the requirements on places of findings are complete and clear

**Created**: 2026-12-25

**Feature**: [spec.md](../spec.md)

**Ownership**: A reviewer other than the writer ticks these boxes. `[x]` means that the requirement is well written, not that the work is done.

## Completeness

- [ ] CHK001 Is each finding of the judge listed with the place that it must give? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK002 Is it stated what a finding without a bar says? [Coverage, Spec §Story 2]
- [ ] CHK003 Are later rules covered? [Coverage, Spec §FR-007]

## Clarity

- [ ] CHK004 Is the way to count bars clear for metre changes and early notes? [Clarity, Spec §Words used, §Edge Cases]
- [ ] CHK005 Is it clear which run of copied bars is named? [Clarity, Spec §Story 1, §Edge Cases]
- [ ] CHK006 Is the reading of "every finding names its bar" open to the lead's ruling? [Ambiguity, Spec §Assumptions]

## Consistency

- [ ] CHK007 Is it stated what stays the same in verdicts, sentences and stored records? [Consistency, Spec §FR-005, §FR-006]
- [ ] CHK008 Is the order with MG-4575 and MG-4576 settled, since they move two rules? [Dependency, Spec §Assumptions]

## Proof

- [ ] CHK009 Does each acceptance point name a planted fault? [Measurability, Spec §Acceptance points]

## Added 2026-12-25, after the second reading

- [ ] CHK010 Is it stated how a record from before the feature is proved again? [Completeness, Spec §FR-008]
- [ ] CHK011 Is the longest copied run defined for a model that repeats itself and for a loop of one bar? [Clarity, Spec §FR-009]
- [ ] CHK012 Does every read-back value have a rule, also when it wasn't measured? [Coverage, Spec §FR-002, §FR-003]
- [ ] CHK013 Is the rule for the bars of a silence the same here and in MG-4575? [Consistency, Spec §FR-010]
- [ ] CHK014 Is it stated what may not be sent to an AI? [Completeness, Spec §FR-011]
- [ ] CHK015 Are the kept songs named? [Measurability, Spec §SC-003]
