# Implementation Plan: MG-1361 Catch brief connections, fit the timeout to the output limit, probe support after approval

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1361-mg-1361-privacy-provider-provider-keys-and-connection-system-measure/spec.md`

## Summary

Three independent parts in three areas. Proposed split (each about 1.5-3 h, files disjoint):

| Part | Id | Area | Stories | Est. |
|------|----|------|---------|------|
| A | MG-1361 (keeps the id) | repo tooling: offline probe | US1 (AC-1) | 2 h |
| B | MG-1361a | core parameters + Qt chain config | US2 (AC-2) | 1.5 h |
| C | MG-1361b | Qt local provider check + studio window wiring (MG-1361b-gui) | US3 (AC-3) | 3 h |

If the lead keeps one id, the order is A, B, C; each part has its own acceptance test and can be gated alone.

## Code facts (read at the branch head)

- `tools/repo_check/checks/offline_probe.cpp:16-52`: the observer samples TCP/UDP tables every 5 ms
  (`kSamplePeriodS = 0.005`); the header names the limit "a connection opened and closed entirely between two samples
  ... can be missed". The sampling loop (~line 290-320) counts `samples` but records no gap. `selftest` (line 729) plants
  `child seeded` (holds a loopback connection 400 ms, offline_probe_os_windows.cpp ~line 457) and `child quiet`.
  CTest `governance.offline_probe_selftest` (tests/repo_check/batches/r6-282.cmake:11).
- `src/ai/provider/model_parameters.cpp:248-255`: Claude timeout fixed `kClaudeDefaultTimeoutSeconds` (120); local
  derived `60 + output/40`, clamped 300..900 (`kLocalTimeoutBaseSeconds`, `kLocalTimeoutTokensPerSecond`,
  include/midigenesis/ai/model_parameters.h:82-86); an override keeps its value (line ~287). Test `core.model_parameters`
  (tests/core/CMakeLists.txt:494).
- `src/qt/provider_parameters.cpp:104`: `limits.timeoutSeconds = clamp(derived, 1, 600)`; `src/qt/providersettings.cpp:284,300`:
  `c.timeoutMs = limits.timeoutSeconds * 1000` for the Claude and compatible configs. `ProviderLimits::timeoutSeconds`
  default 60 (providersettings.h:31).
- `include/midigenesis/qt/providersettings.h:39-43` `LocalModelSettings::supportsTools`, `supportsStructuredOutput`
  ("false: requests ... are refused before sending"); `src/qt/llm.cpp:559-560` reads them into the capabilities.
- `include/midigenesis/qt/local_detect.h:55`: the v1 model list's `capabilities.trained_for_tool_use` (`toolUse`).
- `include/midigenesis/ai/claude_connect.h:96-111`, `include/midigenesis/ai/audit.h:121-125`, `src/ai/consent/audit.cpp:245,354`:
  `capabilityProbe` is always `not_probed` (MG-657); read back from `capability_probe`.
- `src/gui/ai_connection.cpp:633-652` `useLocal`: stores the offer's settings, `policy_->accept(t)`, then `finish(o)`.

## Design

### A. Brief connection (MG-1361)
- New helper `mg_repo_check offline-probe child brief MS`: opens one loopback connection to its own listener, holds it
  MS ms, closes both, then sleeps 300 ms (so the process outlives the connection).
- The observer records the largest gap between successive completed samples (`max_gap_ms`, also in the report) and
  sets verdict `observer_too_coarse` (exit 2, as unavailable) when the gap exceeded 10 ms in a run with no violation;
  a run with a violation stays a violation.
- `selftest` adds the `brief 20` case: it must be flagged (loopback counts with `--deny-loopback`, as for `seeded`).
- New mode `selftest-brief N`: runs the brief case N times and prints `offline_probe brief: K/N caught`; the backlog
  test runs N=20 and requires 20/20.

### B. Fitted timeout (MG-1361a)
- `model_parameters.h`: `kClaudeTimeoutBaseSeconds = 60`, `kClaudeTimeoutTokensPerSecond = 30`,
  `kClaudeMaxDerivedTimeoutSeconds = 600`.
- `model_parameters.cpp` Claude branch: `clamp(60 + output/30, 120, 600)`, source Default, note
  "60 s plus the output limit at an assumed 30 tokens per second (120 to 600 s)". Override unchanged.
- Settings files: unchanged reading; a stored parameter with source Override keeps its value (FR-004).

### C. Capability check after approval (MG-1361b, window part MG-1361b-gui)
- Qt support: `include/midigenesis/qt/capability_check.h` / `src/qt/capability_check.cpp`:
  `CapabilityCheckResult checkLocalCapabilities(const CompatibleConfig&, const ai::OnlineOfferPolicy&, bool consentRecorded,
  std::optional<bool> listedToolUse, const std::atomic<bool>& cancel)`.
  - Refuses `capability.not_approved` with zero requests unless `policy.mayContact(target, consentRecorded)` allows.
  - One request: system "Reply with {\"ok\": true}.", user "check", schema `{ok: boolean}`, one tool `noop` (omitted
    when `listedToolUse` is known), `maxTokens = 16`. HTTP 400 whose message names the schema or response_format →
    schema rejected; names tools → tools rejected; ok → supported; anything else or timeout → unknown.
  - Never resent; never sent to a remote kind (returns declared for Claude).
- The run/audit record: `capability_probe` becomes `probed` for a checked connection, with `capability_results`
  {schema, tools}; others keep `not_probed` / declared. Old records read unchanged.
- Window (MG-1361b-gui): `useLocal` runs the check after `policy_->accept(t)` and before `finish(o)` (on a worker,
  cancellable); a rejected capability sets the matching `LocalModelSettings` flag false for this connection; the result
  is said in the connected status line.

## Constitution Check

| Principle | Status |
|-----------|--------|
| Consent before the first call; zero outbound before acceptance | PASS: C refuses without `mayContact`; tested with a recording server |
| No spend; paid providers never probed | PASS: C returns declared for remote kinds |
| No silent fallback or switch, no automatic resend | PASS: the check is sent once; unknown keeps declared settings |
| Mocks never count | PASS: scripted servers only |
| Qt-free core | PASS: B is in mg_core with no Qt; C lives in the Qt support library |
| Stored data replays unchanged | PASS: overrides kept; old records keep `not_probed` |
| GUI parts are studio-window splits | PASS: MG-1361b-gui |
| Contract change of a passed feature (MG-657 "never probed") | Noted: needs the lead's acknowledgement (rule 8: new id, which this is) |

Post-design re-check: PASS with the noted contract change.

## Project Structure

```text
tools/repo_check/checks/offline_probe.cpp, offline_probe_os.h, offline_probe_os_windows.cpp, offline_probe_os_posix.cpp  # A
tests/repo_check/batches/r6-282.cmake                                                                                   # A registration
include/midigenesis/ai/model_parameters.h, src/ai/provider/model_parameters.cpp                                          # B
tests/core/model_parameters_check.cpp (existing), tests/core/CMakeLists.txt                                              # B
include/midigenesis/qt/capability_check.h, src/qt/capability_check.cpp, include/midigenesis/ai/audit.h, src/ai/consent/audit.cpp  # C
tests/qt/cap_0075_capability_check.cpp, tests/qt/CMakeLists.txt                                                          # C
src/gui/ai_connection.cpp                                                                                                # C-gui
```

## Complexity Tracking

None beyond the split.
