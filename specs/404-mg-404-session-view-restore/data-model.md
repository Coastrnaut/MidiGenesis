# Data model: MG-404

| Entity | Fields | Rules |
|---|---|---|
| View session | v (1), workspace id, level id, zoomNum, zoomDen, rowHeight, scrollX, scrollY, inspector (bool), hidden (sorted unique track ids > 0), active (track id, 0 = none) | canonical JSON <= 4096 bytes; at most 256 hidden ids; zoom/row/scroll valid for the MG-408 viewport |
| View preference row | scope (1..64 bytes, `branch:<id>`), key (1..128, `shell.view`), value (<= 4096 bytes), updated_at | primary key (scope, key); written only by setViewPreference; never in a revision, event or export |
| Legacy view setting | QSettings `viewSession/<first 16 hex of SHA-256 of the absolute path>` = view JSON | per user; untitled songs none |
