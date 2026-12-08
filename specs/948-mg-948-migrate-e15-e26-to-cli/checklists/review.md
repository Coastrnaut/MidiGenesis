# Review Checklist: Migrate E15 and E26 to the CLI (MG-948)

**Purpose**: Requirements quality for the E15/E26 migration (equivalence, no-peek inputs, refusals, constants, keys,
failure paths, poll records, bundle refs)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are the studio calls E15 must keep (catalog, every unit call, polling) specified with argv, order and count? [Completeness, Spec §FR-002]
- [x] CHK002 Are all E15 records the analysis must reproduce listed (rows, coverage, by-arm, poll, DNS, diagnostic, counters, categories, transcript census, exclusions)? [Completeness, Spec §FR-003]
- [x] CHK003 Are the E26 outcome rules (not_estimable, contrary, support) and their reason texts named? [Completeness, Spec §FR-005]
- [x] CHK004 Is the E26 dry-run record specified? [Completeness, Spec §FR-005, US2 AC3]
- [x] CHK005 Are both registered constant sets listed with their overridability? [Completeness, Spec §FR-007]
- [x] CHK006 Are the deliverable reports and their sections named? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 Is the E15 poll record's path into the analysis defined (which fields, from where)? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK008 Is it clear where the E15 canary count reads unit output files from? [Clarity, Clarifications]
- [x] CHK009 Is the boundary between E26 orchestration (step list) and judge (analysis) stated unambiguously? [Clarity, Clarifications, Spec §FR-005]
- [x] CHK010 Are the volatile fields of E15 real runs named rather than left open? [Clarity, Spec §FR-009, SC-002]

## Requirement Consistency

- [x] CHK011 Do the allowed input classes in FR-009 agree with the row inputs (E15 D, E26 D) of the equivalence checklist and with the S/P test descriptions? [Consistency, Spec §FR-009]
- [x] CHK012 Is the oracle revision the same in the spec, research and the MG-947 group? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK013 Are SC-001..SC-005 measurable counts or pass/fail checks? [Measurability, Spec §SC]
- [x] CHK014 Does each user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1-US3]

## Scenario Coverage

- [x] CHK015 Are the five MG-909 refusals specified, with the note that only E15 reads studio recordings? [Coverage, Spec §FR-006, Edge Cases]
- [x] CHK016 Is a changed E26 bundle (hash mismatch) and a damaged bundle covered? [Coverage, Edge Cases]
- [x] CHK017 Are the three failure paths (technical failure, not_estimable, not_run) required per entry? [Coverage, Spec §SC-003]
- [x] CHK018 Are E15 missing-command, missing-category and unreadable-poller cases covered? [Coverage, US1 AC3]

## Non-Functional Requirements

- [x] CHK019 Are offline, no-provider and Qt-free rules stated? [Non-Functional, Spec §FR-013]
- [x] CHK020 Are the no-peek rules (never registered mode, holdout, backup, sealed briefs) stated? [Non-Functional, Edge Cases]

## Dependencies & Assumptions

- [x] CHK021 Are dependencies on MG-907/909/910 and the unchanged poller stated? [Assumption]
- [x] CHK022 Is the C22 chore's absence from the branch base and its handling stated? [Assumption]
- [x] CHK023 Is the condition 9/10 key census required for E15 and the "no studio keys" status of E26 stated? [Dependency, Spec §FR-011, contract]

## Notes

- `/speckit-implement` reads checklist state and does not change markers.
