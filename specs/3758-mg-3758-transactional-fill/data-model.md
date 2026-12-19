# Data model: MG-3758

- FillRequest: track, beforeSection, bars (1..4, default 1), seed, strategy (default tr_drum_fill).
- FillPlan: the transaction, fromBar, toBar (MGL bars).
- Receipt: the transaction receipt (before/after revision, diff, undo snapshot).
