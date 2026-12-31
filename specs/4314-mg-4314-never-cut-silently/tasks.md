# Tasks: MG-4314 A text for an AI is never cut silently

**Input**: Design documents from `specs/4314-mg-4314-never-cut-silently/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/refusal.md

**Tests**: asked for. They are written before the code. No test contacts an AI or a server outside this computer.

A box is ticked only when the code was compiled and the named test ran. Until then every box stays open.

## Phase 1: Setup

- [X] T001 List every route with its limit, what the person sees and what goes out, in `specs/4314-mg-4314-never-cut-silently/research.md` **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): research.md section 2 holds the list of routes R1-R14, C1-C8

## Phase 2: Foundation (blocks all stories)

- [X] T002 Write the Qt-free test program `tests/ai/privacy/never_cut_check.cpp` with one case for each group below, and register `core.never_cut.*` in `tests/privacy_provider_r7.cmake` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.whole, refused, verbs, budgets, later, records #4861-4866 passed (tests/privacy_provider_r7.cmake:200) (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T003 Add `longestText`, `longestPlace`, `textLimit`, `withheld` and `tooLong()` to `RedactionReport`, the constant `kMaxTextBytes` = 400,000 as the default of `maxTurnChars`, and `textTooLongFailure` in `include/midigenesis/ai/privacy.h` and `src/ai/consent/privacy.cpp`; `sanitizeRequest` measures and never shortens (FR-001, FR-004, FR-005, FR-006) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.whole, core.never_cut.refused, test_privacy passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T004 Add `refusalBeforeSend` with the default "no refusal" to `ModelProvider` in `include/midigenesis/ai/provider.h`; answer it in `PrivacyFilteredProvider` and pass it on in `SongScopedProvider` (`src/ai/consent/privacy.cpp`) and `ProviderChain` (`src/qt/provider_factory.cpp`) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.budgets, core.never_cut.verbs, backlog.mg_4314.ac01_every_route_entry passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 3: User Story 1 - A long song goes out whole (P1)

**Goal**: 20,001 bytes and more arrive with no byte missing, on every route.

**Independent test**: `core.never_cut.*` and `test_mg4314_never_cut` compare the text that was made with the text that arrived.

- [X] T005 [P] [US1] Case `whole` in `tests/ai/privacy/never_cut_check.cpp`: instructions, turn and tool answer of 20,001 bytes; exactly the limit with a last letter of two, three and four bytes; 20,000 bytes and less stay the same **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.whole #4861 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [P] [US1] Write `tests/qt/test_mg4314_never_cut.cpp`: chains for Claude (each entry), local server and Claude Code against a server on this computer or a scripted answer; the body that arrives holds the whole text **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_mg4314_never_cut #1286, backlog.mg_4314.ac01_chain_whole #2061, ac01_every_route_entry #2068 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T007 [US1] Change the tests that expect a cut: `tests/unit/test_privacy.cpp`, `tests/core_standalone/r6_tool_result_redaction_check.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_privacy #1199 and core.r6_tool_result_redaction #415 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 4: User Story 2 - A text that is too long is refused, free of charge (P1)

**Goal**: one byte over the limit gives 0 requests, 0 bookings, the code and a plain message.

**Independent test**: the same programs count requests and read the bookings.

- [X] T008 [P] [US2] Case `refused` in `tests/ai/privacy/never_cut_check.cpp`: the limit plus one byte in each place, a limit in the middle of a letter, a text over 8 MiB, the message of `contracts/refusal.md`, no part of the text in it **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.refused #4862 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T009 [P] [US2] Case `verbs` in `tests/ai/privacy/never_cut_check.cpp`: `ApiVerbRoute` refuses before consent, writes no journal and no call record **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.verbs #4863 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T010 [P] [US2] Case `budgets` in `tests/ai/privacy/never_cut_check.cpp`: shared budget, role output budget, campaign, repeat policy, role calls and router count and reserve nothing; the role's report names the code (FR-011) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.budgets #4864 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T011 [P] [US2] In `tests/qt/test_mg4314_never_cut.cpp`: 0 connections, budget ledger and persistent budget empty, on Claude and local chains; the batch sender refuses before saving; the note of a plan for Generate > Compose names the reason (FR-011) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4314.ac02_chain_refused #2062, ac02_claude_code_refused #2063, ac03_compose_note #2065, core.never_cut.records #4866 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T012 [P] [US2] Write `tests/gui/test_mg4314_never_cut_studio.cpp`, the person's way: tab AI verbs with the Claude API, Compose with AI, and AI Regenerate, Vary and Revise, each with a text over the limit; no request, the message on the screen **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_mg4314_never_cut_studio #1643 and backlog.mg_4314.ac03_studio_ai_verb, ac03_studio_compose_with_ai, ac01_studio_regenerate, ac01_studio_vary, ac01_studio_revise passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T013 [US2] Refuse in `PrivacyFilteredProvider::send` before anything behind it (`src/ai/consent/privacy.cpp`) (FR-002, FR-003) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.refused, backlog.mg_4314.ac02_chain_refused passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T014 [US2] Ask in `ApiVerbRoute::preview` and before the consent check of `send` (`src/ai/api_verb_route.cpp`) (FR-008) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.verbs, backlog.mg_4314.ac03_studio_ai_verb passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T015 [US2] Ask before reserving in `src/orchestration/parallel_roles.cpp`, `src/orchestration/role_output_budget.cpp`, `src/orchestration/batch_campaign.cpp`, `src/workspace/retry_policy.cpp`; pass the question on in `src/gui/composer_session.cpp` and `src/orchestration/roles/role.cpp` (FR-009) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.budgets passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T016 [US2] Do not count the refusal in `src/orchestration/roles/role.cpp`, `src/orchestration/routing.cpp`, `src/gui/ai_connection.cpp` (FR-009) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.budgets passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T017 [US2] Show the reason: `src/orchestration/contextual_actions.cpp`, `src/gui/ai_song_flow.cpp`, `src/ai/provider/resilience.cpp` (FR-011) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4314.ac03_studio_compose_with_ai, ac01_studio_regenerate/vary/revise passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T018 [US2] Refuse a plan over 48,000 bytes in `src/cli/studio/studio_critique_s5a.cpp`, exit code in `src/cli/studio/studio_core.cpp`, cases in `tests/cli/studio/critique/critique_s5a_check.cpp` (FR-016) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.studio_critique_s5a #3353 and cli.studio_critique_s5a_loopback #3355 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 5: User Story 3 - Later requests follow the same rule (P2)

