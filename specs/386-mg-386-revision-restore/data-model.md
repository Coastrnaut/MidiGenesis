# Data model: MG-386 Revision restore

No new table and no migration. A restore is an ordinary version (kind restore) whose MG-378 metadata names the target
and which carries a restore decision (MG-338 decisions table, kind `restore`).

| Entity | Fields | Rules |
|---|---|---|
| Restore target | revision id, branch head or named version | resolved through verified reads |
| Restore preview | head, target, MG-383 diff, summary, nothingToRestore | writes nothing |
| Restore version | kind restore, parent = previous head, restoreTarget, content hash = target hash | one per restore |
| Restore decision | kind restore, actor user, base revision, result revision, rationale | same transaction as the version |

```text
head(v5) --restore v2--> head(v6 == v2 content)   v3, v4, v5 unchanged and reachable
undo -> head(v7 == v5 content)                    (MG-379)
```
