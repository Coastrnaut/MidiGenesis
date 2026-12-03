# Implementation Plan: MG-616 Example corpus repair

**Branch**: `feat/mg-616-corpus-repair` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/616-mg-616-example-corpus-repair/spec.md`

## Summary

Repair the nine five-minute MGL corpus songs in `tests/fixtures/mgl/corpus/songs/` so that every song passes the hard
gate (default configuration, as `midigenesis analyze` reports it) and every role LEAD track spans at most 24
semitones, with no two-pitch trills or multi-octave sweeps left in a lead section. Repairs edit only plan lines for
REGISTER, ENGINE (existing engines) and engine parameters; themes, form, harmony and durations stay. A new QtTest slot
in the existing corpus suite (`test_mgl_corpus`, a QtTest program in the Release suite; the Qt-free core build keeps proving the corpus through the `cli.mgl_corpus_*` tests) compiles every manifest plan, runs
`analysis::hardGate` and checks every LEAD track's span, naming song and track on failure; a second slot pins the
unchanged pre-repair pop copy (`tests/fixtures/round5/pre-repair/`) to its original fingerprint for MG-620. The corpus
manifest pins are updated, and the evidence lists old hash, new hash and reason per changed song, plus before/after
gate, lead span, stepwise ratio, interval entropy and strong-beat chord-tone share measured by
`.autonomy/evidence/MG-616/measure.py` (lab definitions from `docs/lab/songs/fit.py` and `docs/lab/songs2/melody.py`).

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX) for the test; MGL 1 for the plans; Python 3 (stdlib) for evidence only

**Primary Dependencies**: existing `mg_core` (mgl parser/compiler, analysis::hardGate, midi SMF writer), QtTest harness
used by `test_mgl_corpus` (a Qt test program in the `mg_qt_tests` runner, built only when Qt is enabled; the Qt-free
core build proves the corpus through the `cli.mgl_corpus_*` tests instead)

**Storage**: repository fixture files (`corpus.json` pins, `.mgl` plans, `pre_repair.json`)

**Testing**: `ctest -R "mgl_corpus|mgl_robustness|mgl_schema|cli.mgl_corpus"` in the Release preset (runs the new
`test_mgl_corpus` cases) and the core-release preset (runs only the Qt-free `cli.mgl_corpus_*` and robustness tests)

**Target Platform**: Windows x64 (local and `windows-ci`)

**Project Type**: test fixtures plus one test (no product code)

**Performance Goals**: corpus suite stays within a few seconds (nine songs compiled twice more)

**Constraints**: no engine/grammar/gate/metric code change (MG-615, MG-618, MG-619, MG-621 run in parallel); offline;
no copied songs or artist imitation; plans stay canonical (formatter round trip) and warning-free

**Scale/Scope**: 9 songs (21 plans with exercises) checked; songs changed only where they fail a rule

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets; no new toolchain |
| II Offline deterministic core | Pass: core unchanged; the corpus compiles in the Qt-free core build (`cli.mgl_corpus_*`); determinism re-asserted |
| III Modular engines / optional integrations | Pass: only existing engines chosen in plans |
| IV MIDI correctness | Pass: every repaired song still round-trips through the SMF reader; pins re-recorded |
| V Test-first evidence | Pass: new gate/range test written first; red-phase log over the unrepaired corpus saved under `.autonomy/evidence/MG-616/` |
| VI Honest quality | Pass: metrics reported as guards; no listening claimed; the 24-semitone bound is a lab rule |
| VII Provenance | Pass: plans stay original MIT material; originality guards keep running |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/616-mg-616-example-corpus-repair/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/corpus-gate-test.md
└── checklists/requirements.md, checklists/corpus-repair.md
```

### Source Code (repository root)

```text
tests/fixtures/mgl/corpus/songs/*.mgl         # repaired plans (REGISTER/ENGINE/params lines only)
tests/fixtures/mgl/corpus/corpus.json         # midi_sha256 pins of changed songs
tests/fixtures/round5/pre-repair/             # unchanged pop copy + pre_repair.json (pin, text hash, source commit)
tests/unit/test_mgl_corpus.cpp                # + everySongPassesGateAndLeadsStayInTwoOctaves, preRepairPopCopyIsPinned
.autonomy/evidence/MG-616/                    # red log, measure.py, before/after JSON, hash table, test logs
```

Other pins checked: `tests/CMakeLists.txt` CLI corpus tests compile `jazz_late_set.mgl` and compare two runs (no
hash, unaffected); `docs/benchmarks/perf-baseline-v1.json` times compiling `jazz_late_set.mgl` (timing, no hash;
noted as a limitation, not re-measured).

## Complexity Tracking

None.
