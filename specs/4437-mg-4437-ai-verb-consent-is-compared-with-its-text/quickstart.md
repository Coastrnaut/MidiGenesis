# Quickstart: A consent counts only for the text the person saw (MG-4437)

A scripted provider only; nothing is sent.

```powershell
ctest --preset agent-ninja-release -R "^(core\.api_verb_route|test_api_verb_route|test_consent_dialog|backlog\.r8_257\.ac01)$"
```

Expected: all pass. Planted faults:

| Patch | Fails |
|---|---|
| `planted-4437-text-not-compared.patch` | `core.api_verb_route`, `test_api_verb_route` (`aYesToAnotherTextAsksAgain`) |
| `planted-4437-provider-text-changed.patch` (one word in each provider text) | `test_consent_dialog` (`providerTextsKeepTheirNumbers`) |
| `planted-4437-old-yes-takes-the-new-number.patch` (number raised, old reading) | `backlog.r8_257.ac01`; also `test_consent_dialog`: `importedYesCountsForTheFirstText`, and `providerTextsKeepTheirNumbers`, which asks for the row of the new number; and `cli.r6_consent_single_store` and `test_provider_settings`, which expect number 1 |
