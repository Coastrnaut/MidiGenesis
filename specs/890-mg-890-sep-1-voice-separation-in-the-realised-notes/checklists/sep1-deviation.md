# Requirements Quality Checklist: sep/1 in the cadence checker and seam deviation 3 (MG-890)

**Purpose**: Unit tests for the requirements of MG-890: rule fidelity to theory v2 V7, byte identity, report fields,
deviation ordering and research's binding conditions
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Depth: standard; audience: reviewer at merge (lead) and the implementing agent.

## Rule fidelity to V7

- [x] CHK001 - Is the line-assignment rule stated precisely enough to compute a line for every note, including held notes and notes struck together? [Clarity, Spec §FR-003]
- [x] CHK002 - Is the tie rule for equal pitches at one onset stated and labelled as a reading rather than V7 text? [Clarity, Spec §FR-003, R-890-1]
- [x] CHK003 - Is "sounding at an onset" defined (interval convention, zero-duration notes)? [Clarity, Spec §Clarifications]
- [x] CHK004 - Is the monophonic-line rule (a note ends at the line's next onset) stated with its source (RD-V2-6)? [Traceability, Spec §FR-004]
- [x] CHK005 - Is the voice-order placement of lines defined for both declared and undeclared orders? [Completeness, Spec §FR-005]
- [x] CHK006 - Are the bass and top readings on separated voices defined, including a resting lowest line? [Completeness, Spec §FR-006, US2-3]
- [x] CHK007 - Is the scope of separation (which tracks; percussion excluded; non-overlapping tracks untouched) stated? [Coverage, Spec §FR-003, Edge Cases]
- [x] CHK008 - Is it explicit that cadence rules stay theory version 1 and only the V7 separation step is taken from version 2? [Consistency, Spec §FR-006, FR-011]

## Byte identity and unchanged results

- [x] CHK009 - Is default-option byte identity required for every input and both modes? [Completeness, Spec §FR-002]
- [x] CHK010 - Is "the 10 monophonic songs unchanged" stated as a measurable comparison (which fields equal, which may differ)? [Measurability, Spec §FR-010, SC-002]
- [x] CHK011 - Is "dev fixtures byte-identical" tied to named test suites? [Traceability, Spec §US3-2, SC-003]
- [x] CHK012 - Is the guard's independence from separation (input notes before separation) stated? [Consistency, Spec §FR-009]

## Report fields

- [x] CHK013 - Are all new report fields named with values and presence conditions (only with sep/1)? [Completeness, Spec §FR-007, data-model]
- [x] CHK014 - Is the per-finding `separation` condition and the `composition_tracks` shape defined? [Clarity, Spec §FR-008]
- [x] CHK015 - Is the scope value under sep/1 defined so the seam consumer rule treats separated songs as in scope? [Consistency, Spec §FR-007, research R6]
- [x] CHK016 - Is the seam report change specified as additive with `cadence_theory` unchanged? [Clarity, Spec §FR-011]

## Deviation 3 and ordering

- [x] CHK017 - Are all deviation 3 fields listed with their sources (old = deviation 2 new, new = edited contract hash)? [Completeness, Spec §FR-012, contracts/seam-deviation-3.md]
- [x] CHK018 - Is the ordering (deviation commit with owner approval before any code commit; code map last; no other field changes) stated unambiguously? [Clarity, Spec §FR-013, plan Implementation order]
- [x] CHK019 - Is it stated that the owner approval date is filled only from the actual approval and that implement is gated by an unticked task? [Completeness, Spec §FR-013]
- [x] CHK020 - Is the freeze-script count pin change and the new negative case specified? [Completeness, Spec §FR-018]
- [x] CHK021 - Is the contract wording change described concretely enough for the owner to approve a fixed text? [Clarity, contracts/seam-deviation-3.md]

## Research conditions

- [x] CHK022 - Is research condition 1 (parameters only from V7 text and R6-004 plans) a requirement, with the allowed supporting texts named? [Completeness, Spec §FR-016]
- [x] CHK023 - Are conditions 2 and 3 (no measure on boundary-aware output; MG-891 condition 5) stated with what remains allowed (default mode)? [Clarity, Spec §FR-017]
- [x] CHK024 - Are conditions 4 and 5 (audit citation f78d630db and cut-off; rescan after a day) stated with a concrete time limit? [Measurability, Spec §FR-014, FR-015]
- [x] CHK025 - Is the E17 acceptance (14 songs in scope, 10 unchanged) and the fallback (10-song E17) stated? [Coverage, Spec §SC-001, Context, Assumptions]

## Dependencies, exceptions and edge cases

- [x] CHK026 - Is the dependency on MG-885 (chain predecessor) and the shared-helper rule with MG-877 documented? [Dependency, Spec §Assumptions, FR-020]
- [x] CHK027 - Is the owner-decline path defined? [Exception Flow, Spec §FR-021]
- [x] CHK028 - Are edge cases (only voice track separated, thinning chords, percussion overlap, polyphonic + unquantised) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK029 - Are the Qt-free, offline and zero-spend constraints stated? [Non-Functional, Spec §FR-020, Assumptions]
- [x] CHK030 - Is the relation to MG-769 (freeze precondition) stated? [Dependency, Spec §Context, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Review 2026-12-06 (feature agent, before /speckit-tasks): 30/30 met after two fixes. CHK010/CHK014: FR-008 required
  `composition_tracks` on every sep/1 finding, which contradicted FR-010 (findings without a line byte-identical) on
  declared-order fixtures; now added only when an outer voice is a line (spec FR-008 and clarification, data model,
  contract, research R6). CHK006: User Story 2 scenario 3 now says a resting lowest line is handled exactly as MG-753
  handles a resting lowest voice (bass none).
