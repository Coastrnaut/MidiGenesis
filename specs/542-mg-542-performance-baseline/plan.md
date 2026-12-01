# Implementation Plan: MG-542 Performance baseline

**Branch**: `worktree-agent-a2e7e24cc65b3bdef` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/542-mg-542-performance-baseline/spec.md`

## Summary

A measurement tool `studio_baseline` (tests/tools, Qt Widgets, links mg_gui) times six studio journeys - paint, edit,
save, open, generate, playback - each in its own child process (peak memory per journey), and writes a JSON report
(`mg.studio.baseline.v1`) with machine/build metadata, CPU load before/after, nearest-rank p50/p95, max, mean, peak
working set / private bytes and an output hash per journey. A Python checker validates reports (fields, consistency,
Release-only baseline) with negative fixtures. Two native Release runs on this host are recorded as the baseline.
No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 (checker, `-I`)

**Primary Dependencies**: Qt 6 Widgets (existing mg_gui: `StudioDocument`, `LayeredRollWidget`, `LayeredRollEditor`),
mg_core (`roll::stressSong`, `gen::composeSong`, `audio::renderRegion`, `ws::contentHash`), Windows psapi
(`GetProcessMemoryInfo`), kernel32 (`GetSystemTimes`, `GlobalMemoryStatusEx`)

**Storage**: SQLite workspace through the existing `StudioDocument::attachWorkspace` in a `QTemporaryDir`; JSON reports

**Testing**: CTest: `perf.studio_baseline_smoke` (tool, 1 warm-up / 3 repetitions, then checker `--smoke`),
`perf.studio_baseline_checker` (checker accepts a valid fixture and rejects four negative fixtures),
`perf.studio_baseline_record` (checker `--baseline` on the recorded evidence reports)

**Target Platform**: Windows 11 x64, Release build; offscreen or windows platform plugin

**Project Type**: desktop application; measurement tool (not shipped)

**Performance Goals**: none asserted (baseline only); design targets of AutoCreator section 7 are reported against in
MG-544/MG-545

**Constraints**: offline, no providers, no external synthesizer; children run sequentially (process limit); temp files
removed; no personal paths in reports

**Scale/Scope**: 7-track 160-bar song with 7,000 notes (MG-430 generator, seed 542); full preset song request (progressive_trance, seed 542); 1 s
audio region

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake/Qt 6; no new dependency |
| II Local-first, offline, deterministic core | Pass: no network; core untouched; fixed seeds; output hashes per repetition |
| III Modular engines, optional integrations | Pass: built-in renderer only; FluidSynth not used |
| IV Verified MIDI correctness | N/A (no MIDI change) |
| V Test-first evidence | Pass: checker and negative fixtures before the tool; red-phase log |
| VI Honest measurable quality | Pass: host/load recorded; loaded host labelled; Debug refused as baseline; no target claimed |
| VII Provenance/privacy | Pass: reports carry no user/path/key; sources S750, S751 registered |
| Studio 2.0 durability | Pass: edits go through StudioDocument and the workspace commit path; no direct DB writes |

## Design

- **Parent** `studio_baseline baseline --out FILE --revision SHA [--reps N --warmup W] [--journeys a,b]`: samples CPU
  load (1 s) and metadata, spawns `studio_baseline run <journey> <warmup> <reps>` sequentially with `QProcess`
  (inherits environment; 600 s timeout per child), parses one `RESULT {json}` line per child, samples load again,
  writes the report atomically (temp + rename), exits 1 when any journey failed, 3 when `--out` exists.
- **Child** `run`: builds the fixture, runs warm-ups, times repetitions with `steady_clock`, reads
  `PROCESS_MEMORY_COUNTERS_EX` (PeakWorkingSetSize, PrivateUsage peak via PeakPagefileUsage), prints `RESULT`.
- Journeys (all on the GUI thread of the child, which is what the studio does):
  - `paint`: `LayeredRollWidget` 1200x600 showing the song via `LayeredRollEditor`; time `widget.render(&image)`
    (runs `paintEvent`); hash = SHA-256 of the image bytes.
  - `edit`: time `doc.apply("velocity", set velocity of a fixed note to 99)` plus `view.render` (visible feedback);
    untimed undo afterwards; hash = content hash of the song JSON after the edit.
  - `save`: untimed edit, time `doc.flushAutosave()` (durable commit), untimed undo + flush; hash = song JSON after save.
  - `open`: workspace prepared once (untimed); time constructing a `StudioDocument` and `attachWorkspace(dir)` until
    `comp()` holds the head; hash = song JSON.
  - `generate`: `gen::composeSong` of a full song from the progressive_trance preset (preset form, seed 542); hash = song JSON.
  - `playback`: `audio::renderRegion(song, 44.1 kHz, frames [10 s, 11 s))`; hash = SHA-256 of the float bytes.
- Statistic: nearest-rank percentile p = sorted[ceil(p*n)-1] (same as MG-289/MG-430 `summarize`).
- Load: `GetSystemTimes` deltas over 1 s: load = 1 - idle/(kernel+user).
- Metadata: CPU brand (cpuid), logical processors, physical memory (GlobalMemoryStatusEx), `QSysInfo::prettyProductName`
  + kernel version, `_MSC_FULL_VER`, `qVersion()`, build config from a compile definition `MG_BUILD_CONFIG=$<CONFIG>`,
  platform plugin name, revision argument, UTC timestamp.

## Project Structure

### Documentation (this feature)

```text
specs/542-mg-542-performance-baseline/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/baseline-report.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/studio_baseline.cpp        # parent + child journeys (new)
tests/performance.cmake                # MG-542..: tool target and perf.* tests (new, included from tests/CMakeLists.txt)
scripts/perf_baseline_check.py         # report checker (new)
tests/fixtures/perf/                   # valid + negative report fixtures (new)
docs/round3/research/performance-baseline.md
.autonomy/evidence/MG-542/             # red-phase, two reports, comparison, verification
```

**Structure Decision**: a test tool like `profile_tool`/`roll_render_bench`; nothing enters the shipped application.

## Complexity Tracking

None.
