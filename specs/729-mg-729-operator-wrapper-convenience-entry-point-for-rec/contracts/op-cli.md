# Contract: operator wrapper CLI

The user-facing contract is docs/lab/engineering/rounds/round6/operator/op-cli.md (verb table, template table,
transcript record schema, exit-code table, outcomes). This file pins what the tests check:

- stdout: one JSON document `{"schema":"mg.r6.operator/0","verb":V,"ok":bool,"result":{...}}` or `{..., "ok":false,"error":{"code":C,"message":M}}`.
- error codes: `op.usage.*` -> 2, `op.io.*` -> 3, `op.validation.*` -> 5 (message starts `field <name>:`), `op.refused.*` -> 7, `op.internal` -> 1.
- outcomes travel in `result.outcome` with exit 0; `result.step` names the step (`runner`, a plan step index, or a transcript seq).
