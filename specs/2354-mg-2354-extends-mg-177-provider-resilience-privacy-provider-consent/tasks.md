# Tasks: Every planned musical unit counted once, and possibly processed requests held (MG-2354)

**Targeted tests (cycle-time rule 2)**:
`ctest --preset agent-ninja-release -R "^(backlog\.r8_081\.ac0[12]|core\.provider_ops|core\.retry_policy_standalone|test_resilience|test_qnam_no_resend|test_local_compatible|governance\.(interface_index|r6_test_honesty))$" -j 8`
(plus `ctest --preset agent-ninja-product` because tests/privacy_provider.cmake changes).

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/outcome-tally.md, quickstart.md
**Rules**: Qt-free mg_core only; no provider contacted; no request resent by anything this feature adds; mocks labelled
mock; tally and held mark hold names, groups, kinds and codes only.

## Phase 1: Setup

- [X] T001 Create the test program skeleton tests/core_standalone/outcome_denominator_check.cpp taking one argument (`tally` or `resend`) and printing `outcome_denominator_check: OK` only when every check of that part passes
- [X] T002 Register it in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests outcome_denominator_check core_standalone/outcome_denominator_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.r8_081.ac01 COMMAND mg_core_tests outcome_denominator_check tally)` and `backlog.r8_081.ac02 ... resend`, both with `PASS_REGULAR_EXPRESSION "outcome_denominator_check: OK" TIMEOUT 300`, under a `# MG-2354 (R8-081, extends MG-177)` comment
- [X] T003 Add a reviewed entry for the new driver program to tests/r6/end_user_paths/honesty-reasons.json (it uses a pass regex)

## Phase 2: Foundational

- [X] T004 Add `bool held = false;` with a comment ("MG-2354: sent and possibly processed; not repeated unless the person chooses to retry") to `ProviderFailure` in include/midigenesis/ai/provider.h:146; no change to `makeFailure`, `describeFailure` or any existing switch
- [X] T005 Declare `bool possiblyProcessed(const ProviderFailure& f);` in include/midigenesis/ai/resilience.h and implement it in src/ai/provider/resilience.cpp per research.md R2: true for kinds Overloaded, ServerError, Timeout, Network and Cancelled (the caller decides whether it was sent) and for codes `provider.stream_idle` or starting `stream.`; false for RateLimited, SpendLimit and every other kind; extend the file's rule comment with the contract's resend table

## Phase 3: User Story 1 - every planned unit appears once (P1)

**Independent test**: `backlog.r8_081.ac01`

- [X] T006 [US1] Create include/midigenesis/ai/outcome_tally.h with `OutcomeGroup` (MusicKept, AnsweredNoMusic, UncertainHeld, RefusedBeforeSend, Cancelled, NotAttempted), `outcomeGroupName` (stable names music_kept | answered_no_music | uncertain_held | refused_before_send | cancelled | not_attempted), `UnitOutcome {name, response, sent, musicStored, mock}` and `OutcomeTally {denominator, counts, units, keptShare, mockUnits, heldFailures}` exactly as data-model.md ("name 1..200 bytes, unique within a tally, must be planned"; "denominator = number of planned names, 1..10,000"; "sum = denominator")
- [X] T007 [US1] Implement src/ai/provider/outcome_tally.cpp: `classifyUnitOutcome` in the order of research.md R2 (ok && musicStored → kept; ok → answered without music; !sent && Cancelled → cancelled; !sent or `failedBeforeSending` → refused before sending; sent && `possiblyProcessed` → uncertain held; other → answered without music) and `tallyOutcomes(planned, outcomes)` returning `outcome.tally_invalid` naming the unit for an empty or oversized plan, a duplicate planned name, or an outcome for an unplanned or repeated name, and counting planned names without an outcome as not attempted
- [X] T008 [US1] Add `tallyBatch(const BatchCollected&, planned, musicStored)` to include/midigenesis/ai/batch_send.h and src/ai/provider/batch_send.cpp: a `pending` collection is refused with `outcome.tally_invalid`; a `missing` item of a submitted batch is uncertain held; items are matched by `BatchItemOutcome::name`. Taken out again on 2026-12-31 (T026)
- [X] T009 [US1] In tests/core_standalone/outcome_denominator_check.cpp part `tally`: the 12-unit planted run gives 8/1/1/1/0/1 with keptShare 8/12; runs of 1 and 10,000 units add up; 0 and 10,001 planned, a duplicate plan name, an unplanned outcome and a repeated outcome are refused with `outcome.tally_invalid`; an ok answer with musicStored false is answered without music; mock outcomes are listed in mockUnits; a planted prompt and answer text never appears in any unit name list or heldFailures entry (FR-009); a batch tally with one missing item counts it held and a pending batch is refused (the batch tally went on 2026-12-31, T026)
- [X] T010 [US1] Planted revert in part `tally`: a summary built from successful answers only (the MG-177 behaviour) has denominator 8, and the check that asserts denominator 12 fails on it (SC-005)

