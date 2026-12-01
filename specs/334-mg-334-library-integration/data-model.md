# Data model: MG-334 Library integration

Library file (JSON, schema `mg.workspace.library/1`, rebuildable, never authoritative):

```json
{"schema":"mg.workspace.library/1","builtAt":"<utc>","entries":[{
  "id":"wsp_...","title":"...","path":"...","otherPaths":[],"state":"ok|missing|ambiguous",
  "headSequence":3,"versions":3,"branches":2,"lastCommit":"<utc>|null","lastOpened":"<utc>|null",
  "interrupted":false,"interruptedReason":""}],
 "unreadable":[{"path":"...","error":"..."}]}
```

| Field | Rule |
|---|---|
| id | workspace identity; unique per file |
| path | empty when ambiguous; last known location when missing |
| otherPaths | all locations holding the identity when ambiguous |
| versions | distinct versions reachable from branch heads (first parents, <= 1000 per branch) |
| lastOpened | only set by an explicit opening record; carried across rebuilds by identity |
| interrupted | crashed session (lock description "held" with no holder) or unfinished composer session |

State transitions: (none) -> ok on sighting; ok -> missing when not sighted on rebuild; missing -> ok when sighted
again; ok/missing -> ambiguous when sighted at two or more locations; ambiguous -> ok when one location remains;
any -> removed only by forget.
