# Tasks: A paid answer is judged by the song's own tuning, says why it was refused, and is kept (MG-4131)

**Input**: specs/4131-mg-4131-paid-answer-range-follows-tuning/ (spec, plan, research, data-model, contracts, quickstart)

**Tests**: asked for by the spec and written first. They go the person's way (studio offscreen) and at the core.

## Phase 1: Setup

- [X] T001 Record in research.md (R1, R6) which callers of the range lookup are wrong and which test proves unchanged plans

## Phase 2: Foundational

- [X] T002 Add `NoteRange` and `noteRangeInSong(song, role, program)` to include/midigenesis/theory/low_tuning.h and src/theory/low_tuning.cpp: no range for drums and programs without an entry; "the wider end of the usual range and the song's range"; `instrumentForTrack` unchanged

## Phase 3: User Story 1 - The song's own low notes are welcome in an answer (P1)

**Goal**: one rule for every route. **Independent test**: Vary in the drop C song; notes 36 to 39 wait in Approvals.

- [X] T003 [P] [US1] Core test tests/core_standalone/tuned_answer_check.cpp, registered in tests/ai_actions.cmake: `routes` (Vary, Regenerate, revision, variant, part of a full song; notes 36 to 39), `standard` (all pitches and catalogued programs without tuning equal the usual lookup, text included; no tuning refuses what passed before; 35 is refused in drop C), `opened` (synth bass of an opened song to 23), `repair` (full-song workflow with a scripted MOCK: no repair request for note 36, one for note 35), `later` (rebase, album check, twins of a loudness change)
- [X] T004 [US1] Person's-way test tests/gui/test_mg4131_tuned_answers.cpp: window offscreen, MOCK Claude behind the real chain, drop C set through the document's tuning command, Vary and Regenerate on the guitar with notes 36 to 39, candidates in Approvals
- [X] T005 [US1] In src/orchestration/result_ingestion.cpp judge additions and changed pitches with `noteRangeInSong(base, ...)`; the message keeps its form
- [X] T006 [US1] In src/orchestration/result_ingestion.cpp count a changed note for the doubled-note rule only when its pitch or start really changes; the text gets bar and beat beside the tick
- [X] T007 [US1] In src/composer/album_bible_guard.cpp use `instrumentInSong`

## Phase 4: User Story 2 - A refusal says what is wrong (P1)

**Goal**: words instead of a code. **Independent test**: note 35; the dialog names guitar, bar, beat, note and range.

- [X] T008 [US2] New include/midigenesis/orchestration/refused_answer.h and src/orchestration/refused_answer.cpp: `refusalReasons(song, answer, issues)` gives "1 to 20 sentences of the program" with track, bar and beat; `refusalText` gives the first three and "and N more"; a name that the song does not have becomes "a track that this song does not have"
- [X] T009 [US2] In src/orchestration/contextual_actions.cpp and .h: `reason` in the preview's alternatives and in the view; `context.result` gets `reason`; the offline routes too
- [X] T010 [US2] In src/orchestration/revision_request.cpp and .h: `reason` in `revision.result`, the view and `stateText`
- [X] T011 [US2] In src/orchestration/variants/variant_jobs.cpp set `message` for a refused variant; src/gui/variant_generation_panel.cpp shows it with the code
- [X] T012 [US2] Extend tests/gui/test_mg4131_tuned_answers.cpp (dialog text) and tests/core_standalone/refused_answer_check.cpp (`words`: action, revision, variant)

## Phase 5: User Story 3 - A refused answer that was paid for is not lost (P1)

**Goal**: stored before the next send, found again. **Independent test**: AI activity lists it, also after reopening; one request in all.

- [X] T013 [US3] In refused_answer.cpp: `RefusedAnswer`, `describeRefusedAnswer`, `keepRefusedAnswer` (event `answer.refused`, schema `mg.answer.refused/1`, "the notes in words, at most 64", "or null when none could be read"), `refusedAnswers(store)` newest first
- [X] T014 [US3] In contextual_actions.cpp: the judge step stores a refused provider answer before it returns; an answer that the seam reports as malformed or cut off gets a record with its reason and no notes; a store error stops the sending; `refused` count in the result; the state text names the place
- [X] T015 [US3] In revision_request.cpp: the same before `revision.result`; `kept` in the result
- [X] T016 [US3] In src/orchestration/ai_activity.cpp and .h and src/gui/ai_activity_view.cpp: section "Refused AI answers", newest 20, older counted, notes as child rows; opened rows stay open on refresh
- [X] T017 [US3] In src/gui/context_action_dialog.cpp: reason and place in the status, also when other answers were stored
- [X] T018 [US3] Core test tests/core_standalone/refused_answer_check.cpp, registered in tests/ai_actions.cmake: `kept` (stored before the second request; notes equal the answer), `store_failure` (one request), `revision`, `old_song`, `private` (no sentence of the answer and no invented track name in the stored bytes)
- [X] T019 [US3] Extend tests/gui/test_mg4131_tuned_answers.cpp: refused answer in AI activity, reopened window, one request; the revision panel with a scripted sender

