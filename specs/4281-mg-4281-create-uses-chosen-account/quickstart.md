# Quickstart: check MG-4281

From the slot root, after a configure (one new test file) and a build of `mg_studio_tests`:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.mg_4281\."
```

Expected: every test passes. The keys are invented and made at run time; the tests print only yes or no, never a key.

| Patch in C:/GIT/MidiGenesis-tmp/spec-handover | Must fail |
|---|---|
| planted-4281-other-account.patch (the stored key again) | `chosen_account_used`, `first_account_used`, `switch_holds_for_next_request`, `region_action_uses_chosen_account` |
| planted-4281-silent-fallback.patch (no refusal) | `missing_key_file_refused`, `account_not_in_file_refused` |

See [contracts/chosen-account.md](contracts/chosen-account.md) for the expected key per situation.
