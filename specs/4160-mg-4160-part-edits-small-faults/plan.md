# Implementation Plan: Part edits do what they say (fill, rest, rename)

**Branch**: `fix/part-edit-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4160-mg-4160-part-edits-small-faults/spec.md`

## Summary

Three small faults in part edits, fixed at their source with the old route kept for everything else:
1. `mgl::planFill` (src/mgl/fill.cpp) gives its first AdjustTrack op only the PARAMs the fill engine knows (plus the
   track-wide `density_mode` and `energy_entry`), restores the full PARAM map in the restore op, and lists the left-out
   names in `FillPlan::paramsLeftOut`; `mgl fill` prints `note: [mgl.fill.params_left_out] ...` and the receipt field.
2. `replaceMotif` (src/mgl/transaction.cpp) and the MCP motif tool (src/mcp/tools/melody_tools.cpp) read `R` as a rest.
3. `mgl compile` gains `--seed-keys name|position` (default name, MG-1271's `CellSeedKeys`) and, with `--base` in name
   mode, warns `mgl.compile.part_renamed` for each part whose place holds a new name absent from the earlier song.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: none new; mg_core (Qt-free) and the CLI

**Storage**: none new; the patch JSON format and the MGL grammar are unchanged

**Testing**: CTest; one CMake script driving the `midigenesis` CLI (user's way) plus the existing fill core check

**Target Platform**: Windows x64 (record), Linux and macOS dev

**Project Type**: desktop app + CLI + Qt-free core library

**Performance Goals**: none (one extra map filter per fill, one name compare per part per compile)

**Constraints**: default outputs byte-identical (FR-002, FR-006); no provider, no network; mg_core stays Qt-free

**Scale/Scope**: 4 source files, 1 test script, 2 small fixture plans

## Constitution Check

- I Native toolchains: unchanged. II Offline deterministic core: no network; seeds unchanged in the default mode.
- III Modular engines: the fill engine choice is unchanged; only its parameters are filtered. IV MIDI correctness: default
  bytes pinned by SC-004. V Proportionate verification: one CLI test per AC with a planted fault. VI Honest quality: the
  left-out PARAM and the rename are told, never silent. VII Provenance: planted fixtures only, no copied music.
- Result: PASS (before and after design). No violations.

## Project Structure

### Documentation (this feature)

```text
specs/4160-mg-4160-part-edits-small-faults/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/cli.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/fill.h          FillPlan::paramsLeftOut
include/midigenesis/mgl/transaction.h   TxOp::params (in-memory only, never parsed or written)
src/mgl/fill.cpp                         filter + restore PARAMs
src/mgl/transaction.cpp                  adjustTrack applies TxOp::params; replaceMotif reads R as a rest
src/mcp/tools/melody_tools.cpp           R accepted as a rest
src/cli/mgl_cli.cpp                      fill note + receipt; compile --seed-keys and the rename warning
tests/cli/mgl/mg4160_part_edits.cmake    the CLI test (modes fill, rest, rename, same)
tests/fixtures/mgl/part_edits/           fill_param.mgl, rename_a.mgl, rename_b.mgl
tests/mgl/CMakeLists.txt                 registration (cli.mg4160.*)
```

**Structure Decision**: fix in place in the existing modules; no new module.

## Complexity Tracking

None.
