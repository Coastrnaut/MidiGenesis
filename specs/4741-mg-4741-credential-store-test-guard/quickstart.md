# Quickstart: MG-4741

Run only through CTest (the runner sets the guard); from the work copy's root:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core.credential_guard|test_mg4741_)"
```

Expected: `core.credential_guard`, `test_mg4741_credential_guard` and `test_mg4741_window_default_store` pass. None of them can reach a
real stored key. See [the contract](contracts/credential-guard.md) for codes and messages.

## First run in the gate

These ten tests write made-up keys to the real Windows credential store, so nobody runs them in an agent's folder or a shared
build:

- `cli.r6_studio_keys`, `cli.r6_studio_keys_redaction`, `cli.r6_studio_keys_import`, `backlog.mg_4535.ac02`,
  `test_ai_account`, `test_credentials`, `test_credentials_multikey`, `test_provider_panel`, `test_real_validation_connect`,
  `governance.r6_multikey_redaction`

`cli.r6_studio_catalog_sufficiency` starts the real key commands under a test prefix and waits for the gate too.

The gate has to show:

1. All ten pass, and `cli.r6_studio_catalog_sufficiency` too. A `cred.live_refused` in one of them means a test target is
   refused that must be allowed.
2. Each passes its own closing check that its made-up keys are gone. No key is looked up by hand.
3. None of them was stopped or timed out (a stopped run can leave an entry behind).

Never try the refusal by hand against a real target.
