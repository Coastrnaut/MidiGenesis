# Study Requirements Quality Checklist: MG-285 Human evaluation study

**Purpose**: Reviewer-owned audit of requirement quality for the human study package and analysis (consent,
blocked status, uncertainty, sample limits, offline/provenance constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Does the spec state both acceptance alternatives ("actual consented responses" or "blocked") and which one this run claims? [Completeness, Spec §Run context]
- [x] CHK002 - Are all seven requested dimensions (melody, coherence, groove, emotion, arrangement, overall preference, usability) mapped to a defined scale with a role? [Completeness, Spec §US2]
- [x] CHK003 - Are the contents of the volunteer package (information sheet, consent, instructions, questionnaire, usability questionnaire, session plan, sample-size justification) enumerated? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the prerequisites the owner must complete before collecting ratings listed (freeze v2, choose raters, build package from holdout through the sealed procedure)? [Completeness, Spec §FR-008, §FR-013]

## Requirement Clarity

- [x] CHK005 - Is the Wilcoxon variant fully specified (zero handling, ties, exact vs approximate p, sidedness)? [Clarity, Spec §FR-001]
- [x] CHK006 - Is the Holm family defined exactly, including how not-run cells are counted? [Clarity, Spec §FR-002, §FR-012]
- [x] CHK007 - Is the bootstrap resampling unit, interval type and quantile definition specified? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK008 - Is the rater-combination rule stated unambiguously and tied to a preregistration version? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Are R1/R2 wordings and roles consistent with frozen preregistration v1? [Consistency, Spec §US2]
- [x] CHK010 - Do the v2 additions avoid changing any v1 decision (only additions and explicit details)? [Consistency, Spec §FR-010]
- [x] CHK011 - Are provenance labels consistent with MG-284 (owner-run, synthetic-test, mixed)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK012 - Are the synthetic detection and null-rate thresholds quantified with replication counts? [Measurability, Spec §SC-002]
- [x] CHK013 - Is the reference-implementation tolerance stated for each statistic? [Measurability, Spec §SC-001]
- [x] CHK014 - Is "uncertainty and sample limitations reported" turned into required report fields? [Measurability, Spec §Key Entities]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are refusal paths for missing consent, partial forms, wrong provenance and unlocked exports specified with error codes? [Coverage, Spec §FR-007]
- [x] CHK016 - Are all-zero differences, ties, tiny n and missing stimuli addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is rater withdrawal before unsealing addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Provenance

- [x] CHK018 - Does the spec forbid personal data fields and free-text in forms? [Privacy, Clarifications]
- [x] CHK019 - Is the offline/Qt-free/deterministic constraint stated for the analysis? [Non-Functional, Spec §FR-011]
- [x] CHK020 - Is it explicit that the package does not claim ethics or institutional approval? [Assumption, Spec §Assumptions]
- [x] CHK021 - Is the holdout prompt set excluded from all tests and tooling outside the sealed procedure? [Gap]
- [x] CHK022 - Are added sources required to be registered with verification level and limitations, and is the unregistered Holm citation handled explicitly? [Traceability, Spec §Assumptions]

## Evidence and Regression

- [x] CHK023 - Is the human-evidence record required to stay pending and the status record to be machine-checked? [Coverage, Spec §FR-008]
- [x] CHK024 - Are regression gates for the frozen protocol (v1 hash) and MG-284 tooling named? [Regression, Spec §FR-010]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Items are for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked that no human data exist or are invented (study owner-blocked, synthetic data labelled), preregistration v2 kept as a draft with v1 byte-identical, the sealed holdout never read, metric differences reported without quality claims, and validity failures listed honestly.
