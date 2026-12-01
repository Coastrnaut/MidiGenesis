# Streaming Requirements Quality Checklist: MG-519 Streaming preview

**Purpose**: Reviewer audit of the requirements quality for chunked worker rendering, cancellation, underrun reporting, latency measurement, memory bounds and regressions
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Is the scope of streaming (which songs, which instrument sources, which threshold) fully specified? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 Are all cancellation triggers enumerated (stop, seek, new owner, invalidation, release, destruction)? [Completeness, Spec §FR-004]
- [x] CHK003 Are all reported statistics named, including the distinction between startup wait and underruns? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK004 Is the behaviour of the playhead during an underrun specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 Is "no GUI block" defined in a verifiable way (start call returns before the full render completes)? [Clarity, Spec §SC-001]
- [x] CHK006 Is "measured latency" defined precisely and separated from device output latency? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK007 Are chunk size, chunks ahead and the threshold quantified with defaults? [Clarity, Spec §FR-001, §FR-003]

## Requirement Consistency

- [x] CHK008 Are the MG-512 transport semantics (stop resets to 0 and silences, seek, pause) consistent with streamed playback? [Consistency, Spec §US2]
- [x] CHK009 Is the MG-517 meter behaviour for streamed audio consistent with "no simulated activity"? [Consistency, Spec §Edge Cases]
- [x] CHK010 Is the MG-518 cache relation (streams not cached) stated without conflict? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Is sample identity between the streamed and whole renders measurable (0 differing samples)? [Measurability, Spec §SC-002]
- [x] CHK012 Is the cancellation time bound (2 s) measurable on any host? [Measurability, Spec §SC-003]
- [x] CHK013 Is the memory bound expressed so that it can be computed from the stream options? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 Are render errors in the middle of a stream covered (stream ends, error reported, nothing shown as playing)? [Exception Flow, Spec §Edge Cases]
- [x] CHK015 Are loops and seeks beyond the end covered? [Edge Case, Spec §Edge Cases, §Clarifications]
- [x] CHK016 Is the SoundFont backend exclusion and its rationale (backend lifetime) documented? [Assumption, Spec §Edge Cases]

## Invariants, Privacy, Network and Evidence

- [x] CHK017 Is it explicit that streaming never changes the song, persists data or uses the network? [Completeness, Spec §FR-008]
- [x] CHK018 Is prior regression coverage required (whole-render outputs and hashes unchanged, short songs unchanged)? [Coverage, Spec §Edge Cases, Gap]
- [x] CHK019 Is it stated that device latency and audible dropouts are owner-pending and not claimed? [Assumption, Spec §Assumptions]
- [x] CHK020 Are user-visible status texts (streaming, underruns) specified for the studio, with no new controls that need keyboard access? [Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note: CHK018 and CHK020 were gaps. The plan keeps `render()` byte-identical (existing audio tests are the regression oracle) and reports streaming and underruns through the transport description in the status bar, adding no new controls. Boxes remain for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured-only meters, bounded keyed cache, worker streaming with underrun counts and stuck-note-free audition cross-checked against tests.
