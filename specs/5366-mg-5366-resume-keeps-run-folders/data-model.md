# Data model: MG-5366

| File in the run folder | Field | Registered | Development | Counts as proof of development |
|---|---|---|---|---|
| journal.jsonl, record `start` of stage `plan` | `mode` (new) | `registered` | `dev` | yes, for the whole folder |
| summary.json | `mode` | `registered` | `dev` | for the summary |
| selfcheck.json | `mode` | `registered` | `dev` | no |
| E-NN/result.json, E-NN/manifest.json, E-NN/.mg-run/state.json | `mode` | `registered` | `dry` | for that entry, when each of the three that is there says it |

A journal record counts only when its checksum is right. When the records differ, `registered` wins.

An entry's file that is there but can't be read, or has no such field, says neither.

**Kind**, in this order:

1. any `registered` mark: registered
2. the journal says `dev`: development
3. every entry folder with files, and the summary if there is one, says development: development. This holds for a folder
   with neither, too
4. otherwise, or when the folder can't be listed: unknown
