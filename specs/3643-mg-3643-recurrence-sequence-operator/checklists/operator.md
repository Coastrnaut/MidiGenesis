# Operator Requirements Quality Checklist: seq_recurrence (MG-3643)

**Purpose**: Unit tests for the requirements of the sequence recurrence operator: musical correctness, metric fidelity
to CHART, determinism and catalogue governance.
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met (evaluated by the feature agent at the
lead's request, CLAUDE.md "review checklists before implement"). It does not mean the implementation is done.

## Musical correctness

- [x] CHK001 Is "in key" defined against a named scale source (the context's scale), including modes and minor keys? [Clarity, Spec §Edge Cases, FR-004]
- [x] CHK002 Is a "varied cell" quantified (five notes, no zero interval, exactly `variety` distinct absolute sizes)? [Clarity, Spec §FR-002]
- [x] CHK003 Is the sequence motion specified (step size, direction, restart after `statements`)? [Completeness, Spec §FR-003]
- [x] CHK004 Is the choice between exact and tonal transposition stated with a measurable rule (in scale, in register, first note within 2 semitones of the tonal first note)? [Clarity, Spec §FR-004]
- [x] CHK005 Is the tie-break among several qualifying exact transpositions specified? [Completeness, Spec §FR-005a, Clarifications]
- [x] CHK006 Is the phrase's register placement specified, including the octave fallback and the refusal code when nothing fits? [Coverage, Spec §FR-005a, Edge Cases]
- [x] CHK007 Are rhythm and velocity fully specified so output is reproducible from the text? [Completeness, Spec §FR-005]
- [x] CHK008 Is span clipping specified for both onsets and durations? [Edge Case, Spec §Edge Cases]
- [x] CHK009 Is chord behaviour stated explicitly (no snap), so no reader expects chord-tone placement? [Clarity, Spec §Clarifications, FR-005a]

## Metric fidelity to CHART

- [x] CHK010 Are both CHART terms defined exactly (signed 4-gram recurrence; 13-bin interval entropy over log2(13))? [Clarity, Spec §Context, Assumptions]
- [x] CHK011 Is it stated that the check computes the terms the way CHART does (lane top line, engine melody metrics), not a re-implementation? [Consistency, Spec §FR-011, Plan R1]
- [x] CHK012 Is the AC-2 pass rule measurable (gain > 0, drop <= 0.2) with seeds and parameters named? [Measurability, Spec §FR-011, SC-002]
- [x] CHK013 Is the treatment of research's fixtures defined, including failure (no edits to pass, report to the lead)? [Coverage, Spec §FR-012, Edge Cases]
- [x] CHK014 Are the dev fixtures specified (count, context, window) and kept synthetic? [Completeness, Spec §Clarifications, FR-012, Assumptions]

## Determinism

- [x] CHK015 Is determinism required for (input, parameters, seed), with stable ordering only? [Clarity, Spec §FR-007]
- [x] CHK016 Is the replay test specified with seeds and a pinned fingerprint? [Measurability, Spec §FR-009, SC-004]
- [x] CHK017 Is the seed policy declared (open: the seed chooses the cell)? [Completeness, Spec §FR-001]

## Catalogue governance

- [x] CHK018 Are id, category, role and provenance named? [Completeness, Spec §FR-001]
- [x] CHK019 Are all parameters given with unit, range, default and integer flag, consistent between spec and contract? [Consistency, Spec §FR-006, contracts/seq-recurrence-contract.md]
- [x] CHK020 Is it required that every generated catalogue file listing engines is regenerated and existing entries stay byte-identical? [Completeness, Spec §FR-008, SC-005]
- [x] CHK021 Is the Qt-free constraint stated? [Completeness, Spec §FR-013]
- [x] CHK022 Is the exactly-`variety` choice justified against the contract table's need for parameters that change output? [Assumption, Spec §Assumptions]
- [x] CHK023 Are the window indexing conventions consistent (bars 5..8 in the spec, 0-based 4..7 in the data model)? [Consistency, Spec §Clarifications, data-model.md]

## Notes

- Fixed during review: refusal code named in the spec (was only in the contract); clipping of durations; research
  fixture failure handling; seed policy; FR-004 target defined as the first note of the tonal transposition.
