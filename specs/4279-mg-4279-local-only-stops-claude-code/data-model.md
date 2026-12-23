# Data Model: MG-4279

Nothing new is stored. The check reads the stored network mode and answers:

| Stored mode | Answer | Code | Claude Code |
|---|---|---|---|
| nothing stored | nothing holds it back | none | works (MG-4110) |
| Approved remote | nothing holds it back | none | works |
| Local only | Local only | `net.local_only` | refused; a running one is stopped |
| Offline, or a damaged value | Offline | `net.offline` | refused; a running one is stopped |
| settings cannot be read | Offline | `net.offline` | refused; a running one is stopped |

A song of a batch: refused before its start is `refused` (class `offline`); stopped after its start is `uncertain` (class
`offline_stopped`). Both classes keep their MG-4227 names; the code tells which mode it was.
