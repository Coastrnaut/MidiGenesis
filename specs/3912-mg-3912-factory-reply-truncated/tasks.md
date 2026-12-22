# Tasks: Factory reply cut off at the output limit (MG-3912)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/truncated-class.md](contracts/truncated-class.md),
[data-model.md](data-model.md), [research.md](research.md)

**Tests**: required by FR-007 (planted streams only)

## Phase 1: Setup

- [ ] T001 [P] Add the planted streams factory_truncated.jsonl, factory_truncated_empty.jsonl and factory_truncated_continued.jsonl to tests/fixtures/claude_cli/ with their lines in tests/fixtures/claude_cli/README.md

## Phase 2: User Story 1 - a cut-off song is not taken for a finished one (P1)

**Goal**: held with `factory.reply_truncated`. **Independent test**: `core.factory_run`, `cli.factory_cli_route`.

- [ ] T002 [US1] In src/ai/factory/factory_run.cpp class a reply without a failure and with the final stop reason `max_tokens` or `model_context_window_exceeded` as `truncated`, held, and write its record: code `factory.reply_truncated`, reply.txt, `reply_sha256` and `turns` when there is text, no join; name the class in include/midigenesis/ai/factory.h (FR-001, FR-002, FR-003)
- [ ] T003 [US1] In src/ai/factory/factory_cells.cpp give a held `truncated` attempt the bench state `stopped`, and in src/orchestration/factory_record.cpp refuse its import with `factory.record_attempt` (FR-004)
- [ ] T004 [US1] Tests: with and without text, both stop reasons, envelope, not sent again and one rerun, in tests/core_standalone/factory_run_check.cpp; the fake Claude program and the refused import in tests/cli/factory/test_factory_cli_route.cpp

## Phase 3: User Story 2 - finished replies are unchanged (P1)

**Goal**: only the final stop reason decides. **Independent test**: the continued stream is replied and joined.

- [ ] T005 [US2] Test the continued reply in tests/cli/factory/test_factory_cli_route.cpp and run every existing factory test unchanged (FR-005, SC-003)

## Phase 4: Polish

- [ ] T006 Name the class, the code and what to do in docs/cli/README.md (FR-006)

## Dependencies

T002 → T003 → T004 → T005; T001 before T004; T006 any time.

## Implementation strategy

One step: the whole feature is one class rule with its records and tests.
