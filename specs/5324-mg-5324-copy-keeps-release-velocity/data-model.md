# Data model: MG-5324

No new stored data.

| Value | Where | Meaning |
|---|---|---|
| `Note` release velocity | the song (MG-3556) | 1 to 127, or 0 for none; stored only when not 0 |
| `ClipNote::releaseVelocity` | memory, between copy and paste | the value of the copied note; 0 when not given |
| `NewNote::releaseVelocity` | an edit that adds notes | the value of the note to add; 0 when not given; outside 0 to 127 the edit is refused |

A copy: note → `ClipNote` → `NewNote` → new note, the same number all the way.
