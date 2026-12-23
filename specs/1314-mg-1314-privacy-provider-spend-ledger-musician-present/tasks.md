# Tasks: Billed spend shown apart from booked reservations (MG-1314)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/spend-split.md

**Test regex (targeted run)**: `^(backlog\.cap_0028\.ac01_show_billed_spend_apart_booked_reser|core\.cost_token_view|core\.ai_activity|cli\.r6_studio_provider|core\.r6_studio_provider_select|core\.r6_studio_(consent_flag|no_fallback)|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1314-mg-1314-privacy-provider-spend-ledger-musician-present/RESUME.md

## Phase 2: Foundational

- [ ] T002 Declare `enum class ChargeBasis { Released, Billed, Booked }`, `chargeBasisName()` ("released" | "billed" | "booked"), `ChargeBasis chargeBasis(const ProviderAttemptRecord&)`, `struct SpendGroup { int attempts; std::int64_t knownCostMicros; int unknownCostAttempts; }`, `struct SpendSplit { SpendGroup billed, booked; int released; }` and `SpendSplit spendSplit(const std::vector<ProviderAttemptRecord>&)` with contract comments in include/midigenesis/workspace/provider_budget.h
- [ ] T003 Implement `chargeBasis` beside `attemptCharge` in src/workspace/provider_budget.cpp from the same branches (data-model.md ChargeBasis table: released = failed_unsent or cancelled not dispatched; booked = reserved, dispatched, uncertain, cancelled after dispatch, usage not known, or usage known with no reported cost while a reservation cost exists; billed otherwise) and `spendSplit` summing `attemptCharge(a).costMicros` per group; invariants "billed.knownCostMicros + booked.knownCostMicros == sumUsage(...).knownCostMicros" and "billed.attempts + booked.attempts + released == attempts.size()"

## Phase 3: User Story 1 - see what was billed and what is only booked (P1)

**Independent test**: `backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser`

- [ ] T004 [US1] Add `SpendSplit split` to `CostTokenView` in include/midigenesis/workspace/cost_token_view.h; fill it in `costTokenView` (src/workspace/cost_token_view.cpp) from the same attempts snapshot as `totals`
- [ ] T005 [US1] Rewrite `totalsText` in src/workspace/cost_token_view.cpp per contracts/spend-split.md: "billed <B> (from reported usage, <n> attempts)", "booked worst case <W> (held at reservation, <m> attempts)", "total counted <T> estimate from your prices", keeping the open/uncertain/overrun notes and "The provider's bill is not known here."; keep the words "recorded attempts", "estimate", "lower bound" and the currency so tests/core_standalone/cost_token_view_check.cpp, tests/gui/test_cost_token_panel.cpp and tests/gui/test_composer_journey.cpp pass unchanged
- [ ] T006 [US1] In `sessionJson` of src/cli/studio/studio_provider.cpp add `usage.billed` {attempts, cost_usd, unknown_cost_attempts} and `usage.booked` {attempts, worst_case_usd, unknown_cost_attempts} from `spendSplit(atts)`; keep `known_cost_usd` and every other field; name both objects in the `budget show` result schema text of the same file
- [ ] T007 [US1] Add `billedAttempts`, `billedCostMicros`, `billedUnknown`, `bookedAttempts`, `bookedCostMicros`, `bookedUnknown` to `ActivityCost` in include/midigenesis/orchestration/ai_activity.h and copy them from `CostTokenView.split` in src/orchestration/ai_activity.cpp (`knownCostMicros` unchanged; `text()` uses the new `totalsText`)
- [ ] T008 [US1] New program tests/core_standalone/spend_split_check.cpp (mg_core + mg_studio_cli, MemoryWorkspaceStore, mock profile ids only, no provider): planted session with two completed attempts with reported cost (0.30, 0.20 USD), one open reservation (1.00), one uncertain (0.80), one completed without reported usage (0.40), one failed_unsent, one cancelled after dispatch; check `spendSplit`, `totalsText`, `budget show` JSON (through the studio CLI invocation on a planted song) and `ActivityCost` each equal an independent sum computed in the test; a planted combined-only display string must be rejected by the same separation check; read-only check (FR-007): the stored attempt rows are byte-identical before and after every display is read and the mock provider records zero sends; prints "spend_split_check: OK"

## Phase 4: User Story 2 - unknown amounts stay visible per group (P2)

**Independent test**: same program, unknown-cost cases

- [ ] T009 [US2] In `totalsText` (src/workspace/cost_token_view.cpp) add "(a lower bound: k attempts have an unknown cost)" after each group with unknown costs, and only after that group
- [ ] T010 [US2] Cases in tests/core_standalone/spend_split_check.cpp: a completed attempt with reported tokens and no price and no reservation cost is billed with unknown cost (billed marked lower bound, booked not); an open reservation with unknown cost marks only booked; an empty session gives zero and zero with no lower-bound note; old-route case: a session with only MG-485-era rows gives byte-identical `known_cost_usd` and combined totals; per-role cap rows and per-provider share rows equal their values without this feature (FR-010)

## Phase 5: Polish

- [ ] T011 Register `spend_split_check` and `backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser` in tests/privacy_provider.cmake (PASS_REGULAR_EXPRESSION "spend_split_check: OK", TIMEOUT 300); add a row to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it; add an honesty entry in tests/r6/end_user_paths/honesty-reasons.json if the test-honesty check asks for one
- [ ] T012 Check that tests/resources/generated/reference/interfaces/interface-index.json needs no change (no new command or schema literal); run the interface-index check in -DMODE=check
- [ ] T013 Build the needed targets, run the test regex above, fill plan Results in specs/1314-mg-1314-privacy-provider-spend-ledger-musician-present/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → (T005, T006, T007) → T008. US2 (T009, T010) after T005 and T008. T011..T013 after all stories.
Parallel: T006 (CLI file) and T007 (activity files) touch different files and can overlap once T004 is done.

## Strategy

MVP is US1 (AC-1). US2 keeps the unknown-is-never-zero rule per group. Split: the studio cost tab and activity panel
layout (src/gui/cost_token_panel.cpp, activity panel) needs a new id in the studio window slot.
