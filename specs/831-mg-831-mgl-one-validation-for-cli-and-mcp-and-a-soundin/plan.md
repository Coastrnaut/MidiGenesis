# Implementation Plan: MGL one validation for CLI and MCP, and a sounding PICKUP

**Branch**: `feat/mg-831-mgl-validate-pickup` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/831-mg-831-mgl-one-validation-for-cli-and-mcp-and-a-soundin/spec.md`
(MG-831, R6-255; closes RP-178 F4-01 and F4-04, `docs/lab/eng-support/bug-audit/area-4-mgl.md`).

## Summary

1. **One validation (F4-01)**: the CLI `midigenesis mgl validate` and the MCP tool `mgl.validate` (served by
   `midigenesis_mcp` and `midigenesis_ws_mcp`, which share the mg_mcp tool registry) both call the existing mg_core entry
   `mgl::checkPlan(text)` (src/mgl/editor.cpp: `loadPlanSource` + `previewCompile`, bounded diagnostics), which the studio
   MGL editor already uses. Today MCP runs only `parseAny` + `validateSemantics`, so compile-stage refusals such as
   `mgl.arr.too_many_tracks` and compile warnings (`mgl.compile.theme_loop`, `mgl.compile.no_effect`) are missing over MCP.
   The MCP diagnostic object gains an optional `hint` string (additive; also for `mgl.format`), and the tool description
   names the compile-stage checks. The committed tool catalogue (docs/mcp/tool-catalog.md and the MCP interop catalogue
   golden) is regenerated.
2. **Sounding PICKUP (F4-04)**, documented alternative of the round plan: sections, themes and engines keep starting at bar 1;
   PATCH on bar 0 is stated as the only way to sound a pickup; a new compile-stage warning `mgl.compile.pickup_empty` fires in
   compile and in preview (so CLI, MCP and studio validation show it) when PICKUP is set and no PATCH NOTE is written into
   bar 0. The model-reference `pickup_melody` example is rewritten to `PATCH TRACK MELODY BAR 0 { NOTE F4 AT BAR 0 BEAT 4
   LENGTH 1/4 }` with a four-bar theme starting on the downbeat; `docs/mgl/model-reference.md` and the coverage note are
   regenerated.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt-free for everything changed here.
**Primary Dependencies**: mg_core (mgl module), mg_mcp (Qt-free MCP library), CLI `midigenesis`.
**Storage**: none (test fixtures only).
**Testing**: CTest; new programs in the `mg_core_tests` runner (`mg_test_program`), registered in tests/mcp/CMakeLists.txt
and tests/mgl/CMakeLists.txt.
**Target Platform**: Windows x64.
**Project Type**: native desktop/CLI product with a Qt-free core.
**Performance Goals**: parity test over ~75 sources finishes well inside the 300 s CTest timeout (each validate < 2 s).
**Constraints**: mg_core Qt-free; offline, zero outbound connections; MCP quota (session burst 60) respected by batching at
most 40 calls per server process.
**Scale/Scope**: about 10 source files, 60 corpus fixtures, 3 named tests, 2 regenerated docs, 2 regenerated goldens.

## Constitution Check

- I Native Windows toolchain: MSVC + presets; no new toolchain. PASS.
- II Local-first, offline, deterministic core: no network, no provider; the warning is deterministic. PASS.
- III Modular engines: no engine change. PASS.
- IV Verified MIDI correctness: the pickup test reads the compiled Composition ticks. PASS.
- V Test-first: the three named tests are written first and fail on main (too_many_tracks ok:true; pickup example has no
  note before tick of bar 1; model reference lacks the PATCH form). PASS.
- VI Honest claims: the reference text states what the compiler does (sections start at bar 1). PASS.
- VII Provenance/licence: corpus plans are RP-178 audit inputs written for the audit (no copied music); source path
  recorded in tests/r6/mgl_parity/SOURCES.md with sha256 per file. PASS.

Post-design re-check: unchanged, PASS.

## Design

### D1 Core entry shared by CLI and MCP (src/mgl, src/cli, src/mcp)

- `src/cli/mgl_cli.cpp` `cmdValidate`: `readInput` then `mgl::checkPlan(text)`; print `check.diagnostics`; when no document,
  exit `cliExitCode(diagnostics)` or Parse (4) as `loadPlan` does; when the preview fails, exit `cliExitCode(preview
  diagnostics)` (5 for validation); `--lint [--json]` keeps its output (lint runs on `check.document`, `validation` = preview
  diagnostics). Other subcommands keep `loadPlan`.
- `src/mcp/mgl_tools.cpp` `runValidate`: `mgl::checkPlan(source)`; `ok = check.ok()`; diagnostics through `diagnosticsJson`
  which now writes `hint` when non-empty. `kDiagnosticsSchema` gains optional `"hint":{"type":"string"}`. Description:
  "Loads MGL text or canonical JSON and runs the same checks as `midigenesis mgl validate`: semantic validation (names,
  references, engines, keys, chords, ranges) and the generator-free compile stages (timeline, arrangement and channel
  budget, harmony, themes, compile warnings). ok is false exactly when the CLI exits non-zero. Returns typed diagnostics
  with fix hints; reads no files and changes nothing."
- Hosts: `midigenesis_mcp` and `midigenesis_ws_mcp` both register `registerMglTools` from mg_mcp, so one change covers both
  (verified by the parity test running both executables).

### D2 Pickup warning (src/mgl/pickup.cpp, include/midigenesis/mgl/pickup.h)

- `std::vector<Diagnostic> pickupEmptyDiagnostics(const Document& doc)`: if `doc.pickup` and no `PatchOp` with `op ==
  "note"` and `at->bar == 0` in any PATCH, one warning: code `mgl.compile.pickup_empty`, path `/pickup`, location `doc.loc`
  (the same location the timeline uses for pickup errors), message "PICKUP <d> adds a bar 0, but nothing is written into it:
  sections, themes and engines start at bar 1, so the pickup stays silent", hint "write the pickup notes with PATCH TRACK
  <first track or name> BAR 0 { NOTE <pitch> AT BAR 0 BEAT <b> LENGTH <d> }, or remove PICKUP".
- Called in `compileImpl` (src/mgl/compiler.cpp, after `directiveNoEffectDiagnostics`) and in `previewCompileImpl`
  (src/mgl/preview.cpp, same place), so compile, CLI validate, MCP validate and the studio check report it identically.
- Added to the mgl sources in src/CMakeLists.txt (re-run `cmake --preset windows-msvc`).

### D3 Reference and coverage (src/mgl/examples.cpp, src/mgl/coverage.cpp, docs)

- `pickup_melody` becomes:
  ```
  MGL 1
  COMPOSITION "Pickup into the melody"
  PICKUP 1/4
  KEY Bb_MAJOR
  TEMPO 72
  SECTION A 4 BARS
  HARMONY main { Bb | Eb | F | Bb }
  THEME TUNE { MOTIF D5 C5 Bb4 G4 A4 C5 Bb4; RHYTHM 1/2. 1/4 1/2 1/2 1/2. 1/4 1/1 }
  TRACK MELODY { ROLE LEAD; REGISTER F4..F5; THEME TUNE }
  TRACK PAD { ENGINE pad_voice_led; ROLE PAD }
  PATCH TRACK MELODY BAR 0 { NOTE F4 AT BAR 0 BEAT 4 LENGTH 1/4 }
  ```
  Purpose text: "A quarter-note pickup written with PATCH on bar 0, a theme from the downbeat and a pad." The theme is four
  whole bars with chord tones on beats 1 and 3.
- New rule line in `modelReference()`: PICKUP adds bar 0 before bar 1; sections, themes and engines start at bar 1; PATCH on
  bar 0 is the only way to sound the pickup (bar 0 beats are the last beats of a full bar, so a 1/4 pickup in 4/4 is BEAT 4);
  validation warns `mgl.compile.pickup_empty` when it stays silent.
- Coverage note for `document.pickup`: "...; sections still start at bar 1: write pickup notes with PATCH TRACK t BAR 0
  (warning mgl.compile.pickup_empty otherwise)."
- Regenerate `docs/mgl/model-reference.md` (`midigenesis mgl examples --out`) and `docs/mgl/coverage-matrix.md`
  (`midigenesis mgl coverage --out`); drift tests `cli.mgl_examples_drift` / `cli.mgl_coverage_drift` keep them pinned.

### D4 Tests (tests/r6/mgl_parity/)

- `corpus/`: the RP-178 area-4 inputs copied byte-exact from the research worktree's `out/rp178/area4/err/*.mgl` (60 files;
  `huge_themes.mgl`, 2.6 MB, left out) plus `SOURCES.md` (origin, sha256 per file). `.gitattributes`: `tests/r6/mgl_parity/corpus/** -text`
  (CRLF, CR-only, BOM, UTF-16 and binary inputs stay byte-exact).
- `parity_check.cpp` (program `r6_mcp_validate_parity`, test `unit.r6_mcp_validate_matches_cli`): arguments CLI exe, fixture
  dir, docs dir, work dir, MCP exe, optional ws-MCP exe. Sources = corpus files + every ```mgl block of docs/mgl/grammar.md
  and docs/mgl/model-reference.md starting `MGL 1` + docs/samples/morning_canon.mgl, + one generated oversize source. Per
  source: CLI `mgl validate FILE` (exit code, stderr lines with the `FILE: ` prefix removed); per MCP host, batches of 40
  `tools/call mgl.validate` over stdio (`initialize`, `notifications/initialized`, calls; stdin from a file, stdout to a
  file). Comparison: sources the transport cannot carry (empty, invalid UTF-8, over 262144 characters) must never come
  back `ok:true` (empty and oversize: `isError`; invalid UTF-8: `isError` or `ok:false`), and for empty/invalid UTF-8 the CLI must exit non-zero; every other source must give
  `ok == (cli exit == 0)` and the sorted list of `formatDiagnostic` strings built from the MCP JSON (severity, code, message,
  path, line, column, hint) equal to the sorted CLI lines. It also asserts the known F4-01 case (`huge_sections.mgl`: error
  `mgl.arr.too_many_tracks`, ok:false), that the `tools/list` description of `mgl.validate` in each host names the CLI
  checks and the compile stages (US1-6), and that the corpus has at least 53 files and at least 10 guide examples. Prints
  `r6_mcp_validate_parity: OK sources=N hosts=H`; ws-MCP serves a song workspace created with `midigenesis_ws create` (extra argument WS_EXE) and runs offscreen
  (`QT_QPA_PLATFORM=offscreen`, `QT_PLUGIN_PATH`) with the Qt bin on PATH.
- `pickup_check.cpp` (program `r6_mgl_pickup_sounds`, test `core.r6_mgl_pickup_sounds`, mg_core only): compiles the
  `pickup_melody` example from `mgl::modelExamples()` at seeds 1, 7, 42: at least one note with start tick < pickup ticks
  (480 at PPQ 480 for 1/4; read from the time map: first downbeat tick), first note starts before that downbeat, no
  `mgl.compile.pickup_empty`; a PICKUP plan without bar-0 notes gets exactly one `mgl.compile.pickup_empty` warning in
  compile and in `checkPlan`, ok stays true; the same plan without PICKUP and with a bar-0 PATCH get none; non-note bar-0
  PATCH (CLEAR) still warns.
- `reference_check.cpp` (program `r6_model_reference_pickup`, test `docs.r6_model_reference_pickup`, mg_core only): reads
  docs/mgl/model-reference.md; equals `mgl::modelReference()` (LF-normalised); the `### pickup_melody` block contains `PATCH
  TRACK MELODY BAR 0` and a NOTE AT BAR 0; the rules mention `mgl.compile.pickup_empty`; the block extracted from the doc
  compiles with a note before the first downbeat.
- Registration: parity in tests/mcp/CMakeLists.txt (links mg_mcp), the other two in tests/mgl/CMakeLists.txt; PASS regex
  `<program>: OK`, TIMEOUT 300; parity gets the Qt bin PATH prepend when Qt is built.

### D5 Goldens and catalogue

- MCP interop catalogue `tests/fixtures/mcp/interop/tools.catalog.txt` and `docs/mcp/tool-catalog.md` change (description and
  output schema of mgl.validate/mgl.format). Regenerate with `python -I scripts/update_goldens.py --reason "MG-831: mgl.validate
  runs the CLI checks and returns hints (RP-178 F4-01)" --class mcp,pins` from a clean tree after the Release build, and
  `midigenesis_mcp --print-catalog` for docs/mcp/tool-catalog.md; list every changed file in the evidence. Other goldens that
  hash the pickup example or diagnostics of PICKUP fixtures are found by the full Release ctest and re-pinned through the
  same front end.

## Project Structure

### Documentation (this feature)

```text
specs/831-mg-831-mgl-one-validation-for-cli-and-mcp-and-a-soundin/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/mgl-validate.md
└── checklists/requirements.md, checklists/build.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/pickup.h        (new)
src/mgl/pickup.cpp                       (new)  src/CMakeLists.txt (mgl sources)
src/mgl/compiler.cpp, src/mgl/preview.cpp, src/mgl/examples.cpp, src/mgl/coverage.cpp
src/cli/mgl_cli.cpp
src/mcp/mgl_tools.cpp
docs/mgl/model-reference.md, docs/mgl/coverage-matrix.md, docs/mcp/tool-catalog.md (regenerated)
tests/fixtures/mcp/interop/tools.catalog.txt, tests/fixtures/pins-manifest.json (regenerated through update_goldens.py)
tests/r6/mgl_parity/{corpus/*.mgl, SOURCES.md, parity_check.cpp, pickup_check.cpp, reference_check.cpp}
tests/mcp/CMakeLists.txt, tests/mgl/CMakeLists.txt, .gitattributes
.autonomy/evidence/MG-831/mgl-parity.md
```

**Structure Decision**: existing layout; the new core file sits in the mgl module (Qt-free, proven by the configure-time
mg_core link check, `governance.qt_free_core` and the gate's core-release build; agents skip core presets per B6).

## Assumptions

- A1: The pickup fix is the documented alternative (PATCH on bar 0 + warning); starting a first-section THEME in the pickup is
  a later language change with its own MG id (recorded in Known issues).
- A2: The warning's trigger is plan-level (a PATCH NOTE positioned in bar 0) so preview and compile agree without running
  generators; a base composition's existing pickup notes do not suppress it.
- A3: The guide examples are read from the docs at test time (grammar.md and model-reference.md `mgl` blocks starting `MGL 1`,
  docs/samples/morning_canon.mgl) instead of copying `out/rp178/area4/ex`, so the edited reference is what is checked.
- A4: "Agree on ok" for transport-refused sources (empty, invalid UTF-8, oversize) means MCP never says ok:true; the CLI's
  own file limit (`kMaxInputBytes`) is separate, so an oversize but valid plan may pass the CLI.
- A5: Diagnostics are compared as full `formatDiagnostic` strings (line, column, severity, code, message, hint), stronger
  than the (code, severity, line) set the prompt requires.
- A6: Batches of 40 calls per MCP process keep within the default session burst (60).
- A7: Evidence file `.autonomy/evidence/MG-831/mgl-parity.md` records commands, exit codes, log sha256 and revision; it holds
  no credentials, keys, personal data or paths outside the repository and build tree.

## Known issues

- F4-04 long-term option (THEME starting at -PICKUP) not done here; needs its own MG id. L4-04 (lint bar counting ignores
  PICKUP) is unaffected because themes still start at bar 1.
- F4-02/F4-03 (PATCH unknown track / past end at validate) are separate findings; parity holds for them because both entry
  points now share one check (both say ok).
- Analyze F1 (MEDIUM): the second host `midigenesis_ws_mcp` exists only in Qt builds; the parity test covers it in the Release
  suite and covers `midigenesis_mcp` alone in a core-only build.
- Corpus exercise `tests/fixtures/mgl/corpus/exercises/ex07_pickup.mgl` has the same silent-pickup pattern and now carries
  `mgl.compile.pickup_empty`; it stays as written (its MIDI is a determinism pin in corpus.json, FR-008) and
  test_mgl_corpus allows exactly that one warning. Rewriting it is a follow-up with a new pin version.
- The songwriter planner prompt v3 embeds the model reference; its size budget (core.songwriter_guide) is checked after
  the reference edit, and the PICKUP rule line is kept short for the local 8K context.
- Analyze C1 (MEDIUM): SC-004 is checked on representative PICKUP plans (no bar-0 note, CLEAR-only bar 0, bar-0 NOTE, no
  PICKUP, the reference example and the corpus `pickup_patch.mgl`), not on every possible plan.

## Complexity Tracking

No constitution violations.
