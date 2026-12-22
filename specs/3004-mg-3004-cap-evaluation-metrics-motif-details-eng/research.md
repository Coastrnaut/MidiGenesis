# Research: MG-3004

- Decision: relatives are searched after discovery, never fed back into it. Rationale: FR-008 keeps which figures are motifs; the existing tests stay valid. Alternative: widen discovery to transposed returns (rejected: changes the motif list).
- Decision: transposed = same onset offsets and durations, same intervals, first pitch differs; rhythm-changed = same pitches, offsets or durations differ. Both together = not listed. Rationale: the ask names exactly these two kinds; MG-2045 uses the same rhythm-plus-intervals rule across parts.
- Decision: precedence literal > transposed > rhythm-changed; no overlapping spans listed. Rationale: one note belongs to one occurrence, so a reader does not hear the same notes twice.
- Decision: `loop_bars` string "A-B" with 1-based bars. Rationale: it is the exact form `render --loop-bars` parses (src/cli/main.cpp:1173-1177), so "playable" is concrete.
- Decision: chosen start as strings `start` "BAR:BEAT" and `start_notes`, requiring `track`. Rationale: matches the existing string parameter style (`trackParam`) and the bar:beat positions the report prints.
- Decision: pickup = first note off a bar line and a later note at or after the next bar line. Rationale: smallest testable reading of "pickup handled".
- Decision: static = one distinct pitch among the figure's notes.
- Decision: regenerate the interface index because the params schema of a studio command changes (lesson gate 1220c).
