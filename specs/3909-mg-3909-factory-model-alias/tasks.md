---
description: "Task list for MG-3909: factory CLI arms may name a model alias"
---

# Tasks: Factory CLI arms may name a model alias (MG-3909)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in `specs/3909-mg-3909-factory-model-alias/`

**Tests**: requested by the spec (SC-001..SC-004, quickstart): `core.factory_model_alias` and `cli.factory_model_alias`.

## Phase 1: Setup

- [x] T001 Re-run `cmake --preset windows-msvc-ninja` after adding the new source and test files (sources are globbed; CMAKE_SUPPRESS_REGENERATION is ON)

## Phase 2: Foundational (blocking)

- [X] T002 Add `isCliModelAlias(std::string_view)` (exactly "opus", "sonnet", "haiku"), `CliInvocation::allowModelAlias` (default false) and `CliExpectations::modelAlias` in include/midigenesis/ai/claude_cli.h
- [X] T003 In src/ai/provider/claude_cli_args.cpp accept the model when `allowModelAlias && isCliModelAlias(model)`; keep `cli.model_invalid` for every other non-id; update the `--model` flag note in src/ai/provider/claude_cli_flags.cpp ("pins the full model id, or a named alias for the factory route")
- [X] T004 In src/ai/provider/claude_cli_stream.cpp, with `expect.modelAlias` set and `expect.model` empty, fail with `cli.model_swap` when the init model does not start with `claude-<alias>-` or an assistant message model differs from the init model
- [X] T005 Add `bool allowModelAlias = false` to `ClaudeCodeCliConfig` in include/midigenesis/qt/claude_cli.h; in src/qt/claude_cli_provider.cpp pass it to `CliInvocation` and set `expect.modelAlias` (and an empty `expect.model`) for an alias; set it in src/qt/factory_cli_route.cpp (the factory route only)
- [X] T006 Add `Arm::modelAlias` and the codes `kModelResolvedSchema` ("mg.factory.model_resolved/1"), `kModelsSchema` ("mg.factory.models/1") in include/midigenesis/ai/factory.h

## Phase 3: User Story 1 - run songs on the alias (P1)

**Goal**: an alias arm plans, is approved and sends with `--model opus`; each record names the answering model.
**Independent test**: core.factory_model_alias arm/args/stream cases; cli.factory_model_alias plan and first send.

- [X] T007 [US1] In src/ai/factory/factory_spec.cpp parseArm: for `route: cli` with model `opus`, `sonnet` or `haiku` (other models unchanged; a non-id is refused at send with `cli.model_invalid`), for an alias set `a.modelAlias` and pin `"model_alias"` in the pinned JSON (label input); fixed ids unchanged
- [X] T008 [US1] In src/ai/factory/factory_run.cpp add `model_alias` and `model_resolved` (the answering model, "" when absent) to the attempt records of alias arms only
- [X] T009 [US1] In src/cli/factory_batch_cli.cpp print `model: alias: <alias> (the CLI resolves it at send time; each cell records the model that answered)` after the label line of `factory plan`/`--dry-run` for alias arms only
- [X] T010 [P] [US1] Add fixtures tests/fixtures/claude_cli/success_opus56.jsonl (success.jsonl with claude-opus-5-6) and success_sonnet56.jsonl (claude-sonnet-5-6); list them in tests/fixtures/claude_cli/README.md

## Phase 4: User Story 2 - never mix models silently (P1)

**Goal**: a resolved-model change records a boundary, pauses with `factory.model.resolved_changed`, resumes only after consent.
**Independent test**: cli.factory_model_alias 5-5 then 5-6 sequence; core in-process route case.

