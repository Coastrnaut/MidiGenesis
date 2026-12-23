# Data model: MG-4183

- Diagnostic `mgl.compile.setting_silences`: severity note; path `/tracks/<i>` (the track); location the track's line;
  message `track T in section S: DENSITY d leaves it without notes` (+ ` (the engine wrote N)` at compile) or
  `track T in section S: ARRANGE ENERGY e leaves it without notes (the engine wrote N)`; hint
  `raise DENSITY, or MUTE the track in this section if it is meant to rest`.
- One per cell (track x section). Not for: muted, not played, ENERGY-rested, non-engine or engine-silent cells.
