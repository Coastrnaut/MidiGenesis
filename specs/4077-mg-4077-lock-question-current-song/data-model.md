# Data model: MG-4077

No stored data changes.

| Value | Meaning | Lives |
|---|---|---|
| song asked about | copy of the song shown when the change was made | during one change |
| song shown | content of the document after the answer | document |

| Answer | Song asked about and song shown | Result |
|---|---|---|
| Cancel | any | `doc.lock_warning.cancelled`, nothing changed |
| Change anyway | same content | the change is made |
| Change anyway | different content | `doc.lock_warning.song_changed`, nothing changed |
