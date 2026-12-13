# Output of `mg_repo_check research-register`

| Situation | Exit | Line |
|---|---|---|
| id of a source not in the ledger | 1 | `ERROR S001.informs: unknown feature id MG-9999 (not in the ledger from MG-137 on)` |
| id of the feature map not in the ledger | 1 | `ERROR feature_map.MG-9999: unknown feature id (not in the ledger from MG-137 on)` |
| ledger missing, damaged or without a feature from MG-137 on | 2 | `ERROR cannot read <root>/.autonomy/ledger.json: <reason>` |
| everything in order | 0 | unchanged summary lines |

The environment variable `MG_ID_MAP_PATH` has no effect on this check any more.
