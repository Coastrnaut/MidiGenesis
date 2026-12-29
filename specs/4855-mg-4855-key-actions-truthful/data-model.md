# Data model: MG-4855

Nothing new is stored.

| Store says | Value readable | Connecting | Key's state |
|---|---|---|---|
| nothing there | - | goes on; a failure deletes the new key | none |
| something there | yes | goes on; a failure writes the earlier key back | stored, or not usable |
| something there | no | refused, `cred.unreadable` | not usable |
| can't tell | - | refused, `cred.read_failed` | not readable |
| no supported store | - | as before | none |
