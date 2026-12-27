# Implementation Plan: Job timing that keeps queue, provider and write time apart (MG-1326)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1326-mg-1326-privacy-provider-experiment-runner-mg-evidence-operator-pres/spec.md`

## Summary

A small Qt-free timing unit in mg_evidence, `tools/evidence/job_timing.{h,cpp}`: a `JobTimer` that takes marks from an
injectable monotonic clock (`std::function<std::int64_t()>`, default `std::chrono::steady_clock` in milliseconds),
builds one `mg.evidence.job_timing/1` record per job attempt (job, queue, provider span, provider busy, write, other,
calls, source, mock) and a pure `checkTiming(record)` that returns the first refusal reason or none. Three commands:
`job-timing record` (builds one record from a marks file a driver wrote and appends it to `<run>/job-timing.jsonl`),
`job-timing check` (read-only, per-line verdicts) and `job-timing show` (the operator's table). Provider time comes only
from send/answer marks (`measured`) or per-call durations (`audit_duration`, the shape of the audit `latency_ms` field,
include/midigenesis/ai/audit.h, and of the wire-log `result.wall_ms` field, tests/tools/real_validation.cpp:1227-1281);
never from the job total. A test program with an injected clock and planted marks files cover the acceptance.

**Operator boundary**: real timing records come from operator-started runs; presenting them is operator work. No task
starts a provider call or reads a real run folder. Writing marks from the paid-run client is a proposed split (below).

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free, network-free)

**Primary Dependencies**: tools/evidence `cli.h` (Command, Args, Outcome, EvidenceError, kExit*), `files.h` (read and
append helpers), `canonjson.h` (record lines in canonical JSON); mg_core `midigenesis/core/json.h`

**Storage**: `<run dir>/job-timing.jsonl`, append-only, one canonical JSON line per job attempt

**Testing**: new program `mg_evidence_job_timing_test` (tests/evidence/job_timing/test_job_timing.cpp, links
mg_evidence_lib) registered as `backlog.cap_0040.ac01_job_interval_contains_provider` and
`backlog.cap_0040.ac02_provider_source_distinct_when_unavailable`; cmake script
tests/evidence/job_timing/check.cmake over `$<TARGET_FILE:mg_evidence>` registered as
`backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider`

**Target Platform**: Windows x64 of record; Linux/macOS development

**Project Type**: CLI tooling

**Performance Goals**: n/a (one record per job)

**Constraints**: monotonic marks only for durations; no prompt, answer, request id, path or credential in a record;
zero outbound connections in tests (injected clock, planted files, no provider and no mock provider needed)

**Scale/Scope**: ~300 lines (unit + commands), one test program, one test script, CMake rows

**Shared with**: sibling experiment-runner ids MG-1322/1323/1324/1341/1350/1351/1352 append to
tools/evidence/commands.cpp, tools/evidence/CMakeLists.txt and tests/evidence/CMakeLists.txt; this feature owns only
`job_timing.{h,cpp}`, the `job-timing` commands, `tests/evidence/job_timing/` and the cap_0040 test names (append-only
edits to the shared lists). tests/tools/real_validation.cpp is read, never changed here (MG-1350 also reads it).

## Constitution Check

- I Native toolchains: C++/CMake. PASS
- II Offline, deterministic: injected clock makes tests exact; no network; no Qt. PASS
- III Safe integrations: nothing sent; mock calls are labelled `provider_mock` and never presented as real latency. PASS
- V Proportionate verification: one test program, one script, planted fault is a named case. PASS
- VI Honest quality: unknown provider time is `unavailable`, never 0 or the total. PASS
- VII Privacy: records hold marks, counts and durations only. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1326-mg-1326-privacy-provider-experiment-runner-mg-evidence-operator-pres/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/job-timing.md
└── checklists/requirements.md, checklists/timing-honesty.md
```

### Source Code (repository root)

```text
tools/evidence/job_timing.h, job_timing.cpp     # JobTimer (injectable clock), record builder, checkTiming, table
tools/evidence/job_timing_commands.cpp          # job-timing record | check | show
tools/evidence/commands.cpp                     # register jobTimingCommands() (shared list, append only)
tools/evidence/CMakeLists.txt                   # sources into mg_evidence_lib (shared list, append only)
tests/evidence/job_timing/test_job_timing.cpp   # ac01, ac02 with an injected clock
tests/evidence/job_timing/check.cmake           # ac03 planted records over mg_evidence
tests/evidence/CMakeLists.txt                   # program + three tests
tests/r6/end_user_paths/honesty-reasons.json    # entry for mg_evidence_job_timing_test (new driver program)
```

**Structure Decision**: a self-contained unit in mg_evidence; drivers adopt it through the marks file, so no existing
driver changes in this feature.

## Splits

- Paid-run client split (new id needed): tests/tools/real_validation.cpp writes a marks file per song (queue entered at
  plan, started, provider send/answer from its existing `t0`/`ms` around `inner_.send`, written after the song files) and
  calls `job-timing record`. Not planned here: it is the consented paid client and its records are frozen formats.

## Complexity Tracking

None.

## Results

2026-12-24, slot-5 at 9532f1d356 (branch after merging main fc642405e1), Ninja Release: mg_evidence and
mg_evidence_job_timing_test built (rc 0); backlog.cap_0040.ac01/ac02/ac03 Passed (testA2). Plants: provider-copied-removed
1 of 3 red, span-from-queue 3 of 3 red, unavailable-filled-with-job 1 of 3 red; each reverted and rebuilt.
