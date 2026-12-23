# Implementation Plan: MG-4140 Key pressure follows the note map in the lane export

**Branch**: `fix/midi-faults` (from fb5dd0b012) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The lane export moves notes by the lane's note map in `mapKeys` (src/export/lane_export.cpp:256-297) but `joinControls` (402-432) copies each part's controls unchanged, so a key-pressure event (ControlType::PolyPressure, `a` = key) keeps the old key. Fix: one helper `keyMapOf(c, lane, part)` builds the per-part map that `mapKeys` uses today (word entries first, then general ones, lines 261-265); `mapKeys` uses it, and `joinControls` gets the lane (`const Lane* map`, nullptr when the lane has no layout entry) and rewrites `e.a` of PolyPressure events through that part's map before the courses are compared and joined. An empty map changes nothing (early return), so no-map exports keep their bytes. The command (`midigenesis lanes export`, src/cli/lanes_cli.cpp:350-390) and MCP `export.lanes` (src/mcp/tools/export_tools.cpp:122-165) both call `buildLaneSong`, so both get the fix.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core lane export, daw layout (`layoutText`, `parseLayout`), SMF reader (`readSmf`), MGL compiler, mg_mcp
**Storage**: written .mid and layout .json in the test's work folder only
**Testing**: new `core.lane_pressure_follows_map` (core program); new `mcp.lanes_pressure` (CLI plus MCP, pattern of mcp.melody_harmonize, tests/cli/CMakeLists.txt:866-872); existing `core.lane_note_maps`, `core.lane_export`, `cli.lanes.export`, `cli.lanes.layouts`, `mcp.*` catalogue tests unchanged
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core export plus CLI and MCP
**Constraints**: no change without a map (FR-003); report JSON and MCP schema unchanged; MGL grammar unchanged (the fixture uses the existing `PRESSURE key value` PATCH form, docs/mgl/README.md:361-363)
**Scale/Scope**: about 25 lines in lane_export.cpp, two test programs, one MGL fixture

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: no network; the MCP test needs export allowed in the fixture only. PASS
- III Qt-free core: change in mg_core (src/export). PASS
- IV MIDI correctness: pressure lands on the key that sounds; read back by the SMF reader. PASS
- V proportionate verification: core cases, CLI and MCP read back, recorded base SHA. PASS
- VI honest claims: none. PASS
- VII provenance: hand-written fixture song. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/4140-mg-4140-lane-export-pressure-follows-map/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lane-pressure.md
└── tasks.md
```

### Source Code

```text
src/export/lane_export.cpp                          EDIT keyMapOf; mapKeys uses it; joinControls(…, const Lane* map) remaps PolyPressure keys; call site line 590 passes `from`
tests/core_standalone/lane_pressure_check.cpp       NEW  core cases and planted rejection
tests/core_standalone/mcp_lanes_pressure_check.cpp  NEW  command and export.lanes on one song, read back, base SHA
tests/fixtures/lanes/pressure-kick.mgl              NEW  kick (C2 = key 36) with PRESSURE C2 events, a guitar part
tests/generators/CMakeLists.txt                     EDIT register core.lane_pressure_follows_map (pattern 186-190)
tests/cli/CMakeLists.txt                            EDIT register mcp.lanes_pressure (pattern 866-872)
tests/r6/end_user_paths/honesty-reasons.json        EDIT reviewed entries for the two programs
```

Code read for this plan:
- `src/export/lane_export.cpp:256-297` `mapKeys`: per share, `to` built from entries with a fitting word, then general entries (emplace keeps the first); notes moved; doubles joined.
- `src/export/lane_export.cpp:402-432` `joinControls`: iterates `c.tracks[s.part].controls`, groups by course (`courseName`, line 369: PolyPressure = "key pressure"), compares parts' events, writes the first part's course.
- `src/export/lane_export.cpp:555-600`: `from` = layout entry (nullptr for extra lanes); `mapKeys` at 582, `joinControls` at 590.
- `include/midigenesis/core/daw_layout.h:77-81`: `layoutToJson`, `layoutText`, `parseLayout`.
- `src/cli/lanes_cli.cpp:82-85`: a layout argument with a dot or slash is a file.
- `src/mcp/tools/export_tools.cpp:126-127`: a layout text with `{` is parsed as a layout.
- `tests/core_standalone/mcp_melody_harmonize_check.cpp:75-100`: fixture opens an MGL, the score is read from the session, the CLI runs on a saved project.

**Structure Decision**: fix in the shared core export; tests on both ways in.

## Complexity Tracking

None.
