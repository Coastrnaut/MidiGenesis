# Implementation Plan: Provider, consent and budget commands (offline default, mock and replay)

**Branch**: `feat/mg-685-provider-consent-budget` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/685-mg-685-provider-consent-and-budget-commands-offline-def/spec.md`

## Summary

Add the `provider`, `consent` and `budget` command groups (plus the one provider-dispatching command `provider send`)
to the Qt-free studio command library, registered in the R6-061 command table. Providers are built only from the
existing in-process classes: the R6-032 fault-injection decorator over the scripted mock (`--provider mock:<script>`)
and the replay provider over a session audit (`--provider replay:<audit>`). Consent is stored in the song workspace;
budget reservations go through the existing workspace provider budget ledger (MG-485) before dispatch. Exit codes come
only from the R6-061 table (8 consent, 9 budget, 10 provider failure; 7 for providers unavailable in the CLI).

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX)

**Primary Dependencies**: mg_core (ai: provider.h, fault_injection_provider.h, audit.h, budget.h; workspace: service.h,
provider_budget.h), mg_studio_cli (studio_core, studio_catalog), mg_mcp schema validator (catalog)

**Storage**: the song workspace (SQLite store through midigenesis_ws; MemoryWorkspaceStore in core tests): consent
rows and the MG-485 budget tables; no schema migration

**Testing**: CTest; Qt-free C++ check programs on the mg_core_tests runner (core.*), one C++ check program driving
midigenesis_ws and `mg_repo_check offline-probe watch` (cli.*)

**Target Platform**: Windows x64 (MSVC); the library itself is portable C++

**Project Type**: CLI command library (two hosts: midigenesis_ws, midigenesis_studio_core)

**Performance Goals**: every command finishes in well under 1 s on the fixtures; the census (about 40 processes) under
2 minutes

**Constraints**: Qt-free, network-free library; zero outbound connections; 0 USD; no automatic resend, fallback or
provider switch; no credentials in the workspace; `--dry-run` writes nothing

**Scale/Scope**: 9 command rows, 1 new source file plus a small header, about 5 one-line hooks in existing studio files

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake only; tests are C++ check programs and CMake registrations (no Python, no PowerShell) |
| II Offline deterministic core | Pass: no network; only in-process mock and replay; with `--seed`/`--clock` ids and times are deterministic |
| III Optional integrations, no telemetry | Pass: real providers are not reachable from the CLI (`studio.provider.unavailable_in_cli`) |
| IV Qt-free core | Pass: all code in mg_studio_cli (links mg_core and mg_mcp only); `governance.qt_free_core` unchanged |
| V Test-first, evidence | Pass: the five named tests are written first; evidence under `.autonomy/evidence/MG-685/` |
| VI Honest claims | Pass: mock and replay are labelled, is_mock true, live false, 0 USD; never reported as model results |
| VII Privacy | Pass: consent rows and manifests hold labels, hashes, codes and counts only; no prompt text in manifests, no credentials, no paths in stored rows |

Re-check after design: no violation; no complexity tracking needed.

## Design

### Command rows (src/cli/studio_provider.cpp, registered by `addProviderCommands(Registry&)`)

| Command | Side effect | Song | Exit codes |
|---|---|---|---|
| `provider list` | read | optional | 0 1 2 |
| `provider show <class>` | read | optional | 0 1 2 |
| `provider select --provider SPEC` | read | required | 0 1 2 3 4 5 7 |
| `provider send [--provider SPEC] --prompt TEXT [--session L] [--model M] [--max-tokens N] [--out FILE]` | provider (needs consent, budget) | persistent project | 0 1 2 3 4 5 7 8 9 10 |
| `consent show` | read | required | 0 1 2 3 4 5 7 |
| `consent record --scope S --i-agree` | write | persistent project | 0 1 2 3 4 5 7 |
| `budget show [--session L]` | read | required | 0 1 2 3 4 5 7 |
| `budget check [--session L] [--provider SPEC] --prompt TEXT [--max-tokens N]` | read | required | 0 1 2 3 4 5 7 |
| `budget set --session L [--max-requests N] [--max-input-tokens N] [--max-output-tokens N] [--max-cost-usd X]` | write | persistent project | 0 1 2 3 4 5 7 |

### Provider resolution

`SPEC` = `offline` | `mock:<file>` | `replay:<file>` | `claude:...`/`cloud:...`/`local:...` (refused, 7). The file is read
(at most 64 MiB), hashed (sha256) and parsed:
- mock script `{"format":"mg.mock_script","version":1,"name"?:string,"replies":<mg.authored_replies document>,
  "faults"?:<mg.fault_schedule document>}` → `FaultInjectionProvider(ScriptedModelProvider(name, caps(kind Mock),
  authoredRepliesFromJson(replies)), faultScheduleFromJson(faults) or an empty schedule)`.
- replay: raw session audit JSON or `MGAUDIT1 plain <sha256>` (the reader of `studio audit export`, moved to
  `src/cli/studio_audit_file.h` so both commands share it); DPAPI refused → `ReplayProvider(auditFromJson(...))`.
- Labels: `provider_class` from `ai::providerClassFor(kind name, remote, isMock, name)` (mock → `mock`, replay name
  `replay:...` → `replay`), `is_mock` true, `live` false, `cost_usd` 0.

### Dispatch pipeline (`provider send`; exported as `dispatchProvider` in src/cli/studio_provider.h for later commands)

1. Resolve the provider (offline: result `{outcome: offline, sent: false, provider_calls: 0}`, exit 0, nothing else).
2. `--out` existing without `--overwrite` → `studio.output.exists` (7) before anything else.
3. Consent: a row for the class scope must exist → else `studio.consent.required` (8).
4. Budget: the session budget `--session` (default `studio`) must exist → else `studio.budget.no_session` (9);
   `ProviderBudgetLedger::reserve` (role `studio`, profile `cli-<class>`, model label, worst-case tokens =
   `estimateInputTokensUpperBound(req)` + `max_tokens`, cost 0) → `ws.budget.exceeded` maps to
   `studio.budget.exhausted` (9); other ledger errors keep their workspace code.
5. `--dry-run`: stop here (nothing reserved: the reservation is computed by `budget check` logic, not made), outcome
   `would_send`.
6. `markDispatched`, then exactly one `provider.send(req)`; then `settle`:
   ok → completed (usage when reported); failure with a `replay.*` code → failed_unsent (nothing served);
   any other failure → failed_sent (charged at its reservation when usage is unknown).
7. Classify: failure → `studio.provider.<kind>` (`timeout`, `refusal`, `rate_limited`, `server_error`, `overloaded`,
   `malformed_response`, ...), `mock.uncertain_delivery` → `studio.provider.uncertain_delivery`,
   `replay.<x>` → `studio.provider.replay_<x>`; an ok reply whose text is not a JSON object →
   `studio.provider.malformed_reply`. All exit 10. The message states the terminal state (attempt state, delivery,
   provider calls 1, no other provider tried, nothing resent).
8. Manifest (`--out`, written for success and failure once the provider is resolved) and result share the fields of
   the contract; the result also carries the reply text on success.

Request (deterministic, `providerRequest(prompt, model, maxTokens)`): system = fixed studio text, one user turn = the
prompt, model default `studio-cli`, max_tokens default 256 (1..4096). Tests build replay audits from the same function.

### Consent store

Per-project rows through `WorkspaceService::setViewPreference` / `viewPreference`, scope `studio.consent`, key = consent
scope (`mock` | `replay`), value = canonical JSON `{"format":"mg.studio.consent","version":1,"scope","flag":"--i-agree",
"actor":"cli","recorded_at"}`. `consent show` lists both scopes (recorded or not).

### Budget

`budget set` → `ProviderBudgetLedger::openSession` after checking `sessionBudget(label)` is absent (else
`ws.service.exists`, 7); limits as integers (cost in USD converted to micro-units). `budget check` computes the same
reservation as `provider send` and compares usage (`ledger.usage`) plus the reservation with each non-zero limit:
outcome `admitted` | `refused` (with `dimension`) | `no_session`, exit 0, nothing written. `budget show` lists every
session budget (or one) with limits, `usage` (requests, tokens, known cost) and attempt counts by state.

### Changes to existing studio files (kept minimal; MG-668 also registers a command)

- `studio_core.h`: declaration `void addProviderCommands(Registry& r);`; `Invocation` gains `ws::IdGenerator* ids` and
  `std::function<ws::UtcTime()> now` (set by `run`).
- `studio_core.cpp`: `kFlags` gains `i-agree`; one block copying the MG-685 options into params (strings; integer
  options as integers when all digits; `--max-cost-usd` as a number); `studio.provider.unavailable_in_cli` → 7 in
  `exitCodeFor` and `studioErrorCodes`; set `inv.ids`, `inv.now`.
- `studio_commands.cpp`: one call `addProviderCommands(r);`.
- `studio_audit.cpp`: `readAuditFile` moved out of the anonymous namespace, declared in `studio_audit_file.h`.
- docs/cli/README.md and docs/lab/reference/cli/studio-cli.md: the new exit-table row and the command lines;
  docs/lab/reference/cli/command-catalog.md regenerated; new docs/cli/provider-state.md.

### Tests

- `tests/cli/studio/provider/studio_provider_check.cpp` (mg_core_tests runner, links mg_studio_cli, every preset):
  modes `select`, `consent_flag`, `no_fallback` → core.r6_studio_provider_select, core.r6_studio_consent_flag,
  core.r6_studio_no_fallback. A test host whose `openProject` serves one MemoryWorkspaceStore per directory name.
- `tests/cli/studio/provider/provider_cli_check.cpp`: modes `cli` and `census` → cli.r6_studio_provider (midigenesis_ws
  on a temporary project; transcript build/.../r6_studio_provider/transcript.txt, copied with its sha256 to
  `.autonomy/evidence/MG-685/cli-transcript.txt`) and cli.r6_studio_provider_state_census (every case under
  `mg_repo_check offline-probe watch --allow-loopback --expect-exit N`).
- Fixtures: tests/cli/studio/provider/fixtures/*.mock.json (ok, timeout, refusal, malformed, uncertain); replay audits
  are recorded by the check programs in process (RecordingProvider with transcript over a scripted mock, auditToJson).
- Registration: tests/cli/studio/provider/provider.cmake included from tests/CMakeLists.txt.

## Assumptions

- A1 (reversible) Consent rows live in the workspace's per-project preference rows (MG-404) under scope `studio.consent`:
  the workspace has no consent table and the clarified answer forbids a CLI config file; no migration needed.
- A2 (conservative) The CLI consent gate also covers mock and replay (stricter than MG-486, which exempts mocks), so
  scripts exercise the same gate a live provider passes.
- A3 `provider send` is the one provider-capable command added here; without it nothing could prove exits 8, 9 and 10.
  Later provider commands (role run, song flow) reuse `dispatchProvider` and are picked up by the census through their
  catalog record (`side_effect: provider`) and first example.
- A4 `budget set` is added to `budget show|check`: experiments must set budget state explicitly and the ledger has no
  other CLI entry point.
- A5 The provider selection is per command, never stored (FR-004); `provider select` validates and describes it.
- A6 The mock script wrapper `mg.mock_script` v1 bundles the two existing MG-656 documents; it is not a cassette format.
- A7 Malformed reply = reply text that does not parse as a JSON object.
- A8 Out-of-process polling uses `mg_repo_check offline-probe watch` (MG-857): it samples the Windows owner-pid TCP and
  UDP tables every 5 ms (the same tables `Get-NetTCPConnection -OwningProcess` reads), without administrator rights.
  Launching PowerShell from a test is refused by the MG-868 portability guard for tests/** CMake files.
- A9 Session label default `studio`; role `studio`; provider profile `cli-mock` or `cli-replay`.
- A10 Exit codes: only the R6-061 table; `studio.provider.unavailable_in_cli` is mapped to 7 (an exact-code row ahead
  of the `studio.provider.*` family), as the clarification requires.
- A11 Agents build Release only (Ninja preset); the core-release build and tests are left to the lead's gate (B6).

## Known issues

- Consent rows are part of the project and travel with a portable archive (the preference rows are not excluded); a
  recipient's provider commands would see the sender's consent. LOW: only mock and replay scopes exist in this feature.
- The polling observer can miss a connection opened and closed between two 5 ms samples outside the proxy path (the
  probe's documented limit); the CLI has no network code at all, which is the primary guarantee.

- Analyze (LOW): FR-005 (no cassette format) has no task of its own; it holds by design (only mock scripts and session
  audits are read). The success outcome value `sent` is defined in data-model.md and the contract only.

## Project Structure

### Documentation (this feature)

```text
specs/685-mg-685-provider-consent-and-budget-commands-offline-def/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/studio-provider.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio_provider.cpp        new: rows, resolution, dispatch, consent, budget
src/cli/studio_provider.h          new: providerRequest, dispatchProvider (for later commands and tests)
src/cli/studio_audit_file.h        new: shared audit file reader declaration
src/cli/studio_core.h/.cpp         small hooks (options, flag, exit row, Invocation ids/now)
src/cli/studio_commands.cpp        one registration call
src/cli/studio_audit.cpp           reader moved out of the anonymous namespace
tests/cli/studio/provider/         check programs, fixtures, provider.cmake
docs/cli/provider-state.md         new user page
```

**Structure Decision**: single project; everything in the existing Qt-free mg_studio_cli library (collected by
src/cli/studio_sources.cmake; a re-configure is needed after adding the file).

## Complexity Tracking

None.
