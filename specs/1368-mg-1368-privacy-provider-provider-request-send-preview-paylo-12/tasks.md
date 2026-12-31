# Tasks: Cache the stable song context, never the changing tail (MG-1368)

**Input**: spec.md, plan.md, data-model.md, contracts/cache-marks.md, research.md
**Tests**: requested (ledger name, planted fault).

**CTest regex**: `^backlog\.cap_0082\.|^backlog\.cap_0044\.ac01_cache_setting$|^core\.final_turn$|^core\.provider_ops$`

**Planted faults**:
- PF-1 cache marker on the changing tail: a test-only option makes `buildMessagesBody` mark the last message instead of message n; ac01 must fail naming the marked message.
- PF-2 settings not recorded: `RecordingProvider` built with the test switch that skips the `cache` field; the record check must fail.
- PF-3 caching off changes bytes: the off body compared with the MG-1330 off bytes in `tests/qt/test_cache_prefix_body.cpp` (existing).

## Phase 1: Setup

- [X] T001 Read `include/midigenesis/ai/provider.h:76-107`, `src/qt/claude.cpp:74-125`, `src/ai/provider/toolloop.cpp:37-90,160-250`, `src/ai/consent/audit.cpp:100-150,220-230,335-352`, `include/midigenesis/ai/audit.h:40-51` and `tests/qt/test_cache_prefix_body.cpp` to confirm plan references.

## Phase 2: Foundational

- [X] T002 Add `std::optional<std::size_t> stableContextTurn;` to `StructuredRequest` in `include/midigenesis/ai/provider.h` ("never serialised; hashed only when cachePrefix is true").
- [X] T003 Create `include/midigenesis/ai/cache_marks.h` and `src/ai/provider/cache_marks.cpp`: `cacheBreakpoints(req)` → ordered subset of "system", "tools", "turn:<n>"; empty when cachePrefix is false; "turn:<n>" only when `n < turns.size()`.

## Phase 3: User Story 1 - mark the song context (P1) MVP

- [X] T004 [US1] In `src/qt/claude.cpp` `buildMessagesBody`, after the messages are built, put `cache_control {"type":"ephemeral"}` on the last content block of message n (a user turn lists its tool_result blocks first and its text block last, `claude.cpp:90-97`) when `cacheBreakpoints(req)` holds "turn:<n>"; nothing else changes.
- [X] T005 [US1] In `src/ai/provider/toolloop.cpp` `runToolLoop`, before the first call, set `req.stableContextTurn = req.turns.size() - 1` when unset and turns are non-empty.
- [x] T006 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg1368_stable_context_body nos. 1516 and 6389, test_cache_prefix_body no. 1476 Passed) Write `tests/qt/test_mg1368_stable_context_body.cpp` (picked up by the tests/qt glob; MG-1330's `tests/qt/test_cache_prefix_body.cpp` stays unchanged and keeps guarding PF-3): a scripted 3-call tool conversation (turns 1, 3, 5) with caching on gives 3 markers per body (system, last tool, message 0) and 0 on messages 1..; caching off gives the MG-1330 off bytes; a one-turn request with the turn declared marks turn 0; PF-1.
- [X] T007 [US1] In `src/ai/consent/audit.cpp` `requestHash` add `"stable_turn"` only when `cachePrefix` and `stableContextTurn` are set.

## Phase 4: User Story 2 - record the settings (P1)

- [X] T008 [US2] Add `std::optional<Json> cache;` to `AuditRecord` and "cache" to `kAuditRecordOptionalFields` in `include/midigenesis/ai/audit.h`.
- [X] T009 [US2] In `src/ai/consent/audit.cpp`: set it in `RecordingProvider::send` only when `req.cachePrefix` and the provider kind is "claude" ({"prefix":true,"kind":"ephemeral","marked":[...]}); write it in `auditToJson` next to `requested_model`; read it back where `requested_model` is read; absent stays absent.
- [x] T010 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0082.ac01_record no. 6388 Passed) Write `tests/ai/privacy/mg1368_cache_record_check.cpp` (Qt-free; a test-local ModelProvider with kind Claude and isMock true): 3 records with `cache` naming system, tools, turn:0; caching off: no field; a stored audit JSON without the field round-trips byte-identical; a local-kind provider gets no field; PF-2.
- [X] T011 [US2] In `tests/privacy_provider_r7.cmake` register `backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach` running `mg_qt_tests test_mg1368_stable_context_body` (Qt guard, offscreen environment as at :55-62) and `backlog.cap_0082.ac01_record` running the Qt-free record check (PASS "mg1368_cache_record_check: OK").

## Phase 5: Polish

- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tail-marker red in group22-plants1-red.log, settings-not-recorded red in group22-plants2-red.log, both inside the tests now; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1516, 6389, 6388 Passed) Build through the build token; run the regex through the test token; enable each planted fault once.
- [X] T013 Confirm `core.provider_ops` (the audit field list check) still passes with the optional field; mg_core links no Qt; no metric rows.

## Dependencies

T001 → T002 → T003 → US1 (T004-T007) → US2 (T008-T011) → T012 → T013.

## Parallel

T004 ‖ T005 ‖ T007 (different files); T008 then T009/T010.

## Strategy

MVP: US1. 13 tasks (US1 4, US2 4). About 1.5 h; no split.

## Phase 6: Convergence

- [ ] T014 Do not mark the song-context turn in the product until the owner has agreed the wording: the Models panel tooltip and docs/guides/privacy-security.md say that only instructions and tools are kept. Make the mark a caller's option that is off (`ToolLoopOptions::cacheSongContext`) and propose the sentences, per US1/AC1 (contradicts)
- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: :130-140 and :121-128 of the body test; mg1368_cache_record_check.cpp (PF-2); gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1516, 6389, 6388 Passed) Put the planted faults PF-1 (marker on the last turn) and PF-2 (settings not recorded) into the tests, per SC-003 (partial)
- [x] T016 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: :130-140 and :121-128 of the body test; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1516, 6389 Passed) Test that a caller's own declared turn is kept, per FR-003 (partial)
