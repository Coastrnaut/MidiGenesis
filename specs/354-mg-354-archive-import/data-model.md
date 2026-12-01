# Data model: MG-354 Archive import

## Import limits (defaults)

| Limit | Default |
|---|---|
| archive bytes | 4 GiB - 1 |
| entries | 256 |
| name bytes | 240 |
| manifest entry | 1 MiB |
| snapshot entry | 4 GiB - 1 |
| asset entry | 1 GiB |
| declared total | 8 GiB |
| declared ratio | 100 (stored entries: exactly 1) |

## Refusal codes (gate 1 and 2, nothing written)

`ws.archive.format`, `ws.archive.limit`, `ws.archive.path`, `ws.archive.link`, `ws.archive.duplicate`,
`ws.archive.method`, `ws.archive.ratio`, `ws.archive.entries`, `ws.archive.manifest`.
Gate 3 (staging only): `ws.archive.crc`, `ws.archive.hash`, `ws.backup.*`, `ws.restore.*`. Target: `ws.import.exists`,
`ws.import.target`, `ws.import.io`.

## Imported workspace

`<target>/<database file>` (restored by MG-349), events `workspace.restored` and `archive.imported`
(payload `{"archiveId", "archivedAt", "assets"}`), optional `<target>/assets/<name>` and `assets/LICENCES.json`
(`[{"name","licence","sha256"}]`).
