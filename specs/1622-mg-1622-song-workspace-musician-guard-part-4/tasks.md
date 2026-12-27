# Tasks: MG-1622 an agent with shell access cannot change a lock

**CTest regex**: `^backlog\.cap_0225\.ac04_agent_cannot_change_lock$`
**Area regex**: `^(backlog\.cap_0225|core\.workspace_)` plus the CLI and MCP suites (`^(cli|mcp)\.`, the real test-name prefixes) because every command-line path reaches the rule.

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-agent-commits` (ledger fail text): drop the agent-session condition at service.cpp:610 -> the clear with the flag commits.
- `planted-flag-first`: check the agent session only inside the `nonInteractive && !cleared.empty()` branch -> setting a lock commits.
- `planted-restore-bypass`: skip the agent-session refusal for restore kinds -> the restore of a lock change commits.
- `planted-person-refused`: refuse every `nonInteractive` caller -> the person's flagged clear fails.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - Locks stay the person's, whoever holds the shell (P1)

**Independent test**: agent-session lock set, clear (with and without flag) and restore are refused with nothing stored; person and script
keep today's results.

- [ ] T002 [US1] src/workspace/service.cpp:610-612: refuse when `caller.kind != ActorKind::User || (caller.nonInteractive && caller.driver ==
  CliDriver::AgentSession)` with `ws.service.not_permitted`; the agent-session message "a lock change from an agent session needs the person:
  change the lock in the studio or run the command in your own terminal; nothing was stored"; agents keep today's text
- [ ] T003 [US1] tests/core_standalone/workspace_lock_override_actor_check.cpp: remove the AgentSession row from `cases` (line 103) and assert
  instead that `Actor::cli(true, CliDriver::AgentSession)` gets `ws.service.not_permitted` with history unchanged; `seen.size() == 3`; the
  agent-session restore at 156-159 now expects `ws.service.not_permitted`; keep the `isLockOverrideAuthor("agent-session:lock-override")` and
  `lockOverrideAuthor(AgentSession)` checks (old records); add a header line "MG-1622: agent sessions may not change locks"
- [ ] T004 [US1] Create tests/core_standalone/agent_lock_guard_check.cpp (header "MG-1622 backlog.cap_0225.ac04_agent_cannot_change_lock";
  MemoryWorkspaceStore; a song with two tracks, note 2 of track 1 locked): agent session clear with flag, clear without flag, lock track 2,
  restore of the locking version -> each `ws.service.not_permitted`, message contains "needs the person", history length and head unchanged;
  `Actor::agent("arranger")` lock change -> `ws.service.not_permitted`; `Actor::cli(true, Person)` clear -> ok, author "user:lock-override";
  `Actor::cli(true, Script)` clear on a fresh song -> ok, "script:lock-override"; agent session edits an unlocked note -> ok; print
  `agent_lock_guard_check: OK`
- [ ] T005 [US1] tests/workspace/CMakeLists.txt after line 60: comment "# MG-1622 (CAP-0225 AC-4)", `mg_test_program(mg_core_tests
  agent_lock_guard_check core_standalone/agent_lock_guard_check.cpp)`, `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags(...)`,
  `add_test(NAME backlog.cap_0225.ac04_agent_cannot_change_lock COMMAND mg_core_tests agent_lock_guard_check)`, `set_tests_properties(...
  TIMEOUT 300 PASS_REGULAR_EXPRESSION "agent_lock_guard_check: OK")`; a row in core-step-dropped-tests.tsv only if the gate core filter drops it

## Phase 3: Polish

- [ ] T006 Search tests/ (holdout paths removed first) for other expectations of an agent-session lock clear; at spec time only
  tests/core_standalone/workspace_lock_override_actor_check.cpp names `AgentSession` or "agent-session:lock-override" (T003); re-check after
  the T001 merge and update any new one with a comment naming MG-1622
- [ ] T007 Run the CTest regex and the area regex through the test token; apply each planted fault, confirm failure, revert
- [ ] T008 Report, including the ruling needed on the MG-1226 narrowing

## Dependencies

T001 -> T002 -> T003, T004 -> T005 -> T006 -> T007 -> T008.

## Strategy

About 1.5 h. Qt-free; offline; no provider, spend or metric rows; no GUI. Song kinds: workspace songs; classic .mgproj after MG-3928.
