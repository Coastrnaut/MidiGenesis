# Tasks: MG-633 Provider batch campaigns

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/batch-campaign.md, quickstart.md
**Tests**: required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create the public header skeleton with the contract types (CampaignLane, CampaignStage, CampaignSpec, CampaignLaneBinding, CampaignStageHandler, CampaignPoint, report/view/pending types, BatchCampaign declaration) in include/midigenesis/orchestration/batch_campaign.h
- [X] T002 Register the Qt-free check `core.batch_campaign` (mg_core_tests program `batch_campaign_check`, PASS regex `batch_campaign_check: OK`, TIMEOUT 300) in tests/round5_campaign.cmake and include it from tests/CMakeLists.txt

## Phase 2: Foundational (test fixture)

- [X] T003 Write the test fixture in tests/core_standalone/batch_campaign_check.cpp: memory store + WorkspaceService, step clock, a counting scripted mock provider per lane (isMock true, usage reported), each wrapped in ws::PersistentBudgetProvider over a test port (DirectBudgetPort wrapper with an armable settle refusal), lane bindings via laneFromBudgetLayer, and a deterministic stage handler (request text names brief/stage/turn; check accepts unless a configured stage must fail; offline step returns a fixed string)
- [X] T004 Add the failing tests for US1-US3 (T006, T010, T016 below) to batch_campaign_check.cpp, build with a stub source and record the red-phase log in .autonomy/evidence/MG-633/red-phase.log

## Phase 3: User Story 1 - Run the stages for several briefs within a budget (P1)

Independent test: a 4-brief run completes; per-lane calls equal lane stages x 4; one charged reservation per call.

- [X] T005 [US1] Implement `defaultSongStages()` (S0 claude, S1 claude, S1.5 offline, S2 qwen, S3 offline, S4 offline, S5a qwen, S5b claude, S6 offline, S7 qwen, S8 offline) and spec validation ("label `[a-z0-9-]{1,40}`", "1..64 briefs", "id `[a-z0-9_-]{1,32}` unique", "text 1..16384 bytes", "1..32 stages", "key `[A-Za-z0-9._-]{1,16}` unique", "maxOutputTokens 1..32768", "repairTurns 0..1") in src/orchestration/batch_campaign.cpp
- [X] T006 [US1] Tests: uninterrupted 4-brief run (FR-001..FR-005, SC-001), lane routing (FR-002), offline stages contact no provider, budget refusal stops before send with stop `budget` (FR-003, US1-AS2), guard repair once then brief_failed while other briefs continue (FR-009), provider failure held and never resent (FR-008), spec/lane/binding negatives in tests/core_standalone/batch_campaign_check.cpp
- [X] T007 [US1] Implement `create()` (budget session `campaign:<label>` + role budgets claude/qwen through ProviderBudgetLedger; refuse an existing label with orch.campaign.exists; brief blobs; `campaign.created` event) in src/orchestration/batch_campaign.cpp
- [X] T008 [US1] Implement `run()` forward path: fold events, lane checks before any record (orch.campaign.lane_missing), reserve via reservationFor with binding check (orch.campaign.binding), request event, adopt, send, result event (handler check; output blob), decision event; persistence failure releases and stops (orch.campaign.persistence); read-only refusal in src/orchestration/batch_campaign.cpp

## Phase 4: User Story 2 - Resume after interruption without paying twice (P1)

Independent test: interruption at each point then resume; calls and charges compared with the uninterrupted oracle.

- [X] T009 [US2] Implement resume folding: decided skip; stored-undecided -> decision without send; reserved & !dispatched -> settle failed_unsent "campaign.released" + `campaign.step.released` + resend; dispatched/uncertain/settled without result -> uncertain hold (brief held, others continue) in src/orchestration/batch_campaign.cpp
- [X] T010 [US2] Tests: BeforeSend, AfterSend (settle refused -> dispatched), AfterSend (settled, completed without result), AfterResult; generic recovery first -> held never-sent retry without acknowledgement; resume twice idempotent; SC-002/SC-003 oracles in tests/core_standalone/batch_campaign_check.cpp
- [X] T011 [US2] Implement `pending()` and `resolve()` (person only: orch.campaign.not_permitted; orch.campaign.not_pending; orch.campaign.confirmation for dispatched billable retry without acknowledgement; `campaign.step.resolved` event; retry -> new request with retryOf on next run; abandon -> brief abandoned) in src/orchestration/batch_campaign.cpp

## Phase 5: User Story 3 - See the reservations and the state (P2)

Independent test: the view lists every reservation; totals equal ledger usage; two reads identical; nothing written.

- [X] T012 [US3] Implement `view()` (+ `toJson()`): briefs and step states, reservation entries (state name or `released`), per-lane and session usage from ProviderBudgetLedger::usage, limits, pending decisions, mock flag and mock statement in src/orchestration/batch_campaign.cpp
- [X] T013 [US3] Tests: view after a partial run, totals equal ledger, read-only (event count unchanged), mock flag; privacy (no reply text, no `http`, no key-shaped text in payloads); song head revision unchanged (FR-016) in tests/core_standalone/batch_campaign_check.cpp

## Phase 6: Polish & verification

- [X] T014 Print the acceptance demonstration (calls and ledger totals before/after each resume, reservation list) from the check and keep a timing guard for SC-005 in tests/core_standalone/batch_campaign_check.cpp
- [ ] T015 Build Release and run `ctest --preset windows-msvc-release -R "^core\.batch_campaign$"`; log to .autonomy/evidence/MG-633/
- [ ] T016 Build the Qt-free core (windows-msvc-core-release) and run core.batch_campaign; log to .autonomy/evidence/MG-633/
- [ ] T017 Run regressions (provider budget, audit, journal, orchestration, workspace, cli, pairwise judge, llm song plan, governance, docs) and log to .autonomy/evidence/MG-633/
- [ ] T018 Record the evidence summary (source revision, interruption table, test counts, limitations) in .autonomy/evidence/MG-633/summary.md; the user-facing contract stays in specs/633-mg-633-provider-batch-campaigns/contracts/batch-campaign.md and the header comment

## Optional real validation (not part of this feature)

- A real Claude/Qwen campaign through the studio ProviderChain requires a new owner-approved spend cap; pending.

## Dependencies

T001-T002 -> T003-T004 (red) -> US1 (T005-T008) -> US2 (T009-T011) -> US3 (T012-T013) -> T014-T018.
US2 and US3 depend on the US1 forward path. Tests T006/T010/T013 are written in T004 before implementation.

## Parallel opportunities

Single header/source pair: little parallelism. T002 [cmake] and T003 [fixture] touch different files.

## Implementation strategy

MVP = US1 (forward run within budget). Then US2 (resume safety, the acceptance core), then US3 (visibility).

## Phase 7: Convergence

- [X] T019 Add persistence-fault tests in tests/core_standalone/batch_campaign_check.cpp: a failed request-event write releases the reservation (failed_unsent, no charge) and sends nothing; a failed result-event write stops the run and the step is uncertain on resume, never resent, per Spec Edge Cases / FR-003 / FR-005 (partial)
- [X] T020 Release on resume every never-dispatched reservation of the campaign budget that no request event names (a crash between the reservation and the write-ahead event), with a `campaign.step.released` event, and test it in tests/core_standalone/batch_campaign_check.cpp per plan: thread/transaction boundaries / FR-006 (missing)
