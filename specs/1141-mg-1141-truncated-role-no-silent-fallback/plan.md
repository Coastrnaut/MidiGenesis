# Implementation Plan: Truncated role answers, no silent offline fallback

**Branch**: `feat/mg-1128-1141-safety` (spec folder `specs/1141-mg-1141-truncated-role-no-silent-fallback`) | **Date**: 2026-12-12 |
**Spec**: [spec.md](spec.md)

## Summary

Make every role fallback visible. In the Qt-free core the role provenance gains three in-memory facts (truncated
answers, raw stop reason of the last answer, one fallback reason code), set where a role consults its provider
(`askProvider`, single request and tool loop). The coordinator turns every provenance of every step into a role
outcome, writes one `fallback` session-log event per fallback (no longer only the first provenance of a step) and
exposes the outcomes. The AI song runner (`real_validation aisong`) writes the outcomes, per-role counts, the flags,
the warnings and truncation totals of the wire log. An independent oracle program computes Q11 from a cell's record
and wire log. Nothing is resent; exit codes stay as they are.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev platforms)

**Primary Dependencies**: mg_core orchestration (Provenance, askProvider, LoopBudgetGuard, Coordinator); the runner
`tests/tools/real_validation.cpp` (aisong, WireGuard, wireLogTotals, MockAdapter); the oracle family's own JSON
reader (`tests/oracles/metric_family/json.cpp`)

**Storage**: session log entries (in memory and in the run record); result.json and wire.jsonl in the run folder

**Testing**: `core.role_fallback_outcomes` (Qt-free check, scripted providers); `test_real_validation_role_outcomes`
(Qt test, mock adapter scripts); `oracle.q11_planted` (planted record/wire pairs)

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: desktop app library + developer test tool + independent oracle

**Performance Goals**: none (bookkeeping only)

**Constraints**: mg_core Qt-free; no resend; no new network use; provenance JSON unchanged when there is no fallback
(new keys only on fallback/truncation); the oracle links no product code

**Scale/Scope**: about 250-350 changed lines plus tests

## Constitution Check

| Principle | Result |
|---|---|
| II Local-first, offline, deterministic core: no new network, core Qt-free | pass |
| V Test-first, evidence-backed: planted tests per acceptance item, named in the spec | pass |
| VI Honest quality: mocks never counted as model-written; Q11 fails closed | pass |
| VII Provenance and privacy: reason texts are the existing redacted texts; no prompt or answer text recorded | pass |
| Studio 2.0 rules: no silent fallback, no automatic resend | pass |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/role.h        Provenance: truncatedResponses, stopReasonRaw, fallbackCode; fallback codes
src/orchestration/roles/role.cpp                askProvider sets them (single request and tool loop guard)
include/midigenesis/orchestration/coordinator.h RoleOutcome, roleOutcomes(), roleOutcomeOf()
src/orchestration/coordinator.cpp               account(): one outcome per provenance, one `fallback` event per fallback
src/qt/provider_factory.cpp                     a denied (isolated) reply keeps its stop reason (a cut structured answer
                                                fails as malformed JSON and must still count as truncated)
tests/core_standalone/role_fallback_check.cpp   core.role_fallback_outcomes
tests/tools/real_validation.cpp                 aisong generation fields, warnings, final flag, wire totals, mock scripts
tests/qt/test_real_validation_role_outcomes.cpp test_real_validation_role_outcomes
tests/oracles/q11/                              mg_oracle_q11 (main.cpp, PROTOCOL.md, planted cases), oracle.q11_planted
```

**Structure Decision**: classification happens once in the core (where the stop reason is known); the runner only
copies and counts; Q11 is outside the product.

## Deferred (later ids; Q11 does not depend on them)

GUI per-role notice (b81 2.2 item 2c, T15); `fallback_effect` (2.2 item 4, T6); `replayed` and resume cases (T8/T9);
`studio song` / MCP session views; `results_truncated_by_role` requires the wire `role` label (MG-1128, same branch).

Follow-up found while implementing (not changed here, reported to the lead): the five generation specialists
(`runSpecialist`) never set their provenance role, so their requests carry no role label and their wire results have
no `role`; Q11 then fails closed for songs that run them. The coordinator names their outcomes by the step role.

## Complexity Tracking

None.
