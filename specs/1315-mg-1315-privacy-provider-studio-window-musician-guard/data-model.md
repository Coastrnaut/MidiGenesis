# Data model: MG-1315

## LocationRisk (new, composer)

| field | type | rule |
|---|---|---|
| `kind` | enum | `SyncFolder` or `NetworkShare` |
| `name` | string | the matching path component (as written) for `SyncFolder`; empty for `NetworkShare` |
| `code` | string | `composer.location.sync_folder` or `composer.location.network_share` (existing codes) |

`locationRisk(path)` returns the synchronised-folder risk when a component matches (first match), else the share risk
when the path starts with two separators, else nothing.

## SyncedOpenNotices (new, shell)

- `warned`: set of normalised song paths (R3), empty at start, never stored.
- `onOpened(path, isWorkspace) -> optional<Notice>`: nothing when `!isWorkspace`, when there is no risk or when the
  normalised path is already in `warned`; otherwise inserts it and returns the notice.

## Notice (existing shape, `shell::Notice`)

`severity = Warning`, `source = Save`, `key = "location:" + normalised path`, `title = "Song kept in a synchronised
folder"` (or "Song kept on a network share"), `happened` = the place sentence, `safe` = the guidance sentence,
`actions = [{exportArchive, "Export Portable Archive..."}]`, `count = 1`.
