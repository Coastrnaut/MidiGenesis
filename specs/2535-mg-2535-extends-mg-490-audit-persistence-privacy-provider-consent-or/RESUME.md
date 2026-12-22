# RESUME MG-2535 part 1
Done: specify..analyze. Implementing T002+ (archive_open_report.h/.cpp, test, CLI).
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_ws
Test: -DPOOL=test -DSLOTS=3 ... ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_262\."
