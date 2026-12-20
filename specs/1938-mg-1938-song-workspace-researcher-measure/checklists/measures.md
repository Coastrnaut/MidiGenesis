# Measures Checklist: Locality and fault recovery counts (MG-1938)

**Purpose**: Unit tests for the requirements of MG-1938 (locality definition, denominator, planted case, fault tally
completeness and failure rules, secondary label)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "declared tracks and bars" defined, including an empty track list and a whole-song scope? [Completeness, Spec §Key Entities, Edge Cases]
- [ ] CHK002 - Is "differ from the base" defined for added, removed and modified notes? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the denominator of the locality count defined? [Completeness, Spec §FR-001]
- [ ] CHK004 - Are the five named fault fixtures listed? [Completeness, Spec §US2]
- [ ] CHK005 - Is "recovered" defined for a fault fixture? [Completeness, Assumptions, Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is a note's bar defined with a numbering base? [Clarity, Clarifications]
- [ ] CHK007 - Is note identity between base and result defined? [Clarity, Clarifications]
- [ ] CHK008 - Is the treatment of a note that moves across the scope boundary stated? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK009 - Do the stories, requirements and success criteria name the same two test names? [Consistency, Spec §SC-001, §SC-002]
- [ ] CHK010 - Is the conservative booking of a failed check consistent between Edge Cases and Clarifications? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the planted case's expected count exact (1)? [Measurability, Spec §FR-003, §US1]
- [ ] CHK012 - Are the tally's failure conditions (missing record, zero injected, recovered below injected) stated? [Measurability, Spec §FR-005]
- [ ] CHK013 - Is the number of fixture edits for locality stated (at least three)? [Measurability, Spec §FR-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Is the stale or leftover record case covered (records cleared before the fixtures run)? [Coverage, Clarifications]
- [ ] CHK015 - Is a whole-song scope's zero denominator addressed? [Edge Case, Edge Cases]

## Non-Functional and Claims

- [ ] CHK016 - Is the secondary by-construction label required on both outputs? [Claims, Spec §FR-006, §SC-003]
- [ ] CHK017 - Is it stated that the tally does not change what the fault fixtures check? [Constraint, Plan]
- [ ] CHK018 - Is the Qt-free placement of the locality measure stated? [Constraint, Plan]

## Dependencies and Assumptions

- [ ] CHK019 - Are the fault fixtures' feature ids (MG-558..MG-562) and their process-kill limit named? [Dependency, Assumptions]
- [ ] CHK020 - Is the merged id that is not carried named with the reason? [Scope, Assumptions]

## Notes

- `/speckit-implement` reads this state but does not change markers.
