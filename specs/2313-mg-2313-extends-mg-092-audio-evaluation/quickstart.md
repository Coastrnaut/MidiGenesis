# Quickstart: MG-2313
Build `mg_core_tests` through the build token, then run
`ctest --preset agent-ninja-release -R "^backlog\.r8_040\."` through the test token.
Expected: `mg2313_audio_eval_check ac01: OK` and `... ac02: OK`.
