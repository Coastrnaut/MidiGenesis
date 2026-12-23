# Quickstart: The consent for the Claude API names the account and ends with it (MG-4337)

Made-up keys, a scripted provider that notes which key it got. Nothing is sent.

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.mg_4337\..*|core\.api_verb_route|test_api_verb_route|test_mg4286_every_page_account|test_consent|test_consent_dialog)$"
```

Expected: all pass. Planted faults:

| Patch | Fails |
|---|---|
| `planted-4337-fixed-label.patch` (today's fixed label in question and check) | `backlog.mg_4337.another_account_asks` |
| `planted-4337-question-says-studio.patch` | `backlog.mg_4337.question_names_the_account` |
| `planted-4337-key-read-again.patch` (the key is read a second time) | `backlog.mg_4337.compared_key_is_the_sent_key` |
| `planted-4337-new-salt-each-check.patch` | `backlog.mg_4337.same_account_not_asked` |
| `planted-4337-name-in-consent-file.patch` | `backlog.mg_4337.no_key_and_no_name_stored` |
| `planted-4337-always-allow-for-every-account.patch` (the check of today) | `backlog.mg_4337.always_allow_ends_with_the_account` |
| `planted-4337-next-account-without-consent.patch` (today's change of accounts) | `backlog.mg_4337.no_change_to_an_account_without_consent` |
| `planted-4337-account-line-for-every-server.patch` | `backlog.mg_4337.other_providers_as_before` |
