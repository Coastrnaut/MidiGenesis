# Tasks: Failure class with advice; adherence card (MG-3780)

**Input**: plan.md, spec.md, contracts/failure-and-card.md, data-model.md

## Phase 1: User Story 1 - Failure class and advice (P1)

- [X] T001 [US1] Add `shell::GenerationFailure`, `generationFailureClasses()` (closed list of four: provider | too_long | brief | generation), `classifyGenerationFailure(code)` (spec's ordered rules; unknown and empty -> generation) and `generationFailureText(f)` in include/midigenesis/shell/generation_failure.h and src/shell/generation_failure.cpp
- [X] T002 [P] [US1] Core checks (each rule, unknown and empty code, four pairwise different texts) in tests/core_standalone/shell_simple_check.cpp
- [X] T003 [US1] Keep the failed job's code in `MainWindow::startComposeJob`; on a failed (not done, not cancelled) job show `Compose failed - <text>`, post one notice and set `lastGenerationFailure()`, in src/gui/mainwindow.h and src/gui/mainwindow.cpp
- [X] T004 [US1] Offscreen slot `failureClassAndAdvice` (one failing job per class plus an unknown code; status, notice and class match; texts differ) in tests/gui/test_failure_class_card.cpp, registered as `backlog.cap_0247.ac02_failure_class_and_advice`

## Phase 2: User Story 2 - Adherence card (P1)

- [X] T005 [US2] Add `shell::AdherenceCard`, `adherenceCard(description, song)` (items read from `analysis::briefAdherenceJson` of a `{"prompt": description}` brief) and `adherenceCardLines(card)` in include/midigenesis/shell/adherence_card.h and src/shell/adherence_card.cpp
- [X] T006 [US2] QLabel `simpleAdherenceCard` (accessible description "Adherence card"; a label keeps its own text as its spoken name) on the Simple page, hidden when the description is empty or `!songHasContent(song)`, refreshed on description and song changes, in src/gui/simple_compose_page.h and src/gui/simple_compose_page.cpp
- [X] T007 [US2] Offscreen slot `adherenceCardEqualsCli` (120 BPM C major song, description "fast song in F# minor at 170 BPM"; save the song; run `MG_CLI_EXE adherence <song> --prompt <description>`; every unmet CLI item and its values appear in the card, no met item does) in tests/gui/test_failure_class_card.cpp, registered as `backlog.cap_0247.ac04_adherence_card_equals_cli`, with `MG_CLI_EXE` and a `midigenesis` dependency in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [X] T008 Build; run both tests, shell_simple_check, the Simple page and notification GUI suites, `^governance\.(interface_index|r6_test_honesty)$` and the UX inventory checks; add any required dropped-list, honesty or inventory row

## Dependencies

T001 -> T002, T003 -> T004; T005 -> T006 -> T007; T004, T007 -> T008. US1 and US2 are independent.
