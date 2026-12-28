# Implementation Plan: Compose with an AI looks at the locks first

**Branch**: `feat/mg-4883-compose-locks-g12` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4883-mg-4883-compose-locks-each-request/spec.md`

## Summary

At the press both ways of Compose ask MG-4740's `lockInTheWayOfSend` for a whole new song. The job's provider chain carries the same question as the last
question of each request (MG-4749). A refusal ends the plan with `compose.locked`; no offline plan takes its place.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (planners, lock rule, no Qt); Qt 6 for the window and the provider chain

**Storage**: none new; kept answers as in MG-4802

**Testing**: CTest with Qt Test, offscreen; stand-in models only

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop studio over one core library

**Performance Goals**: none new; the question looks at the locks of one open song a few times per request

**Constraints**: request bytes, consent, budget and network paths unchanged; the window's song is read only in the window's thread

**Scale/Scope**: one window, two planners, one chain function; about 60 lines and one test file

## Constitution Check

*GATE: passed before Phase 0; checked again after Phase 1 with the same result.*

- **I, II**: C++20; the core gets a code and a text field, no Qt.
- **III**: fewer requests, never more; the refusal is shown, nothing falls back silently. Offline stays the default.
- **IV, V**: the lock rule is the one of the commit; each check has a test that turns red without it.
- **VI, VII**: no quality claim; a message names locked parts, never the person's reason of a lock.

No violation; Complexity Tracking is empty.

## Project Structure

```text
specs/4883-mg-4883-compose-locks-each-request/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/compose-locks.md   # the order of the questions, the code, the words
├── checklists/
└── tasks.md

include/midigenesis/ai/ai.h, src/ai/ai.cpp                    # kComposeLockedCode; the text planner stops on it
src/ai/provider/structured.cpp, src/ai/provider/provider.cpp  # the structured planner stops on it; the adapter passes it on
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp  # ProviderChain::stateLastCheck
src/gui/mainwindow.cpp, src/gui/mainwindow.h                  # the question at the press and for the job; the text at the end
tests/gui/test_mg4883_compose_asks_locks.cpp                  # both ways, through the Compose wizard
tests/gui/test_mg4802_paid_plan_kept.cpp                      # one case locks during the request, since a locked song isn't asked for
```

**Structure Decision**: the chain gives its question to each request that brings none, as it does with the statement about private parts (MG-4338). The planners
build their requests themselves, and so both of them and their second requests are covered by one line per way.

## Phases

1. The code and the end of the planners.
2. The chain's question.
3. The window: press, job, text.
4. Tests and planted faults.

Built anew on 6ce317f03b from the list in ruling 471. The save question before each request (MG-4707) isn't part of it.
