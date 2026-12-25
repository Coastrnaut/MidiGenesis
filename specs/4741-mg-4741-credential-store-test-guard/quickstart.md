# Quickstart: MG-4741

Run only through CTest (the runner sets the guard); from the work copy's root:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core.credential_guard|test_mg4741_)"
```

Expected: `core.credential_guard`, `test_mg4741_credential_guard` and `test_mg4741_window_default_store` pass. None of them can reach a
real stored key. See [the contract](contracts/credential-guard.md) for codes and messages.

Never try the refusal by hand against a real target.
