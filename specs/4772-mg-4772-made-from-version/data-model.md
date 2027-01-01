# Data Model (MG-4772)

Nothing is stored and no stored form changes.

| Value | Content | Rules |
|---|---|---|
| made-from version | a version token or id, given by the caller | optional; must be in the branch's last 1000 versions or among the album's revisions |
| current version | the head of the branch or album | its content hash is compared with the made-from version's |
| what would be lost | newer notes (part, bars, number), plan parts, album entries | only in the text of the refusal; bounded to 1500 bytes |
