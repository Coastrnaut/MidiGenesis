# Build Requirements Quality Checklist: Counterfactual planted-fault critique harness

**Purpose**: Merge-gate review of the MG-748 requirements (completeness, clarity, consistency, R6-061 exit semantics,
traceability, determinism, frozen-table integrity)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the code is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is each of the six fault classes defined precisely enough (target track, edited notes, edit rule) to plant without judgement? [Completeness, Spec §FR-001, Plan §D1]
- [x] CHK002 Are all label fields listed with their meaning and units (1-based inclusive bars)? [Completeness, Spec §FR-001, Plan §D2]
- [x] CHK003 Are the mapping table's contents (per class metric ids, guard-fact names, guard bands) specified? [Completeness, Spec §FR-002, Plan §D3]
- [x] CHK004 Is every arm's finding source and slice kind specified, including the mock arm's text form? [Completeness, Spec §FR-003, Plan §D4]
- [x] CHK005 Are per-arm summary fields (recall, persistence rate, mean baseline, points away, carry-through) defined? [Completeness, Spec §Key Entities, Plan §D7]

## Requirement Clarity

- [x] CHK006 Is "mention" defined with an exact overlap rule (widening by one bar) and the track rule for all-track findings? [Clarity, Spec §FR-004]
- [x] CHK007 Is the random-locator baseline defined as a formula (uniform start bars, widths kept, counted findings only)? [Clarity, Spec §FR-005, Plan §D6]
- [x] CHK008 Is "persistence" defined as the same test on the original song, and is the persistence rate's denominator stated? [Clarity, Spec §FR-004, Plan §D7]
- [x] CHK009 Is the role of the expected metric "family" (spec Clarifications) reconciled with "expected metric ids" in the FRs? [Ambiguity, Spec §Clarifications, Spec §FR-004]

## Requirement Consistency

- [x] CHK010 Is the baseline method consistent between the spec (exact) and the E47 entry (1,000 permutations), with the deviation recorded? [Conflict, Spec §FR-005, Plan §D9]
- [x] CHK011 Are the arm names and thresholds the same in spec, plan and contract? [Consistency, Spec §FR-003, Contract]
- [x] CHK012 Is the guard arm's not-applicable handling (classes without guard facts) consistent with the summaries' denominators? [Consistency, Plan §D3, Plan §D7]

## Error and Exit-Code Semantics (R6-061)

- [x] CHK013 Is every failure mode mapped to an error code and exit (usage 2, io 3, validation 5, song errors kept)? [Completeness, Spec §FR-006, Contract]
- [x] CHK014 Is the distinction between skipped pairs (outcome `incomplete`, exit 0) and errors stated? [Clarity, Spec §FR-006, Spec §Edge Cases]
- [x] CHK015 Is the changed-mapping refusal's code and exit stated, and does it occur before any arm runs? [Clarity, Spec §FR-002, Plan §D3]

## Determinism and Frozen-Table Integrity

- [x] CHK016 Is byte-identical planting and output required, with the sources of nondeterminism excluded (clock, path, machine)? [Measurability, Spec §FR-007, Spec §SC-003]
- [x] CHK017 Is the seed source and its default specified? [Gap, Plan §D8]
- [x] CHK018 Is it specified how the frozen hash is computed (bytes, line endings) and where the table lives? [Clarity, Spec §FR-002, Plan §D3]

## Scenario and Edge Case Coverage

- [x] CHK019 Are skip reasons enumerated (too_short, no_bass, no_chords, no_track, no_eligible_window)? [Coverage, Spec §Edge Cases, Plan §D1]
- [x] CHK020 Is the behaviour defined for an arm with no counted findings (mention false, baseline 0)? [Edge Case, Spec §Edge Cases]
- [x] CHK021 Are locked notes and tracks excluded from edits? [Coverage, Gap]

## Non-Functional, Traceability, Dependencies

- [x] CHK022 Are offline, 0 USD and mock-labelling requirements stated and measurable? [Measurability, Spec §FR-008, Spec §SC-004]
- [x] CHK023 Are the two named tests and the evidence files traceable to FRs and SCs? [Traceability, Spec §FR-009, Spec §SC-005]
- [x] CHK024 Are dependencies on MG-723/741/747 and on the shipped critic, localisation and guard facts stated? [Dependency, Spec §Assumptions, Plan §Technical Context]
