# Implementation Plan: Experiment atomic bundles, auto-split, generator add/remove and lane replace

**Branch**: `feat/mg-3644-atomic-bundles` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Lane replace first (owner decision 175): a Qt-free C++ `chart-replace` writes the full notes of whole lanes (or of
single scopes) into a parent chart in one atomic operation and checks overlaps on the final state; the offline review
runner gains a pinned `replace` entry kind that runs through it, is scored like other entries and also runs the
independent acceptance. Then: chart-morph strategies may add and remove notes (decision 171), the 512-edit caps become
an ordered split into parts of 512 (one credited step), and an overlap refusal names the bundle edits involved.

## Technical Context

**Language/Version**: C++20 (MSVC, Qt-free `mg_core` part `src/mgl`), Python 3.12 for the experiment scripts
(`scripts/experiments/review`, the named experiment-Python exception).
**Primary Dependencies**: existing chart reader/expander/writer (`chart_writer.cpp`), `midigenesis` CLI.
**Storage**: files only (parent chart, pinned replace file, `--out` written atomically).
**Testing**: CTest CLI script tests (`tests/cli/*.cmake`), Python tests under `scripts/experiments/review/tests`
registered in `tests/cli/CMakeLists.txt`.
**Target Platform**: Windows x64 (record), Linux/macOS dev; no platform-specific code.
**Performance Goals**: no new limit; the plan's existing time budget applies.
**Constraints**: Qt-free core; `std::stable_sort` only; offline; Python thin (logic in C++).
**Scale/Scope**: up to 4096 edits per choice; replace files up to 8 MiB, 16 lanes, 4096 notes per section.

## Constitution Check

- I Native toolchains: C++/CMake/CTest; Python only inside the experiment exception. Pass.
- II Local-first deterministic core: no network, stable ordering, deterministic output. Pass.
- IV Verified MIDI correctness: every write is read back (events per lane, MIDI layout) as today. Pass.
- V/VI Honest verification: refusals name the notes and edits; added/removed notes are reported, never silent. Pass.
- VII Provenance: replace files are pinned by SHA-256; Music's private charts never enter tests. Pass.

## Design

1. **C++ `replaceChart`** (`src/mgl/chart_writer.cpp`, declared in `include/midigenesis/mgl/chart_writer.h`):
   request `mg.chart.replace/1` (contract in `contracts/chart-replace.md`). Steps: verify the parent digest; compile the
   parent; for each lane in `lanes`, sort the notes stably, check bounds, split them by section (a note crossing a
   boundary must equal a parent note crossing it; the parent's crossing notes must all be present), and compare each
   section with the parent's editable rows; unchanged sections are skipped. `scopes` entries give one section's notes
   directly. A final-state same-pitch overlap check per lane runs over the combined final rows before any write and
   names the notes. Then each changed scope is written through the existing `writeChart` on an in-memory text
   (extraction with `boundary_policy: preserve`), so every existing write check (locked notes, readback, MIDI layout)
   still runs. The answer lists each written scope with `added`/`removed`. Nothing is returned on any failure.
2. **CLI** `midigenesis chart-replace REQUEST.json --base PARENT.mgchart [--out NEW.mgchart]`: `--out` written with the
   existing atomic file write only after success.
3. **chart-morph strategy identities** (decision 171): an output note whose identity is out of range or already used
   becomes an added note; an input identity never returned becomes an omission with reason `strategy`.
4. **Python** (thin):
   - `experiment.py`: morph batch entries may be `{"replace": {"path","sha256"}}` (pinned, ≤ 8 MiB, digest checked when
     read); choices hold 1..4096 edits; rows that replaced lanes or changed note counts call `accept.accept` with a
     contract built from the proof's pinned pairs and the plan's `original` (or the parent); `eligible` requires
     "strict pass"; the verdict is stored in `acceptance`.
   - `review_queue.py`: passes `replace` edits through and checks their digest; cap 4096.
   - `chart_review.py`: `evaluate` applies a `replace` edit through `chart-replace` (digest checked again), builds the
     same per-scope change records as other edits, and scores; `groups` allows 4096 and records `parts`; strategy-morph
     readback uses the writer's answer; an overlap reason is mapped to the bundle positions involved.
   - `accept.py`: `attack_count_changed` stays in the record but no longer makes the verdict inconclusive.
5. **Tests**: `tests/cli/chart_replace.cmake` (add, remove, repitch, unchanged-is-identical, crossing refusal, overlap
   refusal by name, stale digest, atomic `--out`); `scripts/experiments/review/tests/atomic_bundles_test.py` (replace
   entry end to end with acceptance attached, >512 split as one row, swap applies, true overlap names edits, failure
   leaves no state, added-notes and removed-notes strategy steps), registered as `cli.experiment_atomic_bundles`.

## Project Structure

```text
specs/3644-mg-3644-experiment-atomic-bundles/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/chart-replace.md, contracts/replace-entry.md
└── checklists/
include/midigenesis/mgl/chart_writer.h      # replaceChart declaration
src/mgl/chart_writer.cpp                    # replaceChart, strategy identities
src/cli/main.cpp                            # chart-replace command
scripts/experiments/review/{experiment,review_queue,chart_review,accept}.py
scripts/experiments/review/tests/atomic_bundles_test.py
tests/cli/chart_replace.cmake, tests/cli/CMakeLists.txt
```

## Complexity Tracking

None. The writer is reused per scope; the new code is the lane split, the final-state check and the CLI entry.
