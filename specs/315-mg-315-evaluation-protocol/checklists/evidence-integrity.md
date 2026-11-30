# Evidence Integrity Checklist: MG-315 Evaluation protocol

**Purpose**: Reviewer-owned "unit tests for English" on the MG-315 requirements (evidence honesty, privacy, accessibility coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [ ] CHK001 - Is the "no participant study required" owner decision stated as a requirement with its source? [Completeness, Spec §FR-001, §FR-008]
- [ ] CHK002 - Are the mandatory fields of every walkthrough script enumerated? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are all record-form fields, including consent record and evidence class, specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are requirements defined for which evidence classes may support which claims? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are keyboard, focus visibility, Narrator and contrast each covered by an accessibility requirement? [Coverage, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Are contrast thresholds stated numerically with their source rather than "sufficient contrast"? [Clarity, Spec §US3]
- [ ] CHK007 - Is "owner walkthrough" defined (who, n=1, what it can show) unambiguously? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Is the exemption for listing forbidden wording bounded to exactly one section? [Clarity, Spec §FR-013]

## Requirement Consistency

- [ ] CHK009 - Is the optional human session consistent with FR-001 (no gate depends on it)? [Consistency, Spec §US2, §FR-001]
- [ ] CHK010 - Do accessibility results ownership (MG-308/MG-540/MG-568) and MG-315's `pending` rule agree? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the negative self-test's defect coverage quantified (minimum defect kinds)? [Measurability, Spec §SC-002]
- [ ] CHK012 - Can "no filled results" be verified objectively? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Is the "performed without date/revision/performer" record case addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the participant-without-consent case addressed? [Edge Case, Spec §FR-010]
- [ ] CHK015 - Is the "Narrator unavailable" case given a non-pass status? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Are withdrawal and deletion of an optional participant's data specified? [Coverage, Spec §FR-005]

## Non-Functional Requirements

- [ ] CHK017 - Is instrumentation constrained to local, opt-in storage with no network or telemetry? [Privacy, Spec §FR-007]
- [ ] CHK018 - Are personal identifiers (names, e-mail, profile paths) excluded from records by requirement? [Privacy, Spec §FR-014]
- [ ] CHK019 - Is the checker required to run offline with no network access? [Security, Spec §Assumptions]

## Dependencies and Assumptions

- [ ] CHK020 - Is the dependency on MG-314 (usability baseline) documented as reference-only? [Dependency, Spec §Assumptions]
- [ ] CHK021 - Is preservation of prior evidence (no change to existing governance tests) stated? [Gap, Regression]
- [ ] CHK022 - Are source IDs S410..S413 required to exist in the register with full fields? [Traceability, Spec §SC-004]

## Notes

- 22 items, all unchecked for the lead's review.
