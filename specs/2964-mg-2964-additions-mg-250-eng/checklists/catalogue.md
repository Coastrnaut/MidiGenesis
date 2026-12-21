# Catalogue Requirements Checklist: blocks and energy entry (MG-2964)

**Purpose**: Unit tests for the requirements of the catalogue-blocks and energy-entry check
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Completeness

- [ ] CHK001 - Are all four blocks named with their counts and order? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are both totals (57 asked, 59 current) stated and reconciled? [Completeness, Spec §Clarifications, §Assumptions]
- [ ] CHK003 - Are the planted catalogue faults and planted notes listed? [Completeness, Spec §FR-003, §FR-005]

## Clarity

- [ ] CHK004 - Is "default song" fixed to one request and seed? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the early-start tolerance quantified? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is "enters where the energy reaches it" stated as a testable rule on the first note? [Clarity, Spec §US2-AS2]

## Consistency

- [ ] CHK007 - Do the success counts (5 planted faults) agree with FR-003 and FR-005? [Consistency, Spec §SC-003]
- [ ] CHK008 - Is the descriptor distance the same 12-field rule as MG-250? [Consistency, Spec §FR-002, §Assumptions]

## Coverage

- [ ] CHK009 - Are roles whose threshold is never reached, template-omitted roles and held notes covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is a profile that fails to compose covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Honesty

- [ ] CHK011 - Are Qt-free, offline and no profile or golden change stated? [Non-Functional, Spec §FR-006, §SC-004]
- [ ] CHK012 - Is a role sounding below its threshold required to fail rather than be tuned away? [Honesty, Spec §US2-AS1]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
