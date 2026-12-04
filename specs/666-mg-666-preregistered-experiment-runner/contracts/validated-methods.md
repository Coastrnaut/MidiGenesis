# Contract: scripts/r6/stats/validated_methods.json (written by R6-127)

`{"schema": "midigenesis.r6.validated_methods.v1", "methods": {"<method id>": {"status": "validated" | "failed",
"evidence": "<path or note>"}}}`. Method ids are the entries' `Methods (R6-127 ids)` tokens. A missing file, a missing
id or any status other than `validated` means not validated. `descriptive` as a fallback needs no entry.
