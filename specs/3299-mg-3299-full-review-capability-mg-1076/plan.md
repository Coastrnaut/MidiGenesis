# Implementation Plan: MG-3299 Seven asks the full review kept near MG-1076

**Branch**: `spec/mg-3299-review` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

AC-1 gets two ledger names on existing tests. AC-2 adds four View-menu panel-size commands. AC-3 adds a cross-front-end test on the isolated key ring. AC-4 changes how a track's pattern is chosen (colour unchanged). AC-5 adds an optional end quantise to the record take. AC-6 ties header, stored head and Play source in one test and names an audition in the header. AC-7 lets the seed variance keep per-seed errors.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the studio parts; mg_core parts (palette, recording, analysis, studio CLI) stay Qt-free.
**Testing**: studio tests on `mg_studio_tests <program> <function>` (pattern tests/qt/CMakeLists.txt:954, `backlog.r8_516.ac03_shortcut_refusals`); core checks on `mg_core_tests`; CLI through cmake -P scripts (pattern tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake).
**Constraints**: plants in tests only; no stored record changes; MG-667 goldens unchanged; the key ring only under `MIDIGENESIS_KEYRING_TEST_PREFIX` (must start with MidiGenesis/test/, src/cli_ws/studio_host.cpp:191-195); synthetic keys only.
**Scale/Scope**: about 6 h, over cycle-time rule 7's 3 h. Proposed split at implement (the lead decides on ids): part A, studio (AC-1, AC-2, AC-4, AC-6); part B, core and command line (AC-3, AC-5, AC-7).

## Design per AC

1. **AC-1**: register `backlog.mg3299.ac01_shortcuts_unique` (`mg_studio_tests test_keyboard_action_map defaultMapHasNoConflictsAndKnownFixes`) and `backlog.mg3299.ac01_shortcuts_listed` (`... referenceTableMatchesLiveMap`). Planted copy: none needed (the existing tests carry their own controls, `conflictKindsAreDetected` at line 126).
2. **AC-2**: src/gui/mainwindow.cpp, View menu (line 1168): actions `actionPanelWider`, `actionPanelNarrower`, `actionPanelTaller`, `actionPanelShorter`, no default key. Each finds the QDockWidget that is an ancestor of `QApplication::focusWidget()`; refuses (status bar) when none, floating, or already at its limit; else `resizeDocks({dock}, {size ± 40}, orientation)` (width for left/right docks, height for top/bottom). The MG-527 key map picks them up as window commands; `defaultMapHasNoConflictsAndKnownFixes` keeps guarding. Test: new tests/gui/test_panel_resize_keys.cpp; plant `MG_TEST_PLANT=resize-noop` in the test (the test calls the command through a copy that does nothing and expects scenario 1 to fail).
3. **AC-3**: new check tests/gui/key_ring_cross_front_end_check.cpp: with the test prefix set, save a synthetic key through the studio's key dialog path (as tests/gui/claude_key_routes_check.cpp does), then run `midigenesis_ws studio keys list` with the same prefix; assert the label is listed, exit 0, no prompt, and the key text is in no output or file written; clean the test ring afterwards. Plant: the CLI run with a different test prefix must not list it. If the Credential Manager is not available on the runner, the test fails with that reason (never a skip that counts as a pass).
4. **AC-4**: `trackStyle` (src/pianoroll/palette.cpp:185-190) gets the song's track ids in order (new overload taking the ordered ids; the old one stays for callers without a song and keeps today's rule). Pattern = number of earlier tracks with the same `id mod 12`, mod 4. Callers in the layered roll pass the composition's track order. Qt-free unit check on 13 tracks (ids 0..12 and ids {0, 48, ...}); studio check that all 13 labels are drawn. Plant: the old rule must fail the {0, 48} case.
5. **AC-5**: `quantizePreview` (src/midi/recording.cpp:87-98) gets `bool ends` (default false: today's bytes). With ends: snap each end toward its nearest grid line by the strength; then for each note in start order, with `next` = the next note on the track: raw overlap (raw end > raw next start) → end = max(end, quantised next start + 1); no raw overlap → end = min(end, quantised next start); length ≥ 1. The record panel gains the "Quantize &ends" check box (off) next to the strength; `keep` passes it. Tests: Qt-free check of the four scenarios; studio check through the record panel. Plant: snap-only ends in the test.
6. **AC-6**: test tests/gui/test_header_play_source.cpp: commit an edit, read the header token, the workspace head (`StudioDocument` revision token) and the transport's source revision; all equal. Then audition a candidate from the candidate browser (`auditionRequested`): the header text names "auditioning candidate <short> on <base>"; stop restores it. Implementation only where the test shows a gap (T-step records which).
7. **AC-7**: `seedVariance` keeps a row per seed: `SeedVariance` gains `std::vector<std::optional<Error>> errors` (per seed) and `std::size_t failed`; aggregates over realised seeds; fails as today only when every seed failed. `seedVarianceToJson` writes `{seed, error:{code, message}}` for a failed row and `failed` only when non-zero. Core check tests/core_standalone/r6_seed_variance_check.cpp gets a planted realiser failing at seed 2. CLI: the existing cli.r6_studio_analyze_seeds goldens stay byte-identical. Open point for the lead: no natural input makes one listed seed fail in the real CLI, so the per-seed error row is proven at the core call only, and the CLI proves the unchanged all-realised output.

## Constitution Check

- Qt-free core: palette, recording, analysis and studio CLI changes are Qt-free. PASS
- Offline: no provider, no network; the key ring test uses the isolated test prefix and synthetic values. PASS
- Fixtures: MG-667 goldens unchanged by design; AC-4 keeps today's patterns for ids 0..47 in order. PASS
- Planted faults in tests only. PASS

## Project Structure

```text
src/gui/mainwindow.cpp                       AC-2
src/pianoroll/palette.cpp, include/midigenesis/pianoroll/palette.h, src/gui/pianoroll_raster.cpp (caller)  AC-4
src/midi/recording.cpp, include/midigenesis/midi/recording.h, src/gui/midi_recorder.{h,cpp}, record panel  AC-5
src/gui/project_header_bar.cpp (only if T-step finds a gap)  AC-6
include/midigenesis/analysis/registry_report.h, src/analysis/registry_report.cpp  AC-7
tests/qt/CMakeLists.txt, tests/gui/*, tests/core_standalone/r6_seed_variance_check.cpp
```

Interface contract: [contracts/analyze-seeds-rows.md](contracts/analyze-seeds-rows.md) (AC-7); the round-6 contract docs/lab/engineering/rounds/round6/contracts/album-export-analyze.md is updated with it at implement. AC-2's four commands are named in the spec; no other external interface changes.

## Complexity Tracking

| Item | Why |
|------|-----|
| Seven ACs in one id (about 6 h) | ledger groups them; split proposed above |
