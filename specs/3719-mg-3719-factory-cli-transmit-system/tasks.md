# Tasks: Factory CLI transmit check includes the system prompt; honest reached_model (MG-3719)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/transmit.md, quickstart.md
**Tests**: requested (test-first): tests/cli/factory/test_factory_cli_route.cpp

## Phase 1: Setup

- [ ] T001 Link mg_qt into the factory_cli_route test program and pass MG_FAKE_CLAUDE_PROGRAM for in-process invoker calls in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Declare `std::string cliTransmittedText(const std::string& system, const std::string& stdinText)` (system empty: stdin; else system + "\n\n" + stdin, no trimming) in include/midigenesis/ai/claude_cli.h and define it in src/ai/provider/claude_cli_args.cpp
- [ ] T003 Use cliTransmittedText for the checkTransmitted bytes in src/qt/claude_cli.cpp and for CliSendPreview::transmittedText() in include/midigenesis/qt/cli_studio_route.h (bytes unchanged)

## Phase 3: User Story 1 - a planned cell with a system text is sent (P1)

**Independent test**: a sheet arm with a system text, planned, consented and run with the fake claude: cell 1 replied.

- [ ] T004 [US1] Test first: sheet-arm case (sheet file from `factory sheets --show`, pinned sha256, MG-3653 brief pool) planned, consented, run with success.jsonl; record state replied, reached_model true, model_served non-empty, in tests/cli/factory/test_factory_cli_route.cpp
- [ ] T005 [US1] Build the expected bytes with cliTransmittedText(req.system, user turn) in src/qt/factory_cli_route.cpp

## Phase 4: User Story 2 - changed bytes refused before the start (P1)

**Independent test**: the factory transmit check built from a planned request refuses an invocation with a different system text; the program is not started.

- [ ] T006 [US2] Test first: in-process runClaudeCli with makeFactoryTransmitCheck(planned) and a changed --system-prompt (and a changed stdin): failure code factory.transmit_mismatch, started false; same system: passes the check, in tests/cli/factory/test_factory_cli_route.cpp
- [ ] T007 [US2] Expose `makeFactoryTransmitCheck(const mg::ai::StructuredRequest&)` in include/midigenesis/qt/factory_cli_route.h and use it inside CliSender in src/qt/factory_cli_route.cpp

## Phase 5: User Story 3 - honest records (P2)

**Independent test**: an API-key variable refuses with cli.api_key_env; record has reached_model false, model_served "", 0 tokens.

- [ ] T008 [US3] Test first: run with ANTHROPIC_API_KEY set on a planned cell: record code cli.api_key_env, bench.reached_model false, model_served "", usage 0/0; and, in process, a ClaudeCodeCliProvider whose checkTransmitted is makeFactoryTransmitCheck(a different planned request) refuses with factory.transmit_mismatch with lastStarted() false, lastStreamModel() empty and 0 tokens (inside a run the route builds both sides from the same request, so the mismatch is reached at the provider), in tests/cli/factory/test_factory_cli_route.cpp
- [ ] T009 [US3] Add `lastStarted()` and `lastStreamModel()` to ClaudeCodeCliProvider in include/midigenesis/qt/claude_cli.h and src/qt/claude_cli_provider.cpp (reset per send; stream model taken before the pinned fill-in)
- [ ] T010 [US3] Add `std::optional<bool> reachedModel` to SendOutcome in include/midigenesis/ai/factory.h; CliSender sets it from lastStarted() and sets response.model to lastStreamModel() ("" when not started or none reported) in src/qt/factory_cli_route.cpp
- [ ] T011 [US3] Use `out.reachedModel.value_or(!resp.model.empty() || resp.usage.reported)` for the bench part in src/ai/factory/factory_run.cpp

## Phase 6: User Story 4 - dry run shows the system text (P2)

- [ ] T012 [US4] Test first: `factory plan` of the sheet arm prints "cell 1 system text (exact bytes, between the lines):" followed by the exact system text, and the plain-pool plan output has no system block, in tests/cli/factory/test_factory_cli_route.cpp
- [ ] T013 [US4] Add `std::string cell1System` to RunResult in include/midigenesis/ai/factory.h, fill it in src/ai/factory/factory_run.cpp, print the block before the outbound block in src/cli/factory_batch_cli.cpp

## Phase 7: Polish

- [ ] T014 Build the needed targets and run cli.factory_cli_route plus the targeted factory, cli_send_guard, claude_cli and studio preview tests (quickstart.md steps 1-2); the existing consent, no-resend and route-mismatch cases in the same test cover FR-009
- [ ] T015 Plan-hash stability: re-plan copies of MidiGenesis-tmp/x3-diag/fresh/{funk,industrial} with the new build and compare plan sha256 and request sha256 lines with plan-funk.txt and plan-industrial.txt (quickstart.md step 3)

## Dependencies

T001, T002 -> T003 -> US1 (T004, T005) -> US2 (T006, T007) -> US3 (T008..T011) -> US4 (T012, T013) -> T014, T015.
Tests and implementation share one test file and route file, so few tasks run in parallel; T009 and T013 touch disjoint files [parallel-safe in principle].

## Implementation Strategy

MVP is US1 (unblocks X3/X4); US2 keeps the guard; US3 and US4 complete the record and dry-run honesty in the same branch.
