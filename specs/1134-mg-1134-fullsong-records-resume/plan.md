# Implementation Plan: FS-C fullsong records and resume

**Branch**: `feat/mg-1079a3-1134-s2b` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1134-mg-1134-fullsong-records-resume/spec.md`

## Summary

Add to the `real_validation fullsong` command (the test tool, `tests/tools/real_validation.cpp`): a settings line as the
first checkpoint line, checked before anything is built on a resume; the aisong `generation` and `final` blocks in
`result.json`; the kept song through the existing `SongKeeper`; the test-only kill hook on fullsong (mock only); and one
QTest program `fsc_records` with five CTest slots. Built on MG-1127 (mock window scripts, song cap, credit gate, replay by
request hash, its result fields); implementation starts only after MG-1127 is reported done, on a branch that contains it.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS CI)
**Primary Dependencies**: Qt 6 Core/Test (the test tool already links them), `mg_core` (song keeper's SMF writer)
**Storage**: JSONL checkpoint file, `result.json`, songs folder with `index.csv` (all existing formats, extended)
**Testing**: CTest + QTest (`mg_qt_tests fsc_records <slot>`), mock adapters (MG-1127 scripts), temporary folders
**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (CI)
**Project Type**: test tool + tests (no product binary changes)
**Performance Goals**: each mock slot under 60 s; the local slot bounded by a 900 s CTest timeout
**Constraints**: no paid send, no key file read, no transport to a non-loopback host; aisong and bench paths unchanged;
Qt-free core untouched
**Scale/Scope**: about 250 lines in the test tool, one test program of about 400 lines, one fixture folder

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains (Windows of record) | Pass: C++/CMake only, no Python. |
| II Local-first, offline, deterministic core | Pass: no core change; mock slots offline and deterministic; the local slot is loopback and opt-in. |
| III Modular engines, safe optional integrations | Pass: a resume with other settings is refused (no silent cell change); no resend of an uncertain request (MG-1127 FR-007 unchanged). |
| IV Verified MIDI correctness | Pass: the kept `.mid` is re-imported and its note count compared with the final score. |
| V Test-first | Pass: the five slots are written and seen failing before the tool changes. |
| VI Honest, measurable quality | Pass: mock records keep `mock` = true; the local slot is skipped, never passed, without a server. |
| VII Provenance, privacy, licence | Pass: the settings line holds option values and hashes only (no path, key or prompt text); the kept song is the run's own output. |

No violation; Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/1134-mg-1134-fullsong-records-resume/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/fullsong-records.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/real_validation.cpp      # settings line (write/check), generation/final blocks, keep song, kill hook on fullsong
tests/qt/fs/fsc_records.cpp          # new QTest program, slots: resume, result_fields, kept_song, qualify_mock, qualify_local
tests/qt/CMakeLists.txt              # register fsc_records and five ctests fullsong.fsc_*
tests/fixtures/mg1134/               # aisong field list (aisong-fields.json) + README
```

**Structure Decision**: everything stays in the existing test tool's fullsong command and a new test program beside
MG-1127's `fsa_route`. The `Checkpoint` struct gains a settings member and a check function used only by fullsong, so
aisong and bench checkpoints are unchanged (their files have no settings line and are never checked).

## Complexity Tracking

None.
