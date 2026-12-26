# Quickstart

Build and test in the worktree (Release, Ninja; no provider is contacted):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests
cmake -DPOOL=test -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "mg_4735" -j 8 --timeout 900
```

| Scenario | Expected |
|---|---|
| resume with N-1 of N used in the flow | 1 more request, then the sentence of [the contract](contracts/shared-count.md) in the session log: the kind, N, what is used, the page, "nothing was sent" |
| the same with the limit on the parameters page only | the same, with "AI settings (Provider parameters)" |
| ordinary run; cost limit; token limit | 1 more request, then the sentence with that limit |
| both at the same time | N requests in all; the sentence says that a request is still on its way |
| any other page after N requests, or while one is on its way | nothing is sent; the page shows the sentence |
| a run that a limit stops | before the approval: how many roles were done offline, which and why |
| the same after closing and opening, after Cancel, and after a kill during the run | the same text, and the changes are marked in their rows |
| a batch with exactly enough room; one unit too little | sent; not sent |
| a new window | a new count (a batch still open counts there too) |

By hand: set "Requests per session" to 2, ask for a plan in "Compose with AI", then start the composer session with the provider: one
request, then the log names the limit, 2, and the page where it is set.
