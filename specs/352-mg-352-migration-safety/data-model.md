# Data model: MG-352 Migration safety

## Migration safety copy folder

`<db folder>/migration-backups/pre-v<from>-to-v<to>-<yyyymmddThhmmssmmmZ>-<8 hex>/`, exactly two files:

| File | Content |
|---|---|
| `backup.sqlite` | consistent snapshot of the database before migration (old schema) |
| `manifest.json` | `mg.migration-backup/1` |

## Manifest `mg.migration-backup/1` (canonical JSON, sorted keys, at most 64 KiB)

| Field | Rule |
|---|---|
| `schema` | `"mg.migration-backup/1"` |
| `id` | folder name |
| `createdAt` | UTC ISO-8601 milliseconds |
| `fromVersion` | 1..toVersion-1 |
| `toVersion` | kSchemaVersion at creation |
| `file` | `"backup.sqlite"` |
| `fileSha256` | 64 lowercase hex |
| `fileBytes` | > 0 |

## Schema classification

| tables | user_version | class |
|---|---|---|
| 0 | any | Fresh (no copy) |
| > 0 | = current | Current (no copy) |
| > 0 | 1..current-1 | Upgrade (copy first when writable; read-only refused) |
| > 0 | > current | Newer (refused, unchanged) |
| > 0 | <= 0 | Invalid (`ws.schema.version`) |
