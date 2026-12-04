# Implementation Plan: Fault-injection decorator over the scripted mock provider (MG-656)

**Branch**: `feat/mg-656-fault-injection` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/656-mg-656-fault-injection-decorator-over-the-scripted-mock/spec.md`
(R6-032; preamble sha256 `dc8e36199b71732cec657869ad5e9ba191f1385fbd008fde4e8bcef0da7026e0`).

## Summary

A thin decorator `mg::ai::FaultInjectionProvider` over the existing `ScriptedModelProvider` (include/midigenesis/ai/provider.h;
authored scripted replies, `isMock()` true) injects refusals, malformed output, truncated streams, timeouts, 429/5xx,
uncertain delivery, simulated latency and reported token usage on a declared schedule, for offline experiment dry runs
(theme T4). It replays nothing: authored replies come from `ScriptedModelProvider`, recorded replies only from the
existing `ReplayProvider` (include/midigenesis/ai/audit.h) and its strict extension; `MockProvider`
(include/midigenesis/ai/ai.h) stays unchanged. The decorated provider never counts as a real model: `isMock()` is always
true, every response is stamped `isMock = true` with provider kind `mock`, the cost is always 0 USD, and the fault
records and every manifest that includes them carry the label `mock`. A provider-factory function
(`faultInjectionProviderFactory`) returns the `std::function<std::unique_ptr<ModelProvider>()>` shape that the
orchestration `ProviderFactory` (include/midigenesis/orchestration/full_song_workflow.h) already accepts, so code that
builds one provider per job can obtain a fresh decorated mock. Faults come from a declared schedule (JSON file or
in-memory JSON). The core test `core.r6_mock_provider` runs every fault class on a fixed schedule and checks the provider
error, latency and cost records.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets.

**Primary Dependencies**: mg_core only (`ai` module: provider.h, audit.h; `core/json.h`, `core/result.h`).

**Storage**: None (schedule and authored-reply fixtures are JSON files read by the test; records exported as JSON strings).

**Testing**: CTest `core.r6_mock_provider` (Qt-free core_standalone check in `mg_core_tests`, fixtures in
`tests/r6/mock_llm/`); existing `core.*` provider suites stay green.

**Target Platform**: Windows x64 native.

**Project Type**: Desktop application with CLIs (single CMake project); this feature is a core library addition.

**Performance Goals**: No real waits: simulated latency is recorded only; a schedule declaring 60000 ms completes in < 1 s.

**Constraints**: mg_core Qt-free and network-free; offline, zero outbound connections, 0 USD; no credentials or prompt
text in fault records (only codes, counts and labels).

**Scale/Scope**: One header, one source file, one test, four fixture files, one CMake include.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: plain C++20 in mg_core. |
| II Offline deterministic core | Pass: no network, no clock reads for behaviour, deterministic records (byte-identical exports). |
| III Modular engines | Pass: lives in `src/ai` (mg_core module `ai`); no new dependency edge (ai already depends on core). |
| IV MIDI correctness | Unaffected. |
| V Test-first; mocks never real | Pass: `core.r6_mock_provider` is written first and fails to build/run without the provider; every response labelled mock. |
| VI Honest claims | Pass: dry runs are pipeline checks, never model results. |
| VII Provenance/privacy | Pass: records hold no prompts, bodies or credentials. |
| Studio 2.0 | Pass: offline default, consent, budget and provider selection unchanged; no automatic resend. |

Post-design re-check: unchanged, all pass.

## Design

### Fault classes and mapping (contract: [contracts/fault-schedule.md](contracts/fault-schedule.md))

| Class | Result of the call | Failure kind | Failure code | Status | Delivery |
|---|---|---|---|---|---|
| `none` (no entry) | authored reply | none | - | 0 | delivered |
| `refusal` | failure, stop reason `refusal` | Refusal | `mock.refusal` | 0 | failed |
| `malformed_output` | ok, text replaced by the entry's `text` (default `{"malformed": `), tool calls cleared | none | - | 0 | delivered |
| `truncated_stream` | failure, partial output discarded | MalformedResponse | `stream.incomplete` (as the real stream decoder) | 0 | failed |
| `timeout` | failure | Timeout | `provider.timeout` (as the real transport) | 0 | failed |
| `rate_limited` | failure, `retryAfterMs` from `retry_after_ms` (default -1) | RateLimited | `http.429` | 429 | failed |
| `server_error` | failure; kind from the existing `failureKindForHttpStatus` (500-503 ServerError, 504 Timeout, 529 Overloaded) | per status | `http.<status>` | 500-599, default 500 | failed |
| `uncertain_delivery` | failure, `retryable = false` | Network | `mock.uncertain_delivery` | 0 | uncertain |
| `latency` | authored reply; simulated latency recorded | none | - | 0 | delivered |
| `usage` | authored reply with usage set to the entry's tokens (`reported = true`) | none | - | 0 | delivered |

- `latency_ms` (default 0) may be given on any entry; `usage` requires `input_tokens` and `output_tokens`.
- Every counted call consumes exactly one authored reply from the inner `ScriptedModelProvider` (also when a fault
  replaces it), so authored reply k always answers call k; the decorator adds no scripted-reply logic of its own.
- A call is counted after request validation and the cancellation check; an invalid or cancelled request returns the
  inner provider's own failure (stamped mock), consumes no fault and writes no record (spec edge cases).
- The decorator never retries and never resends (FR-007); it reads no clock and never sleeps (SC-004).
- `capabilities()` returns the inner capabilities with `kind = Mock`, `remote = false`, `requiresCredential = false`,
  `requiresConsent = false`, so consent and budget layers never treat it as a remote provider.

### Records (contract: [contracts/fault-records.md](contracts/fault-records.md))

`faultRecordsToJson()` writes `{"format":"mg.fault_records","version":1,"label":"mock","provider":<name>,
"schedule_id":<id>,"cost_usd":0,"records":[...],"not_reached":[<calls>]}`; each record has `call`, `fault`,
`failure_kind`, `failure_code`, `http_status`, `latency_ms`, `usage` (`input_tokens`, `output_tokens`, `reported`),
`cost_usd` (0), `delivery` (`delivered` | `failed` | `uncertain`), `label` (`mock`). Canonical JSON (sorted keys) so
two runs are byte-identical.

### Label check (FR-011)

`mockLabelViolations(const StructuredResponse&)`, `mockLabelViolations(const Json& faultRecords)` and
`mockLabelViolations(const SessionAudit&)` return one message per missing or wrong label (`isMock`/`mock` false,
provider kind other than `mock`, record label other than `mock`, cost other than 0). The test plants unlabelled cases and
expects violations.

### Schedule loading (FR-003, FR-008)

`faultScheduleFromJson(const Json&)` / `parseFaultSchedule(std::string_view)`: `{"format":"mg.fault_schedule",
"version":1,"id":<string>,"faults":[{"call":N,"fault":<class>, ...}]}`. Error codes (all `Result` errors naming the
entry index): `fault.schedule_format`, `fault.unknown_class`, `fault.unknown_key`, `fault.call_range`,
`fault.duplicate_call`, `fault.status_range`, `fault.negative_value`, `fault.cost_nonzero`, `fault.missing_tokens`.

### Factory registration (FR-010)

`using ModelProviderFactory = std::function<std::unique_ptr<ModelProvider>()>;`
`ModelProviderFactory faultInjectionProviderFactory(std::string name, ProviderCapabilities caps,
std::vector<StructuredResponse> authoredReplies, FaultSchedule schedule);` builds a fresh `ScriptedModelProvider` and
decorator per call (same type as `orchestration::ProviderFactory`). `authoredRepliesFromJson(const Json&)` turns the
fixture reply file (`{"replies":[{"text", "stop_reason", "tool_calls"}]}`) into `StructuredResponse` values for the
inner scripted provider (data loading only, not reply logic).

## Files

- `include/midigenesis/ai/fault_injection_provider.h`, `src/ai/fault_injection_provider.cpp` (mg_core, Qt-free; picked
  up by the `src/ai/*.cpp` glob after re-running `cmake --preset windows-msvc`).
- `tests/core_standalone/r6_mock_provider_check.cpp`, `tests/r6_mock_provider.cmake` (included from tests/CMakeLists.txt).
- `tests/r6/mock_llm/replies.json`, `schedule_all_classes.json`, `schedule_empty.json`, `invalid_schedules.json`.

## Project Structure

### Documentation (this feature)

```text
specs/656-mg-656-fault-injection-decorator-over-the-scripted-mock/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/fault-schedule.md, contracts/fault-records.md
└── checklists/requirements.md, checklists/build.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/fault_injection_provider.h
src/ai/fault_injection_provider.cpp
tests/core_standalone/r6_mock_provider_check.cpp
tests/r6_mock_provider.cmake
tests/r6/mock_llm/*.json
```

**Structure Decision**: single project; the decorator joins the existing `ai` module of mg_core.

## Evidence

`.autonomy/evidence/MG-656/<UTC stamp>/`: `commands.txt` (each command, exit code, log sha256, revision),
`r6_mock_provider.log` (core test log), `ctest-release-full.log`, `build-release.log`. Core-release build and tests:
skipped in the slot (lead override B6; the batch gate covers them).

## Assumptions

- Fault codes for classes with a real counterpart reuse the real code (`stream.incomplete`, `provider.timeout`,
  `http.<status>`); classes without one use the `mock.` prefix so they can never be mistaken for a real provider event.
- Call numbering is 1-based over counted calls (validated, not cancelled).
- The 5xx failure kind follows the existing status mapping (504 -> Timeout, 529 -> Overloaded) rather than a new rule.
- Studio CLI exposure (`provider` commands with a mock arm) is R6-063, not this feature.
- Predecessors R6-249/R6-250 are not needed for an in-process provider; no divergence.

## Known issues

- LOW (analyze C1): there is no runtime network probe in `core.r6_mock_provider`; network-freedom is structural (mg_core link closure check at configure time and `governance.qt_free_core`); the test checks the declared capabilities (`remote = false`, kind mock, no credential or consent).

## Complexity Tracking

None.
