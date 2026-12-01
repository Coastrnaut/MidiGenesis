# Timing Requirements Quality Checklist: MG-513 Tempo and meter playback

**Purpose**: Reviewer-owned audit of the quality of the requirements for exact conversion, fixtures, transport position and regression preservation
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged that a requirements-quality criterion is satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead. Defaults: standard depth, reviewer audience.

## Requirement Completeness

- [x] CHK001 Are both conversion directions (tick to time, time to tick) and both position directions specified? [Completeness, Spec §FR-001..FR-003]
- [x] CHK002 Is the fixture content defined (cases, PPQ values, map shapes, probe kinds) well enough to judge coverage? [Completeness, Spec §FR-004, Data model]
- [x] CHK003 Is the transport's source of the tempo map (loaded material, not the live document) specified? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK004 Is the rounding rule for times between ticks stated once and used consistently? [Clarity, Spec §US1/AC3, Clarifications]
- [x] CHK005 Is "beat" defined for compound and odd meters (7/8, 6/8)? [Clarity, Clarifications]
- [x] CHK006 Is the display format (1-based bar and beat, 0-based tick) unambiguous? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 Is keeping the double-based functions unchanged (FR-005) consistent with "exact playback" (FR-007), and is the allowed difference stated? [Consistency, Clarifications]
- [x] CHK008 Is the meter-at-bar-boundary rule consistent with the DAW convention cited, and is the difference documented? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-004 objectively measurable (exact match, sample count, unchanged hashes)? [Measurability]
- [x] CHK010 Is the independence of the oracle from the C++ implementation stated as a requirement? [Measurability, Spec §FR-004]

## Edge Case Coverage

- [x] CHK011 Are negative inputs, out-of-bar positions, overflow and times past the last tempo change covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is behaviour specified for a tempo change that does not fall on a beat? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Evidence

- [x] CHK013 Is the Qt-free requirement traceable to a core-only test? [Traceability, Spec §FR-008]
- [x] CHK014 Is the non-goal list (tempo editing UI, ramps, MIDI clock/SMPTE) explicit? [Scope, Spec §Assumptions]
- [x] CHK015 Is it stated that onset verification is offline-buffer evidence, not listening evidence? [Assumption, Gap]

## Notes

- `/speckit-implement` reads checklist state but never changes the markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; single transport ownership, exact tempo map fixture, visible fallback, undoable program change and export-vs-preview mixer semantics cross-checked against tests.
