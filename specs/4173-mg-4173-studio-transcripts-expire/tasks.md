# Tasks: Studio transcripts are deleted when their time is over (MG-4173)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/transcript-expiry.md
**Tests**: requested by the ledger acceptance (planted fault: no caller); written alongside the code.
**Runs**: no build or test run now (lead, 2026-12-22: machine at 100%; one combined build later). T013 is owed to that
build. Test regex: `^(test_privacy_payload|test_provider_studio)$`.

## Phase 1: Setup

- [X] T001 Confirm both test files are picked up by the existing globs in tests/qt/CMakeLists.txt (qt/test_*.cpp, gui/test_*.cpp); no CMake change

## Phase 2: Foundational (store; blocks all stories)

- [X] T002 Add `TranscriptExpiry` (entriesRemoved, filesDeleted, filesShortened, failed, undated, foreign; changedNothing(), text()) and declare `planExpiry(now) const`, `expire(now)` in include/midigenesis/qt/transcripts.h; keep `purgeExpired(now)` returning `expire(now).entriesRemoved`
- [X] T003 In src/qt/transcripts.cpp classify each listed file: list only `QDir::Files | QDir::NoSymLinks` `*.json` directly in the folder; studio transcript = JSON object with `"version": 1`, `"session"` equal to the file stem (a safe id `[A-Za-z0-9_-]{1,64}`) and an `"entries"` array; otherwise "not a studio transcript"; a file that cannot be opened is "could not be read"
- [X] T004 Implement one expiry routine in src/qt/transcripts.cpp used by `planExpiry` (no writes) and `expire`: entry expires when `at < now - days` (retention 0: every entry); undated entries stay while days > 0 and their file goes to `undated`; empty result file deleted (failure -> `failed`, entries not counted); shortened file rewritten with QSaveFile (failure -> `failed`, entries not counted); foreign -> `foreign`, untouched
- [X] T005 In src/qt/transcripts.cpp make `deleteSession` and `deleteAll` delete only studio transcript files, and make `append` refuse (`transcript.io`, "a file with this name is not a studio transcript; it was left in place") when `<id>.json` exists and is not a studio transcript (FR-010)
- [X] T006 `TranscriptExpiry::text()` in src/qt/transcripts.cpp: counts sentence plus named lists ("could not be read, deleted or shortened", "kept, date not readable", "not studio transcripts, left in place"); file names and counts only (FR-005)

## Phase 3: User Story 1 - old transcripts go without the person asking (P1) MVP

**Independent test**: plant 8-day and 1-day entries at retention 7; create the studio; the old entry is gone, the note says so.

- [X] T007 [US1] In src/gui/provider_studio.h/.cpp add `expireTranscripts()`, `setTranscriptClock()`, `transcriptNoteText()`, members `expiryNote_`, `clock_`, a 60-minute QTimer `studioTranscriptExpiryTimer`; call expiry at the end of the constructor, in `setTranscriptDirectory`, and after every `recordTranscript` (success or failure); the note shows the latest non-empty result after the retention sentence
- [X] T008 [P] [US1] Store tests in tests/qt/test_privacy_payload.cpp: expiry removes 8-day entry, keeps 1-day and cut-off entries, keeps future entries, deletes a file left empty, returns exact counts; `planExpiry` deletes nothing and gives the same counts
- [X] T009 [P] [US1] Studio test in tests/gui/test_provider_studio.cpp: retention 7 in settings.ini and planted files in `<tmp>/transcripts`; after MainWindow creation the expired file is gone, the recent one stays, `transcriptNoteText()` names the removal; one more write removes an entry that the planted clock moved past its time; a planted foreign `notes.json` is named in the note; `setTranscriptDirectory` to a second planted folder removes its expired file (analysis C1, C2)

## Phase 4: User Story 2 - a shorter time or off says first what it deletes (P1)

**Independent test**: files 2, 10 and 20 days old at retention 30; set 3: question names 2 files; decline keeps all; agree deletes 2; set 0 deletes the last.

- [X] T010 [US2] In src/gui/provider_studio.cpp `setTranscriptRetention(days)`: when `days` is lower and `planExpiry` with `days` is not empty, ask through `confirmDelete_` (default QMessageBox Yes/No, No default; seam `setTranscriptDeleteConfirmation`) with files deleted whole, files shortened and entries; decline -> refresh (box shows old value), return false; agree -> apply, persist, expire, refresh; no question otherwise; set `retention_->setKeyboardTracking(false)`
- [X] T011 [P] [US2] Studio test in tests/gui/test_provider_studio.cpp: question text holds "2" files; decline keeps retention 30 and three files; agree deletes exactly two; 0 deletes the last; a lower value that deletes nothing and a higher value ask nothing

## Phase 5: User Story 3 - nothing passed over, nothing else touched (P1)

**Independent test**: planted undeletable, undated, foreign `.json`, `.mid`, sub-folder and outside file.

- [X] T012 [P] [US3] Store tests in tests/qt/test_privacy_payload.cpp: undated entry stays and is named (days > 0) and goes at 0; `notes.json` (other shape), unparsable `x.json` and `bad name.json` stay byte-identical and are named; `.mid`, a sub-folder `y.json/` and a file outside the folder stay byte-identical; `deleteAll` leaves the foreign files; `append` refuses over a foreign `<id>.json`; an undeletable expired file is named in `failed` and not counted (Windows: read-only attribute; POSIX: read-only folder, skipped when running as root)

