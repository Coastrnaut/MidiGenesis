# Data model: MG-1115

- **Rules pin**: `kReproductionRules` (path, unchanged), `kReproductionRulesCommit` (40 lowercase hex), `kReproductionRulesSha256` (64 lowercase hex).
- **Track document `rules`** (schema `midigenesis.r7.reproduce_track.v2`): `{ "path": <string>, "commit": <40 hex>, "sha256": <64 hex> }`; `sha256` must equal the pin, else exit `kExitValidation`, code `evidence.validation.rules_pin`.
- **Reader row**: `{ file, line, kind: "open" | "cite" }`; any `open` row fails the guard.
