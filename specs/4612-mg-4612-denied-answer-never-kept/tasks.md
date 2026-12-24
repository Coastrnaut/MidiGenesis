# Tasks: A denied answer is never kept (MG-4612)

**Tests**: required (FR-007, SC-001..SC-003), written first and seen red. Scripted mock adapters only. Boxes ticked by hand from the
implementer's own logs.

## Phase 1: Setup

- [ ] T001 Read tests/qt/test_response_isolation_chain.cpp and the chain options for the audit transcript and the persistent audit hook (src/qt/provider_factory.cpp:464-503) to know how a test turns transcripts on for each copy

## Phase 2: Foundational

- [ ] T002 Add a scripted case table to tests/qt/test_response_isolation_chain.cpp: one answer per denial code (`response.unexpected_tool`, `response.tool_input`, `response.malformed_json`, `response.oversized`, `response.encoding`, `response.injection`, `provider.malformed`), one clean answer, one stream cut short (part text)

## Phase 3: User Story 1 - A denied answer leaves no copy behind (P1)

**Independent Test**: the chain with transcripts on, read the audit record and the song transcript hook's input.

- [ ] T003 [US1] Test: with the chain audit transcript on, every denial case gives a record with its `failureCode`, usage, model, request id and stop reason, and a transcript with empty answer text, empty part text and no tool calls; see it red (FR-002, FR-003, SC-001)
- [ ] T004 [US1] Test: with a persistent audit and an `onRecorded` hook, the hook's `keptTranscript` result for every denial case holds no answer text, part text or tool-call arguments; see it red (FR-002)
- [ ] T005 [US1] Test: the clean answer's kept transcript and the cut stream's part text are byte-identical to the values before the change (fixtures captured first) (FR-004, SC-002)
- [ ] T006 [US1] Test: transcripts off and a request refused before sending give the same records as before (Edge Cases)
- [ ] T007 [US1] Add `bool isolationDenied = false;` to `StructuredResponse` in include/midigenesis/ai/structured.h with a one-line comment (MG-4612)
- [ ] T008 [US1] In src/qt/provider_factory.cpp set `bad.isolationDenied = true` in `ValidatingProvider::send` (:41-50), and push `validation` before `persistent_audit` (:477) and `audit` (:500); budget layers stay below it (FR-001)
- [ ] T009 [US1] In src/ai/consent/audit.cpp `keptTranscript` (:457) leave `responseText`, `partText` and `toolCalls` empty when `r.isolationDenied` is set; keep request, stop reason and usage (FR-002, FR-003)
- [ ] T010 [US1] Update the pinned layer lists in tests/qt/test_provider_factory.cpp (:103, :175, :485), tests/qt/test_claude_cli_provider.cpp (:73) and tests/qt/test_pairwise_judge_chain.cpp (:97) to the new order (FR-005)

## Phase 4: Polish

- [ ] T011 Change docs/guides/ai-composer.md:1236 to say the checking layer sits just inside the audit, and keep :1246 "A denied response's content is not used, sent on or recorded" (FR-006)
- [ ] T012 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/: planted-4612-old-order.patch (validation pushed last again) and planted-4612-part-text-kept.patch (builder keeps `partText` for a denial); each turns T003 or T004 red (SC-003)
- [ ] T013 Run `ctest --preset agent-ninja-release -R "response_isolation|provider_factory|claude_cli_provider|pairwise_judge|transcript|audit" -j 8` through the test token, and the product guards since tests/ changed; tick from that log only
- [ ] T014 Converge table (FR/SC to file:line and registered test) for the outside converge

## Dependencies

T001-T002 before T003-T006; tests red before T007-T010; T011-T014 last. T010 goes in the same commit as T008.

## Parallel examples

T003-T006 are cases in one file (sequential); T011 can run beside T010.

## Implementation strategy

One commit: field, order, builder, pinned lists, guide, with the tests.
