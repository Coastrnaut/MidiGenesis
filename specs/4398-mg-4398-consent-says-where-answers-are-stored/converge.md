# Converge: MG-4398 (the consent says where answers are stored)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4374/. On hold: FR-001, FR-003 and SC-002 wait for the owner's wording (spec, "Open"). T013 was added for
the chart text that the song holds.

Window test = tests/gui/test_verb_reply_kept.cpp, in the studio's main window with the stand-in for Claude Code.

| Item | Met by | Test |
|---|---|---|
| FR-001, FR-002 | src/qt/cli_studio_route.cpp:399-407; the sentence: include/midigenesis/qt/cli_studio_route.h:155 | tests/qt/test_claude_cli_studio_route.cpp consentWordingIsTheApprovedText (whole text, letter by letter) |
| FR-003 | one place in the studio sends to Claude Code: src/gui/cli_verb_transport.cpp:59; it stores below the data folder (:35-40) | window test answersAreWhereTheQuestionSays, rows "AI verbs tab of an open song" and "new song" |
| FR-004 | MG-4374 | window test questionSaysWhereAnswersAre, the consent to the old text |
| FR-005 | src/gui/cli_send_preview.cpp:204-207 | questionSaysWhereAnswersAre: 0 starts, 0 answers after "Do not allow" |
| FR-006 | no change outside the text | tests of the area (T011) |
| FR-007 | docs/guides/privacy-security.md, "Your consent" and "What is kept" | read; docs.guide_privacy_security |
| FR-008 | the stand-in fake_claude_cli | all of the above |
| what the song itself holds (T013) | src/workspace/chart_project.cpp:123 | window test appliedSongHoldsTheChartText (both rows), draftOfWriteHoldsTheChartText |
| SC-001, US1/AC1 | as FR-001 | questionSaysWhereAnswersAre: once, at the end |
| SC-002, US2/AC1, AC2 | as FR-003 | answersAreWhereTheQuestionSays: 1 file with the whole answer, below the data folder; the search covers the song's folder too |
| SC-003, US2/AC3, AC4 | Delete in the library removes the entry only (LibraryDb::remove) | answersAreWhereTheQuestionSays: after Delete and after the folder is gone the same file, unchanged |
| SC-004, US1/AC2 | as FR-005 | questionSaysWhereAnswersAre |
| US1/AC3 | as FR-004 | questionSaysWhereAnswersAre |
