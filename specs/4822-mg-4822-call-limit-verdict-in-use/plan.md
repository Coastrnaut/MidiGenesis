# Implementation Plan: The call-limit check and the rate-limit wait are used by the product (MG-4822)

**Branch**: `feat/mg-4822-call-limit-verdict` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4822-mg-4822-call-limit-verdict-in-use/spec.md`

## Summary

`studio role run` counts its requests at the provider and passes the count to MG-1363's check; the result shows it. The studio's AI connections switch on
MG-1363's hold, so the request after a rate limit waits as long as the provider asked, up to the connection's longest retry wait.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (Qt-free) for the check, the hold and the plan retry; Qt 6 for the provider factory and the studio

**Storage**: nothing new

**Testing**: CTest; the role command in-process with the mock provider; the hold through the real provider chain against a local stand-in server; the studio's
connection and its AI song tab offscreen; no real model

**Target Platform**: Windows x64 first; no platform code

**Project Type**: desktop app and command line with a library core

**Performance Goals**: none; the check is a comparison of counts

**Constraints**: no resend, no key change, no change to consent, approval or the classification of sent requests; MG-1363's defaults stay

**Scale/Scope**: at most 33 requests per role task

## Constitution Check

- I/II: the core stays Qt-free; no platform code. PASS
- III: the hold only delays a request that the person asked for; no silent switch, no automatic resend. PASS
- V/VI: every acceptance point has a test through the product's own route and a plant. PASS
- VII: the result holds counts and codes only. PASS
- Studio 2.0: the wait runs on the worker thread and can be cancelled. PASS

Re-checked after design: no violation; Complexity Tracking stays empty.

## Project Structure

### Documentation (this feature)

```text
specs/4822-mg-4822-call-limit-verdict-in-use/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/call-limit-and-wait.md
└── checklists/
```

### Source Code (repository root)

```text
src/mcp/studio/studio_roles.cpp                                     the count at the provider, the check, its output
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp             the refusal of a hold that is too long
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp   the option of a chain
src/gui/mainwindow.cpp                                              the studio's connections switch it on
include/midigenesis/ai/provider.h, src/gui/wait_notice.h            how long a request is held back, and the text that shows it
src/gui/ai_song_flow.cpp, composer_session.cpp, context_action_dialog.cpp, ai_connection.cpp   the three pages that show it
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp, src/gui/ai_song_flow.cpp   Retry this step after the refusal
tests/cli/studio/roles/                                             the command
tests/core_standalone/budget_limits_check.cpp, tests/gui/test_mg4822_rate_limit_wait.cpp, tests/qt/CMakeLists.txt   the wait
docs/cli/README.md, docs/guides/ai-composer.md                      one paragraph each
```

**Structure Decision**: the option sits in the provider factory because every studio connection is built there; `applySpendSafety` already sets the limits of
each of them.
