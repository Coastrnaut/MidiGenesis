# Protection Checklist: A lost or damaged protective setting is never read as permission

**Purpose**: Do the requirements leave a way in which a lost setting still permits something, or in which a healthy installation is disturbed?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The author leaves every box open.

## Requirement Completeness

- [x] CHK001 Is every setting that protects the person either covered or named as belonging to another feature? [Completeness, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumptions name rows 1, 2, 3, 5 as covered and list what MG-4380 owns (Models request limit, account line, backup confirmation, local-model question, workspace id).)
- [x] CHK002 Is every way that can cost money named for a lost limit? [Completeness, Spec §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-004 lists seven ways; each has a row (lost_limit_sends_no_paid_plan, plan_page, region_action, session, verb, lost_limit_sends_no_paid_check, batch). Code: budget.cpp:515, batch_route.cpp:23, ai_connection.cpp:1070.)
- [x] CHK003 Is it stated for each lost setting how the person puts it right? [Completeness, Spec §FR-002, §FR-005, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-005, FR-010, US1 sc. 3, US3 sc. 2.)
- [x] CHK004 Is the transcript retention after damage specified, so that nothing is deleted by an unsure value? [Completeness, Spec §FR-010] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-010, US4 sc. 4; readStoredRetention returns AfterDamage (studioprefs.cpp).)

## Requirement Clarity

- [x] CHK005 Is "lost" defined so that two readers judge the same settings alike? [Clarity, Spec §FR-002, §FR-003, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002, FR-003, FR-006; data-model.md has a full table for the mode and for a limit; code agrees (netpolicy.cpp:239-244, loadStudioProviderPrefs).)
- [x] CHK006 Is "damaged" explained, and is it said what is not recognised as damage? [Clarity, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-014, contract "A text file counts as damaged when", edge cases 1-5.)
- [x] CHK007 Is it clear which requests are free and why they go on? [Clarity, Spec §FR-004, §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-004 last sentence, Clarification 2.)
- [x] CHK008 Is the content of every message fixed enough to be judged? [Clarity, Spec §FR-007] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-007 and the table of texts in contracts/reading-rules.md.)

## Requirement Consistency

- [x] CHK009 Do "the person is told before the write" and "a background read does not wait for a click" agree? [Consistency, Spec §FR-008, §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-008 separates the start (before) and the open window (after); Clarification 5.)
- [x] CHK010 Do the rule for old settings and the rule for a lost mode agree for a mode without a mark? [Consistency, Spec §FR-013, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-013 and edge case 3 say the same.)
- [x] CHK011 Is the rule for a stored 0 consistent with the rule for a missing limit? [Consistency, Spec §US2, §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US2 sc. 6 and data-model table "0 included = known".)

## Acceptance Criteria Quality

- [x] CHK012 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: All seven criteria are counts.)
- [x] CHK013 Is it required that each repair is shown to fail before it, and is it said what happens with one that does not? [Measurability, Spec §SC-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-005, T026.)

## Scenario and Edge Case Coverage

- [x] CHK014 Are a new installation, hosts without a mode and complete old settings each covered by a scenario? [Coverage, Spec §US5] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US5 sc. 1-3.)
- [x] CHK015 Is the case without a possible copy specified up to the next start? [Coverage, Spec §US4, §FR-009, §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US4 sc. 3 and 7, FR-009, Clarification 4 (tries again at the next start).)
- [x] CHK016 Are both stores required, and is it said how the person's own settings stay untouched in tests? [Coverage, Spec §FR-011, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-011, Assumptions "never the person's settings".)
- [x] CHK017 Is a missing whole file or registry group named as something that cannot be recognised? [Edge Case, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge cases 1 and 2.)
- [x] CHK018 Are repeated damage and earlier copies specified? [Edge Case, Spec §US4] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US4 sc. 2; copyBeside never overwrites (usersettings.cpp).)
- [x] CHK019 Is the effect on the command line and on the music lanes stated? [Coverage, Spec §FR-012] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-012 and the contract table "Who reads these settings"; test critique_local_ws_check.)

## Privacy and Sending

- [x] CHK020 Is it stated that a refusal sends nothing, repeats nothing and asks no other provider? [Completeness, Spec §FR-007, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-007, Assumptions "nothing is sent, resent or switched".)
- [x] CHK021 Is it stated where the copy of the settings stays? [Completeness, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumptions, Key Entities.)

## After the first reading (appended 2026-12-23)

- [x] CHK022 Is every way in which a settings file can be cut off judged by a requirement, also a cut that leaves only whole lines? [Completeness, Spec §FR-014, §FR-015, §SC-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-014, FR-015, SC-006 (every byte).)
- [x] CHK023 Is it stated what the record holds, where it lies, who removes a name from it, and what an unreadable record means? [Clarity, Spec §FR-015, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-015, data-model record row, edge case 2 (unreadable record = everything named).)
- [x] CHK024 Is a deleted settings file with and without the record covered, and is the choice explained? [Edge Case, Spec §Edge Cases, §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 1, Clarification 2 of the second session.)
- [x] CHK025 Is it specified when a person is told of damage met while the studio closes, and how often? [Coverage, Spec §FR-008, §US4, §SC-007] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-008, US4 sc. 6, SC-007 (exactly 1).)
- [x] CHK026 Is the case without a copy and without a temporary file specified for sending, saving and telling? [Coverage, Spec §FR-009, §US4] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-009, US4 sc. 7, Clarification 4.)
- [x] CHK027 Do FR-016 and the Assumptions agree on what this feature does for song backups and what is left to MG-4380? [Consistency, Spec §FR-016, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-016 and the Assumptions bracket agree.)
- [x] CHK028 Is it stated what an earlier version of the studio does with the marks, and what that means for this one? [Edge Case, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 6 (an old version writes 0; it cannot be told apart).)
- [x] CHK029 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Pages docs/guides/privacy-security.md:48-61, docs/guides/ai-composer.md:24, docs/cli/README.md:3654-3658. Their sentences agree with usersettings.cpp, netpolicy.cpp and studioprefs.cpp as read.)

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
