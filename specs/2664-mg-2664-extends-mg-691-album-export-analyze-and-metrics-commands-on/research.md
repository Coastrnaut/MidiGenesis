# Research: MG-2664

## R1 Source of the exact registry ids
- Decision: the generated catalogue `tests/resources/generated/reference/metrics/metric-catalog.md`, rows `| N | \`id\` |`.
- Rationale: generated from the registry and kept fresh by `core.metric_baseline`; independent of the analyze command.
- Alternatives: `registry_size` count (the gap this feature closes); the MCP metrics catalogue (another runtime path of the same code).

## R2 Refused audio formats
- Decision: mp3, flac, ogg, aiff; check exit 2, error code `studio.usage.params` (message naming `params/format`) and an empty out folder.
- Rationale: the common audio containers a person may try; wav is the only offline render.

## R3 Key-flow expectation
- Decision: relative-major circle-of-fifths position (major: tonic, minor: tonic + 3), position = pc * 7 mod 12, distance = min(d, 12 - d), d = |a - b| mod 12; summed over neighbours.
- Rationale: restates the documented AlbumKey rule (`fifths` = position of the relative major) without reading the report.

## R4 Workspace state record
- Decision: `midigenesis_ws info <project> --json` output (head, branches) and the album token from `studio album check`.
- Rationale: both are read-only; equality of the whole info output is the strictest check. If info contains run-time fields, compare only head and branch fields (decided at implement time and recorded).

## R5 Planted faults
- Decision: planted values are made in the test by editing the observed values (drop an id, key_flow + 1, a changed token string) and running the same comparison macro, which must report a mismatch.
