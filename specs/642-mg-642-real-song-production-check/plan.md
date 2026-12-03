# Implementation Plan: MG-642 Real song production check

**Branch**: `feat/mg-642-real-song-production` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Add a `production` command to the real_validation developer harness (`tests/tools/real_validation.cpp`, library
`mg_real_validation`) that takes one brief through the research song stages with the MG-633 campaign runner: a Claude
lane and a Qwen lane, each an MG-482 provider chain from the harness's existing `ChainBuilder` (consent, privacy,
audit, in-memory budget, persistent MG-485 budget bound to the campaign budget `campaign:<label>` with the lane's role,
and the existing wire guard innermost). The stage contents are a harness handler built from the product's MG-593 plan
check, MG-619 lint, MG-625 prompt kit (critic diff, album bible), MG-631 two-order judge, the MGL compiler, hard gate
and metrics, and MIDI/project export. A preflight computes the worst case of every Claude request from bounded input
sizes, applies the owner's hard cap (raised to 91.711733 USD) and the 80% stop line of the run allowance, decides the
optional album bible stage and refuses when the worst case does not fit; `--dry-run yes` stops after it. Resume is the
campaign's own (the work directory keeps the SQLite song workspace); held uncertain requests are listed and resolved
only with an explicit `--resolve` call. Proof: an in-process Qt test with scripted mock adapters (labelled mock).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), CMake presets, Qt 6 Core (harness only).
**Primary Dependencies**: `orch::BatchCampaign` (MG-633), `qt::ProviderFactory`/`ProviderChain` (`reservationFor`,
`adoptReservation`), harness `ChainBuilder`/`WireGuard`/`spendTotal`, `orch::llmPlanRequest`/`checkLlmPlanReply`
(MG-593/625), `mgl::lintPlan` (MG-619), `orch::criticDiffRequest`/`checkCriticDiff`/`albumBibleRequest` (MG-625),
`orch::judgeRequest`/`checkJudgeReply`/`decidePair` (MG-631), `mgl::compile`, `analysis::hardGate`/`computeMetrics`,
`midi::writeSmf`, `saveProject`, `ws::SqliteWorkspaceStore`, `ws::DocumentBridge`.
**Storage**: work directory: `song.sqlite` (song workspace, campaign events, budget ledger) and `production.json`
(campaign id and label). Evidence directory: JSON/JSONL files and the song files. Shared spend ledger (JSONL) unchanged
in format.
**Testing**: new Qt test `test_real_song_production` (RUN_SERIAL, links `mg_real_validation`); regressions
`test_real_validation_connect` (cap pin updated), `core.batch_campaign`, `core.prompt_kit*`, `core.pairwise_judge`,
governance/docs. Core-release: the harness is Qt-only; the core build and `core.batch_campaign` are re-run as the
core-side regression.
**Target Platform**: Windows x64.
**Project Type**: developer harness (never run by CTest against real providers).
**Performance Goals**: a mocked full run in < 30 s.
**Constraints**: no real provider calls by CTest; key only by file path; no content in wire logs; no resend; mocks
labelled; stop at 80% of the run allowance; hard cap 91.711733 USD.
**Scale/Scope**: harness command (~900 lines), header constant, one Qt test, CMake link line, runbook, cap pins.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake/Qt 6. |
| II Local-first, offline core | Pass: mg_core unchanged; providers only in the developer harness, which CTest runs with mock adapters only. |
| III Safe optional integrations | Pass: every request through the MG-482 chain (consent, privacy, audit, budget) plus the wire guard; no silent fallback (offline finish is announced); no provider switch. |
| IV Verified MIDI correctness | Pass: export uses the existing SMF writer; the test re-reads the MIDI file. |
| V Test-first | Pass: red-phase log of the new test before implementation. |
| VI Honest quality | Pass: mock labels everywhere; metrics are guards; real acceptance (SC-006) left to the lead's real run. |
| VII Privacy | Pass: key file path only, session secrets registered for redaction, no prompts/replies in evidence. |
| Studio 2.0 durability / human control | Pass: campaign write-ahead events and reservations before every send; uncertain never resent; person-only resolve; result committed through the durable workspace. |

Post-design re-check: unchanged, no violations.

## Design

See [research.md](research.md), [data-model.md](data-model.md), [contracts/production-command.md](contracts/production-command.md),
[quickstart.md](quickstart.md).

- `mgrv::kHardCapUsd = 91.711733` moves to `tests/tools/real_validation.h` (compile-time checkable by tests); the
  approval string gains the owner's 2026-12-03 decision.
- `cmdProduction(Args)`: parse, preflight, dry-run exit, chains, workspace open/create, campaign create/resume, run,
  offline finish when needed, workspace commit, evidence files, exit code.
- Stage table: S0, S1 (Claude, 1 repair), S1.5 (offline lint), S2 (Qwen alternative hook), S3 (compile seeds),
  S4 (measure), S5a (Qwen critique), S5b (Claude critic diff, 1 repair), S6 (apply diff, rank), S7a/S7b (Qwen judge,
  both orders), S8 (export), optional AB (Claude album bible).
- Bounded inputs (constants): spec text 6000, plan 48000, at most 12 guard facts of 300 bytes, critique 4000, judge
  facts 4000 bytes per candidate, judge brief 280 bytes; preflight builds each
  stage's request from a synthetic context at those bounds and prices it with the wire-guard formula.
- Threads: one thread; the campaign writes each event in its own store transaction; the wire guard's spend check and
  dispatch line stay under the cross-process lock.

## Project Structure

```text
tests/tools/real_validation.h      # + kHardCapUsd
tests/tools/real_validation.cpp    # + production command, approval string, cap comment
tests/qt/test_real_song_production.cpp   # new mock-only test
tests/qt/test_real_validation_connect.cpp # cap pin 91.711733
tests/CMakeLists.txt               # link + RUN_SERIAL for the new test
docs/round5/mg642-real-run.md      # runbook
```
