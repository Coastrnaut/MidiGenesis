# Tasks: Withheld track names in the serialized next request (MG-2623)

**Input**: specs/2623-mg-2623-tool-result-alias-serialized-routes/ (spec, plan, contracts/serialized-routes.md)

## Phase 1: Setup

- [ ] T001 Register the named test `backlog.r8_350.ac01` (mg_qt_tests `test_tool_result_alias_routes`, offscreen environment, TIMEOUT 300) in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - the bytes that would leave name no withheld track (P1)

**Independent test**: `backlog.r8_350.ac01`

- [ ] T002 [US1] Write tests/qt/test_tool_result_alias_routes.cpp: a song with tracks "Alexandra Hook" (lead), "Marta's Groove" (drums), "Bass" (bass) in a `CompositionState`; real `songClientTool` tools for song.summary and song.notes; a scripted model calling song_summary, then song_notes for the alias of the lead, then answering; `runToolLoop` through `SongScopedProvider` over `PrivacyFilteredProvider`; capture every request the model received
- [ ] T003 [US1] In the same test, serialize the last captured request with `buildMessagesBody` and `buildChatCompletionsBody`; both parse as JSON; lower-cased bytes contain neither "alexandra" nor "marta"; contain "lead 1" and "drums 1"; contain the tool answers (the notes' pitch values and the summary's track list)
- [ ] T004 [US1] Negative control in the same test: `shareTrackNames = true` run; both bodies contain "alexandra" and "marta"
- [ ] T005 [US1] Claude Code program route in the same test: `ClaudeCodeCliProvider` refuses a request with tool turns with `cli.unsupported_request` before anything starts
- [ ] T006 [US1] If T003 finds a leak, fix the privacy layer in src/ai/consent/privacy.cpp (FR-006); otherwise record "no leak found" in the converge notes

## Phase 3: Polish

- [ ] T007 Build `mg_qt_tests` through the token and run the quickstart regex

## Dependencies

T001 with T002; T002 before T003-T006. MVP = the whole of US1.
