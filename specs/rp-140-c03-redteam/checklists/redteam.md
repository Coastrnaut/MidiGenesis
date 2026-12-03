# Red-team review quality checklist: RP-140 (C03)

**Purpose**: Unit tests for the requirements of the C03 red-team review (blinding, preregistration, screening,
verification, audit fairness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean the work is
done. `/speckit-implement` reads this state but does not change markers.

Defaults used (no questions asked): depth Standard; audience the paper lead reviewing the red team; focus blinding +
preregistration and verification + audit fairness.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated precisely enough that a reviewer can tell what was and was not read before Phase 2? [Completeness, Spec §Context]
- [ ] CHK002 - Is a negation stated for every reason and for the claim itself? [Completeness, Spec §Negations]
- [ ] CHK003 - Does each reason have at least 8 preregistered queries covering failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-001]
- [ ] CHK004 - Are the required fields of a verified evidence item fully listed? [Completeness, Spec §FR-005]
- [ ] CHK005 - Are the Phase 2 audit inputs (C03.json, review files, argument node, counterarguments section) all named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "stance" defined relative to the reason (opposes = evidence for the negation) rather than to the paper? [Clarity, Spec §Assumptions]
- [ ] CHK007 - Is "direct" defined per reason type, including R4 (reproducibility) which is not a music mechanism? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Is the base-rate counting unit (unique works per reason, preregistered only) unambiguous? [Clarity, Spec §FR-004]
- [ ] CHK009 - Are the verdict values defined with what each must carry (scope, conceded text, failing reason)? [Clarity, Spec §US2]

## Requirement Consistency

- [ ] CHK010 - Do the revised reason texts used for negation match the blind-input fields exactly? [Consistency, Spec §Context]
- [ ] CHK011 - Is the treatment of supplementary queries consistent between Clarifications and FR-004? [Consistency]
- [ ] CHK012 - Are the allowed write paths consistent between FR-010 and the plan's output list? [Consistency, Plan §Outputs]

## Acceptance Criteria Quality

- [ ] CHK013 - Can the "15 screened per query" criterion be objectively checked from the log and CSV? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is the quote-length rule (< 15 words) stated as a checkable threshold? [Measurability, Spec §SC-002]
- [ ] CHK015 - Is the sha256 match between cache and record a stated acceptance criterion? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Is the case of a needed work without OA full text addressed? [Edge Case, Spec §Clarifications]
- [ ] CHK017 - Is the case where a query returns fewer than 15 hits addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is the case where a blind hit turns out to be a C03 source addressed without breaking blinding? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is the risk of one dramatic case being presented as a trend addressed by a representativeness requirement? [Gap]

## Non-Functional (privacy, access, safety)

- [ ] CHK020 - Are key-handling rules (header only, never logged) specified? [Security, Spec §FR-010]
- [ ] CHK021 - Are forbidden sources and access methods (Semantic Scholar, paywall bypass, LLM calls) specified? [Compliance, Spec §FR-010]
- [ ] CHK022 - Is treatment of downloaded files as untrusted data specified? [Gap, Plan §Constraints]

## Notes

- Items left unchecked for the reviewer.
