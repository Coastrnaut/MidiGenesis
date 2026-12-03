# Tasks: MG-631 Two-order LLM judge

**Input**: Design documents from `specs/631-mg-631-two-order-llm-judge/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/pairwise-judge.md, quickstart.md
**Tests**: Required (constitution V, test-first with a red-phase log in `.autonomy/evidence/MG-631/`).

## Phase 1: Setup

- [X] T001 Create the fixed evaluation set `tests/fixtures/judge/fixed-set.json` (`mg.judge.set/1`, `"synthetic": true`, 8 pairs with ids `p01`..`p08`, synthetic K7-style facts per candidate, each facts text 1..8192 bytes, brief 1..300 bytes, a.id != b.id)
- [X] T002 [P] Create `tests/fixtures/judge/recorded-verdicts.jsonl` (`mg.judge.verdicts/1`, `"mock": true`, two synthetic recorded providers over the 8 pairs: one consistent, one flipping on 2 pairs and with 1 malformed reply; labels from `judgeLabels(pair, order, 0)`)
- [X] T003 Add `tests/round5_judge.cmake` (included from `tests/CMakeLists.txt`) registering `core.pairwise_judge`, `cli.judge_flip_mock`, `cli.judge_flip_recorded`, `cli.judge_flip_bad_set` and the QtTest `test_pairwise_judge_chain`

## Phase 2: Foundational

- [X] T004 Declare the API of `include/midigenesis/orchestration/pairwise_judge.h` per contracts/pairwise-judge.md (types JudgeSet, JudgePair, JudgeCandidate, JudgeOrder, JudgeLabels, OrderVerdict, JudgePolicy, PairDecision, FlipStats, RecordedVerdict, MockJudgeKind, JudgeAsk, JudgeAttemptView, PairwiseJudge) with stub definitions in `src/orchestration/pairwise_judge.cpp` so tests compile
- [X] T005 Write `tests/core_standalone/pairwise_judge_check.cpp` covering every scenario below (fails against stubs); build and record the red phase in `.autonomy/evidence/MG-631/red-phase.log`

## Phase 3: User Story 1 - Order-independent verdict (P1) MVP

**Goal**: both orders, fresh labels, contract check, tie/escalate on disagreement.
**Independent test**: `core.pairwise_judge` decision and mock sections.

- [X] T006 [US1] Implement `judgeLabels` (FNV-1a of pair id, order, seed; tags `[C-Z][1-9]`; first != second; b_first labels disjoint from a_first labels) in `src/orchestration/pairwise_judge.cpp` (FR-001)
- [X] T007 [US1] Implement `judgeRequest` (K7 system text incl. "have not heard", "order means nothing", band-equality rule; user turn `Brief:` / `Version <L>:` facts) in `src/orchestration/pairwise_judge.cpp` (FR-002)
- [X] T008 [US1] Implement `checkJudgeReply` (reply <= 16384 bytes, optional single ```json fence, schema `mg.lab.judge/1`, verdict label1|label2|"tie", confidence low|medium|high, evidence 1..5 strings <= 120 bytes per label, decisive_fact <= 120 bytes; codes `orch.judge.reply.*`; SHA-256 reply hash) in `src/orchestration/pairwise_judge.cpp` (FR-003)
- [X] T009 [US1] Implement `decidePair` decision table and escalation target (default `owner`) in `src/orchestration/pairwise_judge.cpp` (FR-004, FR-005)
- [X] T010 [US1] Implement `makeMockJudge` (consistent, first_position, second_position, mixed, malformed; `isMock()` true; name `mock-judge-<kind>`) in `src/orchestration/pairwise_judge.cpp` (FR-012)

## Phase 4: User Story 2 - Flip rate per provider (P1)

**Goal**: statistics, recorded verdicts and the CLI report.
**Independent test**: `cli.judge_flip_mock`, `cli.judge_flip_recorded`.

