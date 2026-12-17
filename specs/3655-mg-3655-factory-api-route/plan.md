# Implementation Plan: Claude API route for Create beside the CLI route

**Branch**: `feat/mg-3660-factory-route` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3655-mg-3655-factory-api-route/spec.md`

## Summary

A Qt-free route object in the core wraps one model provider (the studio's Claude API chain). Before each send it checks
the stop state and the per-song consent, reserves the worst case in an MG-1079 budget journal and writes an open call
record; it then sends once, settles the journal and closes the record. A spend refusal stops the route. A GUI adapter
makes it a verb transport (the MG-3589 seam), asks the per-song consent on the GUI thread, and is installed as the
`api` verb route while the person has chosen the Claude API. The verb seam gains named routes (`cli` first, then
`api`), so a chosen Claude Code that is not connected never falls to the API. The studio builds the route's chain with a
new provider entry point, `studio_verb_api`.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)

**Primary Dependencies**: mg_core (ai provider, budget journal, JSON, SHA-256), Qt 6 Widgets only in src/gui and src/qt

**Storage**: append-only JSON-lines files in the studio's AI data folder: `claude-api/budget-journal.jsonl`,
`claude-api/projects/<project hash>/calls.jsonl`, `claude-api/projects/<project hash>/consent.json`

**Testing**: mg_core_tests case `api_verb_route_check` (core), offscreen QtTest `test_api_verb_route` (GUI); scripted
mock provider only

**Target Platform**: Windows x64 (record), Linux and macOS development

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: route overhead below 50 ms per call outside the provider (two appends and one journal replay); a design target, not a measured criterion

**Constraints**: no outbound connection in tests; Qt-free core; one send per call; no key or request text in records

**Scale/Scope**: one call at a time per route session; records grow by two lines per call

## Constitution Check

- I. Native toolchains: C++ and CMake only; no new language. PASS.
- II. Local-first, offline core: the route lives in mg_core with no Qt and no network; the network stays in the existing
  Claude adapter behind the factory. Zero outbound connections unless the person chose the Claude API and consented.
  PASS.
- III. Safe optional integrations: provider consent (existing), per-song consent (new), journal reservation, the TLS and
  host allowlist and redaction of the existing chain; no silent fallback or switch; no automatic resend. PASS.
- V. Proportionate verification: core case plus one GUI case with the scripted mock. PASS.
- VI. Honest claims: mock records say `mock: true`; a mock never counts as a real model. PASS.
- VII. Privacy: records hold hashes, counts and labels only; no key, no request or reply text. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3655-mg-3655-factory-api-route/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/api-route-contract.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h     # route, options, preview, outcome, open-call scan, arm label, pooling check
src/ai/api_verb_route.cpp
include/midigenesis/qt/provider_factory.h   # ProviderEntryPoint::StudioVerbApi ("studio_verb_api")
src/qt/provider_factory.cpp
src/gui/ai_verb_transport.h                 # named verb routes (cli, api)
src/gui/cli_verb_transport.cpp              # installs the cli route through the named slot
src/gui/api_verb_transport.h/.cpp           # ApiRouteVerbTransport, installApiVerbTransport
src/gui/ai_connection.h/.cpp                # verb chain with studio_verb_api, the api route's install
tests/ai/budget/api_verb_route_check.cpp    # core case (mg_core_tests)
tests/core/CMakeLists.txt                   # registration
tests/gui/test_api_verb_route.cpp           # offscreen GUI case (globbed)
```

**Structure Decision**: core logic in mg_core so the batch runner (MG-3656) and the `gen` CLI can reuse it without Qt;
the GUI holds only the adapter and the consent dialog.

## Complexity Tracking

None.
