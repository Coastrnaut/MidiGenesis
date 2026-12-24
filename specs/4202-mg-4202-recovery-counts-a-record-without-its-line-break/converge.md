# Outside converge: MG-4202

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome converged (0 gaps)

The author's requirement table is kept unchanged at evidence/converge.md in this folder.

Entry points:
- S (studio window, start): src/gui/mainwindow.cpp:230 (singleShot `checkRecovery`) -> :1661-1668 (offer; Restore ->
  `doc_->recover()`) -> src/gui/document.cpp:879 `hasRecovery` / :881-882 `recover` -> src/core/project.cpp:289
  `RecoveryJournal::recoverLatest` (reading :297-321).
- C (CLI): `midigenesis_ws import --journal FILE --into DIR`: src/cli_ws/ws_cli.cpp:2796 -> `cmdImport` :1229 -> :1252/:1275
  `readLegacy(..., LegacyFormat::Journal)` -> src/workspace/legacy_import.cpp:278-285 -> project.cpp:289.
- Writer (FR-006): project.cpp:279-287 `RecoveryJournal::append`, called by the studio autosave.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | S, C -> project.cpp:306 (length and sha256 only) | test_project (journalCountsARecordWithoutItsLineBreak); test_recovery_journal_kept (restoreOffersARecordWithoutItsLineBreak, test :135-151); test_ws_cli (importJournalRecordWithoutItsLineBreak, :467-482); tier_gate; Passed | n/a | no |
| FR-002 | S, C -> project.cpp:308-309 (search goes on behind the body; else next header text :302) | test_project (journalCountsARecordWithoutItsLineBreak, journalReadsPastDamagedRecords "torn header"); tier_gate; Passed | n/a | no |
| FR-003 | S, C -> project.cpp:307 (later record replaces lastGood) | test_project; test_recovery_journal_kept (pitch 65 newer vs 60); test_ws_cli (newer song); tier_gate; Passed | n/a | no |
| FR-004 | S, C -> project.cpp:303-306 (header line break before next header text; length > 0; length within line; sha256) | test_project (journalReadsPastDamagedRecords, journalCountsARecordWithoutItsLineBreak false header and length 0); tier_gate; Passed | n/a | no |
| FR-005 | S, C -> project.cpp:292-296 comment and :300-306 bound | test_project (longDamagedJournalIsReadQuickly, < 10 s each); tier_gate; Passed | n/a | no |
| FR-006 | writer project.cpp:283 unchanged; `journal.empty` :321; `ws.import.journal` legacy_import.cpp:283-284 | test_project (journalReadsPastDamagedRecords: written bytes, journal.empty); tier_gate; Passed | "no complete snapshot in recovery journal", status "Restored the last autosaved state from the recovery journal." (startsWith "Restored" checked in test_recovery_journal_kept :132); yes | no |
| SC-001 | S and C (as FR-001..003), 6 scenarios | test_project, test_recovery_journal_kept, test_ws_cli; tier_gate; Passed | n/a | no |
| SC-002 | as FR-004, FR-006 | test_project; core.workspace_legacy_import_standalone; tier_gate; Passed | n/a | no |
| SC-003 | as FR-005 | test_project (longDamagedJournalIsReadQuickly); tier_gate; Passed | n/a | no |
| SC-004 | planted fault 4202a (MG-3913 rule put back) | recorded in C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4202/results.md:24-26 (three tests failed); the tests are gate tests that passed on fc642405e1 | n/a | no |

## Gaps

None.
