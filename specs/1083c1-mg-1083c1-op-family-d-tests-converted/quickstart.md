# Quickstart: MG-1083c1

From the slot root, through the tokens:

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b
   cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Tests: same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R "^^evidence\.r7_op_" -j 8
   --timeout 900` (the oracle export setup test runs as the fixture).

Expected: `r7_op_plan: OK`, `r7_op_transcript: OK`, `r7_op_replay: OK`, `r7_op_new_experiment: OK`.
Evidence: evidence/op_check.assertion-map.md, evidence/old-run.txt, evidence/new-run.txt, evidence/mutation-run.cmake,
evidence/mutation-log.txt, evidence/root-compare.txt.
