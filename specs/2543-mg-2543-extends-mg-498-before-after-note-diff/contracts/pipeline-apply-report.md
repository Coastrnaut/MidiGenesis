# Contract: pipeline apply report lines (MG-2543)

`gen::applyReportText(const ApplyOutputReport& o, const TimeMap& tm)` returns lines, each ending in "\n":

1. Length line, always:
   `lengths <layer>: layer <L> notes to <P1>, written <A> notes to <P2>, region <R1>-<R2>`
   where P are bar.beat.tick positions (`formatPosition`), `empty` for an empty layer or nothing written, and
   R1/R2 are the region's first and last bars (1-based).
2. One line per dropped addition, at most 32, in layer note order:
   `dropped-addition <layer> at <bar.beat.tick> pitch <Name> (<midi>) <before|after> the applied region`
3. When more than 32: `dropped-addition <layer> ... and <N> more`
4. When `layerNotes > 0` and `added == 0`:
   `warning: output <layer>: none of its <L> notes falls in the applied region (bars <R1>-<R2>); nothing was written`

`midigenesis pipeline` prints these after each `output ...` line. All earlier lines are unchanged.
