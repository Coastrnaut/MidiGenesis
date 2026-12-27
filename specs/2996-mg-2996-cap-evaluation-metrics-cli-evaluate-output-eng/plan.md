# Implementation Plan: MG-2996 Evaluation output: marked repeats and loop-filled length

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2996-mg-2996-cap-evaluation-metrics-cli-evaluate-output-eng/spec.md`

## Summary

Extend the MG-1264 lead repetition analysis with an optional trace: per note, the written root event of the chart
pattern it came from, read from the MG-3677 export occurrence sidecar. With a trace, bar copies made of the same written
events are counted as marked and do not feed the `melody.looping` run, and each lead gets a loop-filled check. Without a
trace nothing changes. **Metric-level discounting (CHART repetition metrics) needs a research or owner ruling and is not
planned.**

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `analysis` (lead_repetition), `mgl` (occurrences: `positionNotes`, sidecar rows), mg_studio_cli (`src/cli/studio/studio_album_export.cpp`) | **Storage**: none

**Testing**: CTest cmake -P driver (pattern of `tests/cli/studio_analyze_reports.cmake`) plus an mg_core check program for the planted cases

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library + studio CLI

**Performance Goals**: trace join linear in notes; analyze --all on a 200-bar song adds under 50 ms

**Constraints**: without `--trace` the analyze output is byte-identical (cli.studio_analyze_reports and every analyze golden); no metric, registry, composite or CHART change; Qt-free core; offline

**Scale/Scope**: about 3 h; split proposed below

## Constitution Check

II PASS (deterministic join, refusal on mismatch, never guessed); V PASS (planted cases); VI PASS (advisory findings labelled as descriptions); offline PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/lead_repetition.h` | add `struct NoteOrigin { std::string event; }` keyed by (track index, note index); `LeadRepetitionReport leadRepetition(const Composition& c, const std::map<std::pair<int,std::size_t>, std::string>& rootEvents)` (overload; the existing one-argument function unchanged); `LeadRepetition` gains `int markedBarCopies = 0; bool loopFilled = false; int distinctBars = 0; bool traced = false;` |
| `src/analysis/lead_repetition.cpp` | marked copy: a bar equal to an earlier bar (the bar before for the looping run, any earlier bar for loop filling) whose notes' root events equal that bar's pairwise; marked copies end a looping run instead of extending it; distinct bars = bars not exactly equal (MG-1264 bar key) to any earlier unmarked bar; loop-filled when `bars >= 16 && distinctBars * 2 < bars`; finding `melody.loop_filled` (advisory, after `melody.looping`); JSON writes the new fields only when `traced` |
| `src/mgl/occurrences.cpp` / `include/midigenesis/mgl/occurrences.h` | `Result<std::map<std::string,std::string>> rootEventsByMidiId(const Json& sidecar)`: `occurrence` key text up to `@` (written and derived keys), untraced rows give "" ; refusal `occurrences.schema` |
| `src/cli/studio/studio_album_export.cpp` (analyze, lines 640-666 and the catalog at 1432) | `--trace FILE`: read the sidecar, refuse `studio.usage.trace` unless `--all`, unless `midi_sha256` equals the input SMF's sha256, or unless every input note matches one row (`positionNotes` of the input bytes -> midi_id -> (lane, onset, pitch) -> Composition note); then call the overload |
| `tests/cli/studio_analyze_trace.cmake` (new) | builds two chart songs with `chart` compile and export sidecars (pattern A written x4 as passes; the same riff written out 4 times) and the loop/developed pair; checks findings and counts; same input without `--trace` equals the committed behaviour |
| `tests/core_standalone/lead_repetition_trace_check.cpp` (new), registered in `tests/core/CMakeLists.txt` beside `lead_repetition_check` | planted: marked copies counted toward looping; developed variant flagged; loop-filled not flagged; each rejected |
| `tests/cli/CMakeLists.txt` after line 1972 | `backlog.mg_2996.ac01_marked_repeat_not_penalised`, `backlog.mg_2996.ac03_loop_filled_flagged` (cmake -P), `backlog.mg_2996.ac01_planted` (check program) |
| `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md`, `tests/cli/studio/parity/parity-map.json` (if the option needs a parity row), interface index | regenerated for the new option |

## Proposed split (feature over about 3 h)

- **MG-2996a** (AC-1/AC-2): trace join, marked copies, `--trace`.
- **MG-2996b** (AC-3): loop-filled flag on top of 2996a.
- **Needs research or owner ruling** (not planned): discounting marked repeats in CHART-read repetition metrics.

## Complexity Tracking

None.
