# Research: MG-1549

- Already met? MG-1544 made the preview asynchronous (startPreview/stopPreview) but it never plays audio, and a second
  click restarts; the detectors use a fixed one-bar window. Not met.
- R1 Transport role: `TransportOwner::InstrumentPreview` (used by the instrument browser for short auditions); song
  playback preempts it. Alternative CandidateAudition rejected: that role names workbench candidates.
- R2 What is played: `gen::previewComposition(preview, song)` - the song's tempo, meter and sections with one track of
  preview notes; a copy, so the song is unchanged. Played from the preview's start bar.
- R3 Cancel versus restart: compare the new request with the running one (strategy, seed, params, role, start, bars).
- R4 Window semantics: see the spec's clarifications; window start = max(0, boundary - N) (0-based bars).
- R5 The UX inventory lists every control; the new button requires regenerating it (`ux_inventory_driver.cmake`
  MODE=generate).
