# Contract: the usage headroom refusal (MG-4573)

- Command: `midigenesis_ws factory run|rerun|interleave ... --auto-usage` (or typed figures). Exit code 4 (paused) for the five-hour code, as every factory pause
  (docs/cli/README.md:784, :1018); exit code 5 (stopped) for the weekly code, as today's weekly stop (README.md:785).
- Printed line and `factory status` text: "<five-hour|weekly> usage F% + about E points for one song (the largest use of one song so far) would pass the limit L%; cell N was not started; nothing was sent".
  Without an estimate: today's text, plus "no estimate yet" in the status.
- Event `usage_headroom` (see data-model.md). No new file.
- Arm field `usage_points_per_song` (optional). An unknown value is refused by the arm parser with `factory.arm` as other fields.
