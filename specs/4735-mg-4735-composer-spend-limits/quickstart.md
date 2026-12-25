# Quickstart

Build and test in the worktree (Release, Ninja; no provider is contacted):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_mg4735_one_count
cmake -DPOOL=test -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "mg_4735" -j 8 --timeout 900
```

| Scenario | Expected |
|---|---|
| resume with N-1 of N used in the flow | 1 more request, then `budget.requests` in the session log |
| the same with the limit on the parameters page only | the same |
| ordinary run; cost limit; token limit | 1 more request, then the refusal of that limit |
| both at the same time | N requests in all |
| a new window | a new count |

By hand: set "Requests per session" to 2, ask for a plan in "Compose with AI", then start the composer session with the provider: one
request, then the log names the limit.
