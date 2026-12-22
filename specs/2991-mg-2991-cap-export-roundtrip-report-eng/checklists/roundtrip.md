# Round-trip Requirements Quality Checklist: Export round-trip report (MG-2991)

**Purpose**: Unit tests for the requirements of the report, the intent checks, legato recovery and the reject run
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; not that code is done.

## Requirement Completeness
- [x] CHK001 - Are both files of the round trip (score, full MIDI) named as targets? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the fields of a diagnostic (kind, part, bar, detail) specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all three intent checks defined with a kept rule? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the case of a format that cannot carry a check (MIDI articulation) specified? [Completeness, Spec §FR-002]
- [x] CHK005 - Is the CLI output named? [Completeness, Clarifications]

## Requirement Clarity
- [x] CHK006 - Is "expressive intent" defined by the three checks rather than left open? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the note matching rule quantified (a 1/32 note)? [Clarity, Spec §FR-004]
- [x] CHK008 - Are the dynamics levels behind loudness pairs named (ppp..fff of MG-1266)? [Clarity, Spec §FR-003]
- [x] CHK009 - Is it stated that equal read-back velocities across levels count as not kept? [Clarity, Spec §FR-003]
- [x] CHK010 - Is the end mark of a legato run named ("ord.") and placed (first non-legato voice-1 onset)? [Clarity, Spec §FR-005]

## Requirement Consistency
- [x] CHK011 - Do losses and intent stay separate (a known loss never fails intent)? [Consistency, Clarifications, Spec §FR-002]
- [x] CHK012 - Is the opt-in rule consistent with "MIDI bytes never change" and goldens? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality
- [x] CHK013 - Is each planted broken score tied to the check that must fail? [Acceptance, Spec Story 2, Spec §SC-002]
- [x] CHK014 - Are the success criteria countable? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage
- [x] CHK015 - Are empty songs, drum parts and unmatched notes addressed? [Edge Case, Spec Edge Cases]
- [x] CHK016 - Is a score that cannot be read back covered (read_back ok false with the error)? [Exception, Spec §Key Entities]

## Non-Functional
- [x] CHK017 - Is determinism with no paths or times required? [NFR, Spec §FR-007]
- [x] CHK018 - Is the Qt-free, offline nature of the core function stated? [NFR, Plan Constitution Check]
