# Data model: Ask before an older song is upgraded

No stored format changes.

| Item | Where | Meaning |
|---|---|---|
| `SongDamage::olderVersion` | memory, `StudioDocument` | the version of an older song file that the check read (1 to 11); 0 for the present version, a new or an empty file |
| upgrade decider | memory, `StudioDocument` | gets the folder of the copy, returns true only for Upgrade and open; none set = false |
| `MigrationBackupInfo` | memory, the store | exists already: folder and description of the copy that this opening made; the command line reads both versions from it |

## States of one opening

| Song file | Lock free | Answer | Result |
|---|---|---|---|
| present version, new or empty | any | not asked | as today |
| older and whole | yes | Upgrade and open | copy, upgrade, open |
| older and whole | yes | Don't open, or nobody to ask | not opened; file unchanged; no copy |
| older and whole | no | not asked | refused as today |
| older and damaged | any | not asked | refused as today |
| the check couldn't run | any | not asked | read-only opening as today, which refuses an older file |
