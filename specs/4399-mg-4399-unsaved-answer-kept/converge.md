# Converge: MG-4399 (an unsaved AI answer is tried again and never lost without a question)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 tried again after every save | src/gui/composer_session.cpp:233, src/gui/composer_session.cpp:1091 | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:270 savedAfterAnEdit | pass (own-5.log, plants-table.txt) |
| FR-002 stored on its own version | src/gui/composer_session.cpp:1025; during a run src/gui/composer_session.cpp:575, src/orchestration/coordinator.cpp:1032 | tests/gui/test_unsaved_answer_kept.cpp:270 savedAfterAnEdit; tests/gui/test_unsaved_answer_kept.cpp:490 closingDuringARun | pass (own-5.log, plants-table.txt) |
| FR-003 the status | src/gui/composer_session.cpp:1106 | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong | pass (own-5.log, plants-table.txt) |
| FR-004 closing tries, then asks | src/gui/mainwindow.cpp:3243, src/gui/mainwindow.cpp:3273, src/gui/mainwindow.cpp:3206, src/orchestration/coordinator.cpp:913, src/gui/composer_session.cpp:632 | tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:384 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:442 closingAsksWithoutAPlaceToSave; tests/gui/test_unsaved_answer_kept.cpp:490 closingDuringARun; tests/gui/test_unsaved_answer_kept.cpp:522 closingDuringAPaidRequest; tests/gui/test_unsaved_answer_kept.cpp:563 stoppingKeepsWhatArrived; tests/gui/test_unsaved_answer_kept.cpp:583 decidedPlanIsNotUnsaved | pass (own-5.log, plants-table.txt) |
| FR-005 the same question as the other AI windows | src/gui/mainwindow.cpp:3250, src/gui/mainwindow.cpp:3217 | tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:522 closingDuringAPaidRequest | pass (own-5.log, plants-table.txt) |
| FR-006 a new session keeps the answer | src/gui/composer_session.cpp:516 | tests/gui/test_unsaved_answer_kept.cpp:651 startKeepsTheAnswer | pass (own-5.log, plants-table.txt) |
| FR-007 nothing is sent | none of the functions above has a connection to a model | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:651 startKeepsTheAnswer (the stand-in counts) | pass (own-5.log, plants-table.txt) |
| FR-008 no false "listed" | src/gui/composer_session.cpp:1272 | tests/gui/test_unsaved_answer_kept.cpp:315 nothingToList | pass (own-5.log, plants-table.txt) |
| FR-009 the rest as today | - | the neighbour tests of tasks.md | pass for the session tests (own-5.log); the full neighbour, list and guide tests are open |
| FR-010 the guide | docs/guides/ai-composer.md:78 | by reading | read; the docs tests have not run on this branch |
| SC-001 1 save stores all | as FR-001, FR-002 | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:270 savedAfterAnEdit | pass (own-5.log, plants-table.txt) |
| SC-002 1 question or 0 | as FR-004 | tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:384 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:490 closingDuringARun | pass (own-5.log, plants-table.txt) |
| SC-003 0 requests | as FR-007 | as FR-007 | pass (own-5.log, plants-table.txt) |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch | quickstart.md | pass (plants-table.txt, plants-table-2.txt); one plant is a second route, see quickstart.md |
