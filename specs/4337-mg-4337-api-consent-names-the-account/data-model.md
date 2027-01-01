# Data Model: The consent for the Claude API names the account and ends with it (MG-4337)

## Consent of a song, `claude-api/projects/<song>/consent.json`, schema `mg.studio_api_consent/1`

| Field | Today | With this feature |
|---|---|---|
| `model`, `cap_micros`, `key_label`, `wording_sha256`, `at` | as they are | unchanged |
| `after` | - | from MG-4365 |
| `account_salt` | - | 32 hex characters, random, new with every yes |
| `account_sha256` | - | SHA-256 over salt, account name and key, each with its length before it |

- Both account fields are written together, and only when a key is used. One without the other: the consent doesn't count.
- Missing and a key is used: the consent doesn't count (FR-008). Missing and no key is used (a stand-in): counts as today.
- An older program ignores the fields. Its consent file has none, so this version asks once more.

## General consent for the Claude API, a grant in `consent-store.json` (default until the owner answers)

The same two fields with the same rules: `account_salt` and `account_sha256`. Grants for other providers never get them, so their bytes stay. One
grant for each account: a yes for the second account leaves that for the first. "Allow for this session only" keeps the same two values in memory.

## In memory, per send

| What | Rule |
|---|---|
| account of this send | name and key, read once; wiped after the send; the only source of the key for this send |