## Phase 6: Polish

- [X] T020 Rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv, a section in docs/guides/ai-composer.md, regenerated interface index
- [X] T021 Planted faults: the usual lookup in ingestion (T003, T004 fail), no store of refused answers (T018, T019 fail), only the song's range instead of the wider one (T003 `standard` fails), the code instead of words (T012 fails); note the results here
- [X] T022 Run core.r6_mgl_version_corpus and mgl.tuning_table.no_table_same_bytes, and the neighbours: backlog.cap_0532, backlog.mg4048, backlog.r8_309, AI activity, revision, full song, album, variant jobs

## Dependencies

T002 before T005. T008 before T009 to T011 and T013. T013 before T014 to T016. Tests T003, T004, T018 are written before the code they judge.
T003 and T018 are parallel (different files).

## Implementation Strategy

User Story 1 alone stops the loss and can ship first. Stories 2 and 3 follow in order.

## Results (2026-12-22)

- `backlog.mg_4131.*`: 14 of 14 pass; with the neighbours of T022 (89 tests: ranges, low tunings, opened songs, ingestion, contextual
  actions, revisions, variants, full song, album, AI activity, workspace revisions) 89 of 89.
- Proof that building a song did not change: `core.r6_mgl_version_corpus` (the committed plans of the version check, same MIDI bytes)
  and `mgl.tuning_table.no_table_same_bytes` pass. `theory::instrumentForTrack` is not changed.
- `governance.interface_index` says "MG-4131 is not in the ledger" on this branch, because its base is older than the allocation.
  Batch P has it. All other generated files are the same as in batch P.
- Taken over from batch P, because the tests of the person's way need them: 1ff7608036, 2d6117a6f2, b8f9ef20c3. Before 2d6117a6f2 no
  contextual action could use a connected model.

### Planted faults (T021, 2026-12-22, each on a build of its own, then restored and rebuilt)

| Fault | Tests that fail |
|---|---|
| Ingestion uses the usual range lookup again | ac01_every_route, ac01_later_checks, ac02_ranges_as_before, ac03_opened_song, ac04_no_repair_request, ac05_refused_kept, ac05_reason_in_words, ac05_refused_revision, the three studio tests |
| Refused answers are not stored | ac05_refused_kept, ac05_store_failure_stops, ac05_old_song, ac05_no_model_words, ac05_studio_refused_answer_kept |
| Only the song's range, not the wider of the two | ac02_ranges_as_before |
| The code instead of the words | ac05_refused_kept, ac05_reason_in_words, ac05_refused_revision, ac05_studio_refused_answer_kept, ac05_studio_refused_revision |

## Phase 7: Convergence

- [X] T023 Say "the answer changes no note" in `message` of a variant that is refused with `ingest.no_change` in src/orchestration/variants/variant_jobs.cpp; test in `words`, seen to fail first per FR-006 (partial)
- [X] T024 Say in words that the model sent no answer for `ctx.empty_reply` in src/orchestration/contextual_actions.cpp; test in `words`, seen to fail first per FR-006 (partial)
- [X] T025 Check every tuning, not only drop C, in `standard` of tests/core_standalone/tuned_answer_check.cpp per SC-004 (partial)
- [X] T026 Test that 21 refused answers list the newest 20 and count one older in `old_song` of tests/core_standalone/refused_answer_check.cpp per Edge Cases (partial)
- [X] T027 Name `refusedWithNotes` and `keptNotes` in data-model.md per plan: data model (partial)

T023 and T024: `ac05_reason_in_words` failed first ("without words: variant without a change; no answer"), then passed. T025 and T026
passed at once: the code was right, only the check was missing. After the change 89 of 89 tests pass (same list as T022).
