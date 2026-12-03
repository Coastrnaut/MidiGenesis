# Implementation Plan: MG-631 Two-order LLM judge

**Branch**: `feat/mg-631-two-order-judge` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free core judge (`mg::orch`, `include/midigenesis/orchestration/pairwise_judge.h`) that runs every pairwise
A/B in both orders with fresh labels, checks each reply against the K7 verdict contract (`mg.lab.judge/1`), decides
winner / tie / escalation, computes flip statistics per provider, and records write-ahead request and result events
in the song workspace (MG-593 pattern). Deterministic mock judges (labelled mock) and a recorded-verdict reader let a
new CLI command `midigenesis judge flip` report the flip rate per provider on a fixed fixture set without contacting
any model. Real Claude/Qwen judges reach the core judge only as a `ProviderChain` built by the MG-482 factory under a
new `pairwise_judge` entry point (validation, audit, privacy, budget, consent); a QtTest proves the chain path with a
mock adapter. No real provider call is made (no owner cap for this feature).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), CMake presets.
**Primary Dependencies**: mg_core (`ai::ModelProvider`, `ai::ScriptedModelProvider`, `Json`, `sha256Hex`,
`ws::WorkspaceService` events, `orch::llmPlanRequestDigest`/`labelOf` from MG-593); mg_qtsupport `ProviderFactory`
(entry point only).
**Storage**: workspace event log (events `judge.pair.request`, `judge.pair.result`, schema `mg.judge.event/1`); no
schema migration (events are an existing generic table).
**Testing**: new Qt-free CTest `core.pairwise_judge` (mg_core_tests); CLI CTest `cli.judge_flip*`; QtTest
`test_pairwise_judge_chain` (factory chain with mock adapter); existing `test_provider_factory` entry-name test.
**Target Platform**: Windows x64.
**Project Type**: native library + CLI + Qt service layer.
**Performance Goals**: a 500-pair set with mock judges reports in < 2 s (pure parsing; dominated by store writes).
**Constraints**: mg_core no Qt/network; deterministic labels and mocks; no automatic resend; raw replies not stored.
**Scale/Scope**: 1 core header/source, 1 CLI source, 1 enum value in the Qt factory, 2 fixtures, 3 tests.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake, CTest. |
| II Local-first, offline, deterministic core | Pass: core takes a provider interface, never builds one; CLI uses mocks/recorded replies only; labels and mocks deterministic. |
| III Modular engines, safe optional integrations | Pass: real providers only through the factory chain (consent, budget, privacy, audit). |
| IV Verified MIDI correctness | Not affected. |
| V Test-first, evidence-backed (non-negotiable) | Pass: red-phase log of `core.pairwise_judge` and `cli.judge_flip` before implementation. |
| VI Honest quality, no unsupported claims | Pass: mocks labelled `mock: true` in every report; no real flip rate claimed; judge never claims listening (prompt). |
| VII Provenance, privacy, license | Pass: synthetic fixture facts written for this repo; no raw replies stored; no credentials. |
| Studio 2.0 durability / human control | Pass: write-ahead request event per order, result before display, uncertain never resent; escalation only names a target. |

Post-design re-check: unchanged (no violations, no complexity entries).

## Design

See [research.md](research.md), [data-model.md](data-model.md), [contracts/pairwise-judge.md](contracts/pairwise-judge.md)
and [quickstart.md](quickstart.md).

### Core (`include/midigenesis/orchestration/pairwise_judge.h`, `src/orchestration/pairwise_judge.cpp`)

- Fixed set: `parseJudgeSet`, `judgeSetFromJson` (validation codes `orch.judge.set.*`).
- Labels: `judgeLabels(pairId, order, seed)`; request: `judgeRequest(pair, order, labels, model, maxTokens)`; digest
  via `llmPlanRequestDigest`.
- Reply check: `checkJudgeReply(reply, order, labels)` -> `OrderVerdict` (pick A/B/tie/invalid + code).
- Decision: `decidePair(pairId, first, second, policy)` -> `PairDecision`.
- Statistics: `flipStatsByProvider(decisions, threshold)`, `flipReportJson(...)`.
- Recorded verdicts: `parseRecordedVerdicts(jsonl)`, `decisionsFromRecorded(set, records, policy)`.
- Mock judges: `makeMockJudge(kind)` (`ai::ModelProvider`, `isMock()==true`).
- Durable: `PairwiseJudge` (begin / receive per order, `run`, `runSet`, `history`, `abandon`).

### Thread / transaction boundaries

Each request event and each result event is one store write transaction committed before the provider is called (or
before the decision is returned). `PairwiseJudge` is used on one thread (like `SongSessionPlanner`); the provider call
happens between transactions, never inside one.

### CLI (`src/cli/judge_cli.cpp`, dispatched from `src/cli/main.cpp`)

`midigenesis judge flip --set SET.json (--mock KIND[,KIND] | --verdicts FILE.jsonl) [--policy tie|escalate]
[--threshold X] [--seed N]`; JSON report to stdout. Mock runs use `PairwiseJudge` over an in-memory store so the CLI
exercises the durable path.

### Qt layer

`ProviderEntryPoint::PairwiseJudge` ("pairwise_judge") in `provider_factory.h/.cpp`. No UI.

### Data migration

None. New event kinds in the existing event log; fixture schemas are new.

### Tests (oracles)

- `core.pairwise_judge`: labels, request content, reply contract (valid/invalid cases), decision table (all 16
  pick combinations x 2 policies), stats (rates, unknown on zero, usable threshold), mock judges on the fixture set
  (first_position -> 8/8 ties, flip 1.0; consistent -> 0 flips; mixed -> 0.5; malformed -> 8 invalid, flip unknown),
  recorded verdicts, durable path (request committed before send, result before return, provider failure stops,
  uncertain refused, read-only refused, abandon), set validation negatives.
- `cli.judge_flip_mock`, `cli.judge_flip_recorded`, `cli.judge_flip_bad_set` (exit 5).
- `test_pairwise_judge_chain`: factory chain for `pairwise_judge` with consent gate, budget, persistent budget and
  persistent audit; judge run through it with a scripted adapter (2 calls, tie on disagreement, 2 reservations).
- Accessibility: no UI added (not applicable); CLI output is plain JSON.

## Project Structure

```text
include/midigenesis/orchestration/pairwise_judge.h   (new)
src/orchestration/pairwise_judge.cpp                 (new)
src/cli/judge_cli.cpp                                (new)
src/cli/main.cpp, src/CMakeLists.txt                 (dispatch + source list)
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp (entry point)
tests/core_standalone/pairwise_judge_check.cpp      (new)
tests/qt/test_pairwise_judge_chain.cpp              (new)
tests/round5_judge.cmake                             (new, included from tests/CMakeLists.txt)
tests/fixtures/judge/fixed-set.json, recorded-verdicts.jsonl (new)
docs/guides/pairwise-judge.md                        (new user guide)
```

## Complexity Tracking

None.
