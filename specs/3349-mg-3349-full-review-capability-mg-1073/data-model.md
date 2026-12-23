# Data model: MG-3349

`VariantDifference` (existing fields unchanged): added, removed, modified, fromBar, toBar; new: melodyTiming, melodyContour, melodyBoth, accompaniment (counts of notes), hasMelody (bool). All are derived when the row is shown, from the stored candidate, its base and its patch; nothing new is stored.
