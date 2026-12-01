# Contract: consent race oracle (MG-566, test)

Checkpoints and expected counts (server requests S, transport attempts delta A from the start of the scenario):

| Checkpoint | S | A | Other |
|---|---|---|---|
| after the completed request | 1 | 1 | 1 available proposal |
| after the running request (revoked while held) | 2 | 2 | response not ok: Cancelled or ConsentRequired |
| after 2 queued requests | 2 | 2 | each ConsentRequired; proposals still 1 |
| after a branch switch and an edit on the alternative | 2 | 2 | |
| after restart (reloaded consent store, recovery scan) | 2 | 2 | persistent grant None; proposals still 1; new chain refuses (ConsentRequired) |
| after a new explicit session grant and one request | 3 | 3 | ok |

Privacy slot: transmitted body == `previewPayload(req).body`; body contains no `sk-ant`, the fake key, the `D:\\Studio` path, the
e-mail address or `transcript`; the preview's report counts at least one secret, one path and one e-mail; the JSON body
has exactly two messages; after withdrawal the same request is refused and S stays 1.
