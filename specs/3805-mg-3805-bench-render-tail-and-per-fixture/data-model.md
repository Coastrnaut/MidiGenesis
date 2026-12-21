# Data model

Blocks of the report `mg.bench.v1`; fields in [contracts/report.md](contracts/report.md).

- `render_latency`: `tail` (ok or an error) and `preemption` (ok or an error).
- `fixture_latency`: one row for each fixture; the name is `<bars>x<tracks>` and unique.

Rules: 0 < audible_ms <= rendered_ms; p50 <= p95 <= max; old silent p50 <= new audible p50 (both from the claim); no block
holds a number over all fixtures, and no row holds one for edit and export together.
