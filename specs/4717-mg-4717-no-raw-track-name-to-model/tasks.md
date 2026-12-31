# Tasks: No raw track name in text sent to a model (MG-4717)

**Input**: `specs/4717-mg-4717-no-raw-track-name-to-model/` (spec.md, plan.md, research.md, data-model.md, contracts/window-place.md, quickstart.md)

**Tests**: requested (test-first, planted names, outbound bytes).

Format: `- [ ] Txxx [P?] [Story?] description with file path`

## Phase 1: Setup

- [ ] T001 Bind MG-4717 to this folder with `mg_ledger bind` (lead or the implementing agent; not done at spec time) and merge current main into the group branch

## Phase 2: Foundational (blocks every story)

- [x] T002 Add `StableId trackId` to `StudyWindow` in include/midigenesis/orchestration/full_song_workflow.h:57-65 and set it from `t->id` in `studyWindows`, src/orchestration/full_song_workflow.cpp:129-136
- [x] T003 Add `StableId trackId = 0` ("0 = unknown, gives the window's track") to `WindowPlace` in include/midigenesis/orchestration/result_ingestion.h:176-180 and declare `windowTrackWords(const Composition&, const WindowPlace&)` per contracts/window-place.md
- [x] T004 Pass the base song and `w.trackId` at every caller of `windowRequestText`: src/orchestration/full_song_workflow.cpp:762, 843; tests/tools/real_validation.cpp:4485-4487, 5183, 5238, 5239; and tests/qt/fs/fsd_same_call.cpp:515-533 (the MG-3817 privacy case), which builds its own window place with a nonzero id and no longer reuses `late->key` as the sent task (J4717 B1)
- [x] T005 Confirm the base snapshot's track ids equal the reference's ids on the full-song route (research.md R2); write the finding into research.md R2; if they differ, record it and keep the "the window's track" fallback (no name)

## Phase 3: User Story 1 - The repair turn never names a track by its own name (P1) MVP

**Goal**: FR-001..FR-004, FR-007, FR-008. **Independent test**: planted songs, outbound bytes after the privacy layer hold no raw name.

### Tests first

- [ ] T006 [US1] Add planted-names cases to tests/qt/fs/fsd_same_call.cpp (spec US1, Clarifications J4717 revision). How names reach the route: the route composes its own reference (`full_song_workflow.cpp:627`; base a copy of it, `:80-84`, `:658`), so each case builds a planted base snapshot (nonzero track ids), the route's own window and requests (`windowRequestText`, `formatRepairIssueLines`, `checkWindowDraft` lines into `planFeedbackTurn`) for every attempt (first request, repair after an unparsable draft, repair after a draft with issues, plan-feedback turn), and sends each through `SongScopedProvider`, then (a) `PrivacyFilteredProvider` with names withheld, (b) with names shared, (c) no privacy layer, into a capturing provider. Plants (each must fail with the fix removed; plant patches in C:/GIT/MidiGenesis-tmp/spec-handover/): duplicate "Velvet" x2 on the second track, asserted in chains b and c (AS1); "Harbour" renamed "Quay" with the id kept (words "Quay", 0 x "Harbour") and with the id gone (`the window's track`, `track@...`, 0 x "Harbour" and "Quay") (AS2, AS2b); "Jo" (AS3); a duplicate name with a line break and a control character, chains b and c (AS4); unique "Song for Greta" with names withheld, and shared with the personal term "Greta" (AS6). Checks over every captured byte, raw and JSON-escaped, case-insensitive: whole words split at every character that is not a letter or digit (`_` splits, so `song_for_greta` and `greta` count); a substring search of the planted name in the `task`, `track` and window-place fields; the `task` field matches `^track[0-9]*@[0-9]+-[0-9]+$`. The real-route tests (`fullsong.repair_turn_location`, `fullsong.fsd_*`) cover the id match and SC-003 on the composed reference. AS3 and SC-001 cover the turn text and request fields only; the tool-use arm's tool results are outside them (research.md R5 rows 17c, 17e)
- [x] T007 [US1] Add a direct formatter case to tests/qt/fs/fsd_same_call.cpp next to the existing one at :528: `formatRepairIssueLines` with each plant gives exactly the words of contracts/window-place.md (`track at position N (counted from 0)`, `the window's track`, the sent name); and a unique plain name gives today's bytes (SC-003)

