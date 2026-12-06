# Implementation Plan: Grammar-based sentence generator and fuzz harness

**Branch**: `feat/mg-674-755-checks-and-bench` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/726-mg-726-grammar-based-sentence-generator-and-fuzz-harnes/spec.md` (MG-726, R6-167)

## Summary

A Qt-free mg_core MGL module (`grammar_fuzz`) that parses each right-hand side of the MG-724 production table into a
small expression tree, derives sentences with Purdom-style coverage guidance (least-visited alternative first, seeded
ties), honours the table's `once`/`once_per_document` limits, bounds depth and size, and fills token classes from
plausible per-slot pools. Every case (valid or one of 10 grammar-level mutation classes with an expected code prefix and
line range) runs through the MG-166 `checkInput` bounded-failure oracle plus a diagnostic pass (parse, semantic
preview, lint, compile) that checks the labels; valid cases are re-checked for stability under rerun, extra spaces, a
blank line and a comment line. A test-only hook can throw inside the guarded parse stage. The report is deterministic
JSON with timings kept apart.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core mgl: grammar_export (MG-724 table), robustness (MG-166 checkInput, FuzzOptions), editor (loadPlanSource), preview (previewCompile), lint (lintPlan), compiler (compile); core/random (RandomStream), core/json

**Storage**: none (the test writes nothing; the sample report is committed by hand from a test run)

**Testing**: CTest `core.r6_mgl_grammar_fuzz`, `core.r6_mgl_grammar_fuzz_coverage`, `core.r6_mgl_grammar_fuzz_planted` (mg_core_tests, every preset)

**Target Platform**: Windows x64

**Project Type**: library + test tools

**Performance Goals**: each named test well under the default ctest timeout; per-case soft budget 2 s, hard cap 10 s

**Constraints**: Qt-free, offline, deterministic, single-threaded; the measured time is the only wall-clock use

**Scale/Scope**: 46 productions, about 150 alternative branches, 10 mutation classes, k = 50

## Constitution Check

- I toolchain PASS; II offline deterministic core (seeded, no I/O, no threads) PASS; III engines untouched PASS;
  IV locks untouched PASS; V test-first: three named tests registered first PASS; VI honest claims: coverage and label
  hits are counted, never inferred PASS; VII provenance/MIT: generated text only PASS. Post-design re-check: PASS.

## Design

Contract: [contracts/grammar-fuzz.md](contracts/grammar-fuzz.md). Data model: [data-model.md](data-model.md).

- `include/midigenesis/mgl/grammar_fuzz.h`, `src/mgl/grammar_fuzz.cpp` (mg_core, Qt-free).
- RHS parser: tokens `"..."`, `'...'`, names, `,` `|` `[ ]` `{ }` `( )` into nodes Seq, Alt, Opt, Rep, Term. Alternative
  ids: production name + `#` + pre-order index of the branch over every Alt node of the rhs.
- Expander: depth limit (default 6; past it Opt/Rep take nothing and Alt takes its shortest branch by minimal
  derivation depth), size limit (4 KiB), Rep count 0..2 below the limit. Alt choice: branches sorted by global visit
  count, ties by RandomStream; each failure (a blocked `once` keyword) backtracks to the next branch; a Rep or Opt
  whose element fails emits nothing. Scopes: every production whose rhs has a Rep opens a scope; a production's
  alternative whose leading keyword is limited `once` or `once_per_document` is blocked when that keyword is already in
  the nearest scope.
- Terminal pools keyed by token class, production and last keyword (Integer after PPQ, BAR, CHANNEL, VELOCITY...;
  names from {A, B, MAIN, LEAD, BASS, HOOK}; chords and pitches of C major and A minor; durations 1/2, 1/4, 1/8, 1/16,
  1/8.; engines bass_octave, comp_block, arp_up, pad_voice_led). Each value production's alternatives (for example
  chord: Identifier | Symbol) take pool values of that class.
- Driver: until every production and alternative has count >= k (or `maxCases`): pick the production with the smallest
  minimum count (ties by table order), derive it in its context. Uniform mode: random branch choice, same driver.
