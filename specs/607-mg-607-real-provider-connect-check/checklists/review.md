# Review Checklist: Real provider connect check (MG-607)

**Purpose**: Reviewer-owned requirements-quality review (cap, evidence, mock labelling, network, credentials, durability, human control, privacy, regression)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
`/speckit-implement` reads these markers but never changes them.

## Spend cap

- [x] CHK001 - Is the hard cumulative cap stated as one number and its derivation (spent + owner amount) documented? [Clarity, Spec §FR-008, Assumptions]
- [x] CHK002 - Is it specified that a passed --cap can only lower, never raise, the hard cap? [Completeness, Spec §FR-008]
- [x] CHK003 - Is "refused before sending" defined in terms of a worst case computed before each request? [Measurability, Spec §US3]
- [x] CHK004 - Is the behaviour for a model without a confirmed price specified? [Edge Case, Spec §Edge Cases]

## Evidence and mock labelling

- [x] CHK005 - Are all recorded fields of the connect and aisong results enumerated? [Completeness, Spec §FR-003, §FR-007, data-model.md]
- [x] CHK006 - Is the mock/real label required on every result file, with no unlabelled outcome possible? [Consistency, Spec §FR-010, §SC-004]
- [x] CHK007 - Is an offline fallback explicitly classified as a failure of the real path? [Clarity, Spec §FR-006]
- [x] CHK008 - Is the evidence location for the real run named? [Completeness, Spec §FR-011]

## No unintended network

- [x] CHK009 - Are the only permitted destinations (loopback port of --local-url, the official Claude API) stated? [Coverage, Spec §FR-004, contract]
- [x] CHK010 - Do the test requirements forbid port 1234 and the Claude API? [Completeness, Spec §FR-012]

## Credential hygiene and privacy

- [x] CHK011 - Is the credential target required to be test-scoped and distinct from the studio's? [Clarity, Spec §FR-002]
- [x] CHK012 - Is the deletion verification (fresh read) required and its failure behaviour defined? [Edge Case, Spec §FR-002, Edge Cases]
- [x] CHK013 - Is it specified that no key text or e-mail appears in any result or log? [Completeness, Spec §FR-003]

## Durability and no resend

- [x] CHK014 - Is the no-resend rule for a dispatched request without an answer specified, including how it is recorded? [Clarity, Spec §FR-009, §US3]
- [x] CHK015 - Are planner, adoption and final song required to go through the durable workspace? [Consistency, Spec §FR-005, plan Constitution Check]

## Human control

- [x] CHK016 - Is the harness's approval of all staged proposals justified as the run's purpose and recorded with counts? [Assumption, Spec §FR-007, Clarifications]

## Regression

- [x] CHK017 - Is it stated that existing commands (resume, resolve, fullsong, bench) keep their behaviour under the new cap? [Gap, Assumptions]
- [x] CHK018 - Is it stated that the connect, detect, planner and coordinator behaviour is not changed? [Completeness, Non-goals]

## Notes

- Items left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-03: requirement present in spec.md and traced in tasks.md/tests
