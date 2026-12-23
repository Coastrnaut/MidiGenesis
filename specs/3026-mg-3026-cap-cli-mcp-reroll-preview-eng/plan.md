# Implementation Plan: MG-3026 Reroll preview over CLI and MCP

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add the read-only MCP tool `generator.preview`. It takes generator.apply's arguments and runs the same two routes on copies: the plan transaction (`mgl::applyTransaction` on a copy of the project) and the context route (`edit::regenerateRegion` on a copy of the score). It returns the active parameters and per-family counts, and stores nothing. apply's argument checks are moved into one shared helper so that both tools refuse the same way. apply's reply and stored candidates stay byte-identical.

## Technical Context

**Language/Version**: C++20, mg_mcp (Qt-free, no sockets)
**Primary Dependencies**: `apply` in src/mcp/tools/generator_tools.cpp:344 (argument checks 345-372; context route around 373-447 with `edit::regenerateRegion` and `storeCandidate`; transaction route 448-500 with `createCandidate`); `registerGeneratorTools` (line 543; the apply schema 602-634); `mgl::applyTransaction` (include/midigenesis/mgl/transaction.h:102); `RegenReport`, `RegenTrackReport`, `ResolvedStrategy` (include/midigenesis/generators/edit.h); `WriteClass`/`Produces::DryRun` (include/midigenesis/mcp/write_class.h)
**Storage**: none (a preview writes nothing)
**Testing**: a new mg_core_tests program `reroll_preview_check` (pattern: tests/core_standalone/context_section_routes_check.cpp, registered in tests/core/CMakeLists.txt:635-640); the MCP stdio flow (tests/cmake/mcp_stdio_test.cmake with tests/fixtures/mcp/interop/tools.catalog.txt)
**Constraints**: Qt-free; deterministic; no provider; the tool catalog fixture gains one line (an explicit fixture change, named in the commit); no role subset change; no metric registry rows
**Scale/Scope**: one tool, one shared helper

## Constitution Check

- Qt-free core and MCP: PASS. Typed musical tools only, no shell, file or network access: PASS (read-only)
- Transactional changes and locks: the preview runs the same transaction rules on copies: PASS
- Historical fixture hashes: apply's schema hash in tools.catalog.txt is unchanged; one new line is added, stated explicitly: PASS
Re-check after design: PASS.

## Project Structure

```text
src/mcp/tools/generator_tools.cpp                 # checkRerollArgs(), preview(), registration of generator.preview
src/mcp/write_class.cpp (or where the class table lives)  # generator.preview -> dry_run / nothing
tests/core_standalone/reroll_preview_check.cpp    # new
tests/core/CMakeLists.txt                         # register the program and backlog.cap_3026.ac01
tests/fixtures/mcp/interop/tools.catalog.txt      # one new line for generator.preview
```

**Structure Decision**: everything stays in the generator tools file, beside apply, so the two routes cannot drift apart.

## Complexity Tracking

None.
