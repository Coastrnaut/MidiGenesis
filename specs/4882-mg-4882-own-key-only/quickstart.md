# Quickstart: MG-4882

From the work copy's root, after building `mg_core_tests` and `mg_qt_tests`:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core.r6_multikey_.*|test_credentials_multikey|test_real_validation_connect|governance.r6_multikey_redaction|test_claude_cli_provider)$"
```

Expected: all pass. No test needs a stored key or a network. Codes and texts: [the contract](contracts/own-key.md).
