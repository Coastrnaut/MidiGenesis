# Quickstart: MG-2968

Build `mg_qt_tests` through the build token (see the MG-2447 quickstart for the wrapper), then:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^workspace\.switch_journey$"
```

Expected: one test passes and prints `mg2968_switch_journey: OK ...` (contracts/switch-journey.md).
