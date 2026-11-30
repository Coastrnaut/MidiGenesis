# Data model: MG-299

## Distribution claim register (`docs/licenses/distribution-claims.json`)

```text
{ "schema": "midigenesis.distribution-claims", "version": 1,
  "claims": [ Claim, ... ] }
```

**Claim**

| Field | Type | Rule |
|---|---|---|
| `id` | string `DC-NN` | unique |
| `component` | string | non-empty |
| `claim` | string | non-empty statement |
| `status` | enum | `verified`, `not-shipped`, `open-owner-decision`, `pending-human-validation` |
| `dependencies` | list of string | names from `dependencies.json` `runtime` / `optional_not_bundled` covered by this claim |
| `evidence` | list of repo-relative paths | `verified`: at least one, each must exist |
| `forbidden_patterns` | list of glob (basename, case-insensitive) | `not-shipped`: required unless `service: true` |
| `notice_terms` | list of string | each must occur in `THIRD_PARTY_NOTICES.md` (case-insensitive) |
| `owner_decision` | string `OD-n` | `open-owner-decision`: required and listed in the review |
| `human_validation` | bool | when true: status must be `pending-human-validation`, or `verified` with evidence |
| `service` | bool | external service, nothing to ship |

State transitions: `open-owner-decision` → `verified` (owner decision recorded + evidence);
`pending-human-validation` → `verified` (evidence log of the human run). Claims are never deleted.

## Owner decision list (`docs/licenses/packaging-review.md`)

Lines in the section `## Open owner decisions` of the form `- **OD-n** ...`. Set must equal the set of
`owner_decision` values of open claims.

## Package manifest (from `scripts/check_package.py --manifest`)

`files[]: {path, bytes, sha256}`; or a package tree hashed by the checker in the same shape.

## SBOM (from `scripts/sbom.py --package`)

`files[]: {fileName "./package/<path>", checksums[SHA256], licenseConcluded}`.
