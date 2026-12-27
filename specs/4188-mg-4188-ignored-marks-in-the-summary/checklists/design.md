# Requirements Quality Checklist: MG-4188 design

**Purpose**: Review the quality of the MG-4188 requirements (remarks in the song record and the run summary) before implement
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement text sound; it does not mean the work is
done. Generated with every box open.

## Requirement Completeness

- [x] CHK001 Is the full list of codes that produce an entry stated, and is it tied to one existing definition rather than a second list? [Completeness, Spec §FR-001] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 spec.md:125-127 lists the five codes and ties them to the list that the export's `unplayed_controls` counts; research.md R4: no second list.
- [x] CHK002 Are the fields of an entry (code, lines, count, unit, message) all defined, with their order in the list? [Completeness, Spec §FR-002, data-model] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-002 spec.md:128-129 (code, lines, count, unit), data-model.md:4-12 (message and order).
- [x] CHK003 Is the count defined for every one of the codes, including the control codes and not_carried? [Completeness, Spec §Clarifications] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:25-28 and 108-110: marked notes, notes that play at 100, controls for the three control codes.
- [x] CHK004 Is the content of the run total line (code, count, unit, number of songs) specified? [Completeness, Spec §FR-003] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-003 spec.md:135 asks for it; contracts/remarks.md:10 fixes the line: code, count, unit, number of songs.
- [x] CHK005 Are both places of the record named (post.json and the rebuild event), and is it stated which one a rebuilt song shows? [Completeness, Spec §FR-004, Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-004 spec.md:135-138 names both; FR-002 (131-132) says that a rebuild replaces the entries.

## Requirement Clarity

- [x] CHK006 Is "the run's summary" defined as concrete places, so a test can tell where to look? [Clarity, Spec §Clarifications, §FR-003] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:21-24: the song list in `factory status --run` and in the panel, the note lines of post (standard output) and rebuild (standard error), the total in `factory status --run`.
- [x] CHK007 Is "number of notes it concerns" unambiguous for a pattern used in several sections (per placed use or per written note)? [Clarity, Spec §Clarifications] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:25 and 129-131: written notes, each once, so a pattern used in several sections or copied does not count again.
- [x] CHK008 Is the message wording of an entry fixed so the CLI line and the panel line can be compared? [Clarity, contracts/remarks.md] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): data-model.md:10 fixes the message, contracts/remarks.md:5-10 the lines around it.

## Requirement Consistency

- [x] CHK009 Do FR-004 (no new event kind) and the Key Entities agree after clarify, with no leftover mention of a new event? [Consistency, Spec §FR-004, §Key Entities] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-004 spec.md:138 "no new event kind"; Key Entities 151-154 name only the existing lists.
- [x] CHK010 Is "the song stays finished" (AC-2) stated in terms of the post step's states (ready, held) consistently across stories, FR-005 and SC-003? [Consistency, Spec §US2, §FR-005] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): US2/1 (spec.md:81-83), FR-005 (139-140), SC-003 (164) and the clarification at 29-30 agree on ready, held and delivered.
- [x] CHK011 Is "at most 5 entries" (Edge Cases) consistent with "one entry per code" and the five codes of FR-001? [Consistency, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): One entry per code (spec.md:119) and five codes (125-127) give at most 5; MG-4253's own remarks are not entries.

## Acceptance Criteria Quality

- [x] CHK012 Does each ledger AC (AC-1, AC-2, AC-3) map to at least one SC with a number? [Measurability, Spec §SC-001..SC-005] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): AC-1 SC-001 (5 of 5), AC-2 SC-003 (0 differences), AC-3 SC-004 (3 of 3).
- [x] CHK013 Are the planted faults named (entry not written, summary drops it), and is each tied to a test that must fail? [Measurability, Spec §SC-002] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): SC-002 spec.md:162-163 names both, and converge.md:26 ties them to core.factory_marks_planted and cli.factory_marks_planted.
- [x] CHK014 Is it stated what a song without remarks must not get (no new event, no new field), and that no byte comparison is made? [Measurability, Spec §SC-004] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): US3/1 (spec.md:101-102) and SC-004 (166-168): no field, no event, no byte comparison.

## Scenario and Edge Case Coverage

- [x] CHK015 Are joined songs, rebuilt songs and refused charts each addressed? [Coverage, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:112-116.
- [x] CHK016 Are records written before the feature (no entries) addressed for both checking and listing? [Coverage, Spec §FR-007] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): US3/2 (spec.md:103-104) and FR-007 (142).
- [x] CHK017 Is a song held for another reason, that also has entries, addressed (entries written, still held for its own reason)? [Coverage, Gap] -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): only half said (spec.md:30); FR-001 said "finished", against tasks.md:33; FR-001 now covers ready and held songs (lead 2026-12-23: held songs get entries too), US2 scenario 3 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 (:131-132) says \"whether the song is then ready or held\"; US2-3 (:86-87) and the clarification (:29-30) say the same: entry written, only its own reasons.
- [x] CHK018 Is the case of MG-4187 not yet merged addressed (only the five existing codes then)? [Coverage, Spec §FR-001] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:37-40 and FR-001: the five codes, with or without MG-4187.

## Non-Functional

- [x] CHK019 Is it stated that an entry carries no chart text, prompt or reply beyond code, lines and counts? [Privacy, Spec §FR-008] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-008 spec.md:142-143.
- [x] CHK020 Is it stated that no provider call, send or resend can follow from an entry? [Offline default, Spec §FR-005] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-005 spec.md:139-140: no hold, refusal, retry or send.

## Dependencies and Assumptions

- [x] CHK021 Is the base revision 35f57f9111 and the merge-first order recorded, with the files it changes? [Dependency, plan R5] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): research.md R5 (order and the three files) and plan.md:44 (35f57f9111 merged in first).
- [x] CHK022 Is the factory_run.cpp ownership (agent acd7d6cb6add149d6) recorded with the decision not to touch it? [Dependency, plan R3] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): research.md R3 and spec.md:173-174.
- [x] CHK023 Is the assumption "no schema version change" justified by the optional remarks list already accepted by checkRecord? [Assumption, plan R1] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:180 and research.md R1 give the reason: the list exists already and is optional.
- [x] CHK024 - Which public page names this behaviour, and does it change with this feature? [Completeness, Gap] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): docs/cli/README.md:4115-4123 says it in full (post, rebuild, index note, status --run). Its half sentence "they are notes, never warnings" (4116) contradicts its own "the unplayed-control warnings" before it.

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
