# Implementation Plan: Located checkers on theory definitions version 2 (MG-877)

**Branch**: `feat/mg-877-890-checkers-v2` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/877-mg-877-located-checkers-on-theory-definitions-version-2/spec.md`

## Summary

The MG-742 voice-leading checker gains a definitions-version option (default 1, byte-identical). Version 2 adds V5 (the
note sounding at tc - 1), V8 (ornamented resolutions), V6 (persistence of one beat), V11 (`vl.dim_to_perfect_fifth`),
V7 (`sep/1` separation of overlapping voices and the pop severities) and V13 (`pre/1` for declared performed input,
refusal without it, diagnostics for notes still off the grid). Two shared preprocessing helpers (`sep/1`, `pre/1`) live
in a new header so MG-890 can reuse `sep/1`. The cadence side of V13 is a new entry point in a new file that wraps the
unchanged MG-753 checker (the frozen seam code map is not touched). A new test `core.r6_theory_v2_checkers` checks the
version 2 fixtures against their labels and against the reference (black box), the V13 refusals and diagnostics, and
version 1 identity. The seven MG-877 disposition rows become fixed.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core only (theory); no Qt, no network, no I/O in the checkers

**Storage**: N/A

**Testing**: CTest `core.r6_theory_v2_checkers` (new), plus unchanged `core.r6_theory_voice_checkers`,
`core.r6_theory_cadence_checker`, `governance.r6_theory_reference`, `governance.r6_theory_definitions_v2`,
`governance.r6_seam_contract_frozen`

**Target Platform**: Windows x64 (agent Ninja Release preset)

**Project Type**: library (Qt-free core)

**Performance Goals**: O(voices^2 x onsets) as version 1; `sep/1` O(n^2) per overlapping voice (fixtures and songs small)

**Constraints**: version 1 bytes unchanged; seam code map files byte-identical; independence rule B5 (no reference path
named in product or test sources)

**Scale/Scope**: checkers.h / checkers_voice.cpp (extended), new theory/preprocess_v2.{h,cpp}, new
theory/checkers_cadence_v2.{h,cpp}, one new test program, the MG-725 dispositions table

## Constitution Check

- I Native Windows toolchain: MSVC + CMake only. PASS.
- II Local-first, offline, deterministic core: pure functions in mg_core. PASS.
- III Modular engines: no engine change; the held-out guard (seam M1) is untouched (no engine or CLI source changes). PASS.
- IV Verified MIDI correctness: tick arithmetic only, fixtures plant every rule. PASS.
- V Test-first, evidence-backed: labels plus an independent reference as oracle. PASS.
- VI Honest measurable quality: version and preprocessing recorded in every report; diagnostics kept apart. PASS.
- VII Provenance: dispositions table cites file and test. PASS.

Post-design re-check: unchanged, PASS.

## Seam contract check (lead instruction)

Files hashed by `tests/r6/seams/seam_contract_frozen.cmake` `_code_files`: metric_seam.cpp, seam_metrics.h,
metric_families.h, metric_interval.cpp, metric_pitch.cpp, checkers_harmony.cpp, checkers_harmony.h, key_estimate.cpp,
key_estimate.h. This feature edits none of them: the cadence V13 entry point is a new file that includes
checkers_harmony.h and calls `checkCadences` with the MG-885 guard. No CLI, generator or MGL source changes, so the
held-out pattern counts do not move. No seam deviation is needed; MG-877 continues past analyze.

## Project Structure

### Documentation (this feature)

```text
specs/877-mg-877-located-checkers-on-theory-definitions-version-2/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/voice-checker-v2-api.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/theory/checkers.h          # options, report fields, v2 sha, voiceRuleIdsV2
include/midigenesis/theory/preprocess_v2.h     # new: sep/1 and pre/1 on voice note lists
include/midigenesis/theory/checkers_cadence_v2.h  # new: cadence entry point for definitions version 2
src/theory/checkers_voice.cpp                  # version 2 branches of the rules
src/theory/preprocess_v2.cpp                   # new
src/theory/checkers_cadence_v2.cpp             # new
tests/r6/theory/v2/v2_checkers_check.cpp       # new test program
tests/core/CMakeLists.txt                      # core.r6_theory_v2_checkers
docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md  # seven rows fixed
```

**Structure Decision**: extend the existing Qt-free theory module; new files for the shared preprocessing and the
cadence version 2 entry so the frozen seam files stay byte-identical.

## Complexity Tracking

None.
