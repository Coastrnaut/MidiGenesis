# Data model: MG-3778

- **ShortenRequest**: targetBars (>= 1), peak (optional section index).
- **ShortenPreview**: baseFingerprint, result (Composition), peak (index), removedSections (label + original bars),
  removedBars (1-based inclusive ranges, ascending, merged), trackLosses (track name, role name, notes removed),
  barsBefore, barsAfter, label ("Shorten to N bars"), text().
