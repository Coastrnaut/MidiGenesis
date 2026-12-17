# Contract: differential failure record

```
{ "schema": "mg.differential.failure/1", "kind": "contract mismatch" | "round trip", "case": "<id>",
  "dialect": "funk|industrial", "seed": <int>,
  "pin": { "git": "<sha>|null", "tools": { "<exe name>": "<sha256>" }, "harness": "<sha256>" },
  "legs": { "<leg>": "<sha256 of leg result>" }, "input_sha256": "<sha256>", "input_base64": "<bytes>" }
```

Canonical JSON (indent 1). File name `failure-<first 16 hex of input_sha256>.json`. Replay output:
`{"record": name, "seed": n, "reproduces": bool}`. Run one alone: `differential_test.py ... --replay FILE`.
