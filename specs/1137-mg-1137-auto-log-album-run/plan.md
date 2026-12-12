# Implementation Plan: studio auto log addresses an album run

**Branch**: `feat/mg-1108-1137-studio` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`studio auto log` gains `--album-run N`: the handler takes exactly one of `run` and `album_run`, resolves the album
session on `auto-album/run-N` (same session lookup as `sessionOfRun`, with the album prefix), and returns the same
record list and chain check with `album_run: true`; the trace flags are refused with it. `AlbumRun` gains `run` (the
album run number), written by `toJson` and so carried by the CLI result and the `album_stop` record. The catalog
schemas document both. One new CLI test `cli.r6_auto_log_album_run` covers A1-A7.

## Technical Context

**Language/Version**: C++20 (MSVC/CMake). **Primary Dependencies**: mg_core (composer album loop, orchestration
decision log); mg_studio_cli (studio_auto.cpp). **Storage**: workspace event store (read only here).
**Testing**: cmake -P CLI test against midigenesis_ws; existing auto suites. **Target Platform**: Windows x64 record,
Linux/macOS dev. **Project Type**: library + CLI. **Performance Goals**: n/a (one log read).
**Constraints**: read only, offline, Qt-free core, song route byte-identical. **Scale/Scope**: one command, one result
member.

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | PASS |
| II Local-first, offline, deterministic core | PASS: no network; `run` is a deterministic number |
| III Modular engines | PASS: reuses the session lookup and the decision log reader |
| IV MIDI correctness | N/A |
| V Test-first evidence | PASS: CLI test written before the handler change |
| VI Honest claims | PASS |
| VII Provenance/privacy | PASS |
| Studio 2.0 rules | PASS: read only; no promotion; no new mutable state |

## Project Structure

```text
specs/1137-mg-1137-auto-log-album-run/ plan.md research.md data-model.md quickstart.md contracts/auto-log-album-run.md tasks.md
include/midigenesis/composer/autonomous_album.h   # AlbumRun::run
src/composer/autonomous_album.cpp                  # run = runNo; toJson "run"
src/cli/studio/studio_auto.cpp                     # album selector in cmdAutoLog, schemas, registry row
tests/r6/autonomy/album/auto_log_album_run_cli.cmake  # new: A1-A7
tests/cli/CMakeLists.txt                           # register cli.r6_auto_log_album_run
tests/r6/autonomy/album/auto_album_loop_check.cpp  # core: result run == 1 (shared with MG-1111)
```

**Structure Decision**: existing folders; MG-1111 and MG-1137 touch the same two source files on one branch, applied
in order (MG-1111 first).

## Complexity Tracking

None.
