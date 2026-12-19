# Data model: MG-1300

- **KeyShapeIssue**: None, Empty, TooShort, TooLong, BadCharacters, WrongProvider, Url; names: none, empty, too_short,
  too_long, bad_characters, wrong_provider, url.
- **ConnectError.reason** (string): the key shape issue name for KeyFormat errors; empty otherwise.
- **RecoveryOffer**: WorkOffline ("work_offline"), LocalModel ("local_model"); offered only for StoreFailed.
- **ProviderReadiness**: listed (bool), model (id), ambiguous (bool), tiedModels (ids), plan (NotChecked | Valid |
  Invalid), planReason (first reason code), generationConsent (bool).
- Rules: plan starts NotChecked; a new listing resets plan to NotChecked; generation allowed only when listed, plan !=
  Invalid and generationConsent.
