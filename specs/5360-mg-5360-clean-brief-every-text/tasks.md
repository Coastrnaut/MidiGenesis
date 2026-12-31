---
description: "Tasks for MG-5360"
---

# Tasks: A brief that the person cleaned is clean in every text of the writer request

**Input**: Design documents from `specs/5360-mg-5360-clean-brief-every-text/`

**Tests**: asked for by the order (red first). **Box rule**: a task is ticked only from a build or test log, with the source named.
Tasks about texts only (T001, T002) have no such log; an independent reader's written report closes them (the owner's answer of 12-30 21:08,
`C:/GIT/MidiGenesis-tmp/closeout/owner-answers-gate-17.txt`). No script ticks.

## Phase 1: Setup

- [x] T001 An outside reader answers `specs/5360-mg-5360-clean-brief-every-text/checklists/requirements.md` and `specs/5360-mg-5360-clean-brief-every-text/checklists/privacy.md` item by item.
  (Source: the outside reader's report `C:/GIT/MidiGenesis-tmp/closeout/reads-mg5360-checklists.md`, sha256 902b1d4a37, both readings, 27 of 27, read at 1e05064b1d and ab3de840aa.)
- [x] T002 W1 and W2 are on the owner's word list `C:/GIT/MidiGenesis-tmp/closeout/words-g18.md`. (Source: the outside reader's report
  `C:/GIT/MidiGenesis-tmp/closeout/reads-mg5360-checklists.md`, sha256 902b1d4a37, second reading at ab3de840aa, CHK008.
  The owner's yes to the words came on 12-30 at 21:08, `owner-answers-gate-17.txt`, answer 1.)

## Phase 2: Foundational

- [x] T003 `localIntent(const Profile&, std::string_view)` in `include/midigenesis/ai/brief.h` and `src/ai/brief.cpp`, used by `fillFromProfile`; same bytes as before.
- [x] T004 `Finding::field`, `sanitise` skips findings with a field, the one list of free texts, `reviewBrief` and `cleanBrief` in `include/midigenesis/ai/brief_personal.h` and
  `src/ai/consent/brief_personal.cpp` (plan.md, Design 1 to 4 and 7; the intent has at most 400 characters).

## Phase 3: User Story 1 - Sanitise cleans the whole request (P1)

**Independent test**: `ctest -R "^test_brief_personal_gui$"`, cases `sanitiseBeforeWrite` and `sanitiseReachesEveryText`.

- [x] T005 [US1] Red first in `tests/gui/test_brief_personal_gui.cpp`: `sanitiseBeforeWrite` (exists) also checks that the intent is the one of the cleaned sentence and that Write again asks
  nothing; `sanitiseReachesEveryText`: an AI-like brief with details in the intent (a name without a cue), a section name, the tuning, the feel and a lane's role.
- [x] T006 [P] [US1] Core cases `caseBrief` in `tests/ai/brief_personal_check.cpp`: copied intent, a detail across the cut at 300 bytes, a name without a cue, repeats, the 400 characters, a clean brief unchanged.
- [x] T007 [US1] `ProofEPanel::write` in `src/gui/brief_editor.cpp` cleans with `cleanBrief` and shows the cleaned brief.

- [x] T015 [US1] Red first in `tests/gui/test_brief_personal_gui.cpp`: `sanitiseAtTheAiBriefTakesRepeats` runs the real AI brief step with Sanitise and a scripted answer, then
  Write, and searches both requests (ruling 549).
- [x] T016 [US1] `cleanSentence` in `include/midigenesis/ai/brief_personal.h` and `src/ai/consent/brief_personal.cpp`, used by `ProofEPanel::prepareAiBrief`; core case in `caseBrief`.

## Phase 4: User Story 2 - The question looks at every free text (P1)

**Independent test**: `ctest -R "^test_brief_personal_gui$"`, cases `questionLooksAtEveryText` and `keepCoversTheWriteOfTheSameSentence`.

- [x] T008 [US2] Window cases in `tests/gui/test_brief_personal_gui.cpp`: `questionLooksAtEveryText` (one planted detail at a time in the six texts beside the sentence: one question; Cancel prepares nothing; Keep sends as
  written and isn't asked again), `editNamesTheBrief` (W1 with the focus on the section names, W2 for the other texts).
- [x] T009 [US2] `reviewPersonal` in `src/gui/brief_editor.h` and `src/gui/brief_editor.cpp` takes the review; `write` asks with `reviewBrief`; W1, W2.

## Phase 5: User Story 3 - The send refuses what nobody reviewed (P2)

**Independent test**: `ctest -R "^core\.brief_personal$"`, the case `caseBriefGuard`.

- [x] T010 [P] [US3] `caseBriefGuard` in `tests/ai/brief_personal_check.cpp`: a detail only in a section name, and one in the intent with a Keep of the sentence: refused, 0 calls; with the Keep of the brief: 1 call; the row holds counts only.
- [x] T011 [US3] `prepareWrite` in `src/orchestration/sentence_song.cpp` sets `p.personal = reviewBrief(approved)`; the comment in `include/midigenesis/orchestration/sentence_song.h`.

## Phase 6: Polish

- [x] T012 Red run of T005, T008 and T015 on the code before T003 to T011 and T016, then the green run of `core.brief_personal`, `test_brief_personal_gui` and `core.proof_e_flow`; both logs named here.
  Logs in `C:/GIT/MidiGenesis-tmp/mg5360-logs/`, 2026-12-29 and 30: `red1-test.log` (b5f30d277a: `sanitiseBeforeWrite`, `questionLooksAtEveryText`, `sanitiseReachesEveryText`,
  `editNamesTheBrief` red, 9 pass), `red2-test.log` (bf838eda42: only `sanitiseAtTheAiBriefTakesRepeats` red, 13 pass), `green-test.log` (d080e59a7d: all three and `test_proof_e_gui`
  pass). T003 to T011, T015 and T016 are ticked from these logs and `green-build.log`.
- [ ] T013 Plants P1 to P5 (plan.md), only after the owner's own yes to them; until then they stay unrun patches.
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, run 20261230T231236Z, 6137 of 6137 Passed) Area tests of `tests/ai` and `tests/gui`, `agent-ninja-product`, and the renewed lists if the check asks for them.

## Dependencies

T003 → T004 → T007, T009, T011. The window tests T005, T008 and T015 were committed before the code of their story and ran red. The core cases T006 and T010
call the new functions, so they came in the same commit as the code (1e05064b1d) and have no red run of their own. US2 and US3 need T004 only. T005 and T008 share a file, T006 and T010 too.

## Implementation Strategy

US1 alone closes the leak for a brief read here; US2 and US3 close it for the AI's and the person's own texts. All three join together.
