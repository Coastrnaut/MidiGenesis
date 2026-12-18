# Implementation Plan: MG-3681 product regression suite

**Branch**: `feat/mg-3681-regressions` | **Spec**: [spec.md](spec.md) | **Cases**: [contracts/cases.md](contracts/cases.md)

## Summary

The plan has four parts:

- A case table that maps every acceptance case to its guard.
- Five new `regress.*` ctests (tier_gate, not windows_only):
  - one CMake script, tests/cli/regressions.cmake, with a CASE argument for the CLI cases;
  - one C++ check, tests/core/test_regressions.cpp, for the term set.
- A labels check over the guarded list.
- The joined-reply fix in factory post.

## Technical Context

- C++20 and CMake.
- The term-set case links mg_core (chart headroom).
- The CLI cases run the midigenesis executable on funk-002 and planted files.
- No Qt in the core.
- No provider and no network.

## Constitution Check

| Principle | Status |
|---|---|
| Qt-free core | Only tests and one product fix in src/orchestration (mg_core). Pass |
| Offline | No provider is called; the runner record is planted. Pass |
| No copied music | Dev fixture funk-002 and planted files only. Pass |
| Spec Kit | Full workflow. Pass |

## Design

1. `regress.join_first_pass`. Write a planted `record.json` (mg.factory.attempt/1, `turns` 2, `joined` resolved)
   beside a reply in folder J, and post J/reply.txt with `--kind first`. `first_pass` must be false and
   `joined_reply` true. Posting the same reply from a folder without the record gives `first_pass` true. The fix
   reads only `<reply dir>/record.json` with that exact schema.
2. `regress.credit_only`. Export funk-002 with `--credit A` and with `--credit B`; the two MIDI sha256 values must
   differ. A binding made from A must refuse B with `binding.midi_mismatch` and accept A.
3. `regress.short_evidence`. Cut a bound coverage receipt to half its bytes: it must be refused with
   `binding.receipt_mismatch`, and an empty file likewise.
4. `regress.term_set`. funk-002 read as CHART 3 (so a take may be emptied): the BASS transposed and the BASS emptied
   both give `terms_equal_O` pass with empty missing and extra lists and the same lead; the SAX lead emptied is refused
   with `chart.analysis.lead`. (Planting a fail branch from a chart edit is not possible: the term set is fixed per
   dialect and weights.)
5. `regress.labels`. Read `ctest -N --show-only=json-v1` of the build. Every name in tests/cli/regress_cases.txt must
   exist and carry none of full, tier_extended, history or windows_only.

## Files

- src/orchestration/factory_post.cpp (fix)
- tests/cli/regressions.cmake
- tests/cli/regress_cases.txt
- tests/cli/CMakeLists.txt
- tests/core/test_regressions.cpp
- tests/core/CMakeLists.txt
- specs/3657-mg-3657-factory-post/amendments/001.md

## Phase 0/1 artifacts (backfilled 2026-12-18)

[research.md](research.md), [data-model.md](data-model.md), [contracts/cases.md](contracts/cases.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
