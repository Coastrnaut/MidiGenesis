# Build Checklist: Album motif map with chance baseline

**Purpose**: Requirement-quality review of MG-703 before tasks (merge gate depth)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then scenarios, negative cases included (no album, no motifs, short motif, no song version, Qt-free host)? [Completeness, Spec §US1-US3]
- [x] CHK002 - Are all reported fields of an occurrence listed (song, track, voice, section, bar, beat, last bar, form, type, semitones)? [Completeness, Spec §FR-001]
- [x] CHK003 - Is each planted form/type named with its expected detection result? [Completeness, Spec §US1, §SC-001]
- [x] CHK004 - Is the chance procedure specified fully (pool, draw length, rhythm, forms, counting rule, draws, seed)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "whole-motif use" defined, and is it the same for observed and chance counts? [Clarity, Spec §FR-003, §FR-004]
- [x] CHK006 - Is "chance band" defined with an exact rule (distribution, quantile) and the verdict boundary stated (equal = within)? [Clarity, Spec §FR-005, §US2.4]
- [x] CHK007 - Is "songs that never used the motif" given a concrete fixture definition (unrelated frozen songs)? [Clarity, Spec §SC-002]
- [x] CHK008 - Is the meaning of a single-song find above chance quantified (0.05)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK009 - Do the clarifications (song and note-list inputs, one detector library) agree with FR-002 and FR-009? [Consistency]
- [x] CHK010 - Do plan Assumptions (fixtures built in the test, all-voices pool) agree with the spec? [Consistency, Plan §Assumptions]
- [x] CHK011 - Is the treatment of duplicate finds across forms consistent between Edge Cases and the plan? [Consistency, Spec §Edge Cases]

## Error and Exit-Code Semantics

- [x] CHK012 - Are outcomes (`mapped`, `no_motifs`) in `result.outcome` with exit 0 and only existing error codes used? [Consistency, Spec §FR-007]
- [x] CHK013 - Is the short-motif case reported in the result rather than as an error? [Clarity, Spec §US1.3]

## Acceptance Criteria and Traceability

- [x] CHK014 - Does every acceptance scenario map to one of `core.r6_album_motif_map`, `core.r6_album_motif_chance`, `cli.r6_album_motif_map`? [Traceability]
- [x] CHK015 - Are the evidence files and exact ctest line named? [Traceability, Spec §FR-011]
- [x] CHK016 - Are all success criteria measurable (counts, byte comparison, 100%)? [Measurability, Spec §SC-001-004]

## Constraints

- [x] CHK017 - Are offline, read-only, no credentials/personal data/paths and Qt-free core stated? [Non-Functional, Spec §FR-009]
- [x] CHK018 - Is it stated that figures are measurements against chance, not quality judgements? [Constraint, Spec §FR-010]
- [x] CHK019 - Is a run-time bound stated for the chance baseline so tests stay bounded? [Gap, Plan §Performance Goals]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
