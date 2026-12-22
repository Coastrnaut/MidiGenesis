# RESUME MG-1960

Done: specify..analyze. Next: T002-T009 (helper in compiler.h/.cpp, registry row, test, build, regen, dropped row).
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis

State 08:55: T002-T007 coded and committed (71aa57f6cb). Build stopped at [272/381] for the lead gate hold (build-tokens/QUIET 08:48); not yet compiled or tested. Next when QUIET is gone: rebuild mg_core_tests midigenesis, run ctest -R "chord_tone_fit|mgl|genre|diagnostic", regen catalogues, T008-T009.
