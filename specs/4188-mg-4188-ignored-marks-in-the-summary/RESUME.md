# MG-4188: how to resume (2026-12-23)

Branch feat/mg-4188-factory-marks. Everything is committed. The code up to cb9c1775b8 was built and tested:
- logs: C:/GIT/MidiGenesis-tmp/agent-alias-scratch/build4188c.log, test4188.log, test4188c.log;
- see converge.md for what each covers.
Not built yet:
- the merge 6e5529bc9a;
- the Song factory panel rows of 43895e9f43 (T011);
- the clarify step c97884e087, which touches the spec only.
Build after MG-4187 (its RESUME.md) and only once the lead says go.

1. Check out the branch in a build slot, or merge it into the MG-4187 branch with
   C:/GIT/MidiGenesis-tmp/rechecks/merge-4187-4188.md and its script.
2. Configure: `cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja`
3. Build through the token:
   `... cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis midigenesis_ws mg_studio_tests`
4. Test through the test token, with QT_QPA_PLATFORM=offscreen:
   `-R "^(core\.chart_lossless$|core\.unspecified_order$|core\.factory_marks_|cli\.factory_marks|cli\.factory_deliver|cli\.factory_|core\.factory_|test_factory_panel$|governance\.(interface_index|gate_core_step_dropped_list))"`
5. Plant for T011:
   - `git apply C:/GIT/MidiGenesis-tmp/agent-alias-scratch/factory_panel_mg4188_planted.patch`. It removes the two MG-4188
     blocks of src/gui/factory_panel.cpp.
   - Rebuild mg_studio_tests, then run test_factory_panel. It must FAIL, on the rows for songs 008 and 009 and on the notes
     field.
   - Undo the patch with `git apply -R` and `git diff --exit-code src/gui/factory_panel.cpp`, rebuild, and run it again. It
     must pass.
   - Keep both logs.
6. T018: governance.r6_test_honesty runs in the integration build, where every program it reads is built.
7. Tick T011, T018, T021 and T022 only from logs, with the log beside each tick. The reader's boxes stay open.
