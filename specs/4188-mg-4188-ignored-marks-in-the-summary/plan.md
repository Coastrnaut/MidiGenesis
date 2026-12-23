# Implementation Plan: A finished song names the marks that had no effect

**Branch**: `feat/mg-4187-4188-chart-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4188-mg-4188-ignored-marks-in-the-summary/spec.md`

## Summary

The factory's post step and rebuild already carry MG-4253's drum-row remarks into post.json, the rebuild event and the
run's song list. MG-4188 adds the chart check's unplayed-control warnings to the same lists, one entry per code per
song with its lines and a count, and a per-code total where the run's songs are listed. A remark never adds a reason.

## Technical Context

**Language/Version**: C++20, CMake, MSVC (Windows primary), Linux and macOS CI
**Primary Dependencies**: mg_core chart check (`checkChart`, `isUnplayedControlCode`); the factory record code in
src/orchestration (Qt-free); the factory CLI; the studio's Song factory panel (Qt, display only)
**Storage**: song folders: post.json, events.jsonl (append only, hash-chained); record.json unchanged
**Testing**: CTest; core tests on made-up charts and mock song folders; a CLI driver on the user's way (planted faults)
**Target Platform**: Windows x64 (runs of record), Linux and macOS (CI)
**Project Type**: desktop app plus CLI, Qt-free core
**Performance Goals**: none beyond today's (one chart check per song, already run by the post step)
**Constraints**: no note or MIDI change; no new field or event in a record without remarks; no provider; no new event kind
**Scale/Scope**: 5 codes; per song at most one entry per code

## Constitution Check

- Qt-free core: the counting lives in src/mgl and src/orchestration (no Qt). PASS.
- Offline default, no provider: tests use mock songs only. PASS.
- Locks, transactions, no silent change: the remark adds no state change and no reason. PASS.
- Preserve fixture hashes: records without remarks get no new field or event (SC-004). PASS.
- Spec Kit workflow and MG id: MG-4188, this folder. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4188-mg-4188-ignored-marks-in-the-summary/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/remarks.md
└── checklists/requirements.md
```

### Source Code (repository root; base round2/factory-2 35f57f9111 merged in first, on feat/mg-4188-factory-marks)

```text
src/mgl/chart_check.cpp            # count per unplayed-control finding (notes or controls), beside filledRows
include/midigenesis/mgl/chart_check.h
src/orchestration/factory_post.cpp     # post.json "remarks": the new entries after filledRowRemarks; no reason
src/orchestration/factory_rebuild.cpp  # rebuild event data "remarks": the new entries as strings
src/orchestration/factory_songs.cpp    # SongEntry: the newest entries and a per-code total for the run
include/midigenesis/orchestration/factory_songs.h, factory_record.h
src/cli/factory_cli.cpp, factory_post_cli.cpp  # "note <code>: ..." lines and the run total
src/gui/factory_panel.cpp              # shows the entries as it shows filledRows (display only)
tests/core_standalone/ (new check), tests/cli/ (new driver), tests/fixtures/factory_marks/ (mock song folders)
```

**Structure Decision**: follow MG-4253's remarks path file for file; no new file kinds. factory_run.cpp is not
touched (research R3); any change there is agreed with agent acd7d6cb6add149d6 first.

## Complexity Tracking

None.
