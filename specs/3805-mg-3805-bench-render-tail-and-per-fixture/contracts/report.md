# New parts of the `studio bench run` report

Parameter `part`: `all` (default), `grid`, `large`, `fixtures`, `render`. `large_only: true` is `large`; together with
another part it is refused (`studio.usage.params`, exit 2). A part that was not asked for is left out of the report; `cells`
and `engines` stay, empty.

| Field | Meaning |
|---|---|
| `part` | the part that ran |
| `render_latency.tail` | `ok`, `what`, `audible_above_dbfs` (-60), `audible_ms`, `rendered_ms`; or `error` |
| `render_latency.preemption` | `ok`, `what`, `samples`, `render_already_finished`, `old_frames_after_claim`, `old_silent` and `new_audible` (each `what`, `p50_ms`, `p95_ms`, `max_ms`); or `error` |
| `render_latency.rule`, `.device` | separate numbers; no sound device is opened |
| `fixture_latency.fixtures[]` | `fixture`, `bars`, `tracks`, `notes`, `edit`, `export` (each a timing of the bench: `ok`, `samples`, `median_ms`, `p95_ms`, `ci_low_ms`, `ci_high_ms`) |
| `fixture_latency.edit`, `.export`, `.rule` | what is timed; separate numbers of each fixture |

A failed number is named in `failed_stages` as `render_latency/<number>` or `fixture_latency/<fixture>/<number>`.
