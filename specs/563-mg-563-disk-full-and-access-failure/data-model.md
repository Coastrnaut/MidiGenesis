# Data model: MG-563

No stored data changes.

| Entity | Fields | Rules |
|---|---|---|
| FaultPoint (test) | code (ws.store.disk_full / io / permission / busy), statement index (1..N), phase (Before/After) | N measured by a dry run of the same edit |
| OracleView (test) | head token, version count, event count, integrity problems, head music (canonical JSON) | read by a fresh read-only connection |
| FlushResult | + `confirmed` (bool) | true only for Committed outcomes that confirmed an earlier uncertain save (no new version) |
| SaveView / SaveBadge | unchanged | Saved => oracle head == view.token and oracle music == shown music |

State rule (invariant I1): badge.state == saved implies OracleView.head == SaveView.token and OracleView.music ==
autosave.working(). Invariant I2: badge.state == failed implies retryOffered and a classified, path-free action.
