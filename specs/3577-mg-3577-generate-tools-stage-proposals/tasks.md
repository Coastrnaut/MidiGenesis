# Tasks: Generate-class tools stage proposals; a shared theme is isolated before a local edit (MG-3577)

Tests are written and compiled, not run (BUILD-1000); every test task says "run deferred to the final test run".

## Phase 1: Setup

- [X] T001 Confirm the globs pick up src/mcp/*.cpp and src/mgl/*.cpp; re-run the configure preset after adding files (src/CMakeLists.txt, read only)

## Phase 2: User Story 1 - An AI tool cannot write the song (P1)

- [X] T002 [US1] Declare Produces, Keeps, WriteClass, WriteClassReport, writeClassOf, isGenerateClass, isHostControl, checkWriteClasses, writeClassReportText in include/midigenesis/mcp/write_class.h
- [X] T003 [US1] Implement them per contracts/write-class.md in src/mcp/write_class.cpp (lists from spec Clarifications; host control admissible = classifyTool not Inadmissible)
- [X] T004 [US1] Write mode `tools` of tests/core_standalone/protect_writes_check.cpp: builtin and in-app registries ok; planted ProjectMutation generate tool named; planted admissible host control named; labels of arrangement.apply, song.merge, export.midi, edit.preview (written, not run; run deferred to the final test run)

## Phase 3: User Story 2 - Change one passage of a shared theme (P1)

- [X] T005 [P] [US2] Declare ThemeCell, ThemeClone, themeConsumers, cloneThemeForCell in include/midigenesis/mgl/theme_isolation.h
- [X] T006 [US2] Implement per contracts/theme-isolation.md in src/mgl/theme_isolation.cpp (refusal codes mgl.clone.unknown_theme, unknown_track, unknown_section, not_used, via_phrase; plan unchanged on refusal)
- [X] T007 [US2] Write mode `theme` of tests/core_standalone/protect_writes_check.cpp: four consumers; clone compiles to the same notes; replace_motif on the clone changes only LEAD in B; refusals (written, not run; run deferred to the final test run) — compiled 2026-12-14 00:16 EST (build/s6-p-b3.log, s6-p-b4.log: theme_isolation.cpp, write_class.cpp, protect_writes_check.cpp)

## Phase 4: Polish

- [X] T008 Register protect_writes_core_check (links mg_mcp) and tests core.protect_writes_tools, core.protect_writes_theme in tests/generators/CMakeLists.txt (written, not run; run deferred to the final test run)
- [X] T009 Compile `--target protect_writes_core_check` through the build token; confirm the new .cpp files appear in the log — compiled 2026-12-14 00:16 EST (build/s6-p-b3.log, s6-p-b4.log: theme_isolation.cpp, write_class.cpp, protect_writes_check.cpp)
- [X] T010 Code commit "MG-3577: ..." with test names and the spec commit sha

## Dependencies

T001 → T002..T007; T002 → T003 → T004; T005 → T006 → T007; T004, T007 → T008 → T009 → T010.
US1 and US2 are independent (different files) and can be written in parallel.
