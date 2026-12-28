# Converge: MG-5240, cost limits count enough

**Reader**: an outside reader who wrote neither the code nor the spec. The same reader found O2 to O4 and read the folder three times before, so not a fresh eye on whether they are faults.
**Date**: 2026-12-27
**Read at**: ca42fe21934a363908f7ecd77e81476ee95fbb38. The commits after it change no code: f350f893b7 (ticks) and b6f75170ce (tests/test-audit.tsv).
**How**: reading only. The reader built and ran nothing.

## Verdict

**Converged in code: every requirement is met, and no unbuilt work is left.** Still open are proofs, not code:

- **T022**: the install test `cli.r8_install_tree_offline` is red in `wide-test.log`.
- **T023 and T036**: the planted faults. SC-007 (nothing leaks) and SC-012 (the clock) get their full proof only there.
- Three tests hold fewer rows than their tasks name (T004, T013, T032). The rows are listed under "Open points". Each one is shown by another test, so no requirement depends on them.

## Sources

Logs in `C:/GIT/MidiGenesis-tmp/mg5240-run/`:

- **Green**: `green2-test.log`, ca42fe2193, 43 of 43 passed.
- **Red, before each change**: `red1-O2-test.log` (c38bfc7ba6), `red2-O3-test.log` (d013663a25), `red3-O4-test.log` (2b4d599a4c), `red4-US4-test.log` (265fed3476), `red5-P1P3-test.log` (dada06f82e), `red6-462-test.log` (614cb34257).
- **Wide**: `wide-test.log`, ca42fe2193: 2 of 4668 failed, 4 were skipped. One of the two, `cli.r6_ws_starts_without_qt_path`, only lacked the Qt files beside the program and passes in `deploy-test.log`. The other is T022.
- **Paid test client**: `paid-test.log`, 12 of 12. `test_real_validation_connect` was left out on purpose (key store).

Short names: *endings*, *limits*, *estimate*, *clock*, *verb* = `core.mg5240_endings`, `_limits`, `_estimate`, `_cost_record_clock`, `_cost_without_usage`.
*Studio* = `test_mg5240_failed_request_counts`. "By reading" means that no test shows it.

## Requirements

| Id | Result | Where | Shown by |
|---|---|---|---|
| FR-001 | met | `keyRingCostWithoutUsage` (key_ring.cpp), asked by budget.cpp, api_verb_route.cpp `settleFor`, spend_record.cpp | endings: one table through all four places |
| FR-002 | met | `refusedFree` (key_ring.cpp); `markKnownFree`, `isClaudeAddress` (claude.cpp); `classifyHttpError` (resilience.cpp); `BatchSender::book` | endings, with both exceptions; test_claude_batch_route `claudeAddress`, `knownFreeMark`; test_resilience. The one line that marks a normal request at Claude's own address: by reading |
| FR-003 | met | budget.cpp `recordResult`; api_verb_route.cpp | endings: a declined answer books its usage; a spend refusal with a usage keeps the worst case for the verbs |
| FR-004 | met | llm.cpp `readUsageAndModel`; claude.cpp `usageOf`; stream.cpp `readUsage`; `worstCaseWith` (budget.cpp) | test_local_compatible `brokenUsageIsNotGiven`; `usageNeedsBothCounts` in test_claude_messages and test_stream; limits: one good count in the window, song, verb, key, request record and batch |
| FR-005 | met | llm.cpp `readUsageAndModel` | test_local_compatible `reasoningCountDecidesNothing` |
| FR-006 | met | budget.cpp | test_local_compatible `noPriceAddsNoCost`; limits, the server without a price. Green before the change too |
| FR-007 | met | budget.cpp `estimateInputTokensUpperBound`; toolloop.cpp, two places | estimate |
| FR-008 | met | the same function | estimate: the numbers 38 and 116, also right in `red3-O4-test.log`, before the change |
| FR-009 | met | every reserve, preview and limit calls the same function (search over src) | estimate: preview, window, song, key and request record show one number |
| FR-010 | met | `answerTokens` is read only by the estimate (search over src and include: three places set or read it) | test_api_thinking_roundtrip `answerTokensOnlyForTheEstimate`: body, fingerprint, audit with transcript. The song folder: by reading. Faults k, l and m are still to come |
| FR-011 | met | no send, repeat or switch was added | limits: sends after 429, 500, 529 and 400; core.r6_multikey_no_resend; core.retry_policy_standalone (wide) |
| FR-012 | met | no sentence for the person was added or changed in src (by reading of the whole diff) | endings: the window's two reasons; verb: outcome and text; studio: the parts of the limit's sentence |
| FR-013 | met | claude_batch.cpp `batchNotTaken`, `submit` | test_claude_batch_route `submissionNotTaken` (19 statuses, both addresses), `uncertainIsNotResent`, `requestErrorIsRefused` |
| FR-014 | met | api_verb_route.cpp `decisionTime`, `sendImpl` | clock |
| FR-015 | met | llm.cpp `refused`; claude.cpp `malformed`; stream.cpp `keepCounts` | `aRefusedAnswerKeepsItsCounts` in test_local_compatible (4 kinds), test_claude_messages (2) and test_stream (2) |
| FR-016 | met | `namesTokens` in key_ring.cpp and batch_send.cpp; both clients set the usage of an error to "not given" | limits `errorsThatNameTokens`; `anErrorCanNameItsUsage` in test_claude_messages and test_local_compatible; endings: a batch item with a token |
| FR-017 | met | budget.cpp `recordResult`, `aboveHeld` | limits `unknownPriceAboveTheWorstCase` |

