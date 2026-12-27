# Implementation Plan: Parallel fifths and unresolved leading tones are reported only where they are

**Branch**: `spec/mg-4190-4191` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4190-mg-4190-voice-findings-crossed-and-repeated/spec.md`

## Summary

The metric reading (`theory::checkVoiceLeadingMetric`, src/analysis/metric_voice_findings.cpp) keeps every place the
version-1 formulas count, but sorts each into the findings or a new list of counted places. A parallel rank pair whose
parts crossed and that is not parallel by part, and a leading tone followed by the same pitch, go to the counted places
with a mark. Observations, metric values (src/analysis/metric_voice.cpp, untouched) and the reading of songs without
these cases stay byte-for-byte the same. Readers that iterate the findings report only real ones without their own
change; the report JSON gains a `counted` array only when it is non-empty; the theory check's text output already prints the result
document, so it shows the counted places without a code change.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), as the rest of mg_core
**Primary Dependencies**: none new; mg_core only (Qt-free)
**Storage**: none (the reading is computed on demand; readings written into check outputs and goldens only)
**Testing**: core checks (MG_TEST_MAIN in tests/r6/theory/voice and tests/core_standalone), the studio theory check
through `midigenesis_ws studio theory check` (tests/r6/theory/cli/*.cmake), goldens in tests/r6/theory/cli/goldens
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: desktop studio with Qt-free core and command line
**Performance Goals**: the reading stays linear in sonorities and line notes (one extra look-up per counted pair)
**Constraints**: no metric value, observation count, metric registry row or definitions hash changes; Qt-free core
**Scale/Scope**: two loops of one source file, one struct field, one JSON writer, the check's text output, tests

## Constitution Check

- I Native toolchains: no change. PASS.
- II Local-first, deterministic core: the reading stays deterministic; mg_core links nothing new. PASS.
- III Modular engines: change stays in analysis/theory; readers unchanged. PASS.
- IV Verified MIDI correctness: not touched. PASS.
- V Proportionate verification: focused tests on the person's way plus the existing consistency check (findings plus
  counted places over observations equal each raw value). PASS.
- VI Honest quality: the findings stop naming faults that are not there; the values stay as recorded. PASS.
- VII Provenance: synthetic test songs only. PASS.

Post-design re-check: unchanged, PASS.

## Readers and stored readings (FR-008)

| Reader | Change for it |
|---|---|
| src/cli/studio/studio_theory.cpp:286 (theory check, `metric.voice.*` rules) | fewer findings on songs with crossings or repeated leading tones; rule outcome follows the findings; JSON and text gain `counted` when non-empty (FR-010); counted places follow the `--rules` selection as findings do |
| src/workspace/merge_conflicts.cpp:304 (`voiceFindings`, merge's parallel_fifths/parallel_octaves) | no longer lists crossed parts as parallel; no code change |
| src/analysis/voice_details.cpp:119 (`leadingToneUse`) | counts only reported unresolved leading tones; a repeated leading tone no longer counts in `applies`; no code change |
| tests/r6/theory/voice/voice_consistency_check.cpp | invariant becomes (findings + counted) / observations == raw; the values in tests/r6/theory/voice/voice_metrics_baseline.json stay unchanged (SC-003 is measured against it) |
| tests/r6/theory/cli/theory_cli_oracle.cpp:63 | calls the reading itself; unchanged |
| tests/r6/theory/cli/goldens/main-01, main-03, main-06 `.check.json` | regenerated only if their songs have crossings or repeated leading tones; any changed golden is listed in the commit with the finding that moved (research R4) |
| tests/r6/theory/voice/voice_details_check.cpp, tests/workspace/semantic_merge/semantic_merge_check.cpp | run unchanged; a changed expectation is a listed consequence, not a silent edit |
| metric values (src/analysis/metric_voice.cpp `computeVoiceMetrics`) | not touched (FR-001) |

## Project Structure

### Documentation (this feature)

```text
specs/4190-mg-4190-voice-findings-crossed-and-repeated/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/metric-report.md
├── checklists/
└── tasks.md   (/speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/theory/checkers.h        MetricReport gains `counted` (CountedPlace list)
src/analysis/metric_voice_findings.cpp       sort counted instances into findings or counted places
src/theory/checkers_voice.cpp                reportToJson writes `counted` only when non-empty
tests/r6/theory/voice/                       new check of the four cases; consistency invariant updated
tests/r6/theory/cli/                         theory check on the person's way (song files) for AC-1..AC-3
```

**Structure Decision**: one source file of the reading, its struct and writer, one reader's text line, tests.

## Complexity Tracking

None.
