# Implementation Plan: MG-633 Provider batch campaigns

**Branch**: `feat/mg-633-batch-campaigns` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free core campaign runner (`mg::orch::BatchCampaign`, `include/midigenesis/orchestration/batch_campaign.h`,
`src/orchestration/batch_campaign.cpp`) that takes N briefs through a stage table (default: the research song stages
S0-S8 with the pilot P0 corrections) with a Claude lane for leverage stages, a Qwen lane for volume stages and an
offline lane. Every provider request is reserved in the existing MG-485 budget ledger under the campaign's own session
budget (role budget per lane) and named by a write-ahead `campaign.step.request` event before the caller's provider
chain adopts the reservation (MG-494 seam) and sends it. Results and decisions are separate events, so resume finishes
stored results without a provider call, releases never-dispatched reservations at no charge, and holds every
possibly-sent request as uncertain for the person (retry with duplicate-charge acknowledgement, or abandon). A
read-only view lists every reservation with its state and amounts and the per-lane totals from the ledger. Proof: a
Qt-free CTest with scripted mock Claude/Qwen providers (labelled mock) runs a 4-brief campaign uninterrupted and
interrupted at three points, comparing provider calls and ledger charges.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), CMake presets.
**Primary Dependencies**: mg_core only: `ai::ModelProvider`, `ai::ScriptedModelProvider` (tests),
`ws::ProviderBudgetLedger`, `ws::ProviderBudgetPort`, `ws::PersistentBudgetProvider` (adoptReservation /
reservationFor), `ws::WorkspaceService` event log and blob store, `Json`, `sha256Hex`, `orch::labelOf`.
**Storage**: existing tables only: events (`campaign.*`, schema `mg.campaign/1`), blobs (kind brief), provider budgets
and attempts (MG-485). No migration.
**Testing**: new Qt-free CTest `core.batch_campaign` (mg_core_tests program `batch_campaign_check`), runs in Release and
core-only presets; regressions `core.provider_budget*`, `core.pairwise_judge`, `core.llm_song_plan*`, workspace,
orchestration, cli, governance/docs.
**Target Platform**: Windows x64.
**Project Type**: native library (core).
**Performance Goals**: 4 briefs x 11 stages with memory store in < 10 s (SC-005); measured in the check.
**Constraints**: no Qt/network in core; single thread per campaign object; no automatic resend; mocks labelled.
**Scale/Scope**: 1 header, 1 source, 1 test source, 1 cmake include file, 1 line in tests/CMakeLists.txt.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake, CTest. |
| II Local-first, offline, deterministic core | Pass: core receives provider instances, never builds one; tests use scripted mocks only; deterministic order (brief-major). |
| III Modular engines, safe optional integrations | Pass: providers come only through the caller's chain (consent, privacy, audit, budget); lane binding checked against the campaign budget; no silent fallback or provider switch. |
| IV Verified MIDI correctness | Not affected (stage contents come from the handler). |
| V Test-first (non-negotiable) | Pass: red-phase log of `core.batch_campaign` before implementation. |
| VI Honest quality | Pass: every request/view carries `mock`; mock statement in the view; no real run claimed. |
| VII Provenance, privacy, license | Pass: events hold labels, hashes, ids and validated outputs only; no raw replies, credentials, URLs or paths. |
| Studio 2.0 durability / human control | Pass: reservation + write-ahead request before send; result before decision; uncertain never resent; only a person resolves; persistence failure releases and stops. |

Post-design re-check: unchanged, no violations, no complexity entries.

## Design

See [research.md](research.md), [data-model.md](data-model.md), [contracts/batch-campaign.md](contracts/batch-campaign.md)
and [quickstart.md](quickstart.md).

### Core

- `CampaignStage`, `defaultSongStages()`, `CampaignSpec`, `CampaignLaneBinding` (+ `laneFromBudgetLayer`),
  `CampaignStageHandler`, `CampaignStopHook`, `BatchCampaign` (`create`, `run`, `view`, `pending`, `resolve`).
- `run` is also resume: it folds the campaign's events and the ledger rows, then advances every brief in order.

### Thread / transaction boundaries

- One thread per `BatchCampaign`. Each event is one store write transaction. The ledger reservation is its own
  transaction (ledger rule); the request event follows; a failed event write releases the reservation (failed_unsent)
  and stops the run (`orch.campaign.persistence`). A crash between the two leaves an unreferenced reserved attempt of
  the campaign budget: resume releases it (it was never dispatched).
- The provider layer marks dispatched, sends and settles; the campaign writes the result event after the send, then
  the decision event.
- The port must not be a writer-queue port called from a writer-queue job (existing rule).

### Qt layer

None in this feature. The studio's `ProviderChain` already offers `reservationFor` and `adoptReservation`, so a lane
binding is three lambdas; a campaign panel and CLI surface are follow-ups.

### Data migration

None: existing events, blobs and MG-485 tables.

### Tests (oracles)

- Uninterrupted 4-brief run: provider calls per lane = number of lane stages x 4; ledger completed attempts = calls;
  every brief done.
- Interruptions (before send, after send with dispatched reservation, after send with settled reservation, after
  result): totals compared with the uninterrupted oracle; uncertain steps held; zero resends without resolution.
- Resolve: agent/system refused; retry without acknowledgement refused when dispatched+billable; with it exactly one
  new call; abandon stops the brief with no call.
- Negative: empty/oversize briefs, duplicate ids, missing lane, wrong binding, budget refusal, read-only workspace,
  unknown campaign, resume twice idempotent, view read-only and equal to ledger totals, no raw reply text in events.

## Project Structure

```text
include/midigenesis/orchestration/batch_campaign.h   (new)
src/orchestration/batch_campaign.cpp                 (new, globbed into mg_core)
tests/core_standalone/batch_campaign_check.cpp       (new)
tests/round5_campaign.cmake                          (new)
tests/CMakeLists.txt                                 (one include line)
```

## Complexity Tracking

None.
