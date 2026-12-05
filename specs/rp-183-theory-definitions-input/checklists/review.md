# Research Input Review Checklist: Theory definitions research input for MG-725 (RP-183)

**Purpose**: Unit tests for the requirements of RP-183 (source provenance, definitional precision, hard negatives,
boundary rules) before tasks and implementation.
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the deliverable
is written. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are all 10 entries (9 rules plus key finding) enumerated by name so coverage can be counted? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the definitional elements each rule must state (voices, onsets, rests, ties, compound intervals, motion classes) listed? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the seven hard negatives named exactly as MG-725 names them? [Completeness, Spec §FR-006, User Story 2]
- [x] CHK004 - Are the six key classes and the contradiction cases required in the fixture proposal? [Completeness, Spec §FR-009, SC-004]
- [x] CHK005 - Does the key-finding requirement name all four parts (values with sources, procedure, ties and ambiguity, derivation)? [Completeness, Spec §FR-007]
- [x] CHK006 - Is the README content (status, use, limitations, sources) specified? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 - Is "access status" defined with explicit values (read in full from an open copy vs metadata only)? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the recommendation marker text fixed ("recommendation, engineering decides")? [Clarity, Spec §FR-004]
- [x] CHK009 - Is the worked-example notation fixed (meter, bar/beat origin, pitch naming, voice names)? [Clarity, Clarifications]
- [x] CHK010 - Is "GAP" handling for unverifiable values stated so no value can be filled from memory? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK011 - Is "derived from an existing piece" excluded in a way a reviewer can judge (constructed by parameters only)? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK012 - Is the count of rules consistent between FR-001 (10 entries), SC-001 and SC-004 (9 rules plus key classes)? [Consistency]
- [x] CHK013 - Do the Assumptions about non-Huron sources agree with the Clarifications answer on cited textbooks? [Consistency, Assumptions]
- [x] CHK014 - Is the sources-register decision consistent between Clarifications, FR-010 and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK015 - Can each success criterion be checked by counting or parsing, without judgement about musical quality? [Measurability, Spec §SC-001..SC-006]
- [x] CHK016 - Is the file-boundary criterion measurable from the diff? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are rules not defined precisely by sources required to carry an explicit convention label? [Edge Case, Spec Edge Cases]
- [x] CHK018 - Are same-name-different-profile pitfalls between implementations required to be reported? [Edge Case, Spec Edge Cases]
- [x] CHK019 - Are ties and unison crossings addressed? [Edge Case, Spec Edge Cases]

## Non-Functional, Boundaries and Provenance

- [x] CHK020 - Are the prohibited areas (src, tests, build files, specs/mg-*, docs/lab/engineering, docs/lab/round6, paper ledger, manuscript, MG ids, tooling scripts) stated? [Boundary, Spec §FR-011]
- [x] CHK021 - Are quote-length and no-copied-music limits stated? [Provenance, Spec §FR-012]
- [x] CHK022 - Are open-access-only and no-paywall-bypass rules stated, with the API call budget? [Provenance, Assumptions, Plan Constraints]
- [x] CHK023 - Is it stated that engineering owns the final schema, spec and freeze (this is input only)? [Assumption, Spec Input, Contract]

## Notes

- Items are evaluated right after generation (lesson 2026-12-03); failing items are fixed in spec or plan before ticking.
