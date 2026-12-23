# Implementation Plan: MGL operator guards (MG-1716)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Measured on the slot build before any change (scratch probe, 2026-12-22): AC-1 not met (format `--out` overwrites the
source); AC-2 not met (`PATCH TRACK LEAD BAR 9` on a 4-bar plan validates with exit 0); AC-3 met (CLI exit 5 and MCP
`ok: false`, both `mgl.patch.unknown_track`). So: AC-1 adds a same-file refusal to `mgl format`; AC-2 adds a new code
`mgl.patch.beyond_song` to the shared patch stage (run by CLI validate, MCP mgl.validate, the studio check and
compile); AC-3 is a residual proved by its test.

## Technical Context

**Language/Version**: C++20, CMake scripts for CLI tests
**Primary Dependencies**: src/cli/mgl_cli.cpp (cmdFormat), src/mgl/patch.cpp (applyPatches), src/mgl/diagnostic_registry.cpp, src/mgl/diagnostic_census.cpp (seed)
**Storage**: none
**Testing**: tests/cli/mgl_operator_guard_mg1716.cmake with -DCASE=ac01|ac02|ac03, registered in tests/mgl/CMakeLists.txt as backlog.cap_0260.ac01_refuse_mgl_format_overwriting_source, backlog.cap_0260.ac02_refuse_patch_beyond_last_section, backlog.cap_0260.ac03_refuse_patch_unknown_track_validate
**Constraints**: codes never renamed; Qt-free core; registry and census goldens regenerated and named
**Scale/Scope**: about 20 product lines

## Constitution Check

- Qt-free core: patch.cpp stays in mg_core. PASS.
- Stable diagnostic codes: one new code, none renamed. PASS.
- Transactional changes and no silent writes: the format refusal happens before any write. PASS.
- Spec Kit: this folder. PASS.

## Design

1. cmdFormat: when `--out` is given and the same-file helper reports the input and output are one file, print
   `error: --out names the input file '<PLAN>'; format never overwrites the plan it reads` and return 2 before any
   write (after argument checks, before reading).
2. applyPatches: after the unknown-track check, when the composition has bars (totalBars > 0) and the patch's first
   score bar is at or after totalBars, fail with `mgl.patch.beyond_song`: `patch bars A..B start after the last bar of
   the song (bar N)`, path `/patches/i`, hint `patch bars within 1..N` (first bar 0 with a pickup).
3. Registry row for `mgl.patch.beyond_song` (stage patch, error, always a hint) and a census seed so Q1..Q4 are
   measured; regenerate resources/mgl/diagnostics.json, the MANIFEST digest and the census table (shared with MG-2695
   in this branch; named in the report).

## Project Structure

```text
src/cli/mgl_cli.cpp, src/mgl/patch.cpp, src/mgl/diagnostic_registry.cpp, src/mgl/diagnostic_census.cpp
tests/cli/mgl_operator_guard_mg1716.cmake (new), tests/mgl/CMakeLists.txt
resources/mgl/diagnostics.json, resources/MANIFEST.json, tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md (regenerated)
```

## Complexity Tracking

None.
