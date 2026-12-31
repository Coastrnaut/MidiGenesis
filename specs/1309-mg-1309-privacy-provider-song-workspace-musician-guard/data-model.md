# Data Model: MG-1309

## DurabilityRequest (changed)
| Field | Type | Rule |
|---|---|---|
| syncFolder | bool, default false | true when `mg::locationRisk` of the full database path names a synced folder |

## DurabilityReport.warnings (changed)
Ordered list of codes: `network_location` (when networkPath), then `sync_folder` (when syncFolder). Present on every
class, read-only included.

## durability.verified payload
Unchanged keys: actor, class, engine, foreign_keys, journal_mode, synchronous, warnings. `warnings` may now hold
`"sync_folder"`. No path or folder name.

## Synced folder names (FR-002)
Whole folder name, ASCII case-insensitive: `onedrive`, any name starting with `onedrive - `, `dropbox`, `google drive`,
`icloud drive`, `iclouddrive`, `box`.
