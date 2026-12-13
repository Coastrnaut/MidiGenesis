# Allowed ids checklist: MG-3464

**Purpose**: are the requirements clear about which ids pass, which fail, and what a bad ledger does?
**Created**: 2026-12-12. Evaluated item by item by the feature agent as CLAUDE.md asks; `[x]` means the text meets the item.

- [x] CHK001 Is the set of allowed ids defined without room for interpretation? [Clarity, Spec FR-001]
- [x] CHK002 Is the difference between "must be covered" and "may be named" explained? [Clarity, Spec FR-005, Assumptions]
- [x] CHK003 Are all kinds of wrong id covered: too high, in a gap, too low, not a text? [Coverage, Story 2, Edge Cases]
- [x] CHK004 Is the content of the refusal message defined? [Completeness, Spec FR-003, contract]
- [x] CHK005 Is a missing, damaged and empty ledger each addressed? [Edge case, Spec FR-004]
- [x] CHK006 Is "same verdict as before" measurable? [Measurability, Spec FR-006, SC-003]
- [x] CHK007 Is it said which ledger counts when another register file is given? [Ambiguity, Clarifications]
- [x] CHK008 Is the case addressed that register and ledger come from different branches? [Gap closed: Edge Cases]
- [x] CHK009 Does each new behaviour have a named case in the self-test? [Coverage, Spec FR-007]
