# Requirements Quality Checklist: Theme recurrence for MGL songs (MG-615)

**Purpose**: Reviewer audit of the MG-615 requirements (acceptance, regression, invariants, determinism, evidence)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Depth: standard; audience: lead reviewer at merge.

## Requirement Completeness

- [x] CHK001 - Is the set of MGL constructs that become project motifs (THEME and PHRASE, played vs declared) fully specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the contents of a registered motif (id, degrees, durations, provenance) each defined? [Completeness, Spec §FR-002]
- [x] CHK003 - Is it specified which notes must remain untagged (engine output, patches, imported MIDI)? [Completeness, Spec §FR-004]
- [x] CHK004 - Are all conditions that yield "unknown" listed with their reasons? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the required content of the metric explanation (theme name, section count) stated? [Completeness, Spec §FR-006]
- [x] CHK006 - Is the catalogue/definition update for the metric required? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 - Is "main theme" defined unambiguously, including the tie-break rule? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK008 - Is the registration order of motifs defined precisely enough to be deterministic? [Clarity, Spec §FR-001]
- [x] CHK009 - Is the mapping of chromatic pitches and rests to degrees stated? [Clarity, Assumptions]
- [x] CHK010 - Is "section contains the theme" defined (note onset inside the section's bar range)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK011 - Is the main-theme rule consistent with existing single-motif results (song engine, metric fixtures) staying unchanged? [Consistency, Spec §US3]
- [x] CHK012 - Are the non-goals (no grammar change, no pattern discovery) consistent with the functional requirements? [Consistency, Spec §Non-goals]
- [x] CHK013 - Does the decompiler lossy-count assumption agree with the round-trip expectations of earlier MGL features? [Consistency, Assumption]

## Acceptance Criteria Quality

- [x] CHK014 - Is the corpus acceptance (pop song, seed, threshold 0.3 and expected 3 of 10) stated measurably? [Measurability, Spec §SC-001]
- [x] CHK015 - Is "untagged imported MIDI reports unknown" testable, including composite exclusion? [Measurability, Spec §SC-002]
- [x] CHK016 - Is the fixture-hash requirement explicit about which hashes must stay (MIDI) and which may change (score/project) with a recorded reason? [Measurability, Spec §FR-008, §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are muted cells, unplayed themes and all-rest themes addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are locked base notes and patch edits after tagging addressed (lock/revision invariants)? [Coverage, Spec §Edge Cases]
- [x] CHK019 - Is the THEME-plus-ENGINE track case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is the multi-theme (verse tune plus hook) scenario covered by a requirement? [Coverage, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK021 - Is the Qt-free, network-free core constraint stated? [NFR, Spec §NFR-001]
- [x] CHK022 - Is determinism (same plan and seed give identical motifs and tags) required? [NFR, Spec §NFR-002]
- [x] CHK023 - Is persistence of motifs and tags through project files and workspace revisions specified (durability)? [NFR, Clarifications]
- [x] CHK024 - Is the performance expectation bounded objectively? [Measurability, Spec §NFR-003]

## Dependencies, Assumptions and Evidence

- [x] CHK025 - Is the research evidence (EP-3, TRIAL finding 5) cited as the source of the requirement? [Traceability, Spec header]
- [x] CHK026 - Is the predecessor (MG-614) divergence documented? [Dependency, Spec header]
- [x] CHK027 - Are shared-file risks with parallel MGL grammar/engine work (MG-619, MG-621) acknowledged? [Dependency, Plan §Structure]
- [x] CHK028 - Is a test-first red-phase evidence requirement stated? [Traceability, Plan §Constitution]

## Notes

- Items are left unchecked for the lead (Round 5 agent rule). `/speckit-implement` reads, never changes, these markers.
