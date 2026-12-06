# Implementation Plan: Decision log and promotion guard

**Branch**: `feat/mg-758-764-auto-loop` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/762-mg-762-decision-log-and-promotion-guard/spec.md`

## Summary

`mg::orch::DecisionLog` appends one `mg.auto.decision/1` record per MG-758 loop step to the song workspace as an event
(kind `auto.decision`, subject the session id) in its own store transaction, hash-chained per session. The loop
(LoopOptions::log) writes each step as soon as the next one begins, before every provider request, right after every
stage write and at the end of the run. `verifyDecisionChain` checks the chain; `replayStaged` lists the staged
revisions and `checkReplay` compares them with the draft branch. The loop's only promotion entry point,
`AutonomyLoop::requestPromotion`, always refuses with `orch.auto.promotion_refused` and logs a `promote` record.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core: workspace (WorkspaceStore write transactions, EventRecord, IdGenerator,
WorkspaceService::snapshotAt and history), orchestration (AutonomyLoop of MG-758, StopPolicy of MG-761), core
(sha256Hex, Json)

**Storage**: workspace events (16 KiB payload each), oldest first per subject

**Testing**: CTest `core.r6_auto_decision_log`, `core.r6_auto_never_promotes`, `core.r6_auto_log_chain`
(mg_core_tests programs; every preset)

**Target Platform**: Windows x64 | **Project Type**: library + tests

**Performance Goals**: each test under 120 s in Release

**Constraints**: Qt-free, offline, no transcripts, prompts or credentials in records, deterministic record content
(hash over the record body: no time or event id in the body)

**Scale/Scope**: one record per step (at most a few hundred per run)

## Constitution Check

I toolchain PASS; II offline, deterministic content PASS; III loop behaviour unchanged when no log is given PASS;
IV no MIDI change PASS; V test-first PASS; VI honest records (every step, refusals included; provider labels) PASS;
VII privacy: codes, hashes and check values only, a planted secret test PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/autonomy_log.h   (new: DecisionRecord, DecisionLog, ChainCheck, replay)
src/orchestration/autonomy_log.cpp                 (new)
include/midigenesis/orchestration/autonomy_loop.h  (LoopOptions::log, AutonomyLoop::requestPromotion)
src/orchestration/autonomy_loop.cpp                (step flushing, workspace revision of each stage, the guard)
docs/lab/engineering/rounds/round6/contracts/autonomy-decision-log.md   (contract deliverable)
tests/r6/autonomy/log/decision_log_check.cpp       (core.r6_auto_decision_log)
tests/r6/autonomy/log/never_promotes_check.cpp     (core.r6_auto_never_promotes)
tests/r6/autonomy/log/log_chain_check.cpp          (core.r6_auto_log_chain)
tests/core/CMakeLists.txt
```

## Design

Contract: [contracts/decision-log.md](contracts/decision-log.md) (copied to the round 6 contracts folder).
Data model: [data-model.md](data-model.md).

1. Record body: `schema`, `run`, `seq` (0-based within the session log), `step` (the LoopStep JSON: index, iteration,
   kind, revisions, evaluation (check id, satisfied, distance, family only), fault, action, seed, reason, code),
   `provider` (offline, mock, replay), `budget` {evaluations, provider_requests, cost_micros 0}, optional
   `workspace_revision` (stage records), `prev` (previous record hash or 64 zeros). `hash` = sha256 of the body dump
   (keys sorted). Event payload = body plus `hash`.
2. `DecisionLog(WorkspaceStore&, IdGenerator&, Clock)`: `beginRun(session)` reads the session's records (oldest
   first), returns the next run number and caches the last seq and hash; `append(session, run, step, provider,
   budget, workspaceRevision)` writes one event in one transaction (refuses `orch.auto.log.too_large` over 16 KiB,
   nothing written); `read(session)` parses and orders by seq.
3. `verifyDecisionChain(records)` -> {intact, firstBad, checked}: seq contiguous from 0, prev equals the previous hash,
   own hash recomputed.
4. `replayStaged(records, run)` -> the stage records' song revisions; `checkReplay(song, branch, records, run)` -> every
   stage record's workspace revision is on the branch history in order and its stored song revision equals the logged
   one.
5. Loop: when `log` is set, `beginRun` before the first step; `flush()` appends steps not yet written; it runs at each
   new step, before `ask()`, after `stage()` and in `finish()`; a log error ends the run with that error (records
   written so far stay).
6. Guard: `AutonomyLoop::requestPromotion(session, log, run, rationale)` returns `orch.auto.promotion_refused` and
   appends a `promote` step record (code `orch.auto.promotion_refused`); it never touches main or the session's
   decisions. The loop holds no main DocumentBridge and the loop and log sources contain no call to
   `AutonomousMode::promote`, `promoteDraft` or `promoteCandidate` (scanned by `core.r6_auto_never_promotes`).

## Assumptions

- Records go through the workspace store (same project, same archive); a kill between a stage write and its record
  is detected by `checkReplay` (a draft revision without a record), not silently accepted.
- The record body has no time or event id so the content of two same-input runs is identical; the event carries the
  time.
- The planted secret is in a mock reply (plan text with a comment); records carry only codes and revision hashes.

## Known issues

- The `replay` provider label is reserved (no replay provider yet); runs record `offline` or `mock`.
- Analyze round 1 (2026-12-06): 0 critical, 0 high, 3 low (replay label reserved, stricter flush timing, FR-007 structural).

## Complexity Tracking

None.
