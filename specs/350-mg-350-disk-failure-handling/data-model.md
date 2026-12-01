# Data model: MG-350 Disk failure handling

No migration.

| Store code | Kind | Message (plain) | Action |
|---|---|---|---|
| ws.store.disk_full, ws.health.low_space | disk_full | The disk is full, so the change could not be saved. | Free space on the drive, then retry. |
| ws.store.permission, ws.store.read_only | permission_denied | The song file cannot be written (no permission or read-only). | Check the folder's permissions or read-only setting, then retry. |
| ws.store.busy | locked | Another program is holding the song file. | Close the other program or window using this song, then retry. |
| ws.store.io | io | The drive reported a read or write error. | Check the drive; keep a recovery copy elsewhere. |
| ws.store.corrupt, ws.health.corrupt | corrupt | The song file is damaged. | Keep a recovery copy and restore from a backup. |
| anything else | other | The change could not be saved. | Retry; keep a recovery copy if it keeps failing. |

Recovery copy file name: `<title with only [A-Za-z0-9 _-], max 60, default "song">-recovery-<yyyymmddThhmmssZ>.mgproj`,
then `-2`, `-3`, ... (up to 99) when taken.
