# Export Checklist: The export says when a muted part is written (MG-4195)

**Purpose**: Review the quality of the requirements for naming muted parts on export before implement
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: These items are reviewer-owned. `[x]` means the reviewer judged the requirement well written; it does not
mean the work is done. `/speckit-implement` reads these boxes and never changes them.

## Requirement Completeness

- [ ] CHK001 - Is the exact line text given for both states (in the MIDI files, left out)? [Completeness, Spec §FR-002, contracts/muted-part-lines.md]
- [ ] CHK002 - Is the count wording given for one note, several notes and no notes? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the place of the lines in each command's output given (after which line)? [Completeness, contracts/muted-part-lines.md]
- [ ] CHK004 - Is it stated which stream the lines go to? [Completeness, Spec §Key Entities, Assumptions]

## Requirement Clarity

- [ ] CHK005 - Is the track number defined as the place in the song, also when earlier parts are left out? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK006 - Is the name a part gets defined when it has no name of its own? [Clarity, Spec §FR-001]
- [ ] CHK007 - Is it clear that a part with no notes is not said to play? [Clarity, Spec §FR-002, US1 scenario 2]
- [ ] CHK008 - Is "muted" defined as the song's own mute flag, not a silent or empty part? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK009 - Is the wording the same for `export` and `midi-export`? [Consistency, Spec §FR-001, research.md R1]
- [ ] CHK010 - Do the spec, the contract and research.md R3 give the same line text? [Consistency]
- [ ] CHK011 - Is the new line consistent with the existing remarks of the bundle (export_report.json `muted_track`, `export_drop:`) and of midi-export (`excluded=N`), with none of them changed? [Consistency, Spec §Input, research.md R2]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Do the requirements cover which commands and modes print the lines: `export`, `midi-export`, `batch`, and not `midi-export --preview` or a refused export? [Coverage, Spec §Edge Cases, Clarifications]
- [ ] CHK013 - Is the case "no part muted" covered, with no `muted_part:` line and every other line unchanged? [Coverage, Spec §FR-004, US1 scenario 3]
- [ ] CHK014 - Are several muted parts covered, with their order given? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is a .mid input to midi-export covered (it has no mute flag)? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK016 - Is "the bytes stay as today" measurable as a byte comparison with the same song unmuted, for every written MIDI file? [Measurability, Spec §SC-002, FR-003]
- [ ] CHK017 - Does each AC have a test through the person's own command, with a planted fault that the test must refuse (AC-1 "silent", AC-2 a changed file)? [Acceptance Criteria, quickstart.md]
- [ ] CHK018 - Is SC-001's count (exactly two lines, with and without the option) tied to a stated test song? [Measurability, Spec §SC-001, quickstart.md]

## Dependencies and Assumptions

- [ ] CHK019 - Is leaving the studio's own export commands unchanged stated as a choice of scope? [Assumption, Spec §Assumptions]
- [ ] CHK020 - Is it stated that no MGL, schema or file format changes? [Assumption, Spec §Assumptions]
