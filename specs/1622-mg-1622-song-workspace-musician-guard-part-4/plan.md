# Implementation Plan: An agent with shell access cannot change a lock

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

In the service's lock check, treat a command-line caller whose driver is the agent session like an agent: any change of the lock summary is
refused with `ws.service.not_permitted` before the override flag is looked at. Update MG-1226's check, whose agent-session case today expects
the clear to commit. Add the ledger test.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace) | **Storage**: unchanged | **Testing**: core standalone
check in tests/workspace/CMakeLists.txt | **Target Platform**: Windows x64 (CI Linux, macOS) | **Project Type**: library | **Constraints**:
Qt-free; one service rule for every entry point | **Scale/Scope**: about 1.5 h, no split

## Code read

- src/workspace/service.cpp:596-650: lock summary `before`/`after` (lock keys, locked-track keys, section lock changes); when they differ:
  `caller.kind != ActorKind::User` -> `ws.service.not_permitted` "only the person can lock or unlock material" (610-612); kind must be
  lock_change or a restore kind; `caller.nonInteractive && cleared` -> needs `caller.lockOverride` else `ws.service.lock_override_required`;
  then `lockViolations`.
- include/midigenesis/workspace/service.h:56-77 `Actor{kind, role, nonInteractive, lockOverride, driver, fileImport}`; `Actor::cli(flag,
  driver)` is `ActorKind::User` with `nonInteractive = true`.
- include/midigenesis/workspace/cli_driver.h: markers MIDIGENESIS_AGENT_SESSION, CLAUDECODE, CODEX_SANDBOX; `detectedCliDriver()`; every CLI
  path builds `Actor::cli(..., ws::detectedCliDriver())` (src/cli_ws/ws_cli.cpp:2290, src/cli/studio/studio_commands.cpp:123,
  studio_branch.cpp:140, studio_chart.cpp:533).
- tests/core_standalone/workspace_lock_override_actor_check.cpp: line 103 expects `Actor::cli(true, AgentSession)` to commit with author
  "agent-session:lock-override"; lines 156-159 expect `lock_override_required` for the agent session without the flag. Registered as
  `core.workspace_lock_override_actor` (tests/workspace/CMakeLists.txt:57-60).

## Design

1. service.cpp line 610: `if (caller.kind != ActorKind::User || (caller.nonInteractive && caller.driver == CliDriver::AgentSession)) return
   R::fail("ws.service.not_permitted", caller.kind != ActorKind::User ? <today's text> : "a lock change from an agent session needs the person:
   change the lock in the studio or run the command in your own terminal; nothing was stored");`
2. MG-1226 check: the agent-session row of `cases` moves to a refusal assertion (`ws.service.not_permitted`, nothing stored); the no-flag
   restore at 156-159 now expects `ws.service.not_permitted`; `seen.size()` becomes 3; `lockOverrideAuthor(AgentSession)` and
   `isLockOverrideAuthor("agent-session:lock-override")` stay (old records still read).
3. New check `agent_lock_guard_check`: workspace song with a locked note and an unlocked track; agent session: clear with flag, clear without,
   set a track lock, restore of a lock change -> all `ws.service.not_permitted`, history length unchanged; `Actor::agent("arranger")` -> same
   code; person CLI with flag clears -> ok, author "user:lock-override"; script with flag -> ok, "script:lock-override"; agent session edits an
   unlocked note -> ok.

## Constitution Check

One service rule for every entry point; refusal writes nothing. PASS. Stored versions unchanged; old agent-session override records still
read (author label kept). PASS. Song kinds: workspace songs; classic .mgproj outside the workspace is MG-3928's (slot 8). PASS with the stated
boundary. Qt-free; offline; no provider, spend or metric rows; no GUI. PASS. Post-design: PASS.

## Project Structure

```text
src/workspace/service.cpp
tests/core_standalone/workspace_lock_override_actor_check.cpp   (MG-1226 expectations updated)
tests/core_standalone/agent_lock_guard_check.cpp
tests/workspace/CMakeLists.txt
```

## Complexity Tracking

About 1.5 h; no split. Conflict: changes MG-1226's recorded behaviour (owner PG-02); see research.md.
