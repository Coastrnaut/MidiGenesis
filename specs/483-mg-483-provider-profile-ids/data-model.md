# Data model: MG-483

## ProviderProfile (mg::ai)
| Field | Type | Rule |
|---|---|---|
| id | string | `pp_` + 16 lowercase hex = deriveProfileId(kind, origin, model) |
| kind | ProviderKind | Offline, LocalCompatible or Claude (Mock is refused) |
| origin | string | canonical origin; empty for offline |
| model | string | 1..128, `[A-Za-z0-9][A-Za-z0-9._:/@-]*`, no secret/e-mail/path; offline uses `algorithmic` |
| label | string | 0..80, no secret/e-mail/path |
| caps | ProfileCapabilities | remote, toolUse, structuredOutput, streaming, maxOutputTokens (>= 0), contextTokens (>= 0) |

## ProfileReference
`{id, kind, origin, model}`. It is what a project stores. On import the ID must equal the derived ID.

## ProviderProfileRegistry
Unique by ID, at most 256 entries, always contains the offline profile. JSON: `{"version":1,"profiles":[...]}`.

## ProfileResolution
`resolved: vector<ProviderProfile>`, `missing: vector<MissingProfile{reference, message}>`; `ok()` is true when nothing is missing.

## JSON (profile)
`{"id","kind","origin","model","label","capabilities":{"remote","toolUse","structuredOutput","streaming","maxOutputTokens","contextTokens"}}`. Unknown keys are ignored. Secret-like keys are refused.
