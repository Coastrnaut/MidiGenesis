# Quickstart: MG-4831

From the work copy's root, after building `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests`, `midigenesis_ws` and `midigenesis_studio_core`:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(cli.r6_studio_keys.*|backlog.mg_4535.ac02|test_ai_account|test_credentials.*|test_provider_panel|test_real_validation_connect|governance.r6_multikey_redaction|cli.r6_studio_catalog_sufficiency|core.credential_guard|test_mg4741_.*|build.tests_off_real_store|real[.]windows_credential_store.*)$"
```

Expected in an agent's run: all pass, except `real.windows_credential_store` and `real.windows_credential_store_clean`, which are reported as skipped.

Expected in the gate and in CI on Windows: these two pass as well. Never set `MG_GATE_RUN` by hand to try them.

Rules and codes: [the contract](contracts/test-key-store.md).
