# Implementation Plan: The last request a role can pay for asks for its answer

**Branch**: `feat/mg-4950-last-request-answers` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4950-mg-4950-last-allowance-answers/spec.md`

## Summary

`askProvider` (`src/orchestration/roles/role.cpp:486`) tells the tool loop that a tool round needs one allowance. It becomes two. The loop also counts a reply without usage as the whole limit of its request, as the role's budget guard already does. A saved reply of a stored loop is used whatever the new rule says.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new

**Storage**: none new; stored loops of MG-494 and MG-611 are read as they are

**Testing**: CTest; `core.role_tool_use`, `test_composer_session`

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none; one more number per reply

**Constraints**: `mg_core` never links Qt; with two allowances left every request keeps its bytes

**Scale/Scope**: two source files, one log text, one sentence of the guide

## Constitution Check

- I Native toolchains: no platform code. Pass.
- II Local-first, Qt-free core: the change is in `mg_core`, without Qt. No connection. Pass.
- III Providers, resend, budgets: no new request, no resend, no higher limit; a paid request is used better. Pass.
- IV MIDI: not touched. Pass.
- V Verification: tests with a stand-in and planted faults P1 to P4. Pass.
- VI, VII: no claim about real models; no new data. Pass.
- After the design: unchanged. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4950-mg-4950-last-allowance-answers/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── contracts/tool-round-rule.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/orchestration/roles/role.cpp                 the minimum: two allowances
src/ai/provider/toolloop.cpp                     unreported replies counted; saved replies kept
include/midigenesis/ai/toolloop.h                comments of the options
src/orchestration/coordinator.cpp                the log text
docs/guides/ai-composer.md                       one sentence
tests/core_standalone/role_tool_use_check.cpp    new rows; three rows of MG-4554 get other numbers
tests/gui/test_composer_session.cpp              a session with a little more than one allowance left
```

**Structure Decision**: the rule stays where MG-4554 put it.

## Design

- **The minimum** (FR-001, FR-002): `opts.minToolCallTokens = 2 * req.maxTokens` as a 64-bit number. `budgeted()` in the loop does the rest: it removes the tools and cuts the limit to what is left.
- **Replies without usage** (FR-003): only where `withholdOnUnreportedUsage` is off, which is the role path. The loop adds the limit of the request that was sent. `out.usage` stays the sum of reported tokens. Other callers of the loop are unchanged.
- **Saved replies** (FR-005): when a reply came from the store and holds tool calls, the loop treats the tools as offered. The mark and the log line about withheld tools are taken back for this request, because they were not withheld when it was sent.
- **The log text** (FR-007): "tools withheld: less than two turns of output tokens were left, so the request went without tools and asked for the answer".

## Planted faults

| Plant | Change | Test that turns red |
|---|---|---|
| P1 | the minimum is one allowance, as today | `core.role_tool_use`, `backlog.mg_4950.ac01` |
| P2 | a reply without usage isn't counted | `core.role_tool_use` |
| P3 | a saved tool call is refused under the new rule | `core.role_tool_use` |
| P4 | tools are left out already below three allowances | `core.role_tool_use` |

## Order with other branches

No other running branch is known to change these places. The specification of MG-4554 isn't edited; `spec.md` says which sentence of it is replaced.

## Complexity Tracking

No violations.
