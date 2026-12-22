# Implementation Plan: Clear key problems, error remedies and a setup summary before connecting (MG-1303)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

1. **Connect presentation (AC-1)**, Qt-free in claude_connect.h: `ConnectProblem { None, Key, KeyCustody, Connection,
   Cancelled }` and `ConnectPresentation connectPresentation(const ConnectError&)` with `keepDialogOpen` and an optional
   `ProviderFailure statusFailure` (the only thing a host may pass to `ConnectionStatusMachine::failed`, connection_status.h).
   Key: KeyFormat, ConsentMissing, InvalidKey, NoAccess, NoModels, NoOpus, PinnedUnavailable. KeyCustody: StoreFailed.
   Connection: Network, RateLimited, ProviderError, Malformed (statusFailure set from kind and HTTP status, no message
   text). Cancelled: nothing. Today `ConnectClaudeDialog::onChecked`/`showResult` (src/gui/connect_claude_dialog.cpp:204)
   decides alone; wiring it to this rule is a GUI split.
2. **Provider error notice (AC-2)**, Qt-free in resilience.h: `RemedyKind { Billing, Overload, RateLimit, Key,
   Permission, Network, Timeout, Request, Other }` and `ProviderErrorNotice providerErrorNotice(const ProviderFailure&)`
   (title, remedyKind, remedy, httpStatus). SpendLimit → Billing ("Add credit or check billing and spend limits in the
   Claude Console. MidiGenesis does not resend the request."), Overloaded → Overload ("Claude is overloaded right now.
   Try again later or work offline; MidiGenesis does not resend the request by itself."); every other kind takes
   `adviseFailure(f)` (src/ai/provider/resilience.cpp:97) title and remediation with its kind mapped. `adviseFailure` is
   unchanged. Showing the notice in the studio window is a GUI split.
3. **Setup summary before enabling the Claude Code route (AC-3)**, mg_qtsupport in cli_studio_route.h:
   `CliSetupSummary setupSummary() const` (work folder = `program()->workRoot` or `QDir::tempPath()`, the same rule as
   src/qt/claude_cli.cpp:175; program path and version; `buildCliArgs` of a `CliInvocation` with the route's model and
   effort and the system text replaced by `<system text>`, plus the stdin placeholder `<prompt>`; `sha256` of the
   canonical text), `Status confirmSetup(const std::string& sha256)` (refuses a stale fingerprint with
   `cli.route.setup_not_shown`), and `choose(true)` refusing with `cli.route.setup_not_shown` unless the current summary
   was confirmed. The confirmation (`setup_confirmed: {sha256, at}`) is saved with the route settings and logged.
   `choose(false)` never needs it; a stored `chosen: true` without the field stays on (old route).
   The panel showing the summary (src/gui/cli_route_settings_panel.cpp `setChosen`, :128) is a GUI split.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core ai (`claude_connect.h`, `resilience.h`, `connection_status.h`, `claude_cli.h`
`buildCliArgs`); mg_qtsupport (`cli_studio_route.h`)
**Storage**: the route settings file gains an optional `setup_confirmed` object (written only when set); nothing else
**Testing**: `backlog.cap_0017.ac01_show_key_without_model_access_key_pr` and
`backlog.cap_0017.ac02_show_remedy_provider_error_type` = program `connect_presentation_check`
(tests/core_standalone/connect_presentation_check.cpp, modes `ac01`, `ac02`) in tests/privacy_provider.cmake;
`backlog.cap_0017.ac03_show_target_workspace_command_before` = Qt test `cli_setup_summary_check`
(tests/qt/cli_setup_summary_check.cpp, fake Claude Code via tests/qt/claude_cli_test_util.h) in tests/qt/CMakeLists.txt.
Regression and updated callers of `choose(true)`: tests/qt/test_claude_cli_studio_route.cpp,
tests/qt/test_claude_cli_live_guard.cpp, tests/gui/test_cli_send_preview.cpp, tests/gui/test_proof_d_cases.cpp, tests/qt/test_claude_cli_usage_reader.cpp (each
confirms the summary first); `backlog.cap_0014.*` and existing resilience/connection-status tests unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: none
**Constraints**: zero outbound connections and no program start in tests (planted results; the fake program is never
started by the summary); no prompt, key or variable value in the summary or notices
**Scale/Scope**: about 200 lines, two test programs, five test files updated for the new confirmation step

## Constitution Check

- II/III Offline core, safe integrations: no request, no start; the opt-in route stays opt-in and is now also
  explained before it is on; no silent fallback (connection problems still reach the status as today). PASS
- VII Privacy: notices and summary carry codes, kinds, paths of the program and folder only. PASS
- V Proportionate verification: one program for the core rules, one Qt test for the route, callers updated. PASS
- Qt-free core: presentation and notice in mg_core. PASS

Post-design re-check: PASS (the route change is a stricter opt-in; existing on-state kept).

## Project Structure

### Documentation (this feature)

```text
specs/1303-mg-1303-privacy-provider-provider-keys-and-connection-musician-prese/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/presentation-and-setup.md
└── checklists/requirements.md, checklists/presentation.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_connect.h, src/ai/provider/claude_connect.cpp   # ConnectProblem, connectPresentation
include/midigenesis/ai/resilience.h, src/ai/provider/resilience.cpp           # RemedyKind, providerErrorNotice
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp        # setupSummary, confirmSetup, choose gate
tests/core_standalone/connect_presentation_check.cpp, tests/privacy_provider.cmake
tests/qt/cli_setup_summary_check.cpp, tests/qt/CMakeLists.txt
tests/qt/test_claude_cli_studio_route.cpp, tests/qt/test_claude_cli_live_guard.cpp,
tests/gui/test_cli_send_preview.cpp, tests/gui/test_proof_d_cases.cpp,
tests/qt/test_claude_cli_usage_reader.cpp                                    # confirm the summary before choose(true)
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

Shared with: MG-1302 (`keyCustodyChoices` in the same header; `StoreFailed` is a KeyCustody problem here, matching its
plan), MG-1301 (no shared function), MG-1300 (claude_connect.h; its functions unchanged), MG-3588 (route owner; the
new confirmation narrows `choose(true)`), tests/privacy_provider.cmake (sibling blocks of MG-1320, MG-1321 and others).

**Structure Decision**: rules in the core, one gate in the route; the dialogs only display.

## Splits (GUI, studio window slot, new ids needed)

- Connect dialog uses `connectPresentation` (keep open; pass `statusFailure` only when set) in
  src/gui/connect_claude_dialog.cpp and src/gui/ai_connection_wiring.cpp.
- Provider error notice widget shows `providerErrorNotice` (title, remedy) where provider failures surface.
- Claude Code settings panel shows `setupSummary()` and calls `confirmSetup` before `choose(true)`
  (src/gui/cli_route_settings_panel.cpp).

## Complexity Tracking

None.
