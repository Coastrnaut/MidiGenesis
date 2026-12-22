# Quickstart: MG-3075

From the slot root (build and test through the token wrappers):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^test_orch_theorist$"
```

Expected: `test_orch_theorist` passes; its output lists `staticHarmonyFinding` and `commentaryLengthLimit` as PASS.

Planted faults (local only, reverted): skip the static-harmony loop in theorist.cpp, or drop the `> 600` check;
each makes the matching new slot fail.
