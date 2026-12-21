# RESUME MG-3313
Done: specify..implement T001-T005 (code + test written, not yet built). Open: T006 build + test, then converge.
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMODE=try -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target fullsong_records_check
Test:  cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.fullsong_records$"
Known: 2026-12-21 ~17:40 EST all build tokens taken by gate MG-1807.
