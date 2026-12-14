# Implementation Plan: Claude Code CLI as an opt-in, announced studio backend

**Branch**: `feat/mg-3588-3592-proof-d` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

Add a studio entry point (`studio_claude_cli`) that the provider factory accepts for the existing Claude Code CLI
provider (MG-1208/1209), and put a guard in front of every send: consent per project (CLI version + model), a usage guard
on person-entered readings (5-hour pause, weekly stop at 79%, unknown or stale refusal), an optional personal call cap and,
in proof runs only, a durable 24-send proof budget (D 4, B 6, E 4, C 10), a
`--bare` refusal, a size limit and a per-call record in the project's provider audit. The guard's decisions are a Qt-free
pure function so they can be tested without the GUI; the studio shows the preview and asks for Send.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core (new Qt-free `ai/cli_send_guard`), mg_qt (provider factory, CLI provider, consent),
mg_gui (AI settings choice, consent dialog wording, send preview), mg_workspace (provider audit port)
**Storage**: studio settings (pause limit, personal cap, proof run); per-user append-only proof budget
(`proof-budget.jsonl`); project provider audit (call records); project folder (raw
reply text, excluded from the portable archive)
**Testing**: CTest; Qt-free `core.cli_send_guard`; Qt tests `qt.claude_cli_studio_entry` (factory), extended
`test_claude_cli_provider` (record fields, `--bare` refusal); GUI `gui.cli_send_preview` (offscreen); all with the fake
claude (`tests/tools/fake_claude_cli.cpp`). Written in this feature, run by the agent's targeted tests.
**Target Platform**: Windows x64 of record; Linux and macOS compile
**Project Type**: desktop application + libraries
**Performance Goals**: the guard decides in under 1 ms; the preview opens in under 1 s for a 400,000-byte request
**Constraints**: no real call in any test; no credential reads; API and offline paths byte-identical
**Scale/Scope**: one send at a time per studio; no default cap; proof budget 24 in proof runs

## Constitution Check

- I Native toolchains: pass (C++/CMake only).
- II Offline, deterministic core: pass. The guard is pure; nothing connects without consent and Send.
- III Safe optional integrations: pass. Opt-in, announced, no silent fallback, consent recorded (owner amendment
  2026-12-13).
- V Test-first: pass. Refusal tests listed in the contract before the code.
- VI Honest claims: pass. Mock replies are marked mock (existing `isMock`).
- VII Privacy: pass. Names and hashes only in logs; raw reply excluded from the archive by default.
- Qt-free mg_core: pass. The guard lives in mg_core without Qt; the provider stays in mg_qt.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3588-mg-3588-studio-cli-backend/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli-send-guard.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/cli_send_guard.h        NEW  Qt-free guard: readings, limits, personal cap, proof budget, decision codes
src/ai/cli_send_guard.cpp                      NEW
include/midigenesis/qt/provider_factory.h      EDIT ProviderEntryPoint::StudioClaudeCli
src/qt/provider_factory.cpp                    EDIT accept the CLI for studio_claude_cli (lines 230-232), name the entry
src/qt/claude_cli_provider.cpp                 EDIT refuse `--bare` (cli.flag_forbidden); record usage readings, call
                                                    number, project id, outbound and reply hashes
include/midigenesis/qt/claude_cli.h            EDIT ClaudeCodeCliConfig: guard hook, project id
src/gui/ai_connection.cpp                      EDIT ProviderChoice::ClaudeCodeCli (opt-in, never default), route
src/gui/ai_settings_page.cpp                   EDIT choice, pause limit, personal cap, proof run, withdraw consent
src/gui/consentdialog.cpp                      EDIT CLI wording (subscription, what is sent, usage guard)
src/gui/cli_send_preview.cpp/.h                NEW  preview: outbound text, model, readings entry, calls left, Send/Cancel
src/gui/connection_status_indicator.cpp        EDIT "Claude Code (subscription)" + CLI version
tests/core/test_cli_send_guard.cpp             NEW  core.cli_send_guard
tests/qt/test_claude_cli_provider.cpp          EDIT record fields, --bare refusal
tests/qt/test_claude_cli_studio_entry.cpp      NEW  qt.claude_cli_studio_entry
tests/gui/test_cli_send_preview.cpp            NEW  gui.cli_send_preview (offscreen)
tests/test-audit.tsv                           EDIT audit rows for the new tests
```

**Structure Decision**: guard logic in mg_core (testable in the core suite), process and consent in mg_qt, views in
mg_gui. No MCP change: the route attaches no tools.

## Complexity Tracking

None.
