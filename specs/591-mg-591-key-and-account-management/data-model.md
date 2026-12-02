# Data model: MG-591 Key and account management

## KeyState (mg::qt)
`None` (nothing stored), `Stored` (valid shape), `Invalid` (stored value fails `validateApiKey`). Never carries the key.

## KeyTestResult (mg::qt)
ok, code (`key.valid`, `key.invalid`, `key.missing`, `key.invalid_format`, `key.no_tester`, tester codes), message
(redacted with the key).

## PrivacySummaryInput (mg::ai)
provider, remote, destination (host[:port] only), model, policy (PrivacyPolicy), transcriptsStored.

## PrivacySummary (mg::ai)
recipient, leavesComputer, statements[{id, text, sent}], retentionFacts, retentionSource, retentionCheckedOn.
Statement ids: recipient, score_context, title, track_names, metadata, redaction, caps, raw_media, credential,
transcripts, retention. Offline: recipient (not sent), transcripts, retention only.

## Local connection (ProviderSettings fields)
localEndpoint (loopback only), localModel (validateModelId), local.contextTokens (0 or > output limit). Removal clears
them, resets `local`, switches provider LocalCompatible → Offline and deletes `compatibleTokenTarget(endpoint)`.
