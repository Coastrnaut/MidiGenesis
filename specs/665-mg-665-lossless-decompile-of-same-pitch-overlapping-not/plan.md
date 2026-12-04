# Implementation Plan: Lossless decompile of same-pitch overlapping notes

**Branch**: `feat/mg-665-lossless-decompile` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/665-mg-665-lossless-decompile-of-same-pitch-overlapping-not/spec.md`
(MG-665, R6-224, theme T8 Export fidelity; informs paper reasons C08-R1, C01-R2, moves no claim reason).

## Summary

`src/mgl/decompiler.cpp` drops a note that overlaps an earlier note of the same pitch on the same track and reports
`mgl.decompile.overlap` (X8: 8 notes lost in 2 of 183 recorded plans). The decompiler instead assigns each such note to
an overflow lane: a sibling plan TRACK with the same role, channel and program, named `<track>_overlap` (uniquely
suffixed when needed), holding the note as an exact-note PATCH op. compile(decompile(x)) then has the same note events
as x once lanes are folded onto their tracks. `mgl.decompile.overlap` keeps its code, becomes severity note and names the
lanes. Change in mg_core only (Qt-free), no new MGL construct, no CMake change outside test registration.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets windows-msvc / windows-msvc-release)
**Primary Dependencies**: mg_core only (mgl module); tests use the existing Qt Test harness (test_mgl_decompiler) and a
new Qt-free test program.
**Storage**: N/A (in-memory composition -> MGL document)
**Testing**: CTest: new `mgl.r6_decompile_overlap_lossless` (Qt-free program linking mg_core), `mgl.decompile` (runs
the existing `test_mgl_decompiler` Qt test binary under the named alias).
**Target Platform**: Windows x64 native
**Project Type**: desktop app + CLI; library change in the Qt-free core
**Performance Goals**: decompile stays linear in notes per track times lanes (lanes are 1-3 in practice); no measurable
change on the existing bounded-time roundtrip checks (5 s budget for 160 bars).
**Constraints**: mg_core Qt-free; offline; deterministic output; no new diagnostic code; no new CLI exit code.
**Scale/Scope**: one source file (+ its public header for the lane map and the lossless projection option), test files,
fixtures.

## Constitution Check

| Principle | Check | Status |
|-----------|-------|--------|
| I Native Windows toolchain | MSVC/CMake presets only | pass |
| II Local-first, offline, deterministic core | no network, no provider; lane assignment deterministic (stable order start, pitch, id) | pass |
| III Modular engines, safe integrations | no engine change | pass |
| IV Verified MIDI correctness | no single track holds same-pitch overlaps; MIDI export behaviour unchanged (MG-648 report covers channel-level overlaps) | pass |
| V Test-first, evidence | named tests written first and seen failing; evidence under `.autonomy/evidence/MG-665/` | pass |
| VI Honest quality claims | diagnostic says notes were moved, not dropped; counts exact | pass |
| VII Provenance, privacy, license | X8 plan fixtures copied with source path and sha256; recorded model output used as test input only; MIT kept | pass |
| Qt-free core | change in src/mgl and include/midigenesis/mgl; new test program links mg_core only | pass |

Post-design re-check: unchanged, all pass.

## Design

1. **Lane assignment** (decompiler, per track): notes keep the existing order (start, pitch, note id). Keep
   `busyUntil[lane][pitch]`. For each representable note, choose the first lane `L` (0 = the original track) with
   `start >= busyUntil[L][pitch]`; create a new lane when none fits. Unrepresentable notes are counted as before and
   occupy no lane. Notes in lane 0 are emitted exactly as today (so inputs without overlaps produce byte-identical plans).
2. **Lane tracks**: after all original tracks are emitted, for each original track in order and each of its lanes in
   creation order, emit `TRACK <name>` with the same role, channel and program and one PATCH (bars 1..total) holding the
   lane's notes as `note` ops. Names come from the same `Names` allocator as track names after all original names are
   reserved: base `<plan track name>_overlap`; collision -> `_2`, `_3` ... (existing rule); `_overlap` is 8 characters,
   so a 56-character base is cut by the allocator's existing 56-character limit. Lanes carry no CC/bend, no lock.
3. **Result map**: `DecompileResult::overflowLanes` = vector of `{name, track}` (plan lane name, score track index).
4. **Diagnostic**: `mgl.decompile.overlap` moves to severity Note; message
   `"<n> same-pitch overlapping note(s) were moved to overflow lane track(s) <A_overlap>, <B_overlap>"` (lanes listed in
   plan order; the existing diagnostic bounding applies), first path = the first moved note's score path, hint
   `"each lane keeps the instrument and role of its track; shorten the earlier note to merge them"`. The kKinds table
   keeps report order; only the message text is built from the lane list.
5. **Projection**: `roundtripProjection(c)` unchanged (default). New overload/option
   `roundtripProjection(c, RoundtripOptions{.keepOverlaps = true})` keeps every note (sorted by start, pitch, duration,
   velocity, articulation) so a lossless comparison detects lost or added overlap notes. New helper
   `foldOverflowLanes(compiled, result)` returns a copy of the compiled composition with each lane track's notes moved
   onto its original track (by plan name) and the lane tracks removed.
6. **Tests**:
   - `mgl.r6_decompile_overlap_lossless`: Qt-free program `tests/core_standalone/mgl_r6_decompile_overlap_check.cpp`
     (registered in `tests/mgl/CMakeLists.txt`). Cases: planted fixture `tests/fixtures/r6_decompile_overlap/planted.json`
     (partial overlap, equal start, contained note, triple overlap -> 2 lanes, exact duplicate, a track already named
     `LEAD_overlap`, CC on an overlapping track, a track without overlaps) and the two X8 plans
     `tests/fixtures/r6_decompile_overlap/x8/local-llm-tools_P012_2026.mgl` (seed 2026) and
     `local-llm-tools_P025_7.mgl` (seed 7). For each: compile (plans) -> decompile -> format -> parse -> compile with
     the same seed -> fold lanes -> lossless projection equal to the original's lossless projection; plus checks of the
     diagnostic (severity note, count, every lane named, no "dropped"), lane role/channel/program, notes-only lanes, no
     same-pitch overlap inside any single compiled track, and that each X8 plan really had overlaps (count > 0;
     8 in total across both). Negative self-check: the comparison is shown to fail when one note is removed or added
     (guards against a vacuous comparison). Prints `mgl_r6_decompile_overlap_check: OK`.
   - `mgl.decompile`: `add_test(NAME mgl.decompile COMMAND mg_qt_tests test_mgl_decompiler)` style alias of the existing
     suite (Qt build only), updated: the `roundtrip` helper folds lanes and uses the lossless projection; the rich
     fixture's expected plan text and report get an explicit MG-665 version note (LEAD gets `LEAD_overlap`; overlap
     becomes a note).
7. **Other consumers**: `tests/core_standalone/mgl_check.cpp` and `tests/unit/test_mgl_robustness.cpp` compare default
   projections; they stay valid (their inputs either have no overlaps or compare compile-vs-compile of the same plan).
   Verified by the full Release ctest.

## Evidence

Under `.autonomy/evidence/MG-665/<UTC stamp>/`: `named-tests.log` (ctest of the two named tests), `count-check.log`
(`ctest -N` Total Tests: 2), `full-release-ctest.log` (after the final merge of main), `fixtures.sha256` (X8 plan and
planted fixture hashes) and `manifest.json` with command, exit code, log sha256 and `git rev-parse HEAD` for each log.
No credentials, prompts or provider data are written (the X8 plans are MGL text only).

## Traceability (acceptance scenario -> test)

| Scenario | Test |
|----------|------|
| AS1 planted fixture lossless | `mgl.r6_decompile_overlap_lossless` (planted case) |
| AS2 X8 plans lossless | `mgl.r6_decompile_overlap_lossless` (X8 cases) |
| AS3 diagnostic note with lanes | `mgl.r6_decompile_overlap_lossless`; `mgl.decompile` (richReport) |
| AS4 lane role/channel/program, notes only, no overlap in a track | `mgl.r6_decompile_overlap_lossless` |
| AS5 no-overlap inputs unchanged | `mgl.decompile` (generated songs, compile fixtures, rich plan text of non-overlap tracks) and `mgl.r6_decompile_overlap_lossless` (no-overlap track and a no-overlap composition: no lane, no diagnostic) |
| AS6 existing suite passes with version note | `mgl.decompile` |
| AS7 lanes after originals, lane map | `mgl.r6_decompile_overlap_lossless` |
| AS8 comparison not vacuous | `mgl.r6_decompile_overlap_lossless` (removed/added note self-check) |

## Project Structure

### Documentation (this feature)

```text
specs/665-mg-665-lossless-decompile-of-same-pitch-overlapping-not/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/decompile-overflow-lanes.md
├── checklists/requirements.md, checklists/build.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/decompiler.h      # OverflowLane, DecompileResult::overflowLanes, RoundtripOptions, foldOverflowLanes
src/mgl/decompiler.cpp                    # lane assignment, lane tracks, diagnostic, projection option, fold helper
tests/core_standalone/mgl_r6_decompile_overlap_check.cpp   # new Qt-free test program
tests/mgl/CMakeLists.txt                  # registers mgl.r6_decompile_overlap_lossless and mgl.decompile
tests/unit/test_mgl_decompiler.cpp        # roundtrip helper folds lanes, lossless comparison; version note
tests/fixtures/r6_decompile_overlap/     # planted.json, x8/*.mgl, x8/SOURCES.md (source path + sha256)
tests/fixtures/mgl/decompile/rich_composition.expected.mgl, expected_report.json  # version-noted update
```

**Structure Decision**: core change in the existing mgl module; tests registered in the mgl area list (never the
top-level tests/CMakeLists.txt). The plan prompt names "no CMake change": read as no change to product CMake; test
registration in `tests/mgl/CMakeLists.txt` is required by the named tests.

## Assumptions

- A1: "Same note events" = the lossless projection rows (start, duration, pitch, velocity, articulation) per original
  track after folding lanes; role/channel/program are equal by construction and checked separately.
- A2: The plan prompt says "change in src/mgl/decompiler.cpp"; the public header `include/midigenesis/mgl/decompiler.h`
  (same module, Qt-free) also changes to expose the lane map, the projection option and the fold helper. Reversible default.
- A3: Lanes are appended after all original tracks (not interleaved) so score track indices and `trackNames` stay aligned
  with the compiled composition.
- A4: The diagnostic severity changes from warning to note because nothing is lost any more; the code stays, so
  consumers matching the code keep working. CLI exit codes for decompile are unaffected (warnings and notes both exit 0).
- A5: `mgl.decompile` is a new ctest name aliasing the existing `test_mgl_decompiler` binary; the existing ctest
  `test_mgl_decompiler` stays registered (governance tracks existing names). Running it twice is harmless (no shared
  output files; the suite only reads fixtures).
- A6: X8 fixtures: `.autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/local-llm-tools_P012_2026.mgl` and
  `local-llm-tools_P025_7.mgl`, copied byte-for-byte; sha256 recorded in `tests/fixtures/r6_decompile_overlap/x8/SOURCES.md`.
- A8: The overlap fixtures live in `tests/fixtures/r6_decompile_overlap/`, not under `tests/fixtures/mgl/`: every
  `*.mgl`/`*.json` under `tests/fixtures/mgl` seeds the reproducible MG-166 fuzz campaign (`test_mgl_robustness`), and
  adding seeds there changes the campaign (see K7). Reversible default chosen during implement.
- A7: B6 lead override: no windows-msvc-core* build or test in the slot; the new test program is Qt-free and also runs in
  the core presets at the gate.

## Known issues

- K1 (out of scope, lead note from MG-655): MGL transactions `replaceRegion` (src/mgl/transaction.cpp) drop fresh notes
  that overlap a remaining same-pitch note without reporting them. Not part of the decompiler; listed for a Round 6 id.
- K2: MIDI export of a plan with overflow lanes on the same channel can still contain same-pitch overlaps on one
  channel; the MG-648 export fidelity report counts those rewrites. Unchanged here.
- K3: The research X8 script `docs/lab/paper/exp/x8_run.py` counts `mgl.decompile.overlap` occurrences as drops; after
  this feature the code means "moved". Research-owned; noted for the research lead.

- K4 (LOW, analyze C2): an overlapping note that is also unrepresentable keeps the existing `mgl.decompile.unrepresentable`
  path (unchanged code); no dedicated test.
- K5 (LOW, analyze C3): FR-013 offline holds by construction (the decompiler does no I/O); no dedicated test.
- K6 (LOW, analyze K1): constitution V names a native Debug build; per owner overrides (2026-12-03/04, B6) the slot
  builds Release only and the lead gate/CI cover Debug and the core presets.

- K7 (MEDIUM, found during implement, outside this feature): with the overlap fixtures first placed under
  `tests/fixtures/mgl/`, the changed fuzz seed set made `test_mgl_robustness::textAndJsonFuzzCampaign` report
  `unsanitized in parse #593: mgl.migrate.dropped_field`: `loadPlanSource` (src/mgl/editor.cpp) returns the legacy
  migration diagnostics of `migrateJson` (src/mgl/format.cpp:320, message and path built from the raw JSON key) without
  `boundDiagnostics`, so a key with invalid UTF-8 or control bytes reaches the caller unsanitized. Latent on main;
  proposed as a Round 6 fix: call `boundDiagnostics` on `PlanLoad` diagnostics (acceptance: the campaign passes with
  extra seeds under tests/fixtures/mgl). Fixtures moved out (A8) so this feature leaves the campaign unchanged.

## Complexity Tracking

No constitution violations.