- [X] T011 [US2] Implement `parseJudgeSet` / `judgeSetFromJson` with codes `orch.judge.set.parse|schema|empty|too_many|field|duplicate_pair|same_candidate` (max 500 pairs) in `src/orchestration/pairwise_judge.cpp` (FR-007)
- [X] T012 [US2] Implement `flipStatsByProvider` (flip_rate null when valid == 0; first_position_rate over decisive verdicts; usable iff known and <= threshold 0.3) and `flipReportJson` (`mg.judge.flip/1`, note that mock rows are not model results) in `src/orchestration/pairwise_judge.cpp` (FR-006)
- [X] T013 [US2] Implement `parseRecordedVerdicts` (`mg.judge.verdicts/1`, `mock` required, line-numbered errors `orch.judge.verdicts.*`) and `decisionsFromRecorded` (missing order -> `uncertain`) in `src/orchestration/pairwise_judge.cpp`
- [X] T014 [US2] Add `src/cli/judge_cli.cpp` (`midigenesis judge flip ...`, exits 0/2/3/4/5) and dispatch plus usage line in `src/cli/main.cpp`; add the source to `src/CMakeLists.txt` (FR-008)

## Phase 5: User Story 3 - Durable judging through the provider pipeline (P2)

**Goal**: write-ahead events, uncertain handling, factory entry point.
**Independent test**: `core.pairwise_judge` durable section; `test_pairwise_judge_chain`.

- [X] T015 [US3] Implement `PairwiseJudge::begin/run/runSet/history/abandon` with events `judge.pair.request` / `judge.pair.result` (`mg.judge.event/1`), one transaction each, request before send, result before return, provider failure ends the pair, `orch.judge.uncertain` refusal, read-only refusal, no song mutation in `src/orchestration/pairwise_judge.cpp` (FR-009, FR-010, FR-013)
- [X] T016 [US3] Add `ProviderEntryPoint::PairwiseJudge` ("pairwise_judge") in `include/midigenesis/qt/provider_factory.h` and `src/qt/provider_factory.cpp` (FR-011)
- [X] T017 [US3] Write `tests/qt/test_pairwise_judge_chain.cpp`: chain for `pairwise_judge` (Claude config, consent store with grant, persistent budget + audit over a memory store), first-position scripted adapter, `PairwiseJudge::run` gives tie + flip, adapter called twice, two ledger reservations, two audit rows; entry name stable

## Phase 6: Polish

- [X] T018 [P] User guide `docs/guides/pairwise-judge.md` (what it does, CLI usage, mock labelling, no real spend without an owner cap, optional real validation)
- [X] T019 Build Release and the Qt-free core release; run targeted ctest (`core.pairwise_judge`, `cli.judge_flip`, `test_pairwise_judge_chain`, `test_provider_factory`, `core.llm_song_plan`) and `^(governance|docs)\.`; save logs in `.autonomy/evidence/MG-631/`
- [X] T020 Evidence README `.autonomy/evidence/MG-631/README.md` (source revision, commands, pass counts, CLI report excerpt, limitations: mocks only, no real flip rate)

## Optional real validation (NOT in this feature; owner cap required)

- Run the fixed set with a local Qwen `pairwise_judge` chain and (tie-break only) Claude, record replies as
  `mg.judge.verdicts/1`, report with `judge flip --verdicts`. Blocked on a new owner-approved cap.

## Requirement -> test map

| Requirement | Test |
|---|---|
| FR-001, FR-002 | core.pairwise_judge (labels, request) |
| FR-003 | core.pairwise_judge (reply contract cases) |
| FR-004, FR-005 | core.pairwise_judge (decision table, escalate) |
| FR-006, FR-012 | core.pairwise_judge (stats), cli.judge_flip_mock |
| FR-007 | core.pairwise_judge (set negatives), cli.judge_flip_bad_set |
| FR-008 | cli.judge_flip_mock, cli.judge_flip_recorded |
| FR-009, FR-010, FR-013 | core.pairwise_judge (durable section) |
| FR-011 | test_pairwise_judge_chain, test_provider_factory |
| FR-014, FR-015 | review of CLI output/guide; evidence README |

## Dependencies

Setup -> Foundational (T004, T005) -> US1 -> US2 (stats need decisions) -> US3 (durable run uses US1 helpers) -> Polish.
Parallel: T001/T002; T016 with T011-T013; T018 any time after T014.

## Implementation strategy

MVP = US1 (decision core with mocks). Then US2 (report), US3 (durability and chain). One scoped commit at the end
of the feature after converge.

## Phase 7: Convergence

- [X] T021 Document the `--text` per-provider line output and the `pairs_in_set` report field in specs/631-mg-631-two-order-llm-judge/contracts/pairwise-judge.md per plan: CLI (unrequested)
