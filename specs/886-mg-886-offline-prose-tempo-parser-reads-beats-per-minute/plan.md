# Implementation Plan: Offline prose tempo parser reads "beats per minute"

**Branch**: `feat/mg-740-886-replay-cli-fixes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`composer::tempoFromText` (src/composer/brief.cpp, Qt-free) gains the unit forms `beats per minute`, `beats a minute`
and the keyword form `tempo [:|of] <n>`; a new `composer::tempoPhrasesNotUsed(text)` returns tempo-like phrases whose
value is outside 20..300. `studio song create` (src/cli/studio_song.cpp) adds one warning per such phrase when the brief
has no structured tempo and the prose gives no usable tempo. The prompt compiler (src/ai/ai.cpp) is not touched.
`cli.r6_brief_robustness` additionally requires 0 silent tempo defaults in its report.

## Technical Context

**Language/Version**: C++20 (MSVC); CMake script for the robustness test
**Testing**: `core.r6_prose_tempo_units` (new, mg_core_tests), `cli.r6_brief_robustness` (extended),
`governance.r6_brief_robustness_selftest` (unchanged), `core.composer_brief` and `core.prompt_tempo` unchanged
**Constraints**: Qt-free composer core; prompt grammars untouched; existing prose results unchanged

## Constitution Check

Qt-free core PASS; offline PASS; historical results preserved (FR-004, SC-003) PASS; no silent fallback (FR-003) PASS.

## Design

| Piece | File | Change |
|---|---|---|
| Units | src/composer/brief.cpp | after a number: `bpm` (as today) or `beats per minute` / `beats a minute` (words separated by spaces, any case); before a number: `bpm` (as today) or `tempo` with optional `:`, `=`, `of` |
| Not used | include/midigenesis/composer/brief.h, src/composer/brief.cpp | `std::vector<TempoPhrase> tempoPhrasesNotUsed(std::string_view)` with {text, value}; phrases matched by the same forms with a value outside 20..300 |
| Announce | src/cli/studio_song.cpp | after `baseDraft(in)`: when `!in.brief.tempo` and `!tempoFromText(prompt)`, push `tempo phrase '<text>' not used (outside 20..300 BPM); the plan uses <N> BPM` to `inv.warnings` |
| Report check | tests/r6/metamorphic/plan_path/robustness_cli.cmake | read `totals.tempo.silent_defaults` from report-1.json and require 0 |
| Test | tests/core_standalone/r6_prose_tempo_units_check.cpp | the 7 forms, case and separators, not-used phrases, non-tempo texts |

## Known issues

- The robustness harness treats only the genre fallback as announced; with the fix the `syn_tempo_unit` paraphrases match
  the target, so no tempo row relies on the announcement.
