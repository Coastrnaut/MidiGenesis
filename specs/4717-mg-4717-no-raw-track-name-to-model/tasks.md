# Tasks: No raw track name in text sent to a model (MG-4717)

**Input**: `specs/4717-mg-4717-no-raw-track-name-to-model/` (spec.md, plan.md, research.md, data-model.md, contracts/window-place.md, quickstart.md)

**Tests**: requested (test-first, planted names, outbound bytes).

Format: `- [ ] Txxx [P?] [Story?] description with file path`

## Phase 1: Setup

- [ ] T001 Bind MG-4717 to this folder with `mg_ledger bind` (lead or the implementing agent; not done at spec time) and merge current main into the group branch

## Phase 2: Foundational (blocks every story)

- [ ] T002 Add `StableId trackId` to `StudyWindow` in include/midigenesis/orchestration/full_song_workflow.h:57-65 and set it from `t->id` in `studyWindows`, src/orchestration/full_song_workflow.cpp:129-136
- [ ] T003 Add `StableId trackId = 0` ("0 = unknown, gives the window's track") to `WindowPlace` in include/midigenesis/orchestration/result_ingestion.h:176-180 and declare `windowTrackWords(const Composition&, const WindowPlace&)` per contracts/window-place.md
- [ ] T004 Pass `w.trackId` at both callers: src/orchestration/full_song_workflow.cpp:834 and tests/tools/real_validation.cpp:5238
- [ ] T005 Confirm the base snapshot's track ids equal the reference's ids on the full-song route (research.md R2); write the finding into research.md R2; if they differ, record it and keep the "the window's track" fallback (no name)

## Phase 3: User Story 1 - The repair turn never names a track by its own name (P1) MVP

**Goal**: FR-001..FR-004, FR-007, FR-008. **Independent test**: planted songs, outbound bytes after the privacy layer hold no raw name.

### Tests first

- [ ] T006 [US1] Add a planted-names case to tests/qt/fs/fsd_same_call.cpp: duplicate "Velvet" x2, "Harbour" renamed "Quay" in the snapshot, "Jo", a name with a line break and a control character; run the window route with a scripted model that rejects the first draft through `SongScopedProvider` + `PrivacyFilteredProvider` (names not shared) and a capturing inner provider; assert 0 occurrences of each planted name (whole word for "Jo", raw and JSON-escaped forms) in every captured request; it fails before T008-T010
- [ ] T007 [US1] Add a direct formatter case to tests/qt/fs/fsd_same_call.cpp next to the existing one at :528: `formatRepairIssueLines` with each plant gives exactly the words of contracts/window-place.md (`track at position N (counted from 0)`, `the window's track`, the sent name); and a unique plain name gives today's bytes (SC-003)

### Implementation

- [ ] T008 [US1] Implement `windowTrackWords` in src/orchestration/result_ingestion.cpp per contracts/window-place.md (never reads `window.track` for output)
- [ ] T009 [US1] Replace the fallback in `formatRepairIssueLines`, src/orchestration/result_ingestion.cpp:332-334, with `windowTrackWords`; the unparsable-draft line at :335 uses the same place
- [ ] T010 [US1] Change `windowRequestText`, src/orchestration/full_song_workflow.cpp:214-235: `track` = `windowTrackWords`, `task` = `keyName(words)@from-to` (neutral forms `track<i>@...` and `track@...`); the internal `w.key` (:143) is unchanged; pass the base song from the call at :753
- [ ] T011 [US1] Add a duplicate-name case to the canonical set of `repairIssueTextSha256` (result_ingestion.cpp near :391) and update the expected hash constant in tests/qt/fs/fsd_same_call.cpp; experiment records keep the old value (FR-008)

## Phase 4: User Story 2 - A private-marked track's name is never sent (P1)

**Goal**: FR-005. **Independent test**: marked song, 0 requests; formatter has no marked name.

- [ ] T012 [P] [US2] Add a private-marked case to tests/qt/fs/fsd_same_call.cpp: song with a track "Secret Choir" marked private (`setPrivateMarks`, include/midigenesis/core/private_marks.h); the full-song route is refused before any send (full_song_workflow.cpp:622-624), the capturing provider counts 0 requests; a direct `formatRepairIssueLines` call on that song (with a duplicate "Secret Choir" so the name is not unique) has no "Secret Choir"

## Phase 5: User Story 3 - Every other model-bound name is accounted for (P2)

**Goal**: FR-006. **Independent test**: each audit row re-read at the merge revision.

- [ ] T013 [P] [US3] Re-run the audit search over src/ (track and section names written into request text, tool results or tool inputs) at the revision being merged; update research.md R5 rows and file:line; every row has a decision
- [ ] T014 [US3] For research.md R5 row 15 (chart repair lane list, src/orchestration/chart_repair.cpp:92, 211): check whether the chart repair and revise routes refuse a song with private marks before send; write the answer into research.md and, if not, list it for the lead as a proposed follow-up id in the final report (do not fix here)

