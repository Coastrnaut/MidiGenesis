# Research: MG-3043

- Decision: a separate report, not a change to `arrangement.instrumentation_coverage`. Rationale: a baseline metric read by the CHART; a changed meaning needs an @2 metric and a registry row (decision 325). Alternative: count stray parts as not covering in the metric (needs research or owner ruling).
- Decision: "playing" = sounds in at least 2 bars. Rationale: the smallest rule under which one stray note (1 bar) is not playing while a held pad or a two-bar fill is; checkable by hand. Alternatives: a note-count floor (a held pad of one note would read stray) or a share of bars (a one-off fill would read stray).
- Decision: song bars = `totalBars()`. Rationale: the bar count the rest of the analysis uses.
- Decision: role state = best part state. Rationale: a role is present when any of its parts plays.
