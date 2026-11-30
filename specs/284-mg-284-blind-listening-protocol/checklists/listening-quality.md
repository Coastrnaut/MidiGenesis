# Blind Listening Protocol Requirements Quality Checklist: MG-284 Blind listening protocol

**Purpose**: Reviewer-owned "unit tests for the requirements" of the blind listening tooling (stimulus equivalence, blinding, ordering, forms, export, no fake participants, preregistration consistency)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [ ] CHK001 - Are all design parameters and their valid ranges specified? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK002 - Are manifest contents and the fields it must never contain enumerated? [Completeness, Spec §FR-005]
- [ ] CHK003 - Are the form layout, header lines and columns specified? [Completeness, Spec §FR-006]
- [ ] CHK004 - Are the export columns, provenance values and eligibility rule specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 - Is loudness matching defined precisely (RMS over the trimmed stimulus, target, peak ceiling) and distinguished from perceptual loudness standards? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK006 - Is "same instruments" defined in a verifiable way? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the code alphabet and its property (cannot spell arm ids) stated? [Clarity, Spec §FR-003]
- [ ] CHK008 - Is the meaning of "counterbalanced" reconciled with the preregistered independent randomization? [Clarity, Spec §Clarifications, §FR-004]

## Requirement Consistency

- [ ] CHK009 - Do blinding and ordering rules match preregistration v1 word for word where they overlap? [Consistency, Spec §Assumptions]
- [ ] CHK010 - Do the rating scales required in forms match the frozen R1/R2 wording? [Consistency, Spec §FR-006, §SC-004]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the stimulus equivalence criteria (length, RMS tolerance, peak-limited marking) measurable? [Measurability, Spec §SC-001]
- [ ] CHK012 - Are schedule properties (completeness, no neighbouring shared prompt) objectively checkable? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are incomplete sets, mixed instruments, unequal lengths, infeasible orders and silent stimuli covered? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK014 - Are blank, partial, mislabelled and out-of-range forms and duplicate raters covered? [Coverage, Spec §US2]
- [ ] CHK015 - Is the behaviour before all forms are complete (key stays sealed) specified? [Coverage, Spec §US2]

## Honesty, Privacy and Provenance

- [ ] CHK016 - Is it explicit that the tool never creates participants or ratings and that the manifest lists rater slots only? [Honesty, Spec §FR-010, §Clarifications]
- [ ] CHK017 - Is it explicit that synthetic test data can never be eligible as human evidence and that the human-evidence record is never written by the tool? [Honesty, Spec §FR-008, §FR-010]
- [ ] CHK018 - Is reading the sealed holdout prompt file excluded for the tool and its tests? [Protocol, Spec §FR-010, §Clarifications]
- [ ] CHK019 - Are personal data about raters excluded (slots only, no names or demographics)? [Privacy, Spec §Clarifications]
- [ ] CHK020 - Are cited sources limited to existing register entries with their roles stated? [Provenance, Plan §research]

## Dependencies and Regression

- [ ] CHK021 - Is it required that the frozen preregistration, its index and the MG-093 sessions remain unchanged? [Regression, Spec §FR-010, Plan §Summary]
- [ ] CHK022 - Is the evidence for native gates (red log, feature-check log) specified? [Traceability, Plan §Constitution Check]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
