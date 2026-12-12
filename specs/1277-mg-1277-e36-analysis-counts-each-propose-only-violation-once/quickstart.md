# Quickstart: MG-1277

From the slot root (check `.claude/worktrees/build-tokens/QUIET` first):

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`
2. Test: the same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R "^research\.r6_e36$" --timeout 900`.
   Expected: `r6_e36: OK`; checks E36-21 and E36-22 pass.
3. Planted failure: `mg_core_tests r6_e36 --mg-evidence <mg_evidence> --repo . --work <dir> --mutate E36-21` fails
   check E36-21.
