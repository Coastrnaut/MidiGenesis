# Data model: MG-1182

## Allowlist rows (`manual/release-allowlist.tsv`)

| Kind | Fields | Rule |
|---|---|---|
| `allow` | path | page or file under `manual/` that may appear |
| `cleared` | path, owner words, time (EST), session | research summary cleared for public release by the owner |
| `blocked` | path | a path that may not be mentioned or linked anywhere in the release output |

Rows are appended; `blocked` rows are removed only with the owner's words in the commit.

## Release build request

version (form `vMAJOR.MINOR.PATCH` with an optional `-rc.N`), source commit (current), PDF option (on or off).

## Release output

`build/manual/release/<version>/html/`, optional `build/manual/release/<version>/pdf/`, and `report.txt` listing pages,
external links (not followed) and findings.

## Finding codes

`RELEASE_NOT_ALLOWED`, `RELEASE_BLOCKED_PATH`, `RELEASE_UNCLEARED_RESEARCH`, `RELEASE_BROKEN_LINK`,
`RELEASE_WARNING`, `RELEASE_NO_AUDIT`, `RELEASE_BAD_VERSION`.