### Implementation

- [x] T008 [US1] Implement `windowTrackWords` in src/orchestration/result_ingestion.cpp per contracts/window-place.md (never reads `window.track` for output)
- [x] T009 [US1] Replace the fallback in `formatRepairIssueLines`, src/orchestration/result_ingestion.cpp:332-334, with `windowTrackWords`; the unparsable-draft line at :335 uses the same place
- [x] T010 [US1] Change `windowRequestText`, src/orchestration/full_song_workflow.cpp:214-235: `track` = `windowTrackWords`; `task` = `track<i>@<from>-<to>` with `i` the position of the track with the window's id in the base snapshot, or `track@<from>-<to>` when no track has that id (or the id is 0), never built from a name (no `keyName` of any words; J4717 B1); the internal `w.key` (:143) is unchanged and never sent
- [x] T011 [US1] In the canonical set of `repairIssueTextSha256` (result_ingestion.cpp near :391) give the canonical song's track the nonzero id 1 and its window that id ("0 = unknown, gives the window's track"), add a duplicate-name window and a window whose id is not in the song, so the hash moves for those two cases only; update the expected constant in tests/qt/fs/fsd_same_call.cpp and spec-handover/mg-4717/repair-hash.txt; experiment records keep the old value (FR-008)

## Phase 4: User Story 2 - A private-marked track's name is never sent (P1)

**Goal**: FR-005. **Independent test**: marked song, 0 requests; formatter has no marked name.

- [ ] T012 [P] [US2] Add a private-marked case to tests/qt/fs/fsd_same_call.cpp: song with a unique track "Secret Choir" marked private (`setPrivateMarks`, include/midigenesis/core/private_marks.h); the real full-song route is refused before any send (full_song_workflow.cpp:622-624), the capturing provider counts 0 requests; a direct `formatRepairIssueLines` call on that song with the window on that track and a draft entry naming "Secret Choir" has no "Secret Choir" in any line (window place and entry place); the plant that drops the private-part check must make it fail (a doubled name would not)

## Phase 5: User Story 3 - Every other model-bound name is accounted for (P2)

**Goal**: FR-006. **Independent test**: each audit row re-read at the merge revision.

- [x] T013 [P] [US3] Re-run the audit search over src/ (track and section names written into request text, tool results or tool inputs) at the revision being merged; update research.md R5 rows and file:line, including rows 17a-17d (`planFeedbackTurn` :36-43, :783; `draftValidator` :726; window tool results :786-790; consent preview src/qt/payload.cpp:59, 79, 94) and row 15 (chart_repair.cpp:92, 211 raw `t.name`); every row has a decision. Re-run on the merged revision (2026-12-28, onto e954205230); rows added for the AI verbs and the other places of F3 in converge-4717-g14.md. Ticked 2026-12-28 on the lead's order: the outside reader read the new rows at 76a6fbe416 (C:/GIT/MidiGenesis-tmp/closeout/converge-4717-g14.md, "Second reading", Requirements and boxes: every row has a decision and a place; rows 28, 30 and 31 were not opened at the code)
- [x] T014 [US3] For research.md R5 row 15 (chart repair lane list, src/orchestration/chart_repair.cpp:92, 211): check whether the chart repair and revise routes refuse a song with private marks before send; write the answer into research.md and, if not, list it for the lead as a proposed follow-up id in the final report (do not fix here). Chart repair and revise: owned by MG-4719. Ticked 2026-12-28 on the lead's order: confirmed by the outside reader at 76a6fbe416 (the same report, "Second reading", Requirements and boxes)

## Phase 5b: User Story 4 - A shared name never carries a fragment of a private word (P1, lead addition)

**Goal**: FR-011, SC-005 (plan Design 7: policy-first safe form, only for cut names; no word-boundary cut).
**Independent test**: planted 70-byte names through `SongScopedProvider` + `PrivacyFilteredProvider`, outbound bytes captured.

