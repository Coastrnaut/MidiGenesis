# Data Model: MG-2503

- **SectionShape**: `section` (index), `label`, `startBar`, `bars`, `target`, `measured[]` (bars with material, in
  order), `measuredMean` (optional, the MG-441 mean), `shape` (steady | build | fade | spike | dip | uneven | unknown),
  `averageHides` (bool), `note` (sentence when averageHides).
- **EnergyBoundary**: `from`, `to` (section indexes), `bar` (the later section's first bar), `plannedChange`,
  `planned` (rise | drop | hold), `measuredChange` (optional), `measured` (rise | drop | hold | unknown), `matches`,
  `contradiction`.
- **SectionArrival**: `section`, `outcome` (chord_tone | non_chord_tone | no_chord | no_melody_note), `bar`, `pitch`
  (optional), `chord` (symbol, empty when none).
- **EnergyTransitionReport**: `shapes[]`, `boundaries[]`, `arrivals[]`, `measurementKind` = "relative note activity",
  `proxyNote` = kEnergyProxyNote, `text()`, `contradictions()`.
Order: sections by start bar, song order on ties; zero-bar sections skipped.
