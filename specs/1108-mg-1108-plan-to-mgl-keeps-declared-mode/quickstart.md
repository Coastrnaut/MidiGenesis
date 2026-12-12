# Quickstart: MG-1108

From the slot root, through the tokens (agent presets):
1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`.
2. Tests: `ctest --preset agent-ninja-release -R "^(test_math|cli\.r6_lab_arm_minor_mode|cli\.r6_lab_arm_key_report)$"` through `-DPOOL=test`.
   Expected: all pass; the minor-mode test log ends `cli.r6_lab_arm_minor_mode: OK`.
3. Manual check (offline): `midigenesis_ws studio lab arm --arm A2 --prompt "<P001 text>" --prompt-id P001 --genre-hint ambient --tempo-hint 66 --seed 2026 --key-report --json` with `QT_QPA_PLATFORM=offscreen`:
   `pc_histogram[6]` below 0.01 and `notes_only` D minor (before: 0.079 and D major).
4. Touched areas: generator, MGL and lab CLI suites and `^(governance|docs)\.`; any changed golden is listed in tasks.md.
