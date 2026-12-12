# Implementation Plan: FS-A fullsong safe spend path

**Branch**: `feat/mg-1127-1133-gen` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1127-mg-1127-fullsong-safe-spend-path/spec.md`

## Summary

`real_validation fullsong` gets the safety the paid study needs, all inside the test tool (no product change):

1. **Mock window scripts (FR-001)**: the scripted `MockAdapter` learns five fullsong scripts. A window request is
   recognised by its user turn (`task` = the window key); the answer is the native engine's patch for that window
   (`orch::windowPatch` on the offline reference) wrapped as an `mg.role.result/1` document, so it always passes ingestion.
   `window_repair` answers non-JSON to the first attempt; `window_tools` / `window_loop` call the first offered tool once /
   always; `window_uncertain` returns a timeout failure (not before sending) to the run's second adapter request.
2. **Strict options (FR-002, FR-006)**: one `fullsongOptions(a)` parse at the top of `cmdFullSong` with
   `strictRange`/`strictYesNo`; `--windows` checked against the reference form's keys; `--rich-tools yes` with
   `plan_only` refused; `key-file` removed from the fullsong option row (`real.unknown_option`); a Claude mock non-dry run
   needs `--key-ring-ledger`. Every later `a.num(...)` read in the fullsong path uses the parsed values (same defaults).
3. **Real-input W (FR-003)**: the dry run builds each provider window's first request exactly as the run does (system text
   `windowSystemText` + suffix, user turn `orch::windowRequestText(w)`, and in T the offered tool definitions: the
   critique tools of the skeleton, plus the rich tools or the GEN set) and takes `ai::estimateInputTokensUpperBound + 400`
   as the cell's first input. Requests per cell keep the existing rule with the T factor = the loop's iteration bound.
4. **Song cap and credit gate (FR-004, FR-005, FR-009)**: `WireState` gains `songCapMicros` (optional),
   `chargedMicrosThisRun` and `creditGate` (fullsong ring runs only). The wire guard refuses with `real.song_cap` when
   charged + in-flight + worst > cap, and with `budget.credit_gate` when the ring's spent + reserved (this request's
   reservation included) exceeds 800 USD; both halt the run with a halt reason. The start checks (song cap required on a
   Claude ring run that is not a dry run, song cap within the share's room, conflicts with local/offline) run before the
   workspace, checkpoint and chain. The dry run adds a `credit_gate` caps row and refuses when the ring's used amount plus
   W exceeds 800 USD. `result.json` gains `mock`, `song_cap_usd`, `charged_usd`, `credit_gate_usd`, `stop_reason`.
5. **Resume and defaults identity (FR-007, FR-008)**: no change to `ReplayProvider`; tests prove both variants replay and
   never resend. A golden fixture captured on the build before this feature (request-hash digest and final song hash of
   default mock runs) proves defaults identity.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows x64 of record; GCC/Clang/Apple Clang through the existing presets)

**Primary Dependencies**: `mg_real_validation` (Qt test tool library), `mg_orchestration` (`windowRequestText`,
`windowPatch`, `studyWindows`, `offlineReference`), `mg_ai` (`estimateInputTokensUpperBound`, key-ring ledger). No new
dependency.

**Storage**: unchanged files (wire log, spend file, key-ring ledger, checkpoint, `result.json`, `dry-run.json`).

**Testing**: CTest; new Qt test programs in `tests/qt/fs/` (`fsa_mock_route`, `fsa_dry_run_w`, `fsa_song_cap`,
`fsa_strict_options`, `fsa_resume_identity`), registered like `tests/qt/gen/` (mg_qt_tests runner, offscreen,
RUN_SERIAL, timeout 300); regression: `test_real_validation_authz`, `_budget`, `_leaks`, `gen.*`.

**Target Platform**: Windows x64 of record; Linux/macOS compile and pass CI.

**Project Type**: CLI test tool over the Qt-free core.

**Performance Goals**: none claimed; mock tests use 2-window selections.

**Constraints**: no `mg_core` change; no provider, key file or transport in any test; bench, aisong, production and resume
keep their behaviour (the credit gate and song cap are set only by fullsong); with no new option the fullsong requests
and song are byte-identical (FR-008).

**Scale/Scope**: about 400-600 lines in `real_validation.cpp`, 5 test programs, 1 fixture folder.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains (Windows of record) | Pass: C++/CMake only; no Python. |
| II Local-first, offline, deterministic core | Pass: no core change; tests are offline and deterministic (scripted mock). |
| III Modular engines, safe optional integrations | Pass: tighter spend limits; no silent fallback, no resend (FR-007). |
| IV Verified MIDI correctness | Pass: mock answers are the native engine's own windows; ingestion unchanged. |
| V Test-first | Pass: tests written first; the defaults-identity golden is captured before any code change. |
| VI Honest, measurable quality | Pass: mock results labelled mock (`mock` field, existing note). |
| VII Provenance, privacy, licence | Pass: no key material, no transcript in records (MG-1080 unchanged). |

No violation; Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/1127-mg-1127-fullsong-safe-spend-path/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/fullsong-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/real_validation.cpp      # fullsong options, dry run W, wire guard song cap / credit gate, mock scripts
tests/tools/real_validation.h        # test hooks (none new expected beyond existing recordRequests / transportSpy)
tests/qt/fs/fsa_*.cpp                # new tests
tests/qt/CMakeLists.txt              # register tests/qt/fs/
tests/fixtures/mg1127/               # defaults-identity golden + README
```

**Structure Decision**: everything lives in the existing test tool and its tests; `full_song_workflow` already exposes
the request builder pieces W needs, so it is not changed.

## Complexity Tracking

None.
