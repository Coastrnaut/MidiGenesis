# Implementation Plan: MG-187 Generator tools

**Branch**: `worktree-agent-a1868057dddcdd166` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose `gen::GeneratorRegistry::builtin()` through MCP: `generator.describe` (catalog record with parameter specs),
`generator.run` (any strategy over a caller-stated context; notes + provenance), five typed convenience tools
(`generator.melody|bass|drums|chords|arpeggio`, strategy enum restricted by role, documented default) and `generator.apply`
(workspace candidate via an MGL transaction `adjust_track{engine}` + `regenerate_phrase{seed}`). A private "music context"
module turns validated tool arguments (key, meter, tempo, chords as symbols or roman numerals, bars, register) into a
`gen::Context`/`StrategyInput`, reused by MG-188/MG-189.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, MG-186 support), `mg_core` (`gen::GeneratorRegistry`,
`gen::catalogFingerprint`, `theory::findScale|parseChordSymbol|romanToChord|pitchClassFromName`, `mgl::Transaction`,
`WorkspaceSessions::createCandidate`)

**Storage**: none (candidates in session memory only)

**Testing**: `tests/unit/test_mcp_generators.cpp` (QtTest): every registry strategy run through `generator.run` with the catalog
fixture context (roman chords `i VI III VII`, D minor, 128 BPM, seed 2026) → fingerprint equals `registry.run` +
`catalogFingerprint` (oracle); determinism; describe vs registry info; >= 10 parameter/context negatives; convenience enums and
defaults; apply on a fixture project (candidate created, project revision unchanged, notes outside region unchanged, locked
track and stale revision refused, section override refused); 256 KiB bound. MG-187 step in `mcp_check.cpp` (Qt-free).

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library (toolservice) + stdio executable

**Performance Goals**: a run of <= 64 bars completes within the 10 s tool budget; the all-strategy test completes in seconds

**Constraints**: read-only previews; apply only via `createCandidate` (transaction engine); deterministic; bounded

**Scale/Scope**: 1 private header + 1 source for context, 1 source for tools, 1 QtTest, docs, goldens

## Constitution Check

I PASS. II offline, deterministic (explicit seed, registry substream by id) PASS. III tools in toolservice, generators reused
unchanged, Qt-free PASS. IV locks/base revision enforced by the transaction engine; no file writes PASS. V test-first PASS.
VI provenance states method origin from the catalog, no quality claims PASS. VII no copied material PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/music_tools.h   # + registerGeneratorTools
src/mcp/music_context.h                 # NEW (private): context argument schemas + builder (key, meter, tempo, chords, register)
src/mcp/music_context.cpp               # NEW
src/mcp/generator_tools.cpp             # NEW: describe, run, 5 convenience tools, apply
src/mcp/tool_registry.cpp               # builtinRegistry() registers generator tools
tests/unit/test_mcp_generators.cpp      # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-187 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (reviewed)
docs/mcp/protocol.md                    # generator tools
```

## Migration

None; new tools only. Golden `tools/list` lines regenerated under the MG-184 D6 review procedure.

## Fixtures and oracles

- Catalog fixture (`gen::catalogFixtureInput`, seed `gen::kCatalogFixtureSeed`) is the oracle for reachability/fingerprints.
- Apply: `mgtest::kSmallPlan` (C major, 4 bars, BASS `bass_octave`) and a two-section plan with a section override; oracle =
  MG-186 `score.notes` on project vs candidate, `mgl::revisionOf`.

## Negative tests

Unknown strategy, unknown parameter, out-of-range parameter, duplicate parameter, bad chord symbol (index reported), bad roman
numeral, unknown scale, unknown tonic, `low >= high`, schema bounds (bars 65, params 33, unknown field), convenience strategy not
serving the role, apply: locked track, stale revision, section override, unknown track, project not open.

## Research citations

MG-051/MG-059 registry and catalog contracts (parameter validation, substream by id, fingerprints); P6 (structured results,
tool errors as results); MG-159 transaction contract (locks, revisions). Context defaults follow `catalogFixtureInput`.

## Gate

Every strategy reachable, parameter validation, provenance: `test_mcp_generators`, `core.mcp_standalone`, `mcp.stdio_*`;
Debug/Release build; Release + core-only CTest `mcp|generators`.

## Complexity Tracking

No violations.
