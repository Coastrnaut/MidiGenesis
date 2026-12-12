# Data Model: located passage

## matches[].passage
- Located: `{located: true, song: Span, reference: Span}`.
- Not located: `{located: false, reason: "no exact shared run"}` (run notes < 2).

## Span
`{track: string, start_tick: int, end_tick: int, bars: [first: int, last: int]}`; ticks in that song's resolution;
bars 1-based; last = bar of (end_tick - 1).
