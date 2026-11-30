# Data model: MG-298

## SmokeKind
`real` | `mock` | `invalid`.

## SmokeReach
`remote` (HTTPS known provider host) | `local` (loopback) | `unknown`.

## Arm view (derived, not stored)
For selector `""` the record itself; `claude` / `local` the named object (MG-181: arm fields inside, MIDI arm in
`arm`); `runs[i]` the i-th run (MG-128). Lookup order per field: arm, then top level.

| Field | Source | Rule |
|---|---|---|
| revision | top | 40 lowercase hex |
| timestamp_utc | top | `YYYY-MM-DDTHH:MM:SSZ` |
| status | arm/top | `completed` |
| endpoint | arm/top | URL; host decides reach |
| network_mode | arm/top | `remote` with HTTPS, `local` with loopback |
| provider | arm/top | MG-181 `claude`/`local`; MG-128 absent (compatible) |
| model | arm/top | non-empty |
| sends[] | arm | ≥1 with `ok`, `usage_reported`, `response_model`; remote also `request_id` |
| key_material_scan | top | absent or `clean` |
| smoke_kind | top | optional self-declaration |
| harness / is_mock / mock | any | mock markers |

## SmokeClassification
`selector`, `kind`, `reach`, `reasons[]` (each satisfied or failed rule), `markers[]` (mock markers found),
`model`, `endpoint`.

## SmokeManifestEntry
`path` (repo-relative, forward slashes), `arms` (`"*"` = every arm, or one selector), `declared` (SmokeKind),
`required` (bool), `note`.

## SmokeReport
Lines (path, selector, declared, classified, verdict `ok`/`warning`/`refused`/`missing`/`absent`), counters
(real, mock, invalid, refused, warnings, missing_required); `ok()` = refused == 0 and missing_required == 0.