**Goal**: tool turns and repair turns go out whole or are refused.

**Independent test**: case `later` counts the requests of a tool loop and of a repair.

- [X] T019 [P] [US3] Case `later` in `tests/ai/privacy/never_cut_check.cpp`: a tool answer of 20,001 bytes that the loop lets through; a second request over the limit; a repair turn; the loop's own limit with the same bytes as before and the full size in the record **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.later #4865 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T020 [US3] Add `shortenedFrom` to `ToolLoopEvent` in `include/midigenesis/ai/toolloop.h` and fill it in `src/ai/provider/toolloop.cpp` (FR-010) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.later #4865 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 6: User Story 4 - The program and its pages tell the truth (P3)

**Goal**: no text says "cut" where the program refuses.

**Independent test**: the texts after an accepted and a refused request; the public pages.

- [X] T021 [P] [US4] Change `tests/qt/test_send_report.cpp` and its registration in `tests/qt/CMakeLists.txt`: refused requests are counted for each model (FR-012) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_send_report #1323 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T022 [P] [US4] Cases for the payload view in `tests/qt/test_mg4314_never_cut.cpp` and for the privacy summary and the audit link in `tests/ai/privacy/never_cut_check.cpp` (FR-013, FR-014) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4314.ac03_preview_says_refused #2064, core.never_cut.records #4866 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T023 [US4] Send report version 2 in `include/midigenesis/ai/send_report.h`, `src/ai/consent/send_report.cpp`, `src/qt/provider_factory.cpp` (FR-012) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_send_report #1323, test_send_report_window #1736 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T024 [US4] Wording in `src/qt/payload.cpp` and `src/ai/consent/privacy_summary.cpp` (FR-013) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4314.ac03_preview_says_refused, core.never_cut.records passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T025 [US4] Name an attempt only when the send made one, in `src/workspace/provider_audit.cpp` (FR-014) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.never_cut.records #4866, backlog.mg_4314.ac02_chain_refused passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T026 [US4] Public pages: `docs/guides/privacy-security.md`, `docs/guides/ai-composer.md`, `docs/cli/README.md` (FR-017) **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): privacy-security.md:136, ai-composer.md:667, docs/cli/README.md:3760 say it

## Phase 7: Finish

- [x] T027 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: planted-4314-old-default.patch is there) Write the planted fault (the old default of 20,000 bytes and the old cut) as `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4314-old-default.patch`; it never goes into `src/`, `include/` or `tools/` on the branch (SC-003)
- [x] T028 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/guides/privacy-security.md:159-162; src/gui/ai_song_flow.cpp:561 names MG-4314 at the condition) Merge main after the next batch is on it; correct "Long texts are cut" and the sentences around it in `docs/guides/privacy-security.md`, and the condition for shown messages in `src/gui/ai_song_flow.cpp`
- [X] T029 Configure anew and build the targets of `quickstart.md`; run the tests of this feature; save the log **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: all tests matching quickstart's "never_cut" passed (#1286, #1643, #4861-4866) (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [ ] T030 Apply the planted fault, build, run, see one failure for each route class, take it out again, build and run; save both logs
- [ ] T031 Run on the last commit: the tests of the changed folders and all of `policy.*`, `docs.*`, `governance.*`, `ux.*`, `cli.*parity*`, `ai.untrusted_text_boundary`, `core.r7_linux_build_*`, `core.shell_settings`, `test_keyboard_action_map`, the capability and the audit checks; compare the consent texts, the usage guard and the network rules with main: no difference (FR-015)
- [ ] T032 Run the factory's tests and compare the bytes of the stored plans (SC-004)
- [ ] T034 [US4] Say in a role's song summary when the value of a constraint was shortened: `src/orchestration/context_compression.cpp`, the page, and tests in `tests/unit/test_orch_context.cpp` and `tests/ai/privacy/never_cut_check.cpp`; planted fault without the remark (FR-018)
- [x] T033 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: nothing of this branch is left in .specify/feature.json on main) Restore `.specify/feature.json` to the content of main

## Dependencies

- T002 to T004 come before everything else.
- User Story 2 needs the measurement of T003. User Stories 3 and 4 need T013.
- T028 waits for the lead. T029 to T032 wait for the go to build.

## Parallel work

The test tasks of one phase touch different cases and can be written side by side. T021, T023 and T024 are independent of T015
to T018.

## Strategy

User Stories 1 and 2 belong together: without the refusal, the higher limit only moves the fault. They are the smallest part
that may be delivered. User Stories 3 and 4 follow on the same branch.

## Phase 8: Convergence

- [ ] T035 Make the program help of `studio critique s5a` name the plan limit in bytes (48,000 bytes), as the refusal and docs/cli/README.md do, in src/cli/studio/studio_critique_s5a.cpp, with a check of the sentence, per FR-016 (partial)
