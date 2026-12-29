# Tasks: An answer that can't be used counts at the higher price of two models

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/worst-case.md](contracts/worst-case.md), [quickstart.md](quickstart.md)

**Tests**: written first, with a red run, one case for each limit (ruling 477).

A box is ticked only from a log or an outside reader's report; source and version are named behind it.

## Phase 1: Setup

- [x] T001 (`closeout/converge-5268.md` at c50f725a52; green in `mg5239-run/wide4-test.log` and `wide4-local.log`, c50f725a52) The code of MG-5239 for FR-030 (the kept name) is in this branch and its tests are green, in `src/qt/claude.cpp`, `src/ai/provider/stream.cpp`, `src/qt/llm.cpp`

## Phase 2: Foundation, tests first

- [x] T002 (`closeout/converge-5268.md` at c50f725a52; `mg5239-run/red5268-test.log`, 9fb3ef0739, and `wide4-test.log`, c50f725a52) A part `other_model` in `tests/core_standalone/cost_counts_enough_check.cpp` and its registration as `core.mg5268_other_model`, with a folder of its own, in `tests/core/CMakeLists.txt`. Helpers for the song, the single AI action and the batch take a price list and an answer that names another model; the prices are a cheap, the asked and a dear model

## Phase 3: User Story 1 - the limits count what a dearer model can have cost (P1)

**Goal**: all four limits count the higher sum. **Independent test**: `core.mg5268_other_model`.

- [x] T003 [US1] (`closeout/converge-5268.md` at c50f725a52; `mg5239-run/red5268-test.log`, 9fb3ef0739, where the dearer price was right already because of MG-5239, and `wide4-test.log`, c50f725a52) Session, in `tests/core_standalone/cost_counts_enough_check.cpp`: amount, tokens and cost record for a dearer, a cheaper, the asked (also with a date) and no named model, with and without a usable count; a damaged and a good answer; the reason names the higher price (red until T009). Guard: an error on the closed list that carries a dearer model's name stays free, in all four limits
- [x] T004 [US1] (`closeout/converge-5268.md` at c50f725a52; red in `mg5239-run/red5268-test.log`, 9fb3ef0739, green in `wide4-test.log`, c50f725a52) Song project, same file: amount, tokens unchanged, never below what was held (red until T010)
- [x] T005 [US1] (`closeout/converge-5268.md` at c50f725a52; red in `mg5239-run/red5268-test.log`, 9fb3ef0739, green in `wide4-test.log`, c50f725a52) Single AI action, same file: the booked amount (red until T011)
- [x] T006 [US1] (`closeout/converge-5268.md` at c50f725a52; red in `mg5239-run/red5268-test.log`, 9fb3ef0739, green in `wide4-test.log`, c50f725a52) Batch, same file: amount and reason, with a stored prompt too (red until T012)
- [x] T007 [US1] (`closeout/converge-5268.md` at c50f725a52; red in `mg5239-run/red5268-test.log`, 9fb3ef0739, green in `wide4-test.log`, c50f725a52) The next request, same file: after a dearer model's damaged answer a request that no longer fits isn't sent: 0 requests, `budget.cost`, in the session, the song project and the single AI action. A batch is closed as a whole; its amount goes into the session's count, so it has no next request of its own
- [x] T008 [US1] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) `worstCaseOfAnswer` in `include/midigenesis/ai/budget.h` and `src/ai/keys/budget.cpp` after [contracts/worst-case.md](contracts/worst-case.md), with a helper shared with `bookAnswer`
- [x] T009 [US1] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) The session, `BudgetedProvider::recordResult` in `src/ai/keys/budget.cpp`; the guard of MG-5239 goes away
- [x] T010 [US1] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) The song project, `PersistentBudgetProvider::forward` in `src/workspace/provider_budget.cpp`
- [x] T011 [US1] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) The single AI action, `ApiVerbRoute::send` in `src/ai/api_verb_route.cpp`
- [x] T012 [US1] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) The batch, `BatchSender::book` in `src/ai/provider/batch_send.cpp`

## Phase 4: User Story 2 - an unknown price is called unknown (P2)

**Goal**: the reservation stays and the reason says it. **Independent test**: the same part of the test.

- [x] T013 [US2] (`closeout/converge-5268.md` at c50f725a52; `mg5239-run/red5268-test.log`, 9fb3ef0739, and `wide4-test.log`, c50f725a52) Tests in `tests/core_standalone/cost_counts_enough_check.cpp`: a model without a price, for each limit, with and without a usable count; the reason in session and batch; the cost record without a billed amount; an asked model without a price counts the known price of the one that answered (red until T014)
- [x] T014 [US2] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) The mark `priceUnknown`, the reason and the cost record, in `src/ai/keys/budget.cpp` and `src/ai/provider/batch_send.cpp`

## Phase 5: Check and hand over

- [x] T015 (`closeout/converge-5268.md` at c50f725a52; `mg5239-run/red5268-test.log`, 9fb3ef0739, and `red6-test.log`, 24dd433778. In the first one guard was red because the test was wrong: a free error in the song. The second is that guard's valid run) Red run on the commit with only the tests: every new case fails for its reason, the guards are green; log in `C:/GIT/MidiGenesis-tmp/mg5239-run`
- [x] T016 (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) Green run: `core.mg5268_other_model`, `core.mg5240_*`, `test_provider_budget_sqlite`, `test_real_validation_budget`
- [x] T017 (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52: 252 tests, not the 443 of the stopped run wide2; 250 passed, `fullsong.fsc_qualify_local` was skipped, and the one whose program wasn't built passed in `last1-test.log`; left out: the pattern in `NOT-OUTSIDE-THE-GATE.txt`) A wide run with the leave-out list of [quickstart.md](quickstart.md); what was left out is named
- [x] T018 (`closeout/converge-5268.md` and `mg5268-faults/apply-check.log`, both at c50f725a52: five patches, none was run) One planted fault for each limit, prepared as a patch in `C:/GIT/MidiGenesis-tmp/mg5268-faults` and only checked for whether it applies (FR-008)
- [ ] T019 The planted faults are run, after the owner's yes: each turns the test red
- [x] T020 (`closeout/converge-5268.md` at c50f725a52: part E of that file; the batch's words, its point P7, were added afterwards) New places of known words are in `C:/GIT/MidiGenesis-tmp/closeout/words-5239.md`, marked MG-5268
- [x] T021 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: last MG-5268 commit 6271b8695a before lists commit e0f9d1cc16; list checks green in gate 14, MG-1807 run 20261228T230637Z) Generated lists renewed in the last commit
- [x] T022 (`closeout/converge-5268.md`, outside converge by a reader who wrote neither code nor spec; gate 14 green, MG-1807 run 20261228T230637Z, 5439 passed; `closeout/box-verdicts-g14.md`, second batch) An outside reader converges the feature, and the gate is green

## Dependencies

- T001 before everything. T002 before T003 to T007 and T013. T015 after T003 to T007 and T013, before T008.
- T008 before T009 to T012 and T014. T016 after them. T021 last before T022.

## Parallel work

All tests are in one file and one person writes them. T010, T011 and T012 are in different files and don't depend on each other.

## Strategy

Story 1 alone already repairs the fault. Story 2 changes no amount, only what is said about it.
