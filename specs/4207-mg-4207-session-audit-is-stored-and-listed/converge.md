# Converge (first look by the group-2 builder; the converge that counts is the lead's named reader, 5b)

Date 2026-12-24. Commit: the group-2 branch after 79590acdb1 (feat/group-2-song-folder). Outcome: first look; the code of
T034-T040 is on main; all tests of the plan's regex that exist passed on 2026-12-24; two names of the plan's regex
(`core.archive_open_report.*`, `import_locked_transcript_check`) are not test names: the tests are backlog.r8_262.* and
backlog.cap_0022.ac01_import_archive_locked_transcript (run in the final run of the group).

Entry points (studio window, offscreen in the tests): the composer session's provider chain
(src/gui/mainwindow.cpp:300-325, `persistentAudit` with `onRecorded`, the transcript kept through keepExchangeTranscript);
Tools > Transcripts... (:1205 actionTranscriptControls -> :3729 TranscriptControlsDialog, src/gui/transcript_controls.cpp:198-202
records and empty reason, :265-281 Delete all records -> TranscriptVault::removeRecords src/workspace/transcripts.cpp:190-202);
expiry at open and hourly (mainwindow.cpp:831-837 -> :333 expireWorkspaceTranscripts); approval (mainwindow.cpp:826 ->
:351 linkAcceptedScore); File > Export Portable Archive... (mainwindow.cpp:1042 -> :3113 exportArchive ->
src/workspace/archive.cpp:386 includeExchangeRecords -> src/workspace/backup.cpp:388 -> src/workspace_qt/sqlite_store.cpp:2494).

| Item | Code | Registered test (`ctest -N`, labels tier_gate) |
|---|---|---|
| FR-001 every exchange recorded; read-only records nothing | mainwindow.cpp:300-325 | test_mg4207_session_record (sessionExchangeIsKeptAndListed, readOnlySongRecordsNothing, failedExchangeIsRecorded) |
| FR-002 transcript kept redacted and encrypted, with expiry | mainwindow.cpp:312-323 | test_mg4207_session_record (keptTextHoldsNoPlantedValue); core.mg4207_session_record_standalone (keptTextIsRedactedAndAnswerHasToolLines) |
| FR-003 off keeps no text | keepExchangeTranscript follows the switch | core.mg4207_session_record_standalone (keepExchangeTranscriptFollowsTheSwitch); test_mg4207_session_record (transcriptsOffKeepNothingAndSayWhy) |
| FR-004 no new MG-180 writer | by construction (no .mgaudit writer in the diff) | reading only |
| FR-005 Tools > Transcripts opens; read-only says why | mainwindow.cpp:1205, :3729 | test_mg4207_session_record (readOnlySongRecordsNothing); test_transcript_controls |
| FR-006 empty list says why | transcript_controls.cpp:201, :211 | test_mg4207_session_record (transcriptsOffKeepNothingAndSayWhy) |
| FR-007 expiry at open and hourly, told | mainwindow.cpp:831-837, :333 | test_mg4207_session_record (expiredTranscriptsGoAtOpenAndHourly) |
| FR-008 default archive leaves transcripts and records out | archive.cpp:386; backup.cpp:388; sqlite_store.cpp:2494 | test_mg4207_session_record (portableArchiveLeavesTranscriptsOut); test_workspace_portable_transcripts (defaultArchiveCarriesNoTranscript, archiveMadeEarlierStillOpens) |
| FR-009 deleting kept transcripts changes no music | | test_mg4207_session_record (deletingAKeptTranscriptChangesNoMusic) |
| FR-010 accepted score linked only to its own exchange | mainwindow.cpp:351-380 | test_mg4207_session_record (approvalLinksTheAcceptedScore); core.mg4207_session_record_standalone (authorCarriesItsOwnExchangeOnly) |
| FR-011 a failure to record, keep or link changes no answer, is named | mainwindow.cpp:316-323, :357-379 | test_mg4207_session_record (storeUnavailableIsNamedNotRetried, transcriptSaveFailureIsNamed) |
| FR-012 no network added | by construction | reading only |
| FR-013 the window says a record without text is kept | transcript_controls.cpp:200, :219 | test_mg4207_session_record (recordsWithoutTextAreToldAndDeleted, readOnlySongRecordsNothing) |
| FR-014 delete all records, with or without text | transcript_controls.cpp:265-281; transcripts.cpp:190-202 | core.mg4207_session_record_standalone (removingRecordsTakesBothKindsAndNoMusic); test_mg4207_session_record (recordsWithoutTextAreToldAndDeleted); test_workspace_portable_transcripts (deletingRecordsOnAFileKeepsEveryVersion) |
| SC-001..SC-008 | as the FR rows | the same tests |

Plants of T034-T040 (spec-handover/planted-4207-g2-*.patch; logs in spec-handover/MG-4207-plants-run-2026-12-24/):
- a, only the transcripts go (FR-014): core.mg4207_session_record_standalone, test_mg4207_session_record
  (recordsWithoutTextAreToldAndDeleted) and test_workspace_portable_transcripts (deletingRecordsOnAFileKeepsEveryVersion) red.
- b, the default archive keeps the records (FR-008): test_mg4207_session_record (portableArchiveLeavesTranscriptsOut) and
  test_workspace_portable_transcripts (defaultArchiveCarriesNoTranscript) red.
- c, the window neither tells nor deletes (FR-013, FR-014): test_mg4207_session_record (readOnlySongRecordsNothing,
  recordsWithoutTextAreToldAndDeleted) red.
- d, a provider's change links the newest row (FR-010, T040): test_mg4207_session_record (approvalLinksTheAcceptedScore) red.
Not planted by this builder: "a number is given twice" (T034) and the protected-archive control (T035).

Acceptance (research template, the two points of T034-T040):

```
PATH   window: Tools > Transcripts... > Delete all records (offscreen)
INPUT  a song with 2 recorded exchanges (no text)
SEES   the dialog says a short record without text is kept and asks first; after yes "<n> records and <m> transcripts were deleted."
STORED 0 recorded exchanges and 0 transcripts; every version and the music unchanged
KILL   n/a: one store transaction (transcripts.cpp:191-201); nothing paid
NOT    planted a/c: records stay or nothing is deleted (red)
TEST   test_mg4207_session_record recordsWithoutTextAreToldAndDeleted (gate tier), drives the dialog offscreen
```
```
PATH   window: File > Export Portable Archive... (offscreen)
INPUT  a song with 1 recorded exchange and 1 kept transcript, default options
SEES   "Exported the song ... (transcripts and the records of AI exchanges are left out)" (mainwindow.cpp:3118; not checked by the test)
STORED the .mgarchive holds 0 records and 0 transcripts (the file is opened and searched)
KILL   n/a: the archive is written to a partial file and verified before it is named (MG-353)
NOT    planted b: the records are in the file (red)
TEST   test_mg4207_session_record portableArchiveLeavesTranscriptsOut (gate tier) calls the window's document exportArchive,
       not the menu action, and does not read the message: a gap against rules 1 and 2 of the template
```
