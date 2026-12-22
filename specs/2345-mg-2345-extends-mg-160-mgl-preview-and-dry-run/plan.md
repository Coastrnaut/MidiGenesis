# Implementation Plan: plan preview shows each section's phrase expansion (MG-2345, extends MG-160)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a per-section, per-track list of a phrase's unrolled items to `PreviewReport` and to `mgl inspect` JSON, built from the
plan's phrase statements (no generator). AC-2 is the existing MG-2708 fix preview; add a mode to its test program for
the `backlog.r8_072.ac02` name.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new | **Storage**: none | **Testing**: CTest, mg_core programs
**Constraints**: mg_core Qt-free; preview generator-free and input-preserving (MG-160 FR-001/FR-005); output of plans
without phrases unchanged (the key is written only when non-empty); MGL grammar unchanged

## Real code read

- include/midigenesis/mgl/preview.h:25-65 `PreviewOptions`, `ResourceEstimate`, `PlannedChange`, `PreviewReport {ok,
  diagnostics, estimate, changes, planPaths, revision}`, `previewCompile`; src/mgl/preview.cpp:59 `previewCompileImpl`
  runs validateSemantics, buildTimeline, ... and returns early on stage errors; :251 `previewCompile`.
- src/cli/mgl_cli.cpp:658 `previewJson` (keys ok, estimate, changes, planPaths, revision, diagnostics); :704 `cmdInspect`
  prints diagnostics to stderr and the JSON to stdout. Other callers of previewCompile (editor.cpp:383, lint.cpp:745,
  mgl_tools.cpp:190, robustness, census, fuzz) read other fields and are unchanged.
- include/midigenesis/mgl/ast.h:182-192 `PhraseItem {ref, rest, transforms}`, `PhraseStmt {name, items, loc}`; :228 a
  cell's `theme` names a THEME or PHRASE; :243 track-level `theme`.
- src/mgl/motif.cpp:440-480: phrase resolution records `Recurrence {ref, identities, offset, item, depth}` per reference,
  unrolling nested phrases only when untransformed; rests and transforms are not recorded; `describeTransform` (motif.h)
  gives the plan-language label.
- tests/mgl/fix_preview_check.cpp:92-100 `notesBeforeAndAfter()` (misspelled engine `bass_octav`, safe fix);
  tests/mgl/CMakeLists.txt:285-297 registers `mgl.fix_preview` and `cli.mgl_fix_preview`.

## Design

1. include/midigenesis/mgl/motif.h: `struct PhraseExpansionItem {std::string ref; bool rest; std::string restLength;
   std::vector<std::string> transforms; Rational start; int depth; std::string via;}` and
   `std::vector<PhraseExpansionItem> expandPhrase(const Document&, const MotifResolution&, const std::string& phrase,
   std::size_t cap, std::size_t* total)` in src/mgl/motif.cpp: walks the phrase statement; starts come from item lengths
   of the resolved notes (`totalLength` of each referenced motif/phrase after transforms, as the resolver does); nested
   untransformed phrases unroll with depth+1 and `via`; counting continues past `cap` for `total`.
2. preview.h: `struct PhraseExpansion {std::string section, track, phrase; std::vector<PhraseExpansionItem> items;
   std::size_t total;}`; `PreviewReport::phraseExpansions` and `phraseExpansionsMore`. Filled in previewCompileImpl after
   the motif stage succeeds, for every (section, track) cell whose theme (cell, else track) names a phrase, in section
   then track order; at most 64 lists, items capped at 32 (`kPreviewPhraseItems`, `kPreviewPhraseLists`).
3. mgl_cli.cpp previewJson: `phrase_expansion` array {section, track, phrase, items [{ref | rest, transforms, start "n/d",
   depth, via?}], shown, total} and `phrase_expansion_more` when lists were dropped; written only when non-empty.
4. AC-2: `fix_preview_check engine` mode running `notesBeforeAndAfter()` only; register `backlog.r8_072.ac02` with it.

## Tests

`tests/mgl/phrase_expansion_check.cpp` (mg_core) registered in tests/mgl/CMakeLists.txt as `backlog.r8_072.ac01`;
`backlog.r8_072.ac02` = `fix_preview_check engine`. The same program walks the version corpus documents (tests/r6/mgl/versions-v3, the corpus `core.r6_mgl_version_corpus` reads) and asserts that plans without phrase
cells get an empty `phraseExpansions` and that the JSON has no `phrase_expansion` key (SC-002).

## Constitution Check

Qt-free core: yes. Offline: yes. Stored projects, grammar, prompts unchanged. No metric row, no CHART change. PASS.

## Project Structure

include/midigenesis/mgl/motif.h, src/mgl/motif.cpp, include/midigenesis/mgl/preview.h, src/mgl/preview.cpp,
src/cli/mgl_cli.cpp, tests/mgl/phrase_expansion_check.cpp, tests/mgl/fix_preview_check.cpp, tests/mgl/CMakeLists.txt.
