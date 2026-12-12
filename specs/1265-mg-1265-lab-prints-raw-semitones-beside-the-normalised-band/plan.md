# Implementation Plan: Lab prints raw semitones beside the normalised band

**Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1265-mg-1265-lab-prints-raw-semitones-beside-the-normalised-band`) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1265-mg-1265-lab-prints-raw-semitones-beside-the-normalised-band/spec.md`

## Summary

When a brief is parsed, every target whose metric's registry units are `semitones` gets `rawUnits = "semitones"` and,
when the registry formula contains `min(1, raw / N)`, `rawScale = N`. `runLabCycle` stores each valid candidate's
`MetricValue.raw` in `rawValues` (aligned with `metricValues`). The JSON adds `units`, `rawLow`, `rawHigh` on such
targets and a `raw` array on valid candidates when the cycle has a semitone target; the Markdown target table and
candidate tables append ` (<raw> semitones)`. Raw numbers use `%g`. Committed cycles regenerated once for the group.
`lab_tool raw-semitones ROOT` replays c04 and checks band text, candidate -002's raw 18 beside 0.3000 (rendering a
table with -002 shortlisted) and refuses a planted copy without raw values; CTest `catalog.lab_raw_semitones`.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free)

**Primary Dependencies**: metric registry (`findMetricSpec`: units, formula), `MetricValue.raw`

**Storage**: committed cycle reports regenerated (shared with MG-1261/1262/1272)

**Testing**: CTest `catalog.lab_raw_semitones`; `catalog.discovery_lab`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: lab report change plus test tool command

**Performance Goals**: no extra measurement (raw is already computed)

**Constraints**: ranking uses normalised values unchanged; non-semitone targets render as before

**Scale/Scope**: two target fields, one candidate field, rendering, one tool command, one CTest entry

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 |
| II Deterministic core | PASS | formatting only |
| V Test-first evidence | PASS | planted raw-free report refused |
| VI Honest claims | PASS | raw values are measured; the scale comes from the registry formula, not guessed; AC's 0.375 corrected openly |

## Project Structure

```text
include/midigenesis/generators/discovery_lab.h   # LabTarget.rawUnits/rawScale; LabCandidate.rawValues
src/generators/discovery_lab.cpp                 # parse, record, JSON, Markdown
tests/tools/lab_tool.cpp                         # raw-semitones command
tests/catalog/CMakeLists.txt                     # catalog.lab_raw_semitones
```

**Structure Decision**: everything in the lab; the registry is read, never changed.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/raw-semitones.md](contracts/raw-semitones.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
