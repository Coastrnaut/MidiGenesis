# Implementation Plan: DAW qualification evidence, generated support table and claim check

**Branch**: `specs/r8-next` (spec folder `specs/1091-mg-1091-daw-qualification-support-claims`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1091-mg-1091-daw-qualification-support-claims/spec.md`

## Summary

Track small `mg.daw.summary/1` files per host run (R1); add `mg_repo_check daw-support` to generate the guide table,
check table equality, the plain-word claim rule, the export version 3 gate and summary hashes (R2); repoint
`governance.daw_reaper_reports` to the tracked summaries (R3); write the Ableton manual checklist (R4); and change the
pack's checklist text to name the export version, the compiled-in qualified hosts and the open-folder handoff (R5).
Host runs are owner/operator steps after the paid window.

## Technical Context

**Language/Version**: C++20 (`tools/repo_check`, `src/export` text only), CMake 3.28 tests, Markdown

**Primary Dependencies**: MG-1088 (report schema 2, exact comparator), MG-1089 (pack placement), MG-1090 (scripted edit roundtrip), MG-1020 (scripts in `tools/daw/`)

**Storage**: `tests/daw/evidence/*.json`; guide `docs/lab/reference/guides/daw-compatibility.md`; `tools/daw/ableton/CHECKLIST.md`

**Testing**: `governance.daw_support`, `governance.daw_support_selftest`, `governance.daw_reaper_reports`; export tests for the checklist text

**Target Platform**: Windows x64 host of record (REAPER 7.x, Ableton Live 12 manual); checks run on all CI platforms

**Project Type**: governance check plus product text change

**Performance Goals**: check under 5 s

**Constraints**: exported MIDI bytes unchanged; no agent host run, install, purchase or download; no run in quiet windows; S10 and S16 write order; F23 owns UI

**Scale/Scope**: 5 hosts x export versions 1-3; one compiled-in list; one guide table

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| IV Verified MIDI correctness | PASS | claims tied to exact-comparator summaries |
| VI Honest claims | PASS | untested support rejected by the claim check |
| VII Provenance | PASS | raw bundles named by sha256; profile paths redacted |
| Offline default | PASS | no network; host runs local |

## Project Structure

```text
specs/1091-mg-1091-daw-qualification-support-claims/ (plan, research, data-model, quickstart, contracts/daw-support.md, tasks)
tools/repo_check/checks/daw_support.cpp      (new)
tests/daw/evidence/                           (summaries)
tests/daw/fixtures/support/                   (planted)
tests/repo_check/batches/r6-280.cmake         (data path only)
docs/lab/reference/guides/daw-compatibility.md (generated table region)
tools/daw/ableton/CHECKLIST.md                (manual steps)
src/export/production_midi.cpp                (checklist text and qualified-host list only)
```

**Structure Decision**: one new check beside `daw_reports.cpp`; summaries in `tests/daw/evidence/` so a clean clone
has data.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/daw-support.md](contracts/daw-support.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
