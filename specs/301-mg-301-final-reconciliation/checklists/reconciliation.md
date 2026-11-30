# Reconciliation Requirements Checklist: MG-301 Final reconciliation

**Purpose**: Unit tests for the requirements of the final reconciliation (ID inventory, evidence integrity, release hold, history hygiene, offline constraints)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: Reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not
mean implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are the authoritative sources for each ID range (round 1 vs round 2) named explicitly? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "exactly once" defined for each source (plan definitions, plan table, ledger, specification directory) rather than for any textual mention? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK003 - Are all evidence conditions for a passed feature enumerated (check count, native check, exit codes, log presence, digest, revision)? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the set of real evidence kinds specified and consistent with the existing ledger validator? [Consistency, Spec §FR-004, Assumption]
- [x] CHK005 - Is "mock evidence labelled real" defined with objective markers? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 - Are the blocked items and the exact release-hold statement specified? [Completeness, Spec §FR-006]
- [x] CHK007 - Are the contents of the next-action list specified (pending features, owner sub-gates, release authorization)? [Completeness, Spec §US3, §SC-004]

## Requirement Consistency

- [x] CHK008 - Is the treatment of pending features consistent between edge cases, FR-012 and the acceptance "no missing IDs"? [Consistency, Spec §FR-012, Edge Cases]
- [x] CHK009 - Is round-1 revision handling consistent with the frozen-history rule of the baseline? [Consistency, Spec §Edge Cases]
- [x] CHK010 - Do the human-readable and machine-readable reports have the same required content? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK011 - Is the overall result (fail / incomplete / complete) defined by objective conditions? [Measurability, Spec §FR-012]
- [x] CHK012 - Is the number of required defect classes in the negative suite quantified? [Measurability, Spec §SC-003]
- [x] CHK013 - Is the run-time bound quantified with the host it applies to? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are failure behaviours for an unreadable ledger, missing plan or missing history specified? [Coverage, Exception Flow, Spec §Edge Cases]
- [x] CHK015 - Is staleness of the committed report defined so that committing the report does not make it stale? [Coverage, Spec §Clarifications, §FR-008]
- [x] CHK016 - Are shallow or partial histories addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the case of a sub-gate with real-kind evidence but a non-pass state (for example pending) addressed? [Coverage, Gap]

## Non-Functional Requirements

- [x] CHK018 - Are offline operation, no tags/releases and no credential-file access stated as requirements? [Security, Spec §FR-009]
- [x] CHK019 - Is the prohibition of music-quality claims stated as a testable requirement? [Clarity, Spec §FR-010]
- [x] CHK020 - Are history hygiene rules (attribution trailers, forbidden wording) specified with their failure consequence? [Completeness, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK021 - Is the dependency on the lead's later ledger updates and final re-run documented? [Assumption, Spec §Assumptions]
- [x] CHK022 - Is the read-only relationship to the ledger stated? [Assumption, Spec §Assumptions]

## Notes

- Items are left unchecked for the lead's independent review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; R1-R10 rules, Round 3 out-of-scope reporting and explicit release hold (OD-4) cross-checked.
