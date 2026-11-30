# Implementation Plan: MG-282 Campaign improvements

**Branch**: `worktree-agent-a1d3e992cc6fb61ad` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/evolution/staged_campaign.h` and Qt-free `src/evolution/staged_campaign.cpp`: a staged
campaign format (`midigenesis.staged-campaign` v1) next to the unchanged MG-129 campaign. Each job runs
evolve -> critique -> refine -> finalize. Every stage reloads its inputs from the previous stages' artifacts
(project files and stage records whose hashes are cross-checked), writes its artifact atomically, and appends a
hash-chained lineage entry to an integrity-hashed checkpoint. Resume verifies checkpoint, chain and artifacts and
continues at the next stage, so interrupted and uninterrupted runs take the same path. Per-job budgets override
population/generations, set refinement proposals, cap note counts and optionally bound wall time. Finalists are
exported (MIDI copies + manifest) on completion and on demand.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core: MG-091 `evolve`, MG-281 `offlineCritique`/`critiqueToOperators`/`critiqueGuidedSearch`, analysis composite score and weight profiles, project save/load, `writeTextAtomic`, `sha256Hex`, SMF writer, exporter request JSON

**Storage**: campaign folder: campaign.json, checkpoint.json, jobs/<id>/{evolve,critique,refine}.json, {evolve,refine}.mgproj, best.mid, result.json, finalists/{finalists.json,<rank>-<id>.mid}, campaign_report.json

**Testing**: QtTest `test_staged_campaign`: uninterrupted baseline; stage-limit and cancellation interruptions vs baseline (lineage, records, MIDI hashes, finalist manifest byte-identical); per-job budgets; over-budget failure; tampering (truncated checkpoint, broken chain with recomputed integrity, edited artifact); config errors; finalist export errors; config JSON round trip

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: a 3-job campaign (population 4, 2 generations, 12-bar forms, 12 refine proposals) completes in seconds in Release

**Constraints**: 1..256 jobs, 1..64 finalists, budgets per FR-003; no clock data in compared artifacts

**Scale/Scope**: 1 header, 1 source, 1 test, docs section

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: offline critic only; wall budget opt-in and documented as non-deterministic |
| III Modular engines | Pass: MG-129 campaign untouched; new schema names |
| IV Locks | Pass: refinement uses MG-277 operators through MG-281 (locks honoured) |
| V Test-first | Pass: red log `.autonomy/evidence/MG-282/red-phase-build.log` |
| VI Honest quality | Pass: finalist ranking labelled as metric score, not musical quality |
| VII Provenance | Pass: lineage hash chain; critique provenance "offline metric critic" recorded |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/staged_campaign.h
src/evolution/staged_campaign.cpp
tests/unit/test_staged_campaign.cpp
docs/evolution/mutation-catalog.md      # + staged campaigns section
```

## Complexity Tracking

None.
