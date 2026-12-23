# Contract: `midigenesis_ws validate` version chain (MG-2178)

JSON (`--json`) gains, beside `auditChain`:
```
"revisionChain": {"status": "intact|broken|none", "chained": N, "unchained": N,
                  "brokenAt": "<revision id>", "broken": [{"revision": "<id>", "reason": "fields_changed|parent_link_changed|hash_damaged|parent_missing"}],
                  "moreBroken": N}
```
`brokenAt`, `broken` and `moreBroken` appear only when status is broken. Every broken version adds a `problems` entry
`revision_chain_broken: version <id>: <reason>`. Text output adds one line: `version chain: intact, N chained versions,
M unchained versions` or `version chain: broken at version <id> (<reason>)`. Existing fields and exit codes unchanged.

Docs: the validate row (docs/cli/README.md) adds "version record chain"; one sentence states the trusting-reader limit:
"The chain shows a version record changed after it was saved; it cannot show a rewrite that also recomputes every later
fingerprint, because validate trusts the folder it reads."