- Invalid mode: per class, k cases. Classes 1-4 mutate the token list of a derived statement or item (only tokens that
  are required: outside any Opt or Rep); classes 5-10 force a value or branch in a host production (pickup duration,
  harmony chord or nested bars, tempo number, track_item THEME reference, duplicated once keyword). Labels: code prefix
  and line range [sentence line, sentence line + 1]; the expected code is also checked to be listed in the host
  production's `codes` or `follow` of the published table.
- Runner per case: `checkInput` (MG-166 oracle) with a hook-aware guarded parse stage, then the diagnostic pass:
  `loadPlanSource`, `previewCompile`, `lintPlan`, `compile` (20,000 notes) within try/catch; the codes and locators are
  recorded. Valid cases: a lex or parse error is a `disagreement` finding; rerun and three perturbations compare codes
  and line offsets (`stability`). Invalid cases: no diagnostic with the expected prefix on the line range is an
  `expectation` finding.
- Fault hook: `std::function<void(const FuzzCase&)> parseFaultHook` in the options, called inside the guarded parse
  stage of the runner; the planted test throws for cases that contain the chosen alternative.
- Report `midigenesis.mgl.grammar_fuzz.v1` (contract) and the case list text (one line per case: index, mode, class,
  production, bytes, sha256); `reportJson(false)` excludes timings; `timingsJson()` has bytes and seconds per case.

## Assumptions

- Lexing and parsing a derived sentence uses spaces between all tokens; the MG-724 conformance test already shows the
  published sentences parse in their contexts.
- The rarest alternative for the plant is chosen by the test (the alternative with the smallest count after the run
  without the hook), so the plant is on a rarely generated branch by construction.
- Evidence: the three test logs under `.autonomy/evidence/MG-726/`. Agents build Release only (B6).

## Known issues

- K1: agents build Release only and never the core preset (B6); the Qt-free rule is guarded by the configure-time mg_core
  link check, `governance.qt_free_core` and the batch gate's core build.
- K2 (analyze A1, reversible lead decision): the prompt names R6-004 songs as derivation templates; this feature uses the
  published table's own contexts as templates (every production has one), which covers every production without an
  external fixture. R6-004 songs can be added as extra contexts later without changing the report format.
- K3 (analyze A2): the stability check compares line offsets, not columns (extra spaces move columns by design).

- K4 (implement finding for the lead): an out-of-range tempo (TEMPO 0, -20, 1000, 5000) is reported as `mgl.sem.range`
  (listed under the `number` production's follow), never as `mgl.time.tempo_range`, which the `tempo` production's
  follow lists; the label uses `mgl.sem.range` with host `number`. Whether `mgl.time.tempo_range` is reachable from
  text is a question for the MG-724 table owner (no change here).
- K5 (implement): a chord symbol with a valid root and unknown quality (`Cxyz`) is a semantic `mgl.sem.unknown_chord`,
  not `mgl.parse.bad_chord`; the bad-chord pool uses symbols that fail at parse (`H7`, `J9`, `Qm`, `Zb9`).
- Implement note: default run 4016 valid cases (46 productions, 124 alternatives, coverage 1.0 at k = 50, 0 findings,
  max case 6 ms); invalid run 500 cases, 500 labels met; planted fault found on every case of the rarest alternative.
- Analyze 2026-12-05: 0 CRITICAL/HIGH; FR-001..FR-009 each mapped to tasks (FR-001..003 T003, FR-004 T007, FR-005/006
  T005, FR-007 T009, FR-008 T007, FR-009 T001/T010); K2 and K3 recorded above (they landed with the tasks commit).

## Project Structure

```text
include/midigenesis/mgl/grammar_fuzz.h, src/mgl/grammar_fuzz.cpp, src/CMakeLists.txt (mg_core source list)
tests/r6/mgl/fuzz/{grammar_fuzz_check,grammar_fuzz_coverage_check,grammar_fuzz_planted_check}.cpp
tests/r6/mgl/fuzz/report-sample.json, tests/core/CMakeLists.txt
```
