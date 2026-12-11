# Data model: RP-232

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

| Entity | Fields | Rule |
|---|---|---|
| Pin row | path, commit, blob hash, reader, note | blob hash taken from git for that commit and path |
| Wave verdict | wave id, list commit, pinned folders found, result, reasons | BLOCK if any pinned folder is listed |

Life cycle: parked, then inventoried, recounted, per-wave reviewed.