- [X] T011 [US2] In src/ai/factory/factory_run.cpp keep `model-resolved.json` (fields "schema, alias, model, since {cell, attempt}, boundaries [{from, to, cell, attempt, at, at_utc, accepted_at (null while pending), accepted_at_utc}]") for alias arms: load at start; under the start lock after each answer set the first model, or append one pending boundary per new `to`, flag the record `model_boundary {from,to}` and halt `paused` with `factory.model.resolved_changed` and an event `model_boundary`
- [X] T012 [US2] In the gate of src/ai/factory/factory_run.cpp refuse every start while a boundary is pending (`factory.model.resolved_changed`, nothing sent); covers run, rerun and interleave (all go through runFactory)
- [X] T013 [US2] In writeConsent (src/ai/factory/factory_run.cpp) accept pending boundaries: set accepted_at, set `model` to the newest `to`, write `model_boundaries_accepted` into consent.json only when something was pending; print `model boundary accepted: <from> -> <to> at cell N` from src/cli/factory_batch_cli.cpp
- [X] T014 [US2] Add the fake's fixture sequence in tests/tools/fake_claude_cli.cpp (`FAKE_CLAUDE_FIXTURE_SEQ` paths separated by `;`, `FAKE_CLAUDE_SEQ_COUNTER` counter file; the Nth start replays the Nth fixture, the last repeats) and forward both names in src/cli_ws/factory_host.cpp (fake only)

## Phase 5: User Story 3 - see the models the CLI knows (P2)

**Goal**: `factory models [--claude PATH] [--json]` lists ids, likely alias resolutions and the version with no send.
**Independent test**: planted package folder in core and cli tests; the fake is never started.

- [X] T015 [P] [US3] Create src/ai/factory/factory_models.cpp: `scanCliPackage(path)` (at most 512 MiB in 8 MiB chunks with overlap; ids `claude-(opus|sonnet|haiku)-[0-9-]+`, trailing `-` trimmed; likely = highest numeric tuple without an 8-digit part; version from `versions/<name>`, a same-size file in `../share/claude/versions`, `package.json` beside `cli.js`, else unknown; files_read listed) and `findCliPackage()` (PATH file lookup only: claude.exe, claude, claude.cmd -> node_modules/@anthropic-ai/claude-code/cli.js); declare in include/midigenesis/ai/factory.h
- [X] T016 [US3] Add `factory models [--claude PATH] [--json]` to src/cli/factory_batch_cli.cpp (before the `--run` check; usage text; isFactoryBatchCommand) printing the contract text of contracts/factory-models.md

## Phase 6: Tests and polish

- [X] T017 [P] Create tests/core_standalone/factory_model_alias_check.cpp and register `core.factory_model_alias` in tests/core/CMakeLists.txt: parseArm (alias accepted, label differs, fixed id unchanged, "opus-latest" refused), buildCliArgs (alias only with opt-in), parseCliStream (family and in-cell checks), runFactory with an in-process cli route stub (boundary, pause, gate refusal, consent acceptance, no resend), scanCliPackage over planted files
- [X] T018 Create tests/cli/factory/test_factory_model_alias.cpp and register `cli.factory_model_alias` in tests/cli/CMakeLists.txt: midigenesis_ws plan line, `--model opus` via FAKE_CLAUDE_RECORD, the 5-5 then 5-6 sequence pause at one job, consent then continue with no resend, and `factory models --claude <planted>` with the fake never started
- [x] T019 Add rows for the new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them, and honesty entries in tests/r6/end_user_paths/honesty-reasons.json if needed
- [x] T020 (amendment 002) Regenerate tests/resources/generated/reference/interfaces/interface-index.json (new schemas, command and codes) and check it prints 0 defects
- [x] T021 Build the touched targets through the build token and run the targeted tests (own tests, factory|cli_send|cli_args|cli_usage|mg3769|mg3773, ^governance\.(interface_index|r6_test_honesty)$, product guards because tests/ and CMake change)

## Dependencies

- T002 → T003, T004, T005; T006 → T007, T011, T015.
- US1 (T007-T010) before US2 (T011-T014); US3 (T015-T016) independent of US1/US2 after T006.
- T017-T018 after their stories; T019-T021 last.

## Parallel examples

- T010 and T015 touch disjoint files and can be written beside T007-T009.

## Implementation strategy

MVP = US1 (alias arm sends and records the model). US2 makes it safe for batches; US3 is the advisory check.

## Phase 7: Convergence

- [x] T022 (amendment 002) Make the interface index (tests/resources/generated/reference/interfaces/interface-index.json, driver tests/mcp/governance/interface_index/interface_index.cmake) name the `factory models` command and the codes `factory.model.resolved_changed` and `cli.model_invalid`/`cli.model_swap` for alias arms, or record in the spec why batch commands and codes are outside the index; today it holds only the two new schemas, per FR-013 (partial)
