# Implementation Plan: GEN adapter c, G5 replay, G6 complete mock F16, G7 receipts

**Branch**: `round8/specs-w1147` (spec folder `specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete`) | **Date**:
2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete/spec.md`

## Summary

MG-1147 closes the GEN adapter (steer §6 slices G5-G7) on top of MG-1145 (census, caps) and MG-1146 (read-only
snapshot, refusals). It adds three things, all mock-only and behind the GEN route so runs without it stay byte-identical:

1. **G5 replay, no output cache.** A Qt-free replay function re-runs one logged GEN tool call from its receipt (tool,
   arguments, seed, snapshot revision hash, handler digest) against the snapshot stored with the run and compares the
   output sha256. GEN tool dispatch keeps no output cache of any scope (FR-002); a test seam lets the test plant a
   shared cache and proves the replay check fails on it. Census replay (FR-004) reruns MG-1145's census twice in one
   process and compares bytes.
2. **G6 complete mock F16.** A scripted GEN mock for the T arm on the F16 form (4 tracks, 32 bars, 16 eight-bar
   windows; b19 §2.3) answers each window inside N = 3 provider calls per attempt (one tool call, its result used, an
   answer; the MG-1101 final turn counted inside N). A completeness verdict reports `complete 16/16` or
   `incomplete k/16` with the failed windows named; the test treats anything under 16 as a fail. The worst-case
   serialized request (all offered tool definitions) is measured and checked against the run's input ceiling (FR-007).
3. **G7 receipts.** Every GEN tool call, delivered or refused, writes one receipt row into MG-1134's tool-result log
   through MG-1134's writer (no second log). Receipt count per window equals the `result.json` tool-call count.

Two CTest names carry the acceptance: `gen.replay_no_cache` (US1, census replay included) and `gen.mock_f16_complete`
(US2 and US3, receipts included).

### Requirement coverage

| Test | Covers |
|---|---|
| `gen.replay_no_cache` | FR-001, FR-002, FR-003, FR-004 (census replay), FR-012, SC-001, SC-004 |
| `gen.mock_f16_complete` | FR-005, FR-006, FR-007, FR-008, FR-009, FR-011, FR-013, SC-002, SC-003 |
| guard cases of both tests (planted quiet-window state and bin-root path at both entry points); the guard itself is MG-1145's | FR-010 |
| existing fullsong, tool-loop and toolsafety suites unchanged | SC-005 |

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux; Apple Clang on macOS)

**Primary Dependencies**: mg_core (`orchestration`, `ai` units: `full_song_workflow`, tool loop, `ScriptedModelProvider`,
transport spy); MG-1145 GEN census/caps seam; MG-1146 snapshot and refusal seam; MG-1134 tool-result log writer and
retention rule; MG-1133 F16 brief/form; MG-1101 final turn without tools. No Qt in the new library code.

**Storage**: run folder files only: the MG-1134 tool-result log (receipt rows appended), the per-run snapshot store
`gen-snapshots/<revision sha256>.json` (content-addressed inputs, not outputs), `result.json` (existing per-window
tool-call counts, GEN verdict fields added only on the GEN route).

**Testing**: CTest `gen.replay_no_cache`, `gen.mock_f16_complete` (new, Qt-free `tests/core_standalone`), plus the
existing fullsong, tool-loop and toolsafety suites unchanged (SC-005).

**Target Platform**: Windows x64 (runs of record), Linux x64, macOS arm64 (development).

**Project Type**: native C++ library + CLI test tool (`real_validation`).

**Performance Goals**: mock F16 run and full replay of its receipts under 30 s on the dev machine (16 windows,
about 48 scripted calls).

**Constraints**: Qt-free core; mock adapter and transport spy only (0 real sends, no key file read); no output cache;
runs without the GEN route byte-identical; no run during a quiet window; never read or write the frozen bin-root or the
reserve-build binaries; replay and census never build a provider.

**Scale/Scope**: about 4-5 h (one feature; within the S1 batch group).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|-----------|--------|
| I Native toolchains (CMake presets, Windows of record, Linux/macOS dev) | PASS: new sources in existing targets, no new tool |
| II Qt-free deterministic core (replay, verdict and receipt code in mg_core; seeded tool randomness) | PASS |
| III Safe integrations (mock adapter only, spy 0, no key file, no fallback, no resend) | PASS |
| IV MIDI correctness (no change to MIDI output; mock windows produce notes through the existing ingest path) | PASS |
| V Test-first evidence (two named CTest tests with planted negatives; fail without the feature) | PASS |
| VI Honest claims (mock results labelled mock; never counted as model evidence) | PASS |
| VII Privacy (receipts hold hashes and MG-1134-retained bytes, no secrets; redaction unchanged) | PASS |

Post-design re-check (after Phase 1): PASS. No violations; Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete/
├── plan.md              # this file
├── research.md          # Phase 0 decisions
├── data-model.md        # receipt row, replay record, F16 verdict, snapshot store
├── quickstart.md        # validation guide
├── contracts/
│   ├── gen-receipt-row.md       # receipt row fields written into the MG-1134 log
│   ├── gen-replay-cli.md        # real_validation gen-replay
│   └── mock-f16-verdict.md      # fullsong GEN mock verdict fields and exit codes
└── tasks.md             # /speckit-tasks output
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/gen_replay.h      # replay one receipt; replay a run; census replay compare
src/orchestration/gen_replay.cpp
include/midigenesis/orchestration/gen_receipts.h    # receipt row builder; writes through the MG-1134 log writer
src/orchestration/gen_receipts.cpp
include/midigenesis/orchestration/gen_f16_mock.h    # scripted GEN mock replies for the F16 T arm; completeness verdict
src/orchestration/gen_f16_mock.cpp
src/orchestration/full_song_workflow.cpp            # GEN route only: receipt hook per tool call, snapshot store, verdict
tests/tools/real_validation.cpp                     # fullsong --mock-script gen_f16 | gen_f16_fail_window; gen-replay subcommand
tests/core_standalone/gen_replay_check.cpp          # gen.replay_no_cache
tests/core_standalone/gen_mock_f16_check.cpp        # gen.mock_f16_complete
tests/core/CMakeLists.txt                           # registers both tests (labels gen; RUN_SERIAL not needed: temp dirs)
tests/fixtures/mg1147/                              # two disjoint fixture sets (A, B) of snapshots + arguments + seeds
```

**Structure Decision**: The replay, receipt and verdict logic lives in the Qt-free orchestration unit beside
`full_song_workflow` so both the CLI and the core tests use one implementation; the CLI wrappers stay thin. MG-1145 and
MG-1146 own the GEN tool set, caps, census, snapshot and refusal codes; this plan calls their seams and adds no second
copy. If their final type names differ from the names assumed here, the tasks follow theirs (divergence note in
research.md R7).

## Phase 0 and Phase 1 outputs

- research.md: R1-R8 decisions.
- data-model.md: Receipt row, Replay record, Snapshot store entry, F16 verdict, Mock script.
- contracts/: three contracts above.
- quickstart.md: build-free review steps plus the commands the implement step runs.

## Complexity Tracking

None.
