# Implementation Plan: MG-3044 Lead-line lookup states in the metrics batch

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The lead lookup of `scoreBatchEntry` (src/analysis/metrics_batch.cpp:145-163) records a state on the row: `BatchRow::leadState` = "" (no lead asked), "mapped", "no_match", "invalid" or "not_looked_up" (io or parse error before the lookup). A new `leadLookup(song, value, &why)` returns the state and the track; `melodyTrackByName`/`melodyTrackByIndex` keep their signatures and messages. A failed lead row's status becomes "error: melody-track: <state>: <existing reason>". `studio metrics batch` (src/cli/studio/studio_metrics_batch.cpp:105-140) counts states into `lead_states` when a lead map was given (an ok row with an empty lead column is "missing"); the catalogue's result schema (line 159) gets `lead_states` as an optional object. Values, columns and ok rows are unchanged.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core metrics batch (`BatchRow`, `scoreBatchEntry`, `scoreBatch`, `leadTrackIndex`, `melodyTrackByName`, `melodyTrackByIndex`); studio metrics batch command and its catalogue record
**Storage**: the `--out` TSV only (unchanged columns)
**Testing**: existing `core.metrics_batch_units` (tests/cli/studio/metrics_batch/metrics_batch_check.cpp, registered tests/core/CMakeLists.txt:1919-1923) gains cases; existing `cli.metrics_batch` (metrics_batch_cli.cmake, tests/cli/CMakeLists.txt:1552-1556) gains the summary check
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core plus studio CLI
**Performance Goals**: no change (the lookup already runs once per song)
**Constraints**: ok rows and their values byte-identical; summary without a lead map byte-identical; prefix "error: melody-track: " kept (metrics_batch_check.cpp:209,219 check it)
**Scale/Scope**: header field, one function, three status strings, summary block, schema line, tests

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: same inputs, same states; row order unchanged. PASS
- III Qt-free core: the state is decided in mg_core. PASS
- IV MIDI correctness: no change to how songs are read. PASS
- V proportionate verification: five-song run plus two planted merges. PASS
- VI honest claims: diagnostic counts only. PASS
- VII provenance: test songs are made-up fixtures already in tests/cli/studio/metrics_batch. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3044-mg-3044-cap-evaluation-metrics-metric-status-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lead-states.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/metrics_batch.h        EDIT BatchRow::leadState; LeadLookup{state, track}; leadLookup(song, value, why)
src/analysis/metrics_batch.cpp                      EDIT leadLookup; scoreBatchEntry uses it (lines 157-163); failedRow keeps leadState
src/cli/studio/studio_metrics_batch.cpp             EDIT count states after scoreBatch (line ~106) when lead_lane_from is given; lead_states in the summary; schema line 159
tests/cli/studio/metrics_batch/metrics_batch_check.cpp  EDIT cases lead_states and lead_states_planted
tests/cli/studio/metrics_batch/metrics_batch_cli.cmake  EDIT B4: lead_states counts with the map; none without
tests/core/CMakeLists.txt                           EDIT register core.metrics_batch_lead_states (pattern 1919-1923)
```

Code read for this plan:
- `src/analysis/metrics_batch.cpp:80-110`: `melodyTrackByName` (ambiguous name; else one message for absent, empty and unpitched), `leadTrackIndex`, `melodyTrackByIndex` (one message for every failure).
- `src/analysis/metrics_batch.cpp:145-163`: `scoreBatchEntry`: io, parse, then lead lookup, failure "error: melody-track: " + why.
- `src/analysis/metrics_batch.cpp:197-201`: `scoreBatch` passes the mapped value or "".
- `src/analysis/metrics_batch.cpp:128-142`: `parseLeadMap` refuses bad, unknown and duplicate lines before scoring.
- `src/cli/studio/studio_metrics_batch.cpp:75-82,105-140,155-165`: map read; summary fields; result schema.
- `src/analysis/range_profile.cpp:357-372`: the reader of batch tables keeps rows with row_status "ok" only.
- `tests/cli/studio/metrics_batch/metrics_batch_cli.cmake:71,88,96`: the existing map (one NO_SUCH_TRACK line) and expected counts; the failed row is matched by its "error: melody-track" prefix.

**Structure Decision**: state decided in core, counted in the command.

## Complexity Tracking

None.
