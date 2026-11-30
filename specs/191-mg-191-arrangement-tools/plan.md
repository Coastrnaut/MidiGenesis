# Implementation Plan: MG-191 Arrangement tools

**Branch**: `worktree-agent-aff244ded4e2b1d4b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose arrangement analysis and planning as MCP tools: `arrangement.roles` (part roles, registers against
`gen::defaultLanes()`), `arrangement.density` (per-section, per-part onset density and active roles), `arrangement.orchestrate`
(preview of `gen::orchestrate` on a copy of unlocked parts with `gen::findClashes` before/after), `arrangement.templates` and
`arrangement.sections` (`gen::arrangementTemplates`, `findArrangementTemplate`, `parseTemplateSections`, `templateMinutes`) and
`arrangement.transition` (`gen::generateTransition`) — read-only — plus `arrangement.apply` (one MGL `adjust_track` per named part
through `WorkspaceSessions::createCandidate`, followed by a change-scope comparison that discards the candidate when anything
outside the declared parts changed).

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, support, music context), `mg_core` generators (`defaultLanes`,
`orchestrate`, `findClashes`, `arrangementTemplates`, `findArrangementTemplate`, `parseTemplateSections`, `templateBeats`,
`templateMinutes`, `templateSectionHasRole`, `generateTransition`), MGL (`Transaction`, `TxOpKind::AdjustTrack`)

**Storage**: none

**Testing**: `tests/unit/test_mcp_arrangement.cpp` (QtTest) with a seven-role fixture plan (DRUMS drums, BASS bass, PIANO piano,
LEAD lead, PAD pad, STRINGS strings, ARP arpeggio; sections A 4 bars, B 4 bars): roles/registers/notes recomputed from the compiled
score; density recomputed per section; orchestration preview vs `gen::orchestrate` on a copy, revision unchanged, locked part
skipped; templates/sections contiguity and totals; transitions window oracle for four kinds; apply scope (two parts changed, five
identical), locked, stale, unknown, duplicate, empty change, transpose range. MG-191 step in `tests/core_standalone/mcp_check.cpp`.

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: read-only previews; candidates only via the transaction engine; deterministic; bounded results (<= 256 KiB, pages)

**Scale/Scope**: 1 source, 1 QtTest, docs, goldens

## Constitution Check

I PASS. II offline, deterministic PASS. III toolservice only; generators reused unchanged PASS. IV no file writes; locks and
revisions enforced by the engine; scope verified after the transaction PASS. V test-first PASS. VI figures are measurements, no
arrangement-quality claims PASS. VII templates are generic conventions, no copied songs PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/music_tools.h   # + registerArrangementTools
src/mcp/arrangement_tools.cpp           # NEW: seven tools
src/mcp/tool_registry.cpp               # builtinRegistry() registers arrangement tools
tests/unit/test_mcp_arrangement.cpp     # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-191 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (reviewed)
docs/mcp/protocol.md                    # arrangement tools
```

## Migration

None. Goldens refreshed by the MG-184 D6 procedure (only added tools change).

## Fixtures and oracles

Seven-role plan (original, generic). Oracles recomputed in the test from the stored `mgl::Project` score: per part min/max pitch,
note count, lane from `gen::defaultLanes()`, out-of-lane count; per section onsets in [barToTick(start), barToTick(start+bars)),
beats = sum of numerators over the section bars; orchestration copy run through the same library call; scope = tracks whose
`Track` value differs between base and candidate.

## Negative tests

Unknown template, malformed custom sections, both/neither template and spec; transition window before bar 1, unknown next key;
apply: locked part, stale revision, unknown part, duplicate part, empty change, transpose out of MIDI range (engine refusal).

## Research citations

MG-046 orchestration lanes and clashes, MG-047 form templates, MG-048 transitions, MG-251 arrangement template catalog, MG-154
arrangement plan fields, MG-159 transaction contract.

## Gate

Seven-role test and change scope: `test_mcp_arrangement`, `core.mcp_standalone`, `mcp.stdio_*`; Debug/Release; Release +
core-only CTest `mcp|arrangement`.

## Complexity Tracking

No violations.
