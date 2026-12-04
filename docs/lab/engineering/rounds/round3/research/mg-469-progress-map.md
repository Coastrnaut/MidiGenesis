# Research notes: MG-469 Progress map

Sources: S843 (new); S622, S691 (reused) (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S843 Microsoft, Guidelines for progress controls (types; right control; best practices) | Percent indicators are for operations with a known duration; unknown durations get indeterminate indicators or plain text status | Agent tasks have no known duration: cells show the stored status word and exact counts, never a percent | Percent bar from done/total; animated indeterminate cells | `core.agentviz_progress_map` (no percent, exact counts) |
| S622 NN/g Progress indicators (percent-done; countable items) | For a countable series, "3 of 50" style text is informative | Cell text lists exact task counts per status ("1 running, 2 draft, 1 approved") | Single word only | `core.agentviz_progress_map` (cell text) |
| S691 W3C ARIA APG grid pattern (data grid keyboard interaction) | Arrow keys move one cell; one tab stop for the grid | QTableWidget grid with arrow-key cell navigation and an accessible text per cell | One focusable button per cell | `test_progress_map_panel` (arrow keys) |

Design notes (project decisions):

- "Approved" only with the person's recorded approve move (waiting for approval -> succeeded by "user"); a task the
  system or an agent completed without approval is "draft".
- "Blocked" when the task failed, was interrupted or is uncertain, or any direct or indirect prerequisite failed, was
  cancelled, was interrupted or is uncertain; cancelled tasks themselves do not count (their number is reported).
- Precedence blocked > running > draft > queued > approved puts what needs attention first; counts show the rest.

## Limits

- The map reflects one durable session at a time; the MG-444 overlay keeps showing composer-session proposals.
- Not docked in the Studio 2.0 shell yet (seam, as MG-444/467/468).

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The tests show the behaviour exists, not that it is
usable or musically good.
