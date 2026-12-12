# Contract: consent store and CLI outputs (MG-896)

## Store file
See [../data-model.md](../data-model.md). Location: `consent-store.json` beside the studio window's explicit settings
file; else `MIDIGENESIS_CONSENT_STORE`; else `%APPDATA%/MidiGenesis/consent-store.json`.

## `studio consent record --scope mock|replay --i-agree`
Unchanged result keys (`outcome`, `scope`, `flag`, `actor`, `recorded_at`). New errors:
`studio.consent.store_damaged`, `studio.consent.store_busy`, `studio.consent.store_io` (exit 8, the consent family of
the exit table; nothing written).
`--dry-run`: nothing written, no anchor made, no import.

## `studio consent show --json`
`consents` unchanged (scopes `mock`, `replay`; `recorded`, `flag`, `actor`, `recorded_at`). New key
`provider_grants`: array of `{provider, destination, model, actor, recorded_at}`, sorted by provider, destination,
model. Session grants of a window are never listed.

## `studio provider send` / `studio provider show`
Song consent is read from the store; `studio.consent.required` (exit 8) when absent, as before.

## Studio window (Qt ConsentStore facade)
`grantFor`, `grant`, `revoke`, `revokeAll` keep their signatures and behaviour; persistent grants live in the store.
New: `songGrant(service, scope)` reads a song grant through the same entry point as the CLI.
