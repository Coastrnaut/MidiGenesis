# Tasks: The MCP client is not told a damaged version's names (MG-4615)

**Tests**: required (FR-005, SC-001..SC-003), written first and seen red. Boxes ticked by hand from the implementer's own logs.

## Phase 1: Setup

- [ ] T001 Read tests/cli/ws_provider/test_mg4114_damage_cli.cpp (slots `mcpServerNamesVersion`, `mcpToolNamesVersion`) for how it plants damage and drives `midigenesis_ws_mcp`

## Phase 2: Foundational

- [ ] T002 Add a fixture helper in tests/cli/ws_provider/test_mg4114_damage_cli.cpp that makes a song with two branches and a merge base, and damages only the merge base object (head objects intact); a second one damages an older revision of the head branch

## Phase 3: User Story 1 - A client learns nothing from damage (P1)

**Independent Test**: run the MCP server on the planted songs, call `song.merge` and `song.history` or `song.read` on the older revision (whichever T001 finds reads that object), read answers and standard error.

- [ ] T003 [US1] New slot `mcpNonHeadDamageWithheld`: `song.merge` on the merge-base case answers `private.refused` with its standard text, `isError` true, and the answer holds no damage code, hash, version id, date, names or part; see it red (FR-001, SC-001)
- [ ] T004 [US1] Same slot: the server's standard error names the damage once with code, hash and the MG-4114 words (FR-002, SC-002), and the line holds nothing else of the withheld error or the call (no tool arguments, no song or answer text); standard output, which the client reads, holds none of it
- [ ] T005 [US1] New slot `mcpOlderRevisionDamageWithheld`: the older-revision case gives the same as T003 and T004
- [ ] T006 [US1] New slot `mcpOtherErrorsUnchanged`: a stale revision token and a locked track answer as today (FR-003)
- [ ] T007 [US1] Register the three slots beside `backlog.mg_4114.*` in tests/cli/CMakeLists.txt (:2260-2267) as `backlog.mg_4615.<slot>`
- [ ] T008 [US1] Add `std::optional<mg::Error> withheld;` to `ToolOutcome` in include/midigenesis/mcp/tool_registry.h with a comment (MG-4615)
- [ ] T009 [US1] In src/mcp/tools/song_workspace_tools.cpp replace `named()` (:45-48) with a helper that, for a damage code, returns an outcome with `withheld` set and no text; route all `fail(named(...))` sites and `refusedWith(named(...), report)` (:387, report dropped for damage) through it
- [ ] T010 [US1] In src/mcp/protocol/server.cpp, after the tool handler returns: if `withheld` is set, log at Warning the tool name, the code and `ws::withDamageContext(...)` text (each damage message once per run), record the audit row as `decision = "private"`, `outcome = "not_run"`, and answer `privateAnswer()` (FR-001, FR-002)
- [ ] T011 [US1] Leave src/cli/studio/studio_core.cpp:797, :1378 and src/cli_ws/ws_cli.cpp:178 unchanged; the existing `backlog.mg_4114.ac01_command_line` and `ac01_studio_command` stay green (FR-004)

## Phase 4: Polish

- [ ] T012 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4615-context-back.patch: the helper returns the damage error as before, with the damage context in its text and `withheld` left empty (a plant that sets `withheld` would still be answered `private.refused` and catch nothing); the T003 and T005 slots, which read the tool text the client gets, turn red and no other test (SC-003); keep the CTest log beside it
- [ ] T016 Second plant planted-4615-log-leaks.patch: the server's damage log line also prints the tool's arguments; the T004 check turns red; keep its CTest log
- [ ] T013 Add a line to the MG-4114 amendment's reader page in docs/guides (the MCP damage paragraph, found by searching "cannot be read" in docs/guides/ai-composer.md) only if it says the client is told the version; otherwise no doc change
- [ ] T014 Run `ctest --preset agent-ninja-release -R "backlog.mg_4114|backlog.mg_4615|mcp" -j 8` with QT_QPA_PLATFORM=offscreen through the test token, and the product guards (tests/ changed); tick from that log only
- [ ] T015 Converge table (FR/SC to file:line and registered test) for the outside converge

## Dependencies

T001-T002 before T003-T007; tests red before T008-T010; T012-T015 last.

## Parallel examples

T003-T006 are slots in one file (sequential); T008 and T013 can run beside each other.

## Implementation strategy

One commit with field, tool helper, server mapping and the three slots. FR-001's client text waits for the owner's yes before merge.
