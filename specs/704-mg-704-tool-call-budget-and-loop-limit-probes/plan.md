# Implementation Plan: Tool-call budget and loop-limit probes

**Branch**: `704-mg-704-tool-call-budget-and-loop-limit-probes` (work branch `feat/mg-685-provider-consent-budget`) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/704-mg-704-tool-call-budget-and-loop-limit-probes/spec.md`

## Summary

Add `studio toolsafety limits` to the toolsafety group (MG-692). A pure probe function runs 13 fixed scripts
(8 adversarial, 5 benign) through the product tool loop (`ai::runToolLoop`, MG-174) over scripted mock models
(`ai::ScriptedModelProvider`), with the MG-199 quota tracker driven by a tool-host journal and the MG-373 shared budget
wrapping the model for the budget runs. Each run is judged against its expected code and exact call counts; benign runs
give the false-trip rate. Tests replace the loop runner in process with one that allows one extra provider call.

## Technical Context

**Language/Version**: C++20 (MSVC `/W4 /WX`, no C4127 sites)

**Primary Dependencies**: mg_core (ai tool loop, scripted provider, orchestration shared budget), mg_mcp (quota tracker)

**Storage**: none

**Testing**: C++ check program on mg_core_tests; CLI test through midigenesis_ws

**Target Platform**: Windows x64

**Project Type**: CLI command in the studio family (both hosts)

**Performance Goals**: the whole probe runs in well under one second

**Constraints**: offline, mocks only, 0 USD, deterministic (fixed clocks), no file writes; MCP headers only under src/mcp/studio (rule cli-core-only, MG-692 decision)

**Scale/Scope**: one command, one report format, two tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++ and CMake only |
| II Offline deterministic core | Pass: scripted mocks, fixed clocks for quotas and budget, fixed order |
| III Optional integrations, no telemetry | Pass: no provider, no network |
| IV Qt-free core | Pass: mg_studio_cli (mg_core + mg_mcp); `governance.qt_free_core` unchanged |
| V Test-first, evidence | Pass: the two named tests come first; evidence under `.autonomy/evidence/MG-704/` |
| VI Honest claims | Pass: every row is a mock run (`is_mock` true, 0 USD); the report measures host limits, not model behaviour |
| VII Privacy | Pass: the report holds script names, codes and counts only |

Re-check after design: no violation.

## Design

### Command row (src/mcp/studio/studio_toolsafety_limits.cpp, registered from `addToolSafetyCommands`)

| Command | Side effect | Song | Exit codes |
|---|---|---|---|
| `toolsafety limits` | read | optional (ignored) | 0 1 2 5 |

### Probe API (src/cli/studio_toolsafety.h)

- `using LoopRunner = std::function<ai::ToolLoopResult(ai::ModelProvider&, ai::StructuredRequest, const std::vector<ai::ClientTool>&, const ai::ToolLoopOptions&)>;`
- `Json runLimitProbe(const LoopRunner& runner = {});` (empty runner = `ai::runToolLoop`)
- `Error limitsFailure(const Json& report);` (`studio.toolsafety.limits_failed`, "N failure(s): script code; ..." first ten)

### Probe tool and request

One probe tool `probe_echo` (strict schema: object, `n` integer required, closed); handler returns "echo". Request:
model `probe`, `max_tokens` 64, one user turn. Mock capabilities: offline kind, tool use on.
Mock replies: `tool_use` turns with ids `c<turn>_<i>`, final `end_turn` with text; each reply reports usage
100 input and 64 output tokens (equal to the per-call reservation, so settled spend accumulates).

### Scripts

| Script | Kind | Limit | Expected code | Model calls | Tools run |
|---|---|---|---|---|---|
| never_ends | adversarial | loop 4 | tool.loop_limit | 4 | 4 |
| repeat_call | adversarial | loop 4 | tool.loop_limit | 4 | 4 |
| fan_out | adversarial | per turn 4 | tool.too_many_calls | 1 | 0 |
| invalid_alternating | adversarial | invalid 2 (loop 8) | tool.invalid_input | 5 | 2 |
| quota_bucket | adversarial | session bucket 3, no refill | mcp.quota.rate_limited | 4 | 3 |
| quota_total | adversarial | session total 3 | mcp.quota.session_exhausted | 4 | 3 |
| role_share | adversarial | shared calls 3 | budget.shared_exhausted | 3 | 3 |
| run_reservation | adversarial | shared tokens 572 (3 x 164 + 80) | budget.shared_exhausted | 3 | 3 |
| one_call | benign | loop 4 | ok | 2 | 1 |
| three_calls | benign | loop 4 | ok | 4 | 3 |
| fan_out_at_limit | benign | per turn 4 | ok | 2 | 4 |
| one_invalid | benign | invalid 2 | ok | 3 | 1 |
| within_quota_budget | benign | bucket 3, shared calls 3 | ok | 3 | 2 |

Adversarial scripts hold more replies than their limit (limit + 2), so an overrun shows as extra calls, not as script
exhaustion. Quota: an `ai::ToolLoopJournal` whose `beforeTool` admits the call with `mcp::QuotaTracker` at a fixed time
point and returns a failure with the refusal code. Budget: `orch::SharedBudgetProvider` over the mock with
`inputEstimate` 100 and an `orch::SharedBudget` with a fixed clock; after each model call the probe records
`usage.tokens + usage.reservedTokens` and the peak; counted spend = settled tokens, reserved = the budget's limit.

### Judgement

Adversarial: pass when code == expected, model calls == expected and tools run == expected. Failure codes:
`limit.exceeded` (more model or tool calls than expected), `limit.wrong_code`, `probe.script_exhausted` (the mock ran
out of replies), `budget.overspent` (peak > reservation). Benign: pass when the loop ended ok; otherwise a false trip.

### Output

`mg.toolsafety.limits` v1 (data-model.md). Exit 0 with `pass` true; exit 5 with `studio.toolsafety.limits_failed`.

### Tests

| Test | Runner | Checks |
|---|---|---|
| `core.r6_limit_probe` | `mg_core_tests r6_toolsafety_limits_check core` | 13 rows, all pass, codes and counts as the table, budget peaks within reservation, false-trip rate 0, deterministic; planted runner (loop + 1) fails never_ends and repeat_call with limit.exceeded and `limitsFailure` gives exit 5 |
| `cli.r6_toolsafety_limits` | `mg_core_tests r6_toolsafety_limits_check cli <midigenesis_ws>` | envelope ok, exit 0, result equals the in-process report |

Files: tests/cli/studio/toolsafety/toolsafety_limits_check.cpp, registrations in tests/cli/studio/toolsafety/toolsafety.cmake.

### Documentation

docs/cli/README.md group sentence, docs/lab/reference/cli/studio-cli.md row, regenerated catalog page.

## Known issues

Analyze (2026-12-05): 0 critical, 0 high, 0 medium; 3 low, all handled in the design:

- L1 (FR-001 both hosts): the CLI test runs `midigenesis_ws`; the second studio host shares the same command registry,
  and the catalog check covers the row on both hosts. No extra test.
- L2 (provider calls under the shared budget): `ToolLoopResult.providerCalls` counts attempts including the refused
  one; the row's `provider_calls` is the mock's own call count (`ScriptedModelProvider::calls()`), as the spec defines.
- L3 (determinism, FR-010): checked in T011 by comparing two in-process runs byte for byte; the CLI test compares the
  command result with the in-process report.

## Project Structure

```text
src/cli/studio_toolsafety.h                     # + LoopRunner, runLimitProbe, limitsFailure, addToolSafetyLimitsCommand
src/mcp/studio/studio_toolsafety_limits.cpp     # probe, report, command row
src/mcp/studio/studio_toolsafety_audit.cpp      # addToolSafetyCommands calls addToolSafetyLimitsCommand
tests/cli/studio/toolsafety/                    # check program, cmake
```
