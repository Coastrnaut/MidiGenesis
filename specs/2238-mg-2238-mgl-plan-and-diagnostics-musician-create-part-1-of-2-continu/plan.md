# Implementation Plan: musician-facing MGL plan recognition and diagnostics (MG-2238)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four core pieces, all Qt-free in mg_core, plus CLI output: (1) an input-kind classifier that decides MIDI / song text /
MGL plan by content, used by the two readers that decide by `.txt` today; (2) a diagnostic quote computed from the source
text and shown only by `midigenesis mgl validate|compile` text and JSON output; (3) a role table checker that refuses a
forbidden instrument for a role, shipped with no rows; (4) a range guarantee test for `applyFix` over the fix corpus.
GUI wiring (studio import, editor problem list, Ctrl+Z) is a studio window split.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: none new
**Storage**: none (no project, ledger or workspace format change) | **Testing**: CTest, `mg_core_tests` programs and CLI scripts
**Target Platform**: Windows x64 (Linux/macOS dev) | **Project Type**: library + CLI
**Constraints**: mg_core stays Qt-free; `formatDiagnostic` text unchanged (it feeds AI repair prompts, fix previews and
the workspace envelope); MCP `mgl.validate` and studio JSON unchanged; MGL grammar unchanged (no version bump)

## Real code read

- include/midigenesis/mgl/diagnostic.h: `Diagnostic` {severity, code, message, path, location{line,column,offset}, hint,
  fixes}; `formatDiagnostic` "<line>:<col>: error <code>: <message>"; `sanitizeText` (MG-166) for terminal safety.
- src/cli/mgl_cli.cpp:143 `printDiagnostics(file, ds)` prints `file: formatDiagnostic(d)` to stderr; :147 `diagnosticsJson`
  (severity, code, message, path, line, column, hint, fixes); :200 `loadPlan` reads the text then parses (`looksLikeJson`).
- src/composer/song_text.cpp:171 `isSongTextPath` decides by `.txt`; used by src/cli/lanes_cli.cpp:292 and
  src/analysis/metrics_batch.cpp:68 (and the GUI import, src/gui/mainwindow.cpp:2161, split).
- src/mgl/arrangement.cpp:230-241: unknown instrument error and the `mgl.arr.instrument_role` warning (catalogue role
  differs from track role); `theory::findInstrument` / `InstrumentProfile.role` (include/midigenesis/theory/theory.h:175).
- src/mgl/diagnostic_registry.cpp: static `Row {code, severity, hint, templ, unreachable}`; every emitted code needs a row.
- include/midigenesis/mgl/fixits.h:30 `applyFix(text, fix)` (fix.form / fix.range / fix.overlap); tests/core/CMakeLists.txt:939
  registers `core.r6_mgl_fixits` over tests/r6/mgl/fixits (fixit_seeds.h).
- src/CMakeLists.txt:16-38 globs each module's *.cpp, so a new src/mgl file needs only a re-configure.
- tests/adherence.cmake:37 shows the `backlog.cap_NNNN.acNN_*` registration pattern (one program, one mode per AC).

## Design

1. `include/midigenesis/mgl/input_kind.h` + `src/mgl/input_kind.cpp`: `enum class InputKind {Midi, SongText, MglText,
   MglJson, Unknown}`; `InputKind classifyInput(std::string_view bytes, std::string_view path)`. Order: `MThd` header ->
   Midi; skip BOM, blank lines and `//` comments, `MGL <n>` header and `parseText` yields a document with a COMPOSITION ->
   MglText; `{` and the JSON parses and `fromJson` yields a document -> MglJson; else `.txt` -> SongText; else Unknown.
   `songtext::isSongTextPath` is unchanged; lanes_cli.cpp and metrics_batch.cpp call the classifier first and give an MGL
   plan its own refusal `input.mgl_plan` ("this is an MGL plan; compile it first: midigenesis mgl compile") instead of
   reading it as song text (today: song-text parse error). Song text and MIDI keep today's route byte for byte.
