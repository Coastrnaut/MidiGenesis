# Quickstart: MG-4742

From the work copy's root, after building the three runners and `mg_repo_check`:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core.direct_start_guard|governance.no_live_calls_env)$"
```

Expected: both pass. `core.direct_start_guard` starts each runner with the variable absent, empty, `1`, `0`, `true` and `01`, and compares
the output with [the contract](contracts/direct-start.md). `governance.no_live_calls_env` refuses its planted tests and planted workflow copies.
