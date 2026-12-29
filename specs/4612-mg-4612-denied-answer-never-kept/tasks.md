# Tasks: A denied answer is never kept (MG-4612)

**Tests**: required (FR-007, SC-001..SC-003), written first and seen red. Scripted mock adapters only. Boxes ticked by hand from the
implementer's own logs.

## Phase 1: Setup

- [ ] T001 Read tests/qt/test_response_isolation_chain.cpp and the chain options for the audit transcript and the persistent audit hook (src/qt/provider_factory.cpp:464-503) to know how a test turns transcripts on for each copy

## Phase 2: Foundational

- [x] T002 Add a scripted case table to tests/qt/test_response_isolation_chain.cpp: one answer per denial code (`response.unexpected_tool`, `response.tool_input`, `response.malformed_json`, `response.oversized`, `response.encoding`, `response.injection`, `provider.malformed`), one clean answer, one stream cut short (part text) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)

## Phase 3: User Story 1 - A denied answer leaves no copy behind (P1)

**Independent Test**: the chain with transcripts on, read the audit record and the song transcript hook's input.

- [x] T003 [US1] Test: with the chain audit transcript on, every denial case gives a record with its `failureCode`, usage, model, request id and stop reason, and a transcript with empty answer text, empty part text and no tool calls; see it red (FR-002, FR-003, SC-001) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [ ] T004 [US1] Test: with a persistent audit and the studio's own `onRecorded` hook (MainWindow's lambda, src/gui/mainwindow.cpp:310-321, not a test hook: an offscreen MainWindow on a song open for writing with a test cipher), the song's kept transcript for every denial case holds no answer text, part text or tool-call arguments; see it red (FR-002)
- [x] T015 [US1] Test: after a denied call through the studio chain, read the song's `provider_audit` row back from the store: it holds the failure code and kind and no response hash (FR-003, SC-004); see it red (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [ ] T016 [US1] Test (tests/cli/studio, beside the MG-4363 held-reply tests): `studio provider send` with a scripted mock whose answer isolation denies writes no part of the denied text into the run manifest, the `--out` result or a script's run files; it may print it (FR-010); see it red, then make the CLI studio skip writing a held reply whose response is `isolationDenied`
- [x] T017 [US1] Test row in T005: a `response.malformed` body handed over by the Claude adapter (src/qt/claude.cpp:397-399, scripted) is kept as part text with transcripts on, redacted, and absent with transcripts off (FR-011) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [x] T005 [US1] Test: the clean answer's kept transcript and the cut stream's part text are byte-identical to the values before the change (fixtures captured first) (FR-004, SC-002) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [ ] T006 [US1] Test: transcripts off gives the same records as before; a request refused before sending (`validateRequest`) gives a failed record with its code, no response hash and no kept transcript, chain or song (Edge Cases, FR-008) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/) (opened again on 2026-12-29, outside reading B1: the code kept a transcript and the test allowed it; see amendment 001, A004)
- [x] T007 [US1] Add `bool isolationDenied = false;` to `StructuredResponse` in include/midigenesis/ai/structured.h with a one-line comment (MG-4612) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [x] T008 [US1] In src/qt/provider_factory.cpp set `bad.isolationDenied = true` in `ValidatingProvider::send` (:41-50), and push `validation` before `persistent_audit` (:477) and `audit` (:500); budget layers stay below it (FR-001) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [x] T009 [US1] In src/ai/consent/audit.cpp `keptTranscript` (:457) leave `responseText`, `partText` and `toolCalls` empty when `r.isolationDenied` is set; keep request, stop reason and usage (FR-002, FR-003) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [x] T010 [US1] Update the pinned layer lists in tests/qt/test_provider_factory.cpp (:103, :175, :485), tests/qt/test_claude_cli_provider.cpp (:73) and tests/qt/test_pairwise_judge_chain.cpp (:97) to the new order (FR-005) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)

## Phase 4: Polish

- [x] T011 Change docs/guides/ai-composer.md:1236 to say the checking layer sits just inside the audit, and keep :1246 "A denied response's content is not used, sent on or recorded" (FR-006) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [ ] T012 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/: planted-4612-old-order.patch (validation pushed last again) and planted-4612-part-text-kept.patch (builder keeps `partText` for a denial; T003 and T004 red, no other test), and the old-order plant turns T003 and T004 plus the T010 layer-order tests red; also planted-4612-cli-writes-denied.patch (the CLI studio writes the held denied text into `--out`; T016 red) and planted-4612-row-hash.patch (a response hash recorded for a denied call; T015 red); keep each CTest log beside its plant (SC-003)
- [x] T013 Run `ctest --preset agent-ninja-release -R "response_isolation|provider_factory|claude_cli_provider|pairwise_judge|transcript|audit" -j 8` through the test token, and the product guards since tests/ changed; tick from that log only (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4612-plants-run-2026-12-24/)
- [ ] T014 Converge table (FR/SC to file:line and registered test) for the outside converge

## Dependencies

T001-T002 before T003-T006 and T015-T017; tests red before T007-T010; T011-T014 last. T010 goes in the same commit as T008.

## Parallel examples

T003-T006 are cases in one file (sequential); T011 can run beside T010.

## Implementation strategy

One commit: field, order, builder, pinned lists, guide, with the tests.
