# Quickstart: MG-2128

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0509b\.ac01_"
```

Expected `engine_rules_check: OK`: every built-in engine lists labelled rules, guaranteed rules show 0 violations and
are checked, the planted list gives exact counts, and the three planted bad reports are refused.
