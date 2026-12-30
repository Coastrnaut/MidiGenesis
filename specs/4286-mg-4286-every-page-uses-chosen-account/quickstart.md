# Quickstart: check MG-4286

From the slot root, after a configure (one new test file) and a build of `mg_studio_tests`:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.mg_4286\."
```

1. Expected on commit 3bb541766c (tests only; not run; the planted runs of 2026-12-23 stand for it): every test but
   `chosen_account_used` fails.
   `replace_keeps_other_settings` came later: it is red on commit b71fc64f1c (test only), where every other test passes.
2. On the fix: every test passes, also the control `rejected_accounts_refused`, which came with the fix. `classic_window_reads_again` came on 2026-12-30; no red run of it exists. The keys are invented and made at run time; the tests print whose key was used, never a key.

| Patch in C:/GIT/MidiGenesis-tmp/spec-handover | Must fail |
|---|---|
| planted-4286-silent-fallback.patch (Compose's old key source and gate) | `compose_refused`, `session_refused`, `status_check_refused`, `batch_refused`, `batch_results_refused`, `removed_stored_key_refused` |
| planted-4286-retry-stored-key.patch (Retry takes the stored key) | `retry_refused`, `retry_uses_chosen_account` |
| planted-4286-replace-not-chosen.patch (the key is stored only) | `replaced_key_is_used`, `replace_keeps_other_settings` |
| planted-4286-replace-old-copy.patch (Replace key saves the page's old copy) | `replace_keeps_other_settings` |

Neighbours that must stay green: `test_mg4281_create_account`, `test_key_file_panel`, `test_provider_studio`, `test_dock_consolidation`,
`claude_key_routes_check`, `test_ai_connection_wiring`, `test_ai_connection_e2e`, `connection_status_check`, `test_batch_*`,
`test_composer_session*`.

See [contracts/every-page-account.md](contracts/every-page-account.md) for the texts.
