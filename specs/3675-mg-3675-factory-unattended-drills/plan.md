# Implementation Plan: Song factory unattended-readiness safeguards and fault drills (MG-3675)

**Branch**: `feat/mg-3675-factory-safeguards` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Harden the batch runner (MG-3656/3668/3669) for unattended runs: an ownership epoch and an atomic stale-claim take,
consent checked before every CLI send (plan, CLI version, age, runner binary), usage freshness by a per-send sequence
number, after-send budget settlement, recovery as a new file, quiet-window waits, and fault drills on dev fixtures.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); no new Python
**Primary Dependencies**: mg_core (src/ai/factory, src/ai/cli_send_guard, src/orchestration/factory_record); the CLI host
(src/cli/factory_batch_cli.cpp); the Qt CLI route (src/qt/factory_cli_route.cpp) only reports its identity, unchanged
**Storage**: run-folder JSON files (runner.lock, consent.json, usage.json, cells/NNN/attempt-K/record.json, recovery.json)
**Testing**: CTest: core.factory_run, core.factory_watch, new core.factory_drills, cli.factory_cli_route, core.cli_send_guard
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Constraints**: zero real calls and zero outbound connections in tests; mg_core stays Qt-free; no new process launch

## Constitution Check

- II Local-first, offline: no network, no provider; tests use the fake claude and the mock. PASS
- III Safe optional integrations: consent and usage guards only become stricter. PASS
- V Proportionate verification: each FR has a planted drill (core.factory_drills). PASS
- VII Provenance: records are never rewritten; recovery is a new file and an event. PASS
- Qt-free core: all new logic in src/ai and src/orchestration. PASS

## Design (decisions; alternatives in research.md)

1. **Claim and epoch (FR-001, FR-002)**: a stale `runner.lock.claim` is renamed to `runner.lock.claim.stale-<pid>-<ns>`
   (only one rename succeeds), then created. `runner.lock` gains `epoch` = old epoch + 1. After writing, the lock is read
   back; a mismatch is `factory.runner_busy`. `ownsRunnerLock(runDir, epoch)` (pid + epoch) gates each send, heartbeat
   and release; a failure halts the run `stopped` with `factory.runner_superseded` and never touches the lock.
2. **Consent (FR-003)**: `writeConsent(runDir, planSha, now, binarySha)` records `cli_version`, `binary_sha256`,
   `accepted_at`. `consentStale(consent, pin, routeCliVersion, binarySha, now, maxAge)` returns the reason or "". The
   runner checks it in the start gate on subscription routes; stale pauses (`consent.stale`, exit 4).
   `RunOptions.binarySha256` (the CLI hashes its own executable via the platform helper) and
   `RunOptions.consentMaxAgeSeconds` (86400; CLI `--consent-max-age-hours 1..168`).
3. **Usage sequence (FR-010)**: `UsageReading.sendsSeen` (-1 unknown). The runner counts started sends (attempt
   records at start plus its own starts) and stamps each reading from the source under the start mutex; `factory usage`
   writes `sends_seen` (attempt records in the folder). `readingFresh` uses the sequence when known (age < 600 s and
   sendsSeen == started), else the old wall-time rule.
4. **Settlement (FR-004)**: after each subscription send the runner asks the source again; `budget.usage_after`,
   `budget.settled`; unsettled sets the halt `paused`/`factory.usage_unsettled` (a spend stop still wins).
5. **Recovery (FR-005)**: `recoverSending` writes `recovery.json` (`mg.factory.recovery/1`) and an `uncertain` event;
   `cellStates` overlays recovery.json on the last attempt's state. record.json is never rewritten.
6. **Per-song record (FR-006)**: factory_record.cpp maps outcome `uncertain` to state `uncertain`.
7. **Quiet (FR-007)**: `RunOptions.quietDir`, `quietPollMs` (30000). In the start gate, while QUIET or gate.lock exists the
   worker waits (outside the start mutex) polling STOP/PAUSE; `quiet_wait` and `quiet_end` events carry an EST stamp.
8. **Write seam (FR-008)**: `RunOptions.failWriteAt` (test only): the Nth record write fails.

## Project Structure

```text
include/midigenesis/ai/factory.h, cli_send_guard.h
src/ai/factory/factory_run.cpp, factory_watch.cpp
src/ai/cli_send_guard.cpp
src/orchestration/factory_record.cpp
src/cli/factory_batch_cli.cpp
tests/core_standalone/factory_drills_check.cpp (new, core.factory_drills), factory_run_check.cpp, factory_watch_check.cpp
tests/cli/factory/test_factory_cli_route.cpp
docs/cli/README.md
specs/3656-mg-3656-factory-batch/amendments/001.md, specs/3669-mg-3669-factory-watch/amendments/001.md
```

## Complexity Tracking

None.
