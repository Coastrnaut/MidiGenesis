# Contract: listImportedAssets (core, Qt-free, read-only)

| Song folder | Result |
|-------------|--------|
| no `assets/LICENCES.json` | listing false, empty list, note "this song was not imported with assets" |
| listing not valid | unreadable true, empty list |
| file present, SHA-256 equal | present |
| file absent | missing |
| file present, SHA-256 differs (or a link) | changed |

Names are looked up only as `songFolder/assets/<name>`; no other path is read. Order: as in the listing (sorted by name).
