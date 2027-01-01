# Implementation Plan: The cost that is shown and booked is the true one

**Branch**: `feat/mg-4842-costs-true` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4842-mg-4842-costs-shown-and-booked-are-true/spec.md`

## Summary

Five small repairs at the places where a cost is worked out: a failure says whether the answer had begun, and the AI verbs then keep the amount set aside; the
plan step prices the very request it would send; a long Haiku 5.5 request has no known cost; the song's record and the audit price an answer by one shared rule;
the AI verbs book a declined answer and name the currency.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core without Qt for the arithmetic; Qt 6 Widgets for the plan step

**Storage**: no new record; the audit export gets one optional key

**Testing**: CTest; core checks for the amounts, Qt Test offscreen for the stream and the plan step; stand-in models only

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop studio over one core library

**Performance Goals**: none; the line of the plan step builds one request text when it is shown

**Constraints**: request bytes, consent, budget order and network paths unchanged; the golden audit export unchanged

**Scale/Scope**: nine source files, about 150 lines, plus tests

## Constitution Check

*GATE: passed before Phase 0; checked again after Phase 1 with the same result.*

- **I, II**: C++20; the shared rules are in the Qt-free core.
- **III**: no request more than before; a long Haiku request without a known cost is refused like any unpriced one. No price is shipped.
- **IV, V**: no change to locks or commits; each repair has a test that turns red without it.
- **VI, VII**: amounts are labelled as estimates; no private text in a message.

No violation; Complexity Tracking is empty.

## Project Structure

```text
specs/4842-mg-4842-costs-shown-and-booked-are-true/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/true-costs.md      # rules, wording, the export key
├── checklists/
└── tasks.md

include/midigenesis/ai/provider.h, src/ai/provider/stream.cpp   # ProviderFailure::answerStarted
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp         # Haiku limit, isDatedVersionOf, estimateServedCost
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp  # begun answer, declined answer, currency
src/workspace/provider_budget.cpp                               # the song's record
src/ai/consent/audit.cpp, src/ai/consent/audit_cost.cpp         # the export and the cost review
src/gui/ai_song_flow.h (+ .cpp), src/gui/ai_connection.cpp (+ .h), src/gui/studio_shell.cpp  # the plan step

tests/core_standalone/mg4842_true_costs_check.cpp   # Haiku limit, dated names, the song's record, the session's counter, the audit
tests/ai/budget/api_verb_route_check.cpp            # begun and declined answers, currency
tests/qt/test_streaming_claude.cpp                  # a real stream sets answerStarted, a status before it doesn't
tests/gui/test_mg4280_compose_limits.cpp            # the window: the shown amount and the amount set aside
```

**Structure Decision**: every rule about a price lives in budget.h, so the record, the counter and the audit can't differ. The plan step gets the request from the flow
and the amount from `preflightEstimate`, the function that the reservation uses.

## Phases

1. Shared rules in the core.
2. The AI verbs (stories 1 and 5).
3. The record and the audit (story 4).
4. The plan step (story 2); its sentence in a commit of its own.
5. Planted faults.
