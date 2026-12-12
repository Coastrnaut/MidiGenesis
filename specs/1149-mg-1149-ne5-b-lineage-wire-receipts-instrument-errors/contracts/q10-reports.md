# Contract: Q10 reports and the frozen version record

All files are written once into a new output folder; nothing is overwritten. JSON keys are sorted; output is
byte-equal for byte-equal inputs and the same build.

## `song-report.json`

```json
{
  "schema": "ne5.q10.song.v1",
  "song_id": "Q10-B01", "arm": "GEN",
  "q10": 1, "cause": "none", "flags": [],
  "failures": [{"stage": "record|rebuild|sidecar", "kind": "...", "window": 3, "note": "<tuple or id>", "detail": "..."}],
  "origin_counts": {"model_direct": 0, "model_selected_tool": 0, "deterministic_expansion": 0,
                    "native_autonomous": 0, "silent_fallback": 0, "unattributed": 0},
  "unattributed_reasons": {"no_match": 0},
  "endpoint_hash": "<MG-1148 identity hash>",
  "frozen_record_sha256": "<sha256 of the frozen record file>",
  "rule_sha256": "...", "cases_sha256": "...",
  "inputs": {"<relative path>": "<sha256>"}
}
```

Invariant: `q10 = 1` iff `cause = "none"` iff `failures` is empty.

## `set-report.json`

```json
{
  "schema": "ne5.q10.set.v1", "set_id": "Q10-P01",
  "per_arm": {"GEN": {"initiated": 8, "none": 8, "model": 0, "instrument": 0, "ambiguous": 0,
                      "flags": {"instrument_flag": 0}, "unattributed_notes": 0},
              "P+":  {"initiated": 8, "...": 0}},
  "pilot_verdict": "no-go",
  "sensitivity": [{"cell_id": "...", "membership": "excluded|stays_failure|not_failed"}],
  "cells": [{"cell_id": "...", "song_report": "<relative path>"}],
  "endpoint_hash": "...", "frozen_record_sha256": "..."
}
```

Per-arm counts appear only here, never on the console. `pilot_verdict` is `no-go` iff a pilot cell has cause
`instrument`; it is `n/a` when the set has no pilot cells.

## Frozen version record

```json
{
  "schema": "ne5.frozen_version.v1",
  "record_name": "ne5-q10-frozen-<yyyymmdd>-<n>",
  "endpoint_hash": "<MG-1148 identity hash>",
  "rule_file": "q10-rule-v2.md", "rule_sha256": "01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3",
  "cases_file": "q10-cases-v2.md", "cases_sha256": "fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263",
  "frozen_utc": "<ISO 8601>"
}
```

Written only by `freeze`; a new binary or input file needs a new record file with its own name. The test writes its
records under the test build folder only; a record of the study build is written by the operator under the study's
runbook, outside this feature.
