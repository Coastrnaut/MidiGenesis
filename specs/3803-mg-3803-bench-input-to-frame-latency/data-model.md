# Data model

Report `mg.bench.input_frame/1`; fields in [contracts/report.md](contracts/report.md).

- **Sample**: input to frame (ms), paint (ms). Counted, or dropped because the render ended inside it.
- **Row**: condition (`idle`, `during_render`, `after_zoom`) x input (`press`, `drag`); figures by nearest rank over the
  counted samples.
- **Audio start**: five starts of the preview render, play to first chunk.

Rules: 0 < p50 <= p95 <= max; p50 of paint < p50 of input to frame; least time outside paint >= the known wait; the spread
is only in drag rows; `within_target` equals p95 <= target.
