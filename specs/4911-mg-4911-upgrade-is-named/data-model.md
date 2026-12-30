# Data model: MG-4911

Nothing new is stored.

| Name | Fields | Rules |
|---|---|---|
| Safety copy (exists) | format before, format after, folder | present in the store object only when this open upgraded the song |
| Note of a studio project | one sentence | empty when nothing was upgraded; printed once on the error stream |
| Not imported (exists) | where, what | `/bpm` and `/ppq` of version 0 only when the value is no number |
