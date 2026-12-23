# MG-4187: how to resume (2026-12-23)

Branch feat/mg-4187-4188-chart-marks, slot C:/GIT/MidiGenesis/.claude/worktrees/agent-alias. Everything is committed. The
code is not built: builds wait until the lead's full test run is over and the lead says go. Then work in this order, from
the slot root, always through the tokens, and stop only your own processes.

1. Configure. The CMake files changed (tests/core, tests/cli), and CMAKE_SUPPRESS_REGENERATION is ON:
   `cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja`
2. Build only these targets:
   `cmake -P cmake/msvc_env.cmake -- cmake -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis midigenesis_ws mg_repo_check`
   On a compile error, fix it in a scoped commit and build again. Read the earlier slot logs first:
   C:/GIT/MidiGenesis-tmp/agent-alias-scratch/build4187*.log.
3. Test, with QT_QPA_PLATFORM=offscreen:
   `cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.chart_lossless$|core\.chart_|core\.factory_filled_row|core\.factory_reprove|cli\.chart_|mcp\.chart_|governance\.(gate_core_step_dropped_list|r6_test_honesty))"`
   `core.chart_lossless` is named by itself: it reads every chart under tests/fixtures, the 24 of chart_marks included.
   The plants run inside the tests and need no patch. Each *_planted test must pass, which means every planted fault was
   caught: core.chart_marks_planted, core.chart_rules_versions_planted, core.chart_rules_versions_corpus_planted,
   cli.chart_marks_planted and cli.chart_check_corpus_rules_planted.
   cli.chart_check_corpus_rules compares a version-1 corpus byte for byte with tests/fixtures/chart_rules_corpus/. That
   script is already red on build-proto-751711186f for the mixed corpus
   (C:/GIT/MidiGenesis-tmp/agent-alias-scratch/red-check-corpus-rules.log).
4. Regenerate the interface index:
   `cmake -DRUNNER=build/windows-msvc-ninja/Release/mg_core_tests.exe -DRC_EXE=build/windows-msvc-ninja/Release/mg_repo_check.exe -DROOT=<slot> -DWORK=<tmp> -DMODE=write -P tests/governance/interface_index/interface_index.cmake`
   Leave the command reference (check-corpus output schema: rules_used) to the lead's cmake/regen_generated.cmake on main
   (T040). Then run governance.interface_index.
5. Tick T030-T041 in tasks.md only from those logs, one line at a time with Edit, and name each log beside its tick. Add the
   log names to converge.md. The checklist boxes stay open for the reader.
6. Then MG-4188: specs/4188-mg-4188-ignored-marks-in-the-summary/RESUME.md on feat/mg-4188-factory-marks. The merge of
   the two branches is written out in C:/GIT/MidiGenesis-tmp/rechecks/merge-4187-4188.md, with its script.
