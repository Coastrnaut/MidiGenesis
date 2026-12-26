# Tasks: Critic schemas kept within the provider's schema limits (MG-1349)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/critic-schemas.md

**Test regex (targeted run)**: `^(backlog\.cap_0063\.ac01_keep_critic_schema_within_provider_l|core\.prompt_kit|core\.durable_critique_standalone|core\.mgl_schema_provider|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/1349-mg-1349-privacy-provider-critique-report-system-persist/RESUME.md (not needed, waived by the lead 2026-12-25, reversible: a work-in-progress aid that T010 deletes at the end; the work ended without one, and the outside converge of 2026-12-25 found no gap)

## Phase 2: Foundational

- [X] T002 Declare `struct CriticSchemaEntry { std::string name; std::string role; bool sent; Json schema; }`, `criticProviderSchemas()` and `criticSchemaFindings(entries, step)` with contract comments in include/midigenesis/orchestration/critic_schemas.h (Qt-free; names `critic.mgl_diff`, `critique.tool.<tool name>`, `critique.report.v1`; role `reply` | `tool_input`) (done 2026-12-24: compiled in C:/GIT/MidiGenesis-tmp/group-logs/g4/build-1.log at 289e230985; the test below passes)

## Phase 3: User Story 1 - every sent critic schema is inside the limits (P1)

**Independent test**: real-list part of `backlog.cap_0063.ac01_keep_critic_schema_within_provider_l`

- [X] T003 [US1] Implement `criticProviderSchemas()` in src/orchestration/critic_schemas.cpp: `critic.mgl_diff` from `criticDiffRequest("TRACK A", "rev-0", {}, {}, "m", 1).outputSchema` (planted placeholder values; the schema does not depend on them) (src/orchestration/prompt_kit.cpp:793), one `critique.tool.<name>` entry per tool of `critiqueClientTools(CritiqueToolContext{&kEmpty, nullptr})` (src/orchestration/durable_critique.cpp:487; static empty Composition; handlers never called) with `definition.inputSchema`, and `critique.report.v1` from `critiqueJsonSchema()` (src/evolution/critic_guided.cpp:226) with `sent = false`; order as data-model.md (done 2026-12-24: backlog.cap_0063.ac01 Passed, C:/GIT/MidiGenesis-tmp/group-logs/g4/test-partA-2.log)
- [X] T004 [US1] Implement `criticSchemaFindings` in src/orchestration/critic_schemas.cpp: for every entry with `sent`, run `step(schema)` and emit `"<name>:" + problem` for each `ProviderSchemaReport.problems` entry (problem text is `"<path>: <reason>"`); validation-only entries are skipped (done 2026-12-24: test-partA-2.log, backlog.cap_0063.ac01 Passed)
- [X] T005 [US1] In tests/core_standalone/critic_schema_limit_check.cpp: real part: `criticSchemaFindings(criticProviderSchemas(), ai::checkProviderSchema)` is empty (else print each finding with `critic_schema.limit` and fail); the set of `definition.name` of critiqueClientTools equals the list's `critique.tool.*` names, and `critic.mgl_diff` is present (else `critic_schema.unlisted <name>`) (done 2026-12-24: test-partA-2.log, the OK line is printed only when the real part holds)

## Phase 4: User Story 2 - an unsupported keyword fails naming the schema and path (P1)

**Independent test**: planted part of the same test

- [X] T006 [US2] Same file: planted copies in memory: `critic.mgl_diff` with `"maxItems": 3` on `properties.changes` → a finding starting `critic.mgl_diff:/changes:` and containing `'maxItems'`; `critique.tool.evaluate_diagnose` with `"minimum": 1` on its first property → a finding starting `critique.tool.evaluate_diagnose:/<property>:` and containing `'minimum'`; a reply schema with 25 optional properties (kMaxOptionalParameters is 24) → a finding containing `25 optional parameters exceed the limit of 24`; a reply schema with a recursive local `$ref` → a finding containing `recursive schemas are not supported`; a missing finding prints `critic_schema.planted_missed <case>` and fails (done 2026-12-24: test-partA-2.log)

## Phase 5: User Story 3 - skipping the check is detected (P2)

**Independent test**: step-skipped part of the same test

- [X] T007 [US3] Same file: run the planted `critic.mgl_diff` (maxItems) through `criticSchemaFindings` with an accept-all step (returns a default ok `ProviderSchemaReport`): require 0 findings and print `step skipped: planted keyword not reported`; a finding there prints `critic_schema.step_not_proven` and fails; print `critic_schema_limit_check: OK` only when T005, T006 and T007 all hold (done 2026-12-24: test-partA-2.log)

## Phase 6: Polish

- [X] T008 Register in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests critic_schema_limit_check core_standalone/critic_schema_limit_check.cpp)` linked to mg_core, `add_test(NAME backlog.cap_0063.ac01_keep_critic_schema_within_provider_l COMMAND mg_core_tests critic_schema_limit_check)` with PASS_REGULAR_EXPRESSION "critic_schema_limit_check: OK" and TIMEOUT 300; a row in tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it (done 2026-12-24: test #5037 registered and Passed with label tier_gate, test-partA-2.log)
- [X] T009 (2026-12-24: empty diff of the four files from b30807fb8f; group-logs/g4/test-lists-2.log: governance.interface_index passed, governance.r6_test_honesty names no test of this feature) Confirm no send path changed (git diff of src/ai/provider/structured.cpp, src/ai/provider/toolloop.cpp, src/orchestration/prompt_kit.cpp, src/orchestration/durable_critique.cpp is empty); run `mg_repo_check test-honesty` (existing runner, no new driver) and the interface index check (`-DMODE=check`, 0 defects, nothing new)
- [X] T010 (2026-12-24, build-4.log, test-all-1.log; Results in plan.md; no RESUME.md existed) Build mg_core_tests through the build token, run the test regex above, fill plan Results in specs/1349-mg-1349-privacy-provider-critique-report-system-persist/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → T005 (US1) → T006 (US2) → T007 (US3) → T008..T010. T003/T004 (library) and the test skeleton can
overlap [P] once T002 is done; T005..T007 are parts of one file and run in order.

## Strategy

MVP is US1 + US2 (the acceptance's check and its failure message); US3 adds the step-skipped proof the ledger plants.
No splits.

## Gate 4c review (2026-12-25)

- T001: RESUME.md was never written (T010 notes none existed). A work-in-progress aid; the lead waived it later the same day (see T001).
