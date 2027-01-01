# Quickstart: checking MG-4816

Needs a Release build of `mg_qt_tests`, `mg_studio_tests`, `mg_core_tests`, `midigenesis`, `midigenesis_ws` and `fake_claude_cli`. The real Claude Code is never started.

`ctest --preset agent-ninja-release -R "test_claude_cli_|test_factory_claude_check|factory_cli_effort|factory_cli_route|factory_run_check"`

Expected: all pass. By hand, on Windows: during a send with the stand-in, `icacls` on the `mg-claude-cli-*` folder in ProgramData names one user; after the send the folder is gone.

## Planted faults

Patches in `C:/GIT/MidiGenesis-tmp/mg-4816/plants/`.

| Patch | Rule | Test that goes red |
|---|---|---|
| 4816-temp-folder | FR-001 | workingFolderNamesNoUserAndIsRemoved (Windows) |
| 4816-not-removed | FR-003 | workingFolderNamesNoUserAndIsRemoved |
| 4816-open-to-others | FR-002 | workingFolderIsClosedToOthers |
| 4816-question-in-own-folder | FR-001 | everyStartGetsAPrivateFolder |
| 4816-usage-in-own-folder | FR-001 | everyStartGetsAPrivateFolder |
| 4816-batch-goes-on | FR-005 | factory_run_check |
| 4816-instructions-not-seen | FR-009 | foreignInstructionsNoStart |
| 4816-only-the-nearest-folder | FR-009 | foreignInstructionsNoStart |
| 4816-real-start-only-in-place | FR-009 | foreignInstructionsNoStart |
| 4816-everybodys-entry | FR-002 | workingFolderIsClosedToOthers (Windows) |
| 4816-reason-dropped | FR-004 | noFolderIsNotReportedAsNotFound |
| 4816-panel-says-not-found | FR-004 | findNamesTheMissingFolder |
| 4816-command-says-not-found | FR-004 | cli.factory_cli_route |
| 4816-repository-goes-on | FR-005 | factory_run_check |
| 4816-system-words-count | edge case | userNameInPathIsSeen |
| 4816-always-tmp | FR-010 | ownPlaceOfTheSystemIsTaken (Linux and macOS) |
