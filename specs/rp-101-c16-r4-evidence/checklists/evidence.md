# Evidence Requirements Quality Checklist: Evidence C16-R4 (RP-101)

**Purpose**: Unit tests for the requirements of the C16-R4 evidence task (verification, directness of non-Western and
within-style evidence, argument note, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are all three verification checks required for each candidate before merging? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the fields to preserve and add on merge (`revision`, `merged_from`, `music_domain`) specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the argument note's required contents (ballroom pair as one line, 79% caveat, answered counterevidence) specified? [Completeness, Spec §US2]
- [ ] CHK004 - Is the requirement that Nelias's entailment state its within-style limit present? [Completeness, Spec §FR-012]

## Requirement Clarity
- [ ] CHK005 - Is the directness rule for audio-derived annotation corpora (Srinivasamurthy, Polak) vs symbolic transcriptions (Nelias) stated clearly enough to apply consistently? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the difference between "avoid universal thresholds" and "condition on genre" made explicit for the verdict of a within-style finding? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "answered" (vs "conceded") defined for the overlap/outlier counterevidence? [Ambiguity, Spec §FR-006]

## Requirement Consistency
- [ ] CHK008 - Is Nelias's treatment consistent between C16-R3 (RP-100) and C16-R4 (different findings, neither blocks the other)? [Consistency, Spec §Edge Cases]
- [ ] CHK009 - Is the PDF cache location (`docs/pdf/`) consistent with the umbrella and ledger wording, or is the difference explained? [Consistency, Spec §Clarifications]
- [ ] CHK010 - Are the proposed directness labels consistent with the reviewer's indirect labels for the audio ballroom studies? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality
- [ ] CHK011 - Can SC-003 (named works are counted or merged) be judged objectively? [Measurability, Spec §SC-003]
- [ ] CHK012 - Is the closure report format ("counted 3 + merged pending M") defined well enough to be checked? [Measurability, Spec §FR-009]

## Scenario and Edge Case Coverage
- [ ] CHK013 - Are requirements defined for the online-vs-issue year of Polak? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Are requirements defined for hash mismatches and locator-number mismatches? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the concurrent-edit risk on `lit/C16.json` addressed? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions
- [ ] CHK016 - Is it stated that none of the new candidates tests generated MIDI, so transfer to MidiGenesis defaults is an inference? [Assumption, Spec §US2 scenario 1]
- [ ] CHK017 - Is the assumption that no new search is needed justified? [Assumption, Spec §Assumptions]

## Notes
- Items are left unchecked for the independent reviewer.
