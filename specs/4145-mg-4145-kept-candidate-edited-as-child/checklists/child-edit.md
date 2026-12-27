# Child Edit Checklist: A person can edit a kept candidate as a child

**Purpose**: Unit tests for the requirements of MG-4145 AC-1 and AC-2 (window, command, parent unchanged, locks and scope,
refusals, ownership)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec judged the item met. Boxes are left open for that reviewer
(lead rule, 2026-12-22). `/speckit-implement` reads the markers and does not change them.
Defaults (no interaction): depth Standard, audience reviewer, focus studio window and command line.

## Requirement Completeness

- [x] CHK001 - Are both places of AC-1 (the Kept candidates tab and the command line) covered by a requirement each? [Completeness, Spec §FR-001, §FR-003] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK002 - Is it stated what the child records about its parent and its maker? [Completeness, Spec §FR-006, Data model] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK003 - Is the command's success output (text and JSON) specified? [Completeness, Spec §FR-003, Contract] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK004 - Are the conditions under which Edit as child is not offered listed, with the reason shown? [Completeness, Spec §FR-007] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Clarity

- [x] CHK005 - Is "the parent stays unchanged" defined in a checkable way (record, notes, song)? [Clarity, Spec §FR-004, §SC-001] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK006 - Is the score file's form named exactly? [Clarity, Spec §US2, Research R4] -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): spec.md:31 "the bytes export --format json writes for a version", US2-1 "written by candidate export", :138 "the existing JSON score form".
- [x] CHK007 - Is it clear when the scope and lock check runs relative to editing in the window? [Clarity, Spec §Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK008 - Is the window's behaviour after a keep and after a refusal stated? [Clarity, Spec §Clarifications, §US1] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Consistency

- [x] CHK009 - Do the spec, the contract and the data model name the same refusal codes and exit rules? [Consistency, Spec §FR-005] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK010 - Is the one-window rule consistent between the clarifications and the edge cases? [Consistency] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK011 - Does the AC-3 split to MG-4186 leave no damaged-record requirement in this spec other than "not offered" in the studio and the command line's refusal of a damaged id (US2 scenario 3)? [Consistency, Spec §Input, §FR-007, §US2] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001 and SC-002 countable per place without reading code? [Measurability, Spec §SC] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK013 - Is each planted fault named for the tests to catch? [Acceptance, Spec §SC-003, Quickstart] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Scenario and Edge Coverage

- [x] CHK014 - Are the refusal scenarios (locked note, out of scope, unchanged, unknown or damaged id, unreadable file, song open elsewhere, damage guard) all specified? [Coverage, Spec §US1, §US2, §Edge Cases, §FR-008] -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Locked and out of scope: US1-2, US2-2; unchanged :73; unknown or damaged id and unreadable file: US2-3, :85; open elsewhere and damage: :88-89 with both codes; the contract gives code and exit for each.
- [x] CHK015 - Is a child of a child specified? [Edge Case, Spec §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK016 - Is closing the window without keeping specified? [Edge Case, Spec §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Non-Functional and Ownership

- [x] CHK017 - Is it stated that the window never writes to the song and the only write is the child keep? [Spec §Edge Cases, Plan] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK018 - Is the ownership of the candidate files stated as an assumption: the one change to the store's child keep (what the child is compared with) and the one rule this feature adds to the candidate flow's keepEdit named? [Assumption, Spec §Assumptions, §Edge Cases] -> wrong, reader QQ at 0d91772b89 (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): spec.md:133-137 and :73-75 are right (candidate_record.cpp:218-226, candidate_flow.cpp:478-480), but plan.md said "called only" and "untouched"; plan.md summary and Owned files repaired; open for a second look -> second look wrong, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): plan.md:33 still said "no core change" though CandidateStore::edit (src/generators, a core folder) changes; repaired; open for another look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): spec.md:133-137 and :73-75 agree with plan.md:9 ("this feature adds one refusal to it"), :23, :33 ("one function changes (CandidateStore::edit)") and :35.
- [x] CHK019 - Is a keyboard way to Edit as child and Keep as child required (accessibility)? [Gap] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK020 - Is the record free of content beyond the tool, surface, notes and the person's note (`--note`) (no prompts or credentials)? [Privacy, Spec §FR-006] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK021 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (docs/cli/README.md: the `candidate export` and `candidate edit` rows) -> reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right
