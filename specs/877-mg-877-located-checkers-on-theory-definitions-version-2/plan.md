# Implementation Plan: Located checkers on theory definitions version 2 (V5-V8, V11, V13)

**Branch**: `feat/mg-752-877-client-runbooks` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Add a definitions-version option (default 1) to the located voice-leading checkers (MG-742) and the cadence checker
(MG-753). Version 2 applies theory-definitions-v2.md V5 (tendency tone = the voice's note sounding at tc - 1), V6
(crossing persistence: two inverted onsets or one beat, evidence `persistence_ticks`), V7 (`sep/1` separation of
polyphonic tracks, pop scope with the melody pair at severity info in a `melody_pair` section), V8 (ornamented
resolution within [tc, tc + 480] through at most one non-chord tone; a tendency tone left inside the ending span), V11
(new rule `vl.dim_to_perfect_fifth`) and V13 (`pre/1` for input the caller declares performed; refused without it).
Version 1 output stays byte-identical. A new core test compares the product checkers with the fixtures-v2 labels and
the reference checkers (already version 2 since MG-875). The cadence part touches files of the frozen seam code map
and waits for an owner-approved seam deviation.

## Technical Context

**Language/Version**: C++20 (MSVC), Qt-free mg_core; Python 3.12 standard library for the reference comparison

**Primary Dependencies**: include/midigenesis/theory/checkers.h (VoiceCheckOptions, checkVoiceLeading),
include/midigenesis/theory/checkers_harmony.h (CadenceOptions, checkCadences*), scripts/experiments/theory_reference/
theory_reference.py (`--definitions 2`, `--performed`), tests/r6/theory/fixtures-v2/ (MG-874)

**Storage**: none (pure functions)

**Testing**: core.r6_theory_voice_checkers, core.r6_theory_cadence_checker (version 1 byte identity),
core.r6_theory_v2_checkers (new: fixtures-v2 labels and reference agreement), governance.r6_theory_reference,
governance.r6_theory_definitions_v2, governance.r6_seam_contract_frozen, core.r6_seam_metrics

**Target Platform**: Windows x64; Qt-free core

**Project Type**: core library feature

**Performance Goals**: fixtures-v2 checked in under 10 s

**Constraints**: version 1 byte identity; no I/O in the checkers; seam code map changes need an owner-approved
deviation (FR-008)

**Scale/Scope**: 6 definition changes, 1 new rule, 12 labelled fixtures, 1 new test

## Constitution Check

- Qt-free core: PASS (src/theory only; configure-time link check and governance.qt_free_core).
- Preserve historical fixture hashes: PASS (version 1 fixtures and results unchanged; version 2 is opt-in).
- Offline default: PASS.
- Frozen contracts: CONDITIONAL. checkers_harmony.cpp/.h are in the seam code map: implement only with an
  owner-approved seam deviation entry (new code hashes, fixture_reports_sha256). Held in this group.
- No AI attribution: PASS.

## Project Structure

```text
include/midigenesis/theory/checkers.h          # VoiceCheckOptions.definitionsVersion, inputKind, preprocessing
src/theory/checkers_voice.cpp                  # V5, V6, V7 sep/1, V8, V11 behind version 2
src/theory/checkers_preprocess.cpp (new)       # pre/1 (shared by voice and cadence checkers)
include/midigenesis/theory/checkers_harmony.h  # CadenceOptions.definitionsVersion   (seam code map)
src/theory/checkers_harmony.cpp                # V8 appoggiatura resolution          (seam code map)
tests/r6/theory/v2/v2_checkers_check.cpp (new) # core.r6_theory_v2_checkers
tests/core/CMakeLists.txt                      # registration
docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md  # 7 rows: pending -> fixed (MG-877)
docs/lab/engineering/rounds/round6/contracts/seam-metrics.md        # deviation entry (owner-approved)
```

## Design decisions

1. `definitionsVersion` (1|2) on VoiceCheckOptions and CadenceOptions, default 1; findings record the matching
   `definitions_sha256` (v2 file 202eeebd...).
2. V7 results on the melody pair go to a separate `melody_pair` list of the report (severity info), never into the
   verdict list.
3. V13: `inputKind` = score (default) | performed; performed without `preprocessing = "pre/1"` returns a validation
   error naming the missing step; with it the report records `preprocessing: "pre/1"` and off-grid residue as
   diagnostics.
4. Reference comparison: the new test runs `python -I theory_reference.py check --definitions 2` per fixture when
   Python is present and compares match keys; a disagreement fails and names both findings. Without Python it still
   checks the product against the fixtures-v2 labels, prints `reference=skipped` and fails (spec edge case; the MG-742
   `oracle=ran` precedent in tests/core/CMakeLists.txt). Registration passes `--python` and `--reference` only when
   find_package(Python3) finds an interpreter, and the PASS_REGULAR_EXPRESSION requires `reference=ran`.
5. Order: voice-checker part first (files outside the seam map), cadence part only after the owner-approved deviation.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Seam deviation for checkers_harmony.cpp | V8 changes the cadence checker | Copying the cadence checker for v2 would fork the measure and still need review |
