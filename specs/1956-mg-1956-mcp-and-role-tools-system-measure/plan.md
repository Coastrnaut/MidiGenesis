# Implementation Plan: Bounded-domain screen of the role tools (MG-1956)

**Branch**: `feat/r7-g134-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free, deterministic library in mg_mcp builds the q9-rule-v2 section 9 parameter domains from the strict input
schema of each tool a role is offered (MG-361 bridge output, `ai::ClientTool`), builds the combinations (full product
up to 100,000, else a greedy pairwise covering design), runs each combination through the tool's offline handler and
passes each output to a caller-supplied collision check. The report lists every collision and failed call. The 9c
matcher and the reference list R stay research inputs (blocked; see research.md R5).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (Json, Result), mg_mcp (role tool bridge, `ai::ClientTool`)
**Storage**: none (report is an in-memory result)
**Testing**: CTest `mcp.role_tools_domain_screen` (mg_core_tests program `role_tools_domain_screen_check`)
**Target Platform**: Windows x64 (Linux/macOS dev builds unchanged)
**Project Type**: library inside mg_mcp
**Performance Goals**: a 100,000-combination product of a planted no-op tool screens in under 60 s in Release
**Constraints**: offline, no provider, no workspace write, deterministic for a screen seed, Qt-free
**Scale/Scope**: per tool at most 100,000 combinations by product; pairwise design size reported

## Constitution Check

- Qt-free core: the library lives in mg_mcp, which does not link Qt. PASS.
- Offline default: no provider call; handlers run locally. PASS.
- MCP typed tools only, role tools read/analyse/propose only: no new tool; the screen calls the tools already offered.
  PASS.
- No fabricated evidence: the report never claims a 9d PASS; it states the collision check used and what is not
  covered. PASS.

## Project Structure

```text
include/midigenesis/mcp/domain_screen.h      # public API (new)
src/mcp/tools/domain_screen.cpp              # domains, combinations, screen (new; globbed into mg_mcp)
tests/core_standalone/role_tools_domain_screen_check.cpp   # check program (new)
tests/core/CMakeLists.txt                    # registration (shared file, one block)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one sorted row (shared file)
```

**Structure Decision**: one header, one source, one check program; no CLI command, MCP tool or schema literal, so the
interface index is unchanged.

## Complexity Tracking

None.
