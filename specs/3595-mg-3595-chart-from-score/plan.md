# Implementation Plan: MG Chart from score, minimum (trace, refresh and exact event delta)

**Branch**: `feat/mg-3595-f8-min` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3595-mg-3595-chart-from-score/spec.md`. MG-3595 is reserved for design
v2 F8 and is not yet in the ledger.

## Summary

The chart expansion (MG-3571) gains a trace per placed note. The trace records:
- the source event and the placement;
- the repeat ordinal and the part;
- for derived and layered notes, the parent's trace, the derivation and a child ordinal.

`toComposition` can return the traces keyed by note id. It never changes the score or the SMF.

A Qt-free core function `refreshFromScore(score, revision)` in the workspace module does the rest:
- It reads the MG-3573 chart keys of a score and checks the kept source hash and timing version.
- It asks F1 `checkChart` whether the source is blocked.
- It rebuilds the base with `chartEnvelope`, the import path itself.
- It compares the base and the current score under design v2 equality.

The result is one `mg.chart.refresh/1` object:
- `unchanged` when nothing differs;
- `delta` with an exact note and control delta (`mg.chart.delta/1`) that is applied back to the base and checked;
- `refused` with the first mismatch named.

`studio chart from-score` and the MCP read tool `chart.from_score` return that object unchanged. Nothing is written.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang as in the presets)

**Primary Dependencies**: mg_core only. From MG-3570..3573: the chart reader and expansion, `toComposition`,
`compileChart`, `chartEnvelope`, `chartSourceOf` and the metadata keys. From F1: `checkChart` and `checkJson`.

**Storage**: none. Read only. The CLI and MCP read one workspace snapshot.

**Testing**: CTest, one check program `tests/mgl/chart_refresh_check.cpp` with these cases:
- `core.chart_refresh`, `core.chart_trace`, `mcp.chart_from_score` and `cli.studio.chart_from_score`;
- an unregistered `corpus` case for the 400-song development run.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: library function plus CLI and MCP surfaces.

**Performance Goals**: SC-007, under 1 s per corpus song. A refresh is two compiles (base score and traces) plus
linear comparisons.

**Constraints**:
- offline, deterministic, Qt-free core;
- no write effect;
- every existing chart output stays byte-identical (SC-006).

**Scale/Scope**: up to 27 chart lanes, 400 corpus songs.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only. |
| II Offline deterministic core | Pass: Qt-free, no provider or network; same input, same JSON bytes. |
| III Modular, safe integrations | Pass: core function in mg_core; CLI and MCP only call it; MCP tool read only, opaque project id. |
| IV Verified MIDI correctness | Pass: the delta is applied back and compared under v2 equality; SMF bytes unchanged (existing goldens). |
| V Proportionate verification | Pass: targeted tests per FR/SC plus the corpus development run. |
| VI Honest claims | Pass: claims only exact reproduction or the named refusal, never musical quality. |
| VII Provenance | Pass: own fixtures only; writer label reported; no holdout read. |
| Studio 2.0 human control | Pass: read only; locks reported, never changed; no promotion. |

Post-design re-check: no change.

## Design decisions

1. **Traces (FR-001, FR-002)**.
   - `Placed` gains a `trace` key and the parts it needs.
   - `BuiltNote` and the writer's `Sounding` gain the trace key and part index.
   - Base notes use `<event>@<placement>/r<repeat>`. A loop's repeat is its pass index `k`. A bar-by-bar placement's
     repeat is `floor((i - a + start) / bars)`.
   - Each anvil layer and each KIT drum pitch adds `.v<j>`, and the note pass adds `/p<part>`.
   - Derived notes use `<parent key>><derivation>.c<child>`.
     - The derivation is `s<section>.d<job>` for a section derive line, or `L<layer>` for a LAYER.
     - The child ordinal counts the children already made from that parent in the section, so two children of one
       source differ.
   - `toComposition(song, doc, std::map<StableId, NoteTrace>* traces = nullptr)` fills the map only when asked. Motif
     labels and note ids stay as today.
2. **Base (FR-003)**. The base score is `chartEnvelope(text, dialect, writer, {buildDate})`, so it is exactly what the
   import committed, ids included. The traces come from one more `compileChart` + `toComposition` with the same
   options. Note ids are allocated in the same order, so the keys match; the test checks it.
3. **Order of checks (FR-008)**:
   1. `chart.project.no_source` (MG-3573);
   2. `chart.refresh.source_mismatch`;
   3. `chart.refresh.timing_version`;
   4. F1 blocking (F1's distinct error codes, with diagnostics);
   5. the build's own code;
   6. `chart.refresh.unrepresentable`, in FR-004 order (title, key, key changes, tempo map, metre map, sections,
      chords, motifs, seed, the lane list field by field). The first difference becomes the `mismatch` sentence.
4. **Note delta (FR-006)**. Per lane, notes are matched by id.
   - An id in the base only is a `delete`; an id in the current score only is an `insert`. An id in both with another
     start, duration, pitch, velocity or articulation is a `replace`.
   - Lock flag, motif label and note id do not decide equality. A lock flag change goes to `locks.changed`.
   - Entries are ordered by lane, then the base order (deletes and replaces), then the current order (inserts).
   - A note id that repeats within a score is refused as `chart.refresh.not_reproduced`: the delta cannot bind it.
5. **Control delta**. Per lane, the equal leading and trailing runs are kept. The rest is replaced pairwise in order,
   then the extra entries are inserted or deleted. Each entry carries the base position.
6. **Proof (FR-007)**. The delta is applied to a copy of the base. Its lanes are then compared with the current score
   as sorted note tuples (id-free, with multiplicity) and exact control lists. A failure is a refusal, never a result.
7. **Reports (FR-010)**:
   - the `locks` object lists locked lanes, locked note ids and lock flag changes;
   - `writer` is the kept writer label;
   - `other_changes` names lane fields that do not decide equality (mute, solo, group, engine) and changed metadata
     keys outside `mgchart.*`.
8. **Surfaces (FR-011)**.
   - `studio chart from-score [--branch B | --revision R]` on `--project`. It follows `studio album export`'s
     revision addressing and exits 0 for every verdict, 2 for usage, and the shared workspace mapping otherwise (exits {0,1,2,3,4,5,7}).
   - The MCP tool `chart.from_score {project_id}` reuses F5's song-workspace binding (`mcp.song.unavailable`,
     `chart.from_score.unknown_project`). It is read only, with permission `mgl.read`.
   - Both pass the snapshot's revision id to the core, so all three objects are equal.
   - Comparison runs on both scores in their stored form (`toJson` then `compositionFromJson`). An in-memory chart score
     keeps a source channel without a port, which the workspace does not store (found while testing).
   - The tool count becomes 87. Role tool lists are unchanged.
9. **Placement**. The core function lives in `src/workspace/chart_refresh.cpp`
   (`include/midigenesis/workspace/chart_refresh.h`, namespace `mg::ws::chartproj`). It needs `chartEnvelope` and the
   metadata keys, and the workspace module is part of mg_core (Qt-free).

## Project Structure

### Documentation (this feature)

```text
specs/3595-mg-3595-chart-from-score/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/refresh.md
└── checklists/requirements.md, checklists/review.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart.h            NoteTrace; trace fields on BuiltNote; toComposition traces out-parameter
src/mgl/chart_expand.cpp                   trace keys on Placed (base, anvil/KIT, derived, LAYER) and BuiltNote
src/mgl/chart_smf.cpp                      Sounding keeps the trace; toComposition fills the optional map
include/midigenesis/workspace/chart_refresh.h, src/workspace/chart_refresh.cpp   refreshFromScore, toJson
src/cli/studio/studio_chart.cpp            chart from-score
src/mcp/tools/mgl_tools.cpp                chart.from_score
tests/mgl/chart_refresh_check.cpp, tests/mgl/CMakeLists.txt
generated catalogs, README/docs tool counts, parity/coverage/boundary maps (as for F5)
```

## Complexity Tracking

None.
