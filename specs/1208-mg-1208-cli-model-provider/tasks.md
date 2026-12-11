# Tasks: MG-1208 CLI model provider

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provider-and-factory.md
**Tests**: required (fake claude only, mocks).

## Phase 1: Setup

- [ ] T001 Declare ClaudeCodeCliConfig, ClaudeCodeCliProvider and cliCellRecordJson in include/midigenesis/qt/claude_cli.h

## Phase 2: Foundational

- [ ] T002 Add ProviderEntryPoint::ExperimentCli ("experiment_cli"), `std::optional<ClaudeCodeCliConfig> claudeCli` in ProviderChainOptions and `const ClaudeCodeCliConfig* claudeCli` in AdapterSpec in include/midigenesis/qt/provider_factory.h

## Phase 3: User Story 1 - single-turn request through the factory (P1)

**Independent test**: fake success fixture through an experiment_cli chain returns the fixture text and a record with backend cli.

- [ ] T003 [US1] Write the factory round-trip, record and transcript cases in tests/qt/test_claude_cli_provider.cpp
- [ ] T004 [US1] Implement ClaudeCodeCliProvider::send (FR-005/FR-006/FR-013) and the cell record (FR-007, "attempt (1), switched_from ("")") in src/qt/claude_cli_provider.cpp
- [ ] T005 [US1] Build the CLI chain in ProviderFactory::build (third adapter choice, Claude kind, not billable, no account failover/key ring/payload) and the CLI previewPayload in src/qt/provider_factory.cpp

## Phase 4: User Story 2 - refusals (P1)

- [ ] T006 [US2] Add cases for multi-turn, tools, output schema, tool results, no consent, wrong model and cancel (no fake record file written) in tests/qt/test_claude_cli_provider.cpp

## Phase 5: User Story 3 - factory keeps the CLI to experiment lanes (P1)

- [ ] T007 [US3] Add `factory.cli_entry`, `factory.cli_options` and the three-way `factory.adapter_config` rule in src/qt/provider_factory.cpp
- [ ] T008 [US3] Add cases for all 8 non-experiment entry points, combined configs, key ring/accounts/payload approval, missing consent and the preview in tests/qt/test_claude_cli_provider.cpp

## Phase 6: Polish

- [ ] T009 Extend rule provider-adapter-factory-only to ClaudeCodeCliProvider and allow src/qt/claude_cli_provider.cpp in docs/architecture/dependency-rules.json
- [ ] T010 Build through the build token; run `^test_claude_cli_provider$`, `^test_provider_factory` and `^governance\.` through the test token

## Dependencies

T001, T002 first; T004 before T005; US2/US3 after US1 (same files); T009 any time after T004; T010 last.
Parallel: T003 with T004 (different files); T009 with T006.

## Strategy

MVP is US1 (ledger acceptance); US2 and US3 close the safety surface (Q2, Q4).
