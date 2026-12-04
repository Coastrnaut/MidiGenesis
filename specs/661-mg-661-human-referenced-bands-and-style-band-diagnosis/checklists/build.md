# Build Requirements Quality Checklist: Human-referenced bands and style-band diagnosis

**Purpose**: Merge-gate review of requirement quality (build domain set: completeness, clarity, consistency, error and
exit-code semantics, traceability, constraints)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including negative cases for each refusal code? [Completeness, Spec §US1-US3]
- [ ] CHK002 - Is the pre-listed reference set defined so that membership can be decided mechanically (which records, which links)? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the fields every band must carry (source key, measure, quote, locator, numbers) fully enumerated? [Completeness, Spec §FR-003, Key Entities]
- [ ] CHK004 - Are requirements defined for the case where no source yields a matching measure (empty production band set)? [Coverage, Spec §Edge Cases, Assumptions]
- [ ] CHK005 - Is the behaviour for a malformed band file specified, including that no partial band set is used? [Edge Case, Spec §Edge Cases]
- [ ] CHK006 - Are the diagnosis output fields and both labels specified for every entry status, including unknown values? [Completeness, Spec §FR-005]
- [ ] CHK007 - Are all genre-specialist range targets enumerated as soft and the categorical ones as not soft? [Completeness, Spec §FR-006, US3]
- [ ] CHK008 - Is the deliverable document's required content listed? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK009 - Is "definition matches" defined with objective criteria (numerator, denominator, note population) rather than judgement? [Clarity, Spec §Assumptions, Clarifications]
- [ ] CHK010 - Is "quotes numbers" defined objectively for selecting reference links? [Clarity, Plan §Assumptions]
- [ ] CHK011 - Are "soft", "deviation" and "penalty" quantified (formula, 10% info band, 25% full penalty)? [Clarity, Spec §FR-006]
- [ ] CHK012 - Is the order in which refusal checks apply stated, so exactly one code is produced per refused band? [Clarity, Spec §FR-003]
- [ ] CHK013 - Is the band scale (normalized 0..1 and conversion of quoted percentages) defined? [Clarity, Plan §Assumptions]

## Requirement Consistency

- [ ] CHK014 - Do the refusal codes and their order agree across spec, plan, data model and contract? [Consistency, Spec §FR-003, Plan §D2]
- [ ] CHK015 - Are the Clarifications (no downloads, frozen mapping only, offline) reflected in the functional requirements and plan assumptions without contradiction? [Consistency, Spec §Clarifications, FR-001, FR-002, FR-008]
- [ ] CHK016 - Is the statement that the genre specialist never refuses because of a range consistent with the existing categorical penalties (meter, key, roles)? [Consistency, Spec §FR-006, US3]
- [ ] CHK017 - Does the plan's empty production band set agree with the spec's success criteria (SC-001..SC-003 still checkable)? [Consistency, Plan §Summary, Spec §SC]

## Error and Exit-Code Semantics

- [ ] CHK018 - Is it stated that the feature adds no new exit codes and that refusals are diagnostic codes in results, not process failures? [Gap, Plan §Technical Context]
- [ ] CHK019 - Are the diagnostic code names product-facing, unique and namespaced (`style_band.*`)? [Clarity, Spec §FR-003]

## Traceability

- [ ] CHK020 - Does every acceptance scenario map to one of the named tests (core.r6_style_bands, core.r6_genre_soft_ranges, governance.r6_style_band_sources)? [Traceability, Spec §US1-US3]
- [ ] CHK021 - Is the evidence location (`.autonomy/evidence/MG-661/`, test logs) named? [Traceability, Gap]
- [ ] CHK022 - Is each band traceable to a lit record entry (record path and link key, cache hash)? [Traceability, Spec §FR-001, Plan §D1]

## Constraints

- [ ] CHK023 - Is the Qt-free core requirement stated for the analysis and orchestration changes? [Constraint, Spec §FR-008]
- [ ] CHK024 - Are offline default, zero outbound connections and 0 USD stated? [Constraint, Spec §FR-008, Clarifications]
- [ ] CHK025 - Is it stated that no corpus or copyrighted material is copied (published statistics only) and no credentials or private data enter evidence? [Constraint, Gap]
- [ ] CHK026 - Is `python -I` required for the governance script? [Constraint, Plan §Technical Context]

## Notes

- Generated for the S4.1 review; items stay unticked until reviewed.
