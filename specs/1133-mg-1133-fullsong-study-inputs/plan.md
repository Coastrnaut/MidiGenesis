# Implementation Plan: FS-B fullsong study inputs

**Branch**: `feat/mg-1127-1133-gen` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`real_validation fullsong` gains a study mode: a pinned brief file plus seed chooses the song request (preset, key, tempo,
form, roles, title), the same request feeds the workflow (`FullSongOptions::request`, already present) and the harness's
window list, and the window system text is built from the request and the brief prompt instead of the fixed D minor/128 BPM
text. `--tool-turns N` becomes a general T-arm bound (today GEN-only). With a brief, `--check-draft yes` uses two frozen
matched sentences (shared and T-only) quoted in `result.json`. No change without the new options (MG-1127 golden).

## Technical Context

**Language/Version**: C++20 (MSVC, Qt 6 for the test tool only)
**Primary Dependencies**: mg_core (generators `composeSong`, composer `briefHash`), orchestration full-song workflow,
real_validation test tool (Qt, never mg_core)
**Storage**: brief copy `--out/brief.json`, `result.json`
**Testing**: QTest program `tests/qt/fs/fsb_inputs.cpp` (mock adapters only), CTest names `fullsong.fsb_*`
**Target Platform**: Windows x64 (runs of record), Linux/macOS dev
**Project Type**: CLI test tool + library
**Performance Goals**: none new (brief read once)
**Constraints**: no provider call in tests; defaults byte-identical; Qt-free core untouched (no src/ change planned)
**Scale/Scope**: one command, ~300 lines in real_validation.cpp, one test program

## Constitution Check

- I Platforms: Windows primary; no platform seam touched. PASS
- Qt-free core: no change under src/core..export; only tests/tools. PASS
- Offline default / spend: tests use mock adapters; real runs keep MG-1127's ring, song cap and credit gate. PASS
- No artist imitation / copied songs: briefs are planted original text. PASS
- Historical fixtures: MG-1127 defaults golden must still match (FR-008). PASS

## Design

1. **Options** (`FullsongOptions`, MG-1127): add `briefFile`, `briefSha256`, `briefId`, `seed`, `toolTurns` (default 8).
   All-or-none rule for the four brief options (exit 2). `--tool-turns` leaves `genSettingsFrom`'s "needs gen-t" list and
   is parsed here (1..32; exit 2 unless `--variant tool_use`); the GEN route reads the same value as its `turnBound`.
2. **Brief load** (`loadStudyBrief`): read file, sha256 compare, parse `mg.fullsong.brief/1` with a closed key set; build
   `gen::ComposeRequest` from `referenceStudyRequest()` with the `song.compose_draft` genre rule; compose once to check it
   (exit 4 on any failure before `--out` is created). Copy bytes to `--out/brief.json` after the folder is created, before
   the store opens.
3. **One request everywhere**: `o.request = req`; harness `reference = composeSong(req)` (dry run and run path);
   windows from that reference.
4. **Study system text** (`studyWindowSystemText`): same structure as `windowSystemText` with preset name, key, tempo and
   meter from the composition, track count, plus `Brief: <prompt>` line. `WindowContextProvider` gets an optional study
   text function; null keeps `windowSystemText`.
5. **Matched sentences**: `fullsongSystemSuffix` gets the study flag: shared sentence for both arms; T-only sentence for
   tool_use; legacy texts unchanged without a brief.
6. **Tool-turn bound**: `o.toolLoop.maxIterations = toolTurns` on every tool_use run; dry run `iteration_bound` uses it.
7. **Records**: `brief`, `seed`, `form`, `tool_turns`, `final_turn_without_tools`, `instruction_shared`,
   `instruction_tools_only`. `brief`, `seed` and the two sentences only in study mode, `tool_turns` on tool_use runs,
   `form` and `final_turn_without_tools` always (result.json is outside the MG-1127 golden, research R4).

## Project Structure

```text
tests/tools/real_validation.cpp      # options, brief load, study text, records
tests/qt/fs/fsb_inputs.cpp           # new QTest program (slots brief, tool_turns, form, matched_prompts)
tests/qt/CMakeLists.txt              # fullsong.fsb_* registration
tests/fixtures/mg1133/               # planted briefs (README)
```

**Structure Decision**: all code in the test tool; the workflow already takes `request`.

## Complexity Tracking

None.

## Divergence notes

- MG-1145 introduced `--tool-turns` as a GEN-only stand-in; this feature generalizes it (same name, range and default),
  so GEN runs behave the same; the GEN-only usage message is dropped for `--tool-turns`, and MG-1145's test
  `gen.serialized_caps` (d) moves its "GEN option without --tool-subset" case from `--tool-turns 4` to `--request-bytes 4096`.
- `--context chords|none` (b9 C7) is split out (rule 7), see spec Assumptions.
