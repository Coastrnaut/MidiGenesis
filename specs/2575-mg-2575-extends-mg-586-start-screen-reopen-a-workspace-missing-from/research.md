# Research: MG-2575

## R1 Keep MG-586's three items
- Decision: a separate `openOtherItem()` and `startChoices()`.
- Rationale: shell_start_screen_check.cpp:80 asserts `startItems().size() == 3`; a gated test is not edited.

## R2 Recognising a song
- Decision: folder with workspace.sqlite, or a .mgproj file (legacy_import.cpp:121 uses the same extension rule).

## R3 Proving zero sends
- Decision: count request_journal and provider_audit rows of the opened song through a raw SQLite connection in the Qt test.
