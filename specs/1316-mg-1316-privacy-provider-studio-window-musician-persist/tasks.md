# Tasks: Retry only the rate-limited plan request (MG-1316)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-retry.md, quickstart.md

**Targeted tests** (through the test token after the final `git merge main`, `QT_QPA_PLATFORM=offscreen`):

```text
^(backlog\.cap_0030\.|core\.llm_song_plan$|core\.ai_song_flow$|core\.plan_continuation$|test_ai_song_flow$|test_ai_song_flow_retry_rate_limited$)
```

New tests: `backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques` (Qt-free program `plan_retry_check`),
`test_ai_song_flow_retry_rate_limited` (alias of the new slot in `test_ai_song_flow`). New CLI/MCP names: none. New
error codes: `orch.llmplan.not_rate_limited`, `orch.llmplan.retry_provider`, `orch.llmplan.retry_changed`.

## Phase 1: Setup

- [x] T001 (overtaken: it asks for a look at another branch before editing; that branch and this work are both on main. Independent reader: yes, as "overtaken", C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d; the owner's answer of 12-30 21:08 on text-only boxes, closeout/owner-answers-gate-17.txt) Re-read the plan's "Shared with" line; `git diff main...integ/w1-batch-p -- include/midigenesis/orchestration/llm_song_plan.h src/orchestration/llm_song_plan.cpp` (MG-1961, MG-1965) before editing, so the new function and field sit apart from their hunks

## Phase 2: Foundational (Qt-free)

- [x] T002 In include/midigenesis/orchestration/llm_song_plan.h declare `Result<PlanAsk> retryRateLimited(std::string_view failedAttempt, const PlanDraft& base, const PlanProviderLabel& who, int maxTokens = kDefaultLlmPlanMaxTokens);` on `SongSessionPlanner` (after `begin`, :371) with the contract's comment and error codes, and add `std::string retryOf;` to `PlanAttemptView` (:321)
- [x] T003 In src/orchestration/llm_song_plan.cpp give `recordRequest` (:787) an optional `retryOf` argument that writes `"retryOf"` and `"kind": "retry"` (only when non-empty; every other request byte-identical); make `history()` (:1112) read `retryOf` from an attempt's request event into `PlanAttemptView::retryOf`
- [x] T004 In src/orchestration/llm_song_plan.cpp implement `retryRateLimited`: `history()`; refuse unless `failedAttempt` is the last attempt with `status == ProviderFailed` and `failureKind == "rate_limited"` (`orch.llmplan.not_rate_limited`); refuse when `who.provider`/`who.model` differ from the attempt's provenance (`orch.llmplan.retry_provider`, both labels in the message); build the request as `begin` does (`llmPlanRequest(base, who.model, maxTokens, {}, options_)`) and refuse when `llmPlanRequestDigest` differs from `provenance.requestDigests.front()` or the brief hash differs (`orch.llmplan.retry_changed`); only then `recordRequest(..., retryOf = failedAttempt)` and return the `PlanAsk` (nothing sent here)

## Phase 3: User Story 1 - Retry only the rate-limited plan request (P1)

**Goal**: one press, one identical request, brief and stored plans untouched. **Independent test**: the two new tests.

- [x] T005 [P] [US1] Write tests/core_standalone/plan_retry_check.cpp (prints `plan_retry_check: OK`): in-memory song workspace, brief saved once with `composer::saveForDispatch`, `ai::ScriptedModelProvider` answering `ai::makeFailure(ai::FailureKind::RateLimited, "provider.rate_limited", "too many requests", 429, 30000)` then a valid MGL plan; `begin` + send + `receive` gives ProviderFailed/rate_limited and `calls() == 1`; count brief checkpoint drafts and plan events; `retryRateLimited` + one send gives `calls() == 2`, equal digests, same brief hash, `retryOf` set, brief drafts unchanged, the earlier attempt's stored result unchanged, a proposal after `receive`; refusals with nothing recorded: a refused attempt (`not_rate_limited`), another provider label (`retry_provider`), a base from an edited brief (`retry_changed`), a read-only workspace; reopen: a second `SongSessionPlanner` on the same service with the base rebuilt from `composer::loadBriefDraft` retries with the same digest (2 calls), and after the brief was saved again with other content the retry is refused with `retry_changed`; three planted flows (resave plus `begin` from an edited brief; a send at failure time without a press; two sends per press) each fail the same assertions and the check reports them rejected (FR-001..009, SC-001..004) 2026-12-30: part 8 added (the song opened again, a second planner, the brief read back; a brief saved again with other content is refused; the stored brief unchanged by a retry); Passed in gate 29 (run 20261230T185651Z at 25f1369be9). Part 9 added after that: a retry in a song that is open for reading only is refused and records nothing; syntax checked, not built. 2026-12-31: part 10 added, the three planted flows, each rejected by the assertion it breaks; parts 1 to 10 Passed at d7610f1d0e (closeout/ticks-1316-T005-planted-flows.log, sha256 cd3790dcc2; each part of this task judged in closeout/reads-low-19.md, sha256 c727e6885a).
- [x] T006 [US1] Register it in tests/ai_song_flow.cmake: `mg_test_program(mg_core_tests plan_retry_check core_standalone/plan_retry_check.cpp)`, `target_link_libraries(plan_retry_check PRIVATE mg_core)`, `mg_apply_flags(plan_retry_check)`, `add_test(NAME backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques COMMAND mg_core_tests plan_retry_check)`, `PASS_REGULAR_EXPRESSION "plan_retry_check: OK" TIMEOUT 300`
- [x] T007 [US1] In src/gui/ai_song_flow.h add `bool retryAvailable() const;` and the public slot `bool retryPlanStep();`; in src/gui/ai_song_flow.cpp implement them: `retryAvailable` = a song is open, `!isBusy()`, and the newest `history()` attempt is ProviderFailed/rate_limited; `retryPlanStep` never calls `composer::saveForDispatch` or `brief_()`, takes `base_` when set (same session) or `repairBase()` (:291) after a reopen, takes provider, model and `maxTokens` from the same `provider_()` source as `askForPlan` (the studio's provider chain, so consent, budget and privacy apply; FR-007); when there is no provider calls `announceFallback(c.unavailable)` and records nothing; calls `planner_->retryRateLimited(...)`; on an error sets a status naming the error and sends nothing; on success sets `ask_`, `inFlight_`, step Plan, a status naming the retry, then `sendAsync()` once
- [x] T008 [US1] In src/gui/ai_song_flow.cpp `showOutcome` (ProviderFailed case, :274) use the contract's rate-limited status text when `out.failureKind == "rate_limited"` (FR-008), keeping `announceFallback` for every other failure
- [x] T009 [US1] In src/gui/ai_song_flow.cpp `AiSongFlowPanel` add `retry_` (`QPushButton(tr("Retry this step"))`, object name `aiSongRetry`, accessible name "Retry the rate-limited plan request") beside `offline_` (:665-679), connect it to `flow_->retryPlanStep()`, and in `refresh` (:788-813) set it visible only when `flow_->retryAvailable()`; declare `retry_` in src/gui/ai_song_flow.h
- [x] T010 [US1] Add the slot `retryRateLimitedPlanStep` to tests/gui/test_ai_song_flow.cpp: offscreen studio window, song workspace in a temporary folder, a scripted mock provider (rate limited, then a valid plan) as the flow's connection; ask for the plan; `aiSongRetry` visible and `calls() == 1`; refresh the panel, still 1; edit the Brief tab; click `aiSongRetry`, wait for idle; `calls() == 2`, the sent request's text does not contain the edit, the brief drafts count is unchanged, the flow is at Plan review
- [x] T011 [US1] Add the alias in tests/qt/CMakeLists.txt after the MG-2213 alias (~:560): `add_test(NAME test_ai_song_flow_retry_rate_limited COMMAND mg_studio_tests test_ai_song_flow retryRateLimitedPlanStep)` with `TIMEOUT 300` and the same `ENVIRONMENT` line as that alias

## Phase 4: Polish

- [x] T012 Re-run `cmake --preset windows-msvc-ninja` (tests/ai_song_flow.cmake changed), then build Release through the build token
- [X] T013 (gate 30 on 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log (run 20261230T205951Z), sha256 cd67b8a57e, all Passed: backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques no. 6029, core.llm_song_plan no. 6016, core.ai_song_flow no. 6018, core.plan_continuation no. 6017, test_ai_song_flow no. 1759, test_ai_song_flow_retry_rate_limited no. 2164. Taken back before that on 2026-12-30, closeout/reads-g22-d.md part 4, because plan_retry_check, the program of backlog.cap_0030.ac01, had changed after the earlier logs. The earliest log: gate 22 on b40115a3d4, C:/GIT/MidiGenesis/.claude/worktrees/gate/.autonomy/evidence/MG-1807/20261230T111809Z/test-product.log, sha256 67e8e96f51, all Passed: backlog.cap_0030.ac01 no. 5976, core.llm_song_plan no. 5963, core.ai_song_flow no. 5965, core.plan_continuation no. 5964, test_ai_song_flow no. 1752, test_ai_song_flow_retry_rate_limited no. 2154) Run the targeted regex after the final `git merge main`; `core.llm_song_plan` and `core.plan_continuation` must pass unchanged (request bytes of non-retry requests are unchanged)

## Dependencies

T002 → T003 → T004 → T005/T006; T004 → T007 → T008 → T009 → T010 → T011; T012 → T013.

## Parallel

T005 (test file) beside T007-T009 (gui) once T004 is in.

## Implementation strategy

One story; Qt-free retry and its check first, then the button and the GUI slot.