## Phase 5b: User Story 4 - A shared name never carries a fragment of a private word (P1, lead addition)

**Goal**: FR-011, SC-005 (plan Design 7: policy-first safe form, only for cut names; no word-boundary cut).
**Independent test**: planted 70-byte names through `SongScopedProvider` + `PrivacyFilteredProvider`, outbound bytes captured.

- [ ] T020 [US4] Test first: in tests/ai/privacy/mg4717_shared_name_cut_check.cpp (privacy area, beside payload_guard_check; registered in tests/core/CMakeLists.txt; CTest `core.mg4717_shared_name_cut`), sharing on: (a) a 70-byte
  track name with "Rosalind" starting at byte 60, and one starting at byte 56 (implement finding: the numbered cut of MG-3551 is at 64 bytes less the " #<id>" ending, 61 for " #7", so a term at byte 60 leaves 1 letter and only the byte-56 plant leaves "Rosal"), personal terms {"Rosalind"}; (b) a listed secret across byte 64; send a request
  naming the default sent name through `SongScopedProvider` + `PrivacyFilteredProvider` with a capturing provider; assert 0
  fragments (whole words, case-insensitive, that are prefixes of 3+ characters of the term or secret) in the outbound bytes, raw
  and JSON-escaped; a reply naming the safe form maps back to the song's name (1 of 1); (c) a name of at most 64 bytes and (d) a
  70-byte name with no listed term or secret give the same outbound bytes as today (cut between letters, `#<id>` ending kept;
  SC-003); (e) two cut names whose safe forms collide: the second gets the next ` #n` ending, never the default form; it fails
  before T021-T022
- [ ] T021 [US4] In src/ai/consent/privacy.cpp `sanitizeRequest` (:374-404), with `shareTrackNames` on, build for each track of
  `req.songTracks` whose default sent name was cut the pair (default sent name, safe sent name): safe = `redactText` of the
  one-line name with the person's policy first, then today's cut (`text::cutBetweenLetters` to `kMaxNameBytes`, then to
  `kMaxSentTrackNameBytes` less the ending, keeping the default form's ` #id` ending, src/ai/consent/sent_names.cpp:26-30); keep
  a pair only where safe differs from default; a safe form equal to another track's sent or safe form gets the next ` #n`
  ending. src/ai/consent/sent_names.cpp and include/midigenesis/core/text.h are NOT changed (plan Design 7, reviewer 2026-12-25)
- [ ] T022 [US4] In src/ai/consent/privacy.cpp, replace each default form by its safe form before the redaction pass (same
  one-pass rule as `replaceTrackNames`, JSON-escaped forms included) and map the safe form back to the song's name in
  `PrivacyFilteredProvider::send` (:440-452) through the shared alias in `songTrackAliases` (:304-316); a route that sends sent
  names without `SongScopedProvider` gets no safe form and is listed by T013 as a proposed follow-up

## Phase 6: Polish and cross-cutting

- [ ] T015 Review every item of checklists/requirements.md and checklists/privacy.md against spec, plan and contract; tick only items met, fix the spec or plan for the rest; report 100% ticked (before /speckit-analyze is re-run)
- [ ] T016 Tell research (message through the lead) that `repairIssueTextSha256` changes, with the old and new values, before the part joins (FR-008, research.md R4)
- [ ] T017 Confirm no new person-visible text; if one was added, mark it owner wording in the test and the report (FR-009)
- [ ] T018 Targeted tests (cycle-time rule 2) through the build and test tokens, per quickstart.md: build `fsd_same_call`, the US4 core test program (T020) and the touched targets; `ctest -R` for the `fsd_same_call` slots (`fullsong.fsd_*`, `fullsong.issue_text_*`, `fullsong.repair_turn_location`, new `fullsong.raw_name_*`) and the US4 core privacy test (`core.mg4717_shared_name_cut`), plus the orchestration, fullsong, ai and privacy area tests; and `ctest --preset agent-ninja-product` because tests/ changes
- [ ] T019 Write converge.md (/speckit-converge) and commit

## Dependencies

- T001 → T002-T005 → US1 (T006-T011) → US2 (T012 needs T002-T004 only, may run beside US1 after Phase 2)
- US4 (T020-T022) is independent of US1-US3 (different files: privacy.cpp and tests/core only) and may run beside them; T020 → T021 → T022
- US3 (T013-T014) is independent of code and may run any time after Phase 2
- T015-T019 last

## Parallel examples

- After Phase 2: T012 [US2] and T013 [US3] beside T006-T011.
- US4: T020-T022 (privacy.cpp, tests/core) beside US1 (orchestration files).

## Implementation strategy

MVP = US1 (the leak on the live route). US2 adds the marked-song guard test; US3 closes the class; US4 closes the cut-fragment leak when names are shared.
