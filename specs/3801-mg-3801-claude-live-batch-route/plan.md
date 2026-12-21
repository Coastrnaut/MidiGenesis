# Implementation Plan: Live batch route to the Claude API

**Branch**: `feat/g-privacy-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3801-mg-3801-claude-live-batch-route/spec.md`

## Summary

A new Qt class implements the batch route of MG-1330 over the guarded transport that every provider adapter uses. The batch
sender asks the route for its retention statement and its address. The provider window keeps one sender for its session and
gets a send and a collect button.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Core and Network, only through the existing guarded transport; nothing new

**Storage**: none here; the batch record goes to the saver the window is given (MG-3802 supplies one)

**Testing**: QtTest through CTest with servers on 127.0.0.1; one core check program

**Target Platform**: Windows x64 (record); Linux and macOS development

**Project Type**: desktop application and libraries

**Performance Goals**: the window stays responsive while a batch request runs (it runs off the window's thread)

**Constraints**: network off by default; at most one submission per accepted offer; the core stays free of Qt and network

**Scale/Scope**: up to 100 requests in a batch; answers up to 64 KiB (submission, status) and 32 MiB (results)

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Offline, deterministic core | Pass: the core gets the statement and the rules, no network; the route is in the Qt library |
| III Optional integrations | Pass: off by default, opt-in, consent, key checks and limits; one refusal never picks another route |
| V Honest verification | Pass: stand-ins are named as such; no claim about the real provider; each test is shown to fail |
| VI No unsupported claims | Pass: the retention statement has its source and check date |
| VII Provenance and privacy | Pass: personal-data filter before the route, key never in messages, exact payload approval |

After Phase 1: unchanged.

## Project Structure

```text
specs/3801-mg-3801-claude-live-batch-route/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
  contracts/batch-route.md, checklists/requirements.md, checklists/network.md
include/midigenesis/qt/claude_batch.h, src/qt/claude_batch.cpp   the live route (new)
include/midigenesis/ai/batch_send.h, src/ai/provider/batch_send.cpp   retention and address rules, open amounts, new rules
include/midigenesis/ai/privacy.h, src/ai/consent/privacy.cpp     the batch retention statement
include/midigenesis/qt/payload.h, src/qt/payload.cpp             the preview of a batch
src/gui/provider_studio.h, .cpp                                  send and collect
docs/guides/privacy-security.md                                  what the window can do now
tests/qt/test_claude_batch_route.cpp                             AC-1 to AC-3 (new)
tests/core_standalone/batch_retention_check.cpp                  AC-4, the rule (new)
tests/gui/test_batch_control.cpp                                 AC-5 (new)
tests/core_standalone/batch_send_cases.h, tests/gui/test_uncached_counter.cpp   MG-1330 tests follow the new rules
```

**Structure Decision**: the route is its own file beside the Claude adapter and reuses its request and answer code. The
decisions stay in the core sender, so every route follows the same rules.