## Phase 4: User Story 2 - only certainly unprocessed requests repeat (P1)

**Independent test**: `backlog.r8_081.ac02`

- [X] T011 [US2] In part `resend`: for every `FailureKind`, `validateRetryPolicy` refuses a hand-built `RetryPolicy` listing a non-RateLimited kind with `retry.invalid_policy` and a message containing "held"; `decideRetry` under `resilientRetryPolicy()` and `rateLimitOnlyPolicy(2, 60000)` never returns retry for a non-RateLimited kind
- [X] T012 [US2] In part `resend`: a `BudgetedProvider` over a `FaultInjectionProvider` (fake clock) scheduling ServerError, Timeout, UncertainDelivery and TruncatedStream on call 1 then success makes exactly 1 inner call each; RateLimited then success makes 2; the inner provider's counted calls are the evidence

## Phase 5: User Story 3 - a possibly processed request is held (P1)

**Independent test**: `backlog.r8_081.ac02`

- [X] T013 [US3] In src/ai/keys/budget.cpp at the `!decision.retry` return (line 550-552): when `ledger_.attempts().back().sent && possiblyProcessed(r.failure)`, set `r.failure.held = true` and append the contract's hold suffix after `decision.note`; nothing else in the loop changes
- [X] T014 [US3] In part `resend`: the not-retried results of T012 carry `held == true` and the hold suffix; a refusal before sending (offline, consent, credential, budget limit) and a spend limit carry `held == false`; a rate limit refused after the last retry carries `held == false`
- [X] T015a [US3] In part `resend`: `sendWithVisibleFallback` with a held `BudgetedProvider` primary (ServerError injected) and a scripted local fallback returns the fallback's answer, and `FallbackNotice.primaryFailure.held` is true with the hold suffix kept (spec Edge Cases, fallback after a held primary)
- [X] T015 [US3] In part `resend`: containment table over every `FailureKind` with sent = true (and the 500/502/503/other 5xx and retryable variants of ServerError): `mg::ws::classifyFailure` Ambiguous, or Paused for Overloaded, implies `possiblyProcessed`; `possiblyProcessed` implies not Transient (links mg_core only: retry_policy is in mg_core)
- [X] T016 [US3] Planted revert in part `resend`: a copy of the result with `held` cleared fails the held check (SC-005)

## Phase 6: Polish

