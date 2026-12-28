# Tasks: An answer that can't be used counts at the higher price of two models

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/worst-case.md](contracts/worst-case.md), [quickstart.md](quickstart.md)

**Tests**: written first, with a red run, one case for each limit (ruling 477).

A box is ticked only from a log or an outside reader's report; source and version are named behind it.

## Phase 1: Setup

- [ ] T001 The code of MG-5239 for FR-030 (the kept name) is in this branch and its tests are green, in `src/qt/claude.cpp`, `src/ai/provider/stream.cpp`, `src/qt/llm.cpp`

## Phase 2: Foundation, tests first

- [ ] T002 A part `other_model` in `tests/core_standalone/cost_counts_enough_check.cpp` and its registration as `core.mg5268_other_model`, with a folder of its own, in `tests/core/CMakeLists.txt`. Helpers for the song, the single AI action and the batch take a price list and an answer that names another model; the prices are a cheap, the asked and a dear model

## Phase 3: User Story 1 - the limits count what a dearer model can have cost (P1)

**Goal**: all four limits count the higher sum. **Independent test**: `core.mg5268_other_model`.

- [ ] T003 [US1] Session, in `tests/core_standalone/cost_counts_enough_check.cpp`: amount, tokens and cost record for a dearer, a cheaper, the asked (also with a date) and no named model, with and without a usable count; a damaged and a good answer; the reason names the higher price (red until T009). Guard: an error on the closed list that carries a dearer model's name stays free, in all four limits
- [ ] T004 [US1] Song project, same file: amount, tokens unchanged, never below what was held (red until T010)
- [ ] T005 [US1] Single AI action, same file: the booked amount (red until T011)
- [ ] T006 [US1] Batch, same file: amount and reason, with a stored prompt too (red until T012)
- [ ] T007 [US1] The next request, same file: after a dearer model's damaged answer a request that no longer fits isn't sent: 0 requests, `budget.cost`, in the session, the song project and the single AI action. A batch is closed as a whole; its amount goes into the session's count, so it has no next request of its own
- [ ] T008 [US1] `worstCaseOfAnswer` in `include/midigenesis/ai/budget.h` and `src/ai/keys/budget.cpp` after [contracts/worst-case.md](contracts/worst-case.md), with a helper shared with `bookAnswer`
- [ ] T009 [US1] The session, `BudgetedProvider::recordResult` in `src/ai/keys/budget.cpp`; the guard of MG-5239 goes away
- [ ] T010 [US1] The song project, `PersistentBudgetProvider::forward` in `src/workspace/provider_budget.cpp`
- [ ] T011 [US1] The single AI action, `ApiVerbRoute::send` in `src/ai/api_verb_route.cpp`
- [ ] T012 [US1] The batch, `BatchSender::book` in `src/ai/provider/batch_send.cpp`

## Phase 4: User Story 2 - an unknown price is called unknown (P2)

**Goal**: the reservation stays and the reason says it. **Independent test**: the same part of the test.

- [ ] T013 [US2] Tests in `tests/core_standalone/cost_counts_enough_check.cpp`: a model without a price, for each limit, with and without a usable count; the reason in session and batch; the cost record without a billed amount; an asked model without a price counts the known price of the one that answered (red until T014)
- [ ] T014 [US2] The mark `priceUnknown`, the reason and the cost record, in `src/ai/keys/budget.cpp` and `src/ai/provider/batch_send.cpp`

## Phase 5: Check and hand over

- [ ] T015 Red run on the commit with only the tests: every new case fails for its reason, the guards are green; log in `C:/GIT/MidiGenesis-tmp/mg5239-run`
- [ ] T016 Green run: `core.mg5268_other_model`, `core.mg5240_*`, `test_provider_budget_sqlite`, `test_real_validation_budget`
- [ ] T017 A wide run with the leave-out list of [quickstart.md](quickstart.md); what was left out is named
- [ ] T018 One planted fault for each limit, prepared as a patch in `C:/GIT/MidiGenesis-tmp/mg5268-faults` and only checked for whether it applies (FR-008)
- [ ] T019 The planted faults are run, after the owner's yes: each turns the test red
- [ ] T020 New places of known words are in `C:/GIT/MidiGenesis-tmp/closeout/words-5239.md`, marked MG-5268
- [ ] T021 Generated lists renewed in the last commit
- [ ] T022 An outside reader converges the feature, and the gate is green

## Dependencies

- T001 before everything. T002 before T003 to T007 and T013. T015 after T003 to T007 and T013, before T008.
- T008 before T009 to T012 and T014. T016 after them. T021 last before T022.

## Parallel work

All tests are in one file and one person writes them. T010, T011 and T012 are in different files and don't depend on each other.

## Strategy

Story 1 alone already repairs the fault. Story 2 changes no amount, only what is said about it.
