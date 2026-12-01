# Data model: MG-353 Portable archive

## Archive file `<name>.mgarchive` (stored-only ZIP subset)

| Entry (in this order) | Content |
|---|---|
| `mgarchive.json` | `mg.archive/1` manifest (at most 1 MiB) |
| `backup/manifest.json` | MG-347 `mg.backup/1` manifest of the snapshot |
| `backup/backup.sqlite` | MG-347 snapshot (rollback journal, export exclusions scrubbed) |
| `assets/<name>` | optional asset files |

Container rules (writer): method 0, flags = UTF-8 (bit 11) only, version needed 10, made by 20 (MS-DOS host), external
attributes 0, timestamps 1980-01-01 00:00, no extra fields or comments, at most 4 GiB - 1 in total.

## Manifest `mg.archive/1` (canonical JSON, sorted keys)

| Field | Rule |
|---|---|
| `schema` | `"mg.archive/1"` |
| `archiveId` | `yyyymmddThhmmssmmmZ-<8 hex>` |
| `createdAt` | UTC ISO-8601 milliseconds |
| `workspaceId` | from the snapshot summary |
| `schemaVersion` | 1..kSchemaVersion |
| `transcripts` | `"excluded"` (MG-355 adds `"protected"`) |
| `entries` | `[{name, sha256 (64 lowercase hex), bytes}]` sorted by name, every entry except `mgarchive.json` |
| `assets` | `[{name, licence}]` sorted by name; each has an `assets/<name>` entry |

## Asset

name `[A-Za-z0-9._-]{1,100}` without a leading dot, unique ignoring ASCII case; licence 1..300 bytes, no control
characters; source a regular file (not a link or folder); at most 64.
