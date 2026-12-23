# Data Model: MG-2416

- **BarChange**: bar, changedNotes (added, removed, modified counts), noteIds (after version), before (value or unknown), after (value or unknown), change, unknownReason.
- **DifferenceRegion**: startBar, endBar (exclusive), maxAbsChange.
- **FindingStatus**: kind, index, status (stable | changed | new | gone), beforeValue, afterValue.
- **ChangeLocalization**: metricId, changedBars (sorted), bars (BarChange in bar order), ranked (indices into bars), regions, findings, threshold.
- **MotifSearchLimits**: voiceRankLimit (8 top + 8 bottom), onsetToleranceTicks, limitReached, skippedRanks per track.

Validation: threshold > 0 (`localization.bad_options`); metric registered (`localization.unknown_metric`); not audio (`localization.unsupported_family`).
