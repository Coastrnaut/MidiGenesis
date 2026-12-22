# Export Checklist: MG-3482

**Purpose**: Requirement quality for the part clip, its audition file, refusals and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item met.

## Requirement Completeness

- [x] CHK001 Is the clip name's form (song, part, section, separator, untitled fallback) specified? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Is the set of notes in the clip defined (start inside the section, shifted by its start)? [Completeness, Spec §FR-002]
- [x] CHK003 Are the clip's tempo and metre stated? [Completeness, Spec §FR-002]
- [x] CHK004 Are the sound file's parts (lead-in, section, tail) and its format stated? [Completeness, Spec §FR-003, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "length equals lead-in, part and tail" made exact (song time, whole samples)? [Clarity, Spec §FR-003]
- [x] CHK006 Is how the part is chosen (name, id, ambiguous name) unambiguous? [Clarity, Clarifications]
- [x] CHK007 Is the choice between two sections with the same label stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Do the edge cases on long notes agree with FR-002 and FR-003 (clip keeps length, audio cut at tail end)? [Consistency, Spec §Edge Cases]
- [x] CHK009 Is muted-part behaviour consistent with "only the chosen part plays"? [Consistency, Spec §Edge Cases, FR-003]

## Acceptance Criteria Quality

- [x] CHK010 Are both clip contents and audio length measurable with named numbers (bars, seconds)? [Measurability, Spec §US1, US2]
- [x] CHK011 Does each story have a planted negative (missing part or section, empty part, negative times)? [Coverage, Spec §US1 AS3, US2 AS2-AS3]

## Scenario and Edge Case Coverage

- [x] CHK012 Are notes starting before the section and file-unsafe names addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is "nothing written" on refusal stated? [Coverage, Spec §FR-004]

## Split, Dependencies and Constraints

- [x] CHK014 Are AC-3 and AC-4 named as the split with what each needs? [Completeness, Spec §Scope and split]
- [x] CHK015 Are the existing section clips and loop auditions stated as unchanged? [Dependency, Spec §Scope and split, FR-005]
- [x] CHK016 Are offline, Qt-free, temp-folder-only and no-committed-audio stated? [Non-functional, Spec §FR-005]
