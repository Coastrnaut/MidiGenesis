# Research notes: MG-470 Timeline task events

Sources: S844 (new); S510 (reused) (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S844 W3C, Understanding SC 2.5.8 Target Size (Minimum) (In Brief; Intent; Spacing exception) | Pointer targets at least 24 by 24 CSS pixels, or spaced so 24 px circles do not touch | Proposal markers are 24 px wide, drawn on top of the task bars; lanes are 24 px apart; every event is also reachable with Left/Right/Enter | Thin line markers | `core.agentviz_timeline_events` (marker width, every-pixel hit oracle), `test_task_event_strip` (keyboard) |
| S510 Ableton Live manual, Arrangement View (locators in the scrub area; clicking a locator jumps or selects) | Markers live on the arrangement's own time axis and act on click | The strip shares the arrangement timeline's viewport and header width; clicking selects the task's exact region in the shared selection | A separate list of tasks without a time axis | `test_task_event_strip` (selected range equals the stored region) |

Design notes (project decisions):

- The strip is a separate widget under the timeline (MG-433..436 files untouched); a host places it.
- One geometry function feeds drawing and hit testing (no drift between what is seen and what is clicked).
- Region selection uses the existing MG-435 range selection with exact bars; tracks a task names that the song lacks
  are refused (`orch.timeline.tracks`), never widened to all tracks; out-of-range bars are refused, never clipped.

## Limits

- Task bars narrower than 24 px at far zoom-out remain keyboard reachable; no claim of WCAG conformance.
- Not docked in the Studio 2.0 shell yet (seam for the shell integration owner).

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The tests show the behaviour exists, not that it is
usable or musically good.
