# Contract: real_validation connect / aisong (MG-607)

```
real_validation connect --out DIR [--key-file PATH] [--local-url http://127.0.0.1:1234] [--claude no] [--local no] [--mock yes]
real_validation aisong  --out DIR --work DIR --provider claude|local [--model ID] [--key-file PATH] [--local-url URL]
                        [--cap USD] [--spend-file PATH] [--checkpoint PATH] [--max-calls 12] [--max-tokens N]
                        [--effort E] [--brief TEXT] [--mock yes] [--mock-script ok|plan_fail]
```

- Exit codes: 0 done, 2 usage, 3 refused / blocked / real path failed, 4 tool error.
- connect sends no Messages request (model list only); the key is read only from --key-file; the credential target is
  test-scoped and removed; the result carries a masked key only.
- Local detect probes only 127.0.0.1:<port of --local-url>.
- aisong with Claude: every send passes the wire guard (worst case against min(--cap, 71.711733) minus the spend file
  total, under the cross-process lock).
- A request dispatched without a saved answer in --checkpoint is never resent.
- `--mock yes`: scripted adapter and model list; result `mock: true`, never real evidence. Otherwise `mock: false`.
