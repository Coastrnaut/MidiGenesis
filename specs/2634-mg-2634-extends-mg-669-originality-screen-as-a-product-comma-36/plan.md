# Implementation Plan: MG-2634 Originality screen as a product command, part 2

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four opt-in additions around the existing screen (`include/midigenesis/analysis/originality_screen.h`), plus one test
name over an existing check:
- AC-4: register `backlog.r8_361.ac04` on the existing weighted case of `tests/core_standalone/screen_modes_check.cpp` (today `core.screen_weighted`, `tests/screen_modes_core.cmake`), with `mg_screen_mode_test`.
- AC-5: `ScreenOptions::uncertainty` adds a Wilson 95% interval to every rate in `errorRatesJson`
  (`src/analysis/originality_error_rates.cpp`).
- AC-2: `ScreenOptions::scope` (tracks, bars) filters the candidate before screening and adds `scope` to the report.
- AC-1: a new Qt-free `detectorComparisonJson(candidate, sources, threshold)` in `src/analysis/detector_comparison.cpp`
  runs each subsystem's existing comparison and its own verdict rule; `ScreenOptions::compareDetectors` adds it.
- AC-3: a new test reads every surface's text and checks the statement, the detector name and a fixed word list.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `originalityScreenJson` (`src/analysis/originality_screen.cpp`; representation hit rule containment >= threshold lines 589-593; `kScreenStatement` in the header), `errorRatesJson` and `publishedErrorCounts` (`src/analysis/originality_error_rates.cpp`), `invariantFingerprint`/`compareFingerprints` (`include/midigenesis/analysis/diversity.h`), `representation`/`compareRepresentations` (`include/midigenesis/analysis/similarity_representations.h`), `kGuardRunNotes` (`include/midigenesis/analysis/reference_guard.h` line 20), `cmdScreen` and `screenCatalog` (`src/cli/studio/studio_screen.cpp` lines 121-170), MCP `screen` (`src/mcp/tools/inspection_tools.cpp` line 464, tool row line 628), `src/gui/originality_panel.cpp` (`tr(...)` texts, statement line 308) | **Storage**: none

**Testing**: CTest; new `tests/core_standalone/screen_part2_check.cpp` (modes conflict, scope, terms, uncertainty, planted) registered in `tests/originality_screen.cmake` (links `mg_studio_cli`, which brings `mg_mcp` and `mg_core`, all Qt-free); `backlog.r8_361.ac04` added in `tests/screen_modes_core.cmake`

**Target Platform**: Windows x64 of record; Linux, macOS | **Project Type**: Qt-free core, studio CLI, MCP

**Performance Goals**: the comparison runs five comparisons per reference (<= 64 references) | **Constraints**: no change to detection, thresholds, outcome rules, published counts or default output; no CHART input; offline

**Scale/Scope**: about 7 h in all; splits below

## Constitution Check

II PASS; V PASS (planted faults); VI PASS (the statement is required on every surface); offline PASS; Qt-free core PASS (the terminology test reads `originality_panel.cpp` as text and links no Qt). Post-design PASS.

## Design

