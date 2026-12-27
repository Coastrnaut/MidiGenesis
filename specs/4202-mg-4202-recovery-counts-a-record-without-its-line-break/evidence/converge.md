# MG-4202: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4202/results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/core/project.cpp:306` (if (length <= line.size() && sha256Hex): length and check sum only | `tests/unit/test_project.cpp:160` (void journalCountsARecordWithoutItsLineBreak): a torn record, a torn header, a damaged record, other bytes, a changed line break and nothing behind it | met |
| FR-002 | `src/core/project.cpp:309` (if (next < behind) next = all.find(kMagic, behind);), otherwise the next header text | same test: a whole record right behind it, also after a title with header texts; the next header on the same line: "torn header" in `tests/unit/test_project.cpp:112` (void journalReadsPastDamagedRecords) | met |
| FR-003 | `src/core/project.cpp:307` (lastGood = line.substr(0, length);): a later one replaces it | "scenario 3", "several in a row", "last in the file": the number of notes tells the songs apart | met |
| FR-004 | the same condition as FR-001 | "a later autosave with a wrong check sum", "a length that ends inside the next record", "wrong hash", "wrong length" | met |
| FR-005 | a header's line break is looked for before the next header text only, and a song within its line, so each line is checked for one header at most | `tests/unit/test_project.cpp:201` (void longDamagedJournalIsReadQuickly): 20,000 claims and 600,000 header texts on one line. Two contents are tested; that it holds for every content is read from the code | met |
| FR-006 | `src/core/project.cpp:277` (out << "MGJ1 " << body.size()) and the message `journal.empty` are unchanged | `journalReadsPastDamagedRecords`: the written bytes, and `journal.empty` without a whole record | met |
| US1 scenarios 1 to 4 | as FR-001 to FR-003 | the cases with these names in `journalCountsARecordWithoutItsLineBreak` | met |
| US1 scenario 5 | the studio's question calls the same reading | `tests/gui/test_recovery_journal_kept.cpp:136` (void restoreOffersARecordWithoutItsLineBreak): one question, "Yes", the newer song (lowest note 65, the older one has 60) | met |
| US1 scenario 6 | `import --journal` calls the same reading | `tests/workspace_qt/test_ws_cli.cpp:466` (void importJournalRecordWithoutItsLineBreak): the newer song is imported, the file keeps its bytes | met |
| US2 scenarios 1, 2 | as FR-004, FR-006 | `journalReadsPastDamagedRecords`, unchanged from MG-3913 | met |
| US2 scenarios 3, 4 | as FR-005 | `longDamagedJournalIsReadQuickly` | met |
| SC-001 | as above | 6 of 6 scenarios, two through the studio and the command line | met |
| SC-002 | as FR-004 | the 5 damage cases and the file without a whole record | met |
| SC-003 | as FR-005 | `longDamagedJournalIsReadQuickly`: below 10 seconds each | met |
| SC-004 | none, it is about the tests | planted fault 4202a in C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4202/results.md | met when that results.md shows it |
| AC-1 | as FR-001 | "scenario 1: a torn record behind it"; planted fault 4202a | met when that results.md shows it |
| AC-2 | as FR-002 | "scenario 2: a whole record behind it" | met |
| AC-3 | as FR-004 | `journalReadsPastDamagedRecords` | met |
| AC-4 | as FR-005 | `longDamagedJournalIsReadQuickly` with a limit of 10 seconds, not a measured proportion; planted faults 4202c and 4202d took 35 and 115 seconds for the same files | met |
