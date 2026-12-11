# Data model: MG-1150

All amounts are integer micro-USD (int64, overflow checked). Times are UTC ISO-8601.

## Sealed order file (`mg.ne6_order/1`)

| Field | Rule |
|---|---|
| header | first line exactly `# mg.ne6_order/1 stream=<kind>`; kind in pilot, dev, core, extension, verification |
| pair line | `<pair_no> <brief_id> <orientation>`; pair_no consecutive from 1; brief_id `[A-Za-z0-9_-]` 1..64 chars; orientation `AB` or `BA` |
| sealed sha256 | sha256 of the whole file bytes; given only by `--sealed-sha256` |

Validation: hash mismatch -> `ne6.sealed_order_changed` ("sealed order changed"); format error -> `ne6.order_invalid`
with line number. Short order (fewer pairs than the stream's planned count): accepted, the run summary reports
`short_count` (never invents pairs).

## Run parameters (`mg.ne6_params/1`, JSON, strict parse)

`schema`, `pot`, `U_micros`, `U_dev_micros`, `s` (default 8), `V_micros`, `verified_headroom_micros`,
`journal_path`. Unknown field -> `ne6.params_invalid`.

## Block

| Field | Meaning |
|---|---|
| block_id | `<stream>-<n>` (n from 1) |
| kind | core, extension, pilot, dev, verification |
| pairs | pair_no range (empty for verification) |
| amount_micros | m x the unit for the kind (research D5) |
| reservation_id | returned by the MG-1079 journal |
| state | planned -> started (journal reserved) -> ended (remainder released) / refused (journal refusal; nothing started) / truncated (MG-1151 stop paths) |

## Cell

| Field | Meaning |
|---|---|
| cell_id | `<block_id>-p<pair_no>-<arm>` (arm A or B; orientation fixes run order inside the pair) |
| workspace | `<record>/cells/<cell_id>/ws` |
| empty_listing_sha256 | sha256 of the canonical listing of the new workspace (sha256 of the empty string when empty) |
| reads | list of `{path (workspace-relative), sha256}`: staged inputs plus child-reported reads |
| status | created -> running -> closed; refused (workspace not empty / not creatable; no request) |
| closed_to | `<record>/closed/<cell_id>/` (read-only) |

## Run state (resume)

`<record>/run.json`: order sha256, stream, next unstarted pair_no, block states. Resume (FR-002, US1 scenario 3)
starts at the next unstarted pair of the same order; a different order sha256 than the one in `run.json` is
`ne6.sealed_order_changed`. Restart after a kill mid-cell is MG-1151.

## Cell log line (`mg.ne6_cell/1`, JSONL in `<record>/cells.jsonl`)

`schema, cell_id, block_id, pair_no, arm, workspace, empty_listing_sha256, reads[], adapter ("mock"), spy_sends,
status, code (when refused), started_utc, ended_utc`. No Q field (Q fields are MG-1151's scan; none is written here).
