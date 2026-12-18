# Implementation Plan: Per-metric explanations (MG-3623, F16)

**Branch**: `speckit/f-scoring` (code on main: 56aaa3513, ef3a590f7) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3623-mg-3623-mgchart-per-metric-explanations/spec.md`

## Summary

Explain every comparison between two score reports term by term. The product side (`midigenesis suggest --json`)
adds four explanation fields (melody sources, unknown reasons, measured counts, unknown chart terms). The review side
(experiment Python, `scripts/experiments/review/`) builds an `mg.term.explanation/1` record from two reports, with
refusals for lost or gained known terms, ties, the weakest local change, shared sources, velocity units and paired
onset shifts, and renders it as plain lines. The feature was implemented before this plan; the plan records the built design.

## Technical Context

**Language/Version**: C++20 (MSVC, CLI module `src/cli`); Python 3 for the experiment review scripts (owner's named experiment exception)

**Primary Dependencies**: mg_core analysis (`analysis::melodySource`, metric results); no new dependencies

**Storage**: None; explanations are in-memory records returned to the caller (callers may write them to run folders)

**Testing**: CTest `cli.term_explanation` (Python `-I -B` script with synthetic reports, synthetic SMF and one public fixture run through the real `midigenesis` binary)

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: CLI plus experiment-review library

**Performance Goals**: One explanation per comparison in well under a second (linear in term count and note count)

**Constraints**: Offline; reads only inputs handed to it; never changes scores, thresholds or eligibility; mg_core stays Qt-free

**Scale/Scope**: About 20 weighted terms per side; songs of a few thousand notes

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | Pass | C++ change in `src/cli` built by the CMake presets; Python only in the experiment exception folder |
| II Offline, deterministic core | Pass | No network; mg_core untouched apart from existing analysis calls; deterministic output |
| III Modular engines | Pass | Explanation fields live in a separate CLI unit (`suggest_explain.cpp`); review code stays in scripts/experiments |
| IV Verified MIDI correctness | Pass | Onset pairing reads synthetic SMF in the test; unpaired counts are reported, not guessed |
| V Proportionate verification | Pass | One focused CTest plus the product gate |
| VI Honest quality | Pass | Audio stated as not measured; shared terms stated as one source; no quality claims |
| VII Privacy | Pass | Tests use synthetic data and the public `funk-002` fixture; private replays stay outside the repo |

Post-design re-check: unchanged, all pass. No complexity tracking needed.

## Project Structure

### Documentation (this feature)

```text
specs/3623-mg-3623-mgchart-per-metric-explanations/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/term-explanation.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/suggest_explain.h, src/cli/suggest_explain.cpp   # addTermExplanations: midi.melody, midi.unknown, midi.explanations, chart.unknown
src/cli/suggest.cpp                                      # one call line after scoring
src/CMakeLists.txt                                       # adds suggest_explain.cpp to the CLI sources
scripts/experiments/review/review_evidence.py            # term_explanations (mg.term.explanation/1), onset_shifts
scripts/experiments/review/review_summary.py             # explanation_lines
scripts/experiments/review/tests/term_explanation_test.py
tests/cli/CMakeLists.txt                                 # CTest cli.term_explanation
```

**Structure Decision**: Product fields belong to the CLI module that owns `suggest`; comparison logic belongs to the
experiment review library, which already owns the review evidence of both scores.

## Complexity Tracking

None.
