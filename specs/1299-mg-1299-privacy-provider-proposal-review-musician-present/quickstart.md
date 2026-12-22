# Quickstart: MG-1299

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0013\.ac01_length_stop_retry_on_click|core\.revision_request|backlog\.cap_0011\.ac01_revise_failed_proposal_no_dispatch|backlog\.cap_0007\.ac01_length_stop_reasoning_breakdown)$"
```

Expected: after the scripted length stop the request is failed with `response.truncated`, the reason names 8128 of the
8192 output tokens, Retry is available; 0 calls across a simulated 60 s wait and a reopen; exactly 1 call after the
click; the planted delayed retry is detected. Scripted mock only; no provider.
