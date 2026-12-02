# Data model: MG-587

## ListedClaudeModel (core, transient)

| Field | Type | Rule |
|---|---|---|
| id | string | non-empty, at most 128 chars; otherwise the entry is skipped |
| displayName | string | at most 128 chars; defaults to id |
| createdAt | string | RFC 3339 as given; `createdEpoch` = parsed UTC seconds, 0 when unparsable |
| lifecycle | string | active (default) / deprecated / retired |
| line | string | opus/sonnet/haiku/... when present; `lineKnown` false when the key is absent |
| maxInputTokens, maxTokens | int64 | 0 when null or absent |
| capabilities | Json | raw object or null (used by MG-588) |
| listIndex | int | position across all pages (API order) |

## ModelSelection

`found`, `model`, `isOpus`, `reason` (human sentence, no secret).

## ValidationOutcome

`ok`, `error` (ConnectError), `models` (all pages), `pages`, `selection` (newest Opus or, on `no_opus`, the offered
best available), `mockTransport` (true when the models port is a mock).

## ConnectError

`kind` (ConnectErrorKind), `code` (`connect.<kind>`), `message` (redacted, user-facing), `httpStatus`.

## ConnectResult

`connected`, `error`, `model`, `isOpus`, `statusText` ("Connected: <display name>" or the error message).

## Persistent state written on success (no secret anywhere but the credential store)

| Store | Key | Value |
|---|---|---|
| Windows Credential Manager | `MidiGenesis/claude-api-key` | the key |
| QSettings providers/ | provider, claude model | `claude`, selected id |
| QSettings network/ | mode, allowlist | `remote`, plus `api.anthropic.com:443` |
| QSettings providerProfiles/ | registry JSON | Claude profile for the official origin and model |
| ConsentStore settings | consent key | Persistent grant |

State transitions: Idle -> Checking -> (Failed | OfferAlternative | Committing); OfferAlternative -> Committing on
accept, Idle on decline; Committing -> (Connected | Failed with rollback).
