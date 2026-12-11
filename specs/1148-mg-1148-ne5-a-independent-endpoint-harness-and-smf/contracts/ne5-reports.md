# Contract: NE5' song input and reports

## Song input (example)

```json
{"schema": "ne5-song-v1", "song_id": "f01_basic", "smf": "../mid/f01_basic.mid", "division": 480,
 "windows": [{"id": "w01", "start_tick": 0, "end_tick": 1920}, {"id": "w02", "start_tick": 1920, "end_tick": 3840}],
 "role_map": {"Piano": "harmony", "Bass": "bass"}}
```

## `<song_id>.multiset.tsv`

UTF-8, LF line ends, tab-separated.

```text
# ne5-multiset-v1	endpoint_hash=<hex>	smf_sha256=<hex>	song_sha256=<hex>
role	channel	track	on	off	pitch	velocity	count
bass	1	Bass	0	480	36	100	1
harmony	0	Piano	0	480	60	90	2
```

Line 1 is the header with the endpoint hash and input hashes; line 2 the column names; then one line per distinct
canonical event in ascending order (data-model.md), count >= 1. Not written when the SMF is refused.

## `<song_id>.ne5.json`

Keys in this order, two-space indent, LF:

```json
{
  "schema": "ne5-report-v1",
  "song_id": "f01_basic",
  "endpoint": {"binary_sha256": "...", "sources_sha256": "...", "endpoint_hash": "..."},
  "inputs": {"song_sha256": "...", "smf_sha256": "..."},
  "division": 480,
  "events": 3,
  "distinct_events": 2,
  "ignored_tracks": ["Conductor"],
  "failures": [{"code": "missing_window", "window": "w02"}],
  "verdict": "fail"
}
```

`failures` is sorted by code, then by its fields; the field set per code is in data-model.md. No time stamp or host
name appears in either file, so equal inputs on the same build give byte-equal files.

## Expected-verdict fixture form (`expected/<case>.verdict.txt`)

```text
exit=1
verdict=fail
failure=missing_window w02
```
