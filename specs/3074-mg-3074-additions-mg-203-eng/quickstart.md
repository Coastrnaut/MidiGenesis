# Quickstart: MG-3074

From the slot root:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^test_orch_lead_composer$"
```

Expected: pass, with `harmonyTemplatesByRole` and `ensembleProfileMinusExclusions` listed as PASS.

Planted faults (local, reverted): release cadence plagal -> authentic; exclusion filter skipped. Each fails its slot.
