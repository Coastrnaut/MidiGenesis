# Contract: generator audition and transition window (MG-1549)

## GeneratorBrowserPanel
- Button `generatorAudition` "Audition", accessible name "Audition preview", tooltip "Prepare the preview and play it
  through the studio transport; the song is unchanged".
- `void setTransport(qt::TransportService*)`; `bool startAudition()`; `double lastAuditionMs() const` (-1 before any);
  `bool auditionPlaying() const`.
- Clicking Preview or Audition while a preview with the same request is prepared cancels it (status "Preview
  cancelled."); with a changed request it restarts.
- No transport: the preview is shown, status says audio is unavailable.

## Transition detectors
- `Result<TransitionReport> transitionsWith(const Composition&, const TransitionOptions&)`; `transitions(c)` equals
  `transitionsWith(c, {})`. Error `transitions.bad_window` outside 1..8.
