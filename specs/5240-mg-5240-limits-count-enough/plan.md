# Implementation Plan: Cost limits count enough

**Branch**: `feat/mg-5240-limits-count-enough` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5240-mg-5240-limits-count-enough/spec.md`

## Summary

Three corrections; each limit then holds what was set. (1) The rule that the key limit and the cost record use for an ending without usage becomes a closed list that knows whether the request went to
Claude's own address, and the window limit and the verb limit use it too. (2) The compatible client calls a usage "given" only with real counts; a single good count can only raise the booking. (3) The tool loop keeps the output tokens of each answer it sends back with thinking, and the one estimate function counts them.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: mg_core without Qt for the rule, the limits, the estimate and the tool loop; Qt 6 Core for the compatible client

**Storage**: none changed

**Testing**: a new Qt-free check `core.mg5240_*`; new cases in `core.r6_multikey_*`, `core.api_verb_route`, `test_local_compatible`, `test_api_thinking_roundtrip` and `test_claude_batch_route`; one offscreen studio test `test_mg5240_failed_request_counts`

**Target Platform**: Windows x64; Linux and macOS as development platforms (no platform code)

**Project Type**: desktop application and command-line programs

**Performance Goals**: none; the thinking blocks are written to text once more for each estimate, as the tool calls are today

**Constraints**: offline; no new request, resend or switch; no new words; thinking stays private; estimates without thinking unchanged to the token

**Scale/Scope**: 10 source files and 5 headers (`provider.h`, `key_ring.h`, `resilience.h`, `budget.h`, `claude.h`), 2 header fields, 3 small new functions (the higher amount, Claude's own address, words that name the context), 2 new test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: the rule and the estimate stay in mg_core without Qt |
| III. Modular engines, safe integrations | Pass: limits hold what was set; nothing more is sent, repeated or switched |
| IV. Verified MIDI correctness | Pass: no musical data changes |
| V. Proportionate, honest verification | Pass: red tests first, one planted fault for each condition |
| VI. No unsupported claims | Pass: research.md says that the pages don't state the billing of failed normal requests |
| VII. Privacy | Pass: only a number is kept, in memory; no content of the thinking is read out |
| Studio 2.0 durable composition and human control | Pass: the person's limit holds; notes made so far are kept |

After design: unchanged, no violation.

## Design

| Place | Change |
|---|---|
| `include/midigenesis/ai/provider.h`, `ProviderFailure` | `bool knownFree = false`, last field: the service is known not to bill this failure. In memory only |
| `src/qt/claude.cpp` and `src/qt/claude_batch.cpp` | set `knownFree` on a status 400 and on an `errored` result of a batch (never on a cancelled or expired one), from the address the request went to (research.md R6) |
| `src/ai/provider/resilience.cpp`, `classifyHttpError` | sets `knownFree` on a 400 of a compatible address whose code or words name the context. The kind and the words for the person stay |
| `src/ai/keys/key_ring.cpp`, `keyRingCostWithoutUsage` | a refusal and a spend refusal are `Release` only with a status of the closed list: 401, 402, 403, 404, 413, 429; 400 when `knownFree`, or when the kind is spend limit |
| `src/ai/keys/budget.cpp`, `BudgetedProvider::recordResult` | the 0 branch asks the shared rule instead of `httpStatus >= 400`; an answer with one good count books the higher amount (research.md R3), and the request's cost record gets this amount as its worst case |
| `src/ai/keys/budget.cpp`, `estimateInputTokensUpperBound` | adds the missing part of each returned answer (research.md R4) |
| `src/ai/api_verb_route.cpp`, `settleFor` | books 0 exactly when the shared rule or `failedBeforeSending` says 0 ("too long" included), then `SpendRefused`, `RateLimited` or `NotSent` by kind; otherwise `Uncertain`. The words for a spend refusal are chosen by the failure's kind |
| `src/ai/api_verb_route.cpp`, `src/ai/keys/key_ring.cpp`, `src/workspace/provider_budget.cpp`, `src/ai/provider/batch_send.cpp`, where the answer is booked | an answer with one good count: the higher amount when it is above the worst case, in the same place and manner as ruling 455's |
| `include/midigenesis/ai/provider.h`, `ChatTurn` | `std::int64_t answerTokens = 0`, last field |
| `src/ai/provider/toolloop.cpp`, two places | sets it beside `contentBlocks` |
| `src/qt/llm.cpp`, usage of the compatible answer | strict counts (research.md R3) |
| `src/ai/provider/batch_send.cpp`, `BatchSender::book` | a failed request books 0 when `knownFree`; otherwise it asks the shared rule. The comment names the page |
| `docs/guides/ai-composer.md`, "The ledger" | its sentence "Error responses with no usage are counted as requests and assumed not billed" no longer holds for every error |

Unchanged on purpose: `spend_record.cpp` (it uses the shared rule already), `stream.cpp`, `provider_factory.cpp`, `claude_connect_service.cpp` (books nothing). The two exceptions of FR-002 stay in
`key_ring.cpp` (a cancel is always unclear there) and `llm.cpp` (`context.exceeds_configured`); no code for them here.

## Order and overlap

1. The branch feat/mg-4843-4802-gate10 has changed `budget.cpp`, `key_ring.cpp`, `api_verb_route.cpp` (settling) and `provider_budget.cpp`, and isn't fixed yet. No code here before the lead says that it is; then it is merged first.
   Its repairs (MG-4969) decide what is booked when usage was reported. This feature decides what is booked when it wasn't. In every place these are the two arms of one "if".
2. After the merge the four places of FR-001 are read again, because the settling code may have moved.
3. The outside reader reads the folder again before any code (tasks.md T025).
4. Three commits, one each for O2, O3 and O4, so that each can be read and taken back alone. In each: the tests first, built and run on the code before the change (red log), then the change (green log). A field or function that a test needs is declared before the red run, and nothing uses it yet.
5. The planted faults of T023 are written and wait. They run only after the owner has been asked.

## Where the code starts

State on 2026-12-27: the folder is corrected after the second reading, a604e00315 is merged (82e9b5b51e), and no code file is changed yet. If feat/mg-4843-4802-gate10 has moved, merge it again first.

1. **Declare without using** (O2): `ProviderFailure::knownFree`; `namesContextLimit(message)` in `resilience.h`; in `claude.h` `isClaudeAddress(url)` (https, port 443, host by `classifyHttpRoute`) and a function that sets the mark on a failure for an address.
   Make `responseOf` in `claude_batch.cpp` callable from a test, with the address as its second argument, so that the marks of `errored`, `canceled` and `expired` can be tested without the network.
2. **Tests of O2, run red.** The pattern is `tests/ai/budget/unknown_model_price_check.cpp` (window, song, key and batch) and `costByTheNameCase` in `tests/ai/budget/api_verb_route_check.cpp` (verb). The stand-in must say `isMock() == false`, since the cost record books 0 for a mock. Retries of a 429 must be off in the
   table, and each row needs a fresh journal, because a spend refusal stops the verb route.
3. **Code of O2**: `key_ring.cpp:589`, `budget.cpp:854`, `api_verb_route.cpp:373` (the outcome text and the stop at 1383 and 1392 go by the failure's kind), `batch_send.cpp:436`, `claude.cpp:409`, `claude_batch.cpp:58`, `resilience.cpp:207`.
4. **Older tests that expect 0 and will change**: `batch_other_model_check.cpp:101` and `batch_route_check.cpp:204` (an unmarked 500 in a batch), `test_claude_batch_route.cpp:273` (an errored result at an address on this computer), and the table in `multikey_check.cpp:570`.
5. Then O3 (`llm.cpp:803`) and O4 (`toolloop.cpp`, `estimateInputTokensUpperBound` in `budget.cpp`), each with its tests red first and its own commit.

The build tree in w-4783 holds almost no compiler files, so the first build makes nearly everything that its named targets need. Note the free space before and after it.

Open question, not part of the tasks: `claude_batch.cpp:147` takes every status from 400 to 499 except 408 for a refused submission of a whole batch and books nothing, also for 409, 422, 499 and a plain 400 from another address. FR-001 names four places, and this isn't one of them. The lead decides whether it belongs here.

## Project Structure

### Documentation (this feature)

```text
specs/5240-mg-5240-limits-count-enough/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/cost-decision.md
└── checklists/requirements.md, cost.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h
src/ai/keys/key_ring.cpp, budget.cpp
src/ai/api_verb_route.cpp
src/ai/provider/toolloop.cpp, batch_send.cpp, resilience.cpp
src/workspace/provider_budget.cpp
src/qt/llm.cpp, claude.cpp, claude_batch.cpp
tests/core_standalone/cost_counts_enough_check.cpp        (new)
tests/gui/test_mg5240_failed_request_counts.cpp           (new)
tests/ai/multikey/multikey_check.cpp, tests/ai/budget/api_verb_route_check.cpp
tests/unit/test_resilience.cpp
tests/qt/test_local_compatible.cpp, test_api_thinking_roundtrip.cpp, test_claude_batch_route.cpp
docs/guides/ai-composer.md, docs/architecture/README.md
```

**Structure Decision**: existing single project; no new library or module.

## Complexity Tracking

No violation to justify.
