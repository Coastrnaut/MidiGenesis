# Tasks: Lock override records the real actor (MG-1226)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/override-author.md
**Tests**: required by the acceptance rows (AC-1..AC-3, each with a planted failure).

## Phase 1: Setup

- [X] T001 Register the new core check `core.workspace_lock_override_actor` in tests/workspace/CMakeLists.txt (runner mg_core_tests, PASS_REGULAR_EXPRESSION "workspace_lock_override_actor_check: OK")

## Phase 2: Foundational

- [X] T002 Add `enum class CliDriver { Person, Script, AgentSession }`, the field `Actor::driver` (default Script), `Actor::cli(bool allowLockOverride = false, CliDriver driver = CliDriver::Script)`, the constants `kLockOverrideAuthor` ("user:lock-override"), `kLockOverrideScriptAuthor` ("script:lock-override"), `kLockOverrideAgentSessionAuthor` ("agent-session:lock-override") and `lockOverrideAuthor(CliDriver)` / `isLockOverrideAuthor(std::string_view)` in include/midigenesis/workspace/service.h
- [X] T003 [P] Add include/midigenesis/workspace/cli_driver.h and src/workspace/cli_driver.cpp: `classifyCliDriver(bool stdinIsTerminal, const std::function<std::optional<std::string>(std::string_view)>& env)` (markers MIDIGENESIS_AGENT_SESSION, CLAUDECODE, CODEX_SANDBOX; non-empty and not "0"; agent marker wins) and `detectedCliDriver()` (probe once: `_isatty(_fileno(stdin))` on Windows, `isatty(0)` elsewhere, `std::getenv`); add the source to the mg_core source list

## Phase 3: User Story 1 - honest record (P1)

- [X] T004 [US1] In src/workspace/service.cpp write `lockOverrideAuthor(caller.driver)` as the version author when the override was used; read all three override authors back as author type User in `revisionMetadata`
- [X] T005 [P] [US1] In src/orchestration/provenance_badges.cpp map `user:lock-override` to Person, `script:lock-override` to System and `agent-session:lock-override` to UnknownProvider
- [X] T006 [US1] Pass `ws::detectedCliDriver()` in every command-line `Actor::cli(...)`: src/cli/studio/studio_branch.cpp, studio_commands.cpp, studio_edit.cpp, studio_script.cpp, studio_song.cpp, src/cli_ws/ws_cli.cpp; and in `hostActor(Host::Cli)` in src/workspace/commands.cpp
- [X] T007 [US1] Core check tests/core_standalone/workspace_lock_override_actor_check.cpp: classifier table (no marker + terminal = Person, no marker + no terminal = Script, each marker = AgentSession, marker "0" or "" ignored, marker + terminal = AgentSession); three override clears by Person, Script and AgentSession record three distinct expected labels, all author type User; a clear without override from each driver is refused; the studio `Actor::user()` unlock records `user`; the provenance badge of each override label (person, system, unknown provider)

## Phase 4: User Story 2 - combined clear and edit (P1)

- [X] T008 [US2] In the same core check: a restore-kind commit that clears a track lock and changes that track's notes is refused for `Actor::agent("arranger")` (ws.service.not_permitted) and for `Actor::cli(false, Script)` (ws.service.lock_override_required) with the head token and history length unchanged; accepted for `Actor::user()` (author `user`) and for `Actor::cli(true, Script)` (author `script:lock-override`); a lock_change that also edits the notes is refused with ws.service.lock_change_content for `Actor::cli(true, Person)`

## Phase 5: User Story 3 - flag keeps working (P2)

- [X] T009 [US3] Update tests/core_standalone/workspace_service_check.cpp to build the override caller as `Actor::cli(true, CliDriver::Person)` where it expects `kLockOverrideAuthor`
- [X] T010 [US3] Update tests/workspace_qt/test_ws_cli.cpp: run the CLI with the agent markers removed from the child environment (stdin is a pipe) and expect `script:lock-override`; add a second run with MIDIGENESIS_AGENT_SESSION=1 expecting `agent-session:lock-override`

## Phase 6: Polish

- [X] T011 Update comments that state every override is `user:lock-override` (src/cli_ws/ws_cli.cpp, include/midigenesis/workspace/service.h)
- [ ] T012 Build (agent-ninja-release) and run `core.workspace_lock_override_actor`, `core.workspace_service_standalone`, `cli.studio_edit`, `workspace_qt` and `^(governance|docs)\.`

## Dependencies

T002 -> T003 -> T004..T006 -> T007, T008 -> T009, T010 -> T012. US1 and US2 share the core check file (sequential).

## Implementation Strategy

MVP is US1 (honest labels). US2 is tests over existing rules; US3 keeps fixtures green.
