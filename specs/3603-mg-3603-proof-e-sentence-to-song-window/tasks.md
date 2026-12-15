# Tasks: Proof E window (MG-3603)

**Input**: spec.md and plan.md here; shared design in specs/3602-mg-3602-proof-e-sentence-to-song-core.
Moved from MG-3602's tasks.md (lead, 2026-12-15). Captured replies only.

- [ ] T005 [US1] Brief editor (Band, Feel, Form, Sound; marks as text; keyboard reachable; cost line) in
  src/gui/brief_editor.h and src/gui/brief_editor.cpp, and Brief in the main text box in src/gui/simple_compose_page.cpp
- [ ] T009 [US3] `applyKept` (person only, `candidate.stale` when main moved or the brief was edited after the preview) in src/orchestration/sentence_song.cpp and
  `offlineRequest` in src/ai/brief.cpp; Write, preview of each send, Apply and Cancel in src/gui/simple_compose_page.cpp
  and src/gui/ai_verb_panel.cpp (the brief comparison and chart check shown beside Apply; the offline route announced,
  never silent)
- [ ] T010 [US3] test_proof_e_gui in tests/gui/test_proof_e_gui.cpp (offscreen: Brief, Write with a captured transport,
  repair confirm, Apply; Cancel; offline Write), picked up by the gui/test_*.cpp glob of tests/qt/CMakeLists.txt (as test_ai_verbs_gui is); core.proof_e_flow gains the
  Apply/Cancel/offline cases
- [ ] T011 Test-audit row for test_proof_e_gui appended to tests/test-audit.tsv (append only); targeted tests
  (`core.proof_e_flow`, `test_proof_e_gui`, `core.ai_verbs`, `core.chart_repair_loop`, the gui suite) and, since CMake
  and tests change, `agent-ninja-product`
- [ ] T012 Tick tasks, write quickstart.md here with what ran, and report per requirement

## Dependencies

T009 core -> T005 -> T009 window -> T010 -> T011 -> T012.
