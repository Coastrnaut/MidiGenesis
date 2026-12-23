# Quickstart: MG-2413

From the slot root (through the build and test tokens):

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg2413_development_views_check mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_140\."
```

Expected: six tests pass. `ac01`/`ac02`/`ac03` print `mg2413_development_views_check acNN: OK`; each `_planted` test prints
`mg2413_development_views_check acNN-planted: OK (reverted MG-267 state caught)`.
