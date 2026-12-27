# Implementation Plan: Cost limits count enough

**Branch**: `feat/mg-5240-limits-count-enough` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5240-mg-5240-limits-count-enough/spec.md`

## Summary

Three corrections and one order of times; each limit then counts enough. (1) The rule that the key limit and the cost record use for an ending without usage becomes a closed list that knows whether the request went to
Claude's own address, and the window limit and the verb limit use it too. (2) The compatible client calls a usage "given" only with real counts; a single good count can only raise the booking. (3) The tool loop keeps the output tokens of each answer it sends back with thinking, and the one estimate function counts them. (4) A decision about a cost record and the calls after it keep their order when the computer's clock is set back (FR-014).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: mg_core without Qt for the rule, the limits, the estimate and the tool loop; Qt 6 Core for the compatible client

**Storage**: none changed

**Testing**: a new Qt-free check `core.mg5240_*`; new cases in `core.r6_multikey_*`, `core.api_verb_route`, `test_local_compatible`, `test_api_thinking_roundtrip` and `test_claude_batch_route`; one offscreen studio test `test_mg5240_failed_request_counts`

**Target Platform**: Windows x64; Linux and macOS as development platforms (no platform code)

**Project Type**: desktop application and command-line programs

**Performance Goals**: none; the thinking blocks are written to text once more for each estimate, as the tool calls are today

**Constraints**: offline; no new request, resend or switch; no new words; thinking stays private; estimates without thinking unchanged to the token

**Scale/Scope**: 10 source files and 7 headers (`provider.h`, `key_ring.h`, `resilience.h`, `budget.h`, `api_verb_route.h`, `claude.h`, `claude_batch.h`), 2 header fields, 4 small new functions (the higher amount, Claude's own address, the mark for an address, words that name the context), 1 test clock, 2 new test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: the rule and the estimate stay in mg_core without Qt |
| III. Modular engines, safe integrations | Pass: limits count enough; nothing more is sent, repeated or switched |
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
| `src/qt/claude_batch.cpp`, `submit` (ruling 458) | the outcome is `Refused` when nothing left, or when the shared rule says `Release` for the marked failure; otherwise `Unknown`, and `BatchSender` keeps the worst case as it does after a lost answer today. The internal answer keeps the whole failure for this |
| `include/midigenesis/ai/provider.h`, `ProviderFailure::usage`, `namesTokens` (FR-015, FR-016) | what the service said about the cost, in an error or in a refused answer; `failedResponse` hands it on. In memory only |
| `src/qt/claude.cpp`, `usageOf`; `src/qt/llm.cpp`, `readUsageAndModel`; `src/ai/provider/stream.cpp` (FR-004, FR-015, FR-016) | one reader of the usage for answers and errors in each client; input, cache written and cache read together at least 1; a refused whole answer and an error keep their counts with `reported` false, so they never lower a booking |
| `src/ai/keys/budget.cpp`, `recordResult` (FR-017) | hands the higher amount to the request's cost record also when the price isn't known |
| `src/ai/keys/key_ring.cpp`, `keyRingCostWithoutUsage`, and `BatchSender::book` (FR-016) | never `Release` when the error names a token |
| `src/ai/api_verb_route.cpp`, `startNewCostRecord` (FR-014) | the decision is dated at the later of now and the latest call it counts + 1 ms |
| `src/ai/api_verb_route.cpp`, `sendImpl` (FR-014) | the open line is dated at the later of now and the last decision about the song's record |
| `include/midigenesis/ai/api_verb_route.h`, `Options` | `nowForTest`, a clock for the tests; empty in the product |
| `docs/guides/ai-composer.md`, "The ledger" | its sentence "Error responses with no usage are counted as requests and assumed not billed" no longer holds for every error |

Unchanged on purpose: `spend_record.cpp` (it uses the shared rule already), `stream.cpp`, `provider_factory.cpp`, `claude_connect_service.cpp` (books nothing). The two exceptions of FR-002 stay in
`key_ring.cpp` (a cancel is always unclear there) and `llm.cpp` (`context.exceeds_configured`); no code for them here.

## Order and overlap

1. The branch feat/mg-4843-4802-gate10 has changed `budget.cpp`, `key_ring.cpp`, `api_verb_route.cpp` (settling) and `provider_budget.cpp`, and isn't fixed yet. No code here before the lead says that it is; then it is merged first.
   Its repairs (MG-4969) decide what is booked when usage was reported. This feature decides what is booked when it wasn't. In every place these are the two arms of one "if".
2. After the merge the four places of FR-001 are read again, because the settling code may have moved.
3. The outside reader reads the folder again before any code (tasks.md T025).
4. Four parts: O2 (with FR-013), O3, O4 and the clock (FR-014). Each has two commits: first its tests, with the fields and functions they need declared and used by nothing, then its change. So a red run is possible on the first commit and each part can be taken back alone. The order of the builds is the lead's; while the gate runs, only the syntax is checked.
5. The planted faults of T023 are written and wait. They run only after the owner has been asked.

## Where the code starts

State on 2026-12-27: the candidate of gate 10 (69ac74aed6) is merged (98a94e2ce4). It holds feat/mg-4843-4802-gate10. FR-013 and FR-014 came after the second outside reading; no outside reader has read them yet.

1. **Declare without using** (O2): `ProviderFailure::knownFree`; `namesContextLimit(message)` in `resilience.h`; in `claude.h` `isClaudeAddress(url)` (https, port 443, host by `classifyHttpRoute`) and a function that sets the mark on a failure for an address.
   Make `responseOf` in `claude_batch.cpp` callable from a test, with the address as its second argument, so that the marks of `errored`, `canceled` and `expired` can be tested without the network.
2. **Tests of O2, run red.** The pattern is `tests/ai/budget/unknown_model_price_check.cpp` (window, song, key and batch) and `costByTheNameCase` in `tests/ai/budget/api_verb_route_check.cpp` (verb). The stand-in must say `isMock() == false`, since the cost record books 0 for a mock. Retries of a 429 must be off in the
   table, and each row needs a fresh journal, because a spend refusal stops the verb route.
3. **Code of O2**: `key_ring.cpp:589`, `budget.cpp:854`, `api_verb_route.cpp:373` (the outcome text and the stop go by the failure's kind), `batch_send.cpp:436`, `claude.cpp:409`, `claude_batch.cpp:58` and `:147`, `resilience.cpp:207`.
4. **Older tests that expect 0 and will change**: `batch_other_model_check.cpp:101` and `batch_route_check.cpp:204` (an unmarked 500 in a batch), `test_claude_batch_route.cpp:273` (an errored result at an address on this computer), and the table in `multikey_check.cpp:579`.
5. Then O3 (`llm.cpp:803`), O4 (`toolloop.cpp`, `estimateInputTokensUpperBound` in `budget.cpp`) and the clock (`api_verb_route.cpp`), each with its tests first.

The build tree in w-4783 holds almost no compiler files, so the first build makes nearly everything that its named targets need. Note the free space before and after it.

`claude_batch.cpp:147` was an open question here. Ruling 458 answers it: the submission of a whole batch uses the same table (FR-013).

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
include/midigenesis/ai/provider.h, key_ring.h, resilience.h, budget.h, api_verb_route.h
include/midigenesis/qt/claude.h, claude_batch.h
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
