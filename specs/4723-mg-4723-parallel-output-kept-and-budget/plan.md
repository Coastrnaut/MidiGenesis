# Implementation Plan: Every paid parallel-role answer is kept, and budgets count the worst case

**Branch**: `feat/mg-4670-4708-lostwork` (MG-4723) | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4723-mg-4723-parallel-output-kept-and-budget/spec.md`.

## Summary

Carried over from MG-4708's plan (2026-12-24) when the lead moved FR-001..FR-006 here (2026-12-25); the code is
already on this branch. MG-4708's tool-turn part (its FR-007) is not part of this plan.


In `runParallelBatch` the `merged_draft` branch stores the result as a candidate like the other conflicts, regardless of
`storeJobCandidates`. The two product callers carry the candidate id into their reports. A shared helper
`worstCaseOutputTokens(req, fingerprint)` (model maximum when known, else 128000) feeds both `SharedBudgetProvider` and
`PersistentBudgetProvider::reservationFor`. `SharedBudget::Ticket` remembers its output limit; `settle` takes input and
output separately, charges both uncapped (MG-373 FR-007) and records the output above the limit as `overreportedTokens`
beside the charge (lead decision 2026-12-25). `SharedBudgetProvider` gets the model maximum through a new optional
constructor argument `fingerprintMax`.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_core (Qt-free): `src/orchestration/parallel_roles.cpp`,
`include/midigenesis/orchestration/parallel_roles.h`, `src/orchestration/full_song_workflow.cpp`,
`src/orchestration/concurrent_realisation.cpp`, `src/workspace/provider_budget.cpp`, `include/midigenesis/ai/model_parameters.h`

**Storage**: existing candidate store (MG-363); report JSON gains `overreported_tokens`.

**Testing**: CTest. `core.parallel_roles_standalone` (`tests/core_standalone/parallel_roles_check.cpp`,
`tests/workspace/CMakeLists.txt:290-294`), `core.full_song_standalone` (`tests/workspace/CMakeLists.txt:327`), a new case
for the workspace budget reservation in the provider-budget tests (named in tasks).

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: Qt-free core library

**Performance Goals**: one extra candidate write per `merged_draft` job.

**Constraints**: Qt-free; deterministic reports for any worker count (MG-373 FR-010); golden-state changes named.

**Scale/Scope**: 6 source files, 3 test files.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| II Deterministic Qt-free core | single writer, plan order unchanged | pass |
| V Proportionate verification | one plant per FR with a named red test | pass |
| VI Honest quality | reported usage charged in full; overreport shown beside it; no paid answer discarded | pass |
| Offline/budget rules (reserve worst case before send) | no-limit requests reserve the worst case | pass |
| Studio 2.0 (persist every validated output before display) | conflicts kept before the report | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001**: `parallel_roles.cpp:528`: store when `!with.empty() || !staleWith.empty() || options.storeJobCandidates`
  stays for the early conflicts; in the `merged_draft` branch (`:549-556`), when no candidate was stored yet, call
  `storeIngestedCandidate` (same arguments as `:529-530`) before pushing the job report; a store error fails the batch.
- **FR-002**: full_song_workflow (`:874-878`) and concurrent_realisation (`:221-226, :246-251`) copy
  `jr.candidateRecordHash` into their window and track records and print it in their reports.
- **FR-003**: new `ai::worstCaseOutputTokens(const StructuredRequest&, std::optional<std::int64_t> modelMax)` in
  `model_parameters.h` (constant `kWorstCaseOutputTokens = 128000`); `SharedBudgetProvider` gains a constructor argument
  `std::optional<std::int64_t> fingerprintMax = std::nullopt` (after `inputEstimate`, so existing calls compile
  unchanged); `send` (`parallel_roles.cpp:235`) reserves `inputEstimate_ + worstCaseOutputTokens(req, fingerprintMax_)`.
- **FR-004**: `Ticket` gains `outputLimit`; `settle(ticket, actualInput, actualOutput)` charges `input + output`
  uncapped (to the usage and, with role shares on, to the job's share) and adds `max(0, output - outputLimit)` to
  `SharedBudgetUsage::overreportedTokens`; unreported usage charges the whole reservation and adds nothing. The provider
  passes the parts it already sums at `:245-247`. The batch report JSON writes `overreported_tokens`.
- **FR-005**: `provider_budget.cpp:815` uses `worstCaseOutputTokens(req, ...)`; the cost (`:827`) is estimated from a
  copy of the request whose `maxTokens` is set to that worst case; the model maximum comes from a new optional
  `fingerprintMax` constructor argument of `PersistentBudgetProvider` (after `prices`, default nullopt → 128000).
- **FR-006**: no product change expected (`full_song_workflow.cpp:752` and `concurrent_realisation.cpp:81` already set
  limits; `options.maxOutputTokens < 1` is refused at `:615`); tests pin it.

## Planted faults

| FR | Plant | Red test |
|---|---|---|
| FR-001 | merged_draft stored only with the option | `core.parallel_roles_standalone` merged-draft case |
| FR-002 | window record without the candidate | `core.full_song_standalone` merged-draft window case |
| FR-003 | reserve `max(0, maxTokens)` | parallel_roles no-limit reservation case |
| FR-004 | settle charge capped at the limit / no overreport count | parallel_roles settle case |
| FR-005 | workspace reservation `max(0, maxTokens)` | new provider-budget reservation case |
| FR-006 | window request sent with `maxTokens = 0` | `core.full_song_standalone` window-limit case |

## Project Structure

```text
include/midigenesis/orchestration/parallel_roles.h, include/midigenesis/ai/model_parameters.h
src/orchestration/parallel_roles.cpp, full_song_workflow.cpp, concurrent_realisation.cpp
src/workspace/provider_budget.cpp
tests/core_standalone/parallel_roles_check.cpp, full_song_check (core.full_song_standalone), provider budget check
```

**Structure Decision**: one worst-case helper for both budget layers; conflicts kept in the one writer.

## Complexity Tracking

None.