2. `std::string diagnosticQuote(const Diagnostic& d, std::string_view text)` in src/mgl/diagnostic.cpp: from
   `location.offset` take one token (identifier/number run, a quoted string literal through its closing quote, or one
   symbol), `end of file` at the end, JSON pointer value (compact dump) when `path` is set and the text is JSON; empty when
   neither; `sanitizeText(quote, 40)`. `formatDiagnostic` is unchanged.
3. mgl_cli.cpp: `printDiagnostics(file, ds, text)` writes `file: <line>:<col> "<quote>": ...` by inserting the quote after
   the position of the unchanged `formatDiagnostic` string; `diagnosticsJson(ds, text)` adds `quote` when non-empty.
   Only `mgl validate`, `mgl compile` and `mgl lint` paths in mgl_cli.cpp change.
4. Role table: `struct RoleInstrumentRule {TrackRole role; std::string instrument; std::string reason;}`;
   `const std::vector<RoleInstrumentRule>& roleInstrumentRules()` returns an empty table;
   `void checkRoleInstruments(const Document&, const std::vector<RoleInstrumentRule>&, DiagnosticSink&)` emits error
   `mgl.arr.instrument_role_forbidden` ("instrument '<i>' is not allowed for the <role> role: <reason>") at the track's
   instrument location; arrangement.cpp calls it with the shipped table beside the existing warning (when a rule matches,
   the warning is not also emitted). Registry row `{"mgl.arr.instrument_role_forbidden", 'e', 's', "<template>", "needs a
   role table row; the shipped table has none (MG-2238)"}`; the committed registry export checked by
   `governance.r6_mgl_diag_registry_fresh` (tests/core/CMakeLists.txt:1004) is regenerated in the same change.
5. AC-4 core: a range-preservation case in a new test over every seed of tests/r6/mgl/fixits/fixit_seeds.h:
   prefix before the first edit and suffix after the last edit are byte-equal, and between edits too.

## Tests

One program `tests/core_standalone/mgl_musician_check.cpp` (mg_core) with modes, registered in a new
`tests/mgl_musician.cmake` included from tests/CMakeLists.txt like tests/adherence.cmake:
`backlog.cap_0597.ac01_recognise_mgl_plan_by_content` (recognise), `..ac02_diagnostics_quote_offending_text` (quote),
`..ac03_compile_refuses_role_incompatible_instrument` (role), `..ac04_apply_fix_in_range_and_undo` (range; the undo half
is the studio window split and the test name stays the ledger's). A CLI script case `cli.mgl_validate_quote` runs
`midigenesis mgl validate` on a planted plan and checks text and `--json` quotes.

## Constitution Check

Qt-free core: yes (new code in src/mgl, CLI in src/cli). Offline: no provider calls, no network. Stored projects replay
unchanged: no grammar, format or compile change while the table is empty; the version corpus stays green. No metric
registry rows, no CHART change. AI-facing text unchanged (formatDiagnostic untouched). Result: PASS (pre and post design).

## Project Structure

specs/2238-.../ (plan.md, research.md, data-model.md, contracts/cli-diagnostics.md, quickstart.md, tasks.md).
Source: include/midigenesis/mgl/input_kind.h, src/mgl/input_kind.cpp, src/mgl/diagnostic.cpp, include/midigenesis/mgl/diagnostic.h,
src/mgl/arrangement.cpp, src/mgl/diagnostic_registry.cpp, src/cli/mgl_cli.cpp, src/cli/lanes_cli.cpp, src/analysis/metrics_batch.cpp,
tests/core_standalone/mgl_musician_check.cpp, tests/mgl_musician.cmake, tests/cli/mgl_validate_quote.cmake.

## Splits

- Studio window slot (src/gui): import dialog uses `classifyInput` (mainwindow.cpp:2161) and opens a plan into the MGL
  editor; editor problem list shows quotes; AC-4 Ctrl+Z after applying a fix in the editor.
- Own id (proposed): the role table mechanism (AC-3, about 1 h) if this id runs over about 3 h.
- Needs owner or research ruling: the role table rows; quotes in AI prompts and MCP output.
