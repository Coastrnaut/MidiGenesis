# File-Name Safety Checklist: Quick-start folder names follow the shared device-name rule (MG-1093c)

**Purpose**: Unit tests for the requirements of MG-1093c (device-name handling in the quick start)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met, not that code is done. Depth: standard;
audience: PR reviewer (lead).

## Requirement Completeness

- [x] CHK001 - Is the set of names that count as device names defined by reference to one named rule rather than a new list? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all three quick-start places that judge device names (folder proposal, folder-name check, parent-component check) covered by requirements? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 - Is the repair of a proposed device-name folder (where " song" goes, length limit) specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the user-visible changes listed with before and after results? [Completeness, Spec §User-visible changes]

## Requirement Clarity

- [x] CHK005 - Is it stated which part of the location is excluded from the component check (the drive part)? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the diagnostic code for the newly refused names named exactly? [Clarity, Spec §FR-003]
- [x] CHK007 - Is letter-case handling stated (ASCII letters only)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the acceptance scenarios, the user-visible changes table and the contract table give the same results for COM0, LPT0, CONIN$ and CONOUT$? [Consistency, Spec §US1, §US2, contracts/quickstart-name-rule.md]
- [x] CHK009 - Is "unchanged for every other name" (FR-004) consistent with the edge cases (COM10, COM⁴, Console)? [Consistency, Spec §FR-004, §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Are the success criteria countable (number of forms, percentages)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 - Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §US1, §US2]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are trailing spaces before an extension, lower case and extensions covered? [Edge Case, Spec §Edge Cases, §FR-005]
- [x] CHK013 - Are near-miss names that must stay accepted (COM10, CONIN, CONOUT$x, Console) specified? [Edge Case, Spec §US2-3]
- [x] CHK014 - Is platform behaviour (same rule on Windows, Linux and macOS) stated? [Coverage, Spec §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Is the dependency on MG-1093b's rule and its contract named? [Dependency, Spec §Input, plan §Summary]
- [x] CHK016 - Is it stated that nothing is written or migrated (no stored proposals) and that the studio wizard needs no change? [Assumption, Spec §Assumptions]
- [x] CHK017 - Is the Qt-free core constraint kept (no new dependency for the composer module)? [Constraint, plan §Technical Context]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change the markers.
- Review 2026-12-10 (agent, before analyze): 17/17 met against spec.md, plan.md and contracts/quickstart-name-rule.md
  with no spec change needed. CHK008: the three tables agree (COM0 song, lpt0 song, CONIN$ song, CONOUT$ song.mid;
  reserved for the folder and parent forms). CHK009/CHK013: COM10, COM⁴ (U+2074), CONIN, CONOUT$x and Console are not
  device names under the MG-1093b contract, so FR-004 and the edge cases agree.
