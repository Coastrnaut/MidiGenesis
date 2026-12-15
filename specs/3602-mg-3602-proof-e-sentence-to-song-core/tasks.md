# Tasks: Proof E, one sentence to a kept song through an editable brief

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/proof-e.md, quickstart.md in this folder.
**Tests**: requested (spec FR-016): `core.proof_e_flow` (Qt-free, captured replies) and `test_proof_e_gui` (offscreen,
captured transport). Captured or mock replies only; no paid or CLI calls; a mock is never reported as a real model.
**Start condition**: implement only after batch b7 is on main (lead's word: b7f04322f, gate 7c green, 2026-12-15).
**Split (lead, 2026-12-15)**: slice 1 = MG-3602, the core proof path over captured replies: T001-T004 and T006-T008
(T005, the brief editor, is window work). Slice 2 = MG-3603 (specs/3603-mg-3603-proof-e-sentence-to-song-window; its tasks live there): T005 and T009-T012, the window,
`test_proof_e_gui`, Apply and the offline route in the window. Live sends stay parked (captured replies only).

## Phase 1: Setup

- [x] T001 Add captured replies for the two proof sentences (spec Assumptions) in tests/fixtures/proof-e/: a valid
  `mg.brief/1` reply per genre, an invalid one (prose), an oversize one (> 64 KiB), a clean funk chart, an industrial
  chart with one range error and its located repair block

## Phase 2: Foundational (blocks every story)

- [x] T002 Brief v1 type, canonical JSON (sorted keys, no spaces) and SHA-256 hash, `mg.brief/1` reader and writer, and
  the two profiles as data (funk, industrial; lanes from `dialectInfo`, kit drum names, defaults, offlinePreset funk ->
  `funk`, industrial -> `rock` stand-in) in include/midigenesis/ai/brief.h, src/ai/brief.cpp, src/ai/brief_profiles.cpp;
  field rules from data-model.md (sentence 1..4000 chars, tempo 20..300 bpm, sections 1..64 rows of 1..256 bars, lane id
  in the profile's dialect lanes, range inside the lane's)
- [x] T003 Add `VerbInput::brief` (Create only; empty keeps MG-3589 requests byte-identical) and its BRIEF section before
  FORMAT in include/midigenesis/ai/verbs.h and src/ai/verbs.cpp; extend tests/core/test_ai_verbs.cpp with the
  byte-identity check for an empty brief

## Phase 3: User Story 1 - Sentence to editable brief (P1)

Independent test: local brief of each proof sentence with explicit/inferred marks and 0 sends; captured interpreter
reply read after a confirm; invalid and oversize replies refused `brief.reply_invalid`.

- [x] T004 [US1] `localBrief` (token scanning, no regex; genre via `verbs::dialectNamedIn`), `checkBrief`,
  `interpreterText`, `readBriefReply` (one object only, at most 64 KiB) in src/ai/brief.cpp
- [ ] T005 (MG-3603) [US1] Brief editor (Band, Feel, Form, Sound; marks as text; keyboard reachable; cost line) in
  src/gui/brief_editor.h and src/gui/brief_editor.cpp, and Brief in the main text box in src/gui/simple_compose_page.cpp

## Phase 4: User Story 2 - Brief to a checked, repaired chart (P1)

Independent test: clean chart kept with 2 sends; chart with one error repaired with 1 repair send; uncertain write
blocks Brief and Write until closed; declined repair ends `declined` with nothing kept.

- [x] T006 [US2] The run (draft branch `brief/<run>`, `mg.proof_e.event/1` sent/outcome/ended events, prepare/send per
  step, import as agent "writer", chart check, F2 repair through a confirming transport, keep, open sends and close,
  one backend per run; the run record keeps by SHA-256 the profile text, interpreter text, writer text, format guide
  and each effective request (FR-006)) in include/midigenesis/orchestration/sentence_song.h and src/orchestration/sentence_song.cpp
- [x] T007 [US2] `compareBrief` (tempo +/-0.5 BPM, metre map, key as scale pitch classes, sections and bars, lanes with
  notes, locked lanes empty, kit drum names; tuning "not checked") in src/ai/brief.cpp
- [x] T008 [US2] core.proof_e_flow in tests/core/test_proof_e_flow.cpp (US1 and US2 cases plus the open-send, oversize,
  route-limit and one-backend refusals), registered in tests/core/CMakeLists.txt (mg_test_program in mg_core_tests, as core.ai_verbs)

## Phase 5: User Story 3 - Approve, or the announced offline fallback (P1)

Independent test: Apply commits main as the person with the brief hashes; Cancel adds no main version; no provider:
offline song labelled offline with mismatches shown, 0 sends.

- [ ] T009 (MG-3603) [US3] `applyKept` (person only, `candidate.stale` when main moved or the brief was edited after the preview) in src/orchestration/sentence_song.cpp and
  `offlineRequest` in src/ai/brief.cpp; Write, preview of each send, Apply and Cancel in src/gui/simple_compose_page.cpp
  and src/gui/ai_verb_panel.cpp (the brief comparison and chart check shown beside Apply; the offline route announced,
  never silent)
- [ ] T010 (MG-3603) [US3] test_proof_e_gui in tests/gui/test_proof_e_gui.cpp (offscreen: Brief, Write with a captured transport,
  repair confirm, Apply; Cancel; offline Write), picked up by the gui/test_*.cpp glob of tests/qt/CMakeLists.txt (as test_ai_verbs_gui is); core.proof_e_flow gains the
  Apply/Cancel/offline cases

## Phase 6: Polish

- [ ] T011 (MG-3603) Test-audit rows for core.proof_e_flow and test_proof_e_gui appended to tests/test-audit.tsv (append only);
  sources added to the mg_core and gui source lists; targeted tests (`core.proof_e_flow`, `test_proof_e_gui`,
  `core.ai_verbs`, `core.chart_repair_loop`, the gui suite; core.proof_e_flow times brief, check and comparison on a
  300-bar chart under 1 s) and, since CMake and tests change, `agent-ninja-product`
- [ ] T012 (MG-3603) Tick tasks, update specs/3603-mg-3603-proof-e-sentence-to-song-window/quickstart.md with what ran, and report per
  requirement

## Dependencies

T001 -> T002 -> T003 -> US1 (T004, T005) -> US2 (T006, T007, T008) -> US3 (T009, T010) -> T011 -> T012.
Parallel: T005 with T006/T007 (different files) once T004 is done; T007 with T006.
MVP: US1 + US2 in core (T001..T008): the proof path over captured replies without the window.

## Estimate

About 12-15 h of agent time: T002-T004 4 h, T006-T008 4-5 h, T005/T009/T010 window work 3-4 h, T011-T012 1-2 h
including builds and test runs.
