# Converge: MG-4399 (an unsaved AI answer is tried again and never lost without a question)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 tried again after every save | src/gui/composer_session.cpp:233, src/gui/composer_session.cpp:1085 | tests/gui/test_unsaved_answer_kept.cpp:231 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:258 savedAfterAnEdit | not run yet |
| FR-002 stored on its own version | src/gui/composer_session.cpp:1019; during a run src/gui/composer_session.cpp:574, src/orchestration/coordinator.cpp:1019 | tests/gui/test_unsaved_answer_kept.cpp:258 savedAfterAnEdit; tests/gui/test_unsaved_answer_kept.cpp:484 closingDuringARun | not run yet |
| FR-003 the status | src/gui/composer_session.cpp:1100 | tests/gui/test_unsaved_answer_kept.cpp:231 savedWithTheSong | not run yet |
| FR-004 closing tries, then asks | src/gui/mainwindow.cpp:3239, src/gui/mainwindow.cpp:3269, src/gui/mainwindow.cpp:3206 | tests/gui/test_unsaved_answer_kept.cpp:339 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:377 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:435 closingAsksWithoutAPlaceToSave; tests/gui/test_unsaved_answer_kept.cpp:484 closingDuringARun; tests/gui/test_unsaved_answer_kept.cpp:512 closingDuringAPaidRequest | not run yet |
| FR-005 the same question as the other AI windows | src/gui/mainwindow.cpp:3246, src/gui/mainwindow.cpp:3213 | tests/gui/test_unsaved_answer_kept.cpp:339 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:512 closingDuringAPaidRequest | not run yet |
| FR-006 a new session keeps the answer | src/gui/composer_session.cpp:516 | tests/gui/test_unsaved_answer_kept.cpp:537 startKeepsTheAnswer | not run yet |
| FR-007 nothing is sent | none of the functions above has a connection to a model | tests/gui/test_unsaved_answer_kept.cpp:231 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:339 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:537 startKeepsTheAnswer (the stand-in counts) | not run yet |
| FR-008 no false "listed" | src/gui/composer_session.cpp:1266 | tests/gui/test_unsaved_answer_kept.cpp:303 nothingToList | not run yet |
| FR-009 the rest as today | - | the neighbour tests of tasks.md | not run yet |
| FR-010 the guide | docs/guides/ai-composer.md:78 | by reading | not run yet |
| SC-001 1 save stores all | as FR-001, FR-002 | tests/gui/test_unsaved_answer_kept.cpp:231 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:258 savedAfterAnEdit | not run yet |
| SC-002 1 question or 0 | as FR-004 | tests/gui/test_unsaved_answer_kept.cpp:339 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:377 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:484 closingDuringARun | not run yet |
| SC-003 0 requests | as FR-007 | as FR-007 | not run yet |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch | quickstart.md | not run yet |
