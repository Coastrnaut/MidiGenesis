# Export Requirements Checklist: MG-2318 disclosure sidecar, tempo lead-in, DAW warnings

**Purpose**: Requirements quality for the disclosure sidecar, the lead-in proof, the warning text, byte identity and planted failures
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all fields of ai_disclosure.json named with their values for the no-mark case? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is it stated which MIDI files the sidecar lists (full file, per-track files, format 0 copy)? [Completeness, Spec §Edge Cases]
- [ ] CHK003 - Is the exact warning text given, including bar and tick numbering? [Completeness, Spec §US3, §Clarifications]
- [ ] CHK004 - Are both routes of the lead-in requirement (song.mid and full_composition.mid) named? [Completeness, Spec §FR-003]

## Requirement Clarity and Privacy

- [ ] CHK005 - Is "none_recorded" defined so that no involvement is ever invented? [Clarity, Spec §FR-002]
- [ ] CHK006 - Does the spec exclude prompts, transcripts, credentials, person names, paths and time stamps from the sidecar? [Privacy, Spec §FR-002]
- [ ] CHK007 - Is "after the last note ends" defined at the boundary (a change at the end tick)? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 - Do the warning text in US3 and in the contract agree word for word? [Consistency]
- [ ] CHK009 - Is the CLI flag consistent between FR-001, the Clarifications and the contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Does each acceptance test name its planted failure (sidecar off, V2 writer, no warning list)? [Traceability, Spec §FR-006]
- [ ] CHK011 - Can SC-004 (default bytes unchanged) be measured against existing goldens? [Measurability, Spec §SC-004]

## Scenario Coverage

- [ ] CHK012 - Are the no-notes song, the initial tempo at tick 0 and a song without tracks with notes covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the warning stated as never blocking the export (exit 0, files unchanged)? [Coverage, Spec §FR-005]

## Dependencies and Assumptions

- [ ] CHK014 - Is the source of the mark (the caller, MG-1225) stated as an assumption, not changed here? [Assumption]
- [ ] CHK015 - Is the reliance on chore OPP-14 for the lead-in stated with how the test proves it? [Dependency, Research]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
