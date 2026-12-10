# Quickstart: MG-1033

From the slot root, through the tokens (CLAUDE.md slot rules):

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Check: `ctest --preset agent-ninja-release -R "^governance\.r8_test_paths"` (through `-DPOOL=test`): both pass.
3. List: `ctest --preset agent-ninja-release -N` equals `evidence/ctest-before-names.txt`.
4. Moved tests: `ctest --preset agent-ninja-release -R "<regex from evidence/moved-tests.txt>"`: same results as
   `evidence/run-before.txt`.
5. Negative: plant `tests/r6/multikey/x` in a scratch file under `tests/` and rerun step 2: `STALE` reported.
