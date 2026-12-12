# Data Model: MG-1091

## Summary (`mg.daw.summary/1`)
`host`, `host_version`, `method` (`scripted` | `manual`), `export_version` (1..3), `date` (YYYY-MM-DD), `inputs`
(list of `{name, sha256}`), `findings` (integer >= 0), `edit_roundtrip` (`agree` | `differ` | `not-run`),
`unreadable` (list of field names), `raw_bundle_sha256`. Rule: profile paths never appear.

## Support row (generated)
`host`, `export_version`, `state` (`passed` | `failed` | `not run`), `method`, `host_version`, `date`. `passed` needs
findings 0 and, for scripted runs at the current export version, `edit_roundtrip` = `agree`. The newest summary per
host and version wins.

## Claim finding
`file`, `line`, `host`, `word`.
