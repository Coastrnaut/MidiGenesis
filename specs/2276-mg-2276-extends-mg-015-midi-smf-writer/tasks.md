# Tasks: MG-2276 SMF writer length report and untouched event streams

**Input**: spec.md, plan.md, data-model.md, contracts/length-report.md in this folder
**Tests**: requested (acceptance tests backlog.r8_003.ac01 and ac02, test-first)

## Phase 1: Setup

- [X] T001 Create RESUME.md in specs/2276-mg-2276-extends-mg-015-midi-smf-writer/RESUME.md (done, next step, commands)

## Phase 2: User Story 1 - length report (P1)

**Goal**: opt-in "length" block in export_report.json. **Independent test**: backlog.r8_003.ac01.

- [X] T002 [US1] Write the test driver tests/core_standalone/mg2276_length_report_check.cpp: planted 8-bar song with notes in bars 2-6 expects arrangedBars 8, arrangedEndTick 15360, soundedStartTick 1920, soundedEndTick 11520, endOfTrackTick 15360, silentLeadTicks 1920, silentTailTicks 3840; option off: no "length" key (planted MG-015 behaviour); no-notes song: sounded values null; notes past the end: overrunTicks > 0; register it as backlog.r8_003.ac01 in tests/core/CMakeLists.txt
- [X] T003 [US1] Add `BundleOptions::lengthReport` (default false), `ExportDropReport::length` (Json, written as "length" only when not null) and `exporter::lengthReport(const Composition&, const midi::SmfFile&)` in include/midigenesis/export/package.h and src/export/package.cpp ("Values that do not exist (no notes) MUST be null")
- [X] T004 [US1] Add `--length-report` to `midigenesis export` (flag table, --out refusal, usage, `export_length:` line) in src/cli/main.cpp

## Phase 3: User Story 2 - untouched streams (P2)

**Goal**: stream comparison of two written SMF files. **Independent test**: backlog.r8_003.ac02.

- [X] T005 [US2] Write the test driver tests/core_standalone/mg2276_stream_diff_check.cpp: one moved note of track 2 lists only stream 2 and the untouched check passes; planted tempo change lists the conductor as untouched change; identical files list nothing; an added track is listed as "added"; register it as backlog.r8_003.ac02 in tests/core/CMakeLists.txt
- [X] T006 [US2] Add include/midigenesis/midi/smf_streams.h and src/midi/smf_streams.cpp: `StreamChange{track, name, change}` with change one of "changed", "added", "removed"; `compareEventStreams`, `untouchedStreamChanges`

## Phase 4: Polish

- [ ] T007 Reconfigure, build mg_core_tests and midigenesis through the build token, run `ctest -R "^backlog\.r8_003\.|^cli\.(r6_export|export)"` and the interface-index/test-honesty governance checks; record results in RESUME.md
- [ ] T008 Remove RESUME.md and commit

## Dependencies

T002 before T003-T004; T005 before T006; US1 and US2 are independent (disjoint files). T007 after both.

## Parallel

T002 and T005 can be written in parallel (different files).

## Strategy

MVP is US1; US2 adds the revision check.
