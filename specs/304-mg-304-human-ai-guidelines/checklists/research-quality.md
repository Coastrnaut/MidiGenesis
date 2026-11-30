# Research Quality Checklist: MG-304 Human-AI guidelines

**Purpose**: Unit tests for the MG-304 requirements (traceability, evidence honesty, coverage of Round 3 control/privacy invariants)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that
implementation is complete. Generated unchecked; defaults: depth Standard, audience lead reviewer.

## Requirement Completeness

- [ ] CHK001 - Are all 18 guidelines required to appear exactly once, with their published phase? [Completeness, Spec §FR-001]
- [ ] CHK002 - Does every matrix column (requirement, non-goal, failure case, test, owners, status, sources) have a stated non-empty rule? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the source method and stated limitations required to be recorded, not only the guideline list? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the Round 3 source fields (exact section, paraphrase, method, limits, design hypothesis, alternatives, test, feature IDs) all required? [Completeness, Spec §FR-005]
- [ ] CHK005 - Are the feature's own non-goals (no UI code, no participant study, no conformance claim) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 - Is the status vocabulary closed and is the evidence needed for "partially present (baseline)" defined? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is "test" defined so automated checks and owner walkthroughs are distinguishable? [Clarity, Gap]
- [ ] CHK008 - Is the downstream feature ID range (MG-302..MG-581) explicit? [Clarity, Spec §SC-004]

## Requirement Consistency

- [ ] CHK009 - Is the "no not-applicable rows" rule consistent with the G5/G6/G13 adaptation scenario? [Consistency, Spec §US1]
- [ ] CHK010 - Is the register extension consistent with the unchanged Round 2 coverage (165/165) rule? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001..SC-004 be verified offline without human judgement? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is each seeded defect class in SC-003 enumerated? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are requirements defined for guidelines that only partly fit an offline composition tool? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the honest handling of an inaccessible publisher page (verification level) required? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Are guideline trade-offs required to be recorded? [Coverage, Spec §FR-009]

## Round 3 invariants coverage

- [ ] CHK016 - Do the matrix requirements cover human control (approve/reject/revise, pause/cancel, draft vs accepted)? [Coverage, Gap]
- [ ] CHK017 - Do they cover lock and stale-revision protection for AI changes? [Coverage, Gap]
- [ ] CHK018 - Do they cover offline default, consent and no silent fallback / no unintended network? [Coverage, Gap]
- [ ] CHK019 - Do they cover privacy (transcripts opt-in, no credentials in workspace)? [Coverage, Gap]
- [ ] CHK020 - Do they cover truthful status (no invented progress/ETA) and durability of AI outputs? [Coverage, Gap]
- [ ] CHK021 - Do they cover keyboard access and non-colour cues for AI proposal display? [Coverage, Gap]

## Evidence honesty

- [ ] CHK022 - Is it required that no row or sentence presents design intent as observed user evidence? [Clarity, Spec §FR-003, §US3]
- [ ] CHK023 - Are paraphrase-only and no-PDF constraints stated? [Completeness, Spec §NFR-002]
- [ ] CHK024 - Is the assumption that downstream owners may refine the mapping documented? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
