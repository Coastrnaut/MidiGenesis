# Implementation Plan: MG-3007 Originality screen: clips, detail, note source

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two opt-in additions to the existing report builder and one Qt-free clip builder:
- `ScreenOptions::detail` adds per match `shared` (count of reference n-grams also in the song line, the numerator of
  the existing overlap: recomputed with weight 1 the same way `weightedOverlap` sums weights, line 359), `commonness`,
  and `context` (section of the passage's first note, bars), and lets the caller pass a `note_source` object.
- `screenClips(candidate, sources, report, marginBars)` reads the report's located passages (combined `spans.entries`
  song/reference places, or each top-mode `passage`) and returns two small `Composition`s per passage with the stored
  notes of every listed track inside the widened range.
- `studio screen` gains `--detail`, `--clips DIR`, `--clip-margin N`; the bundle export gains
  `--originality-screen-detail`, which screens `heard` (the delivered notes) and passes the note source.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `include/midigenesis/analysis/originality_screen.h` (`ScreenOptions` line ~70, `originalityScreenJson`), `src/analysis/originality_screen.cpp` (rows lines 351-400, `passage` lines 445-458, `sources` line 349), `src/analysis/originality_spans.cpp` (`placeJson` lines 205-217: tracks, start_tick, end_tick, bars), `src/cli/studio/studio_screen.cpp` (`cmdScreen` line 121, catalog line 160), `src/export/package.cpp` (screen block lines 1601-1608, `heard` line 1405, `fullBytes` line 1473), `include/midigenesis/export/package.h` (BundleOptions lines 206-207), `src/cli/studio/studio_album_export.cpp` (lines 214-217, 371-374) | **Storage**: MIDI clip files and the JSON report

**Testing**: CTest; new `tests/core_standalone/screen_detail_check.cpp` (modes clips, handoff, detail, note-source, planted) registered in `tests/originality_screen.cmake`; `tests/cli/studio/screen/screen_modes.cmake` gains case `clips` (loop at `tests/cli/CMakeLists.txt` line 1455)

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core, studio CLI, bundle export

**Performance Goals**: at most 64 passages x 2 clips; negligible beside the screen itself

**Constraints**: without the new options every report and bundle is byte-identical; detection, threshold and outcome unchanged; Qt-free; offline

**Scale/Scope**: about 5 h; split below

## Constitution Check

II PASS (deterministic); V PASS (planted faults); VI PASS (the statement "not a judgement of overlap risk or merit" stays); offline PASS; no CHART input. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/originality_screen.h` | `ScreenOptions`: `bool detail = false; Json noteSource;` (copied into the report as `note_source` when an object and detail is on). New `struct ScreenClip {std::size_t passage; std::string side, file; Composition song; int marginBefore = 0, marginAfter = 0; std::vector<std::string> tracks;};` `Result<std::vector<ScreenClip>> screenClips(const Composition& candidate, const std::vector<ScreenSource>& sources, const Json& report, int marginBars);` `Status validateScreenDetail(const Json& report, const Composition& candidate, const std::vector<ScreenSource>& sources);` |
| `src/analysis/originality_screen.cpp` | with `detail`: per match `shared` (unweighted count of the reference line's n-grams present in the song track's grams), `commonness` = `{status: "computed", weighted_overlap}` or `{status: "absent", reason: "no background corpus"}`, `context` = `{section, bars}` for the song place and `{bars}` for the reference, or `{located: false, reason}`; `note_source` copied; clip builder: per kept passage, range = [start_tick - margin bars, end_tick + margin bars] cut to the song, notes of each listed track overlapping the range copied as stored (onset, length, pitch, velocity), each listed track a track of the clip under its name, tempo map and key copied; reference side from `ScreenSource::score` or, without it, from its lines; clip file names `passage-NN-song.mid` / `passage-NN-reference.mid`; validator recomputes and compares |
| `src/cli/studio/studio_screen.cpp` | params `detail` (bool), `clips` (dir), `clip_margin` (0..4, default 1); `--clips` writes each clip with `inv.writeOutput(..., "mid")` (existing files refused without `--overwrite`) and adds `clip` {file, sha256, margin_before, margin_after, tracks} to its passage entry; `note_source` = `{kind: "project", branch, revision}` from the snapshot; catalog params |
| `include/midigenesis/export/package.h`, `src/export/package.cpp` | `BundleOptions::originalityScreenDetail = false`; when set: screen `heard` instead of `c`, `noteSource = {kind: "bundle", file: "full.mid", sha256: sha256(fullBytes), screened: heard track names, left_out: muted track names}` |
| `src/cli/studio/studio_album_export.cpp` | `--originality-screen-detail` (only with `--originality-screen`, else `studio.usage.originality_screen`), sets the option |
| `tests/core_standalone/screen_detail_check.cpp` (new), `tests/originality_screen.cmake` | tests below |
| `tests/cli/studio/screen/screen_modes.cmake`, `tests/cli/CMakeLists.txt` line 1455 | case `clips` added to the loop: files written, sha256 match, refusal without `--overwrite`, default output unchanged |
| `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md`, `tests/cli/studio/parity/parity-map.json`, interface index | regenerated |

## Tests and planted faults

- `backlog.mg_3007.ac01_clips_contributing_margins`, `backlog.mg_3007.ac02_unquantised_handoffs`, `backlog.mg_3007.ac03_detail_beside_count`, `backlog.mg_3007.ac04_note_source` (one mode each of `screen_detail_check`).
- `backlog.mg_3007.ac01_planted`: six planted faults (a note snapped to the grid; a hand-off track dropped; the margin missing; a wrong `shared`; a wrong section; a wrong sha256) each rejected by `validateScreenDetail` or the clip check (PASS `screen_detail_check: OK planted [(]6 rejected[)]`).
- Regression: `^(core\.r6_screen|mcp\.r6_screen|cli\.r6_studio_screen|cli\.screen_|cli\.r6_studio_export_originality|core\.r6_studio_catalog_|governance\.interface_index)`.

## Proposed split

- MG-3007a (about 2.5 h): detail and note source (AC-3, AC-4): report fields, bundle option, validator.
- MG-3007b (about 2.5 h): clips (AC-1, AC-2): clip builder, `--clips`, clip tests.

## Complexity Tracking

None.