- [x] T020 [US4] Test first: in tests/ai/privacy/mg4717_shared_name_cut_check.cpp (privacy area, beside payload_guard_check; registered in tests/core/CMakeLists.txt; CTest `core.mg4717_shared_name_cut`), sharing on: (a) track id 7,
  so the numbered cut of MG-3551 is at 61 bytes (64 less " #7"): a 70-byte name with "Rosalind" starting at byte 56 (the cut keeps
  "Rosal") and one starting at byte 58 (keeps "Ros"), personal terms {"Rosalind"}; (b) a listed secret across the cut (byte 64
  less the " #<id>" ending, starting at byte 56); send a request
  naming the default sent name through `SongScopedProvider` + `PrivacyFilteredProvider` with a capturing provider; assert 0
  fragments (by both checks of the spec Clarifications, case-insensitive: prefixes of 3+ characters of the term or secret) in the outbound bytes, raw
  and JSON-escaped; a reply naming the safe form maps back to the song's name (1 of 1); (c) a name of at most 64 bytes and (d) a
  70-byte name with no listed term or secret give the same outbound bytes as today (cut between letters, `#<id>` ending kept;
  SC-003); (e) two cut names whose safe forms collide: the second gets the next ` #n` ending, never the default form; (f) id 7,
  a name with a control character that is 62 bytes after cleaning (`text::oneLine` turns it into a blank, length kept; 62 > 61,
  so MG-3551 numbers and cuts it, `sent_names.cpp:26-30`), with "Rosalind" at byte 54 (the default cut keeps "Rosalin");
  every fragment check also splits words at `_` and at every character that is not a letter or digit (so `_rosal` counts) and
  searches the sent and safe forms as substrings; (g) the preview bytes (`sanitizeRequest` as `src/qt/payload.cpp:59` calls it,
  with the song tracks) equal the sent bytes; (h) names shared, term "Greta", a unique track "Song_for_Greta": no `greta` by
  either check (FR-012); (a), (b), (f) fail before T021-T022 and (h) before T024
