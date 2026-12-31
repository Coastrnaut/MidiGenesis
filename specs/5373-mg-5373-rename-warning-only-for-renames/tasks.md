# Tasks: A warning about renamed parts only when a part was renamed

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/messages.md](contracts/messages.md)

A task box is ticked only from a build or test log (tick rule). Tests are committed before the code.

## Phase 1: Setup

- [ ] T001 Register backlog.mg_5373.ac01_only_renames, ac03_names_all and ac04_help_and_warning in tests/mgl/CMakeLists.txt, each running a mode of tests/cli/mgl/mg5373_rename_warning.cmake

## Phase 2: Shared base

- [ ] T002 The rule in include/midigenesis/mgl/renamed_parts.h and src/mgl/renamed_parts.cpp: missing names in the order of the song, new names in the order of the plan, both empty unless both have a name. The
  sentence of the warning itself is written where it is printed, in src/cli/mgl_cli.cpp (T004)

## Phase 3: User Story 1, no false alarm (P1)

Independent test: backlog.mg_5373.ac01_only_renames.

- [ ] T003 [US1] Mode unchanged in tests/cli/mgl/mg5373_rename_warning.cmake: X, A, B and A, B, X and A and B and B, A over A, B give no warning; the notes of A and B stay under X, A, B
- [ ] T004 [US1] src/cli/mgl_cli.cpp: the warning from the rule instead of the comparison place by place, with the words of contracts/messages.md

## Phase 4: User Story 2, one warning that names all (P1)

Independent test: backlog.mg_5373.ac03_names_all.

- [ ] T005 [US2] Mode renamed in tests/cli/mgl/mg5373_rename_warning.cmake: one, two, and a renamed part that moved; exactly one warning with every name, exit code 0; none in the stable mode; with an output that can't be written the warning comes first and the exit code stays
- [ ] T006 [US2] tests/cli/mgl/mg4160_part_edits.cmake: the expected words of the warning

## Phase 5: User Story 3, the help (P2)

Independent test: backlog.mg_5373.ac04_help_and_warning.

- [ ] T007 [US3] Mode help in tests/cli/mgl/mg5373_rename_warning.cmake: the help, docs/mgl/README.md and the warning hold both halves of the sentence
- [ ] T008 [US3] The help in src/cli/mgl_cli.cpp and docs/mgl/README.md

## Phase 6: Finish

- [ ] T009 Red log at the test commit and green log with the code; cli.mg4160.same for the committed plans; the comparison of SC-004 with the program of b35c9408ae
- [ ] T010 Rows for the new tests in tests/test-audit.tsv, written by the build that joins the branch
- [ ] T011 The owner's yes to the words of contracts/messages.md before the feature joins

## Dependencies

T001, T003, T005, T006, T007 (one commit) before T002, T004, T008. T004 and T008 touch the same file. T009 to T011 last. The first story alone is already useful.
