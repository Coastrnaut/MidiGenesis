# Ledger Views Checklist: Read-only ledger views (MG and RP)

**Purpose**: Unit tests for the requirements of the read-only MG and RP ledger views
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are both ledger files named by path, with their owners and writers? [Completeness, Spec §Input, Assumptions]
- [ ] CHK002 - Are all provenance fields of a view listed? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are all freshness values (current, stale, unavailable) defined with their conditions? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are all planted fixtures listed, one per freshness case, finding and coverage verdict? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "snapshot" defined, including where snapshots live and how one is chosen? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the coverage verdict rule precise enough to give one verdict for any set of links? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is "writes nothing" defined by a measurable check (digests before and after)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Is "stale" used the same way here and in MG-1174 (commit differs from the built commit)? [Consistency, Spec §FR-003]
- [ ] CHK009 - Is "covered" consistent with MG-1174's rule that unavailable and stale results never count as passed? [Consistency, Spec §FR-005]
- [ ] CHK010 - Are the inputs read consistent with the MG-1173 input allowlist? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK011 - Is SC-001 measurable with the planted stale snapshot named? [Measurability, Spec §SC-001]
- [ ] CHK012 - Can SC-003 (every item exactly once) be counted against each ledger? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are unknown state words, unknown item ids and unreadable ledgers each addressed? [Edge Case, Spec §Edge Cases, FR-006]
- [ ] CHK014 - Is the treatment of branch-local pending ledgers stated? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the RP copy's age made visible when research's merged copy lags? [Coverage, Spec §Clarifications]

## Separation, Privacy and Dependencies

- [ ] CHK016 - Is it stated that the two ledgers are never merged into one table or one status list? [Coverage, Spec §FR-001]
- [ ] CHK017 - Is it stated that the coverage verdict is never written back to any ledger? [Coverage, Spec §FR-005]
- [ ] CHK018 - Are the paths never read (holdout, run folders, evidence folders, other branches) named? [Coverage, Spec §Edge Cases]
- [ ] CHK019 - Are the dependencies on MG-1171 and MG-1173, the optional use of MG-1174 and the parked start stated? [Dependency, Spec §Assumptions]

## Notes

- Review is a separate step after generation; `/speckit-implement` reads these markers but does not change them.