## Success criteria

All green lines are in `green2-test.log`.

| Id | Result | Green | Red before the change |
|---|---|---|---|
| SC-001 | met | #591 endings | red1: endings, for example "Claude 409, key", "compatible 400, verb" |
| SC-002 | met | #592 limits; #1822 studio, #2318, #2319 | red1: "cost limit after 529: 2 requests left, expected 1" |
| SC-003 | met | #1403 test_local_compatible (window, text kept); #592 limits (the other places) | red2: `brokenUsageIsNotGiven`; "input above the estimate, an answer, song" and others |
| SC-004 | met | #593 estimate | red3: 20,000 and 60,000 tokens; 100 was enough before |
| SC-005 | met | #593 estimate, 38 and 116 | red3: these two lines don't fail, so the numbers are the old ones |
| SC-006 | met by its words | - | red1 to red6: each test of SC-001 to SC-004, SC-008, SC-011 to SC-014 is red. **SC-012 is red only because the old code doesn't read the test's clock**; see "Open points" |
| SC-007 | met as far as tests go | #1365 test_api_thinking_roundtrip; #3826 no resend; wide: core.retry_policy_standalone, core.key_accounts, test_key_accounts | green before too. Its proof is faults k, l and m (T023) |
| SC-008 | met | #1403 test_local_compatible | red2: `reasoningCountDecidesNothing` |
| SC-009 | met | #593 estimate | red3: "the cost preview holds the thinking: 150" |
| SC-010 | met | #591 endings, #589 verb, #592 limits, #1822 studio; whole sentences by reading: no text was added | not asked |
| SC-011 | met | #1369 test_claude_batch_route | red1: `submissionNotTaken`, "409 from Claude's own address" |
| SC-012 | met | #590 clock | red4, but not by the fault itself (T036) |
| SC-013 | met | #1382 test_claude_messages, #1348 test_stream, #1403 test_local_compatible, #592 limits. For an input count of 0 in Claude's formats in two halves: "not given" in the first two, the amount for such a usage in limits | red5 and red6 |
| SC-014 | met | #592 limits | red6: "an answer of "" with 20000/3000 tokens, the request's cost record" |

## Acceptance scenarios

| Scenario | Result | Shown by |
|---|---|---|
| Story 1, 1 (529, the second isn't sent) | met | limits; studio `overloadedCounts` |
| Story 1, 2 (429, the second is sent) | met | limits; studio `rateLimitIsFree` |
| Story 1, 3 (all four agree) | met | endings |
| Story 1, 4 (error inside a started answer) | met | endings, eleven error types; verb |
| Story 1, 5 (an error that names tokens) | met | limits `errorsThatNameTokens`, the song's record included |
| Story 1, 6 (failed item, Claude's own address) | met | endings; test_claude_batch_route `knownFreeMark` |
| Story 1, 7 (plain 400 by address) | met | endings; `knownFreeMark` |
| Story 1, 8 (a verb that is too long) | met | verb: 400 and 413, the next verb goes out |
| Story 1, 9 (a batch that isn't taken) | met | test_claude_batch_route `submissionNotTaken`, `uncertainIsNotResent`, `requestErrorIsRefused` |
| Story 2, 1 (broken counts) | met | test_local_compatible for the window; limits for the song's record |
| Story 2, 2 (both counts) | met | test_local_compatible, the first two rows |
| Story 2, 3 (local server) | met | test_local_compatible `noPriceAddsNoCost`; limits |
| Story 2, 4 (one count above its part) | met | limits, with other numbers of the same kind |
| Story 2, 5 (broken breakdown) | met | test_local_compatible `reasoningCountDecidesNothing` |
| Story 2, 6 (0 in Claude's format, cache) | met | `usageNeedsBothCounts` in test_claude_messages and test_stream |
| Story 2, 7 (refused whole answer) | met | `aRefusedAnswerKeepsItsCounts`, three tests |
| Story 2, 8 (429 that names tokens) | met | limits; `anErrorCanNameItsUsage`, two tests |
| Story 3, 1 (20,000 tokens of thinking) | met | estimate |
| Story 3, 2 (step refused, notes kept) | met | estimate: 1 request left, 1 note kept |
| Story 3, 3 (no thinking, same number) | met | estimate |
| Story 3, 4 (one number everywhere) | met | estimate |
| Story 4, 1 (new record after the clock went back) | met | clock |
| Story 4, 2 (a lost later call is named) | met | clock: "1 recorded call is missing" |

Edge cases shown by reading only: a damaged line whose time has more than 15 digits; a task that goes on after a restart; the words after a failed request on a model without a price.

## Open points (none is a fault of the product)

1. **T022**: the install test must be green.
2. **T023, T036**: the faults, above all k, l and m for SC-007, and the three of the clock for SC-012. In `red4-US4-test.log` only two lines of the clock test fail (:2170 and :2180), both because the old code used the computer's clock. The real fault, "the new record is called damaged", isn't seen there.
3. **T004**: failed items of a batch are run with 7 of the 19 statuses. Missing at both addresses: 402, 403, 404, 408, 409, 422, 424, 498, 499, 502, 503 and 520. Its sentence "reported usage with an error is booked" is also older than ruling 462.
4. **T013**: `brokenUsageIsNotGiven` compares the window limit only. The song's record is missing there; limits has it.
5. **T032**: from the stand-in only 403 of the closed list is answered "refused". Missing: 401, 402, 404, 413 and 429. `submissionNotTaken` has them without the stand-in.

Known gaps that the spec names and that have ids of their own: MG-5239, MG-5241, MG-5246, MG-5247, MG-5249.
