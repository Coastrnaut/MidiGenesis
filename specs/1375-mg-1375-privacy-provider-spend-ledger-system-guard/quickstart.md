# Quickstart: MG-1375

Build the needed targets through the build token, then run (no provider, 0 USD):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0089\.|cli\.cap_0089_budget_overruns$|core\.r6_declared_scope$)"
```

Expected: ac01 stops after 3 of the scripted turns with `tool.input_growth_exceeded` and catches the per-turn plant; ac02
refuses the pitch move outside the scope and shows the count-only comparator misses it; ac03's report equals the hand
values (3/10, [50, 200, 1000], median 200, p95 1000) and catches the mean-only plant. See
[contracts/spend-guards.md](contracts/spend-guards.md).
