# Requirements Quality Checklist: MG-4188 design

**Purpose**: Review the quality of the MG-4188 requirements (remarks in the song record and the run summary) before implement
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement text sound; it does not mean the work is
done. Generated with every box open.

## Requirement Completeness

- [ ] CHK001 Is the full list of codes that produce an entry stated, and is it tied to one existing definition rather than a second list? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the fields of an entry (code, lines, count, unit, message) all defined, with their order in the list? [Completeness, Spec §FR-002, data-model]
- [ ] CHK003 Is the count defined for every one of the codes, including the control codes and not_carried? [Completeness, Spec §Clarifications]
- [ ] CHK004 Is the content of the run total line (code, count, unit, number of songs) specified? [Completeness, Spec §FR-003]
- [ ] CHK005 Are both places of the record named (post.json and the rebuild event), and is it stated which one a rebuilt song shows? [Completeness, Spec §FR-004, Edge Cases]

## Requirement Clarity

- [ ] CHK006 Is "the run's summary" defined as concrete places, so a test can tell where to look? [Clarity, Spec §Clarifications, §FR-003]
- [ ] CHK007 Is "number of notes it concerns" unambiguous for a pattern used in several sections (per placed use or per written note)? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is the message wording of an entry fixed so the CLI line and the panel line can be compared? [Clarity, contracts/remarks.md]

## Requirement Consistency

- [ ] CHK009 Do FR-004 (no new event kind) and the Key Entities agree after clarify, with no leftover mention of a new event? [Consistency, Spec §FR-004, §Key Entities]
- [ ] CHK010 Is "the song stays finished" (AC-2) stated in terms of the post step's states (ready, held) consistently across stories, FR-005 and SC-003? [Consistency, Spec §US2, §FR-005]
- [ ] CHK011 Is "at most 5 entries" (Edge Cases) consistent with "one entry per code" and the five codes of FR-001? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Does each ledger AC (AC-1, AC-2, AC-3) map to at least one SC with a number? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK013 Are the planted faults named (entry not written, summary drops it), and is each tied to a test that must fail? [Measurability, Spec §SC-002]
- [ ] CHK014 Is it stated what a song without remarks must not get (no new event, no new field), and that no byte comparison is made? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are joined songs, rebuilt songs and refused charts each addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Are records written before the feature (no entries) addressed for both checking and listing? [Coverage, Spec §FR-007]
- [ ] CHK017 Is a song held for another reason, that also has entries, addressed (entries written, still held for its own reason)? [Coverage, Gap]
- [ ] CHK018 Is the case of MG-4187 not yet merged addressed (only the five existing codes then)? [Coverage, Spec §FR-001]

## Non-Functional

- [ ] CHK019 Is it stated that an entry carries no chart text, prompt or reply beyond code, lines and counts? [Privacy, Spec §FR-008]
- [ ] CHK020 Is it stated that no provider call, send or resend can follow from an entry? [Offline default, Spec §FR-005]

## Dependencies and Assumptions

- [ ] CHK021 Is the base revision 35f57f9111 and the merge-first order recorded, with the files it changes? [Dependency, plan R5]
- [ ] CHK022 Is the factory_run.cpp ownership (agent acd7d6cb6add149d6) recorded with the decision not to touch it? [Dependency, plan R3]
- [ ] CHK023 Is the assumption "no schema version change" justified by the optional remarks list already accepted by checkRecord? [Assumption, plan R1]
- [ ] CHK024 - Which public page names this behaviour, and does it change with this feature? [Completeness, Gap]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
