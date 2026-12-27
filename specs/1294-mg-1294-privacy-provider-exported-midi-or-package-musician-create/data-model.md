# Data Model: MG-1294

No stored data changes. The entities below exist only inside the check.

## EgressSample
- `attempts`, `hostLookups`, `networkObjects`: `mg::qt::TransportCounters` fields (uint64).
- `connections`: `MockHttpServer::connections` (int).
- Delta = after - before, field by field. Rule: every delta 0 (FR-001, FR-003).

## RealiseRun
- `mode`: `ac01_mgl` | `ac01_project` | `ac01_offline` | `plant_send` | `plant_refused`.
- `args`: the `studio snapshot` arguments (`--input <mgl>` or `--project <dir>`, `--out <work>/<mode>/song.mid`, `--json`).
- `exit`, `envelope`: the command's exit code and JSON envelope (`result.notes`, `result.output.sha256`,
  `result.output.overlap_rewrites`).
- `delta`: the EgressSample delta over the run.
- `playable`: `readSmf` ok, a track with a note-on, every track ends with end-of-track, note-on count == `result.notes` when `overlap_rewrites` is 0, else >= `notes - overlap_rewrites`.

## Verdict
- Pass for `ac01_*`: exit 0, playable, all deltas 0, and (for `ac01_mgl`) two runs byte-identical.
- Pass for `plant_*`: the check's own verdict on the run is "fail" with the moved counter named
  (`plant_send`: attempts and connections; `plant_refused`: attempts), while the file is playable.
- The program prints `realise_offline_check: OK` only when every mode met its expectation.

## Planted provider state (work dir only)
- Fake key `sk-ant-test-fake-1294` in an in-memory vault (never printed; output scanned for it).
- Consent store `<work>/consent-store.json`: cloud grant for the song, mock grant via `studio consent record`.
- Stand-in server on 127.0.0.1 (planted stand-in port).
