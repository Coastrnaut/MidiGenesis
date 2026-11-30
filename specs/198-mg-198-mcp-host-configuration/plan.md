# Implementation Plan: MG-198 MCP host configuration

**Branch**: `worktree-agent-aaa4b5b3f3248b5cd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a pure host-configuration generator to `mg_mcp` (`include/midigenesis/mcp/host_config.h`, `src/mcp/host_config.cpp`):
validates a request (host, server name, absolute executable path, roots, grants), quotes Windows command-line arguments, builds
the Claude Code `claude mcp add` command, the `.mcp.json` entry and the Claude Desktop `claude_desktop_config.json` document,
derives the host-side tool names (`mcp__<name>__<tool with . -> _>`) and the read-only allow-list from the registry, and flags
build-tree executable paths. `midigenesis_mcp --print-config HOST ...` prints it and exits. Documentation
`docs/mcp/host-configuration.md` gives the verified host facts, install procedure, allow-list rule and the observed vs
documented evidence; `docs/mcp/protocol.md` points to it and updates the compatibility rows for the observed Claude Code session.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, permissions `launchGrantable()`), `mg_core` JSON

**Storage**: none (the generator never writes; it prints)

**Testing**: `tests/unit/test_mcp_host_config.cpp` (QtTest), MG-198 step in `tests/core_standalone/mcp_check.cpp`, CTests
`mcp.print_config` (process prints valid JSON, exit 0) and `mcp.print_config_refused` (relative path -> exit 2, empty stdout)

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: no Qt, no I/O in the generator; ASCII output; no host configuration file is touched

**Scale/Scope**: 1 header, 1 source, main.cpp option, 1 QtTest, 2 CTests, docs

## Constitution Check

I native PASS. II offline (generator prints only; official pages read on the development machine) PASS. III toolservice layer,
no Qt PASS. IV no score change PASS. V test-first (red log) PASS. VI observed vs documented separated; no Desktop handshake claim
PASS. VII original text, MIT preserved PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/host_config.h   # NEW: HostKind, HostConfigRequest, quoteWindowsArg, hostToolName, readOnlyAllowList,
                                        #      looksLikeBuildTree, renderHostConfig
src/mcp/host_config.cpp                 # NEW
src/mcp/main.cpp                        # --print-config HOST [--name N] [--exe PATH] (with --root/--grant)
src/CMakeLists.txt                      # add host_config.cpp to mg_mcp
tests/unit/test_mcp_host_config.cpp     # NEW
tests/core_standalone/mcp_check.cpp     # MG-198 step
tests/CMakeLists.txt                    # mcp.print_config, mcp.print_config_refused
docs/mcp/host-configuration.md          # NEW
docs/mcp/protocol.md                    # link, matrix rows 10-12 updated with the observed session
```

## Migration

None: new option only; serving behaviour, goldens and tool list unchanged.

## Fixtures and oracles

Independent oracle: expected strings written by hand from the official examples (P9/P10) for one request with spaces; JSON
round-trip (parse, compare command/args with the request); registry side-effect classes for the allow-list.

## Negative tests

Relative exe/root, quotes and control characters in paths, unknown grant (`shell.exec`, `project.mutate`), bad server name
(`a.b`, empty, 65 chars), unknown host.

## Research citations

research.md R1 (code.claude.com/docs/en/mcp), R2 (modelcontextprotocol.io connect-local-servers), R3 (observed session), all
accessed 2026-11-30.

## Gate

Observed handshake only for Claude Code (owner session evidence); generator: `test_mcp_host_config::*`, `mcp.print_config`,
`mcp.print_config_refused`, `core.mcp_standalone`; Debug/Release; Release + core-only CTest.

## Complexity Tracking

No violations.
