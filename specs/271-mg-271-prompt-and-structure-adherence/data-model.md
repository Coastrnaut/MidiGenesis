# Data model: MG-271

- **SectionRequest**: label (optional match hint, reported), bars (optional, >= 1), energy (optional, 0..1), requiredRoles, excludedRoles, motifReturn (optional motif id), key (optional KeySignature).
- **StructureRequest**: sections (ordered), durationSeconds (optional, > 0), requiredRoles, excludedRoles, excludedPitchClasses (0..11), energyTolerance (default 0.25, >= 0).
- **AdherenceRegion**: sectionIndex (-1 = whole song), section label, startBar, endBar (exclusive), startTick, endTick, track (-1 = none), noteIds.
- **StructureAdherenceItem**: constraint id (see spec Clarifications), hard flag, satisfied flag, requested text, actual text, region.
- **StructureAdherenceReport**: items (request order: sections in order then song items), hardViolations, softViolations, score (hard 2 / soft 1; 1 without items).

Validation: energy outside 0..1, bars < 1, pitch class outside 0..11, tolerance < 0, durationSeconds <= 0 -> `adherence.bad_request`.