## Phase 6: Polish

- [X] T013 Owed to the combined build: build `test_privacy_payload test_provider_studio` and run `ctest -R "^(test_privacy_payload|test_provider_studio)$"` (quickstart.md); report results to the lead (done: test_privacy_payload passed at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/mg4173-test-privacy-payload-fd41692173.log; test_provider_studio passed at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log; first run of test_provider_studio)
- [X] T014 Update the comment in include/midigenesis/qt/transcripts.h (MG-179 header) to say who calls the expiry and what it never touches

## Dependencies

T002 -> T003 -> T004 -> T005, T006 -> US1 (T007) -> US2 (T010). Tests T008, T012 depend on T002-T006; T009 on T007;
T011 on T010. US3 has no GUI task: its rules live in the store. FR-008 and FR-009 hold by construction (the store
lists only its own folder and has no network type); T012 asserts files outside the folder stay (analysis C3).

## Parallel examples

T008 and T012 (same file, different test functions) can be written together after Phase 2; T009 and T011 after their
code tasks.

## Implementation strategy

MVP: Phase 2 plus US1 (the planted fault). Then US2 (confirmation), then the US3 tests. One commit per phase.

## Phase 7: Convergence

- [X] T015 Make `ProviderStudio::deleteAllTranscripts` in src/gui/provider_studio.cpp name, in the transcript note, every studio transcript that could not be deleted and every `.json` file left in place as not a studio transcript, per US3/AC3 and ledger AC-3 (partial)
- [X] T016 Assert in tests/gui/test_provider_studio.cpp (expiredTranscriptsGoAtStartAfterWriteAndOnFolderChange) that "Delete all transcripts" deletes the studio's session, leaves `notes.json` byte-identical and names it in the note, per US3/AC3 (missing)

## Phase 8: Reader a44 faults and the lead's ruling 3 (2026-12-22)

Test regex: `^(test_studio_prefs|test_privacy_payload|test_provider_studio)$`. Tests first, each against a named fault.

- [X] T017 [P] Unit tests in tests/qt/test_studio_prefs.cpp: `storedRetentionIsTrustedOnlyWhenReallyStored` (every unreadable case, the folder in place of the file, what the studio writes) and `retentionAnswerIsKeptPerSetting` (FR-011, FR-012, FR-013)
- [X] T018 [P] Studio tests in tests/gui/test_provider_studio.cpp: `unreadableRetentionDeletesNothing` (6 cases, SC-005), `secondWindowReadsTheStoredSetting` (both directions and the save of another preference, SC-006), `firstStartWithOldFilesAsksFirst` (yes, no, box closed, through the real Yes/No box, SC-007); `plantRetention` plants a confirmed setting by default; the US2 test checks the dates in the question
- [X] T019 `readStoredRetention`, `saveRetentionAnswer` and `saveStudioProviderPrefs(..., writeRetention)` in include/midigenesis/qt/studioprefs.h and src/qt/studioprefs.cpp (FR-011, FR-012, FR-013)
- [X] T020 `TranscriptExpiry::oldestRemoved/newestRemoved` in include/midigenesis/qt/transcripts.h and src/qt/transcripts.cpp; the store test checks them (FR-004, FR-012)
- [X] T021 ProviderStudio in src/gui/provider_studio.h/.cpp: `readRetention()` before each expiry and write; the unconfirmed-setting question (deferred at creation, guarded while open, answer saved); `setTranscriptRetention` asks whenever the preview is not empty, names the dates and confirms the set value; `persist(writeRetention)` (FR-002, FR-003, FR-004, FR-011, FR-012, FR-013)
- [X] T023 [P] Tests (lead ruling 4): `firstStartWithOldFilesAsksFirst` extended (after a no, "recent" and an entry written after the no expire, the two named stay, the count is 2, the button deletes them and confirms), `unreadableTimeOfNoDeletesNothing`, `hourlyCheckWaitsWhileTheRetentionBoxIsOpen`; store and prefs unit checks for `keepUpTo` and the time of the no
- [X] T024 `keepUpTo`, `entriesHeld`, `held` in the store; `declinedAt` and `saveRetentionAnswer(..., at)` in studioprefs; the held-back path, the kept count in the note, `deleteKeptTranscripts()` and the `studioDeleteKeptTranscripts` button, and `asking_` around the retention-change question in src/gui/provider_studio.cpp (FR-012, Edge Cases)
- [X] T025 a44: `transcriptExpiryHoldsEveryEntryAfterANoUnderOff` (store) and `noUnderOffKeepsEveryEntry` (studio) with a dated, an undated and a future entry; the cut-off check in `transcriptExpiryKeepsRecentAndPreviewsExactly`; the store holds every entry under 0 and only entries before `keepUpTo` otherwise (FR-012, Edge Cases)
- [X] T022 One build of `mg_qt_tests mg_studio_tests` and the run of `ctest -R "^(test_studio_prefs|test_privacy_payload|test_provider_studio)$"`; this also pays T013 (done: one build (r3-build11 at fd41692173) and test_studio_prefs, test_privacy_payload, test_provider_studio all passed: C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log and mg4173-test-privacy-payload-fd41692173.log)
