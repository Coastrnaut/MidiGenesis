# Tasks: MG-3385 Explicit metre or length overrides a preset default

## Phase 1: Setup

- [ ] T001 Add CTest rows backlog.mg3385.ac01_explicit_metre, .ac02_inherited_metre, .ac03_length_from_words (control_sources_check <case>) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add ConstraintSet::meterSource ("" / "explicit" / "inherited"), proseDurationSeconds/proseDurationText, SongPlan::sources ("controls meter, length; sources explicit, inherited, default"), readAsNewBrief and sourcesLine declarations in include/midigenesis/ai/ai.h
- [ ] T003 planToJson writes "sources" only when non-empty; planFromJson refuses `plan.sources` for an unknown control or source in src/ai/ai.cpp

## Phase 3: US1 + US2 - Metre sources (P1)

- [ ] T004 [US1] compilePrompt sets meterSource explicit for digits, inherited for the waltz word; planFromConstraints fills sources for a new brief in src/ai/ai.cpp
- [ ] T005 [US1] Check "waltz in 4/4" (4/4 explicit; planted 3/4 rejected), "waltz" (3/4 inherited; planted explicit label rejected), "pop song" (4/4 default) in tests/core_standalone/control_sources_check.cpp
- [ ] T006 [US2] generate: waltz line `prompt meter: 3/4 (inherited from the genre word "waltz")`; with --preset an explicit prompt metre wins in src/cli/main.cpp

## Phase 4: US3 - Length from words (P1)

- [ ] T007 [US3] compilePrompt reads number words (one..twenty, thirty, forty, fifty, sixty, ninety; space or hyphen) before minute(s)/second(s) into proseDuration; readAsNewBrief takes it when no digit length in src/ai/ai.cpp
- [ ] T008 [US3] generate: readAsNewBrief at its compile sites; with --preset an explicit length keeps the plan's bar count (totalBars) in src/cli/main.cpp
- [ ] T009 [US3] Check "two-minute waltz" (120 s, explicit; planted preset length rejected), "three minutes", "ninety seconds", digits win over words, replayed brief unchanged in tests/core_standalone/control_sources_check.cpp

## Phase 5: US4 - Sources line (P2)

- [ ] T010 [US4] sourcesLine and its print after every existing line of generate --prompt (option-set items suffixed) in src/ai/ai.cpp and src/cli/main.cpp
- [ ] T011 [US4] CLI tests cli.mg3385.waltz_inherited_line, cli.mg3385.explicit_metre_over_preset, cli.mg3385.sources_line in tests/cli/CMakeLists.txt; sorted rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 6: Polish

- [ ] T012 Run `^(backlog\.mg3385\.|cli\.mg3385\.|cli\.prompt_fields\.|cli\.mg3321\.|backlog\.mg3321\.|backlog\.mg3384\.|core\.prompt_)`

## Dependencies

T002-T003 first; T004 before T005-T006; T007 before T008-T009; T010 after T004/T007; T011-T012 last.
