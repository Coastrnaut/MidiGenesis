# Converge: MG-4054 (2026-12-22)

Code read on fix/recheck-import-1. Tests ran from the shared build q-try-9ad061f557 (backlog.mg_4054.ac01 in the pool;
test_ws_cli 25/25 by hand) and, for the planted fault, from one slot-5 build of plant/recheck-import-1 92d62c1d3e
(switch MG_PLANT_4054); logs plant_none.log, plant_MG_PLANT_4054.log, q1.log and wscli.log in the slot 5 scratch folder.
Outcome: one task appended (T007).

| Item | Met by (file:line or test, the assertion read) | Result |
|---|---|---|
| FR-001 project imported alone, exit 0, one warning naming the file | src/cli_ws/ws_cli.cpp:1037-1046 (primary set and ws.import.journal: journalWarning with the file name only), :1084 (appended to warnings); test_ws_cli.cpp importTornJournalBesideProject (a): goesOn(text) (exit 0, warning exactly once), "warning: torn.mgj: ..." in the text report | met |
| FR-002 no recovered-journal branch, recovered empty | journal stays unset, so no branch is made; (a) `history --branch recovered-journal` refused, 2 revisions; (b) j["recovered"].isNull() | met |
| FR-003 journal alone refused exit 5, no folder | ws_cli.cpp:1045 (else refuse); (d) code kExitValidation, "ws.import.journal" in err, folder absent | met |
| FR-004 unreadable journal refused as today | ws.import.read is not ws.import.journal, so :1045 refuses; (e) missing journal beside the project: non-zero, folder absent | partial: without a project not tested (T007) |
| FR-005 a complete journal works as today | importProjectAndJournal (MG-333) passes in test_ws_cli 25/25 | met |
| FR-006 offline, command-line test, planted journal-blocks-project | the test drives mg::wscli::run, the code of `midigenesis_ws` (src/cli_ws/main.cpp:50); (g) the old result fails goesOn; product fault in the planted build: backlog.mg_4054.ac01 failed at goesOn(text) with today's refusal; with no switch it passed | met |
| SC-001 exit 0, 1 warning, 0 branches, 2 versions | (a) | met |
| SC-002 journal alone exit 5, folder absent | (d) | met |
| SC-003 MG-333 test unchanged | importProjectAndJournal passes | met |
| SC-004 planted fault refused | (g) and the planted build | met |
| US1/AC1, AC2, AC3 | (a), (b), importProjectAndJournal | met |
| US2/AC1, AC2 | (d), (e) | met |
| Edge: 0-byte journal | (c) exit 0 and the warning | met |
| Edge: warning after the project's own warnings | :1084 appends after the primary's and journal's warnings; not tested with a project that has warnings | partial (T007) |
| Edge: sources unchanged | (f) hashes of project and journal | met |
| Constitution: offline, no provider | no network; workspace code only | met |

The checklists of this id were ticked by script earlier on 22 December; a reader still has to judge them.
