# Implementation Plan: Versioned event matcher mg.match/1 (identity, edit-2tick, hook-legacy-ppq8)

**Branch**: `feat/mg-3676-match` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3676-mg-3676-match-modes/spec.md`

## Summary

Name every note matcher with a versioned descriptor (mg.match/1) and make the two event modes list leftover ties as
explicit groups, without changing any pair or verdict. The core (Qt-free) gets one matcher module: the descriptor, the
identity and edit-2tick event modes (edit-2tick v1 is today's `pairEvents`, tolerance 2), the ambiguity groups, the
hook-legacy-ppq8 hook survival (a port of the review scripts' hook_survival) and a side-by-side step comparison.
`midigenesis events` gains `pair --match`, `hook` and `compare`. mg.edit.trace/1 and the review tools (coverage
receipts, chart review rows, the acceptance verdict's silent, change-count and hook sections) name their matcher.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3 for the review scripts under scripts/experiments/review (run
with `python -I`).

**Primary Dependencies**: mg_core (midi/note_events, analysis/must_sound, mgl/edit_trace, core/json, core/sha256). No
new dependency.

**Storage**: none; files are read in place. Spec-folder summaries only for the private local runs.

**Testing**: a core check program (`analysis.match_*` cases through mg_core_tests), `cli.events` (Python, extended:
`pair --match`, chord ambiguity, parity with review_evidence.pair_events, `hook` against hook_survival, `compare`), the
existing chart edit-trace, coverage, chart review and acceptance tests (unchanged numbers, matcher named).

**Target Platform**: Windows x64 (record), Linux and macOS (CI).

**Project Type**: library (Qt-free core) plus CLI and review scripts.

**Performance Goals**: comparison over about 1,650 registered steps in minutes on one machine (linear in notes per
track, as today's pairing).

**Constraints**: Qt-free and network-free core; deterministic bytes; std::stable_sort only; version 1 of every mode is
today's behaviour (no pair or verdict changes); no private data committed; ledger untouched.

**Scale/Scope**: 3 modes, 3 CLI subcommands, 1 trace field, 3 review-script call sites.

## Constitution Check

- **I Native toolchains**: C++/CMake only; Python stays in the experiment pipeline (review scripts). PASS.
- **II Local-first, deterministic core**: the matcher and comparison live in mg_core, no Qt, no network, sorted output.
  PASS.
- **III Modular engines**: one new core module; callers opt in to a mode; defaults unchanged. PASS.
- **IV Verified MIDI correctness**: edit-2tick v1 pinned to today's pairs by a parity test; hook mode pinned to the
  review scripts and, locally, to the frozen 8-step run. PASS.
- **V Proportionate verification**: planted dev fixtures plus the local private runs with summaries. PASS.
- **VI Honest quality claims**: ambiguous notes are listed, never counted as unchanged; the comparison reports and
  replaces nothing. PASS.
- **VII Provenance and privacy**: private steps and hook maps read in place, never committed; only counts and hashes
  recorded. PASS.

Re-check after design: no change (PASS).

## Project Structure

### Documentation (this feature)

```text
specs/3676-mg-3676-match-modes/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/match.md
├── checklists/requirements.md
├── local-runs.md           # written at implement: 8-step hook reproduction and registered-step comparison summaries
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/match.h        # mg.match/1 descriptor, modes, matchEvents, groups, hookSurvival
src/midi/match.cpp
include/midigenesis/analysis/match_compare.h   # per-step numbers under two matchers, changed fields
src/analysis/match_compare.cpp
include/midigenesis/analysis/must_sound.h      # silentNew gains an optional matcher (default edit-2tick v1)
src/analysis/must_sound.cpp
src/mgl/edit_trace.cpp                  # trace `matcher`: mg.match/1 edit-2tick (write/replace); mg.edit.pair/1 index (morph)
src/cli/events_cli.cpp                  # pair --match, hook, compare
scripts/experiments/review/review_evidence.py  # MATCH_EDIT and MATCH_HOOK descriptor constants
scripts/experiments/review/accept.py, coverage.py, chart_review.py   # name the matcher in their sections
scripts/experiments/review/tests/events_test.py  # extended
tests/analysis/match_check.cpp, tests/analysis/CMakeLists.txt
docs/cli/README.md                      # events pair/hook/compare, mg.match/1
```

**Structure Decision**: the matcher sits beside `pairEvents` in midi/ (it owns event pairing); the comparison sits in
analysis/ because it calls the silent-key guard. The review scripts keep their Python mirror and only gain names.

## Complexity Tracking

None.
