# Plan Marks Checklist: The song's plan comes back from its MIDI file (MG-3923)

**Purpose**: Unit tests for the requirements: round-trip fields, default bytes, the malformed mark, the planted fault, the option's contract
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all section fields and all motif fields that must round-trip listed? [Completeness, Spec §FR-001] — met: FR-001 lists label, type, start, bars, energy, tension and id, degrees, durations, provenance
- [x] CHK002 - Is it stated which exports turn the plan marks on (which command, which formats, which option)? [Gap, Spec §FR-001] — met: FR-001 now names studio export --song-marks, --format mid and the package full_composition.mid (added in this review)
- [x] CHK003 - Are the chords and roles (already carried) named among the five fields compared after the round trip? [Completeness, Spec §SC-001] — met: SC-001 names chords, energy, tension, motifs, roles

## Requirement Clarity

- [x] CHK004 - Is "equal" defined for energy and tension (exact, not close)? [Clarity, Spec §FR-002, Clarifications] — met: FR-002 and Clarifications: exactly equal
- [x] CHK005 - Is the start of a restored section defined? [Clarity, Spec §FR-002] — met: FR-002: the bar at the mark tick
- [x] CHK006 - Is the reference for "byte-identical to today" named? [Clarity, Spec §US1/AC2, SC-002] — met: SC-002: compositionToSmf alone for the same song

## Requirement Consistency

- [x] CHK007 - Do the fallback to plain markers (FR-002) and the edge case "plan marks give the sections" agree? [Consistency, Spec §FR-002, Edge Cases] — met: FR-002 (readable marks replace markers, else markers) agrees with Edge Cases
- [x] CHK008 - Does the warning in FR-003 match the one in US1/AC3 (code, place)? [Consistency, Spec §FR-003, US1/AC3] — met: FR-003 import.plan_mark_ignored with track and tick; US1/AC3 names the mark place; consistent

## Scenario and Edge Case Coverage

- [x] CHK009 - Is the song with no sections and no motifs covered? [Coverage, Spec §Edge Cases] — met: Edge Cases: no plan mark is written
- [x] CHK010 - Is the planted fault defined with what it changes and that the check must fail? [Coverage, Spec §FR-005, US1/AC4] — met: FR-005 and US1/AC4: energy reset, check fails

## Dependencies and Assumptions

- [x] CHK011 - Is the reliance on the existing plan-mark format and reader (MG-2723) stated? [Dependency, Gap] — met: Assumptions now name MG-2723 (added in this review)
- [x] CHK012 - Is the change to the song-marks option's meaning recorded as a contract change with its catalogue update? [Assumption, Gap] — met: Assumptions now record the contract change and catalogue update (added in this review)

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
