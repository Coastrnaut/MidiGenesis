# Converge: MG-4399 (an unsaved AI answer is tried again and never lost without a question)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 tried again after every save | src/gui/composer_session.cpp:233, src/gui/composer_session.cpp:1089 | tests/gui/test_unsaved_answer_kept.cpp:240 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:267 savedAfterAnEdit | not run yet |
| FR-002 stored on its own version | src/gui/composer_session.cpp:1023; during a run src/gui/composer_session.cpp:574, src/orchestration/coordinator.cpp:1032 | tests/gui/test_unsaved_answer_kept.cpp:267 savedAfterAnEdit; tests/gui/test_unsaved_answer_kept.cpp:492 closingDuringARun | not run yet |
| FR-003 the status | src/gui/composer_session.cpp:1104 | tests/gui/test_unsaved_answer_kept.cpp:240 savedWithTheSong | not run yet |
| FR-004 closing tries, then asks | src/gui/mainwindow.cpp:3243, src/gui/mainwindow.cpp:3273, src/gui/mainwindow.cpp:3206, src/orchestration/coordinator.cpp:913, src/gui/composer_session.cpp:631 | tests/gui/test_unsaved_answer_kept.cpp:348 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:386 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:444 closingAsksWithoutAPlaceToSave; tests/gui/test_unsaved_answer_kept.cpp:492 closingDuringARun; tests/gui/test_unsaved_answer_kept.cpp:524 closingDuringAPaidRequest; tests/gui/test_unsaved_answer_kept.cpp:565 stoppingKeepsWhatArrived; tests/gui/test_unsaved_answer_kept.cpp:585 decidedPlanIsNotUnsaved | not run yet |
| FR-005 the same question as the other AI windows | src/gui/mainwindow.cpp:3250, src/gui/mainwindow.cpp:3217 | tests/gui/test_unsaved_answer_kept.cpp:348 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:524 closingDuringAPaidRequest | not run yet |
| FR-006 a new session keeps the answer | src/gui/composer_session.cpp:516 | tests/gui/test_unsaved_answer_kept.cpp:609 startKeepsTheAnswer | not run yet |
| FR-007 nothing is sent | none of the functions above has a connection to a model | tests/gui/test_unsaved_answer_kept.cpp:240 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:348 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:609 startKeepsTheAnswer (the stand-in counts) | not run yet |
| FR-008 no false "listed" | src/gui/composer_session.cpp:1270 | tests/gui/test_unsaved_answer_kept.cpp:312 nothingToList | not run yet |
| FR-009 the rest as today | - | the neighbour tests of tasks.md | not run yet |
| FR-010 the guide | docs/guides/ai-composer.md:78 | by reading | not run yet |
| SC-001 1 save stores all | as FR-001, FR-002 | tests/gui/test_unsaved_answer_kept.cpp:240 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:267 savedAfterAnEdit | not run yet |
| SC-002 1 question or 0 | as FR-004 | tests/gui/test_unsaved_answer_kept.cpp:348 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:386 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:492 closingDuringARun | not run yet |
| SC-003 0 requests | as FR-007 | as FR-007 | not run yet |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch | quickstart.md | not run yet |
