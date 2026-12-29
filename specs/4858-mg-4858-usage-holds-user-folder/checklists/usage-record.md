# Usage Record Checklist: Usage holds survive a cleaned temporary folder

**Purpose**: Check the quality of the money-guard requirements (takeover, stricter value, lost record, first start)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: for an outside judge. `[x]` means that the judge found the requirement well written, not that it is built.

## Requirement Completeness

- [ ] CHK001 Are all kinds of hold named that must outlive the temporary folder? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 Is it specified where the new record lies for each program that sends? [Completeness, Spec §FR-001]
- [ ] CHK003 Is it specified when an old hold is stored in the new place, not only that it counts? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 Is "stricter" defined for each field, so that two readers get the same result? [Clarity, Spec §FR-003]
- [ ] CHK005 Is "any sign of earlier calls" defined by a closed list? [Clarity, Spec §Assumptions]
- [ ] CHK006 Is it clear what ends the refusal after a lost record, and what does not? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 Are the rules for a missing and for an unreadable record consistent with ruling 294 and with MG-4198? [Consistency, Spec §FR-006, §FR-007]
- [ ] CHK008 Do "taken over once" and "a changed old record is taken over again" agree? [Conflict, Spec §FR-004, §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are requirements defined for a stop between taking over and noting it? [Coverage, Spec §Edge Cases]
- [ ] CHK010 Is a stop that a person cleared protected from coming back? [Coverage, Spec §US2]
- [ ] CHK011 Is the real first start defined for the case that the new folder can't be written? [Edge Case, Spec §FR-008]
- [ ] CHK012 Is it stated what a planted record in a shared temporary folder can and can't do? [Security, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 Can each success criterion be measured by a count of started sends? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK014 Are the parts of MG-4693 that are not covered named? [Scope, Spec §Assumptions]
