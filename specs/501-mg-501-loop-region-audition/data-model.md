# Data model: MG-501 Loop region audition

Session state only; nothing is stored.

- **LoopRegion**: `fromBar`, `toBar` (selected, 1-based inclusive), `contextFromBar`, `contextToBar` (window bars after
  clamping to 1 .. totalBars), ticks `contextStart <= regionStart < regionEnd <= contextEnd` (half-open bar lines),
  matching seconds; `text()` = "Loop bars F-T with I bar(s) before and O after: bars CF-CT, S-E s (ticks a-b)".
- Validation: `1 <= fromBar <= toBar <= totalBars` else `transport.loop_bars`; `0 <= leadIn, leadOut <= 8` else
  `transport.loop_context`.
- **Controller loop**: optional LoopRegion of the active side; cleared on load and by clearLoop.
