# Implementation Plan: MG-220 Context compression

**Branch**: `worktree-agent-ac14d72a933857341` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/context_compression.h` and the Qt-free
`src/orchestration/context_compression.cpp`.

### `compressContext(snapshot, options)`

1. Validates the options.
2. Computes per-bar features once:
   - chords by onset bar;
   - per-track note count, pitch range and velocity sum.
3. Builds canonical JSON in this attempt order:
   1. bars;
   2. runs;
   3. sections;
   4. sections with the non-needed optional classes dropped, one at a time.

   The first attempt that fits the budget is kept.

Every build includes these parts:

- the schema, version, revision and sequence;
- the header: PPQ, key, meters, tempos and bar count;
- section anchors and track summaries;
- the motif library;
- constraint ids, kinds and owners. Values are included when not dropped, and are cut and redacted;
- every lock list, copied verbatim from the snapshot's lock summary;
- the features at the chosen detail level;
- the optional focus window;
- a retrieval hint;
- the list of omitted classes.

### Other functions

| Function | Behaviour |
|---|---|
| `retrieveNotes(snapshot, query)` | Bounded exact notes, by track and bar range or by ids |
| `retrievalToJson` | Serializes a retrieval result |
| `roleContextNeeds(role)` | Returns the classes the role needs |
| `contextDetailName` | Names a detail level |

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only (MG-202 snapshot, MGL motif content, MG-203 minimization check).

**Storage**: none

**Testing**: the QtTest suite `test_orch_context` covers:

- **Long fixture**: a lead-composer plan of about 1200 s, compiled, giving several hundred bars.
- **Short fixture**: the MG-217 plan with LEAD and BASS.
- **Locks**: many locked notes, a locked track, a locked chord and a locked section.
- **Budgets**: summaries from 1 KB to 64 KB, with detail getting coarser as the budget shrinks.
- **Determinism**: the same input gives the same summary.
- **Identifiers**: lock and reference ids are compared exactly against independent recounts.
- **Role-needed classes**: chords and note counts per section are compared against independent oracles.
- **Retrieval**: compared against an independent filter, including truncation, missing ids and bad queries.
- **Minimization**: summaries contain no paths or secrets, and redaction is checked with an injected secret-like
  constraint value.
- **Options**: bad options are refused.
- **Standalone step**: one step is added to the standalone orchestration check.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: summarizing a 600-bar composition takes well under a second in Release.

**Constraints**: deterministic; no title, no paths, no secrets; never truncates identifiers.

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: minimized payloads (MG-179) and labelled token estimates |
| IV MIDI correctness | Pass: retrieval returns the exact score notes |
| V Test-first | Pass: the red build is at `.autonomy/evidence/MG-220/red-phase-build.log` |
| VI Honest quality | Pass: no quality claims |
| VII Provenance | Pass: S071 (usage-based token accounting) and S074 (no shipped price constants; estimates labelled), per the register map |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/context_compression.h  # new
src/orchestration/context_compression.cpp                # new
tests/unit/test_orch_context.cpp                         # new
tests/core_standalone/orchestration_check.cpp            # + context step
docs/orchestration/context-compression.md                # new
docs/research/round2-musical-intelligence.md             # + MG-220 note
```

## Complexity Tracking

None.
