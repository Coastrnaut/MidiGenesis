# Data model

The recovery file is unchanged in form: records `MGJ1 <length> <sha256>`, a line break, the song as one line, a line break. The last whole record counts.

| Size after the save | What the save does |
|---|---|
| any, last record equal | nothing |
| up to 64 MiB | adds a record |
| above 64 MiB, with a whole song | the file becomes the newest whole record and the new one |
| above 64 MiB, without a whole song, or not replaceable | adds a record |
| any, the song too large to read back (bytes or elements) | nothing; the autosave fails with `journal.too_large` |

At the start, a file that isn't empty and gives no song is moved aside as `recovery.unreadable-<UTC>.mgj`, bytes unchanged; nothing reads it again.
