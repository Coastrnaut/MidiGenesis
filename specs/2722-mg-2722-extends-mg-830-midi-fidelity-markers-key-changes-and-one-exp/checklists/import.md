# Import Warnings Checklist: MG-2722

**Purpose**: Requirement quality for the two import warnings, the residual proofs and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item met.

## Requirement Completeness

- [x] CHK001 Is "duplicated note" defined with its scope (file track, channel, still sounding)? [Completeness, Spec §FR-001]
- [x] CHK002 Are all conditions of an untrusted key listed (C major, from a signature, tick 0, no mg:key text, minimum notes, share)? [Completeness, Spec §FR-002]
- [x] CHK003 Is the content of each warning (track, tick, value, message) specified? [Completeness, data-model.md]
- [x] CHK004 Are the existing zero-length and unmatched note reports named with their codes? [Completeness, Spec §US1 AS5]

## Requirement Clarity

- [x] CHK005 Are the thresholds quantified (16 onsets, 70%) and is the share's denominator stated (onsets off channel 10)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 Is "unchanged imported song" stated measurably (same notes, same key, same other warnings)? [Clarity, Spec §FR-001, FR-003]
- [x] CHK007 Is it clear which settled key the check reads when tracks disagree? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Do the edge cases about drums agree with FR-002's denominator? [Consistency, Spec §Edge Cases]
- [x] CHK009 Is the scope kept apart from MG-2723 (plan marks are cited, not changed)? [Consistency, Spec §Scope and split]

## Acceptance Criteria Quality

- [X] CHK010 Does each built warning have a positive and a planted negative fixture? [Measurability, Spec §SC-001] (reader acac, 2026-12-23: wrong, duplicate_note had no planted negative and SC-001's two positive key fixtures were not named; SC-001 repaired, awaits a new reading) (gate 4c review 2026-12-25: met on second look: SC-001 now names the two positive and five negative key fixtures, and Clarifications add the duplicate-note negative (one pitch on two channels and again after its note-off))
- [x] CHK011 Does each residual proof name its test case and the feature it relies on? [Traceability, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are restrike after note-off, other-channel doubling and later key changes addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 Are the files with mg:key text and with too few notes covered as negatives? [Coverage, Spec §US1 AS3]

## Split and Dependencies

- [x] CHK014 Is each item left for the split named with its reason and the existing feature it touches? [Completeness, Spec §Scope and split]
- [x] CHK015 Are the unbuilt test ids (ac01, ac02) stated as not built here? [Clarity, Spec §FR-004]
- [x] CHK016 Are offline, no-provider and Qt-free constraints stated? [Non-functional, Spec §FR-005]
