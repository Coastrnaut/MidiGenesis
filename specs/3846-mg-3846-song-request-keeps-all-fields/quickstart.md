# Quickstart: MG-3846

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.export\.request_keeps_fields$"

Expected `request_fields_check: OK`: round trip of all three fields, byte-identical replay (direct and through the
manifest), old text unchanged, three planted drops caught.
