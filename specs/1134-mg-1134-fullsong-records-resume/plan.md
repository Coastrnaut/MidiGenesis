# Implementation Plan: FS-C fullsong records and resume

**Branch**: `feat/mg-1134-records` | **Date**: 2026-12-11, extended 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1134-mg-1134-fullsong-records-resume/spec.md`

## Summary

Add to the `real_validation fullsong` command (the test tool, `tests/tools/real_validation.cpp`): a settings line as the
first checkpoint line, checked before anything is built on a resume; the aisong `generation` and `final` blocks in
`result.json`; the kept song through the existing `SongKeeper`; the test-only kill hook on fullsong (mock only); and one
QTest program `fsc_records`, one CTest per slot. Built on MG-1127 (mock window scripts, song cap, credit gate, replay by
request hash, its result fields) and MG-1133 (brief, seed, tool turns), both in the tree.

Extension (US5-US9): one Qt-free record module in mg_core (`orchestration/fullsong_records`) holds the shared tool-result
log writer, the lineage builder, the usage row, the records folder with its manifest and the batch summary. The workflow
reports what each window answered (`FullSongReport::windows`, not in its JSON). The test tool feeds these from its request
path and adds the pause file and the `fullsong-summary` command.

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
**Scale/Scope**: about 500 lines in the test tool, 600 in the core module, two test programs, one fixture folder

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains (Windows of record) | Pass: C++/CMake only, no Python. |
| II Local-first, offline, deterministic core | Pass: the core record module has no Qt and no network, and the same inputs give the same bytes; mock slots offline and deterministic; the local slot is loopback and opt-in. |
| III Modular engines, safe optional integrations | Pass: a resume with other settings is refused (no silent cell change); no resend of an uncertain request (MG-1127 FR-007 unchanged). |
| IV Verified MIDI correctness | Pass: the kept `.mid` is re-imported and its note count compared with the final score. |
| V Test-first | Pass: the five slots are written and seen failing before the tool changes. |
| VI Honest, measurable quality | Pass: mock records keep `mock` = true; the local slot is skipped, never passed, without a server. |
| VII Provenance, privacy, licence | Pass: the settings line holds option values and hashes only (no path, key or prompt text); the kept song is the run's own output. Answer text in `records/` stays in the gitignored run folder like the checkpoint; failure text is redacted as before. |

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
include/midigenesis/orchestration/fullsong_records.h   # record types, shared log writer, lineage, usage row, summary
src/orchestration/fullsong_records.cpp
include/midigenesis/orchestration/full_song_workflow.h # FullSongReport::windows (what each window answered)
src/orchestration/full_song_workflow.cpp
src/orchestration/gen_receipts.cpp   # appendReceipt writes through the shared log writer
include/midigenesis/ai/provider.h    # TokenUsage: 1-hour cache writes and service tier, when reported
src/qt/claude.cpp, src/ai/provider/stream.cpp   # read those two values
tests/tools/real_validation.cpp      # settings line, generation/final blocks, keep song, kill hook, records, usage rows,
                                     # pause file, fullsong-summary
tests/tools/fsc_run_child.cpp        # runs one mock fullsong command in a child process (the kill hook ends the process)
tests/core_standalone/fullsong_records_check.cpp  # core.fullsong_records: planted inputs, hand-written expected rows
tests/qt/fs/fsc_records.cpp          # new QTest program, one slot per story (contracts/fullsong-records.md)
tests/qt/CMakeLists.txt              # register fsc_records, the child program and the ctests fullsong.fsc_*
tests/fixtures/mg1134/               # aisong field list (aisong-fields.json) + README
```

**Structure Decision**: the run stays in the existing test tool's fullsong command, with a new test program beside
MG-1127's `fsa_route`; the record builders are core code because MG-1147's receipts are written there. The `Checkpoint` struct gains a settings member and a check function used only by fullsong, so
aisong and bench checkpoints are unchanged (their files have no settings line and are never checked).

## Complexity Tracking

None.
