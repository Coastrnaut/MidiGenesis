# Reading Checklist: A note value is no metre (MG-5030)

**Purpose**: Are the requirements clear about when a fraction is a metre?
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: a ticked box means that a reviewer finds the requirement well written. The boxes are left for an outside reader.

## The rule

- [ ] CHK001 Is it clear for which fractions the rule holds and which words make them a metre? [Clarity, Spec §FR-001]
- [ ] CHK002 Is "1/2 time feel" decided without a second reading? [Clarity, Spec §FR-001, §Edge Cases]
- [ ] CHK003 Is it stated what happens to a metre elsewhere in the text? [Completeness, Spec §FR-002]
- [ ] CHK004 Is it stated that such a note value gives no line? [Completeness, Spec §FR-002]

## Stored requests and one table

- [ ] CHK005 Is it clear which stored requests keep their earlier metre? [Consistency, Spec §FR-003, §SC-002]
- [ ] CHK006 Is there one table for both features, with no second list that could differ? [Consistency, Spec §FR-003]
- [ ] CHK007 Are the outcomes countable, with one fault that must be caught? [Measurability, Spec §SC-001]
- [ ] CHK008 Is the dependency on MG-4310 stated? [Dependency, Spec §Assumptions]
