# Implementation Plan: MG-254 Advanced generator composition

**Branch**: `worktree-agent-a4396ff705c70cfd1` (spec dir `254-mg-254-advanced-generator-composition`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free, declarative generator pipeline to `mg_core` (`midigenesis/generators/pipeline.h`,
`src/generators/pipeline.cpp`): a JSON document (`midigenesis.pipeline` v1) is parsed into typed stages, validated
as a whole (references, layer types, roles, bounds) before anything runs, then executed in declared order with
stage-local random substreams. Results carry per-stage provenance and fingerprints. `applyPipeline` writes
outputs into a `Composition` transactionally (copy, mutate, commit) honouring track and note locks. The CLI gains
`midigenesis pipeline FILE.json [--seed N] [--out FILE.mid] [--json]`. A Qt-free check executable
`pipeline_core_check` (CTest `core.generator_pipeline`, every preset incl. core-only) holds the property, oracle,
provenance and negative tests; CLI tests cover the file path.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `GeneratorRegistry::builtin()` (run, info, enabled), `catalogFingerprint`, `applyGroove`/`grooveTemplates`, `humanize`, `Context`, `Json`
**Storage**: pipeline documents are JSON files (fixtures under `tests/fixtures/pipeline/`); no persistence added
**Testing**: `core.generator_pipeline` (Qt-free check exe), `cli.pipeline_run`, `cli.pipeline_reject`; regressions `catalog.*`, `benchmark.round1_baseline`, studio tests
**Target Platform**: Windows 11 x64 Debug/Release/core-only Debug
**Project Type**: library + CLI
**Performance Goals**: a 32-stage, 64-bar pipeline completes in < 2 s Release (bounded by FR-007)
**Constraints**: no change to strategies, catalog fixtures, MCP goldens, baseline; no edits to src/mcp, src/mgl, src/ai, src/orchestration, src/evolution
**Scale/Scope**: bounds 32 stages, 16 outputs, 64 bars, 4096 notes/layer, 8 transforms/stage, 16 sequence repetitions

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | MSVC/CMake presets, no new dependency | PASS |
| II Qt-free deterministic offline core | pipeline in `src/generators`, seeded substreams named by stage id, no I/O except the CLI | PASS |
| III Modular engines | uses registry public API only; generated code never loaded (pipelines are data) | PASS |
| IV Locks | apply is transactional; locked tracks refused; locked notes byte-identical | PASS |
| V Test-first | red build of `pipeline_core_check` before `pipeline.h` exists | PASS (planned) |
| VI Honest claims | fingerprints are structural; no quality or listening claim | PASS |
| VII Provenance | design lineage S043, S044, S051 (existing register entries); per-stage provenance records | PASS |

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/generators/pipeline.h     # types, parse/validate/run/apply, bounds constants
src/generators/pipeline.cpp                   # implementation
src/cli/main.cpp                              # `pipeline` command (usage line added)
tests/core_standalone/pipeline_check.cpp      # Qt-free checks (CTest core.generator_pipeline)
tests/fixtures/pipeline/*.json                # 3 valid pipelines + negative table inside the check
tests/CMakeLists.txt                          # registrations
docs/guides/generator-pipelines.md            # user guide + operation table
docs/research/round2-musical-intelligence.md  # feature notes (lineage, no new sources)
```

## Design

- Types: `LayerType {Pitched, Percussion}`; `PipelineStage {id, op, inputs, strategy, role, low, high, params (map<string,double>), transforms (vector<TransformSpec>), every}`; `TransformSpec {name, map<string,double> args, string text}`; `PipelineOutput {layer, role, trackId}`; `Pipeline {seed, startBar, bars, stages, outputs}`.
- Ops: `generate`, `transform` (motif/rhythm/expression/arrangement transforms in order), `follow`, `rhythm_pitch`, `merge`, `snap_chords` (as transform `snap_chord`).
- Transforms: `transpose{semitones}`, `transpose_degrees{steps}`, `invert{axis}`, `retrograde`, `augment{factor}`, `diminish{factor}`, `sequence{interval, repetitions}` (copies shifted by region span), `snap_chord`, `quantize{grid_ticks}`, `groove{name, amount}`, `velocity{scale, offset}`, `humanize{amount}`, `articulation{name}`, `double_octave{octaves}`, `clamp_range{low, high}`.
- Validation is total before execution (`validatePipeline`): schema/version, bounds, unique ids, references to earlier stages, op/transform known, args present and finite and in range, strategy known/enabled, role in strategy roles, type compatibility propagated statically (generate role -> type).
- Execution: `RandomStream root(seed)`; generate uses `registry.run(id, input, root.substream("pipeline:" + stageId))` (the registry then substreams by strategy id); humanize uses `root.substream("pipeline:" + stageId + ":humanize")`. Note ids are reset to 0 inside layers (canonical); sorted by (start, pitch).
- Provenance: `StageRecord {stage, op, strategy, strategyVersion, params (resolved defaults included), stream, inputs, notesIn, notesOut, skipped, fingerprint, note}`; `PipelineResult {layers map, records, outputs, fingerprint}` where fingerprint = SHA-256 over record fingerprints in order (reuse `catalogFingerprint` on concatenated canonical layers).
- Apply: `applyPipeline(Composition&, const Pipeline&, const PipelineResult&) -> Result<ApplyReport>`; works on a copy; for each output resolves target (track id or first by role or new track), refuses locked, removes unlocked notes with onset in region, inserts layer notes with onset in region (clipped), allocates ids, sorts; commits only when all outputs succeeded.
- Errors (`pipeline.*`): bad_json, bad_schema, bad_version, empty, too_many_stages, too_many_outputs, bad_region, duplicate_layer, unknown_layer, unknown_op, unknown_transform, bad_param, too_many_transforms, unknown_strategy, disabled_strategy, role_mismatch, type_mismatch, pitch_out_of_range, too_many_notes, stage_failed, locked_track, unknown_track.

## Oracles and properties (core.generator_pipeline)

1. Determinism: two runs, same seed -> identical records and layers; seed 7 vs 8 -> generate layers differ (open strategy).
2. Direct equivalence: generate layer == `registry.run` with the same input and stream.
3. Identities: empty transform list; retrograde twice; invert(a) twice; transpose(+n,-n); augment(k) then diminish(k); velocity scale 1 offset 0; quantize on grid-aligned input.
4. Order sensitivity: [transpose +12, clamp_range] vs [clamp_range, transpose +12] differ and each equals a hand-computed result on a 4-note fixture layer.
5. Hand oracle: retrograde/augment/invert of a 4-note layer equal literal expected notes.
6. Conditioning invariants: follow subset/range/chord-tone/below-source; rhythm_pitch timing and pitch-cycle equality.
7. Stream locality: inserting an unrelated generate stage leaves other layers identical.
8. Provenance: records in stage order, strategy version equals registry info, stream names, counts, fingerprints recomputed independently.
9. Apply: locked note preserved, outside-region events byte-identical, chords/sections unchanged, locked track refused with composition unchanged, second-output failure rolls back.
10. Negative table: >= 15 documents, each with its expected code.

## Complexity Tracking

None.
