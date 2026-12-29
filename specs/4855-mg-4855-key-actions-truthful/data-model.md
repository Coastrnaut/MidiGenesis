# Data model: MG-4855

Nothing new is stored.

| Store says | Value readable | Connecting | Key's state |
|---|---|---|---|
| nothing there | - | goes on; a failure deletes the new key | none |
| something there | yes | goes on; a failure writes the earlier key back | stored, or not usable |
| something there | no | refused, `cred.unreadable` | not usable |
| can't tell | - | refused, `cred.read_failed` | not readable |
| no supported store | - | as before | none |

After a failure, what the entry holds decides (FR-007); this wins over the column "Connecting" above:

| Entry holds | Undoing | Message |
|---|---|---|
| the key of this attempt | writes the earlier key back, or deletes the new one | "Nothing was changed" |
| the earlier key | nothing | "Nothing was changed" |
| another key | nothing | a different key was stored meanwhile |
| nothing, the storing had succeeded, there was an earlier key | nothing | the key was removed meanwhile |
| nothing, the storing had been reported as failed, there was an earlier key | writes the earlier key back | "Nothing was changed" |
| nothing, there was no earlier key | nothing | "Nothing was changed" |
| can't tell, or not readable | nothing | not known which key is stored; without an earlier key: may still be stored |
