# Data model: MG-4199

No new file. The attempt's `record.json` changes like this:

| Field | New | Meaning |
|---|---|---|
| `continuation.rule` | value `restart` | in a run with `allow_continuation`: the last reply was taken alone because it writes the whole answer again |
| `continuation.set_aside` | used by `restart` | the numbers of the earlier replies, counted from 1; they stay in `stream.jsonl` |
| `restart.set_aside` | new field | the same numbers in a run without `allow_continuation`, which has no `continuation` part |
| `joined.note` | text | why the song is held; it names the section line, or says that the restart is not a whole song |

States: a hold is `held` with `factory.seam_unresolved`, as every undecided seam. A song taken by `restart` goes on to the same checks as a song
in one reply. Records written before keep their values.
