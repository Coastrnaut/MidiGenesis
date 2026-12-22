# RESUME MG-1960

Done: specify..analyze. Next: T002-T009 (helper in compiler.h/.cpp, registry row, test, build, regen, dropped row).
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis
