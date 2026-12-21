# Data model

| Item | Fields | Rules |
|---|---|---|
| Check (existing) | outcome, issues | unchanged |
| Base revisions | one hash per check, in order | the song version's hash at that check |
| Repair comparison | `from_check`, `to_check` | numbers of the two checks of the window, counted from 0 |
| | `base_revision_kept` | true when both checks have the same version |
| | `issues_cut` | true when the rejected answer had more issues than the check keeps |
| | `unchanged`, `removed` | entries `{kind, number}` |
| | `changed` | entries `{kind, number, fields}` |
| Entry | kind: "added note", "removed note" or "changed note"; number from 0 in the rejected answer | each entry without an issue is in exactly one list |

A readable answer with issues becomes the new "last rejected answer". An unreadable answer does not replace it.
