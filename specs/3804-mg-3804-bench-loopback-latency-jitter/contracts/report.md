# Report of `loopback_latency_bench`

`loopback_latency_bench --out FILE [--output NAME --input NAME | --stand-in MS,MS,...] [--notes N]`

Exit 0 report written (also when nothing could be measured), 1 the report was not written, 2 usage, 3 FILE exists.
In `--stand-in`, 0 means that the note is lost.

| Field | Meaning |
|---|---|
| `schema` | `mg.bench.loopback/1` |
| `measured` | true only after a round trip through two named devices |
| `not_measured_because` | the reason, when `measured` is false |
| `device_path` | `output`, `output_api`, `input`, `input_api`; present when names were given |
| `round_trip` | only when measured: `latency` (`p50_ms`, `p95_ms`, `max_ms`), `jitter` (`standard_deviation_ms`, `p95_minus_p50_ms`, `max_minus_min_ms`), `notes_sent`, `notes_back`, `notes_lost` |
| `stand_in` | only with a stand-in: the same figures and `what`, which says that it is no measurement |
| `what`, `audio_device`, `rule` | what the numbers are and are not |
