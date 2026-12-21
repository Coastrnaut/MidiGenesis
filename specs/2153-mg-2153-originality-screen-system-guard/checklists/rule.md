# Rule Requirements Quality Checklist: Reference guard (MG-2153)

**Purpose**: Unit tests for the requirements of 9a/9b fidelity, findings, wording limits and the AC-2 run verdict
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Rule fidelity (q9-rule-v2 §7, §8)

- [x] CHK001 - Are all brief fields 9a rebuilds (tempo, meter, bar count, sections, roles) listed with how each is compared? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is "hidden snapshot" defined concretely (chord or motif data with an empty note list)? [Clarity, Spec §FR-001]
- [x] CHK003 - Are all content kinds named in the rule's §8 scope listed? [Coverage, Spec §FR-002]
- [x] CHK004 - Is "in part" for file bytes quantified? [Clarity, Spec §FR-003]
- [x] CHK005 - Is the note-block id and its prefix length defined, resolved by content hash and not by name? [Clarity, Spec §FR-004]
- [x] CHK006 - Is the 16-note run defined as same pitches and same relative onsets, with where note lists are found? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the GEN-replay coincidence exception specified as reported but not failing? [Completeness, Spec §FR-006]
- [x] CHK008 - Are the parts of the rule left out of this feature (§6 matcher, 9d, MGL note lists) stated? [Scope, Spec §Assumptions]

## Findings and wording

- [x] CHK009 - Does each finding carry check, reason, kind, place and reference label? [Completeness, Spec §FR-008]
- [x] CHK010 - Is the ban on "original" and "clearance" stated as a measurable rule? [Measurability, Spec §FR-009, §SC-004]

## AC-2 run verdict

- [x] CHK011 - Are the three parts of the run verdict (9a, 9b with titles and facts, overlap alarm) each defined? [Completeness, Spec §FR-007]
- [x] CHK012 - Is the overlap alarm's threshold stated? [Clarity, Clarifications]
- [x] CHK013 - Is behaviour without references specified (refusal, not a pass)? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are the short-title and short-list boundaries (titles under 4 characters, lists under 16 notes) defined? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Do the success criteria give exact boundary cases (15 vs 16 notes) and 100% detection of planted cases? [Measurability, Spec §SC-001, §SC-003]
- [x] CHK016 - Is the synthetic-only reference rule for tests stated? [Assumption, Spec §FR-010]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
