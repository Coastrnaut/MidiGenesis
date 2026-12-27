# Implementation Plan: One rejected job does not end a whole campaign

**Branch**: `fix/campaign-export-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4180-mg-4180-rejected-job-keeps-campaign/spec.md`

## Summary

In `execute` (src/evolution/campaign.cpp) a guard-rejected job becomes a recorded entry instead of a stop: its
`jobs/<id>/result.json` gets status `rejected`, the guard block and the codes; the checkpoint lists it (so a resume skips
it); the loop goes on. The report gains `jobsRejected` and `rejected`; `midigenesis campaign` prints one line per
rejected job and exits 6 when any is rejected. Write faults and the "no candidate" case keep their stop.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (evolution, analysis, midi); the command in src/cli/main.cpp

**Storage**: campaign folder files (campaign.json, checkpoint.json, jobs/<id>/result.json, campaign_report.json)

**Testing**: CTest: a CMake script test on the command line (`cli.mg4180.rejected_job`), the MG-671 core check updated

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library plus command line

**Performance Goals**: none new (a rejected job costs what it cost before)

**Constraints**: checkpoints and reports of campaigns without a rejected job stay byte-identical (new fields only when a
job is rejected); old checkpoints load as before

**Scale/Scope**: one source file, the command's summary and exit code, one new test, one changed expectation

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Offline, deterministic core: no new connection; the campaign stays deterministic (same jobs, same order). Pass.
- III. Modular engines: no engine change. Pass.
- IV. MIDI correctness: no MIDI change; done jobs write the same songs. Pass.
- V. Proportionate verification: one command-line test with planted faults, the MG-671 check updated. Pass.
- VI. Honest quality: a rejected job is named, never repaired or replaced by a fallback song. Pass.
- VII. Provenance: the guard block of the rejected job is kept in its result file. Pass.

Re-checked after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4180-mg-4180-rejected-job-keeps-campaign/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/campaign-command.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/evolution/campaign.h   # JobResult status/codes, CampaignReport jobsRejected
src/evolution/campaign.cpp                 # execute: record and go on; JSON only when rejected; loadCheckpoint
src/cli/main.cpp                           # cmdCampaign: rejected lines, exit 6
tests/fixtures/campaign_rejected_job.json  # three jobs, the second with recurrence ceiling 0
tests/cli/mg4180_rejected_job.cmake        # the command-line test
tests/cli/CMakeLists.txt                   # registration
tests/core_standalone/r6_campaign_guards_check.cpp  # the zero-ceiling case now reports the rejection
```

**Structure Decision**: the change stays in the plain campaign; the staged campaign already goes on after a rejection.
