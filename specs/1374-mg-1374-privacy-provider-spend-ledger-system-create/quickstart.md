# Quickstart: MG-1374

Build only the test program through the build token, then run its rows (no provider, 0 USD):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0088\."
```

Expected: `role_limits_check: OK` for ac01 (cut-off call: 0 handlers, 1 dispatch, head unchanged; planted parser caught),
ac02 (three configured roles: every request and receipt carries its limit; planted 400 caught) and ac03 (bound >=
reference on every MG-286 and synthetic request; image block refused; planted undercount caught). Regression:
`-R "^(ai\.toolloop_truncated_code|core\.budget_estimate_vs_recorded|core\.provider_budget_(standalone|concurrency))$"`.
See [contracts/role-limits.md](contracts/role-limits.md).
