# Quickstart: MG-1083e

From the slot root, through the build token:
1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 --target mg_repo_check & call exit %^errorlevel%"`
2. Test: the same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^^governance\.r8_(stats_oracle_coverage|python_census)"`.
Expected: `stats oracle coverage: OK (... every method covered: no)`, the self-test OK line, python census OK.
