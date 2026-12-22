# Implementation Plan: MG-1953 MCP and role tools, system: guard

**Branch**: `feat/r7-g133-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three small guards. (1) The role tool policy gets a per-run calls-per-turn setting (default 8, held to 1..8) that every
role tool loop passes to the MG-174 loop, which already refuses an over-long turn with `tool.too_many_calls`; role
provenance records `calls_per_turn` only when it is not 8, so default records stay byte-identical. (2) `midigenesis_mcp`
ignores SIGPIPE on POSIX (Windows already gets a write error) and a new process check closes the server's output pipe,
sends a request with input kept open and requires exit 0 within 15 s; the MG-968 stand-in gets a planted mode that keeps
running after its output is closed. (3) A Qt-free plan loop (`orch::runPlanToolLoop`) offers one strict client tool,
`plan_check`, that runs `mgl::checkPlan` and words each diagnostic `line <n>: <rule>: <message>`; the MG-174 loop gets an
optional stop hook so the loop ends after the turn in which a check reported valid, without another send.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; GCC/Clang dev)
**Primary Dependencies**: mg_core (ai tool loop, orchestration roles, mgl editor checkPlan), mg_mcp, tests harness
**Storage**: none
**Testing**: CTest; mg_core_tests check programs with PASS_REGULAR_EXPRESSION; planted variants
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: library + stdio server
**Performance Goals**: each check under 20 s (server exit bound 15 s)
**Constraints**: offline (scripted providers only), mg_core Qt-free, MCP catalogue unchanged, default records unchanged
**Scale/Scope**: ~6 source files changed, 2 new test sources, 5 tests

## Constitution Check

- Qt-free core: pass (policy, loop and plan loop live in mg_core; the process check links only the harness).
- Offline default / no spend: pass (ScriptedModelProvider only; the MCP check starts a local stdio program).
- Typed MCP tools only, no shell/file/network tools: pass (no MCP tool added; `plan_check` is a client tool of the plan
  loop, read-only).
- Goldens and stored defaults: unchanged (calls_per_turn absent at the default).
- Spec Kit workflow: this folder. Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/ai/toolloop.h              # ToolLoopOptions::stopAfterTool, ToolLoopResult::stoppedByTool
src/ai/provider/toolloop.cpp                   # stop hook after a turn's results
include/midigenesis/orchestration/role_tool_session.h  # RoleToolPolicy::maxCallsPerTurn + callsPerTurn()
src/orchestration/roles/role_tool_session.cpp  # callsPerTurn() clamp
include/midigenesis/orchestration/roles/role.h (Provenance)  # callsPerTurn field
src/orchestration/roles/role.cpp               # opts.maxToolCallsPerTurn; calls_per_turn when != 8
src/orchestration/coordinator.cpp              # log line names the setting when != 8
include/midigenesis/orchestration/plan_tool_loop.h, src/orchestration/plan_tool_loop.cpp  # new
src/mcp/main.cpp                               # SIGPIPE ignored (POSIX)
tests/harness/subprocess.{h,cpp}               # RunSpec::closeStdout
tests/scripts/standins/mcp_buffering_standin.cpp  # mode closed-stdout-hang
tests/core_standalone/system_guard_check.cpp   # new: calls-per-turn + plan loop modes
tests/scripts/mcp_closed_stdout_check.cpp      # new: process check
tests/mcp/CMakeLists.txt                       # registrations
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows if dropped from core step
```

**Structure Decision**: unit-level checks in one Qt-free program with modes; the process check beside the other MCP
stdio checks.

## Complexity Tracking

None.
