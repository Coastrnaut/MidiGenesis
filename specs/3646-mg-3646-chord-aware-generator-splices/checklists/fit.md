# Fit Requirements Quality Checklist: Chord-aware generator output for splices

**Purpose**: Unit tests for the requirements of the chord fit, plan sources, refusals, report, determinism and byte-identity
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Is "strong beat" defined by exact beat positions per metre? [Completeness, Spec §FR-005]
- [x] CHK002 Are the target pitch sets for strong-beat and other notes both specified? [Completeness, Spec §FR-005]
- [x] CHK003 Is the tie rule between two equally near pitches stated? [Clarity, Spec §FR-005]
- [x] CHK004 Is the collision rule (a pitch already starting at the same tick) specified? [Edge Case, Spec §FR-005]
- [x] CHK005 Are all four plan sources (given, diatonic, declared, estimated) defined with when each applies? [Coverage, Spec §FR-002..FR-004]
- [x] CHK006 Is the triad estimate defined (candidates, weighting, tie order, empty bar)? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK007 Is the key source for a chart without KEY specified? [Gap closed, Spec §Clarifications]
- [x] CHK008 Is what the fit must not change (timing, duration, velocity, note count) stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK009 Is the plan syntax (separator, roman versus symbol, one per bar, cycling) unambiguous? [Clarity, Spec §FR-002]
- [x] CHK010 Is the stdout line format given exactly, including percussion? [Clarity, Spec §FR-007]
- [x] CHK011 Are the report fields, including the meaning of a moved note's index, defined? [Clarity, Spec §FR-007, data-model]
- [x] CHK012 Is the time origin of a fitted parent preview defined? [Clarity, Spec §Clarifications, FR-013]

## Requirement Consistency

- [x] CHK013 Do the spec's stdout line and the CLI contract agree? [Consistency, Spec §FR-007, contracts/cli.md]
- [x] CHK014 Do the refusal lists in Edge Cases, FR-011 and the contract agree (including generate needing no --key)? [Consistency]
- [x] CHK015 Is the diatonic default consistent with the practice context's shape (1-6-3-7)? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK016 Are chord-tone and scale-tone shares quantified (100%)? [Measurability, Spec §SC-001]
- [x] CHK017 Is the splice check stated as a concrete rule rather than Music's private tools? [Measurability, Spec §Assumptions, SC-002]
- [x] CHK018 Is determinism measurable (byte-identical output and report)? [Measurability, Spec §FR-006, SC-003]
- [x] CHK019 Is byte-identity bounded by an explicit list of the new options? [Measurability, Spec §FR-010, SC-004]

## Scenario and Edge Case Coverage

- [x] CHK020 Are natural minor, harmonic minor and major all covered? [Coverage, Spec §US1, SC-001]
- [x] CHK021 Are percussion output, MIDI range edges and metre changes addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK022 Is every refusal tied to exit code 5, a named code and "nothing written"? [Exception Flow, Spec §FR-011]
- [x] CHK023 Is the plan length bounded? [Edge Case, Spec §FR-011]

## Dependencies and Assumptions

- [x] CHK024 Are the boundaries with accept.py guards (register, velocity) stated? [Assumption, Spec §Assumptions]
- [x] CHK025 Is the Qt-free, stable-sort constraint recorded? [Constitution, Spec §FR-012]

## Notes

- Fixed during review: FR-007 now matches the contract's per-track line; FR-011 names the codes, the 64-entry bound and
  "no MIDI and no report"; the contract drops a generate refusal that could never happen (generate always has a key).
