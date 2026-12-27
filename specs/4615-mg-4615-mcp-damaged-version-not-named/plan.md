# Implementation Plan: The MCP client is not told a damaged version's names

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

The song tools stop adding the damage context to the client's answer. They hand the damage to the server as a withheld error; the
server answers the client with the standard private refusal and writes the damage, with the MG-4114 words, to its own log.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `named()` and its callers (src/mcp/tools/song_workspace_tools.cpp:45-48, every call site (16 at the copy's commit)); `ToolOutcome`
(include/midigenesis/mcp/tool_registry.h:66-70); `McpServer::toolsCall`, `privateAnswer()` and `log()` (src/mcp/protocol/server.cpp:101,
:306-314, :345-352); `ws::isDamageCode`, `ws::withDamageContext`

**Storage**: none

**Testing**: the MG-4114 Qt process test `mg4114_damage_cli` (tests/cli/CMakeLists.txt:2255-2268) with new slots for non-head damage;
the MCP server's in-process tests for the non-damage cases

**Target Platform**: all three

**Constraints**: MCP stays network-free and typed; the command line and studio unchanged; core stays Qt-free (src/mcp has no Qt)

**Scale/Scope**: about 30 source lines, 2-3 tests

## Design (read at the copy's commit)

- **ToolOutcome**: add `std::optional<mg::Error> withheld;`: an error the client is not told; the server logs it.
- **Tools**: `named()` becomes `withheldIfDamaged(ctx, e)`: for a damage code it returns an outcome with `withheld = e` and an empty
  answer; other errors return as today. All `fail(named(...))` and `refusedWith(named(...), ...)` sites go through it. For
  `refusedWith` (:387) a damage error drops the report too, since the report would name the version.
- **Server**: after a tool runs, if `withheld` is set, log at Warning: "refused <tool> (" + code + ": " + withDamageContext(...) + ")",
  each damage message once per server run, then answer `privateAnswer()`; the audit row records `decision = "private"`,
  `outcome = "not_run"` as the private refusal does.
- **Unchanged**: `withDamageContext` and the command line and studio callers (studio_core.cpp:797, :1378; ws_cli.cpp:178).

## Constitution Check

- Privacy (VII): less told to an outside client; the person still learns the damage from the log. Pass.
- MCP typed tools only, no new tool or schema. Pass.
- Owner text rule: the client text is the existing private refusal in a new path; FR-001 marked WAITING FOR OWNER. Noted.

## Project Structure

```text
include/midigenesis/mcp/tool_registry.h      # withheld field
src/mcp/tools/song_workspace_tools.cpp       # withheldIfDamaged at every error site
src/mcp/protocol/server.cpp                  # log and private answer
tests/cli/ws_provider/test_mg4114_damage_cli.cpp   # non-head damage slots (merge base, older revision)
tests/cli/CMakeLists.txt                     # register the new slots beside backlog.mg_4114.*
```

## Complexity Tracking

None.
