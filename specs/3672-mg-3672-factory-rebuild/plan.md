# Implementation Plan: Song factory rebuild and run decisions (MG-3672)

**Branch**: `feat/mg-3653-factory-core` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free `rebuildMidi` that recompiles a recorded chart with the product's chart builder and appends an MG-3659 `rebuild` event, and a run-level decision log reusing the MG-3659 event schema and chain checks. Expose both through `midigenesis factory rebuild` and `factory decision add|check|show`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core: orchestration/factory_record (MG-3659), mgl/chart (`compileChart`, `kTimingRules`), midi/smf (`writeFileAtomic`)
**Storage**: the song folder (record.json, events.jsonl, chart, MIDI); the run folder's decisions.jsonl
**Testing**: `core.factory_rebuild` (mg_core_tests factory_rebuild_check), `cli.factory_rebuild` (CMake script)
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library + CLI
**Constraints**: nothing written on any refusal; atomic MIDI write; deterministic builder
**Scale/Scope**: one song per call; a bulk rebuild is a loop over songs by the caller

## Constitution Check

- Qt-free core: src/orchestration only. PASS.
- Offline: no provider or network. PASS.
- Provenance: every rebuild and decision is an author-, reason- and hash-bearing event. PASS.
- No fabricated evidence: tests use synthetic charts. PASS.

## Project Structure

```text
include/midigenesis/orchestration/factory_record.h   # RebuildInput, rebuildMidi, decision log API
src/orchestration/factory_record.cpp                 # chain reader shared by song and decision logs
src/orchestration/factory_rebuild.cpp                # rebuildMidi (compileChart + event)
src/cli/factory_cli.cpp                              # factory rebuild, factory decision add|check|show
tests/core/test_factory_rebuild.cpp                  # core.factory_rebuild
tests/cli/factory_rebuild.cmake                      # cli.factory_rebuild
docs/cli/README.md
```

## Design

- The MG-3659 chain reader is generalised to read any event file from a given anchor hash; the song log uses the header hash, the decision log uses sha256("mg.factory.decisions/1").
- `rebuildMidi(dir, RebuildInput)`:
  1. builder id must equal `chart::kTimingRules` → else `factory.rebuild_builder`;
  2. `checkRecord(dir)`: any chain or schema problem refuses; mismatch on the chart or MIDI path refuses (`factory.record_mismatch`); the chart must be recorded; an unrecorded MIDI must be absent;
  3. read the chart, `compileChart` with the dialect and credit; an error problem or no notes → `factory.rebuild_chart`;
  4. write the MIDI atomically when bytes differ; append the `rebuild` event with files [chart, midi] and data {builder, chart_sha256, dialect, changed, warnings}.
- Decision log: `appendDecision(runDir, EventInput)` (kind forced to `decision`, data {rule, value, ref?}), `checkDecisions(runDir)`.

## Complexity Tracking

None.
