# Contract: operator session files (MG-957)

The files of `<sessions>/<name>/` written by `mg_evidence op` are byte-identical to the ones studio.py writes for the
same requests (data-model.md), and are read by `mg_evidence op verify`, `mg_evidence transcript verify` (MG-908),
`mg_evidence op replay` (MG-958) and studio.py itself (either tool may continue a session the other started).

`mg_evidence op verify --session NAME [--sessions DIR] [--root DIR] [--chain] [--schema]` prints studio.py's verdict:
`{"outcome": "verified", "step": null, "records", "head"}`, `{"outcome": "chain_broken", "step", "reason"}` or
`{"outcome": "schema_invalid", "step", "reason", "field"}`, exit 0.
