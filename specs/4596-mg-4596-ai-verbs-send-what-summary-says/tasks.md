# Tasks: The AI verbs send what the privacy summary says (MG-4596)

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder
**Tests**: required (spec FR-008, SC-001..SC-004); written first and seen red.
**Boxes**: ticked only from the implementer's own build and test logs, by hand (group brief rule 8).

## Phase 1: Setup (owner gate)

- [ ] T001 Record the owner's yes (or no) for FR-003 (outbound text) and FR-005 (the summary sentence) with its time in specs/4596-mg-4596-ai-verbs-send-what-summary-says/spec.md Clarifications; on "no" to FR-003, do only T008, T009, T012-T014 with the fallback sentence

## Phase 2: Foundational

- [ ] T002 Add the person's privacy policy (shareTitle, shareTrackNames) to VerbInput in include/midigenesis/ai/verbs.h and fill it from the studio's privacy settings in src/gui/ai_verb_panel.cpp for both routes (no new header outside src/ai or src/gui)

## Phase 3: User Story 1 - What I was told is what is sent (P1)

**Goal**: with both settings off, no title and no track name in the outbound text of any verb, on both routes.
**Independent Test**: tests/gui/test_api_verb_route.cpp and tests/gui/test_ai_verbs_gui.cpp capture the outbound text of one verb.

- [ ] T003 [P] [US1] Write the API route test (song "Winter Letters", tracks "Anna's bass" and "Lead"; settings off then on and one of each; every note of the song is still in the text, FR-004) in tests/gui/test_api_verb_route.cpp, once with the song in MGL form (no chart: the decompiler path, src/mgl/decompiler.cpp:101) and once in chart form (title line and lane `name=`); see it red
- [ ] T004 [P] [US1] Write the Claude Code route test with the stand-in CLI (same song, settings and both song forms) in tests/gui/test_ai_verbs_gui.cpp; see it red
- [ ] T005 [P] [US1] Write the reply-mapping test (a reply that edits `bass 1` lands on "Anna's bass"; a reply using the real name maps as today; an unknown name is refused; the call record holds no name map, FR-009) in tests/unit/test_privacy.cpp or the verbs unit test beside it; see it red
- [ ] T006 [US1] In src/ai/verbs.cpp write `(title withheld)` and role names (songTrackAliases, include/midigenesis/ai/privacy.h:77) into the song text (MGL, plain event lines, and a chart text's title line and lane `name=` values), the scope, the locks text, the maps and the critique when the settings are off; track names before redaction (FR-001, FR-002, edge cases)
- [ ] T007 [US1] In checkVerbReply (src/ai/verbs.cpp) map role names back to the base song's tracks before checking and applying (FR-006); the name map is never stored (FR-009)

## Phase 4: User Story 2 - The summary says the whole song is sent (P1)

**Goal**: the summary's statements are true of the outbound text.
**Independent Test**: tests/unit/test_privacy.cpp compares the summary with a captured verb text.

- [ ] T008 [P] [US2] Write the FR-008 test in tests/unit/test_privacy.cpp: build the verb request text for the song in MGL form and in chart form (with a chart comment), and compare it with the summary for each route's provider; fail on a "Not sent" title or track-name statement the text contradicts, and on a chart comment sent while no statement says so; see it red
- [ ] T009 [US2] Change the `score_context` statement in src/ai/consent/privacy_summary.cpp:52-55 to the owner-approved FR-005 sentence
- [ ] T010 [US2] Check the local-server s5a exception line (privacy_summary.cpp:58-65) against docs/guides/privacy-security.md (around :842) and align the page

## Phase 5: Polish

- [ ] T011 Write the plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4596-title-left.patch (title left in the MGL song text, decompiler path); T003, T004 and T008 turn red and no other test (SC-003); keep its CTest log beside it; never in the repository
- [ ] T015 Write and run the other SC-003 plants beside T011, each with its CTest log: planted-4596-chart-name-left.patch (chart title line or lane `name=` left; T003, T004, T008 red), planted-4596-locks-name-left.patch (a track name left in the locks text; T003, T004, T008 red), planted-4596-role-not-mapped.patch (a reply's role name not mapped back; T005 red), planted-4596-map-stored.patch (the name map written into the call record; T005 red), planted-4596-comment-clause-dropped.patch (the comments clause dropped from the score_context sentence; T008 red); never in the repository
- [ ] T012 [P] Update docs/guides/ai-composer.md (around :1195-1197 and :1438-1443) and docs/guides/privacy-security.md in the same commit as T009 (FR-007)
- [ ] T013 Run the feature tests through the test token (`ctest --preset agent-ninja-release -R "api_verb_route|ai_verbs|privacy" -j 8`) and the studio suite; tick only from that log
- [ ] T014 Converge table (each FR and SC to its product entry point, file:line and registered test name), left for the outside converge

## Dependencies

T001 before all code; T002 before T006/T007/T009; tests (T003-T005, T008) before their code; US1 and US2 can run in parallel after T002; T011-T015 last.

## Parallel examples

T003, T004, T005 and T008 are in different files and can be written together.

## Implementation strategy

MVP is US1 (the privacy promise holds). US2 is small and should land in the same commit as the page changes.