- [x] T021 [US4] In src/ai/consent/privacy.cpp `sanitizeRequest` (:374-404), with `shareTrackNames` on, build for each track of
  `req.songTracks` whose default sent name was cut (the numbered form of MG-3551, whose cleaned name is longer than 64 bytes less the ` #<id>` ending, so 59-64-byte names that are not plain too) the pair (default sent name, safe sent name): safe = `redactText` of the
  one-line name with the person's policy first, then today's cut (`text::cutBetweenLetters` to `kMaxNameBytes`, then to
  `kMaxSentTrackNameBytes` less the ending, keeping the default form's ` #id` ending, src/ai/consent/sent_names.cpp:26-30); keep
  a pair only where safe differs from default; a safe form equal to another track's sent or safe form gets the next ` #n`
  ending. src/ai/consent/sent_names.cpp and include/midigenesis/core/text.h are NOT changed (plan Design 7, reviewer 2026-12-25)
- [x] T022 [US4] In src/ai/consent/privacy.cpp, replace each default form by its safe form before the redaction pass (same
  one-pass rule as `replaceTrackNames`, JSON-escaped forms included) and map the safe form back to the song's name in
  `PrivacyFilteredProvider::send` (:440-452) through the shared alias in `songTrackAliases` (:304-316); a route that sends sent
  names without `SongScopedProvider` gets no safe form and is listed by T013 as a proposed follow-up

- [x] T024 [US4] FR-012: in src/ai/consent/privacy.cpp give `replaceTerm` (:45-60, personal terms) its own boundary test,
  a letter or digit only, so `_` ends a word; leave `wordChar` (:43) and the alias pass (:216, :243-245) unchanged
- [x] T023 [US4] (a reading; independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, part 4, sha256 dcea685408, read at fa8b25def2: a yes once research.md R5 row 17d names the batch check and the Claude Code preview; 3b270710fe did that in rows 17d and 22, and closeout/reads-g34b.md, sha256 c6da4c15e4, read at db82fdb4f3, says "T023 is a yes now"; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Check every caller of the consent preview (src/qt/payload.cpp:59, 79, 94 and their callers): each builds the preview with the request's song tracks, so the preview shows the safe form (FR-011); fix a caller on this route that passes none, list any other in research.md R5 row 17d

## Phase 5c: After the outside reading for gate 14 (converge-4717-g14.md, 2026-12-28)

- [x] T025 [US5] Test first (F1, FR-008, SC-006): slot `windowNames` in tests/qt/fs/fsc_records.cpp, CTest `fullsong.fsc_window_names`: a mocked run with and without tool use; each accepted note names a request or tool answer of its own window, no request or receipt row under window 0, the checkpoint, the request log and the tool log name the windows by the plan's keys; an older checkpoint with one saved answer and one open request sends nothing
- [x] T026 [US5] `windowOfSentTask` in src/orchestration/full_song_workflow.cpp, used by tests/tools/real_validation.cpp (raw request log, checkpoint, tool log, mock), tests/core_standalone/full_song_mocks.h and tests/orchestration/song_outcome/song_outcome_mocks.h; the expected values of the tests that were red are not changed
- [x] T027 [US4] Test first (F2, FR-012 with ruling 505, SC-007): tests/ai/privacy/mg4717_own_names_check.cpp, CTest `core.mg4717_own_names`: the tools and tool results of every role with the user names "Max", "Mark", "Grace" and "Lane"; the program's names in every place of a request; names and running text replaced; a secret in a tool description still removed
- [x] T028 [US4] src/ai/consent/privacy.cpp: `ownName` for running text, the strict form for names, tool descriptions without the personal words, a pair in `safeSharedNames` for an uncut shared name that looks like a program name (plan Design 9)
- [x] T029 [US2] `rawNamePrivate` in tests/qt/fs/fsd_same_call.cpp checks the code of the refusal, `private.part` (F5)
- [x] T030 [US5] Test first (N1 of the second reading, FR-008, SC-006), in the slot of T025: a checkpoint without `window_request_text_sha256`, and one with another value, each with one window not started, is refused (exit 2), sends nothing and keeps its bytes; with the same value the run goes on
- [x] T031 [US5] `windowRequestTextSha256` in src/orchestration/full_song_workflow.cpp and its line in `fullsongSettings` (tests/tools/real_validation.cpp), plan Design 11
- [x] T032 [US4] Test first (N2, FR-012, SC-007), in tests/ai/privacy/mg4717_own_names_check.cpp: a shared track called "max", "Max" or "MAX", used as a JSON key in the instructions, a message and a tool answer, is replaced, `max_velocity` stays, and the answer leads back to "max"
- [x] T033 [US4] `safeSharedNames` in src/ai/consent/privacy.cpp asks what the text pass makes of the name as a JSON key; the preview counts the replacements (plan Design 9)
- [x] T034 [US4] Test first (red on f2100f8179, FR-012 case (c), SC-007), in tests/ai/privacy/mg4717_own_names_check.cpp: MGL's own words stay for the user names "Max", "Dorian" and "Change" where MGL or its grammar is sent; "Max" in a lyric, a title and a file name, and a shared track called "MAX_LEAP", are replaced; an answer damaged by the path rule (MG-5320) is compared as text
- [x] T035 [US4] `mglWords`, `mglScales`, `mglScalePlaces`, `carriesMgl` and `mglWord` in src/ai/consent/privacy.cpp; `safeSharedNames` asks about the name in a text with MGL (plan Design 9)
- [x] T036 [US5] `withOldTaskNames` in tests/qt/fs/fsa_route.cpp: the old request hash of `fullsong.fsa_resume_identity` holds with the old task names put back; no expected value changed (red on f2100f8179; plan Design 12)

## Phase 6: Polish and cross-cutting

- [ ] T015 Review every item of checklists/requirements.md and checklists/privacy.md against spec, plan and contract; tick only items met, fix the spec or plan for the rest; report 100% ticked (before /speckit-analyze is re-run). The items reopened for J4717 (requirements.md 5 items; privacy.md CHK002, 007, 011, 015, 016, 018, 028, 029) and the new CHK032-CHK044 stay open for research's re-check; implement does not resume before it
- [ ] T016 Tell research (message through the lead) the old and new values of the three changed texts, before the part joins: `repairIssueTextSha256`, the GEN census `census_sha256` (tests/tools/real_validation.cpp:4485-4487) and the first-request bytes (`fullsongFirstRequest`, :5183); runs from before and after are never pooled (FR-008, research.md R4); values in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/repair-hash.txt. Closed by: "Research was told the old and new values of all three texts on <date>."
- [ ] T017 Confirm no new person-visible text; if one was added, mark it owner wording in the test and the report (FR-009)
- [x] T018 (gate 15, run MG-1807 20261229T104250Z at c6a238703a, test-product.log: every test named here passed; only `fullsong.fsc_qualify_local` was skipped) Targeted tests (cycle-time rule 2) through the build and test tokens, per quickstart.md: build `fsd_same_call`, the US4 core test program (T020) and the touched targets; `ctest -R` for the `fsd_same_call` slots (`fullsong.fsd_*`, `fullsong.issue_text_*`, `fullsong.repair_turn_location`, new `fullsong.raw_name_*`) and the US4 core privacy tests (`core.mg4717_`), plus all of `fullsong\.`, `core\.full_song_`, `gen\.census`, `backlog\.cap_(0056\.ac02|0084\.ac01|0216\.ac01|0228\.ac02)`, the orchestration, ai and privacy area tests; and `ctest --preset agent-ninja-product` because tests/ changes
- [ ] T019 Write converge.md (/speckit-converge) and commit

## Dependencies

- T001 → T002-T005 → US1 (T006-T011) → US2 (T012 needs T002-T004 only, may run beside US1 after Phase 2)
- US4 (T020-T024) is independent of US1-US3 (different files: privacy.cpp and tests/core only) and may run beside them; T020 → T021 → T022 → T023, T024
- US3 (T013-T014) is independent of code and may run any time after Phase 2
- T015-T019 last
- T025 → T026; T027 → T028; T029 stands alone; T030 → T031; T032 → T033; T034 → T035; T036 stands alone; T018 and T019 after all of them
- J4717 revision (2026-12-25): implement does not resume until research's re-check of the reopened checklist items (T015)

## Parallel examples

- After Phase 2: T012 [US2] and T013 [US3] beside T006-T011.
- US4: T020-T022 (privacy.cpp, tests/core) beside US1 (orchestration files).

## Implementation strategy

MVP = US1 (the leak on the live route). US2 adds the marked-song guard test; US3 closes the class; US4 closes the cut-fragment leak when names are shared.

## Where the ticks of 2026-12-29 come from

- T002-T005, T007-T011, T021, T022, T024-T026, T028-T031, T033, T035, T036: build and test of 2f787f2fe8, 114 of 114 passed (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/green2-build.log and green2-test.log). By test: `fullsong.raw_name_formatter`, `fullsong.raw_name_planted`, `fullsong.issue_text_hash`, `fullsong.repair_turn_location` (T002-T005, T007-T011); `core.mg4717_shared_name_cut` (T021, T022, T024); `fullsong.fsc_window_names` (T025, T026, T030, T031); `core.mg4717_own_names` (T028, T033, T035); `fullsong.raw_name_private_mark` (T029); `fullsong.fsa_resume_identity` (T036; red on f2100f8179 in green-test.log).
- T020, T027, T032, T034: red in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/old-privacy-reds.log, the tests and all other sources of 2f787f2fe8 linked with an older `privacy.cpp`; green in gate 15 (run MG-1807 20261229T104250Z at c6a238703a, test-product.log).
  - T020: with 7ebec207bc (before T021 and T022) (a), (b), (e), (f) and (h) fail; with a2dada5593 (before T024) only (h); with the three later versions it passes, as the task says.
  - T027: with 3ad6642d5c (before T028) the program's names are replaced in tool descriptions, answers and field names. The failures come for "Max" and "Lane"; "Mark" and "Grace" are compared too.
  - T032: with a35dcf2390 (before T033) a track called "max" goes out as a JSON key, and the answer doesn't lead back to it; with e4811c6738 that passes.
  - T034: with e4811c6738, whose `privacy.cpp` is the one of f2100f8179, the nine failures are all about words of MGL. No answer is damaged by the path rule any more since MG-5320; at 2f787f2fe8 four were compared as text.
- Still open: T001 (the lead's), T006 and T012 (they ask for planted faults, which need the owner's yes), T015, T019 (outside reader), T016 (research not told yet), T017, T023 (no log shows it).
