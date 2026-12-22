# Data model: MG-1619

- **Touched section** (`TouchedSection{label, startBar}`, unchanged): derived per version. A version touches a section when, on either side,
  a changed note sounds in it, a changed tempo or key change lies in it or governs its first beat, a changed opening key governs it, a changed
  chord starts in it, or the section itself changed. Not stored.
