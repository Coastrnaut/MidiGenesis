# Implementation Plan: Studio rewrite lines and written-file read-back (MG-1534)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1534-mg-1534-exported-midi-or-package-musician-present-part-2-of-2/spec.md`

## Summary

AC-2: one shared formatter gives the CLI's stderr rewrite lines for a planned export and for production MIDI; the CLI prints
it and the studio shows it (studio half is split MG-1534b for the studio window slot). AC-3: the bundle's `export_report.json`
gains a `writtenTracks` key built by reading back the bytes of every MIDI file the bundle wrote. No MIDI writer changes, so all
MIDI bytes and goldens stay unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)
**Primary Dependencies**: mg_core only for split a (no Qt); Qt Widgets for split b (src/gui)
**Storage**: files in the export folder; no project or workspace change
**Testing**: CTest; `mg_core_tests export_owner_check` modes (tests/export), one CMake script driving `midigenesis`
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: desktop app + CLI over a Qt-free core
**Performance Goals**: the read-back parses files the export already holds in memory; under 5% of export time for a 10-track song
**Constraints**: MIDI, stems.json, score and audio bytes unchanged; mg_core never links Qt; offline; no provider calls
**Scale/Scope**: about 150 lines of core code, two CLI call sites, one GUI call site pair (split b)

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | No new tools or platform code | Pass |
| II Offline deterministic core | Read-back is pure; output sorted by file then track; no clock | Pass |
| III Modular engines | Formatter and read-back in src/export (mg_core); GUI only calls them | Pass |
| IV Verified MIDI correctness | Read-back uses `midi::readSmf` on the written bytes; planted writer fault proves the report is independent of the song | Pass |
| V Proportionate verification | Feature tests plus touched-area cli/export tests | Pass |
| VI Honest quality | No metric, no claim; report lists only read values (null when absent) | Pass |
| VII Provenance | No third-party additions | Pass |

Post-design re-check: unchanged, pass.

## Design (against the real code)

### Split MG-1534a: core and CLI

1. `include/midigenesis/export/export_planned.h` / `src/export/export_planned.cpp`: add
   `std::vector<std::string> plannedExportRewriteLines(const PlannedExport& e)` that concatenates
   `midiExportReportText(<file name of f.name>, f.midiReport)` for each `PlannedFile f` in `e.files`, in file order.
   (`midiExportReportText` already exists in src/export/package.cpp:1208 and is what `printMidiExportReport` prints.)
2. `src/cli/main.cpp` `cmdExportPlanned` (line ~1337): keep printing after each file's write, as today, but through a one-file
   helper `plannedFileRewriteLines(const PlannedFile&)`; `plannedExportRewriteLines` is the concatenation of that helper over
   the files. CLI stderr stays byte-identical.
3. Production MIDI: `cmdMidiExport` (main.cpp:3115) already prints `midiExportReportText(v.files.front(), v.midiReport)`;
   add `productionRewriteLines(const ProductionResult&)` in `src/export/production_midi.cpp` returning the same text, and use it
   at main.cpp:3115 (same bytes).
4. `src/export/package.cpp`: add `Json writtenTracksJson(const std::vector<std::pair<std::string, std::vector<std::uint8_t>>>& files)`
   (declared in `include/midigenesis/export/package.h` next to `ExportDropReport`). For each (target, bytes): `midi::readSmf`;
   on error `{target, readbackError: <code: message>}`; else `{target, format, firstTempoBpm (null if no 0x51 meta),
   tempoEvents, tracks: [{index (1-based), name (first 0x03 meta or ""), channel (1-based, first channel event, or null),
   firstProgram (or null), programChanges, notes (note-on with velocity > 0)}]}`.
5. `ExportDropReport` gains `Json writtenTracks;` written by `toJson()` as `"writtenTracks"` after `"fidelity"`, only when
   non-null (so other callers of `toJson`, e.g. tests that build reports by hand, keep their bytes).
6. The bundle writer (package.cpp ~1497, next to the MG-2614 `fidelity` line) fills it from `fullBytes` (target
   `full_composition.mid`) and `trackBytes` (targets `tracks/<file>.mid`, written order) — the exact bytes written to disk.
7. Planted fault: `PackageOptions` gains test-only `std::string readbackFault` (empty in product). Value
   `export-readback-program-zero` rewrites program-change data to 0 in the bytes handed to the file writer and the read-back,
   simulating a writer bug. Only tests set it (the same pattern as `failAfterFile`); no CLI flag exposes it.

Tests of split a (tests/export/export_owner.cmake, `mg_core_tests export_owner_check`):
`backlog.cap_0179.ac03_report_reads_back_written_file` (mode `readback`) and `backlog.cap_0179.ac02_studio_rewrites_equal_cli.lines`
(a CMake script that runs `midigenesis export-planned` and `midi-export` on the planted song and compares stderr with the mode
`rewrites` output of the shared formatter).

### Split MG-1534b: studio window slot (src/gui)

- `MainWindow::exportPlannedMidiTo` (src/gui/mainwindow.cpp:2251): append `plannedExportRewriteLines(planned.value())` to
  `lastExportPlanReport_` after the plan lines; add `; N rewrite line(s)` to the status text only when N > 0.
- Production export in mainwindow.cpp (~2244): set the tool tip to `productionRewriteLines(r.value())` (empty: unchanged).
- The guided export (export_assistant_dialog.cpp:273) already shows `midiExportReportText`; switch it to
  `productionRewriteLines` only if it is production; otherwise unchanged.
- Test `backlog.cap_0179.ac02_studio_rewrites_equal_cli` (tests/gui, offscreen): runs the studio export and the CLI on the same
  planted song and compares lines.

### Stored data

No project, song, workspace or stems.json field changes; stored projects replay unchanged. Only new export bundles carry
`writtenTracks`.

### Goldens

No MIDI golden changes. No test compares whole `export_report.json` bytes (checked: tests read keys such as `items`,
`counts`, `fidelity`); a test that does would see one new trailing key and is named at implement time.

## Project Structure

### Documentation (this feature)

```text
specs/1534-mg-1534-exported-midi-or-package-musician-present-part-2-of-2/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/written-tracks.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/package.h        writtenTracksJson, ExportDropReport::writtenTracks
include/midigenesis/export/export_planned.h plannedFileRewriteLines, plannedExportRewriteLines
include/midigenesis/export/production_midi.h productionRewriteLines
src/export/package.cpp, export_planned.cpp, production_midi.cpp
src/cli/main.cpp                            two call sites, stderr unchanged
src/gui/mainwindow.cpp                      split b only
tests/export/export_owner_check.cpp         modes rewrites, readback
tests/export/export_owner.cmake             registration
tests/gui/test_studio.cpp                   split b only
```

**Structure Decision**: existing single-repo layout; core logic in src/export.

## Complexity Tracking

None.

## Notes

Splits: MG-1534a (core + CLI, ~2 h) and MG-1534b (studio window slot, ~1 h).
