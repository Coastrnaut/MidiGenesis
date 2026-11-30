# Implementation Plan: MG-186 Read-only inspection tools

**Branch**: `worktree-agent-a1868057dddcdd166` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add seven read-only MCP tools to the built-in registry: `score.summary`, `score.sections`, `score.notes`, `score.harmony`,
`score.motifs` (session project or candidate, resolved through `WorkspaceSessions` without changing it) and `metrics.catalog`,
`engines.search` (built-in catalogs: `analysis::metricRegistry()`, `gen::GeneratorRegistry::builtin()`). Every list view uses one
paging contract (`offset`, `limit`, `total`, `next_offset`, `items`; `-1` = end) with schema-enforced page maxima, and every
result is held to 256 KiB with 512-byte text truncation. Shared helpers (schema fragments, paging, target resolution, text
bounding) live in a private header reused by MG-187..MG-189.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (ToolRegistry, schema validator, WorkspaceSessions), `mg_core` (`mg::Composition`,
`TimeMap`, `theory::spellPitchClass`, `analysis::metricRegistry`, `gen::GeneratorRegistry::builtin`)

**Storage**: none (reads in-memory session projects/candidates only)

**Testing**: `tests/unit/test_mcp_inspection.cpp` (QtTest; temporary root with the reference plan and a small plan): oracle =
the score compiled independently in the test with `mgl::compile` (same seed as the workspace) and the registries; paging
concatenation; schema negatives (>= 12); 256 KiB bound on all responses; revision/candidate-count invariance; candidate
views; typed errors. MG-186 step in `tests/core_standalone/mcp_check.cpp` (Qt-free, core preset).

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library (toolservice) + stdio executable

**Performance Goals**: each call O(items in score) with a bounded page; < 100 ms on the reference project

**Constraints**: read-only; no Qt/network/file I/O in tools; no absolute paths; deterministic output (score order, registry order)

**Scale/Scope**: 1 public header, 1 private header, 1 source, 1 QtTest, mcp_check step, docs, golden refresh

## Constitution Check

I native toolchain PASS. II offline/deterministic PASS (no I/O, registry order). III toolservice layer only, core reused, Qt-free
PASS. IV score read only, locks untouched PASS. V test-first with red log PASS. VI bounded, no quality claims (metric catalog
returns descriptions, not judgements) PASS. VII no copied material PASS. Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/186-mg-186-read-only-inspection-tools/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/inspection.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mcp/music_tools.h   # NEW: registerInspectionTools (+ later MG-187..189 register functions)
src/mcp/tool_support.h                  # NEW (private): schema fragments, paging, target resolution, text bounding
src/mcp/inspection_tools.cpp            # NEW: seven tools
src/mcp/tool_registry.cpp               # builtinRegistry() registers inspection tools
tests/unit/test_mcp_inspection.cpp      # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-186 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list lines regenerated (reviewed)
docs/mcp/protocol.md                    # inspection tools, paging, bounds
```

**Structure Decision**: one source per feature group under `src/mcp/`, registered from `builtinRegistry()` like MG-183/185.

## Migration

None: new tools only. Existing tool names, schemas and fixture hashes are unchanged; only the `tools/list` golden lines grow
(regenerated per the MG-184 D6 procedure: build, run, review each changed line, keep `@VERSION@`).

## Fixtures and oracles

- Reference plan `tests/fixtures/mgl/text/reference_plan.mgl` (D minor, 160 bars, BASS + LEAD) copied into a temporary root;
  oracle: `mgl::compile(parseAny(text), seed 1)` in the test, i.e. independently of the tool code.
- Candidate: `adjust_track BASS transpose 2` via `candidate.create`; oracle: the candidate's notes differ by +2 semitones.
- Catalog oracles: `metricRegistry()` order/count, `GeneratorRegistry::builtin().list()` filtered in the test.

## Negative tests

Unknown property, wrong type, limit 0 / above max, negative offset, bad id pattern, oversized query, unknown role enum, bar
range `from > to` (handler error), unknown track, unopened project, foreign candidate, closed session.

## Research citations

P6 (tools/list cursor pagination, structured output conforming to outputSchema, tool errors as results), P3 (stateless
requests: every call carries its handles). Offset paging instead of opaque cursors: research D2.

## Gate

Schema validation, paging and bounded context: `test_mcp_inspection`, `core.mcp_standalone`, `mcp.stdio_legacy|modern|noise`
(goldens), Debug/Release build, Release + core-only CTest `mcp|inspection`.

## Complexity Tracking

No violations.
