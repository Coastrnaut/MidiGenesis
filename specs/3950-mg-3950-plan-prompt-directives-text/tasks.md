# Tasks: MG-3950 The texts for the AI say which directions change the notes

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/prompt-versions.md](contracts/prompt-versions.md)

## Phase 1: Setup

- [X] T001 Register `core.prompt_directives_text` in tests/prompt_kit.cmake and tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundation

- [X] T002 Add the version numbers 8, 9 and 10, `kPlanPromptVersionLast` 10 and a helper that tells whether a version says that the directions act, in include/midigenesis/orchestration/llm_song_plan.h

## Phase 3: User Story 1 - The AI may use the directions that work (P1)

**Goal**: corrected texts. **Independent test**: `core.prompt_directives_text`, text part.

- [X] T003 [US1] Write the text part of tests/core_standalone/prompt_directives_text_check.cpp: no denial in versions 8 to 10 and in the newest version of every text, the statement of contract point 3 is present, undoing the replacements gives the older text, at most 13,600 bytes; planted: the version 2 text
- [X] T004 [US1] Add the corrected texts and their catalogue rows of the data model and put versions 8 to 10 together in src/orchestration/prompt_kit.cpp

## Phase 4: User Story 2 - The texts and the music cannot drift apart (P1)

**Goal**: each direction is tied to the notes. **Independent test**: `core.prompt_directives_text`, music part.

- [X] T005 [US2] Add the music part to tests/core_standalone/prompt_directives_text_check.cpp: four small plans with and without their direction differ in notes or loudness; planted: a build of the plan that ignores VARIATION

## Phase 5: User Story 3 - The check of a plan agrees with the text that was sent (P1)

**Goal**: findings follow the version. **Independent test**: `core.prompt_kit_plan` and the song spec check.

- [X] T006 [US3] Extend tests/core_standalone/prompt_kit_plan_check.cpp: versions 1 to 7 give today's two finding texts, versions 8 to 10 none, FOLLOW TRACK is named by `lint.directive.no_effect`; planted: the finding left on
- [X] T007 [US3] Give `PlanCheckOptions` the prompt version in include/midigenesis/orchestration/llm_song_plan.h and use it in src/orchestration/llm_song_plan.cpp and src/orchestration/long_plan.cpp
- [X] T008 [US3] Add text version 2 to `planFromSpecPrompt` and `checkPlanAgainstSpec` in include/midigenesis/orchestration/song_spec.h and src/orchestration/song_spec.cpp, and `--prompt-version 1|2` to src/cli/mgl_cli.cpp
- [X] T009 [US3] Extend tests/core_standalone/song_spec_check.cpp: the four directions are no finding with version 2 and findings with version 1; FOLLOW TRACK, FOLLOW on an engine track and an ENERGY that starts elsewhere are findings with both

## Phase 6: User Story 4 - Old requests stay explainable (P1)

**Goal**: replay. **Independent test**: `core.prompt_kit`.

- [X] T010 [US4] Add the new hashes to tests/core_standalone/prompt_kit_check.cpp and tests/core_standalone/songwriter_guide_check.cpp without touching an older one, with a planted edit of version 2 and the default 2; name the new texts as registered later in tests/core_standalone/prompt_voicing_text_check.cpp
- [X] T011 [US4] Extend the version loops to 10 in tests/mgl/served_guide_examples_check.cpp, tests/mgl/repair_counterexamples_check.cpp and tests/cli/studio/song/plan_prompt_check.cpp

## Phase 7: Finish

- [X] T012 Describe versions 8 to 10 and `--prompt-version` in docs/cli/README.md, src/cli/studio/studio_song.cpp and the usage text of src/cli/mgl_cli.cpp
- [X] T013 Build the touched targets, write the rows of the new tests to tests/test-audit.tsv from the build (test_audit.cmake -DBLESS=ON) and run the tests of quickstart.md with `governance.interface_index` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: governance.interface_index #724, test_audit #1052, core.prompt_* (#4604, #4605, #4608, #4609, #4610), core.songwriter_guide #4611, mgl.repair_counterexamples #3907, ai.mg2709_plan_grammar #3932, backlog.r8_332.ac01/ac04/ac05 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T014 Role comments send the texts of main again (form 2, melody 1; lead decision 2026-12-23, confirmed by research) by a named number per role: run core.prompt_directives_text with its byte comparison and its planted newer versions **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.prompt_directives_text #4610 passed; the byte comparison and the planted newer versions (prompt_directives_text_check.cpp:170-181) are in 336579c95f, the file unchanged since (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv), checked by the record builder)

## Dependencies

T002 before T004 and T007. T003 fails before T004 and passes after it. US2 needs no other story. T010 needs the final texts of T004 and T008.

## Parallel examples

T005 and T009 touch different files and can go side by side.

## Implementation strategy

First US1 with US4 (correct texts, old ones untouched), then US2, then US3.
