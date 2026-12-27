# Contract: a suggestion and its draft branch (MG-4109)

1. Saving a suggestion on a new draft stores the branch, its `branch.created` record and the suggestion's version together
   or not at all.
2. A refusal (`ws.service.not_permitted`, `ws.service.locked`, `ws.service.noop`, `ws.service.stale`, ...) or a storage error
   (`ws.store.*`) returns that error; the branches and history records are as before; nothing is reported as saved.
3. Another reader of the song sees no new branch, or the new branch with the suggestion as its newest version.
4. An empty draft left by an older version stays listed and readable, is reused for a suggestion of the same name on the
   same version, and is never deleted by this rule.
