# Data model: MG-2562

- **PanSample**: direction ("horizontal" | "vertical"), ms (double), moved (scroll position changed in the step's
  direction, non-zero), frames (paint events in the sample; must be 1 or more).
- **Verdict**: ok (bool), reason ("no movement", "no frame", "p95 over budget", "no samples"), p50, p95, max.
- Percentile: nearest-rank over the sorted samples (p95 = value at index ceil(0.95 n) - 1).