- [X] T017 Run the targeted regex above and `ctest --preset agent-ninja-product`; confirm `core.provider_ops`, `core.retry_policy_standalone`, `test_resilience`, `test_qnam_no_resend` and `test_local_compatible` pass unchanged (SC-004)
- [X] T018 Report to the lead: the wording note that FR-005 here supersedes MG-177 FR-006 (MG-177's folder is frozen; no edit), and the proposed splits (studio window view of tallies and held units; full-song runner and factory runs building tallies)

## Dependencies

T001-T003 → T004-T005 → US1 (T006-T010) and US2 (T011-T012) in parallel → US3 (T013-T016, needs T005 and T012) → T017-T018.

## Parallel opportunities

- T006/T007 and T011 touch different files; T008 can follow T007 while T011-T012 are written.

## Implementation strategy

MVP is US1 + US2 (the tally and the pinned resend rule); US3 adds the held mark on top.

## Phase 7: Convergence

- [ ] T019 [US1] Where the tally is shown (spec.md, session 2026-12-31): the song cost of a factory run gives the six groups over the planned songs (T024), and the one-request batch of the Provider studio gets no tally. `tallyOutcomes` is called by src/orchestration/factory_song_cost.cpp.
- [x] T020 (gate 38, run 20261231T112840Z at 61ca852466: test_provider_factory_outcome Passed; independent reader: yes for the chain, test_provider_factory_outcome.cpp:132-153; the window's status bar is not read; read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US3] Add a product-route test that a held failure's text (kHeldSuffix, include/midigenesis/ai/resilience.h:40) reaches the person through the studio chain built by ProviderFactory::build (src/qt/provider_factory.cpp:437); backlog.r8_081.ac02 checks BudgetedProvider in isolation per FR-006 (partial)
  The test: `aHeldFailureSaysSoThroughTheChain` in tests/qt/test_provider_factory_outcome.cpp (a server error, an overload, a timeout and a rate limit through the built chain)

## Phase 8: Research's sentences (2026-12-31)

- [ ] T021 [US1] Tests in part `tally` of tests/core_standalone/outcome_denominator_check.cpp: a timeout after sending, then an offline retry: group refused before sending, one entry in the held list; the wrong list built from the last attempt only differs; `uncertain` with kind `offline` is held; the summary and share words, alone and with mock units; `batch.canceled` is cancelled, `batch.expired` is refused before sending, a sent item with a network failure stays held
- [ ] T022 [US1] `UnitOutcome.uncertain`, `UnitOutcome.earlier`, `outcomeSummary`, `keptShareText` and `kAnsweredNoMusicWords` in include/midigenesis/ai/outcome_tally.h and src/ai/provider/outcome_tally.cpp per FR-003 and FR-004
- [ ] T023 [US3] `possiblyProcessed` in src/ai/provider/resilience.cpp returns false for `batch.canceled` and `batch.expired` per FR-006, and the tally lists both as sent and not processed (`OutcomeTally.notProcessed`), so that `factory song-cost` never calls them refused before sending or cancelled alone (FR-008); a test in part `endings` of tests/core_standalone/cost_counts_enough_check.cpp shows that the amount booked for such an item stays as it is
- [ ] T024 [US1] The caller: `factory song-cost` (specs/4019-mg-4019-factory-song-cost, its T007 to T009). T019 above is done with it
- [ ] T026 [US1] Take out `tallyBatch` with its header text and its test cases: nothing in the product called it, and the one-request batch gets no tally. The two batch codes and a sent item with a network failure are tested on
  `tallyOutcomes` itself (part `tally`)
- [ ] T025 [US3] When a batch is stopped in the Provider studio, an expired request stands with the cancelled ones, never under "Answered", with the reason that the provider gave; the batch record marks it the same (src/gui/provider_studio.cpp, src/ai/provider/batch_send.cpp; slot `stopNamesExpired` in tests/gui/test_batch_stop.cpp) per FR-008. That its cost stays booked is not said there yet: the words wait for the owner (closeout/night-new-texts.md)
  Since then (note 2027-01-01): the owner approved them. Numbers 54 (the summary line) and 115 (the highest possible cost stays booked) of C:/GIT/MidiGenesis-tmp/closeout/words-gate-39-v2.md
  (sha256 eb9a8895d2) are among the 111 texts of point 1 of words-gate-39-final.md (sha256 546bfbbfb2), to which the owner answered "Yes to all three" on 2026-12-31 at 11:43 EST, PM session
  (decision 497, closeout/owner-answers-1231.txt). The program says both
