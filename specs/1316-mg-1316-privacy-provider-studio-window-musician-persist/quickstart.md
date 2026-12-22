# Quickstart: MG-1316 validation

Offline only: an in-memory song workspace and an `ai::ScriptedModelProvider` whose first reply is
`ai::makeFailure(FailureKind::RateLimited, "provider.rate_limited", "...", 429, 30000)` and whose second is a valid MGL
plan; the provider's `calls()` is the send count. No network, no real model (the mock is labelled as a mock).

After the build agent has built Release through the build token:

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0030\.|core\.llm_song_plan$|core\.ai_song_flow$|test_ai_song_flow$|test_ai_song_flow_retry_rate_limited$)"
```

Expected:

- `backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques` prints `plan_retry_check: OK`: 1 call after the failure,
  still 1 after a refresh, 2 after one retry, equal digests, unchanged brief drafts and stored plans, refusals for a
  refused attempt, another provider and a changed brief; the three planted flows rejected.
- `test_ai_song_flow_retry_rate_limited`: the button appears only after the rate-limited failure, one click gives one
  more call, the Brief tab edit made after the failure is not sent, the flow reaches Plan review.
- The existing plan and flow tests pass unchanged.

Contract: [contracts/plan-retry.md](contracts/plan-retry.md).
