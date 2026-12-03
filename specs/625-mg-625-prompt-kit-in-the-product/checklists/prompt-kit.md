# Prompt Kit Requirements Quality Checklist: MG-625

**Purpose**: Unit tests for the requirements of MG-625 (prompt versioning, repair turn, A/B, safety, regression)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.
Defaults used (no interactive answers): depth Standard, audience lead reviewer, focus = versioning/repair turn and safety.

## Requirement Completeness

- [x] CHK001 - Is every prompt in scope (plan, repair, melody, critic, album bible, track list, judge) listed with an id and version? [Completeness, Spec §FR-001, contracts/prompt-kit.md]
- [x] CHK002 - Are the plan rules enumerated exactly (harmony, bass, lead, harmony part, ROLE+REGISTER, 8-16 bars, loop length, register layout, avoid list)? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the content of the repair turn specified per reason (code, where, message, hint) and for the lint report (bound, counts, skipped rules)? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the avoid list of engines and constructs written out, with its lab source? [Completeness, Spec §FR-003, research R4]
- [x] CHK005 - Are the critic diff contract fields and every rejection rule documented? [Completeness, Spec §FR-010]
- [x] CHK006 - Are the allowed reasoning values and their wire mapping specified, including the unset case? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK007 - Is "strong beat" defined for meters other than 4/4? [Clarity, Spec §FR-008, research R5]
- [x] CHK008 - Is the 0.9 strong-beat chord-tone threshold stated with its source? [Clarity, Spec §FR-008]
- [x] CHK009 - Is the difference between lint errors (refuse) and kit advisories (report) unambiguous? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK010 - Is "hash" defined (algorithm, bytes hashed) so pinned values are reproducible? [Clarity, data-model.md]

## Requirement Consistency

- [ ] CHK011 - Are the kit section-length rules consistent with the lab kit (multiples of 4, 4-bar intro/outro) and with MG-593 validation limits? [Consistency, Spec §FR-003]
- [x] CHK012 - Is the v1 reproduction requirement consistent with the MG-593 request digest contract? [Consistency, Spec §FR-004, SC-003]
- [x] CHK013 - Do person repair (MG-624) and offline planner requirements stay consistent with the new checker options? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK014 - Can "prompt text is versioned and tested" be verified objectively (pinned hashes for 100% of entries)? [Measurability, Spec §SC-001]
- [x] CHK015 - Is the mocked repair scenario defined with a concrete fixture (which lint error) and expected text fragments? [Measurability, Spec §SC-002]
- [x] CHK016 - Is the A/B "defined" with fixed briefs, arms, seeds, metrics and stop rules, and is the no-claim rule testable? [Measurability, Spec §FR-014, SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are replies with no MGL, unparsable MGL and loadable-but-invalid MGL each covered by the repair requirements? [Coverage, Spec §US1]
- [x] CHK018 - Is the oversized lint report case bounded (findings, bytes)? [Edge Case, Spec §Edge Cases, NFR-004]
- [x] CHK019 - Is placeholder injection (values containing `{{`) addressed? [Edge Case, Spec §FR-002]
- [ ] CHK020 - Is behaviour defined when a local server ignores or rejects the reasoning field? [Edge Case, Assumptions]

## Non-Functional, Safety and Privacy

- [x] CHK021 - Is it stated that no test or check contacts a real provider and that mocks are labelled? [Safety, Spec §NFR-002]
- [x] CHK022 - Are prompt texts required to exclude artist names, URLs, paths and credentials? [Privacy, Spec §NFR-003]
- [x] CHK023 - Is it stated that raw replies stay unstored and only the optional hint is added to events? [Durability/Privacy, data-model.md]
- [ ] CHK024 - Is human control preserved (critic diffs never applied; plans still need the person's approval)? [Human control, Clarifications]
- [x] CHK025 - Is the Qt-free core boundary stated for the catalogue and builders? [Constraint, Spec §NFR-001]

## Regression and Evidence

- [x] CHK026 - Are the prior test suites that must pass unchanged named (MG-593, MG-624, MG-614, critic)? [Coverage, Spec §SC-004]
- [x] CHK027 - Is any change to existing request hashes (plan request v2) required to be recorded explicitly? [Traceability, Gap]
- [x] CHK028 - Is a red-phase log required before implementation? [Evidence, plan.md Constitution Check]

## Notes

- `/speckit-implement` reads this checklist but does not modify markers.
