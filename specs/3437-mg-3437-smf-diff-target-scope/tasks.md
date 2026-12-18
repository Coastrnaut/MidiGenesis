# Tasks: smf diff --target out-of-scope change count (MG-3437)

**Input**: spec.md, plan.md, research.md, contracts/smf-diff-target.md, quickstart.md

## Phase 1: User Story 1 - A researcher checks that an edit stayed in its bars (P1)

- [ ] T001 [US1] In cmdSmfDiff (src/cli/studio/studio_music_inputs.cpp) read param `target`; parse with sd::parseBarScope, locate the cell in each file with sd::locateCell, split each file's sd::notes multiset into inside/outside, add `target`, `out_of_scope_changes`, `in_scope_changes`
- [ ] T002 [US1] Add `"target"` to the smf diff catalogue row's info and result schema in src/cli/studio/studio_music_inputs.cpp
- [ ] T003 [US1] Write tests/cli/studio/smf/smf_diff_target.cmake: build before/after/planted files with `studio smf write`, expect 0, >0 (same track other bar), >0 (other track same bars)

## Phase 2: User Story 2 - Bad targets are refused clearly (P2)

- [ ] T004 [US2] In cmdSmfDiff refuse differing ppq with `studio.usage.target`; scope errors map to `studio.validation.smf.scope.*` (src/cli/studio/studio_music_inputs.cpp)
- [ ] T005 [US2] Add the three refusal cases (syntax, unknown track, ambiguous track) to tests/cli/studio/smf/smf_diff_target.cmake
- [ ] T006 [US2] Register `cli.mg_3437.smf_diff_target` in tests/cli/CMakeLists.txt

## Phase 3: Polish

- [ ] T007 Regenerate generated help/catalogue files (cmake/regen_generated.cmake) after the build
- [ ] T008 Run quickstart.md tests (`cli.mg_3437`, `cli.r7_smf*`) and the CLI suite

## Dependencies

T001 -> T002 -> T004; T003/T005 after T001; T006 after T003; T007/T008 last. MVP: US1.
