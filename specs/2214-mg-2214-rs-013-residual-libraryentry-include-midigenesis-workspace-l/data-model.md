# Data model: MG-2214

## LocationFacts (new)
| Field | JSON key | Meaning |
|---|---|---|
| path | path | the location |
| headSequence | headSequence | newest version sequence there |
| versions, branches | versions, branches | counts there |
| lastCommit | lastCommit | UTC or null |
| interrupted, interruptedReason | interrupted, interruptedReason | composer-session attention there |

## LibraryEntry (changed)
- `locations`: list of LocationFacts, sorted by path; non-empty only when the identity was sighted at 2 or more paths.
- JSON: key `locations` (array of objects with the keys above) written only when non-empty.
