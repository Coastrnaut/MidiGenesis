# Research: MG-470 Timeline task events

Sources S844 (new), S510 (reused); notes in docs/round3/research/mg-470-timeline-task-events.md.

## R1 Placement

- Decision: a separate strip under the arrangement timeline sharing its viewport and header width, rather than drawing
  inside the timeline view (keeps MG-433..436 files untouched; the strip follows `viewportChanged`).
- Rationale: S510 (Ableton arrangement view: locators in a scrub area aligned with the arrangement; clicking jumps or
  selects) - markers belong on the same time axis as the arrangement.
- Alternatives: extend ArrangementTimelineView (shared file with other features; rejected for disjointness).

## R2 Targets and hit testing

- Decision: one geometry function for drawing and hit testing; proposal markers 24 px wide on top of bars.
- Rationale: S844 WCAG 2.2 SC 2.5.8 target size (design target, no conformance claim); keyboard path for all events.

## R3 Region selection

- Decision: `tl::selectBars(timeline, song, from-1, to, trackIds)` - the same range scope the timeline and roll use
  (MG-435), exact bars; unknown tracks refused; range errors surfaced, never clipped.
