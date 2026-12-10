# File-Name Safety Checklist: Quick-start folder names follow the shared device-name rule (MG-1093c)

**Purpose**: Unit tests for the requirements of MG-1093c (device-name handling in the quick start)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met, not that code is done. Depth: standard;
audience: PR reviewer (lead).

## Requirement Completeness

- [ ] CHK001 - Is the set of names that count as device names defined by reference to one named rule rather than a new list? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all three quick-start places that judge device names (folder proposal, folder-name check, parent-component check) covered by requirements? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 - Is the repair of a proposed device-name folder (where " song" goes, length limit) specified? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are the user-visible changes listed with before and after results? [Completeness, Spec §User-visible changes]

## Requirement Clarity

- [ ] CHK005 - Is it stated which part of the location is excluded from the component check (the drive part)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the diagnostic code for the newly refused names named exactly? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is letter-case handling stated (ASCII letters only)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Do the acceptance scenarios, the user-visible changes table and the contract table give the same results for COM0, LPT0, CONIN$ and CONOUT$? [Consistency, Spec §US1, §US2, contracts/quickstart-name-rule.md]
- [ ] CHK009 - Is "unchanged for every other name" (FR-004) consistent with the edge cases (COM10, COM⁴, Console)? [Consistency, Spec §FR-004, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the success criteria countable (number of forms, percentages)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 - Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §US1, §US2]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are trailing spaces before an extension, lower case and extensions covered? [Edge Case, Spec §Edge Cases, §FR-005]
- [ ] CHK013 - Are near-miss names that must stay accepted (COM10, CONIN, CONOUT$x, Console) specified? [Edge Case, Spec §US2-3]
- [ ] CHK014 - Is platform behaviour (same rule on Windows, Linux and macOS) stated? [Coverage, Spec §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK015 - Is the dependency on MG-1093b's rule and its contract named? [Dependency, Spec §Input, plan §Summary]
- [ ] CHK016 - Is it stated that nothing is written or migrated (no stored proposals) and that the studio wizard needs no change? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is the Qt-free core constraint kept (no new dependency for the composer module)? [Constraint, plan §Technical Context]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change the markers.
