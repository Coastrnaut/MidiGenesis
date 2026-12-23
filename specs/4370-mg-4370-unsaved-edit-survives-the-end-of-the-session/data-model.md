# Data model: kept edit (MG-4370)

One file `<folder>/kept-edits/<id>.json`, UTF-8, written atomically. The names are those of MG-4259's data model.

| Field | Meaning | Rule |
|---|---|---|
| `schema` | `mg.ws.kept_edit/1` | another value: the file counts as unreadable |
| `id` | 16 lower-case hex characters | the file name without `.json` |
| `state` | `refused` or `not_stored_yet` (the save failed) | |
| `created` | UTC time of the first writing | kept when the file is written again |
| `workspace` | id of the song | a file of another song is passed over |
| `branch` | branch id the edits were made on | |
| `base_revision` | version the first edit was made on | |
| `reason.code`, `reason.words` | why the save was refused or failed | words without a path, at most 2000 bytes |
| `steps` | names of the edits, oldest first | at most 1000, each at most 200 bytes |
| `steps_left_out` | how many names were left out | 0 when all are there |
| `song` | the music as the window showed it | the project's own song format |
| `sha256` | hash of the text of all other fields | a mismatch: unreadable |

A file larger than the limit of a project file (256 MB) counts as unreadable.

## States

```text
unsaved edits in the window --(250 ms, or the session ends)--> file written
file --a later save stores the edits--------------------------> removed
file --Undo takes the edits out-------------------------------> removed
file --"Close anyway (discard)"-------------------------------> removed
file --the program ends---------------------------------------> stays
stays --opened to write, the newest version is the same music-> removed, no offer
stays --offer: put back, stored-------------------------------> removed
stays --offer: discard, confirmed-----------------------------> removed
stays --offer: file, later, refused, failed-------------------> stays
```
