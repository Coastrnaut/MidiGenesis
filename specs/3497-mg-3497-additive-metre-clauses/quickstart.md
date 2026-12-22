# Quickstart: MG-3497

From the slot root:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(generators\.additive_(groupings_by_role|counts_from_notes|hats_rewrite_keeps_kicks)|cli\.(additive_compare|song_from_source)|test_mcp_rhythm)$"
```

Expected: 6/6 pass. `midigenesis additive-compare --groups 3+2+2 --with 2+2+3` exits 0 and names the roles that differ.