- **Scope (2634c)**: `struct ScreenScope { std::vector<std::string> tracks; int firstBar = 0, lastBar = 0; bool any() const; };` in `ScreenOptions`. Before screening, a copy of the candidate keeps only the named tracks (by name) and notes starting in bars [first, last] (1-based). The report gains `scope` {tracks, bars} only when a scope was given. Unknown track or bars outside the song: `screen.scope`, nothing screened. A scope with no notes: outcome `not_screened` with reason.
- **Comparison (2634b)**: per source, entries `{subsystem, detector, version, score, verdict, rule}` for: `near_literal_screen` (the source's top-mode outcome), `invariant_fingerprint` (Jaccard, match >= 0.8), `representation.interval|contour|onset` (containment >= threshold), `reference_guard_run` (the guard's own rule: 16 consecutive notes of one track with the same pitches and onsets relative to the first, `sortedKeys`/`windowKey` in `src/analysis/reference_guard.cpp` lines 30-44; exposed as `bool sharesGuardRun(const Composition& candidate, const Composition& reference)` in `reference_guard.h`, so the rule has one copy; score null), `factory_likeness` (verdict `not_applicable`, reason "compares with the factory catalogue through a judge profile"). Every subsystem reads the reference as `screenReferenceSong(source)` (today the anonymous `referenceSong`, `src/analysis/originality_screen.cpp` line 66: the source's song when known, else one track per line), exposed in `originality_screen.h`. The fingerprint is unknown when `FingerprintComparison::known` is false. `conflict` = some match and some no_match; `unknown` takes no side. Report key `detector_comparison`.
- **Uncertainty (2634a)**: Wilson score interval, z = 1.959964, `low = (p + z^2/2n - z*sqrt(p(1-p)/n + z^2/4n^2)) / (1 + z^2/n)`, high with +; each rate object gains `rate`, `low`, `high`, `level` 0.95, `rule` "wilson"; the block gains `labelled_set` naming the planted pairs of `originality_error_rates_check`.
- **Surfaces (2634d)**: the check collects texts: `screenCatalog()` description and a `cmdScreen` report (in process through the studio registry used by `tests/cli/studio/parity/parity_check.cpp`), the `score.screen` tool row and a report, a bundle `originality_screen.json` written by `exportBundle` with `originalityScreen`, and the `tr("...")` literals of `src/gui/originality_panel.cpp` read as text. Each must contain the detector name or `kScreenStatement` (reports and the panel: statement; descriptions: "near-literal" and "not a judgement"), and none of: plagiarism-free, plagiarism free, safe to release, legally, cleared, guaranteed original, copyright-free, no infringement.

## Files

| File | Change | Split |
|------|--------|-------|
| `tests/screen_modes_core.cmake` | `mg_screen_mode_test(backlog.r8_361.ac04 weighted)` | a |
| `tests/originality_screen.cmake` | new check `screen_part2_check` and its five tests | a-d |
| `src/analysis/originality_error_rates.cpp`, `include/midigenesis/analysis/originality_error_rates.h` | `errorRatesJson(mode, threshold, bool uncertainty = false)` | a |
| `include/midigenesis/analysis/originality_screen.h`, `src/analysis/originality_screen.cpp` | `uncertainty`, `scope`, `compareDetectors` in `ScreenOptions`; `screenReferenceSong` exposed; scope filter; keys | a, b, c |
| `include/midigenesis/analysis/reference_guard.h`, `src/analysis/reference_guard.cpp` | `sharesGuardRun` over the existing helpers; `runGuard` unchanged | b |
| `include/midigenesis/analysis/detector_comparison.h`, `src/analysis/detector_comparison.cpp` (new; picked up by the `GLOB_RECURSE` of `src/CMakeLists.txt` line 19, so re-run `cmake --preset` after adding it) | comparison | b |
| `src/cli/studio/studio_screen.cpp` | `compare_detectors`, `tracks`, `bars`, `uncertainty` params and catalog | a, b, c |
| `src/mcp/tools/inspection_tools.cpp` | the same optional fields on `score.screen` | a, b, c |
| `tests/core_standalone/screen_part2_check.cpp` (new) | modes below | a-d |
| `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, MCP tool reference, `tests/cli/studio/parity/parity-map.json` | regenerated | a-c |

## Tests and planted faults

- `backlog.r8_361.ac01_conflict_observable` (mode conflict): exact copy (all match, no conflict), re-rhythmed copy (conflict: screen no_match vs fingerprint and interval match), unrelated (all no_match).
- `backlog.r8_361.ac02_selected_scope` (mode scope): hit for "lead, bars 9-12", clear for "bass" and "bars 1-8"; refusal for track "nope" and bars 40-50 on a 32-bar song; report without scope byte-identical.
- `backlog.r8_361.ac03_surface_terminology` (mode terms): passes on all surfaces.
- `backlog.r8_361.ac04`: `mg_core_tests screen_modes_check weighted`, PASS `screen_modes_check weighted: OK` (existing case, unchanged).
- `backlog.r8_361.ac05_error_uncertainty` (mode uncertainty): combined false hits 9/100 -> 0.0481..0.1623 (1e-3); every interval equals the formula (1e-9); 0/n and n/n defined.
- `backlog.r8_361.ac01_planted` (mode planted, PASS `screen_part2_check planted: OK [(]6 rejected[)]`): a conflict flag dropped; an unknown counted as no_match; a hit outside the scope reported; a surface text without the statement; a surface text with "plagiarism-free"; an interval with low > rate.
- Regression: `^(core\.r6_screen|mcp\.r6_screen|cli\.r6_studio_screen|cli\.screen_|cli\.r6_studio_export_originality|backlog\.r8_360\.|core\.r6_studio_catalog_|governance\.interface_index)`.

## Proposed splits

MG-2634a (AC-4, AC-5, about 1 h), MG-2634b (AC-1, about 2.5 h), MG-2634c (AC-2, about 2 h), MG-2634d (AC-3, about 1.5 h). GUI: a scope picker and a comparison table on the studio page "Originality" (studio window slot).

## Complexity Tracking

None.
