# Converge: MG-4399 (an unsaved AI answer is tried again and never lost without a question)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 tried again after every save | src/gui/composer_session.cpp:231, src/gui/composer_session.cpp:1078 | tests/gui/test_unsaved_answer_kept.cpp:205 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:232 savedAfterAnEdit | not run yet |
| FR-002 stored on its own version | src/gui/composer_session.cpp:1015 | tests/gui/test_unsaved_answer_kept.cpp:232 savedAfterAnEdit | not run yet |
| FR-003 the status | src/gui/composer_session.cpp:1089 | tests/gui/test_unsaved_answer_kept.cpp:205 savedWithTheSong | not run yet |
| FR-004 closing tries, then asks | src/gui/mainwindow.cpp:3206, src/gui/mainwindow.cpp:3230 | tests/gui/test_unsaved_answer_kept.cpp:308 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:345 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:403 closingAsksWithoutAPlaceToSave | not run yet |
| FR-005 the same question as the other AI windows | src/gui/mainwindow.cpp:3212 | tests/gui/test_unsaved_answer_kept.cpp:308 closingAsks | not run yet |
| FR-006 a new session keeps the answer | src/gui/composer_session.cpp:514 | tests/gui/test_unsaved_answer_kept.cpp:445 startKeepsTheAnswer | not run yet |
| FR-007 nothing is sent | none of the functions above has a connection to a model | tests/gui/test_unsaved_answer_kept.cpp:205 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:308 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:445 startKeepsTheAnswer (the stand-in counts) | not run yet |
| FR-008 no false "listed" | src/gui/composer_session.cpp:1253 | tests/gui/test_unsaved_answer_kept.cpp:277 nothingToList | not run yet |
| FR-009 the rest as today | - | the neighbour tests of tasks.md | not run yet |
| FR-010 the guide | docs/guides/ai-composer.md:77 | by reading | not run yet |
| SC-001 1 save stores all | as FR-001, FR-002 | tests/gui/test_unsaved_answer_kept.cpp:205 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:232 savedAfterAnEdit | not run yet |
| SC-002 1 question or 0 | as FR-004 | tests/gui/test_unsaved_answer_kept.cpp:308 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:345 closingSavesFirst | not run yet |
| SC-003 0 requests | as FR-007 | as FR-007 | not run yet |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch | quickstart.md | not run yet |
