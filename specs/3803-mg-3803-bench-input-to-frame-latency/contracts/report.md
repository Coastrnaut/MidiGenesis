# Report of `input_frame_bench`

`input_frame_bench --out FILE [--case NAME] [--gestures N] [--moves M] [--handler-delay MS]`

Exit 0 report written, 1 a check of the measurement failed (no report), 2 usage, 3 FILE exists. A missed target is exit 0.

| Field | Meaning |
|---|---|
| `schema` | `mg.bench.input_frame/1` |
| `song` | the stress song shown |
| `measured` | `starts`, `ends`, `platform`, `screen`, `not_included` |
| `handler_delay_ms` | the known wait, 0 in a normal run |
| `rows[6]` | `condition`, `input`, `samples`, `samples_dropped`, `input_to_frame`, `paint` (each `p50_ms`, `p95_ms`, `max_ms`), `least_time_outside_paint_ms`, `target_p95_ms`, `within_target`; drag rows also `drag_delay_spread` (`min_ms`, `max_ms`, `p95_minus_p50_ms`, `standard_deviation_ms`) |
| `audio_start` | `what`, `samples`, `p50_ms`, `p95_ms`, `max_ms`, `device_latency` ("not measured: ...") |
| `rule`, `target_note` | how to read the numbers |
| `host` | processor, logical processors, build, Qt version, load before and after (-1 unknown) |
