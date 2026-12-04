# Implementation Plan: Package export fidelity report

**Branch**: `feat/mg-648-export-fidelity` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/648-mg-648-package-export-fidelity-report/spec.md` (MG-648, R6-027, theme
T8, paper reasons C08-R3 and C08-R1 informed, no claim reason moved).

## Summary

Every package export lists what it dropped, changed or fixed (tempo changes, key changes, within-chord duration
differences, duplicate pitches, same-pitch overlaps, plus the category kinds the score cannot carry) as items of one
export report. The Qt-free core collects the items while it writes the score (`package.cpp`, `toMusicXml`) and the MIDI
files (`smf.cpp`, `compositionToSmf`), merges them into one deterministic report, runs the score structure check on the
written package score, writes the report as the sidecar `export_report.json` (listed in the manifest) and returns it to
the CLI and the studio. The MIDI writer keeps fixing same-pitch overlaps (the existing SMF v2 rule) and every fix becomes
an item; nothing else is fixed. CLI tests export a planted fixture and compare the sidecar with a golden report.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Python 3 (`python -I`) for the CLI golden check.

**Primary Dependencies**: mg_core only (export, midi modules); the studio status line in `src/gui` (Qt) only reads the
returned report.

**Storage**: files inside the exported package folder (`export_report.json`); no other storage.

**Testing**: CTest `core.r6_export_drop_report` (Qt-free check program in `mg_core_tests`) and `cli.r6_export_report`
(Python driver over the `midigenesis` CLI with a committed golden report).

**Target Platform**: Windows x64 (windows-msvc-release; core boundary proven by the gate's windows-msvc-core-release).

**Project Type**: desktop app plus CLI over a Qt-free core library.

**Performance Goals**: report building is linear in the note count; no measurable change in export time.

**Constraints**: Qt-free core, offline (0 outbound connections, 0 USD), deterministic output, no new exit codes.

**Scale/Scope**: one sidecar per package export; album export and production-MIDI stems out of scope.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake presets only | pass |
| II Local-first, offline, deterministic core | report built in mg_core, no network, deterministic order, no timestamps or absolute paths | pass |
| III Modular engines, safe integrations | no provider, no integration touched | pass |
| IV Verified MIDI correctness | the existing SMF v2 overlap fix is kept; the test reads the written MIDI back and checks no same-pitch overlap | pass |
| V Test-first, evidence | named tests written first and seen failing; evidence under `.autonomy/evidence/MG-648/` | pass |
| VI Honest, measurable quality | report lists differences, never claims fidelity it does not have | pass |
| VII Provenance, privacy, license | report holds no paths, credentials or personal data | pass |
| Studio 2.0 | export reads the score; no competing mutable score, no workspace mutation | pass |

Post-design re-check: pass (no violations; Complexity Tracking empty).

## Design

### Core (mg_core, Qt-free)

- `include/midigenesis/midi/smf.h`, `src/midi/smf.cpp`: `SmfExportReport` gains `keyApprox` (one record per key
  signature whose mode is neither major/ionian nor one of the minor modes, written as the nearest major or minor key
  signature: tick, bar, tonic, scale, written as minor or major). `compositionToSmf` fills it when a report is passed.
  `describe()` and the existing `rewrites` stay unchanged, so `midi_rewritten:` CLI lines keep their bytes.
- `include/midigenesis/export/package.h`, `src/export/package.cpp`:
  - `struct ExportDrop { target, kind, disposition, track (-1 = song level), trackName, tick (-1 = none), pitch (-1 =
    none), detail }`.
  - `struct ExportDropReport { items; musicxmlStructureChecked; musicxmlStructureIssues; counts(); toJson(); }` with
    schema `midigenesis.export_report` version 1 (see [contracts/export_report.schema.md](contracts/export_report.schema.md)).
  - `MusicXmlReport` gains `drops` (per item). `toMusicXml` records one item next to every existing `unsupported`
    category insert: tempo rounded (`tempo_change`, changed, per tempo change), tempo after the last measure
    (`tempo_change`, dropped), key change after the last measure (`key_change`, dropped), percussion track
    (`percussion_track`, dropped, per track), microtiming (`microtiming`, changed, per track with the off-grid onset
    count), controllers (`controllers`, dropped, per track with the count), velocities (`velocities`, dropped, per part),
    within-chord durations (`chord_duration`, changed, per note whose notated length differs), overlap truncation
    (`overlap_truncated`, changed, per onset group), duplicate pitches (`duplicate_pitch`, dropped, per merged note),
    legato (`legato`, dropped, per onset group). The `unsupported` strings are unchanged.
  - `ExportDropReport makeExportDropReport(const MusicXmlReport*, const std::vector<std::pair<std::string, midi::SmfExportReport>>&)`:
    converts MIDI rewrites to `same_pitch_overlap` items (disposition `fixed`, detail = the `describe()` line) and key
    approximations to `key_change` items (changed), appends the score items, runs `checkMusicXmlStructure` on the score
    XML, sorts items by (target, track, tick, pitch, kind, detail).
  - `exportBundle` passes a report to every MIDI write it makes (`full_composition.mid` and each `variations/*.mid`),
    builds the drop report, writes `export_report.json` (dump with one-space indent plus newline) before the manifest so
    it is hashed in `manifest.files`, and returns it in `BundleResult::dropReport`. Per-track files (`tracks/*.mid`)
    carry the same notes and rewrites as `full_composition.mid` and are not listed again.

### CLI and studio

- `src/cli/main.cpp` `exportOne`: after the existing lines prints `export_report: <dir>/export_report.json items=<n>`
  and one `export_drop: <kind>=<count>` line per kind present (sorted by kind). Exit codes unchanged.
- `src/gui/mainwindow.cpp` `exportBundleTo`: the status line adds "; %n export difference(s) listed in
  export_report.json" when the report has items (no new widget; accessibility unchanged).

### Tests and fixtures

- `tests/core_standalone/r6_export_drop_report_check.cpp` → `core.r6_export_drop_report`: builds the planted song in
  code, exports a bundle (no audio, no variations), checks every planted item and its fields, the MIDI fix (reads back
  `full_composition.mid`, no same-pitch overlap, note count kept), the sidecar equals `toJson()`, the manifest hash,
  counts equal items, byte-identical repeat export, a clean song has none of the five planted kinds, a bundle without a
  score has `checked = false`, and the missing-item detector reports a removed planted item.
- `tests/fixtures/r6_export/planted.mgproj` (planted fixture) and `tests/fixtures/r6_export/planted.export_report.json`
  (golden); `tests/scripts/r6_export_report_check.py` → `cli.r6_export_report`: runs `midigenesis export` twice
  `--no-audio`, compares the sidecar with the golden (exact JSON equality, missing and extra items named), checks the
  `export_report:`/`export_drop:` lines against the sidecar, checks repeat identity, the manifest hash and
  `musicxmlStructure.checked = true` with 0 issues, and runs a self-check that removing any one golden item makes the
  comparison fail.
- Scenario to test map: US1 AS1-AS5 (each planted kind and its fields, MIDI fix) -> `core.r6_export_drop_report` and
  `cli.r6_export_report` (golden); US1 AS6 (clean song, no planted-kind item) -> `core.r6_export_drop_report`; US1 AS7
  (missing planted item detected) -> both (core missing-item detector, CLI golden self-check); US2 AS1 (CLI lines) ->
  `cli.r6_export_report`; US2 AS2 (structure check recorded) -> both; US2 AS3 (no score) -> `core.r6_export_drop_report`;
  FR-007/SC-003 repeat identity -> both; FR-001 manifest hash -> both.
- Count check regex: `^(core\.r6_export_drop_report|cli\.r6_export_report)` gives Total Tests: 2.

### Evidence

`.autonomy/evidence/MG-648/<UTC>/`: test-count log, named-test log, full Release ctest log, `export_report.golden.json`
copy, `evidence.json` (commands, exit codes, log sha256, revision).

## Assumptions

- The fix for same-pitch overlaps is the existing SMF v2 rule (smf.h); this feature only enumerates its rewrites.
- Key modes written exactly in MIDI: `major`, `ionian`, `minor`, `aeolian`; `harmonic_minor` and `melodic_minor` are
  written as minor key signatures and reported as `changed` too (the signature cannot carry the raised degrees); every
  other mode is reported as `changed`.
- Track index in items is the 0-based index in the song's track list; JSON writes -1 as `null` for track, tick and pitch.
- The golden report is regenerated only by an explicit, reviewed change (a golden change is a visible diff).
- MCP clients and experiment runners read the sidecar file; no MCP tool change in this feature.

## Known issues

- Note-length quantisation of the score (lengths rounded to 1/32 notes) is not itemised beyond `chord_duration`; it is
  later work (LOW).
- The MIDI key signature of a mode other than major/minor uses the same tonic (for example D dorian is written with the
  D major signature, existing writer behaviour); the report names the written signature kind, the writer is unchanged
  (fixing it is later work) (LOW).
- Per-track MIDI files are not itemised separately (same notes as `full_composition.mid`) (LOW).
- Variation items (`variations/*.mid`) are collected by the same code path as `full_composition.mid` but the named tests
  export without variations (the regenerated notes are not planted); covered by the shared code path only (MEDIUM,
  analyze round 1).

## Project Structure

### Documentation (this feature)

```text
specs/648-mg-648-package-export-fidelity-report/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/export_report.schema.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/smf.h          # SmfExportReport::keyApprox
src/midi/smf.cpp                        # fills keyApprox
include/midigenesis/export/package.h    # ExportDrop, ExportDropReport, MusicXmlReport::drops, BundleResult::dropReport
src/export/package.cpp                  # item collection, report, sidecar, structure check
src/cli/main.cpp                        # export_report / export_drop lines
src/gui/mainwindow.cpp                  # status line count
tests/core_standalone/r6_export_drop_report_check.cpp
tests/scripts/r6_export_report_check.py
tests/fixtures/r6_export/planted.mgproj, planted.export_report.json
tests/CMakeLists.txt                    # two tests
```

**Structure Decision**: existing single-project layout; no new module.

## Complexity Tracking

None.
