# Requirements review checklist: CLI contract, refusals, privacy and testability (MG-1515)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement quality

- [ ] CHK001 - Is the class list closed and every name defined? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is one precedence order given across record problems, state and last result so a song gets exactly one class? [Clarity, Gap]
- [ ] CHK003 - Are "uncertain" and "interrupted" distinguished by a stated rule? [Consistency, Spec §FR-002, Scenario 4]
- [ ] CHK004 - Is the matching of words in failure codes defined (which words, case)? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "a repair was tried" defined, with the outcome of the last repair? [Completeness, Spec §FR-003]
- [ ] CHK006 - Is the source of the code and message shown for held and broken records defined? [Coverage, Spec §Edge Cases]
- [ ] CHK007 - Are read-only and offline requirements stated? [Non-Functional, Spec §FR-005]
- [ ] CHK008 - Are the success criteria measurable (6 classes, 2 repair cases)? [Measurability, Spec §SC-001..002]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.
