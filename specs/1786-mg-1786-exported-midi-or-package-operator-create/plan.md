# Implementation Plan: Headless production MIDI equals the studio window's, for one revision (MG-1786)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one shared default for production options (`exporter::defaultProductionOptions(name, ppq)`), use it in the headless
`studio export --format production` and (split b) in the studio window's `exportProductionMidiTo`. A CMake-driven test exports
an older revision headlessly and through the shared entry point with the window's options, and compares the two `song/` trees by
relative path and sha256, with a planted conductor-drop control. The parity map's stale reason is corrected; the entries stay
divergent (the `export` command's seam is the bundle export) and gain the shared call token in split b.

## Technical Context

**Language/Version**: C++20; CMake 3.25 test scripts
**Primary Dependencies**: mg_core (src/export), mg_studio_cli (src/cli/studio); Qt only in split b
**Storage**: workspace folder (read-only open of revision R); export folders in the test's work dir
**Testing**: CTest; `mg_core_tests export_guard_check` (tests/core_standalone), `midigenesis_ws`, the parity checks
**Target Platform**: Windows x64 of record; Linux, macOS CI
**Project Type**: desktop app + CLI over a Qt-free core
**Performance Goals**: none (correctness feature)
**Constraints**: production MIDI bytes unchanged; mg_core Qt-free; offline; stored projects replay unchanged
**Scale/Scope**: about 40 lines product code, one test mode, one CMake script, map edits

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I | no new toolchain | Pass |
| II | deterministic: both routes are pure functions of revision R and the options | Pass |
| III | shared default in src/export; GUI only calls it (split b) | Pass |
| IV | the comparison reads both written trees; the conductor check reads the song file back with `midi::readSmf` | Pass |
| V | feature test plus parity checks and the touched cli/studio suite | Pass |
| VI | parity map keeps the production pair divergent and never counts it as parity | Pass |
| VII | no third-party changes | Pass |

Post-design: pass.

## Design (real code)

1. `include/midigenesis/export/production_midi.h` (struct `ProductionOptions` at line 76): add
   `ProductionOptions defaultProductionOptions(const std::string& name, int ppq);` returning name, the "none" articulation map
   (`builtinArticulationMap("none", ppq)`), `excludeMuted = false`, `programChanges = true`, no lanes, no clips. Defined in
   src/export/production_midi.cpp.
2. `src/cli/studio/studio_album_export.cpp` (format production, line ~395): start from
   `defaultProductionOptions(kSongStem, score.timeMap.ppq())`, then apply the command's options (exclude-muted,
   no-program-changes, articulations, clips) exactly as today. With no options the result equals today's options, so bytes stay.
3. Split b, `src/gui/mainwindow.cpp` `MainWindow::exportProductionMidiTo` (line ~2235): replace the hand-built options with
   `defaultProductionOptions(name, doc_->comp().timeMap.ppq())` plus `failAfterFile`. Same values as today, so bytes stay.
4. Test mode `window_production WORKSPACE REVISION PARENT` in tests/core_standalone/export_guard_check.cpp: opens the workspace
   read-only, takes `snapshotAt(REVISION)`, calls `exportProductionMidi(score, PARENT, defaultProductionOptions("song", ppq))`.
5. Test script tests/cli/export_cli_production_revision.cmake (`cmake_minimum_required(VERSION 3.25)` first): builds a two-revision
   workspace with `midigenesis_ws` (create, import a planted song, one edit commit), runs
   `midigenesis_ws studio export <ws> --format production --revision <R1> --out A` and the test mode into B, compares sorted
   relative paths and sha256 of `A/song` and `B/song`, checks with `mg_oracle_smf` that track 1 of `song.mid` holds the tempo and
   meter metas, then plants the conductor drop in a copy of A (rewrites `song.mid` without track 1 through the test program) and
   requires the comparison to fail naming `song.mid`. Registered as `backlog.cap_0299.ac02_cli_production_midi_equals_studio`
   (PASS_REGULAR_EXPRESSION `export_cli_production_revision: OK`) in tests/cli/CMakeLists.txt beside the MG-1517 test.
6. Parity map (tests/cli/studio/parity/parity-map.json, entries `action:actionExportProductionMidi` and
   `dialog:QFileDialog:Export production MIDI into`): split a rewrites `reason` to "production MIDI is a format-level pair:
   the headless studio export and the window both reach exporter::exportProductionMidi, but the map's seam for `export` is
   exporter::exportBundle, so this pair is listed as a known gap and never counted as parity (MG-1786)". Split b adds
   `exporter::defaultProductionOptions(` to the entries' `gui[].calls` (src/gui/mainwindow.cpp); `kind` stays divergent because
   parity_check.cpp:219 requires an IA seam to name a seam command. Both splits regenerate
   tests/resources/generated/reference/cli/parity-report.md with `r6_cli_parity_check map <root> --write`.
7. AC-4 needs no product or check change: the report lists divergent pairs under "Divergent pairs (known gaps ...; never
   counted as parity)" (parity_check.cpp:274). `governance.r6_cli_parity` and `governance.r6_cli_parity_planted` keep passing.

### Stored data and goldens
No stored field changes; projects and songs replay unchanged. No MIDI golden changes (options identical). The generated parity
report changes (named above): it is a generated reference page, regenerated in the same commit.

## Project Structure

```text
specs/1786-mg-1786-exported-midi-or-package-operator-create/ plan.md research.md data-model.md quickstart.md contracts/ tasks.md
include/midigenesis/export/production_midi.h, src/export/production_midi.cpp
src/cli/studio/studio_album_export.cpp
src/gui/mainwindow.cpp                                   (split b)
tests/core_standalone/export_guard_check.cpp, tests/cli/export_cli_production_revision.cmake, tests/cli/CMakeLists.txt
tests/cli/studio/parity/parity-map.json, parity_check.cpp (planted case), tests/resources/generated/reference/cli/parity-report.md
```

**Structure Decision**: existing layout.

## Complexity Tracking

None.
