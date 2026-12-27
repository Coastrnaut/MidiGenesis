# Data Model: MG-2701

- **FingerprintGroup**: name (string, best-ranked member id); members (ids in rank order, >= 1); fingerprintKnown (bool).
- **SuppressionEntry**: id; decision (kept | dropped); nearDuplicateOf (id, dropped only); resemblance (number or unknown).
- **FlagRateRow**: copyType (transposed | retimed | shuffled | altered); representation (interval | contour | onset); n; threshold; copies; flagged; rate = flagged / copies.
- **SectionPair**: a, b (section labels with start bar); resemblance per representation (number or unknown); verseRepeat (bool); threshold.
