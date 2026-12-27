# Data Model: A consent counts only for the text the person saw (MG-4437)

## Yes for a song: `claude-api/projects/<song>/consent.json` (`mg.studio_api_consent/1`)

| Field | Meaning | Change |
|---|---|---|
| `model`, `cap_micros`, `key_label`, `at` | as before | none |
| `wording_sha256` | SHA-256 of the question for this model, key and cost limit, with an empty song name and 0 as the amount of the request | new |

Counts only when all of model, cost limit, key label and `wording_sha256` fit. Missing or other: does not count. An older program ignores the field.

## Yes for a provider: `consent-store.json` (`mg.consent.store/1`)

`text_version` is written when it is above 1 and read as 1 when it is missing. Unchanged in every file written today.
