# Implementation Plan: Provider outage decision and pre-dispatch pacing check (MG-1351)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1351-mg-1351-privacy-provider-experiment-runner-mg-evidence-system-intera/spec.md`

## Summary

Three read-only commands in the evidence tool:

- `mg_evidence provider-outage --wire FILE [--wire FILE ...] [--status-feed FILE] [--json]` reads a lane's paid-run
  wire logs in run order (dispatch lines `{event:"dispatch", provider, input_upper_estimate, utc, ...}` and result lines
  `{event:"result", ok, failure_kind, failed_before_sending, utc, ...}`, tests/tools/real_validation.cpp:1208..1290)
  and an optional saved status feed (`mg.evidence.status_feed/1`), and answers outage or not (research R2, R3).
- `mg_evidence pacing wait --now UTC --input-tokens N [--requests-remaining N --tokens-remaining N --reset UTC] [--json]`
  returns the wait in milliseconds (research R4).
- `mg_evidence pacing check --wire FILE [--json]` checks that every dispatch after a "not enough" answer is at or after
  that answer's refill time, or reports `not_recorded` (research R5).

The paid-run client, its records and the provider layer are not changed. Recording the rate-limit values is a split.

**Operator boundary**: paid lanes and saving the status feed are owner- or operator-run work; no agent task runs a lane,
reads MidiGenesis-out or fetches a status page. Tests use planted wire logs and feeds only.

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free, network-free)

**Primary Dependencies**: tools/evidence `cli.h` (Command, Args, EvidenceError, kExit*), `files.h` (`readBytes`,
`pathFromUtf8`), `refusals.h` (`refusedPath`), `canonjson.h`; mg_core `midigenesis/core/json.h`; `<chrono>` calendar
types for UTC parsing (no Qt date classes)

**Storage**: none (read-only)

**Testing**: `backlog.cap_0065.ac01_decide_provider_outage_script` (tests/evidence/provider_outage/outage.cmake,
PASS_REGULAR_EXPRESSION "provider outage: OK") and `backlog.cap_0065.ac02_pre_dispatch_pacing_driver_waits_on_`
(tests/evidence/provider_outage/pacing.cmake, "pacing: OK"), both cmake -P scripts over `$<TARGET_FILE:mg_evidence>`
registered in tests/evidence/CMakeLists.txt

**Target Platform**: Windows x64 of record; Linux/macOS development builds

**Project Type**: CLI tooling (research evidence tool)

**Performance Goals**: a lane of 50 wire logs answered well inside the test TIMEOUT (300 s)

**Constraints**: reads only named files; no program start, environment, credential or network; reports hold times,
counts, positions, codes and incident ids only; zero outbound connections in tests

**Scale/Scope**: two source files (~200 and ~180 lines), two test scripts, append-only list edits

**Shared with**: sibling experiment-runner ids MG-1322/1323/1324/1326/1341/1350/1352 add commands to
tools/evidence/commands.cpp and commands.h, sources to tools/evidence/CMakeLists.txt and tests to
tests/evidence/CMakeLists.txt (append-only lines). This feature owns `tools/evidence/provider_outage.{h,cpp}` (the
outage rule: `outage::decide`, `outage::readFeed`), `tools/evidence/pacing.cpp`, the `provider-outage` and `pacing`
commands, the `mg.evidence.status_feed/1` file shape and `tests/evidence/provider_outage/`. MG-1323 (operator view of
the status feed and failures) calls `outage::decide` and `outage::readFeed` through provider_outage.h instead of
defining its own rule. MG-1352 reads the same wire logs for its own refusal classes and shares no function name here.

## Constitution Check

- I Native toolchains: C++/CMake, no new language. PASS
- II Local-first, offline, deterministic: no network, no program start, no clock read (`--now` is required for `pacing
  wait`); mg_evidence links no Qt or network library (`governance.r7_evidence_no_qt`). PASS
- III Safe optional integrations: the commands only answer; they never pause, switch keys, resend or contact anything.
  A 429 never counts as an outage, matching "A 429 rate limit never switches keys" (CLAUDE.md, paid key switching). PASS
- V Proportionate verification: two planted-file scripts covering every acceptance scenario and both planted faults. PASS
- VI Honest claims: `not_recorded` is never a pass; mock records labelled mock. PASS
- VII Privacy: reports hold no prompt, response, request id, key label, account or path. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1351-mg-1351-privacy-provider-experiment-runner-mg-evidence-system-intera/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/provider-outage.md, contracts/pacing.md
└── checklists/requirements.md, checklists/outage-pacing.md
```

### Source Code (repository root)

```text
tools/evidence/provider_outage.h     # outage::Failure, Incident, Verdict; readWire(), readFeed(), decide()
tools/evidence/provider_outage.cpp   # providerOutageCommand(); UTC parse; the rule of research R2/R3
tools/evidence/pacing.cpp            # pacingWaitCommand(), pacingCheckCommand(); research R4/R5
tools/evidence/commands.h, commands.cpp, CMakeLists.txt   # shared lists, append only
tests/evidence/provider_outage/outage.cmake               # AC-1 cases
tests/evidence/provider_outage/pacing.cmake               # AC-2 cases
tests/evidence/CMakeLists.txt                             # the two backlog.cap_0065 tests
```

**Structure Decision**: two small files in the evidence tool. New CLI names: `mg_evidence provider-outage`,
`mg_evidence pacing wait`, `mg_evidence pacing check`; new schema literals `mg.evidence.status_feed/1`,
`mg.evidence.provider_outage/1`, `mg.evidence.pacing/1`. The interface index lists no mg_evidence commands or
`mg.evidence.*` schemas today, so it needs no regeneration; the build agent re-runs its check (0 defects).

## Splits

- **Proposed split (new id needed): record rate-limit values and pace in the paid client.** The Claude adapter in
  src/ai/provider reads the provider's rate-limit response headers into the answer; tests/tools/real_validation.cpp's
  wire guard writes `ratelimit_requests_remaining`, `ratelimit_tokens_remaining` and `ratelimit_reset_utc` on each
  result line and, before each dispatch, waits as `mg_evidence pacing wait` advises (same rule, data-model.md), writing
  a `pace` line with the wait. Until it lands, `pacing check` reports `not_recorded` on real records.

## Complexity Tracking

None.
