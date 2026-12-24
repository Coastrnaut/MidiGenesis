# Contract: the usage headroom refusal (MG-4573)

- Command: `midigenesis_ws factory run|rerun|interleave ... --auto-usage` (or typed figures). Exit code 3 (paused) for the five-hour code, as other pauses; the
  weekly code is a stop with the exit code of today's weekly stop.
- Printed line and `factory status` text: "<five-hour|weekly> usage F% + about E points for one song would pass the limit L%; cell N was not started; nothing was sent".
  Without an estimate: today's text, plus "no estimate yet" in the status.
- Event `usage_headroom` (see data-model.md). No new file.
- Arm field `usage_points_per_song` (optional). An unknown value is refused by the arm parser with `factory.arm` as other fields.
